/*
 * The battle camera shot director of the E.S. battle: the current shot mode and its two E.S. (gBattleArmedTrigger), the reset
 * of camera 0, the per-frame update that plays the shot, and the outcome code of the current attack.
 */
#include "common.h"
#include "shared.h"
#include "main/xgl_2.h"
#include "main/xgl_camera.h"
#include "ov02/robo_attackseq.h"
#include "ov02/battle_data_records.h"
#include "main/runtime.h"

typedef int s32;

typedef struct BattleCameraShot {
    AlignedVector4 vectors[4];              /* +0x00: copies of gDefaultSpringOffset after arming is reset */
    float unk_40;                           /* +0x40: 0 after a reset */
    float unk_44;                           /* +0x44: 0 after a reset */
    s32 firstActorTblIndex;                             /* +0x48: -1 after a reset */
    s32 secondActorTblIndex;                             /* +0x4C: -1 after a reset */
    s32 shotMode;
    s32 debugCameraActive;
    unsigned char unk_58[0x60 - 0x58];      /* the reset clears 0x60 bytes */
} BattleCameraShot;

static BattleCameraShot gBattleArmedTrigger;
/* Cleared by battleCameraShotReset; when non-zero, battleCameraShotDebugPoll calls debugCameraUpdate and marks the debug camera
 * active (battleCameraShotUpdate then skips one update step). */
extern s32 gBattleCameraShotDebugRequest;
void battleEnterModeOne(void);
void debugCameraUpdate(void);

/* The kind of the current E.S. attack (reported by the damageKind native): 0 a weapon attack without a combination or a weapon
 * technique, 1 another special attack, 2 or 3 a weapon attack with a combination of one or two rounds, -1 an item or no
 * attack. */
s32 roboAttackSeqKindGet(void) {
    RoboAttackSeq *attackSeq;
    s32 resultCode;

    attackSeq = roboAttackSeqGetState();
    resultCode = -1;
    switch (attackSeq->unk_1C) {
    case 0:
    case 1:
        if (attackSeq->combinationState == 2) {
            if (attackSeq->combinationAttackersGranted == 1) {
                resultCode = 2;
            } else if (attackSeq->combinationAttackersGranted == 2) {
                resultCode = 3;
            }
        } else {
            resultCode = 0;
        }
        break;
    case 2:
        if (attackSeq->tech != 0 && attackSeq->tech->kind == 0) {
            resultCode = 0;
        } else {
            resultCode = 1;
        }
        break;
    }
    return resultCode;
}

/* Field of view of camera 0 while the shot state is reset: 50 degrees in radians. */
#define BATTLE_CAMERA_SHOT_FOV 0.8726647f

/* Clears the camera shot state and gBattleCameraShotDebugRequest, places camera 0 (state 4), enters battle mode one and sets the trigger's
 * four vectors, two floats and two ids to their start values. */
void battleCameraShotReset(void) {
    struct XglCamera *camera;

    gBattleCameraShotDebugRequest = 0;
    memset(&gBattleArmedTrigger, 0, sizeof(gBattleArmedTrigger));
    camera = xglStudioGetCamera2(0);
    camera->cameraState = 4;
    camera->travel.rotation.x = 0.0f;
    camera->travel.rotation.y = 0.0f;
    camera->travel.rotation.z = 0.0f;
    camera->travel.position.x = 0.0f;
    camera->travel.position.y = 2.0f;
    camera->travel.position.z = 6.0f;
    camera->travel.fov = BATTLE_CAMERA_SHOT_FOV;
    battleEnterModeOne();
    /* kept: last vector first decides the emitted order. */
    gBattleArmedTrigger.vectors[3] = gDefaultSpringOffset;
    gBattleArmedTrigger.vectors[2] = gDefaultSpringOffset;
    gBattleArmedTrigger.vectors[1] = gDefaultSpringOffset;
    gBattleArmedTrigger.vectors[0] = gDefaultSpringOffset;
    /* kept: the chained assignment decides the emitted order. */
    gBattleArmedTrigger.unk_40 = gBattleArmedTrigger.unk_44 = 0.0f;
    gBattleArmedTrigger.firstActorTblIndex = gBattleArmedTrigger.secondActorTblIndex = -1;
}

/* Debug camera hook: when gBattleCameraShotDebugRequest is set, runs debugCameraUpdate and marks the debug camera active. */
void battleCameraShotDebugPoll(void)
{
    /* kept: the local pointer forms the address before the test (direct member access changes the emitted order). */
    BattleCameraShot *trigger = &gBattleArmedTrigger;

    if (gBattleCameraShotDebugRequest != 0) {
        debugCameraUpdate();
        trigger->debugCameraActive = 1;
    }
}

void battleCameraUpdate();

/* Per-frame update of the camera shot: when the debug camera was active it is cleared and the frame is skipped; otherwise a
 * shot with a mode runs one battle update step (the camera director). */
void battleCameraShotUpdate(void) {
    s32 hasShotMode;

    if (gBattleArmedTrigger.debugCameraActive != 0) {
        gBattleArmedTrigger.debugCameraActive = 0;
    } else {
        hasShotMode = gBattleArmedTrigger.shotMode != 0;
        /* kept: the do/while(0) keeps the call out of tail position; plain if/else changes the frame. */
        do { if (hasShotMode) { battleCameraUpdate(); } } while (0);
    }
}

s32 roboUnitTblIndexFind(BattleActor *actor);
s32 camShotSubmitScaled(void);
s32 camShotSetupPair(s32 a, s32 b);
s32 camShotSubmitRandomR70(s32 a);
s32 camShotSubmitRandomR80(s32 a);
s32 camShotPlayRandomLine(s32 a, s32 b);
s32 camShotSubmitRandomClearA(s32 a, s32 b);
s32 camShotSubmitModeShot(void);
s32 camShotSubmitFixedClearA(s32 a, s32 b);
s32 camShotSubmitFixedSetB(s32 a, s32 b);
s32 camShotSubmitRandomClearB(s32 a, s32 b);
s32 camShotSubmitRandomSetC(s32 a, s32 b);
s32 camShotSubmitSelectedActors(void);
s32 camShotSubmitModeAndMark(s32 a);
s32 camShotSubmitValueList(s32 a);
s32 camShotSubmitDefault(void);
s32 camShotSubmitListA(s32 a);
s32 camShotSubmitListB(s32 a);
s32 camShotSubmitListC(s32 a);
s32 camShotSubmitListD(s32 a);
s32 camShotSubmitListE(s32 a);
s32 camShotSubmitListF(s32 a);

/* Selects the camera shot of an E.S. step: stores the shot mode and the table indices of the two battle actors in
 * gBattleArmedTrigger, then starts the shot (text function) that the mode selects. */
void battleCameraShotSet(s32 armMode, BattleActor *firstActor, BattleActor *secondActor) {
    BattleCameraShot *trigger = &gBattleArmedTrigger;

    trigger->firstActorTblIndex = roboUnitTblIndexFind(firstActor);
    trigger->secondActorTblIndex = roboUnitTblIndexFind(secondActor);
    trigger->shotMode = armMode;
    switch (armMode) {
    case 1:
        camShotSetupPair(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 2:
        camShotPlayRandomLine(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 3:
        camShotPlayRandomLine(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 4:
        camShotSubmitRandomClearA(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 5:
        camShotSubmitRandomSetC(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 6:
        camShotSubmitRandomClearB(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 7:
        camShotSubmitModeShot();
        return;
    case 8:
        camShotSubmitSelectedActors();
        return;
    case 9:
        camShotSubmitModeShot();
        return;
    case 10:
        camShotPlayRandomLine(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        camShotSubmitModeShot();
        return;
    case 11:
        camShotSubmitModeAndMark(trigger->firstActorTblIndex);
        return;
    case 12:
        camShotSubmitFixedClearA(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 13:
        camShotSubmitFixedSetB(trigger->firstActorTblIndex, trigger->secondActorTblIndex);
        return;
    case 14:
        camShotSubmitRandomR70(trigger->firstActorTblIndex);
        return;
    case 15:
        camShotSubmitRandomR70(trigger->firstActorTblIndex);
        return;
    case 16:
        camShotSubmitRandomR70(trigger->firstActorTblIndex);
        return;
    case 17:
        camShotSubmitValueList(trigger->firstActorTblIndex);
        return;
    case 18:
        camShotSubmitDefault();
        return;
    case 19:
        camShotSubmitListA(trigger->firstActorTblIndex);
        return;
    case 20:
        camShotSubmitListB(trigger->secondActorTblIndex);
        return;
    case 21:
        camShotSubmitListC(trigger->secondActorTblIndex);
        return;
    case 22:
        camShotSubmitRandomR80(trigger->firstActorTblIndex);
        return;
    case 23:
        camShotSubmitRandomR70(trigger->firstActorTblIndex);
        return;
    case 24:
        camShotSubmitScaled();
        return;
    case 25:
        camShotSubmitListD(trigger->firstActorTblIndex);
        return;
    case 26:
        camShotSubmitListE(trigger->firstActorTblIndex);
        return;
    case 27:
        camShotSubmitListF(trigger->firstActorTblIndex);
        break;
    }
}
