#include "common.h"
#include "shared.h"

typedef struct StepDivisor {
    int flags;
    short frames;
    unsigned char unmodeled_06[0x2];
} StepDivisor;

typedef struct StepObject {
    unsigned char unmodeled_00[0x40];
    Vector4 origin;
    unsigned char unmodeled_50[0x80];
    StepDivisor divisor;
    unsigned char unmodeled_d8[0x8];
    Vector4 step;
} StepObject;

Vector4 *MMathSubVectorDivS(Vector4 *outVector, const Vector4 *lhs, const Vector4 *rhs, float scale);

/* Native move and moveOffset: starts the position move of a unit: step = (target - present position) / frameCount, at least one frame. */
void mapUnitMoveStart(StepObject *object, int frameCount, const Vector4 *target) {
    StepDivisor *divisor = &object->divisor;

    if (frameCount <= 0) {
        frameCount = 1;
    }
    divisor->flags |= 1;
    divisor->frames = frameCount;
    MMathSubVectorDivS(&object->step, target, &object->origin, frameCount);
}

typedef struct RotStepRecord {
    unsigned int unmodeled_flags0 : 2;
    unsigned int active : 1;
    unsigned int unmodeled_flags3 : 29;
    unsigned char unmodeled_04[0x2];
    unsigned short frames;
    unsigned char unmodeled_08[0x18];
    Vector4 stepPerFrame;
} RotStepRecord;

typedef struct RotStepObject {
    unsigned char unmodeled_00[0x60];
    Vector4 rotation;
    unsigned char unmodeled_70[0x60];
    RotStepRecord rotationStep;
} RotStepObject;

float MMathCalcRotNear(float fromAngle, float toAngle);

/* Native rotate: starts the rotation move: per-frame step of the shortest turn (MMathCalcRotNear) to the target on x, y and z. */
void mapUnitRotateStart(RotStepObject *object, int frameCount, const Vector4 *target) {
    RotStepRecord *rotationStep = &object->rotationStep;

    if (frameCount <= 0) {
        frameCount = 1;
    }
    rotationStep->active = 1;
    rotationStep->frames = frameCount;
    rotationStep->stepPerFrame.x = MMathCalcRotNear(object->rotation.x, target->x) / frameCount;
    rotationStep->stepPerFrame.y = MMathCalcRotNear(object->rotation.y, target->y) / frameCount;
    rotationStep->stepPerFrame.z = MMathCalcRotNear(object->rotation.z, target->z) / frameCount;
    rotationStep->stepPerFrame.w = 1.0f;
}

typedef struct StepDivisorB {
    int flags;
    unsigned char unmodeled_04[0x4];
    short frames;
    unsigned char unmodeled_0a[0x6];
} StepDivisorB;

typedef struct StepObjectB {
    unsigned char unmodeled_00[0x80];
    Vector4 origin;
    unsigned char unmodeled_90[0x40];
    StepDivisorB divisor;
    unsigned char unmodeled_e0[0x20];
    Vector4 step;
} StepObjectB;

/* Native scale: starts the scale move: step = (target - present scale) / frameCount. */
void mapUnitScaleStart(StepObjectB *object, int frameCount, const Vector4 *target) {
    StepDivisorB *divisor = &object->divisor;

    if (frameCount <= 0) {
        frameCount = 1;
    }
    divisor->flags |= 0x10;
    divisor->frames = frameCount;
    MMathSubVectorDivS(&object->step, target, &object->origin, frameCount);
}

typedef struct ClampedStepRecord {
    int flags;
    unsigned char unmodeled_04[0x6];
    short frames;
    unsigned char unmodeled_0c[0x34];
    float stepPerFrame;
    float clampedRamp;
} ClampedStepRecord;

typedef struct ClampedStepObject {
    unsigned char unmodeled_00[0xD0];
    ClampedStepRecord ratioStep;
    unsigned char unmodeled_118[0x10];
    float baseRatio;
} ClampedStepObject;

/* Native transparent: starts the alpha move: target alpha clamped to 0..1, step = (target - present alpha) / frameCount. */
void mapUnitFadeStart(ClampedStepObject *object, int frameCount, float ratio) {
    ClampedStepRecord *ratioStep = &object->ratioStep;
    float delta;

    ratio = ratio < 0.0f ? 0.0f : (ratio > 1.0f ? 1.0f : ratio);
    delta = ratio - object->baseRatio;
    if (frameCount <= 0) {
        frameCount = 1;
    }
    ratioStep->stepPerFrame = delta / frameCount;
    ratioStep->frames = frameCount;
    ratioStep->flags |= 0x40;
    ratioStep->clampedRamp = ratio;
}

typedef struct ChildBindRequest {
    unsigned char unmodeled_00[0x10];
    unsigned int spawnKind;
} ChildBindRequest;

int invisibleActorBindGround(void *owner, int arg);
int trapBindGround(void *owner, int arg);
int pickupBindGround(void *owner, int arg);
int doorBindGround(void *owner, int arg);
int castCharacterBindGround(void *owner, int arg);
int treasureBoxBindGround(void *owner, int arg);
int terminalRestartEffect(void *owner, int arg);
int playerBindGround(void *owner, int arg);
int personBindGround(void *owner, int arg);
int breakableObjectBindGround(void *owner, int arg);
int breakablePartBindGround(void *dispModel, int bindValue);

/* Native setUnduID: binds a unit to a ground mesh by calling the ground binder of its kind (see map-units.md Ground binding). */
int mapUnitBindGround(ChildBindRequest *request, int arg) {
    int bindResult;

    switch (request->spawnKind) {
    case 0x1:
        bindResult = playerBindGround(request, arg);
        break;
    case 0x2:
        bindResult = personBindGround(request, arg);
        break;
    case 0x4:
        bindResult = castCharacterBindGround(request, arg);
        break;
    case 0x10:
        bindResult = breakablePartBindGround(request, arg);
        break;
    case 0x40:
        bindResult = breakableObjectBindGround(request, arg);
        break;
    case 0x80:
        bindResult = invisibleActorBindGround(request, arg);
        break;
    case 0x100:
        bindResult = doorBindGround(request, arg);
        break;
    case 0x200:
        bindResult = treasureBoxBindGround(request, arg);
        break;
    case 0x400:
        bindResult = pickupBindGround(request, arg);
        break;
    case 0x8000:
        bindResult = terminalRestartEffect(request, arg);
        break;
    case 0x10000:
        bindResult = trapBindGround(request, arg);
        break;
    }
}
