#include "common.h"
#include "main/xgl_pad.h"
#include "main/sefEffectRuntime.h"
#include "main/mapProbeTransform.h"

#include "main/xenoActor.h"
#include "quadword.h"
#include "main/gameLoopRuntime.h"

typedef signed char s8;
typedef int s32;
typedef float f32;
typedef short s16;

struct SefEffectObject;
struct SefEffectObject;

typedef struct Matrix4Rows {
    Vector4 m[4];
} Matrix4Rows;

typedef struct ActorModel ActorModel;

/*
 * Controller state of the player unit, at +0x150 of the unit record (not a sound state): the stick or d-pad deflection
 * (inputMagnitude) drives the walk animation mode, the engine sound and step thumps of an E.S. and the movement vector.
 */
typedef struct PlayerControlState {
    s32 characterId; /* +0x00: first argument of trapShotTableFind */
    unsigned char unmodeled_04[0x08 - 0x04];
    s32 mode; /* +0x08: movement mode, the switch value of playerFrameUpdate */
    u16 countdown; /* +0x0C: frames until the action ends */
    s16 thumpTimer; /* +0x0E: frames until the next step thump of an E.S. */
    struct SefEffectObject *effectObject; /* +0x10: footstep effect object to release */
    f32 fadeLevel; /* +0x14: faded toward inputMagnitude by esEngineSoundUpdate */
    f32 moveSpeed; /* +0x18: top speed of the movement vector */
    f32 inputMagnitude; /* +0x1C: stick deflection, 0 when idle */
    f32 previousMagnitude; /* +0x20: inputMagnitude of the previous frame */
    unsigned char unmodeled_24[0x30 - 0x24];
    AlignedVector4 moveVector; /* +0x30 */
    f32 cameraYaw; /* +0x40 */
    f32 previousCameraYaw; /* +0x44 */
    unsigned char unmodeled_48[0x50 - 0x48];
    Matrix4Rows cameraMatrix; /* +0x50: yaw rotation of the camera */
    s16 requestedMode; /* +0x90: 0xC when the wait ends, 0 when it is cleared */
    s16 appliedMode; /* +0x92 */
    XenoActor *linkedA; /* +0x94: first linked actor, also copied into the sefSpawnEffectFromRequest argument block */
    XenoActor *linkedB; /* +0x98: second linked actor */
    XenoActor *linkedNode; /* +0x9C: actor whose draw flags and position playerTrapAimUpdate edits */
    union {
        Vector4 v;
        s32 quadBits[4];
    } targetPoint; /* +0xA0: point found by playerProbeForwardPoint, copied to the linked node by playerTrapAimUpdate */
    u8 probeBlock[0xC0 - 0xB0]; /* +0xB0: block passed to actorSlideMove (actor +0x200) */
    s32 targetKey; /* +0xC0: key of the chosen talk or examine target (entry of the event slot list) */
    s32 waitFrames; /* +0xC4: idle frames counted before the idle motion request */
} PlayerControlState;

typedef struct PlayerUnit {
    s32 activeFlags;     /* +0x00: bit 0x400000 = live */
    s32 previousFlags;   /* +0x04 */
    s32 moveEdgeFlags; /* +0x08: 0x80000 = input just stopped, 0x40000 = input just started */
    unsigned char unmodeled_0C[0x24 - 0x0C];
    ActorModel *model; /* +0x24: the actor model, argument of XenoActorIsDone */
    unsigned char unmodeled_28[0x2C - 0x28];
    s32 slotId; /* +0x2C */
    unsigned char unmodeled_30[0x40 - 0x30];
    f32 position[4]; /* +0x40: vector tested by the list scan of playerFindNearestTarget */
    unsigned char unmodeled_50[0x150 - 0x50];
    PlayerControlState control; /* +0x150 */
} PlayerUnit;

/* Argument block of the sound effect start calls (sefRequestInitPlaced fills the defaults, sefSpawnEffectFromRequest starts it). */
typedef struct SefObjectPlayArgs {
    ActorModel *ownerModel;
    ActorModel *otherModel;
    XenoActor *linkedA;
    XenoActor *linkedB;
    s32 unmodeled_10[7];
    s32 effectId; /* +0x2C: effect id; for playerActionEffectStart the result of trapShotTableFind */
    s32 unmodeled_30[20];
} SefObjectPlayArgs;

typedef struct FootstepEffectEntry {
    s32 surfaceKey;
    s32 effectId;
} FootstepEffectEntry;

void sefRequestInitPlaced(SefObjectPlayArgs *args);
struct SefEffectObject *sefSpawnEffectFromRequest(SefObjectPlayArgs *args);
void sefHandleSetAlpha(struct SefEffectObject *object, f32 value);

const FootstepEffectEntry gEsEngineEffectTable[4] = {
    { 0x0000000D, 0x1014D003 },
    { 0x0000000E, 0x1014B003 },
    { 0x0000000F, 0x1014A003 },
    { 0x00000010, 0x1014C003 },
};

/* Starts the engine sound effect of the E.S. whose id is in characterId (table gEsEngineEffectTable, keyed by E.S. id 13 to 16), silent until faded in. */
void esEngineSoundStart(PlayerUnit *actor) {
    s32 footstepEffectId;
    SefObjectPlayArgs effectArgs;
    PlayerControlState *control;
    s32 i;

    footstepEffectId = 0;
    control = &actor->control;
    if ((actor->activeFlags & 0x100) == 0) {
        return;
    }
    control->thumpTimer = 0;
    for (i = 0; i < 4; i++) {
        if (control->characterId == gEsEngineEffectTable[i].surfaceKey) {
            footstepEffectId = gEsEngineEffectTable[i].effectId;
            break;
        }
    }
    if (footstepEffectId == 0) {
        return;
    }
    sefRequestInitPlaced(&effectArgs);
    effectArgs.ownerModel = actor->model;
    effectArgs.effectId = footstepEffectId;
    control->effectObject = sefSpawnEffectFromRequest(&effectArgs);
    sefHandleSetAlpha(control->effectObject, 0.0f);
}

void sefEffectHandleRelease(struct SefEffectObject *effectObject);

/* Engine sound update of an E.S.: repeats the step thump every 30 frames while moving and fades the engine effect with the input magnitude. */
void esEngineSoundUpdate(PlayerUnit *actor) {
    SefObjectPlayArgs effectArgs;
    PlayerControlState *control;

    control = &actor->control;
    if ((actor->activeFlags & 0x100) == 0) {
        return;
    }
    if (control->inputMagnitude <= 0.0f) {
        control->thumpTimer = 0;
    } else {
        if (control->effectObject == 0) {
            esEngineSoundStart(actor);
        }
        control->thumpTimer = control->thumpTimer - 1;
        if (control->thumpTimer <= 0) {
            control->thumpTimer = 30;
            sefRequestInitPlaced(&effectArgs);
            effectArgs.effectId = 0x10064033;
            effectArgs.ownerModel = actor->model;
            sefSpawnEffectFromRequest(&effectArgs);
        }
    }
    if (control->effectObject == 0) {
        return;
    }
    if (control->inputMagnitude < control->fadeLevel) {
        control->fadeLevel = control->fadeLevel - 0.05f;
        if (control->fadeLevel < control->inputMagnitude) {
            control->fadeLevel = control->inputMagnitude;
        }
    } else {
        control->fadeLevel = control->fadeLevel + 0.05f;
        if (control->inputMagnitude < control->fadeLevel) {
            control->fadeLevel = control->inputMagnitude;
        }
    }
    if (control->fadeLevel <= 0.0f) {
        sefEffectHandleRelease(control->effectObject);
        control->effectObject = 0;
    } else {
        sefHandleSetAlpha(control->effectObject, control->fadeLevel);
    }
}

/* Releases the footstep effect object of the actor and clears the pointer. */
void playerEngineSoundStop(PlayerUnit *actor) {
    PlayerControlState *playerControl;
    struct SefEffectObject *effectObject;

    playerControl = &actor->control;
    effectObject = playerControl->effectObject;
    if (effectObject != 0) {
        sefEffectHandleRelease(effectObject);
        playerControl->effectObject = 0;
    }
}

f32 MMathCalcDist(f32 *a, f32 *b);
f32 actorFacingError(ActorModel *model, f32 *position);
PlayerUnit *RgDispModelNextByKind(s32 kind, PlayerUnit *prev);

/* Returns the nearest kind-6 actor within 5.0 units and 80 degrees of the actor facing, or 0. */
PlayerUnit *playerFindNearestTarget(PlayerUnit *actor) {
    PlayerUnit *nearest;
    PlayerUnit *candidate;
    f32 nearestDistance;
    f32 distance;

    nearestDistance = 5.0f;
    nearest = 0;
    for (candidate = 0; (candidate = RgDispModelNextByKind(6, candidate)) != 0;) {
        if ((candidate->activeFlags & 0x80) != 0) {
            distance = MMathCalcDist(actor->position, candidate->position);
            if (distance > nearestDistance) {
                continue;
            }
            if (actorFacingError(actor->model, candidate->position) > 1.3962634f) {
                continue;
            }
            nearestDistance = distance;
            nearest = candidate;
        }
    }
    return nearest;
}

/* Collision block at +0x6A0 of the actor model (XenoActor.collision). */
typedef struct ModelCollision {
    s32 unk_00;
    s32 unk_04;
    u8 unmodeled_08[0x1c];
    s32 attribute; /* +0x24: attribute word, shown as ATTR; bits 8 and up hold the surface kind */
} ModelCollision;

/* The model object made by XenoActorAlloc: the head follows the XenoActor layout of include/main/xenoActor.h. */
typedef struct ActorModel {
    s32 unk_00;
    s32 unk_04;
    u8 unmodeled_08[8];
    union {
        Vector4 v;
        s32 quadBits[4];
    } extents; /* +0x10 */
    Vector4 position;  /* +0x20 */
    Vector4 vector30;  /* +0x30 */
    Vector4 angle;     /* +0x40 */
    union {
        Vector4 v;
        s32 quadBits[4];
    } rotation;        /* +0x50: y is the facing angle */
    Vector4 vector60;  /* +0x60 */
    Vector4 vector70;  /* +0x70 */
    Vector4 scale;     /* +0x80 */
    s32 drawFlags;     /* +0x90 */
    u8 unmodeled_94[8];
    s16 unk_9C;
    s16 unk_9E;
    f32 unk_A0;
    u8 unmodeled_A4[0xf8 - 0xa4];
    s32 unk_F8;
    u8 unmodeled_FC[0x12c - 0xfc];
    f32 unk_12C;
    u8 unmodeled_130[0x4ec - 0x130];
    s32 unk_4EC;
    u8 unmodeled_4F0[0x510 - 0x4f0];
    void *unk_510;
    u8 unmodeled_514[0x528 - 0x514];
    void *unk_528;
    u8 unmodeled_52C[0x544 - 0x52c];
    Matrix4Rows *globalMatrices; /* +0x544: one 0x40-byte matrix per hierarchy transform */
    u8 unmodeled_548[0x6a0 - 0x548];
    ModelCollision ct;
} ActorModel;


/* Copies one 16-byte vector with a quadword load and store through $8. */
static inline void CopyVectorMem(Vector4 *destination, Vector4 *source) {
    __asm__ __volatile__("lq $8,0(%5)\n sq $8,0(%4)"
                         : "=m"(destination->x), "=m"(destination->y), "=m"(destination->z), "=m"(destination->w)
                         : "r"(destination), "r"(source), "m"(source->x), "m"(source->y), "m"(source->z), "m"(source->w)
                         : "$8");
}

/* kept apart from PadRecord: its union halfwords are alias set 0, which changes the emitted order of the pad reads. */
typedef struct PadButtonStickView {
    u8 unmodeled_00[0x28];
    u16 held;    /* +0x28 */
    u16 pressed; /* +0x2A */
    u8 unmodeled_2C[0x3a - 0x2c];
    s8 stickX; /* +0x3A: analog stick X, -128 to 127 */
    s8 stickY; /* +0x3B */
    u8 unmodeled_3C[0x66 - 0x3c];
    s8 leftX; /* +0x66 */
    s8 leftY; /* +0x67 */
} PadButtonStickView;

/* Camera record behind the game loop runtime block. */
typedef struct GameCamera {
    u8 unmodeled_00[0xa4];
    f32 yaw; /* +0xA4: camera yaw in radians */
} GameCamera;

/* The game loop runtime block (gGameLoopRuntimeStorage) as this file reads it. */
typedef struct GameLoopRuntimeView {
    s32 loopModeFlags; /* +0x00: bit 0x800 = pad input frozen */
    u8 unmodeled_04[0x24];
    GameCamera *camera; /* +0x28 */
    u8 unmodeled_2C[0x16c - 0x2c];
    f32 gameScale; /* +0x16C: size of one game unit */
    u8 unmodeled_170[0x100];
} GameLoopRuntimeView;

#define gGameLoopRuntimeView (*(GameLoopRuntimeView *) &gGameLoopRuntimeStorage)

void MMathApplyMatrix();
f32 MMathVectorDotProduct(Vector4*,Vector4*);
f32 MMathCalcDistXZ(Vector4*,Vector4*);
f32 UnduCheck();
void MMathNormalizeVector2();

/* Stores (0, 0, 1, 1): x, y and w come from vf0 and z is vf0.w plus 0. */
static inline void VectorSetUnitZ(Vector4 *destination) {
    __asm__ __volatile__("vmove.xyw $vf1, $vf0\n vaddw.z $vf1, $vf0, $vf0w\n sqc2 $vf1, 0(%4)"
                         : "=m"(destination->x), "=m"(destination->y), "=m"(destination->z), "=m"(destination->w)
                         : "r"(destination));
}

/* Stores (0, 0, value, 1): vf2 is vf0 with z replaced by the scalar. */
static inline void VectorSetZ(Vector4 *destination, f32 value) {
    __asm__ __volatile__(
        "mfc1 $8, %1\n qmtc2 $8, $vf1\n vmove.xyw $vf2, $vf0\n vaddx.z $vf2, $vf0, $vf1x\n sqc2 $vf2, 0(%0)"
        :
        : "r"(destination), "f"(value)
        : "$8", "memory");
}

/* destination.xyz = left.xyz - right.xyz; w is copied from left. */
static inline void VectorSubXyz(Vector4 *destination, Vector4 *left, Vector4 *right) {
    __asm__ __volatile__("lqc2 $vf1,0(%1)\n lqc2 $vf2,0(%2)\n vsub.xyz $vf1,$vf1,$vf2\n sqc2 $vf1,0(%0)"
                         :
                         : "r"(destination), "r"(left), "r"(right)
                         : "memory");
}

extern s16 gTrapCount[];
void MMathRotateMatrixY(Matrix4Rows*,Matrix4Rows*,f32);

/*
 * Looks ahead of the actor: casts a ray along its facing direction, at most three game units long and cut short by
 * the actors of kind 0x21D0 in front of it, and stores the end point (snapped by UnduCheck) in targetPoint.
 */
void playerProbeForwardPoint(PlayerUnit *actor) {
    Matrix4Rows facingMatrix;
    Vector4 direction;
    Vector4 directionToOther;
    ActorModel *model = actor->model;
    ModelCollision *collision = &model->ct;
    s32 savedFirstWord;
    s32 savedSecondWord;
    s32 savedAttribute;
    PlayerControlState *control;
    PlayerUnit *otherActor;
    ActorModel *otherModel;
    f32 reach;
    f32 alignment;
    f32 clearance;

    reach = gGameLoopRuntimeView.gameScale * 3.0f;
    savedFirstWord = collision->unk_00;
    savedSecondWord = collision->unk_04;
    savedAttribute = collision->attribute;
    control = &actor->control;
    MMathRotateMatrixY(&facingMatrix, 0, model->rotation.v.y);
    VectorSetUnitZ(&direction);
    MMathApplyMatrix(&direction, &facingMatrix, &direction);
    actor->activeFlags &= 0x7fffffff;
    otherActor = 0;
    while ((otherActor = RgDispModelNextByKind(0x21d0, otherActor)) != 0) {
        if (otherActor->activeFlags & 0xc) {
            continue;
        }
        otherModel = otherActor->model;
        if (otherModel == 0) {
            continue;
        }
        if (__builtin_fabsf(model->position.y - otherModel->position.y) >
            gGameLoopRuntimeView.gameScale * 0.4f) {
            continue;
        }
        VectorSubXyz(&directionToOther, &otherModel->position, &model->position);
        MMathNormalizeVector2(&directionToOther, &directionToOther);
        alignment = MMathVectorDotProduct(&direction, &directionToOther);
        if (alignment > 0.0f) {
            alignment *= 1.5f;
            clearance = MMathCalcDistXZ(&model->position, &otherModel->position) - otherModel->extents.v.w * alignment;
            if (clearance < reach) {
                reach = clearance;
            }
        }
    }
    CopyVectorMem(&control->targetPoint.v, &model->position);
    VectorSetZ(&direction, reach);
    MMathApplyMatrix(&direction, &facingMatrix, &direction);
    control->targetPoint.v.y = UnduCheck(&control->targetPoint.v, &direction, collision);
    if ((collision->attribute & ~0xff) == 0x200) {
        actor->activeFlags |= 0x80000000;
    }
    collision->unk_00 = savedFirstWord;
    collision->unk_04 = savedSecondWord;
    collision->attribute = savedAttribute;
}

s32 trapShotTableFind(s32 characterId, s16 waitState);

/* Starts the visual effect of the field action, selected by trapShotTableFind from the character id and the requested mode, between the unit and the other unit. */
void playerActionEffectStart(PlayerUnit *actor, PlayerUnit *partner) {
    PlayerControlState *control;
    SefObjectPlayArgs effectArgs;

    control = &actor->control;
    sefRequestInitPlaced(&effectArgs);
    effectArgs.effectId = trapShotTableFind(control->characterId, control->requestedMode);
    if (effectArgs.effectId != 0) {
        effectArgs.ownerModel = actor->model;
        effectArgs.otherModel = partner->model;
        effectArgs.linkedA = control->linkedA;
        effectArgs.linkedB = control->linkedB;
        sefSpawnEffectFromRequest(&effectArgs);
    }
}

s32 MMathMakeRandomInt();
void seVoiceStartDefault(unsigned int handle);

/* Plays the voice pair of a cue: kind 0 picks one of three random voices (0x5A to 0x5C), any other kind plays 0x5D. */
void playerVoicePlay(s32 cueKind) {
    s32 voice;

    if (cueKind == 0) {
        voice = (MMathMakeRandomInt() % 3) + 0x5A;
    } else {
        voice = 0x5D;
    }
    seVoiceStartDefault(voice);
    seVoiceStartDefault((cueKind != 0) ? 0x5F : 0x5E);
}

void mapUnitStateEdgeUpdate();

/* Sets the "input just started" or "input just stopped" bit of moveEdgeFlags from the two last input magnitudes. */
void playerMoveEdgeFlagsUpdate(PlayerUnit *actor) {
    PlayerControlState *playerControl;
    s32 cleanedFlags;

    playerControl = &actor->control;
    if (!(actor->activeFlags & 0x400000)) {
        mapUnitStateEdgeUpdate();
        if ((actor->previousFlags & 0x400000) && (playerControl->previousMagnitude > 0.0f)) {
            actor->moveEdgeFlags = actor->moveEdgeFlags | 0x80000;
        }
    } else {
        cleanedFlags = actor->moveEdgeFlags;
        cleanedFlags = cleanedFlags & 0xFFF2FFFF;
        actor->moveEdgeFlags = cleanedFlags;
        if (playerControl->previousMagnitude > 0.0f) {
            if (playerControl->inputMagnitude <= 0.0f) {
                actor->moveEdgeFlags = cleanedFlags | 0x80000;
            }
        } else if (playerControl->inputMagnitude > 0.0f) {
            actor->moveEdgeFlags = cleanedFlags | 0x40000;
        }
    }
}

void playerIdleMotionUpdate(PlayerUnit *actor);

void playerPadMoveVectorUpdate(PlayerUnit *actor);


void playerTargetActionUpdate(PlayerUnit *actor);

void playerWalkModeUpdate(PlayerUnit *actor);

void playerTrapAimUpdate(PlayerUnit *actor);

/* kept apart from PlayerUnit: the flag word as a bit-field and pointer union decides the emitted order in playerButtonLatchUpdate. */
typedef struct PlayerInputMagnitudeView {
    u8 unmodeled_00[0x1c];
    f32 inputMagnitude; /* +0x1C of the sound state */
} PlayerInputMagnitudeView;

typedef struct PlayerUnitFlagsView {
    union {
        s32 activeFlags;
        struct {
            u32 unusedLow : 28;
            u32 confirmLatch : 1; /* bit 0x10000000 */
            u32 unusedHigh : 3;
        } bits;
        s32 *wordPointer;
    };
    u8 unmodeled_04[0x14c];
    PlayerInputMagnitudeView control; /* +0x150 */
} PlayerUnitFlagsView;

void playerButtonLatchUpdate(PlayerUnitFlagsView *actor);

void playerFocusTargetUpdate(PlayerUnit *actor);

void playerModeOneUpdate(PlayerUnit *actor);

void playerModeTwoUpdate(PlayerUnit *actor);

void playerModeEndWhenDone(PlayerUnit *actor);
void scGroundEffectUpdate(PlayerUnit *actor);
void playerMotionApply(PlayerUnit *actor);
void XenoActorWrapRotation(ActorModel *model);

/* Per-frame update of the player actor: runs the handler of its movement mode, then syncs flags, footsteps and modes. */
void playerFrameUpdate(PlayerUnit *actor) {
    PlayerControlState *control;
    f32 zeroLevel;

    control = &actor->control;
    actor->moveEdgeFlags &= ~0x2;
    playerPadMoveVectorUpdate(actor);
    switch (control->mode) {
    case 0:
        if ((gGameLoopRuntimeStorage.flags & 0x800) != 0) {
            control->requestedMode = 0;
            break;
        }
        playerIdleMotionUpdate(actor);
        playerTargetActionUpdate(actor);
        playerWalkModeUpdate(actor);
        playerTrapAimUpdate(actor);
        /* kept: the flag view of PlayerUnitFlagsView is the separate view used here (see its definition) */
        playerButtonLatchUpdate((PlayerUnitFlagsView *) actor);
        playerFocusTargetUpdate(actor);
        break;
    case 1:
        playerModeOneUpdate(actor);
        break;
    case 2:
        playerModeTwoUpdate(actor);
        break;
    case 3:
    case 4:
    case 5:
        control->inputMagnitude = 0.0f;
        playerModeEndWhenDone(actor);
        break;
    case 6:
        zeroLevel = 0.0f;
        control->mode = 0;
        control->previousMagnitude = zeroLevel;
        control->inputMagnitude = zeroLevel;
        break;
    }
    playerMoveEdgeFlagsUpdate(actor);
    scGroundEffectUpdate(actor);
    esEngineSoundUpdate(actor);
    playerMotionApply(actor);
    if ((actor->model->ct.attribute & ~0xFF) != 512) {
        return;
    }
    XenoActorWrapRotation(actor->model);
}

f32 MMathCalcLengthXZ();
extern PadRecord PadData[2];

/* Stores vf0, which is (0, 0, 0, 1), into the vector: the origin point. */
static inline void VectorSetOrigin(Vector4 *destination) {
    __asm__ __volatile__("sqc2 $vf0, 0(%0)" : : "r"(destination) : "memory");
}

f32 MMathCalcRotNear(f32,f32);
void MMathDivVectorS(Vector4*,Vector4*,f32);

/* destination.xyz = source.xyz * value; w is copied from source. */
static inline void VectorScaleXyz(Vector4 *destination, Vector4 *source, f32 value) {
    __asm__ __volatile__(
        "lqc2 $vf1,0(%1)\n mfc1 $8, %2\n qmtc2 $8, $vf2\n vmulx.xyz $vf1,$vf1,$vf2x\n sqc2 $vf1, 0(%0)"
        :
        : "r"(destination), "r"(source), "f"(value)
        : "$8", "memory");
}

/* Reads the pad: builds the movement vector (stick or d-pad, rotated by the camera yaw) and its magnitude. */
void playerPadMoveVectorUpdate(PlayerUnit *actor) {
    PlayerControlState *control = &actor->control;
    Vector4 *moveVector = &control->moveVector;
    PadButtonStickView *pad = (PadButtonStickView *) PadData;
    s32 padHeld = pad->held;
    s32 stickX = pad->stickX;
    s32 stickY = pad->stickY;
    s32 leftX = pad->leftX;
    s32 leftY = pad->leftY;
    control->previousMagnitude = control->inputMagnitude;
    control->inputMagnitude = 0;
    VectorSetOrigin(moveVector);
    if (!(actor->activeFlags & 0x400000)) {
        return;
    }
    if (gGameLoopRuntimeView.loopModeFlags & 0x800) {
        return;
    }
    control->previousCameraYaw = control->cameraYaw;
    control->cameraYaw = gGameLoopRuntimeView.camera->yaw;
    if (control->previousMagnitude > 0.0f) {
        control->cameraYaw = control->previousCameraYaw + MMathCalcRotNear(control->previousCameraYaw, control->cameraYaw) * 0.1f;
    }
    /* kept: the cast gives the call an int result, which decides the register of the next test */
    ((s32 (*)(Matrix4Rows *, Matrix4Rows *, f32)) MMathRotateMatrixY)(&control->cameraMatrix, 0, control->cameraYaw);
    if (leftX | leftY) {
        moveVector->x = stickX * 0.0078125f;
        moveVector->z = stickY * 0.0078125f;
        MMathApplyMatrix(moveVector, &control->cameraMatrix, moveVector);
        control->inputMagnitude = MMathCalcLengthXZ(moveVector);
        if (control->inputMagnitude > 1.0f) {
            MMathDivVectorS(moveVector, moveVector, control->inputMagnitude);
            control->inputMagnitude = 1.0f;
        }
        if (padHeld & 1) {
            if (control->inputMagnitude > 0.2842f) {
                control->inputMagnitude = 0.2842f;
            }
        }
        MMathNormalizeVector2(moveVector, moveVector);
        VectorScaleXyz(moveVector, moveVector, control->moveSpeed * control->inputMagnitude);
    }
    if (control->inputMagnitude <= 0.0f) {
        VectorSetOrigin(moveVector);
        if (padHeld & 0x8000) {
            moveVector->x = -0.2842f;
        }
        if (padHeld & 0x2000) {
            moveVector->x = 0.2842f;
        }
        if (padHeld & 0x1000) {
            moveVector->z = -0.2842f;
        }
        if (padHeld & 0x4000) {
            moveVector->z = 0.2842f;
        }
        MMathApplyMatrix(moveVector, &control->cameraMatrix, moveVector);
        control->inputMagnitude = MMathCalcLengthXZ(moveVector);
        if (control->inputMagnitude > 0.2842f) {
            MMathDivVectorS(moveVector, moveVector, control->inputMagnitude);
            control->inputMagnitude = 0.2842f;
        }
        MMathNormalizeVector2(moveVector, moveVector);
        VectorScaleXyz(moveVector, moveVector, control->moveSpeed * control->inputMagnitude);
    }
}


/* Idle motion: counts idle frames while live; after 300 frames requests the idle motion (mode 0xC), then clears it once the model is done. */
void playerIdleMotionUpdate(PlayerUnit *actor) {
    PlayerControlState *playerControl;
    s32 frames;
    s32 belowLimit;

    playerControl = &actor->control;
    if (actor->activeFlags & 0x400000) {
        if (!(playerControl->inputMagnitude > 0.0f)) {
            frames = playerControl->waitFrames + 1;
            belowLimit = frames < 0x12D;
            playerControl->waitFrames = frames;
            if (frames == 0x12C) {
                playerControl->requestedMode = 0xC;
                return;
            }
            if ((belowLimit == 0) && (XenoActorIsDone((XenoActor *) actor->model) != 0)) {
                playerControl->waitFrames = 0;
                playerControl->requestedMode = 0;
            }
        } else {
            playerControl->waitFrames = 0;
        }
    }
}

s32 *interactTargetFind();
PlayerUnit *RgDispModelFindByKey();
s32 breakableShakeClassGet();
f32 MMathCalcDir();
void seVoiceStartDefault(unsigned int handle);
void playerVoicePlay();
void breakableCountdownStart();
void playerActionEffectStart();
void XenoActorSetMode();

/* Target selection on the pad: buttons 4 and 8 step through the list of targets, button 0x80 starts the field action (talk or examine) on the chosen target. */
void playerTargetActionUpdate(PlayerUnit *actor) {
    u16 padHeld = PadData[0].held;
    u16 padPressed = PadData[0].pressed;
    PlayerControlState *control = &actor->control;
    s32 *cueEntry;
    s32 cueId;
    s32 talkKind;
    PlayerUnit *talkTarget;
    XenoActor *linkedA;
    XenoActor *linkedB;

    if ((actor->activeFlags & 0x400000) == 0) {
        return;
    }
    if (padHeld & 2) {
        return;
    }
    if (padPressed & 0x20) {
        return;
    }
    if (padPressed & 0xC) {
        cueEntry = interactTargetFind(control->targetKey, (padPressed & 4) ? 1 : 2);
        cueId = cueEntry ? *cueEntry : 0;
        control->targetKey = cueId;
        if (cueId) {
            seVoiceStartDefault(14);
            return;
        }
    }
    if (!(padPressed & 0x80) || control->targetKey == 0 || (control->targetKey & 0x20000000)) {
        return;
    }
    cueEntry = interactTargetFind(control->targetKey, 0);
    if (cueEntry == 0) {
        return;
    }
    talkTarget = RgDispModelFindByKey(*cueEntry & 0xFFFFFF);
    talkKind = 3;
    control->requestedMode = breakableShakeClassGet(talkTarget);
    control->mode = (control->requestedMode == talkKind) ? 1 : 2;
    actor->model->rotation.v.y = MMathCalcDir(actor->position, talkTarget->position);
    if (control->requestedMode == talkKind) {
        control->countdown = (actor->activeFlags & 0x100) ? 15 : 10;
        playerVoicePlay(0);
    } else {
        control->countdown = 50;
        playerVoicePlay(1);
    }
    breakableCountdownStart(talkTarget, (s16) control->countdown);
    playerActionEffectStart(actor, talkTarget);
    if (control->requestedMode == 4) {
        linkedA = control->linkedA;
        if (linkedA != 0) {
            linkedA->drawFlags &= ~4;
            if (control->characterId != 4 && control->characterId != 6) {
                XenoActorSetMode(linkedA, 6);
            }
        }
        linkedB = control->linkedB;
        if (linkedB != 0) {
            linkedB->drawFlags &= ~4;
            if (control->characterId != 4 && control->characterId != 6) {
                XenoActorSetMode(linkedB, 5);
            }
        }
    }
}

void trapCreate(s32 *block);

/* Kept as its own helper: merging it with CopyVectorMem renumbers the compiler's labels. */
static inline void copyVectorQuadword(Vector4 *destination, Vector4 *source) {
    __asm__ __volatile__("lq $8, 0(%5)\n\tsq $8, 0(%4)"
                         : "=m"(destination->x), "=m"(destination->y), "=m"(destination->z), "=m"(destination->w)
                         : "r"(destination), "r"(source), "m"(source->x), "m"(source->y), "m"(source->z), "m"(source->w)
                         : "$8");
}

/* While live and pad bit 2 is held, runs playerProbeForwardPoint and copies its target point to the linked actor; button 0x80 then starts the request trapCreate. */
void playerTrapAimUpdate(PlayerUnit *actor) {
    PlayerControlState *control;
    XenoActor *linked;
    XenoActor *aimActor;
    s32 itemCount;
    s32 activeSnapshot;
    s32 isLive;
    s32 spawnRequest[6];
    u16 padPressed;
    u16 padHeld;

    control = &actor->control;
    linked = control->linkedNode;
    activeSnapshot = actor->activeFlags;
    isLive = activeSnapshot & 0x400000;
    padHeld = PadData[0].held;
    padPressed = PadData[0].pressed;
    linked->drawFlags |= 4;
    if (isLive == 0) {
        return;
    }
    if ((activeSnapshot & 0x100000) == 0) {
        return;
    }
    if (gTrapCount[0] != 0) {
        return;
    }
    itemCount = itemCountGet(0, 56);
    if (itemCount <= 0) {
        return;
    }
    if ((padHeld & 0x2) == 0) {
        return;
    }
    playerProbeForwardPoint(actor);
    aimActor = control->linkedNode;
    aimActor->drawFlags &= ~4;
    copyVectorQuadword(&aimActor->position, &control->targetPoint.v);
    if ((padPressed & 0x80) == 0) {
        return;
    }
    if (actor->activeFlags < 0) {
        seVoiceStartDefault(3);
        return;
    }
    control->mode = 3;
    control->requestedMode = 7;
    copyVectorQuadword((Vector4 *) spawnRequest, &control->targetPoint.v);
    spawnRequest[4] = 10;
    spawnRequest[5] = actor->slotId;
    trapCreate(spawnRequest);
    itemCountSet(0, 56, itemCount - 1);
}


/* Clears flag 0x10000000 every frame and sets it again when pad button 0x100 is pressed while the actor is idle. */
void playerButtonLatchUpdate(PlayerUnitFlagsView *actor) {
    PlayerInputMagnitudeView *control = &actor->control;
    u16 pressed;
    u16 held;

    held = ((PadButtonStickView *) PadData)->held;
    pressed = ((PadButtonStickView *) PadData)->pressed;
    actor->bits.confirmLatch = 0;
    if (actor->activeFlags & 0x400000) {
        if (control->inputMagnitude > 0.0f) {
            return;
        }
        if (gGameLoopRuntimeStorage.flags & 0x4008) {
            return;
        }
        if (held & 0xC) {
            return;
        }
        if (pressed & 0x20) {
            return;
        }
        if (pressed & 0x100) {
            actor->activeFlags |= 0x10000000;
        }
    }
}

f32 srsAtan2(f32, f32);
void actorSlideMove(void *, void *, void *, void *);
void mapUnitFollowGround(PlayerUnit *, f32);
void footstepCommand(s32, s32, s32, s32);

/* Movement mode 0: sets requestedMode from inputMagnitude (1 below 0.5, 2 above) and turns the model toward moveVector. */
void playerWalkModeUpdate(PlayerUnit *actor) {
    PlayerControlState *control = &actor->control;
    XenoActor *model = (XenoActor *) actor->model;
    AlignedVector4 probe;
    f32 angle;
    f32 turn;

    if ((u32) (control->mode - 1) < 2U) {
        control->inputMagnitude = 0.0f;
        __asm__ __volatile__("sqc2 $vf0, 0(%0)" : : "r"(&control->moveVector) : "memory");
        return;
    }

    QuadwordCopyT0(&probe, &control->moveVector);
    if (!(actor->activeFlags & 0x80000)) {
        probe.w = control->moveSpeed;
        floorKindMoveAlways(&probe, &probe, (struct FloorKindView *) model->collision); /* kept: the collision block is the probe record of tu350.c */
        actorSlideMove(&probe, model, &probe, actor->control.probeBlock);
        angle = UnduCheck(&model->position, &probe, model->collision);
        mapUnitFollowGround(actor, angle);
    }

    actor->activeFlags &= 0xFFFF7FFF;
    if (control->inputMagnitude <= 0.0f) {
        if (control->requestedMode != 0xC) {
            control->requestedMode = 0;
        }
    } else {
        if (control->inputMagnitude < 0.5f) {
            control->requestedMode = 1;
        } else {
            control->requestedMode = 2;
            actor->activeFlags |= 0x8000;
        }
        if (!(actor->activeFlags & 0x40000)) {
            angle = srsAtan2(control->moveVector.x, control->moveVector.z);
            turn = MMathCalcRotNear(model->rotation.y, angle);
            if (0.261799395f < turn) {
                turn = 0.261799395f;
            }
            if (turn < -0.261799395f) {
                turn = -0.261799395f;
            }
            model->rotation.y += turn;
        }
        footstepCommand(0, -1, 0, 0);
    }
    if (actor->activeFlags & 0x40000) {
        control->requestedMode = 2;
    }
}

extern u16 gPadDataPressed[];

/* Movement mode 1: ends when the model is done or, after input or button 0x80, when the countdown runs out. */
void playerModeOneUpdate(PlayerUnit *actor) {
    PlayerControlState *control = &actor->control;
    XenoActor *model;
    AlignedVector4 probe;
    u16 padPressed;
    s32 countdown;
    s32 done;
    f32 angle;

    padPressed = gPadDataPressed[0];
    model = (XenoActor *) actor->model;
    if (!(actor->activeFlags & 0x80000)) {
        __asm__ __volatile__("sqc2 $vf0, 0(%0)" : : "r"(&probe) : "memory");
        probe.w = control->moveSpeed;
        floorKindMoveAlways(&probe, &probe, (struct FloorKindView *) model->collision); /* kept: the collision block is the probe record of tu350.c */
        actorSlideMove(&probe, model, &probe, actor->control.probeBlock);
        angle = UnduCheck(&model->position, &probe, model->collision);
        mapUnitFollowGround(actor, angle);
        model = (XenoActor *) actor->model;
    }

    countdown = control->countdown;
    countdown -= 1;
    control->countdown = countdown;
    done = 0;
    if (XenoActorIsDone(model)) {
        done = 1;
    }
    if (control->inputMagnitude > 0.0f || (padPressed & 0x80) != 0) {
        countdown = control->countdown;
        if ((s16) countdown < 0) {
            done = 1;
        }
    }
    control->inputMagnitude = 0.0f;
    if (done) {
        control->mode = 0;
        control->requestedMode = 0;
    }
}

/* Movement mode 2: like mode 1, and on completion sets draw flag 4 of the two linked actors. */
void playerModeTwoUpdate(PlayerUnit *actor) {
    PlayerControlState *control = &actor->control;
    u16 padPressed;
    s32 countdown;
    s32 done;

    padPressed = gPadDataPressed[0];
    countdown = control->countdown;
    countdown -= 1;
    control->countdown = countdown;
    done = XenoActorIsDone((XenoActor *) actor->model) != 0;
    if (control->inputMagnitude > 0.0f || (padPressed & 0x80) != 0) {
        if ((s16) control->countdown < 0) {
            done = 1;
        }
    }
    control->inputMagnitude = 0.0f;
    if (done) {
        control->mode = 0;
        control->requestedMode = 0;
        if (control->linkedA != 0) {
            control->linkedA->drawFlags |= 4;
        }
        if (control->linkedB != 0) {
            control->linkedB->drawFlags |= 4;
        }
    }
}

/* Clears the movement mode to 0 once the actor model reports done. */
void playerModeEndWhenDone(PlayerUnit *actor) {
    PlayerControlState *control = &actor->control;

    if (XenoActorIsDone((XenoActor *) actor->model) != 0) {
        control->mode = 0;
        control->requestedMode = 0;
    }
}

void XenoActorCheckMode();
void XenoActorRequestLocalBlend();
void XenoActorSetBlendFrames(ActorModel *, f32);

/* Applies the requested movement mode when it differs from the applied one: sets channel value 12, enables the channel and checks the mode. */
void playerMotionApply(PlayerUnit *actor) {
    PlayerControlState *control = &actor->control;
    ActorModel *model;
    u16 requested;

    model = actor->model;
    requested = control->requestedMode;
    if (control->appliedMode != control->requestedMode) {
        control->appliedMode = requested;
        XenoActorSetBlendFrames(model, 12.0f);
        XenoActorRequestLocalBlend(model);
        XenoActorCheckMode(model, control->requestedMode);
    }
}

/* Stores the translation row (matrix word 0x30) of a 4x4 matrix into the vector, with w set to 1. */
static inline void MatrixTranslationPoint(Vector4 *destination, Matrix4Rows *source) {
    __asm__ __volatile__("lqc2 $vf1, 0x30(%1)\n vmove.w $vf1,$vf0\n sqc2 $vf1, 0(%0)"
                         :
                         : "r"(destination), "r"(source)
                         : "memory");
}

PlayerUnit *playerFindNearestTarget(PlayerUnit *actor);
s32 xrgObjectHasHumanSkeleton();
void XenoActorSetFocusTarget();

/* destination.xyz = left.xyz + right.xyz; w is copied from left. */
static inline void VectorAddXyz(Vector4 *destination, Vector4 *left, Vector4 *right) {
    __asm__ __volatile__("lqc2 $vf1,0(%1)\n lqc2 $vf2,0(%2)\n vadd.xyz $vf1,$vf1,$vf2\n sqc2 $vf1,0(%0)"
                         :
                         : "r"(destination), "r"(left), "r"(right)
                         : "memory");
}

typedef union {
    Vector4 v;
    s32 q[4];
} UV;

/* kept: the union member access (alias set 0) decides the emitted order of the focus point stores. */
typedef union PointQuadBits {
    Vector4 v;
    s32 quadBits[4];
} PointQuadBits;

/* Sets the focus target of the actor model: the nearest target's translation (matrix 29 for kind 0x1E parts, else matrix 1 with y times 1.7), offset by its position. */
void playerFocusTargetUpdate(PlayerUnit *actor) {
    PointQuadBits focusPoint;
    PlayerUnit *focusCandidate;
    Matrix4Rows *matrices;
    ActorModel *targetModel;

    if (!(actor->activeFlags & 0x400000)) {
        return;
    }
    if (actor->activeFlags & 0x100) {
        return;
    }
    focusCandidate = playerFindNearestTarget(actor);
    if (focusCandidate == 0) {
        return;
    }
    if (focusCandidate->model == 0) {
        return;
    }
    if (xrgObjectHasHumanSkeleton(focusCandidate->model)) {
        targetModel = focusCandidate->model;
        matrices = &targetModel->globalMatrices[29];
        MatrixTranslationPoint(&focusPoint.v, matrices);
        VectorAddXyz(&focusPoint.v, &focusPoint.v, &targetModel->position);
        XenoActorSetFocusTarget(actor->model, &focusPoint.v);
    } else {
        matrices = &focusCandidate->model->globalMatrices[1];
        MatrixTranslationPoint(&focusPoint.v, matrices);
        focusPoint.v.y *= 1.7f;
        VectorAddXyz(&focusPoint.v, &focusPoint.v, &focusCandidate->model->position);
        XenoActorSetFocusTarget(actor->model, &focusPoint.v);
    }
}

/* Filler enums: only their alias sets matter, the slot words they type hold flags and a block index. */
enum PointFlags {
    FOCUS_FLAGS_NONE,
    FOCUS_FLAGS_WIDTH = 0x7fffffff
};

enum PointKind {
    FOCUS_KIND_NONE,
    FOCUS_KIND_WIDTH = 0x7fffffff
};

/* State block of a point object (save point, event, return and shop points), at +0x150 of the slot. */
typedef struct PointBlock {
    s16 unk_00; /* +0x00, stored as 0 */
    s16 unmodeled_02;
    enum PointFlags index; /* +0x04: request index, 0 to 3 */
    s32 requestArgument; /* +0x08 */
    s32 id;        /* +0x0C */
    s32 frameCount; /* +0x10, stored as 75 */
    f32 gameScale; /* +0x14: the game unit scale */
    s32 unk_18;    /* +0x18, stored as 0 */
    f32 moveValue; /* +0x1C: 6 degrees in radians; the debug overlay prints it as MV */
} PointBlock;

/* Slot object (RgDispModelAlloc) of a point object; its model is the focused actor. */
typedef struct PointObject {
    enum PointFlags slotFlags; /* +0x00 */
    u8 unmodeled_04[0x0C];
    enum PointKind slotKind; /* +0x10 */
    u8 unmodeled_14[0x08];
    void (*update)(); /* +0x1C */
    u8 unmodeled_20[0x04];
    ActorModel *model; /* +0x24 */
    s32 id;              /* +0x28 */
    u8 unmodeled_2C[0x40 - 0x2C];
    Vector4 position; /* +0x40 */
    u8 unmodeled_50[0x134 - 0x50];
    f32 halfScale; /* +0x134 */
    u8 unmodeled_138[0x150 - 0x138];
    PointBlock pointBlock; /* +0x150 */
} PointObject;

void sprintf(char *dst, const char *fmt, ...);
void xglFontDebugPrintf(s32, s32, char *);
s32 mapSoundAreaProbe(void *, void *);

/* Debug overlay: prints the focused actor's position, rotation angle, attribute word and the MV and SEID values. */
void pointObjectOverlayDraw(PointObject *pointObject) {
    char text[0x40];
    AlignedVector4 probeOut;
    PointBlock *focusState;
    Vector4 *position;
    f32 angle;
    s32 displayedValue; /* the angle in degrees, then the SE id */

    focusState = &pointObject->pointBlock;
    position = &pointObject->model->position;
    sprintf(text, "\022\010\010X:%.2f Y:%.2f Z:%.2f", position->x, position->y, position->z);
    xglFontDebugPrintf(8, 0x80, text);
    angle = pointObject->model->rotation.v.y;
    displayedValue = (s32) (angle * 57.29578f) % 360;
    if (displayedValue < 0) {
        displayedValue += 360;
    }
    sprintf(text, "\022\010\010R:%.2f(%d)", angle, displayedValue);
    xglFontDebugPrintf(8, 0x88, text);
    sprintf(text, "\022\010\010ATTR:%08X", pointObject->model->ct.attribute);
    xglFontDebugPrintf(8, 0x90, text);
    displayedValue = mapSoundAreaProbe(&pointObject->position, &probeOut);
    sprintf(text, "\022\010\010MV:%.2f SEID:%2d", focusState->moveValue, displayedValue);
    xglFontDebugPrintf(8, 0x98, text);
}

/* Kept as its own helper: merging it with VectorSetOrigin renumbers the compiler's labels. */
static inline void VectorClearModel(Vector4 *destination) {
    __asm__ __volatile__("sqc2 $vf0, 0(%0)" : : "r"(destination) : "memory");
}

/* Stores (value, value, value, 1) built from the scalar with VU0. */
static inline void VectorSetUniformXyz(Vector4 *destination, f32 value) {
    __asm__ __volatile__(
        "mfc1 $8, %1\n qmtc2 $8, $vf1\n vaddx.xyz $vf2, $vf0, $vf1x\n vmove.w $vf2, $vf0\n sqc2 $vf2, 0(%0)"
        :
        : "r"(destination), "f"(value)
        : "$8", "memory");
}

PointObject *RgDispModelAlloc();
ActorModel *XenoActorAlloc();
void mapUnitRelease();
s32 actorModelLoad();
void terminalUpdate();
void pickupBindGround();

typedef struct PointRequest {
    s32 id;
    enum PointFlags index; /* 0 to 3, selects the entry of gSavePointModelIds */
    s32 argument;
} PointRequest;

typedef struct PointIdTable {
    s32 ids[4];
} PointIdTable;

const PointIdTable gSavePointModelIds = {
    { 0x02040189, 0x0204018A, 0x0204018B, 0x0204018C },
};

/* Creates the point object of a request (save point family, unit kind 0x8000) and gives it a model sized by the game scale; 0 when it cannot. */
int servicePointCreate(PointRequest *pointRequest) {
    PointIdTable idTable = gSavePointModelIds;
    PointObject *pointObject;
    PlayerUnit *playerActor;
    PointBlock *focusState;
    ActorModel *model;
    f32 halfExtent;

    if ((u32) pointRequest->index >= 4) {
        return 0;
    }
    pointObject = RgDispModelAlloc(pointRequest->id);
    focusState = &pointObject->pointBlock;
    if (pointObject == 0) {
        return 0;
    }
    playerActor = RgDispModelFindByKey(0);
    if (playerActor != 0 && (playerActor->activeFlags & 0x100)) {
        pointObject->slotFlags |= 0x100;
    }
    pointObject->id = pointRequest->id;
    focusState->index = pointRequest->index;
    focusState->requestArgument = pointRequest->argument;
    pointObject->halfScale = gGameLoopRuntimeView.gameScale * 0.5f;
    pointObject->slotKind = 0x8000;
    pointObject->update = terminalUpdate;
    focusState->id = idTable.ids[pointRequest->index];
    focusState->frameCount = 75;
    focusState->gameScale = gGameLoopRuntimeView.gameScale;
    focusState->moveValue = 0.10471975f;
    focusState->unk_00 = 0;
    focusState->unk_18 = 0;
    model = XenoActorAlloc();
    pointObject->model = model;
    if (model == 0) {
        mapUnitRelease(pointObject);
        return 0;
    }
    model->drawFlags |= 0x24000;
    VectorClearModel(&model->extents.v);
    model->unk_04 = 0;
    halfExtent = focusState->gameScale * 0.5f;
    model->extents.v.w = halfExtent;
    model->extents.v.y = halfExtent;
    model->extents.v.x = halfExtent;
    VectorClearModel(&model->position);
    VectorClearModel(&model->rotation.v);
    VectorSetUniformXyz(&model->scale, focusState->gameScale);
    actorModelLoad(model, focusState->id);
    pickupBindGround(pointObject, -1);
    return 1;
}

short gTrapCount[] = { 0 };
unsigned char gPendingIntermission[38] = { 0 };
unsigned char gFirstStreamName[24] = { 0 };
