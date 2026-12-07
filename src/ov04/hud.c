/*
 * OV04 original TU 8: 0x00a98450..0x00a9a2a0 (26 functions)
 */
#include "common.h"
#include "gs.h"
#include "main/xgl_2.h"
#include "main/cur_matrix_asm.h"
#include "ov04/board.h"
#include "ov04/placed_record.h"
#include "ov04/get.h"
#include "ov04/libc.h"
#include "ov04/hud.h"
#include "ov04/minigame_main.h"
#include "ov04/actor.h"
#include "main/pxy_packet_state.h"
#include "ov04/main_calls.h"

/* Text placement: the width of the record coordinate space (text centres on it), and the default-position sentinels
   of the text table (below TEXT_DEFAULT_POSITION_MIN there is no default position). */
#define RECORD_SPACE_WIDTH 512
#define TEXT_DEFAULT_POSITION_MIN -1022
#define TEXT_DEFAULT_POSITION_CENTRED -2048

/* Glyph kinds of the text records. Set 0 holds digits 0..9 from GLYPH_KIND_DIGIT_ZERO_SET0; set 1 holds digits from
   GLYPH_KIND_DIGIT_ZERO_SET1. A letter is its ASCII code minus GLYPH_LETTER_ASCII_OFFSET. */
#define GLYPH_KIND_DIGIT_ZERO_SET0 36
#define GLYPH_KIND_DIGIT_ZERO_SET1 55
#define GLYPH_LETTER_ASCII_OFFSET 55
#define GLYPH_KIND_COLON_SET0 48
#define GLYPH_KIND_COLON_SET1 65
#define GLYPH_KIND_MINUS 46
#define GLYPH_KIND_SLASH 47
#define GLYPH_KIND_PERIOD 49
#define GLYPH_KIND_EXCLAMATION 50
#define GLYPH_KIND_QUESTION 51
#define GLYPH_KIND_LEFT_PAREN 52
#define GLYPH_KIND_RIGHT_PAREN 53
#define GLYPH_KIND_GREATER 54
#define GLYPH_KIND_PLUS 66
#define GLYPH_KIND_ASTERISK 72

/* Placed records of the HUD: the counter line "stock>progress/quota" (107 and up), the progress digits in it
   (110..113), and the timer line "* MM:SS:HH" from record 117. */
#define RECORD_STOCK_TENS 107
#define RECORD_STOCK_ONES 108
#define RECORD_PROGRESS_THOUSANDS 110
#define RECORD_PROGRESS_HUNDREDS 111
#define RECORD_PROGRESS_TENS 112
#define RECORD_PROGRESS_ONES 113
#define PROGRESS_DIGIT_COUNT 4
#define RECORD_TIMER_TEXT 117
#define RECORD_TIMER_MINUTES_TENS 118
#define RECORD_TIMER_MINUTES_ONES 119
#define RECORD_TIMER_SECONDS_TENS 121
#define RECORD_TIMER_SECONDS_ONES 122
#define RECORD_TIMER_HUNDREDTHS_TENS 124
#define RECORD_TIMER_HUNDREDTHS_ONES 125

/* Combo texts: the count record of combo slot 0 (slot = count, up to COMBO_SLOT_LAST), the message record, and the
   bonus "+NN" record. */
#define RECORD_COMBO_COUNT_BASE 84
#define RECORD_COMBO_MESSAGE 91
#define RECORD_COMBO_BONUS_TEXT 102
#define COMBO_MIN_COUNT 2
#define COMBO_SLOT_COUNT 10
#define COMBO_SLOT_LAST 9
#define COMBO_BONUS_TEXT_SIZE 4
#define COMBO_LINE_SPACING 38

/* Text entries of the combo messages (combo count N -> TEXT_COMBO_MESSAGE_N) and of the progress milestones. */
#define TEXT_COMBO_MESSAGE_2 0x382
#define TEXT_COMBO_MESSAGE_3 0x383
#define TEXT_COMBO_MESSAGE_4 0x384
#define TEXT_COMBO_MESSAGE_5 0x385
#define TEXT_COMBO_MESSAGE_6 0x386
#define TEXT_COMBO_MESSAGE_7 0x387
#define TEXT_COMBO_MESSAGE_8 0x388
#define TEXT_PROGRESS_MILESTONE_100 0x23E
#define TEXT_PROGRESS_MILESTONE_200 0x23F
#define TEXT_PROGRESS_MILESTONE_300 0x240
#define TEXT_PROGRESS_MILESTONE_400 0x241
#define TEXT_PROGRESS_MILESTONE_500 0x242
#define TEXT_PROGRESS_MILESTONE_600 0x243
#define TEXT_PROGRESS_MILESTONE_700 0x244
#define TEXT_PROGRESS_MILESTONE_800 0x245
#define TEXT_PROGRESS_MILESTONE_900 0x246
#define TEXT_PROGRESS_MILESTONE_1000 0x247
#define TEXT_PROGRESS_MILESTONE_3000 0x248
#define TEXT_PROGRESS_MILESTONE_5000 0x249
#define TEXT_PROGRESS_MILESTONE_9999 0x24A

/* Play timer: 30 frames per second, 60 seconds per minute. */
#define TIMER_FRAMES_PER_SECOND 30
#define TIMER_FRAMES_PER_MINUTE 1800

/* Background grid: 22x22 cells (rows and columns 0..21), the interior loops stop at BACKGROUND_GRID_LAST. */
#define BACKGROUND_GRID_SIZE 22
#define BACKGROUND_GRID_LAST 21
#define BACKGROUND_DELAY_MAX 59
#define BACKGROUND_IMPULSE_KERNEL_SIZE 5
#define BACKGROUND_IMPULSE_RADIUS 2

/* World lines: a 16-byte mask and shift, and the range of addresses accepted for line starts. */
#define QUADWORD_BYTE_MASK 0xF
#define QUADWORD_SHIFT 4
#define WORLD_LINE_START_MIN 0x100000
#define WORLD_LINE_START_END 0x1FB0000
#define WORLD_LINE_START_LAST 0x1FAFFFF

/* Clears the 126 placed records of gPlacedRecordTable: kind -1 (no sprite), position 0, depth 0, fadeFrames -1. */
void initPlacedRecordTable(void)
{
    s32 recordNumber;

    for (recordNumber = 0; recordNumber < PLACED_RECORD_COUNT; recordNumber++) {
        gPlacedRecordTable[recordNumber].kind = -1;
        gPlacedRecordTable[recordNumber].currentX = gPlacedRecordTable[recordNumber].currentY = 0.0f;
        gPlacedRecordTable[recordNumber].depth = 0;
        gPlacedRecordTable[recordNumber].fadeFrames = -1;
    }
}

/* Sets up placed record `recordNumber` as a sprite of `kind` at (x, y): uniform scale, colour 128 fading at speed 1,
   no fade-out, alive for `lifetime` frames. */
void placedRecordSetup(s16 recordNumber, s16 spriteKind, s16 x, s16 y, f32 scale, u8 alpha, s16 lifetime)
{
    PlacedRecord *placedRecord = &gPlacedRecordTable[recordNumber];

    placedRecord->kind = spriteKind;
    placedRecord->targetX = x;
    placedRecord->targetY = y;
    placedRecord->currentX = x;
    placedRecord->currentY = y;
    placedRecord->speedX = 2.0f;
    placedRecord->speedY = 2.0f;
    placedRecord->alpha = placedRecord->targetAlpha = alpha;
    placedRecord->alphaSpeed = 2.0f;
    placedRecord->targetPulseScale = scale;
    placedRecord->pulseScale = scale;
    placedRecord->pulseScaleSpeed = 2.0f;
    placedRecord->color.vector.x = placedRecord->color.vector.y = placedRecord->color.vector.z = placedRecord->color.vector.w = 128.0f;
    placedRecord->targetColor.vector.x = placedRecord->targetColor.vector.y = placedRecord->targetColor.vector.z
        = placedRecord->targetColor.vector.w = 128.0f;
    placedRecord->colorSpeed.vector.x = placedRecord->colorSpeed.vector.y = placedRecord->colorSpeed.vector.z
        = placedRecord->colorSpeed.vector.w = 1.0f;
    placedRecord->fadeFrames = -1;
    placedRecord->lifetime = lifetime;
    placedRecord->depth = 0;
}

/* Sets the target position of placed record `recordNumber` and the speeds at which it approaches it. */
void placedRecordSetTarget(s16 recordNumber, s16 targetX, s16 targetY, f32 speedX, f32 speedY)
{
    PlacedRecord *placedRecord;

    placedRecord = &gPlacedRecordTable[recordNumber];
    placedRecord->targetX = targetX;
    placedRecord->targetY = targetY;
    placedRecord->speedX = speedX;
    placedRecord->speedY = speedY;
}

/* Sets the target pulse scale of placed record `recordNumber` and its approach speed. */
void placedRecordSetScale(s16 recordNumber, f32 targetScale, f32 speed)
{
    PlacedRecord *placedRecord;

    placedRecord = &gPlacedRecordTable[recordNumber];
    placedRecord->targetPulseScale = targetScale;
    placedRecord->pulseScaleSpeed = speed;
}

/* Sets the target alpha of placed record `recordNumber` and its approach speed. */
void placedRecordSetAlpha(s16 recordNumber, f32 targetAlpha, f32 speed)
{
    PlacedRecord *placedRecord;

    placedRecord = &gPlacedRecordTable[recordNumber];
    placedRecord->targetAlpha = targetAlpha;
    placedRecord->alphaSpeed = speed;
}

/* Sets the target colour of placed record `recordNumber`. Speed 0 sets the current colour at once; any other speed
   lets it approach the target. */
void placedRecordSetColor(s16 recordNumber, f32 red, f32 green, f32 blue, f32 alpha, f32 speed)
{
    PlacedRecord *placedRecord = &gPlacedRecordTable[recordNumber];

    if (speed == 0.0f) {
        placedRecord->targetColor.vector.x = red;
        placedRecord->targetColor.vector.y = green;
        placedRecord->targetColor.vector.z = blue;
        placedRecord->targetColor.vector.w = alpha;
        placedRecord->color.vector.x = red;
        placedRecord->color.vector.y = green;
        placedRecord->color.vector.z = blue;
        placedRecord->color.vector.w = alpha;
    } else {
        placedRecord->targetColor.vector.x = red;
        placedRecord->targetColor.vector.y = green;
        placedRecord->targetColor.vector.z = blue;
        placedRecord->targetColor.vector.w = alpha;
        placedRecord->colorSpeed.vector.w = speed;
        placedRecord->colorSpeed.vector.z = speed;
        placedRecord->colorSpeed.vector.y = speed;
        placedRecord->colorSpeed.vector.x = speed;
    }
}

/* Empties the records first..last (inclusive): kind -1, no sprite. */
void placedRecordClearRange(s16 firstSprite, s16 lastSprite)
{
    s32 i;

    for (i = firstSprite; i <= lastSprite; i++) {
        gPlacedRecordTable[i].kind = -1;
    }
}

/* Starts an 8-frame fade-out on each record first..last (inclusive) that has a sprite. */
void placedRecordFadeOutRange(s16 firstSprite, s16 lastSprite)
{
    s32 i;

    for (i = firstSprite; i <= lastSprite; i++) {
        if (gPlacedRecordTable[i].kind != -1) {
            gPlacedRecordTable[i].fadeFrames = PLACED_RECORD_FADE_FRAMES;
        }
    }
}

/* Shows text as one record per glyph (A-Z, digits and a few signs; a space only advances x), each flying in from a
   random position. glyphSet 0 and any other value pick the two digit and colon glyph sets. */
void recordTextShow(char *text, s16 glyphRecord, s16 x, s16 y, s16 glyphWidth, f32 glyphScale, signed char glyphSet,
                    s16 lifetimeFrames)
{
    s16 digitBase;
    s32 colonKind;
    s32 i;
    s16 glyphKind;
    s16 randomX;
    s16 randomY;

    if (glyphSet == 0) {
        digitBase = GLYPH_KIND_DIGIT_ZERO_SET0;
        colonKind = GLYPH_KIND_COLON_SET0;
    } else {
        digitBase = GLYPH_KIND_DIGIT_ZERO_SET1;
        colonKind = GLYPH_KIND_COLON_SET1;
    }
    for (i = 0; i < strlen(text); i++) {
        /* kept: an if/else-if chain of the same tests emits other code. */
        do {
            if (text[i] >= 'A' && text[i] <= 'Z') {
                glyphKind = text[i] - GLYPH_LETTER_ASCII_OFFSET;
                break;
            }
            if (text[i] >= '0' && text[i] <= '9') {
                glyphKind = digitBase + text[i] - '0';
                break;
            }
            if (text[i] == '/') {
                glyphKind = GLYPH_KIND_SLASH;
                break;
            }
            if (text[i] == ':') {
                glyphKind = colonKind;
                break;
            }
            if (text[i] == '.') {
                glyphKind = GLYPH_KIND_PERIOD;
                break;
            }
            if (text[i] == '!') {
                glyphKind = GLYPH_KIND_EXCLAMATION;
                break;
            }
            if (text[i] == '?') {
                glyphKind = GLYPH_KIND_QUESTION;
                break;
            }
            if (text[i] == '(') {
                glyphKind = GLYPH_KIND_LEFT_PAREN;
                break;
            }
            if (text[i] == ')') {
                glyphKind = GLYPH_KIND_RIGHT_PAREN;
                break;
            }
            if (text[i] == '>') {
                glyphKind = GLYPH_KIND_GREATER;
                break;
            }
            if (text[i] == '-') {
                glyphKind = GLYPH_KIND_MINUS;
                break;
            }
            if (text[i] == '+') {
                glyphKind = GLYPH_KIND_PLUS;
                break;
            }
            if (text[i] == '*') {
                glyphKind = GLYPH_KIND_ASTERISK;
                break;
            }
            if (text[i] == ' ') {
                glyphKind = -1;
                break;
            }
            exit(1);
        } while (0);
        if (glyphKind != -1) {
            randomX = Get_Rnd(0, RECORD_SPACE_WIDTH);
            randomY = Get_Rnd(0, 488);
            placedRecordSetup(glyphRecord, glyphKind, randomX, randomY, 4.0f, 0, lifetimeFrames);
            placedRecordSetTarget(glyphRecord, x, y, 8.0f, 8.0f);
            placedRecordSetAlpha(glyphRecord, 128.0f, 8.0f);
            placedRecordSetScale(glyphRecord++, glyphScale, 8.0f);
        }
        x += glyphWidth;
    }
}

/* recordTextShow for entry `entryId` of the text table, at the table's own position when it has one (-2048: centred). */
void recordTextShowEntry(s16 entryId, s16 glyphRecord, s16 x, s16 y, s16 glyphWidth, f32 glyphScale, signed char glyphSet,
                         s16 lifetimeFrames)
{
    s16 defaultX = gTextDefaultX[entryId];
    s16 defaultY = gTextDefaultY[entryId];
    char *entryText = TEXT_ENTRY(entryId);

    if (defaultX >= TEXT_DEFAULT_POSITION_MIN) {
        x = defaultX;
    }
    if (defaultY >= TEXT_DEFAULT_POSITION_MIN) {
        y = defaultY;
    }
    if (defaultX == TEXT_DEFAULT_POSITION_CENTRED) {
        x = (RECORD_SPACE_WIDTH - glyphWidth * (strlen(entryText) - 1)) / 2;
    }
    recordTextShow(entryText, glyphRecord, x, y, glyphWidth, glyphScale, glyphSet, lifetimeFrames);
}

/* Shows the combo count (2 or more, capped at 9) at the projected position and, with showScore, the "+NN" text: the
   characters the combo has added to the stock so far. */
void hudShowComboCount(s16 comboCount, Vector4 *position, signed char showScore)
{
    extern char gComboBonusTemplate[8];
    extern s16 gComboLifeBonus[12];

    ScreenVector4 screen;
    char bonusText[COMBO_BONUS_TEXT_SIZE];
    s16 stockBonuses[COMBO_SLOT_COUNT];
    s16 comboRecord;
    s32 comboSlot;

    __builtin_memcpy(bonusText, gComboBonusTemplate, sizeof(bonusText));
    __builtin_memcpy(stockBonuses, gComboLifeBonus, sizeof(stockBonuses));
    if (comboCount < COMBO_MIN_COUNT) {
        return;
    }
    comboSlot = comboCount < COMBO_SLOT_COUNT ? comboCount : COMBO_SLOT_LAST;
    boardProjectToScreen(position, &screen);
    comboRecord = comboSlot + RECORD_COMBO_COUNT_BASE;
    placedRecordSetup(comboRecord, comboSlot + GLYPH_KIND_DIGIT_ZERO_SET0, screen.x, screen.y, 4.0f, 0, comboSlot * 15 + 60);
    placedRecordSetTarget(comboRecord, 480, comboSlot * COMBO_LINE_SPACING, 8.0f, 8.0f);
    placedRecordSetAlpha(comboRecord, 128.0f, 8.0f);
    placedRecordSetScale(comboRecord, 1.0f, 8.0f);
    if (showScore != 0) {
        bonusText[1] = stockBonuses[comboSlot] / 10 + '0';
        bonusText[2] = stockBonuses[comboSlot] % 10 + '0';
        recordTextShow(bonusText, RECORD_COMBO_BONUS_TEXT, 32, 56, 12, 1.0f, 1, 90);
    }
}

const char gComboBonusTemplate[8] = "+00";

const s16 gComboLifeBonus[12] = {
    0, 0, 1, 3, 6, 10, 15, 21,
    28, 36, 0, 0,
};

/* Shows the message of the combo that just ended (combo count 2..8, texts 0x382..0x388), then clears the combo timer
   and the combo count. */
void hudShowComboMessage(void)
{
    s16 messageY = gScreenModeControlStorage.comboCount * COMBO_LINE_SPACING + COMBO_LINE_SPACING;

    switch (gScreenModeControlStorage.comboCount) {
    case 2:
        recordTextShowEntry(TEXT_COMBO_MESSAGE_2, RECORD_COMBO_MESSAGE, 384, messageY, 31, 1.0f, 0, 120);
        break;
    case 3:
        recordTextShowEntry(TEXT_COMBO_MESSAGE_3, RECORD_COMBO_MESSAGE, 352, messageY, 31, 1.0f, 0, 120);
        break;
    case 4:
        recordTextShowEntry(TEXT_COMBO_MESSAGE_4, RECORD_COMBO_MESSAGE, 352, messageY, 31, 1.0f, 0, 120);
        break;
    case 5:
        recordTextShowEntry(TEXT_COMBO_MESSAGE_5, RECORD_COMBO_MESSAGE, 320, messageY, 31, 1.0f, 0, 120);
        break;
    case 6:
        recordTextShowEntry(TEXT_COMBO_MESSAGE_6, RECORD_COMBO_MESSAGE, 256, messageY, 31, 1.0f, 0, 120);
        break;
    case 7:
        recordTextShowEntry(TEXT_COMBO_MESSAGE_7, RECORD_COMBO_MESSAGE, 192, messageY, 31, 1.0f, 0, 120);
        break;
    case 8:
        recordTextShowEntry(TEXT_COMBO_MESSAGE_8, RECORD_COMBO_MESSAGE, 160, messageY, 31, 1.0f, 0, 120);
        break;
    }
    gScreenModeControlStorage.comboTimer = -1;
    gScreenModeControlStorage.comboCount = 0;
}

/* Shows the counter line "characterStock>progressCount/quota" as text from record 107 and the timer line from
   record 117, then moves the records 110, 111 and 112..116 to their places. The progress digits of the initial string
   are written twice, the second pair over the tens and ones positions of the first (invisible: the progress is 0). */
void hudDrawCounters(void)
{
    char counterText[] = "00>0000/00";
    char timerText[] = "* 00:00:00";
    s32 i;
    s32 x = 152;

    counterText[0] = gScreenModeControlStorage.characterStock / 10 + '0';
    counterText[1] = gScreenModeControlStorage.characterStock % 10 + '0';
    counterText[3] = gScreenModeControlStorage.progressCount / 10 + '0';
    counterText[4] = gScreenModeControlStorage.progressCount % 10 + '0';
    counterText[5] = gScreenModeControlStorage.progressCount / 10 + '0';
    counterText[6] = gScreenModeControlStorage.progressCount % 10 + '0';
    counterText[8] = gScreenModeControlStorage.quota / 10 + '0';
    counterText[9] = gScreenModeControlStorage.quota % 10 + '0';
    timerText[2] = '0';
    timerText[3] = '0';
    timerText[5] = '0';
    timerText[6] = '0';
    timerText[8] = '0';
    timerText[9] = '0';
    recordTextShow(counterText, RECORD_STOCK_TENS, 28, 28, 31, 1.0f, 0, -1);
    recordTextShow(timerText, RECORD_TIMER_TEXT, 316, 30, 13, 1.0f, 1, -1);
    gPlacedRecordTable[RECORD_TIMER_TEXT].targetX += 4.0f;
    placedRecordSetScale(RECORD_PROGRESS_THOUSANDS, 0.5f, 4.0f);
    placedRecordSetScale(RECORD_PROGRESS_HUNDREDS, 0.5f, 4.0f);
    placedRecordSetTarget(RECORD_PROGRESS_THOUSANDS, 112, 20, 4.0f, 4.0f);
    placedRecordSetTarget(RECORD_PROGRESS_HUNDREDS, 128, 20, 4.0f, 4.0f);
    for (i = 0; i < 5; i++, x += 31) {
        placedRecordSetTarget(i + RECORD_PROGRESS_TENS, x, 28, 4.0f, 4.0f);
    }
}

/* Adds change to the character stock shown at the left of the counter line (0..99, records 107 and 108): the digits flash red when it falls and green
   when it rises, then approach grey (128). */
void hudChangeCharacterStock(s16 change)
{
    if (change == 0) {
        return;
    }
    gScreenModeControlStorage.characterStock = intMaxCapped(gScreenModeControlStorage.characterStock + change, 0, CHARACTER_STOCK_MAX);
    if (change < 0) {
        placedRecordSetColor(RECORD_STOCK_TENS, 192.0f, 32.0f, 32.0f, 128.0f, 0.0f);
        placedRecordSetColor(RECORD_STOCK_ONES, 192.0f, 32.0f, 32.0f, 128.0f, 0.0f);
        placedRecordSetColor(RECORD_STOCK_TENS, 128.0f, 128.0f, 128.0f, 128.0f, 4.0f);
        placedRecordSetColor(RECORD_STOCK_ONES, 128.0f, 128.0f, 128.0f, 128.0f, 4.0f);
    } else {
        placedRecordSetColor(RECORD_STOCK_TENS, 32.0f, 192.0f, 32.0f, 128.0f, 0.0f);
        placedRecordSetColor(RECORD_STOCK_ONES, 32.0f, 192.0f, 32.0f, 128.0f, 0.0f);
        placedRecordSetColor(RECORD_STOCK_TENS, 128.0f, 128.0f, 128.0f, 128.0f, 4.0f);
        placedRecordSetColor(RECORD_STOCK_ONES, 128.0f, 128.0f, 128.0f, 128.0f, 4.0f);
    }
    gPlacedRecordTable[RECORD_STOCK_TENS].kind = gScreenModeControlStorage.characterStock / 10 + GLYPH_KIND_DIGIT_ZERO_SET0;
    gPlacedRecordTable[RECORD_STOCK_ONES].kind = gScreenModeControlStorage.characterStock % 10 + GLYPH_KIND_DIGIT_ZERO_SET0;
}

/* Adds change to progressCount (capped at 9999) on screen modes 9 and 21 only. The four digit records 110..113
   flash blue, then approach grey, and each milestone (100, 200 .. 1000, 3000, 5000, 9999) adds its text entry to the
   message log. */
void hudAddProgress(s16 change)
{
    s16 previousProgress = gScreenModeControlStorage.progressCount;
    s32 i;
    s16 digitRecord;

    if (gScreenModeControlStorage.screenMode != 9 && gScreenModeControlStorage.screenMode != 21) {
        return;
    }
    if (change <= 0) {
        return;
    }
    gScreenModeControlStorage.progressCount = intMaxCapped(previousProgress + change, 0, PROGRESS_MAX);
    if (previousProgress == gScreenModeControlStorage.progressCount) {
        return;
    }
    for (i = 0; i < PROGRESS_DIGIT_COUNT; i++) {
        digitRecord = i + RECORD_PROGRESS_THOUSANDS;
        placedRecordSetColor(digitRecord, 32.0f, 32.0f, 192.0f, 128.0f, 0.0f);
        placedRecordSetColor(digitRecord, 128.0f, 128.0f, 128.0f, 128.0f, 4.0f);
    }
    gPlacedRecordTable[RECORD_PROGRESS_THOUSANDS].kind = (gScreenModeControlStorage.progressCount / 1000) % 10 + GLYPH_KIND_DIGIT_ZERO_SET0;
    gPlacedRecordTable[RECORD_PROGRESS_HUNDREDS].kind = (gScreenModeControlStorage.progressCount / 100) % 10 + GLYPH_KIND_DIGIT_ZERO_SET0;
    gPlacedRecordTable[RECORD_PROGRESS_TENS].kind = (gScreenModeControlStorage.progressCount / 10) % 10 + GLYPH_KIND_DIGIT_ZERO_SET0;
    gPlacedRecordTable[RECORD_PROGRESS_ONES].kind = gScreenModeControlStorage.progressCount % 10 + GLYPH_KIND_DIGIT_ZERO_SET0;
    switch (gScreenModeControlStorage.progressCount) {
    case 100: messageLogAddEntry(TEXT_PROGRESS_MILESTONE_100); break;
    case 200: messageLogAddEntry(TEXT_PROGRESS_MILESTONE_200); break;
    case 300: messageLogAddEntry(TEXT_PROGRESS_MILESTONE_300); break;
    case 400: messageLogAddEntry(TEXT_PROGRESS_MILESTONE_400); break;
    case 500: messageLogAddEntry(TEXT_PROGRESS_MILESTONE_500); break;
    case 600: messageLogAddEntry(TEXT_PROGRESS_MILESTONE_600); break;
    case 700: messageLogAddEntry(TEXT_PROGRESS_MILESTONE_700); break;
    case 800: messageLogAddEntry(TEXT_PROGRESS_MILESTONE_800); break;
    case 900: messageLogAddEntry(TEXT_PROGRESS_MILESTONE_900); break;
    case 1000: messageLogAddEntry(TEXT_PROGRESS_MILESTONE_1000); break;
    case 3000: messageLogAddEntry(TEXT_PROGRESS_MILESTONE_3000); break;
    case 5000: messageLogAddEntry(TEXT_PROGRESS_MILESTONE_5000); break;
    case 9999: messageLogAddEntry(TEXT_PROGRESS_MILESTONE_9999); break;
    }
}

/* Shows the play timer (elapsedFrames, capped at 27000 frames, 30 per second) as minutes, seconds and hundredths in
   records 118..125. */
void hudUpdateTimer(void)
{
    s16 minutes;
    s16 remainder[2]; /* kept: separate seconds and hundredths variables emit other code. */

    gScreenModeControlStorage.elapsedFrames = intMaxCapped(gScreenModeControlStorage.elapsedFrames, 0, TIMER_FRAMES_MAX);
    minutes = gScreenModeControlStorage.elapsedFrames / TIMER_FRAMES_PER_MINUTE;
    remainder[0] = (gScreenModeControlStorage.elapsedFrames / TIMER_FRAMES_PER_SECOND) % SECONDS_PER_MINUTE;
    remainder[1] = (gScreenModeControlStorage.elapsedFrames % TIMER_FRAMES_PER_SECOND) / 30.0f * 100.0f;
    gPlacedRecordTable[RECORD_TIMER_MINUTES_TENS].kind = minutes / 10 + GLYPH_KIND_DIGIT_ZERO_SET1;
    gPlacedRecordTable[RECORD_TIMER_MINUTES_ONES].kind = minutes % 10 + GLYPH_KIND_DIGIT_ZERO_SET1;
    gPlacedRecordTable[RECORD_TIMER_SECONDS_TENS].kind = remainder[0] / 10 + GLYPH_KIND_DIGIT_ZERO_SET1;
    gPlacedRecordTable[RECORD_TIMER_SECONDS_ONES].kind = remainder[0] % 10 + GLYPH_KIND_DIGIT_ZERO_SET1;
    gPlacedRecordTable[RECORD_TIMER_HUNDREDTHS_TENS].kind = remainder[1] / 10 + GLYPH_KIND_DIGIT_ZERO_SET1;
    gPlacedRecordTable[RECORD_TIMER_HUNDREDTHS_ONES].kind = remainder[1] % 10 + GLYPH_KIND_DIGIT_ZERO_SET1;
}

/* Adds points to score[player], capped at 10000, while mode bit 0x200000 is set. */
void scoreAdd(s16 player, s16 points)
{
    if (gScreenModeControlStorage.modeBits & 0x200000) {
        gScreenModeControlStorage.score[player] += points;
        if (gScreenModeControlStorage.score[player] > SCORE_MAX) {
            gScreenModeControlStorage.score[player] = SCORE_MAX;
        }
    }
}

extern f32 gBackgroundNetVelocities[BACKGROUND_GRID_SIZE][BACKGROUND_GRID_SIZE];
extern s16 gBackgroundNetCurrent;
extern f32 gBackgroundNetHeights[2][BACKGROUND_GRID_SIZE][BACKGROUND_GRID_SIZE];
extern s16 gBackgroundNetDelays[BACKGROUND_GRID_SIZE][BACKGROUND_GRID_SIZE];

/* Resets the background grid: both height planes 1.5, zero velocities, and a random start delay of 1..59 frames per
   cell (backgroundNetDraw skips a line until backgroundFrame reaches the delay of its cell). */
void backgroundNetReset(void)
{
    s32 row;
    s32 column;

    gScreenModeControlStorage.backgroundEnabled = 1;
    gScreenModeControlStorage.backgroundFrame = 0;
    gBackgroundNetCurrent = 0;
    for (row = 0; row < BACKGROUND_GRID_SIZE; row++) {
        for (column = 0; column < BACKGROUND_GRID_SIZE; column++) {
            gBackgroundNetHeights[0][row][column] = 1.5f;
            gBackgroundNetHeights[1][row][column] = 1.5f;
            gBackgroundNetVelocities[row][column] = 0;
            gBackgroundNetDelays[row][column] = Get_Rnd(1, BACKGROUND_DELAY_MAX);
        }
    }
}

extern f32 gBackgroundWaveDamping;
extern f32 gBackgroundWaveInertia;

/* One step of the wave on the 20x20 interior cells: each velocity is pulled by the height differences to its
   neighbours (diagonals at 1/sqrt 2) and damped, and the height moves by it into the other plane. */
void backgroundNetUpdate(void)
{
    s16 row;
    s16 column;
    s16 nextPlane = 1 - gBackgroundNetCurrent;
    s16 currentPlane = gBackgroundNetCurrent;

    for (row = 1; row < BACKGROUND_GRID_LAST; row++) {
        for (column = 1; column < BACKGROUND_GRID_LAST; column++) {
            f32 neighbourPull = 0.0f;
            f32 diagonalPull = 0.0f;
            f32 neighbourWeight = 6.8284273f;

            diagonalPull += gBackgroundNetHeights[currentPlane][row + 1][column + 1] - gBackgroundNetHeights[currentPlane][row][column];
            diagonalPull += gBackgroundNetHeights[currentPlane][row - 1][column + 1] - gBackgroundNetHeights[currentPlane][row][column];
            diagonalPull += gBackgroundNetHeights[currentPlane][row + 1][column - 1] - gBackgroundNetHeights[currentPlane][row][column];
            diagonalPull += gBackgroundNetHeights[currentPlane][row - 1][column - 1] - gBackgroundNetHeights[currentPlane][row][column];
            neighbourPull += diagonalPull * 0.70710677f;
            neighbourPull += gBackgroundNetHeights[currentPlane][row + 1][column] - gBackgroundNetHeights[currentPlane][row][column];
            neighbourPull += gBackgroundNetHeights[currentPlane][row - 1][column] - gBackgroundNetHeights[currentPlane][row][column];
            neighbourPull += gBackgroundNetHeights[currentPlane][row][column + 1] - gBackgroundNetHeights[currentPlane][row][column];
            neighbourPull += gBackgroundNetHeights[currentPlane][row][column - 1] - gBackgroundNetHeights[currentPlane][row][column];
            neighbourWeight *= gBackgroundWaveInertia;
            gBackgroundNetVelocities[row][column] += neighbourPull / neighbourWeight;
            gBackgroundNetVelocities[row][column] *= gBackgroundWaveDamping;
            gBackgroundNetHeights[nextPlane][row][column] = gBackgroundNetHeights[currentPlane][row][column] + gBackgroundNetVelocities[row][column];
        }
    }
    gBackgroundNetCurrent = 1 - gBackgroundNetCurrent;
}

extern f32 gBackgroundNetImpulseKernel[BACKGROUND_IMPULSE_KERNEL_SIZE][BACKGROUND_IMPULSE_KERNEL_SIZE];

/* Pushes the 5x5 cells around (row, column) by strength times the kernel gBackgroundNetImpulseKernel, inside the 22x22 grid. */
void backgroundNetImpulse(s16 row, s16 column, f32 strength)
{
    s16 i;
    s16 j;

    for (i = row - BACKGROUND_IMPULSE_RADIUS; i <= row + BACKGROUND_IMPULSE_RADIUS; i++) {
        for (j = column - BACKGROUND_IMPULSE_RADIUS; j <= column + BACKGROUND_IMPULSE_RADIUS; j++) {
            if (i >= 0 && i < BACKGROUND_GRID_SIZE && j >= 0 && j < BACKGROUND_GRID_SIZE) {
                gBackgroundNetVelocities[i][j] += strength * gBackgroundNetImpulseKernel[i - row + BACKGROUND_IMPULSE_RADIUS][j - column + BACKGROUND_IMPULSE_RADIUS];
            }
        }
    }
}

/* Draws the lines of the background grid: from each cell to the next row and to the next column, each once the delay
   of that neighbour has passed backgroundFrame. */
void backgroundNetDraw(void)
{
    Vector4 lineStart;
    Vector4 lineEnd;
    LineColor color;
    s32 row;
    s32 column;

    color.red = gBackgroundNetColor[0];
    color.green = gBackgroundNetColor[1];
    color.blue = gBackgroundNetColor[2];
    color.alpha = gBackgroundNetColor[3];
    for (row = 0; row < BACKGROUND_GRID_SIZE; row++) {
        for (column = 0; column < BACKGROUND_GRID_SIZE; column++) {
            if (row != BACKGROUND_GRID_LAST && gScreenModeControlStorage.backgroundFrame >= gBackgroundNetDelays[row + 1][column]) {
                lineStart.x = gScreenModeControlStorage.boardOrigin.vector.x + row - 1.0f;
                lineEnd.z = gScreenModeControlStorage.boardOrigin.vector.z + column - 1.0f;
                lineStart.z = gScreenModeControlStorage.boardOrigin.vector.z + column - 1.0f;
                lineEnd.x = gScreenModeControlStorage.boardOrigin.vector.x + row - 1.0f + 1.0f;
                lineStart.y = gBackgroundNetHeights[gBackgroundNetCurrent][row][column];
                lineEnd.y = gBackgroundNetHeights[gBackgroundNetCurrent][row + 1][column];
                worldLineDraw(&lineStart, &lineEnd, &color);
            }
            if (column != BACKGROUND_GRID_LAST && gScreenModeControlStorage.backgroundFrame >= gBackgroundNetDelays[row][column + 1]) {
                lineEnd.x = gScreenModeControlStorage.boardOrigin.vector.x + row - 1.0f;
                lineStart.x = gScreenModeControlStorage.boardOrigin.vector.x + row - 1.0f;
                lineStart.z = gScreenModeControlStorage.boardOrigin.vector.z + column - 1.0f;
                lineEnd.z = lineStart.z + 1.0f;
                lineStart.y = gBackgroundNetHeights[gBackgroundNetCurrent][row][column];
                lineEnd.y = gBackgroundNetHeights[gBackgroundNetCurrent][row][column + 1];
                worldLineDraw(&lineStart, &lineEnd, &color);
            }
        }
    }
}

/* Draws a line between two world positions in one colour. Nothing is drawn when an end is not 16-byte aligned or
   lineStart lies outside [0x100000, 0x1FB0000). */
void worldLineDraw(Vector4 *lineStart, Vector4 *lineEnd, LineColor *lineColor)
{
    ScreenVector4 startScreen;
    ScreenVector4 endScreen;
    LineColor color;
    XglCamera *camera;
    u64 *cursor;
    u64 *packetStart;
    u32 startAddress;
    u32 endAddress;

    camera = xglStudioSelectGetActiveCamera(0);
    color = *lineColor;
    startAddress = (u32) lineStart;
    endAddress = (u32) lineEnd;
    if (((startAddress & QUADWORD_BYTE_MASK) || (startAddress < WORLD_LINE_START_MIN || startAddress >= WORLD_LINE_START_END)) || (endAddress & QUADWORD_BYTE_MASK)) {
        return;
    }
    _CurMatrixSet(&camera->volume[0].viewMatrix);
    _CurSetViewScaleTrans(&camera->screen.screenScale, &camera->screen.screenOffset);
    if (_CurRotTransPersClipScreen(&startScreen, lineStart) != 0 || _CurRotTransPersClipScreen(&endScreen, lineEnd) != 0) {
        return;
    }
    nmlPacketGsInit();
    packetStart = cursor = (u64 *) &xglDirectQueueBuffer[xglDirectQueueCount];
    GS_PUT(cursor, GS_TEST_1, GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 2));
    GS_PUT(cursor, GS_RGBAQ, GS_SET_RGBAQ(color.red, color.green, color.blue, color.alpha, GS_Q_ONE));
    GS_PUT(cursor, GS_PRIM, GS_SET_PRIM(GS_PRIM_LINE_STRIP, 0, 0, 0, 0, 0, 0, 0, 0));
    GS_PUT(cursor, GS_XYZF2, GS_SET_XYZ(startScreen.x, startScreen.y, startScreen.z));
    GS_PUT(cursor, GS_XYZF2, GS_SET_XYZ(endScreen.x, endScreen.y, endScreen.z));
    xglDirectQueueCount += ((u32) cursor - (u32) packetStart) >> QUADWORD_SHIFT;
    xglDirectQueueDefer(0, 4);
}

/* As worldLineDraw, but the line is Gouraud-shaded from startColor to endColor. */
void worldLineDrawGradient(Vector4 *lineStart, Vector4 *lineEnd, LineColor *startColor, LineColor *endColor)
{
    ScreenVector4 startScreen;
    ScreenVector4 endScreen;
    LineColor firstColor;
    LineColor secondColor;
    XglCamera *camera;
    u64 *cursor;
    u64 *packetStart;
    u32 startAddress;
    u32 endAddress;

    camera = xglStudioSelectGetActiveCamera(0);
    firstColor = *startColor;
    secondColor = *endColor;
    startAddress = (u32) lineStart;
    endAddress = (u32) lineEnd;
    if (((startAddress & QUADWORD_BYTE_MASK) || (startAddress < WORLD_LINE_START_MIN || startAddress > WORLD_LINE_START_LAST)) || (endAddress & QUADWORD_BYTE_MASK)) {
        return;
    }
    _CurMatrixSet(&camera->volume[0].viewMatrix);
    _CurSetViewScaleTrans(&camera->screen.screenScale, &camera->screen.screenOffset);
    if (_CurRotTransPersClipScreen(&startScreen, lineStart) != 0 || _CurRotTransPersClipScreen(&endScreen, lineEnd) != 0) {
        return;
    }
    nmlPacketGsInit();
    packetStart = cursor = (u64 *) &xglDirectQueueBuffer[xglDirectQueueCount];
    GS_PUT(cursor, GS_TEST_1, GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 2));
    GS_PUT(cursor, GS_PRIM, GS_SET_PRIM(GS_PRIM_LINE_STRIP, 1, 0, 0, 0, 0, 0, 0, 0));
    GS_PUT(cursor, GS_RGBAQ, GS_SET_RGBAQ(firstColor.red, firstColor.green, firstColor.blue, firstColor.alpha, GS_Q_ONE));
    GS_PUT(cursor, GS_XYZF2, GS_SET_XYZ(startScreen.x, startScreen.y, startScreen.z));
    GS_PUT(cursor, GS_RGBAQ, GS_SET_RGBAQ(secondColor.red, secondColor.green, secondColor.blue, secondColor.alpha, GS_Q_ONE));
    GS_PUT(cursor, GS_XYZF2, GS_SET_XYZ(endScreen.x, endScreen.y, endScreen.z));
    xglDirectQueueCount += ((u32) cursor - (u32) packetStart) >> QUADWORD_SHIFT;
    xglDirectQueueDefer(0, 4);
}

/* Zeroes the two vectors at gBackgroundNetColor and gBackgroundNetColorTarget (backgroundNetColorTargetSet sets the second), with w = 128. */
void backgroundNetColorReset(void)
{
    gBackgroundNetColor[0] = 0.0f;
    gBackgroundNetColor[1] = 0.0f;
    gBackgroundNetColor[2] = 0.0f;
    gBackgroundNetColorTarget[0] = 0.0f;
    gBackgroundNetColorTarget[1] = 0.0f;
    gBackgroundNetColorTarget[2] = 0.0f;
    gBackgroundNetColor[3] = 128.0f;
    gBackgroundNetColorTarget[3] = 128.0f;
}

/* Sets the target red, green and blue of the background grid colour (gBackgroundNetColorTarget). */
void backgroundNetColorTargetSet(f32 x, f32 y, f32 z)
{
    gBackgroundNetColorTarget[0] = x;
    gBackgroundNetColorTarget[1] = y;
    gBackgroundNetColorTarget[2] = z;
}

extern s16 gBackgroundColorPresets[][3];

/* Sets the target colour (gBackgroundNetColorTarget, see backgroundNetColorTargetSet) from entry `presetIndex` of the preset table gBackgroundColorPresets. */
void backgroundNetColorPresetSet(s16 presetIndex)
{
    gBackgroundNetColorTarget[0] = gBackgroundColorPresets[presetIndex][0];
    gBackgroundNetColorTarget[1] = gBackgroundColorPresets[presetIndex][1];
    gBackgroundNetColorTarget[2] = gBackgroundColorPresets[presetIndex][2];
}

/* .data: the background grid and its wave constants, in address order. */
f32 gBackgroundWaveDamping = 0.959999979f;
f32 gBackgroundWaveInertia = 4.0f;
f32 gBackgroundNetImpulseKernel[5][5] = {
    {0.0799999982f, 0.109999999f, 0.25f, 0.109999999f, 0.0799999982f},
    {0.109999999f, 0.349999994f, 0.5f, 0.349999994f, 0.109999999f},
    {0.25f, 0.5f, 1.0f, 0.5f, 0.25f},
    {0.109999999f, 0.349999994f, 0.5f, 0.349999994f, 0.109999999f},
    {0.0799999982f, 0.109999999f, 0.25f, 0.109999999f, 0.0799999982f},
};
s32 gScratchpadSendValue[6] = { 0, 0, 0, 0, 128, 0 };
f32 gBackgroundNetColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
f32 gBackgroundNetColorTarget[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
f32 gBackgroundNetHeights[2][BACKGROUND_GRID_SIZE][BACKGROUND_GRID_SIZE] = { 0 };
f32 gBackgroundNetVelocities[BACKGROUND_GRID_SIZE][BACKGROUND_GRID_SIZE] = { 0 };
s16 gBackgroundNetDelays[BACKGROUND_GRID_SIZE][BACKGROUND_GRID_SIZE] = { 0 };
s16 gBackgroundNetCurrent = 0;
