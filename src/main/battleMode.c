#include "common.h"

typedef int s32;

typedef signed char s8;

typedef unsigned char u8;

/* The xgl camera fields this file touches (the full struct is in main/xgl_2.h). */
struct XglCamera {
    unsigned int active;
    unsigned int cameraState;
};

/* battleMode values, set by battleEnterModeZero, battleEnterModeOne and battleEnterModeTwo. */
enum {
    BATTLE_MODE_ZERO,
    BATTLE_MODE_ONE,
    BATTLE_MODE_TWO
};

/* Battle mode block at 0x3E0170: the mode byte, the two actor slots of the shot, the camera phase bytes and the suspend byte. */
typedef struct BattleModeState {
    s8 battleMode;      /* +0x00: BATTLE_MODE_ZERO, BATTLE_MODE_ONE or BATTLE_MODE_TWO (set by battleEnterModeZero/One/Two) */
    s8 firstActorSlot;  /* +0x01 */
    s8 secondActorSlot; /* +0x02 */
    u8 nextSyncMode;    /* +0x03 (gBattlePhase): copied to syncMode before cameraSyncMove */
    u8 syncMode;        /* +0x04 (gBattleSyncMode) */
    s8 suspended;       /* +0x05: nonzero skips the battle update */
    u8 unk_06[10];
} BattleModeState;

extern BattleModeState gBattleModeActors;
extern s8 gBattlePhase[];
extern s8 gBattleSyncMode[];
static s8 gBattleRecord[0xA0];
extern s32 gCameraSlotPointers[];
void *memset(void *, s32, s32);

typedef struct BattleProbeRecord {
    float distance; /* +0x00 */
    s32 unk04;
    s32 *actorRef; /* +0x08 */
    s32 unk0C;
} BattleProbeRecord;

void unitMotionResultGet(BattleProbeRecord *probe, s32 actor);
s32 roboCurrentMotionActorGet(s32 actor);

/* Returns the motion actor of an actor slot: mode 0 reads it from the probe record that unitMotionResultGet (unitMotionResultGet of the
 * overlay) fills, mode 1 asks the E.S. code (roboCurrentMotionActorGet); 0 in any other mode. Called by the battle actor code. */
s32 battleSlotMotionActorGet(s32 actor) {
    BattleProbeRecord probe;

    if (gBattleModeActors.battleMode == BATTLE_MODE_ZERO) {
        unitMotionResultGet(&probe, actor);
        if (probe.actorRef != 0 && *probe.actorRef != 0) {
            return *probe.actorRef;
        }
        return 0;
    }
    if (gBattleModeActors.battleMode == BATTLE_MODE_ONE) {
        return roboCurrentMotionActorGet(actor);
    }
    return 0;
}

s32 sefReadProbePoint(s32, s32, s32, s32);

/* Reads the probe point of actor at pose into outMatrix through sefReadProbePoint; returns whether it returned nonzero. */
s32 battleActorMatrixLoad(s32 outMatrix, s32 actor, s32 pose) {
    return sefReadProbePoint(actor, pose, outMatrix, 1) != 0;
}

void roboCurrentPercentRatio(s32 actor, float *distance, float *height);

/* Returns the radius of an actor slot: mode 0 takes the size of the probe record (unitMotionResultGet), mode 1 the distance from
 * roboCurrentPercentRatio (E.S. code); 0.5 in any other mode. actorSlotLoad stores it as the slot radius. */
float battleSlotRadiusGet(s32 actor) {
    BattleProbeRecord probe;
    float distance;
    float height;

    if (gBattleModeActors.battleMode == BATTLE_MODE_ZERO) {
        unitMotionResultGet(&probe, actor);
        return probe.distance;
    }
    if (gBattleModeActors.battleMode == BATTLE_MODE_ONE) {
        roboCurrentPercentRatio(actor, &distance, &height);
        return distance;
    }
    return 0.5f;
}

s32 unitMotionFlagBitsGet();

/* Probe of the slot level: unitMotionFlagBitsGet() in battle mode 0, else 0. actorSlotLoad stores it as the slot level. */
s32 battleSlotLevelGet(void) {
    if (gBattleModeActors.battleMode == BATTLE_MODE_ZERO) {
        return unitMotionFlagBitsGet();
    }
    return 0;
}

s32 roboCurrentBattleKeyGet();

/* Probe of the slot extent: roboCurrentBattleKeyGet(actorSlotIndex, 1) in battle mode 1 (E.S. battle), else 0. actorSlotLoad stores it as the slot extent. */
s32 battleSlotExtentGet(s32 actorSlotIndex) {
    if (gBattleModeActors.battleMode == BATTLE_MODE_ONE) {
        return roboCurrentBattleKeyGet(actorSlotIndex, 1);
    }
    return 0;
}

void battleResetState(void);

/* Clears the first six bytes of the mode block and the battle record, sets BATTLE_MODE_ZERO and resets the battle state. */
void battleEnterModeZero(void) {
    memset(&gBattleModeActors, 0, 6);
    memset(gBattleRecord, 0, 0xA0);
    gBattleModeActors.battleMode = BATTLE_MODE_ZERO;
    battleResetState();
}

/* Clears the first six bytes of the mode block and the battle record, sets BATTLE_MODE_ONE and resets the battle state. */
void battleEnterModeOne(void) {
    memset(&gBattleModeActors, 0, 6);
    memset(gBattleRecord, 0, 0xA0);
    gBattleModeActors.battleMode = BATTLE_MODE_ONE;
    battleResetState();
}

/* Clears the first six bytes of the mode block and the battle record, sets BATTLE_MODE_TWO and resets the battle state. */
void battleEnterModeTwo(void) {
    memset(&gBattleModeActors, 0, 6);
    memset(gBattleRecord, 0, 0xA0);
    gBattleModeActors.battleMode = BATTLE_MODE_TWO;
    battleResetState();
}

s32 battleCamShotControlReset();
s32 actorSlotsInit();
s32 battleCameraRecordReset();
s32 battleRecordReset();
s32 camShotStateReset();
s32 cameraSlotsSelect();
s32 cameraPendingClear();
s32 cameraWaveSlotsClear();
s32 cameraForgetLookAtActor();
struct XglCamera *xglStudioGetCamera2(s32);

/* Common reset of the battle camera state (shot control, camera slots, tables and pending values, shot state, actor slots), called by battleEnterModeZero, battleEnterModeOne and battleEnterModeTwo. */
void battleResetState(void) {
    gBattleSyncMode[0] = -1;
    xglStudioGetCamera2(0)->cameraState = 4;
    cameraSlotsSelect();
    battleCamShotControlReset();
    battleCameraRecordReset();
    cameraWaveSlotsClear();
    cameraForgetLookAtActor();
    cameraPendingClear();
    battleRecordReset();
    camShotStateReset();
    actorSlotsInit();
}

s32 cameraPendingRestore();
s32 actorSlotsLoadAll();
s32 camShotResume();
s32 camShotUpdate();
void battlePhaseDispatch(void);
void cameraWaveSlotsUpdate(void);
s32 cameraSyncMove();

/* Per-frame update of the battle camera: does nothing while the block is suspended. Otherwise it selects the camera slots, restores the pending
 * values, loads the actor slots, runs the shot commands and their points, dispatches the camera phase, updates the camera slots and
 * copies nextSyncMode to syncMode before cameraSyncMove. */
void battleCameraUpdate(void) {
    if (gBattleModeActors.suspended != 0) {
        return;
    }
    cameraSlotsSelect();
    cameraPendingRestore();
    actorSlotsLoadAll();
    camShotResume();
    camShotUpdate();
    battlePhaseDispatch();
    cameraWaveSlotsUpdate();
    gBattleModeActors.syncMode =
        gBattleModeActors.nextSyncMode;
    cameraSyncMove();
}

/* Stores isPending in the mode block byte at +0x05 (suspended): nonzero makes battleCameraUpdate skip the camera update, i.e. the camera director stops. This is not an event flag. */
void battleCameraSuspend(s8 isPending) {
    gBattleSyncMode[1] = isPending;
}

void actorSlotsClearFlags();

/* Clears the loaded bits of the actor slots (actorSlotsClearFlags). */
void battleActorSlotsClearFlags(void) {
    actorSlotsClearFlags();
}

void actorSlotsSetReady();
void camShotSuspend();
void camShotReset();

/* Stores the camera phase in the next-sync-mode byte (+0x03) and marks the actor slots ready. Phase 1 also suspends shot submissions and resets the shot. */
void battleCameraSetPhase(s32 nextBattlePhase) {
    gBattlePhase[0] = nextBattlePhase;
    actorSlotsSetReady();
    if (nextBattlePhase != 1) {
        return;
    }
    camShotSuspend();
    camShotReset();
}

/* Stores the two battle actor slots in the mode block (+0x01 and +0x02). */
void battleSetActorSlots(s8 firstActorSlot, s8 secondActorSlot) {
    gBattleModeActors.firstActorSlot = firstActorSlot;
    gBattleModeActors.secondActorSlot = secondActorSlot;
}

/* Returns the 0xA0-byte battle record gBattleRecord. */
void *battleGetRecord(void) {
    return gBattleRecord;
}

s32 cameraTracksUpdate();
void cameraAnimUpdate(struct CameraAnim *anim);
void battleCameraFramingUpdate(struct TiRingSource *ringSource);

/* Dispatches the camera phase byte gBattlePhase[0]: phases 1 and 2 run cameraTracksUpdate, phase 3 runs cameraAnimUpdate
 * on gBattleRecord and phase 4 runs battleCameraFramingUpdate (its result is unused). */
void battlePhaseDispatch(void) {
    switch (gBattlePhase[0]) {
    case 1:
    case 2:
        cameraTracksUpdate();
        break;
    case 3:
        /* kept: gBattleRecord is viewed as the CameraAnim that cameraAnimUpdate takes (tu265.c). */
        cameraAnimUpdate((struct CameraAnim *) gBattleRecord);
        break;
    case 4:
        /* kept: battleCameraFramingUpdate is called through an s32-returning pointer and its result is tested. */
        if (((s32 (*)(s8 *battleRecord)) battleCameraFramingUpdate)(gBattleRecord) != 0) {
            /* the finished step has no handler here (a compiled-out report) */
        }
        break;
    }
}

s32 xglMatrixStackSetCameraView(s32, s32);

/* Builds the camera view matrix: xglMatrixStackSetCameraView saves it from gCameraSlotPointers[0] (offset) and [1] (angles). */
void battleCameraViewBuild(void) {
    xglMatrixStackSetCameraView(gCameraSlotPointers[0], gCameraSlotPointers[1]);
}

BattleModeState gBattleModeActors = { 0 };
