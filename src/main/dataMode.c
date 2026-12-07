#include "common.h"
#include "main/helpLine.h"
#include "main/keyGuide.h"
typedef signed char s8;

typedef unsigned char u8;

typedef int s32;

#include "main/xc_decode.h"
#include "main/xgl_render.h"
#include "main/sound_driver.h"
#include "main/njString.h"
#include "main/fontQueue.h"
#include "main/menuStatusWindows.h"
#include "main/xglCdReadQueue.h"
#include "main/messageRuntime.h"
#include "main/mcSaveImage.h"

extern u8 *gRenderCallback;
extern s8 gVsyncsPerFrame;
s32 dataModeStateMachine();
void dataModeEnter(void);
void dataModeLeave(void);
extern unsigned char battleHudBenchOpen[];

/* Runs the Data mode like dataModeRun (entry from the debug menu) and returns 0; a nonzero step result points
 * gRenderCallback at battleHudBenchOpen instead. */
s32 dataModeRunFromDebugMenu(void) {
    s32 guardedStepResult;
    s32 savedFlag;

    savedFlag = gVsyncsPerFrame;
    gVsyncsPerFrame = 1;
    dataModeEnter();
    guardedStepResult = dataModeStateMachine();
    dataModeLeave();
    if (guardedStepResult != 0) {
        guardedStepResult = 0;
        gRenderCallback = battleHudBenchOpen;
    }
    gVsyncsPerFrame = savedFlag;
    return guardedStepResult;
}

extern unsigned char stateKeyTableRoot[];
void xcBlockClear(void *block);

/* Loads the state key table (XC load key 0x0900000A) into stateKeyTableRoot and waits for the queue to drain. */
void tableSubmitRequest(void) {
    XcLoadCommand packet;

    xcBlockClear(&packet);
    packet.key = 0x0900000A;
    packet.buffer = stateKeyTableRoot;
    xcLoadFile(&packet);
    xglCdWaitQueueDrain(0, 0, 0);
}

s32 tableGetWord(u8 *table, s32 offset);
s32 tableResolveEntry(u8 *table, s32 offset);

/* Looks up slotKey in the slot key table, whose offset is word 0x19 of stateKeyTableRoot. */
s32 stateSlotKeyLookup(s32 slotKey) {
    s32 slotKeyTableOffset;
    slotKeyTableOffset = tableGetWord(stateKeyTableRoot, 0x19);
    return tableResolveEntry(&stateKeyTableRoot[slotKeyTableOffset], slotKey);
}

/* Looks up key of group groupId in the group key table (word 1 of stateKeyTableRoot, 8 bytes per group). */
s32 groupKeyLookup(s32 groupId, s32 key) {
    s32 groupKeyTableOffset;
    groupKeyTableOffset = tableGetWord(stateKeyTableRoot, 1);
    return tableResolveEntry(&stateKeyTableRoot[groupKeyTableOffset], key + (groupId * 8));
}

/* Returns the second word (+4) of the key record of group groupId. */
s32 groupKeySecondWordGet(s32 groupId) {
    s32 groupKeyTableOffset;
    groupKeyTableOffset = tableGetWord(stateKeyTableRoot, 1);
    return tableGetWord(&stateKeyTableRoot[groupKeyTableOffset], (groupId * 8) + 4);
}

/* Returns the key of member 0 or 1 of the group pair groupId (table word 3, 4 bytes per group); 0 for any other member. */
s32 groupPairKeyValueGet(s32 groupId, s32 pairMember) {
    u8 *groupPairKeyTable;

    groupPairKeyTable = &stateKeyTableRoot[tableGetWord(stateKeyTableRoot, 3)];
    if (pairMember == 0) {
        return tableResolveEntry(groupPairKeyTable, (groupId * 4) + 1);
    }
    if (pairMember == 1) {
        return tableResolveEntry(groupPairKeyTable, (groupId * 4) + 3);
    }
    return 0;
}

/* Returns the auxiliary word (+2) of the group pair record of groupId (table word 3). */
s32 groupPairKeyAuxWordGet(s32 groupId) {
    s32 groupPairKeyTableOffset;
    groupPairKeyTableOffset = tableGetWord(stateKeyTableRoot, 3);
    return tableGetWord(&stateKeyTableRoot[groupPairKeyTableOffset], (groupId * 4) + 2);
}

/* Fills slotAttributes[1..7] with the keys and words of slot slotNumber of group groupId (8 bytes per slot). */
void groupSlotKeyRecordFill(s32 *slotAttributes, s32 groupId, s32 slotNumber) {
    s32 slotKeyOffset;
    u8 *groupSlotKeyTable;

    groupSlotKeyTable = &stateKeyTableRoot[tableGetWord(stateKeyTableRoot, (groupId * 2) + 1)];
    slotKeyOffset = slotNumber * 8;
    slotAttributes[1] = tableResolveEntry(groupSlotKeyTable, slotKeyOffset + 1);
    slotAttributes[2] = tableResolveEntry(groupSlotKeyTable, slotKeyOffset + 2);
    slotAttributes[3] = tableGetWord(groupSlotKeyTable, slotKeyOffset + 3);
    slotAttributes[4] = tableGetWord(groupSlotKeyTable, slotKeyOffset + 4);
    slotAttributes[5] = tableGetWord(groupSlotKeyTable, slotKeyOffset + 5);
    slotAttributes[6] = tableGetWord(groupSlotKeyTable, slotKeyOffset + 6);
    slotAttributes[7] = tableGetWord(groupSlotKeyTable, slotKeyOffset + 7);
}

s32 memset();

typedef struct ListCursor {
    /* 0x00 */ s32 unk_00;
    /* 0x04 */ s32 position;
    /* 0x08 */ s32 lastItemIndex;
    /* 0x0C */ s32 windowStart;
    /* 0x10 */ s32 cursorRow;
    /* 0x14 */ s32 lastRowIndex;
    /* 0x18 */ s32 positionSaved;
    /* 0x1C */ s32 flag_a;
    /* 0x20 */ s32 flag_b;
    /* 0x24 */ s8 flag_c;
} ListCursor;

typedef struct DataModeStringSlot {
    u8 bytes[0x100];
} DataModeStringSlot;

typedef struct MemoryCodeEventBlock {
    u8 unk_00[0x28];
    ListCursor eventCursor; /* 0x28 */
    ListCursor sceneCursor; /* 0x50 */
    u8 unk_78[0xA80 - 0x78];
    DataModeStringSlot names[5]; /* 0xA80 */
    u8 rows[14][0x100];      /* 0xF80 */
    s32 peakRowWidth;        /* 0x1D80: widest row */
    s32 previousReady;       /* 0x1D84 */
    s32 slots[20];           /* 0x1D88 */
    u8 unk_1DD8[0x1DE0 - 0x1DD8];
    u8 statusA[0x100];
    u8 statusB[0x100];
    s32 stateA; /* 0x1FE0 */
    s32 stateB; /* 0x1FE4 */
    s32 unk_1FE8;
    s32 unk_1FEC;
    short seedFirst;  /* 0x1FF0 */
    short seedSecond; /* 0x1FF2 */
    u8 unk_1FF4;
    s8 groupByte; /* 0x1FF5 */
    s8 slotCount; /* 0x1FF6 */
    s8 ordinal;   /* 0x1FF7 */
    s8 unk_1FF8;
    s8 unk_1FF9;
    s8 ctlA; /* 0x1FFA */
    s8 ctlB; /* 0x1FFB */
} MemoryCodeEventBlock;

extern unsigned char gMemoryCodeEventBlockSet[];

#define MEMORY_CODE_EVENT_BLOCK ((MemoryCodeEventBlock *) ((u8 *)&gMemoryCodeEventBlockSet))

/*
 * Walks the 0x20-byte records of group groupId; each record starts with the "EVE" tag.
 * For every record it stores the running ordinal of the slots that hit into MEMORY_CODE_EVENT_BLOCK->slots.
 */
void memoryCodeBuildEvents(s32 groupId) {
    MemoryCodeEventBlock *block;
    u8 *record;
    u8 *cursor;
    s32 recordOffset;
    s32 recordIndex;
    s32 hitCount;
    s32 slotKeyBase;
    s32 secondHit;

    recordIndex = 0;
    hitCount = 0;
    recordOffset = tableGetWord(stateKeyTableRoot, groupId * 2 + 1);
    MEMORY_CODE_EVENT_BLOCK->slotCount = 0;
    record = &stateKeyTableRoot[recordOffset];
    MEMORY_CODE_EVENT_BLOCK->ordinal = 0;
    memset(MEMORY_CODE_EVENT_BLOCK->slots, -1, 0x50);
    if ((s8) record[0] == 0x45 && (s8) record[1] == 0x56 && (s8) record[2] == 0x45) {
        cursor = record;
        for (;;) {
            slotKeyBase = recordIndex * 8;
            recordIndex++;
            if (tableResolveEntry(record, slotKeyBase + 1)) {
                MEMORY_CODE_EVENT_BLOCK->slots[hitCount] = MEMORY_CODE_EVENT_BLOCK->ordinal;
                hitCount++;
                MEMORY_CODE_EVENT_BLOCK->slotCount++;
            }
            block = MEMORY_CODE_EVENT_BLOCK;
            secondHit = tableResolveEntry(record, slotKeyBase + 2);
            if (secondHit) {
                block->ordinal++;
            }
            cursor += 0x20;
            if (!((s8) cursor[0] == 0x45 && (s8) cursor[1] == 0x56 && (s8) cursor[2] == 0x45)) {
                break;
            }
        }
    }
    MEMORY_CODE_EVENT_BLOCK->slots[hitCount] = MEMORY_CODE_EVENT_BLOCK->ordinal;
}

/* State block of the Data mode (gDataModeScreen); only the offsets read or written by the routines below are named. */
typedef struct DataModeState {
    s32 jpegSource;          /* 0x00 */
    s32 jpegDestination;         /* 0x04 */
    s32 keyGuideMask0;          /* 0x08 */
    s32 keyGuideText0;             /* 0x0C */
    s32 keyGuideMask1;          /* 0x10 */
    s32 keyGuideText1;             /* 0x14 */
    s32 keyGuideMask2;          /* 0x18 */
    s32 keyGuideText2;             /* 0x1C */
    s32 keyGuideMask3;          /* 0x20 */
    s32 keyGuideText3;             /* 0x24 */
    s32 keyGuideMask4;          /* 0x28 */
    s32 keyGuideText4;          /* 0x2C */
    s32 keyGuideMask5;          /* 0x30 */
    s32 keyGuideText5;             /* 0x34 */
    s32 keyGuideMask6;          /* 0x38 */
    s32 keyGuideText6;             /* 0x3C */
    s32 keyGuideMask7;          /* 0x40 */
    s32 keyGuideText7;          /* 0x44 */
    s32 keyGuideMask8;          /* 0x48 */
    s32 keyGuideText8;             /* 0x4C */
    s32 keyGuideMask9;          /* 0x50 */
    s32 keyGuideText9;             /* 0x54 */
    s32 keyGuideMask10;          /* 0x58 */
    s32 keyGuideText10;             /* 0x5C */
    s32 keyGuideMask11;          /* 0x60 */
    s32 keyGuideText11;          /* 0x64 */
    s32 keyGuideMask12;          /* 0x68 */
    s32 keyGuideText12;             /* 0x6C */
    s32 keyGuideMask13;          /* 0x70 */
    s32 keyGuideText13;          /* 0x74 */
    u8 unk_78[0x348];
    s32 fadeInFrame;              /* 0x3C0 */
    s32 progressValue;
    s32 (*frameCallback)();       /* 0x3C8 */
    void (*drawCallback)(void);  /* 0x3CC */
    s32 sheetIndex;            /* 0x3D0 */
    s32 groupOneKeyOneLookup;          /* 0x3D4 */
    s32 stateIndex;
    s32 modelViewerHelpShown;
    s32 unk_3E0;
    s32 unk_3E4;
    s32 unk_3E8;
    s32 unk_3EC;
    s32 unk_3F0;
    s32 unk_3F4;
    s32 unk_3F8;
    s32 unk_3FC;
    s32 unk_400;
    s32 swimsuitAllowed;
    s32 swimsuitOn;
    s32 swimsuitShown;
    s32 discCheck;         /* 0x410 */
    s32 discCheckPrevious;
    s8 eventScreenPhase;                 /* 0x418 */
    u8 unk_419[0x2];
    s8 frameCallbackFlag;          /* 0x41B */
    u8 unk_41C[0x4];
} DataModeState;

extern DataModeState gDataModeScreen;
void memoryCodeCountUnlockedEvents();

/*
 * Re-filters the pending slots of the current group against slotKeyLimit and counts the ones that pass.
 */
void memoryCodeCountUnlockedEvents(void) {
    s32 slotAttributes[8];
    s32 slotIndex;
    s32 pendingSlotCount;

    pendingSlotCount = (s8) MEMORY_CODE_EVENT_BLOCK->slotCount;
    MEMORY_CODE_EVENT_BLOCK->slotCount = 0;
    for (slotIndex = 1; slotIndex < pendingSlotCount + 1; slotIndex++) {
        groupSlotKeyRecordFill(slotAttributes, MEMORY_CODE_EVENT_BLOCK->groupByte + 2, MEMORY_CODE_EVENT_BLOCK->slots[slotIndex] - 1);
        if (gDataModeScreen.progressValue >= slotAttributes[6]) {
            MEMORY_CODE_EVENT_BLOCK->slotCount++;
        }
    }
}

/* Runs one Data mode step with gVsyncsPerFrame forced to 1, then restores the previous value. */
void dataModeRun(void) {
    s32 savedFlag;

    savedFlag = gVsyncsPerFrame;
    gVsyncsPerFrame = 1;
    dataModeEnter();
    dataModeStateMachine();
    dataModeLeave();
    gVsyncsPerFrame = savedFlag;
}

void clearSaveTables(void);
void Game(void);
void dataModeRebuild(void);
s32 jpegBuffersRelease(void);
void memoryCodeEventScreenInit(void);
s32 tuSceneSetupPoll(void);
s32 dataModeSwimsuitAllowed(void);
s32 storyProgressOrClearGet(void);
void narrEvPlayEpisode(s32 episode);
void saveScreenRun(s32 mode);
void xglPadSetRepeat();
void xglRenderLockClear(void);
void *xglStudioGetActiveCamera(void);
void xglSleep(void);
void dataModeDraw(void);
void allocateBuffers(void);
extern u8 gRenderStateBlock[];
extern void (*gGameLoopCallbacks[])(void);
extern u8 gGameLoopRuntimeStorage[];
extern unsigned char gModelViewerSeenFlags[256];
extern char gDataModeSheetName[];
s8 runFrameCallbackAndGetFlag(void);

/*
 * State machine of the Data mode: runs the handler of (&gDataModeScreen)->stateIndex, repeating until
 * frameCallbackFlag is set, and returns that flag.
 */
s32 dataModeStateMachine(void) {
    DataModeState *state;
    s8 frameFlag;
    s8 frameFlagByte;

    StateSaveImage *placement = &gSaveImage.savedState;

    do {
        switch ((&gDataModeScreen)->stateIndex - 1) {
        case 2: {
            DataModeState *state = (&gDataModeScreen);
            jpegBuffersRelease();
            xglCdWaitQueueDrain(3, 0, 0);
            gVsyncsPerFrame = 2;
            Game();
            gVsyncsPerFrame = 1;
            xglRenderLockClear();
            *(s32 *) ((u8 *) xglStudioGetActiveCamera() + 4) = 4;
            state->stateIndex = 2;
            dataModeRebuild();
            allocateBuffers();
            state->stateIndex = 2;
            state->frameCallback = memoryCodeEventScreenInit;
            helpLineSetText(gDataModeSheetName);
            helpLineUpdate();
            state->frameCallback();
            xglPadSetRepeat(0, 0xF00C, 0xA, 3);
            break;
        }
        case 0: {
            DataModeState *state = (&gDataModeScreen);
            clearSaveTables();
            *(s32 *) gGameLoopRuntimeStorage = 0;
            memset(gModelViewerSeenFlags, 0, 0x100);
            saveScreenRun(1);
            frameFlagByte = *(s8 *) ((u8 *) state + 0x41C);
            if (frameFlagByte == 1) {
                state->frameCallbackFlag = frameFlagByte;
            } else if (frameFlagByte >= 0) {
                s32 masterFlagValue = storyProgressOrClearGet();
                state->progressValue = masterFlagValue;
                state->stateIndex = 2;
                gGameLoopCallbacks[0] = dataModeDraw;
            } else {
                dataModeRebuild();
                xglPadSetRepeat(0, 0xF00C, 0xA, 3);
                stateRestore(placement);
                xglMcImageUnpack();
                state->swimsuitAllowed = dataModeSwimsuitAllowed();
                {
                    s32 masterFlagValue = storyProgressOrClearGet();
                    state->progressValue = masterFlagValue;
                    state->stateIndex = 2;
                    gGameLoopCallbacks[0] = dataModeDraw;
                }
            }
            break;
        }
        case 3: {
            void **callbackBlock = (void **) gRenderStateBlock;
            callbackBlock[17] = 0;
            narrEvPlayEpisode(0);
            callbackBlock[17] = (void *) dataModeDraw;
            dataModeRebuild();
            (&gDataModeScreen)->stateIndex = 2;
            xglPadSetRepeat(0, 0xF00C, 0xA, 3);
/*
 * Polls pad bits 0x40 and 0x10: each one starts the scene setup (dataModeRebuild, frame callback dataMenuInit)
 * and sets gSceneSetupDone, which is returned.
 */
            if (tuSceneSetupPoll() == 0) {
                xglSleep();
            }
            break;
        }
        case 4: {
            void **callbackBlock = (void **) gRenderStateBlock;
            callbackBlock[17] = 0;
            narrEvPlayEpisode(1);
            callbackBlock[17] = (void *) dataModeDraw;
            dataModeRebuild();
            (&gDataModeScreen)->stateIndex = 2;
            xglPadSetRepeat(0, 0xF00C, 0xA, 3);
            if (tuSceneSetupPoll() == 0) {
                xglSleep();
            }
            break;
        }
        case 5: {
            void **callbackBlock = (void **) gRenderStateBlock;
            callbackBlock[17] = 0;
            narrEvPlayEpisode(3);
            callbackBlock[17] = (void *) dataModeDraw;
            (&gDataModeScreen)->stateIndex = 2;
            xglPadSetRepeat(0, 0xF00C, 0xA, 3);
            if (tuSceneSetupPoll() == 0) {
                xglSleep();
            }
            break;
        }
        case 1:
        default:
            runFrameCallbackAndGetFlag();
            xglSleep();
            break;
        }
        frameFlag = (&gDataModeScreen)->frameCallbackFlag;
    } while (frameFlag == 0);
    return frameFlag;
}

void xglRenderClearFrame(void);
void initStateTable(void);
void dataMenuInit(void);
void dataModeKeyGuideSet(s32 sheetIndex);
void sineWavesReset(void);
void xcLoadTablesReset();
void poolInit();
void xglCdReadQueueClear();

/*
 * Rebuilds the Data mode state: pads, render, CD queue, state table, sine waves and the frame callback.
 */
void dataModeRebuild(void) {
    gVsyncsPerFrame = 1;
    xglPadInitial();
    menuPadReset();
    xglRenderClearFrame();
    gEnvFlags.color.red = 0;
    gEnvFlags.color.green = 0;
    gEnvFlags.color.blue = 0;
    gEnvFlags.color.alpha = 0;
    poolInit(0xF00000, 0x1100000);
    xglCdReadQueueClear();
    xcLoadTablesReset();
    tableSubmitRequest();
    (&gDataModeScreen)->sheetIndex = 0;
    (&gDataModeScreen)->groupOneKeyOneLookup = 0;
    xcBlockPointersReload();
    initStateTable();
    dataModeKeyGuideSet(0);
    helpLineReset();
    helpLineSetText(0);
    (&gDataModeScreen)->frameCallback = dataMenuInit;
    (&gDataModeScreen)->modelViewerHelpShown = 0;
    sineWavesReset();
    (&gDataModeScreen)->frameCallbackFlag = 0;
    gGameLoopCallbacks[0] = dataModeDraw;
}

void dataModeSaveAnswerClear(void);

/*
 * Entry setup of the Data mode: runs dataModeRebuild, then clears the per-frame flags of the state block.
 */
void dataModeEnter(void) {
    dataModeRebuild();
    (&gDataModeScreen)->eventScreenPhase = 0;
    (&gDataModeScreen)->stateIndex = 1;
    (&gDataModeScreen)->unk_3F0 = 0;
    (&gDataModeScreen)->unk_3EC = 0;
    (&gDataModeScreen)->unk_3F4 = 0;
    (&gDataModeScreen)->unk_3FC = 0;
    (&gDataModeScreen)->unk_3F8 = 0;
    (&gDataModeScreen)->unk_400 = 0;
    (&gDataModeScreen)->unk_3E4 = 0;
    (&gDataModeScreen)->unk_3E0 = 0;
    (&gDataModeScreen)->unk_3E8 = 0;
    (&gDataModeScreen)->unk_419[0] = 0;
    (&gDataModeScreen)->unk_419[1] = 0;
    (&gDataModeScreen)->swimsuitOn = 0;
    (&gDataModeScreen)->progressValue = 0;
    (&gDataModeScreen)->swimsuitShown = 1;
    dataModeSaveAnswerClear();
}

s32 menuPadUpdate();
s32 sineWavesAdvance();
void advanceCounter();

/*
 * Runs one frame: sine waves, the frame callback, counter and sheet update; returns the frame callback flag.
 */
s8 runFrameCallbackAndGetFlag(void)
{
  DataModeState *screenState = (&gDataModeScreen);
  s32 (*frameCallback)();

  sineWavesAdvance();
  menuPadUpdate();
  frameCallback = screenState->frameCallback;
  screenState->frameCallbackFlag = 0;
  frameCallback();
  advanceCounter();
  keyGuideUpdate();
  helpLineSetText(screenState->sheetIndex);
  helpLineUpdate();
  return screenState->frameCallbackFlag;
}

s32 xglFontSetDepthIndex();
s32 xglFontGetDepthIndex();

/*
 * Queues font state entry stateEntryId, then restores the font colour index and state mask that were active before.
 */
void xglFontRunWithSavedColor(s32 stateEntryId) {
    s32 previousStateMask;
    s32 previousColorIndex;

    previousColorIndex = xglFontGetDepthIndex();
    previousStateMask = xglFontGetStateMask();
    xglFontSetDepthIndex(0xFFFF01);
    keyGuideDrawAt(stateEntryId);
    fontQueueColorState(previousStateMask);
    xglFontSetDepthIndex(previousColorIndex);
}

s32 modelViewerStatusGet();
void blockFadeInDraw(void);
s32 helpLineGetOffset();
void xglFontFlush();
void dataModeTitleBoxDraw(void);

/*
 * Per-frame draw of the current Data mode screen: fade-in while no model is shown, the sheet at its latched position,
 * the frame callback of the screen, then the font flush.
 */
void dataModeDraw(void) {
    if (modelViewerStatusGet() == 0) {
        blockFadeInDraw();
    }
    xglFontRunWithSavedColor(398 - helpLineGetOffset());
    helpLineDrawRow(415);
    (&gDataModeScreen)->drawCallback();
    dataModeTitleBoxDraw();
    xglFontFlush();
}

void xcBlockFlagsRefresh(void);

/*
 * Leaves the Data mode: clears the pad repeat and the callback slot, resets the render colour and alpha.
 */
void dataModeLeave(void) {
    xglPadSetRepeat(0, 0xF00C, 5, 1);
    gGameLoopCallbacks[0] = 0;
    xcBlockFlagsRefresh();
    gEnvFlags.color.red = 0;
    gEnvFlags.color.green = 0;
    gEnvFlags.color.blue = 0;
    gEnvFlags.color.alpha = 0x80;
    xglRenderClearFrame();
}

void xglFontBindAtlas(void);
void xglFontQueueHighlightPanel(unsigned short left, unsigned short top, s32 a, s32 b);
void njStringReset(NjString *string);
void njStringDraw(NjString *string);

/*
 * Draws the title box of the Data mode screens with its text (groupOneKeyOneLookup).
 */
void dataModeTitleBoxDraw(void) {
    FontRect rect;
    u8 stringBuffer[0x100];
    s32 savedColorIndex;
    s32 savedStateMask;

    savedColorIndex = xglFontGetDepthIndex();
    savedStateMask = xglFontGetStateMask();
    fontQueueDepthTest(0);
    xglFontSetDepthIndex(0xFFFF01);
    rect.left = 0x6FF8;
    rect.top = 0x72A8;
    rect.right = 0x71A8;
    rect.bottom = 0x7438;
    fontQueueColorState(0x734B3E3E);
    xglFontDrawBoxBlend(&rect, 0x22, 0x73221E1D, 1);
    rect.left = 0x71F8;
    rect.right = 0x7E48;
    xglFontDrawDefault(&rect, 0);
    rect.left = 0x71B8;
    rect.top = 0x72D8;
    rect.right = 0x71E8;
    rect.bottom = 0x7438;
    xglFontBindAtlas();
    xglFontQueueHighlightPanel(rect.left, rect.top, 1, 0x5A);
    njStringReset((NjString *) stringBuffer);
    njStringSetPosition((NjString *) stringBuffer, 44.0f, 13.0f);
    njStringSetColor((NjString *) stringBuffer, 196, 196, 196);
    njStringSetZoom((NjString *) stringBuffer, 14, 14);
    njStringSetLineText((NjString *) stringBuffer,
                       (&gDataModeScreen)->groupOneKeyOneLookup);
    njStringSetFlags((NjString *) stringBuffer, 12);
    njStringDraw((NjString *) stringBuffer);
    fontQueueColorState(savedStateMask);
    xglFontSetDepthIndex(savedColorIndex);
}

extern s32 gXcShardBlock[];
s32 menuBgClearSections();
s32 menuBgLoadSections();
s32 menuPulseCounterSet();
s32 shardFieldInit();

/* Reloads the XC block: clears the block status bits, clears and reloads the payload sections,
 * reinitialises the shard field of gXcShardBlock and clears its word at byte offset 0x340. */
void xcBlockPointersReload(void) {
    menuPulseCounterSet(0);
    menuBgClearSections();
    menuBgLoadSections();
    shardFieldInit(gXcShardBlock);
    gXcShardBlock[0x340 / 4] = 0;
}

s32 menuPulseAdvance();

/*
 * Advances the block status and the fade-in frame counter of the Data mode state.
 */
void advanceCounter(void)
{
  DataModeState *screenState;
  s32 nextFadeInFrame;

  menuPulseAdvance();
  screenState = (&gDataModeScreen);
  nextFadeInFrame = screenState->fadeInFrame + 1;
  screenState->fadeInFrame = nextFadeInFrame;
}

s32 shardFieldUpdate();

/*
 * Fade-in overlay of the Data mode background: alpha scales with fadeInFrame until the 16-frame fade is done.
 */
void blockFadeInDraw(void)
{
  s32 alphaScale;
  u8 fade;
  xglFontSetDepthIndex(0x64);
  alphaScale = 0x80;
  if ((&gDataModeScreen)->fadeInFrame < 0x10)
  {
    fade = (&gDataModeScreen)->fadeInFrame;
    alphaScale = (fade * 8) & 0xFF;
  }
  xglFontSetAlphaScale(alphaScale);
  shardFieldUpdate(gXcShardBlock);
  xglFontSetAlphaScale(0x80);
  xglFontSetDepthIndex(0xFFFF01);
}

s32 shardFieldRelease(s32 *);

/* Resets the XC block flags of gXcShardBlock. */
void xcBlockFlagsRefresh(void) {
    shardFieldRelease(gXcShardBlock);
}

s32 stateSlotKeyLookup();

/* Initialises the Data mode state: the init values and the slot keys 1-26 read from the state key table. */
void initStateTable(void) {
    s32 keyGuideText0;
    s32 keyGuideText1;
    s32 keyGuideText2;
    s32 keyGuideText3;
    s32 keyGuideText5;
    s32 keyGuideText6;
    s32 keyGuideText8;
    s32 keyGuideText9;
    s32 keyGuideText10;
    s32 keyGuideText12;

    keyGuideReset();
    (&gDataModeScreen)->keyGuideMask0 = 0x10;
    keyGuideText0 = stateSlotKeyLookup(3);
    (&gDataModeScreen)->keyGuideText0 = keyGuideText0;
    (&gDataModeScreen)->keyGuideMask1 = 0x40;
    keyGuideText1 = stateSlotKeyLookup(2);
    (&gDataModeScreen)->keyGuideText1 = keyGuideText1;
    (&gDataModeScreen)->keyGuideMask2 = 0x20;
    keyGuideText2 = stateSlotKeyLookup(1);
    (&gDataModeScreen)->keyGuideMask3 = 8;
    (&gDataModeScreen)->keyGuideText2 = keyGuideText2;
    keyGuideText3 = stateSlotKeyLookup(4);
    (&gDataModeScreen)->keyGuideMask4 = 4;
    (&gDataModeScreen)->keyGuideMask5 = 0x80;
    (&gDataModeScreen)->keyGuideText3 = keyGuideText3;
    (&gDataModeScreen)->keyGuideText4 = 0;
    keyGuideText5 = stateSlotKeyLookup(0xB);
    (&gDataModeScreen)->keyGuideMask6 = 8;
    (&gDataModeScreen)->keyGuideText5 = keyGuideText5;
    keyGuideText6 = stateSlotKeyLookup(0xD);
    (&gDataModeScreen)->keyGuideMask7 = 4;
    (&gDataModeScreen)->keyGuideMask8 = 0x80;
    (&gDataModeScreen)->keyGuideText6 = keyGuideText6;
    (&gDataModeScreen)->keyGuideText7 = 0;
    keyGuideText8 = stateSlotKeyLookup(0xE);
    (&gDataModeScreen)->keyGuideMask9 = 0x80;
    (&gDataModeScreen)->keyGuideText8 = keyGuideText8;
    keyGuideText9 = stateSlotKeyLookup(0xF);
    (&gDataModeScreen)->keyGuideMask10 = 8;
    (&gDataModeScreen)->keyGuideText9 = keyGuideText9;
    keyGuideText10 = stateSlotKeyLookup(0x10);
    (&gDataModeScreen)->keyGuideMask12 = 8;
    (&gDataModeScreen)->keyGuideMask11 = 4;
    (&gDataModeScreen)->keyGuideText10 = keyGuideText10;
    (&gDataModeScreen)->keyGuideText11 = 0;
    keyGuideText12 = stateSlotKeyLookup(0x1A);
    (&gDataModeScreen)->keyGuideMask13 = 4;
    (&gDataModeScreen)->keyGuideText12 = keyGuideText12;
    (&gDataModeScreen)->keyGuideText13 = 0;
}

void keyGuideClearEntries(void);

/*
 * Sets up the lookup pairs of sheet index: each case passes its (button mask, text) pairs of the key guide to
 * keyGuideAddEntry and then calls keyGuideCommit. kept: each case is a fixed call sequence (order is emitted).
 */
void dataModeKeyGuideSet(s32 sheetIndex) {
    switch (sheetIndex) {
    case 0:
        keyGuideClearEntries();
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask1,
                      (&gDataModeScreen)->keyGuideText1);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask2,
                      (&gDataModeScreen)->keyGuideText2);
        keyGuideCommit();
        return;
    case 1:
        keyGuideClearEntries();
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask0,
                      (&gDataModeScreen)->keyGuideText0);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask1,
                      (&gDataModeScreen)->keyGuideText1);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask2,
                      (&gDataModeScreen)->keyGuideText2);
        keyGuideCommit();
        return;
    case 2:
        keyGuideClearEntries();
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask0,
                      (&gDataModeScreen)->keyGuideText0);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask1,
                      (&gDataModeScreen)->keyGuideText1);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask2,
                      (&gDataModeScreen)->keyGuideText2);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask3,
                      (&gDataModeScreen)->keyGuideText3);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask4,
                      (&gDataModeScreen)->keyGuideText4);
        keyGuideCommit();
        return;
    case 3:
        keyGuideClearEntries();
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask0,
                      (&gDataModeScreen)->keyGuideText0);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask1,
                      (&gDataModeScreen)->keyGuideText1);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask2,
                      (&gDataModeScreen)->keyGuideText2);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask10,
                      (&gDataModeScreen)->keyGuideText10);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask11,
                      (&gDataModeScreen)->keyGuideText11);
        keyGuideCommit();
        return;
    case 4:
        keyGuideClearEntries();
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask0,
                      (&gDataModeScreen)->keyGuideText0);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask1,
                      (&gDataModeScreen)->keyGuideText1);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask2,
                      (&gDataModeScreen)->keyGuideText2);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask8,
                      (&gDataModeScreen)->keyGuideText8);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask10,
                      (&gDataModeScreen)->keyGuideText10);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask11,
                      (&gDataModeScreen)->keyGuideText11);
        keyGuideCommit();
        return;
    case 5:
        keyGuideClearEntries();
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask0,
                      (&gDataModeScreen)->keyGuideText0);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask1,
                      (&gDataModeScreen)->keyGuideText1);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask2,
                      (&gDataModeScreen)->keyGuideText2);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask9,
                      (&gDataModeScreen)->keyGuideText9);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask10,
                      (&gDataModeScreen)->keyGuideText10);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask11,
                      (&gDataModeScreen)->keyGuideText11);
        keyGuideCommit();
        return;
    case 6:
        keyGuideClearEntries();
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask1,
                      (&gDataModeScreen)->keyGuideText1);
        keyGuideCommit();
        return;
    case 7:
        keyGuideClearEntries();
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask0,
                      (&gDataModeScreen)->keyGuideText0);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask1,
                      (&gDataModeScreen)->keyGuideText1);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask2,
                      (&gDataModeScreen)->keyGuideText2);
        keyGuideCommit();
        return;
    case 8:
        keyGuideClearEntries();
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask0,
                      (&gDataModeScreen)->keyGuideText0);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask1,
                      (&gDataModeScreen)->keyGuideText1);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask2,
                      (&gDataModeScreen)->keyGuideText2);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask12,
                      (&gDataModeScreen)->keyGuideText12);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask13,
                      (&gDataModeScreen)->keyGuideText13);
        keyGuideCommit();
        return;
    case 9:
        keyGuideClearEntries();
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask0,
                      (&gDataModeScreen)->keyGuideText0);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask1,
                      (&gDataModeScreen)->keyGuideText1);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask5,
                      (&gDataModeScreen)->keyGuideText5);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask6,
                      (&gDataModeScreen)->keyGuideText6);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask7,
                      (&gDataModeScreen)->keyGuideText7);
        keyGuideCommit();
        return;
    case 10:
        keyGuideClearEntries();
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask0,
                      (&gDataModeScreen)->keyGuideText0);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask1,
                      (&gDataModeScreen)->keyGuideText1);
        keyGuideAddEntry((&gDataModeScreen)->keyGuideMask2,
                      (&gDataModeScreen)->keyGuideText2);
        keyGuideCommit();
    default:
        break;
    }
}

s32 stateSlotKeyLookup(s32 slotKey);

typedef struct DataMenuBlockView {
    u8 unk_00[0x6E0];
    s32 maxWidth; /* 0x6E0 */
    s32 litMask;  /* 0x6E4 */
    s32 unk_6E8;
} DataMenuBlockView;

unsigned char gDataMenuBlock[1072];

#define DATA_MENU_VIEW ((DataMenuBlockView *) ((u8 *)&gDataMenuBlock))

extern s32 gDataModeLayoutTable[];
void listCursorClear();
void listCursorSetWrapMode();
void listCursorSetItemCount();
void listCursorSet();
void listCursorSetButtonPair();
void noticeBoxInit();
void noticeBoxSetTitle();
void njStringSetTint();
s32 njStringLayoutAll();
void dataMenuFramesDraw(void);
void dataMenuTick(void);
s32 groupKeyLookup();

/*
 * Builds the Data menu (four rows) in the Memory Code event block: their strings, positions and lit flags, then resets the
 * counters and installs the model list callbacks.
 */
void dataMenuInit(void) {
    u8 *dataMenuBlockBase;
    u8 *groupCounter;
    s32 groupIndex;
    NjString *groupString;
    u8 *groupStrings;
    f32 posX;
    f32 posY;
    s32 groupSecondWord;

    dataMenuBlockBase = gDataMenuBlock;
    groupIndex = 0;
    groupStrings = (u8 *) (dataMenuBlockBase + 0x30);
    *(s32 *) (dataMenuBlockBase + 0x6E4) = 0;
    *(s32 *) (dataMenuBlockBase + 0x6E8) = 0;
    *(s32 *) (dataMenuBlockBase + 0x6E0) = 0;
    do {
        groupString = (NjString *) (groupStrings + groupIndex * 0x100);
        njStringReset(groupString);
        njStringSetFlags(groupString, 12);
        njStringSetZoom(groupString, 15, 15);
        posX = (f32) (gDataModeLayoutTable[0] + 0x1C);
        posY = (f32) (gDataModeLayoutTable[1] + groupIndex * 0x19 + 1);
        njStringSetPosition(groupString, posX, posY);
        njStringSetLineText(groupString, groupKeyLookup(groupIndex, 1));
        groupSecondWord = groupKeySecondWordGet(groupIndex);
        if ((&gDataModeScreen)->progressValue >= groupSecondWord) {
            njStringSetTint(groupString, (u64) 0x80626262);
            DATA_MENU_VIEW->litMask = DATA_MENU_VIEW->litMask | (1 << groupIndex);
        } else {
            njStringSetTint(groupString, (u64) 0x80323232);
        }
        if (DATA_MENU_VIEW->maxWidth < njStringLayoutAll(groupString)) {
            DATA_MENU_VIEW->maxWidth = njStringLayoutAll(groupString);
        }
        groupIndex++;
    } while (groupIndex < 4);
    listCursorClear(gDataMenuBlock);
    listCursorSetWrapMode(gDataMenuBlock, 2);
    groupCounter = gDataMenuBlock + 0x430;
    listCursorSetItemCount(gDataMenuBlock, 4);
    listCursorSet(gDataMenuBlock, 0, (s8) (&gDataModeScreen)->unk_419[0], 4);
    listCursorSetButtonPair(gDataMenuBlock, 0);
    (&gDataModeScreen)->drawCallback = dataMenuFramesDraw;
    (&gDataModeScreen)->frameCallback = dataMenuTick;
    (&gDataModeScreen)->groupOneKeyOneLookup = stateSlotKeyLookup(0);
    noticeBoxInit(groupCounter);
    noticeBoxSetTitle(gDataMenuBlock + 0x430, stateSlotKeyLookup(6));
    dataModeKeyGuideSet(0);
}

#define FRAME_DRAW ((FrameDrawBlock *) gDataMenuBlock)

typedef struct FrameDrawBlock {
    u8 unk_000[0x30];
    DataModeStringSlot slots[4];
    u8 levelPanel[0x2B0];
    u16 frameWidth; /* 0x6E0 */
    u8 unk_6E2[2];
    s32 enabledMask; /* 0x6E4 */
    s32 frameFlag;   /* 0x6E8 */
} FrameDrawBlock;

unsigned char gDataModeNoticeBox[704];
s32 listCursorGetRow();
void listCursorUpdate();
s32 menuPadPressedTest();
void noticeBoxLayout();
void memoryCodeChapterListInit(void);
void modelListMenuInit(void);

/* Returns the Data mode state block gDataModeScreen. */
static inline DataModeState *dataModeStateGet(void) {
    return &gDataModeScreen;
}

/*
 * Per-frame tick of the Data menu: draws the rows, starts the chosen entry (Memory Code, model viewer or an episode) and
 * sets the next frame callback. kept: dataMenuTick is the frame callback of dataMenuInit.
 */
void dataMenuTick(void) {
    s32 groupIndex;
    s32 activeGroup;
    s32 selectedKey;
    DataModeState *state;
    s32 activeSheet;
    s32 lastGroup;
    void (*callback)(void);

    selectedKey = 0;
    if (FRAME_DRAW->frameFlag == 0) {
        listCursorUpdate(FRAME_DRAW);
    }
    activeGroup = listCursorGetRow(FRAME_DRAW);
    for (groupIndex = 0; groupIndex < 4; groupIndex++) {
        if (dataModeStateGet()->progressValue >= groupKeySecondWordGet(groupIndex)) {
            if (groupIndex == activeGroup) {
                njStringSetTint(&FRAME_DRAW->slots[activeGroup],
                              (unsigned long long) 0x80767B5D);
            } else {
                njStringSetTint(&FRAME_DRAW->slots[groupIndex],
                              (unsigned long long) 0x80626262);
            }
        } else {
            njStringSetTint(&FRAME_DRAW->slots[groupIndex], (unsigned long long) 0x80323232);
        }
    }
    activeSheet = groupKeyLookup(activeGroup, 2);
    dataModeStateGet()->sheetIndex = activeSheet;
    if (menuPadPressedTest(0x20) != 0) {
        seVoiceStartDefault(2);
        if (FRAME_DRAW->frameFlag != 0) {
            FRAME_DRAW->frameFlag = 0;
        } else {
            switch (listCursorGetRow(FRAME_DRAW)) {
            case 0:
                if ((FRAME_DRAW->enabledMask & 0x1) != 0) {
                    poolInit(0xF00000, 0x1100000);
                    xglCdReadQueueClear();
                    xcLoadTablesReset();
                    allocateBuffers();
                    dataModeStateGet()->unk_3E0 = 0;
                    dataModeStateGet()->unk_3E8 = 0;
                    dataModeStateGet()->frameCallback = memoryCodeChapterListInit;
                    callback = memoryCodeChapterListInit;
                    callback();
                } else {
                    FRAME_DRAW->frameFlag = 1;
                }
                selectedKey = groupKeyLookup(0, 3);
                break;
            case 1:
                if ((FRAME_DRAW->enabledMask & 0x2) != 0) {
                    poolInit(0xE00000, 0x1200000);
                    xglCdReadQueueClear();
                    xcLoadTablesReset();
                    dataModeStateGet()->frameCallback = modelListMenuInit;
                    callback = modelListMenuInit;
                    callback();
                } else {
                    FRAME_DRAW->frameFlag = 1;
                }
                selectedKey = groupKeyLookup(1, 3);
                break;
            case 2:
                if ((FRAME_DRAW->enabledMask & 0x4) != 0) {
                    poolInit(0xE00000, 0x1200000);
                    xglCdReadQueueClear();
                    xcLoadTablesReset();
                    *(s32 *) gGameLoopCallbacks = 0;
                    dataModeStateGet()->stateIndex = 4;
                } else {
                    FRAME_DRAW->frameFlag = 1;
                }
                selectedKey = groupKeyLookup(2, 3);
                break;
            case 3:
                if ((FRAME_DRAW->enabledMask & 0x8) != 0) {
                    poolInit(0xE00000, 0x1200000);
                    xglCdReadQueueClear();
                    xcLoadTablesReset();
                    *(s32 *) gGameLoopCallbacks = 0;
                    dataModeStateGet()->stateIndex = 5;
                } else {
                    FRAME_DRAW->frameFlag = 1;
                }
                selectedKey = groupKeyLookup(3, 3);
                break;
            case 4:
                if ((FRAME_DRAW->enabledMask & 0x10) != 0) {
                    poolInit(0xE00000, 0x1200000);
                    xglCdReadQueueClear();
                    xcLoadTablesReset();
                    *(s32 *) gGameLoopCallbacks = 0;
                    dataModeStateGet()->stateIndex = 6;
                } else {
                    FRAME_DRAW->frameFlag = 1;
                }
                selectedKey = groupKeyLookup(4, 3);
                break;
            }
        }
        noticeBoxLayout(gDataModeNoticeBox, selectedKey);
    }
    state = dataModeStateGet();
    state->frameCallbackFlag = 0;
    if (menuPadPressedTest(0x40) != 0) {
        seVoiceStartDefault(8);
        if (FRAME_DRAW->frameFlag != 0) {
            FRAME_DRAW->frameFlag = 0;
        } else {
            state->frameCallbackFlag = 1;
        }
    }
    lastGroup = listCursorGetRow(FRAME_DRAW);
    dataModeStateGet()->unk_419[0] = lastGroup;
}

s32 noticeBoxDraw();

/*
 * Draws the four Data menu frames; the active group gets a level bar from
 * menuPulseFastGet, and the level panel is drawn when the frame flag is set.
 */
void dataMenuFramesDraw(void) {
    FontRect rect;
    s32 savedColorIndex;
    s32 savedStateMask;
    s32 groupIndex;
    s32 frameLevel;
    s32 rowTop;

    savedColorIndex = xglFontGetDepthIndex();
    savedStateMask = xglFontGetStateMask();
    xglFontSetDepthIndex(0xFFFF01);
    xglFontBindAtlas();
    for (groupIndex = 0; groupIndex < 4; groupIndex++) {
        rect.left = (((u16) gDataModeLayoutTable[0] + 0x6FF) << 4) + 8;
        rowTop = ((u16) gDataModeLayoutTable[1] + groupIndex * 25) << 4;
        rect.right = rect.left + ((FRAME_DRAW->frameWidth + 0x32) << 4);
        rect.top = rowTop + 0x71F8;
        rect.bottom = rowTop + 0x7388;
        if (listCursorGetRow(FRAME_DRAW) == groupIndex) {
            frameLevel = (0x7F - (menuPulseFastGet() >> 1)) & 0xff;
            rectDrawLevelFrame(&rect, frameLevel, 0);
        } else {
            rectDrawLevelFrame(&rect, 0, 0);
        }
        njStringDraw(&FRAME_DRAW->slots[groupIndex]);
    }
    if (FRAME_DRAW->frameFlag != 0) {
        noticeBoxDraw(FRAME_DRAW->levelPanel);
    }
    fontQueueColorState(savedStateMask);
    xglFontSetDepthIndex(savedColorIndex);
}

unsigned char gModelListMenuState[48];
void modelListMenuTick(void);
void modelListMenuFramesDraw(void);
void modelViewerEnter();
s32 modelViewerTextGet();

#define MODEL_LIST_MENU ((ModelListMenuBlock *) gModelListMenuState)

typedef struct ModelListMenuBlock {
    u8 unk_00[0x30];
    DataModeStringSlot slots[3];
    s32 peakWidth; /* 0x330 */
    s32 unk_334;
} ModelListMenuBlock;

/*
 * Sets up the three rows of the model list menu (strings, colour, position, counter), tracks the
 * peak width and installs the next callbacks.
 */
void modelListMenuInit(void) {
    DataModeState *state;
    s32 slotIndex;
    s32 slotPeakWidth;

    state = (&gDataModeScreen);
    modelViewerEnter(state->progressValue);
    MODEL_LIST_MENU->peakWidth = 0;
    for (slotIndex = 0; slotIndex < 3; slotIndex++) {
        njStringReset(&MODEL_LIST_MENU->slots[slotIndex]);
        njStringSetFlags(&MODEL_LIST_MENU->slots[slotIndex], 12);
        njStringSetZoom(&MODEL_LIST_MENU->slots[slotIndex], 15, 15);
        njStringSetTint(&MODEL_LIST_MENU->slots[slotIndex], (unsigned long long) 0x80626262);
        njStringSetPosition(&MODEL_LIST_MENU->slots[slotIndex], (float) (gDataModeLayoutTable[0] + 28),
                            (float) (gDataModeLayoutTable[1] + slotIndex * 25 + 1));
        njStringSetLineText(&MODEL_LIST_MENU->slots[slotIndex],
                                          modelViewerTextGet(slotIndex + 3));
        slotPeakWidth = njStringLayoutAll(&MODEL_LIST_MENU->slots[slotIndex]);
        if (MODEL_LIST_MENU->peakWidth < slotPeakWidth) {
            MODEL_LIST_MENU->peakWidth =
                njStringLayoutAll(&MODEL_LIST_MENU->slots[slotIndex]);
        }
    }
    listCursorClear(gModelListMenuState);
    listCursorSetWrapMode(gModelListMenuState, 2);
    listCursorSetItemCount(gModelListMenuState, 3);
    listCursorSet(gModelListMenuState, 0, (s8) (&gDataModeScreen)->unk_419[1], 3);
    listCursorSetButtonPair(gModelListMenuState, 0);
    (&gDataModeScreen)->groupOneKeyOneLookup = groupKeyLookup(1, 1);
    MODEL_LIST_MENU->unk_334 = 0;
    (&gDataModeScreen)->drawCallback = modelListMenuFramesDraw;
    (&gDataModeScreen)->frameCallback = modelListMenuTick;
    dataModeKeyGuideSet(7);
}

s32 modelViewerListCountGet();
void modelViewerShutdown();
void modelListInit(void);

/*
 * Per-frame tick of the model list menu: paints the three rows (idle, lit, active) and moves on to
 * modelListInit or back to dataMenuInit when the pad bits 0x20, 0x40 or 0x10 are set.
 */
void modelListMenuTick(void) {
    u8 *blockBase;
    u8 *idleSlot;
    u8 *litSlot;
    u8 *activeSlot;
    s32 groupIndex;
    s32 (*nextCallback)();

    blockBase = (u8 *) gModelListMenuState;
    idleSlot = blockBase + 0x30;
    listCursorUpdate(blockBase);
    litSlot = idleSlot;
    activeSlot = idleSlot;
    groupIndex = 0;
    do {
        if (modelViewerListCountGet(groupIndex) != 0) {
            if (groupIndex == listCursorGetRow(gModelListMenuState)) {
                njStringSetTint(activeSlot, (unsigned long long) 0x80767B5D);
            } else {
                njStringSetTint(litSlot, (unsigned long long) 0x80626262);
            }
        } else {
            njStringSetTint(idleSlot, (unsigned long long) 0x80323232);
        }
        groupIndex++;
        idleSlot += 0x100;
        litSlot += 0x100;
        activeSlot += 0x100;
    } while (groupIndex < 3);
    (&gDataModeScreen)->sheetIndex = 0;
    (&gDataModeScreen)->unk_419[1] = listCursorGetRow(gModelListMenuState);
    if (menuPadPressedTest(0x20) != 0) {
        if (modelViewerListCountGet(listCursorGetRow(gModelListMenuState)) != 0) {
            seVoiceStartDefault(2);
            MODEL_LIST_MENU->unk_334 = 1;
            (&gDataModeScreen)->frameCallback = modelListInit;
            nextCallback = modelListInit;
            nextCallback();
        } else {
            seVoiceStartDefault(3);
        }
    }
    if (menuPadPressedTest(0x40) != 0) {
        modelViewerShutdown();
        seVoiceStartDefault(8);
        (&gDataModeScreen)->frameCallback = dataMenuInit;
        nextCallback = dataMenuInit;
        nextCallback();
    }
    if (menuPadPressedTest(0x10) != 0) {
        modelViewerShutdown();
        seVoiceStartDefault(8);
        (&gDataModeScreen)->frameCallback = dataMenuInit;
        nextCallback = dataMenuInit;
        nextCallback();
    }
}

unsigned char gModelListMenuFrameStrings[832];

/*
 * Draws the three frames of the model list menu at the gDataModeLayoutTable positions; the active group gets a
 * level bar from menuPulseFastGet.
 */
void modelListMenuFramesDraw(void) {
    FontRect frameRect;
    s32 groupIndex;
    s32 rowOffset;
    unsigned char *slotString;
    unsigned short *positionTable;

    positionTable = (unsigned short *) gDataModeLayoutTable;
    slotString = gModelListMenuFrameStrings;
    rowOffset = 0;
    for (groupIndex = 0; groupIndex < 3; groupIndex++) {
        s32 frameLeft;
        s32 frameTop;

        frameLeft = positionTable[0] << 4;
        frameTop = (positionTable[2] + rowOffset) << 4;
        frameRect.left = frameLeft + 28664;
        frameRect.top = frameTop + 29176;
        frameRect.right = frameLeft + 32072;
        frameRect.bottom = frameTop + 29576;
        if (listCursorGetRow(gModelListMenuState) == groupIndex) {
            rectDrawLevelFrame(&frameRect, (127 - ((unsigned int) menuPulseFastGet() >> 1)) & 0xff, 0);
        } else {
            rectDrawLevelFrame(&frameRect, 0, 0);
        }
        njStringDraw(slotString);
        slotString += 256;
        rowOffset += 25;
    }
}

void modelViewerScreenDrawTick(void);
void modelListTick(void);
void modelViewerPlanesSetup(void);
void modelViewerCursorReset(void);

typedef struct ModelListMenuResetView {
    u8 unk_000[0x334];
    s32 pendingReset;
} ModelListMenuResetView;

void modelViewerListSet(s32 value);

/*
 * Model list step after the menu choice: clears the pending reset, sets the group-one key lookup and
 * switches the frame callback to modelListTick.
 */
void modelListInit(void) {
    s32 lastGroup;
    s32 groupOneKey;

    modelViewerPlanesSetup();
    lastGroup = listCursorGetRow(gModelListMenuState);
    modelViewerListSet(lastGroup);
    if (((ModelListMenuResetView *) gModelListMenuState)->pendingReset != 0) {
        modelViewerCursorReset();
    }
    ((ModelListMenuResetView *) gModelListMenuState)->pendingReset = 0;
    lastGroup = listCursorGetRow(gModelListMenuState);
    groupOneKey = modelViewerTextGet(lastGroup + 3);
    (&gDataModeScreen)->groupOneKeyOneLookup = groupOneKey;
    (&gDataModeScreen)->drawCallback = modelViewerScreenDrawTick;
    (&gDataModeScreen)->frameCallback = (s32 (*)()) modelListTick;
    listCursorSetButtonPair(gModelListMenuState, 2);
    dataModeKeyGuideSet(8);
}

void modelViewerListRefresh(void);
void modelViewerScreenInit(void);

/*
 * Model list tick: the pad bits 0x20, 0x40 and 0x10 pick the next frame
 * callback (modelViewerScreenInit, modelListMenuInit or dataMenuInit).
 */
void modelListTick(void) {
    s32 (*nextCallback)();

    listCursorUpdate(gModelListMenuState);
    modelViewerListSet(listCursorGetRow(gModelListMenuState));
    modelViewerListRefresh();
    (&gDataModeScreen)->groupOneKeyOneLookup =
        modelViewerTextGet(listCursorGetRow(gModelListMenuState) + 3);
    (&gDataModeScreen)->sheetIndex = 0;
    (&gDataModeScreen)->unk_419[1] = listCursorGetRow(gModelListMenuState);
    if (menuPadPressedTest(32) != 0) {
        s32 (*modelViewerOpenCallback)();

        seVoiceStartDefault(2);
        modelViewerOpenCallback = (s32 (*)()) modelViewerScreenInit;
        (&gDataModeScreen)->frameCallback = modelViewerOpenCallback;
        modelViewerOpenCallback();
    }
    if (menuPadPressedTest(64) != 0) {
        seVoiceStartDefault(8);
        modelViewerShutdown();
        nextCallback = (s32 (*)()) modelListMenuInit;
        (&gDataModeScreen)->frameCallback = nextCallback;
        nextCallback();
    }
    if (menuPadPressedTest(16) != 0) {
        seVoiceStartDefault(8);
        modelViewerShutdown();
        nextCallback = dataMenuInit;
        (&gDataModeScreen)->frameCallback = nextCallback;
        nextCallback();
    }
}

s32 modelViewerDraw();

/* Per-frame tick of the model viewer state after the model list: draws the viewer. */
void modelViewerScreenDrawTick(void) {
    modelViewerDraw();
}

void modelViewerScreenUpdate(void);
void modelViewerScreenUpdateTick(void);
s32 modelViewerShowInit();
s32 modelViewerTitlesFlagSet();

/* Initialises the model viewer state: stores the group-one key, installs modelViewerScreenUpdateTick and modelViewerScreenUpdate,
 * then sets up sheet 9. */
void modelViewerScreenInit(void) {
    s32 groupOneKeyOneLookup;

    modelViewerShowInit();
    groupOneKeyOneLookup = groupKeyLookup(1, 1);
    (&gDataModeScreen)->groupOneKeyOneLookup = groupOneKeyOneLookup;
    (&gDataModeScreen)->drawCallback = modelViewerScreenUpdateTick;
    (&gDataModeScreen)->frameCallback = modelViewerScreenUpdate;
    (&gDataModeScreen)->modelViewerHelpShown = 0;
    modelViewerTitlesFlagSet(0);
    dataModeKeyGuideSet(9);
}

void modelViewerActorRelease(void);
void modelViewerRefresh(void);

/*
 * Model viewer update: pad bits 0x40 and 0x10 switch to modelListInit or dataMenuInit, bit 0x80 toggles
 * modelViewerHelpShown; then the state is refreshed.
 */
void modelViewerScreenUpdate(void) {
    (&gDataModeScreen)->sheetIndex = 0;
    if (menuPadPressedTest(64) != 0) {
        seVoiceStartDefault(8);
        modelViewerActorRelease();
        (&gDataModeScreen)->frameCallback = (s32 (*)()) modelListInit;
        (&gDataModeScreen)->frameCallback();
        return;
    }
    if (menuPadPressedTest(16) != 0) {
        seVoiceStartDefault(8);
        modelViewerActorRelease();
        modelViewerShutdown();
        (&gDataModeScreen)->frameCallback = (s32 (*)()) dataMenuInit;
        (&gDataModeScreen)->frameCallback();
        return;
    }
    if (menuPadPressedTest(128) != 0) {
        if ((&gDataModeScreen)->modelViewerHelpShown != 0) {
            seVoiceStartDefault(5);
            (&gDataModeScreen)->modelViewerHelpShown = 0;
        } else {
            seVoiceStartDefault(4);
            (&gDataModeScreen)->modelViewerHelpShown = 1;
        }
    }
    modelViewerRefresh();
    modelViewerTitlesFlagSet((&gDataModeScreen)->modelViewerHelpShown);
}

s32 modelViewerUpdate();

/* Per-frame tick of the model viewer: runs modelViewerUpdate. */
void modelViewerScreenUpdateTick(void) {
    modelViewerUpdate();
}

s32 poolBlockAlloc();

/* Allocates the JPEG source (0x9800 bytes) and destination (0x25000 bytes) pool blocks into the Data mode state. */
void allocateBuffers(void) {
    s32 jpegSource;
    s32 jpegDestination;

    jpegSource = poolBlockAlloc(0x9800);
    (&gDataModeScreen)->jpegSource = jpegSource;
    jpegDestination = poolBlockAlloc(0x25000);
    (&gDataModeScreen)->jpegDestination = jpegDestination;
}

s32 poolBlockFree(void *payload);

/*
 * Clears the JPEG source and destination buffers and frees the destination (and then the source) if set.
 */
s32 jpegBuffersRelease(void) {
    DataModeState *screenState = (&gDataModeScreen);
    s32 freeStatus;
    s32 jpegDestinationPtr;
    s32 clearedDestination;

    memset(screenState->jpegSource, 0, 0x9800);
    clearedDestination = memset(screenState->jpegDestination, 0, 0x25000);
    jpegDestinationPtr = screenState->jpegDestination;
    freeStatus = clearedDestination;
    if (jpegDestinationPtr != 0) {
        poolBlockFree(jpegDestinationPtr);
        freeStatus = screenState->jpegDestination;
        if (freeStatus != 0) {
            return poolBlockFree(screenState->jpegSource);
        }
    }
    return freeStatus;
}

s32 groupKeyLookup(s32 groupId, s32 key);

typedef struct ChapterListBlockView {
    u8 unk_0000[0x80];
    DataModeStringSlot slots[0x1F];
    u8 unk_1F80[0x74];
    s8 frameCount;  /* 0x1FF4 */
    s8 activeFrame; /* 0x1FF5 */
} ChapterListBlockView;

void memoryCodeChapterListFramesDraw(void);
void memoryCodeChapterListTick(void);
s32 groupPairKeyValueGet(s32 groupId, s32 pairMember);

/*
 * Builds the chapter list of the Memory Code (ten rows) in the Memory Code event block: strings for the rows whose aux word passes the state
 * counter, the widest row in 0x1D80 and the counter setup for the next frame callback memoryCodeChapterListTick.
 */
void memoryCodeChapterListInit(void) {
    DataModeState *screenState;
    ChapterListBlockView *block;
    ChapterListBlockView *peakBlock;
    ChapterListBlockView *counterBlock;
    u8 *slotString;
    u8 *firstSlotString;
    s32 groupIndex;
    s32 rowTop;
    s32 stringPeak;

    block = (ChapterListBlockView *) gMemoryCodeEventBlockSet;
    screenState = (&gDataModeScreen);
    ((MemoryCodeEventBlock *) block)->peakRowWidth = 0;
    block->frameCount = 0;
    firstSlotString = (u8 *) block + 0x80;
    rowTop = 0;
    slotString = firstSlotString;
    for (groupIndex = 0; groupIndex < 10; groupIndex++) {
        if (screenState->progressValue >= groupPairKeyAuxWordGet(groupIndex)) {
            peakBlock = (ChapterListBlockView *) (firstSlotString - 0x80);
            njStringReset(slotString);
            njStringSetFlags(slotString, 12);
            njStringSetZoom(slotString, 15, 15);
            njStringSetTint(slotString, (unsigned long long) 0x80626262);
            njStringSetPosition(slotString, (float) (gDataModeLayoutTable[0] + 28), (float) (gDataModeLayoutTable[1] + rowTop + 1));
            njStringSetLineText(slotString, groupPairKeyValueGet(groupIndex, 0));
            stringPeak = njStringLayoutAll(slotString);
            if (((MemoryCodeEventBlock *) peakBlock)->peakRowWidth < stringPeak) {
                ((MemoryCodeEventBlock *) peakBlock)->peakRowWidth = njStringLayoutAll(slotString);
            }
            peakBlock->frameCount++;
        }
        rowTop += 25;
        slotString += 0x100;
    }
    counterBlock = (ChapterListBlockView *) gMemoryCodeEventBlockSet;
    peakBlock = (ChapterListBlockView *) (&gDataModeScreen);
    listCursorClear(counterBlock);
    listCursorSetWrapMode(counterBlock, 2);
    listCursorSetItemCount(counterBlock, counterBlock->frameCount);
    listCursorSet(counterBlock, 0, ((DataModeState *) peakBlock)->unk_3E0, counterBlock->frameCount);
    listCursorSetButtonPair(counterBlock, 0);
    ((DataModeState *) peakBlock)->groupOneKeyOneLookup = groupKeyLookup(0, 1);
    ((DataModeState *) peakBlock)->drawCallback = memoryCodeChapterListFramesDraw;
    ((DataModeState *) peakBlock)->frameCallback = memoryCodeChapterListTick;
    ((MemoryCodeEventBlock *) counterBlock)->previousReady = 0;
    counterBlock->activeFrame = 0;
    dataModeKeyGuideSet(1);
}

s32 listCursorGetWindowStart();

/*
 * Chapter list tick: paints the rows (the active one highlighted), sets the sheet index and selects the
 * next callback on pad bits 0x20, 0x40 and 0x10.
 */
void memoryCodeChapterListTick(void) {
    s32 groupIndex;
    s32 (*nextCallback)();

    groupIndex = 0;
    listCursorUpdate((ChapterListBlockView *) gMemoryCodeEventBlockSet);
    ((ChapterListBlockView *) gMemoryCodeEventBlockSet)->activeFrame = listCursorGetRow((ChapterListBlockView *) gMemoryCodeEventBlockSet);
    if (((ChapterListBlockView *) gMemoryCodeEventBlockSet)->frameCount > 0) {
        do {
            if (groupIndex == ((ChapterListBlockView *) gMemoryCodeEventBlockSet)->activeFrame) {
                njStringSetTint(&((ChapterListBlockView *) gMemoryCodeEventBlockSet)->slots[groupIndex],
                              (unsigned long long) 0x80767B5D);
            } else {
                njStringSetTint(&((ChapterListBlockView *) gMemoryCodeEventBlockSet)->slots[groupIndex],
                              (unsigned long long) 0x80626262);
            }
            groupIndex++;
        } while (groupIndex < ((ChapterListBlockView *) gMemoryCodeEventBlockSet)->frameCount);
    }
    (&gDataModeScreen)->sheetIndex =
        groupPairKeyValueGet(((ChapterListBlockView *) gMemoryCodeEventBlockSet)->activeFrame, 1);
    if (menuPadPressedTest(0x20) != 0) {
        seVoiceStartDefault(2);
        gDataModeScreen.unk_3EC = 0;
        gDataModeScreen.unk_3F4 = 0;
        nextCallback = memoryCodeEventScreenInit;
        (&gDataModeScreen)->frameCallback = nextCallback;
        nextCallback();
    }
    if (menuPadPressedTest(0x40) != 0) {
        jpegBuffersRelease();
        seVoiceStartDefault(8);
        nextCallback = dataMenuInit;
        (&gDataModeScreen)->frameCallback = nextCallback;
        nextCallback();
    }
    if (menuPadPressedTest(0x10) != 0) {
        jpegBuffersRelease();
        seVoiceStartDefault(8);
        nextCallback = dataMenuInit;
        (&gDataModeScreen)->frameCallback = nextCallback;
        nextCallback();
    }
    gDataModeScreen.unk_3E8 = listCursorGetWindowStart((ChapterListBlockView *) gMemoryCodeEventBlockSet);
    gDataModeScreen.unk_3E0 = listCursorGetRow((ChapterListBlockView *) gMemoryCodeEventBlockSet);
}

typedef struct {
    unsigned short f_0;
    unsigned char pad_2[0x2];
    unsigned short f_4;
    unsigned char pad_6[0xA];
} RowBase;

typedef struct ChapterListRowTable {
    unsigned char counter[0x80];
    unsigned char rows[31][0x100];
    unsigned char unmodeled_1F80[0x74];
    s8 rowCount;
} ChapterListRowTable;

/*
 * Draws the frames of the chapter list (one per row of ChapterListRowTable), with a level bar on the active row.
 */
void memoryCodeChapterListFramesDraw(void) {
    s32 groupIndex;
    FontRect frameRect;
    s32 levelColor;

    for (groupIndex = 0; groupIndex < ((ChapterListRowTable *) gMemoryCodeEventBlockSet)->rowCount; groupIndex++) {
        frameRect.left = (((RowBase *) gDataModeLayoutTable)->f_0 << 4) + 0x6FF8;
        frameRect.top = ((((RowBase *) gDataModeLayoutTable)->f_4 + groupIndex * 25) << 4) + 0x71F8;
        frameRect.right = (((RowBase *) gDataModeLayoutTable)->f_0 << 4) + 0x7D48;
        frameRect.bottom = ((((RowBase *) gDataModeLayoutTable)->f_4 + groupIndex * 25) << 4) + 0x7388;
        if (listCursorGetRow((s32) gMemoryCodeEventBlockSet) == groupIndex) {
            levelColor = (0x7F - ((unsigned int) menuPulseFastGet() >> 1)) & 0xFF;
            rectDrawLevelFrame(&frameRect, levelColor, 0);
        } else {
            rectDrawLevelFrame(&frameRect, 0, 0);
        }
        njStringDraw((s32) ((ChapterListRowTable *) gMemoryCodeEventBlockSet)->rows[groupIndex]);
    }
}

extern unsigned char gMemoryCodeChapterRow[7];

void memoryCodeChapterListTitleDraw();

/*
 * Draws the title box of the chapter list.
 */
void memoryCodeChapterListTitleDraw(void) {
    FontRect panelRect;
    s32 panelString[0x40];
    s32 savedColorIndex;
    s32 savedStateMask;
    s32 panelX;
    s32 panelY;
    s32 panelCounterValue;

    savedColorIndex = xglFontGetDepthIndex();
    panelX = gDataModeLayoutTable[2];
    panelY = gDataModeLayoutTable[3];
    savedStateMask = xglFontGetStateMask();
    ((void (*)()) xglFontSetDepthIndex)(0xFFFF01);
    panelRect.left = (((panelX + 0x6FF) << 4) + 8);
    panelRect.top = (((panelY + 0x71F) << 4) + 8);
    panelRect.right = (((panelX + 0x70B) << 4) + 8);
    panelRect.bottom = (((panelY + 0x738) << 4) + 8);
    fontQueueColorState(0x734B3E3E);
    xglFontDrawBoxBlend(&panelRect, 0x22, 0x73221E1D, 1);
    panelRect.left = (((panelX + 0x70F) << 4) + 8);
    panelRect.right = (((panelX + 0x7D4) << 4) + 8);
    xglFontDrawDefault(&panelRect, 0);
    panelRect.left = (((panelX + 0x70B) << 4) + 8);
    panelRect.top = (((panelY + 0x722) << 4) + 8);
    panelRect.bottom = (((panelY + 0x738) << 4) + 8);
    panelRect.right = (((panelX + 0x70E) << 4) + 8);
    panelY += 2;
    panelX += 28;
    xglFontBindAtlas();
    xglFontQueueHighlightPanel(panelRect.left, panelRect.top, 0, 0x5A);
    njStringReset(panelString);
    njStringSetPosition(panelString, (float) panelX, (float) panelY);
    njStringSetColor(panelString, 196, 196, 196);
    njStringSetZoom(panelString, 14, 14);
    panelCounterValue = groupPairKeyValueGet((s8) gMemoryCodeChapterRow[0], 0);
    njStringSetLineText(panelString, panelCounterValue);
    njStringSetFlags(panelString, 12);
    njStringDraw(panelString);
    fontQueueColorState(savedStateMask);
    xglFontSetDepthIndex(savedColorIndex);
}

void linedPanelInit(u8 *plane);
void linedPanelSetTitle(u8 *plane, s32 handle);
void linedPanelSetLastRow(u8 *plane, s32 value);
void linedPanelSetWidth(u8 *plane, float level);
void linedPanelSetMargin(u8 *plane, s32 value);
void linedPanelSetRowSpacing(u8 *plane, s32 value);
void linedPanelSetOffset(u8 *plane, float x, float y);
void listFrameSetPosition(u8 *plane, float x, float y);
void memoryCodeBuildEvents(s32 groupId);
void memoryCodeEventScreenTick(void);
s32 xglCdDiskCheck();
void memoryCodeEventScreenDraw(void);
extern unsigned char gMemoryCodeEventPlane[256];
extern unsigned char gMemoryCodeScenePlane[277];
extern unsigned char gMemoryCodeEventCursor[40];

/*
 * Sets up the event screen of the Memory Code: the two planes (channel handles from stateSlotKeyLookup 7 and 8, their string rows),
 * the event cursors and block state, then installs memoryCodeEventScreenDraw and memoryCodeEventScreenTick and checks the CD disk.
 */
void memoryCodeEventScreenInit(void) {
    ListCursor *counterCursor;
    ListCursor *counterBlock;
    u8 *planeMain;
    u8 *planeSub;
    u8 *planeString;
    s32 channelHandle;
    s32 stringsLeft;
    s32 offsetY;
    s32 *positionTable;
    s32 eventScreenPhaseValue;

    positionTable = gDataModeLayoutTable;
    planeMain = gMemoryCodeEventPlane;
    stringsLeft = 4;
    offsetY = 0;
    linedPanelInit(planeMain);
    channelHandle = stateSlotKeyLookup(7);
    linedPanelSetTitle(planeMain, channelHandle);
    linedPanelSetLastRow(planeMain, 5);
    linedPanelSetWidth(planeMain, 197.0f);
    linedPanelSetMargin(planeMain, 0x10);
    linedPanelSetRowSpacing(planeMain, 0x16);
    linedPanelSetOffset(planeMain, (float) positionTable[4], (float) positionTable[5]);
    listFrameSetPosition(planeMain, 8.0f, 3.0f);
    planeString = planeMain - 0x1360;
    do {
        njStringReset(planeString);
        stringsLeft--;
        njStringSetPosition(planeString, (float) (gDataModeLayoutTable[4] + 8), (float) (gDataModeLayoutTable[5] + offsetY + 0x10));
        offsetY += 0x16;
        njStringSetFlags(planeString, 0x80C);
        njStringSetZoom(planeString, 0xD, 0xF);
        planeString += 0x100;
    } while (stringsLeft >= 0);

    planeSub = gMemoryCodeScenePlane;
    offsetY = 0;
    linedPanelInit(planeSub);
    stringsLeft = 0xD;
    channelHandle = stateSlotKeyLookup(8);
    linedPanelSetTitle(planeSub, channelHandle);
    linedPanelSetLastRow(planeSub, 0xE);
    linedPanelSetWidth(planeSub, 233.0f);
    linedPanelSetMargin(planeSub, 0x10);
    linedPanelSetRowSpacing(planeSub, 0x16);
    linedPanelSetOffset(planeSub, (float) gDataModeLayoutTable[10], (float) gDataModeLayoutTable[11]);
    listFrameSetPosition(planeSub, 8.0f, 3.0f);
    planeString = planeSub - 0xF60;
    do {
        njStringReset(planeString);
        stringsLeft--;
        njStringSetPosition(planeString, (float) (gDataModeLayoutTable[10] + 8), (float) (gDataModeLayoutTable[11] + offsetY + 0x10));
        offsetY += 0x16;
        njStringSetFlags(planeString, 0x80C);
        njStringSetZoom(planeString, 0xD, 0xF);
        planeString += 0x100;
    } while (stringsLeft >= 0);

    counterBlock = (ListCursor *) gMemoryCodeEventCursor;
    listCursorClear((u8 *) counterBlock);
    counterCursor = counterBlock + 1;
    listCursorSetWrapMode((u8 *) counterBlock, 2);
    listCursorSetButtonPair((u8 *) counterBlock, 0);
    listCursorClear((u8 *) counterCursor);
    listCursorSetWrapMode((u8 *) counterCursor, 2);
    listCursorSetButtonPair((u8 *) counterCursor, 0);
    counterCursor = counterBlock - 1;
    listCursorSetButtonPair((u8 *) counterCursor, 2);
    (&gDataModeScreen)->groupOneKeyOneLookup = groupKeyLookup(0, 1);
    (&gDataModeScreen)->drawCallback = memoryCodeEventScreenDraw;
    (&gDataModeScreen)->frameCallback = memoryCodeEventScreenTick;
    dataModeKeyGuideSet(2);
    memoryCodeBuildEvents(((MemoryCodeEventBlock *) counterCursor)->groupByte + 2);
    memoryCodeCountUnlockedEvents();
    if (((MemoryCodeEventBlock *) counterCursor)->slotCount >= 6) {
        listCursorSetItemCount((u8 *) counterBlock, ((MemoryCodeEventBlock *) counterCursor)->slotCount);
        listCursorSet((u8 *) counterBlock, (&gDataModeScreen)->unk_3F4,
                         (&gDataModeScreen)->unk_3EC, 5);
    } else {
        listCursorSetItemCount((u8 *) counterBlock, ((MemoryCodeEventBlock *) counterCursor)->slotCount);
        listCursorSet((u8 *) counterBlock, (&gDataModeScreen)->unk_3F4,
                         (&gDataModeScreen)->unk_3EC, ((MemoryCodeEventBlock *) counterCursor)->slotCount);
    }
    counterCursor = (ListCursor *) gMemoryCodeEventBlockSet;
    eventScreenPhaseValue = (&gDataModeScreen)->eventScreenPhase;
    ((MemoryCodeEventBlock *) counterCursor)->unk_1FF9 = ((MemoryCodeEventBlock *) counterCursor)->unk_1FF8 = -1;
    ((MemoryCodeEventBlock *) counterCursor)->unk_1FEC = -1;
    ((MemoryCodeEventBlock *) counterCursor)->stateA = 1;
    ((MemoryCodeEventBlock *) counterCursor)->stateB = 1;
    ((MemoryCodeEventBlock *) counterCursor)->unk_1FE8 = 0;
    if (eventScreenPhaseValue == 1) {
        memoryCodeEventScreenTick();
        ((MemoryCodeEventBlock *) counterCursor)->stateA = 0;
        ((MemoryCodeEventBlock *) counterCursor)->stateB = eventScreenPhaseValue;
        dataModeKeyGuideSet(3);
    }
    (&gDataModeScreen)->discCheck = xglCdDiskCheck();
}

/* Fills the five name rows of the Memory Code event block (from its eventCursor window): each row gets a group slot label, its colour and a counter. */
void memoryCodeEventRowsFill(void) {
    s32 slotAttributes[8];
    s32 groupId;
    s32 counterStartIndex;
    s32 rowIndex;
    s32 slot;
    s32 slotListIndex;

    groupId = MEMORY_CODE_EVENT_BLOCK->groupByte + 2;
    counterStartIndex = listCursorGetWindowStart(&MEMORY_CODE_EVENT_BLOCK->eventCursor);
    for (rowIndex = 0; rowIndex < 5; rowIndex++) {
        slotListIndex = counterStartIndex + rowIndex;
        if (slotListIndex < MEMORY_CODE_EVENT_BLOCK->slotCount) {
            slot = MEMORY_CODE_EVENT_BLOCK->slots[slotListIndex];
            if (slot >= 0 && slot < MEMORY_CODE_EVENT_BLOCK->ordinal) {
                groupSlotKeyRecordFill(slotAttributes, groupId, slot);
                if (slotListIndex == listCursorGetPosition(&MEMORY_CODE_EVENT_BLOCK->eventCursor)) {
                    if (MEMORY_CODE_EVENT_BLOCK->stateA != 0) {
                        njStringSetTint((u8 *) MEMORY_CODE_EVENT_BLOCK->names + rowIndex * 0x100,
                                      (unsigned long long) 0x80767B5D);
                    } else {
                        njStringSetTint((u8 *) MEMORY_CODE_EVENT_BLOCK->names + rowIndex * 0x100,
                                      (unsigned long long) 0x80AC5B5A);
                    }
                } else {
                    njStringSetTint((u8 *) MEMORY_CODE_EVENT_BLOCK->names + rowIndex * 0x100, (unsigned long long) 0x80626262);
                }
                njStringSetLineText((NjString *) &MEMORY_CODE_EVENT_BLOCK->names[rowIndex], slotAttributes[1]);
            } else {
                njStringSetLineText((NjString *) &MEMORY_CODE_EVENT_BLOCK->names[rowIndex], 0);
            }
        } else {
            njStringSetLineText((NjString *) &MEMORY_CODE_EVENT_BLOCK->names[rowIndex], 0);
        }
    }
    listFrameSetPlane(gMemoryCodeEventPlane);
}

s32 listCursorGetPosition(ListCursor *cursor);
extern unsigned char gMemoryCodeSceneCursor[7568];

/* Recomputes the seed span of the scene cursor (eventCursor of the Memory Code event block) and resets the event screen phase words. */
void memoryCodeSceneCursorUpdate(void) {
    MemoryCodeEventBlock *block;
    ListCursor *eventCursor;
    s32 eventIndex;
    s32 seedSpan;

    eventCursor = &MEMORY_CODE_EVENT_BLOCK->eventCursor;
    seedSpan = 0;
    eventIndex = listCursorGetPosition(eventCursor);
    if (eventIndex < 19 && eventIndex < ((MemoryCodeEventBlock *) ((unsigned char *) eventCursor - 0x28))->slotCount) {
        block = (MemoryCodeEventBlock *) ((unsigned char *) eventCursor - 0x28);
        block->seedFirst = block->slots[eventIndex];
        block->seedSecond = block->slots[eventIndex + 1];
        seedSpan = block->seedSecond - block->seedFirst + 1;
    }
    if (gDataModeScreen.eventScreenPhase == 0) {
        gDataModeScreen.unk_3FC = 0;
        gDataModeScreen.unk_3F8 = 0;
        gDataModeScreen.unk_400 = 0;
    } else {
        gDataModeScreen.eventScreenPhase = 0;
    }
    if (seedSpan >= 15) {
        listCursorSetItemCount((ListCursor *) gMemoryCodeSceneCursor, seedSpan);
        listCursorSet((ListCursor *) gMemoryCodeSceneCursor, gDataModeScreen.unk_400, gDataModeScreen.unk_3F8, 14);
    } else {
        listCursorSetItemCount((ListCursor *) gMemoryCodeSceneCursor, seedSpan);
        listCursorSet((ListCursor *) gMemoryCodeSceneCursor, gDataModeScreen.unk_400, gDataModeScreen.unk_3F8, seedSpan);
    }
    if (gDataModeScreen.swimsuitOn != 0) {
        gDataModeScreen.swimsuitShown = 0;
    } else {
        gDataModeScreen.swimsuitShown = 1;
    }
}

/* Writes the 13 detail rows of the Memory Code event block (rows[1] onward, 0x100 bytes apart): colour, label and counter per row, under a header row. */
void memoryCodeSceneRowsFill(void) {
    MemoryCodeEventBlock *block;
    s32 slotAttributes[8];
    u8 *rowPtr;
    u8 *rowDst;
    s32 groupId;
    s32 windowStart;
    s32 windowEnd;
    s32 lastWindowIndex;
    s32 headerLabelKey;
    s32 slotSeed;
    s32 rowIndex;
    s32 rowByteOffset;

    block = MEMORY_CODE_EVENT_BLOCK;
    rowByteOffset = 0;
    rowIndex = 0;
    groupId = block->groupByte + 2;
    windowStart = listCursorGetWindowStart((u8 *) &block->sceneCursor);
    windowEnd = listCursorGetRow((u8 *) &block->sceneCursor);
    rowPtr = block->rows[1];
    lastWindowIndex = windowEnd - 1;
    njStringSetTint(block->rows[0], (unsigned long long) 0x80351399);
    headerLabelKey = stateSlotKeyLookup(10);
    njStringSetLineText((NjString *) block->rows[0], headerLabelKey);
    rowDst = rowPtr;
    do {
        slotSeed = MEMORY_CODE_EVENT_BLOCK->seedFirst + rowIndex + windowStart;
        if (slotSeed < MEMORY_CODE_EVENT_BLOCK->seedSecond) {
            groupSlotKeyRecordFill(slotAttributes, groupId, slotSeed);
            switch (slotAttributes[3]) {
            case 0:
                njStringSetTint((u8 *) (rowByteOffset + (s32) rowDst), (unsigned long long) 0x80626262);
                break;
            case 1:
                njStringSetTint((u8 *) (rowByteOffset + (s32) rowDst), (unsigned long long) 0x8080781A);
                break;
            case 2:
                njStringSetTint((u8 *) (rowByteOffset + (s32) rowDst), (unsigned long long) 0x80105580);
                break;
            }
            njStringSetLineText((NjString *) (MEMORY_CODE_EVENT_BLOCK->rows[1] + rowByteOffset), slotAttributes[2]);
            if (lastWindowIndex == -1) {
                MEMORY_CODE_EVENT_BLOCK->ctlA = 0;
            } else if (rowIndex == lastWindowIndex) {
                MEMORY_CODE_EVENT_BLOCK->ctlA = (u8) slotAttributes[3];
            }
        } else {
            njStringSetLineText((NjString *) rowPtr, 0);
        }
        rowIndex++;
        rowPtr += 0x100;
        rowByteOffset += 0x100;
    } while (rowIndex < 13);
    listFrameSetPlane(gMemoryCodeScenePlane);
}

extern unsigned short gReplayRequest[];

typedef struct BootModeView {
    short mode;
} BootModeView;

void memoryCodeStartReplay();

/*
 * Captures the group slot words of the current event screen step into gReplayRequest and the saved counter bounds,
 * then sets the boot mode to 2 and the event screen phase to 1.
 */
void memoryCodeStartReplay(void) {
    s32 slotAttributes[8];
    MemoryCodeEventBlock *groupBlock;
    ListCursor *sceneCursor;
    ListCursor *eventCursor;
    s32 secondSlotIndex;
    s32 groupId;
    s32 counterCount;
    s32 seededSlotIndex;
    s32 eventCursorStart;
    s32 eventCursorEnd;
    s32 sceneCursorEnd;

    sceneCursor = (ListCursor *) gMemoryCodeSceneCursor;
    groupBlock = (MemoryCodeEventBlock *) ((unsigned char *) sceneCursor - 0x50);
    eventCursor = sceneCursor - 1;
    counterCount = listCursorGetPosition(sceneCursor);
    groupId = groupBlock->groupByte + 2;
    seededSlotIndex = groupBlock->seedFirst + counterCount - 1;
    eventCursorStart = listCursorGetWindowStart(eventCursor);
    (&gDataModeScreen)->unk_3F4 = eventCursorStart;
    eventCursorEnd = listCursorGetRow(eventCursor);
    (&gDataModeScreen)->unk_3EC = eventCursorEnd;
    sceneCursorEnd = listCursorGetRow(sceneCursor);
    if (sceneCursorEnd == 0) {
        groupSlotKeyRecordFill(slotAttributes, groupId, groupBlock->seedFirst);
        secondSlotIndex = groupBlock->seedSecond - 1;
        gReplayRequest[1] = slotAttributes[4];
        groupSlotKeyRecordFill(slotAttributes, groupId, secondSlotIndex);
        gReplayRequest[2] = slotAttributes[4];
    } else {
        groupSlotKeyRecordFill(slotAttributes, groupId, seededSlotIndex);
        gReplayRequest[1] = slotAttributes[4];
        gReplayRequest[2] = slotAttributes[5];
    }
    if ((&gDataModeScreen)->swimsuitOn != 0) {
        gReplayRequest[0] = 1;
    } else {
        gReplayRequest[0] = 0;
    }
    ((BootModeView *) &gGameBootMode)->mode = 2;
    gGameLoopCallbacks[0] = 0;
    (&gDataModeScreen)->stateIndex = 3;
    (&gDataModeScreen)->eventScreenPhase = 1;
}

void memoryCodeSceneCursorUpdate(void);
void memoryCodePictureSelect(void);
extern s32 gDataModeKeyGuideDone[];
extern s8 gDataModePendingStepCode[];
extern void *gDataModeStepCallbackSlot[];

/*
 * Memory Code event screen step: pad bits 0x20 and 0x40 change stateA of the Memory Code event block, 0x80 toggles the sheet
 * ready flag, 0x10 installs dataMenuInit.
 */
void memoryCodeEventScreenStep(void) {
    MemoryCodeEventBlock *block;
    void (*nextCallback)(void);

    block = (MemoryCodeEventBlock *) gMemoryCodeEventBlockSet;
    if (block->stateA != 0) {
        if (menuPadPressedTest(0x20)) {
            seVoiceStartDefault(2);
            block->stateA = 0;
            memoryCodeSceneCursorUpdate();
            if (gDataModeKeyGuideDone[0] == 0) {
                dataModeKeyGuideSet(3);
            }
        }
        if (menuPadPressedTest(0x40)) {
            seVoiceStartDefault(8);
            gDataModeStepCallbackSlot[0] = nextCallback = memoryCodeChapterListInit;
            nextCallback();
        }
    } else {
        if (menuPadPressedTest(0x20)) {
            seVoiceStartDefault(2);
            gDataModePendingStepCode[0] = 2;
        }
        if (menuPadPressedTest(0x40)) {
            seVoiceStartDefault(8);
            block->stateA = 1;
            block->unk_1FF8 = -1;
            block->unk_1FEC = 0;
            memoryCodePictureSelect();
            if (gDataModeKeyGuideDone[0] == 0) {
                dataModeKeyGuideSet(2);
            }
        }
        if (menuPadPressedTest(0x80) && ((MemoryCodeEventBlock *) gMemoryCodeEventBlockSet)->ctlA != 2) {
            seVoiceStartDefault(7);
            if (gDataModeScreen.swimsuitOn != 0) {
                gDataModeScreen.swimsuitOn = 0;
            } else {
                gDataModeScreen.swimsuitOn = 1;
            }
        }
    }
    if (menuPadPressedTest(0x10)) {
        jpegBuffersRelease();
        seVoiceStartDefault(8);
        gDataModeStepCallbackSlot[0] = nextCallback = dataMenuInit;
        nextCallback();
    }
}

#define BLK ((MemoryCodeEventBlock *) gMemoryCodeEventBlockSet)

/*
 * Memory Code key guide handler: compares the block's stateB with stateA and ctlB with ctlA, then installs the
 * sheet setup dataModeKeyGuideSet that matches the new state.
 */
void memoryCodeKeyGuideUpdate(void) {
    if (gDataModeScreen.swimsuitAllowed != 0) {
        if (BLK->stateB != BLK->stateA) {
            if (BLK->stateA != 0) {
                dataModeKeyGuideSet(2);
            } else if (BLK->ctlB != BLK->ctlA && BLK->ctlA == 2) {
                dataModeKeyGuideSet(3);
            } else {
                dataModeKeyGuideSet(4);
            }
        }
        if (BLK->stateA == 0) {
            if (BLK->ctlB != BLK->ctlA) {
                if (BLK->ctlA == 2) {
                    dataModeKeyGuideSet(3);
                } else if (gDataModeScreen.swimsuitOn != 0) {
                    dataModeKeyGuideSet(5);
                } else {
                    dataModeKeyGuideSet(4);
                }
            } else if (gDataModeScreen.swimsuitOn !=
                       gDataModeScreen.swimsuitShown) {
                if (BLK->ctlB == 2) {
                    dataModeKeyGuideSet(3);
                } else if (gDataModeScreen.swimsuitOn != 0) {
                    dataModeKeyGuideSet(5);
                } else {
                    dataModeKeyGuideSet(4);
                }
            }
        }
    }
}

s32 memoryCodePictureRead(s32 a0);

/*
 * Refreshes the slot flag of the Memory Code event block when counter B or counter A moved: it refills the slot words
 * from the seed tables and calls memoryCodePictureRead when the flag changed or the gate is open.
 */
void memoryCodePictureSelect(void) {
    ListCursor *sceneCursor;
    s32 slotAttributes[8];
    s32 groupId;
    s32 eventCountSeen;
    s32 sceneCountSeen;
    s32 sceneCursorStart;
    s32 sceneCursorEnd;
    s32 previousSlotFlag;
    s32 slotFlag;

    groupId = BLK->groupByte + 2;
    if (BLK->stateA != 0) {
        eventCountSeen = BLK->unk_1FF8;
        if (eventCountSeen != listCursorGetPosition(&BLK->eventCursor)) {
            groupSlotKeyRecordFill(
                slotAttributes, groupId,
                BLK->slots[listCursorGetPosition(&BLK->eventCursor)]);
            BLK->unk_1FE8 = slotAttributes[7];
        }
    } else {
        eventCountSeen = BLK->unk_1FF8;
        if (eventCountSeen != listCursorGetPosition(&BLK->eventCursor)) {
            groupSlotKeyRecordFill(
                slotAttributes, groupId,
                BLK->slots[listCursorGetPosition(&BLK->eventCursor)]);
            BLK->unk_1FE8 = slotAttributes[7];
        }
        sceneCursor = &BLK->sceneCursor;
        sceneCountSeen = BLK->unk_1FF9;
        if (sceneCountSeen != listCursorGetPosition(sceneCursor)) {
            sceneCursorStart = listCursorGetWindowStart(sceneCursor);
            sceneCursorEnd = listCursorGetRow(sceneCursor);
            if (sceneCursorEnd == 0) {
                groupSlotKeyRecordFill(slotAttributes, groupId,
                                       BLK->slots[listCursorGetPosition(
                                               &BLK->eventCursor)]);
                BLK->unk_1FE8 = slotAttributes[7];
            } else {
                groupSlotKeyRecordFill(slotAttributes, groupId,
                                       BLK->seedFirst + sceneCursorEnd + sceneCursorStart - 1);
                BLK->unk_1FE8 = slotAttributes[4];
            }
        }
    }
    slotFlag = BLK->unk_1FE8;
    previousSlotFlag = BLK->unk_1FEC;
    if (slotFlag != previousSlotFlag || (gDataModeScreen.discCheckPrevious <= 0 &&
                              (&gDataModeScreen)->discCheck > 0)) {
        memoryCodePictureRead(slotFlag);
    }
}

typedef struct EventScreenBlockView {
    u8 unmodeled_0000[0x28];
    u8 eventCursor[0x28];
    u8 sceneCursor[0xA30];
    u8 slotsA[5][0x100];
    u8 slotsB[14][0x100];
    u8 unmodeled_1D80[0x4];
    s32 previousReady;
    u8 unmodeled_1D88[0x58];
    u8 statusA[0x100];
    u8 statusB[0x100];
    s32 busy;
    s32 busyPrevious;
    s32 flagsNow;
    s32 flagsPrevious;
    s16 rangeStart;
    s16 rangeEnd;
    u8 unmodeled_1FF4[1];
    s8 ready;
    s8 entryCount;
    u8 unmodeled_1FF7[1];
    s8 previousCount;
    s8 secondCount;
    u8 modeNow;
    u8 modePrevious;
} EventScreenBlockView;

void xglCdArcReset();
void memoryCodeEventRowsFill(void);
void memoryCodeSceneRowsFill(void);

#define EVENT_SCREEN_BLOCK (*(EventScreenBlockView *) &gMemoryCodeEventBlockSet)

/*
 * Event screen phase tick: refreshes the ready counts from counters A and B, reloads the slot lists when they
 * change, then dispatches on eventScreenPhase (0/1 normal, 2 waits for pad bit 0x40, 3 resets the CD arc and
 * re-arms the planes).
 */
void memoryCodeEventScreenTick(void) {
    s8 readyCount;
    s32 counterTotal;

    gDataModeScreen.discCheck = xglCdDiskCheck();
    switch (gDataModeScreen.eventScreenPhase) {
    case 0:
    case 1:
        if (EVENT_SCREEN_BLOCK.busy != 0) {
            listCursorUpdate(&gMemoryCodeEventBlockSet);
            if (EVENT_SCREEN_BLOCK.busy != 0) {
                listCursorSetButtonPair(EVENT_SCREEN_BLOCK.eventCursor, 0);
                goto flagSet;
            }
        }
        listCursorSetButtonPair(EVENT_SCREEN_BLOCK.eventCursor, 2);
    flagSet:
        counterTotal = listCursorGetPosition(&gMemoryCodeEventBlockSet);
        EVENT_SCREEN_BLOCK.ready = counterTotal;
        readyCount = counterTotal;
        if (EVENT_SCREEN_BLOCK.previousReady != readyCount) {
            memoryCodeBuildEvents(readyCount + 2);
            memoryCodeCountUnlockedEvents();
            if (EVENT_SCREEN_BLOCK.entryCount >= 6) {
                listCursorSetItemCount(EVENT_SCREEN_BLOCK.eventCursor,
                                                 EVENT_SCREEN_BLOCK.entryCount);
                listCursorSet(EVENT_SCREEN_BLOCK.eventCursor, 0, 0, 5);
            } else {
                listCursorSetItemCount(EVENT_SCREEN_BLOCK.eventCursor,
                                                 EVENT_SCREEN_BLOCK.entryCount);
                listCursorSet(EVENT_SCREEN_BLOCK.eventCursor, 0, 0,
                                 EVENT_SCREEN_BLOCK.entryCount);
            }
            EVENT_SCREEN_BLOCK.previousCount = -1;
        }
        if (gDataModeScreen.discCheck > 0) {
            listCursorUpdate(EVENT_SCREEN_BLOCK.eventCursor);
        }
        if (EVENT_SCREEN_BLOCK.busy == 0 &&
            gDataModeScreen.discCheck > 0) {
            listCursorUpdate(EVENT_SCREEN_BLOCK.sceneCursor);
        }
        if (EVENT_SCREEN_BLOCK.previousCount !=
            listCursorGetPosition(EVENT_SCREEN_BLOCK.eventCursor)) {
            memoryCodeSceneCursorUpdate();
        }
        memoryCodePictureSelect();
        memoryCodeEventRowsFill();
        memoryCodeSceneRowsFill();
        gDataModeScreen.sheetIndex = 0;
        if (gDataModeScreen.discCheck > 0 &&
            *((s8 *) &gMemoryCodeEventBlockSet + 0x1FFC) != 0) {
            memoryCodeEventScreenStep();
        }
        memoryCodeKeyGuideUpdate();
        gDataModeScreen.unk_400 =
            listCursorGetWindowStart(EVENT_SCREEN_BLOCK.sceneCursor);
        gDataModeScreen.unk_3F8 =
            listCursorGetRow(EVENT_SCREEN_BLOCK.sceneCursor);
        EVENT_SCREEN_BLOCK.previousCount =
            listCursorGetPosition(EVENT_SCREEN_BLOCK.eventCursor);
        EVENT_SCREEN_BLOCK.secondCount =
            listCursorGetPosition(EVENT_SCREEN_BLOCK.sceneCursor);
        EVENT_SCREEN_BLOCK.previousReady = EVENT_SCREEN_BLOCK.ready;
        EVENT_SCREEN_BLOCK.busyPrevious = EVENT_SCREEN_BLOCK.busy;
        if (EVENT_SCREEN_BLOCK.busy == 0) {
            gDataModeScreen.swimsuitShown = gDataModeScreen.swimsuitOn;
        }
        EVENT_SCREEN_BLOCK.modePrevious = EVENT_SCREEN_BLOCK.modeNow;
        EVENT_SCREEN_BLOCK.flagsPrevious = EVENT_SCREEN_BLOCK.flagsNow;
        break;
    case 2:
        if (gDataModeScreen.discCheck > 0) {
            if (menuPadPressedTest(0x40) != 0) {
                gDataModeScreen.eventScreenPhase = 1;
            }
        }
        break;
    case 3:
        xglCdArcReset();
        gDataModeScreen.eventScreenPhase = 1;
        memoryCodeStartReplay();
        break;
    }
    gDataModeScreen.unk_3E8 =
        listCursorGetWindowStart(&gMemoryCodeEventBlockSet);
    gDataModeScreen.unk_3E0 =
        listCursorGetRow(&gMemoryCodeEventBlockSet);
    gDataModeScreen.discCheckPrevious = gDataModeScreen.discCheck;
}

typedef struct GaugeEntry {
    u16 fillX;
    u16 unmodeled_02;
    u16 fillY;
    u16 unmodeled_06;
    u16 boxX;
    u16 unmodeled_0A;
    u16 boxY;
    u16 unmodeled_0E;
    u16 boxWidth;
    u16 unmodeled_12;
    u16 boxHeight;
    u16 unmodeled_16;
} GaugeEntry;

typedef struct GaugeLayout {
    u8 unmodeled_00[0x10];
    GaugeEntry gauges[2];
} GaugeLayout;

typedef struct EventScreenGaugeView {
    u8 unmodeled_0000[0x28];
    u8 eventCursor[0x28];
    u8 sceneCursor[0xA30];
    u8 slotsA[5][0x100];
    u8 slotsB[14][0x100];
    u8 unmodeled_1D80[0x60];
    u8 statusA[0x100];
    u8 statusB[0x100];
    s32 busy;
    u8 unmodeled_1FE4[0xC];
    s16 rangeStart;
    s16 rangeEnd;
    u8 unmodeled_1FF4[1];
    s8 ready;
    s8 entryCount;
    u8 unmodeled_1FF7[5];
} EventScreenGaugeView;

s32 listFrameDraw();
s32 sineWaveMidGet();
void memoryCodeEventBarDraw();

/*
 * Draws the gauge of the Memory Code event block: the status box, the five slot strings and the fill bar of the active
 * group (animated with sineWaveMidGet while busy). kept: the busy and idle branches keep their own call order.
 */
void memoryCodeEventBarDraw(void) {
    FontRect statusBox;
    GaugeLayout *boxLayout;
    s32 slotIndex;

    listFrameDraw((*(EventScreenGaugeView *) &gMemoryCodeEventBlockSet).statusA);
    xglFontBindAtlas();
    boxLayout = (GaugeLayout *) gDataModeLayoutTable;
    statusBox.left = ((boxLayout->gauges[0].boxX + 0x6FF) << 4) + 8;
    statusBox.top = ((boxLayout->gauges[0].boxY + 0x71F) << 4) + 8;
    statusBox.right = ((boxLayout->gauges[0].boxX + boxLayout->gauges[0].boxWidth + 0x6FF) << 4) + 8;
    statusBox.bottom = ((boxLayout->gauges[0].boxY + boxLayout->gauges[0].boxHeight + 0x71F) << 4) + 8;
    scrollBarDraw(&statusBox, (*(EventScreenGaugeView *) &gMemoryCodeEventBlockSet).entryCount, 5,
                  listCursorGetWindowStart((*(EventScreenGaugeView *) &gMemoryCodeEventBlockSet).eventCursor));
    for (slotIndex = 0; slotIndex < 5; slotIndex++) {
        njStringDraw((*(EventScreenGaugeView *) &gMemoryCodeEventBlockSet).slotsA[slotIndex]);
    }
    if ((*(EventScreenGaugeView *) &gMemoryCodeEventBlockSet).busy != 0) {
        FontRect fillBar;
        GaugeLayout *gaugeLayout;
        s32 activeGroup;
        s32 savedColorIndex;

        gaugeLayout = (GaugeLayout *) gDataModeLayoutTable;
        activeGroup = listCursorGetRow((*(EventScreenGaugeView *) &gMemoryCodeEventBlockSet).eventCursor);
        savedColorIndex = xglFontGetDepthIndex();
        fontQueueDepthTest(0);
        fillBar.left = ((gaugeLayout->gauges[0].fillX + 0x6FF) << 4) + 8;
        fillBar.right = ((gaugeLayout->gauges[0].fillX + 0x74D) << 4) + 8;
        fillBar.top = ((gaugeLayout->gauges[0].fillY + activeGroup * 22 + 0x72F) << 4) + 8;
        fillBar.bottom = ((gaugeLayout->gauges[0].fillY + activeGroup * 22 + 0x745) << 4) + 8;
        xglFontSetDepthIndex(0xFFFFF0);
        fontQueueRectTwoColors(&fillBar, 0xE3FF5F,
                               (s32) ((u64) (((u32) sineWaveMidGet() >> 1 & 0xFF) + 42) << 24 | 0xE3FF5F),
                               0x101);
        fillBar.left = ((gaugeLayout->gauges[0].fillX + 0x74D) << 4) + 8;
        fillBar.right = ((gaugeLayout->gauges[0].fillX + 0x7C4) << 4) + 8;
        fontQueueRectTwoColors(&fillBar,
                               (s32) ((u64) (((u32) sineWaveMidGet() >> 1 & 0xFF) + 42) << 24 | 0xE3FF5F),
                               0xE3FF5F, 0x101);
        xglFontSetDepthIndex(savedColorIndex);
    } else {
        FontRect fillBar;
        GaugeLayout *gaugeLayout;
        s32 activeGroup;
        s32 savedColorIndex;

        gaugeLayout = (GaugeLayout *) gDataModeLayoutTable;
        activeGroup = listCursorGetRow((*(EventScreenGaugeView *) &gMemoryCodeEventBlockSet).eventCursor);
        savedColorIndex = xglFontGetDepthIndex();
        fontQueueDepthTest(0);
        fillBar.left = ((gaugeLayout->gauges[0].fillX + 0x6FF) << 4) + 8;
        fillBar.right = ((gaugeLayout->gauges[0].fillX + 0x74D) << 4) + 8;
        fillBar.top = ((gaugeLayout->gauges[0].fillY + activeGroup * 22 + 0x72F) << 4) + 8;
        fillBar.bottom = ((gaugeLayout->gauges[0].fillY + activeGroup * 22 + 0x745) << 4) + 8;
        xglFontSetDepthIndex(0xFFFFF0);
        fontQueueRectTwoColors(&fillBar, 0xF98980, 0x4AF98980, 0x101);
        fillBar.left = ((gaugeLayout->gauges[0].fillX + 0x74D) << 4) + 8;
        fillBar.right = ((gaugeLayout->gauges[0].fillX + 0x7C4) << 4) + 8;
        fontQueueRectTwoColors(&fillBar, 0x4AF98980, 0xF98980, 0x101);
        xglFontSetDepthIndex(savedColorIndex);
    }
}

typedef struct GaugeLayoutView {
    u8 unmodeled_00[0x28];
    u16 fillX;
    u16 unmodeled_2A;
    u16 fillY;
    u16 unmodeled_2E;
    u16 boxX;
    u16 unmodeled_32;
    u16 boxY;
    u16 unmodeled_36;
    u16 boxWidth;
    u16 unmodeled_3A;
    u16 boxHeight;
    u16 unmodeled_3E;
} GaugeLayoutView;

void memoryCodeSceneBarDraw();

/*
 * Draws the second highlight gauge (scenes): status box, fourteen slot strings and, when not busy, the fill bar of the
 * active group. kept: the same gauge as memoryCodeEventBarDraw, drawn for the other block.
 */
void memoryCodeSceneBarDraw(void) {
    FontRect statusBox;
    FontRect fillBar;
    GaugeLayoutView *boxLayout;
    GaugeLayoutView *gaugeLayout;
    s32 slotIndex;
    s32 activeGroup;
    s32 savedColorIndex;

    listFrameDraw((*(EventScreenGaugeView *) &gMemoryCodeEventBlockSet).statusB);
    boxLayout = (GaugeLayoutView *) gDataModeLayoutTable;
    statusBox.left = ((boxLayout->boxX + 0x6FF) << 4) + 8;
    statusBox.top = ((boxLayout->boxY + 0x71F) << 4) + 8;
    statusBox.right = ((boxLayout->boxX + boxLayout->boxWidth + 0x6FF) << 4) + 8;
    statusBox.bottom = ((boxLayout->boxY + boxLayout->boxHeight + 0x71F) << 4) + 8;
    scrollBarDraw(&statusBox,
                  (*(EventScreenGaugeView *) &gMemoryCodeEventBlockSet).rangeEnd -
                      (*(EventScreenGaugeView *) &gMemoryCodeEventBlockSet).rangeStart + 1,
                  14, listCursorGetWindowStart((*(EventScreenGaugeView *) &gMemoryCodeEventBlockSet).sceneCursor));
    for (slotIndex = 0; slotIndex < 14; slotIndex++) {
        njStringDraw((*(EventScreenGaugeView *) &gMemoryCodeEventBlockSet).slotsB[slotIndex]);
    }
    if ((*(EventScreenGaugeView *) &gMemoryCodeEventBlockSet).busy != 0) {
        return;
    }
    gaugeLayout = (GaugeLayoutView *) gDataModeLayoutTable;
    activeGroup = listCursorGetRow((*(EventScreenGaugeView *) &gMemoryCodeEventBlockSet).sceneCursor);
    savedColorIndex = xglFontGetDepthIndex();
    fontQueueDepthTest(0);
    fillBar.left = ((gaugeLayout->fillX + 0x6FF) << 4) + 8;
    fillBar.right = ((gaugeLayout->fillX + 0x75C) << 4) + 8;
    fillBar.top = ((gaugeLayout->fillY + activeGroup * 22 + 0x72F) << 4) + 8;
    fillBar.bottom = ((gaugeLayout->fillY + activeGroup * 22 + 0x745) << 4) + 8;
    xglFontSetDepthIndex(0xFFFFF0);
    fontQueueRectTwoColors(
        &fillBar, 0xE3FF5F, (s32) ((u64) (((u32) sineWaveMidGet() >> 1 & 0xFF) + 42) << 24 | 0xE3FF5F), 0x101);
    fillBar.left = ((gaugeLayout->fillX + 0x75C) << 4) + 8;
    fillBar.right = ((gaugeLayout->fillX + 0x7E8) << 4) + 8;
    fontQueueRectTwoColors(&fillBar, (s32) ((u64) (((u32) sineWaveMidGet() >> 1 & 0xFF) + 42) << 24 | 0xE3FF5F),
                           0xE3FF5F, 0x101);
    xglFontSetDepthIndex(savedColorIndex);
}

s32 memoryCodeDiscMessage(void);
void memoryCodePictureDraw();

/* Draws the row panel, the two gauges and the overlay planes, then moves eventScreenPhase from 2 to 3 once
 * memoryCodeDiscMessage reports done. */
void memoryCodeEventScreenDraw(void) {
    DataModeState *screenState;

    memoryCodeChapterListTitleDraw();
    memoryCodeEventBarDraw();
    memoryCodeSceneBarDraw();
    memoryCodePictureDraw();
    screenState = (&gDataModeScreen);
    if ((screenState->eventScreenPhase == 2) && (memoryCodeDiscMessage() != 0)) {
        screenState->eventScreenPhase = 3;
    }
    memoryCodeDiscMessage();
}

/* Shows the disc check message box for the answer gDataModeScreen.discCheck and draws it when the event screen phase or the answer asks for it; returns the ready flag. */
s32 memoryCodeDiscMessage(void) {
    u8 soundObject[0x2B0];
    s32 ready;
    s32 lookupKey;

    ready = 0;
    noticeBoxInit(soundObject);
    switch (gDataModeScreen.discCheck) {
    case -3:
        noticeBoxSetTitle(soundObject, stateSlotKeyLookup(17));
        ready = 0;
        noticeBoxLayout(soundObject, stateSlotKeyLookup(18));
        break;
    case -2:
        break;
    case -1:
        noticeBoxSetTitle(soundObject, stateSlotKeyLookup(17));
        if ((s8) gMemoryCodeChapterRow[0] >= 7) {
            ready = 0;
            /* kept: the (u64) argument width decides the cross-jump of cases 21/25. */
            noticeBoxLayout(soundObject, (u64) stateSlotKeyLookup(21));
        } else {
            lookupKey = 20;
            goto loTail;
        }
        break;
    case 1:
        ready = 1;
        if ((s8) gMemoryCodeChapterRow[0] >= 7) {
            noticeBoxSetTitle(soundObject, stateSlotKeyLookup(17));
            ready = 0;
            noticeBoxLayout(soundObject, stateSlotKeyLookup(22));
        }
        break;
    case 2:
        ready = 1;
        if ((s8) gMemoryCodeChapterRow[0] < 7) {
            noticeBoxSetTitle(soundObject, stateSlotKeyLookup(17));
            ready = 0;
            noticeBoxLayout(soundObject, stateSlotKeyLookup(23));
        }
        break;
    case 0:
        noticeBoxSetTitle(soundObject, stateSlotKeyLookup(17));
        if ((s8) gMemoryCodeChapterRow[0] >= 7) {
            ready = 0;
            noticeBoxLayout(soundObject, (u64) stateSlotKeyLookup(25));
        } else {
            lookupKey = 24;
        loTail:
            ready = 0;
            noticeBoxLayout(soundObject, stateSlotKeyLookup(lookupKey));
        }
        break;
    }
    if (gDataModeScreen.eventScreenPhase == 2) {
        noticeBoxDraw(soundObject);
        return ready;
    }
    if (gDataModeScreen.discCheck == -1 || gDataModeScreen.discCheck == -3 || gDataModeScreen.discCheck == 0) {
        noticeBoxDraw(soundObject);
    }
    return ready;
}

static s32 gSceneSetupDone;

/* Polls the menu pad bits 0x40 and 0x10; either one arms the scene (stateIndex 2, group rows
 * init, sheet gDataModeSheetName) and sets gSceneSetupDone. Returns gSceneSetupDone. */
s32 tuSceneSetupPoll(void) {
    gSceneSetupDone = 0;
    menuPadUpdate();
    menuPadPressedTest(0x20);
    if (menuPadPressedTest(0x40) != 0) {
        DataModeState *armState;
        armState = (&gDataModeScreen);
        armState->stateIndex = 2;
        dataModeRebuild();
        armState->stateIndex = 2;
        armState->frameCallback = dataMenuInit;
        helpLineSetText(gDataModeSheetName);
        helpLineUpdate();
        gSceneSetupDone = 1;
    }
    if (menuPadPressedTest(0x10) != 0) {
        DataModeState *armState;
        armState = (&gDataModeScreen);
        armState->stateIndex = 2;
        dataModeRebuild();
        armState->stateIndex = 2;
        armState->frameCallback = dataMenuInit;
        helpLineSetText(gDataModeSheetName);
        helpLineUpdate();
        gSceneSetupDone = 1;
    }
    return gSceneSetupDone;
}

s32 partyOwnsItem(s32 mode, s32 key);
s32 gameClearedTest();

/*
 * Checks the master flag, then the key ranges 65..74 (type 2) and 49 (type 8); returns 0 when the master flag
 * is clear and 1 otherwise.
 */
s32 dataModeSwimsuitAllowed(void) {
    s32 i;

    if (gameClearedTest() == 0) {
        return 0;
    }
    for (i = 0; i < 10; i++) {
        if (partyOwnsItem(2, i + 65) != 0) {
            break;
        }
    }
    for (i = 0; i <= 0; i++) {
        if (partyOwnsItem(8, i + 49) != 0) {
            break;
        }
    }
    return 1;
}

/* Returns 1 when gameClearedTest is nonzero, otherwise 0. */
s32 masterFlagIsSet(void) {
    return gameClearedTest() != 0;
}

extern unsigned char jpegDecodeStatus[];
s32 xglCdReadQueuedCount();
s32 xglJpegDecode();

/* While the disc check answer is positive and the CD read queue reports 1, decodes the Memory Code picture from the source and destination
 * blocks of the Data mode state; jpegDecodeStatus is 0 while nothing is pending. */
void runJpegDecode(void) {
    DataModeState *screenState = (&gDataModeScreen);
    s32 jpegRequest[8];
    s32 pollStatus;
    s32 jpegSource;

    if (screenState->discCheck <= 0) {
        jpegDecodeStatus[0] = 0;
        return;
    }
    pollStatus = xglCdReadQueuedCount(0);
    if (pollStatus == 1) {
        memset(&jpegRequest[0], 0, 0x20);
        jpegSource = screenState->jpegSource;
        jpegRequest[1] = screenState->jpegDestination;
        jpegRequest[0] = jpegSource;
        xglJpegDecode(&jpegRequest[0]);
        jpegDecodeStatus[0] = pollStatus;
    }
}

extern unsigned char gMemoryCodePicturePath[];
extern unsigned char gMemoryCodePictureNumberText[];

typedef struct {
    long long f_0;
    unsigned short f_8 : 16;
    unsigned char f_A;
} PicturePathRecord;

const char gMemoryCodePictureNumberFormat[8] = "%04d";
const PicturePathRecord gMemoryCodePicturePathPrefix = { 0x6d69636d5c67706aLL, 0x5f67, 0 };
const char gMemoryCodePictureExtension[16] = ".jpg";
extern s32 strcat(s32, s32);

/*
 * Builds the CD path of record recordNumber from the format at "%04d", clears the JPEG buffers and starts
 * the record read that feeds runJpegDecode. Returns the read result, or 0 when no pending count is set.
 */
s32 memoryCodePictureRead(s32 recordNumber) {
    CdFileRequest request;
    DataModeState *screenState;
    PicturePathRecord *record;
    s32 result;
    s32 keyValue;

    result = 0;
    screenState = (&gDataModeScreen);
    if (screenState->discCheck > 0) {
        memset(gMemoryCodePicturePath, 0, 0x80);
        memset(gMemoryCodePictureNumberText, 0, 0xA);
        sprintf(gMemoryCodePictureNumberText, gMemoryCodePictureNumberFormat, recordNumber);
        record = (PicturePathRecord *) gMemoryCodePicturePath;
        record->f_0 = gMemoryCodePicturePathPrefix.f_0;
        keyValue = gMemoryCodePicturePathPrefix.f_8;
        record->f_A = gMemoryCodePicturePathPrefix.f_A;
        record->f_8 = keyValue;
        strcat((s32) gMemoryCodePicturePath, (s32) gMemoryCodePictureNumberText);
        strcat((s32) gMemoryCodePicturePath, (s32) gMemoryCodePictureExtension);
        memset(screenState->jpegSource, 0, 0x9800);
        memset(screenState->jpegDestination, 0, 0x25000);
        jpegDecodeStatus[0] = 0;
        xglCdFileRequestClear(&request);
        request.path = (const char *) gMemoryCodePicturePath;
        request.fileBuffer = screenState->jpegSource;
        request.callback = (void (*)(void *)) runJpegDecode;
        request.callbackParam = (int) screenState;
        result = xglCdReadRecordPrepare(&request);
        xglCdWaitQueueDrain(0, 0, 0);
    }
    return result;
}

void njPlaneInit(void *plane);
void njPlaneSetOffset(void *plane, float x, float y);
void njPlaneSetSize(void *plane, float x, float y);
void njPlaneSetTintWord(void *plane, unsigned long long color);
void njPlaneSubmitGsRecords(void *plane);
s32 njPlaneDrawJpgQuad();
s32 xglDirectQueueLoadImage();
s32 xglFontDrawRightAlignedHalfCell();
extern s32 gMemoryCodePictureImageData[];

/*
 * Draws the JPEG overlay planes: with jpegDecodeStatus set, two planes at the positions of gDataModeLayoutTable; otherwise
 * three planes and a right-aligned half-cell label at their centre.
 */
void memoryCodePictureDraw(void) {
    u8 planes[3][192];
    s32 savedStateMask;
    s32 *positionTable;
    s32 *positionTableB;
    s32 centerX;
    s32 centerY;
    s32 centerKeySlot;

    savedStateMask = xglFontGetStateMask();
    njPlaneInit(planes[0]);
    njPlaneInit(planes[1]);
    njPlaneInit(planes[2]);
    if (((s8 *) &jpegDecodeStatus)[0] != 0) {
        positionTable = gDataModeLayoutTable;
        xglDirectQueueLoadImage(gMemoryCodePictureImageData[0], positionTable[18], positionTable[19]);
        njPlaneSetOffset(planes[0], (float) positionTable[16], (float) positionTable[17]);
        njPlaneSetSize(planes[0], (float) (positionTable[18] + 2), (float) (positionTable[19] + 2));
        njPlaneSetTintWord(planes[0], 0x80000000ULL);
        njPlaneSetOffset(planes[1], (float) (positionTable[16] + 1), (float) (positionTable[17] + 1));
        njPlaneSetSize(planes[1], (float) positionTable[18], (float) positionTable[19]);
        njPlaneSetTintWord(planes[1], 0x80808080ULL);
        njPlaneSubmitGsRecords(planes[0]);
        njPlaneDrawJpgQuad(planes[1], positionTable[18], positionTable[19]);
    } else {
        positionTableB = gDataModeLayoutTable;
        njPlaneSetOffset(planes[0], (float) positionTableB[16], (float) positionTableB[17]);
        njPlaneSetSize(planes[0], (float) positionTableB[18], (float) positionTableB[19]);
        njPlaneSetTintWord(planes[0], 0x80000000ULL);
        njPlaneSetOffset(planes[1], (float) (positionTableB[16] + 2), (float) (positionTableB[17] + 2));
        njPlaneSetSize(planes[1], (float) (positionTableB[18] - 4), (float) (positionTableB[19] - 4));
        njPlaneSetTintWord(planes[1], 0x80562E2DULL);
        njPlaneSetOffset(planes[2], (float) (positionTableB[16] + 4), (float) (positionTableB[17] + 4));
        njPlaneSetSize(planes[2], (float) (positionTableB[18] - 8), (float) (positionTableB[19] - 8));
        njPlaneSetTintWord(planes[2], 0x80000000ULL);
        njPlaneSubmitGsRecords(planes[0]);
        njPlaneSubmitGsRecords(planes[1]);
        njPlaneSubmitGsRecords(planes[2]);
        centerX = (positionTableB[16] + positionTableB[18] / 2) << 4;
        centerY = (positionTableB[17] + positionTableB[19] / 2) << 4;
        fontQueueColorState(0x80562E2D);
        centerKeySlot = stateSlotKeyLookup(9);
        xglFontDrawRightAlignedHalfCell((centerX + 28664) & 0xfff8, (centerY + 29048) & 0xfff8, centerKeySlot, 16);
    }
    fontQueueColorState(savedStateMask);
}

extern unsigned char gDataModeSaveAnswer[];

/* Clears the save answer of the Data mode (stores -1). */
void dataModeSaveAnswerClear(void) {
    gDataModeSaveAnswer[0] = -1;
}

/* Stores answer as the save answer of the Data mode. */
void dataModeSaveAnswerSet(s32 answer) {
    gDataModeSaveAnswer[0] = answer;
}

/* Starts a CD read of path into *recordBuffer with no callback and waits for the queue to drain. */
void cdFileReadWait(void **recordBuffer, const char *path) {
    CdFileRequest request;

    xglCdFileRequestClear(&request);
    request.path = path;
    request.fileBuffer = *recordBuffer;
    request.callback = 0;
    request.channel = 0;
    xglCdReadRecordPrepare(&request);
    xglCdWaitQueueDrain(0, 0, 0);
}

/* Initialized data, in address order. */
s32 gDataModeLayoutTable[20] = {
    16, 47, 16, 47, 16, 72, 213, 72,
    16, 142, 245, 72, 478, 72, 16, 340,
    16, 232, 205, 179
};

unsigned char gMemoryCodePicturePath[128] = { 0 };

unsigned char gMemoryCodePictureNumberText[16] = { 0 };

unsigned char gModelViewerSeenFlags[256] = { 0 };

char gDataModeSheetName[4] = "   ";

/* Uninitialized data, in address order. */
unsigned char stateKeyTableRoot[3653];
static u8 sDataModeStateKeyTail[13352];
static u8 sDataModeUnusedA[1014];
static u8 sDataModeUnusedB[15];
static u8 sDataModeUnusedC[14734];
DataModeState gDataModeScreen;
extern unsigned char gMemoryCodeEventBlockHead[32];

/* .bss/.sbss, autobss: the uninitialized data of this file, in address order. */
static s32 gSceneSetupDone;
/* The decode block, 0x2000 bytes: the code reaches all of it through gMemoryCodeEventBlockSet (MemoryCodeEventBlock fields up to
   +0x1FFC). gMemoryCodeEventBlockHead, gMemoryCodeEventCursor, gMemoryCodeSceneCursor, gMemoryCodeEventPlane, gMemoryCodeScenePlane, gMemoryCodeChapterRow and jpegDecodeStatus are inner
   labels of it (extern above). */
unsigned char gMemoryCodeEventBlockSet[0x2000];
