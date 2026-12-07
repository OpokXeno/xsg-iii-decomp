#include "common.h"
#include "main/menuStatusWindows.h"

#include "shared.h"
#include "main/battle_shared.h"
#include "main/partyRoster.h"
#include "main/padStatus.h"
#include "main/fontWidth.h"
#include "main/equipSkill.h"
#include "ov02/battle_unit_slots.h"
#include "main/gameLoopRuntime.h"
#include "main/keyGuide.h"
#include "main/mcSaveImage.h"
#include "main/systemMessageTable.h"
#include "main/fontQueue.h"

s32 xglFontDrawRightAligned16(s32 baseX, s32 baseY, const char *text, s32 scale);

/* The scene state of the battle (the rewards of the fight, 0x6C bytes, sceneStateGet): experience, skill points, money,
 * the dropped items (1-based category plus item id) and the three bonus parts. Not a budget. */
typedef struct BattleSceneState {
    /* 0x00 */ s32 exp;
    /* 0x04 */ s32 skillPoints;
    /* 0x08 */ u32 money;
    /* 0x0C */ s32 recordCategory[10];
    /* 0x34 */ s32 recordItem[10];
    /* 0x5C */ s32 recordCount;
    /* 0x60 */ s32 bonusExp;
    /* 0x64 */ s32 bonusSkillPoints;
    /* 0x68 */ s32 bonusMoney;
} BattleSceneState;

/* State of the battle result screen (0x470 bytes at gBattleResultBlock): the pay-out of experience, skill points,
 * items and money to the rosters, one row per roster entry. */
typedef struct BattleResultBlock {
    /* 0x00 */ BattleSceneState *scene;
    /* 0x04 */ s32 reserveExp;
    /* 0x08 */ s32 reserveSkillPoints;
    /* 0x0C */ s32 reserveBonusExp;
    /* 0x10 */ s32 reserveBonusSkillPoints;
    /* 0x14 */ s32 pendingLevels[10];
    /* 0x3C */ s32 messageFade[10];
    /* 0x64 */ s32 levelTimer[10];
    /* 0x8C */ u8 *message[10];
    /* 0xB4 */ s32 drainStep;
    /* 0xB8 */ s32 pollCountdown;
    /* 0xBC */ u32 totalSeconds;
    /* 0xC0 */ s32 entryId[10];
    /* 0xE8 */ union {
        s32 activeEntryCount; /* kept in unions: their alias set decides the emitted order in battleResultRun */
    };
    /* 0xEC */ union {
        s32 entryCount;
    };
    /* 0xF0 */ u8 recordCount;
    /* 0xF1 */ u8 recordCategory[10];
    /* 0xFB */ u8 recordItem[10];
    /* 0x105 */ u8 recordAmount[10];
    /* 0x10F */ u8 mode;
    /* 0x110 */ u8 phase;
    /* 0x111 */ u8 unk_111;
    /* 0x112 */ u16 counter;
    /* 0x114 */ u8 fontAlpha[4];
    /* 0x118 */ u8 unk_118[8];
    /* 0x120 */ u8 flagBlock[0x340];
    /* 0x460 */ u16 gaugeValue;
    /* 0x462 */ u16 fadeValue;
    /* 0x464 */ u8 finishDelay;
    /* 0x465 */ u8 finished;
    /* 0x466 */ u8 unk_466[0xA];
} BattleResultBlock;

/* gBattleResultBlock as one struct: the functions that use it keep the pointer load apart from the int stores. */
typedef struct BattleResultBlockHandle {
    BattleResultBlock *block;
} BattleResultBlockHandle;

void battleResultSetMode(s32 mode);
void *memPoolAlloc(s32 size);
s32 shardFieldInit(void *);
s32 memset(void *dest, s32 value, s32 size);

/* Allocates and zeroes the 0x470-byte state block gBattleResultBlock, sets its flag byte at 0x10F from bit 0 of
 * the argument and returns 1. Destroyed by battleResultBlockDestroy. */
s32 battleResultBlockCreate(s32 blockFlagBits) {
    extern BattleResultBlock *gBattleResultBlock;
    void *stateBlockMemory;

    inventoryMoneyAdd(0);
    menuDrawListInit();
    systemMessageTableEnable();
    stateBlockMemory = memPoolAlloc(0x470);
    gBattleResultBlock = stateBlockMemory;
    memset(stateBlockMemory, 0, 0x470);
    shardFieldInit(gBattleResultBlock->flagBlock);
    keyGuideReset();
    if (blockFlagBits & 1) {
        gBattleResultBlock->mode = 1U;
    } else {
        gBattleResultBlock->mode = 0U;
    }
    battleResultSetMode(gBattleResultBlock->mode);
    return 1;
}

s32 memPoolFree(void *block);
s32 shardFieldRelease(void *block);

/* Releases the state block created by battleResultBlockCreate. */
void battleResultBlockDestroy(void) {
    extern BattleResultBlock *gBattleResultBlock;
    shardFieldRelease(gBattleResultBlock->flagBlock);
    memPoolFree(gBattleResultBlock);
    gBattleResultBlock = 0;
}

void xglFontPrintTitle(void);
void xglFontPrintScaleEscape(s32 escapeArgument);
void xglFontPrintShadowEffect(s32 red, s32 green, s32 blue);
void xglFontSetColor(s32 red, s32 green, s32 blue);
void xglFontPrintAlphaCommand(s32 alphaMode, s32 alphaIndex, s32 alpha);
s32 xglFontDrawUnsignedNumber(s32 baseX, s32 baseY, s32 number, s32 scale);
s32 xglFontDrawStringScaled(s32, s32, const char *, s32);
void fontDrawRectOfCell(s32, s32, s32);
s32 xglFontPrintOutlineEffect(s32, s32, s32, s32);
s32 battleCommandNameByKind(u8 itemId, u8 quantity);
s32 *expRecordGet(s32 recordNumber);
void sprintf(char *buffer, const char *format, s32 value);
extern char *gFontEscapeBuffer;

/* Draws one row of the battle result list for entry `slot`: the message with its fade-in when the entry has
 * one, otherwise the record's counts, then the fade-out and the reserve or scene amounts (experience, skill points) for the row. */
void battleResultDrawRow(unsigned short baseX, s32 recordId, s32 rowIndex, s32 fade) {
    extern BattleResultBlock *gBattleResultBlock;
    extern char *gFontEscapeBuffer;
    FontRect rect;
    s32 rectLeft;
    s32 rectMid;
    s32 rectRight;
    s32 rectEnd;
    s32 *record;
    s32 usesReserve;
    s32 glyph;
    s32 messageFade;
    s32 shade;
    s32 messageText;
    s32 amount;
    s32 gaugeRed;
    s32 gaugeGreen;
    s32 gaugeBlue;
    s32 gaugeHot;
    s32 fadeAlpha;

    record = expRecordGet(recordId);
    usesReserve = rowIndex >= gBattleResultBlock->activeEntryCount;

    rect.left = 0x8108;
    rect.right = 0x8F38;
    rect.bottom = baseX + 0x300;
    rect.top = baseX;
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    rectLeft = -0x7EB8;
    rectMid = baseX + 0x40;
    rectRight = -0x70F8;
    rectEnd = 0x2C0 + baseX;
    rect.top = rectMid;
    rect.right = rectRight;
    rect.left = rectLeft;
    rect.bottom = rectEnd;
    fontQueueRectTwoColors(&rect, 0x3A2827, 0x803A2827, 0x101);

    xglFontPrintTitle();
    xglFontPrintScaleEscape(13);
    xglFontPrintShadowEffect(0, 0, 0);

    if (gBattleResultBlock->message[rowIndex] != 0 && gBattleResultBlock->message[rowIndex][0] != 0) {
        messageText = battleCommandNameByKind(gBattleResultBlock->message[rowIndex][0], gBattleResultBlock->message[rowIndex][1]);
        glyph = 13;
        switch (gBattleResultBlock->message[rowIndex][0]) {
        case 2:
            glyph = 12;
            break;
        case 3:
            glyph = 15;
            break;
        case 4:
            glyph = 14;
            break;
        case 1:
            break;
        }
        messageFade = gBattleResultBlock->messageFade[rowIndex];
        if (messageFade >= 113) {
            shade = 128 - messageFade;
            fontQueueColorState((((long long) (shade * 8)) << 24) | 0x808080);
            fontDrawRectOfCell((((16 - shade) << 6) + 0x8188) & 0xFFF8, (baseX + 0x100) & 0xFFFF, glyph);
            return;
        }
        fontQueueColorState(0x80808080);
        fontDrawRectOfCell(0x8188, (baseX + 0x100) & 0xFFFF, glyph);
        if (gBattleResultBlock->messageFade[rowIndex] > 64) {
            xglFontPrintAlphaCommand(68, 0,
                                     0xFE & (-128 - ((((u8) gBattleResultBlock->messageFade[rowIndex]) - 64) << 1)));
        }
        xglFontSetColor(90, 91, 172);
        sprintf(gFontEscapeBuffer, messageTextGet(150), messageText);
        xglFontPrintIndexed(315, ((baseX - 0x71F8) >> 4) + 15, gFontEscapeBuffer);
        xglFontPrintAlphaCommand(68, 0, 128);
        return;
    }

    if (gBattleResultBlock->mode == 3) {
        fontQueueColorState(0x73284680);
        xglFontDrawStringScaled(0x81C8, (baseX + 0x110) & 0xFFFF, messageTextGet(161), 16);
    } else {
        fontQueueColorState(0x80545934);
        xglFontDrawRightAligned16(0x8348, (baseX + 0x90) & 0xFFFF, messageTextGet(64), 13);
        xglFontDrawRightAligned16(0x8348, (baseX + 0x1D0) & 0xFFFF, messageTextGet(63), 13);
        fontQueueColorState(0x80626262);
        xglFontDrawUnsignedNumber(0x8398, (baseX + 0x60) & 0xFFFF, record[0], 16);
        xglFontDrawUnsignedNumber(0x8398, (baseX + 0x1A0) & 0xFFFF, record[2], 16);
    }

    if (fade != 0) {
        if (fade >= 60) {
            fadeAlpha = ((80 - fade) * 4) + 46;
            fontQueueColorState(((long long) fadeAlpha << 8) | ((long long) fadeAlpha << 16) | 0x80000080);
        } else if (fade >= 20) {
            fadeAlpha = (fade * 2) + 6;
            fontQueueColorState(((long long) fadeAlpha << 8) | ((long long) fadeAlpha << 16) | 0x80000080);
        } else {
            fontQueueColorState(0x802E2E80);
        }
        xglFontDrawStringScaled(0x8968, (baseX + 0x120) & 0xFFFF, messageTextGet(151), 14);
        return;
    }

    if (usesReserve) {
        amount = gBattleResultBlock->reserveExp - gBattleResultBlock->reserveBonusExp;
    } else {
        amount = gBattleResultBlock->scene->exp - gBattleResultBlock->scene->bonusExp;
    }
    xglFontSetColor(93, 123, 118);
    xglFontPrintOutlineEffect(0, 0, 0, 2);
    if (gBattleResultBlock->gaugeValue < 256) {
        gaugeBlue = ((((15 * gBattleResultBlock->gaugeValue) >> 8) & 0xFF)) + 113;
        gaugeRed = gBattleResultBlock->gaugeValue << 2;
        gaugeRed = gaugeRed + gBattleResultBlock->gaugeValue;
        gaugeRed = gaugeRed << 4;
        gaugeRed = gaugeRed + gBattleResultBlock->gaugeValue;
        gaugeRed = gaugeRed >> 8;
        gaugeRed = gaugeRed & 0xFF;
        gaugeRed = gaugeRed + 47;
        fontQueueColorState(gaugeRed | 0x8000 | ((long long) gaugeBlue << 16) | 0x80000000);
        xglFontSetColor(gaugeRed & 0xFF, 128, gaugeBlue & 0xFF);
    } else {
        gaugeHot = 384 - gBattleResultBlock->gaugeValue;
        gaugeGreen = 70 + (((gaugeHot * 29) >> 6) & 0xFF);
        gaugeBlue = 40 + (((gaugeHot * 11) >> 4) & 0xFF);

        fontQueueColorState(0x80000080 | ((long long) gaugeGreen << 8) | ((long long) gaugeBlue << 16));
        xglFontSetColor(128, 0xFF & gaugeGreen, gaugeBlue & 0xFF);
    }
    if (gBattleResultBlock->mode == 0) {
        xglFontPrintIndexed(406, (((baseX - 0x71F8) >> 4)) + 6, "+");
        xglFontPrintIndexed(406, (((baseX - 0x71F8) >> 4)) + 26, "+");
    }
    xglFontDrawUnsignedNumber(0x8A18, (baseX + 0x60) & 0xFFFF, amount, 16);

    if (usesReserve) {
        amount = gBattleResultBlock->reserveSkillPoints - gBattleResultBlock->reserveBonusSkillPoints;
    } else {
        amount = gBattleResultBlock->scene->skillPoints - gBattleResultBlock->scene->bonusSkillPoints;
    }
    xglFontDrawUnsignedNumber(0x8A18, (baseX + 0x1A0) & 0xFFFF, amount, 16);
}

typedef long long s64;

void xglFontFlush(void);
void xglFontSetDigitStep(s32 step);
void fontQueueSpriteReset(void);
void shardFieldUpdate(void *block);
void xglFontBindAtlas(void);
void xglFontResetState(void);
void xglFontQueueBarRed(s32 a, s32 b, s32 c);
void xglFontQueueBarBlue(s32 a, s32 b, s32 c);
void xglFontDrawCharScaled(s32 a, s32 b, s32 c, s32 d);
void keyGuideDrawAt(s32 id);
s32 xglFontTextWidth(void *text, s32 b);
s32 xglFontDrawDigitsMinTwo(s32 x, s32 y, s32 value, s32 digits);
void xglFontDrawDigits(s32 x, s32 y, s32 value, s32 digits);

/* Draws the whole result page: the fonts, the entry rows (activeEntryCount rows highlighted), the record list,
 * the experience, skill point and money figures and the play-time line at the bottom. */
void battleResultDrawPage(void) {
    extern BattleResultBlock *gBattleResultBlock;
    FontRect rect;
    BattleSceneState *scene;
    u32 totalSeconds;
    u32 minutesTotal;
    u32 hoursTotal;
    s32 textOffset;
    u8 savedCursor;
    u8 rowsNow;
    s32 i;
    s32 entryCount;
    s32 activeRows;
    s32 inactiveRows;
    s32 digits;
    s32 greenIn;
    s32 greenOut;
    s32 blue;
    s32 fadeIn;
    s32 fadeOut;
    s32 width;
    s32 yPos;
    void *text;

    totalSeconds = gBattleResultBlock->totalSeconds;
    xglFontFlush();
    xglFontSetDigitStep(10);
    xglFontSetAlphaScale(0x80);
    fontQueueSpriteReset();
    xglFontSetAlphaScale(gBattleResultBlock->fontAlpha[3]);
    shardFieldUpdate(gBattleResultBlock->flagBlock);
    xglFontSetAlphaScale(0x80);
    xglFontBindAtlas();

    if (gBattleResultBlock->fontAlpha[1] != 0) {
        xglFontSetAlphaScale(gBattleResultBlock->fontAlpha[1]);
        rosterCardsDraw(124, 1, 0, 0);
        xglFontResetState();
    }

    if (gBattleResultBlock->fontAlpha[0] != 0) {
        savedCursor = gBattleRosterTable.rosterPair.rosters[0].cursor;
        if (battleCurrentRosterIndexGet() != 0) {
            gBattleRosterTable.rosterPair.rosters[0].cursor = -1;
        }
        entryCount = gBattleResultBlock->entryCount;
        xglFontSetAlphaScale(gBattleResultBlock->fontAlpha[0]);
        rect.left = 29640;
        rect.top = 29928;
        for (i = 0; i < entryCount; i++) {
            if (i == gBattleResultBlock->activeEntryCount) {
                rect.top += 80;
            }
            /* The left and top of rect are the card position. */
            rosterEntryStatusCardDraw((ScreenPoint *) &rect, gBattleResultBlock->entryId[i], 0, 0, 0);
            battleResultDrawRow(rect.top, gBattleResultBlock->entryId[i], i, gBattleResultBlock->levelTimer[i]);
            if (gBattleResultBlock->levelTimer[i] > 0) {
                gBattleResultBlock->levelTimer[i]--;
            }
            rect.top += 768;
        }
        activeRows = gBattleResultBlock->activeEntryCount;
        xglFontQueueBarRed(28936, 29928, activeRows * 48);
        inactiveRows = gBattleResultBlock->entryCount - gBattleResultBlock->activeEntryCount;
        if (inactiveRows > 0) {
            xglFontQueueBarBlue(28936, ((gBattleResultBlock->activeEntryCount * 768) + 30008) & 0xfff8, inactiveRows * 48);
        }
        gBattleRosterTable.rosterPair.rosters[0].cursor = savedCursor;
        xglFontResetState();
    }

    if (gBattleResultBlock->fontAlpha[2] != 0) {
        xglFontSetAlphaScale(gBattleResultBlock->fontAlpha[2]);
        rowsNow = gBattleResultBlock->recordCount;
        rect.left = 29272;
        rect.top = 30776;
        rect.bottom = 416 * rowsNow + 31512;
        rect.right = -29272;
        fontQueueColorState(0x73221E1D);
        xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
        rect.left = 30392;
        rect.top = -31176;
        rect.right = -30392;
        rect.bottom = -30424;
        xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
        xglFontPrintTitle();
        xglFontSetColor(52, 89, 84);
        xglFontPrintShadowEffect(0, 0, 0);
        xglFontPrintScaleEscape(13);
        width = xglFontGetFormattedWidth(messageTextGet(152));
        textOffset = (width * 13) >> 5;
        text = messageTextGet(152);
        xglFontPrintIndexed(256 - textOffset, 328, text);
        xglFontPrintScaleEscape(16);
        xglFontPrintShadowEffect(0, 0, 0);

        if (gBattleResultBlock->recordCount != 0) {
            width = xglFontGetFormattedWidth(messageTextGet(153));
            textOffset = width >> 1;
            text = messageTextGet(153);
            xglFontPrintIndexed(256 - textOffset, 108, text);
            fontQueueColorState(0x80423732);
            fontQueueLine(29304, 31336, 0x8D88, 31336);
            xglFontSetColor(98, 98, 98);
            rect.top = 139;
            for (i = 0; i < gBattleResultBlock->recordCount; i++) {
                text = itemTextGet(gBattleResultBlock->recordCategory[i], gBattleResultBlock->recordItem[i], 0);
                if (text != 0) {
                    xglFontPrintIndexed(74, rect.top, text);
                }
                sprintf(gFontEscapeBuffer, "%d", gBattleResultBlock->recordAmount[i]);
                xglFontPrintIndexed(400, rect.top, gFontEscapeBuffer);
                text = messageTextGet(154);
                xglFontPrintIndexed(417, rect.top, text);
                rect.top += 26;
            }
        } else {
            width = xglFontGetFormattedWidth(messageTextGet(155));
            textOffset = width >> 1;
            text = messageTextGet(155);
            xglFontPrintIndexed(256 - textOffset, 111, text);
        }

        if (gBattleResultBlock->mode == 4) {
            fontQueueColorState(0x73284680);
            text = messageTextGet(161);
            xglFontDrawStringScaled(30648, 0x87B8, text, 16);
        } else {
            fontQueueColorState(0x80626262);
            digits = xglFontDrawUnsignedNumber(30968, 0x87B8, itemCountGet(10, 0), 16);
            xglFontDrawCharScaled((((digits << 4) + 31032) & 0xfff8), 0x87D8, 71, 16);
        }

        if (gBattleResultBlock->fadeValue < 256) {
            fadeIn = gBattleResultBlock->fadeValue;
            greenIn = fadeIn * 81;
            greenIn >>= 8;
            greenIn &= 0xff;
            greenIn += 47;
            blue = ((((fadeIn * 15) >> 8) & 0xff) + 113);
            fontQueueColorState(((s64) 0x80000000) | ((s64) blue << 16) | (s64) (greenIn | 0x8000));
            xglFontSetColor(greenIn & 0xff, 128, blue & 0xff);
        } else {
            fadeOut = 384 - gBattleResultBlock->fadeValue;
            greenOut = (((fadeOut * 29) >> 6) & 0xff) + 70;
            blue = ((((fadeOut * 11) >> 4) & 0xff) + 40);
            fontQueueColorState(((s64) 0x80000080) | ((s64) greenOut << 8) | ((s64) blue << 16));
            xglFontSetColor(128, greenOut & 0xff, blue & 0xff);
        }

        if (gBattleResultBlock->mode == 2) {
            xglFontPrintScaleEscape(13);
            xglFontPrintOutlineEffect(0, 0, 0, 2);
            xglFontPrintIndexed(250, 348, "+");
        }

        scene = gBattleResultBlock->scene;
        digits = xglFontDrawUnsignedNumber(0x8068, 0x87B8, scene->money - scene->bonusMoney, 16);
        text = messageTextGet(92);
        xglFontDrawStringScaled((((digits << 4) + 0x80A8) & 0xfff8), 0x87D8, text, 16);
    }

    xglFontSetAlphaScale(gBattleResultBlock->fontAlpha[3]);
    fontQueueColorState(0x80808080);
    text = messageTextGet(156);
    helpBarDraw(0, 11, text, 0);
    keyGuideDrawAt(418);
    text = messageTextGet(157);
    yPos = xglFontTextWidth(text, 15);
    rect.left = 16 * (373 - yPos) + 28664;
    rect.top = 29352;
    rect.right = -29128;
    rect.bottom = 29752;
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
    fontQueueColorState(0x80562E2D);
    text = messageTextGet(157);
    xglFontDrawStringScaled((u16) (rect.left - yPos + 192), (u16) (rect.top + 96), text, 15);
    rect.left = -32504;
    fontQueueColorState(0x80626262);
    if (totalSeconds > 0x57E3F) {
        totalSeconds = 0x57E3F;
    }
    xglFontDrawDigitsMinTwo((u16) (rect.left + 3216), (u16) (rect.top + 64), totalSeconds % 60, 16);
    minutesTotal = totalSeconds / 60;
    xglFontDrawDigitsMinTwo((u16) (rect.left + 2704), (u16) (rect.top + 64), minutesTotal % 60, 16);
    hoursTotal = minutesTotal / 60;
    xglFontDrawDigits((u16) (rect.left + 2176), (u16) (rect.top + 64), hoursTotal, 16);
    xglFontDrawCharScaled((u16) (rect.left + 2224), (u16) (rect.top + 80), 58, 16);
    xglFontDrawCharScaled((u16) (rect.left + 2752), (u16) (rect.top + 80), 58, 16);
    xglFontSetAlphaScale(128);
}

s32 expAdd(s32 handle, u32 amount);
void skillPointsAdd(s32 handle, u32 amount);
void seVoiceStartDefault(unsigned int handle);

/* Pays out amount of experience and skill points: from the scene state for the first active entries and from the reserve for the later ones, each
 * clamped at zero, then adds the levels gained to the pending level of every entry. Sets the level timer to 80 for each
 * entry whose level changed and plays the sound when any did. */
s32 battleResultPayAmounts(s32 amount) {
    extern BattleResultBlockHandle gBattleResultBlock;
    u32 sceneTakeExp;
    u32 reserveTakeExp;
    s32 sceneTakeSkillPoints;
    s32 reserveTakeSkillPoints;
    s32 i;
    s32 entryCount;
    s32 anyLevelChanged;

    anyLevelChanged = 0;
    sceneTakeExp = amount;
    sceneTakeSkillPoints = amount;
    reserveTakeSkillPoints = amount;
    reserveTakeExp = amount;
    if (gBattleResultBlock.block->scene->exp >= sceneTakeExp) {
        gBattleResultBlock.block->scene->exp -= sceneTakeExp;
    } else {
        sceneTakeExp = gBattleResultBlock.block->scene->exp;
        gBattleResultBlock.block->scene->exp = 0;
    }
    if (gBattleResultBlock.block->scene->skillPoints >= sceneTakeSkillPoints) {
        gBattleResultBlock.block->scene->skillPoints -= sceneTakeSkillPoints;
    } else {
        sceneTakeSkillPoints = gBattleResultBlock.block->scene->skillPoints;
        gBattleResultBlock.block->scene->skillPoints = 0;
    }
    if (gBattleResultBlock.block->reserveExp >= reserveTakeExp) {
        gBattleResultBlock.block->reserveExp -= reserveTakeExp;
    } else {
        reserveTakeExp = gBattleResultBlock.block->reserveExp;
        gBattleResultBlock.block->reserveExp = 0;
    }
    if (gBattleResultBlock.block->reserveSkillPoints >= reserveTakeSkillPoints) {
        gBattleResultBlock.block->reserveSkillPoints -= reserveTakeSkillPoints;
    } else {
        reserveTakeSkillPoints = gBattleResultBlock.block->reserveSkillPoints;
        gBattleResultBlock.block->reserveSkillPoints = 0;
    }
    entryCount = gBattleResultBlock.block->entryCount;
    for (i = 0; i < entryCount; i++) {
        s32 handle = gBattleResultBlock.block->entryId[i];
        s32 levelBefore = gBattleResultBlock.block->pendingLevels[i];

        if (i >= gBattleResultBlock.block->activeEntryCount) {
            gBattleResultBlock.block->pendingLevels[i] += expAdd(handle, reserveTakeExp);
            skillPointsAdd(handle, reserveTakeSkillPoints);
        } else {
            gBattleResultBlock.block->pendingLevels[i] += expAdd(handle, sceneTakeExp);
            skillPointsAdd(handle, sceneTakeSkillPoints);
        }
        if (levelBefore != gBattleResultBlock.block->pendingLevels[i]) {
            gBattleResultBlock.block->levelTimer[i] = 80;
            anyLevelChanged = 1;
        }
    }
    if (anyLevelChanged) {
        seVoiceStartDefault(9);
        return 1;
    }
    return 0;
}

/* Decays the two bonus amounts of the scene and the two reserve bonus amounts of the block by 0.85. */
void battleResultBonusDecay(void) {
    extern BattleResultBlock *gBattleResultBlock;
    BattleResultBlock *block;
    BattleSceneState *scene;

    block = gBattleResultBlock;
    scene = block->scene;
    scene->bonusExp = scene->bonusExp * 0.85f;
    block->reserveBonusExp = block->reserveBonusExp * 0.85f;
    scene->bonusSkillPoints = scene->bonusSkillPoints * 0.85f;
    block->reserveBonusSkillPoints = block->reserveBonusSkillPoints * 0.85f;
}

/* Takes amount from the money of the scene that gBattleResultBlock points to (clamped at zero) and passes the
 * amount taken to inventoryMoneyAdd. */
void battleResultMoneyConsume(u32 consumeAmount) {
    extern BattleResultBlock *gBattleResultBlock;
    u32 remainingBefore;
    u32 remainingAfter;
    u32 takenAmount;
    BattleSceneState *scene;

    takenAmount = consumeAmount;
    scene = gBattleResultBlock->scene;
    remainingBefore = scene->money;
    remainingAfter = remainingBefore - takenAmount;
    if (remainingBefore >= takenAmount) {
        scene->money = remainingAfter;
    } else {
        scene->money = 0U;
        takenAmount = remainingBefore;
    }
    inventoryMoneyAdd(takenAmount);
}

void keyGuideClearEntries(void);

/* Sets the block's mode and resets its phase and counter, then sets the two message slots for the mode. */
void battleResultSetMode(s32 mode) {
    extern BattleResultBlock *gBattleResultBlock;

    gBattleResultBlock->mode = mode;
    gBattleResultBlock->phase = 0;
    gBattleResultBlock->counter = 0;
    switch (mode) {
    case 0:
        keyGuideClearEntries();
        keyGuideAddEntry(0x40, messageTextGet(0x9E));
        keyGuideAddEntry(0x20, messageTextGet(0x9F));
        keyGuideCommit();
        return;
    case 1:
        keyGuideClearEntries();
        keyGuideAddEntry(0x40, messageTextGet(0x9F));
        keyGuideAddEntry(0x20, 0);
        keyGuideCommit();
        gBattleResultBlock->phase = 2;
        break;
    case 2:
        keyGuideClearEntries();
        keyGuideAddEntry(0x40, messageTextGet(0xA0));
        keyGuideAddEntry(0x20, messageTextGet(0x9F));
        keyGuideCommit();
        break;
    }
}

/* Returns 1 when no entry has a pending level, a fading message or a level timer left, 0 otherwise. */
s32 battleResultIsIdle(void) {
    extern BattleResultBlock *gBattleResultBlock;
    s32 slot;
    s32 entryCount;

    entryCount = gBattleResultBlock->entryCount;
    for (slot = 0; slot < entryCount; slot++) {
        if (gBattleResultBlock->pendingLevels[slot] > 0 || gBattleResultBlock->messageFade[slot] >= 2 ||
            gBattleResultBlock->levelTimer[slot] > 0) {
            return 0;
        }
    }
    return 1;
}

u8 *groupEntryApply(s32 entryId, s32 step);

/* Steps the pending level of one slot down. In mode 0 it stops at the first step that has a message text: it shows
 * that text (fade 0x80) and returns 1. Returns 0 when the level reaches zero without a message. */
s32 entryLevelStep(s32 slot, s32 mode) {
    extern BattleResultBlock *gBattleResultBlock;
    s32 entryId = gBattleResultBlock->entryId[slot];
    BattleStats *entry = unitGetValueById(entryId);
    u8 *stepText;

    while (gBattleResultBlock->pendingLevels[slot] != 0) {
        gBattleResultBlock->pendingLevels[slot]--;
        stepText = groupEntryApply(entryId, entry->expLevel - gBattleResultBlock->pendingLevels[slot]);
        if (mode == 0 && stepText != 0 && stepText[0] != 0) {
            gBattleResultBlock->messageFade[slot] = 0x80;
            gBattleResultBlock->message[slot] = stepText;
            gBattleResultBlock->levelTimer[slot] = 0;
            gBattleResultBlock->pollCountdown = 0x20;
            return 1;
        }
    }
    return 0;
}

/* Drains the pending levels of every entry without starting a message (entryLevelStep with mode 1). */
void entryLevelStepAll(void) {
    extern BattleResultBlock *gBattleResultBlock;
    s32 messageSlot;
    s32 messageSlotTotal;

    messageSlotTotal = gBattleResultBlock->entryCount;
    for (messageSlot = 0; messageSlot < messageSlotTotal; messageSlot++) {
        entryLevelStep(messageSlot, 1);
    }
}

/* Starts the next pending message: the first entry with no fade and no level timer left that entryLevelStep accepts. */
void entryMessageStartNext(void) {
    extern BattleResultBlock *gBattleResultBlock;
    s32 messageSlot;
    s32 messageSlotTotal;

    messageSlotTotal = gBattleResultBlock->entryCount;
    for (messageSlot = 0; messageSlot < messageSlotTotal; messageSlot++) {
        if (gBattleResultBlock->pendingLevels[messageSlot] && !gBattleResultBlock->messageFade[messageSlot] &&
            !gBattleResultBlock->levelTimer[messageSlot] && entryLevelStep(messageSlot, 0)) {
            break;
        }
    }
}

/* Fades every shown message by fadeStep and closes the ones that reach zero. Starts the next pending message when
 * the poll countdown runs out; plays voice 0x1E when a message fades below 0x70. */
void entryMessageFade(s32 fadeStep) {
    extern BattleResultBlock *gBattleResultBlock;
    s32 messageSlot;
    s32 previousFade;
    s32 thresholdCrossed;
    s32 messageSlotTotal;

    messageSlotTotal = gBattleResultBlock->entryCount;
    if (gBattleResultBlock->pollCountdown <= 0 || --gBattleResultBlock->pollCountdown <= 0) {
        entryMessageStartNext();
    }
    thresholdCrossed = 0;
    for (messageSlot = 0; messageSlot < messageSlotTotal; messageSlot++) {
        previousFade = gBattleResultBlock->messageFade[messageSlot];
        if (previousFade != 0) {
            gBattleResultBlock->messageFade[messageSlot] = previousFade - fadeStep;
            if (gBattleResultBlock->messageFade[messageSlot] <= 0) {
                gBattleResultBlock->messageFade[messageSlot] = 0;
                entryLevelStep(messageSlot, 0);
            }
            if (previousFade >= 0x70 && gBattleResultBlock->messageFade[messageSlot] < 0x70) {
                thresholdCrossed = 1;
            }
        }
    }
    if (thresholdCrossed) {
        seVoiceStartDefault(0x1E);
    }
}

/* Clears the level timer and message fade of every entry, then calls entryLevelStep with mode 0 on each. */
void entryMessageReset(void) {
    extern BattleResultBlock *gBattleResultBlock;
    s32 messageSlot;
    s32 messageSlotTotal;

    messageSlotTotal = gBattleResultBlock->entryCount;
    for (messageSlot = 0; messageSlot < messageSlotTotal; messageSlot++) {
        gBattleResultBlock->levelTimer[messageSlot] = 0;
        gBattleResultBlock->messageFade[messageSlot] = 0;
        entryLevelStep(messageSlot, 0);
    }
}

s32 menuPulseCounterGet(void);
s32 menuPadConfirmPressed(void);
s32 menuPadCancelPressed(void);

extern s8 gVsyncsPerFrame;

/* Modes of gBattleResultBlock.block->mode: the pay-out of experience and skill points (EXP_SKILL), of their bonus parts
 * (BONUS) and of the money (MONEY), the decay of the spent amount (SPENT_DECAY) and the closing hold (HOLD). Phases of block->phase: wait for the status header, drain, finish. */
enum ResultPayoutMode {
    RESULT_PAYOUT_MODE_EXP_SKILL = 0,
    RESULT_PAYOUT_MODE_HOLD = 1,
    RESULT_PAYOUT_MODE_MONEY = 2,
    RESULT_PAYOUT_MODE_BONUS = 3,
    RESULT_PAYOUT_MODE_SPENT_DECAY = 4
};

enum ResultPayoutPhase {
    RESULT_PAYOUT_PHASE_WAIT = 0,
    RESULT_PAYOUT_PHASE_DRAIN = 1,
    RESULT_PAYOUT_PHASE_FINISH = 2
};

/* Per-frame update of the result block gBattleResultBlock.block: fades the font alphas, then runs the mode machine
 * (RESULT_PAYOUT_MODE_*) and its phases (RESULT_PAYOUT_PHASE_*). */
void battleResultUpdate(void) {
    extern BattleResultBlockHandle gBattleResultBlock;
    extern s8 gVsyncsPerFrame;
    s32 fontAlphaStep;

    fontAlphaStep = gVsyncsPerFrame << 4;
    keyGuideUpdate();
    if ((s8) gBattleResultBlock.block->fontAlpha[3] >= 0) {
        gBattleResultBlock.block->fontAlpha[3] += fontAlphaStep;
    }
    if (gBattleResultBlock.block->finishDelay != 0) {
        gBattleResultBlock.block->finishDelay -= 1;
        return;
    }
    switch (gBattleResultBlock.block->mode) {
    case RESULT_PAYOUT_MODE_EXP_SKILL:
        if ((s8) gBattleResultBlock.block->fontAlpha[0] >= 0) {
            gBattleResultBlock.block->fontAlpha[0] += fontAlphaStep;
        }
        if (gBattleResultBlock.block->fontAlpha[1] != 0) {
            gBattleResultBlock.block->fontAlpha[1] -= fontAlphaStep;
        }
        if (gBattleResultBlock.block->fontAlpha[2] != 0) {
            gBattleResultBlock.block->fontAlpha[2] -= fontAlphaStep;
        }
        if (gBattleResultBlock.block->scene->bonusExp > 0 || gBattleResultBlock.block->scene->bonusSkillPoints > 0) {
            gBattleResultBlock.block->mode = RESULT_PAYOUT_MODE_BONUS;
            return;
        }
        switch (gBattleResultBlock.block->phase) {
        case RESULT_PAYOUT_PHASE_DRAIN:
            battleResultPayAmounts(1);
            if (menuPadStatusGet()->held & 0x20) {
                battleResultPayAmounts(gBattleResultBlock.block->drainStep + 1);
                if ((menuPulseCounterGet() & 1) == 0) {
                    seVoiceStartDefault(10);
                }
            } else if ((menuPulseCounterGet() & 3) == 0) {
                seVoiceStartDefault(10);
            }
            if (gBattleResultBlock.block->scene->exp == 0 && gBattleResultBlock.block->scene->skillPoints == 0) {
                gBattleResultBlock.block->counter = 0;
                gBattleResultBlock.block->phase = RESULT_PAYOUT_PHASE_FINISH;
                keyGuideClearEntries();
                keyGuideAddEntry(64, messageTextGet(159));
                keyGuideAddEntry(32, 0);
                keyGuideCommit();
            }
            break;
        case RESULT_PAYOUT_PHASE_WAIT:
            if (gBattleResultBlock.block->scene->exp != 0 || gBattleResultBlock.block->scene->skillPoints != 0) {
                s32 advancedCounter = gBattleResultBlock.block->counter + 1;
                gBattleResultBlock.block->counter = advancedCounter;
                if ((u16) advancedCounter >= 301 || menuPadConfirmPressed()) {
                    gBattleResultBlock.block->counter = 0;
                    gBattleResultBlock.block->drainStep = gBattleResultBlock.block->scene->exp >> 5;
                    gBattleResultBlock.block->phase = RESULT_PAYOUT_PHASE_DRAIN;
                }
            } else {
                gBattleResultBlock.block->counter = 0;
                gBattleResultBlock.block->phase = RESULT_PAYOUT_PHASE_FINISH;
                keyGuideClearEntries();
                keyGuideAddEntry(64, messageTextGet(159));
                keyGuideAddEntry(32, 0);
                keyGuideCommit();
            }
            break;
        case RESULT_PAYOUT_PHASE_FINISH:
            entryMessageFade(1);
            if (menuPadConfirmPressed() || menuPadCancelPressed()) {
                if (battleResultIsIdle()) {
                    seVoiceStartDefault(2);
                    battleResultSetMode(2);
                } else {
                    entryMessageReset();
                }
            }
            break;
        }
        if (!menuPadCancelPressed()) {
            return;
        }
        if (gBattleResultBlock.block->phase != RESULT_PAYOUT_PHASE_FINISH) {
            seVoiceStartDefault(7);
            if (battleResultPayAmounts(0xFFFFFFF)) {
                gBattleResultBlock.block->finishDelay = 20;
            }
            entryLevelStepAll();
            battleResultSetMode(2);
            break;
        }
        return;
    case RESULT_PAYOUT_MODE_BONUS:
        if ((s8) gBattleResultBlock.block->fontAlpha[0] >= 0) {
            gBattleResultBlock.block->fontAlpha[0] += fontAlphaStep;
        }
        if (gBattleResultBlock.block->fontAlpha[1] != 0) {
            gBattleResultBlock.block->fontAlpha[1] -= fontAlphaStep;
        }
        if (gBattleResultBlock.block->fontAlpha[2] != 0) {
            gBattleResultBlock.block->fontAlpha[2] -= fontAlphaStep;
        }
        switch (gBattleResultBlock.block->phase) {
        case RESULT_PAYOUT_PHASE_DRAIN:
            battleResultBonusDecay();
            if (menuPadStatusGet()->held & 0x20) {
                battleResultBonusDecay();
                if ((menuPulseCounterGet() & 1) == 0) {
                    seVoiceStartDefault(10);
                }
            } else if ((menuPulseCounterGet() & 3) == 0) {
                seVoiceStartDefault(10);
            }
            if (gBattleResultBlock.block->scene->bonusExp == 0 &&
                gBattleResultBlock.block->scene->bonusSkillPoints == 0) {
                gBattleResultBlock.block->counter = 0;
                gBattleResultBlock.block->gaugeValue = 0;
                gBattleResultBlock.block->phase = RESULT_PAYOUT_PHASE_FINISH;
                seVoiceStartDefault(30);
            }
            break;
        case RESULT_PAYOUT_PHASE_WAIT: {
            s32 advancedCounter = gBattleResultBlock.block->counter + 1;
            gBattleResultBlock.block->counter = advancedCounter;
            if ((u16) advancedCounter >= 301 || menuPadConfirmPressed()) {
                gBattleResultBlock.block->counter = 0;
                gBattleResultBlock.block->phase = RESULT_PAYOUT_PHASE_DRAIN;
            }
            break;
        }
        case RESULT_PAYOUT_PHASE_FINISH: {
            if (gBattleResultBlock.block->gaugeValue < 256) {
                gBattleResultBlock.block->gaugeValue = gBattleResultBlock.block->gaugeValue + 16;
            } else if (gBattleResultBlock.block->gaugeValue < 384) {
                gBattleResultBlock.block->gaugeValue = gBattleResultBlock.block->gaugeValue + 4;
            }
            if (gBattleResultBlock.block->gaugeValue >= 384) {
                gBattleResultBlock.block->gaugeValue = 384;
                battleResultSetMode(0);
            }
            if (menuPadConfirmPressed()) {
                gBattleResultBlock.block->gaugeValue = 384;
                gBattleResultBlock.block->mode = RESULT_PAYOUT_MODE_EXP_SKILL;
                gBattleResultBlock.block->counter = 0;
                gBattleResultBlock.block->drainStep = gBattleResultBlock.block->scene->exp >> 5;
                gBattleResultBlock.block->phase = RESULT_PAYOUT_PHASE_DRAIN;
            }
            break;
        }
        }
        if (!menuPadCancelPressed()) {
            return;
        }
        seVoiceStartDefault(7);
        gBattleResultBlock.block->scene->bonusExp = 0;
        gBattleResultBlock.block->scene->bonusSkillPoints = 0;
        gBattleResultBlock.block->reserveBonusExp = 0;
        gBattleResultBlock.block->reserveBonusSkillPoints = 0;
        if (battleResultPayAmounts(0xFFFFFFF)) {
            gBattleResultBlock.block->finishDelay = 20;
        }
        entryLevelStepAll();
        battleResultSetMode(2);
        break;
    case RESULT_PAYOUT_MODE_HOLD:
        if ((s8) gBattleResultBlock.block->fontAlpha[1] >= 0) {
            gBattleResultBlock.block->fontAlpha[1] += fontAlphaStep;
        }
        if (gBattleResultBlock.block->fontAlpha[0] != 0) {
            gBattleResultBlock.block->fontAlpha[0] -= fontAlphaStep;
        }
        if (gBattleResultBlock.block->fontAlpha[2] != 0) {
            gBattleResultBlock.block->fontAlpha[2] -= fontAlphaStep;
        }
        if (gBattleResultBlock.block->phase == RESULT_PAYOUT_PHASE_FINISH) {
            s32 advancedCounter = gBattleResultBlock.block->counter + 1;
            gBattleResultBlock.block->counter = advancedCounter;
            if ((u16) advancedCounter >= 301 || menuPadConfirmPressed()) {
                seVoiceStartDefault(2);
                battleResultSetMode(0);
            }
        }
        if (!menuPadCancelPressed()) {
            return;
        }
        seVoiceStartDefault(7);
        battleResultSetMode(0);
        break;
    case RESULT_PAYOUT_MODE_MONEY:
        if ((s8) gBattleResultBlock.block->fontAlpha[2] >= 0) {
            gBattleResultBlock.block->fontAlpha[2] += fontAlphaStep;
        }
        if (gBattleResultBlock.block->fontAlpha[0] != 0) {
            gBattleResultBlock.block->fontAlpha[0] -= fontAlphaStep;
        }
        if (gBattleResultBlock.block->fontAlpha[1] != 0) {
            gBattleResultBlock.block->fontAlpha[1] -= fontAlphaStep;
        }
        if (gBattleResultBlock.block->scene->bonusMoney > 0) {
            gBattleResultBlock.block->mode = RESULT_PAYOUT_MODE_SPENT_DECAY;
            return;
        }
        switch (gBattleResultBlock.block->phase) {
        case RESULT_PAYOUT_PHASE_DRAIN:
            battleResultMoneyConsume(1);
            if (menuPadStatusGet()->held & 0x20) {
                battleResultMoneyConsume(gBattleResultBlock.block->drainStep + 1);
                if ((menuPulseCounterGet() & 1) == 0) {
                    seVoiceStartDefault(10);
                }
            } else if ((menuPulseCounterGet() & 3) == 0) {
                seVoiceStartDefault(10);
            }
            if (gBattleResultBlock.block->scene->money == 0) {
                gBattleResultBlock.block->counter = 0;
                gBattleResultBlock.block->phase = RESULT_PAYOUT_PHASE_FINISH;
                keyGuideClearEntries();
                keyGuideAddEntry(64, messageTextGet(160));
                keyGuideAddEntry(32, 0);
                keyGuideCommit();
            }
            break;
        case RESULT_PAYOUT_PHASE_WAIT:
            if (gBattleResultBlock.block->scene->money == 0) {
                gBattleResultBlock.block->counter = 0;
                gBattleResultBlock.block->phase = RESULT_PAYOUT_PHASE_FINISH;
                keyGuideClearEntries();
                keyGuideAddEntry(64, messageTextGet(160));
                keyGuideAddEntry(32, 0);
                keyGuideCommit();
            } else {
                s32 advancedCounter = gBattleResultBlock.block->counter + 1;
                gBattleResultBlock.block->counter = advancedCounter;
                if ((u16) advancedCounter >= 301 || menuPadConfirmPressed()) {
                    gBattleResultBlock.block->counter = 0;
                    gBattleResultBlock.block->drainStep = (s32) gBattleResultBlock.block->scene->money >> 5;
                    gBattleResultBlock.block->phase = RESULT_PAYOUT_PHASE_DRAIN;
                }
            }
            break;
        case RESULT_PAYOUT_PHASE_FINISH:
            if (menuPadConfirmPressed()) {
                seVoiceStartDefault(2);
                gBattleResultBlock.block->finished = 1;
            }
            break;
        }
        if (!menuPadCancelPressed()) {
            return;
        }
        seVoiceStartDefault(7);
        battleResultMoneyConsume(0xFFFFFFF);
        gBattleResultBlock.block->finished = 1;
        break;
    case RESULT_PAYOUT_MODE_SPENT_DECAY:
        if ((s8) gBattleResultBlock.block->fontAlpha[2] >= 0) {
            gBattleResultBlock.block->fontAlpha[2] += fontAlphaStep;
        }
        if (gBattleResultBlock.block->fontAlpha[0] != 0) {
            gBattleResultBlock.block->fontAlpha[0] -= fontAlphaStep;
        }
        if (gBattleResultBlock.block->fontAlpha[1] != 0) {
            gBattleResultBlock.block->fontAlpha[1] -= fontAlphaStep;
        }
        switch (gBattleResultBlock.block->phase) {
        case RESULT_PAYOUT_PHASE_DRAIN:
            gBattleResultBlock.block->scene->bonusMoney =
                (s32) ((f32) gBattleResultBlock.block->scene->bonusMoney * 0.85f);
            if (menuPadStatusGet()->held & 0x20) {
                gBattleResultBlock.block->scene->bonusMoney =
                    (s32) ((f32) gBattleResultBlock.block->scene->bonusMoney * 0.85f);
                if ((menuPulseCounterGet() & 1) == 0) {
                    seVoiceStartDefault(10);
                }
            } else if ((menuPulseCounterGet() & 3) == 0) {
                seVoiceStartDefault(10);
            }
            if (gBattleResultBlock.block->scene->bonusMoney == 0) {
                gBattleResultBlock.block->counter = 0;
                gBattleResultBlock.block->fadeValue = 0;
                gBattleResultBlock.block->phase = RESULT_PAYOUT_PHASE_FINISH;
                seVoiceStartDefault(30);
            }
            break;
        case RESULT_PAYOUT_PHASE_WAIT: {
            s32 advancedCounter = gBattleResultBlock.block->counter + 1;
            gBattleResultBlock.block->counter = advancedCounter;
            if ((u16) advancedCounter >= 301 || menuPadConfirmPressed()) {
                gBattleResultBlock.block->counter = 0;
                gBattleResultBlock.block->phase = RESULT_PAYOUT_PHASE_DRAIN;
            }
            break;
        }
        case RESULT_PAYOUT_PHASE_FINISH: {
            if (gBattleResultBlock.block->fadeValue < 256) {
                gBattleResultBlock.block->fadeValue = gBattleResultBlock.block->fadeValue + 16;
            } else if (gBattleResultBlock.block->fadeValue < 384) {
                gBattleResultBlock.block->fadeValue = gBattleResultBlock.block->fadeValue + 4;
            }
            if (gBattleResultBlock.block->fadeValue >= 384) {
                gBattleResultBlock.block->fadeValue = 384;
                battleResultSetMode(2);
            }
            if (menuPadConfirmPressed()) {
                gBattleResultBlock.block->fadeValue = 384;
                gBattleResultBlock.block->mode = RESULT_PAYOUT_MODE_MONEY;
                gBattleResultBlock.block->counter = 0;
                gBattleResultBlock.block->drainStep = (s32) gBattleResultBlock.block->scene->money >> 5;
                gBattleResultBlock.block->phase = RESULT_PAYOUT_PHASE_DRAIN;
            }
            break;
        }
        }
        if (!menuPadCancelPressed()) {
            return;
        }
        seVoiceStartDefault(7);
        gBattleResultBlock.block->scene->bonusMoney = 0;
        battleResultMoneyConsume(0xFFFFFFF);
        gBattleResultBlock.block->finished = 1;
        break;
    default:
        return;
    }
}

s32 battleResultRunAfterIdle(s32 value);
s32 memPoolInit();
s32 memPoolReset();

/* Runs battleResultRunAfterIdle once (guarded by gVsyncsPerFrame and the resume action of gBattleRequest != 2). */
s32 battleResultRunOnce(s32 runArgument) {
    extern s32 battleResultRunAfterIdle();
    s32 runOutcome;
    s32 blockRunOutcome;
    s8 savedRunGuard;

    runOutcome = 0;
    savedRunGuard = gVsyncsPerFrame;
    if (gBattleRequest.resumeAction != 2) {
        gVsyncsPerFrame = 1;
        memPoolInit(0x980000, 0x10000);
        blockRunOutcome = battleResultRunAfterIdle(runArgument);
        memPoolReset();
        gVsyncsPerFrame = savedRunGuard;
        runOutcome = blockRunOutcome;
    }
    return runOutcome;
}

s32 battleResultBlockCreate(s32 flags);
void battleResultBlockDestroy(void);
s32 battleResultRun(s32 flags);
s32 completionFlagsAny();

/* Creates the state block, runs battleResultRun on it once the queue of completionFlagsAny is empty, then releases the
 * block. Returns 0 when the block could not be created. */
s32 battleResultRunAfterIdle(s32 runArgument) {
    extern s32 battleResultBlockCreate();
    s32 runOutcome;
    s32 blockOutcome;

    blockOutcome = battleResultBlockCreate();
    if (blockOutcome != 0) {
        while (completionFlagsAny() != 0) {
            menuFrameStep();
        }
        runOutcome = battleResultRun(runArgument);
        battleResultBlockDestroy();
        blockOutcome = runOutcome;
    }
    return blockOutcome;
}

/* Counts each dropped item of the scene (category and item, both non-zero) into the block's record list, capped at 99 per
 * record, then passes each record to itemCountSet with its amount (inventoryCountGet plus the count). */
void battleResultItemsTally(void) {
    extern BattleResultBlock *gBattleResultBlock;
    s32 recordIndex;
    s32 recordNumber;
    s32 category;
    s32 recordItemId;
    s32 found;
    s32 amount;

    for (recordIndex = 0; recordIndex < gBattleResultBlock->scene->recordCount; recordIndex++) {
        category = gBattleResultBlock->scene->recordCategory[recordIndex];
        recordItemId = gBattleResultBlock->scene->recordItem[recordIndex];
        if (category != 0 && recordItemId != 0) {
            category--;
            found = 0;
            for (recordNumber = 0; recordNumber < gBattleResultBlock->recordCount; recordNumber++) {
                if (gBattleResultBlock->recordCategory[recordNumber] == category &&
                    gBattleResultBlock->recordItem[recordNumber] == recordItemId) {
                    gBattleResultBlock->recordAmount[recordNumber]++;
                    found = 1;
                    break;
                }
            }
            if (found == 0) {
                gBattleResultBlock->recordCategory[gBattleResultBlock->recordCount] = category;
                gBattleResultBlock->recordItem[gBattleResultBlock->recordCount] = recordItemId;
                gBattleResultBlock->recordAmount[gBattleResultBlock->recordCount]++;
                gBattleResultBlock->recordCount++;
            }
        }
    }

    for (recordIndex = 0; recordIndex < gBattleResultBlock->recordCount; recordIndex++) {
        if (gBattleResultBlock->recordItem[recordIndex] != 0) {
            amount = inventoryCountGet(gBattleResultBlock->recordCategory[recordIndex],
                                       gBattleResultBlock->recordItem[recordIndex]) +
                     gBattleResultBlock->recordAmount[recordIndex];
            amount = (amount < 100) ? amount : 99;
            itemCountSet(gBattleResultBlock->recordCategory[recordIndex], gBattleResultBlock->recordItem[recordIndex],
                         amount);
        }
    }
}


/* For each entry: takes the scene amounts (active entries) or the reserve amounts (later entries) through
 * expAdd (experience) and skillPointsAdd (skill points), then shows one message step for each step taken, from the entry's last step on.
 * Returns inventoryMoneyAdd of the money of the scene. */
s32 battleResultLevelsApplyAll(void) {
    extern BattleResultBlock *gBattleResultBlock;
    s32 entryIndex;
    s32 entryCount;
    s32 stepsTaken;
    s32 entryId;
    s32 nextStepNumber;

    entryCount = gBattleResultBlock->entryCount;
    entryIndex = 0;
    if (entryCount > 0) {
        do {
            entryId = gBattleResultBlock->entryId[entryIndex];
            nextStepNumber = unitGetValueById(entryId)->expLevel;
            if (entryIndex < gBattleResultBlock->activeEntryCount) {
                stepsTaken = expAdd(entryId, gBattleResultBlock->scene->exp);
                skillPointsAdd(entryId, gBattleResultBlock->scene->skillPoints);
            } else {
                stepsTaken = expAdd(entryId, gBattleResultBlock->reserveExp);
                skillPointsAdd(entryId, gBattleResultBlock->reserveSkillPoints);
            }
            if (stepsTaken > 0) {
                nextStepNumber++;
                do {
                    groupEntryApply(entryId, nextStepNumber);
                    nextStepNumber++;
                    stepsTaken--;
                } while (stepsTaken != 0);
            }
            entryIndex++;
        } while (entryIndex < entryCount);
    }
    return inventoryMoneyAdd(gBattleResultBlock->scene->money);
}

u32 roboBattleFrameCountGet(void);
s32 battleSceneFrameCountGet(void);
BattleSceneState *battleSpoilsGet(void);
s32 menuPadSoftReset(void);
void gameAbortRequest(void);
void menuTransitionBegin(s32 frames);

void menuTransitionEnd(void);
void filterGlobalFadeAwayStart(void *command);

/* True once the result block is marked finished (battleResultRun ends its frame loop on it). */
static inline s32 isFinished(void) {
    extern BattleResultBlock *gBattleResultBlock;

    return gBattleResultBlock->finished;
}

/* Fills the state block from the battle roster (roster 1 when flags bit 0 is set, roster 0 otherwise), sets the
 * time and the reserve amounts, then runs the frame loop until the block is finished. With flags bit 2 it runs
 * battleResultLevelsApplyAll instead and returns 0. */
s32 battleResultRun(s32 flags) {
    extern BattleResultBlock *gBattleResultBlock;
    s32 rosterIndex;
    s32 storedCount;
    s32 k;
    s32 resolvedEntryId;
    s32 sceneCmd[5];
    BattleSceneState *scene;

    gBattleResultBlock->scene = battleSpoilsGet();
    if (flags & 1) {
        gBattleResultBlock->totalSeconds = roboBattleFrameCountGet() / 30;
        gBattleResultBlock->entryCount = battleRosterEntryIdCountGet(1);
        gBattleResultBlock->activeEntryCount = battleRosterEntryIdCountGet(0);
        storedCount = 0;
        rosterIndex = 0;
        if (gBattleResultBlock->entryCount > 0) {
            rosterIndex = 0;
            while (rosterIndex < gBattleResultBlock->entryCount) {
                if (rosterIndex == 3) {
                    gBattleResultBlock->activeEntryCount = storedCount;
                }
                for (k = 0; k < 2; k++) {
                    resolvedEntryId = battleRosterLinkedEntryIdGet(battleRosterEntryIdGet(rosterIndex, 1), k);
                    if (resolvedEntryId != 0) {
                        gBattleResultBlock->entryId[storedCount] = resolvedEntryId;
                        storedCount++;
                    }
                }
                rosterIndex++;
            }
        }
        gBattleResultBlock->entryCount = storedCount;
    } else {
        gBattleResultBlock->totalSeconds = battleSceneFrameCountGet() / 30;
        rosterIndex = 0;
        gBattleResultBlock->entryCount = battleRosterEntryIdCountGet(0);
        if (gBattleResultBlock->entryCount > 0) {
            for (rosterIndex = 0; rosterIndex < gBattleResultBlock->entryCount; rosterIndex++) {
                gBattleResultBlock->entryId[rosterIndex] = battleRosterEntryIdGet(rosterIndex, 0);
            }
        }
        gBattleResultBlock->activeEntryCount = 3;
    }

    memset(sceneCmd, 0, 20);
    sceneCmd[4] = 128;
    filterGlobalFadeAwayStart(sceneCmd);
    scene = gBattleResultBlock->scene;
    gBattleResultBlock->reserveExp = scene->exp * 80 / 100;
    gBattleResultBlock->reserveSkillPoints = scene->skillPoints * 80 / 100;
    gBattleResultBlock->reserveBonusExp = scene->bonusExp * 80 / 100;
    gBattleResultBlock->reserveBonusSkillPoints = scene->bonusSkillPoints * 80 / 100;
    battleResultItemsTally();

    if (flags & 4) {
        battleResultLevelsApplyAll();
        return 0;
    }
    do {
        battleResultUpdate();
        if (menuPadSoftReset()) {
            gameAbortRequest();
            gBattleResultBlock->finished = 1;
        }
        if (isFinished()) {
            menuTransitionBegin(30);
        }
        menuDrawListAdd(battleResultDrawPage);
        ((void (*)()) menuFrameStep)();
    } while (!isFinished());
    menuTransitionEnd();
    return 0;
}

BattleResultBlock *gBattleResultBlock = 0;
