#include "common.h"
#include "shared.h"

#include "main/xgl_2.h"
#include "main/xenoActor.h"
#include "main/TiXacAnimCurve.h"
#include "quadword.h"

/* GIFtag EOP bit (bit 15 of the NLOOP/EOP word). */
#define GIF_TAG_EOP 0x8000
/* GIFtag REGS values (one nibble per register) of the packets game code builds: RGBAQ/ST/XYZ2
 * as in the TiDrawJoint tags, RGBAQ + four XYZ2 and RGBAQ + four ST/XYZ2 pairs as in the shadows. */
#define GIF_REGS_RGBAQ_ST_XYZ2 0x521

void tiDrawJointScreenPoints(unsigned int pointCount, const Vector4 *inputPoints, ScreenVector4 *screenPoints);
void tiDrawJointTransformPoints(unsigned int pointCount, Matrix4 matrix, const Vector4 *inputPoints, Vector4 *outputPoints);
void xglVectorMulMat(Vector4 *destination, Matrix4 matrix, const Vector4 *vector);
void xglMatrixStackLoad(Matrix4 matrix);
void xglMatrixStackPush(void);
void xglMatrixStackPop(u32 value);
void xglMatrixStackRTPS(ScreenVector4 *destination, const Vector4 *point, Vector4 *screenScale, Vector4 *screenOffset);
void XrgQuaternionToMatrix(Matrix4 matrix, const Vector4 *quaternion);
int XrgQuaternionFromVectors(Vector4 *destination, const Vector4 *left, const Vector4 *right);
struct XglCamera;
struct XglCamera *xglStudioGetActiveCamera(void);
void xglMatrixMul(Matrix4 destination, Matrix4 left, Matrix4 right);
void xglMatrixStackUnit(void);
void *xglPacketGetCurrent(void);
void sceVif1PkCnt(void *packet, unsigned int count);
void sceVif1PkOpenDirectHLCode(void *packet, unsigned int count);
void sceVif1PkCloseDirectHLCode(void *packet);
void gifStateReset(void);
void gifStateAddReg(int gifAddress, u64 gifData);
void gifStateFlush(void);
extern u16 gRenderDisplayBufferBase[];
extern const char gTiDrawJointPGlobalMatText[16];
extern unsigned int gTiDrawJointJointColors[8];
extern unsigned int gTiDrawJointDynamicColors[8];

/* The point extent and point value the draw loops read (the globals object at 0xABA3C0). */
typedef struct TiDrawJointGlobals {
    unsigned char unmodeled_0000[0xFA0];
    float pointExtent; /* +0xFA0 */
    float pointValue;  /* +0xFA4 */
} TiDrawJointGlobals;
extern TiDrawJointGlobals gTiDrawJointGlobals;

/* Four-word GIF tag quadword written to the scratchpad packet. */
typedef struct TiDrawJointGifTag {
    unsigned int nloop_eop;       /* NLOOP (bits 0-14) and EOP (bit 15) */
    unsigned int nreg_flg_prim;   /* NREG (28-31), FLG (26-27), PRE (14) and PRIM (15-25) */
    unsigned int regs_lo;         /* register list, one nibble per register */
    unsigned int regs_hi;
} TiDrawJointGifTag;

/* Per-joint GIF tag state: each field is one bit group of the tag. */
typedef struct TiDrawJointGifState {
    unsigned char eop;            /* +0x00 */
    unsigned char unmodeled_01[0x3];
    int nloop;                    /* +0x04 */
    unsigned char nreg;           /* +0x08 */
    unsigned char flg;            /* +0x09 */
    unsigned char pre;            /* +0x0A */
    unsigned char prim_type;      /* +0x0B */
    unsigned char prim_iip;       /* +0x0C */
    unsigned char prim_tme;       /* +0x0D */
    unsigned char prim_fge;       /* +0x0E */
    unsigned char prim_abe;       /* +0x0F */
    unsigned char prim_aa1;       /* +0x10 */
    unsigned char prim_ctxt;      /* +0x11 */
    unsigned char prim_fix;       /* +0x12 */
} TiDrawJointGifState;





/* Points of the 16-point mesh after orientation (filled by tiDrawJointOrientMesh). */
static Vector4 tiDrawJointMeshPoints[16];
/* Base of the 16-point mesh, before orientation. */
extern Vector4 tiDrawJointMeshBase[16];
extern Vector4 tiDrawJointRefAxis[1];

/* Empty placeholder; its X2 homolog in TiDrawCollision.c is empty too. */
void tiDrawCollisionDummy(void)
{
}

/* Writes the GIF tag header for state into the packet: REGS is RGBAQ, ST, XYZ2. */
void tiDrawJointSetGifTag(TiDrawJointGifTag *tag, const TiDrawJointGifState *gifState)
{
    unsigned int nreg_prim;
    unsigned int pre_flg;

    tag->nloop_eop = gifState->eop != 0 ? gifState->nloop | GIF_TAG_EOP : gifState->nloop;
    nreg_prim = (gifState->nreg << 28)
        | ((gifState->prim_type | (gifState->prim_iip << 3) | (gifState->prim_tme << 4) | (gifState->prim_fge << 5)
           | (gifState->prim_abe << 6) | (gifState->prim_aa1 << 7) | (gifState->prim_ctxt << 9) | (gifState->prim_fix << 10)) << 15);
    pre_flg = (gifState->pre << 14) | (gifState->flg << 26);
    tag->regs_lo = GIF_REGS_RGBAQ_ST_XYZ2;
    tag->regs_hi = 0;
    tag->nreg_flg_prim = nreg_prim | pre_flg;
}

/* Transforms count points through the active camera's view matrix and screen (RTPS). */
void tiDrawJointScreenPoints(unsigned int pointCount, const Vector4 *inputPoints, ScreenVector4 *screenPoints)
{
    XglCamera *camera;
    const Vector4 *pointCursor;

    pointCursor = inputPoints;
    xglMatrixStackPush();
    camera = xglStudioGetActiveCamera();
    xglMatrixStackLoad(camera->volume[0].viewMatrix);
    while (pointCount != 0) {
        xglMatrixStackRTPS(screenPoints, pointCursor, &camera->screen.screenScale, &camera->screen.screenOffset);
        pointCursor += 1;
        screenPoints += 1;
        pointCount -= 1;
    }
    xglMatrixStackPop(1);
}

/* Transforms count points by matrix into destination; each result gets w = 1. */
void tiDrawJointTransformPoints(unsigned int pointCount, Matrix4 matrix, const Vector4 *inputPoints,
                   Vector4 *outputPoints)
{
    unsigned int pointIndex;

    pointIndex = 0;
    if (pointCount != 0) {
        do {
            xglVectorMulMat(outputPoints, matrix, inputPoints);
            outputPoints->w = 1.0f;
            pointIndex += 1;
            inputPoints += 1;
            outputPoints += 1;
        } while (pointIndex < pointCount);
    }
}

void assertFailed(const char *message, const char *file, int line);
extern const char tiDrawJointAssertFile[];

/* Packs count points for the VIF1 direct packet: both pointers are asserted (lines 86 and 87). The original body
 * leaves no store or call after the asserts, so only the index loop over count remains in the object. */
void tiDrawJointPackPoints(unsigned int pointCount, const Vector4 *inputPoints, const unsigned int *colour, int unused_flag)
{
    unsigned int pointIndex;

    if (inputPoints == 0) {
        assertFailed("pSrc", tiDrawJointAssertFile, 86);
    }
    if (colour == 0) {
        assertFailed("pCol", tiDrawJointAssertFile, 87);
    }
    pointIndex = 0;
    if (pointCount != 0) {
        do {
            pointIndex += 2;
        } while (pointIndex < pointCount);
    }
}

extern Vector4 tiDrawJointAxisXPoints[2];
extern Vector4 tiDrawJointAxisYPoints[2];
extern Vector4 tiDrawJointAxisZPoints[2];
extern unsigned int tiDrawJointAxisXColour[4];
extern unsigned int tiDrawJointAxisYColour[4];
extern unsigned int tiDrawJointAxisZColour[4];

/* Draws the three axis stages (matrix asserted at line 121): each transforms two points through matrix, screens
 * them and packs them with its colour block. value is written into point 1 of each stage first. */
void tiDrawJointDrawAxes(Matrix4 matrix, float axisScale)
{
    ScreenVector4 screenPoints[2];
    Vector4 localPoints[2];

    if (matrix == 0) {
        assertFailed("pTransMat", tiDrawJointAssertFile, 121);
    }
    tiDrawJointAxisXPoints[1].x = axisScale;
    tiDrawJointAxisYPoints[1].y = axisScale;
    tiDrawJointAxisZPoints[1].z = axisScale;
    tiDrawJointTransformPoints(2, matrix, tiDrawJointAxisXPoints, localPoints);
    tiDrawJointScreenPoints(2, localPoints, screenPoints);
    tiDrawJointPackPoints(2, localPoints, tiDrawJointAxisXColour, 1);
    tiDrawJointTransformPoints(2, matrix, tiDrawJointAxisYPoints, localPoints);
    tiDrawJointScreenPoints(2, localPoints, screenPoints);
    tiDrawJointPackPoints(2, localPoints, tiDrawJointAxisYColour, 1);
    tiDrawJointTransformPoints(2, matrix, tiDrawJointAxisZPoints, localPoints);
    tiDrawJointScreenPoints(2, localPoints, screenPoints);
    tiDrawJointPackPoints(2, localPoints, tiDrawJointAxisZColour, 1);
}

/* Transformed and screened copies of the mesh, filled by tiDrawJointDrawMesh. */
static Vector4 tiDrawJointMeshTransformed[16];
static ScreenVector4 tiDrawJointMeshScreen[16];

/* Draws the 16-point mesh tiDrawJointMeshPoints through currentMatrix (asserted at line 146). Its points are
 * transformed into tiDrawJointMeshTransformed, screened into tiDrawJointMeshScreen, then packed with colour and flag 0. */
void tiDrawJointDrawMesh(Matrix4 currentMatrix, const unsigned int *colour)
{
    if (currentMatrix == 0) {
        assertFailed("pCurrMat", tiDrawJointAssertFile, 146);
    }
    tiDrawJointTransformPoints(16, currentMatrix, tiDrawJointMeshPoints, tiDrawJointMeshTransformed);
    tiDrawJointScreenPoints(16, tiDrawJointMeshTransformed, tiDrawJointMeshScreen);
    tiDrawJointPackPoints(16, tiDrawJointMeshTransformed, colour, 0);
}

/* Normalises the axis into a Vector4 with w = 1, records its length in four table points, then
 * transforms the table: negated when XrgQuaternionFromVectors returns 0, else through the quaternion matrix. */
void tiDrawJointOrientMesh(const float *axis)
{
    Vector4 normal;
    Vector4 quaternion;
    Matrix4 matrix;
    float length;
    float inverseLength;
    unsigned int meshIndex;

    length = __builtin_sqrtf(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]);
    if (length != 1.0f) {
        if (length == 0.0f) {
            length = 1.0e-7f;
        }
        inverseLength = 1.0f / length;
        normal.x = axis[0] * inverseLength;
        normal.y = axis[1] * inverseLength;
        normal.z = axis[2] * inverseLength;
    } else {
        normal.x = axis[0];
        normal.y = axis[1];
        normal.z = axis[2];
    }
    normal.w = 1.0f;
    tiDrawJointMeshBase[9].x = length;
    tiDrawJointMeshBase[11].x = length;
    tiDrawJointMeshBase[13].x = length;
    tiDrawJointMeshBase[15].x = length;
    if (XrgQuaternionFromVectors(&quaternion, tiDrawJointRefAxis, &normal) == 0) {
        for (meshIndex = 0; meshIndex < 16; meshIndex += 1) {
            tiDrawJointMeshPoints[meshIndex].x = -tiDrawJointMeshBase[meshIndex].x;
            tiDrawJointMeshPoints[meshIndex].y = -tiDrawJointMeshBase[meshIndex].y;
            tiDrawJointMeshPoints[meshIndex].z = -tiDrawJointMeshBase[meshIndex].z;
            tiDrawJointMeshPoints[meshIndex].w = 1.0f;
        }
    } else {
        XrgQuaternionToMatrix(matrix, &quaternion);
        for (meshIndex = 0; meshIndex < 16; meshIndex += 1) {
            xglVectorMulMat(&tiDrawJointMeshPoints[meshIndex], matrix, &tiDrawJointMeshBase[meshIndex]);
        }
    }
}

/* The hierarchy data of the actor (pHrcData, +0x630), read through the actor at each use. */
static inline TiHrcData *tiDrawJointHrc(XenoActor *actor) {
    /* kept: pHrcData is struct XenoHrc * (include/main/xenoActor.h); TiHrcData is the view of it. */
    return (TiHrcData *) actor->pHrcData;
}

/* Byte offset from a base: the hierarchy's table offsets are bytes from the hierarchy data. */
#define TI_DRAW_JOINT_BYTES_AT(base, offset) ((char *) (base) + (offset))

/* Draws one actor's hierarchy: the root locator's axes, then every joint, second joint, third joint, skip, dynamics
 * node and static locator as a mesh, with its axes when gTiDrawJointGlobals.pointValue is set. The point table is first rebuilt
 * from pointExtent. */
void tiDrawJointDrawActor(XenoActor *actor, float (*pGlobalMat)[4][4], float (*currentMatrix)[4][4]) {
    float jointMatrix[4][4];
    TiHrcData *hrcData;
    TiHrcLocator *locators;
    TiHrcJoint *joints;
    TiHrcJoint *secondJoints;
    TiHrcJoint *thirdJoints;
    TiHrcSkip *skips;
    TiHrcDynamics *dynamicNodes;
    TiHrcLocator *staticLocators;
    void *packet;
    unsigned int drawCount;
    unsigned int i;
    char *collisionEntries;
    unsigned int collisionStride;

    hrcData = (TiHrcData *) actor->pHrcData;
    locators = hrcData->locators;
    joints = (TiHrcJoint *) &hrcData->locators[1];
    secondJoints = (TiHrcJoint *) TI_DRAW_JOINT_BYTES_AT(hrcData, hrcData->joint2Offset);
    thirdJoints = (TiHrcJoint *) TI_DRAW_JOINT_BYTES_AT(hrcData, hrcData->joint3Offset);
    skips = (TiHrcSkip *) TI_DRAW_JOINT_BYTES_AT(hrcData, hrcData->skipOffset);
    dynamicNodes = (TiHrcDynamics *) TI_DRAW_JOINT_BYTES_AT(hrcData, hrcData->dynamicsOffset);
    staticLocators = (TiHrcLocator *) TI_DRAW_JOINT_BYTES_AT(hrcData, hrcData->staticOffset);
    if (pGlobalMat == 0) {
        assertFailed(gTiDrawJointPGlobalMatText, tiDrawJointAssertFile, 245);
    }
    drawCount = 0;
    /* The box corners of the 16-point mesh, set from the point extent. */
    tiDrawJointMeshBase[1].x = gTiDrawJointGlobals.pointExtent;
    tiDrawJointMeshBase[1].y = gTiDrawJointGlobals.pointExtent;
    tiDrawJointMeshBase[3].x = gTiDrawJointGlobals.pointExtent;
    tiDrawJointMeshBase[3].y = -gTiDrawJointGlobals.pointExtent;
    tiDrawJointMeshBase[5].x = gTiDrawJointGlobals.pointExtent;
    tiDrawJointMeshBase[5].z = gTiDrawJointGlobals.pointExtent;
    tiDrawJointMeshBase[7].x = gTiDrawJointGlobals.pointExtent;
    tiDrawJointMeshBase[7].z = -gTiDrawJointGlobals.pointExtent;
    tiDrawJointMeshBase[8].x = gTiDrawJointGlobals.pointExtent;
    tiDrawJointMeshBase[8].y = gTiDrawJointGlobals.pointExtent;
    tiDrawJointMeshBase[10].x = gTiDrawJointGlobals.pointExtent;
    tiDrawJointMeshBase[10].y = -gTiDrawJointGlobals.pointExtent;
    tiDrawJointMeshBase[12].x = gTiDrawJointGlobals.pointExtent;
    tiDrawJointMeshBase[12].z = gTiDrawJointGlobals.pointExtent;
    tiDrawJointMeshBase[14].x = gTiDrawJointGlobals.pointExtent;
    tiDrawJointMeshBase[14].z = -gTiDrawJointGlobals.pointExtent;
    /* The GS setup packet: TEXFLUSH (0x3F), TEST_1 (0x47), FRAME_1 (0x4C) and ZBUF_1 (0x4E) through the GIF. */
    xglMatrixStackUnit();
    packet = xglPacketGetCurrent();
    sceVif1PkCnt(packet, 0);
    sceVif1PkOpenDirectHLCode(packet, 0);
    gifStateReset();
    gifStateAddReg(63, 0);
    gifStateAddReg(78, 0x31000000);
    gifStateAddReg(71, 0x30000);
    gifStateAddReg(76, gRenderDisplayBufferBase[0] | 0x80000);
    gifStateFlush();
    sceVif1PkCloseDirectHLCode(packet);

    /* Root locator: its axes only. */
    for (i = 0; i < 1; i++) {
        if (locators[i].parent >= 0) {
            xglMatrixMul(jointMatrix, *currentMatrix, pGlobalMat[locators[i].parent]);
        } else {
            QuadwordCopyMatrix(jointMatrix, currentMatrix);
        }
        if (gTiDrawJointGlobals.pointValue != 0.0f) {
            xglMatrixMul(jointMatrix, *currentMatrix, pGlobalMat[drawCount++]);
            tiDrawJointDrawAxes(jointMatrix, gTiDrawJointGlobals.pointValue);
        }
    }

    for (i = 0; i < tiDrawJointHrc(actor)->jointCount - 1; i += 1) {
        if (joints[i].parent >= 0) {
            tiDrawJointOrientMesh(joints[i].translationDefault);
            xglMatrixMul(jointMatrix, *currentMatrix, pGlobalMat[joints[i].parent]);
            tiDrawJointDrawMesh(jointMatrix, gTiDrawJointJointColors);
            if (gTiDrawJointGlobals.pointValue != 0.0f) {
                xglMatrixMul(jointMatrix, *currentMatrix, pGlobalMat[drawCount++]);
                tiDrawJointDrawAxes(jointMatrix, gTiDrawJointGlobals.pointValue);
            }
        }
    }

    if (tiDrawJointHrc(actor)->joint2Offset != 0) {
        i = 0;
        if (tiDrawJointHrc(actor)->joint2Count != 0) {
            do {
                if (secondJoints[i].parent >= 0) {
                    tiDrawJointOrientMesh(secondJoints[i].translationDefault);
                    xglMatrixMul(jointMatrix, *currentMatrix, pGlobalMat[secondJoints[i].parent]);
                    tiDrawJointDrawMesh(jointMatrix, gTiDrawJointJointColors);
                    if (gTiDrawJointGlobals.pointValue != 0.0f) {
                        xglMatrixMul(jointMatrix, *currentMatrix, pGlobalMat[drawCount++]);
                        tiDrawJointDrawAxes(jointMatrix, gTiDrawJointGlobals.pointValue);
                    }
                }
                i += 1;
            } while (i < tiDrawJointHrc(actor)->joint2Count);
        }
    }

    if (tiDrawJointHrc(actor)->joint3Offset != 0) {
        i = 0;
        if (tiDrawJointHrc(actor)->joint3Count != 0) {
            do {
                if (thirdJoints[i].parent >= 0) {
                    tiDrawJointOrientMesh(thirdJoints[i].translationDefault);
                    xglMatrixMul(jointMatrix, *currentMatrix, pGlobalMat[thirdJoints[i].parent]);
                    tiDrawJointDrawMesh(jointMatrix, gTiDrawJointJointColors);
                    if (gTiDrawJointGlobals.pointValue != 0.0f) {
                        xglMatrixMul(jointMatrix, *currentMatrix, pGlobalMat[drawCount++]);
                        tiDrawJointDrawAxes(jointMatrix, gTiDrawJointGlobals.pointValue);
                    }
                }
                i += 1;
            } while (i < tiDrawJointHrc(actor)->joint3Count);
        }
    }

    if (tiDrawJointHrc(actor)->skipOffset != 0) {
        i = 0;
        if (tiDrawJointHrc(actor)->skipCount != 0) {
            do {
                if (skips[i].parent >= 0) {
                    tiDrawJointOrientMesh(skips[i].translationDefault);
                    xglMatrixMul(jointMatrix, *currentMatrix, pGlobalMat[skips[i].parent]);
                    tiDrawJointDrawMesh(jointMatrix, gTiDrawJointJointColors);
                    if (gTiDrawJointGlobals.pointValue != 0.0f) {
                        xglMatrixMul(jointMatrix, *currentMatrix, pGlobalMat[drawCount++]);
                        tiDrawJointDrawAxes(jointMatrix, gTiDrawJointGlobals.pointValue);
                    }
                }
                i += 1;
            } while (i < tiDrawJointHrc(actor)->skipCount);
        }
    }

    i = 0;
    if (tiDrawJointHrc(actor)->dynamicsCount != 0) {
        do {
            collisionStride = (dynamicNodes->sphereCount + dynamicNodes->matrixCount + dynamicNodes->capsuleCount) << 4;
            if (dynamicNodes->parent >= 0) {
                tiDrawJointOrientMesh(&dynamicNodes->translationDefault.x);
                xglMatrixMul(jointMatrix, *currentMatrix, pGlobalMat[dynamicNodes->parent]);
                tiDrawJointDrawMesh(jointMatrix, gTiDrawJointDynamicColors);
                if (gTiDrawJointGlobals.pointValue != 0.0f) {
                    xglMatrixMul(jointMatrix, *currentMatrix, pGlobalMat[drawCount++]);
                    tiDrawJointDrawAxes(jointMatrix, gTiDrawJointGlobals.pointValue);
                }
            }
            collisionEntries = (char *) (dynamicNodes + 1);
            dynamicNodes = (TiHrcDynamics *) (collisionEntries + collisionStride);
            i += 1;
        } while (i < tiDrawJointHrc(actor)->dynamicsCount);
    }

    if (tiDrawJointHrc(actor)->staticOffset != 0) {
        i = 0;
        if (tiDrawJointHrc(actor)->staticCount != 0) {
            do {
                if (staticLocators[i].parent >= 0) {
                    xglMatrixMul(jointMatrix, *currentMatrix, pGlobalMat[staticLocators[i].parent]);
                } else {
                    QuadwordCopyMatrix(jointMatrix, currentMatrix);
                }
                if (gTiDrawJointGlobals.pointValue != 0.0f) {
                    xglMatrixMul(jointMatrix, *currentMatrix, pGlobalMat[drawCount++]);
                    tiDrawJointDrawAxes(jointMatrix, gTiDrawJointGlobals.pointValue);
                }
                i += 1;
            } while (i < tiDrawJointHrc(actor)->staticCount);
        }
    }
}

/* .data: the axis and mesh tables, in address order. */
Vector4 tiDrawJointAxisXPoints[2] = {
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f }
};
unsigned int tiDrawJointAxisXColour[4] = {
    0xFF, 0, 0, 0xFF
};
Vector4 tiDrawJointAxisYPoints[2] = {
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f }
};
unsigned int tiDrawJointAxisYColour[4] = {
    0, 0xFF, 0, 0xFF
};
Vector4 tiDrawJointAxisZPoints[2] = {
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f }
};
unsigned int tiDrawJointAxisZColour[4] = {
    0, 0, 0xFF, 0xFF
};
Vector4 tiDrawJointMeshBase[16] = {
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, -0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, -0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, -0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, -0.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f }
};
Vector4 tiDrawJointRefAxis[1] = {
    { 1.0f, 0.0f, 0.0f, 1.0f }
};
unsigned int gTiDrawJointJointColors[8] = {
    0x60, 0x60, 0xAA, 0xFF, 0xCC, 0xAA, 0xFF, 0xFF
};
unsigned int gTiDrawJointDynamicColors[8] = {
    0xAA, 0x60, 0x60, 0xFF, 0xFF, 0xCC, 0xAA, 0xFF
};

/* .rodata: the assert file name and the pGlobalMat literal of tiDrawJointDrawActor. */
const char tiDrawJointAssertFile[24] = "TiDrawJoint.euc.c";
const char gTiDrawJointPGlobalMatText[16] = "pGlobalMat";
