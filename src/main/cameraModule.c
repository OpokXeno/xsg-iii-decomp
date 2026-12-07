#include "common.h"
#include "main/find_native_method.h"
#include "shared.h"
#include "main/xgl_2.h"
#include "main/xenoActor.h"
#include "main/undulate.h"

typedef signed char s8;

typedef unsigned char u8;

typedef int s32;

typedef struct SlotSetup {
    s32 value;
    s32 byte5;
    s32 byte4;
    s32 flag;
    u8 unk_10[44];
} SlotSetup;

typedef float f32;

typedef struct CameraTrack {
    u8 flags;             /* 0x00: bit 0 orbit (channel 3), bit 1 vector (channel 2) */
    s8 kind2;             /* 0x01: kind of channel 2 */
    s8 kind3;             /* 0x02: kind of channel 3 */
    s8 kind0;             /* 0x03: kind of channel 0 */
    s8 kind1;             /* 0x04: kind of channel 1 */
    u8 unk_05[11];        /* 0x05 */
    Vector4 vectorA;      /* 0x10 */
    Vector4 vectorB;      /* 0x20 */
    f32 limit2;           /* 0x30 */
    f32 timer2;           /* 0x34 */
    u8 unk_38[8];         /* 0x38 */
    Vector4 orbitSource;  /* 0x40 */
    Vector4 orbitTarget;  /* 0x50 */
    f32 limit3;           /* 0x60: offset from the player position to the aim point */
    f32 timer3;           /* 0x64 */
    u8 unk_68[8];         /* 0x68 */
    Vector4 orbitPosition; /* 0x70 */
    Vector4 lerpStart;    /* 0x80; lerpStart.w at 0x8C */
    Vector4 lerpEnd;      /* 0x90; lerpEnd.w at 0x9C */
    f32 lerp0Start;       /* 0xA0 */
    f32 lerp0End;         /* 0xA4 */
    f32 limit0;           /* 0xA8 */
    f32 timer0;           /* 0xAC */
    f32 lerp1Start;       /* 0xB0 */
    f32 lerp1End;         /* 0xB4 */
    f32 limit1;           /* 0xB8 */
    f32 timer1;           /* 0xBC */
} CameraTrack;

extern CameraTrack cameraTable[];
extern void *gCameraLerpTargets[];
extern void *gCameraAnglePointers[];
extern unsigned char cameraStagingVector[];
extern f32 gCameraSourceDepthScale;
extern void *gCameraSlotPointers[];
void slotSetupMode1(s32 slotIndex, s32 setupValue, SlotSetup *setup);
void floatLerp(void *dst, f32 a, f32 b, f32 t);
f32 cameraCurveProgress(s32 curveKind, f32 elapsedFrames, f32 durationFrames);
void vector3fLerp(Vector4 *dst, Vector4 *a, Vector4 *b, f32 t);
void cameraAnglesLerp(void *camera, Vector4 *a, Vector4 *b, f32 t);
void cameraOrbitPosition(Vector4 *outPosition, const Vector4 *pivotPosition, const Vector4 *orbitAngles);
void cameraAnglesBetween(void *camera, void *vector, void *source);
void *memset(void *s, int c, unsigned int n);
f32 sinf(f32 x);

typedef short s16;

typedef struct ObjectTransform {
    f32 position[4];       /* 0x00: x, y, z; objectApplyAxisFlags copies the axis values here */
    f32 pitch;             /* 0x10: written by xglVectorToAngles */
    f32 yaw;               /* 0x14: written by xglVectorToAngles */
    f32 copiedValue;       /* 0x18: copied from sourceValue */
    f32 angleScale;        /* 0x1C: set to 1.0f by xglVectorToAngles */
    u8 unk_20[0x10];       /* 0x20 */
    f32 targetPosition[4]; /* 0x30 */
    f32 pitchLimits[2];    /* 0x40 */
    f32 yawLimits[2];      /* 0x48 */
    u8 axisXEnabled;       /* 0x50 */
    u8 axisYEnabled;       /* 0x51 */
    u8 axisZEnabled;       /* 0x52 */
    u8 unk_53;             /* 0x53 */
    f32 axisX;             /* 0x54 */
    f32 axisY;             /* 0x58 */
    f32 axisZ;             /* 0x5C */
    f32 lookAtOffset[4];       /* 0x60: offset from the player position to the aim point */
    f32 rotation[2];       /* 0x70: pitch, yaw */
    f32 sourceValue;       /* 0x78 */
    u8 unk_7C[4];          /* 0x7C */
    f32 offsetLength;           /* 0x80 */
    s16 recordId;       /* 0x84: id of the path block */
    u8 flags;              /* 0x86: bit 0 follows the first path entry */
    u8 unk_87[9];          /* 0x87 */
    f32 trackPoint[4];     /* 0x90 */
} ObjectTransform;

typedef struct OffsetBlockHeader {
    s32 inUse;          /* 0x00 */
    s32 firstOffset;    /* 0x04 */
    s32 secondOffset;   /* 0x08 */
} OffsetBlockHeader;

float xglPointLength(Vector4 *a, Vector4 *b);
void objectUpdateAngles();
s32 xglFontDebugPrintAt(s32, s32, void *);
void objectApplyAxisFlags();

/* JP: カメラ座標を見失いました。
 * EN: Lost track of the camera position. */
const unsigned char gCameraPathMissingText[32] = "\xa5\xab\xa5\xe1\xa5\xe9\xba\xc2\xc9\xb8\xa4\xf2\xb8\xab\xbc\xba\xa4\xa4\xa4\xde\xa4\xb7\xa4\xbf\xa1\xa3";

extern SbNativeMethod gCameraOffsetNativeMethods[];
extern unsigned char gInvNativeOwnerText[];
int sbNativeOwnerAdd(const char *name, SbNativeMethod *methods);

/* Registers the camera native methods (gCameraOffsetNativeMethods) under the owner name gInvNativeOwnerText. */
void cameraNativesRegister(void) {
    sbNativeOwnerAdd(gInvNativeOwnerText, gCameraOffsetNativeMethods);
}

void cameraNativesRegister();
void cameraActorFalloffReset(void);
void cameraFalloffFractionsSet(f32 x, f32 y);

/* Camera module init: default actor falloff fractions 0.31 and 0.62, reset of the actor falloffs, then the native registration. */
void cameraInitModule(void) {
    cameraFalloffFractionsSet(0.31f, 0.62f);
    cameraActorFalloffReset();
    cameraNativesRegister();
}

typedef struct DispModelSlot {
    unsigned char unk_00[0x24];
    XenoActor *actor;
} DispModelSlot;

DispModelSlot *RgDispModelNextByKind(s32 kindMask, DispModelSlot *previous);
DispModelSlot *RgDispModelFindByKey(s32 mode);
extern signed char gCameraModeState[];
f32 cameraActorFalloff(void *actorPos, void *refPos);

/* Per-frame: for each actor in display class 0x8006 with draw flag 0x20000, stores the falloff of its distance to the camera position (cameraActorFalloff) in its field at +0x98. */
void cameraActorFalloffUpdate(void) {
    DispModelSlot *slot;
    XenoActor *refActor;
    XenoActor *actor;

    slot = 0;
    if (gCameraModeState[0] == -1) {
        return;
    }
    refActor = RgDispModelFindByKey(0)->actor;
    if (refActor == 0) {
        return;
    }
    for (;;) {
        slot = RgDispModelNextByKind(0x8006, slot);
        if (slot == 0) {
            break;
        }
        actor = slot->actor;
        if ((actor->drawFlags & 0x20000) != 0) {
            actor->cameraFalloff = cameraActorFalloff(&actor->position, &refActor->position);
        }
    }
}

typedef struct ActorWithField98 {
    unsigned char unk_00[0x98];
    f32 falloff;
} ActorWithField98;

typedef struct DispModelActorSlot {
    unsigned char unk_00[0x24];
    ActorWithField98 *actor;
} DispModelActorSlot;

/* Resets the falloff (field at +0x98) to 1.0 on every actor in display class 0x8006. */
void cameraActorFalloffReset(void) {
    DispModelActorSlot *slot;

    slot = 0;
    for (;;) {
        slot = ((DispModelActorSlot * (*) (s32 kindMask, DispModelActorSlot * previous))
                    RgDispModelNextByKind)(0x8006, slot);
        if (slot == 0) {
            break;
        }
        slot->actor->falloff = 1.0f;
    }
}

extern f32 gCameraFalloffFractions[];

/* Stores the two actor falloff fractions (near and far, of the distance from the camera to the reference actor) in gCameraFalloffFractions[0] and gCameraFalloffFractions[1]. */
void cameraFalloffFractionsSet(f32 x, f32 y) {
    gCameraFalloffFractions[0] = x;
    gCameraFalloffFractions[1] = y;
}

typedef struct CameraSlotPointers {
    DoublewordAlignedVector4 *position;
    DoublewordAlignedVector4 *angles;
    f32 *fovSlot;
} CameraSlotPointers;

/* Returns a 0..1 falloff for an actor position, from the near (gCameraFalloffFractions[0]) and far (gCameraFalloffFractions[1]) fractions of the distance between the camera position and refPos. */
f32 cameraActorFalloff(void *actorPos, void *refPos) {
    f32 refDistance;
    f32 nearDistance;
    f32 farDistance;
    f32 distance;

    refDistance = xglPointLength((*(CameraSlotPointers *) &gCameraSlotPointers).position, refPos);
    farDistance = refDistance;
    farDistance = farDistance * gCameraFalloffFractions[1];
    nearDistance = refDistance * gCameraFalloffFractions[0];
    distance = xglPointLength((*(CameraSlotPointers *) &gCameraSlotPointers).position, actorPos);
    if (distance == 0.0f) {
        return 0.0f;
    }
    if (farDistance == nearDistance) {
        return 0.0f;
    }
    if (distance <= nearDistance) {
        return 0.0f;
    }
    if (farDistance <= distance) {
        return 1.0f;
    }
    return (distance - nearDistance) / (farDistance - nearDistance);
}

extern s32 cameraPendingFlag;

/* Clears the pending-save flag without restoring the saved camera. */
void cameraPendingClear(void) {
    cameraPendingFlag = 0;
}

static f32 sCameraPendingFloat;
DoublewordAlignedVector4 gCameraPendingPosition;
DoublewordAlignedVector4 gCameraPendingAngles;

/* Restores the saved camera position, angles and field of view when a save is pending, then clears the pending flag. */
void cameraPendingRestore(void) {
    if (cameraPendingFlag == 0) {
        return;
    }
    *(*(CameraSlotPointers *) &gCameraSlotPointers).position = gCameraPendingPosition;
    *(*(CameraSlotPointers *) &gCameraSlotPointers).angles = gCameraPendingAngles;
    *(*(CameraSlotPointers *) &gCameraSlotPointers).fovSlot = sCameraPendingFloat;
    cameraPendingFlag = 0;
}

/* Saves the camera position, angles and field of view unless a save is already pending, and sets the pending flag. */
void cameraPendingSave(void) {
    Vector4 *savedPos;
    Vector4 *savedAngles;

    if (cameraPendingFlag != 0) {
        return;
    }
    savedPos = &gCameraPendingPosition;
    *savedPos = *(*(CameraSlotPointers *) &gCameraSlotPointers).position;
    savedAngles = &gCameraPendingAngles;
    *savedAngles = *(*(CameraSlotPointers *) &gCameraSlotPointers).angles;
    cameraPendingFlag = 1;
    sCameraPendingFloat = *(*(CameraSlotPointers *) &gCameraSlotPointers).fovSlot;
}

extern s32 gCameraPathBlocks;

/* Keeps the first record group of type 0xC00 (the list of path blocks) in gCameraPathBlocks. Nothing is allocated. */
void cameraPathBlocksSelect(void) {
    /* kept: gCameraPathBlocks is an s32 global (data type not changed) */
    gCameraPathBlocks = (s32) mapRecordGroupFind(0xC00, -1);
}

#include "vu0_macro.h"

typedef struct OffsetBlockList {
    s32 inUse;      /* 0x00 */
    s32 offsets[0]; /* 0x04 */
} OffsetBlockList;

typedef struct OffsetBlockWords {
    s32 inUse;        /* 0x00 */
    s32 firstOffset;  /* 0x04 */
    s32 secondOffset; /* 0x08 */
    s32 thirdOffset;  /* 0x0C */
} OffsetBlockWords;

/* A path entry of an offset block: key range and kind. */
typedef struct PathEntry {
    s32 count;        /* 0x00 */
    s32 state;        /* 0x04 */
    f32 lowKey;       /* 0x08 */
    f32 highKey;      /* 0x0C */
    s32 rowStep;      /* 0x10 */
    signed char kind; /* 0x14: 2 closes the loop */
} PathEntry;

void *offsetBlockGetIndexed(OffsetBlockList *block, s32 index);
void *blockGetFirstEntry(OffsetBlockHeader *offsetBlock);
void *blockGetSecondEntry(OffsetBlockHeader *offsetBlock);
void *offsetBlockGetThirdPath(OffsetBlockWords *offsetBlock);
void cameraKeyEase(f32 *value, s32 mode, f32 start, f32 end);
void segmentTableSelect(void *entry);
s32 segmentFindKeyOfPoint(void *self, void *point);
s32 segmentSplineSample(void *outPoint, f32 key);

/* kept: a path entry exists when its pointer is not null. */
static inline int hasPath(void *pathEntry) {
    return pathEntry != 0;
}

/* Advances the object along its path: samples the first, second or third entry of the offset block at
 * recordId, or moves the target by the look-at offset when no path entry exists. */
void objectAdvanceAlongPath(ObjectTransform *transform) {
    OffsetBlockWords *offsetBlock;
    PathEntry *firstPath;
    void *secondPath;
    void *thirdPath;
    f32 pathKey;
    u8 followFirstEntry;

    if (gCameraPathBlocks != 0) {
        if (transform->recordId != 9999) {
            offsetBlock = offsetBlockGetIndexed((OffsetBlockList *) gCameraPathBlocks, transform->recordId);
            if (offsetBlock != 0) {
                if (offsetBlock->inUse != 0) {
                    secondPath = blockGetSecondEntry((OffsetBlockHeader *) offsetBlock);
                    firstPath = blockGetFirstEntry((OffsetBlockHeader *) offsetBlock);
                    thirdPath = offsetBlockGetThirdPath(offsetBlock);
                    segmentTableSelect(firstPath);
                    if (segmentFindKeyOfPoint(&pathKey, transform->trackPoint) == 0) {
                        xglFontDebugPrintAt(0x32, 0x32, (void *) gCameraPathMissingText);
                    } else {
                        cameraKeyEase(&pathKey, firstPath->kind == 2, firstPath->lowKey, firstPath->highKey);
                        segmentTableSelect(secondPath);
                        segmentSplineSample(transform, pathKey);
                        followFirstEntry = transform->flags & 1;
                        if (followFirstEntry != 0) {
                            segmentTableSelect(firstPath);
                            segmentSplineSample(transform->targetPosition, pathKey);
                        } else if (hasPath(thirdPath)) {
                            segmentTableSelect(thirdPath);
                            segmentSplineSample(transform->targetPosition, pathKey);
                        } else {
                            Vu0AddVector(transform->targetPosition, transform->targetPosition,
                                         transform->lookAtOffset);
                        }
                        objectUpdateAngles(transform);
                    }
                }
            }
        }
    }
}

/* Returns the entry at index of an offset block, or 0 when the block, index or entry is unused. */
void *offsetBlockGetIndexed(OffsetBlockList *block, s32 index) {
    OffsetBlockWords *entry;

    if (block == 0) {
        return 0;
    }
    if (block->inUse == 0) {
        return 0;
    }
    if (index < 0) {
        return 0;
    }
    if (index >= block->inUse) {
        return 0;
    }
    entry = (OffsetBlockWords *) ((u8 *) block + block->offsets[index]);
    if (entry->inUse == 0) {
        return 0;
    }
    return entry;
}

/* Returns the first entry of an in-use offset block (its firstOffset), or 0 when the block is unused. */
void *blockGetFirstEntry(OffsetBlockHeader *offsetBlock) {
    if (offsetBlock->inUse == 0) {
        return 0;
    }
    return (u8 *) offsetBlock + offsetBlock->firstOffset;
}

/* Returns the second entry of an in-use offset block (its secondOffset), or 0 when the block is unused. */
void *blockGetSecondEntry(OffsetBlockHeader *offsetBlock) {
    if (offsetBlock->inUse == 0) {
        return 0;
    }
    return (u8 *) offsetBlock + offsetBlock->secondOffset;
}

/* Returns the third offset entry of an in-use block with at least 3 entries, or 0. */
void *offsetBlockGetThirdPath(OffsetBlockWords *offsetBlock) {
    if (offsetBlock->inUse == 0) {
        return 0;
    }
    if (offsetBlock->inUse < 3) {
        return 0;
    }
    return (u8 *) offsetBlock + offsetBlock->thirdOffset;
}

extern signed char gCameraPreviousIndex[];
unsigned char gCameraSmoothPosition[16];

/* Eases a position toward the stored copy gCameraSmoothPosition by 0.25 and stores the result back into both. */
void cameraPositionSmooth(Vector4 *position) {
    if (gCameraPreviousIndex[0] == -1) {
        (*(Vector4 *) &gCameraSmoothPosition) = *position;
    }
    vector3fLerp(position, (Vector4 *) &gCameraSmoothPosition, position, 0.25f);
    (*(Vector4 *) &gCameraSmoothPosition) = *position;
}

s32 cameraEntryChanged(void);
static f32 sCameraEaseLast;

/* Eases the path key: moves it 20 percent of the way from the key of the last frame (restarting after a change of camera); a closed path (closed != 0) takes the short way round within [start, end]. */
void cameraKeyEase(f32 *value, s32 closed, f32 start, f32 end) {
    f32 span;
    f32 diff;
    f32 wrapDistance;
    f32 easeStep;

    if (cameraEntryChanged() != 0) {
        sCameraEaseLast = *value;
    }
    if (closed == 0) {
        floatLerp(value, sCameraEaseLast, *value, 0.2f);
    } else {
        span = end - start;
        diff = *value - sCameraEaseLast;
        if (__builtin_fabsf(diff) < span * 0.5f) {
            floatLerp(value, sCameraEaseLast, *value, 0.2f);
        } else {
            wrapDistance = span - __builtin_fabsf(diff);
            easeStep = wrapDistance * 0.2f;
            if (0.0f < diff) {
                *value = sCameraEaseLast - easeStep;
            } else {
                *value = sCameraEaseLast + easeStep;
            }
            while (*value < start) {
                *value = *value + span;
            }
            while (end < *value) {
                *value = *value - span;
            }
        }
    }
    sCameraEaseLast = *value;
}

typedef struct CameraEntryView {
    u8 kind;               /* 0x00 */
    u8 unmodeled_01[0x93]; /* 0x01 */
    s16 recordId;           /* 0x94 */
} CameraEntryView;

void *cameraGetEntry(s32 index);

/* Returns 1 when the previous camera index is -1 or the entries of the previous and the current camera differ in motion kind or record id, 0 when they match. It compares entries, not camera modes. */
s32 cameraEntryChanged(void) {
    CameraEntryView *first;
    CameraEntryView *second;

    if (gCameraModeState[2] == gCameraModeState[1]) {
        return 0;
    }
    if (gCameraModeState[2] == -1) {
        return 1;
    }
    first = cameraGetEntry(gCameraModeState[2]);
    second = cameraGetEntry(gCameraModeState[1]);
    if (first->kind != second->kind) {
        return 1;
    }
    return first->recordId != second->recordId;
}

/* Adds the look-at offset to the target position on VU0 (lqc2, vadd.xyzw, sqc2), then updates the object angles. */
void objectAdvanceAndAim(ObjectTransform *transform) {
    void *targetPosition;

    targetPosition = transform->targetPosition;
    __asm__ __volatile__("lqc2 vf20, 0(%0)\n\tlqc2 vf21, 0(%1)\n\tvadd.xyzw vf20, vf20, vf21\n\tsqc2 vf20, 0(%0)" :  : "r"(targetPosition), "r"(transform->lookAtOffset) : "memory");
    objectUpdateAngles(transform);
}

s32 xglPointAddRotatedOffset(void *, void *, void *, f32);

/* Adds the look-at offset to the target position on VU0, adds the rotated offset (rotation, offsetLength), copies sourceValue to copiedValue and applies the axis flags. */
void objectAdvanceRotated(ObjectTransform *transform) {
    f32 copiedValue;
    void *targetPosition;

    targetPosition = transform->targetPosition;
    __asm__ __volatile__("lqc2 vf20, 0(%0)\n\tlqc2 vf21, 0(%1)\n\tvadd.xyzw vf20, vf20, vf21\n\tsqc2 vf20, 0(%0)" :  : "r"(targetPosition), "r"(transform->lookAtOffset) : "memory");
    xglPointAddRotatedOffset(transform, targetPosition, transform->rotation, transform->offsetLength);
    copiedValue = transform->sourceValue;
    transform->copiedValue = copiedValue;
    objectApplyAxisFlags(transform);
}

f32 gCameraFalloffFractions[4] = { 0.31f, 0.62f, 0.0f, 0.0f };

s32 cameraPendingFlag = 0;

s32 gCameraPathBlocks = 0;

/* .sbss, autobss: the uninitialized data of this file, in address order. */
static f32 sCameraPendingFloat;
static f32 sCameraEaseLast;
