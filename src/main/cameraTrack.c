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
    f32 limit3;           /* 0x60 */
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
extern void *gCameraSlotPointers[];
void slotSetupMode1(s32 slotId, s32 setupValue, SlotSetup *setup);
void floatLerp(void *dst, f32 a, f32 b, f32 t);
f32 cameraCurveProgress(s32 curveKind, f32 elapsedFrames, f32 durationFrames);
void vector3fLerp(Vector4 *dst, Vector4 *a, Vector4 *b, f32 t);
void cameraAnglesLerp(void *camera, Vector4 *a, Vector4 *b, f32 t);
void cameraOrbitPosition(Vector4 *outPosition, const Vector4 *pivotPosition, const Vector4 *orbitAngles);
void cameraAnglesBetween(void *camera, void *vector, void *source);
void *memset(void *s, int c, unsigned int n);
f32 sinf(f32 x);

/* Per-frame camera track update: advances the active timers in CameraTrack and applies their lerps. */
void cameraTracksUpdate(void) {
    Vector4 orbitVector;
    SlotSetup setup;
    f32 frameDelta;
    f32 value;
    f32 blend;
    void *camera;
    f32 savedZ;
    s32 orbitFlags;

    blend = 0.0f;
    /* kept: the frame delta field (0x5F4) of the camera returned by xglStudioGetCamera2 has no struct yet. */
    frameDelta = *(f32 *) ((u8 *) ((void *(*) (s32 cameraIndex)) xglStudioGetCamera2)(0) + 0x5F4);

    if (cameraTable->limit0 != 0.0f) {
        if (cameraTable->timer0 < cameraTable->limit0) {
            cameraTable->timer0 += frameDelta;
        }
        value = cameraCurveProgress(cameraTable->kind0, cameraTable->timer0,
                              cameraTable->limit0);
        floatLerp(gCameraLerpTargets[0], cameraTable->lerp0Start,
                  cameraTable->lerp0End, value);
        if (cameraTable->limit0 <= cameraTable->timer0) {
            cameraTable->limit0 = 0.0f;
        }
    }
    if (cameraTable->limit1 != 0.0f) {
        if (cameraTable->timer1 < cameraTable->limit1) {
            cameraTable->timer1 += frameDelta;
        }
        value = cameraCurveProgress(cameraTable->kind1, cameraTable->timer1,
                              cameraTable->limit1);
        /* kept: the destination is the 8-byte offset of gCameraAnglePointers[0]; the typed view changes the call order. */
        floatLerp((u8 *) gCameraAnglePointers[0] + 8, cameraTable->lerp1Start,
                  cameraTable->lerp1End, value);
        if (cameraTable->limit1 <= cameraTable->timer1) {
            cameraTable->limit1 = 0.0f;
        }
    }
    if (cameraTable->limit2 != 0.0f) {
        if (cameraTable->timer2 < cameraTable->limit2) {
            cameraTable->timer2 += frameDelta;
        }
        value = cameraCurveProgress(cameraTable->kind2, cameraTable->timer2,
                              cameraTable->limit2);
        if (cameraTable->flags & 2) {
            vector3fLerp((Vector4 *) cameraStagingVector, &cameraTable->vectorA,
                         &cameraTable->vectorB, value);
        } else {
            camera = gCameraSlotPointers[1];
            savedZ = ((f32 *) camera)[2];
            cameraAnglesLerp(camera, &cameraTable->vectorA,
                          &cameraTable->vectorB, value);
            ((f32 *) gCameraSlotPointers[1])[2] = savedZ;
        }
        if (cameraTable->limit2 <= cameraTable->timer2) {
            cameraTable->limit2 = 0.0f;
        }
        if (cameraTable->kind2 == 8) {
            blend = value;
        }
    }
    if (cameraTable->limit3 != 0.0f) {
        if (cameraTable->timer3 < cameraTable->limit3) {
            cameraTable->timer3 += frameDelta;
        }
        value = cameraCurveProgress(cameraTable->kind3, cameraTable->timer3,
                              cameraTable->limit3);
        orbitFlags = cameraTable->flags;
        if (orbitFlags & 1) {
            cameraAnglesLerp(&orbitVector, &cameraTable->lerpStart,
                          &cameraTable->lerpEnd, value);
            floatLerp(&orbitVector.w, cameraTable->lerpStart.w,
                      cameraTable->lerpEnd.w, value);
            cameraOrbitPosition(gCameraSlotPointers[0], &cameraTable->orbitPosition,
                                &orbitVector);
        } else {
            vector3fLerp(gCameraSlotPointers[0], &cameraTable->orbitSource,
                         &cameraTable->orbitTarget, value);
        }
        if (cameraTable->limit3 <= cameraTable->timer3) {
            cameraTable->limit3 = 0.0f;
        }
        if (cameraTable->kind3 == 8) {
            blend = value;
        }
    }
    if (cameraTable->flags & 2) {
        cameraAnglesBetween(gCameraSlotPointers[1], cameraStagingVector, gCameraSlotPointers[0]);
    }
    if (blend != 0.0f) {
        memset(&setup, 0, 60);
        setup.value = (s32) (sinf(blend * 3.14f) * 75.0f);
        slotSetupMode1(0x20, 4, &setup);
    }
}

typedef short s16;

/* The object transform block: the fields the functions below read and write. */
typedef struct ObjectTransform {
    f32 position[4];    /* 0x00: x, y, z; objectApplyAxisFlags copies the axis values here */
    f32 pitch;          /* 0x10: written by xglVectorToAngles */
    f32 yaw;            /* 0x14: written by xglVectorToAngles */
    f32 copiedValue;   /* 0x18: copied from sourceValue */
    f32 angleScale;     /* 0x1C: set to 1.0f by xglVectorToAngles */
    u8 unk_20[0x10];    /* 0x20 */
    f32 targetPosition[4]; /* 0x30 */
    f32 pitchLimits[2]; /* 0x40 */
    f32 yawLimits[2];   /* 0x48 */
    u8 axisXEnabled;    /* 0x50 */
    u8 axisYEnabled;    /* 0x51 */
    u8 axisZEnabled;    /* 0x52 */
    u8 unk_53;          /* 0x53 */
    f32 axisX;          /* 0x54 */
    f32 axisY;          /* 0x58 */
    f32 axisZ;          /* 0x5C */
    f32 lookAtOffset[4];    /* 0x60 */
    f32 rotation[2];    /* 0x70: pitch, yaw */
    f32 sourceValue;    /* 0x78 */
    u8 unk_7C[4];       /* 0x7C */
    f32 offsetLength;        /* 0x80 */
    s16 recordId;    /* 0x84: id of the path block or guide mesh */
    u8 flags;           /* 0x86: bit 0 follows the first path entry */
    u8 unk_87[9];       /* 0x87 */
    f32 trackPoint[4];  /* 0x90 */
} ObjectTransform;

/* A block whose first word says whether it is in use; the other two words are offsets from its start. */
typedef struct OffsetBlockHeader {
    s32 inUse;          /* 0x00 */
    s32 firstOffset;    /* 0x04 */
    s32 secondOffset;   /* 0x08 */
} OffsetBlockHeader;

/* Zeroes the camera track table (0xC0 bytes) and the 16-byte staging vector. */
void cameraTablesClear(void) {
    memset(cameraTable, 0, 0xC0);
    memset(cameraStagingVector, 0, 0x10);
}

typedef struct CameraTable {
    u8 flags;  /* 0x00: bit 0 is set or timer0 by the camera updates */
    u8 kind2; /* 0x01 */
    u8 kind3; /* 0x02 */
    u8 kind0;  /* 0x03 */
    u8 kind1; /* 0x04 */
    u8 unk_05[0xB];
    DoublewordVector4 vectorA; /* 0x10 */
    Vector4 vectorB;            /* 0x20 */
    f32 limit2;          /* 0x30 */
    f32 timer2;            /* 0x34 */
    u8 unk_38[0x8];
    Vector4 orbitSource; /* 0x40 */
    Vector4 orbitTarget; /* 0x50 */
    f32 limit3;   /* 0x60 */
    f32 timer3;     /* 0x64 */
    u8 unk_68[0x8];
    DoublewordVector4 orbitPosition; /* 0x70 */
    Vector4 lerpStart;          /* 0x80 */
    Vector4 lerpEnd;          /* 0x90 */
    f32 lerp0Start;      /* 0xA0 */
    f32 lerp0End;            /* 0xA4 */
    f32 limit0;            /* 0xA8 */
    f32 timer0;              /* 0xAC */
    f32 lerp1Start;     /* 0xB0 */
    f32 lerp1End;           /* 0xB4 */
    f32 limit1;           /* 0xB8 */
    f32 timer1;             /* 0xBC */
} CameraTable;

void cameraLookAtSet(Vector4 *angles, s32 frames, s32 curve);

/* Look-at channel (channel 2, point form): starts a move of the aim point to angles over frames with the given curve kind, and sets flags bit 1. With frames 0 the point is written to the staging vector at once. */
void cameraLookAtSet(Vector4 *angles, s32 frames, s32 curve) {
    CameraTable *trackTable;

    if (frames == 0) {
        *(Vector4 *) cameraStagingVector = *angles;
        frames = 1;
    }
    trackTable = (CameraTable *) cameraTable;
    trackTable->vectorA.words[0] = ((DoublewordVector4 *) cameraStagingVector)->words[0];
    trackTable->vectorA.words[1] = ((DoublewordVector4 *) cameraStagingVector)->words[1];
    trackTable->vectorB = *angles;
    trackTable->limit2 = frames;
    trackTable->timer2 = 0.0f;
    trackTable->kind2 = curve;
    trackTable->flags |= 2;
}

void cameraPendingRestore(void);
void cameraRotationSet(Vector4 *angles, s32 frames, s32 curve);

/* Rotation channel (channel 2, angle form): restores the pending save, then starts a move of the camera angles to angles over frames with the given curve kind, and clears flags bit 1. */
void cameraRotationSet(Vector4 *angles, s32 frames, s32 curve) {
    cameraPendingRestore();
    if (frames == 0) {
        *(Vector4 *) gCameraSlotPointers[1] = *angles;
        frames = 1;
    }
    ((CameraTable *) cameraTable)->vectorA.vector = *(Vector4 *) gCameraSlotPointers[1];
    ((CameraTable *) cameraTable)->vectorB = *angles;
    ((CameraTable *) cameraTable)->kind2 = curve;
    ((CameraTable *) cameraTable)->limit2 = frames;
    ((CameraTable *) cameraTable)->timer2 = 0.0f;
    ((CameraTable *) cameraTable)->flags &= 0xFD;
}

typedef struct CameraTableView {
    u8 flags;  /* 0x00: bit 0 is set or timer0 by the camera updates */
    u8 unk_01; /* 0x01 */
    u8 kind3; /* 0x02 */
    u8 kind0;  /* 0x03 */
    u8 kind1; /* 0x04 */
    u8 unk_05[0x1B];
    Vector4 vectorB;   /* 0x20 */
    f32 limit2; /* 0x30 */
    u8 unk_34[0xC];
    Vector4 orbitSource; /* 0x40 */
    Vector4 orbitTarget; /* 0x50 */
    f32 limit3;   /* 0x60 */
    f32 timer3;     /* 0x64 */
    u8 unk_68[0x38];
    f32 lerp0Start;  /* 0xA0 */
    f32 lerp0End;        /* 0xA4 */
    f32 limit0;        /* 0xA8 */
    f32 timer0;          /* 0xAC */
    f32 lerp1Start; /* 0xB0 */
    f32 lerp1End;       /* 0xB4 */
    f32 limit1;       /* 0xB8 */
    f32 timer1;         /* 0xBC */
} CameraTableView;

void cameraPositionSet(Vector4 *angles, s32 frames, s32 curve);

/* Position channel (channel 3, straight form): starts a straight move of the camera position to angles (a point) over frames with the given curve kind, and clears flags bit 0. */
void cameraPositionSet(Vector4 *angles, s32 frames, s32 curve) {
    CameraTableView *trackTable;

    cameraPendingRestore();
    trackTable = (CameraTableView *) cameraTable;
    if (frames == 0) {
        *(Vector4 *) gCameraSlotPointers[0] = *angles;
        frames = 1;
    }
    trackTable->orbitSource = *(Vector4 *) gCameraSlotPointers[0];
    trackTable->orbitTarget = *angles;
    trackTable->kind3 = curve;
    trackTable->flags &= 0xFE;
    trackTable->limit3 = frames;
    trackTable->timer3 = 0.0f;
}

typedef struct CameraTableAlt {
    u8 flags;  /* 0x00: bit 0 is set or timer0 by the camera updates */
    u8 unk_01; /* 0x01 */
    u8 kind3; /* 0x02 */
    u8 kind0;  /* 0x03 */
    u8 kind1; /* 0x04 */
    u8 unk_05[0x1B];
    Vector4 vectorB;   /* 0x20 */
    f32 limit2; /* 0x30 */
    u8 unk_34[0xC];
    Vector4 orbitSource; /* 0x40 */
    Vector4 orbitTarget; /* 0x50 */
    f32 limit3;   /* 0x60 */
    f32 timer3;     /* 0x64 */
    u8 unk_68[0x8];
    DoublewordVector4 orbitPosition; /* 0x70 */
    Vector4 lerpStart;          /* 0x80 */
    Vector4 lerpEnd;          /* 0x90 */
    f32 lerp0Start;      /* 0xA0 */
    f32 lerp0End;            /* 0xA4 */
    f32 limit0;            /* 0xA8 */
    f32 timer0;              /* 0xAC */
    f32 lerp1Start;     /* 0xB0 */
    f32 lerp1End;           /* 0xB4 */
    f32 limit1;           /* 0xB8 */
    f32 timer1;             /* 0xBC */
} CameraTableAlt;

float xglPointLength(Vector4 *a, Vector4 *b);
void cameraOrbitSet(Vector4 *angles, s32 frames, s32 curve);

/* Orbit channel (channel 3, arc form): does cameraPositionSet, sets flags bit 0 and stores the angles and distance of the start and end position around the staging point. */
void cameraOrbitSet(Vector4 *angles, s32 frames, s32 curve) {
    CameraTableAlt *trackTable;

    trackTable = (CameraTableAlt *) cameraTable;
    cameraPositionSet(angles, frames, curve);
    trackTable->flags |= 1;
    trackTable->orbitPosition.words[0] = ((DoublewordVector4 *) cameraStagingVector)->words[0];
    trackTable->orbitPosition.words[1] = ((DoublewordVector4 *) cameraStagingVector)->words[1];
    cameraAnglesBetween(&trackTable->lerpStart, (const Vector4 *) cameraStagingVector, &trackTable->orbitSource);
    cameraAnglesBetween(&trackTable->lerpEnd, (const Vector4 *) cameraStagingVector, &trackTable->orbitTarget);
    trackTable->lerpStart.w = xglPointLength(&trackTable->orbitSource, (Vector4 *) cameraStagingVector);
    trackTable->lerpEnd.w = xglPointLength(&trackTable->orbitTarget, (Vector4 *) cameraStagingVector);
}

typedef struct CameraTableLocal {
    u8 unk_00[0x3];
    u8 kind0; /* 0x03 */
    u8 unk_04[0x1C];
    Vector4 vectorB;   /* 0x20 */
    f32 limit2; /* 0x30 */
    u8 unk_34[0x6C];
    f32 lerp0Start; /* 0xA0 */
    f32 lerp0End;       /* 0xA4 */
    f32 limit0;       /* 0xA8 */
    f32 timer0;         /* 0xAC */
} CameraTableLocal;

void cameraFovSet(s32 frames, s32 curve, f32 value);

/* Field of view channel (channel 0): starts a move of the field of view to value over frames with the given curve kind. It does not blend cameras. */
void cameraFovSet(s32 frames, s32 curve, f32 value) {
    cameraPendingRestore();
    if (frames == 0) {
        *(f32 *) gCameraSlotPointers[2] = value;
        frames = 1;
    }
    ((CameraTableLocal *) cameraTable)->lerp0Start = *(f32 *) gCameraSlotPointers[2];
    ((CameraTableLocal *) cameraTable)->kind0 = curve;
    ((CameraTableLocal *) cameraTable)->lerp0End = value;
    ((CameraTableLocal *) cameraTable)->limit0 = frames;
    ((CameraTableLocal *) cameraTable)->timer0 = 0.0f;
}

typedef struct CameraTableOther {
    u8 unk_00[0x3];
    u8 kind0;  /* 0x03 */
    u8 kind1; /* 0x04 */
    u8 unk_05[0x1B];
    Vector4 vectorB;   /* 0x20 */
    f32 limit2; /* 0x30 */
    u8 unk_34[0x6C];
    f32 lerp0Start;  /* 0xA0 */
    f32 lerp0End;        /* 0xA4 */
    f32 limit0;        /* 0xA8 */
    f32 timer0;          /* 0xAC */
    f32 lerp1Start; /* 0xB0 */
    f32 lerp1End;       /* 0xB4 */
    f32 limit1;       /* 0xB8 */
    f32 timer1;         /* 0xBC */
} CameraTableOther;

typedef struct CameraFloatBlock {
    u8 unk_00[0x8];
    f32 roll; /* 0x08 */
} CameraFloatBlock;

void cameraRollSet(s32 frames, s32 curve, f32 value);

/* Roll channel (channel 1): starts a move of the camera roll to value over frames with the given curve kind. It does not fade the screen. */
void cameraRollSet(s32 frames, s32 curve, f32 value) {
    cameraPendingRestore();
    if (frames == 0) {
        ((CameraFloatBlock *) gCameraSlotPointers[1])->roll = value;
        frames = 1;
    }
    ((CameraTableOther *) cameraTable)->lerp1Start =
        ((CameraFloatBlock *) gCameraSlotPointers[1])->roll;
    ((CameraTableOther *) cameraTable)->kind1 = curve;
    ((CameraTableOther *) cameraTable)->lerp1End = value;
    ((CameraTableOther *) cameraTable)->limit1 = frames;
    ((CameraTableOther *) cameraTable)->timer1 = 0.0f;
}

typedef struct CameraTableSecond {
    u8 unk_00[0x20];
    Vector4 vectorB;   /* 0x20 */
    f32 limit2; /* 0x30 */
} CameraTableSecond;

/* Replaces the end point of the look-at channel without restarting it; while the channel is idle (limit 0) it also moves the staging vector at once. */
void cameraLookAtRetarget(Vector4 *angles) {
    CameraTableSecond *trackTable = (CameraTableSecond *) cameraTable;

    if (trackTable->limit2 == 0.0f) {
        *(Vector4 *) cameraStagingVector = *angles;
    }
    trackTable->vectorB = *angles;
}

void cameraTablesClear();

/* Resets the camera tables; same effect as cameraTablesClear. */
void cameraTablesReset(void) {
    cameraTablesClear();
}

extern s32 gCameraCurveKinds[];

/* kept: cameraHandle is the address of the source that sdv.c passes as an int; the cast restores the pointer the cameraValue* helpers take. */
void cameraIndexedLookAt(s32 cameraHandle, s32 cameraValue, s32 cameraValueIndex) {
    cameraLookAtSet((Vector4 *) cameraHandle, cameraValue, gCameraCurveKinds[cameraValueIndex]);
}

/* Table-indexed form of cameraRotationSet: cameraValueIndex is looked up in gCameraCurveKinds first. */
void cameraIndexedRotation(s32 cameraHandle, s32 cameraValue, s32 cameraValueIndex) {
    cameraRotationSet((Vector4 *) cameraHandle, cameraValue, gCameraCurveKinds[cameraValueIndex]);
}

/* Table-indexed form of cameraPositionSet (index from gCameraCurveKinds). */
void cameraIndexedPosition(s32 cameraHandle, s32 cameraValue, s32 cameraValueIndex) {
    cameraPositionSet((Vector4 *) cameraHandle, cameraValue, gCameraCurveKinds[cameraValueIndex]);
}

/* Table-indexed form of cameraOrbitSet (index from gCameraCurveKinds). */
void cameraIndexedOrbit(s32 cameraHandle, s32 cameraValue, s32 cameraValueIndex) {
    cameraOrbitSet((Vector4 *) cameraHandle, cameraValue, gCameraCurveKinds[cameraValueIndex]);
}

/* Table-indexed form of cameraFovSet (field of view): weight is the field of view. */
void cameraIndexedFov(s32 cameraHandle, s32 cameraValueIndex, f32 weight) {
    cameraFovSet(cameraHandle, gCameraCurveKinds[cameraValueIndex], weight);
}

/* Table-indexed form of cameraRollSet (roll): amount is the roll. */
void cameraIndexedRoll(s32 cameraHandle, s32 cameraValueIndex, f32 amount) {
    cameraRollSet(cameraHandle, gCameraCurveKinds[cameraValueIndex], amount);
}

extern s32 gGlobalFadeCmd[];
s32 filterGlobalFadeAwayStart();

/* Sends the GLOBAL FADE command (0x23, mode 0) with gGlobalFadeCmd, whose first word is the fade length in frames. No camera index is involved. */
void globalFadeStart(s32 fadeFrames) {
    gGlobalFadeCmd[0] = fadeFrames;
    filterGlobalFadeAwayStart(gGlobalFadeCmd);
}

void objectUpdateAngles();

/* Copies each enabled axis value (axisX, axisY, axisZ) into position, then updates the angles with objectUpdateAngles. */
void objectApplyAxisFlags(ObjectTransform *transform) {
    f32 x;
    f32 y;
    f32 z;

    if (transform->axisXEnabled != 0) {
        x = transform->axisX;
        transform->position[0] = x;
    }
    if (transform->axisYEnabled != 0) {
        y = transform->axisY;
        transform->position[1] = y;
    }
    if (transform->axisZEnabled != 0) {
        z = transform->axisZ;
        transform->position[2] = z;
    }
    objectUpdateAngles(transform);
}

s32 cameraAnglesWrapPi(void *);
s32 xglVectorToAngles(void *angles, void *from, void *base, void *pitchLimits, void *yawLimits);
void cameraSourcesCopyFromObject(ObjectTransform *transform);

/* Computes pitch and yaw from targetPosition relative to position within the limits, wraps the angles, and copies the source block to the camera. */
void objectUpdateAngles(ObjectTransform *transform) {
    void *angles;

    angles = &transform->pitch;
    xglVectorToAngles(angles, transform->targetPosition, transform->position, transform->pitchLimits, transform->yawLimits);
    cameraAnglesWrapPi(angles);
    cameraSourcesCopyFromObject(transform);
}

typedef struct CameraSourceSlots {
    DoublewordAlignedVector4 *lookAt; /* 0x00 */
    DoublewordAlignedVector4 *angles; /* 0x04 */
    f32 *scalar;                      /* 0x08 */
} CameraSourceSlots;

typedef struct CameraSourceBlock {
    DoublewordAlignedVector4 first;  /* 0x00 */
    DoublewordAlignedVector4 second; /* 0x10 */
    f32 scalar;                      /* 0x20 */
} CameraSourceBlock;

/* Copies the object source block (two vectors and a scalar) into the camera source pointers. */
void cameraSourcesCopyFromObject(ObjectTransform *transform) {
    CameraSourceBlock *source = (CameraSourceBlock *) transform;

    *(*(CameraSourceSlots *) &gCameraSlotPointers).lookAt = source->first;
    *(*(CameraSourceSlots *) &gCameraSlotPointers).angles = source->second;
    *(*(CameraSourceSlots *) &gCameraSlotPointers).scalar = source->scalar;
}

extern f32 gCameraOrbitPivot[4];
void xglStudioSetActiveCameraMatrices(void);
void xglVectorScaleAdd(Vector4 *out, Vector4 *base, Vector4 *direction, f32 scale);
s32 _CurRotTransPersClipScreen(ScreenVector4 *screenOut, const Vector4 *point);

typedef struct CameraSource {
    f32 x;     /* 0x00 */
    u8 byte4;  /* 0x04 */
    u8 byte5;  /* 0x05 */
    u8 count;  /* 0x06 */
    u8 unk_07; /* 0x07 */
    f32 z;     /* 0x08 */
} CameraSource;

void cameraSourceSlotsEmit(s32 from, s32 to, CameraSource *source, s32 flag);

/* Places the two camera sources on screen when their offsets exceed 0.05 and records each in cameraSourceSlotsEmit. */
void cameraSourcesRecordDepth(Vector4 *origin, CameraSource *leftSource, CameraSource *rightSource) {
    Vector4 dir;
    Vector4 orbit;
    Vector4 pointA;
    Vector4 pointB;
    ScreenVector4 screenA;
    ScreenVector4 screenB;

    dir = *((Vector4 **) &gCameraAnglePointers)[0];
    dir.w = -1.0f;
    /* kept: gCameraOrbitPivot is the f32[4] data symbol (defined below), read here as the Vector4 the callee takes */
    cameraOrbitPosition(&orbit, (const Vector4 *) gCameraOrbitPivot, &dir);
    xglStudioSetActiveCameraMatrices();
    if (0.05f < __builtin_fabsf(leftSource->x)) {
        xglVectorScaleAdd(&pointA, &orbit, origin, leftSource->x - leftSource->z);
        xglVectorScaleAdd(&pointB, &orbit, origin, leftSource->x);
        if (_CurRotTransPersClipScreen(&screenA, &pointA) == 0 && _CurRotTransPersClipScreen(&screenB, &pointB) == 0) {
            cameraSourceSlotsEmit(screenB.z, screenA.z, leftSource, 1);
        }
    }
    if (0.05f < __builtin_fabsf(rightSource->x)) {
        xglVectorScaleAdd(&pointA, &orbit, origin, rightSource->x);
        xglVectorScaleAdd(&pointB, &orbit, origin, rightSource->x + rightSource->z);
        if (_CurRotTransPersClipScreen(&screenA, &pointA) == 0 && _CurRotTransPersClipScreen(&screenB, &pointB) == 0) {
            cameraSourceSlotsEmit(screenA.z, screenB.z, rightSource, 0);
        }
    }
}

/* Emits the camera slot setups for one source, interpolating from the screen depth "from" to "to" over count steps. */
void cameraSourceSlotsEmit(s32 from, s32 to, CameraSource *source, s32 flag) {
    SlotSetup setup;
    SlotSetup setupTemplate;
    s32 firstSetupIndex;
    s32 i;
    s32 stepCount;
    f32 depthDelta;
    f32 depthTo;
    CameraSource *sourceRecord;
    f32 stepFraction;

    sourceRecord = source;
    memset(&setupTemplate, 0, 60);
    setupTemplate.byte5 = sourceRecord->byte5;
    depthDelta = (f32) (from - to);
    if (flag != 0) {
        firstSetupIndex = 33;
    } else {
        firstSetupIndex = 43;
    }
    setupTemplate.byte4 = sourceRecord->byte4;
    setupTemplate.flag = flag;
    stepCount = sourceRecord->count;
    setup = setupTemplate;
    i = 0;
    if (stepCount != 0) {
        depthTo = (f32) to;
        do {
            if (sourceRecord->count < 2) {
                stepFraction = 1.0f;
            } else {
                stepFraction = (f32) i / (f32) (stepCount - 1);
            }
            setup.value = (s32) (depthDelta * stepFraction + depthTo);
            slotSetupMode1(firstSetupIndex + i, 21, &setup);
            i++;
        } while (i < (stepCount = sourceRecord->count));
    }
}

s32 mapProbeSpanHit(void *, s16, void *, void *, f32);
s32 xglFontDebugPrintAt(s32, s32, void *);
void objectApplyAxisFlags();

/* Adds lookAtOffset to targetPosition (VU0), probes the map span for it with mapProbeSpanHit and prints an ID-lost message on a miss, then copies sourceValue and applies the axis flags. */
void objectAdvanceToTarget(ObjectTransform *transform) {
    f32 copiedValue;
    void *targetPosition;

    targetPosition = transform->targetPosition;
    __asm__ __volatile__("lqc2 vf20, 0(%0)\n\tlqc2 vf21, 0(%1)\n\tvadd.xyzw vf20, vf20, vf21\n\tsqc2 vf20, 0(%0)" :  : "r"(targetPosition), "r"(transform->lookAtOffset) : "memory");
    if ( mapProbeSpanHit(transform, transform->recordId, targetPosition, transform->rotation, transform->offsetLength) == 0) {
        /* JP: ID見失った
         * EN: Lost track of the ID (the guide mesh record). */
        xglFontDebugPrintAt(0x28, 0x32, "ID\270\253\274\272\244\303\244\277");
    }
    copiedValue = transform->sourceValue;
    transform->copiedValue = copiedValue;
    objectApplyAxisFlags(transform);
}

s32 mapProbeObjectReset();

/* Resets the map probe object that the camera aux state uses (mapProbeObjectReset). */
void cameraAuxReset(void) {
    mapProbeObjectReset();
}

CameraTrack cameraTable[1] = { 0 };

unsigned char cameraStagingVector[16] = { 0 };

s32 gCameraCurveKinds[6] = { 1, 3, 5, 4, 0, 0 };

s32 gGlobalFadeCmd[6] = { 0, 0, 0, 0, 128, 0 };

f32 gCameraOrbitPivot[4] = { 0.0f, 0.0f, 0.0f, 1.0f };

