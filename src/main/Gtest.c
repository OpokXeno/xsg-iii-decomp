#include "common.h"
#include "shared.h"
#include "quadword.h"
#include "main/sv_get_image_item.h"
#include "main/xgl_pad.h"
#include "main/xenoActor.h"
#include "main/gifState.h"
#include "main/xgl_2.h"
#include "main/assert_fail.h"
#include "main/undulate.h"

typedef signed char s8;

typedef int s32;

s32 XenoActorRequestLocalBlend();
s32 XenoActorSetMode();

/* The actor record gtestActorPairSetMode reads: the primary actor handle at +0x50, the secondary one at +0x54. */
typedef struct ActorPairRecord {
    unsigned char unmodeled_00[0x50];
    s32 primary;                        /* +0x50 */
    s32 secondary;                      /* +0x54 */
} ActorPairRecord;

/* Enables the primary actor's channel and sets both actors of the pair to one mode; returns the secondary actor's
 * XenoActorSetMode result, or 0 without one. kept: defined here, it is nothrow for its callers (gtestZakuStep's annulled
 * branch needs that). */
s32 gtestActorPairSetMode(ActorPairRecord *actorPair, s32 actorMode) {
    s32 secondary;

    XenoActorRequestLocalBlend(actorPair->primary);
    XenoActorSetMode(actorPair->primary, actorMode);
    secondary = actorPair->secondary;
    if (secondary != 0) {
        secondary = XenoActorSetMode(secondary, actorMode);
    }
    return secondary;
}

float tiWaterVectorAngle(float x, float z);

/* Turns the Zaku record toward aimTarget (the Gundam transform) when the target is within 15 units on both axes.
 * Reads the heading word 5 and writes the aim angle to word 9; words 12, 13, 14 and 22 are cleared to zero. */
void gtestZakuAimAtGundam(float *actorRecord, float *aimTarget) {
    float deltaX;
    float deltaZ;
    float distance;
    float heading;
    float aim;
    double angularGap;

    deltaX = aimTarget[8] - actorRecord[0];
    deltaZ = aimTarget[10] - actorRecord[2];

    angularGap = deltaX;
    if (angularGap < 0.0) {
        angularGap = -angularGap;
    }
    if (angularGap >= 15.0) {
        return;
    }

    angularGap = deltaZ;
    if (angularGap < 0.0) {
        angularGap = -angularGap;
    }
    if (angularGap >= 15.0) {
        return;
    }

    distance = __builtin_sqrtf(deltaX * deltaX + deltaZ * deltaZ);
    if (!(distance < 15.0f)) {
        return;
    }

    heading = actorRecord[5];
    aim = 1.5707964f - tiWaterVectorAngle(deltaX, deltaZ);

    while (heading < 0.0f) {
        heading += 6.2831855f;
    }
    if (aim < 0.0f) {
        aim += 6.2831855f;
        while (aim < 0.0f) {
            aim += 6.2831855f;
        }
    }
    while (heading >= 6.2831855f) {
        heading -= 6.2831855f;
    }
    if (aim >= 6.2831855f) {
        aim -= 6.2831855f;
        while (aim >= 6.2831855f) {
            aim -= 6.2831855f;
        }
    }

    angularGap = heading - aim;
    if (angularGap < 0.0) {
        angularGap = -angularGap;
    }
    /* kept: the empty compare decides the schedule of the angularGap computation (removing it is NOTSTRICT). */
    if (angularGap > 3.1415927410125732) {
    }
    actorRecord[9] = aim;
    ((union {
        s32 i;
        float f;
    } *) actorRecord)[22]
        .i = 0;
    ((union {
        s32 i;
        float f;
    } *) actorRecord)[12]
        .i = 0;
    ((union {
        s32 i;
        float f;
    } *) actorRecord)[13]
        .i = 0;
    ((union {
        s32 i;
        float f;
    } *) actorRecord)[14]
        .i = 0;
}

/* Same as gtestZakuAimAtGundam for the actor whose heading is word 13: the aim angle is written to word 17. */
void gtestGundamAimAtZaku(float *actorRecord, float *aimTarget) {
    float deltaX;
    float deltaZ;
    float distance;
    float heading;
    float aim;
    double angularGap;

    deltaX = aimTarget[0] - actorRecord[8];
    deltaZ = aimTarget[2] - actorRecord[10];

    angularGap = deltaX;
    if (angularGap < 0.0) {
        angularGap = -angularGap;
    }
    if (angularGap >= 15.0) {
        return;
    }

    angularGap = deltaZ;
    if (angularGap < 0.0) {
        angularGap = -angularGap;
    }
    if (angularGap >= 15.0) {
        return;
    }

    distance = __builtin_sqrtf(deltaX * deltaX + deltaZ * deltaZ);
    if (!(distance < 15.0f)) {
        return;
    }

    heading = actorRecord[13];
    aim = 1.5707964f - tiWaterVectorAngle(deltaX, deltaZ);
    while (heading < 0.0f) {
        heading += 6.2831855f;
    }
    if (aim < 0.0f) {
        aim += 6.2831855f;
        while (aim < 0.0f) {
            aim += 6.2831855f;
        }
    }
    while (heading >= 6.2831855f) {
        heading -= 6.2831855f;
    }
    if (aim >= 6.2831855f) {
        aim -= 6.2831855f;
        while (aim >= 6.2831855f) {
            aim -= 6.2831855f;
        }
    }

    angularGap = heading - aim;
    if (angularGap < 0.0) {
        angularGap = -angularGap;
    }
    /* kept: the empty compare decides the schedule of the angularGap computation (removing it is NOTSTRICT). */
    if (angularGap > 3.1415927410125732) {
    }
    actorRecord[17] = aim;
}

unsigned short xglSRand(void);
void xglRenderClearDepth(void);
void gifFadeFrameCallback(void *packet);
void GtestRandomYawVector(Vector4 *offsetVector, Vector4 *randomRotation, float distance);
struct AngleState;
void AngleStateBlendShortestWay(struct AngleState *angleState, const struct AngleState *targetAngle, float fraction);
float UnduCheck(Vector4 *destination, Vector4 *stick, Vector4 *limit);
extern int gGtestEffectFrames;
extern unsigned char gStateFrameCallbacks[];
struct GtestActorRecord;
struct GtestTransform;

/*
 * Per-frame update of one Zaku record: samples the ground height under it (word 1), runs its random walk state
 * machine (mode 0 stands and has 1 chance in 160 per frame to start walking in a random direction; mode 1 walks, and
 * when blocked either turns or stops, otherwise stops with 1 chance in 120; mode 2 stands like mode 0 without the
 * ground height) and blends its heading toward the aim angle. Returns 1 when the scene must restart (the Gundam
 * is in its CIRCLE action at frame 25..30 and the Zaku is closer than 15 units).
 */
int gtestZakuStep(struct GtestActorRecord *rec, struct GtestTransform *info) {
    DoublewordVector4 offsetPoint;
    float sample;
    float distSquared;
    float *sceneActorFloats;
    u32 mode;
    float *recFloats = (float *) rec;
    s32 *recWords = (s32 *) rec;
    float *transformFloats = (float *) info;
    s32 *transformWords = (s32 *) info;

    offsetPoint = (DoublewordVector4){{recFloats[12], recFloats[13], recFloats[14], 1.0f}};
    sample = UnduCheck((Vector4 *) rec, &offsetPoint.vector, (Vector4 *) (recFloats + 23));
    if (sample <= -1000.0f) {
        sample = 0.0f;
    }

    mode = recWords[22];
    switch (mode) {
    case 0:
        if (xglSRand() % 160 == 0) {
            recWords[22] = 1;
            gtestActorPairSetMode((ActorPairRecord *) rec, 1);
            GtestRandomYawVector((Vector4 *) (recFloats + 12), (Vector4 *) (recFloats + 8), 0.2f);
        }
        recFloats[1] = sample;
        break;
    case 1:
        /* word 26 bits 0x3: the collision blocked the actor, so a coin toss picks a new direction or stops it; when clear, it stops with 1 chance in 120. */
        if ((recWords[26] & 3) != 0) {
            if ((unsigned short) (xglSRand() & 1) != 0) {
                GtestRandomYawVector((Vector4 *) (recFloats + 12), (Vector4 *) (recFloats + 8), 0.2f);
            } else {
                recWords[22] = 0;
                recWords[12] = 0;
                recWords[13] = 0;
                recWords[14] = 0;
                gtestActorPairSetMode((ActorPairRecord *) rec, 0);
            }
        } else if (xglSRand() % 120 == 0) {
            recWords[22] = 0;
            recWords[12] = 0;
            recWords[13] = 0;
            recWords[14] = 0;
            gtestActorPairSetMode((ActorPairRecord *) rec, 0);
        }
        recFloats[1] = sample;
        break;
    case 2:
        if (xglSRand() % 160 == 0) {
            recWords[22] = 1;
            gtestActorPairSetMode((ActorPairRecord *) rec, 1);
            GtestRandomYawVector((Vector4 *) (recFloats + 12), (Vector4 *) (recFloats + 8), 0.2f);
        }
        break;
    default:
        break;
    }

    AngleStateBlendShortestWay((struct AngleState *) (recFloats + 4), (struct AngleState *) (recFloats + 8), 0.2f);
    QuadwordCopy(((char *) recWords[20]) + 32, rec);
    QuadwordCopy(((char *) recWords[20]) + 80, recFloats + 4);

    if (info == 0) {
        return 0;
    }
    if (transformWords[46] == 2) {
        gtestZakuAimAtGundam((float *) rec, (float *) info);
        gtestGundamAimAtZaku((float *) info, (float *) rec);

        sceneActorFloats = *(float **) info;
        if (25.0f <= sceneActorFloats[316] && sceneActorFloats[316] <= 30.0f) {
            DoublewordVector4 targetOffset = (DoublewordVector4){{recFloats[0] - transformFloats[8],
                                                                   recFloats[1] - transformFloats[9],
                                                                   recFloats[2] - transformFloats[10], 1.0f}};
            distSquared = targetOffset.vector.x * targetOffset.vector.x
                          + targetOffset.vector.y * targetOffset.vector.y
                          + targetOffset.vector.z * targetOffset.vector.z;
            if (distSquared < 225.0f) {
                xglRenderClearDepth();
                *(s32 *) gStateFrameCallbacks = (s32) gifFadeFrameCallback;
                gGtestEffectFrames = 150;
                return 1;
            }
        }
    }
    return 0;
}

s32 xglCdServiceIfPending(void);

/* Reads the file NAME into the buffer at *bufferCursor, waits until the CD service is idle, advances the cursor by
 * the bytes read and returns the address the file was read to (0 when the read failed). */
s32 xglCdReadFileAtCursor(s32 *bufferCursor, const char *name) {
    s32 loadedBytes;
    s32 loadedTo;

    loadedBytes = xglCdReadFile(name, (void *) *bufferCursor, 0, 0);
    if (loadedBytes <= 0) {
        return 0;
    }
    while (xglCdServiceIfPending() != 0) {
    }
    loadedTo = *bufferCursor;
    *bufferCursor = loadedTo + loadedBytes;
    return loadedTo;
}

void cfeDirectionFromAngles(float *direction, const float *angles);
void pxyModelRenderStateLoadLight(const void *lightSet);

/* Sets the default light set (colours, ambient, six direction angles, no point lights) and loads it into the renderer. */
void gtestLightSetDefault(void) {
    XglLightSet lightSet;
    XglLightSet *lightView;
    Vector4 *directionVector;
    s32 i;

    lightSet.colors[0][0] = 0.22f;
    lightSet.colors[0][1] = 0.2f;
    lightSet.colors[1][0] = 1.0f;
    lightSet.colors[0][2] = 0.2f;
    lightSet.colors[1][1] = 0.8f;
    lightSet.colors[1][2] = 0.8f;
    lightSet.colors[2][0] = 0.11f;
    lightSet.colors[2][1] = 0.11f;
    lightSet.colors[2][2] = 0.11f;
    lightSet.ambientColor.y = 0.6f;
    lightSet.ambientColor.x = 0.65999996f;
    lightSet.ambientColor.z = 0.6f;
    lightSet.viewDirection.x = 0.0f;
    lightSet.directions[0][0] = -5.36f;
    lightSet.directions[0][1] = 0.77f;
    lightSet.directions[0][3] = 1.0f;
    lightSet.directions[1][0] = 2.1f;
    lightSet.directions[1][1] = 1.83f;
    lightSet.directions[1][3] = 1.0f;
    lightSet.directions[2][0] = 0.349f;
    lightSet.directions[2][1] = 3.7861f;
    lightSet.directions[2][3] = 1.0f;
    lightSet.ambientColorLower.z = 0.25f;
    lightSet.ambientColorLower.y = 0.25f;
    lightSet.ambientColorLower.x = 0.25f;
    lightSet.directions[3][0] = lightSet.directions[4][0] = lightSet.directions[5][0] = 1.5707964f;
    lightView = &lightSet;
    directionVector = (Vector4 *) lightSet.directions;
    i = 6;
    for (; i >= 0; i--, directionVector++) {
        cfeDirectionFromAngles((float *) directionVector, (float *) directionVector);
    }
    lightView->pointPositions[0][0] = lightView->pointPositions[0][1] = lightView->pointPositions[0][2] =
        lightView->pointPositions[0][3] = 0.0f;
    lightView->pointPositions[1][0] = lightView->pointPositions[1][1] = lightView->pointPositions[1][2] =
        lightView->pointPositions[1][3] = 0.0f;
    lightView->pointPositions[2][0] = lightView->pointPositions[2][1] = lightView->pointPositions[2][2] =
        lightView->pointPositions[2][3] = 0.0f;
    lightView->pointColors[0][0] = lightView->pointColors[0][1] = lightView->pointColors[0][2] = lightView->pointColors[0][3] = 0.0f;
    lightView->pointColors[1][0] = lightView->pointColors[1][1] = lightView->pointColors[1][2] = lightView->pointColors[1][3] = 0.0f;
    lightView->pointColors[2][0] = lightView->pointColors[2][1] = lightView->pointColors[2][2] = lightView->pointColors[2][3] = 0.0f;
    pxyModelRenderStateLoadLight(lightView);
}

/* Same as gtestLightSetDefault with the light set of the second scene (grey colours, lower ambient). */
void gtestLightSetGrey(void) {
    XglLightSet lightSet;
    XglLightSet *lightView;
    Vector4 *directionVector;
    s32 i;

    lightSet.colors[0][0] = 0.2f;
    lightSet.colors[0][1] = 0.2f;
    lightSet.colors[0][2] = 0.2f;
    lightSet.colors[1][0] = 1.0f;
    lightSet.colors[1][1] = 1.0f;
    lightSet.colors[1][2] = 1.0f;
    lightSet.colors[2][0] = 0.1f;
    lightSet.colors[2][1] = 0.1f;
    lightSet.colors[2][2] = 0.1f;
    lightSet.ambientColor.x = 0.2f;
    lightSet.ambientColor.y = 0.2f;
    lightSet.ambientColor.z = 0.2f;
    lightSet.viewDirection.x = 0.0f;
    lightSet.directions[0][0] = -5.36f;
    lightSet.directions[0][1] = 0.77f;
    lightSet.directions[0][3] = 1.0f;
    lightSet.directions[1][0] = 2.1f;
    lightSet.directions[1][1] = 1.83f;
    lightSet.directions[1][3] = 1.0f;
    lightSet.directions[2][0] = 0.349f;
    lightSet.directions[2][1] = 3.7861f;
    lightSet.directions[2][3] = 1.0f;
    lightSet.ambientColorLower.z = 0.25f;
    lightSet.ambientColorLower.y = 0.25f;
    lightSet.directions[5][0] = 1.5707964f;
    lightSet.directions[4][0] = 1.5707964f;
    lightSet.ambientColorLower.x = 0.25f;
    lightSet.directions[3][0] = 1.5707964f;
    lightView = &lightSet;
    directionVector = (Vector4 *) lightSet.directions;
    i = 6;
    for (; i >= 0; i--, directionVector++) {
        cfeDirectionFromAngles((float *) directionVector, (float *) directionVector);
    }
    lightView->pointPositions[0][0] = lightView->pointPositions[0][1] = lightView->pointPositions[0][2] =
        lightView->pointPositions[0][3] = 0.0f;
    lightView->pointPositions[1][0] = lightView->pointPositions[1][1] = lightView->pointPositions[1][2] =
        lightView->pointPositions[1][3] = 0.0f;
    lightView->pointPositions[2][0] = lightView->pointPositions[2][1] = lightView->pointPositions[2][2] =
        lightView->pointPositions[2][3] = 0.0f;
    lightView->pointColors[0][0] = lightView->pointColors[0][1] = lightView->pointColors[0][2] = lightView->pointColors[0][3] = 0.0f;
    lightView->pointColors[1][0] = lightView->pointColors[1][1] = lightView->pointColors[1][2] = lightView->pointColors[1][3] = 0.0f;
    lightView->pointColors[2][0] = lightView->pointColors[2][1] = lightView->pointColors[2][2] = lightView->pointColors[2][3] = 0.0f;
    pxyModelRenderStateLoadLight(lightView);
}

/* Enables the channel of the group's first actor and sets it to actorMode, then sets the same mode on each of the four
 * entries after it that is not zero. */
void gtestActorGroupSetMode(s32 *actorGroup, s32 actorMode) {
    s32 *pSecondaryEntry;
    s32 secondaryActor;
    s32 i;

    pSecondaryEntry = actorGroup + 1;
    XenoActorRequestLocalBlend(actorGroup[0]);
    XenoActorSetMode(actorGroup[0], actorMode);
    for (i = 0; i < 4; i++) {
        secondaryActor = *pSecondaryEntry;
        pSecondaryEntry += 1;
        if (secondaryActor != 0) {
            XenoActorSetMode(secondaryActor, actorMode);
        }
    }
}

typedef struct GtestTransform {
    XenoActor *actor; /* +0x00: the test actor (the kind word of the record) */
    s32 cleared[4]; /* +0x04: cleared by a loop */
    s32 mode;       /* +0x14 */
    unsigned char unmodeled_18[8];
    Vector4 destination; /* +0x20 */
    Vector4 rotation;    /* +0x30: radians, w = 1 */
    DoublewordVector4 scale; /* +0x40 */
    Vector4 vector50;    /* +0x50 */
    Vector4 vector60;    /* +0x60 */
    float scalar70;      /* +0x70 */
    unsigned char unmodeled_74[0xC];
    Vector4 vector80; /* +0x80 */
    Vector4 vector90; /* +0x90 */
    unsigned char unmodeled_A0[0x10];
    float scalarB0; /* +0xB0 */
    float scalarB4; /* +0xB4 */
    s32 tail;       /* +0xB8 */
    unsigned char unmodeled_BC[4];
} GtestTransform;

/* Clears the record for the first test actor: zero vectors, w = 1, scalars 6.0, 1.7 and 0.0015, words cleared. */
void GtestActorBlockInitFirst(GtestTransform *actorBlock) {
    f32 zeroComponent = 0.0f;
    f32 oneComponent = 1.0f;
    f32 initScalarFirst = 6.0f;
    f32 initScalarSecond = 1.7f;
    f32 initScalarThird = 0.0015f;
    s32 *wordCursor = &actorBlock->cleared[3];
    s32 i = 3;

    actorBlock->mode = 0;
    actorBlock->destination.x = zeroComponent;
    actorBlock->vector60.x = zeroComponent;
    actorBlock->destination.y = zeroComponent;
    actorBlock->vector60.y = zeroComponent;
    actorBlock->destination.z = zeroComponent;
    actorBlock->vector60.z = zeroComponent;
    actorBlock->destination.w = oneComponent;
    actorBlock->vector60.w = oneComponent;
    actorBlock->rotation.x = zeroComponent;
    actorBlock->scale.vector.x = zeroComponent;
    actorBlock->rotation.y = zeroComponent;
    actorBlock->scale.vector.y = zeroComponent;
    actorBlock->rotation.z = zeroComponent;
    actorBlock->scale.vector.z = zeroComponent;
    actorBlock->rotation.w = oneComponent;
    actorBlock->scale.vector.w = oneComponent;
    actorBlock->vector50.x = zeroComponent;
    actorBlock->vector50.y = zeroComponent;
    actorBlock->vector50.z = zeroComponent;
    actorBlock->vector50.w = oneComponent;
    actorBlock->vector80.x = zeroComponent;
    actorBlock->vector80.y = zeroComponent;
    actorBlock->vector80.z = zeroComponent;
    actorBlock->vector80.w = oneComponent;
    actorBlock->vector90.x = zeroComponent;
    actorBlock->vector90.y = zeroComponent;
    actorBlock->vector90.z = zeroComponent;
    actorBlock->vector90.w = oneComponent;
    actorBlock->scalarB0 = initScalarFirst;
    actorBlock->scalarB4 = initScalarSecond;
    actorBlock->scalar70 = initScalarThird;
    actorBlock->tail = 0;
    actorBlock->actor = 0;
    for (; i >= 0; i--) {
        *wordCursor = 0;
        wordCursor -= 1;
    }
}

/* Same as GtestActorBlockInitFirst with scalars 4.0, 2.0 and 0.0015 (the second test actor). */
void GtestActorBlockInitSecond(GtestTransform *actorBlock) {
    f32 zeroComponent = 0.0f;
    f32 oneComponent = 1.0f;
    f32 initScalarFirst = 4.0f;
    f32 initScalarSecond = 2.0f;
    f32 initScalarThird = 0.0015f;
    s32 *wordCursor = &actorBlock->cleared[3];
    s32 i = 3;

    actorBlock->mode = 0;
    actorBlock->destination.x = zeroComponent;
    actorBlock->vector60.x = zeroComponent;
    actorBlock->destination.y = zeroComponent;
    actorBlock->vector60.y = zeroComponent;
    actorBlock->destination.z = zeroComponent;
    actorBlock->vector60.z = zeroComponent;
    actorBlock->destination.w = oneComponent;
    actorBlock->vector60.w = oneComponent;
    actorBlock->rotation.x = zeroComponent;
    actorBlock->scale.vector.x = zeroComponent;
    actorBlock->rotation.y = zeroComponent;
    actorBlock->scale.vector.y = zeroComponent;
    actorBlock->rotation.z = zeroComponent;
    actorBlock->scale.vector.z = zeroComponent;
    actorBlock->rotation.w = oneComponent;
    actorBlock->scale.vector.w = oneComponent;
    actorBlock->vector50.x = zeroComponent;
    actorBlock->vector50.y = zeroComponent;
    actorBlock->vector50.z = zeroComponent;
    actorBlock->vector50.w = oneComponent;
    actorBlock->vector80.x = zeroComponent;
    actorBlock->vector80.y = zeroComponent;
    actorBlock->vector80.z = zeroComponent;
    actorBlock->vector80.w = oneComponent;
    actorBlock->vector90.x = zeroComponent;
    actorBlock->vector90.y = zeroComponent;
    actorBlock->vector90.z = zeroComponent;
    actorBlock->vector90.w = oneComponent;
    actorBlock->scalarB0 = initScalarFirst;
    actorBlock->scalarB4 = initScalarSecond;
    actorBlock->scalar70 = initScalarThird;
    actorBlock->tail = 0;
    actorBlock->actor = 0;
    for (; i >= 0; i--) {
        *wordCursor = 0;
        wordCursor -= 1;
    }
}

/* Initialises the transform of the test actor: default destination, rotation and scale, the mode and a cleared word table.
 * kept: the empty do/while(0) blocks between the stores are the scheduling barriers the match needs (removing them is NOTSTRICT). */
void GtestTransformInit(GtestTransform *transform) {
    s32 transformMode;
    float zeroComponent;
    float oneComponent;
    float defaultX;
    float defaultY;
    float defaultZ;
    float defaultScalarFirst;
    float defaultScalarSecond;
    float defaultScalarThird;
    s32 i;
    s32 *clearCursor;

    transformMode = 1;
    clearCursor = &transform->cleared[3];
    i = 3;
    zeroComponent = 0.0f;
    oneComponent = 1.0f;
    defaultX = 14.0f;
    defaultY = 27.0f;
    defaultZ = -39.0f;
    defaultScalarFirst = 15.0f;
    defaultScalarSecond = 7.0f;
    do {
    } while (0);
    do {
    } while (0);
    defaultScalarThird = 0.002f;
    transform->mode = transformMode;
    do {
    } while (0);
    transform->vector60.x = defaultX;
    transform->vector60.y = defaultY;
    transform->vector60.z = defaultZ;
    do {
    } while (0);
    transform->vector90.z = zeroComponent;
    transform->vector90.w = oneComponent;
    do {
    } while (0);
    transform->scalarB0 = defaultScalarFirst;
    transform->scalarB4 = defaultScalarSecond;
    do {
    } while (0);
    transform->destination.x = defaultX;
    transform->destination.y = defaultY;
    transform->destination.z = defaultZ;
    transform->destination.w = oneComponent;
    do {
    } while (0);
    transform->vector60.w = oneComponent;
    do {
    } while (0);
    transform->rotation.x = zeroComponent;
    transform->scale.vector.x = zeroComponent;
    transform->rotation.y = zeroComponent;
    transform->scale.vector.y = zeroComponent;
    transform->rotation.z = zeroComponent;
    transform->scale.vector.z = zeroComponent;
    transform->rotation.w = oneComponent;
    transform->scale.vector.w = oneComponent;
    do {
    } while (0);
    transform->vector50.x = zeroComponent;
    transform->vector50.y = zeroComponent;
    transform->vector50.z = zeroComponent;
    transform->vector50.w = oneComponent;
    do {
    } while (0);
    transform->vector80.x = zeroComponent;
    transform->vector80.y = zeroComponent;
    do {
    } while (0);
    transform->vector80.z = zeroComponent;
    transform->vector80.w = oneComponent;
    do {
    } while (0);
    transform->vector90.x = zeroComponent;
    transform->vector90.y = zeroComponent;
    do {
    } while (0);
    transform->tail = 0;
    transform->actor = 0;
    do {
    } while (0);
    transform->scalar70 = defaultScalarThird;
    do {
    } while (0);
    for (; i >= 0; i--) {
        *clearCursor = 0;
        clearCursor--;
    }
}

typedef struct AngleState {
    unsigned char unmodeled_00[4];
    float angle; /* +0x04 */
} AngleState;

/* Blends angleState->angle toward targetAngle by fraction along the shorter way (angles in radians, wrapped at 2 pi). */
void AngleStateBlendShortestWay(AngleState *angleState, const AngleState *targetAngle, float fraction) {
    float fromAngle;
    float toAngle;
    float oneMinusFraction;
    float wrappedAngle;
    float nextAngle;

    oneMinusFraction = 1.0f - fraction;
    fromAngle = angleState->angle;
    wrappedAngle = fromAngle;
    if (6.2831855f < fromAngle) {
        do {
            nextAngle = wrappedAngle - 6.2831855f;
            wrappedAngle = nextAngle;
        } while (6.2831855f < nextAngle);
        angleState->angle = nextAngle;
        fromAngle = nextAngle;
    }
    toAngle = targetAngle->angle;
    if (__builtin_fabsf(fromAngle - toAngle) < 3.1415927f) {
        angleState->angle = fromAngle * oneMinusFraction + toAngle * fraction;
    } else if (toAngle < fromAngle) {
        angleState->angle = fromAngle * oneMinusFraction + (toAngle + 6.2831855f) * fraction;
    } else {
        angleState->angle = (fromAngle + 6.2831855f) * oneMinusFraction + toAngle * fraction;
    }
}

extern PadRecord PadData[2];
float xglSin(float angle);
float xglCos(float angle);

/* Per-frame pad update of the main actor (Amuro or Gundam): the right stick turns the yaw, the left stick moves the destination,
 * and the tail word selects the motion state (0, 1 or 2). The result is copied to the actor. */
void GtestTransformUpdateFromPad(GtestTransform *transform) {
    XenoActor *actor;
    float savedY[2];
    DoublewordVector4 stick;
    float sinYaw;
    float cosYaw;
    float zeroLength;
    float dirX;
    float dirY;
    float length;

    zeroLength = 0.0f;
    length = 0.0f;
    transform->vector90.x = transform->vector90.x + (float) PadData[0].rightX * 0.001f;
    transform->vector90.y = transform->vector90.y + (float) PadData[0].rightY * 0.001f;
    sinYaw = xglSin(-transform->vector90.x);
    cosYaw = xglCos(-transform->vector90.x);
    dirY = (float) PadData[0].leftX * cosYaw - (float) PadData[0].leftY * sinYaw;
    dirX = (float) PadData[0].leftX * sinYaw + (float) PadData[0].leftY * cosYaw;
    savedY[0] = transform->destination.y + transform->vector50.y;
    savedY[1] = transform->vector50.y;
    transform->vector50.y = 0.0f;
    stick = (DoublewordVector4){{transform->vector50.x, 0.0f, transform->vector50.z, 1.0f}};
    if ((PadData[0].held & 0x8) != 0) {
        transform->destination.x = transform->destination.x + stick.vector.x;
        transform->destination.y = transform->destination.y + stick.vector.y;
        transform->destination.z = transform->destination.z + stick.vector.z;
    } else {
        length = UnduCheck(&transform->destination, &stick.vector, (Vector4 *) (transform + 1));
        if (-1000.0f >= length) {
            length = zeroLength;
        }
    }
    transform->destination.y = savedY[0];
    transform->vector50.y = savedY[1];
    switch ((u32) transform->tail) {
    case 0:
    case 1:
        transform->vector50.x = dirY * transform->scalar70;
        transform->vector50.z = dirX * transform->scalar70;
        transform->destination.y = length;
        if (dirY != 0.0f || dirX != 0.0f) {
            transform->scale.vector.y = tiWaterVectorAngle(dirX, dirY);
            actor = transform->actor;
            if (actor->currentMotionSlot != 1) {
                gtestActorGroupSetMode((s32 *) transform, 1);
                (transform->actor)->resetFlags &= ~2;
            }
        } else {
            if ((transform->actor)->currentMotionSlot != 0) {
                gtestActorGroupSetMode((s32 *) transform, 0);
                (transform->actor)->resetFlags &= ~2;
            }
        }
        if ((PadData[0].pressed & 0x20) && transform->mode == 1) {
            transform->vector50.x = 0.0f;
            transform->vector50.y = 0.0f;
            transform->vector50.z = 0.0f;
            transform->tail = 2;
            gtestActorGroupSetMode((s32 *) transform, 2);
        }
        break;
    case 2:
        if (XenoActorIsDone(transform->actor)) {
            transform->tail = 0;
        }
        transform->destination.y = length;
        if (20.0f < (transform->actor)->frame) {
            if (dirY > 0.1f || dirX > 0.1f) {
                transform->tail = 1;
            }
        }
        break;
    default:
        break;
    }
    AngleStateBlendShortestWay((AngleState *) &transform->rotation, (AngleState *) &transform->scale, 0.2f);
    QuadwordCopy(&(transform->actor)->position, &transform->destination);
    QuadwordCopy(&(transform->actor)->rotation, &transform->rotation);
}

void xglCurSetRotateY(float angle);
void xglCurApplyVector(Vector4 *destination, const Vector4 *vector);

/* Picks a random yaw in radians into randomRotation->y, sets offsetVector x to 0 and z to distance and rotates it by that yaw. */
void GtestRandomYawVector(Vector4 *offsetVector, Vector4 *randomRotation, float distance) {
    randomRotation->y = (float) (xglSRand() % 360) / 180.0f * 3.1415927f;
    offsetVector->z = distance;
    offsetVector->x = 0.0f;
    xglCurSetRotateY(randomRotation->y);
    xglCurApplyVector(offsetVector, offsetVector);
}

typedef struct GtestStudioRecord {
    unsigned char unmodeled_00[0x94];
    float field94; /* +0x94 */
    unsigned char unmodeled_98[8];
    float fieldA0; /* +0xA0 */
    float fieldA4; /* +0xA4 */
    unsigned char unmodeled_A8[0x28];
    float fieldD0; /* +0xD0 */
    float fieldD4; /* +0xD4 */
    float fieldD8; /* +0xD8 */
} GtestStudioRecord;

void xglStudioMove();

/* Updates the studio record from the transform: clamps the pitch in vector90.y to [-0.26, 1.22], computes the offset in
 * vector80 from scalarB0 and scalarB4, writes the position to fieldD0-fieldD8 and the angles to fieldA0/fieldA4, then
 * calls xglStudioMove. */
void GtestStudioUpdate(GtestTransform *transform, XglCamera *camera) {
    float sinX;
    float cosY;
    float sinY;
    float cosX;
    float pitch;
    GtestStudioRecord *studioOut;
    float pitchMin;

    pitch = transform->vector90.y;
    pitchMin = -0.2617994f;
    if (pitch < pitchMin) {
        transform->vector90.y = pitchMin;
        pitch = pitchMin;
    }
    if (1.2217306f < pitch) {
        transform->vector90.y = 1.2217306f;
    }
    /* kept: the studio writes its fields (0x94-0xD8) into the camera object; XglCamera does not name them, so this one view cast stays (a GtestStudioRecord camera local needs about six casts at the xgl calls) */
    studioOut = (GtestStudioRecord *) camera;
    sinX = xglSin(transform->vector90.x);
    cosY = xglCos(transform->vector90.y);
    transform->vector80.x = sinX * transform->scalarB0 * cosY;
    sinY = xglSin(transform->vector90.y);
    transform->vector80.y = sinY * transform->scalarB0 + transform->scalarB4;
    cosX = xglCos(transform->vector90.x);
    transform->vector80.z = cosX * transform->scalarB0 * xglCos(transform->vector90.y);
    studioOut->fieldD0 = transform->destination.x + transform->vector80.x;
    studioOut->fieldD4 = transform->destination.y + transform->vector80.y;
    studioOut->fieldD8 = transform->destination.z + transform->vector80.z;
    studioOut->fieldA0 = -transform->vector90.y;
    studioOut->fieldA4 = transform->vector90.x;
    studioOut->field94 = 1.0471976f;
    xglStudioMove();
}

extern unsigned char gtestEmptyName[];
s32 strcmp(s8 *name, unsigned char *table);
void XenoActorRebuildBuffers(XenoActor *actor);
void XenoActorSetBlendFrames(XenoActor *actor, float channelValue);

typedef struct GtestNameTable {
    s8 *name[4];
} GtestNameTable;

const char gXenoActorMdlAssertText[40] = "pAct->rsrc[XAct_Rsrc_MDL] != NULL";

const char gtestSourceFileName[16] = "Gtest.euc.c";

const char gXenoActorTexAssertText[40] = "pAct->rsrc[XAct_Rsrc_TEX] != NULL";

const char gXenoActorXhrAssertText[40] = "pAct->rsrc[XAct_Rsrc_XHR] != NULL";

const char gXenoActorXapAssertText[40] = "pAct->rsrc[XAct_Rsrc_XAP] != NULL";

const char gtestAmuroPxyPath[24] = "_prog\\zaku\\cf\\amuro.pxy";

const char gtestAmuroTxyPath[24] = "_prog\\zaku\\cf\\amuro.txy";

const char gtestAmuroXhrPath[24] = "_prog\\zaku\\cf\\amuro.xhr";

const char gtestAmuroXapPath[32] = "_prog\\zaku\\cf\\wataru.xap";

const GtestNameTable gtestAmuroNameTable = { { (s8 *) gtestAmuroPxyPath, (s8 *) gtestAmuroTxyPath, (s8 *) gtestAmuroXhrPath, (s8 *) gtestAmuroXapPath } };

const char gtestMapAssertText[8] = "pMap";

const char gtestMapPxyPath[32] = "_prog\\zaku\\cf\\E3_SYU08.pxy";

const char gtestMapTxyPath[32] = "_prog\\zaku\\cf\\E3_SYU08.txy";

const char gtestMapCollisionPath[32] = "_prog\\zaku\\cf\\E3_SYU08.id";

const char gtestMapMdlAssertText[32] = "pMap->rsrc[XAct_Rsrc_MDL]";

const char gtestMapTexAssertText[32] = "pMap->rsrc[XAct_Rsrc_TEX]";

const char gtestUnduDataAssertText[16] = "undu_data";

const DoublewordAlignedVector4 gtestMulColorDefault = { 0.0f, 0.0f, -1.0f, 1.0f };

const char gtestZakuAPxyPath[32] = "_prog\\zaku\\cf\\ms06\\ms06_a.pxy";

const char gtestZakuATxyPath[32] = "_prog\\zaku\\cf\\ms06\\ms06_a.txy";

const char gtestZakuAXhrPath[32] = "_prog\\zaku\\cf\\ms06\\ms06_a.xhr";

const char gtestZakuAXapPath[32] = "_prog\\zaku\\cf\\ms06\\ms06_a.xap";

const char gtestZakuBPxyPath[32] = "_prog\\zaku\\cf\\ms06\\ms06_b.pxy";

const char gtestZakuBTxyPath[32] = "_prog\\zaku\\cf\\ms06\\ms06_b.txy";

const char gtestZakuBXhrPath[32] = "_prog\\zaku\\cf\\ms06\\ms06_b.xhr";

const char gtestZakuBXapPath[32] = "_prog\\zaku\\cf\\ms06\\ms06_b.xap";

const char gtestZakuMgPxyPath[32] = "_prog\\zaku\\cf\\ms06\\ms06_mg.pxy";

const char gtestZakuMgTxyPath[32] = "_prog\\zaku\\cf\\ms06\\ms06_mg.txy";

const char gtestZakuMgXhrPath[32] = "_prog\\zaku\\cf\\ms06\\ms06_mg.xhr";

const char gtestZakuMgXapPath[32] = "_prog\\zaku\\cf\\ms06\\ms06_mg.xap";

const char gtestKmlMapPxyPath[32] = "_prog\\zaku\\cf\\E2_KML02.pxy";

const char gtestKmlMapTxyPath[32] = "_prog\\zaku\\cf\\E2_KML02.txy";

const char gtestKmlMapUnduPath[32] = "_prog\\zaku\\cf\\E2_KML02.id";

const char gtestGundamPxyPath[32] = "_prog\\zaku\\cf\\rx78\\rx78.pxy";

const char gtestGundamTxyPath[32] = "_prog\\zaku\\cf\\rx78\\rx78.txy";

const char gtestGundamXhrPath[32] = "_prog\\zaku\\cf\\rx78\\rx78.xhr";

const char gtestGundamXapPath[32] = "_prog\\zaku\\cf\\rx78\\rx78.xap";

const char *gtestAmuroPaths[4] = { gtestGundamPxyPath, gtestGundamTxyPath, gtestGundamXhrPath, gtestGundamXapPath };

const char gtestGundamRiflePxyPath[40] = "_prog\\zaku\\cf\\rx78\\rx78_rifle.pxy";

const char gtestGundamRifleTxyPath[40] = "_prog\\zaku\\cf\\rx78\\rx78_rifle.txy";

const char gtestGundamRifleXhrPath[40] = "_prog\\zaku\\cf\\rx78\\rx78_rifle.xhr";

const char gtestGundamSerbelPxyPath[40] = "_prog\\zaku\\cf\\rx78\\rx78_serbel.pxy";

const char gtestGundamSerbelTxyPath[40] = "_prog\\zaku\\cf\\rx78\\rx78_serbel.txy";

const char gtestGundamSerbelXhrPath[40] = "_prog\\zaku\\cf\\rx78\\rx78_serbel.xhr";

const char gtestGundamSerbelLXapPath[40] = "_prog\\zaku\\cf\\rx78\\rx78_serbel_l.xap";

const char gtestGundamShieldPxyPath[40] = "_prog\\zaku\\cf\\rx78\\rx78_shield.pxy";

const char gtestGundamShieldTxyPath[40] = "_prog\\zaku\\cf\\rx78\\rx78_shield.txy";

const char gtestGundamShieldXhrPath[40] = "_prog\\zaku\\cf\\rx78\\rx78_shield.xhr";

const char *gtestChildPaths[16] = { gtestGundamRiflePxyPath, gtestGundamRifleTxyPath, gtestGundamRifleXhrPath, gtestEmptyName, gtestGundamSerbelPxyPath, gtestGundamSerbelTxyPath, gtestGundamSerbelXhrPath, gtestGundamSerbelLXapPath, gtestGundamSerbelPxyPath, gtestGundamSerbelTxyPath, gtestGundamSerbelXhrPath, gtestGundamSerbelLXapPath, gtestGundamShieldPxyPath, gtestGundamShieldTxyPath, gtestGundamShieldXhrPath, gtestEmptyName };

const char *gtestZakuPathPairs[8] = { gtestZakuAPxyPath, gtestZakuATxyPath, gtestZakuAXhrPath, gtestZakuAXapPath, gtestZakuBPxyPath, gtestZakuBTxyPath, gtestZakuBXhrPath, gtestZakuBXapPath };

const char *gtestZakuMgPaths[4] = { gtestZakuMgPxyPath, gtestZakuMgTxyPath, gtestZakuMgXhrPath, gtestZakuMgXapPath };

const float gtestStartPositions[8] = { 5.36999989f, 26.0f, -84.0f, 1.0f, 82.0f, 23.0f, -114.0f, 1.0f };

const char gtestSuiMapPxyPath[32] = "_prog\\zaku\\cf\\E2_SUI02.pxy";

const char gtestSuiMapTxyPath[32] = "_prog\\zaku\\cf\\E2_SUI02.txy";

const char gtestSuiMapUnduPath[32] = "_prog\\zaku\\cf\\E2_SUI02.id";

const float gtestFogColorDefault[4] = { 186.149994f, 100.521004f, 100.521004f, 1.0f };

/* JP: ブレンド開始
 * EN: Blend start */
const char gtestBlendStartMenuText[16] = "\245\326\245\354\245\363\245\311\263\253\273\317\000\000\000\000";

/* JP: モーション
 * EN: Motion */
const char gtestMotionMenuText[16] = "\245\342\241\274\245\267\245\347\245\363\000\000\000\000\000\000";

/* JP: アクター
 * EN: Actor */
const char gtestActorMenuText[16] = "\245\242\245\257\245\277\241\274\000\000\000\000\000\000\000\000";

/* JP: マップ host0:/home/xeno/work/
 * EN: Map (host0:/home/xeno/work/) */
const char gtestMapMenuHostPathText[32] = "\245\336\245\303\245\327\000\000\150\157\163\164\060\072\057\150\157\155\145\057\170\145\156\157\057\167\157\162\153\057\000\000";

/* File names of one test actor: pxy, txy, xhr and xap. An entry equal to gtestEmptyName skips that file. */
typedef struct GtestPaths {
    const char *pxy;
    const char *txy;
    const char *xhr;
    const char *xap;
} GtestPaths;

/* Loads the files named in paths (pxy, txy, xhr, xap) into the actor's resource slots from the CD buffer at bufferCursor,
 * asserting each load that is not the empty name; rebuilds the buffers, sets the channel value to 5.0 and returns the advanced cursor. */
s32 GtestLoadActorFiles(XenoActor *actor, const GtestPaths *paths, s32 bufferCursor) {
    s32 loadedAddress;

    if (strcmp(paths->pxy, gtestEmptyName) != 0) {
        loadedAddress = xglCdReadFileAtCursor(&bufferCursor, paths->pxy);
        actor->rsrc[0] = loadedAddress;
        if (loadedAddress == 0) {
            assertFailed((s8 *) gXenoActorMdlAssertText, (s8 *) gtestSourceFileName, 890);
        }
    }
    if (strcmp(paths->txy, gtestEmptyName) != 0) {
        loadedAddress = xglCdReadFileAtCursor(&bufferCursor, paths->txy);
        actor->rsrc[1] = loadedAddress;
        if (loadedAddress == 0) {
            assertFailed((s8 *) gXenoActorTexAssertText, (s8 *) gtestSourceFileName, 894);
        }
    }
    if (strcmp(paths->xhr, gtestEmptyName) != 0) {
        loadedAddress = xglCdReadFileAtCursor(&bufferCursor, paths->xhr);
        actor->rsrc[2] = loadedAddress;
        if (loadedAddress == 0) {
            assertFailed((s8 *) gXenoActorXhrAssertText, (s8 *) gtestSourceFileName, 898);
        }
    }
    if (strcmp(paths->xap, gtestEmptyName) != 0) {
        loadedAddress = xglCdReadFileAtCursor(&bufferCursor, paths->xap);
        actor->rsrc[4] = loadedAddress;
        if (loadedAddress == 0) {
            assertFailed((s8 *) gXenoActorXapAssertText, (s8 *) gtestSourceFileName, 902);
        }
    }
    XenoActorRebuildBuffers(actor);
    XenoActorSetBlendFrames(actor, 5.0f);
    return bufferCursor;
}

extern GifStatusBlock gifStatus;
XenoActor *XenoActorAlloc(void);
void mapCollisionInit(s32 loaded);
void XenoActorDoit(void);
void XenoActorDisp(void);
void pxyEnableFlag8(void);
void pxySetFieldMode(int enabled);
void XenoActorSetHoldFlag(void);
void XenoActorClearHoldFlag(void);
void XenoActorPoolInitDefault(void);
void XenoActorReleaseAll(void);
void xglStudioReset(void);
void xglStudioMainCameraInit(void);
void xglCameraSetPadPort(XglCamera *camera, int port);
void setCurrentStudio(s32 studio_index);
void studioCameraAt(XglCamera **camera, int index);
void xglSleep(void);
void xglRenderClearFrame(void);
void gifStateClearModeHook(void);
void gifStateSetEffectAlpha(s32 alphaType, s32 alpha);
void gifStateSetDecrease(float step);
void gifStateSetDepth(s32 depth);
void gifStateSetFbp(s32 fbp);
void gifStateSetBlur(s32 blur);
void gifStateSetMode(s32 mode);
void gifStateSetBlurDirection(Vector4 *color);

/* AMURO scene (debug menu row 11): loads the map and the amuro actor files, then runs the pad loop until the 0x08000100 buttons are all held. */
void gtestAmuroScene(void) {
    GtestNameTable pathTable = gtestAmuroNameTable;
    GtestTransform transformRecord;
    unsigned char mapSetup[48];
    DoublewordAlignedVector4 mulColor;
    s32 fileCursor;
    XglCamera *camera;
    XenoActor *actor;
    s32 holdState;
    GtestTransform *transformRecordPtr;
    fileCursor = 0x00E00000;
    XenoActorPoolInitDefault();
    holdState = 0;
    xglStudioReset();
    setCurrentStudio(0);
    xglStudioMainCameraInit();
    camera = ((XglCamera * (*) (int index)) xglStudioGetCamera2)(0);
    camera->cameraState = 1;
    xglCameraSetPadPort(camera, 1);
    {
        XenoActor *mapObject;
        s32 collisionLoaded;
        mapObject = XenoActorAlloc();
        if (mapObject == 0) {
            assertFailed((s8 *) gtestMapAssertText, (s8 *) gtestSourceFileName, 952);
        }
        mapObject->rsrc[0] = xglCdReadFileAtCursor(&fileCursor, (s8 *) gtestMapPxyPath);
        mapObject->rsrc[1] = xglCdReadFileAtCursor(&fileCursor, (s8 *) gtestMapTxyPath);
        collisionLoaded = xglCdReadFileAtCursor(&fileCursor, (s8 *) gtestMapCollisionPath);
        if (mapObject->rsrc[0] == 0) {
            assertFailed((s8 *) gtestMapMdlAssertText, (s8 *) gtestSourceFileName, 963);
        }
        if (mapObject->rsrc[1] == 0) {
            assertFailed((s8 *) gtestMapTexAssertText, (s8 *) gtestSourceFileName, 964);
        }
        if (collisionLoaded == 0) {
            assertFailed((s8 *) gtestUnduDataAssertText, (s8 *) gtestSourceFileName, 965);
        }
        mapObject->scale.x = 1.0f;
        mapObject->scale.y = 1.0f;
        mapObject->scale.z = 1.0f;
        XenoActorRebuildBuffers(mapObject);
        mapCollisionInit(collisionLoaded);
    }
    /* kept: camera (XglCamera) is read as the GtestStudioRecord view that GtestStudioUpdate writes */
    transformRecordPtr = &transformRecord;
    /* kept: mapSetup is the 48-byte MapCollisionObject layout (mode at +0x0A, written after the call) */
    mapCollisionObjectInit((MapCollisionObject *) mapSetup);
    *(s16 *) (mapSetup + 10) = 2;
    GtestActorBlockInitFirst(transformRecordPtr);
    actor = XenoActorAlloc();
    transformRecord.actor = actor;
    /* kept: pathTable is the GtestNameTable copy of a const global (data cannot change type); a GtestPaths literal initializer was tested NOTSTRICT */
    fileCursor = GtestLoadActorFiles(actor, (GtestPaths *) &pathTable, fileCursor);
    /* kept: the union and raw float stores below are the spelling the match needs (plain Vector4 stores are NOTSTRICT). */
    {
        u8 *actorBytes = (u8 *) transformRecord.actor;
        ((union { float v; } *) (actorBytes + 128))->v = 1.0f;
        *(s16 *) (actorBytes + 156) = 9;
    }
    ((union { float v; } *) ((u8 *) transformRecord.actor + 132))->v = 1.0f;
    *(float *) ((u8 *) transformRecord.actor + 136) = 1.0f;
    while ((PadData[0].heldAndPressed & 0x08000100) != 0x08000100) {
        pxyEnableFlag8();
        pxySetFieldMode(1);
        gtestLightSetGrey();
        if (holdState == 1) {
            XenoActorSetHoldFlag();
        } else {
            XenoActorClearHoldFlag();
        }
        {
            holdState = (holdState == 2) ? 1 : holdState;
            if (PadData[0].pressed & 0x1000) {
                holdState = !(holdState == 1);
            }
            if (PadData[0].repeated & 0x4000) {
                holdState = 2;
            }
            if (holdState != 1) {
                gifStatus.decreaseGate = 0;
                GtestTransformUpdateFromPad(&transformRecord);
            } else {
                gifStatus.decreaseGate = holdState;
            }
        }
        if (PadData[0].pressed & 1) {
            mulColor = gtestMulColorDefault;
            gifStateClearModeHook();
            xglCurSetRotateY(transformRecord.rotation.y);
            xglCurApplyVector((Vector4 *) &mulColor, (Vector4 *) &mulColor);
            gifStateSetBlurDirection((Vector4 *) &mulColor);
            gifStateSetEffectAlpha(0, 64);
            gifStateSetDecrease(0.05f);
            gifStateSetDepth(0x00FFFFFF);
            gifStateSetFbp(0);
            gifStateSetBlur(15);
            gifStateSetMode(2);
        }
        studioCameraAt(&camera, 0);
        GtestStudioUpdate(&transformRecord, camera);
        XenoActorDoit();
        XenoActorDisp();
        xglSleep();
    }
    *(s32 *) gStateFrameCallbacks = 0;
    XenoActorReleaseAll();
    xglRenderClearFrame();
}

typedef struct GtestMapSetup {
    unsigned char unmodeled_00[0x0A];
    short mode; /* +0x0A: 2 */
    unsigned char unmodeled_0c[0x30 - 0x0C];
} GtestMapSetup;

typedef struct GtestActorRecord {
    AlignedVector4 position; /* +0x00 */
    unsigned char unmodeled_10[0x20 - 0x10];
    Vector4 vectorA; /* +0x20 */
    Vector4 vectorB; /* +0x30 */
    unsigned char unmodeled_40[0x50 - 0x40];
    union {
        XenoActor *actor;
        s32 primary;
    }; /* +0x50 */
    s32 children[1]; /* +0x54 */
    unsigned char unmodeled_58[0x5C - 0x58];
    GtestMapSetup setup; /* +0x5C: mapCollisionObjectInit block, mode at +0x66 */
    unsigned char unmodeled_8c[0x90 - 0x8C];
} GtestActorRecord;

void quadVertexSlotReset(GtestActorRecord *rec);
int gtestZakuStep(struct GtestActorRecord *rec, struct GtestTransform *info);
int XenoActorAttachChildToJoint(XenoActor *parent, XenoActor *child, int joint);

#define GTEST_ACTOR(handle) ((XenoActor *) (handle))

extern void (*gRenderStateBlock[])(void);

/* AMURO 2 scene (row 12): loads the Amuro actor and the map E2_KML02, then four ms06 (Zaku) actors with one child each, attached to joints;
 * the same pad loop as gtestAmuroScene runs afterwards. */
void gtestAmuroTwoScene(void) {
    GtestPaths amuroPaths = {gtestAmuroPxyPath, gtestAmuroTxyPath, gtestAmuroXhrPath, gtestAmuroXapPath};
    GtestPaths ms06Paths[4] = {{gtestZakuAPxyPath, gtestZakuATxyPath, gtestZakuAXhrPath, gtestZakuAXapPath},
                          {gtestZakuBPxyPath, gtestZakuBTxyPath, gtestZakuBXhrPath, gtestZakuBXapPath},
                          {gtestZakuBPxyPath, gtestZakuBTxyPath, gtestZakuBXhrPath, gtestZakuBXapPath},
                          {gtestZakuBPxyPath, gtestZakuBTxyPath, gtestZakuBXhrPath, gtestZakuBXapPath}};
    GtestPaths mgPaths[1] = {{gtestZakuMgPxyPath, gtestZakuMgTxyPath, gtestZakuMgXhrPath, gtestZakuMgXapPath}};
    AlignedVector4 startPositions[4] = {{-19.37f, 3.0f, 4.0f, 1.0f},
                                   {-19.37f, 3.0f, 4.0f, 1.0f},
                                   {-19.37f, 3.0f, 4.0f, 1.0f},
                                   {-19.37f, 3.0f, 4.0f, 1.0f}};
    GtestActorRecord actorRecords[4];
    GtestTransform sceneInfo;
    GtestMapSetup mapSetup;
    int loadCursor;
    XglCamera *camera;
    XenoActor *mapActor;
    int unduLoaded;
    int holdState = 0;
    unsigned int i;
    unsigned int k;
    GtestPaths *childPath;
    GtestPaths *actorPath;
    XenoActor *sceneActor;
    XenoActor **parentHandle;
    AlignedVector4 *positionCursor;
    GtestActorRecord *recordCursor;
    XenoActor *child;
    unsigned int j;
    int cursorIn;
    int cursorResult;

    loadCursor = 0xE00000;
    XenoActorPoolInitDefault();
    xglStudioReset();
    setCurrentStudio(0);
    xglStudioMainCameraInit();
    camera = xglStudioGetCamera2(0);
    camera->cameraState = 1;
    xglCameraSetPadPort(camera, 1);

    mapActor = XenoActorAlloc();
    if (mapActor == 0) {
        assertFailed(gtestMapAssertText, gtestSourceFileName, 1164);
    }
    mapActor->rsrc[0] = xglCdReadFileAtCursor(&loadCursor, gtestKmlMapPxyPath);
    mapActor->rsrc[1] = xglCdReadFileAtCursor(&loadCursor, gtestKmlMapTxyPath);
    unduLoaded = xglCdReadFileAtCursor(&loadCursor, gtestKmlMapUnduPath);
    if (mapActor->rsrc[0] == 0) {
        assertFailed(gtestMapMdlAssertText, gtestSourceFileName, 1169);
    }
    if (mapActor->rsrc[1] == 0) {
        assertFailed(gtestMapTexAssertText, gtestSourceFileName, 1170);
    }
    if (unduLoaded == 0) {
        assertFailed(gtestUnduDataAssertText, gtestSourceFileName, 1171);
    }
    mapActor->scale.x = 1.0f;
    mapActor->scale.y = 1.0f;
    mapActor->scale.z = 1.0f;
    XenoActorRebuildBuffers(mapActor);
    mapCollisionInit(unduLoaded);
    mapCollisionObjectInit((MapCollisionObject *) &mapSetup);
    mapSetup.mode = 2;

    GtestActorBlockInitSecond(&sceneInfo);
    sceneInfo.actor = XenoActorAlloc();
    loadCursor = GtestLoadActorFiles(sceneInfo.actor, &amuroPaths, loadCursor);
    sceneActor = sceneInfo.actor;
    ((union { float v; } *) &sceneActor->scale.x)->v = 1.0f;
    sceneActor->shadowKind = 9;
    ((union { float v; } *) &sceneInfo.actor->scale.y)->v = 1.0f;
    sceneInfo.actor->scale.z = 1.0f;

    positionCursor = startPositions;
    recordCursor = actorRecords;
    parentHandle = &actorRecords[0].actor;
    for (i = 0; i < 4;
         parentHandle = (XenoActor **) ((char *) parentHandle + sizeof(GtestActorRecord)), positionCursor++, recordCursor++, i++) {
        actorPath = &ms06Paths[i];
        quadVertexSlotReset(&actorRecords[i]);
        actorRecords[i].actor = XenoActorAlloc();
        actorRecords[i].actor->scale.x = 1.8f;
        actorRecords[i].actor->scale.y = 1.8f;
        actorRecords[i].actor->scale.z = 1.8f;
        loadCursor = GtestLoadActorFiles(actorRecords[i].actor, actorPath, loadCursor);
        GtestRandomYawVector(&actorRecords[i].vectorB, &actorRecords[i].vectorA, 0.2f);
        mapCollisionObjectInit((MapCollisionObject *) &actorRecords[i].setup);
        actorRecords[i].setup.mode = 2;
        QuadwordCopy(&recordCursor->position, positionCursor);
        childPath = mgPaths;
        j = 0;
        for (k = 0; k < 1; k++, j++) {
            child = XenoActorAlloc();
            cursorIn = loadCursor;
            actorRecords[i].children[j] = (s32) child;
            cursorResult = GtestLoadActorFiles(child, childPath++, cursorIn);
            XenoActorAttachChildToJoint(*parentHandle, GTEST_ACTOR(actorRecords[i].children[j]),
                                        (loadCursor = cursorResult, k + 1));
        }
        /* Called as a void function: the result is unused and v0 stays free after the call. */
        /* kept: the call goes through a void-returning pointer, which decides the emitted register use. */
        ((void (*)(ActorPairRecord *, s32)) gtestActorPairSetMode)((ActorPairRecord *) &actorRecords[i], 1);
    }

    while ((PadData[0].heldAndPressed & 0x08000100) != 0x08000100) {
        pxyEnableFlag8();
        pxySetFieldMode(1);
        gtestLightSetGrey();
        if (holdState == 1) {
            XenoActorSetHoldFlag();
        } else {
            XenoActorClearHoldFlag();
        }
        if (holdState == 2) {
            holdState = 1;
        }
        if (PadData[0].pressed & 0x1000) {
            holdState = (holdState != 1);
        }
        if (PadData[0].repeated & 0x4000) {
            holdState = 2;
        }
        if (holdState != 1) {
            gifStatus.decreaseGate = 0;
            GtestTransformUpdateFromPad(&sceneInfo);
            for (i = 0; i < 4; i++) {
                gtestZakuStep(&actorRecords[i], 0);
            }
        } else {
            gifStatus.decreaseGate = 1;
        }
        if (PadData[0].pressed & 1) {
            DoublewordAlignedVector4 mulColor = {0.0f, 0.0f, -1.0f, 1.0f};
            gifStateClearModeHook();
            xglCurSetRotateY(sceneInfo.rotation.y);
            xglCurApplyVector(&mulColor, &mulColor);
            gifStateSetBlurDirection(&mulColor);
            gifStateSetEffectAlpha(0, 64);
            gifStateSetDecrease(0.05f);
            gifStateSetDepth(0xFFFFFF);
            gifStateSetFbp(0);
            gifStateSetBlur(15);
            gifStateSetMode(2);
        }
        studioCameraAt(&camera, 0);
        GtestStudioUpdate(&sceneInfo, camera);
        XenoActorDoit();
        XenoActorDisp();
        xglSleep();
    }
    gRenderStateBlock[24] = 0;
    XenoActorReleaseAll();
    xglRenderClearFrame();
}

typedef struct GtestPathBlock {
    GtestPaths entries[4];
} GtestPathBlock;

typedef struct GtestPathPair {
    GtestPaths entries[2];
} GtestPathPair;

typedef struct GtestFogColor {
    DoublewordAlignedVector4 color;
} GtestFogColor;

typedef struct GtestStartPositions {
    DoublewordAlignedVector4 entries[2];
} GtestStartPositions;

void xglCdLoadOverlay(int overlay);
void pxySetShadowUploadFlag(void);
void nmlModelSetFogFarDist(float nearDist, float farDist, float density, float ratio);
void nmlModelSetGlobalFogCol(Vector4 *color);

/*
 * GUNDAM scene (row 13): loads the map E2_SUI02 (rsrc[0], rsrc[1]) and the undulation file from the CD cursor, builds the
 * rx78 scene actor with its four children, then the two ms06 (Zaku) actor records with one child each, and runs the
 * pad loop until SELECT and START are held and pressed together (restart on a gtestZakuStep request).
 */
void gtestGundamScene(void) {
    GtestPaths rx78Paths = *(GtestPaths *) gtestAmuroPaths;
    GtestPathBlock childPaths = *(GtestPathBlock *) gtestChildPaths;
    GtestTransform sceneInfo;
    GtestMapSetup mapSetup;
    GtestPathPair ms06Paths = *(GtestPathPair *) gtestZakuPathPairs;
    GtestPaths mgPaths = *(GtestPaths *) gtestZakuMgPaths;
    GtestStartPositions startPositions = *(GtestStartPositions *) gtestStartPositions;
    GtestActorRecord actorRecords[2];
    GtestFogColor fogColor;
    char *loadCursor;
    XglCamera *camera;
    XenoActor *mapActor;
    int unduFile;
    int holdState = 0;
    unsigned int i;
    unsigned int childStep;
    GtestPaths *childPath;
    GtestPaths *sceneChildPath;
    XenoActor *childActor;
    unsigned int childSlot;
    int cursorResult;

    loadCursor = (char *) 0xE00000;
    xglCdLoadOverlay(2);
restart:
    XenoActorPoolInitDefault();
    xglStudioReset();
    setCurrentStudio(0);
    xglStudioMainCameraInit();
    camera = xglStudioGetCamera2(0);
    camera->cameraState = 1;
    xglCameraSetPadPort(camera, 1);

    mapActor = XenoActorAlloc();
    if (mapActor == 0) {
        assertFailed(gtestMapAssertText, gtestSourceFileName, 1409);
    }
    mapActor->rsrc[0] = xglCdReadFileAtCursor((s32 *) &loadCursor, gtestSuiMapPxyPath);
    mapActor->rsrc[1] = xglCdReadFileAtCursor((s32 *) &loadCursor, gtestSuiMapTxyPath);
    unduFile = xglCdReadFileAtCursor((s32 *) &loadCursor, gtestSuiMapUnduPath);
    if (mapActor->rsrc[0] == 0) {
        assertFailed(gtestMapMdlAssertText, gtestSourceFileName, 1420);
    }
    if (mapActor->rsrc[1] == 0) {
        assertFailed(gtestMapTexAssertText, gtestSourceFileName, 1421);
    }
    if (unduFile == 0) {
        assertFailed(gtestUnduDataAssertText, gtestSourceFileName, 1422);
    }
    mapActor->scale.x = 1.0f;
    mapActor->scale.y = 1.0f;
    mapActor->scale.z = 1.0f;
    sceneChildPath = childPaths.entries;
    XenoActorRebuildBuffers(mapActor);
    mapCollisionInit(unduFile);
    mapCollisionObjectInit((MapCollisionObject *) &mapSetup);
    mapSetup.mode = 2;

    GtestTransformInit(&sceneInfo);
    sceneInfo.actor = XenoActorAlloc();
    cursorResult = GtestLoadActorFiles(sceneInfo.actor, &rx78Paths, (s32) loadCursor);
    {
        XenoActor *sceneActor = sceneInfo.actor;
        short shadowKind = 9;
        loadCursor = (char *) cursorResult;
        /* kept: the float stores go through a union view (plain float stores are NOTSTRICT). */
        ((union { float v; } *) &sceneActor->position.z)->v = 10.0f;
        sceneActor->shadowKind = shadowKind;
    }
    ((union { float v; } *) &sceneInfo.actor->scale.x)->v = 1.0f;
    ((union { float v; } *) &sceneInfo.actor->scale.y)->v = 1.0f;
    sceneInfo.actor->scale.z = 1.0f;

    for (i = 0; i < 4; i++) {
        int cursorIn;
        childActor = XenoActorAlloc();
        cursorIn = (s32) loadCursor;
        sceneInfo.cleared[i] = (s32) childActor;
        cursorResult = GtestLoadActorFiles(childActor, sceneChildPath++, cursorIn);
        XenoActorAttachChildToJoint(sceneInfo.actor, GTEST_ACTOR(sceneInfo.cleared[i]),
                                    (loadCursor = (char *) cursorResult, i + 1));
    }
    gtestActorGroupSetMode((s32 *) &sceneInfo, 0);

    for (i = 0; i < 2; i++) {
        quadVertexSlotReset(&actorRecords[i]);
        {
            int cursorIn;
            childActor = XenoActorAlloc();
            cursorIn = (s32) loadCursor;
            actorRecords[i].actor = childActor;
            loadCursor = (char *) GtestLoadActorFiles(childActor, &ms06Paths.entries[i], cursorIn);
        }
        GtestRandomYawVector(&actorRecords[i].vectorB, &actorRecords[i].vectorA, 0.2f);
        mapCollisionObjectInit((MapCollisionObject *) &actorRecords[i].setup);
        actorRecords[i].setup.mode = 2;
        __asm__ __volatile__("lq $2, %1\n"
                             "sq $2, %0\n"
                             :
                             : "m"(*(Vector4 *) &actorRecords[i].position),
                               "m"(*(const Vector4 *) &startPositions.entries[i])
                             : "$2", "memory");
        childPath = &mgPaths;
        childSlot = 0;
        for (childStep = 0; childStep < 1; childStep++, childSlot++) {
            int cursorIn;
            childActor = XenoActorAlloc();
            cursorIn = (s32) loadCursor;
            actorRecords[i].children[childSlot] = (s32) childActor;
            cursorResult = GtestLoadActorFiles(childActor, childPath++, cursorIn);
            XenoActorAttachChildToJoint(actorRecords[i].actor, GTEST_ACTOR(actorRecords[i].children[childSlot]),
                                        (loadCursor = (char *) cursorResult, childStep + 1));
        }
        ((void (*)(ActorPairRecord *, s32)) gtestActorPairSetMode)((ActorPairRecord *) &actorRecords[i],
                                                                       1);
    }

    while ((PadData[0].heldAndPressed & 0x08000100) != 0x08000100) {
        pxyEnableFlag8();
        pxySetFieldMode(1);
        gRenderStateBlock[24] = gifFadeFrameCallback;
        gtestLightSetDefault();
        pxySetShadowUploadFlag();
        fogColor = *(GtestFogColor *) gtestFogColorDefault;
        nmlModelSetFogFarDist(16.0f, 150.0f, 0.1f, 0.25f);
        nmlModelSetGlobalFogCol((Vector4 *) &fogColor.color);
        if (holdState == 1) {
            XenoActorSetHoldFlag();
        } else {
            XenoActorClearHoldFlag();
        }
        if (holdState == 2) {
            holdState = 1;
        }
        if (PadData[0].pressed & 0x1000) {
            holdState = (holdState != 1);
        }
        if (PadData[0].repeated & 0x4000) {
            holdState = 2;
        }
        if (holdState != 1) {
            gifStatus.decreaseGate = 0;
            GtestTransformUpdateFromPad(&sceneInfo);
            for (i = 0; i < 2; i++) {
                if (gtestZakuStep(&actorRecords[i], &sceneInfo)) {
                    goto restart;
                }
            }
        } else {
            gifStatus.decreaseGate = 1;
        }
        if (PadData[0].pressed & 1) {
            gRenderStateBlock[24] = gifFadeFrameCallback;
            gGtestEffectFrames = 160;
        }
        studioCameraAt(&camera, 0);
        GtestStudioUpdate(&sceneInfo, camera);
        XenoActorDoit();
        XenoActorDisp();
        xglSleep();
    }
    gRenderStateBlock[24] = 0;
    XenoActorReleaseAll();
    xglRenderClearFrame();
}

/* .sdata: written by gtestGundamScene; the empty name the file-name tests compare with. */
int gGtestEffectFrames = 0;

unsigned char gtestEmptyName[] = "";
