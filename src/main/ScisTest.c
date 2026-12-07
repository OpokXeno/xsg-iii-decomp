#include "common.h"
#include "shared.h"
#include "gs.h"
#include "main/xgl_2.h"
#include "main/xgl_pad.h"
#include "main/xenoActor.h"
#include "main/assert_fail.h"

/* One direct-queue record: a GS register value and its register address. */
typedef struct QueueRecord {
    u64 value;
    u64 reg;
} QueueRecord;

/* 8-aligned RGBA words, copied with ld/sd; RGB share alias-0 union semantics while alpha is plain int. */
typedef union ColourPair {
    u64 word;
    int i[2];
} ColourPair;

typedef union ColourInt {
    u32 u;
    int i;
} ColourInt;

typedef struct ColourWords {
    ColourPair rg;
    ColourInt blue;
    int alpha;
} ColourWords;

/* A one-int view: the queue count read and written through a struct keeps its own alias set. */
typedef struct SmallInt {
    int value;
} SmallInt;

#define QUEUE_COUNT (((SmallInt *) &xglDirectQueueCount)->value)

extern QueueRecord *xglDirectQueueBuffer;
extern int xglDirectQueueCount;
extern const u32 scisTestColourWords[4];
XglCamera *xglStudioSelectGetActiveCamera(int studio_index);
void xglCurMatrixSet(Matrix4 matrix);
void xglCurApplyVector(Vector4 *outVector, const Vector4 *vector);
void nmlPacketGsInit(void);
void xglDirectQueueDefer(int a, int b);

/* VU0: x and y of the vector to 12.4 fixed point, z to an integer (the GS vertex). */
static inline void gsVertexFixed(ScreenVector4 *screenVertex, const Vector4 *sourceVector) {
    __asm__ __volatile__("lqc2 vf31, 0(%2)\n"
                         "vftoi4.xy vf23, vf31\n"
                         "vftoi0.z vf23, vf31\n"
                         "sqc2 vf23, 0(%1)\n"
                         : "=m"(*screenVertex)
                         : "r"(screenVertex), "r"(sourceVector), "m"(*sourceVector));
}

/* The next free record of the direct queue. */
static inline QueueRecord *queueBegin(void) {
    return (QueueRecord *) xglDirectQueueBuffer + QUEUE_COUNT;
}

/* Adds the committed records to the queue count and defers the direct queue. */
static inline void queueCommit(QueueRecord *nextRecord, QueueRecord *firstRecord) {
    QUEUE_COUNT += ((u32) nextRecord - (u32) firstRecord) >> 4;
    xglDirectQueueDefer(0, 10);
}

/*
 * Draws a small test line strip (it sets no scissor and draws no quad): projects four start points through the
 * active camera, keeps the ones in front of the screen (z >= 0), then queues a GS test state, a PRIM of type 2
 * (line strip) and one coloured vertex per visible point.
 */
void scisTestDrawLineStrip(void) {
    XglCamera *camera;
    ColourWords colour;
    DoublewordAlignedVector4 pointA;
    DoublewordAlignedVector4 pointB;
    ScreenVector4 xyz;
    Vector4 cull;
    Vector4 startPoints[64];
    Vector4 screenPoints[64];
    Vector4 visiblePoints[128];
    QueueRecord *queueStart;
    QueueRecord *queueRecord;
    int visibleCount;
    int i;
    int shade;
    float *yCoord;
    float *zCoord;
    float clipW;
    int pointCount;
    int clipped;
    float *zCursor;

    /* The two start vectors, read as plain (writable-typed) data: a const view reorders their loads. */
    extern DoublewordAlignedVector4 scisTestStartA;
    extern DoublewordAlignedVector4 scisTestStartB;

    visibleCount = 0;
    colour = *(const ColourWords *) scisTestColourWords;
    pointA = scisTestStartA;
    pointB = scisTestStartB;
    camera = xglStudioSelectGetActiveCamera(0);

    pointCount = 0;
    for (i = 0; i < 2; i++) {
        pointA.x = 0.0f;
        pointA.z = (float) i * 0.5f;
        pointB.x = 0.5f;
        pointB.z = (float) i * 0.5f;
        startPoints[pointCount] = pointA;
        pointCount++;
        startPoints[pointCount] = pointB;
        pointCount++;
    }

    for (i = 0; i < pointCount; i++) {
        xglCurMatrixSet(camera->volume[0].viewMatrix);
        xglCurApplyVector(&pointA, &startPoints[i]);
        clipW = pointA.w;
        pointA.x = pointA.x / clipW;
        pointA.y = pointA.y / clipW;
        pointA.z = pointA.z / clipW;
        pointA.w = clipW / clipW;
        pointA.x = pointA.x * camera->screen.screenScale.x;
        pointA.y = pointA.y * camera->screen.screenScale.y;
        screenPoints[i] = pointA;
    }

    i = 0;
    if (pointCount != 0) {
        zCursor = &screenPoints[0].z;
        do {
            clipped = 0;
            if (*zCursor < 0.0f) {
                clipped = 1;
            }
            if (!clipped) {
                visiblePoints[visibleCount] = screenPoints[i];
                visibleCount++;
            }
            zCursor += 4;
        } while (++i < pointCount);
    }

    nmlPacketGsInit();
    queueStart = queueRecord = queueBegin();
    queueRecord->value = GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 2);
    queueRecord->reg = GS_TEST_1;
    queueRecord++;
    queueRecord->value = GS_SET_PRIM(2, 0, 0, 0, 0, 0, 0, 0, 0);
    queueRecord->reg = GS_PRIM;
    queueRecord++;

    for (i = 0; i < visibleCount; i++) {
        float *zBase = &visiblePoints[0].y;

        shade = (int) ((float) i * 30.0f);
        colour.rg.i[0] = shade;
        colour.rg.i[1] = shade;
        (&visiblePoints[i])->x += camera->screen.screenOffset.x;
        yCoord = &visiblePoints[i].y;
        *yCoord += camera->screen.screenOffset.y;
        /* kept: the z lane is reached by the stride-4 walk from word 1 (the direct &visiblePoints[i].z is NOTSTRICT). */
        zCoord = &zBase[i * 4 + 1];
        *zCoord *= camera->screen.screenScale.z;
        *zCoord += camera->screen.screenOffset.z;
        gsVertexFixed(&xyz, &visiblePoints[i]);
        queueRecord->value = GS_SET_RGBAQ(colour.rg.i[0], colour.rg.i[1], colour.blue.i, colour.alpha, 0x3F800000);
        queueRecord->reg = GS_RGBAQ;
        queueRecord++;
        queueRecord->value = GS_SET_XYZ(xyz.x, xyz.y, xyz.z);
        queueRecord->reg = GS_XYZF2;
        queueRecord++;
    }

    queueCommit(queueRecord, queueStart);
}

void scisTestDrawLineStrip(void);

enum ScisTestPath {
    PATH_MDL,
    PATH_TEX,
    PATH_XHR,
    PATH_XAP,
    PATH_COUNT
};

typedef struct ScisTestPathTable {
    const char *file[2][PATH_COUNT];
} ScisTestPathTable;

extern const ScisTestPathTable scisTestActorPathTable;
extern PadRecord PadData[2];
XenoActor *XenoActorAlloc(void);
int XenoActorRebuildBuffers(XenoActor *actor);
void XenoActorDoit(void);
void XenoActorDisp(void);
void XenoActorPoolInitDefault(void);
void XenoActorReleaseAll(void);
void XenoActorSetHoldFlag(void);
void XenoActorClearHoldFlag(void);
void XenoActorRequestLocalBlend(XenoActor *actor);
void XenoActorSetBlendFrames(XenoActor *actor, float value);
void XenoActorSetMode(XenoActor *actor, u32 mode);
void xglStudioReset(void);
void xglStudioMainCameraInit(void);
void xglCameraSetPadPort(XglCamera *camera, int port);
void xglRenderClearFrame(void);
void xglSleep(void);
u32 xglSRand(void);
void setCurrentStudio(s32 studio_index);
void studioCameraAt(XglCamera **camera, int index);
void pxySetFieldMode(int enabled);
int testLoadFile(int *loadAddr, const char *path);

/* SCIS test data: the colour and start vectors read by scisTestDrawLineStrip and the path table of scisTestRun. */
const u32 scisTestColourWords[4] = { 0x80, 0x80, 0x80, 0x80 };

const float scisTestStartA[4] = { 0.0f, 1.0f, 0.0f, 1.0f };

const float scisTestStartB[4] = { 0.0f, 1.0f, 0.0f, 1.0f };

const char gScisTestJrModelPath[48] = "host0:/home/xeno/work/iwase/EP3/C3jr00.pxy";

const char gScisTestJrTexturePath[48] = "host0:/home/xeno/work/iwase/EP3/C3jr00.txy";

const char gScisTestJrHeaderPath[48] = "host0:/home/xeno/work/iwase/EP3/C3jr00.xhr";

const char gScisTestJrModePath[48] = "host0:/home/xeno/work/iwase/EP3/C3jr00.xap";

const char gScisTestZiggyModelPath[48] = "host0:/home/xeno/work/iwase/EP3/C3ziggy00.pxy";

const char gScisTestZiggyTexturePath[48] = "host0:/home/xeno/work/iwase/EP3/C3ziggy00.txy";

const char gScisTestZiggyHeaderPath[48] = "host0:/home/xeno/work/iwase/EP3/C3ziggy00.xhr";

const ScisTestPathTable scisTestActorPathTable = {
    {
        { gScisTestJrModelPath, gScisTestJrTexturePath, gScisTestJrHeaderPath, gScisTestJrModePath },
        { gScisTestZiggyModelPath, gScisTestZiggyTexturePath, gScisTestZiggyHeaderPath, gScisTestJrModePath },
    },
};

/* SCIS test scene: loads the map and the two actor sets of actorPathTable, places the actors, then runs the per-frame
 * control loop until the pad holds 0x0100 with 0x0800 pressed (heldAndPressed, low and high halfword). */
void scisTestRun(void) {
    ScisTestPathTable actorPathTable;
    int loadCursor;
    XglCamera *camera;
    XenoActor *mapActor;
    XenoActor *actors[2];
    u32 i;
    int holdMode;

    loadCursor = 0xE00000;
    actorPathTable = scisTestActorPathTable;
    holdMode = 0;
    XenoActorPoolInitDefault();
    xglStudioReset();
    setCurrentStudio(0);
    xglStudioMainCameraInit();
    camera = ((XglCamera * (*) (int camera_index)) xglStudioGetCamera2)(0);
    camera->cameraState = 2;
    xglCameraSetPadPort(camera, 0);

    mapActor = XenoActorAlloc();
    if (mapActor == 0) {
        assertFailed("pMap", "ScisTest.euc.c", 150);
    }
    mapActor->rsrc[XAct_Rsrc_MDL] = testLoadFile(&loadCursor, "host0:/home/xeno/work/iwase/E2_MOM04_EVA.pxy");
    mapActor->rsrc[XAct_Rsrc_TEX] = testLoadFile(&loadCursor, "host0:/home/xeno/work/iwase/E2_MOM04_EVA.txy");
    if (mapActor->rsrc[XAct_Rsrc_MDL] == 0) {
        assertFailed("pMap->rsrc[XAct_Rsrc_MDL]", "ScisTest.euc.c", 153);
    }
    if (mapActor->rsrc[XAct_Rsrc_TEX] == 0) {
        assertFailed("pMap->rsrc[XAct_Rsrc_TEX]", "ScisTest.euc.c", 154);
    }

    for (i = 0; i < 2; i++) {
        actors[i] = XenoActorAlloc();
        actors[i]->rsrc[XAct_Rsrc_MDL] = testLoadFile(&loadCursor, actorPathTable.file[i][PATH_MDL]);
        actors[i]->rsrc[XAct_Rsrc_TEX] = testLoadFile(&loadCursor, actorPathTable.file[i][PATH_TEX]);
        actors[i]->rsrc[XAct_Rsrc_XHR] = testLoadFile(&loadCursor, actorPathTable.file[i][PATH_XHR]);
        actors[i]->rsrc[XAct_Rsrc_XAP] = testLoadFile(&loadCursor, actorPathTable.file[i][PATH_XAP]);
        if (actors[i]->rsrc[XAct_Rsrc_MDL] == 0) {
            assertFailed("pAct[i]->rsrc[XAct_Rsrc_MDL] != NULL", "ScisTest.euc.c", 165);
        }
        if (actors[i]->rsrc[XAct_Rsrc_TEX] == 0) {
            assertFailed("pAct[i]->rsrc[XAct_Rsrc_TEX] != NULL", "ScisTest.euc.c", 166);
        }
        if (actors[i]->rsrc[XAct_Rsrc_XHR] == 0) {
            assertFailed("pAct[i]->rsrc[XAct_Rsrc_XHR] != NULL", "ScisTest.euc.c", 167);
        }
        if (actors[i]->rsrc[XAct_Rsrc_XAP] == 0) {
            assertFailed("pAct[i]->rsrc[XAct_Rsrc_XAP] != NULL", "ScisTest.euc.c", 168);
        }
        ((DoublewordVector4 *) &actors[i]->position)->vector.x += (float) i;
        ((DoublewordVector4 *) &actors[i]->position)->vector.z -= 1.0f;
        XenoActorRebuildBuffers(actors[i]);
    }

    if ((PadData[0].heldAndPressed & (0x0100 | (0x0800 << 16))) != (0x0100 | (0x0800 << 16))) {
        do {
            studioCameraAt(&camera, 0);
            pxySetFieldMode(1);
            if (PadData[0].repeated & 0x10) {
                OffsetTable *xapModeTable = actors[0]->rsrc[XAct_Rsrc_XAP];
                XenoActorSetBlendFrames(actors[0], 10.0f);
                XenoActorRequestLocalBlend(actors[0]);
                XenoActorSetMode(actors[0], xglSRand() % xapModeTable->count);
            }
            if (PadData[0].repeated & 0x40) {
                OffsetTable *xapModeTable = actors[1]->rsrc[XAct_Rsrc_XAP];
                XenoActorSetBlendFrames(actors[1], 20.0f);
                XenoActorRequestLocalBlend(actors[1]);
                XenoActorSetMode(actors[1], xglSRand() % xapModeTable->count);
            }
            scisTestDrawLineStrip();
            if (PadData[0].pressed & 0x1000) {
                holdMode = holdMode != 1;
            }
            if (PadData[0].repeated & 0x4000) {
                holdMode = 2;
            }
            if (holdMode != 1) {
                XenoActorDoit();
            }
            if (holdMode == 1) {
                XenoActorSetHoldFlag();
            } else {
                XenoActorClearHoldFlag();
            }
            if (holdMode == 2) {
                holdMode = 1;
            }
            XenoActorDisp();
            xglSleep();
        } while ((PadData[0].heldAndPressed & (0x0100 | (0x0800 << 16))) != (0x0100 | (0x0800 << 16)));
    }
    XenoActorReleaseAll();
    xglRenderClearFrame();
}

const unsigned char gTiWaterDebugLabelIntValFour[16] = { 0x0d, 0x02, 0x49, 0x6e, 0x74, 0x56, 0x61, 0x6c, 0x34, 0x20, 0x20, 0x20, 0x25, 0x66, 0x00, 0x00 };

const unsigned char gTiWaterDebugLabelIntValThree[16] = { 0x0d, 0x02, 0x49, 0x6e, 0x74, 0x56, 0x61, 0x6c, 0x33, 0x20, 0x20, 0x20, 0x25, 0x66, 0x00, 0x00 };

const unsigned char gTiWaterDebugLabelIntValTwo[16] = { 0x0d, 0x02, 0x49, 0x6e, 0x74, 0x56, 0x61, 0x6c, 0x32, 0x20, 0x20, 0x20, 0x25, 0x66, 0x00, 0x00 };

const unsigned char gTiWaterDebugLabelIntValOne[16] = { 0x0d, 0x02, 0x49, 0x6e, 0x74, 0x56, 0x61, 0x6c, 0x31, 0x20, 0x20, 0x20, 0x25, 0x66, 0x00, 0x00 };

const unsigned char gTiWaterDebugLabelDecrease[16] = { 0x0d, 0x02, 0x44, 0x65, 0x63, 0x72, 0x65, 0x61, 0x73, 0x65, 0x20, 0x20, 0x25, 0x66, 0x00, 0x00 };

const unsigned char gTiWaterDebugLabelBlur[16] = { 0x0d, 0x02, 0x42, 0x6c, 0x75, 0x72, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x25, 0x66, 0x00, 0x00 };

const unsigned char gTiWaterDebugLabelFbp[16] = { 0x0d, 0x02, 0x46, 0x42, 0x50, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x25, 0x66, 0x00, 0x00 };

const unsigned char gTiWaterDebugLabelAlpha[16] = { 0x0d, 0x02, 0x41, 0x6c, 0x70, 0x68, 0x61, 0x20, 0x20, 0x20, 0x20, 0x20, 0x25, 0x66, 0x00, 0x00 };

const unsigned char gTiWaterDebugLabelAlphaType[16] = { 0x0d, 0x02, 0x41, 0x6c, 0x70, 0x68, 0x61, 0x54, 0x79, 0x70, 0x65, 0x20, 0x25, 0x66, 0x00, 0x00 };

const unsigned char gTiWaterDebugLabelCy[16] = { 0x0d, 0x02, 0x63, 0x79, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x25, 0x66, 0x00, 0x00 };

const unsigned char gTiWaterDebugLabelCx[16] = { 0x0d, 0x02, 0x63, 0x78, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x25, 0x66, 0x00, 0x00 };

const unsigned char gTiWaterDebugLabelEffectNum[16] = { 0x0d, 0x02, 0x45, 0x66, 0x66, 0x65, 0x63, 0x74, 0x4e, 0x75, 0x6d, 0x20, 0x25, 0x66, 0x00, 0x00 };
