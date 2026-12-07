#include "common.h"
#include "main/battleCamShot.h"
#include "shared.h"

/* Battle camera director of the main executable: the camera shots (a command stream and a name each), the lists they are
   picked from at random, and the submitters that start them for one or two actor slots. */

void cameraViewFitProjectPoint(char *dst, const char *src);
int xglVectorMulMat(char *destination, const char *format, ...);
static char gCameraViewBuffer[64];
void xglMatrixStackUnit(void);
void xglMatrixStackRotX(f32 angle);
void xglMatrixStackRotY(f32 angle);
void xglMatrixStackTrans(DoublewordAlignedVector4 *translation);
void xglMatrixStackSave(f32 *matrix);

/* Builds the camera view matrix (identity, rotate by -angles[0] about X and -angles[1] about Y, translate by -offset)
   and saves its 16 floats into gCameraViewBuffer, a 64-byte static that is really the camera view buffer (xglVectorMulMat below also takes it as its "format"). */
void xglMatrixStackSetCameraView(Vector4 *cameraPosition, f32 *angles) {
    DoublewordAlignedVector4 translation = {-cameraPosition->x, -cameraPosition->y, -cameraPosition->z, 1.0f};

    xglMatrixStackUnit();
    xglMatrixStackRotX(-angles[0]);
    xglMatrixStackRotY(-angles[1]);
    xglMatrixStackTrans(&translation);
    xglMatrixStackSave((f32 *) gCameraViewBuffer);
}

/* Calls xglVectorMulMat(outProjected, gCameraViewBuffer, name). The declaration above is printf-like and unproven; nothing here is text. */
void cameraViewFitProjectPoint(char *outProjected, const char *name)
{
    xglVectorMulMat(outProjected, gCameraViewBuffer, name);
}

extern unsigned char gBattleCamShotControlStorage[];

typedef int s32;

s32 memset(void *, s32, s32);

/* Clears the 0x50-byte camera shot control block. */
void battleCamShotControlReset(void) {
    memset(gBattleCamShotControlStorage, 0, 0x50);
}

/* One camera shot: its command stream (floats) and its name ("c03", "r80", ...). */
typedef struct CamShotEntry {
    f32 *shotStream;
    const char *shotName;
} CamShotEntry;

/* Camera shot control block at gBattleCamShotControlStorage (gBattleCamShotControl): the current shot, its command cursor and the random pick state; tu239 views the same block. */
typedef struct BattleCamShotControl {
    u8 shotFlags; /* 0x00: bit 0x2 suspends shot submissions; bit 0x1 is tu239's */
    unsigned char unk_01[0x1];
    s16 waitFrames; /* 0x02: cleared by camShotSet, counted by the wait command */
    s32 lastModeLineId;        /* 0x04: last shot picked by the mode submitter */
    s32 lastLineId;            /* 0x08: shot picked by the last submission (tu239) */
    void *queue;               /* 0x0C: the shot list last submitted */
    f32 *currentShot;     /* 0x10: stream of the running shot */
    f32 *shotCursor;        /* 0x14: command cursor, starts at the stream and is advanced by camShotRunCommands (camShotRefreshActorModes copies currentShot here) */
    const char *shotName; /* 0x18: name of the running shot, the empty shot after camShotReset */
} BattleCamShotControl;

/* shotFlags bit 0x2: shot submissions are suspended. */
#define CAM_SHOT_SUSPENDED 0x2

/* Table at gBattleModeActors: bytes 1 and 2 select the two actors that camShotRefreshActorModes refreshes. */
typedef struct CamShotActorTable {
    u8 unk_00;
    u8 actorIndexA;                 /* +0x01 */
    u8 actorIndexB;                 /* +0x02 */
} CamShotActorTable;

/* Actor view: the mode word at +0x4F4 that XenoActorSetMode takes (xenoActor.h names it unmodeled_4f4). */
typedef struct CamShotActor {
    u8 unk_00[0x4F4];
    s16 actorMode;                       /* +0x4F4 */
} CamShotActor;

extern unsigned char gBattleModeActors[];

#define gBattleCamShotControl (*(BattleCamShotControl *) gBattleCamShotControlStorage)
#define gCamShotActorTable (*(CamShotActorTable *) gBattleModeActors)

/* Runs the pending shot commands, then clears the suspend bit. */
void camShotResume(void) {
    camShotRunCommands();
    gBattleCamShotControl.shotFlags &= ~CAM_SHOT_SUSPENDED;
}

/* Suspends shot submissions by setting the suspend bit. */
void camShotSuspend(void) {
    gBattleCamShotControl.shotFlags |= CAM_SHOT_SUSPENDED;
}

/* Clears the current shot and its cursor and names the shot "No camera". */
void camShotReset(void) {
    gBattleCamShotControl.currentShot = 0;
    gBattleCamShotControl.shotCursor = 0;
    /* JP: カメラ無し
     * EN: No camera (name of the empty shot) */
    gBattleCamShotControl.shotName = "\245\253\245\341\245\351\314\265\244\267";
}

CamShotEntry *camShotPickRandom(CamShotEntry **shotList);
void camShotApplyPicked(CamShotEntry *pickedShot, s32 actorSlotA, s32 actorSlotB);

/* Sets the actor slots, then (unless submissions are suspended) remembers shotList and starts one random shot of it. */
void camShotSubmitRandom(CamShotEntry **shotList, s32 actorSlotA, s32 actorSlotB) {
    extern s32 battleSetActorSlots();
    CamShotEntry *pickedShot;

    battleSetActorSlots(actorSlotA, actorSlotB);
    if (!(gBattleCamShotControl.shotFlags & CAM_SHOT_SUSPENDED)) {
        gBattleCamShotControl.queue = shotList;
        pickedShot = camShotPickRandom(shotList);
        camShotApplyPicked(pickedShot, actorSlotA, actorSlotB);
    }
}

extern s32 battleSetActorSlots(s32, s32);
void camShotSet(f32 *shotStream, const char *shotName);
void cameraViewFitSetMargins(f32, f32);
void cameraTablesClear(void);

/* Sets the actor slots, then (unless submissions are suspended) starts the picked shot, sets the 0.7/0.55 scale and clears the camera tables. */
void camShotApplyPicked(CamShotEntry *pickedShot, s32 actorSlotA, s32 actorSlotB) {
    battleSetActorSlots(actorSlotA, actorSlotB);
    if (gBattleCamShotControl.shotFlags & CAM_SHOT_SUSPENDED) {
        return;
    }
    camShotSet(pickedShot->shotStream, pickedShot->shotName);
    cameraViewFitSetMargins(0.7f, 0.55f);
    cameraTablesClear();
}

/* Enters camera phase 2, makes the shot current (stream, cursor and name) and clears the wait counter. */
void camShotSet(f32 *shotStream, const char *shotName) {
    extern void battleCameraSetPhase();
    battleCameraSetPhase(2);
    gBattleCamShotControl.shotName = shotName;
    gBattleCamShotControl.currentShot = shotStream;
    gBattleCamShotControl.waitFrames = 0;
    gBattleCamShotControl.shotCursor = shotStream;
}

s32 xglSRand();

/* Returns one shot of the null-terminated shotList, chosen by xglSRand modulo the list length. */
CamShotEntry *camShotPickRandom(CamShotEntry **shotList) {
    CamShotEntry **cursor;
    s32 randomRoll;
    s32 candidateCount;

    candidateCount = 0;
    if (shotList[0] != 0) {
        cursor = shotList;
        do {
            cursor += 1;
            candidateCount += 1;
        } while (cursor[0] != 0);
    }
    randomRoll = xglSRand();
    return shotList[randomRoll % candidateCount];
}

s32 XenoActorSetMode();
void *actorSlotGetActor();

/* Copies the current shot to the cursor, then re-applies the mode of the two actors of the shot. */
void camShotRefreshActorModes(void) {
    CamShotActorTable *actorTable = &gCamShotActorTable;
    BattleCamShotControl *shotControl = &gBattleCamShotControl;
    CamShotActor *actorA;
    CamShotActor *actorB;

    shotControl->shotCursor = shotControl->currentShot;
    actorA = actorSlotGetActor(actorTable->actorIndexA);
    if (actorA != 0) {
        XenoActorSetMode(actorA, actorA->actorMode);
    }
    actorB = actorSlotGetActor(actorTable->actorIndexB);
    if (actorB != 0) {
        XenoActorSetMode(actorB, actorB->actorMode);
    }
}

s32 camShotBegin();

/* Shot command 2 (start): one argument, the shot flags, passed to camShotBegin. Returns the next command. */
void *camCmdStart(f32 *cmdArgs) {
    camShotBegin((s32) cmdArgs[0]);
    return cmdArgs + 1;
}

s32 camShotSetLookAt(f32, f32, f32, f32);

/* Shot command 3 (look-at point): blend, x, y, z, passed to camShotSetLookAt. */
void *camCmdLookAt(f32 *cmdArgs) {
    camShotSetLookAt(cmdArgs[0], cmdArgs[1], cmdArgs[2], cmdArgs[3]);
    return cmdArgs + 4;
}

s32 camShotSetEye(f32, f32, f32, f32);

/* Shot command 4 (eye point): blend, x, y, z, passed to camShotSetEye. */
void *camCmdEye(f32 *cmdArgs) {
    camShotSetEye(cmdArgs[0], cmdArgs[1], cmdArgs[2], cmdArgs[3]);
    return cmdArgs + 4;
}

void camShotSetMove(s32, s32);

/* Shot command 5 (move): curve kind and frame count, passed to camShotSetMove. */
void *camCmdMove(f32 *cmdArgs) {
    camShotSetMove((s32) cmdArgs[0], (s32) cmdArgs[1]);
    return cmdArgs + 2;
}

void camShotSetRoll(f32);

/* Shot command 6 (roll): one angle in radians, passed to camShotSetRoll. */
void *camCmdRoll(f32 *cmdArgs) {
    camShotSetRoll(cmdArgs[0]);
    return cmdArgs + 1;
}

/* Shot command 1 (wait): the first call loads the frame count from the argument, later calls count it down. While the count
   is positive the command repeats (returns cmdArgs - 1); at zero the stream moves on. */
void *camCmdWait(f32 *cmdArgs) {
    if (gBattleCamShotControl.waitFrames <= 0) {
        gBattleCamShotControl.waitFrames = (s16) cmdArgs[0];
    } else {
        gBattleCamShotControl.waitFrames = gBattleCamShotControl.waitFrames - 1;
    }
    if (gBattleCamShotControl.waitFrames > 0) {
        return cmdArgs - 1;
    }
    return cmdArgs + 1;
}

void camShotSetupPair(s32 actorSlotA, s32 actorSlotB);
void camShotPlayRandomLine(s32 firstActorSlot, s32 secondActorSlot);
void camShotSubmitRandomClearA(s32 actorSlotA, s32 actorSlotB);
void camShotSubmitModeShot(void);
void camShotSubmitModeAndMark(s32 mode);

/* Resets the shot submitters: each is called once with zero arguments. */
void camShotSubmittersReset(void) {
    camShotSetupPair(0, 0);
    camShotSubmitRandomClearA(0, 0);
    camShotPlayRandomLine(0, 0);
    camShotSubmitModeAndMark(0);
    camShotSubmitModeShot();
}

extern void *(*gBattleCamShotCommandHandlers[8])(f32 *cmdArgs);

/* Runs the shot command stream from the cursor: each code word dispatches through gBattleCamShotCommandHandlers and returns the next
   position, stopping at the end or at a code outside 1 to 6. */
void camShotRunCommands(void) {
    f32 *cmdArgs;
    f32 *nextCmd;

    if (gBattleCamShotControl.shotCursor == 0) {
        return;
    }
    if ((unsigned int) ((s32) *gBattleCamShotControl.shotCursor - 1) >= 6) {
        gBattleCamShotControl.shotCursor = 0;
        return;
    }
    /* kept: the goto into the loop body decides the emitted loop shape */
    goto runCommand;
    do {
        nextCmd = 0;
    runCommand:
        cmdArgs = gBattleCamShotControl.shotCursor;
        nextCmd = (*gBattleCamShotCommandHandlers[(s32) *cmdArgs])(cmdArgs + 1);
        gBattleCamShotControl.shotCursor = nextCmd;
        if (nextCmd == 0 || nextCmd == cmdArgs) {
            return;
        }
        if ((unsigned int) ((s32) *nextCmd - 1) >= 6) {
            gBattleCamShotControl.shotCursor = 0;
            return;
        }
    } while (1);
}

void *battleGetRecord();
static s32 gCamShotIndexEnabled;
static s32 gCamShotLastTargetId;
/* Scale pending flag: battleCameraRecordReset sets it, battleCameraRecordSetScale clears it, camShotApplyPendingScale checks it. (A file-local symbol of the object, so its name cannot change in this copy.) */
static s32 gCamShotScalePending;

/* The battle camera record that battleGetRecord returns (global gBattleRecord: field of view, distance, scale and actor pair);
   camShotSetupPair, battleCameraRecordReset and battleCameraRecordSetScale all use this one type. */
typedef struct BattleCameraRecord {
    f32 unk_00; /* +0x00: set by battleCameraRecordSetScale */
    f32 unk_04; /* +0x04: set by battleCameraRecordSetScale */
    f32 unk_08; /* +0x08: set by battleCameraRecordSetScale */
    u8 unk_0C[0x10 - 0x0C];
    f32 unk_10; /* +0x10: set by battleCameraRecordSetScale */
    f32 unk_14; /* +0x14: set by battleCameraRecordSetScale */
    u8 unk_18[0x20 - 0x18];
    f32 unk_20;     /* set from 0.6981312f (camShotSetupPair, battleCameraRecordReset) */
    s32 actorSlotA; /* +0x24 */
    s32 actorSlotB; /* +0x28 */
    f32 unk_2C;     /* set to 13.0f */
    u8 unk_30[0x50 - 0x30];
    s16 unk_50; /* +0x50: set to 45 by battleCameraRecordReset */
    u8 unk_52[0x56 - 0x52];
    union {
        s16 unk_56; /* +0x56: set by battleCameraRecordSetScale */
        u16 unk_56Unsigned;
    } halfword56;
    u8 unk_58[0x60 - 0x58];
} BattleCameraRecord;

/* Clears the battle camera record and the shot state; the record gets the default angle and 45 at +0x50, and the
   scale pending flag is set. */
void battleCameraRecordReset(void) {
    BattleCameraRecord *battleRecord;

    battleRecord = battleGetRecord();
    memset(battleRecord, 0, sizeof(BattleCameraRecord));
    battleRecord->unk_20 = 0.6981312037f;
    battleRecord->unk_50 = 45;
    gCamShotScalePending = 1;
    gCamShotIndexEnabled = 0;
    gCamShotLastTargetId = 0;
}

/* Stores one scale record into the battle record: the mode halfword at +0x56 and the five scale floats, then clears
   gCamShotScalePending. The stores take the floats in the callee's order (see camShotApplyPendingScale for the caller's order). */
void battleCameraRecordSetScale(s32 scaleMode, f32 scaleA, f32 scaleB, f32 scaleC, f32 scaleD, f32 scaleE) {
    BattleCameraRecord *battleRecord;

    battleRecord = battleGetRecord();
    battleRecord->unk_14 = scaleB;
    battleRecord->unk_00 = scaleC;
    battleRecord->unk_04 = scaleD;
    battleRecord->unk_08 = scaleE;
    battleRecord->halfword56.unk_56 = scaleMode;
    battleRecord->unk_10 = scaleA;
    gCamShotScalePending = 0;
}

/* Sets the SoroMode flag, which lets camShotIndexAllowed accept the index shots for enemy slots. */
void camShotIndexEnable(void) {
    gCamShotIndexEnabled = 1;
}

/* Index shots play only after SoroMode and when the actor slot is 3 or higher (an enemy). */
s32 camShotIndexAllowed(s32 actorSlot) {
    if (gCamShotIndexEnabled == 0) {
        return 0;
    }
    if (actorSlot < 3) {
        return 0;
    }
    return 1;
}

void camShotEnd(void);
void camShotApplyPendingScale(void);

/* Applies a pending scale record, then ends the shot sequence. */
void camShotFinishScene(void) {
    camShotApplyPendingScale();
    camShotEnd();
}

/* Ends the shot sequence: clears the actor slots to 0 and enters camera phase 4. */
void camShotEnd(void) {
    extern s32 battleCameraSetPhase(s32);
    extern s32 battleSetActorSlots(s32, s32);
    battleSetActorSlots(0, 0);
    battleCameraSetPhase(4);
}

void camShotSubmitRandom(CamShotEntry **shotList, s32 actorSlotA, s32 actorSlotB);
extern CamShotEntry *gCamShotTargetSecondaryEntries[];

/* Submits the secondary target list for targetId, for both slots. */
void camShotSubmitTargetSecondary(s32 targetId) {
    camShotSubmitRandom(gCamShotTargetSecondaryEntries, targetId, targetId);
}

extern CamShotEntry *gCamShotTargetPrimaryEntries[];

/* Submits the primary target list for targetId, for both slots. */
void camShotSubmitTargetPrimary(s32 targetId) {
    camShotSubmitRandom(gCamShotTargetPrimaryEntries, targetId, targetId);
}

extern CamShotEntry *gCamShotSlotPairNoLevelLowSlotEntries[];
extern CamShotEntry *gCamShotSlotPairNoLevelHighSlotEntries[];
extern CamShotEntry *gCamShotSlotPairLowLevelLowSlotEntries[];
extern CamShotEntry *gCamShotSlotPairLowLevelHighSlotEntries[];
extern CamShotEntry *gCamShotSlotPairHighLevelLowSlotEntries[];
extern CamShotEntry *gCamShotSlotPairHighLevelHighSlotEntries[];
s32 camShotMaxLevelWith(s32 unusedActorSlotA, s32 actorSlotB);

/* Picks a candidate list by the highest slot value (none, below 257, or higher) and by the actor slot (below 3 is the
   low-slot list). */
void camShotSubmitSlotPairByLevel(s32 actorSlotA, s32 actorSlotB) {
    s32 maxSlotLevel;

    maxSlotLevel = camShotMaxLevelWith(actorSlotA, actorSlotB);
    if (maxSlotLevel <= 0) {
        if (actorSlotA < 3) {
            camShotSubmitRandom(gCamShotSlotPairNoLevelLowSlotEntries, actorSlotA, actorSlotB);
        } else {
            camShotSubmitRandom(gCamShotSlotPairNoLevelHighSlotEntries, actorSlotA, actorSlotB);
        }
    } else {
        if (maxSlotLevel < 257) {
            if (actorSlotA < 3) {
                camShotSubmitRandom(gCamShotSlotPairLowLevelLowSlotEntries, actorSlotA, actorSlotB);
            } else {
                camShotSubmitRandom(gCamShotSlotPairLowLevelHighSlotEntries, actorSlotA, actorSlotB);
            }
        } else {
            if (actorSlotA < 3) {
                camShotSubmitRandom(gCamShotSlotPairHighLevelLowSlotEntries, actorSlotA, actorSlotB);
            } else {
                camShotSubmitRandom(gCamShotSlotPairHighLevelHighSlotEntries, actorSlotA, actorSlotB);
            }
        }
    }
}

extern CamShotEntry *gCamShotLowSlotEntries[];
extern CamShotEntry *gCamShotHighSlotEntries[];

/* Submits the low-slot list when actorSlotA is below 3, the high-slot list otherwise. */
void camShotSubmitIndexEntry(s32 actorSlotA, s32 actorSlotB) {
    if (actorSlotA < 3) {
        camShotSubmitRandom(gCamShotLowSlotEntries, actorSlotA, actorSlotB);
        return;
    }
    camShotSubmitRandom(gCamShotHighSlotEntries, actorSlotA, actorSlotB);
}

extern CamShotEntry *gCamShotIndexFallbackLowSlotEntries[];
extern CamShotEntry *gCamShotIndexFallbackHighSlotEntries[];

/* Submits an index entry when camShotIndexAllowed(actorSlotB) allows it, otherwise a fixed list chosen by the actor slot. */
void camShotSubmitIndexOrRandomEntry(s32 actorSlotA, s32 actorSlotB) {
    if (camShotIndexAllowed(actorSlotB)) {
        camShotSubmitIndexEntry(actorSlotA, actorSlotB);
        return;
    }
    if (actorSlotA < 3) {
        camShotSubmitRandom(gCamShotIndexFallbackLowSlotEntries, actorSlotA, actorSlotB);
    } else {
        camShotSubmitRandom(gCamShotIndexFallbackHighSlotEntries, actorSlotA, actorSlotB);
    }
}

extern CamShotEntry *gCamShotScoredNoLevelEntries[];
extern CamShotEntry *gCamShotScoredLowLevelEntries[];
extern CamShotEntry *gCamShotScoredHighLevelEntries[];

/* Submits a list chosen by the highest slot level: none (0 or below), low (below 0x101) or high. */
void camShotSubmitScoredEntry(s32 actorSlotA, s32 actorSlotB) {
    s32 maxLevel;

    maxLevel = camShotMaxLevelWith(actorSlotA, actorSlotB);
    if (maxLevel <= 0) {
        camShotSubmitRandom(gCamShotScoredNoLevelEntries, actorSlotA, actorSlotB);
        return;
    }
    if (maxLevel < 0x101) {
        camShotSubmitRandom(gCamShotScoredLowLevelEntries, actorSlotA, actorSlotB);
        return;
    }
    camShotSubmitRandom(gCamShotScoredHighLevelEntries, actorSlotA, actorSlotB);
}

extern CamShotEntry *gCamShotTargetTertiaryEntries[];

/* Submits the tertiary target list for targetId, for both slots. */
void camShotSubmitTargetTertiary(s32 targetId) {
    camShotSubmitRandom(gCamShotTargetTertiaryEntries, targetId, targetId);
}

extern DoublewordAlignedVector4 gBattleCameraFacingVectorA;
extern DoublewordAlignedVector4 gBattleCameraFacingVectorB;
extern Vector4 *gCameraAnglePointers[2];
float sinf(float);
void cameraPositionSet(void *table, s32 index, s32 count);
void cameraRotationSet(void *table, s32 index, s32 count);

/* Builds two camera-table vectors from gBattleCameraFacingVectorA and gBattleCameraFacingVectorB (x and y flipped when sinf of the first actor's y is
   negative), sets the camera tables and enters phase 1. */
void battleCameraResetFacing(void) {
    DoublewordAlignedVector4 firstVector;
    DoublewordAlignedVector4 secondVector;
    extern void battleCameraSetPhase();

    firstVector = gBattleCameraFacingVectorA;
    secondVector = gBattleCameraFacingVectorB;
    if (sinf(gCameraAnglePointers[0]->y) < 0.0f) {
        secondVector.x = -secondVector.x;
        firstVector.y = -firstVector.y;
    }
    cameraTablesClear();
    cameraPositionSet(&secondVector, 0, 0);
    cameraPositionSet(&secondVector, 0x14, 0);
    cameraRotationSet(&firstVector, 0, 0);
    cameraRotationSet(&firstVector, 0x14, 0);
    battleCameraSetPhase(1);
}

extern CamShotEntry *gCamShotTargetLatchedEntries[];

/* Submits the latched target list for targetId and remembers targetId as the last target. */
void camShotSubmitTargetLatched(s32 targetId) {
    s32 lastTargetId;

    lastTargetId = targetId;
    camShotSubmitRandom(gCamShotTargetLatchedEntries, lastTargetId, lastTargetId);
    gCamShotLastTargetId = lastTargetId;
}

extern CamShotEntry *gCamShotTargetLatchedSecondEntries[];

/* Submits the second latched target list for targetId and remembers targetId as the last target. */
void camShotSubmitTargetLatchedSecond(s32 targetId) {
    s32 lastTargetId;

    lastTargetId = targetId;
    camShotSubmitRandom(gCamShotTargetLatchedSecondEntries, lastTargetId, lastTargetId);
    gCamShotLastTargetId = lastTargetId;
}

extern CamShotEntry *gCamShotLevelTierAZeroEntries[];
extern CamShotEntry *gCamShotLevelTierALowEntries[];
extern CamShotEntry *gCamShotLevelTierAHighEntries[];

/* Submits the tier A list chosen by the actor's level: none (0 or below), low (below 0x101) or high. */
void camShotSubmitTierA(s32 actorSlot) {
    extern s32 actorSlotGetLevel();
    s32 actorLevel;

    actorLevel = actorSlotGetLevel(actorSlot);
    if (actorLevel <= 0) {
        camShotSubmitRandom(gCamShotLevelTierAZeroEntries, actorSlot, actorSlot);
        return;
    }
    if (actorLevel < 0x101) {
        camShotSubmitRandom(gCamShotLevelTierALowEntries, actorSlot, actorSlot);
        return;
    }
    camShotSubmitRandom(gCamShotLevelTierAHighEntries, actorSlot, actorSlot);
}

extern CamShotEntry *gCamShotLevelTierBZeroEntries[];
extern CamShotEntry *gCamShotLevelTierBLowEntries[];
extern CamShotEntry *gCamShotLevelTierBHighEntries[];

/* Submits the tier B list chosen by the actor's level: none (0 or below), low (below 0x101) or high. */
void camShotSubmitTierB(s32 actorSlot) {
    extern s32 actorSlotGetLevel();
    s32 actorLevel;

    actorLevel = actorSlotGetLevel(actorSlot);
    if (actorLevel <= 0) {
        camShotSubmitRandom(gCamShotLevelTierBZeroEntries, actorSlot, actorSlot);
        return;
    }
    if (actorLevel < 0x101) {
        camShotSubmitRandom(gCamShotLevelTierBLowEntries, actorSlot, actorSlot);
        return;
    }
    camShotSubmitRandom(gCamShotLevelTierBHighEntries, actorSlot, actorSlot);
}

extern CamShotEntry *gCamShotBandTierAFallbackHighSlotEntries[];
extern CamShotEntry *gCamShotBandTierAFallbackLowSlotEntries[];

/* Band entry for one slot: camShotSubmitTierA when camShotIndexAllowed allows it, else a list keyed by the last target
   and the slot side. */
void camShotSubmitTierAWithFallback(s32 actorSlot) {
    if (camShotIndexAllowed(actorSlot)) {
        camShotSubmitTierA(actorSlot);
        return;
    }
    if (actorSlot < 3) {
        camShotSubmitRandom(gCamShotBandTierAFallbackLowSlotEntries, gCamShotLastTargetId, actorSlot);
    } else {
        camShotSubmitRandom(gCamShotBandTierAFallbackHighSlotEntries, gCamShotLastTargetId, actorSlot);
    }
}

extern CamShotEntry *gCamShotBandTierBFallbackSameSideEntries[];
extern CamShotEntry *gCamShotBandTierBFallbackOtherSideEntries[];

/* Band entry for one slot: camShotSubmitTierB when camShotIndexAllowed allows it, else a list keyed by the last target
   and the slot side. */
void camShotSubmitTierBWithFallback(s32 actorSlot) {
    if (camShotIndexAllowed(actorSlot)) {
        camShotSubmitTierB(actorSlot);
        return;
    }
    if (gCamShotLastTargetId < 3 ? actorSlot < 3 : actorSlot >= 3) {
        camShotSubmitRandom(gCamShotBandTierBFallbackSameSideEntries, gCamShotLastTargetId, actorSlot);
    } else {
        camShotSubmitRandom(gCamShotBandTierBFallbackOtherSideEntries, gCamShotLastTargetId, actorSlot);
    }
}

extern CamShotEntry *gCamShotTargetIfSetEntries[];

/* Submits the target-if-set list for targetId, for both slots. */
void camShotSubmitTargetIfSet(s32 targetId) {
    camShotSubmitRandom(gCamShotTargetIfSetEntries, targetId, targetId);
}

extern CamShotEntry *gCamShotNotAllFlaggedEntries[];

/* Submits the not-all-flagged list for slot 0. */
void camShotSubmitNotAllFlagged(void) {
    camShotSubmitRandom(gCamShotNotAllFlaggedEntries, 0, 0);
}

extern CamShotEntry *gCamShotAllFlaggedEntries[];

/* Submits the all-flagged list for slot 3. */
void camShotSubmitAllFlagged(void) {
    camShotSubmitRandom(gCamShotAllFlaggedEntries, 3, 3);
}

/* Largest actorSlotGetLevel() over actor slots 3 to 7. */
s32 camShotMaxEnemyLevel(void) {
    extern s32 actorSlotGetLevel(s32);
    s32 slotLevel;
    s32 checkedActorSlot;
    s32 nextActorSlot;
    s32 maxSlotLevel;

    nextActorSlot = 3;
    maxSlotLevel = 0;
    do {
        checkedActorSlot = nextActorSlot;
        nextActorSlot += 1;
        slotLevel = actorSlotGetLevel(checkedActorSlot);
        if (maxSlotLevel < slotLevel) {
            maxSlotLevel = slotLevel;
        }
    } while (nextActorSlot < 8);
    return maxSlotLevel;
}

/* Larger of actorSlotGetLevel() and actorSlotGetLevel(actorSlotB). */
s32 camShotMaxLevelWith(s32 unusedActorSlotA, s32 actorSlotB) {
    extern s32 actorSlotGetLevel();
    s32 levelA;
    s32 levelB;

    levelA = actorSlotGetLevel();
    levelB = actorSlotGetLevel(actorSlotB);
    return (levelA >= levelB) ? levelA : levelB;
}

extern Vector4 gBattleSpecialMoveUpdateVectors[];
extern Vector4 gBattleSpecialMoveSelectVectors[];
void cameraFovSet(f32 scale, s32 mode, s32 index);

/* Scene camera and phase setup: clears the camera tables, applies the two vector sets for slots 0 and 30 (5 items each)
   and the 1.134 scale, then enters phase 1. */
void battleCameraSetupSpecialMove(void) {
    extern void battleCameraSetPhase();

    cameraTablesClear();
    cameraPositionSet(&gBattleSpecialMoveUpdateVectors[0], 0, 5);
    cameraPositionSet(&gBattleSpecialMoveUpdateVectors[1], 30, 5);
    cameraRotationSet(&gBattleSpecialMoveSelectVectors[0], 0, 5);
    cameraRotationSet(&gBattleSpecialMoveSelectVectors[1], 30, 5);
    cameraFovSet(1.134463191f, 0, 5);
    battleCameraSetPhase(1);
}

typedef struct CamShotScaleEntry {
    f32 scaleA; /* +0x00 */
    f32 scaleB; /* +0x04 */
    f32 unk_08[2];
    f32 scaleC; /* +0x10 */
    f32 scaleD; /* +0x14 */
    f32 scaleE; /* +0x18 */
    f32 unk_1C;
    s32 scaleMode; /* +0x20 */
    s32 unk_24[3];
} CamShotScaleEntry;

extern CamShotScaleEntry gCamShotScaleNoLevelRecord;
extern CamShotScaleEntry gCamShotScaleLevelRecord;

/* Applies the scale record when gCamShotScalePending is set: a random sign flips scaleB and scaleC, and the record chosen by
   camShotMaxEnemyLevel goes to battleCameraRecordSetScale. */
void camShotApplyPendingScale(void) {
    u16 randomBit;
    f32 sign;
    s32 activeSlotValue;

    if (gCamShotScalePending == 0) {
        return;
    }
    randomBit = xglSRand() & 1;
    sign = randomBit ? 1.0f : -1.0f;
    activeSlotValue = camShotMaxEnemyLevel();
    /* kept: the call goes through this prototype so the caller's float argument order (a..e, then mode) is emitted */
    if (activeSlotValue <= 0) {
        ((void (*)(f32 a, f32 b, f32 c, f32 d, f32 e, s32 scaleMode)) battleCameraRecordSetScale)(
            gCamShotScaleNoLevelRecord.scaleA, gCamShotScaleNoLevelRecord.scaleB * sign, gCamShotScaleNoLevelRecord.scaleC * sign, gCamShotScaleNoLevelRecord.scaleD,
            gCamShotScaleNoLevelRecord.scaleE, gCamShotScaleNoLevelRecord.scaleMode);
    } else {
        ((void (*)(f32 a, f32 b, f32 c, f32 d, f32 e, s32 scaleMode)) battleCameraRecordSetScale)(
            gCamShotScaleLevelRecord.scaleA, gCamShotScaleLevelRecord.scaleB * sign, gCamShotScaleLevelRecord.scaleC * sign, gCamShotScaleLevelRecord.scaleD,
            gCamShotScaleLevelRecord.scaleE, gCamShotScaleLevelRecord.scaleMode);
    }
}

extern CamShotEntry *gCamShotScaledEntries[];

/* Submits the scaled list for slot 0 and sets the XY scale to 0.95. */
void camShotSubmitScaled(void) {
    camShotSubmitRandom(gCamShotScaledEntries, 0, 0);
    cameraViewFitSetMargins(0.95f, 0.95f);
}

/* Fills the battle record as the slot block of the actor pair, sets the actor slots and enters phase 3. */
void camShotSetupPair(s32 actorSlotA, s32 actorSlotB) {
    extern s32 battleCameraSetPhase(s32);
    extern s32 battleSetActorSlots(s32, s32);
    BattleCameraRecord *battleRecord;
    battleRecord = battleGetRecord();
    memset(battleRecord, 0, sizeof(BattleCameraRecord));
    battleRecord->unk_20 = 0.6981312f;
    battleRecord->unk_2C = 13.0f;
    battleRecord->actorSlotB = actorSlotB;
    battleRecord->actorSlotA = actorSlotA;
    battleSetActorSlots(actorSlotA, actorSlotB);
    battleCameraSetPhase(3);
}

extern CamShotEntry *gCamShotRandomListR70[];

/* Submits the list for one actor slot, passed as both slots. */
void camShotSubmitRandomR70(s32 actorSlot) {
    camShotSubmitRandom(gCamShotRandomListR70, actorSlot, actorSlot);
}

extern CamShotEntry *gCamShotRandomListR80[];

/* Submits the list for one actor slot, passed as both slots. */
void camShotSubmitRandomR80(s32 actorSlot) {
    camShotSubmitRandom(gCamShotRandomListR80, actorSlot, actorSlot);
}

const char gCamShotNameC03[16] = "\014\300@@ c03";
const char gCamShotNameC05[16] = "\014@\300@ c05";
const char gCamShotNameC04[16] = "\014@\300@ c04";
const char gCamShotNameC06[16] = "\014@\300@ c06";
const char gCamShotNameC02[16] = "\014\300@@ c02";
const char gCamShotNameC23[16] = "\014\300@@ c23";
const char gCamShotNameC25[16] = "\014@\300@ c25";
const char gCamShotNameC26[16] = "\014@\300@ c26";
const char gCamShotNameC27[16] = "\014\300@@ c27";
const char gCamShotNameC33[16] = "\014\300@@ c33";
const char gCamShotNameC36[16] = "\014@\300@ c36";
const char gCamShotNameC35[16] = "\014@\300@ c35";
const char gCamShotNameC37[16] = "\014\300@@ c37";
const char gCamShotNameC09[16] = "\014@\300@ c09";
const char gCamShotNameC072[16] = "\014\300@@ c072";
const char gCamShotNameC082[16] = "\014\300@@ c082";
const char gCamShotNameC10[16] = "\014@\300@ c10";
const char gCamShotNameC11[16] = "\014@\300@ c11";
const char gCamShotNameC12[16] = "\014\300@@ c12";
const char gCamShotNameC13[16] = "\014\300@@ c13";
const char gCamShotNameC502[8] = "c502";
const char gCamShotNameC512[8] = "c512";
const char gCamShotNameC503[8] = "c503";
const char gCamShotNameC513[8] = "c513";
const char gCamShotNameC85[16] = "\014@\300@ c85";
const char gCamShotNameC852[16] = "\014@\300@ c852";
const char gCamShotNameC86[16] = "\014\300@@ c86";
const char gCamShotNameC862[16] = "\014\300@@ c862";
const char gCamShotNameC872[8] = "c872";
const char gCamShotNameC882[8] = "c882";
const char gCamShotNameR2000[8] = "r2000";
char gCamShotNameC15[8] = "c15";
char gCamShotNameC16[8] = "c16";
char gCamShotNameC17[8] = "c17";
char gCamShotNameC20[8] = "c20";
char gCamShotNameC07[8] = "c07";
char gCamShotNameC08[8] = "c08";
char gCamShotNameC60[8] = "c60";
char gCamShotNameC61[8] = "c61";
char gCamShotNameC62[8] = "c62";
char gCamShotNameC70[8] = "c70";
char gCamShotNameC71[8] = "c71";
char gCamShotNameC40[8] = "c40";
char gCamShotNameC41[8] = "c41";
char gCamShotNameC45[8] = "c45";
char gCamShotNameC46[8] = "c46";
char gCamShotNameC50[8] = "c50";
char gCamShotNameC51[8] = "c51";
char gCamShotNameC52[8] = "c52";
char gCamShotNameC53[8] = "c53";
char gCamShotNameC55[8] = "c55";
char gCamShotNameC56[8] = "c56";
char gCamShotNameC58[8] = "c58";
char gCamShotNameC59[8] = "c59";
char gCamShotNameC87[8] = "c87";
char gCamShotNameC88[8] = "c88";
char gCamShotNameC90[8] = "c90";
char gCamShotNameC91[8] = "c91";
char gCamShotNameC93[8] = "c93";
char gCamShotNameC95[8] = "c95";
char gCamShotNameC96[8] = "c96";
char gCamShotNameR70[8] = "r70";
char gCamShotNameR80[8] = "r80";
char gCamShotNameR81[8] = "r81";
char gCamShotNameR82[8] = "r82";
char gCamShotNameR02[8] = "r02";
char gCamShotNameR03[8] = "r03";
char gCamShotNameR04[8] = "r04";

void *(*gBattleCamShotCommandHandlers[8])(f32 *cmdArgs) = {
    0,
    camCmdWait,
    camCmdStart,
    camCmdLookAt,
    camCmdEye,
    camCmdMove,
    camCmdRoll,
    0
};
unsigned char gBattleCamShotControlStorage[0x50] = { 0 };
CamShotScaleEntry gCamShotScaleNoLevelRecord = { -0.241727918f, -0.410152078f, { 0.0f, 1.0f }, -2.0999999f, 2.42000008f, 6.88000011f, 1.0f, 0, { 0, 0, 0 } };
CamShotScaleEntry gCamShotScaleLevelRecord = { -0.0317649692f, -0.412246466f, { 0.0f, 1.0f }, -2.75999999f, 2.13000011f, 7.80000019f, 1.0f, 0, { 0, 0, 0 } };
DoublewordAlignedVector4 gBattleCameraFacingVectorA = { -0.248709232f, 0.426732689f, 0.0f, 1.0f };
DoublewordAlignedVector4 gBattleCameraFacingVectorB = { 2.99000001f, 2.29999995f, 8.56000042f, 1.0f };
Vector4 gBattleSpecialMoveSelectVectors[2] = { { 0.270525843f, -3.14159036f, 0.0f, 1.0f }, { 0.88051796f, -3.14159036f, 0.0f, 1.0f } };
Vector4 gBattleSpecialMoveUpdateVectors[2] = { { 0.0f, 1.0f, 1.70000005f, 1.0f }, { 0.0f, 1.0f, 1.70000005f, 1.0f } };

f32 gCamShotStreamC15[28] = {
    2.0f, 0.0f, 3.0f, 0.0f,
    0.0f, -0.400000006f, 0.0f, 4.0f,
    0.0f, 0.800000012f, 0.400000006f, -1.04999995f,
    1.0f, 12.0f, 5.0f, 4.0f,
    10.0f, 3.0f, 0.0f, 0.150000006f,
    -0.5f, -0.150000006f, 4.0f, 0.0f,
    2.04999995f, 1.25f, -2.5f, 0.0f
};
f32 gCamShotStreamC16[28] = {
    2.0f, 0.0f, 3.0f, 0.0f,
    0.0f, -0.300000012f, 0.0f, 4.0f,
    0.0f, 0.75f, -0.550000012f, -1.5f,
    1.0f, 12.0f, 5.0f, 4.0f,
    10.0f, 3.0f, 0.0f, 0.0f,
    -0.400000006f, 0.0f, 4.0f, 0.0f,
    1.5f, -1.20000005f, -3.0f, 0.0f
};
f32 gCamShotStreamC17[28] = {
    2.0f, 0.0f, 3.0f, 0.0f,
    0.150000006f, -0.349999994f, 0.0f, 4.0f,
    0.0f, 1.10000002f, -0.850000024f, 1.10000002f,
    1.0f, 12.0f, 5.0f, 4.0f,
    10.0f, 3.0f, 0.0f, 0.25f,
    -0.400000006f, 0.0f, 4.0f, 0.0f,
    2.5999999f, -1.29999995f, 2.6500001f, 0.0f
};
f32 gCamShotStreamC20[14] = {
    2.0f, 2.0f, 3.0f, 0.0f,
    -0.200000003f, -0.300000012f, 0.0f, 4.0f,
    0.0f, 0.600000024f, -0.400000006f, -1.10000002f,
    0.0f, 0.0f
};
f32 gCamShotStreamC03[26] = {
    2.0f, 133120.0f, 3.0f, 0.600000024f,
    0.0f, -0.699999988f, 0.5f, 4.0f,
    0.800000012f, 0.600000024f, 0.400000006f, -2.0f,
    5.0f, 3.0f, 15.0f, 3.0f,
    1.0f, 0.300000012f, -0.449999988f, 0.5f,
    4.0f, 0.800000012f, 1.5f, 0.400000006f,
    -5.0f, 0.0f
};
f32 gCamShotStreamC05[26] = {
    2.0f, 135296.0f, 3.0f, 0.100000001f,
    0.0f, -0.600000024f, 0.0f, 4.0f,
    0.0f, 1.0f, -1.35000002f, 1.39999998f,
    5.0f, 3.0f, 20.0f, 3.0f,
    0.899999976f, 0.0f, -0.300000012f, 0.0f,
    4.0f, 0.0f, 1.0f, -1.35000002f,
    1.0f, 0.0f
};
f32 gCamShotStreamC04[26] = {
    2.0f, 135296.0f, 3.0f, 0.400000006f,
    0.0f, -0.25f, 0.0f, 4.0f,
    0.0f, 2.79999995f, -0.600000024f, 6.0f,
    5.0f, 1.0f, 10.0f, 3.0f,
    0.899999976f, 0.0f, -0.550000012f, 0.0f,
    4.0f, 0.0f, 1.20000005f, -0.600000024f,
    1.10000002f, 0.0f
};
f32 gCamShotStreamC06[26] = {
    2.0f, 135296.0f, 3.0f, 0.5f,
    0.0f, 0.0f, 0.0f, 4.0f,
    0.0f, 2.5f, 3.0f, 5.5f,
    5.0f, 3.0f, 10.0f, 3.0f,
    0.899999976f, 0.0f, -0.699999988f, 0.0f,
    4.0f, 0.0f, 1.29999995f, 0.949999988f,
    1.54999995f, 0.0f
};
f32 gCamShotStreamC02[14] = {
    2.0f, 133120.0f, 3.0f, 1.0f,
    0.0f, -0.400000006f, 1.0f, 4.0f,
    1.0f, 1.5f, -0.400000006f, -3.29999995f,
    0.0f, 0.0f
};
f32 gCamShotStreamC23[26] = {
    2.0f, 133120.0f, 3.0f, 0.0f,
    0.0f, -0.800000012f, 0.0f, 4.0f,
    1.0f, 0.600000024f, 0.400000006f, -2.0f,
    5.0f, 4.0f, 20.0f, 3.0f,
    0.5f, 0.0f, -0.699999988f, 0.0f,
    4.0f, 1.0f, 2.5f, -0.5f,
    -6.0f, 0.0f
};
f32 gCamShotStreamC25[26] = {
    2.0f, 131200.0f, 3.0f, 0.150000006f,
    0.0f, -0.300000012f, 0.0f, 4.0f,
    0.0f, 1.60000002f, -1.35000002f, 1.39999998f,
    5.0f, 3.0f, 15.0f, 3.0f,
    0.699999988f, 0.0f, 0.200000003f, 0.0f,
    4.0f, 0.0f, 1.60000002f, -1.35000002f,
    1.0f, 0.0f
};
f32 gCamShotStreamC26[26] = {
    2.0f, 131200.0f, 3.0f, 0.449999988f,
    0.0f, 0.5f, 0.0f, 4.0f,
    0.0f, 2.20000005f, -0.899999976f, 6.0f,
    5.0f, 3.0f, 15.0f, 3.0f,
    0.899999976f, 0.0f, 0.600000024f, 0.0f,
    4.0f, 0.0f, 1.0f, -0.899999976f,
    2.0f, 0.0f
};
f32 gCamShotStreamC27[14] = {
    2.0f, 133120.0f, 3.0f, 0.600000024f,
    0.0f, -0.800000012f, 0.0f, 4.0f,
    1.0f, 1.39999998f, -1.20000005f, -4.30000019f,
    0.0f, 0.0f
};
f32 gCamShotStreamC33[26] = {
    2.0f, 133120.0f, 3.0f, 0.5f,
    0.0f, -1.20000005f, -0.699999988f, 4.0f,
    1.0f, 2.0f, 0.0f, -3.5f,
    5.0f, 3.0f, 20.0f, 3.0f,
    0.5f, 0.0f, -1.20000005f, 0.0f,
    4.0f, 1.0f, 3.0f, -0.5f,
    -6.0f, 0.0f
};
f32 gCamShotStreamC36[26] = {
    2.0f, 131200.0f, 3.0f, 0.200000003f,
    0.0f, -0.100000001f, 0.0f, 4.0f,
    0.0f, 1.29999995f, -1.35000002f, 1.39999998f,
    5.0f, 3.0f, 20.0f, 3.0f,
    0.800000012f, 0.0f, 1.20000005f, 0.0f,
    4.0f, 0.0f, 1.5f, -1.35000002f,
    1.20000005f, 0.0f
};
f32 gCamShotStreamC35[26] = {
    2.0f, 131200.0f, 3.0f, 0.5f,
    0.0f, 1.20000005f, 0.0f, 4.0f,
    0.0f, 1.5f, -1.20000005f, 5.5f,
    5.0f, 3.0f, 10.0f, 3.0f,
    0.899999976f, 0.0f, 1.0f, 0.0f,
    4.0f, 0.0f, 0.800000012f, -1.20000005f,
    1.79999995f, 0.0f
};
f32 gCamShotStreamC37[14] = {
    2.0f, 133120.0f, 3.0f, 0.5f,
    0.0f, -1.60000002f, 0.0f, 4.0f,
    1.0f, 1.0f, -0.5f, -4.69999981f,
    0.0f, 0.0f
};
f32 gCamShotStreamC07[26] = {
    2.0f, 168450.0f, 3.0f, 0.349999994f,
    0.0f, -0.400000006f, 0.0f, 4.0f,
    0.0f, -0.600000024f, -0.349999994f, 2.79999995f,
    5.0f, 1.0f, 60.0f, 3.0f,
    0.349999994f, 0.0f, -0.400000006f, 0.0f,
    4.0f, 0.0f, 1.10000002f, -0.349999994f,
    2.79999995f, 0.0f
};
f32 gCamShotStreamC08[26] = {
    2.0f, 168450.0f, 3.0f, 0.300000012f,
    0.0f, -0.400000006f, 0.0f, 4.0f,
    0.0f, 2.0f, 1.79999995f, 5.69999981f,
    5.0f, 4.0f, 60.0f, 3.0f,
    0.300000012f, 0.0f, -0.400000006f, 0.0f,
    4.0f, 0.0f, 1.0f, -0.400000006f,
    2.5f, 0.0f
};
f32 gCamShotStreamC09[14] = {
    2.0f, 167936.0f, 3.0f, 0.0500000007f,
    0.200000003f, -0.300000012f, 0.0500000007f, 4.0f,
    0.0f, 0.699999988f, -0.400000006f, 1.89999998f,
    0.0f, 0.0f
};
f32 gCamShotStreamC072[26] = {
    2.0f, 168450.0f, 3.0f, 0.349999994f,
    0.0f, -0.5f, 0.0f, 4.0f,
    0.0f, -0.400000006f, -0.300000012f, 3.79999995f,
    5.0f, 1.0f, 60.0f, 3.0f,
    0.349999994f, 0.0f, -0.5f, 0.0f,
    4.0f, 0.0f, 1.5f, -0.300000012f,
    3.79999995f, 0.0f
};
f32 gCamShotStreamC082[26] = {
    2.0f, 168450.0f, 3.0f, 0.300000012f,
    0.0f, -0.400000006f, 0.0f, 4.0f,
    0.0f, 2.0f, 1.60000002f, 5.69999981f,
    5.0f, 4.0f, 60.0f, 3.0f,
    0.300000012f, 0.0f, -0.5f, 0.0f,
    4.0f, 0.0f, 1.29999995f, -0.200000003f,
    3.5f, 0.0f
};
f32 gCamShotStreamC10[14] = {
    2.0f, 17408.0f, 3.0f, 0.600000024f,
    0.0f, -0.75f, 0.0f, 4.0f,
    0.0f, 1.20000005f, -0.5f, 4.80000019f,
    0.0f, 0.0f
};
f32 gCamShotStreamC11[26] = {
    2.0f, 1536.0f, 3.0f, 0.600000024f,
    0.0f, -1.0f, 0.0f, 4.0f,
    0.0f, -2.0f, -0.600000024f, 3.9000001f,
    5.0f, 1.0f, 90.0f, 3.0f,
    0.800000012f, 0.0f, -1.29999995f, 0.0f,
    4.0f, 0.0f, 2.20000005f, 0.899999976f,
    6.0f, 0.0f
};
f32 gCamShotStreamC12[26] = {
    2.0f, 1024.0f, 3.0f, 0.0f,
    0.0f, -0.400000006f, -0.5f, 4.0f,
    0.0f, 3.0f, 1.0f, -5.5f,
    5.0f, 4.0f, 35.0f, 3.0f,
    0.699999988f, 0.0f, -0.5f, 0.0f,
    4.0f, 1.0f, 4.80000019f, 1.79999995f,
    -6.0f, 0.0f
};
f32 gCamShotStreamC13[26] = {
    2.0f, 17920.0f, 3.0f, 0.600000024f,
    0.0f, -1.20000005f, 0.0f, 4.0f,
    1.0f, -1.20000005f, 0.200000003f, -7.0f,
    5.0f, 1.0f, 70.0f, 3.0f,
    0.600000024f, 0.0f, -0.899999976f, 0.0f,
    4.0f, 1.0f, 1.79999995f, 1.0f,
    -6.0f, 0.0f
};
f32 gCamShotStreamC60[26] = {
    2.0f, 135552.0f, 3.0f, 0.100000001f,
    0.0f, -0.649999976f, 0.0f, 4.0f,
    0.0f, 1.0f, -1.0f, 1.60000002f,
    5.0f, 3.0f, 15.0f, 3.0f,
    0.899999976f, 0.0f, -0.400000006f, 0.0f,
    4.0f, 0.0f, 1.0f, -1.0f,
    1.20000005f, 0.0f
};
f32 gCamShotStreamC61[26] = {
    2.0f, 135552.0f, 3.0f, 0.5f,
    0.0f, 0.349999994f, 0.0f, 4.0f,
    0.0f, 2.70000005f, -0.800000012f, 4.80000019f,
    5.0f, 3.0f, 10.0f, 3.0f,
    0.899999976f, 0.0f, 0.300000012f, 0.0f,
    4.0f, 0.0f, 1.54999995f, -0.800000012f,
    1.0f, 0.0f
};
f32 gCamShotStreamC62[26] = {
    2.0f, 135552.0f, 3.0f, 0.200000003f,
    0.0f, -0.100000001f, 0.0f, 4.0f,
    0.0f, 1.29999995f, -1.35000002f, 1.39999998f,
    5.0f, 3.0f, 15.0f, 3.0f,
    0.800000012f, 0.0f, 1.20000005f, 0.0f,
    4.0f, 0.0f, 1.5f, -1.35000002f,
    1.20000005f, 0.0f
};
f32 gCamShotStreamC70[30] = {
    2.0f, 512.0f, 3.0f, 0.0f,
    0.0f, -0.5f, 0.0f, 4.0f,
    0.0f, 0.150000006f, 0.0f, -2.0f,
    6.0f, 0.00872663967f, 5.0f, 4.0f,
    60.0f, 3.0f, 0.0f, 0.0f,
    -0.5f, 0.0f, 4.0f, 0.0f,
    0.25f, -0.5f, -2.29999995f, 6.0f,
    0.0349065587f, 0.0f
};
f32 gCamShotStreamC71[30] = {
    2.0f, 512.0f, 3.0f, 0.0f,
    -0.0500000007f, -0.349999994f, 0.0f, 4.0f,
    0.0f, 0.699999988f, -0.5f, -2.79999995f,
    6.0f, 0.0f, 5.0f, 4.0f,
    50.0f, 3.0f, 0.0f, -0.0500000007f,
    -0.300000012f, 0.0f, 4.0f, 0.0f,
    0.400000006f, -0.400000006f, -1.70000005f, 6.0f,
    0.0f, 0.0f
};
f32 gCamShotStreamC40[30] = {
    2.0f, 0.0f, 3.0f, 0.0f,
    0.0f, -0.300000012f, 0.0f, 4.0f,
    0.0f, 0.5f, -0.300000012f, -2.25f,
    6.0f, 0.0872664005f, 5.0f, 8.0f,
    40.0f, 3.0f, 0.0f, 0.0f,
    -0.300000012f, 0.0f, 4.0f, 0.0f,
    0.150000006f, -0.600000024f, -1.54999995f, 6.0f,
    0.0872664005f, 0.0f
};
f32 gCamShotStreamC41[30] = {
    2.0f, 0.0f, 3.0f, 0.0f,
    0.0f, -0.300000012f, 0.0f, 4.0f,
    0.0f, 1.0f, -0.300000012f, -2.25f,
    6.0f, 0.0872664005f, 5.0f, 8.0f,
    40.0f, 3.0f, 0.0f, 0.0f,
    -0.300000012f, -0.200000003f, 4.0f, 0.0f,
    0.850000024f, -0.300000012f, -1.35000002f, 6.0f,
    0.0872664005f, 0.0f
};
f32 gCamShotStreamC45[26] = {
    2.0f, 0.0f, 3.0f, 0.0f,
    -0.100000001f, -0.300000012f, -0.200000003f, 4.0f,
    0.0f, 0.800000012f, -0.5f, -1.5f,
    5.0f, 4.0f, 30.0f, 3.0f,
    0.0f, -0.100000001f, -0.400000006f, -0.200000003f,
    4.0f, 0.0f, 0.800000012f, -0.200000003f,
    -1.5f, 0.0f
};
f32 gCamShotStreamC46[26] = {
    2.0f, 0.0f, 3.0f, 0.0f,
    -0.100000001f, -0.5f, 0.0f, 4.0f,
    0.0f, 0.400000006f, -0.5f, -1.79999995f,
    5.0f, 4.0f, 30.0f, 3.0f,
    0.0f, 0.0f, -0.300000012f, 0.0f,
    4.0f, 0.0f, 0.100000001f, -0.699999988f,
    -1.60000002f, 0.0f
};
f32 gCamShotStreamC50[30] = {
    2.0f, 512.0f, 3.0f, 0.0f,
    0.0f, -0.699999988f, 0.0f, 4.0f,
    0.0f, -1.70000005f, -1.0f, -3.79999995f,
    6.0f, 0.0f, 5.0f, 4.0f,
    80.0f, 3.0f, 0.0f, 0.0f,
    -0.699999988f, 0.0f, 4.0f, 0.0f,
    1.10000002f, -0.5f, -5.0f, 6.0f,
    0.139626235f, 0.0f
};
f32 gCamShotStreamC51[30] = {
    2.0f, 0.0f, 3.0f, 0.0f,
    0.0f, -0.800000012f, 0.0f, 4.0f,
    0.0f, -1.0f, 0.5f, -4.5f,
    6.0f, 0.0f, 5.0f, 4.0f,
    50.0f, 3.0f, 0.0f, 0.0f,
    -0.800000012f, 0.0f, 4.0f, 0.0f,
    2.0f, -1.0f, -5.0f, 6.0f,
    -0.139626235f, 0.0f
};
f32 gCamShotStreamC502[30] = {
    2.0f, 512.0f, 3.0f, 0.0f,
    0.0f, -0.800000012f, 0.0f, 4.0f,
    0.0f, 1.0f, -1.20000005f, -3.5f,
    6.0f, 0.0f, 5.0f, 4.0f,
    60.0f, 3.0f, 0.0f, 0.0f,
    -1.0f, 0.0f, 4.0f, 0.0f,
    2.5f, -4.0f, -10.1999998f, 6.0f,
    0.139626235f, 0.0f
};
f32 gCamShotStreamC512[30] = {
    2.0f, 512.0f, 3.0f, 0.0f,
    0.0f, -1.20000005f, 0.0f, 4.0f,
    0.0f, -6.0f, 2.0f, -5.0f,
    6.0f, 0.0174532793f, 5.0f, 4.0f,
    50.0f, 3.0f, 0.0f, 0.0f,
    -1.20000005f, 0.0f, 4.0f, 0.0f,
    3.5f, -1.79999995f, -7.0f, 6.0f,
    -0.174532801f, 0.0f
};
f32 gCamShotStreamC503[30] = {
    2.0f, 512.0f, 3.0f, 0.0f,
    0.0f, -0.800000012f, 0.0f, 4.0f,
    0.0f, 1.0f, -1.20000005f, -3.5f,
    6.0f, 0.0f, 5.0f, 4.0f,
    50.0f, 3.0f, 0.0f, -0.5f,
    -1.5f, 0.0f, 4.0f, 0.0f,
    1.5f, -3.0f, -10.1999998f, 6.0f,
    0.122172952f, 0.0f
};
f32 gCamShotStreamC513[30] = {
    2.0f, 512.0f, 3.0f, 0.0f,
    0.0f, -1.70000005f, 0.0f, 4.0f,
    0.0f, -4.0f, -0.699999988f, -8.5f,
    6.0f, 0.0174532793f, 5.0f, 4.0f,
    50.0f, 3.0f, 0.0f, -0.5f,
    -1.89999998f, 0.0f, 4.0f, 0.0f,
    2.0f, -3.20000005f, -9.5f, 6.0f,
    -0.122172952f, 0.0f
};
f32 gCamShotStreamC52[30] = {
    2.0f, 512.0f, 3.0f, 0.0f,
    0.0f, -0.600000024f, 0.0f, 4.0f,
    0.0f, 0.150000006f, 0.5f, -3.20000005f,
    6.0f, 0.052359838f, 5.0f, 4.0f,
    50.0f, 3.0f, 0.0f, 0.0f,
    -0.600000024f, 0.0f, 4.0f, 0.0f,
    0.25f, -1.20000005f, -4.5f, 6.0f,
    0.0872664005f, 0.0f
};
f32 gCamShotStreamC53[30] = {
    2.0f, 512.0f, 3.0f, 0.0f,
    0.0f, -0.600000024f, 0.0f, 4.0f,
    0.0f, -1.5f, 0.5f, -4.0f,
    6.0f, 0.0f, 5.0f, 4.0f,
    50.0f, 3.0f, 0.0f, 0.0f,
    -0.600000024f, 0.0f, 4.0f, 0.0f,
    2.0f, -1.20000005f, -4.30000019f, 6.0f,
    0.0872664005f, 0.0f
};
f32 gCamShotStreamC55[30] = {
    2.0f, 512.0f, 3.0f, 0.0f,
    0.0f, -1.20000005f, 0.0f, 4.0f,
    0.0f, 0.300000012f, 1.20000005f, -4.5f,
    6.0f, 0.0872664005f, 5.0f, 4.0f,
    50.0f, 3.0f, 0.0f, 0.0f,
    -1.20000005f, 0.0f, 4.0f, 0.0f,
    0.600000024f, -2.5999999f, -8.10000038f, 6.0f,
    0.0872664005f, 0.0f
};
f32 gCamShotStreamC56[30] = {
    2.0f, 512.0f, 3.0f, 0.0f,
    0.0f, -1.0f, 0.0f, 4.0f,
    0.0f, -6.5f, -0.5f, -5.5f,
    6.0f, 0.0f, 5.0f, 4.0f,
    50.0f, 3.0f, 0.0f, 0.0f,
    -1.5f, 0.0f, 4.0f, 0.0f,
    3.79999995f, -3.0f, -9.0f, 6.0f,
    0.0872664005f, 0.0f
};
f32 gCamShotStreamC58[30] = {
    2.0f, 512.0f, 3.0f, 0.0f,
    0.0f, -1.60000002f, 0.0f, 4.0f,
    0.0f, 0.300000012f, 1.20000005f, -4.5f,
    6.0f, 0.0872664005f, 5.0f, 4.0f,
    50.0f, 3.0f, 0.0f, 0.0f,
    -1.79999995f, 0.0f, 4.0f, 0.0f,
    0.600000024f, -3.20000005f, -8.5f, 6.0f,
    0.0872664005f, 0.0f
};
f32 gCamShotStreamC59[30] = {
    2.0f, 512.0f, 3.0f, 0.0f,
    0.0f, -1.0f, 0.0f, 4.0f,
    0.0f, -6.5f, -0.5f, -5.5f,
    6.0f, 0.0f, 5.0f, 4.0f,
    50.0f, 3.0f, 0.0f, 0.0f,
    -1.5f, 0.0f, 4.0f, 0.0f,
    3.79999995f, -3.0f, -9.0f, 6.0f,
    0.0872664005f, 0.0f
};
f32 gCamShotStreamC85[30] = {
    2.0f, 17920.0f, 3.0f, 1.0f,
    0.0f, -1.0f, 0.0f, 4.0f,
    0.0f, -3.0f, 0.200000003f, 7.0f,
    6.0f, 0.0f, 5.0f, 4.0f,
    90.0f, 3.0f, 1.0f, 0.0f,
    -0.699999988f, 0.0f, 4.0f, 0.0f,
    2.5f, 1.0f, 10.0f, 6.0f,
    -0.139626235f, 0.0f
};
f32 gCamShotStreamC852[30] = {
    2.0f, 17920.0f, 3.0f, 1.0f,
    0.0f, -1.5f, 0.0f, 4.0f,
    1.0f, 1.5f, 0.0f, 10.0f,
    6.0f, 0.0f, 5.0f, 4.0f,
    90.0f, 3.0f, 1.0f, 0.0f,
    -0.800000012f, 0.0f, 4.0f, 0.0f,
    2.70000005f, 1.0f, 10.0f, 6.0f,
    -0.139626235f, 0.0f
};
f32 gCamShotStreamC86[30] = {
    2.0f, 1536.0f, 3.0f, 1.0f,
    0.0f, -0.200000003f, 0.0f, 4.0f,
    1.0f, -6.0f, 1.20000005f, -6.5f,
    6.0f, 0.0f, 5.0f, 4.0f,
    80.0f, 3.0f, 1.0f, 0.0f,
    -0.200000003f, 0.0f, 4.0f, 1.0f,
    1.5f, 0.0f, -10.0f, 6.0f,
    0.139626235f, 0.0f
};
f32 gCamShotStreamC862[30] = {
    2.0f, 1536.0f, 3.0f, 1.0f,
    0.0f, -0.200000003f, 0.0f, 4.0f,
    1.0f, 1.0f, 0.800000012f, -5.0f,
    6.0f, 0.0f, 5.0f, 4.0f,
    80.0f, 3.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 4.0f, 1.0f,
    1.0f, 0.300000012f, -10.0f, 6.0f,
    0.139626235f, 0.0f
};
f32 gCamShotStreamC87[26] = {
    2.0f, 17920.0f, 3.0f, 0.0f,
    0.0f, -0.800000012f, 0.0f, 4.0f,
    0.0f, 1.5f, -0.800000012f, -3.0f,
    5.0f, 4.0f, 110.0f, 3.0f,
    0.0f, 0.0f, -0.699999988f, 0.0f,
    4.0f, 0.0f, 1.5f, 0.300000012f,
    -3.0f, 0.0f
};
f32 gCamShotStreamC88[26] = {
    2.0f, 17920.0f, 3.0f, 0.0f,
    0.0f, -0.699999988f, 0.0f, 4.0f,
    0.0f, -5.5f, 0.0f, -5.5f,
    5.0f, 4.0f, 110.0f, 3.0f,
    0.0f, 0.0f, -0.800000012f, 0.0f,
    4.0f, 0.0f, 4.0f, 2.0f,
    -6.0f, 0.0f
};
f32 gCamShotStreamC872[26] = {
    2.0f, 17920.0f, 3.0f, 1.0f,
    0.0f, -0.800000012f, 0.0f, 4.0f,
    1.0f, 1.5f, -0.800000012f, 3.0f,
    5.0f, 4.0f, 110.0f, 3.0f,
    1.0f, 0.0f, -0.699999988f, 0.0f,
    4.0f, 1.0f, 1.5f, 0.300000012f,
    3.0f, 0.0f
};
f32 gCamShotStreamC882[26] = {
    2.0f, 17920.0f, 3.0f, 1.0f,
    0.0f, -0.699999988f, 0.0f, 4.0f,
    1.0f, -5.5f, 0.0f, 5.5f,
    5.0f, 4.0f, 110.0f, 3.0f,
    1.0f, 0.0f, -0.800000012f, 0.0f,
    4.0f, 1.0f, 4.0f, 2.0f,
    6.0f, 0.0f
};
f32 gCamShotStreamC90[26] = {
    2.0f, 512.0f, 3.0f, 0.0f,
    0.0f, -0.5f, -0.300000012f, 4.0f,
    0.0f, 1.5f, 3.0f, -5.5f,
    5.0f, 4.0f, 50.0f, 3.0f,
    0.0f, 0.0f, -0.5f, -0.300000012f,
    4.0f, 0.0f, 0.899999976f, -0.899999976f,
    -1.5f, 0.0f
};
f32 gCamShotStreamC91[26] = {
    2.0f, 1024.0f, 3.0f, 0.0f,
    0.0f, -0.5f, -0.0500000007f, 4.0f,
    0.0f, 2.5f, 0.5f, -6.19999981f,
    5.0f, 4.0f, 45.0f, 3.0f,
    0.0f, 0.0f, -0.5f, -0.0500000007f,
    4.0f, 0.0f, -4.69999981f, -1.10000002f,
    -1.85000002f, 0.0f
};
f32 gCamShotStreamC93[54] = {
    2.0f, 768.0f, 3.0f, 0.0f,
    0.0f, -0.25f, 0.0f, 4.0f,
    0.0f, 3.5f, -1.5f, -2.70000005f,
    5.0f, 4.0f, 35.0f, 3.0f,
    0.0f, 0.150000006f, -0.25f, 0.0f,
    4.0f, 0.0f, -0.800000012f, -0.5f,
    -2.70000005f, 1.0f, 25.0f, 2.0f,
    768.0f, 3.0f, 0.0f, 0.0500000007f,
    -0.300000012f, 0.0f, 4.0f, 0.0f,
    -1.0f, -0.300000012f, -2.8499999f, 5.0f,
    7.0f, 30.0f, 3.0f, 0.0f,
    0.0500000007f, -0.300000012f, 0.0f, 4.0f,
    0.0f, -0.100000001f, -0.550000012f, -1.20000005f,
    0.0f, 0.0f
};
f32 gCamShotStreamC95[28] = {
    1.0f, 40.0f, 2.0f, 1792.0f,
    3.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 4.0f, 0.0f, -0.200000003f,
    3.0f, 0.200000003f, 5.0f, 8.0f,
    170.0f, 3.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 4.0f, 0.0f,
    0.300000012f, 12.0f, -0.200000003f, 0.0f
};
f32 gCamShotStreamC96[28] = {
    1.0f, 30.0f, 2.0f, 1536.0f,
    3.0f, 0.0f, 0.0f, -1.0f,
    0.0f, 4.0f, 0.0f, 4.0f,
    10.0f, -16.0f, 5.0f, 1.0f,
    170.0f, 3.0f, 0.0f, 0.0f,
    -1.0f, 0.0f, 4.0f, 0.0f,
    -4.0f, 10.0f, -16.0f, 0.0f
};
f32 gCamShotStreamR2000[26] = {
    2.0f, 1552.0f, 3.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 4.0f,
    0.0f, 0.0f, 150.0f, 110.0f,
    5.0f, 4.0f, 55.0f, 3.0f,
    0.0f, 0.0f, -1.5f, 0.0f,
    4.0f, 0.0f, 0.0f, -1.0f,
    55.0f, 0.0f
};
f32 gCamShotStreamR70[14] = {
    2.0f, 0.0f, 3.0f, 0.0f,
    0.0f, -2.29999995f, 0.0f, 4.0f,
    0.0f, 3.0f, -4.5f, -7.0f,
    0.0f, 0.0f
};
f32 gCamShotStreamR80[28] = {
    2.0f, 0.0f, 3.0f, 0.0f,
    0.0f, -3.0f, 0.0f, 4.0f,
    0.0f, 7.5f, 3.20000005f, -5.5f,
    1.0f, 14.0f, 5.0f, 4.0f,
    11.0f, 3.0f, 0.0f, 0.0f,
    -3.5f, 0.0f, 4.0f, 0.0f,
    19.0f, 12.5f, -14.0f, 0.0f
};
f32 gCamShotStreamR81[28] = {
    2.0f, 0.0f, 3.0f, 0.0f,
    0.0f, -3.0f, 0.0f, 4.0f,
    0.0f, 6.0f, -4.0f, -11.0f,
    1.0f, 14.0f, 5.0f, 4.0f,
    11.0f, 3.0f, 0.0f, 0.0f,
    -3.0f, 0.0f, 4.0f, 0.0f,
    12.0f, -8.0f, -22.0f, 0.0f
};
f32 gCamShotStreamR82[28] = {
    2.0f, 0.0f, 3.0f, 0.0f,
    0.0f, -2.0f, 0.0f, 4.0f,
    0.0f, 8.30000019f, -8.0f, -19.0f,
    1.0f, 14.0f, 5.0f, 4.0f,
    11.0f, 3.0f, 0.0f, 0.0f,
    -2.5f, 0.0f, 4.0f, 0.0f,
    4.0f, -7.0f, -9.0f, 0.0f
};
f32 gCamShotStreamR02[26] = {
    2.0f, 98313.0f, 3.0f, 0.5f,
    0.0f, -1.29999995f, 0.0f, 4.0f,
    0.5f, 3.0f, -0.5f, 10.0f,
    5.0f, 1.0f, 10.0f, 3.0f,
    0.5f, 0.0f, -1.29999995f, 0.0f,
    4.0f, 0.5f, 3.0f, -0.5f,
    10.0f, 0.0f
};
f32 gCamShotStreamR03[26] = {
    2.0f, 102409.0f, 3.0f, 0.400000006f,
    0.0f, -3.0f, 0.0f, 4.0f,
    0.400000006f, 7.0f, 3.0f, 7.5f,
    5.0f, 1.0f, 10.0f, 3.0f,
    0.400000006f, 0.0f, -3.0f, 0.0f,
    4.0f, 0.400000006f, 7.0f, 3.0f,
    7.5f, 0.0f
};
f32 gCamShotStreamR04[26] = {
    2.0f, 102409.0f, 3.0f, 0.5f,
    0.0f, 2.0f, 0.0f, 4.0f,
    0.5f, 2.5f, 1.5f, 2.0f,
    5.0f, 1.0f, 10.0f, 3.0f,
    0.5f, 0.0f, 2.0f, 0.0f,
    4.0f, 0.5f, 2.5f, 1.5f,
    2.0f, 0.0f
};
f32 gCamShotStreamCompact[14] = {
    2.0f, 37123.0f, 3.0f, 0.349999994f,
    0.0f, -3.0f, 0.0f, 4.0f,
    0.0f, 3.5f, 2.0f, 20.0f,
    0.0f, 0.0f
};

CamShotEntry gCamShotEntryC15 = { gCamShotStreamC15, gCamShotNameC15 };
CamShotEntry gCamShotEntryC16 = { gCamShotStreamC16, gCamShotNameC16 };
CamShotEntry gCamShotEntryC17 = { gCamShotStreamC17, gCamShotNameC17 };
CamShotEntry gCamShotEntryC20 = { gCamShotStreamC20, gCamShotNameC20 };
CamShotEntry gCamShotEntryC03 = { gCamShotStreamC03, gCamShotNameC03 };
CamShotEntry gCamShotEntryC05 = { gCamShotStreamC05, gCamShotNameC05 };
CamShotEntry gCamShotEntryC04 = { gCamShotStreamC04, gCamShotNameC04 };
CamShotEntry gCamShotEntryC06 = { gCamShotStreamC06, gCamShotNameC06 };
CamShotEntry gCamShotEntryC02 = { gCamShotStreamC02, gCamShotNameC02 };
CamShotEntry gCamShotEntryC23 = { gCamShotStreamC23, gCamShotNameC23 };
CamShotEntry gCamShotEntryC25 = { gCamShotStreamC25, gCamShotNameC25 };
CamShotEntry gCamShotEntryC26 = { gCamShotStreamC26, gCamShotNameC26 };
CamShotEntry gCamShotEntryC27 = { gCamShotStreamC27, gCamShotNameC27 };
CamShotEntry gCamShotEntryC33 = { gCamShotStreamC33, gCamShotNameC33 };
CamShotEntry gCamShotEntryC36 = { gCamShotStreamC36, gCamShotNameC36 };
CamShotEntry gCamShotEntryC35 = { gCamShotStreamC35, gCamShotNameC35 };
CamShotEntry gCamShotEntryC37 = { gCamShotStreamC37, gCamShotNameC37 };
CamShotEntry gCamShotEntryC07 = { gCamShotStreamC07, gCamShotNameC07 };
CamShotEntry gCamShotEntryC08 = { gCamShotStreamC08, gCamShotNameC08 };
CamShotEntry gCamShotEntryC09 = { gCamShotStreamC09, gCamShotNameC09 };
CamShotEntry gCamShotEntryC072 = { gCamShotStreamC072, gCamShotNameC072 };
CamShotEntry gCamShotEntryC082 = { gCamShotStreamC082, gCamShotNameC082 };
CamShotEntry gCamShotEntryC10 = { gCamShotStreamC10, gCamShotNameC10 };
CamShotEntry gCamShotEntryC11 = { gCamShotStreamC11, gCamShotNameC11 };
CamShotEntry gCamShotEntryC12 = { gCamShotStreamC12, gCamShotNameC12 };
CamShotEntry gCamShotEntryC13 = { gCamShotStreamC13, gCamShotNameC13 };
CamShotEntry gCamShotEntryC60 = { gCamShotStreamC60, gCamShotNameC60 };
CamShotEntry gCamShotEntryC61 = { gCamShotStreamC61, gCamShotNameC61 };
CamShotEntry gCamShotEntryC62 = { gCamShotStreamC62, gCamShotNameC62 };
CamShotEntry gCamShotEntryC70 = { gCamShotStreamC70, gCamShotNameC70 };
CamShotEntry gCamShotEntryC71 = { gCamShotStreamC71, gCamShotNameC71 };
CamShotEntry gCamShotEntryC40 = { gCamShotStreamC40, gCamShotNameC40 };
CamShotEntry gCamShotEntryC41 = { gCamShotStreamC41, gCamShotNameC41 };
CamShotEntry gCamShotEntryC45 = { gCamShotStreamC45, gCamShotNameC45 };
CamShotEntry gCamShotEntryC46 = { gCamShotStreamC46, gCamShotNameC46 };
CamShotEntry gCamShotEntryC50 = { gCamShotStreamC50, gCamShotNameC50 };
CamShotEntry gCamShotEntryC51 = { gCamShotStreamC51, gCamShotNameC51 };
CamShotEntry gCamShotEntryC502 = { gCamShotStreamC502, gCamShotNameC502 };
CamShotEntry gCamShotEntryC512 = { gCamShotStreamC512, gCamShotNameC512 };
CamShotEntry gCamShotEntryC503 = { gCamShotStreamC503, gCamShotNameC503 };
CamShotEntry gCamShotEntryC513 = { gCamShotStreamC513, gCamShotNameC513 };
CamShotEntry gCamShotEntryC52 = { gCamShotStreamC52, gCamShotNameC52 };
CamShotEntry gCamShotEntryC53 = { gCamShotStreamC53, gCamShotNameC53 };
CamShotEntry gCamShotEntryC55 = { gCamShotStreamC55, gCamShotNameC55 };
CamShotEntry gCamShotEntryC56 = { gCamShotStreamC56, gCamShotNameC56 };
CamShotEntry gCamShotEntryC58 = { gCamShotStreamC58, gCamShotNameC58 };
CamShotEntry gCamShotEntryC59 = { gCamShotStreamC59, gCamShotNameC59 };
CamShotEntry gCamShotEntryC85 = { gCamShotStreamC85, gCamShotNameC85 };
CamShotEntry gCamShotEntryC852 = { gCamShotStreamC852, gCamShotNameC852 };
CamShotEntry gCamShotEntryC86 = { gCamShotStreamC86, gCamShotNameC86 };
CamShotEntry gCamShotEntryC862 = { gCamShotStreamC862, gCamShotNameC862 };
CamShotEntry gCamShotEntryC87 = { gCamShotStreamC87, gCamShotNameC87 };
CamShotEntry gCamShotEntryC88 = { gCamShotStreamC88, gCamShotNameC88 };
CamShotEntry gCamShotEntryC872 = { gCamShotStreamC872, gCamShotNameC872 };
CamShotEntry gCamShotEntryC882 = { gCamShotStreamC882, gCamShotNameC882 };
CamShotEntry gCamShotEntryC90 = { gCamShotStreamC90, gCamShotNameC90 };
CamShotEntry gCamShotEntryC91 = { gCamShotStreamC91, gCamShotNameC91 };
CamShotEntry gCamShotEntryC93 = { gCamShotStreamC93, gCamShotNameC93 };
CamShotEntry gCamShotEntryC95 = { gCamShotStreamC95, gCamShotNameC95 };
CamShotEntry gCamShotEntryC96 = { gCamShotStreamC96, gCamShotNameC96 };
CamShotEntry gCamShotEntryR2000 = { gCamShotStreamR2000, gCamShotNameR2000 };
CamShotEntry gCamShotEntryR70 = { gCamShotStreamR70, gCamShotNameR70 };
CamShotEntry gCamShotEntryR80 = { gCamShotStreamR80, gCamShotNameR80 };
CamShotEntry gCamShotEntryR81 = { gCamShotStreamR81, gCamShotNameR81 };
CamShotEntry gCamShotEntryR82 = { gCamShotStreamR82, gCamShotNameR82 };
CamShotEntry gCamShotEntryR02 = { gCamShotStreamR02, gCamShotNameR02 };
CamShotEntry gCamShotEntryR03 = { gCamShotStreamR03, gCamShotNameR03 };
CamShotEntry gCamShotEntryR04 = { gCamShotStreamR04, gCamShotNameR04 };

CamShotEntry *gCamShotTargetSecondaryEntries[4] = { &gCamShotEntryC15, &gCamShotEntryC16, &gCamShotEntryC17, 0 };
CamShotEntry *gCamShotTargetPrimaryEntries[2] = { &gCamShotEntryC20, 0 };
CamShotEntry *gCamShotSlotPairNoLevelLowSlotEntries[4] = { &gCamShotEntryC04, &gCamShotEntryC06, &gCamShotEntryC05, 0 };
CamShotEntry *gCamShotSlotPairNoLevelHighSlotEntries[4] = { &gCamShotEntryC03, &gCamShotEntryC02, 0, 0 };
CamShotEntry *gCamShotSlotPairLowLevelLowSlotEntries[4] = { &gCamShotEntryC26, &gCamShotEntryC25, 0, 0 };
CamShotEntry *gCamShotSlotPairLowLevelHighSlotEntries[4] = { &gCamShotEntryC23, &gCamShotEntryC27, 0, 0 };
CamShotEntry *gCamShotSlotPairHighLevelLowSlotEntries[4] = { &gCamShotEntryC35, &gCamShotEntryC36, 0, 0 };
CamShotEntry *gCamShotSlotPairHighLevelHighSlotEntries[4] = { &gCamShotEntryC33, &gCamShotEntryC37, 0, 0 };
CamShotEntry *gCamShotLowSlotEntries[4] = { &gCamShotEntryC07, &gCamShotEntryC08, &gCamShotEntryC09, 0 };
CamShotEntry *gCamShotHighSlotEntries[4] = { &gCamShotEntryC072, &gCamShotEntryC082, 0, 0 };
CamShotEntry *gCamShotIndexFallbackLowSlotEntries[4] = { &gCamShotEntryC10, &gCamShotEntryC11, 0, 0 };
CamShotEntry *gCamShotIndexFallbackHighSlotEntries[4] = { &gCamShotEntryC12, &gCamShotEntryC13, 0, 0 };
CamShotEntry *gCamShotScoredNoLevelEntries[2] = { &gCamShotEntryC60, 0 };
CamShotEntry *gCamShotScoredLowLevelEntries[2] = { &gCamShotEntryC61, 0 };
CamShotEntry *gCamShotScoredHighLevelEntries[2] = { &gCamShotEntryC62, 0 };
CamShotEntry *gCamShotTargetTertiaryEntries[6] = { &gCamShotEntryC70, &gCamShotEntryC71, 0, 0, 0, 0 };
CamShotEntry *gCamShotTargetLatchedEntries[4] = { &gCamShotEntryC40, &gCamShotEntryC41, 0, 0 };
CamShotEntry *gCamShotTargetLatchedSecondEntries[4] = { &gCamShotEntryC45, &gCamShotEntryC46, 0, 0 };
CamShotEntry *gCamShotLevelTierAZeroEntries[4] = { &gCamShotEntryC50, &gCamShotEntryC51, 0, 0 };
CamShotEntry *gCamShotLevelTierALowEntries[4] = { &gCamShotEntryC502, &gCamShotEntryC512, 0, 0 };
CamShotEntry *gCamShotLevelTierAHighEntries[4] = { &gCamShotEntryC503, &gCamShotEntryC513, 0, 0 };
CamShotEntry *gCamShotLevelTierBZeroEntries[4] = { &gCamShotEntryC52, &gCamShotEntryC53, 0, 0 };
CamShotEntry *gCamShotLevelTierBLowEntries[4] = { &gCamShotEntryC55, &gCamShotEntryC56, 0, 0 };
CamShotEntry *gCamShotLevelTierBHighEntries[4] = { &gCamShotEntryC58, &gCamShotEntryC59, 0, 0 };
CamShotEntry *gCamShotBandTierAFallbackHighSlotEntries[4] = { &gCamShotEntryC85, &gCamShotEntryC852, 0, 0 };
CamShotEntry *gCamShotBandTierAFallbackLowSlotEntries[4] = { &gCamShotEntryC86, &gCamShotEntryC862, 0, 0 };
CamShotEntry *gCamShotBandTierBFallbackSameSideEntries[4] = { &gCamShotEntryC87, &gCamShotEntryC88, 0, 0 };
CamShotEntry *gCamShotBandTierBFallbackOtherSideEntries[4] = { &gCamShotEntryC872, &gCamShotEntryC882, 0, 0 };
CamShotEntry *gCamShotTargetIfSetEntries[4] = { &gCamShotEntryC90, &gCamShotEntryC91, &gCamShotEntryC93, 0 };
CamShotEntry *gCamShotNotAllFlaggedEntries[2] = { &gCamShotEntryC95, 0 };
CamShotEntry *gCamShotAllFlaggedEntries[2] = { &gCamShotEntryC96, 0 };
CamShotEntry *gCamShotScaledEntries[2] = { &gCamShotEntryR2000, 0 };
CamShotEntry *gCamShotRandomListR70[2] = { &gCamShotEntryR70, 0 };
CamShotEntry *gCamShotRandomListR80[4] = { &gCamShotEntryR80, &gCamShotEntryR81, &gCamShotEntryR82, 0 };

unsigned char gScratchWindowViewport[16]; /* gCameraWaveSavedEdgeX and gCameraWaveSavedEdgeY (tu265) are its words at +8 and +12 */
unsigned char gScratchWindowSourceSize[16];


extern void *gBattleCamShotRandomClearATable[];
extern void *gBattleCamShotSpecialLine[];
extern void *gBattleCamShotLines[];
void *actorSlotGetActor(s32 slot);

/* Picks a shot from gBattleCamShotLines that differs from the last one played and starts it.
 * When the special shot gBattleCamShotSpecialLine is picked, both actor slots are looked up first.
 * kept: the null-actor guard decides where firstActor lives across the second actorSlotGetActor call. */
void camShotPlayRandomLine(s32 firstActorSlot, s32 secondActorSlot) {
    s32 pickedShot;
    void *firstActor;
    void *secondActor;

    gBattleCamShotControl.shotFlags |= 1;
    do {
        pickedShot = camShotPickRandom(gBattleCamShotLines);
        if (pickedShot == (s32) gBattleCamShotSpecialLine) {
            firstActor = actorSlotGetActor(firstActorSlot);
            secondActor = actorSlotGetActor(secondActorSlot);
            if (firstActor == 0 || secondActor == 0) {
                secondActor = 0;
            }
        }
    } while (gBattleCamShotControl.lastLineId == pickedShot);
    gBattleCamShotControl.queue = gBattleCamShotLines;
    camShotApplyPicked(pickedShot, firstActorSlot, secondActorSlot);
    gBattleCamShotControl.lastLineId = pickedShot;
}

/* Clears shot flag bit 0, then starts a random shot of gBattleCamShotRandomClearATable that differs from the last one. */
void camShotSubmitRandomClearA(s32 firstActorSlot, s32 secondActorSlot) {
    s32 pickedShot;

    gBattleCamShotControl.shotFlags &= 0xFE;
    do {
        pickedShot = camShotPickRandom(gBattleCamShotRandomClearATable);
    } while (gBattleCamShotControl.lastLineId == pickedShot);
    gBattleCamShotControl.queue = gBattleCamShotRandomClearATable;
    camShotApplyPicked(pickedShot, firstActorSlot, secondActorSlot);
    gBattleCamShotControl.lastLineId = pickedShot;
}

s32 actorSlotGetExtent(s32 slot);

typedef struct BattleActorSlots {
    u8 battleMode;
    u8 firstActorSlot;
    u8 secondActorSlot;
} BattleActorSlots;

extern unsigned char gBattleModeActors[];

#define gBattleActorSlots (*(BattleActorSlots *) gBattleModeActors)

extern void *gBattleCamShotModeTableDefault[];
extern void *gBattleCamShotModeTableExtent[];
extern void *gBattleCamShotEntryR26[];

/* Mode shot: does nothing while shot flag bit 0 is set. Otherwise it picks a shot from one of two lists by the
 * two actors' extents (0xAF and 0xAB are the two values that select the second list), never repeats the last
 * pick, and starts it through camShotApplyPicked. */
void camShotSubmitModeShot(void) {
    s32 firstExtent;
    s32 secondExtent;
    void **shotTable;
    s32 pickedShot;
    s32 shotFlags;

    shotFlags = gBattleCamShotControl.shotFlags;
    if (shotFlags & 1) {
        return;
    }
    firstExtent = actorSlotGetExtent(gBattleActorSlots.firstActorSlot);
    secondExtent = actorSlotGetExtent(gBattleActorSlots.secondActorSlot);
    if (firstExtent != 0xAF && firstExtent != 0xAB && secondExtent != 0xAF && secondExtent != 0xAB) {
        shotTable = gBattleCamShotModeTableDefault;
    } else {
        shotTable = gBattleCamShotModeTableExtent;
    }
    do {
        pickedShot = camShotPickRandom(shotTable);
        if (pickedShot == (s32) gBattleCamShotEntryR26) {
            if (actorSlotGetActor(gBattleActorSlots.secondActorSlot) == 0) {
                return;
            }
        }
    } while (gBattleCamShotControl.lastModeLineId == pickedShot);
    gBattleCamShotControl.queue = shotTable;
    camShotApplyPicked(pickedShot, gBattleActorSlots.firstActorSlot, gBattleActorSlots.secondActorSlot);
    gBattleCamShotControl.lastModeLineId = pickedShot;
}

extern void *gBattleCamShotFixedClearATable[];

/* Clears shot flag bit 0, then submits the shot list gBattleCamShotFixedClearATable through camShotSubmitRandom. */
void camShotSubmitFixedClearA(s32 firstActorSlot, s32 secondActorSlot) {
    gBattleCamShotControl.shotFlags &= 0xFE;
    camShotSubmitRandom(gBattleCamShotFixedClearATable, firstActorSlot, secondActorSlot);
}

extern void *gBattleCamShotFixedSetBTable[];

/* Sets shot flag bit 0, then submits the shot list gBattleCamShotFixedSetBTable through camShotSubmitRandom. */
void camShotSubmitFixedSetB(s32 firstActorSlot, s32 secondActorSlot) {
    gBattleCamShotControl.shotFlags |= 1;
    camShotSubmitRandom(gBattleCamShotFixedSetBTable, firstActorSlot, secondActorSlot);
}

extern void *gBattleCamShotRandomClearBTable[];

/* Starts a random shot of gBattleCamShotRandomClearBTable that differs from the last one, remembers the list, then clears shot flag bit 0. */
void camShotSubmitRandomClearB(s32 firstActorSlot, s32 secondActorSlot) {
    s32 pickedShot;

    do {
        pickedShot = camShotPickRandom(gBattleCamShotRandomClearBTable);
    } while (gBattleCamShotControl.lastLineId == pickedShot);
    gBattleCamShotControl.queue = gBattleCamShotRandomClearBTable;
    gBattleCamShotControl.shotFlags &= 0xFE;
    camShotApplyPicked(pickedShot, firstActorSlot, secondActorSlot);
    gBattleCamShotControl.lastLineId = pickedShot;
}

extern void *gBattleCamShotRandomSetCTable[];

/* Starts a random shot of gBattleCamShotRandomSetCTable that differs from the last one, remembers the list, then sets shot flag bit 0. */
void camShotSubmitRandomSetC(s32 firstActorSlot, s32 secondActorSlot) {
    s32 pickedShot;

    do {
        pickedShot = camShotPickRandom(gBattleCamShotRandomSetCTable);
    } while (gBattleCamShotControl.lastLineId == pickedShot);
    gBattleCamShotControl.queue = gBattleCamShotRandomSetCTable;
    gBattleCamShotControl.shotFlags |= 1;
    camShotApplyPicked(pickedShot, firstActorSlot, secondActorSlot);
    gBattleCamShotControl.lastLineId = pickedShot;
}

/* Shot names (" r05", " r26": a 0xC0C0400C header word and the name) and the short names used by the shot lists. */
const unsigned int gBattleCamShotTagR05[4] = { 0xC0C0400C, 0x35307220, 0, 0 };

const unsigned int gBattleCamShotTagR26[4] = { 0xC0C0400C, 0x36327220, 0, 0 };

const char gBattleCamShotNameR302[8] = "r302";

const char gBattleCamShotNameR312[8] = "r312";

extern char gBattleCamShotNameR06[];
extern char gBattleCamShotNameR23[];
extern char gBattleCamShotNameR24[];
extern char gBattleCamShotNameR27[];
extern char gBattleCamShotNameR28[];
extern char gBattleCamShotNameR29[];
extern char gBattleCamShotNameR30[];
extern char gBattleCamShotNameR31[];
extern char gBattleCamShotNameR32[];
extern char gBattleCamShotNameR33[];
extern char gBattleCamShotNameR34[];
extern char gBattleCamShotNameR35[];
extern char gBattleCamShotNameR36[];
extern char gBattleCamShotNameR37[];
extern char gBattleCamShotNameR38[];

void *gBattleCamShotSpecialLine[2] = {
    gCamShotStreamCompact,
    gBattleCamShotTagR05
};

float gBattleCamShotRShotStreamR06[26] = {
    2.0f, 98313.0f, 3.0f, 0.449999988f,
    0.0f, -1.79999995f, 0.0f, 4.0f,
    0.400000006f, 1.70000005f, -1.5f, 8.5f,
    5.0f, 1.0f, 10.0f, 3.0f,
    0.449999988f, 0.0f, -1.79999995f, 0.0f,
    4.0f, 0.400000006f, 1.70000005f, -1.5f,
    8.5f, 0.0f
};

void *gBattleCamShotEntryR06[2] = {
    gBattleCamShotRShotStreamR06,
    gBattleCamShotNameR06
};

void *gBattleCamShotLines[6] = {
    &gCamShotEntryR02,
    &gCamShotEntryR03,
    &gCamShotEntryR04,
    gBattleCamShotSpecialLine,
    gBattleCamShotEntryR06,
    0
};

void *gBattleCamShotRandomClearATable[6] = {
    &gCamShotEntryR02,
    &gCamShotEntryR03,
    &gCamShotEntryR04,
    gBattleCamShotEntryR06,
    0,
    0
};

float gBattleCamShotRShotStreamR23[14] = {
    2.0f, 32769.0f, 3.0f, 0.5f,
    0.0f, -2.0f, 0.0f, 4.0f,
    0.200000003f, 17.5f, -5.0f, 20.0f,
    0.0f, 0.0f
};

void *gBattleCamShotEntryR23[2] = {
    gBattleCamShotRShotStreamR23,
    gBattleCamShotNameR23
};

float gBattleCamShotRShotStreamR24[14] = {
    2.0f, 129.0f, 3.0f, 0.600000024f,
    0.0f, -2.5f, 0.0f, 4.0f,
    0.800000012f, 21.0f, -2.29999995f, -20.0f,
    0.0f, 0.0f
};

void *gBattleCamShotEntryR24[2] = {
    gBattleCamShotRShotStreamR24,
    gBattleCamShotNameR24
};

float gBattleCamShotRShotStreamR26[14] = {
    2.0f, 2050.0f, 3.0f, 0.699999988f,
    0.0f, -3.0f, 0.0f, 4.0f,
    0.699999988f, 25.0f, -16.5f, -4.0f,
    0.0f, 0.0f
};

void *gBattleCamShotEntryR26[2] = {
    gBattleCamShotRShotStreamR26,
    gBattleCamShotTagR26
};

float gBattleCamShotRShotStreamR27[14] = {
    2.0f, 32769.0f, 3.0f, 0.300000012f,
    0.0f, -3.0f, 0.0f, 4.0f,
    0.5f, 10.5f, 7.55000019f, 21.5f,
    0.0f, 0.0f
};

void *gBattleCamShotEntryR27[2] = {
    gBattleCamShotRShotStreamR27,
    gBattleCamShotNameR27
};

float gBattleCamShotRShotStreamR28[26] = {
    2.0f, 2048.0f, 3.0f, 0.5f,
    0.0f, -2.5f, 0.0f, 4.0f,
    0.0f, 25.0f, -13.0f, 35.0f,
    5.0f, 4.0f, 15.0f, 3.0f,
    0.5f, 0.0f, -2.5f, 0.0f,
    4.0f, 0.0f, 16.0f, -12.0f,
    20.0f, 0.0f
};

void *gBattleCamShotEntryR28[2] = {
    gBattleCamShotRShotStreamR28,
    gBattleCamShotNameR28
};

float gBattleCamShotRShotStreamR29[26] = {
    2.0f, 2048.0f, 3.0f, 0.300000012f,
    0.0f, -3.0f, 0.0f, 4.0f,
    0.5f, 15.5f, -2.0f, -6.30000019f,
    5.0f, 4.0f, 25.0f, 3.0f,
    0.600000024f, 0.0f, -3.0f, 0.0f,
    4.0f, 1.0f, 26.0f, -1.5f,
    7.5f, 0.0f
};

void *gBattleCamShotEntryR29[2] = {
    gBattleCamShotRShotStreamR29,
    gBattleCamShotNameR29
};

void *gBattleCamShotModeTableDefault[8] = {
    gBattleCamShotEntryR23,
    gBattleCamShotEntryR24,
    gBattleCamShotEntryR26,
    gBattleCamShotEntryR27,
    gBattleCamShotEntryR28,
    gBattleCamShotEntryR29,
    0,
    0
};

void *gBattleCamShotModeTableExtent[6] = {
    gBattleCamShotEntryR23,
    gBattleCamShotEntryR27,
    gBattleCamShotEntryR28,
    gBattleCamShotEntryR29,
    0,
    0
};

float gBattleCamShotRShotStreamR30[14] = {
    2.0f, 6144.0f, 3.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 4.0f,
    0.0f, 12.5f, -5.0f, -70.0f,
    0.0f, 0.0f
};

void *gBattleCamShotEntryR30[2] = {
    gBattleCamShotRShotStreamR30,
    gBattleCamShotNameR30
};

float gBattleCamShotRShotStreamR31[14] = {
    2.0f, 2048.0f, 3.0f, 0.0f,
    0.0f, -2.0f, 0.0f, 4.0f,
    0.0f, 10.0f, -7.0f, -40.0f,
    0.0f, 0.0f
};

void *gBattleCamShotEntryR31[2] = {
    gBattleCamShotRShotStreamR31,
    gBattleCamShotNameR31
};

float gBattleCamShotRShotStreamR32[14] = {
    2.0f, 4099.0f, 3.0f, 0.5f,
    0.0f, -3.20000005f, 0.0f, 4.0f,
    0.0f, 4.5f, 0.5f, 28.0f,
    0.0f, 0.0f
};

void *gBattleCamShotEntryR32[2] = {
    gBattleCamShotRShotStreamR32,
    gBattleCamShotNameR32
};

void *gBattleCamShotFixedClearATable[4] = {
    gBattleCamShotEntryR30,
    gBattleCamShotEntryR31,
    gBattleCamShotEntryR32,
    0
};

float gBattleCamShotRShotStreamR302[14] = {
    2.0f, 37123.0f, 3.0f, 0.349999994f,
    0.0f, -3.0f, 0.0f, 4.0f,
    0.0f, 3.5f, 1.0f, 18.0f,
    0.0f, 0.0f
};

void *gBattleCamShotEntryR302[2] = {
    gBattleCamShotRShotStreamR302,
    gBattleCamShotNameR302
};

float gBattleCamShotRShotStreamR312[16] = {
    2.0f, 37123.0f, 3.0f, 0.300000012f,
    0.0f, -3.0f, 0.0f, 4.0f,
    0.0f, 4.0f, -1.5f, 20.0f,
    6.0f, 0.0925023779f, 0.0f, 0.0f
};

void *gBattleCamShotEntryR312[2] = {
    gBattleCamShotRShotStreamR312,
    gBattleCamShotNameR312
};

void *gBattleCamShotFixedSetBTable[4] = {
    gBattleCamShotEntryR302,
    gBattleCamShotEntryR312,
    0,
    0
};

float gBattleCamShotRShotStreamR33[16] = {
    2.0f, 71681.0f, 3.0f, 0.349999994f,
    0.0f, -3.0f, 0.0f, 4.0f,
    0.0f, 3.5f, 1.70000005f, 22.0f,
    6.0f, 0.209439352f, 0.0f, 0.0f
};

void *gBattleCamShotEntryR33[2] = {
    gBattleCamShotRShotStreamR33,
    gBattleCamShotNameR33
};

float gBattleCamShotRShotStreamR34[16] = {
    2.0f, 69633.0f, 3.0f, 0.0f,
    0.0f, -3.5f, -5.5f, 4.0f,
    0.0f, 8.5f, -4.0f, -35.0f,
    6.0f, -0.209439352f, 0.0f, 0.0f
};

void *gBattleCamShotEntryR34[2] = {
    gBattleCamShotRShotStreamR34,
    gBattleCamShotNameR34
};

float gBattleCamShotRShotStreamR35[30] = {
    2.0f, 72192.0f, 3.0f, 0.0f,
    0.0f, -3.5f, -5.5f, 4.0f,
    0.0f, 3.0f, -4.0f, -30.0f,
    6.0f, -0.174532801f, 5.0f, 4.0f,
    25.0f, 3.0f, 0.5f, 0.0f,
    3.0f, 0.0f, 4.0f, 1.0f,
    3.0f, 2.4000001f, -17.0f, 6.0f,
    -0.174532801f, 0.0f
};

void *gBattleCamShotEntryR35[2] = {
    gBattleCamShotRShotStreamR35,
    gBattleCamShotNameR35
};

void *gBattleCamShotRandomClearBTable[4] = {
    gBattleCamShotEntryR33,
    gBattleCamShotEntryR34,
    gBattleCamShotEntryR35,
    0
};

float gBattleCamShotRShotStreamR36[16] = {
    2.0f, 4353.0f, 3.0f, 0.349999994f,
    0.0f, -3.0f, 0.0f, 4.0f,
    0.0f, 3.70000005f, 1.70000005f, 19.0f,
    6.0f, 0.174532801f, 0.0f, 0.0f
};

void *gBattleCamShotEntryR36[2] = {
    gBattleCamShotRShotStreamR36,
    gBattleCamShotNameR36
};

float gBattleCamShotRShotStreamR37[28] = {
    2.0f, 6144.0f, 3.0f, 0.0f,
    0.0f, -3.0f, 0.0f, 4.0f,
    0.0f, 3.79999995f, 0.5f, -19.0f,
    1.0f, 40.0f, 5.0f, 7.0f,
    5.0f, 3.0f, 1.0f, 0.0f,
    -3.0f, 0.0f, 4.0f, 1.0f,
    3.0f, 1.0f, 22.0f, 0.0f
};

void *gBattleCamShotEntryR37[2] = {
    gBattleCamShotRShotStreamR37,
    gBattleCamShotNameR37
};

float gBattleCamShotRShotStreamR38[16] = {
    2.0f, 4097.0f, 3.0f, 0.0f,
    0.0f, -3.0f, 0.0f, 4.0f,
    1.0f, 6.5f, -1.5f, -25.0f,
    6.0f, 0.174532801f, 0.0f, 0.0f
};

void *gBattleCamShotEntryR38[2] = {
    gBattleCamShotRShotStreamR38,
    gBattleCamShotNameR38
};

void *gBattleCamShotRandomSetCTable[4] = {
    gBattleCamShotEntryR36,
    gBattleCamShotEntryR37,
    gBattleCamShotEntryR38,
    0
};

/* .sdata: the shot names (4-byte arrays, 8-aligned). */
char gBattleCamShotNameR06[] = "r06";

char gBattleCamShotNameR23[] = "r23";

char gBattleCamShotNameR24[] = "r24";

char gBattleCamShotNameR27[] = "r27";

char gBattleCamShotNameR28[] = "r28";

char gBattleCamShotNameR29[] = "r29";

char gBattleCamShotNameR30[] = "r30";

char gBattleCamShotNameR31[] = "r31";

char gBattleCamShotNameR32[] = "r32";

char gBattleCamShotNameR33[] = "r33";

char gBattleCamShotNameR34[] = "r34";

char gBattleCamShotNameR35[] = "r35";

char gBattleCamShotNameR36[] = "r36";

char gBattleCamShotNameR37[] = "r37";

char gBattleCamShotNameR38[] = "r38";
