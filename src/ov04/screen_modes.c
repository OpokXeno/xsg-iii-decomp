/*
 * OV04 original TU 5: 0x00a8deb0..0x00a90940 (14 functions)
 */
#include "common.h"
#include "main/sound_driver.h"
#include "ov04/board.h"
#include "ov04/option_state.h"
#include "ov04/placed_record.h"
#include "ov04/get.h"
#include "ov04/actor.h"
#include "ov04/board_play.h"
#include "ov04/screen_modes.h"
#include "ov04/options.h"
#include "ov04/main_calls.h"
#include "ov04/menus.h"
#include "ov04/hud.h"
#include "ov04/text_util.h"
#include "ov04/voice.h"
#include "ov04/minigame_main.h"
#include "ov04/pad.h"
#include "ov04/backgroundModel.h"
#include "ov04/helpers.h"
#include "ov04/cd_read.h"

/* Frames and counts. Timers count frames unless the comment says otherwise. */
#define COUNTDOWN_ENDED -1               /* countdownTicks once the countdown has ended */
#define COUNTDOWN_FRAMES 60              /* the title opens after this many countdown ticks */
#define EXIT_BOARD_TICK 90               /* the exit screen loads board 99 */
#define EXIT_FADE_TICK 135               /* the exit screen fades out placed records 0..125 */
#define EXIT_SCREEN_TICK 180             /* the exit screen (SCREEN_END) starts after this many ticks */
#define TICK_COUNT_BITS 16               /* the countdown is a 16-bit count */
#define WAVE_STEP_COUNT 32               /* the title wave steps 0..31 */
#define UNLOCK_ANNOUNCE_FRAMES 120       /* unlock announcements are checked every this many frames */
#define UNLOCK_STEP_COUNT 26             /* unlock announcements; unlockStep is 26 when all are done */
#define PAD_RECORD_COUNT 15              /* the button records 0..14 of the title screen */
#define TITLE_RECORD_COUNT 15            /* the fifteen title records */
#define STAGE_UNLOCK_COUNT 6             /* the most stages a player can unlock */
#define CHARACTER_COUNT 21               /* characters in the character select, wrapping */
#define CHARACTER_SLOT_COUNT 4           /* the four character slots of the character select */
#define CHARACTER_PICK_TEXT_FIRST 5      /* menuTexts entries 5..8 show the picked characters */
#define CHARACTER_NAME_TEXT_FIRST 0x340  /* text id of the first character name */
#define HELP_MENU_ENTRY_COUNT 9          /* entries of the help menu */

/* Menu choices returned by menuCursorUpdate. */
#define MENU_CHOICE_POPUP -3             /* the cursor entry opens its popup text */
#define MAIN_MENU_CHOICE_STAGE_GROUPS 0
#define MAIN_MENU_CHOICE_CHARACTER_SELECT 1
#define MAIN_MENU_CHOICE_BOARD_EDITOR 2
#define MAIN_MENU_CHOICE_OPTIONS 3
#define MAIN_MENU_CHOICE_HELP 4
#define MAIN_MENU_CHOICE_TITLE 5
#define MAIN_MENU_CHOICE_SCREEN_SETUP 6

/* Message kinds: messageShowEntry and messageCloseKind group the texts of one screen. */
#define MESSAGE_KIND_MAIN_MENU 1
#define MESSAGE_KIND_MAIN_MENU_POPUP 12
#define MESSAGE_KIND_CHARACTER_SELECT_LABEL 13
#define MESSAGE_KIND_HELP_ENTRY 14
#define MESSAGE_KIND_HELP_TITLE 15
#define MESSAGE_KIND_HELP_POPUP 16
#define MESSAGE_KIND_CHARACTER_SELECT 19
#define MESSAGE_KIND_HELP_RESULT 26

#define FIRST_UNLOCK_STEP_ENTRY 0x1BF
#define SOUND_TEST_ENTRY 0x30B
#define SOUND_TEST_TRACKS 53
#define SOUND_TEST_MUSIC_TRACKS 43

/* Clears the screen mode and the countdown, and resets the background grid. */
void screenModeClear(void)
{
    gScreenModeControlStorage.screenMode = 0;
    gScreenModeControlStorage.countdownTicks = 0;
    backgroundNetReset();
}

/* Counts the title delay up one tick; after COUNTDOWN_FRAMES ticks it opens the title screen. */
void screenTitleDelayTick(void)
{
    if (gScreenModeControlStorage.countdownTicks++ >= COUNTDOWN_FRAMES) {
        titleScreenOpen();
    }
}

/* Starts the exit sequence (screen 1): clears the message slots, shows record text 0x380 and sets modeBits 0x800000. */
void exitSequenceStart(void)
{
    messageSlotsReset(-1);
    gScreenModeControlStorage.messageLogTargetScale = 0;
    recordTextShowEntry(0x380, 0x2A, 0x20, 0x140, 0x20, 1.0f, 0, -1);
    gScreenModeControlStorage.screenMode = SCREEN_EXITING;
    gScreenModeControlStorage.modeBits |= 0x800000;
    gScreenModeControlStorage.countdownTicks = 0;
}

/*
 * One frame of the exit screen: a random placed record is rescaled every frame. At tick 90 it loads board 99, removes
 * the actors, clears the background model and the global vector; at tick 135 it fades out placed records 0..125.
 * Screen 38 starts after 180 ticks.
 */
void screenExitUpdate(void)
{
    s16 recordNumber;

    recordNumber = Get_Rnd(0, 12) + 42;
    placedRecordSetScale(recordNumber, Get_Rnd(50, 200) / 100.0f, 4.0f);
    if (gScreenModeControlStorage.countdownTicks == EXIT_BOARD_TICK) {
        boardLoadStart(99, 0);
        actorTableRemoveRange(-1, -1);
        backgroundModelSet(-1);
        backgroundNetColorTargetSet(0.0f, 0.0f, 0.0f);
    }
    if (gScreenModeControlStorage.countdownTicks == EXIT_FADE_TICK) {
        screenFadeToBlack(22);
        placedRecordFadeOutRange(0, 125);
    }
    if (gScreenModeControlStorage.countdownTicks++ >= EXIT_SCREEN_TICK) {
        gScreenModeControlStorage.screenMode = SCREEN_END;
    }
}

/* Starts screen 2, a countdown of countdownTicks frames. */
void screenCountdownStart(s16 countdownTicks)
{
    gScreenModeControlStorage.screenMode = SCREEN_COUNTDOWN;
    gScreenModeControlStorage.countdownTicks = countdownTicks;
}

/*
 * One tick of the countdown. Once it reaches zero (read as signed) it opens the title screen and calls
 * screenFadeFromBlack(0x14).
 */
void screenCountdownTick(void)
{
    u16 remainingTicks;
    s32 remainingTicksSigned;

    remainingTicks = gScreenModeControlStorage.countdownTicks;
    gScreenModeControlStorage.countdownTicks -= 1;
    /* The count is 16-bit; shifting it up makes a wrapped value compare as signed. */
    remainingTicksSigned = remainingTicks << TICK_COUNT_BITS;
    if (remainingTicksSigned <= 0) {
        titleScreenOpen();
        screenFadeFromBlack(0x14);
    }
}

/* Opens the title screen (screen 3): closes the old texts and scatters the fifteen title records. */
void titleScreenOpen(void)
{
    s32 titleRecord = 0;

    messageCloseKind(18);
    messageCloseKind(21);
    messageCloseKind(29);
    placedRecordFadeOutRange(74, 83);
    placedRecordFadeOutRange(42, 73);
    placedRecordFadeOutRange(107, 125);
    buttonHistoryClear();
    gsLetterboxFadeSet(0);
    soundDefaultSlotReset();
    for (; titleRecord < 7; titleRecord++) {
        {
            s16 x = Get_Rnd(-256, 768);
            s16 y = Get_Rnd(-128, 640);
            placedRecordSetup(titleRecord, 9, x, y, 4.0f, 0, -1);
        }
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(7, 0, x, y, 4.0f, 0, -1);
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(8, 1, x, y, 4.0f, 0, -1);
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(9, 2, x, y, 4.0f, 0, -1);
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(10, 3, x, y, 4.0f, 0, -1);
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(11, 5, x, y, 4.0f, 0, -1);
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(12, 6, x, y, 4.0f, 0, -1);
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(13, 7, x, y, 4.0f, 0, -1);
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(14, 8, x, y, 4.0f, 0, -1);
    }
    for (titleRecord = 0; titleRecord < TITLE_RECORD_COUNT; titleRecord++) {
        placedRecordSetScale(titleRecord, 1.0f, 8.0f);
        placedRecordSetAlpha(titleRecord, 128.0f, Get_Rnd(4, 32));
    }
    placedRecordSetTarget(0, 165, 150, 4.0f, 4.0f);
    placedRecordSetTarget(1, 120, 171, 4.0f, 4.0f);
    placedRecordSetTarget(2, 210, 171, 4.0f, 4.0f);
    placedRecordSetTarget(3, 255, 192, 4.0f, 4.0f);
    placedRecordSetTarget(4, 300, 213, 4.0f, 4.0f);
    placedRecordSetTarget(5, 390, 213, 4.0f, 4.0f);
    placedRecordSetTarget(6, 345, 234, 4.0f, 4.0f);
    placedRecordSetTarget(7, 54, 172, 4.0f, 4.0f);
    placedRecordSetTarget(8, 139, 172, 4.0f, 4.0f);
    placedRecordSetTarget(9, 219, 172, 4.0f, 4.0f);
    placedRecordSetTarget(10, 298, 174, 4.0f, 4.0f);
    placedRecordSetTarget(11, 375, 172, 4.0f, 4.0f);
    placedRecordSetTarget(12, 422, 172, 4.0f, 4.0f);
    placedRecordSetTarget(13, 472, 172, 4.0f, 4.0f);
    placedRecordSetTarget(14, 370, 203, 4.0f, 4.0f);
    recordTextShowEntry(0x37A, 42, 40, 320, 24, 0.75f, 0, -1);
    messageLogInit();
    soundPlay(-1, 2, 3);
    gScreenModeControlStorage.screenMode = SCREEN_TITLE;
    gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_SOUND_TEST;
    gScreenModeControlStorage.countdownTicks = gScreenModeControlStorage.unlockStep = gScreenModeControlStorage.waveStep = 0;
}

extern s16 gWaveColorPatterns[][3];
extern s16 gSoundTestTracks[][2];

/* One frame of the title screen (screen 3): runs the countdown, colours and waves the button records, steps the lifts
 * (boardLiftsUpdate), announces unlocks, pulses the record of each pressed button, runs the sound test and checks the
 * cheat codes typed with the pad (FREE ALL STAGE, NOW SOUND TEST, EDIT LIMITED/UNLIMITED, SECRET STAGE,
 * STAGE RAPIDLOAD/ONMEMORY, MASTER CODE). START leaves the screen. */
void titleScreenUpdate(void)
{
    s16 colorPattern;
    PlacedRecord *colorRecord;
    double waveDistance;
    s32 buttonRecordIndex;
    s32 announcementReady = 0;
    s32 codeButtonPressed = 0;

    gTransformPool->slots[4].kind = -1;
    if (gScreenModeControlStorage.countdownTicks == 10) {
        characterVoicePlay(Get_Rnd(0, 3), 1);
    }
    if (gScreenModeControlStorage.countdownTicks != COUNTDOWN_ENDED) {
        if (gScreenModeControlStorage.countdownTicks++ >= COUNTDOWN_FRAMES) {
            boardLoadStart(intMaxCapped(gScreenModeControlStorage.unlockedStages, 1, STAGE_UNLOCK_COUNT) + 0x5C, 1);
            gScreenModeControlStorage.modeBits |= 0x300;
            gScreenModeControlStorage.countdownTicks = COUNTDOWN_ENDED;
            gScreenModeControlStorage.screenMode = SCREEN_TITLE;
            colorPattern = Get_Rnd(0, 7);
            colorRecord = gPlacedRecordTable;
            for (buttonRecordIndex = 0; buttonRecordIndex < PAD_RECORD_COUNT; buttonRecordIndex++, colorRecord++) {
                colorRecord->targetColor.vector.x = 160 - (160 - gWaveColorPatterns[colorPattern][0]) * buttonRecordIndex / PAD_RECORD_COUNT;
                colorRecord->targetColor.vector.y = 160 - (160 - gWaveColorPatterns[colorPattern][1]) * buttonRecordIndex / PAD_RECORD_COUNT;
                colorRecord->targetColor.vector.z = 160 - (160 - gWaveColorPatterns[colorPattern][2]) * buttonRecordIndex / PAD_RECORD_COUNT;
                colorRecord->colorSpeed.vector.x = 8.0f;
                colorRecord->colorSpeed.vector.y = 8.0f;
                colorRecord->colorSpeed.vector.z = 8.0f;
            }
        }
    } else {
        gPlacedRecordTable[10].currentY = Get_ParaboraValue(174.0f, 174.0f, gScreenModeControlStorage.waveStep % WAVE_STEP_COUNT, WAVE_STEP_COUNT, -64.0f);
        waveDistance = 16 - gScreenModeControlStorage.waveStep;
        if (waveDistance < 0.0) {
            waveDistance = -waveDistance;
        }
        gPlacedRecordTable[10].pulseScale = waveDistance * 0.1f / 16 + 0.9f;
        gScreenModeControlStorage.waveStep = (gScreenModeControlStorage.waveStep + 1) % WAVE_STEP_COUNT;
        placedRecordSetScale(Get_Rnd(0, 16) + 42, Get_Rnd(50, 150) / 125.0f, 4.0f);
        placedRecordSetScale(Get_Rnd(0, 16) + 42, Get_Rnd(50, 150) / 125.0f, 4.0f);
    }
    boardLiftsUpdate();
    gScreenModeControlStorage.elapsedFrames++;
    if ((gScreenModeControlStorage.modeBits & SCREEN_MODE_SOUND_TEST) && gScreenModeControlStorage.elapsedFrames % UNLOCK_ANNOUNCE_FRAMES == 0) {
        for (; gScreenModeControlStorage.unlockStep < UNLOCK_STEP_COUNT; gScreenModeControlStorage.unlockStep++) {
            switch (gScreenModeControlStorage.unlockStep) {
            case 0:
                if (!(gOptionWords.flags & 0x80)) {
                    announcementReady = 1;
                }
                break;
            case 1:
            case 2:
                if (gOptionWords.flags & 0x80) {
                    announcementReady = 1;
                }
                break;
            case 3:
            case 4:
                if (gScreenModeControlStorage.unlockedStages == 1) {
                    announcementReady = 1;
                }
                break;
            case 5:
                if (gScreenModeControlStorage.unlockedStages == 2) {
                    announcementReady = 1;
                }
                break;
            case 6:
                if (gScreenModeControlStorage.unlockedStages == 3) {
                    announcementReady = 1;
                }
                break;
            case 7:
                if (gScreenModeControlStorage.unlockedStages == 4) {
                    announcementReady = 1;
                }
                break;
            case 8:
                if (gScreenModeControlStorage.unlockedStages == 5) {
                    announcementReady = 1;
                }
                break;
            case 9:
                if (gScreenModeControlStorage.unlockedStages == 6) {
                    announcementReady = 1;
                }
                break;
            default:
                announcementReady = 1;
                break;
            }
            if (announcementReady == 1) {
                messageLogAddEntry(FIRST_UNLOCK_STEP_ENTRY + gScreenModeControlStorage.unlockStep++);
                break;
            }
        }
    }
    if (PadData[0].pressed & PAD_SELECT) {
        messageLogAddEntry(Get_Rnd(0, 28) + 0x1D9);
        gScreenModeControlStorage.unlockStep = UNLOCK_STEP_COUNT;
    }
#define PRESS_RECORD(port, button, index) \
    if (PadData[port].pressed & (button)) { \
        gPlacedRecordTable[index].pulseScale = 2.0f; \
        placedRecordSetScale(index, 1.0f, 4.0f); \
    }
#define PRESS_CODE_RECORD(button, index) \
    if (PadData[0].pressed & (button)) { \
        gPlacedRecordTable[index].pulseScale = 2.0f; \
        placedRecordSetScale(index, 1.0f, 4.0f); \
        buttonHistoryPush(button); \
        codeButtonPressed = 1; \
    }
    PRESS_CODE_RECORD(PAD_TRIANGLE, 0);
    PRESS_CODE_RECORD(PAD_CROSS, 1);
    PRESS_CODE_RECORD(PAD_SQUARE, 2);
    PRESS_CODE_RECORD(PAD_CIRCLE, 3);
    PRESS_CODE_RECORD(PAD_UP, 4);
    PRESS_CODE_RECORD(PAD_DOWN, 5);
    PRESS_RECORD(0, PAD_LEFT, 6);
    PRESS_RECORD(0, PAD_RIGHT, 7);
    PRESS_CODE_RECORD(PAD_L1, 8);
    PRESS_RECORD(0, PAD_L2, 9);
    PRESS_CODE_RECORD(PAD_R1, 10);
    PRESS_CODE_RECORD(PAD_R2, 11);
    PRESS_CODE_RECORD(PAD_SELECT, 12);
    PRESS_RECORD(1, PAD_TRIANGLE, 2);
    PRESS_RECORD(1, PAD_CROSS, 3);
    PRESS_RECORD(1, PAD_SQUARE, 4);
    PRESS_RECORD(1, PAD_CIRCLE, 5);
    PRESS_RECORD(1, PAD_UP, 6);
    PRESS_RECORD(1, PAD_DOWN, 7);
    PRESS_RECORD(1, PAD_LEFT, 8);
    PRESS_RECORD(1, PAD_RIGHT, 9);
    PRESS_RECORD(1, PAD_L1, 10);
    PRESS_RECORD(1, PAD_L2, 11);
    PRESS_RECORD(1, PAD_R1, 12);
    PRESS_RECORD(1, PAD_R2, 13);
    PRESS_RECORD(1, PAD_SELECT, 14);
#undef PRESS_RECORD
#undef PRESS_CODE_RECORD
    if (gScreenModeControlStorage.modeBits & SCREEN_MODE_SOUND_TEST) {
        if (PadData[0].pressed & PAD_UP) {
            gScreenModeControlStorage.menuCursor = (gScreenModeControlStorage.menuCursor + SOUND_TEST_TRACKS
                                                    - 1) % SOUND_TEST_TRACKS;
            messageLogAddEntry(gScreenModeControlStorage.menuCursor + SOUND_TEST_ENTRY);
        }
        if (PadData[0].pressed & PAD_DOWN) {
            gScreenModeControlStorage.menuCursor = (gScreenModeControlStorage.menuCursor + 1) % SOUND_TEST_TRACKS;
            messageLogAddEntry(gScreenModeControlStorage.menuCursor + SOUND_TEST_ENTRY);
        }
        if (gScreenModeControlStorage.menuCursor < SOUND_TEST_MUSIC_TRACKS) {
            if (PadData[0].heldAndPressed & PAD_PRESSED(PAD_CIRCLE | PAD_CROSS)) {
                soundIdVoicesReset(gScreenModeControlStorage.soundTestHandle);
                gScreenModeControlStorage.soundTestHandle =
                    voicePlay(-1, gSoundTestTracks[gScreenModeControlStorage.menuCursor][0],
                                  gSoundTestTracks[gScreenModeControlStorage.menuCursor][1]);
            }
            if (PadData[0].heldAndPressed & PAD_PRESSED(PAD_TRIANGLE | PAD_SQUARE)) {
                soundIdVoicesReset(gScreenModeControlStorage.soundTestHandle);
            }
        } else {
            if (PadData[0].pressed & PAD_CIRCLE) {
                characterVoicePlay(0, gScreenModeControlStorage.menuCursor - SOUND_TEST_MUSIC_TRACKS + 1);
            }
            if (PadData[0].pressed & PAD_CROSS) {
                characterVoicePlay(1, gScreenModeControlStorage.menuCursor - SOUND_TEST_MUSIC_TRACKS + 1);
            }
            if (PadData[0].pressed & PAD_TRIANGLE) {
                characterVoicePlay(2, gScreenModeControlStorage.menuCursor - SOUND_TEST_MUSIC_TRACKS + 1);
            }
            if (PadData[0].pressed & PAD_SQUARE) {
                characterVoicePlay(3, gScreenModeControlStorage.menuCursor - SOUND_TEST_MUSIC_TRACKS + 1);
            }
        }
    }
    if (codeButtonPressed == 1 && gCheatCodesEnabled == 1) {
        if (buttonHistoryMatches("LRLRLR88224466Z") == 1) {
            characterVoicePlay(0, 3);
            buttonHistoryClear();
            gScreenModeControlStorage.unlockedStages = STAGE_UNLOCK_COUNT;
            recordTextShow("FREE ALL STAGE!", 0x54, 0x4C, 0x40, 0x18, 0.75f, 0, 0x78);
            messageLogAddEntry(0x236);
        }
        if (buttonHistoryMatches("UDLR8246Z") == 1) {
            characterVoicePlay(0, 4);
            gScreenModeControlStorage.modeBits |= SCREEN_MODE_SOUND_TEST;
            recordTextShow("NOW SOUND TEST!", 0x54, 0x4C, 0x40, 0x18, 0.75f, 0, 0x78);
            gScreenModeControlStorage.menuCursor = 0;
            gScreenModeControlStorage.unlockStep = UNLOCK_STEP_COUNT;
            messageLogAddEntry(0x233);
            messageLogAddEntry(SOUND_TEST_ENTRY);
        }
        if (buttonHistoryMatches("4646LRLR4646LRLRZ") == 1) {
            if (gOptionWords.flags & OPTION_EDIT_UNLIMITED) {
                characterVoicePlay(1, 2);
                gOptionWords.flags &= ~OPTION_EDIT_UNLIMITED;
                recordTextShow("EDIT LIMITED!", 0x54, 0x64, 0x40, 0x18, 0.75f, 0, 0x78);
                messageLogAddEntry(0x238);
            } else {
                characterVoicePlay(1, 1);
                gOptionWords.flags |= OPTION_EDIT_UNLIMITED;
                recordTextShow("EDIT UNLIMITED!", 0x54, 0x4C, 0x40, 0x18, 0.75f, 0, 0x78);
                messageLogAddEntry(0x237);
            }
        }
        if (buttonHistoryMatches("UUDDLRLR62") == 1) {
            characterVoicePlay(1, 7);
            gScreenModeControlStorage.unlockedStages = intMaxCapped(gScreenModeControlStorage.unlockedStages, 0, 8);
            recordTextShow("SECRET STAGE!", 0x54, 0x64, 0x40, 0x18, 0.75f, 0, 0x78);
        }
        if (buttonHistoryMatches("2648LLLLRRRRZ") == 1) {
            if (gOptionWords.flags & OPTION_STAGE_ONMEMORY) {
                characterVoicePlay(1, 6);
                gOptionWords.flags &= ~OPTION_STAGE_ONMEMORY;
                recordTextShow("STAGE RAPIDLOAD!", 0x54, 0x40, 0x40, 0x18, 0.75f, 0, 0x78);
                messageLogAddEntry(0x234);
            } else {
                characterVoicePlay(0, 5);
                gOptionWords.flags |= OPTION_STAGE_ONMEMORY;
                recordTextShow("STAGE ONMEMORY!", 0x54, 0x4C, 0x40, 0x18, 0.75f, 0, 0x78);
                messageLogAddEntry(0x235);
            }
        }
        if (buttonHistoryMatches("882264U8U4U2U6D8D4D2D6LRZLRZ") == 1) {
            characterVoicePlay(0, 5);
            gCheatCodesEnabled = 1;
            gMasterCodeActive = 1;
            gOptionWords.flags |= OPTION_MASTER_CODE;
            optionUnlocksUpdate(1);
            recordTextShow("MASTER CODE ON!", 0x54, 0x4C, 0x40, 0x18, 0.75f, 0, 0x78);
        }
    }
    if (PadData[0].pressed & PAD_START) {
        mainMenuOpen();
        menuCursorInit(0);
        placedRecordFadeOutRange(0, 14);
        placedRecordFadeOutRange(42, 73);
    }
}

/* Opens the main menu (screen 4): its title record, six entries (the first and the last in their own colours). */
void mainMenuOpen(void)
{
    s32 menuEntry;

    messageCloseKind(MESSAGE_KIND_CHARACTER_SELECT);
    messageCloseKind(MESSAGE_KIND_CHARACTER_SELECT_LABEL);
    placedRecordFadeOutRange(0x6B, 0x7D);
    recordTextShowEntry(0x37C, 0x10, 0x20, 0x40, 0x1F, 1.0f, 0, -1);
    gScreenModeControlStorage.menuTexts[0] = messageShowEntry(0x25A, MESSAGE_KIND_MAIN_MENU, 0x30, 0x64, -1, -1, 0, 0, 2.0f, 0, 0x80272F5F);
    gScreenModeControlStorage.menuTextColors[0] = 0x80272F5F;
    for (menuEntry = 1; menuEntry < 6; menuEntry++) {
        gScreenModeControlStorage.menuTexts[menuEntry] =
            messageShowEntry(0x25A + menuEntry, MESSAGE_KIND_MAIN_MENU, 0x30, 0x64 + menuEntry * 0x28, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[menuEntry] = 0x802F4F5F;
    }
    gScreenModeControlStorage.menuTexts[6] = messageShowEntry(0x260, MESSAGE_KIND_MAIN_MENU, 0x30, 0x154, -1, -1, 0, 0, 2.0f, 0, 0x808F5F00);
    gScreenModeControlStorage.menuTextColors[6] = 0x808F5F00;
    gScreenModeControlStorage.menuTexts[7] = -1;
    gScreenModeControlStorage.screenMode = SCREEN_MAIN_MENU;
    gsMenuDimFadeSet(1);
}

void helpMenuOpen(void);

/*
 * One frame of the main menu (screen 4): menu input, a popup for choice -3, and the screen the player chose:
 * 0 stage groups, 1 character select, 2 board editor, 3 options, 4 help, 5 and -1 the title, 6 the exit sequence (exitSequenceStart).
 */
void mainMenuUpdate(void)
{
    s32 menuChoice;
    s16 menuRecord;
    Vector4 popupPosition;

    gTransformPool->slots[0].kind = -1;
    gTransformPool->slots[1].kind = -1;
    gTransformPool->slots[3].kind = -1;
    gScreenModeControlStorage.modeBits &= ~0x20;
    if (Get_Rnd(0, 0) == 0) {
        menuRecord = Get_Rnd(0, 9) + 16;
        placedRecordSetScale(menuRecord, Get_Rnd(50, 150) / 100.0f, 4.0f);
    }
    menuChoice = menuCursorUpdate(16, 56, 1, 7, 1);
    switch (menuChoice) {
    case MENU_CHOICE_POPUP:
    {
        s32 textHandle;
        messageCloseKind(MESSAGE_KIND_MAIN_MENU_POPUP);
        textHandle = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        popupPosition.y = gScreenModeControlStorage.menuCursor * 40.0f + 20.0f + 100.0f;
        popupPosition.x = gScreenModeControlStorage.textX[textHandle] + gScreenModeControlStorage.textWidth[textHandle] - 20.0f;
        popupPosition.z = 0.0f;
        popupPosition.w = 1.0f;
        messageShowEntry(gScreenModeControlStorage.menuCursor + 0x261, MESSAGE_KIND_MAIN_MENU_POPUP, 224, 192,
            -1, -1, 0, &popupPosition, 1.0f, 0, -1);
        break;
    }
    case MAIN_MENU_CHOICE_STAGE_GROUPS:
        stageGroupMenuOpen(6);
        gScreenModeControlStorage.modeBits |= 2;
        menuCursorInit(1);
        break;
    case MAIN_MENU_CHOICE_CHARACTER_SELECT:
        characterSelectOpen();
        menuCursorInit(1);
        gsMenuDimFadeSet(0);
        break;
    case MAIN_MENU_CHOICE_BOARD_EDITOR:
        boardEditorOpen(1);
        gsMenuDimFadeSet(0);
        break;
    case MAIN_MENU_CHOICE_OPTIONS:
        optionMenuOpen(gScreenModeControlStorage.screenMode);
        menuCursorInit(1);
        break;
    case MAIN_MENU_CHOICE_HELP:
        helpMenuOpen();
        menuCursorInit(1);
        break;
    case -1:
    case MAIN_MENU_CHOICE_TITLE:
        titleScreenOpen();
        gsMenuDimFadeSet(0);
        break;
    case MAIN_MENU_CHOICE_SCREEN_SETUP:
        exitSequenceStart();
        gsMenuDimFadeSet(0);
        break;
    }
    if (menuChoice >= -1) {
        placedRecordFadeOutRange(16, 25);
        messageCloseKind(0);
        messageCloseKind(MESSAGE_KIND_MAIN_MENU);
        messageCloseKind(MESSAGE_KIND_MAIN_MENU_POPUP);
    }
}

extern int gCharacterSelectColors[];

/* Opens the character select (screen 22): four cursor entries, the four selected characters and a board. */
void characterSelectOpen(void)
{
    s32 cursorText;
    s32 characterSlot;

    messageShowEntry(0x268, MESSAGE_KIND_CHARACTER_SELECT, 16, 16, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (cursorText = 0; cursorText < CHARACTER_SLOT_COUNT; cursorText++) {
        gScreenModeControlStorage.menuTexts[cursorText] = messageShowEntry(0x269 + cursorText, MESSAGE_KIND_CHARACTER_SELECT, 48, 60 + cursorText * 80,
            -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[cursorText] = 0x802F4F5F;
    }
    for (characterSlot = 0; characterSlot < CHARACTER_SLOT_COUNT; characterSlot++) {
        gScreenModeControlStorage.menuTexts[characterSlot + CHARACTER_PICK_TEXT_FIRST] = messageShowEntry(gOptionWords.characterIndex[characterSlot] + CHARACTER_NAME_TEXT_FIRST,
            MESSAGE_KIND_CHARACTER_SELECT, 64, 100 + characterSlot * 80, -1, -1, 0, 0, 2.0f, 0, gCharacterSelectColors[characterSlot]);
        gScreenModeControlStorage.menuTextColors[characterSlot + CHARACTER_PICK_TEXT_FIRST] = gCharacterSelectColors[characterSlot];
    }
    messageShowEntry(0x26D, MESSAGE_KIND_CHARACTER_SELECT_LABEL, 200, 368, -1, -1, 0, 0, 2.0f, 0, 0x6C3F3F5F);
    actorTableRemoveRange(-1, -1);
    boardLoadStart(Get_Rnd(0, 2) + 90, 1);
    gScreenModeControlStorage.modeBits |= 0x100;
    gScreenModeControlStorage.modeBits &= ~0x200;
    gScreenModeControlStorage.modeBits &= ~0x40;
    gScreenModeControlStorage.modeBits |= 0x20;
    gScreenModeControlStorage.screenMode = SCREEN_CHARACTER_SELECT;
    gScreenModeControlStorage.menuColumn = 1;
    gScreenModeControlStorage.menuCursor = 0;
}

/*
 * One frame of the character select. The menu cursor picks a character for the selected slot (menuCursor); a
 * character already picked in another slot is skipped. Then the model and motion files of that character are read
 * (cdReadSlotStart 0 and 1). Menu choices -3 and -2 keep the screen; any other choice reopens the main menu.
 */
void characterSelectUpdate(void)
{
    s32 menuChoice;
    s32 keepOpen;
    s16 direction;
    s32 candidateBuffer;
    s32 actorIndex;
    s32 selectedSlot;
    s32 actorFileIndex;
    void *modelFile;
    void *motionFile;

    modelFile = 0;
    motionFile = 0;
    if (actorTableCountActive() < 4) {
        return;
    }
    if (++gScreenModeControlStorage.elapsedFrames % 10 == 0) {
        actorTableHurryLongestSpawn();
    }
    gScreenModeControlStorage.menuColumn = 1;
    if (xglCdReadFileTable[1].state == 0) {
        menuChoice = menuCursorUpdate(16, 56, 3, 4, 1);
        /* kept: keepOpen is set both before and after the switch; one assignment decides the register and merge layout. */
        keepOpen = menuChoice < -1;
        switch (menuChoice) {
        case -3:
        case -2:
            break;
        case -1:
            mainMenuOpen();
            menuCursorInit(1);
            break;
        default:
            mainMenuOpen();
            menuCursorInit(1);
            break;
        }
        keepOpen = menuChoice < -1;
    } else {
        keepOpen = 1;
    }
    if (gScreenModeControlStorage.menuCursor < CHARACTER_SLOT_COUNT &&
        (gScreenModeControlStorage.menuColumn == 0 || gScreenModeControlStorage.menuColumn == 2)) {
        direction = gScreenModeControlStorage.menuColumn - 1;
        for (;;) {
            gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor] =
                (gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor] + direction + CHARACTER_COUNT) % CHARACTER_COUNT;
            if (optionCharacterBitTest(gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor]) != 1) {
                continue;
            }
            for (selectedSlot = 0; selectedSlot < CHARACTER_SLOT_COUNT; selectedSlot++) {
                if (gScreenModeControlStorage.menuCursor != selectedSlot &&
                    gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor] == gOptionWords.characterIndex[selectedSlot]) {
                    break;
                }
            }
            if (selectedSlot == CHARACTER_SLOT_COUNT) {
                break;
            }
        }
        messageSlotsReset(gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor + CHARACTER_PICK_TEXT_FIRST]);
        gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor + CHARACTER_PICK_TEXT_FIRST] =
            messageShowEntry(gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor] + CHARACTER_NAME_TEXT_FIRST,
                MESSAGE_KIND_CHARACTER_SELECT, 64, gScreenModeControlStorage.menuCursor * 80 + 100, -1, -1, 0, 0, 2.0f, 0,
                gScreenModeControlStorage.menuTextColors[gScreenModeControlStorage.menuCursor + CHARACTER_PICK_TEXT_FIRST]);
        for (actorIndex = 0; actorIndex < 4; actorIndex++) {
            if (gMovingActorSlots.slots[actorIndex].id == gScreenModeControlStorage.menuCursor) {
                actorTableStartCharacterSwap(actorIndex);
                break;
            }
        }
        for (candidateBuffer = 0; candidateBuffer < CHARACTER_BUFFER_COUNT; candidateBuffer++) {
            for (actorFileIndex = 0; actorFileIndex < 4; actorFileIndex++) {
                if (gScreenModeControlStorage.modelBuffers[candidateBuffer] == gActorFiles[actorFileIndex].dataA) {
                    break;
                }
            }
            if (actorFileIndex == 4) {
                modelFile = gScreenModeControlStorage.modelBuffers[candidateBuffer];
                break;
            }
        }
        for (candidateBuffer = 0; candidateBuffer < CHARACTER_BUFFER_COUNT; candidateBuffer++) {
            for (actorFileIndex = 0; actorFileIndex < 4; actorFileIndex++) {
                if (gScreenModeControlStorage.motionBuffers[candidateBuffer] == gActorFiles[actorFileIndex].dataB) {
                    break;
                }
            }
            if (actorFileIndex == 4) {
                motionFile = gScreenModeControlStorage.motionBuffers[candidateBuffer];
                break;
            }
        }
        cdReadSlotStart(0, CHARACTER_FILES(gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor]).modelFile, modelFile);
        cdReadSlotStart(1, CHARACTER_FILES(gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor]).motionFile, motionFile);
        cdReadSlotStart(2, gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor] + 1, 0);
    }
    if (!keepOpen) {
        messageCloseKind(MESSAGE_KIND_CHARACTER_SELECT);
        messageCloseKind(MESSAGE_KIND_CHARACTER_SELECT_LABEL);
        gScreenModeControlStorage.modeBits &= ~0x20;
    }
}

/* Opens the help menu (screen 5): a title and nine topics, each with a popup text. */
void helpMenuOpen(void)
{
    s32 i;

    messageCloseKind(MESSAGE_KIND_CHARACTER_SELECT);
    messageCloseKind(MESSAGE_KIND_CHARACTER_SELECT_LABEL);
    messageShowEntry(0x270, MESSAGE_KIND_HELP_TITLE, 0x50, 0x18, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (i = 0; i < HELP_MENU_ENTRY_COUNT; i++) {
        gScreenModeControlStorage.menuTexts[i] =
            messageShowEntry(0x271 + i, MESSAGE_KIND_HELP_ENTRY, 0x20, 0x58 + i * 0x24, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    gScreenModeControlStorage.menuTexts[HELP_MENU_ENTRY_COUNT] = -1;
    gScreenModeControlStorage.screenMode = SCREEN_HELP_MENU;
    gScreenModeControlStorage.countdownTicks = COUNTDOWN_ENDED;
    gsMenuDimFadeSet(1);
}

/* One frame of the help menu (screen 5): the countdown must end before the menu takes input; choices 0..8 set countdownTicks. */
void helpMenuUpdate(void)
{
    s32 menuChoice;
    s32 textHandle;
    Vector4 popupPosition;

    gScreenModeControlStorage.modeBits &= ~0x20;
    if (gScreenModeControlStorage.countdownTicks != COUNTDOWN_ENDED) {
        if (PadData[0].heldAndPressed & PAD_PRESSED(PAD_CIRCLE | PAD_CROSS)) {
            messageCloseKind(MESSAGE_KIND_HELP_TITLE);
            messageCloseKind(MESSAGE_KIND_HELP_RESULT);
            helpMenuOpen();
            menuCursorInit(1);
        }
        return;
    }
    menuChoice = menuCursorUpdate(16, 56, 1, 9, 1);
    switch (menuChoice) {
    case -1:
        mainMenuOpen();
        gsMenuDimFadeSet(0);
        menuCursorInit(1);
        break;
    case MENU_CHOICE_POPUP:
        messageCloseKind(MESSAGE_KIND_HELP_POPUP);
        textHandle = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        popupPosition.x = gScreenModeControlStorage.textX[textHandle] + gScreenModeControlStorage.textWidth[textHandle] - 20.0f;
        popupPosition.y = gScreenModeControlStorage.menuCursor * 36.0f + 20.0f + 88.0f;
        popupPosition.z = 0.0f;
        popupPosition.w = 1.0f;
        messageShowEntry(gScreenModeControlStorage.menuCursor + 0x27A, MESSAGE_KIND_HELP_POPUP, 288, 320,
            -1, -1, 0, &popupPosition, 1.0f, 0, -1);
        break;
    case 0:
        messageShowEntry(0x1A3, MESSAGE_KIND_HELP_RESULT, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 0;
        break;
    case 1:
        messageShowEntry(0x1A4, MESSAGE_KIND_HELP_RESULT, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 1;
        break;
    case 2:
        messageShowEntry(0x1A5, MESSAGE_KIND_HELP_RESULT, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 2;
        break;
    case 3:
        messageShowEntry(0x1A6, MESSAGE_KIND_HELP_RESULT, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 3;
        break;
    case 4:
        messageShowEntry(0x1AC, MESSAGE_KIND_HELP_RESULT, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 4;
        break;
    case 5:
        messageShowEntry(0x1AD, MESSAGE_KIND_HELP_RESULT, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 5;
        break;
    case 6:
        messageShowEntry(0x1AE, MESSAGE_KIND_HELP_RESULT, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 6;
        break;
    case 7:
        messageShowEntry(0x1AF, MESSAGE_KIND_HELP_RESULT, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 7;
        break;
    case 8:
        messageShowEntry(0x1B0, MESSAGE_KIND_HELP_RESULT, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 8;
        break;
    }
    if (menuChoice >= -1) {
        if (menuChoice == -1) {
            messageCloseKind(MESSAGE_KIND_HELP_TITLE);
        }
        messageCloseKind(MESSAGE_KIND_HELP_ENTRY);
        messageCloseKind(MESSAGE_KIND_HELP_POPUP);
    }
}

/* .data: the wave colour patterns (one s16 red, green, blue triple each) and the character select colours. */
s16 gWaveColorPatterns[8][3] = {
    { 128, 64, 64 },
    { 64, 128, 64 },
    { 64, 64, 128 },
    { 128, 128, 64 },
    { 128, 64, 128 },
    { 64, 128, 128 },
    { 128, 96, 64 },
    { 96, 128, 64 }
};
int gCharacterSelectColors[4] = {
    0x803F3F7F, 0x807F3F3F, 0x803F7F3F, 0x807F3F7F
};
