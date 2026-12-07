/*
 * Original TU 97: 0x00ab6770..0x00ab78e8 (26 functions)
 */
#include "common.h"
#include "ov02/robo_battle.h"
#include "ov02/robo.h"
#include "ov02/robo_battle_table.h"
#include "ov02/battle_noop_callbacks.h"

extern const char gListCountAssertText[48];
extern const char gTestSourceFile[];

/* Fixed-size list of 16 entries and its count. */
struct FixedList {
    s32 anList[16];
    s32 nListNum;
};

/* Appends value to the list; asserts when the list is already full. */
void fixedListAppend(struct FixedList *fixedList, s32 appendValue) {
    s32 appendIndex;
    s32 *storedCount;

    if (fixedList->nListNum >= 16) {
        assertFailed(gListCountAssertText, gTestSourceFile, 1005);
    }
    storedCount = &fixedList->nListNum;
    appendIndex = *storedCount;
    fixedList->anList[appendIndex] = appendValue;
    *storedCount = appendIndex + 1;
}

/* Adds value to the list unless it is already there: returns 0 when it was found, otherwise appends it and returns 1. */
s32 fixedListAddUnique(struct FixedList *fixedList, s32 appendValue) {
    s32 i;

    for (i = 0; i < fixedList->nListNum; i++) {
        if (fixedList->anList[i] == appendValue) {
            return 0;
        }
    }
    fixedListAppend(fixedList, appendValue);
    return 1;
}

/* Robo unit record: the slot index at +0xE4. */
struct RoboCommandUnit {
    unsigned char unk_00[0xE4];
    int primarySlot;
};

/* Robo unit slot: three float fields at +0x24, +0x34 and +0x44. */
struct RoboUnitDisplacement {
    unsigned char unk_00[0x24];
    f32 offsetX;
    unsigned char unk_28[0xC];
    f32 offsetY;
    unsigned char unk_38[0xC];
    f32 offsetZ;
};

/* Does nothing (empty hook). */
void battleHookNoop(void) {

}

#include "main/battle_shared.h"
#include "main/xgl_2.h"

void xglStudioReset(void);
void setCurrentStudio(s32 studioIndex);
void xglStudioMainCameraInit(void);
void xglCameraSetPadPort(XglCamera *camera, int padPort);
void xglCameraInit(XglCamera *camera);
void xglCameraMove(XglCamera *camera);
void xglRenderIoBegin(void);

/* Resets the four studios and their cameras, then sets camera 0's travel view. */
void battleStudiosCamerasReset(void) {
    s32 studioIndex;
    XglCamera *camera;
    XglCamera *mainCamera;

    xglStudioReset();
    for (studioIndex = 0; studioIndex < 4; studioIndex++) {
        setCurrentStudio(studioIndex);
        xglStudioMainCameraInit();
        camera = xglStudioGetCamera2(0);
        camera->cameraState = 2;
        xglCameraSetPadPort(camera, 0);
        camera = xglStudioGetCamera2(1);
        xglCameraInit(camera);
        xglCameraMove(camera);
        xglCameraSetPadPort(camera, 0);
        camera->cameraState = 2;
    }
    xglRenderIoBegin();
    mainCamera = xglStudioGetCamera2(0);
    mainCamera->cameraState = 4;
    mainCamera->travel.position.y = 2.0f;
    mainCamera->travel.position.z = 6.0f;
    mainCamera->travel.rotation.x = 0.0f;
    mainCamera->travel.rotation.y = 0.0f;
    mainCamera->travel.rotation.z = 0.0f;
    mainCamera->travel.position.x = 0.0f;
    mainCamera->travel.fov = 0.8726647f;
}

/* One block from 0xAB83A0: gBattleBenchState, gRoboStartupStage and gBattleCameraShotDebugRequest are labels inside it (the
   last two are not 8-aligned, so they cannot be objects of their own). */
typedef struct StudioStartupBlock {
    s32 soundWorkMemory;
    s32 unk04;
    int studioHoldState[3];             /* +0x08: gBattleBenchState */
    int roboStartupStage[8];            /* +0x14: gRoboStartupStage */
    s32 armedTriggerRequest[5];         /* +0x34: gBattleCameraShotDebugRequest */
} StudioStartupBlock;

extern StudioStartupBlock gBattleBenchBlock;
extern const char gMemModuleName[];
void *poolBlockAlloc(int size);
void soundWorkSource(s32 a, s32 b, s32 c);
u32 soundWorkBufferSize(u32 size);

/* Allocates the 0x100000-byte sound work block (asserts when the pool has no room), clears the four sound work sources and gives sources 0 and 1 the sizes of buffers 12 and 3. */
void battleSoundWorkSetup(void) {
    s32 soundSourceId;
    s32 soundWorkMemory;
    s32 secondWorkMemory;
    u32 firstWorkLength;
    u32 secondWorkLength;
    StudioStartupBlock *startup = &gBattleBenchBlock;

    soundWorkMemory = (s32) poolBlockAlloc(0x100000);
    startup->soundWorkMemory = soundWorkMemory;
    if (soundWorkMemory == 0) {
        assertFailed(gMemModuleName, gTestSourceFile, 1092);
    }
    for (soundSourceId = 0; soundSourceId < 4; soundSourceId++) {
        soundWorkSource(soundSourceId, 0, 0);
    }
    firstWorkLength = soundWorkBufferSize(12);
    soundWorkSource(0, soundWorkMemory, firstWorkLength);
    secondWorkMemory = soundWorkMemory + firstWorkLength;
    secondWorkLength = soundWorkBufferSize(3);
    soundWorkSource(1, secondWorkMemory, secondWorkLength);
}

extern const char gDebugInitFunctionName[];
extern int gBattleBenchState[];
void debugLogSourcePosition(const char *file, s32 line, const char *format, ...);
s32 poolInit(s32 base, s32 size);
s32 xglCdReadQueueClear(void);
void xglRenderLockClear(void);
void xglCullingSuspend(void);
void sefResetEffectSystem(void);
void battleMapNumberSet(s32 newMonsValue);
void battleInit(void);
void battleModelBlocksAlloc(void);
void sbNativeOwnersInit(void);
void cameraInit(void);
void batNativesRegister(void);
void sbRegisterNativeOwner(void);
void battleSendCommandAndWait(void);
unsigned char *XenoActorPoolInitDefault(void);
void battleCurrentRosterIndexSet(s32 index);
FormationRecord *partyRecordTableGet(void);
FormationRecord *enemyRecordTableGet(void);
void *memset(void *dest, int value, unsigned int size);

/* Init of the KomatsuTest battle bench (logs "DebugInit()"): pools, subsystems and the default formation records, then the studio and battle status blocks. */
void battleBenchInit(void) {
    s32 initialStatus;
    FormationRecord *partyRecords;
    FormationRecord *enemyRecords;

    initialStatus = 1;
    debugLogSourcePosition(gTestSourceFile, 1110, gDebugInitFunctionName);
    poolInit(0x00E00000, 0x01200000);
    xglCdReadQueueClear();
    battleStudiosCamerasReset();
    xglRenderLockClear();
    xglCullingSuspend();
    sefResetEffectSystem();
    battleMapNumberSet(38);
    battleInit();
    battleModelBlocksAlloc();
    sbNativeOwnersInit();
    cameraInit();
    batNativesRegister();
    sbRegisterNativeOwner();
    battleSendCommandAndWait();
    XenoActorPoolInitDefault();
    xglSleep();
    partyRecords = partyRecordTableGet();
    enemyRecords = enemyRecordTableGet();
    partyRecords[0].entryId = 13;
    partyRecords[1].entryId = 16;
    partyRecords[2].entryId = 15;
    enemyRecords[0].entryId = 134;
    enemyRecords[1].entryId = 137;
    enemyRecords[2].entryId = 131;
    enemyRecords[3].entryId = 0;
    enemyRecords[4].entryId = 0;
    battleSoundWorkSetup();
    memset(gBattleBenchState, 0, 0x38);
    gBattleRequest.battleFlags = initialStatus;
    gBattleRequest.battleMode = 0;
    gBattleRequest.unk_00 = 0;
    battleCurrentRosterIndexSet(1);
    gBattleStatusBlock.statusWords[0] = initialStatus;
    gBattleStatusBlock.statusWords[6] = initialStatus;
}

#include "ov02/scene_load.h"

void XenoActorReleaseAll();
void xglCullingResume();
void xglRenderClearFrame();
void xglSleep();
void poolBlockFree();
void soundSlotStop(int soundSlotNumber);
extern const char gDebugExitFunctionName[];

/* DebugExit::XenoActorDestroy(): clears the studio hold block and the thread flags, releases the actors and
 * the render state, stops sound slot 0 and frees the startup pool block. */
void battleBenchExit(void) {
    s32 frames;
    s32 totalSeconds;
    s32 seconds;
    s32 minutes;
    s32 hours;

    debugLogSourcePosition(gTestSourceFile, 0x4AD, gDebugExitFunctionName);
    frames = roboBattleFrameCountGet();
    totalSeconds = frames / 30;
    /* kept: the unused seconds, minutes and hours splits decide the emitted order. */
    seconds = totalSeconds % 60;
    minutes = totalSeconds / 60 % 60;
    hours = totalSeconds / 3600;
    gBattleRequest.battleFlags = 0;
    memset(gBattleBenchState, 0, 0x38);
    xglSleep();
    XenoActorReleaseAll();
    xglCullingResume();
    xglRenderClearFrame();
    soundSlotStop(0);
    poolBlockFree(gBattleBenchBlock.soundWorkMemory);
    gBattleBenchBlock.soundWorkMemory = 0;
}

void assertFailed(const char *message, const char *file, int line);
void publishEntryRecords(void);
s32 roboParamCurrentModeCost(void *unit);
s32 battleCurrentRosterEntryCountGet(void);
s32 battleCurrentRosterEntryIdGet(s32 index);
void battleRosterEntryIdAdd(s32 rosterId);

/* Selects the thread flags and mode from the Mvs select stage (gBattleBenchState[6]); with exactly three roster entries, adds each missing id from 13 to 16. */
void battleStartupRosterUpdate(void) {
    s32 startupStage;
    s32 rosterCount;
    s32 presentRosterMask;
    s32 rosterIndex;
    s32 rosterId;
    s32 rosterBit;

    gBattleRequest.battleFlags = 1;
    startupStage = gBattleBenchState[6];
    gBattleRequest.battleMode = 0;
    switch (startupStage) {
    case 1:
        gBattleRequest.battleFlags = 9;
        break;
    case 2:
        gBattleRequest.battleMode = 2;
        break;
    case 3:
        gBattleRequest.battleMode = 3;
        break;
    }
    if (gBattleBenchState[3] == 1 || gBattleBenchState[13] == 0) {
        return;
    }
    rosterCount = battleCurrentRosterEntryCountGet();
    if (rosterCount == 3) {
        presentRosterMask = 0;
        rosterIndex = 0;
        while (rosterIndex < rosterCount) {
            presentRosterMask |= 1 << (battleCurrentRosterEntryIdGet(rosterIndex) - 13);
            rosterIndex++;
        }
        for (rosterId = 13; rosterId < 17; rosterId++) {
            rosterBit = 1 << (rosterId - 13);
            if ((presentRosterMask & rosterBit) == 0) {
                battleRosterEntryIdAdd(rosterId);
            }
        }
    }
}

extern const char gNameAndTagFormat[];

struct OvTextRow {
    const char *text;
    int id;
};

/* A text block: an index into rows, a title, the row table, and two callbacks. */
struct OvTextBlock {
    int selectedRow;
    const char *title;
    const struct OvTextRow *rows;
    int rowCount;
    void (*onEnter)();
    void (*onExit)();
};

extern struct OvTextBlock gHitMenuBlock;
extern struct OvTextBlock gControlMenuBlock;

/* Debug studio pass over the battle units: prints the hit menu line when hold 5 is set, applies hold 12 (restore HP and EP,
 * clear points), hold 7 (mode cost) and hold 3 (flag, then return), otherwise the control menu row. */
void battleBenchOptionsApply(void) {
    BattleActor *battleActor;
    s32 battleUnitId;
    s32 unitsSeen;

    if (gBattleBenchState[5] != 0) {
        debugLogSourcePosition(gTestSourceFile, 1281, gNameAndTagFormat, gHitMenuBlock.title,
                      gHitMenuBlock.rows[gHitMenuBlock.selectedRow].text);
    }
    if (gBattleBenchState[12] != 0) {
        for (battleUnitId = 0; battleUnitId < 13; battleUnitId++) {
            battleActor = roboBattleUnitGet(battleUnitId, gTestSourceFile, 1287);
            if (battleActorHasUnitHandle(battleActor) != 0) {
                ROBO_ACTOR_STATS(battleActor)->hp = ROBO_ACTOR_STATS(battleActor)->maxHp;
                ROBO_ACTOR_STATS(battleActor)->ep = ROBO_ACTOR_STATS(battleActor)->maxEp;
                ROBO_ACTOR_STATS(battleActor)->currentPoints = 0;
            }
        }
    }
    if (gBattleBenchState[7] == 1) {
        for (battleUnitId = 0; battleUnitId < 13; battleUnitId++) {
            battleActor = roboBattleUnitGet(battleUnitId, gTestSourceFile, 1301);
            if (battleActorHasUnitHandle(battleActor) != 0) {
                battleActor->actorFlags |= 0x40000;
                ROBO_ACTOR_STATS(battleActor)->currentPoints = roboParamCurrentModeCost(battleActor);
            }
        }
    }
    if (gBattleBenchState[3] == 1) {
        for (battleUnitId = 0; battleUnitId < 13; battleUnitId++) {
            battleActor = roboBattleUnitGet(battleUnitId, gTestSourceFile, 1314);
            if (battleActorHasUnitHandle(battleActor) != 0) {
                ROBO_ACTOR_STATS(battleActor)->unk_8E = 0;
                battleActor->actorFlags |= 0x100000;
            }
        }
        return;
    }
    switch (gControlMenuBlock.rows[gControlMenuBlock.selectedRow].id) {
    case 0:
        unitsSeen = 0;
        for (battleUnitId = 0; battleUnitId < 13; battleUnitId++) {
            battleActor = roboBattleUnitGet(battleUnitId, gTestSourceFile, 1327);
            if (battleActorHasUnitHandle(battleActor) != 0) {
                ROBO_ACTOR_STATS(battleActor)->unk_8E = ++unitsSeen == 1 ? 3 : 0;
            }
        }
        break;
    case 1:
        for (battleUnitId = 0; battleUnitId < 4; battleUnitId++) {
            battleActor = roboBattleUnitGet(battleUnitId, gTestSourceFile, 1337);
            if (battleActorHasUnitHandle(battleActor) != 0) {
                ROBO_ACTOR_STATS(battleActor)->unk_8E = 3;
            }
        }
        break;
    case 2:
        for (battleUnitId = 0; battleUnitId < 13; battleUnitId++) {
            battleActor = roboBattleUnitGet(battleUnitId, gTestSourceFile, 1346);
            if (battleActorHasUnitHandle(battleActor) != 0) {
                ROBO_ACTOR_STATS(battleActor)->unk_8E = 3;
            }
        }
        break;
    case 3:
        for (battleUnitId = 0; battleUnitId < 13; battleUnitId++) {
            battleActor = roboBattleUnitGet(battleUnitId, gTestSourceFile, 1355);
            if (battleActorHasUnitHandle(battleActor) != 0) {
                ROBO_ACTOR_STATS(battleActor)->unk_8E = 0;
                battleActor->actorFlags |= 0x100000;
            }
        }
        break;
    }
}

extern int gRoboStartupStage[];
int xglCdReadQueuedCount();

#include "main/xc_decode.h"

void battleResultRunOnce();

/* Loads the three robo startup files into the pool once the startup stage is 2, waits for the disc
 * reads, then frees the handles. The original frees the first handle twice and never frees the second one
 * (kept). */
void roboRunStartupRequests(void) {
    XcLoadCommand startupCommand;
    void *firstStartupHandle;
    void *thirdStartupHandle;

    if (gRoboStartupStage[0] == 2) {
        xcBlockClear(&startupCommand);
        startupCommand.key = 0x09010001;
        firstStartupHandle = xcLoadToPool(&startupCommand);
        xcBlockClear(&startupCommand);
        startupCommand.key = 0x09010002;
        xcLoadToPool(&startupCommand);
        xcBlockClear(&startupCommand);
        startupCommand.key = 0x09000004;
        thirdStartupHandle = xcLoadToPool(&startupCommand);
        while (xglCdReadQueuedCount(3) > 0) {
            xglSleep();
        }
        battleResultRunOnce(1);
        poolBlockFree(firstStartupHandle);
        poolBlockFree(firstStartupHandle);
        poolBlockFree(thirdStartupHandle);
    }
}

/* Starts the next battle round (calls roboBattleStart). */
void battleBenchRoundStart(void) {
    roboBattleStart();
}

/* Does nothing. */
void battleBenchSlotNoop(void) {

}

/* Debug test: sets the HP of every battle unit with at least 2 HP to 1, then publishes the entry records. */
void battleBenchUnitsHpToOne(void) {
    int battleUnitIndex;
    BattleActor *unitActor;

    for (battleUnitIndex = 0; battleUnitIndex < ROBO_BATTLE_UNIT_COUNT; battleUnitIndex++) {
        unitActor = roboBattleUnitGet(battleUnitIndex, gTestSourceFile, 0x588);
        if (battleActorHasUnitHandle(unitActor) != 0) {
            if (ROBO_ACTOR_STATS(unitActor)->hp >= 2) {
                ROBO_ACTOR_STATS(unitActor)->hp = 1;
            }
        }
    }
    publishEntryRecords();
}

int battleActorPostResetEvents(void *unitActor);

/* Posts the reset events and status effects of every battle unit, then publishes the entry records. */
void roboUnitsRefreshActors(void) {
    int battleUnitIndex;
    BattleActor *unitActor;

    battleAlwaysReady();
    for (battleUnitIndex = 0; battleUnitIndex < ROBO_BATTLE_UNIT_COUNT; battleUnitIndex++) {
        unitActor = roboBattleUnitGet(battleUnitIndex, gTestSourceFile, 0x59C);
        if (battleActorHasUnitHandle(unitActor) != 0) {
            battleActorPostResetEvents(unitActor);
            battleActorSpawnStatusEffects(unitActor);
        }
    }
    publishEntryRecords();
}

int roboOrderCursorKey();

/* Clears the offsets of the primary slot of the current unit to zero. */
f32 roboCurrentUnitDisplacementClear(void) {
    struct RoboCommandUnit *currentCommandUnit;
    struct RoboUnitDisplacement *primarySlotDisplacement;
    int currentUnitId;

    currentUnitId = roboOrderCursorKey();
    currentCommandUnit = roboBattleUnitGet(currentUnitId, gTestSourceFile, 0x5AA);
    primarySlotDisplacement = roboBattleUnitGet(currentCommandUnit->primarySlot, gTestSourceFile, 0x5AB);
    if (primarySlotDisplacement != 0) {
        primarySlotDisplacement->offsetZ = 0.0f;
        primarySlotDisplacement->offsetY = 0.0f;
        primarySlotDisplacement->offsetX = 0.0f;
    }
    return 0.0f;
}

/* Sets the offsets of the primary slot of the current unit to 30 on each axis. */
void roboCurrentUnitDisplacementSetFixed(void)
{
    struct RoboCommandUnit *currentCommandUnit;
    struct RoboUnitDisplacement *primarySlotDisplacement;
    int currentUnitId;

    currentUnitId = roboOrderCursorKey();
    currentCommandUnit = roboBattleUnitGet(currentUnitId, gTestSourceFile, 0x5B7);
    primarySlotDisplacement = roboBattleUnitGet(currentCommandUnit->primarySlot, gTestSourceFile, 0x5B8);
    if (primarySlotDisplacement != 0)
    {
        primarySlotDisplacement->offsetZ = 30.0f;
        primarySlotDisplacement->offsetY = 30.0f;
        primarySlotDisplacement->offsetX = 30.0f;
    }
}

/* Looks up every battle unit slot and checks its handle. Then the studio hold timing is handed to the scratchpad. */
extern s32 gBattleBenchTiming[];
void filterCrossFadeStart(void *timingBlock);

void battleUnitsCheckAndSendTiming(void) {
    int battleUnitIndex;

    for (battleUnitIndex = 0; battleUnitIndex < ROBO_BATTLE_UNIT_COUNT; battleUnitIndex++) {
        battleActorHasUnitHandle(roboBattleUnitGet(battleUnitIndex, gTestSourceFile, 0x5C8));
    }
    filterCrossFadeStart(gBattleBenchTiming);
}

/* The studio flag block at gBattleBenchState: sceneHoldFlag and cameraHoldFlag are toggled by the functions below. */
struct StudioHoldState {
    unsigned char unk_00[0x28];
    int sceneHoldFlag;
    int cameraHoldFlag;
};

/* Toggles the camera hold; releasing it sets the camera state to 4. */
void battleBenchCameraHoldToggle(void)
{
    struct StudioHoldState *holdState;
    int isCameraHeld;

    holdState = gBattleBenchState;
    isCameraHeld = (holdState->cameraHoldFlag) == 0;
    holdState->cameraHoldFlag = isCameraHeld;
    if (isCameraHeld == 0)
    {
        xglStudioGetCamera2(0)->cameraState = 4;
    }
}

/* Stops sound slot 0 (it releases no hold flag). */
void battleBenchSoundStop(void) {
    soundSlotStop(0);
}

/* Toggles the scene hold flag. */
void studioToggleSceneHold(void)
{
    struct StudioHoldState *holdState;

    holdState = gBattleBenchState;
    holdState->sceneHoldFlag = (holdState->sceneHoldFlag) == 0;
}

/* Does nothing. */
void studioUpdateNoop(void) {

}

/* Does nothing. */
void studioStepNoop(void) {

}

extern s32 gBattleBenchTimerSlots[];

/* Averages the eight samples: each step halves the running sum (the sign of the sum rounds the halving toward zero)
 * and keeps the low 17 bits, sign extended. Every eighth call (bit 3 of the old timer count) stores the average in the halfword
 * gBattleBenchBlock.unk04. */
void studioTimerSampleAverage(s32 unusedFirst, s32 unusedSecond, s16 *samples) {
    s32 average;
    s32 oldTimerCount;
    s32 i;
    s32 runningTotal;

    average = samples[0];
    /* kept: the empty do/while(0) decides the emitted order of the sample loop. */
    do {
    } while (0);
    for (i = 1; i < 8; i++) {
        runningTotal = average + samples[i];
        average = (s32) ((runningTotal + ((unsigned int) runningTotal >> 31)) << 15) >> 16;
    }
    oldTimerCount = gBattleBenchTimerSlots[0];
    gBattleBenchTimerSlots[0] = oldTimerCount + 1;
    if ((oldTimerCount & 8) != 0) {
        *(s16 *) &gBattleBenchBlock.unk04 = average;
    }
}

/* Does nothing. */
void studioExitNoop(void) {

}

#include "main/poolBlock.h"

extern struct OvTextBlock gMainLoopMenuBlock;
extern struct OvTextBlock gEncounterMenuBlock;
extern struct OvTextBlock gMvsSelectMenuBlock;
extern struct OvTextBlock gFullHpAtStartMenuBlock;
extern struct OvTextBlock gPcPlusOneMenuBlock;
extern struct OvTextBlock gLinkRateMenuBlock;
extern struct OvTextBlock gAnimaAwakeningMenuBlock;
extern struct OvTextBlock gCursorMemoryMenuBlock;
extern struct OvTextBlock gSubtitlesMenuBlock;
extern struct OvTextBlock gEnemyAddMenuBlock;
extern unsigned char gSaveImage[];
extern const char gLoopCountFormat[];
void battleBenchResidentReload(void);
void roboBattleStartup(void);
void roboBattleMainLoop(void);
void battleMapStateReset(void);
void seNoOpCallback(void);
void roboBattleStateReset(void);
void battleShutdown(void);
void entryQueueFlushSelected(s32 flags);

/* Typed view of the studio hold/stage/armed-trigger block so armedTriggerRequest uses its own alias set. */
enum RoboArmedTrigger {
    ROBO_ARMED_TRIGGER_NONE = 0
};

struct StudioLoopBlock {
    int hold[3];
    int stage[8];
    enum RoboArmedTrigger armed[5];
};

/* The studio loop: every pass shows the three hold values, refreshes the robo startup stages and the aged-entry bytes from
 * the selected rows of the menu blocks, runs the scene steps and counts the passes. */
void battleBenchMainLoop(void) {
    SceneScriptBlock *sceneScript;
    struct OvTextBlock *hitMenu;
    struct OvTextBlock *mainLoopMenu;
    struct OvTextBlock *linkRateMenu;
    struct OvTextBlock *mvsSelectMenu;
    struct OvTextBlock *fullHpMenu;
    struct OvTextBlock *pcPlusOneMenu;
    struct OvTextBlock *encounterMenu;
    struct OvTextBlock *animaMenu;
    struct OvTextBlock *enemyAddMenu;
    struct OvTextBlock *cursorMemoryMenu;
    struct OvTextBlock *subtitlesMenu;
    int *holdValues;
    u8 *agedEntries;
    struct StudioLoopBlock *studioLoop;
    s32 resumeAction;
    s32 linkRateId;
    s32 fullHpId;
    s32 pcPlusOneId;
    s32 one;
    one = 1;
    holdValues = gBattleBenchState;
    battleBenchInit();
    sceneScript = &gSceneScriptHandlerBlock[0];
    hitMenu = &gHitMenuBlock;
    mainLoopMenu = &gMainLoopMenuBlock;
    linkRateMenu = &gLinkRateMenuBlock;
    mvsSelectMenu = &gMvsSelectMenuBlock;
    fullHpMenu = &gFullHpAtStartMenuBlock;
    pcPlusOneMenu = &gPcPlusOneMenuBlock;
    agedEntries = gSaveImage;
    encounterMenu = &gEncounterMenuBlock;
    animaMenu = &gAnimaAwakeningMenuBlock;
    enemyAddMenu = &gEnemyAddMenuBlock;
    cursorMemoryMenu = &gCursorMemoryMenuBlock;
    subtitlesMenu = &gSubtitlesMenuBlock;
    /* kept: the do/goto loop top and the one local decide the emitted order. */
    do {
    loop:
        sceneScript->color_r = 112;
        sceneScript->color_b = 48;
        sceneScript->color_g = 48;
        sceneScript->color_a = 0x80;
        debugLogSourcePosition(gTestSourceFile, 1939, gLoopCountFormat, holdValues[0], holdValues[1], holdValues[2]);
        battleMapStateReset();
        seNoOpCallback();
        roboBattleStateReset();
    } while (0);
    if (holdValues[3] != one && battleAlwaysTrue() == 0) {
        battleShutdown();
        return battleBenchExit();
    }
    studioLoop = (struct StudioLoopBlock *) gBattleBenchState;
    studioLoop->stage[2] = hitMenu->rows[hitMenu->selectedRow].id;
    studioLoop->stage[0] = mainLoopMenu->rows[mainLoopMenu->selectedRow].id;
    studioLoop->stage[6] = mvsSelectMenu->rows[mvsSelectMenu->selectedRow].id;
    linkRateId = linkRateMenu->rows[linkRateMenu->selectedRow].id;
    fullHpId = fullHpMenu->rows[fullHpMenu->selectedRow].id;
    pcPlusOneId = pcPlusOneMenu->rows[pcPlusOneMenu->selectedRow].id;
    studioLoop->stage[1] = linkRateId;
    studioLoop->stage[3] = encounterMenu->rows[encounterMenu->selectedRow].id;
    studioLoop->armed[1] = (enum RoboArmedTrigger) fullHpId;
    studioLoop->stage[4] = animaMenu->rows[animaMenu->selectedRow].id;
    studioLoop->armed[2] = (enum RoboArmedTrigger) pcPlusOneId;
    studioLoop->stage[5] = enemyAddMenu->rows[enemyAddMenu->selectedRow].id;
    agedEntries[70] = cursorMemoryMenu->rows[cursorMemoryMenu->selectedRow].id;
    agedEntries[63] = subtitlesMenu->rows[subtitlesMenu->selectedRow].id;
    poolBlockWalkReport();
    battleStartupRosterUpdate();
    roboBattleStartup();
    battleBenchOptionsApply();
    roboBattleMainLoop();
    battleShutdown();
    xglSleep();
    roboRunStartupRequests();
    entryQueueFlushSelected(1);
    soundSlotStop(0);
    battleBenchResidentReload();
    resumeAction = gBattleRequest.resumeAction;
    if (resumeAction == one) {
        studioLoop->hold[1]++;
    }
    if (resumeAction == 2) {
        studioLoop->hold[2]++;
    }
    studioLoop->hold[0]++;
    goto loop;
}

extern u8 gSceneMode0File[];
extern const char gResidentReloadText[];
void sefResetEffectWorld(void);
s32 moveScriptBufferGet(void);

/* Loads the scene-mode file and the base block through the load command, then waits until the disc reads finish. */
void battleBenchResidentReload(void) {
    XcLoadCommand loadCommand;

    debugLogSourcePosition(gTestSourceFile, 0x7D7, gResidentReloadText);
    sefResetEffectWorld();
    xcBlockClear(&loadCommand);
    loadCommand.key = 0x4000001;
    loadCommand.buffer = gSceneMode0File;
    loadCommand.channel = 0;
    loadCommand.completionCallback = 0;
    xcLoadFile(&loadCommand);
    loadCommand.key = 0x6020001;
    loadCommand.buffer = (void *) moveScriptBufferGet();
    xcLoadFile(&loadCommand);
    while (xglCdReadQueuedCount(0) != 0) {
        xglSleep();
    }
}

void debugMenuNoopHead();
void ringCursorMove();
extern const struct OvTextRow gHitRows[];
extern const char gForcedEvadeText[];
extern const char gForcedGuardText[];
extern const char gNormalText[];
extern const char gHitTitleText[];
extern const struct OvTextRow gEncounterRows[];
extern const char gEnRearAttackText[];
extern const char gPcRearAttackText[];
extern const char gPcFirstStrikeText[];
extern const char gEncounterTitleText[];
extern const struct OvTextRow gMvsSelectRows[];
extern const char gLastInCategoryText[];
extern const char gFirstInCategoryText[];
extern const char gMvsSelectTitleText[];
extern const struct OvTextRow gFullHpAtStartRows[];
extern const char gOffText[];
extern const char gOnText[];
extern const char gFullHpAtStartTitleText[];
extern const struct OvTextRow gPcPlusOneRows[];
extern const char gOnExceptAgingText[];
extern const char gPcPlusOneTitleText[];
extern const struct OvTextRow gControlRows[];
extern const char gAllOnAlertText[];
extern const char gAllControlledText[];
extern const char gControlAllyText[];
extern const char gControlTitleText[];
extern const struct OvTextRow gLinkRateRows[];
extern const char gAlwaysLinkText[];
extern const char gLinkRateTitleText[];
extern const struct OvTextRow gAnimaAwakeningRows[];
extern const char gAnimaFestivalText[];
extern const char gAnimaAwakeningTitleText[];
extern const struct OvTextRow gCursorMemoryRows[];
extern const char gCursorMemoryTitleText[];
extern const struct OvTextRow gSubtitlesRows[];
extern const char gSubtitlesTitleText[];
extern const struct OvTextRow gEnemyAddRows[];
extern const char gEnemyAdd4Text[];
extern const char gEnemyAdd3Text[];
extern const char gEnemyAdd2Text[];
extern const char gEnemyAdd1Text[];
extern const char gNoneText[];
extern const char gEnemyAddTitleText[];
extern const struct OvTextRow gMainLoopRows[];
extern const char gResultScreenOnText[];
extern const char gAgingAutoText[];
extern const char gResultScreenOffText[];
extern const char gMainLoopTitleText[];
extern const char gListCountAssertText[];

const struct OvTextRow gHitRows[3] = {
    { gNormalText, 0 },
    { gForcedGuardText, 2 },
    { gForcedEvadeText, 3 }
};

/* JP: 強制回避
 * EN: Forced evasion */
const char gForcedEvadeText[16] = "\266\257\300\251\262\363\310\362";

/* JP: 強制ガード
 * EN: Forced guard */
const char gForcedGuardText[16] = "\266\257\300\251\245\254\241\274\245\311";

/* JP: 通常
 * EN: Normal */
const char gNormalText[8] = "\304\314\276\357";

/* JP: ヒット
 * EN: Hit */
const char gHitTitleText[8] = "\245\322\245\303\245\310";

const struct OvTextRow gEncounterRows[4] = {
    { gNormalText, 0 },
    { gPcFirstStrikeText, 1 },
    { gPcRearAttackText, 2 },
    { gEnRearAttackText, 3 }
};

/* JP: ENが背後をとった
 * EN: EN took the rear position (enemy side) */
const char gEnRearAttackText[24] = "EN\244\254\307\330\270\345\244\362\244\310\244\303\244\277";

/* JP: PCが背後をとった
 * EN: PC took the rear position */
const char gPcRearAttackText[24] = "PC\244\254\307\330\270\345\244\362\244\310\244\303\244\277";

/* JP: PCが先制をとった
 * EN: PC took the first strike */
const char gPcFirstStrikeText[24] = "PC\244\254\300\350\300\251\244\362\244\310\244\303\244\277";

/* JP: エンカウント
 * EN: Encounter */
const char gEncounterTitleText[16] = "\245\250\245\363\245\253\245\246\245\363\245\310";

const struct OvTextRow gMvsSelectRows[3] = {
    { gNormalText, 0 },
    { gFirstInCategoryText, 1 },
    { gLastInCategoryText, 2 }
};

/* JP: 各カテゴリーの最後
 * EN: Last of each category */
const char gLastInCategoryText[24] = "\263\306\245\253\245\306\245\264\245\352\241\274\244\316\272\307\270\345";

/* JP: 各カテゴリーの最初
 * EN: First of each category */
const char gFirstInCategoryText[24] = "\263\306\245\253\245\306\245\264\245\352\241\274\244\316\272\307\275\351";

/* JP: MVS選択
 * EN: MVS selection */
const char gMvsSelectTitleText[8] = "MVS\301\252\302\362";

const struct OvTextRow gFullHpAtStartRows[2] = {
    { gOnText, 1 },
    { gOffText, 0 }
};

const char gOffText[8] = "OFF";

const char gOnText[8] = "ON";

/* JP: 開始時に体力全快
 * EN: Full HP at start */
const char gFullHpAtStartTitleText[24] = "\263\253\273\317\273\376\244\313\302\316\316\317\301\264\262\367";

const struct OvTextRow gPcPlusOneRows[2] = {
    { gOnExceptAgingText, 1 },
    { gOffText, 0 }
};

/* JP: ON(エージング以外、3人出撃時のみ)
 * EN: ON (except aging; only with 3 deployed) */
const char gOnExceptAgingText[40] = "ON(\245\250\241\274\245\270\245\363\245\260\260\312\263\260\241\2423\277\315\275\320\267\342\273\376\244\316\244\337)";

/* JP: PCを+1
 * EN: PC +1 */
const char gPcPlusOneTitleText[8] = "PC\244\362+1";

const struct OvTextRow gControlRows[4] = {
    { gNormalText, 0 },
    { gControlAllyText, 1 },
    { gAllControlledText, 2 },
    { gAllOnAlertText, 3 }
};

/* JP: 全員警戒
 * EN: All on alert */
const char gAllOnAlertText[16] = "\301\264\260\367\267\331\262\374";

/* JP: 全員操作
 * EN: All controlled */
const char gAllControlledText[16] = "\301\264\260\367\301\340\272\356";

/* JP: 味方を操作
 * EN: Control allies */
const char gControlAllyText[16] = "\314\243\312\375\244\362\301\340\272\356";

/* JP: 操作
 * EN: Control */
const char gControlTitleText[8] = "\301\340\272\356";

const struct OvTextRow gLinkRateRows[2] = {
    { gNormalText, 0 },
    { gAlwaysLinkText, 1 }
};

/* JP: 必ず連携が発生
 * EN: Link always occurs */
const char gAlwaysLinkText[16] = "\311\254\244\272\317\242\267\310\244\254\310\257\300\270";

/* JP: 連携発生率
 * EN: Link occurrence rate */
const char gLinkRateTitleText[16] = "\317\242\267\310\310\257\300\270\316\250";

const struct OvTextRow gAnimaAwakeningRows[2] = {
    { gNormalText, 0 },
    { gAnimaFestivalText, 1 }
};

/* JP: アニマ祭り(常に最大値&必殺技無限)
 * EN: Anima festival (always max, unlimited special attacks) */
const char gAnimaFestivalText[40] = "\245\242\245\313\245\336\272\327\244\352(\276\357\244\313\272\307\302\347\303\315&\311\254\273\246\265\273\314\265\270\302)";

/* JP: アニマ覚醒
 * EN: Anima awakening */
const char gAnimaAwakeningTitleText[16] = "\245\242\245\313\245\336\263\320\300\303";

const struct OvTextRow gCursorMemoryRows[2] = {
    { gOnText, 0 },
    { gOffText, 1 }
};

/* JP: カーソル記憶
 * EN: Cursor memory */
const char gCursorMemoryTitleText[16] = "\245\253\241\274\245\275\245\353\265\255\262\261";

const struct OvTextRow gSubtitlesRows[2] = {
    { gOnText, 1 },
    { gOffText, 0 }
};

/* JP: 字幕
 * EN: Subtitles */
const char gSubtitlesTitleText[8] = "\273\372\313\353";

const struct OvTextRow gEnemyAddRows[5] = {
    { gNoneText, 0 },
    { gEnemyAdd1Text, 1 },
    { gEnemyAdd2Text, 2 },
    { gEnemyAdd3Text, 3 },
    { gEnemyAdd4Text, 4 }
};

const char gEnemyAdd4Text[8] = "4";

const char gEnemyAdd3Text[8] = "3";

const char gEnemyAdd2Text[8] = "2";

const char gEnemyAdd1Text[8] = "1";

/* JP: 無し
 * EN: None */
const char gNoneText[8] = "\314\265\244\267";

/* JP: エネミー追加
 * EN: Enemy add */
const char gEnemyAddTitleText[16] = "\245\250\245\315\245\337\241\274\304\311\262\303";

const struct OvTextRow gMainLoopRows[3] = {
    { gResultScreenOffText, 0 },
    { gAgingAutoText, 1 },
    { gResultScreenOnText, 2 }
};

/* JP: リザルト画面有り
 * EN: Result screen on */
const char gResultScreenOnText[24] = "\245\352\245\266\245\353\245\310\262\350\314\314\315\255\244\352";

/* JP: エージング(全自動&リザルト画面無し)
 * EN: Aging (fully automatic, no result screen) */
const char gAgingAutoText[40] = "\245\250\241\274\245\270\245\363\245\260(\301\264\274\253\306\260&\245\352\245\266\245\353\245\310\262\350\314\314\314\265\244\267)";

/* JP: リザルト画面無し
 * EN: Result screen off */
const char gResultScreenOffText[24] = "\245\352\245\266\245\353\245\310\262\350\314\314\314\265\244\267";

/* JP: メインループ
 * EN: Main loop */
const char gMainLoopTitleText[16] = "\245\341\245\244\245\363\245\353\241\274\245\327";

const char gListCountAssertText[48] = "pFix->nListNum < (int)NUM_OF(pFix->anList)";

const char gTestSourceFile[16] = "test.euc.c";

const char gMemModuleName[8] = "mem";

const char gDebugInitFunctionName[16] = "DebugInit()";

const char gDebugExitFunctionName[32] = "DebugExit::XenoActorDestroy()";

const char gNameAndTagFormat[8] = "%s [%s]";

const char gLoopCountFormat[24] = "Loop:%d(W:%d L:%d)";

/* JP: 常駐リソース読み直し
 * EN: Reload resident resources */
const char gResidentReloadText[24] = "\276\357\303\363\245\352\245\275\241\274\245\271\306\311\244\337\304\276\244\267";

StudioStartupBlock gBattleBenchBlock = { 0, 0, { 0 }, { 0 }, { 0, 1, 0, 0, 0 } };

struct OvTextBlock gHitMenuBlock = { 0, gHitTitleText, gHitRows, 3, debugMenuNoopHead, ringCursorMove };

struct OvTextBlock gEncounterMenuBlock = { 0, gEncounterTitleText, gEncounterRows, 4, debugMenuNoopHead, ringCursorMove };

struct OvTextBlock gMvsSelectMenuBlock = { 0, gMvsSelectTitleText, gMvsSelectRows, 3, debugMenuNoopHead, ringCursorMove };

struct OvTextBlock gFullHpAtStartMenuBlock = { 0, gFullHpAtStartTitleText, gFullHpAtStartRows, 2, debugMenuNoopHead, ringCursorMove };

struct OvTextBlock gPcPlusOneMenuBlock = { 1, gPcPlusOneTitleText, gPcPlusOneRows, 2, debugMenuNoopHead, ringCursorMove };

struct OvTextBlock gControlMenuBlock = { 0, gControlTitleText, gControlRows, 4, debugMenuNoopHead, ringCursorMove };

struct OvTextBlock gLinkRateMenuBlock = { 0, gLinkRateTitleText, gLinkRateRows, 2, debugMenuNoopHead, ringCursorMove };

struct OvTextBlock gAnimaAwakeningMenuBlock = { 0, gAnimaAwakeningTitleText, gAnimaAwakeningRows, 2, debugMenuNoopHead, ringCursorMove };

struct OvTextBlock gCursorMemoryMenuBlock = { 0, gCursorMemoryTitleText, gCursorMemoryRows, 2, debugMenuNoopHead, ringCursorMove };

struct OvTextBlock gSubtitlesMenuBlock = { 0, gSubtitlesTitleText, gSubtitlesRows, 2, debugMenuNoopHead, ringCursorMove };

struct OvTextBlock gEnemyAddMenuBlock = { 0, gEnemyAddTitleText, gEnemyAddRows, 5, debugMenuNoopHead, ringCursorMove };

struct OvTextBlock gMainLoopMenuBlock = { 0, gMainLoopTitleText, gMainLoopRows, 3, debugMenuNoopHead, ringCursorMove };

s32 gBattleBenchTiming[2] = { 60, 2 };

s32 gBattleBenchTimerSlots[4] = { 0 };
