/*
 * OV04 original TU 6: 0x00a90940..0x00a974e0 (38 functions)
 */
#include "common.h"
#include "ov04/screen_mode_control.h"
#include "ov04/option_state.h"
#include "ov04/placed_record.h"
#include "ov04/effect_record.h"
#include "ov04/get.h"
#include "ov04/libc.h"
#include "ov04/actor.h"
#include "ov04/board_play.h"
#include "ov04/screen_modes.h"
#include "ov04/menus.h"
#include "ov04/hud.h"
#include "ov04/transform_pool.h"
#include "ov04/voice.h"
#include "ov04/minigame_main.h"
#include "ov04/pad.h"
#include "ov04/board_setup.h"
#include "ov04/helpers.h"
#include "ov04/password.h"
#include "ov04/options.h"
#include "ov04/text_util.h"
#include "ov04/best_records.h"
#include "ov04/main_calls.h"

/* Stages and stage groups: a group holds ten stages; group 8 shows the titles of the saved boards 82..91 in its
   stage menu; stage 89 is the tenth saved board, and clearing it always ends at the milestone screen. */
#define STAGE_GROUP_COUNT 10
#define STAGE_GROUP_SAVED 8
#define STAGE_MILESTONE_SPECIAL 89
#define STAGE_HINT_TEXT_FIRST 0x12B
#define PLACED_RECORD_GROUP_MARKER_FIRST 42
#define MENU_INPUT_DELAY_FRAMES 20
#define SCREEN_COUNTDOWN_FRAMES 0x78

void boardTitleInputOpen(void);

void helpPagesOpen(void);
void testPlayPauseMenuUpdate(void);
void boardPasswordOpen(void);
void editorNoticeOpen(void);

extern char gResultTimesText[];
extern char gResultScoresText[];
s32 stageMilestoneCheck(signed char mode);

extern const char gStageFileErrorText[];

/* Opens the stage group menu on screenMode: one text per group, the locked groups marked. The screen it
   was opened from is kept as the return screen. */
void stageGroupMenuOpen(s16 screenMode)
{
    s32 rowSpacing;
    s32 groupMenuSize;
    s32 groupRow;
    s32 messageId;

    if (gMasterCodeActive == 1) {
        groupMenuSize = STAGE_GROUP_COUNT;
        rowSpacing = 32;
    } else {
        groupMenuSize = (gScreenModeControlStorage.unlockedStages == 8) ? 8 : 6;
        rowSpacing = (gScreenModeControlStorage.unlockedStages == 8) ? 34 : 40;
    }
    messageShowEntry(0x26E, 8, 96, 32, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (groupRow = 0; groupRow < groupMenuSize && gWorldTable->groupTexts[groupRow][0] != 0; groupRow++) {
        messageId = messageShow(gWorldTable->groupTexts[groupRow], 8, groupRow * 8 + 32,
            groupRow * rowSpacing + 100, -1, -1, 0, 0, 2.0f, 0, 0x80272F5F);
        gScreenModeControlStorage.menuTexts[groupRow] = messageId;
        gScreenModeControlStorage.menuTextColors[groupRow] = 0x80272F5F;
        if (groupRow >= gScreenModeControlStorage.unlockedStages) {
            /* The message handle is the s16 the text functions take. */
            textStepSetVisibility(&gScreenModeControlStorage.messageTable.messages[(s16) messageId].step, 0.75f);
            {
                s16 randomX = Get_Rnd(0, 512);
                s16 randomY = Get_Rnd(0, 448);

                placedRecordSetup(groupRow + PLACED_RECORD_GROUP_MARKER_FIRST, 74, randomX, randomY, 4.0f, 0, -1);
            }
            placedRecordSetScale(groupRow + PLACED_RECORD_GROUP_MARKER_FIRST, 1.0f, 8.0f);
            placedRecordSetAlpha(groupRow + PLACED_RECORD_GROUP_MARKER_FIRST, 255.0f, Get_Rnd(4, 32));
            placedRecordSetTarget(groupRow + PLACED_RECORD_GROUP_MARKER_FIRST, groupRow * 8 + 20, groupRow * rowSpacing + 116, 4.0f, 4.0f);
            gScreenModeControlStorage.menuTextColors[groupRow] = 0x60272F5F;
        }
        if (optionStageBitRangeAllSet(groupRow * STAGES_PER_GROUP, groupRow * STAGES_PER_GROUP + 9) == 1) {
            textStepSetColourText(
                &gScreenModeControlStorage.messageTable.messages[gScreenModeControlStorage.menuTexts[groupRow]].step,
                0x70275F5F);
            textStepSetVisibility(
                &gScreenModeControlStorage.messageTable.messages[gScreenModeControlStorage.menuTexts[groupRow]].step,
                0.875f);
            {
                s16 randomX = Get_Rnd(0, 512);
                s16 randomY = Get_Rnd(0, 448);

                placedRecordSetup(groupRow + PLACED_RECORD_GROUP_MARKER_FIRST, 73, randomX, randomY, 4.0f, 0, -1);
            }
            placedRecordSetScale(groupRow + PLACED_RECORD_GROUP_MARKER_FIRST, 1.0f, 8.0f);
            placedRecordSetAlpha(groupRow + PLACED_RECORD_GROUP_MARKER_FIRST, 255.0f, Get_Rnd(4, 32));
            placedRecordSetTarget(groupRow + PLACED_RECORD_GROUP_MARKER_FIRST, groupRow * 8 + 20, groupRow * rowSpacing + 116, 4.0f, 4.0f);
            gScreenModeControlStorage.menuTextColors[groupRow] = 0x70275F5F;
        }
    }
    gScreenModeControlStorage.menuTexts[groupRow] = -1;
    if (!gMasterCodeActive) {
        /* kept: the operand order of rowSpacing * groupRow decides the emitted code. */
        gScreenModeControlStorage.menuTexts[groupRow] = messageShow(gWorldTable->groupTexts[8],
            8, groupRow * 8 + 32, rowSpacing * groupRow + 100, -1, -1, 0, 0, 2.0f, 0, 0x80272F5F);
        gScreenModeControlStorage.menuTextColors[groupRow] = 0x80272F5F;
        gScreenModeControlStorage.menuTexts[groupRow + 1] = -1;
    }
    gWorldTable->shownGroupCount = groupRow; /* scratch: the number of groups shown, not a count of pairs */
    gScreenModeControlStorage.countdownTicks = 0;
    gScreenModeControlStorage.returnScreenMode = gScreenModeControlStorage.screenMode;
    gScreenModeControlStorage.screenMode = screenMode;
    gsMenuDimFadeSet(1);
}
/* Stage group menu input: a group opens the stage menu of the current screen; cancel opens the screen the
   menu was opened from (main, pause, stage start, result or editor). Locked groups play a refusal sound. */
void stageGroupMenuUpdate(void)
{
    s16 placedRecordIndex;
    s16 menuChoice;
    s16 textHandle;
    s32 groupMenuSize;
    s32 rowSpacing;
    Vector4 position;

    if (Get_Rnd(0, 1) == 0) {
        placedRecordIndex = Get_Rnd(0, 9) + PLACED_RECORD_GROUP_MARKER_FIRST;
        placedRecordSetScale(placedRecordIndex, Get_Rnd(50, 150) / 100.0f, 4.0f);
    }
    if (gMasterCodeActive == 1) {
        groupMenuSize = STAGE_GROUP_COUNT;
        rowSpacing = 32;
    } else {
        groupMenuSize = gScreenModeControlStorage.unlockedStages == 8 ? 9 : 7;
        rowSpacing = gScreenModeControlStorage.unlockedStages == 8 ? 34 : 40;
    }
    menuChoice = menuCursorUpdate(-0x10, 0x38, 1, groupMenuSize, 1);
    switch (menuChoice) {
    case -2:
        break;
    case -1:
        switch (gScreenModeControlStorage.screenMode) {
        case SCREEN_GROUP_MENU_FROM_MAIN:
            mainMenuOpen();
            menuCursorInit(1);
            break;
        case SCREEN_GROUP_MENU_FROM_PAUSE:
            pauseMenuOpen();
            menuCursorInit(1);
            break;
        case SCREEN_GROUP_MENU_FROM_STAGE_START:
            stageStartMenuOpen();
            menuCursorInit(1);
            break;
        case SCREEN_GROUP_MENU_FROM_RESULT:
            resultMenuOpen();
            menuCursorInit(1);
            break;
        case SCREEN_GROUP_MENU_EDITOR_LOAD:
        case SCREEN_GROUP_MENU_EDITOR_SAVE:
            editorMenuOpen();
            menuCursorInit(1);
            break;
        }
        break;
    case -3:
        messageCloseKind(0xC);
        textHandle = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.x = gScreenModeControlStorage.textX[textHandle] + gScreenModeControlStorage.textWidth[textHandle] - 20.0f;
        position.y = gScreenModeControlStorage.menuCursor * rowSpacing + 100.0f + 20.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        if (!gMasterCodeActive && ((groupMenuSize == 7 && gScreenModeControlStorage.menuCursor == 6) ||
            (groupMenuSize == 9 && gScreenModeControlStorage.menuCursor == 8))) {
            messageShowEntry(0x197, 0xC, 0x120, 0x60, -1, -1, 0, &position, 1.0f, 0, -1);
        } else {
            if (gScreenModeControlStorage.unlockedStages <= gScreenModeControlStorage.menuCursor) {
                messageShowEntry(0x199 + gScreenModeControlStorage.menuCursor, 0xC, 0x120, 0x60, -1, -1, 0, &position,
                                 1.0f, 0, -1);
            } else {
                messageShowEntry(0x18F + gScreenModeControlStorage.menuCursor, 0xC, 0x120, 0x60, -1, -1, 0, &position,
                                 1.0f, 0, -1);
            }
        }
        break;
    default:
        gScreenModeControlStorage.selectedStageGroup = menuChoice;
        if (!gMasterCodeActive && ((groupMenuSize == 7 && gScreenModeControlStorage.menuCursor == 6) ||
            (groupMenuSize == 9 && gScreenModeControlStorage.menuCursor == 8))) {
            gScreenModeControlStorage.selectedStageGroup = STAGE_GROUP_SAVED;
        } else if (gScreenModeControlStorage.unlockedStages <= gScreenModeControlStorage.menuCursor) {
            soundPlay(-1, 5, 3);
            return;
        }
        switch (gScreenModeControlStorage.screenMode) {
        case SCREEN_GROUP_MENU_FROM_MAIN:
            stageMenuOpen(SCREEN_STAGE_MENU_FROM_MAIN, gScreenModeControlStorage.selectedStageGroup);
            break;
        case SCREEN_GROUP_MENU_FROM_PAUSE:
            stageMenuOpen(SCREEN_STAGE_MENU_FROM_PAUSE, gScreenModeControlStorage.selectedStageGroup);
            break;
        case SCREEN_GROUP_MENU_FROM_STAGE_START:
            stageMenuOpen(SCREEN_STAGE_MENU_FROM_STAGE_START, gScreenModeControlStorage.selectedStageGroup);
            break;
        case SCREEN_GROUP_MENU_FROM_RESULT:
            stageMenuOpen(SCREEN_STAGE_MENU_FROM_RESULT, gScreenModeControlStorage.selectedStageGroup);
            break;
        case SCREEN_GROUP_MENU_EDITOR_LOAD:
            stageMenuOpen(SCREEN_STAGE_MENU_EDITOR_LOAD, gScreenModeControlStorage.selectedStageGroup);
            break;
        case SCREEN_GROUP_MENU_EDITOR_SAVE:
            stageMenuOpen(SCREEN_STAGE_MENU_EDITOR_SAVE, gScreenModeControlStorage.selectedStageGroup);
            break;
        }
        menuCursorInit(0);
        if (gScreenModeControlStorage.selectedStageGroup == gScreenModeControlStorage.stageNumber / STAGES_PER_GROUP) {
            gScreenModeControlStorage.menuCursor = gScreenModeControlStorage.stageNumber % STAGES_PER_GROUP;
        } else {
            gScreenModeControlStorage.menuCursor = 0;
        }
        break;
    }
    if (menuChoice >= -1) {
        messageCloseKind(8);
        messageCloseKind(0xC);
        placedRecordFadeOutRange(0x2A, 0x33);
    }
}

/* .rodata: the stage menu strings, after the jump tables of stageGroupMenuUpdate. */
const char gStageMenuRowPrefix[8] = " 0.";
/* JP: ×
 * EN: × (an empty stage row) */
const char gStageEmptyText[8] = "\xa1" "\xdf" "";
const char gStageFileErrorText[40] = "That stage file doesn't exist.";

/* Opens the stage menu of a group (ten rows): each row shows its stage name, or the locked text. Group 8 rows
   show the titles of the saved boards 82..91. */
void stageMenuOpen(s16 screenMode, s16 stageGroup)
{
    char rowTemplate[8];
    unsigned char *labelDigit;
    unsigned char *firstRowText;
    s32 rowIndex;
    /* kept: the byte offset (not an index) decides the address arithmetic. */
    s32 boardImageOffset;
    s32 lastRowIndex;
    s16 stageNumber;
    ScreenModeControl *screen;
    const char *rowPrefix = gStageMenuRowPrefix;
    __builtin_memcpy(rowTemplate, rowPrefix, 4);

    screen = &gScreenModeControlStorage;
    if (stageGroup == -1) {
        screen->selectedStageGroup = screen->stageNumber / STAGES_PER_GROUP;
    } else {
        screen->selectedStageGroup = stageGroup;
    }
    firstRowText = gStageMenuTexts[0];
    for (rowIndex = 0, lastRowIndex = 9, boardImageOffset = 80 * sizeof(BoardImage), labelDigit = firstRowText + 1;
         rowIndex < STAGES_PER_GROUP; boardImageOffset += sizeof(BoardImage), labelDigit += sizeof(gStageMenuTexts[0]), rowIndex++) {
        gStageMenuTexts[rowIndex][0] = 0;
        strcpy(gStageMenuTexts[rowIndex], rowTemplate);
        gStageMenuTexts[rowIndex][0] = rowIndex == lastRowIndex ? '1' : ' ';
        if (rowIndex != lastRowIndex) {
            gStageMenuTexts[rowIndex][1] = rowIndex + '1';
        } else {
            *labelDigit = '0';
        }
        if (gWorldTable->groupCounts[gScreenModeControlStorage.selectedStageGroup] - 1 < rowIndex) {
            strcat(gStageMenuTexts[rowIndex], gStageEmptyText);
        } else if (gScreenModeControlStorage.selectedStageGroup != STAGE_GROUP_SAVED) {
            strcat(gStageMenuTexts[rowIndex], TEXT_ENTRY(gScreenModeControlStorage.selectedStageGroup * STAGES_PER_GROUP + rowIndex + 99));
        } else {
            strcat(gStageMenuTexts[rowIndex], ((BoardImage *) ((u8 *) gBoardTable + boardImageOffset))[2].title);
        }
    }
    messageShow(gWorldTable->groupTexts[gScreenModeControlStorage.selectedStageGroup],
        9, 28, 52, -1, -1, 0, 0, 2.0f, 0, 0x80005F2F);
    for (rowIndex = 0; rowIndex < STAGES_PER_GROUP; rowIndex++) {
        rowTemplate[6] = rowIndex + '1';
        stageNumber = gScreenModeControlStorage.selectedStageGroup * STAGES_PER_GROUP + rowIndex;
        if ((unsigned short) stageNumber < 5 || stageNumber == 10 || stageNumber == 11 || stageNumber == 12 || stageNumber == 14 || stageNumber == 13) {
            gScreenModeControlStorage.menuTexts[rowIndex] = messageShow(gStageMenuTexts[rowIndex], 9,
                rowIndex * 8 + 40, rowIndex * 32 + 100, -1, -1, 0, 0, 2.0f, 0, 0x80273F5F);
            gScreenModeControlStorage.menuTextColors[rowIndex] = 0x80273F5F;
            if (optionStageBitTest(gScreenModeControlStorage.selectedStageGroup * STAGES_PER_GROUP + rowIndex) == 1) {
                textStepSetVisibility(&gScreenModeControlStorage.messageTable.messages[
                    gScreenModeControlStorage.menuTexts[rowIndex]].step, 0.75f);
                {
                    s16 randomX = Get_Rnd(0, 512);
                    s16 randomY = Get_Rnd(0, 448);

                    placedRecordSetup(rowIndex, 73, randomX, randomY, 4.0f, 0, -1);
                }
                placedRecordSetScale(rowIndex, 1.0f, 8.0f);
                placedRecordSetAlpha(rowIndex, 255.0f, Get_Rnd(4, 32));
                placedRecordSetTarget(rowIndex, rowIndex * 8 + 20, rowIndex * 32 + 116, 4.0f, 4.0f);
                gScreenModeControlStorage.menuTextColors[rowIndex] = 0x70273F5F;
            }
        } else {
            gScreenModeControlStorage.menuTexts[rowIndex] = messageShow(gStageMenuTexts[rowIndex], 9,
                rowIndex * 8 + 40, rowIndex * 32 + 100, -1, -1, 0, 0, 2.0f, 0, 0x80272F5F);
            gScreenModeControlStorage.menuTextColors[rowIndex] = 0x80272F5F;
            if (optionStageBitTest(gScreenModeControlStorage.selectedStageGroup * STAGES_PER_GROUP + rowIndex) == 1) {
                textStepSetVisibility(&gScreenModeControlStorage.messageTable.messages[
                    gScreenModeControlStorage.menuTexts[rowIndex]].step, 0.75f);
                {
                    s16 randomX = Get_Rnd(0, 512);
                    s16 randomY = Get_Rnd(0, 448);

                    placedRecordSetup(rowIndex, 73, randomX, randomY, 4.0f, 0, -1);
                }
                placedRecordSetScale(rowIndex, 1.0f, 8.0f);
                placedRecordSetAlpha(rowIndex, 255.0f, Get_Rnd(4, 32));
                placedRecordSetTarget(rowIndex, rowIndex * 8 + 20, rowIndex * 32 + 116, 4.0f, 4.0f);
                gScreenModeControlStorage.menuTextColors[rowIndex] = 0x60272F5F;
            }
        }
    }
    gScreenModeControlStorage.menuTexts[rowIndex] = -1;
    gScreenModeControlStorage.countdownTicks = 0;
    gScreenModeControlStorage.returnScreenMode = gScreenModeControlStorage.screenMode;
    gScreenModeControlStorage.screenMode = screenMode;
    if (gScreenModeControlStorage.selectedStageGroup >= STAGE_GROUP_COUNT) {
        gScreenModeControlStorage.selectedStageGroup = 0;
    }
    gScreenModeControlStorage.stageMenuCount = gWorldTable->groupCounts[
        gScreenModeControlStorage.selectedStageGroup];
    gsMenuDimFadeSet(1);
}

/* Stage menu input (ten stages, three columns): a stage in column 0 is loaded for play or into the editor, or the
   edited board is saved over it (editor save screen); in the popup the columns show the description, the best time and
   the best score of the stage. Cancel goes to the group menu (or back to the editor menu from the save screen). */
void stageMenuUpdate(void)
{
    s16 placedRecordIndex;
    s16 stageNumber;
    s16 textHandle;
    s16 menuChoice;
    TransformPosition position;

    if (Get_Rnd(0, 1) == 0) {
        placedRecordIndex = Get_Rnd(0, 9);
        placedRecordSetScale(placedRecordIndex, Get_Rnd(50, 150) / 100.0f, 4.0f);
    }
    menuChoice = menuCursorUpdate(-0x40, 0x38, 3, STAGES_PER_GROUP, 1);
    switch (menuChoice) {
    case -2:
        break;
    case -1:
        switch (gScreenModeControlStorage.screenMode) {
        case SCREEN_STAGE_MENU_FROM_MAIN:
            stageGroupMenuOpen(SCREEN_GROUP_MENU_FROM_MAIN);
            menuCursorInit(1);
            break;
        case SCREEN_STAGE_MENU_FROM_PAUSE:
            stageGroupMenuOpen(SCREEN_GROUP_MENU_FROM_PAUSE);
            menuCursorInit(1);
            break;
        case SCREEN_STAGE_MENU_FROM_STAGE_START:
            stageGroupMenuOpen(SCREEN_GROUP_MENU_FROM_STAGE_START);
            menuCursorInit(1);
            break;
        case SCREEN_STAGE_MENU_FROM_RESULT:
            stageGroupMenuOpen(SCREEN_GROUP_MENU_FROM_RESULT);
            menuCursorInit(1);
            break;
        case SCREEN_STAGE_MENU_EDITOR_LOAD:
            stageGroupMenuOpen(SCREEN_GROUP_MENU_EDITOR_LOAD);
            menuCursorInit(1);
            break;
        case SCREEN_STAGE_MENU_EDITOR_SAVE:
            editorMenuOpen();
            menuCursorInit(1);
            break;
        }
        break;
    case -3:
        messageCloseKind(0xC);
        textHandle = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.vector.x = gScreenModeControlStorage.textX[textHandle] + gScreenModeControlStorage.textWidth[textHandle] - 20.0f;
        position.vector.y = gScreenModeControlStorage.menuCursor * 32.0f + 20.0f + 100.0f;
        position.vector.z = 0.0f;
        position.vector.w = 1.0f;
        switch (gScreenModeControlStorage.menuColumn) {
        case 0:
            messageShowEntry(0xC7 + gScreenModeControlStorage.selectedStageGroup * STAGES_PER_GROUP
                             + gScreenModeControlStorage.menuCursor,
                0xC, 0x120, 0x60, -1, -1, 0, &position.vector, 1.0f, 0, -1);
            break;
        case 1:
            bestTimesFormat(gScreenModeControlStorage.selectedStageGroup * STAGES_PER_GROUP + gScreenModeControlStorage.menuCursor,
                          gBestTimesText, 0x3D);
            messageShow(gBestTimesText, 0xC, 0x130, 0x60, -1, -1, 0, &position.vector, 1.0f, 0, -1);
            break;
        case 2:
            bestScoresFormat(gScreenModeControlStorage.selectedStageGroup * STAGES_PER_GROUP + gScreenModeControlStorage.menuCursor,
                          gBestScoresText, 0x3D);
            messageShow(gBestScoresText, 0xC, 0x130, 0x60, -1, -1, 0, &position.vector, 1.0f, 0, -1);
            break;
        }
        break;
    default:
        stageNumber = gScreenModeControlStorage.selectedStageGroup * STAGES_PER_GROUP + menuChoice / 3;
        switch (gScreenModeControlStorage.screenMode) {
        case SCREEN_STAGE_MENU_FROM_MAIN:
        case SCREEN_STAGE_MENU_FROM_PAUSE:
        case SCREEN_STAGE_MENU_FROM_STAGE_START:
        case SCREEN_STAGE_MENU_FROM_RESULT:
            if (boardLoadStageFile(-1, stageNumber) == 1) {
                boardLoadStart(stageNumber, 1);
                gsMenuDimFadeSet(0);
            } else {
                messageLogAdd(gStageFileErrorText);
            }
            break;
        case SCREEN_STAGE_MENU_EDITOR_LOAD:
            if (boardLoadStageFile(-1, stageNumber) == 1) {
                boardLoadStart(stageNumber, 0);
                editorMenuOpen();
                menuCursorInit(1);
                gsMenuDimFadeSet(0);
            } else {
                messageLogAdd(gStageFileErrorText);
            }
            break;
        case SCREEN_STAGE_MENU_EDITOR_SAVE:
            boardSaveStageFile(0, stageNumber);
            editorMenuOpen();
            menuCursorInit(1);
            break;
        }
        break;
    }
    if (menuChoice >= -1) {
        messageCloseKind(9);
        messageCloseKind(0xC);
        placedRecordFadeOutRange(0, 9);
    }
}

/* Opens the result screen (0x12) of the stage just played: its title, the best time and score texts, the menu
   and the stage's bit in the second bitmap (optionStageBitSet). */
void resultMenuOpen(void)
{
    s32 i;
    s32 resultTextCount;
    Vector4 position;

    placedRecordFadeOutRange(0x2A, 0x49);
    messageCloseKind(0x12);
    messageCloseKind(0x15);
    messageCloseKind(0x11);
    messageShowEntry(0x283, 4, 0x60, 0x10, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    bestTimesFormat(gScreenModeControlStorage.stageNumber, gResultTimesText, 0x3D);
    bestScoresFormat(gScreenModeControlStorage.stageNumber, gResultScoresText, 0x3D);
    messageShow(gResultTimesText, 4, 0x60, 0x48, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
    messageShow(gResultScoresText, 4, 0x130, 0x48, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
    if (!optionStageBitTest(gScreenModeControlStorage.stageNumber)) {
        gScreenModeControlStorage.modeBits |= SCREEN_MODE_FIRST_CLEAR;
    }
    optionStageBitSet(gScreenModeControlStorage.stageNumber);
    stageGroupClearReward(gScreenModeControlStorage.stageNumber);
    if (stageMilestoneCheck(1) == 0) {
        for (i = 0; i < 3; i++) {
            gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x284 + i, 4, 0x30, 0x118 + i * 0x28, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
            gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
        }
        gScreenModeControlStorage.menuTexts[i] = -1;
        gScreenModeControlStorage.countdownTicks = 0;
        resultTextCount = 3;
    } else {
        gScreenModeControlStorage.menuTexts[0] = messageShowEntry(0x28A, 4, 0x30, 0x118, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[0] = 0x802F4F5F;
        gScreenModeControlStorage.menuTexts[1] = -1;
        gScreenModeControlStorage.countdownTicks = 1;
        resultTextCount = 1;
    }
    if (gScreenModeControlStorage.resultRows[0] >= 0) {
        position.x = 112.0f;
        position.y = gScreenModeControlStorage.resultRows[0] * 32.0f + 120.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        gScreenModeControlStorage.menuTexts[resultTextCount] = messageShowEntry(0x28C, 4, 8, 0xE8, -1, -1, 0, &position, 1.0f, 0, 0x6C000F3F);
        gScreenModeControlStorage.menuTextColors[resultTextCount] = 0x6C000F3F;
        gScreenModeControlStorage.menuTexts[resultTextCount + 1] = -1;
        soundPlay(-1, 2, gScreenModeControlStorage.resultRows[0] == 0 ? 5 : 6);
    }
    if (gScreenModeControlStorage.resultRows[1] >= 0) {
        position.x = 312.0f;
        position.y = gScreenModeControlStorage.resultRows[1] * 32.0f + 120.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        gScreenModeControlStorage.menuTexts[resultTextCount + 1] = messageShowEntry(0x28C, 4, 0xD0, 0xE8, -1, -1, 0, &position, 1.0f, 0, 0x6C000F3F);
        gScreenModeControlStorage.menuTextColors[resultTextCount + 1] = 0x6C000F3F;
        gScreenModeControlStorage.menuTexts[resultTextCount + 2] = -1;
        soundPlay(-1, 2, gScreenModeControlStorage.resultRows[1] == 0 ? 5 : 6);
    }
    gScreenModeControlStorage.screenMode = SCREEN_RESULT_MENU;
    gsMenuDimFadeSet(1);
}

/* Result screen input: the entries pulse their colour; the first entry plays the next stage (or leaves when a
   stage milestone is reached), the second opens the stage menu, the third returns to the title. */
void resultMenuUpdate(void)
{
    s32 resultTextCount;
    s16 red;
    s16 green;
    s16 blue;
    unsigned char *colorBytes;
    int *colorWords;
    s32 menuChoice;
    s32 textHandle;
    TransformPosition position;

    if (gScreenModeControlStorage.countdownTicks == 0) {
        resultTextCount = 3;
    } else {
        resultTextCount = 1;
    }
    /* kept: the colour words are read from waveStep + 0x50, the menu text colours. */
    colorWords = &gScreenModeControlStorage.waveStep;
    colorBytes = (u8 *) ((resultTextCount * (int) sizeof(int) + 0x50) + (u32) colorWords);
    red = colorBytes[0];
    green = colorBytes[1];
    blue = colorBytes[2];
    red = red + (191 - red) * __builtin_fabs((127 - gScreenModeControlStorage.colorPulseFrame)) * 0.0078125;
    green = green + (191 - green) * __builtin_fabs((127 - gScreenModeControlStorage.colorPulseFrame)) * 0.0078125;
    blue = blue + (191 - blue) * __builtin_fabs((127 - gScreenModeControlStorage.colorPulseFrame)) * 0.0078125;
    if (gScreenModeControlStorage.menuTexts[resultTextCount] != -1) {
        textStepSetColourText(&gScreenModeControlStorage.messageTable.messages[gScreenModeControlStorage.menuTexts[resultTextCount]].step,
            ((blue << 16) + (green << 8) + red) |
            (colorWords[gScreenModeControlStorage.menuCursor + 20] & 0xFF000000));
    }
    if (gScreenModeControlStorage.menuTexts[resultTextCount + 1] != -1) {
        textStepSetColourText(&gScreenModeControlStorage.messageTable.messages[gScreenModeControlStorage.menuTexts[resultTextCount + 1]].step,
            ((blue << 16) + (green << 8) + red) |
            (colorWords[gScreenModeControlStorage.menuCursor + 20] & 0xFF000000));
    }
    menuChoice = menuCursorUpdate(-0x10, 0x38, 1, resultTextCount, 0);
    switch (menuChoice) {
    case -3:
        messageCloseKind(0xC);
        textHandle = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.vector.y = gScreenModeControlStorage.menuCursor * 40.0f + 20.0f + 280.0f;
        position.vector.x = gScreenModeControlStorage.textX[textHandle] + gScreenModeControlStorage.textWidth[textHandle] - 20.0f;
        position.vector.z = 0.0f;
        position.vector.w = 1.0f;
        if (resultTextCount == 3) {
            messageShowEntry(0x287 + gScreenModeControlStorage.menuCursor,
                0xC, 0x110, 0x130, -1, -1, 0, &position.vector, 1.0f, 0, -1);
        } else {
            messageShowEntry(0x28B, 0xC, 0x110, 0x130, -1, -1, 0, &position.vector, 1.0f, 0, -1);
        }
        break;
    case -2:
        break;
    case -1:
        break;
    case 0:
        if (stageMilestoneCheck(0) == 0) {
            boardLoadStart(gScreenModeControlStorage.stageNumber + 1, 1);
            gsMenuDimFadeSet(0);
        }
        break;
    case 1:
        stageMenuOpen(SCREEN_STAGE_MENU_FROM_RESULT, -1);
        menuCursorInit(0);
        break;
    case 2:
        titleScreenOpen();
        gsMenuDimFadeSet(0);
        break;
    }
    if (menuChoice >= 0) {
        messageCloseKind(4);
        messageCloseKind(0xC);
        placedRecordFadeOutRange(0x6B, 0x7D);
    }
}

/* Opens the stage start menu (screen 0x0E): three entries, and a fourth one (the stage hint) unless the hint text starts
   with 'N' (NoHint!). */
void stageStartMenuOpen(void)
{
    s32 i;

    placedRecordFadeOutRange(0x2A, 0x49);
    messageShowEntry(0x28D, 5, 0x60, 0x84, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (i = 0; i < 3; i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x28E + i, 5, 0x30, 0xC8 + i * 0x28, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    if (gTextData[gTextOffsets[STAGE_HINT_TEXT_FIRST + gScreenModeControlStorage.stageNumber]] == 'N') {
        gScreenModeControlStorage.menuTexts[3] = -1;
    } else {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x28E + i, 5, 0x30, 0xC8 + i * 0x28, -1, -1, 0, 0, 2.0f, 0, 0x80272F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x80272F5F;
        gScreenModeControlStorage.menuTexts[4] = -1;
    }
    gScreenModeControlStorage.screenMode = SCREEN_STAGE_START_MENU;
    gScreenModeControlStorage.countdownTicks = 0;
    gsMenuDimFadeSet(1);
}

/* Stage start menu input: 0 starts the stage, 1 returns to the stage menu, 2 leaves to the title, 3 adds a
   random text to the message log and keeps the menu open. */
void stageStartMenuUpdate(void)
{
    s16 menuChoice;
    s16 textHandle;
    Vector4 position;

    menuChoice = menuCursorUpdate(-0x10, 0x38, 1,
        gTextData[gTextOffsets[STAGE_HINT_TEXT_FIRST + gScreenModeControlStorage.stageNumber]] == 'N' ? 3 : 4, 0);
    switch (menuChoice) {
    case -3:
        messageCloseKind(0xC);
        textHandle = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.x = gScreenModeControlStorage.textX[textHandle] + gScreenModeControlStorage.textWidth[textHandle] - 20.0f;
        position.y = gScreenModeControlStorage.menuCursor * 40.0f + 200.0f + 20.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        if (gScreenModeControlStorage.menuCursor != 3) {
            messageShowEntry(0x292 + gScreenModeControlStorage.menuCursor, 0xC, 0x100, 0xE0, -1, -1, 0, &position,
                             1.0f, 0, -1);
        } else {
            messageShowEntry(STAGE_HINT_TEXT_FIRST + gScreenModeControlStorage.stageNumber, 0xC, 0xE8, 0xE0, -1, -1, 0, &position, 1.0f, 0, -1);
        }
        break;
    case 0:
        boardLoadStart(gScreenModeControlStorage.stageNumber, 1);
        gsMenuDimFadeSet(0);
        gScreenModeControlStorage.modeBits |= 0x10000;
        break;
    case 1:
        stageMenuOpen(SCREEN_STAGE_MENU_FROM_STAGE_START, -1);
        menuCursorInit(0);
        break;
    case 2:
        titleScreenOpen();
        gsMenuDimFadeSet(0);
        break;
    case 3:
        menuChoice = -2;
        messageLogAddEntry(Get_Rnd(0, 0x1C) + 0x1D9);
        break;
    }
    if (menuChoice >= 0) {
        messageCloseKind(5);
        messageCloseKind(0xC);
        placedRecordFadeOutRange(0x6B, 0x7D);
        gsMenuDimFadeSet(0);
    }
}

/* Returns 1 when the stage just cleared (stageNumber) is stage 89, completes a group or unlocks one.
   With queryOnly 0 it also shows the milestone texts and enters screen SCREEN_MILESTONE (37). */
s32 stageMilestoneCheck(signed char queryOnly)
{
    s32 isMilestone;
    s16 stageNumber;

    isMilestone = 0;
    /* kept: the do { } while (0) decides the emitted prologue order. */
    do {
        stageNumber = gScreenModeControlStorage.stageNumber;
        if (stageNumber == STAGE_MILESTONE_SPECIAL) {
            if (!queryOnly) {
                recordTextShowEntry(0x38F, 0x1A, 0x1F, 0xC0, 0x1E, 1.0f, 0, -1);
                recordTextShowEntry(0x390, 0x2A, 0x54, 0xE0, 0x14, 0.6f, 0, -1);
                messageShowEntry(0x30A, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
            }
            isMilestone = 1;
        } else if (gScreenModeControlStorage.modeBits & SCREEN_MODE_FIRST_CLEAR) {
            if (optionStageBitRangeAllSet(0, 59) == 1) {
                if (!queryOnly) {
                    recordTextShowEntry(0x391, 0x1A, 0x1F, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x392, 0x2A, 0x54, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x303, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                isMilestone = 1;
            } else if (optionStageBitRangeAllSet(0, 49) == 1 && gScreenModeControlStorage.stageNumber < 50) {
                if (!queryOnly) {
                    recordTextShowEntry(0x393, 0x1A, 0x1F, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x394, 0x2A, 0x5E, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x304, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                    gScreenModeControlStorage.unlockedStages = 6;
                }
                isMilestone = 1;
            } else if (optionStageBitRangeAllSet(gScreenModeControlStorage.stageNumber - gScreenModeControlStorage.stageNumber % STAGES_PER_GROUP,
                gScreenModeControlStorage.stageNumber - gScreenModeControlStorage.stageNumber % STAGES_PER_GROUP + 9) == 0) {
                if (gScreenModeControlStorage.stageNumber % STAGES_PER_GROUP == 9) {
                    if (!queryOnly) {
                        recordTextShowEntry(0x395, 0x1A, 0x6A, 0xC0, 0x1E, 1.0f, 0, -1);
                        recordTextShowEntry(0x396, 0x2A, 0x72, 0xE0, 0x14, 0.6f, 0, -1);
                        messageShowEntry(0x309, 0x21, 0x50, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                    }
                    isMilestone = 1;
                }
            } else if (optionStageBitRangeAllSet(0, gScreenModeControlStorage.unlockedStages * STAGES_PER_GROUP - 1) == 0) {
                if (!queryOnly) {
                    recordTextShowEntry(0x397, 0x1A, 0x1F, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x398, 0x2A, 0x5E, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x305, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                isMilestone = 1;
            } else if (gScreenModeControlStorage.unlockedStages * STAGES_PER_GROUP - 1 <= gScreenModeControlStorage.stageNumber / STAGES_PER_GROUP * 10 + 9) {
                if (!queryOnly) {
                    recordTextShowEntry(0x399, 0x1A, 0x1F, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x39A, 0x2A, 0x4A, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x306, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                isMilestone = 1;
            } else if (optionStageBitRangeAllSet(gScreenModeControlStorage.stageNumber - gScreenModeControlStorage.stageNumber % STAGES_PER_GROUP,
                gScreenModeControlStorage.stageNumber - gScreenModeControlStorage.stageNumber % STAGES_PER_GROUP + 9) == 1) {
                if (!queryOnly) {
                    recordTextShowEntry(0x39B, 0x1A, 0x1F, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x39C, 0x2A, 0x5E, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x305, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                isMilestone = 1;
            }
        } else if (gScreenModeControlStorage.stageNumber % STAGES_PER_GROUP == 9) {
            if (optionStageBitRangeAllSet(gScreenModeControlStorage.stageNumber - gScreenModeControlStorage.stageNumber % STAGES_PER_GROUP,
                gScreenModeControlStorage.stageNumber - gScreenModeControlStorage.stageNumber % STAGES_PER_GROUP + 9) == 0) {
                if (!queryOnly) {
                    recordTextShowEntry(0x39D, 0x1A, 0x4C, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x39E, 0x2A, 0x5E, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x307, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                isMilestone = 1;
            } else if (optionStageBitRangeAllSet(0, gScreenModeControlStorage.unlockedStages * STAGES_PER_GROUP - 1) == 0) {
                if (!queryOnly) {
                    recordTextShowEntry(0x39F, 0x1A, 0x4C, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x3A0, 0x2A, 0x5E, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x305, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                isMilestone = 1;
            } else if (gScreenModeControlStorage.stageNumber >= gScreenModeControlStorage.unlockedStages * STAGES_PER_GROUP - 1) {
                if (!queryOnly) {
                    recordTextShowEntry(0x3A1, 0x1A, 0x4C, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x3A2, 0x2A, 0x4A, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x308, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                isMilestone = 1;
            } else {
                if (!queryOnly) {
                    recordTextShowEntry(0x3A3, 0x1A, 0x4C, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x3A4, 0x2A, 0x72, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x308, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                isMilestone = 1;
            }
        }
        if (!queryOnly) {
            gScreenModeControlStorage.screenMode = SCREEN_MILESTONE;
            gScreenModeControlStorage.countdownTicks = 0;
            if (isMilestone == 1) {
                soundPlay(-1, 2, 4);
                soundDefaultSlotReset();
                gsMenuDimFadeSet(1);
                placedRecordFadeOutRange(0x4A, 0x52);
                characterVoicePlay(Get_Rnd(0, 3), 5);
            }
        }
    } while (0);

    return isMilestone;
}

/* Waits for the confirm or start button, then closes the screen and starts a 120-frame countdown. */
void screenContinueOnButton(void)
{
    if (PadData[0].heldAndPressed & PAD_PRESSED(PAD_START | PAD_CIRCLE)) {
        messageCloseKind(0x21);
        placedRecordFadeOutRange(0x1A, 0x29);
        placedRecordFadeOutRange(0x2A, 0x49);
        soundPlay(-1, 5, 2);
        screenCountdownStart(SCREEN_COUNTDOWN_FRAMES);
        gsMenuDimFadeSet(0);
    }
}

void testPlayPauseMenuOpen(void);

/* Opens the pause menu (screen 0x0A); while test playing an edited board, the test play version. */
void pauseMenuOpen(void)
{
    s32 lane;
    s32 i;

    for (lane = 0; lane < LIFT_LANE_COUNT; lane++) {
        gScreenModeControlStorage.liftPad[lane] = gOptionWords.liftPad[lane];
    }
    if (gScreenModeControlStorage.modeBits & SCREEN_MODE_TEST_PLAY) {
        testPlayPauseMenuOpen();
        return;
    }
    messageShowEntry(0x295, 2, 0x80, 0x30, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (i = 0; i < (gMasterCodeActive == 1 ? 7 : 6); i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x296 + i, 2, 0x30, 0x64 + i * 0x28, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    gScreenModeControlStorage.menuTexts[i] = -1;
    gScreenModeControlStorage.screenMode = SCREEN_PAUSE_MENU;
    soundPlay(-1, 5, 0x1A);
    gsMenuDimFadeSet(1);
}

/* Pause menu input: 0 continue, 1 retry, 2 stage menu, 3 options, 4 help pages, 5 title, 6 board editor (master
   code only). */
void pauseMenuUpdate(void)
{
    s16 menuChoice;
    s16 textHandle;
    Vector4 position;

    if (gScreenModeControlStorage.modeBits & SCREEN_MODE_TEST_PLAY) {
        testPlayPauseMenuUpdate();
        return;
    }
    menuChoice = menuCursorUpdate(-0x10, 0x38, 1, gMasterCodeActive == 1 ? 7 : 6, 1);
    switch (menuChoice) {
    case -1:
        gScreenModeControlStorage.screenMode = SCREEN_PLAY;
        gsMenuDimFadeSet(0);
        gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_PAUSED;
        break;
    case -3:
        messageCloseKind(0xC);
        textHandle = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.x = gScreenModeControlStorage.textX[textHandle] + gScreenModeControlStorage.textWidth[textHandle] - 16.0f;
        position.y = gScreenModeControlStorage.menuCursor * 40.0f + 20.0f + 100.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        messageShowEntry(0x29D + gScreenModeControlStorage.menuCursor, 0xC, 0xE0, 0xC0, -1, -1, 0, &position, 1.0f, 0,
                         -1);
        break;
    case 0:
        gScreenModeControlStorage.screenMode = SCREEN_PLAY;
        gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_PAUSED;
        break;
    case 1:
        boardLoadStart(gScreenModeControlStorage.stageNumber, 1);
        gsMenuDimFadeSet(0);
        gScreenModeControlStorage.modeBits |= 0x10000;
        break;
    case 2:
        stageMenuOpen(SCREEN_STAGE_MENU_FROM_PAUSE, -1);
        menuCursorInit(0);
        break;
    case 3:
        optionMenuOpen(gScreenModeControlStorage.screenMode);
        menuCursorInit(1);
        break;
    case 4:
        helpPagesOpen();
        menuCursorInit(1);
        break;
    case 5:
        titleScreenOpen();
        gsMenuDimFadeSet(0);
        break;
    case 6:
        boardEditorOpen(1);
        break;
    }
    if (menuChoice >= -1) {
        messageCloseKind(2);
        messageCloseKind(0xC);
        gsMenuDimFadeSet(0);
        if (menuChoice == -1 || menuChoice == 0) {
            gScreenModeControlStorage.inputDelayTicks = MENU_INPUT_DELAY_FRAMES;
        }
    }
}

/* Opens the pause menu of a test play (an edited board). */
void testPlayPauseMenuOpen(void)
{
    s32 i;

    messageShowEntry(0x2A4, 2, 0x80, 0x30, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (i = 0; i < 5; i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x2A5 + i, 2, 0x30, 0x64 + i * 0x28, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    gScreenModeControlStorage.menuTexts[i] = -1;
    gScreenModeControlStorage.screenMode = SCREEN_PAUSE_MENU;
    soundPlay(-1, 5, 0x1A);
    gsMenuDimFadeSet(1);
}

/* Pause menu input of a test play: 0 continue, 1 restart the test (needs a kind C cell), 2 options, 3 help
   pages, 4 board editor. */
void testPlayPauseMenuUpdate(void)
{
    s16 menuChoice;
    s16 textHandle;
    Vector4 position;

    menuChoice = menuCursorUpdate(-0x10, 0x38, 1, 5, 1);
    switch (menuChoice) {
    case -3:
        messageCloseKind(0xC);
        textHandle = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.x = gScreenModeControlStorage.textX[textHandle] + gScreenModeControlStorage.textWidth[textHandle] - 16.0f;
        position.y = gScreenModeControlStorage.menuCursor * 40.0f + 20.0f + 100.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        messageShowEntry(0x2AA + gScreenModeControlStorage.menuCursor, 0xC, 0xF0, 0xC0, -1, -1, 0, &position, 1.0f, 0,
                         -1);
        break;
    case -1:
    case 0:
        gScreenModeControlStorage.screenMode = SCREEN_PLAY;
        gsMenuDimFadeSet(0);
        gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_PAUSED;
        break;
    case 1:
        if (boardLacksKindC() != 1) {
            gScreenModeControlStorage.screenMode = SCREEN_PLAY;
            actorTableRemoveRange(-1, -1);
            boardPlayStart();
            gScreenModeControlStorage.modeBits |= SCREEN_MODE_TEST_PLAY;
            gsMenuDimFadeSet(0);
        }
        break;
    case 2:
        optionMenuOpen(gScreenModeControlStorage.screenMode);
        menuCursorInit(1);
        break;
    case 3:
        helpPagesOpen();
        menuCursorInit(1);
        break;
    case 4:
        boardEditorOpen(1);
        break;
    }
    if (menuChoice >= -1) {
        messageCloseKind(2);
        messageCloseKind(0xC);
        gsMenuDimFadeSet(0);
        if (menuChoice == -1 || menuChoice == 0) {
            gScreenModeControlStorage.inputDelayTicks = MENU_INPUT_DELAY_FRAMES;
        }
    }
}

/* Opens the stage ready screen (0x0D) when START is pressed during play; shows its three texts. */
void stageReadyOpen(void)
{
    gScreenModeControlStorage.screenMode = SCREEN_STAGE_READY;
    gScreenModeControlStorage.countdownTicks = 0;
    recordTextShowEntry(0x389, 0x2A, 0x150, 0x160, 0x20, 1.0f, 0, -1);
    recordTextShowEntry(0x38A, 0x2F, 0x150, 0x180, 0x20, 1.0f, 0, -1);
    recordTextShowEntry(0x38B, 0x34, 0x130, 0x1A2, 0x20, 1.0f, 0, -1);
    soundPlay(-1, 5, 0x1A);
}

extern char gLiftPadText[];

/* Screen 13, before and between play: the buttons assign the lift lanes to their controller, the camera moves
   freely; start restores the saved assignments and starts play. */
void stageReadyUpdate(void)
{
    u16 laneButtons[4] = {PAD_CIRCLE, PAD_CROSS, PAD_TRIANGLE, PAD_SQUARE};
    s16 placedRecordIndex;
    s32 port;
    s32 lane;
    s32 assignmentChanged = 0;
    s32 liftPadSum;
    f32 scaleDivisor = 100.0f;

    placedRecordIndex = Get_Rnd(0, 16) + 42;
    placedRecordSetScale(placedRecordIndex, Get_Rnd(50, 150) / scaleDivisor, 4.0f);
    placedRecordIndex = Get_Rnd(0, 16) + 42;
    placedRecordSetScale(placedRecordIndex, Get_Rnd(50, 150) / scaleDivisor, 4.0f);
    placedRecordIndex = Get_Rnd(0, 8) + 74;
    placedRecordSetScale(placedRecordIndex, Get_Rnd(50, 150) / 200.0f, 4.0f);
    if (PadData[0].rightY > 0 || PadData[0].rightX != 0
        || PadData[0].leftY > 0 || PadData[0].leftX != 0) {
        gScreenModeControlStorage.modeBits &= ~0x40;
    }
    for (port = 0; port < 2; port++) {
        s32 pressedButtons = PadData[port].pressed;

        for (lane = 0; lane < LIFT_LANE_COUNT; lane++) {
            if (pressedButtons & laneButtons[lane]) {
                gScreenModeControlStorage.liftPad[lane] = port;
                gLiftPadText[16 + lane * 8] = port + '1';
                gOptionWords.liftPad[lane] = port;
                if (gScreenModeControlStorage.countdownTicks == 0) {
                    gScreenModeControlStorage.countdownTicks = 1;
                }
                assignmentChanged = 1;
            }
        }
    }
    if (assignmentChanged == 1) {
        liftPadSum = gScreenModeControlStorage.liftPad[0] + gScreenModeControlStorage.liftPad[1]
            + gScreenModeControlStorage.liftPad[2] + gScreenModeControlStorage.liftPad[3];
        if (liftPadSum == 0 || liftPadSum == LIFT_LANE_COUNT) {
            gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_LANES_SPLIT;
            backgroundNetColorPresetSet(gScreenModeControlStorage.stageNumber / STAGES_PER_GROUP);
        } else {
            gScreenModeControlStorage.modeBits |= SCREEN_MODE_LANES_SPLIT;
            gScreenModeControlStorage.score[1] = 0;
            gScreenModeControlStorage.score[0] = 0;
            backgroundNetColorTargetSet(127.0f, 127.0f, 127.0f);
        }
    }
    if (gScreenModeControlStorage.countdownTicks == 1) {
        messageShow(gLiftPadText, 30, 16, 48, -1, -1, 0, 0, 2.0f, 4, 0x802F4F5F);
        for (lane = 0; lane < LIFT_LANE_COUNT; lane++) {
            /* stores the port variable (2 after the loop above) into every lane: game behaviour, kept */
            gScreenModeControlStorage.liftPad[lane] = port;
            gLiftPadText[16 + lane * 8] = gOptionWords.liftPad[lane] + '1';
            if (gScreenModeControlStorage.countdownTicks == 0) {
                gScreenModeControlStorage.countdownTicks = 1;
            }
        }
        gScreenModeControlStorage.countdownTicks = 2;
    }
    if ((PadData[0].heldAndPressed & (PAD_R2 | PAD_R1)) == (PAD_R2 | PAD_R1)) {
        transformSlotSetup(4, 44, &gScreenModeControlStorage.cameraFocus.vector, 0.5f);
        gTransformPool->slots[4].position.vector.w = 1.0f;
    } else {
        gTransformPool->slots[4].kind = -1;
    }
    if ((PadData[0].pressed & PAD_SELECT) || (PadData[1].pressed & PAD_SELECT)) {
        messageLogAddEntry(Get_Rnd(0, 28) + 0x1D9);
    }
    if ((PadData[0].pressed & PAD_START) || (PadData[1].pressed & PAD_START)) {
        gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_PAUSED;
        gScreenModeControlStorage.screenMode = SCREEN_PLAY;
        gScreenModeControlStorage.modeBits &= ~0x40;
        messageCloseKind(30);
        placedRecordFadeOutRange(42, 58);
        {
            s32 liftPadIndex;

            for (liftPadIndex = 0; liftPadIndex < LIFT_LANE_COUNT; liftPadIndex++) {
                gScreenModeControlStorage.liftPad[liftPadIndex] = gOptionWords.liftPad[liftPadIndex];
            }
        }
        soundPlay(-1, 5, 26);
        gTransformPool->slots[4].kind = -1;
        gScreenModeControlStorage.inputDelayTicks = MENU_INPUT_DELAY_FRAMES;
    }
}

/* Opens the options screen: the ten option names and their current values. */
void optionMenuOpen(s16 screenMode)
{
    s32 i;
    s32 liftPadIndex;
    s32 optionSetting;

    messageShowEntry(0x2AF, 3, 128, 8, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (i = 0; i < 10; i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(i + 0x2B1, 3, 16, 48 + i * 32, -1, -1, 0, 0, 2.0f, 0,
                                                                  0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    gScreenModeControlStorage.menuTexts[i] = -1;
    messageShowEntry(0x2B0, 13, 288, 248, -1, -1, 0, 0, 2.0f, 0, 0x803F3F5F);
    if (gOptionWords.flags & OPTION_FLAG_SETTING_SET) {
        if (gOptionWords.flags & OPTION_FLAG_SETTING_SECOND) {
            optionSetting = 1;
        } else {
            optionSetting = 0;
        }
    } else {
        optionSetting = 2;
    }
    gScreenModeControlStorage.optionValueTexts[0] = messageShowEntry(gOptionWords.reverseCameraX + 0x2C5,
        3, 224, 48, -1, -1, 0, 0, 2.0f, 0, -1);
    gScreenModeControlStorage.optionValueTexts[1] = messageShowEntry(gOptionWords.reverseCameraY + 0x2C5,
        3, 224, 80, -1, -1, 0, 0, 2.0f, 0, -1);
    gScreenModeControlStorage.optionValueTexts[2] = messageShowEntry(gOptionWords.cameraSpeed + 0x2C7,
        3, 224, 112, -1, -1, 0, 0, 2.0f, 0, -1);
    gScreenModeControlStorage.optionValueTexts[3] = messageShowEntry(
        gOptionWords.confirmButton != PAD_CIRCLE ? 0x2CB : 0x2CA, 3, 224, 144, -1, -1, 0, 0, 2.0f, 0, -1);
    gScreenModeControlStorage.optionValueTexts[4] = messageShowEntry(gOptionWords.flags & 0x1000 ? 0x2CD : 0x2CC,
        3, 224, 176, -1, -1, 0, 0, 2.0f, 0, -1);
    gScreenModeControlStorage.optionValueTexts[5] = messageShowEntry(optionSetting + 0x2CE,
        3, 224, 208, -1, -1, 0, 0, 2.0f, 0, -1);
    for (liftPadIndex = 0; liftPadIndex < LIFT_LANE_COUNT; liftPadIndex++) {
        gScreenModeControlStorage.optionValueTexts[6 + liftPadIndex] =
            messageShowEntry(gOptionWords.liftPad[liftPadIndex] + 0x2D1, 3, 224, 240 + liftPadIndex * 32, -1, -1, 0, 0, 2.0f, 0, -1);
    }
    if (screenMode != -1) {
        gScreenModeControlStorage.returnScreenMode = gScreenModeControlStorage.screenMode;
    }
    gScreenModeControlStorage.screenMode = SCREEN_OPTIONS;
    gsMenuDimFadeSet(1);
}

/* Options input: triangle resets the option under the cursor to its default; cross and circle change it (the
   fifth entry cycles three settings, entries 6..9 toggle the lift pads). */
void optionMenuUpdate(void)
{
    s16 menuChoice;
    s16 textHandle;
    s32 optionSetting;
    Vector4 position;

    gScreenModeControlStorage.modeBits &= ~0x40;
    menuChoice = menuCursorUpdate(-16, 56, 1, 10, 1);
    if (PadData[0].pressed & PAD_TRIANGLE) {
        switch (gScreenModeControlStorage.menuCursor) {
        case 0:
            gOptionWords.reverseCameraX = 0;
            messageSlotsReset(gScreenModeControlStorage.optionValueTexts[0]);
            gScreenModeControlStorage.optionValueTexts[0] =
                messageShowEntry(gOptionWords.reverseCameraX + 0x2C5, 3, 224, 48,
                -1, -1, 0, 0, 2.0f, 0, -1);
            soundPlay(-1, 5, 2);
            break;
        case 1:
            gOptionWords.reverseCameraY = 0;
            messageSlotsReset(gScreenModeControlStorage.optionValueTexts[1]);
            gScreenModeControlStorage.optionValueTexts[1] =
                messageShowEntry(gOptionWords.reverseCameraY + 0x2C5, 3, 224, 80,
                -1, -1, 0, 0, 2.0f, 0, -1);
            soundPlay(-1, 5, 2);
            break;
        case 2:
            gOptionWords.cameraSpeed = 1;
            messageSlotsReset(gScreenModeControlStorage.optionValueTexts[2]);
            gScreenModeControlStorage.optionValueTexts[2] =
                messageShowEntry(gOptionWords.cameraSpeed + 0x2C7, 3, 224, 112,
                -1, -1, 0, 0, 2.0f, 0, -1);
            soundPlay(-1, 5, 2);
            break;
        case 3:
            gOptionWords.confirmButton = PAD_CIRCLE;
            gScreenModeControlStorage.cancelButtons = PAD_CROSS;
            messageSlotsReset(gScreenModeControlStorage.optionValueTexts[3]);
            gScreenModeControlStorage.optionValueTexts[3] = messageShowEntry(0x2CA, 3, 224, 144,
                -1, -1, 0, 0, 2.0f, 0, -1);
            soundPlay(-1, 5, 2);
            break;
        case 4:
            gOptionWords.flags |= 0x1000;
            messageSlotsReset(gScreenModeControlStorage.optionValueTexts[4]);
            gScreenModeControlStorage.optionValueTexts[4] = messageShowEntry(0x2CD, 3, 224, 176,
                -1, -1, 0, 0, 2.0f, 0, -1);
            soundPlay(-1, 5, 2);
            break;
        case 5:
            gOptionWords.flags |= OPTION_FLAG_SETTING_SET;
            gOptionWords.flags &= ~OPTION_FLAG_SETTING_SECOND;
            messageSlotsReset(gScreenModeControlStorage.optionValueTexts[5]);
            gScreenModeControlStorage.optionValueTexts[5] = messageShowEntry(0x2CE, 3, 224, 208,
                -1, -1, 0, 0, 2.0f, 0, -1);
            soundPlay(-1, 5, 2);
            break;
        case 6:
        case 7:
        case 8:
        case 9:
            gOptionWords.liftPad[gScreenModeControlStorage.menuCursor - 6] = 0;
            messageSlotsReset(gScreenModeControlStorage.optionValueTexts[gScreenModeControlStorage.menuCursor]);
            gScreenModeControlStorage.optionValueTexts[gScreenModeControlStorage.menuCursor] =
                messageShowEntry(0x2D1, 3, 224, gScreenModeControlStorage.menuCursor * 32 + 48,
                    -1, -1, 0, 0, 2.0f, 0, -1);
            soundPlay(-1, 5, 2);
            break;
        }
        return;
    }
    switch (menuChoice) {
    case -1:
        if (gScreenModeControlStorage.returnScreenMode == SCREEN_MAIN_MENU) {
            mainMenuOpen();
            menuCursorInit(1);
        }
        if (gScreenModeControlStorage.returnScreenMode == SCREEN_PAUSE_MENU) {
            pauseMenuOpen();
            menuCursorInit(1);
        }
        if (gScreenModeControlStorage.returnScreenMode == SCREEN_EDITOR_MENU) {
            editorMenuOpen();
            menuCursorInit(1);
        }
        break;
    case -3:
        messageCloseKind(12);
        textHandle = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.x = gScreenModeControlStorage.textX[textHandle] + gScreenModeControlStorage.textWidth[textHandle] - 20.0f;
        position.y = gScreenModeControlStorage.menuCursor * 32.0f + 20.0f + 48.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        messageShowEntry(gScreenModeControlStorage.menuCursor + 0x2BB, 12, 144, 376,
            -1, -1, 0, &position, 1.0f, 0, -1);
        break;
    case 0:
        gOptionWords.reverseCameraX = gOptionWords.reverseCameraX != 1;
        messageSlotsReset(gScreenModeControlStorage.optionValueTexts[0]);
        gScreenModeControlStorage.optionValueTexts[0] =
            messageShowEntry(gOptionWords.reverseCameraX + 0x2C5, 3, 224, 48,
            -1, -1, 0, 0, 2.0f, 0, -1);
        break;
    case 1:
        gOptionWords.reverseCameraY = gOptionWords.reverseCameraY != 1;
        messageSlotsReset(gScreenModeControlStorage.optionValueTexts[1]);
        gScreenModeControlStorage.optionValueTexts[1] =
            messageShowEntry(gOptionWords.reverseCameraY + 0x2C5, 3, 224, 80,
            -1, -1, 0, 0, 2.0f, 0, -1);
        break;
    case 2:
        gOptionWords.cameraSpeed = (gOptionWords.cameraSpeed + 1) % 3;
        messageSlotsReset(gScreenModeControlStorage.optionValueTexts[2]);
        gScreenModeControlStorage.optionValueTexts[2] = messageShowEntry(gOptionWords.cameraSpeed + 0x2C7, 3, 224, 112,
            -1, -1, 0, 0, 2.0f, 0, -1);
        break;
    case 3:
        gScreenModeControlStorage.cancelButtons = gOptionWords.confirmButton == PAD_CIRCLE ? PAD_CIRCLE : PAD_CROSS;
        gOptionWords.confirmButton = gOptionWords.confirmButton == PAD_CIRCLE ? PAD_CROSS : PAD_CIRCLE;
        messageSlotsReset(gScreenModeControlStorage.optionValueTexts[3]);
        gScreenModeControlStorage.optionValueTexts[3] =
            messageShowEntry(gOptionWords.confirmButton != PAD_CIRCLE ? 0x2CB : 0x2CA, 3, 224, 144,
            -1, -1, 0, 0, 2.0f, 0, -1);
        break;
    case 4:
        if (gOptionWords.flags & 0x1000) {
            gOptionWords.flags &= ~0x1000;
        } else {
            gOptionWords.flags |= 0x1000;
        }
        messageSlotsReset(gScreenModeControlStorage.optionValueTexts[4]);
        gScreenModeControlStorage.optionValueTexts[4] =
            messageShowEntry((gOptionWords.flags & 0x1000) ? 0x2CD : 0x2CC, 3, 224, 176,
            -1, -1, 0, 0, 2.0f, 0, -1);
        break;
    case 5:
        if (gOptionWords.flags & OPTION_FLAG_SETTING_SET) {
            if (gOptionWords.flags & OPTION_FLAG_SETTING_SECOND) {
                gOptionWords.flags &= ~OPTION_FLAG_SETTING_SET;
                optionSetting = 2;
            } else {
                gOptionWords.flags |= OPTION_FLAG_SETTING_SECOND;
                optionSetting = 1;
            }
        } else {
            gOptionWords.flags |= OPTION_FLAG_SETTING_SET;
            gOptionWords.flags &= ~OPTION_FLAG_SETTING_SECOND;
            optionSetting = 0;
        }
        messageSlotsReset(gScreenModeControlStorage.optionValueTexts[5]);
        gScreenModeControlStorage.optionValueTexts[5] = messageShowEntry(optionSetting + 0x2CE, 3, 224, 208,
            -1, -1, 0, 0, 2.0f, 0, -1);
        messageLogAddEntry(0x2D3);
        break;
    case 6:
    case 7:
    case 8:
    case 9:
        gOptionWords.liftPad[menuChoice - 6] = 1 - gOptionWords.liftPad[menuChoice - 6];
        messageSlotsReset(gScreenModeControlStorage.optionValueTexts[menuChoice]);
        gScreenModeControlStorage.optionValueTexts[menuChoice] = messageShowEntry(
            gOptionWords.liftPad[menuChoice - 6] + 0x2D1, 3, 224, menuChoice * 32 + 48, -1, -1, 0, 0, 2.0f, 0, -1);
        break;
    }
    if (menuChoice == -1 || menuChoice == 10) {
        messageCloseKind(3);
        messageCloseKind(12);
        messageCloseKind(13);
    }
}

/* Opens the board editor menu (screen 0x1A). */
void editorMenuOpen(void)
{
    s32 i;

    messageCloseKind(0x12);
    messageCloseKind(0x15);
    messageShowEntry(0x2D4, 6, 0x60, 0x18, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (i = 0; i < (gMasterCodeActive == 1 ? 8 : 6); i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x2D5 + i, 6, 0x18, 0x50 + i * 0x24, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    gScreenModeControlStorage.menuTexts[i] = -1;
    gScreenModeControlStorage.screenMode = SCREEN_EDITOR_MENU;
    gScreenModeControlStorage.modeBits |= SCREEN_MODE_LOCKED;
    gsMenuDimFadeSet(1);
}

/* Board editor menu input: 0 test play when the board has a kind C cell, else back to editing; 1 and 2 open the
   stage lists; 3 options; 4 editor help; 5 title; 6 password screen (0x20); 7 notice screen (0x21). */
void editorMenuUpdate(void)
{
    s16 menuChoice;
    s16 textHandle;
    Vector4 position;

    menuChoice = menuCursorUpdate(-0x10, 0x38, 1, gMasterCodeActive == 1 ? 8 : 6, 1);
    switch (menuChoice) {
    case -3:
        messageCloseKind(0xC);
        textHandle = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.x = gScreenModeControlStorage.textX[textHandle] + gScreenModeControlStorage.textWidth[textHandle] - 20.0f;
        position.y = gScreenModeControlStorage.menuCursor * 36.0f + 20.0f + 80.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        messageShowEntry(0x2DD + gScreenModeControlStorage.menuCursor, 0xC, 0x100, 0xC0, -1, -1, 0, &position, 1.0f, 0,
                         -1);
        break;
    case -1:
        gScreenModeControlStorage.screenMode = SCREEN_EDITOR;
        boardEditorShowKindName();
        gsMenuDimFadeSet(0);
        break;
    case 0:
        if (boardLacksKindC() == 1) {
            gScreenModeControlStorage.screenMode = SCREEN_EDITOR;
            boardEditorShowKindName();
            gsMenuDimFadeSet(0);
        } else {
            gScreenModeControlStorage.screenMode = SCREEN_PLAY;
            gScreenModeControlStorage.modeBits |= 0x10000;
            actorTableRemoveRange(0, 3);
            boardPlayStart();
            gScreenModeControlStorage.modeBits |= SCREEN_MODE_TEST_PLAY;
            gsMenuDimFadeSet(0);
        }
        break;
    case 1:
        stageMenuOpen(SCREEN_STAGE_MENU_EDITOR_LOAD, gMasterCodeActive == 1 ? -1 : 8);
        menuCursorInit(0);
        break;
    case 2:
        stageMenuOpen(SCREEN_STAGE_MENU_EDITOR_SAVE, gMasterCodeActive == 1 ? -1 : 8);
        menuCursorInit(0);
        break;
    case 3:
        optionMenuOpen(gScreenModeControlStorage.screenMode);
        menuCursorInit(1);
        break;
    case 4:
        editorHelpOpen();
        menuCursorInit(1);
        break;
    case 5:
        mainMenuOpen();
        menuCursorInit(1);
        break;
    case 6:
        boardPasswordOpen();
        menuCursorInit(0);
        break;
    case 7:
        editorNoticeOpen();
        menuCursorInit(0);
        break;
    }
    if (menuChoice >= -1) {
        messageCloseKind(6);
        messageCloseKind(0xC);
    }
}

/* Opens the editor tools menu (screen 0x1B), nine entries in four colour groups. */
void editorToolsMenuOpen(void)
{
    s32 i;

    messageCloseKind(0x12);
    messageCloseKind(0x15);
    messageShowEntry(0x2E5, 7, 0x60, 0x18, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (i = 0; i < 3; i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x2E6 + i, 7, 0x18, 0x50 + i * 0x24, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    for (i = 3; i < 5; i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x2E6 + i, 7, 0x18, 0x50 + i * 0x24, -1, -1, 0, 0, 2.0f, 0, 0x8027274F);
        gScreenModeControlStorage.menuTextColors[i] = 0x8027274F;
    }
    for (i = 5; i < 7; i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x2E6 + i, 7, 0x18, 0x50 + i * 0x24, -1, -1, 0, 0, 2.0f, 0, 0x804F2727);
        gScreenModeControlStorage.menuTextColors[i] = 0x804F2727;
    }
    for (i = 7; i < 9; i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x2E6 + i, 7, 0x18, 0x50 + i * 0x24, -1, -1, 0, 0, 2.0f, 0, 0x80274F27);
        gScreenModeControlStorage.menuTextColors[i] = 0x80274F27;
    }
    gScreenModeControlStorage.menuTexts[i] = -1;
    gScreenModeControlStorage.screenMode = SCREEN_EDITOR_TOOLS_MENU;
    gScreenModeControlStorage.modeBits |= SCREEN_MODE_LOCKED;
    gsMenuDimFadeSet(1);
}

/* Editor tools input: 0 opens the title input, 1 clears the board, 2 removes the actors of lanes 0..3, 3..8 shift
   the board (boardShift with one direction each). */
void editorToolsMenuUpdate(void)
{
    s16 menuChoice;
    s16 textHandle;
    Vector4 position;

    menuChoice = menuCursorUpdate(-0x10, 0x38, 1, 9, 1);
    switch (menuChoice) {
    case -1:
        gScreenModeControlStorage.screenMode = SCREEN_EDITOR;
        boardEditorShowKindName();
        gsMenuDimFadeSet(0);
        break;
    case -3:
        messageCloseKind(0xC);
        textHandle = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.x = gScreenModeControlStorage.textX[textHandle] + gScreenModeControlStorage.textWidth[textHandle] - 20.0f;
        position.y = gScreenModeControlStorage.menuCursor * 36.0f + 20.0f + 80.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        messageShowEntry(0x2EF + gScreenModeControlStorage.menuCursor, 0xC, 0x100, 0xC0, -1, -1, 0, &position, 1.0f, 0,
                         -1);
        gsMenuDimFadeSet(0);
        break;
    case 0:
        boardTitleInputOpen();
        break;
    case 1:
        boardClear(0);
        gScreenModeControlStorage.screenMode = SCREEN_EDITOR;
        gsMenuDimFadeSet(0);
        break;
    case 2:
        actorTableRemoveRange(0, 3);
        gScreenModeControlStorage.screenMode = SCREEN_EDITOR;
        gsMenuDimFadeSet(0);
        break;
    case 3:
        boardShift(3);
        break;
    case 4:
        boardShift(1);
        break;
    case 5:
        boardShift(0);
        break;
    case 6:
        boardShift(2);
        break;
    case 7:
        boardShift(5);
        break;
    case 8:
        boardShift(4);
        break;
    }
    if (menuChoice >= -1 && menuChoice <= 2) {
        messageCloseKind(7);
        messageCloseKind(0xC);
    }
}

extern s16 gTitleInputCharacters[8];

/* Opens the board title input (screen 34): two headings, three record texts and a record, and clears the queued
   records. */
void boardTitleInputOpen(void)
{
    s32 i;

    messageShowEntry(0x2F8, 0xB, 0x60, 0x18, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    messageShowEntry(0x2F9, 0xB, 0x100, 0x140, -1, -1, 0, 0, 2.0f, 4, 0x6C3F3F5F);
    recordTextShowEntry(0x38C, 0x10, 0x3C, 0x80, 0x1C, 0.75f, 0, -1);
    recordTextShowEntry(0x38D, 0x1E, 0x3C, 0xA4, 0x1C, 0.75f, 0, -1);
    recordTextShowEntry(0x38E, 0x2C, 0x3C, 0xC8, 0x1C, 0.75f, 0, -1);
    placedRecordSetup(0, 0x46, 0x3C, 0x80, 2.0f, 0x80, -1);
    for (i = 0; i < 8; i++) {
        gTitleInputCharacters[i] = -1;
    }
    gScreenModeControlStorage.modeBits |= SCREEN_MODE_LOCKED;
    gScreenModeControlStorage.menuColumn = 0;
    gScreenModeControlStorage.screenMode = SCREEN_BOARD_TITLE_INPUT;
    gScreenModeControlStorage.menuCursor = 0;
    gScreenModeControlStorage.queuedRecordCount = 0;
    gsMenuDimFadeSet(1);
}

/* Title input (screen 0x22): the cursor walks a 14 x 3 grid of characters; circle queues the character under the
   cursor (at most 8), triangle removes the last one, start stores the title in the board and cross leaves. */
void boardTitleInputUpdate(void)
{
    unsigned char *titleCharacters = (unsigned char *) TEXT_ENTRY(0x2FA);
    s32 cursorMoved = 0;
    s32 titleIndex;
    s16 titleCharacter;
    s16 titleRecord;
    s16 glyphRecord;

    if (PadData[0].repeated & PAD_LEFT) {
        gScreenModeControlStorage.menuColumn--;
        cursorMoved = 1;
    }
    if (PadData[0].repeated & PAD_RIGHT) {
        gScreenModeControlStorage.menuColumn++;
        cursorMoved = 1;
    }
    if (PadData[0].repeated & PAD_UP) {
        gScreenModeControlStorage.menuCursor--;
        cursorMoved = 1;
    }
    if (PadData[0].repeated & PAD_DOWN) {
        gScreenModeControlStorage.menuCursor++;
        cursorMoved = 1;
    }
    if (cursorMoved == 1) {
        if (gScreenModeControlStorage.menuColumn < 0) {
            gScreenModeControlStorage.menuColumn = 13;
        }
        if (gScreenModeControlStorage.menuColumn >= 14) {
            gScreenModeControlStorage.menuColumn = 0;
        }
        if (gScreenModeControlStorage.menuCursor < 0) {
            gScreenModeControlStorage.menuCursor = 2;
        }
        if (gScreenModeControlStorage.menuCursor >= 3) {
            gScreenModeControlStorage.menuCursor = 0;
        }
        placedRecordSetTarget(0, gScreenModeControlStorage.menuColumn * 28 + 60,
            gScreenModeControlStorage.menuCursor * 36 + 128, 4.0f, 4.0f);
        soundPlay(-1, 3, 1);
    }
    if (Get_Rnd(0, 3) == 0) {
        placedRecordSetScale(0, Get_Rnd(175, 250) / 100.0f, 4.0f);
    }
    if (PadData[0].pressed & PAD_CIRCLE) {
        if (gScreenModeControlStorage.queuedRecordCount >= 8) {
            soundPlay(-1, 3, 4);
            return;
        }
        titleCharacter = gScreenModeControlStorage.menuColumn + gScreenModeControlStorage.menuCursor * 14;
        glyphRecord = titleCharacter + 16;
        gTitleInputCharacters[gScreenModeControlStorage.queuedRecordCount] = titleCharacter;
        titleRecord = gScreenModeControlStorage.queuedRecordCount + 1;
        gPlacedRecordTable[glyphRecord].pulseScale = 2.0f;
        placedRecordSetScale(glyphRecord, 0.75f, 4.0f);
        placedRecordSetup(titleRecord, gPlacedRecordTable[glyphRecord].kind, gPlacedRecordTable[glyphRecord].currentX,
            gPlacedRecordTable[glyphRecord].currentY, 1.0f, 0x80, -1);
        placedRecordSetTarget(titleRecord, gScreenModeControlStorage.queuedRecordCount * 32 + 128, 256, 4.0f, 4.0f);
        gScreenModeControlStorage.queuedRecordCount++;
        soundPlay(-1, 3, 2);
        return;
    }
    if (PadData[0].pressed & PAD_TRIANGLE) {
        if (gScreenModeControlStorage.queuedRecordCount <= 0) {
            soundPlay(-1, 3, 4);
            return;
        }
        gTitleInputCharacters[--gScreenModeControlStorage.queuedRecordCount] = -1;
        placedRecordFadeOutRange(gScreenModeControlStorage.queuedRecordCount + 1, gScreenModeControlStorage.queuedRecordCount + 1);
        soundPlay(-1, 3, 3);
        return;
    }
    if (PadData[0].pressed & PAD_CROSS) {
        soundPlay(-1, 5, 8);
        placedRecordFadeOutRange(0, 0);
        placedRecordFadeOutRange(16, 57);
        placedRecordFadeOutRange(1, 8);
        messageCloseKind(11);
        editorToolsMenuOpen();
        menuCursorInit(1);
        return;
    } else if (PadData[0].pressed & PAD_START) {
        for (titleIndex = 0; titleIndex < 8 && gTitleInputCharacters[titleIndex] != -1; titleIndex++) {
            gBoardTable->title[titleIndex] = titleCharacters[gTitleInputCharacters[titleIndex]];
        }
        gBoardTable->title[titleIndex] = 0;
        soundPlay(-1, 5, 2);

        placedRecordFadeOutRange(0, 0);
        placedRecordFadeOutRange(16, 57);
        placedRecordFadeOutRange(1, 8);
        messageCloseKind(11);
        editorToolsMenuOpen();
        menuCursorInit(1);
        return;
    }
}

/* Opens the help pages (screen 0x24) with their header and first page. */
void helpPagesOpen(void)
{
    messageShowEntry(0x2FC, 0x19, 0x60, 0x10, -1, -1, 0, 0, 2.0f, 4, 0x74003F2F);
    messageShowEntry(0x1A3, 0x1A, 0x10, 0x40, -1, -1, 0, 0, 1.0f, 5, -1);
    gScreenModeControlStorage.screenMode = SCREEN_HELP_PAGES;
    gScreenModeControlStorage.countdownTicks = 0;
}

/* Steps through the help pages with a button (page in countdownTicks); cancel goes back to the pause menu. */
void helpPagesUpdate(void)
{
    Vector4 position;

    if (PadData[0].pressed & gScreenModeControlStorage.cancelButtons) {
        messageCloseKind(0x19);
        messageCloseKind(0x1A);
        pauseMenuOpen();
        menuCursorInit(1);
        return;
    }
    if (PadData[0].pressed & gOptionWords.confirmButton) {
        soundPlay(-1, 5, 2);
        switch (gScreenModeControlStorage.countdownTicks) {
        case 0:
            messageCloseKind(0x1A);
            messageShowEntry(0x1A4, 0x1A, 0x10, 0x40, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            break;
        case 1:
            messageCloseKind(0x1A);
            messageShowEntry(0x1A5, 0x1A, 0x10, 0x40, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            break;
        case 2:
            messageCloseKind(0x1A);
            messageShowEntry(0x1A6, 0x1A, 0x10, 0x40, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            break;
        case 3:
            messageCloseKind(0x19);
            messageCloseKind(0x1A);
            position.x = 160.0f;
            position.y = 24.0f;
            messageShowEntry(0x1A9, 0x19, 0x30, 0xA0, -1, -1, 0, &position, 1.0f, 1, 0x70272F5F);
            position.x = 40.0f;
            position.y = 24.0f;
            messageShowEntry(0x1A8, 0x19, 0x10, 0x50, -1, -1, 0, &position, 1.0f, 1, 0x70272F5F);
            position.x = 352.0f;
            position.y = 32.0f;
            messageShowEntry(0x1AA, 0x19, 0x100, 0x90, -1, -1, 0, &position, 1.0f, 1, 0x70272F5F);
            position.x = 248.0f;
            position.y = 24.0f;
            messageShowEntry(0x1A7, 0x19, 0xF0, 0x40, -1, -1, 0, &position, 1.0f, 1, 0x70272F5F);
            position.x = 96.0f;
            position.y = 432.0f;
            messageShowEntry(0x1AB, 0x19, 0x40, 0x100, -1, -1, 0, &position, 1.0f, 1, 0x70272F5F);
            break;
        case 4:
            messageCloseKind(0x19);
            pauseMenuOpen();
            menuCursorInit(1);
            break;
        }
        gScreenModeControlStorage.countdownTicks++;
    }
}

/* Opens the editor help (screen 0x23) with its header and first page. */
void editorHelpOpen(void)
{
    messageShowEntry(0x2FB, 0x16, 0x40, 0x10, -1, -1, 0, 0, 2.0f, 4, 0x74003F2F);
    messageShowEntry(0x1AC, 0x17, 0x10, 0x40, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
    gScreenModeControlStorage.screenMode = SCREEN_EDITOR_HELP;
    gScreenModeControlStorage.countdownTicks = 0;
}

/* Editor help input: circle turns the pages; the last press stores nothing and returns to the editor menu. The
   fifth page also draws the board status, cursor and title texts. Cancel returns to the editor menu. */
void editorHelpUpdate(void)
{
    s32 titleTextHandle;

    if (PadData[0].pressed & gScreenModeControlStorage.cancelButtons) {
        messageCloseKind(0x16);
        messageCloseKind(0x17);
        messageCloseKind(0x18);
        messageCloseKind(0x15);
        editorMenuOpen();
        menuCursorInit(1);
        return;
    }
    if (PadData[0].pressed & gOptionWords.confirmButton) {
        soundPlay(-1, 5, 2);
        switch (gScreenModeControlStorage.countdownTicks) {
        case 0:
            messageCloseKind(0x17);
            messageShowEntry(0x1AD, 0x17, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            break;
        case 1:
            messageCloseKind(0x17);
            messageShowEntry(0x1AE, 0x17, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            break;
        case 2:
            messageCloseKind(0x17);
            messageShowEntry(0x1AF, 0x17, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            break;
        case 3:
            messageCloseKind(0x17);
            messageShowEntry(0x1B0, 0x17, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            break;
        case 4:
            messageCloseKind(0x16);
            messageCloseKind(0x17);
            messageShowEntry(0x1B1, 0x17, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            messageShow(gBoardStatusText, 0x18, 4, 4, -1, -1, 0, 0, 2.0f, 2, 0x802F4F5F);
            messageShow(gBoardCursorText, 0x18, 4, 36, -1, -1, 0, 0, 2.0f, 2, 0x802F4F5F);
            titleTextHandle = messageShow(gBoardTable->title, 0x18, 4, 392, -1, -1, 0, 0, 2.0f, 2, 0x802F4F5F);
            gScreenModeControlStorage.textX[titleTextHandle] = 504.0f - gScreenModeControlStorage.textWidth[titleTextHandle];
            boardEditorShowKindName();
            break;
        case 5:
            messageCloseKind(0x16);
            messageCloseKind(0x17);
            messageCloseKind(0x18);
            messageCloseKind(0x15);
            editorMenuOpen();
            menuCursorInit(1);
            break;
        }
        gScreenModeControlStorage.countdownTicks++;
    }
}

/* Wrapped text of the password screen, and a copy of the raw password text. */
extern char *gWrappedPasswordText;
extern char *gPasswordTextCopy;

/* Opens the password screen (0x20): encodes the edited board (board 0) into its password text with
   boardPasswordTextBuild and shows it wrapped. A board that cannot be encoded shows message 0x2FF instead. */
void boardPasswordOpen(void)
{
    boardPasswordTextBuild(0, gPasswordTextBuffer);
    if (strlen(gPasswordTextBuffer) == 0) {
        messageCloseKind(0x12);
        messageCloseKind(0x15);
        messageShowEntry(0x2FD, 0xA, 0x70, 8, -1, -1, 0, 0, 1.0f, 4, 0x80005F2F);
        messageShowEntry(0x2FF, 0xA, 0x10, 0x15C, -1, -1, 0, 0, 1.0f, 4, 0x802F4F5F);
        gScreenModeControlStorage.screenMode = SCREEN_PASSWORD;
        return;
    }
    textFormatWrapped(gPasswordTextBuffer, gWrappedPasswordText);
    strcpy(gPasswordTextCopy, gPasswordTextBuffer);
    messageCloseKind(0x12);
    messageCloseKind(0x15);
    messageShowEntry(0x2FD, 0xA, 0x70, 8, -1, -1, 0, 0, 1.0f, 4, 0x80005F2F);
    messageShow(gWrappedPasswordText, 0xA, 0x10, 0x38, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
    messageShowEntry(0x300, 0xA, 0x20, 0x15C, -1, -1, 0, 0, 1.0f, 4, 0x802F4F5F);
    gScreenModeControlStorage.screenMode = SCREEN_PASSWORD;
    gsMenuDimFadeSet(1);
}

/* Screen 0x20: confirm or start goes back to the editor. */
void boardPasswordUpdate(void)
{
    if (PadData[0].heldAndPressed & PAD_PRESSED(PAD_START | PAD_CIRCLE)) {
        gScreenModeControlStorage.screenMode = SCREEN_EDITOR;
        messageCloseKind(0xA);
        gsMenuDimFadeSet(0);
    }
}

/* Opens the notice screen (0x21): a header and one text; confirm or start returns to the editor. */
void editorNoticeOpen(void)
{
    messageShowEntry(0x2FE, 0xB, 0x40, 0x10, -1, -1, 0, 0, 1.0f, 4, 0x74003F2F);
    messageShowEntry(0x24C, 0xB, 8, 0x40, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
    gScreenModeControlStorage.screenMode = SCREEN_EDITOR_NOTICE;
    gsMenuDimFadeSet(1);
}

/* Screen 0x21: confirm or start goes back to the editor. */
void editorNoticeUpdate(void)
{
    if (PadData[0].heldAndPressed & PAD_PRESSED(PAD_START | PAD_CIRCLE)) {
        gScreenModeControlStorage.screenMode = SCREEN_EDITOR;
        messageCloseKind(0xB);
        gsMenuDimFadeSet(0);
    }
}

/* Clears the whole button history (32 entries). */
void buttonHistoryClear(void)
{
    s32 i;

    for (i = 31; i >= 0; i--) {
        gScreenModeControlStorage.buttonHistory[i] = 0;
    }
}

/* Pushes a pressed pad button onto the button history. */
void buttonHistoryPush(s16 button)
{
    s32 i;

    for (i = 31; i > 0; i--) {
        gScreenModeControlStorage.buttonHistory[i] = gScreenModeControlStorage.buttonHistory[i - 1];
    }
    gScreenModeControlStorage.buttonHistory[0] = button;
}

/* Returns 1 when the newest pad buttons of the button history spell the code, read from its last character backwards.
 * A character that names no button takes a history slot and matches anything. L / R are L1 / R1, Z is R2, S is
 * select, U / D are up / down, and the digits follow a numeric keypad over the face buttons: 8 triangle, 2 cross,
 * 4 square, 6 circle. */
s32 buttonHistoryMatches(const char *buttonSequence)
{
    unsigned int i;

    for (i = 0; i < strlen(buttonSequence); i++) {
        switch (buttonSequence[strlen(buttonSequence) - i - 1]) {
        case 'L':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_L1) {
                return 0;
            }
            break;
        case 'R':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_R1) {
                return 0;
            }
            break;
        case 'U':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_UP) {
                return 0;
            }
            break;
        case 'D':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_DOWN) {
                return 0;
            }
            break;
        case 'Z':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_R2) {
                return 0;
            }
            break;
        case 'S':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_SELECT) {
                return 0;
            }
            break;
        case '6':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_CIRCLE) {
                return 0;
            }
            break;
        case '2':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_CROSS) {
                return 0;
            }
            break;
        case '8':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_TRIANGLE) {
                return 0;
            }
            break;
        case '4':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_SQUARE) {
                return 0;
            }
            break;
        }
    }
    return 1;
}

/* Clears the saved menu cursors (11 entries, the cursor each menu returns to). */
void savedMenuCursorsClear(void)
{
    s32 i;

    for (i = 10; i >= 0; i--) {
        gScreenModeControlStorage.savedMenuCursors[i] = 0;
    }
}

/* Moves the menu cursor (columnCount columns, menuRowCount rows) and pulses the selected entry. Returns the confirmed
   entry, -1 cancelled, -2 no change, -3 moved. x and y are not read. */
s16 menuCursorUpdate(s16 x, s16 y, s16 columnCount, s16 menuRowCount, signed char allowCancel)
{
    s32 oldColumn;
    s16 blue;
    s32 selectedRow;
    s32 originalColor;
    s32 oldRow;
    s32 pulseFrame;
    s16 red;
    s16 green;
    unsigned char *colorBytes;
    s32 *colorWord;
    unsigned char *screenStateBytes;

    oldColumn = gScreenModeControlStorage.menuColumn;
    oldRow = gScreenModeControlStorage.menuCursor;
    if (PadData[0].repeated & PAD_LEFT) {
        gScreenModeControlStorage.menuColumn--;
    }
    if (PadData[0].repeated & PAD_RIGHT) {
        gScreenModeControlStorage.menuColumn++;
    }
    if (PadData[0].repeated & PAD_UP) {
        gScreenModeControlStorage.menuCursor--;
    }
    if (PadData[0].repeated & PAD_DOWN) {
        gScreenModeControlStorage.menuCursor++;
    }
    if (gScreenModeControlStorage.menuColumn < 0) {
        gScreenModeControlStorage.menuColumn = 0;
    }
    if (gScreenModeControlStorage.menuColumn >= columnCount) {
        gScreenModeControlStorage.menuColumn = columnCount - 1;
    }
    if (gScreenModeControlStorage.menuCursor < 0) {
        gScreenModeControlStorage.menuCursor = PadData[0].pressed & PAD_UP ? menuRowCount - 1 : 0;
    }
    if (gScreenModeControlStorage.menuCursor >= menuRowCount) {
        gScreenModeControlStorage.menuCursor = PadData[0].pressed & PAD_DOWN ? 0 : menuRowCount - 1;
    }
    if (oldColumn != gScreenModeControlStorage.menuColumn
        || oldRow != gScreenModeControlStorage.menuCursor) {
        soundPlay(-1, 5, 1);
    }
    if (oldColumn == gScreenModeControlStorage.menuColumn
        && oldRow == gScreenModeControlStorage.menuCursor) {
        if (PadData[0].pressed & gOptionWords.confirmButton) {
            soundPlay(-1, 5, 2);
            return gScreenModeControlStorage.menuColumn + columnCount * gScreenModeControlStorage.menuCursor;
        }
        if ((PadData[0].pressed & gScreenModeControlStorage.cancelButtons) && allowCancel == 1) {
            soundPlay(-1, 5, 8);
            return -1;
        }
    }
    switch (gScreenModeControlStorage.screenMode) {
    case SCREEN_MAIN_MENU:
        gScreenModeControlStorage.savedMenuCursors[0] = gScreenModeControlStorage.menuCursor;
        break;
    case 5:
        gScreenModeControlStorage.savedMenuCursors[1] = gScreenModeControlStorage.menuCursor;
        break;
    case 22:
        gScreenModeControlStorage.savedMenuCursors[2] = gScreenModeControlStorage.menuCursor;
        break;
    case SCREEN_PAUSE_MENU:
        gScreenModeControlStorage.savedMenuCursors[7] = gScreenModeControlStorage.menuCursor;
        break;
    case SCREEN_STAGE_START_MENU:
        gScreenModeControlStorage.savedMenuCursors[6] = gScreenModeControlStorage.menuCursor;
        break;
    case SCREEN_RESULT_MENU:
        gScreenModeControlStorage.savedMenuCursors[5] = gScreenModeControlStorage.menuCursor;
        break;
    case SCREEN_OPTIONS:
        gScreenModeControlStorage.savedMenuCursors[8] = gScreenModeControlStorage.menuCursor;
        break;
    case SCREEN_EDITOR_MENU:
        gScreenModeControlStorage.savedMenuCursors[9] = gScreenModeControlStorage.menuCursor;
        break;
    case SCREEN_EDITOR_TOOLS_MENU:
        gScreenModeControlStorage.savedMenuCursors[10] = gScreenModeControlStorage.menuCursor;
        break;
    case SCREEN_GROUP_MENU_FROM_MAIN:
    case SCREEN_GROUP_MENU_FROM_PAUSE:
    case SCREEN_GROUP_MENU_FROM_STAGE_START:
    case SCREEN_GROUP_MENU_FROM_RESULT:
    case SCREEN_GROUP_MENU_EDITOR_LOAD:
    case SCREEN_GROUP_MENU_EDITOR_SAVE:
        gScreenModeControlStorage.savedMenuCursors[3] = gScreenModeControlStorage.menuCursor;
        break;
    case SCREEN_STAGE_MENU_FROM_MAIN:
    case SCREEN_STAGE_MENU_FROM_PAUSE:
    case SCREEN_STAGE_MENU_FROM_STAGE_START:
    case SCREEN_STAGE_MENU_FROM_RESULT:
    case SCREEN_STAGE_MENU_EDITOR_LOAD:
    case SCREEN_STAGE_MENU_EDITOR_SAVE:
        gScreenModeControlStorage.savedMenuCursors[4] = gScreenModeControlStorage.menuCursor;
        break;
    }
    if (oldRow >= 0 && oldRow < menuRowCount) {
        textStepSetColourText(
            &gScreenModeControlStorage.messageTable.messages[gScreenModeControlStorage.menuTexts[oldRow]].step,
            gScreenModeControlStorage.menuTextColors[oldRow]);
    }
    pulseFrame = (gScreenModeControlStorage.colorPulseFrame + 8) % 255;
    selectedRow = gScreenModeControlStorage.menuCursor;
    /* kept: the byte index is formed before the color-field offset is added. */
    screenStateBytes = (unsigned char *) &gScreenModeControlStorage;
    screenStateBytes += selectedRow * sizeof(*colorWord);
    colorWord = ((ScreenModeControl *) screenStateBytes)->menuTextColors;
    colorBytes = (unsigned char *) colorWord;
    blue = colorBytes[2];
    green = colorBytes[1];
    originalColor = *colorWord;
    red = colorBytes[0];
    gScreenModeControlStorage.colorPulseFrame = pulseFrame;
    red = red + (191 - red) * __builtin_fabs((127 - pulseFrame)) * 0.0078125;
    green = green + (191 - green) * __builtin_fabs((127 - pulseFrame)) * 0.0078125;
    blue = blue + (191 - blue) * __builtin_fabs((127 - pulseFrame)) * 0.0078125;
    textStepSetColourText(
        &gScreenModeControlStorage.messageTable.messages[gScreenModeControlStorage.menuTexts[selectedRow]].step,
        ((blue << 16) + (green << 8) + red) | (originalColor & 0xFF000000));
    return oldColumn != gScreenModeControlStorage.menuColumn
        || oldRow != gScreenModeControlStorage.menuCursor ? -3 : -2;
}

/* Sets the cursor of the current screen's menu: restoreSaved 1 restores the saved cursor, otherwise it starts at the
   first entry (or at the stage group or stage number on the stage menus). Screens 4, 10, 26 and 27 equalize the text
   widths; every entry colour is faded by its row. */
void menuCursorInit(s16 restoreSaved)
{
    s32 i;
    s16 menuRowCount;
    f32 maxTextWidth = -1.0f;

    gScreenModeControlStorage.menuColumn = -1;
    gScreenModeControlStorage.menuCursor = -1;
    soundPlay(-1, 5, 4);
    switch (gScreenModeControlStorage.screenMode) {
    case SCREEN_MAIN_MENU:
        gScreenModeControlStorage.menuCursor = restoreSaved == 1 ? gScreenModeControlStorage.savedMenuCursors[0] : 0;
        break;
    case 5:
        gScreenModeControlStorage.menuCursor = restoreSaved == 1 ? gScreenModeControlStorage.savedMenuCursors[1] : 0;
        break;
    case 22:
        gScreenModeControlStorage.menuCursor = restoreSaved == 1 ? gScreenModeControlStorage.savedMenuCursors[2] : 0;
        break;
    case SCREEN_PAUSE_MENU:
        gScreenModeControlStorage.menuCursor = restoreSaved == 1 ? gScreenModeControlStorage.savedMenuCursors[7] : 0;
        break;
    case SCREEN_STAGE_START_MENU:
        gScreenModeControlStorage.menuCursor = restoreSaved == 1 ? gScreenModeControlStorage.savedMenuCursors[6] : 0;
        break;
    case SCREEN_RESULT_MENU:
        gScreenModeControlStorage.menuCursor = restoreSaved == 1 ? gScreenModeControlStorage.savedMenuCursors[5] : 0;
        break;
    case SCREEN_OPTIONS:
        gScreenModeControlStorage.menuCursor = restoreSaved == 1 ? gScreenModeControlStorage.savedMenuCursors[8] : 0;
        break;
    case SCREEN_EDITOR_MENU:
        gScreenModeControlStorage.menuCursor = restoreSaved == 1 ? gScreenModeControlStorage.savedMenuCursors[9] : 0;
        break;
    case SCREEN_EDITOR_TOOLS_MENU:
        gScreenModeControlStorage.menuCursor = restoreSaved == 1 ? gScreenModeControlStorage.savedMenuCursors[10] : 0;
        break;
    case SCREEN_GROUP_MENU_FROM_MAIN:
    case SCREEN_GROUP_MENU_FROM_PAUSE:
    case SCREEN_GROUP_MENU_FROM_STAGE_START:
    case SCREEN_GROUP_MENU_FROM_RESULT:
    case SCREEN_GROUP_MENU_EDITOR_LOAD:
    case SCREEN_GROUP_MENU_EDITOR_SAVE:
        gScreenModeControlStorage.menuCursor = restoreSaved == 1 ? gScreenModeControlStorage.savedMenuCursors[3]
            : gScreenModeControlStorage.stageGroup;
        break;
    case SCREEN_STAGE_MENU_FROM_MAIN:
    case SCREEN_STAGE_MENU_FROM_PAUSE:
    case SCREEN_STAGE_MENU_FROM_STAGE_START:
    case SCREEN_STAGE_MENU_FROM_RESULT:
    case SCREEN_STAGE_MENU_EDITOR_LOAD:
    case SCREEN_STAGE_MENU_EDITOR_SAVE:
        gScreenModeControlStorage.menuCursor = restoreSaved == 1 ? gScreenModeControlStorage.savedMenuCursors[4]
            : gScreenModeControlStorage.stageNumber % STAGES_PER_GROUP;
        break;
    }
    for (i = 0; i < 12 && gScreenModeControlStorage.menuTexts[i] != -1; i++) {
    }
    menuRowCount = i;
    if (gScreenModeControlStorage.screenMode == SCREEN_MAIN_MENU || gScreenModeControlStorage.screenMode == SCREEN_PAUSE_MENU ||
        gScreenModeControlStorage.screenMode == SCREEN_EDITOR_MENU || gScreenModeControlStorage.screenMode == SCREEN_EDITOR_TOOLS_MENU) {
        for (i = 0; i < menuRowCount; i++) {
            if (maxTextWidth <= gScreenModeControlStorage.textWidth[gScreenModeControlStorage.menuTexts[i]]) {
                maxTextWidth = gScreenModeControlStorage.textWidth[gScreenModeControlStorage.menuTexts[i]];
            }
        }
        for (i = 0; i < menuRowCount; i++) {
            gScreenModeControlStorage.textWidth[gScreenModeControlStorage.menuTexts[i]] = maxTextWidth;
        }
    }
    for (i = 0; i < menuRowCount; i++) {
        gScreenModeControlStorage.menuTextColors[i] = colorScaleChannels(gScreenModeControlStorage.menuTextColors[i],
            (menuRowCount * 1.5f - i) / (menuRowCount * 1.5f));
        textStepSetColourText(&gScreenModeControlStorage.messageTable.messages[gScreenModeControlStorage.menuTexts[i]].step,
            gScreenModeControlStorage.menuTextColors[i]);
    }
}

/* .data: the menu texts and the zero-filled text buffers of this file, in address order. */
char gResultTimesText[168] = "<s0>$prop1;$xx3,12;$xx7,1;$han1;$zoom16,16;[TIME RANK] \\n1st --:--:--\\n2nd --:--:--\\n3rd --:--:--\\n4th --:--:--\\n5th --:--:--$prop0;$xx3,0;$xx7,0;$zoom16,16;$han0;";
char gResultScoresText[168] = "<s0>$prop1;$xx3,12;$xx7,1;$han1;$zoom16,16;[NUMS RANK] \\n1st ---- pts\\n2nd ---- pts\\n3rd ---- pts\\n4th ---- pts\\n5th ---- pts$prop0;$xx3,0;$xx7,0;$zoom16,16;$han0;";
/* JP: <○> 1P <×> 1P <△> 1P <□> 1P
 * EN: <○> 1P <×> 1P <△> 1P <□> 1P (lift pad legend: circle, cross, triangle and square buttons, each with its player 1P number) */
char gLiftPadText[56] = "<s0>$xx3,1;<\xa1" "\xfb" "> 1P <\xa1" "\xdf" "> 1P <\xa2" "\xa4" "> 1P <\xa2" "\xa2" "> 1P$xx3,0;";
char gBoardStatusText[256] = { 0 };
char gBoardCursorText[256] = { 0 };
char gBestTimesText[256] = { 0 };
char gBestScoresText[256] = { 0 };
