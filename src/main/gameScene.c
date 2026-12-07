#include "common.h"
#include "main/xgl_font.h"
#include "main/soundCommand.h"
#include "main/sound_driver.h"
#include "main/runtime.h"
#include "main/gameLoop.h"
#include "main/xgl_pad.h"

#include "main/xgl_render.h"
#include "quadword.h"
#include "main/battle_shared.h"
#include "main/partyRoster.h"
#include "main/gameLoopRuntime.h"
#include "main/optionsSceneReturn.h"
#include "main/mcSaveImage.h"
#include "main/mainMenu.h"

typedef long long s64;

/* Record reached through stateBlockGet() + 0x310 in sceneRecordUpdate. */
typedef struct SceneStateRecord {
    s32 unk_00;
    s32 sceneKind;                       /* +0x04: the scene kind set by the resource file (compared with 4) */
    s32 sceneHandle;                      /* +0x08: passed to sceneSlotLoadRequest, tested against 0 */
} SceneStateRecord;

/* The block stateBlockGet returns: its SceneStateRecord sits at +0x310. */
typedef struct RuntimeStateBlock {
    u8 unk_000[0x310];
    SceneStateRecord sceneRecord;
    u8 unk_31C[0x5E4 - 0x31C];
    u8 eventViewerState[1];               /* +0x5E4: passed to eventViewerResetStart */
    u8 unk_5E5[0x830 - 0x5E5];
    u8 *fogBlock;                         /* +0x830: fog parameters, 704 and 720 bytes in */
} RuntimeStateBlock;

typedef struct ActorStatusRecord {
    s32 key;     /* +0x00: passed to RgDispModelFindByActor */
    f32 float04; /* +0x04: compared with 0.0f */
    f32 float08; /* +0x08: compared with 0.0f */
} ActorStatusRecord;

/* Motion block of a slot object, +0x150 of ActorSlotRecord. */
typedef struct ActorMotionRecord {
    u8 unk_00[0x1C];
    f32 unk_1C;                       /* +0x1C: cleared by gameResetSlotAndResume */
    f32 unk_20;                       /* +0x20: cleared by gameResetSlotAndResume */
    u8 unk_24[0x90 - 0x24];
    s16 unk_90;                       /* +0x90: cleared by gameResetSlotAndResume */
    s16 unk_92;                       /* +0x92: cleared by gameResetSlotAndResume */
} ActorMotionRecord;

/* Slot object returned by RgDispModelFindByKey (see the shared slot layout). */
typedef struct ActorSlotRecord {
    s32 slotFlags;                    /* +0x00 */
    u8 unk_04[4];
    s32 flags;                        /* +0x08 */
    u8 unk_0C[0x24 - 0x0C];
    struct XenoActor *actor;          /* +0x24 */
    u8 unk_28[0x50 - 0x28];
    AlignedVector4 vector50;          /* +0x50 */
    u8 unk_60[0x150 - 0x60];
    ActorMotionRecord motion;         /* +0x150 */
    u8 unk_1E4[0x200 - 0x1E4];
    ActorStatusRecord threadStatus;   /* +0x200 */
} ActorSlotRecord;

extern unsigned char PadData[];

/* Typed views of the unsized objects: the extern stays unsized, so the symbols and their addressing are unchanged. */
#define gGameLoopRuntime (*GAME_LOOP_BLOCK)
#define gPadData (*(PadRecord *) PadData)

s32 Vibration_Stop();
s32 xglPacketSetSendMode();
s32 musicQueueReset();
s32 gameRoutineStackPop();
s32 soundCueSnapshotSave();
s32 soundCueResetAtSystemReset();
s32 slotReleaseFixedSlots();
s32 sefResetWorldAndPackages();
s32 cameraActorFalloffReset();
s32 messageSystemShutdown();
s32 XenoActorPoolInitDefault();
s32 njPlaneSetHook();
s32 gameClearRuntimeFlag();
s32 mapUnitTableClear();
s32 xglRenderClearFrame();

/* Clears the loop flags 0x110 and shuts down the per-scene subsystems (battle win state, movie, sound, rumble, actor pool, render frame). */
void gameResetRuntimeState(void) {
    gGameLoopRuntime.loopFlags &= ~0x110;
    sefResetWorldAndPackages();
    slotReleaseFixedSlots();
    njPlaneSetHook(0);
    gameClearRuntimeFlag();
    cameraActorFalloffReset();
    messageSystemShutdown();
    soundCueSnapshotSave();
    musicQueueReset();
    soundCueResetAtSystemReset();
    mapUnitTableClear();
    XenoActorPoolInitDefault();
    Vibration_Stop();
    xglPacketSetSendMode(0);
    xglRenderClearFrame();
    gameRoutineStackPop(0);
}

s32 gameOverScreen();

/* Shuts the task queue down: clears the state twice, then runs gameOverScreen. */
void gameStopTasks(void) {
    gameRoutineStackPop(0);
    gameRoutineStackPop(0);
    gameOverScreen();
}

/* Button masks of the pad halfwords (PadRecord.held/pressed/repeated, SDK bit layout). */
enum PadButton {
    PAD_BUTTON_SELECT = 0x100,
    PAD_BUTTON_START = 0x800,
    PAD_BUTTON_UP = 0x1000,
    PAD_BUTTON_RIGHT = 0x2000,
    PAD_BUTTON_DOWN = 0x4000,
    PAD_BUTTON_LEFT = 0x8000,
    PAD_BUTTON_L1 = 0x4,
    PAD_BUTTON_R1 = 0x8,
    PAD_BUTTON_TRIANGLE = 0x10,
    PAD_BUTTON_CIRCLE = 0x20
};

/* Rows of the debug stage menu (debugStageMenuStep). */
enum DebugMenuRow {
    DEBUG_MENU_ROW_MODE,
    DEBUG_MENU_ROW_NUMBER,
    DEBUG_MENU_ROW_ENTRY,
    DEBUG_MENU_ROW_RESTORE,
    DEBUG_MENU_ROW_LAST = DEBUG_MENU_ROW_RESTORE
};

#define DEBUG_MENU_MODE_LAST 2
#define DEBUG_MENU_NUMBER_MAX 9999
#define DEBUG_MENU_ENTRY_LAST 14

/* Map selection handed from the debug menu to gameStartSelectedMap (same layout as PlaceHalfwordBits.half). */
typedef struct DebugSelection {
    s16 mapId;
    s16 rosterId;
} DebugSelection;

void debugStageMenuStep(DebugSelection *selection);
s32 gameRoutineReplace();

/* Sets the pad repeat for every port, clears the frame and runs the debug stage menu (debugStageMenuStep) as the next step. */
void gameEnterPadRepeatState(void) {
    xglPadSetRepeat(-1, 0xF00C, 5, 1);
    xglRenderClearFrame();
    gameRoutineReplace(debugStageMenuStep, 1);
}

/* One row of the debug stage menu table gDebugMenuEntries. */
typedef struct DebugMenuEntry {
    s16 id;
    s16 unk_02;
    char *name;
} DebugMenuEntry;

extern unsigned char gDebugMenuBlock[];

extern s32 gDebugMenuRow;
extern s32 gDebugMenuMode;
extern s32 gDebugMenuNumber;
extern s32 gDebugMenuEntryIndex;

extern char *gDebugMenuModeNames[];
void gameResetRuntimeState(void);
void gameEnterPadRepeatState(void);

typedef union PlaceHalfwordBits {
    s64 all;
    struct {
        u16 held;
        s16 pressed;
    } half;
} PlaceHalfwordBits;

/* Kept apart: the union view of the place word (resetCombo, +0x08) decides the emitted halfword stores. */
typedef struct GameLoopPlaceBitsView {
    u8 unk_00[8];
    PlaceHalfwordBits placeBits;
} GameLoopPlaceBitsView;

#define gGameLoopPlaceBits (*(GameLoopPlaceBitsView *) gGameLoopRuntimeStorage)

void gameStartSelectedMap(PlaceHalfwordBits *placeBits);
void gameRoutineStackPush();
s32 saveScreenRun();
s32 sprintf();

/* Debug stage menu: four rows (mode, map number, table entry, restore). Circle on the number row hands the map to gameStartSelectedMap. */
void debugStageMenuStep(DebugSelection *selection) {
    extern DebugMenuEntry gDebugMenuEntries[];
    char title[64];
    s32 held = gPadData.held | gPadData.directionHeld;
    s32 pressed = gPadData.pressed | gPadData.directionPressed;
    s32 repeated = gPadData.repeated | gPadData.directionRepeated;
    if ((held & PAD_BUTTON_SELECT) && (pressed & PAD_BUTTON_START)) {
        gameRoutineReplace(gameResetRuntimeState, 0);
        return;
    }
    if (pressed & PAD_BUTTON_UP) {
        gDebugMenuRow = gDebugMenuRow > 0 ? --gDebugMenuRow : DEBUG_MENU_ROW_LAST;
    }
    if (pressed & PAD_BUTTON_DOWN) {
        gDebugMenuRow = gDebugMenuRow < DEBUG_MENU_ROW_LAST ? ++gDebugMenuRow : 0;
    }
    switch (gDebugMenuRow) {
    case DEBUG_MENU_ROW_MODE:
        if (repeated & PAD_BUTTON_LEFT) {
            gDebugMenuMode = gDebugMenuMode > 0 ? --gDebugMenuMode : DEBUG_MENU_MODE_LAST;
        }
        if (repeated & PAD_BUTTON_RIGHT) {
            gDebugMenuMode = gDebugMenuMode < DEBUG_MENU_MODE_LAST ? ++gDebugMenuMode : 0;
        }
        *(s32 *) gDebugMenuBlock = gDebugMenuMode;
        break;
    case DEBUG_MENU_ROW_NUMBER:
        if (repeated & PAD_BUTTON_LEFT) {
            gDebugMenuNumber = gDebugMenuNumber > 0 ? --gDebugMenuNumber : DEBUG_MENU_NUMBER_MAX;
        }
        if (repeated & PAD_BUTTON_RIGHT) {
            gDebugMenuNumber = gDebugMenuNumber < DEBUG_MENU_NUMBER_MAX ? ++gDebugMenuNumber : 0;
        }
        if (repeated & PAD_BUTTON_L1) {
            gDebugMenuNumber = gDebugMenuNumber >= 100 ? gDebugMenuNumber - 100 : gDebugMenuNumber + 9900;
        }
        if (repeated & PAD_BUTTON_R1) {
            gDebugMenuNumber = gDebugMenuNumber < 9899 ? gDebugMenuNumber + 100 : gDebugMenuNumber - 9900;
        }
        if (pressed & PAD_BUTTON_CIRCLE) {
            if (gDebugMenuNumber) {
                selection->mapId = gDebugMenuNumber;
                selection->rosterId = gDebugMenuEntries[gDebugMenuEntryIndex].id;
                gameRoutineReplace(gameEnterPadRepeatState, 0);
                gameRoutineStackPush(gameStartSelectedMap, 0);
            }
        }
        break;
    case DEBUG_MENU_ROW_ENTRY:
        if (repeated & PAD_BUTTON_LEFT) {
            gDebugMenuEntryIndex = gDebugMenuEntryIndex > 0 ? --gDebugMenuEntryIndex : DEBUG_MENU_ENTRY_LAST;
        }
        if (repeated & PAD_BUTTON_RIGHT) {
            gDebugMenuEntryIndex = gDebugMenuEntryIndex < DEBUG_MENU_ENTRY_LAST ? ++gDebugMenuEntryIndex : 0;
        }
        break;
    case DEBUG_MENU_ROW_RESTORE:
        if (pressed & PAD_BUTTON_CIRCLE) {
            if (saveScreenRun(1)) {
                stateRestore(&gSaveImage.savedState);
                gDebugMenuNumber = gSaveImage.savedState.saveTag;
            }
        }
        break;
    }
    sprintf(title, "\022\010\010Compiled on %s %s", "Jul 12 2006", "13:22:53");
    xglFontDebugPrintf(16, 16, title);
    xglFontDebugPrintf(16, 32, "Map :%s", gDebugMenuModeNames[gDebugMenuMode]);
    xglFontDebugPrintf(16, 42, "No. :%4d", gDebugMenuNumber);
    xglFontDebugPrintf(16, 52, "MDL :%s", gDebugMenuEntries[gDebugMenuEntryIndex].name);
    ((void (*)()) xglFontDebugPrintf)(16, 62, "MCLOAD");
    xglFontDebugPrintf(8, gDebugMenuRow * 10 + 32, ">");
}

void gameLoadMapStep(s16 *out);

/* Applies a map selection: stores its map id, resets the party for the chosen roster id (1..10 and 13..16 are the others) and continues in gameLoadMapStep. */
void gameStartSelectedMap(PlaceHalfwordBits *placeBits) {
    s32 memberIndex;
    s32 pressed;
    u16 held;

    held = placeBits->half.held;
    gGameLoopPlaceBits.placeBits.half.held = held;
    gGameLoopPlaceBits.placeBits.half.pressed = -1;
    pressed = placeBits->half.pressed;
    if (pressed >= 0) {
        gGameLoopRuntime.cursorEntryId = pressed;
        memberIndex = 0;
        battleRosterPairReset();
        battleRosterEntryIdAdd(pressed);
        do {
            if (memberIndex + 1 != pressed) {
                battleRosterEntryIdAdd(memberIndex + 1);
            }
            memberIndex++;
        } while (memberIndex < 10);
        memberIndex = 0;
        do {
            if (memberIndex + 13 != pressed) {
                battleRosterEntryIdAdd(memberIndex + 13);
            }
            memberIndex++;
        } while (memberIndex < 4);
        if (pressed < 13) {
            battleCurrentRosterIndexSet(0);
            battleRosterCursorSet(0, 0);
        } else {
            battleCurrentRosterIndexSet(1);
            battleRosterCursorSet(0, 1);
        }
    }
    xglPadSetDefaults();
    gameRoutineReplace(gameLoadMapStep, 0);
}

typedef struct GameLoopPlaceHalves {
    u8 unk_00[8];
    s16 placeHalves[4];
} GameLoopPlaceHalves;

#define gGameLoopPlaceHalves (*(GameLoopPlaceHalves *) gGameLoopRuntimeStorage)

s32 databaseFlagsClear();

/* Starts map 7000 with the default roster, clears the script tables and continues in gameLoadMapStep. */
void gameStartDefaultMap(void) {
    gGameLoopRuntime.unk_1C4 = 0;
    gGameLoopPlaceHalves.placeHalves[0] = 7000;
    gGameLoopPlaceHalves.placeHalves[1] = -1;
    battleRosterPairReset();
    battleCurrentRosterIndexSet(0);
    battleRosterEntryIdAdd(1);
    battleRosterEntryIdAdd(8);
    battleRosterEntryIdAdd(7);
    battleRosterCursorSet(0, 0);
    databaseFlagsClear();
    gameRoutineReplace(gameLoadMapStep, 0);
}

/* Kept apart: the bitfield halves at +0x08 and the float position at +0x18 of the game loop runtime. */
typedef struct GameLoopPlacementView {
    s32 loopFlags;                    /* +0x00 */
    u8 unk_04[4];
    s32 mapId : 16;                   /* +0x08 */
    s32 subMapId : 16;                /* +0x0A */
    u8 unk_0C[8];
    u8 colorRed;                      /* +0x14 */
    u8 colorGreen;
    u8 colorBlue;
    u8 colorAlpha;
    f32 positionX;                    /* +0x18 */
    f32 positionY;
    f32 positionZ;
    f32 positionW;
    u8 unk_28[0x1c4 - 0x28];
    s32 unk_1C4;                      /* +0x1C4 */
    u8 unk_1C8[0x100];
} GameLoopPlacementView;

#define gGameLoopPlacement (*(GameLoopPlacementView *) gGameLoopRuntimeStorage)

/* Starts the saved placement: copies the saved state's id and position into the runtime block and restores its
   state. */
void gameStartSavedPlacement() {
    StateSaveImage *placement = &gSaveImage.savedState;
    /* The low half of saveTag as a u16: plain placement->saveTag (also with a (u16) cast) schedules the first position
     * store ahead of the two id stores. */
    gGameLoopPlacement.mapId = *(u16 *) &placement->saveTag;
    gGameLoopPlacement.subMapId = -1;
    gGameLoopPlacement.unk_1C4 = 0;
    gGameLoopPlacement.positionX = placement->positionX;
    gGameLoopPlacement.positionY = placement->positionY;
    gGameLoopPlacement.positionZ = placement->positionZ;
    gGameLoopPlacement.positionW = placement->positionW;
    gGameLoopPlacement.loopFlags |= 0x800000;
    stateRestore(placement);
    xglMcImageUnpack();
    if (bitmapTestBit(0xc7)) {
        gGameLoopPlacement.loopFlags |= 0x8000000;
    }
    if (gGameLoopPlacement.mapId == 0x1db0) {
        gGameLoopPlacement.mapId = 0x5a0;
        gGameLoopPlacement.positionX = 8.2f;
        gGameLoopPlacement.positionY = 1.2f;
        gGameLoopPlacement.positionZ = 4.31f;
        gGameLoopPlacement.positionW = 0;
        storyProgressSet(0x16e);
    }
    gameRoutineReplace(gameLoadMapStep, 0);
}

extern u16 gReplayRequest[];

/* Starts the map requested through gReplayRequest (map id and two flag bits), restores the saved state and continues in gameLoadMapStep. */
void gameStartRequestedMap(void) {
    u16 *mapRequest = gReplayRequest;
    s32 requestBits;

    gGameLoopPlaceHalves.placeHalves[1] = -1;
    gGameLoopPlaceHalves.placeHalves[0] = mapRequest[1];
    gGameLoopRuntime.unk_1C4 = 0;
    stateRestore(&gSaveImage.savedState);
    xglMcImageUnpack();
    battleRosterPairReset();
    battleCurrentRosterIndexSet(0);
    battleRosterEntryIdAdd(1);
    battleRosterCursorSet(0, 0);
    requestBits = mapRequest[0];

    if (requestBits & 1) {
        gGameLoopRuntime.loopFlags |= 0x01000000;
    }
    if (requestBits & 2) {
        gGameLoopRuntime.loopFlags |= 0x02000000;
    }
    gameRoutineReplace(gameLoadMapStep, 0);
}


const char gDebugValueFormat[24] = "NO MAP [%4d]";

/* Prints the value at the debug position; start or circle returns to the loop. */
void debugPrintValue(s16 *printedValue) {
    xglFontDebugPrintf(8, 0x20, gDebugValueFormat, *printedValue);
    if (gPadData.pressed & (PAD_BUTTON_START | PAD_BUTTON_CIRCLE)) {
        gameRoutineStackPop(0);
    }
}

void intermissionScreenRun();
s32 gameIdFileLoad();
void gameWaitSceneLoad(void);

/* Prepares the next scene load: sets the wait counters to 15, stops rumble, loads the requested map and falls back to the value printer when the load fails. */
void gameLoadMapStep(s16 *mapIdOut) {
    gameRoutineReplace(gameWaitSceneLoad, 0);
    xglClockSampleDayTime();
    intermissionScreenRun();
    gGameLoopRuntime.frameCountdown = 15;
    gGameLoopRuntime.waitFrames = 15;
    gGameLoopRuntime.scaleObject = 0;
    Vibration_Stop();
    mapUnitTableClear();
    if (gameIdFileLoad(gGameLoopPlaceHalves.placeHalves[0], 0) == 0) {
        *mapIdOut = gGameLoopPlaceHalves.placeHalves[0];
        gameRoutineReplace(debugPrintValue, 0);
    }
    gGameLoopRuntime.displayFlags = 0;
}

/* Kept apart: the unsigned sceneKind field type decides the emitted compare (sltiu). */
typedef struct UnsignedSceneStateRecord {
    s32 unk_00;
    u32 sceneKind;
} UnsignedSceneStateRecord;

typedef struct UnsignedRuntimeStateBlock {
    u8 unk_000[8];
    UnsignedSceneStateRecord runtimeRecord;   /* +0x08: its sceneKind (+0x0C) is the runtime scene state */
    u8 unk_010[0x310 - 0x10];
    UnsignedSceneStateRecord sceneRecord;
} UnsignedRuntimeStateBlock;

void gameSetupSceneMemory(void);
s32 xglCdReadQueuedCount();
RuntimeStateBlock *stateBlockGet();
void musicQueueClear();
void stateBlockCommit();

/* Waits for the load, sets loop flag 0x20000000 from the scene transition and commits the state block. */
void gameWaitSceneLoad(void) {
    UnsignedRuntimeStateBlock *sceneStateBlock;
    UnsignedSceneStateRecord *sceneRecord;
    UnsignedSceneStateRecord *runtimeSceneRecord;
    u32 sceneKind;

    sceneStateBlock = ((UnsignedRuntimeStateBlock * (*) ()) stateBlockGet)();
    runtimeSceneRecord = &sceneStateBlock->runtimeRecord;
    sceneRecord = &sceneStateBlock->sceneRecord;
    if (xglCdReadQueuedCount(2) != 0) {
        return;
    }
    sceneKind = sceneRecord->sceneKind;
    gGameLoopRuntime.loopFlags &= ~0x20000000;
    switch (sceneKind) {
    case 0:
    case 1:
    case 3:
        switch (runtimeSceneRecord->sceneKind) {
        case 4:
        case 5:
        case 6:
            gGameLoopRuntime.loopFlags |= 0x20000000;
            musicQueueFadeStop(8);
            break;
        }
        break;
    case 4:
    case 5:
        musicQueueClear();
        gGameLoopRuntime.musicKey = 0;
        break;
    }
    if (runtimeSceneRecord->sceneKind == 2) {
        gGameLoopRuntime.musicKey = 0;
    }
    stateBlockCommit();
    gameRoutineReplace(gameSetupSceneMemory, 1);
}

void gameInitSceneSubsystems(void);
void poolReleaseNonMatching();
void memoryBanksReset();
void memoryBanksReserve();
void stateBlockSetHead();
void sceneSlotIdsClear();
void sbPlaceScriptLoad();
s32 sceneSlotLoadRequest();

/* Sets up the memory banks for the scene kind in the state block, then starts its scene handle (sceneSlotLoadRequest). */
void gameSetupSceneMemory(void) {
    SceneStateRecord *scene;

    scene = &stateBlockGet()->sceneRecord;
    gGameLoopRuntime.loopFlags = (gGameLoopRuntime.loopFlags & 0x3FF00000) | 3;
    poolReleaseNonMatching(1, 0xCF000000, 0xFF000000);
    memoryBanksReset(240);
    memoryBanksReserve(1);
    switch (scene->sceneKind) {
    default:
    case 0:
        gGameLoopRuntime.loopFlags &= ~1;
        memoryBanksReset(12);
        memoryBanksReserve(2);
        break;
    case 1:
        gGameLoopRuntime.loopFlags = (gGameLoopRuntime.loopFlags & ~1) | 0x20;
        memoryBanksReserve(14);
        break;
    case 2:
        memoryBanksReset(8);
        memoryBanksReserve(6);
        musicQueueClear();
        break;
    case 3:
        memoryBanksReset(12);
        memoryBanksReserve(2);
        break;
    case 4:
        memoryBanksReset(12);
        memoryBanksReserve(2);
        sceneSlotIdsClear(1);
        soundCueSnapshotSave();
        break;
    case 5:
        memoryBanksReset(8);
        memoryBanksReserve(6);
        sceneSlotIdsClear(1);
        soundCueSnapshotSave();
        break;
    case 6:
        memoryBanksReset(12);
        memoryBanksReserve(2);
        sceneSlotIdsClear(1);
        soundCueSnapshotSave();
        break;
    }
    if (scene->sceneHandle != 0) {
        gGameLoopRuntime.loopFlags &= ~2;
        stateBlockSetHead(gGameLoopRuntime.unk_1C4);
        sceneSlotLoadRequest(scene->sceneHandle, 0, 0);
    }
    sbPlaceScriptLoad((s16) gGameLoopRuntime.placeWord, 0);
    gameRoutineReplace(gameInitSceneSubsystems, 1);
}

void sceneRecordUpdate(void);
void studioCameraInit();
void studioMainCameraSetup();
void xglCullingMapClear();
void tiGlobalCollClearHandle();
void sefResetWorldAndFiles();
void elevatorTableReset();
void slotMemoryLayoutInit();
void battleRosterCacheRefresh();
void gameLoopRebuildQueue();
s32 characterInfoHasFlag800();
void residentFileRequest();
void menuAtlasLoadForStoryProgress();
void partyResourcesRequest();
s32 sefSetSceneMode();

/* Initializes the scene subsystems (camera, culling map, actor pool, map flags) and clears the runtime handles. */
void gameInitSceneSubsystems(void) {
    SceneStateRecord *sceneRecord;
    RuntimeStateBlock *sceneStateBlock;

    sceneStateBlock = stateBlockGet();
    sceneRecord = &sceneStateBlock->sceneRecord;
    studioCameraInit();
    studioMainCameraSetup();
    xglCullingMapClear();
    Vibration_Stop();
    XenoActorPoolInitDefault();
    tiGlobalCollClearHandle();
    sefResetWorldAndFiles();
    sefSetSceneMode(1);
    elevatorTableReset();
    slotMemoryLayoutInit(20);
    battleRosterCacheRefresh();
    gameLoopRebuildQueue();
    gGameLoopRuntime.nextPlaceNumber = 0;
    gGameLoopRuntime.nextEntryMarker = -1;
    gGameLoopRuntime.effectHandle = 0;
    gGameLoopRuntime.activeHandle = 0;
    gGameLoopRuntime.pendingHandle = 0;
    gGameLoopRuntime.scale16C =
        characterInfoHasFlag800(gGameLoopRuntime.cursorEntryId) ? 5.0f : 1.0f;
    gGameLoopRuntime.trapCount = 0;
    memset(gGameLoopRuntime.scriptParamSlots, 0, sizeof(gGameLoopRuntime.scriptParamSlots));
    residentFileRequest();
    menuAtlasLoadForStoryProgress(0);
    if (sceneRecord->sceneKind != 4) {
        partyResourcesRequest();
    }
    gameRoutineReplace(sceneRecordUpdate, 0);
}

s32 GameSynopsisCrossfadeWait();
s32 xglRenderLockClear();
s32 xglCdWaitQueueDrain();
s32 sceneListSubmitKeys();
s32 gameLoopLoadStreams();
s32 streamInstallPoll();
s32 gameLoopLoadFirstStream();
void gameSetupSceneNatives(void);
void gameAbortSceneShutdown(void);
s32 slotLoadedId();
s32 stateBlockReset();
s32 slotZeroLoadDecode();
s32 stageSetup();
s32 soundCueReset();

/* Per-frame scene update: resets the state block, runs the streams and picks the next step by the loop flags. */
void sceneRecordUpdate(void) {
    SceneStateRecord *sceneRecord;
    RuntimeStateBlock *sceneBlock;

    sceneRecord = &stateBlockGet()->sceneRecord;
    if (slotLoadedId(0) == 0) {
        return;
    }
    stateBlockReset();
    if (!(gGameLoopRuntime.loopFlags & 2)) {
        slotZeroLoadDecode();
        stageSetup();
    }
    gameLoopLoadStreams();
    if (sceneRecord->sceneKind != 4) {
        sceneBlock = stateBlockGet();
        sceneListSubmitKeys(&sceneBlock->sceneRecord);
    }
    xglCdWaitQueueDrain(0, 1, 0);
    soundCueReset();
    streamInstallPoll(1);
    gameLoopLoadFirstStream(0);
    GameSynopsisCrossfadeWait();
    if (gGameLoopRuntime.loopFlags & 0x04000000) {
        gameRoutineReplace(gameAbortSceneShutdown, 0);
        return;
    }
    xglClockShiftStartTime();
    if (!(gGameLoopRuntime.loopFlags & 0x10000000)) {
        xglRenderClearFrame();
    }
    xglRenderLockClear();
    gameRoutineReplace(gameSetupSceneNatives, 0);
}

typedef struct BcfState {
    s32 flags;
    u8 unk_04[0x6];
    s16 unk_0A;
    u8 unk_0C[0xC];
    f32 posX;
    f32 posY;
    f32 posZ;
    f32 unk_24;
    u8 unk_28[0x100 - 0x28];
    void *camera;
    u8 unk_104[0x1E8 - 0x104];
    f32 shadowPlaneNear;
    f32 shadowPlaneFar;
} BcfState;

#define gBcfState (*(BcfState *) gGameLoopRuntimeStorage)

s32 musicQueueCountGet();
void xevSetMode(s32 driveStatus);
void eventViewerResetStart();
s32 eventViewerCdPoll();
void sbNativeOwnersInit();
void cameraInitModule();
void cameraInit();
void messageSystemInit();
void sbRegisterIdNatives();
void enepcRegisterNatives();
void addDefaultNativeOwner();
void scriptRegisterNatives();
void sbNativeOwnersRegister();
void batNativesRegister();
void sbRegisterNativeOwner();
ActorSlotRecord *playerSlotCreate();
f32 mapUnitSetPosition();
void mapUnitSetRotation();
f32 markerPositionGet();
void cameraSetCurrent();
void fieldAiSetPlayerActor();
void gameStartSbImageClearColor(void);
void gameStartSbImage(void);

#define ZERO_VECTOR(v) __asm__("sqc2 $vf0, 0(%0)" : : "r"(v) : "memory")

/* Registers the natives and the camera of the new scene and picks the next step by the scene state (6 starts gameStartSbImageClearColor). */
void gameSetupSceneNatives(void) {
    RuntimeStateBlock *sceneStateBlock;
    SceneStateRecord *sceneRecord;
    ActorSlotRecord *sceneSlot;
    f32 gCameraFalloffFractions[4];
    f32 zoom;

    sceneStateBlock = stateBlockGet();
    sceneRecord = &sceneStateBlock->sceneRecord;
    if (gBcfState.flags & 0x20000000) {
        if (musicQueueCountGet() != 0) {
            return;
        }
        if (soundSlotSetVolume(0, 0, -1) != 0) {
            return;
        }
    }
    if (sceneRecord->sceneKind == 4) {
        xevSetMode(1);
        eventViewerResetStart(sceneStateBlock->eventViewerState);
        eventViewerCdPoll();
    }
    sbNativeOwnersInit();
    cameraInitModule();
    cameraInit();
    messageSystemInit();
    sbRegisterIdNatives();
    enepcRegisterNatives();
    addDefaultNativeOwner();
    scriptRegisterNatives();
    sbNativeOwnersRegister();
    batNativesRegister();
    sbRegisterNativeOwner();
    sceneSlot = playerSlotCreate();
    if (sceneSlot != 0) {
        gBcfState.camera = sceneSlot;
        if (gBcfState.flags & 0x800000) {
            ZERO_VECTOR(gCameraFalloffFractions);
            gCameraFalloffFractions[0] = gBcfState.posX;
            gCameraFalloffFractions[1] = gBcfState.posY;
            gCameraFalloffFractions[2] = gBcfState.posZ;
            mapUnitSetPosition(sceneSlot, gCameraFalloffFractions);
            ZERO_VECTOR(gCameraFalloffFractions);
            gCameraFalloffFractions[1] = gBcfState.unk_24;
            mapUnitSetRotation(sceneSlot, gCameraFalloffFractions);
        } else {
            ZERO_VECTOR(gCameraFalloffFractions);
            zoom = markerPositionGet(gCameraFalloffFractions, gBcfState.unk_0A) * 0.0015339807f;
            mapUnitSetPosition(sceneSlot, gCameraFalloffFractions);
            ZERO_VECTOR(gCameraFalloffFractions);
            gCameraFalloffFractions[1] = zoom;
            mapUnitSetRotation(sceneSlot, gCameraFalloffFractions);
        }
        cameraSetCurrent(sceneSlot->actor);
        fieldAiSetPlayerActor((s32) sceneSlot->actor);
        gBcfState.shadowPlaneNear = 2.0f;
        gBcfState.shadowPlaneFar = -2.0f;
        if (sceneSlot->slotFlags & 0x100) {
            gBcfState.shadowPlaneNear = 10.0f;
            gBcfState.shadowPlaneFar = -10.0f;
        }
    }
    if (sceneRecord->sceneKind == 6) {
        gameRoutineReplace(gameStartSbImageClearColor, 0);
    } else {
        gameRoutineReplace(gameStartSbImage, 0);
    }
}

void gameSendSceneColor(void);
s32 sbLoadedFileGet();
s32 sbNativeBufferGet();
s32 sbImageLinkImports();
s32 slotTransitionFramesLeft();
s32 sbStartImage();

/* Starts the script image of the current native owner, then clears the color bytes in gameSendSceneColor. */
void gameStartSbImage(void) {
    s32 imageId;

    if ((gGameLoopRuntime.loopFlags & 0x10000000) || (slotTransitionFramesLeft() == 0)) {
        slotReleaseFixedSlots();
        if (sbLoadedFileGet(0) != 0) {
            imageId = sbNativeBufferGet(0);
            gGameLoopRuntime.loopFlags |= 0x10;
            sbImageLinkImports(imageId);
            sbStartImage(imageId);
        }
        gameRoutineReplace(gameSendSceneColor, 0);
    }
}

extern s32 gScratchpadColorCommand[];
void gameStartPlaceMusic(void);
void filterPrevFadeAwayStart(s32 *sendParams);

/* Sends the stored color to the scratchpad, clears it with the environment color and enters gameStartPlaceMusic (which starts the music of the place). */
void gameSendSceneColor(void) {
    s32 *commandBlock;

    if (!(gGameLoopRuntime.loopFlags & 0x10000000)) {
        commandBlock = (s32 *) gScratchpadColorCommand;
        commandBlock[1] = gGameLoopRuntime.colorRed;
        commandBlock[2] = gGameLoopRuntime.colorGreen;
        commandBlock[3] = gGameLoopRuntime.colorBlue;
        filterPrevFadeAwayStart(commandBlock);
    }
    gGameLoopRuntime.colorBlue = 0;
    gGameLoopRuntime.colorGreen = 0;
    gGameLoopRuntime.colorRed = 0;
    gEnvFlags.color.red = gEnvFlags.color.green = gEnvFlags.color.blue = 0;
    gGameLoopRuntime.loopFlags = (gGameLoopRuntime.loopFlags & 0xFF3FFFFF) | 0x100;
    gameRoutineReplace(gameStartPlaceMusic, 0);
}

s32 poolBlockWalkReport();
void gameMainPlayStep();
s32 sbBattleScriptLoad();

/* Re-applies the music of the place and the handles; the place pair 0xDAC (current) / 0xDB6 (previous) clears the pad directions and buttons. */
void gameStartPlaceMusic(void) {
    poolBlockWalkReport();
    if (gGameLoopRuntime.loopFlags & 0x20000000) {
        musicQueuePlay(gGameLoopRuntime.musicKey, -1, 8, 0x20);
    } else {
        musicQueuePlay(gGameLoopRuntime.musicKey, -1, 0, 0x20);
    }
    if (gGameLoopRuntime.pendingHandle != 0) {
        sbBattleScriptLoad(gGameLoopRuntime.pendingHandle, 1);
    }
    if (gGameLoopRuntime.activeHandle != 0) {
        sceneSlotLoadRequest(gGameLoopRuntime.activeHandle, 1, 1);
    }
    if ((gGameLoopRuntime.placeWord & ((0xFFFFLL << 0x20) | 0xFFFF)) == ((0xDB6LL << 0x20) | 0xDAC)) {
        gPadData.leftY = 0;
        gPadData.leftX = 0;
        gPadData.position[3] = 0;
        gPadData.position[2] = 0;
        gPadData.held = 0;
    }
    gameRoutineReplace(gameMainPlayStep, 0);
}

/* Variant of gameStartSbImage plus the color clear, entered from gameSetupSceneNatives when the scene state is 6. */
void gameStartSbImageClearColor(void) {
    s32 imageId;

    if (xglCdReadQueuedCount(0) == 0 && slotTransitionFramesLeft() == 0) {
        ((void (*)()) slotReleaseFixedSlots)();
        gGameLoopRuntime.colorBlue = 0;
        gGameLoopRuntime.colorGreen = 0;
        gGameLoopRuntime.colorRed = 0;
        gEnvFlags.color.blue = 0;
        gEnvFlags.color.green = 0;
        gEnvFlags.color.red = 0;
        gGameLoopRuntime.loopFlags = (gGameLoopRuntime.loopFlags & 0xFF3FFFFF) | 0x100;
        poolBlockWalkReport();
        gameRoutineReplace(gameMainPlayStep, 0);
        if (sbLoadedFileGet(0) != 0) {
            imageId = sbNativeBufferGet(0);
            sbImageLinkImports(imageId);
            ((void (*)()) sbStartImage)(imageId);
            gGameLoopRuntime.loopFlags |= 0x10;
        }
    }
}

/* Filler enum: only its alias set matters, the flag bits are tested as plain masks. */
enum SlotEnumWord {
    SLOT_ENUM_NONE,
    SLOT_ENUM_WIDTH = 0x7fffffff
};

/* Kept apart from ActorSlotRecord: the enum flag words decide the emitted order. */
typedef struct SlotEnumView {
    enum SlotEnumWord flags;         /* +0x00 */
    s32 unk_04;
    s32 unk_08;
    enum SlotEnumWord flagsC;        /* +0x0C */
    u8 unk_10[0x154 - 0x10];
    s32 unk_154;                      /* +0x154: copied into BattleRequest.unk_00 */
    s32 controllerMode;               /* +0x158: controller mode of the slot, the Triangle menu opens only at 0 */
} SlotEnumView;

extern const s32 gMainPlayTriangleParams[];
s32 padStartAndSoftResetHeld();
s32 playerEnemyContact();
s32 MMathRandomNext();
void njPlaneSetRange();
void warningEffectUpdate();
void cameraCaptureOrRestoreSlots();
void soundDriverSetOutputMode();
void soundSlotSetLevelIfStill();
void filterCrossFadeStart();
void gamePartySwitchStart(AlignedVector4 *savedVector);
void jumpPointPreload();
void playerExitTriangleCheck();
void gameRequestContactBattle(void);
void gameRequestScriptedBattle();

/* Kept: the inline helper decides how the flag test is scheduled. */
static inline s32 gameLoopPlaneFlagSet() {
    return gGameLoopRuntime.loopFlags & 0x20;
}

void *RgDispModelFindByKey();

/* Parameters (0x14, 1) of the filterCrossFadeStart call on the triangle path of gameMainPlayStep. */
const s32 gMainPlayTriangleParams[2] = { 0x14, 0x01 };

/* Main play step of the scene loop: updates the plane hook, handles the triangle button (camera, sound and wait frames) and the pending requests that switch to other steps. */
void gameMainPlayStep() {
    SlotEnumView *actorSlot = (SlotEnumView *) RgDispModelFindByKey(0);
    u16 pressedButtons = gPadData.pressed;
    s32 planeHookActive;
    if (padStartAndSoftResetHeld()) {
        gameAbortRequest();
    }
    MMathRandomNext();
    planeHookActive = gameLoopPlaneFlagSet() != 0;
    if (actorSlot && !(actorSlot->flags & 0x400000)) {
        planeHookActive = 0;
    }
    if (planeHookActive) {
        njPlaneSetRange(itemCountGet(0, 0x38), gGameLoopRuntime.trapCount == 0);
    }
    njPlaneSetHook(planeHookActive);
    warningEffectUpdate();
    if (gGameLoopRuntime.loopFlags & 0x4000000) {
        gameRoutineReplace(gameAbortSceneShutdown, 0);
        return;
    }
    if (gGameLoopRuntime.loopFlags & 0x10000) {
        gGameLoopRuntime.loopFlags |= 0x80000000;
        gameRoutineStackPush(gameRequestScriptedBattle, 0);
        return;
    }
    if (gGameLoopRuntime.loopFlags & 1) {
        return;
    }
    if (!actorSlot) {
        return;
    }
    if (!(gGameLoopRuntime.loopFlags & 0x4800) && (actorSlot->flags & 0x400000) && !actorSlot->controllerMode) {
        if (pressedButtons & PAD_BUTTON_TRIANGLE) {
            cameraCaptureOrRestoreSlots(1);
            soundDriverSetOutputMode(1);
            soundSlotSetLevelIfStill(1, 1);
            mainMenuRun(((s32) actorSlot->flags >> 8) & 1);
            cameraCaptureOrRestoreSlots(0);
            soundDriverSetOutputMode(0);
            soundSlotSetLevelIfStill(1, 0);
            gGameLoopRuntime.waitFrames = 5;
            actorSlot->flagsC &= 0xfff2ffff;
        }
        if (gGameLoopRuntime.waitFrames > 0) {
            gGameLoopRuntime.waitFrames--;
        } else if (actorSlot->flags & 0x10000000) {
            if (battleCurrentRosterCursorAdvance()) {
                filterCrossFadeStart(gMainPlayTriangleParams);
                gGameLoopRuntime.loopFlags |= 8;
                actorSlot->flags &= 0xefbfffff;
                gameRoutineStackPush(gamePartySwitchStart, 0);
                return;
            }
        }
    }
    jumpPointPreload();
    playerExitTriangleCheck();
    if (playerEnemyContact()) {
        gGameLoopRuntime.loopFlags |= 0x80000000;
        gameRoutineStackPush(gameRequestContactBattle, 0);
        return;
    }
}

void gamePartySwitchWait(AlignedVector4 *restoredVector);
extern const s32 gSlotVectorSaveParams[];

/* Parameters (5, 0, 0, 0, 0x80, 0) of the filterPrevFadeAwayStart call in gamePartySwitchStart. */
const s32 gSlotVectorSaveParams[6] = { 5, 0, 0, 0, 0x80, 0 };

/* Copies the current slot's vector at +0x50 into savedVector, runs partyResourcesUpdate under loop flag 0x40000000 and waits in gamePartySwitchWait. */
void gamePartySwitchStart(AlignedVector4 *savedVector) {
    ActorSlotRecord *actorSlot;
    AlignedVector4 *slotVector;

    actorSlot = (ActorSlotRecord *) RgDispModelFindByKey(0);
    slotVector = &actorSlot->vector50;
    __asm__ __volatile__("lq $8, 0(%2)\n"
                         "sq $8, 0(%1)\n"
                         : "=m"(*savedVector)
                         : "r"(savedVector), "r"(slotVector)
                         : "$8", "memory");
    gGameLoopRuntime.loopFlags |= 0x40000000;
    partyResourcesUpdate();
    gGameLoopRuntime.loopFlags &= 0xBFFFFFFF;
    filterPrevFadeAwayStart((s32 *) gSlotVectorSaveParams);
    gameRoutineReplace(gamePartySwitchWait, 0);
}

/* Writes source back into the current slot's vector at +0x50 when the wait ends and sets its flag 0x400000. */
void gamePartySwitchWait(AlignedVector4 *restoredVector) {
    ActorSlotRecord *actorSlot;
    AlignedVector4 *slotVector;

    if (slotTransitionFramesLeft(restoredVector) == 0) {
        gGameLoopRuntime.loopFlags &= ~8;
        actorSlot = (ActorSlotRecord *) RgDispModelFindByKey(0);
        actorSlot->slotFlags |= 0x400000;
        slotVector = &actorSlot->vector50;
        __asm__ __volatile__("lq $8, 0(%2)\n"
                             "sq $8, 0(%1)\n"
                             : "=m"(*slotVector)
                             : "r"(slotVector), "r"(restoredVector)
                             : "$8", "memory");
        gameRoutineStackPop(0);
    }
}



void gameSuspendPlaceScript(void);
void *RgDispModelFindByActor();

/* Fills the battle request from the event table of the current actor (contact battle; the table must be of type 4) and goes to gameSuspendPlaceScript. */
void gameRequestContactBattle(void) {
    ActorSlotRecord *actorSlot;
    ActorStatusRecord *threadStatus;
    SbThreadEntryTable *threadTable;
    SbThreadEntry *headEntry;
    BattleRequest *battleRequest;
    s32 threadMode;
    s32 threadTableFlags;

    actorSlot = (ActorSlotRecord *) RgDispModelFindByKey(0);
    threadStatus = &actorSlot->threadStatus;
    threadTable = (SbThreadEntryTable *) RgDispModelFindByActor(threadStatus->key);
    headEntry = &threadTable->threadEntries[0];
    battleRequest = &gBattleRequest;
    if (threadTable == 0) {
        gGameLoopRuntime.loopFlags &= 0x7FFFFFFF;
        gameRoutineStackPop(0);
        return;
    }
    if (threadTable->tableTypeId != 4) {
        gGameLoopRuntime.loopFlags &= 0x7FFFFFFF;
        gameRoutineStackPop(0);
        return;
    }
    battleRequest->unk_00 = headEntry->entryWord4;
    battleRequest->unk_04 = (s16) gGameLoopRuntime.queueCount;
    bcopy(gGameLoopRuntime.queue, battleRequest->unk_08, 16);
    battleRequest->battleFlags = 0;
    if (threadStatus->float04 < 0.0f) {
        threadMode = (threadStatus->float08 < 0.0f) ? 2 : 3;
    } else {
        threadMode = (threadStatus->float08 < 0.0f) ? 2 : 0;
    }
    threadTableFlags = threadTable->tableFlags;
    battleRequest->battleMode = threadMode;
    battleRequest->enemySlot = -1;
    battleRequest->enemyRecord = threadTable;
    if (threadTableFlags & 0x40000000) {
        battleRequest->battleMode = 0;
    }
    if (actorSlot->slotFlags & 0x100) {
        battleRequest->battleFlags |= 1;
    }
    if (threadTableFlags & 0x20000000) {
        battleRequest->battleFlags |= 2;
    }
    if (gGameLoopRuntime.loopFlags & 0x40000) {
        battleRequest->battleFlags |= 4;
    }
    if (gGameLoopRuntime.loopFlags & 0x80000) {
        battleRequest->battleFlags |= 0x10;
    }
    if (threadTableFlags & 0x2000) {
        battleRequest->battleFlags |= 8;
    }
    gameRoutineReplace(gameSuspendPlaceScript, 1);
}

/* Fills the battle request for a scripted battle: from the runtime block when flag 0x20000 is set, otherwise from the actor found by id. */
void gameRequestScriptedBattle() {
    BattleRequest *battleRequest;
    SlotEnumView *actorSlot;
    s32 loopFlags;
    actorSlot = (SlotEnumView *) RgDispModelFindByKey(0);
    battleRequest = &gBattleRequest;
    battleRequest->battleFlags = 0;
    battleRequest->enemySlot = -1;
    battleRequest->battleMode = 0;
    battleRequest->enemyRecord = 0;
    if (actorSlot->flags & 0x100) {
        battleRequest->battleFlags = 1;
    }
    loopFlags = gGameLoopRuntime.loopFlags;
    if (loopFlags & 0x40000) {
        battleRequest->battleFlags |= 4;
    }
    if (loopFlags & 0x80000) {
        battleRequest->battleFlags |= 0x10;
    }
    if (loopFlags & 0x20000) {
        battleRequest->unk_00 = gGameLoopRuntime.param160;
        battleRequest->unk_04 = gGameLoopRuntime.effectMode;
        battleRequest->unk_08[0] = gGameLoopRuntime.param160;
        battleRequest->unk_08[1] = gGameLoopRuntime.param164;
        battleRequest->unk_08[2] = gGameLoopRuntime.param168;
        battleRequest->battleFlags |= 2;
    } else {
        actorSlot = (SlotEnumView *) RgDispModelFindByKey(gGameLoopRuntime.param160);
        if (!actorSlot) {
            gGameLoopRuntime.loopFlags &= 0x7ffeffff;
            gameRoutineStackPop(0);
            return;
        }
        battleRequest->unk_00 = actorSlot->unk_154;
        battleRequest->unk_04 = (s16) gGameLoopRuntime.queueCount;
        bcopy(gGameLoopRuntime.queue, battleRequest->unk_08, 16);
        battleRequest->enemyRecord = (SbThreadEntryTable *) actorSlot;
        if (actorSlot->flags & 0x20000000) {
            battleRequest->battleFlags |= 2;
        }
        if (actorSlot->flags & 0x2000) {
            battleRequest->battleFlags |= 8;
        }
    }
    gameRoutineReplace(gameSuspendPlaceScript, 1);
}

void gameActorSetupStep(void);
s32 shatterTransitionStart();
s32 sbThreadsSuspend();
void seVoiceStartDefault(unsigned int handle);

/* Battle encounter step: marks the current script thread slot, suspends the place script threads, stops the fade, saves the sound cue snapshot, plays sound 0x1F and starts the actor setup step. */
void gameSuspendPlaceScript(void) {
    SbThreadEntry *threadEntry;
    s32 threadFlags;
    s32 threadSlot;
    s32 suspendHandle;

    threadEntry = &gBattleRequest.enemyRecord->threadEntries[0];
    if ((gBattleRequest.enemyRecord != 0) && (threadEntry->threadSlot >= 0)) {
        threadFlags = gBattleRequest.battleFlags | BATTLE_REQUEST_SLOT_SAVED;
        gBattleRequest.battleFlags = threadFlags;
        threadSlot = threadEntry->threadSlot;
        gBattleRequest.enemySlot = threadSlot;
    }
    suspendHandle = sbNativeBufferGet(0);
    sbThreadsSuspend(suspendHandle);
    musicQueueFadeStop(0);
    soundCueSnapshotSave();
    seVoiceStartDefault(0x1F);
    shatterTransitionStart();
    gameRoutineReplace(gameActorSetupStep, 0);
}

s32 warningEffectRelease();
s32 gameRunBattle(void);
s32 playerEngineSoundStop();
s32 sefBufferOwnedEffects();
s32 xenoActorFreezeAll();

/* Stops the actor sound, resets the actor attributes and enters the battle (gameRunBattle). */
void gameActorSetupStep(void) {
    s32 actorSoundHandle;

    actorSoundHandle = (s32) RgDispModelFindByKey(0);
    playerEngineSoundStop(actorSoundHandle);
    warningEffectRelease();
    xenoActorFreezeAll(1);
    sefBufferOwnedEffects();
    sefSetSceneMode(0);
    Vibration_Stop();
    gGameLoopRuntime.loopFlags &= ~0x100;
    gameRoutineReplace(gameRunBattle, 1);
}

s32 soundDriverCheckStatus();
s32 soundLayoutModeSelect();
s32 gameLoopLoadSoundStream();
void gameResetSlotAndResume(void);
s32 soundCueSnapshotRestore();
s32 battleRequestRun();
s32 cameraStepPending();

/* Waits for the transition, sets up the camera and sound, then continues in gameResetSlotAndResume (or leaves through gameAbortSceneShutdown on flag 0x4000000). */
s32 gameRunBattle(void) {
    s32 playStateResult;

    playStateResult = xglCdReadQueuedCount(3);
    if (playStateResult == 0) {
        soundDriverCheckStatus(0x13);
        cameraStepPending(1);
        battleRequestRun();
        cameraStepPending(0);
        if (gGameLoopRuntime.loopFlags & 0x04000000) {
            gGameLoopRuntime.loopFlags = gGameLoopRuntime.loopFlags & (~0x100);
            gameRoutineStackPop(0);
            return gameRoutineReplace(gameAbortSceneShutdown, 0);
        }
        soundLayoutModeSelect(0);
        partyResourcesUpdate();
        gameLoopLoadFirstStream(1);
        gameLoopLoadSoundStream();
        soundCueSnapshotRestore();
        musicQueuePlay(gGameLoopRuntime.musicKey, -1, 0, 0x20);
        return gameRoutineReplace(gameResetSlotAndResume, 0);
    }
    return playStateResult;
}


void gameApplyResumeAction(void);
s32 sbThreadsResume();
void XenoActorRewindToRange();
void XenoActorSetMode();
s32 sbEventMessagePost();

/* Clears the current slot's motion and mode, resumes the threads and sets up the next step (gameApplyResumeAction). */
void gameResetSlotAndResume(void) {
    ActorSlotRecord *actorSlot;
    ActorMotionRecord *motion;
    BattleRequest *battleRequest;
    struct XenoActor *model;

    actorSlot = (ActorSlotRecord *) RgDispModelFindByKey(0);
    motion = &actorSlot->motion;
    battleRequest = &gBattleRequest;
    if (actorSlot != 0) {
        model = actorSlot->actor;
        actorSlot->flags &= 0xFFF2FFFF;
        motion->unk_1C = motion->unk_20 = 0.0f;
        motion->unk_92 = 0;
        motion->unk_90 = 0;
        XenoActorRewindToRange(model);
        XenoActorSetMode(model, 0);
    }
    sbThreadsResume(sbNativeBufferGet(0));
    gGameLoopRuntime.loopFlags &= 0x7FFFFFFF;
    if (gGameLoopRuntime.loopFlags & 0x10000) {
        sbEventMessagePost(3, battleRequest->resumeAction, gGameLoopRuntime.param160);
    } else {
        sbEventMessagePost(3, battleRequest->resumeAction, battleRequest->enemyRecord->unk_28);
    }
    gameRoutineReplace(gameApplyResumeAction, 0);
}


void gameStartWaitFrames(void);

/* Resumes the thread entry by its mode, applies the fog override and starts the wait-frames step. */
void gameApplyResumeAction(void) {
    RuntimeStateBlock *sceneStateBlock;
    ActorSlotRecord *actorSlot;
    SbThreadEntryTable *threadTable;
    BattleRequest *battleRequest;
    s32 headEntryWord;
    s32 loopFlag21;

    sceneStateBlock = stateBlockGet();
    actorSlot = (ActorSlotRecord *) RgDispModelFindByKey(0);
    battleRequest = &gBattleRequest;
    switch (battleRequest->resumeAction) {
    case 0:
    case 3:
    case 4:
        break;
    case 1:
        threadTable = battleRequest->enemyRecord;
        if (threadTable != 0) {
            loopFlag21 = (gGameLoopRuntime.loopFlags >> 21) & 1;
            headEntryWord = threadTable->threadEntries[0].entryWord0;
            if (headEntryWord != 0) {
                saveWordSetBit(headEntryWord, loopFlag21, 1);
            }
            mapUnitRelease(threadTable);
        }
        break;
    case 2:
        if ((gGameLoopRuntime.loopFlags & 0x80) == 0) {
            gGameLoopRuntime.loopFlags &= 0xFFFFFEFF;
            xglRenderClearFrame();
            gameRoutineReplace(gameStopTasks, 0);
            gameRoutineStackPush(gameResetRuntimeState, 0);
            return;
        }
        break;
    }
    sefSetSceneMode(1);
    sefReplayBufferedEffects();
    if (sceneStateBlock->fogBlock != 0) {
        sefSetFogOverride(sceneStateBlock->fogBlock + 704, sceneStateBlock->fogBlock + 720);
    }
    xenoActorFreezeAll(0);
    trapClearAll();
    castCharacterStunsCut();
    if (actorSlot != 0) {
        mapUnitModeSet(actorSlot, 90);
    }
    gameRoutineReplace(gameStartWaitFrames, 0);
}

/* Sets the wait counter to 30 and the loop flag 0x100, then ends this step. */
void gameStartWaitFrames(void) {
    s32 newLoopFlags;

    newLoopFlags = (gGameLoopRuntime.loopFlags | 0x100) & 0xFFFCFFFF;
    gGameLoopRuntime.waitFrames = 0x1E;
    gGameLoopRuntime.loopFlags = newLoopFlags;
    gameRoutineStackPop(0);
}

extern const s32 gSceneEnvironmentParams[];

void xglRenderClearDepth();
void scQueueDefaultRequest();
void gameResetFlagsAndAdvance(void);

/* Parameters (0x1E, 1) of the filterCrossFadeStart call in gameSceneEndEnvironment. */
const s32 gSceneEnvironmentParams[2] = { 0x1E, 0x01 };

/* Scene-end environment step: calls gameIdFileLoad for the placement map, then clears the depth for the 6xxx maps or applies the placement color to the environment; stops sound slot 1 unless the scene state is 4, queues the default request and shuts the camera falloff and movie down when loop flag 2 is clear. Continues in gameResetFlagsAndAdvance. */
void gameSceneEndEnvironment() {
    SceneStateRecord *sceneRecord = &stateBlockGet()->sceneRecord;
    gGameLoopPlacement.loopFlags |= 0x80000000;
    gameIdFileLoad(gGameLoopPlacement.mapId, 1);
    if (gGameLoopPlacement.mapId / 1000 == 6) {
        gGameLoopPlacement.loopFlags |= 0x10000000;
        xglRenderClearDepth();
    } else {
        filterCrossFadeStart(gSceneEnvironmentParams);
        ((void (*)()) xglRenderClearFrame)();
        gEnvFlags.color.red = gGameLoopPlacement.colorRed;
        gEnvFlags.color.green = gGameLoopPlacement.colorGreen;
        gEnvFlags.color.blue = gGameLoopPlacement.colorBlue;
    }
    if (sceneRecord->sceneKind != 4) {
        soundSlotStop(1);
    }
    scQueueDefaultRequest();
    if (!(gGameLoopPlacement.loopFlags & 2)) {
        cameraActorFalloffReset();
        messageSystemShutdown();
    }
    gameRoutineReplace(gameResetFlagsAndAdvance, 0);
}

s32 sefResetSceneEffects();

/* Clears the scene loop flags and goes back to gameLoadMapStep. */
void gameResetFlagsAndAdvance(void) {
    s32 newLoopFlags;
    s32 newLoopFlagsHigh;

    newLoopFlags = gGameLoopRuntime.loopFlags & (~0xB10);
    newLoopFlagsHigh = gGameLoopRuntime.subFlags & 0xFFFF0000;
    gGameLoopRuntime.loopFlags = newLoopFlags;
    gGameLoopRuntime.subFlags = newLoopFlagsHigh;
    sefResetSceneEffects();
    njPlaneSetHook(0);
    soundCueReset();
    gameRoutineReplace(gameLoadMapStep, 1);
}

void gameResetFlagsAndWait(void);
s32 xglCdReadQueueDrop();
extern const s32 gSceneShutdownParams[];

/* Parameters (0x1E, 1) of the filterCrossFadeStart call in gameSceneEndShutdown. */
const s32 gSceneShutdownParams[2] = { 0x1E, 0x01 };

/* Scene-end shutdown: sets loop flag 0x80000000, clears the environment color, shuts the camera falloff and the movie down (when loop flag 2 is clear) and clears flag 0x10, then calls xglCdReadQueueDrop(3) and waits in gameResetFlagsAndWait. */
void gameSceneEndShutdown(void) {
    s32 skipShutdown;

    gGameLoopRuntime.loopFlags |= 0x80000000;
    filterCrossFadeStart((s32) gSceneShutdownParams);
    gEnvFlags.color.red = 0;
    gEnvFlags.color.green = 0;
    gEnvFlags.color.blue = 0;
    skipShutdown = gGameLoopRuntime.loopFlags & 2;
    if (!skipShutdown) {
        cameraActorFalloffReset();
        messageSystemShutdown();
        gGameLoopRuntime.loopFlags &= ~0x10;
    }
    xglCdReadQueueDrop(3);
    gameRoutineReplace(gameResetFlagsAndWait, 0);
}

void gameWaitSceneDone(void);
s32 sefResetEffectWorld();

/* Clears the scene loop flags and waits for the scene to finish. */
void gameResetFlagsAndWait(void) {
    s32 newLoopFlags;
    s32 newLoopFlagsHigh;

    newLoopFlags = gGameLoopRuntime.loopFlags & 0xFCFFF4EF;
    newLoopFlagsHigh = gGameLoopRuntime.subFlags & 0xFFFF0000;
    gGameLoopRuntime.loopFlags = newLoopFlags;
    gGameLoopRuntime.subFlags = newLoopFlagsHigh;
    sefResetEffectWorld();
    njPlaneSetHook(0);
    gameRoutineReplace(gameWaitSceneDone, 1);
}

/* Returns to gameResetRuntimeState when the slot record count is back to zero. */
void gameWaitSceneDone(void) {
    xglCdWaitQueueDrain(3, 1, 0);
    if (slotTransitionFramesLeft() == 0) {
        gameRoutineReplace(gameResetRuntimeState, 0);
    }
}

void gameResetFlagsAndFinish(void);

/* Same as gameSceneEndShutdown without the loop-flag set; used on the abort path. */
void gameAbortSceneShutdown(void) {
    s32 loopFlags;
    s32 skipShutdown;

    loopFlags = gGameLoopRuntime.loopFlags;
    gEnvFlags.color.red = 0;
    gEnvFlags.color.green = 0;
    gEnvFlags.color.blue = 0;
    skipShutdown = loopFlags & 2;
    if (!skipShutdown) {
        cameraActorFalloffReset();
        messageSystemShutdown();
        gGameLoopRuntime.loopFlags &= ~0x10;
    }
    xglCdReadQueueDrop(3);
    gameRoutineReplace(gameResetFlagsAndFinish, 0);
}

void gameFinishSceneReset(void);

/* Clears the scene loop flags and finishes in gameFinishSceneReset. */
void gameResetFlagsAndFinish(void) {
    s32 newLoopFlags;
    s32 newLoopFlagsHigh;

    newLoopFlags = gGameLoopRuntime.loopFlags & 0xF8FFF4EF;
    newLoopFlagsHigh = gGameLoopRuntime.subFlags & 0xFFFF0000;
    gGameLoopRuntime.loopFlags = newLoopFlags;
    gGameLoopRuntime.subFlags = newLoopFlagsHigh;
    sefResetEffectWorld();
    njPlaneSetHook(0);
    gameRoutineReplace(gameFinishSceneReset, 1);
}

s32 mapCollisionInit();

/* Initializes the map collision and returns to gameResetRuntimeState. */
void gameFinishSceneReset(void) {
    xglCdWaitQueueDrain(3, 1, 0);
    mapCollisionInit(0);
    gameRoutineReplace(gameResetRuntimeState, 0);
}

unsigned char gDebugMenuBlock[44] = { 0 };
s32 gDebugFlagWords[4] = { 0 };
s32 gSaveBitmapA[32] = { 0 };
unsigned char gSaveFlagBytes[32] = { 0 };
s32 gSaveWordTable[128] = { 0 };
s32 gSaveBitmapB[32] = { 0 };
signed char gInventoryTable[1728] = { 0 };
char *gDebugMenuModeNames[4] = { "NORMAL", "TEST", "CHECK", 0 };
s32 gScratchpadColorCommand[8] = { 0x1E, 0, 0, 0, 0x80, 0, 0, 0 };

const DebugMenuEntry gDebugMenuEntries[15] = {
    { 1, 0, "SHION" },
    { 2, 0, "JIN" },
    { 3, 0, "MOMO" },
    { 4, 0, "ZIGGY" },
    { 5, 0, "KOSMOS" },
    { 6, 0, "CHAOS" },
    { 7, 0, "JR" },
    { 8, 0, "MIYUKI" },
    { 9, 0, "CANNAN" },
    { 10, 0, "ALLEN" },
    { 13, 0, "ASHER" },
    { 14, 0, "ZEBULUN" },
    { 15, 0, "DINAN" },
    { 16, 0, "REUBEN" },
    { -1, -1, "NO CHANGE" },
};

s32 gDebugMenuRow = 1;
s32 gDebugMenuMode = 0;
s32 gDebugMenuNumber = 0;
s32 gDebugMenuEntryIndex = 0;
