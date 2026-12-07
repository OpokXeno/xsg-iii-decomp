#include "common.h"
#include "shared.h"
#include "quadword.h"
#include "main/TiDynamicsColl.h"
#include "main/TiMRPackage.h"
#include "main/sv_get_image_item.h"
#include "main/undulate.h"
#include "main/xenoActor.h"
#include "main/xgl_2.h"
#include "main/nml_model_set.h"
#include "main/TiMotionSolver.h"
#include "vu0_macro.h"
/* Row-major 4x4 float matrix. */
struct TiDrawJointState;
extern void tiDrawJointDrawLists(struct TiDrawJointState *state, float (*pGlobalMat)[4][4], float (*current)[4][4]);
XglCamera *xglStudioSelectGetActiveCamera(int index);
float xglPointLength(Vector4 *a, Vector4 *b);
extern float XenoActorFadeDistanceScale;
void tiMRPackageInit(TiMRPackage *pMRPackage);
void tiMRPackageSetAnimData(TiMRPackage *pMRPackage, TiOffsetEntry *entry);
void xglLightSetDefault(XglLightSet *lightSet);
struct RgHeap;
struct RgHeap *InstanceOfRgHeapById(unsigned int heapId);
void InitRgHeap(struct RgHeap *pHeap, void *pMemory, int size);
void RgHeapFree(void *pPtr, const char *pSourceFile, int line);
void assertFailed(const char *message, const char *file, int line);
void UnduParamInit(MapCollisionObject *object);
struct XenoActor;

void XenoActorInit(struct XenoActor *actor);
void XenoActorInitHeap(void *memory, int size);
int XenoActorGetPoolCount(void);
void XenoActorClearHoldFlag(void);
void XenoActorRelease(XenoActor *actor);
void XenoActorReleaseAll(void);
void XenoActorSetHoldFlag(void);

/* The motion package of an actor (field shadowB, +0x560; motionPack in the original asserts) as the TiMRPackage of main/TiMRPackage.h. Its state A (+0x570, stateFlags) and
 * state B (+0x5C0) are the TiMRState blocks at +0x10 and +0x60 of the package. */
#define XenoActorPackageB(a) ((TiMRPackage *)&(a)->motionPack)
#define XenoActorStateA(a) (&XenoActorPackageB(a)->bodyAnimBlend)
#define XenoActorStateB(a) (&XenoActorPackageB(a)->faceAnimBlend)
/* Slot index halfword at +0x4C8 (unmodeled_4c8): stored by the attach calls, read by XenoActorPushMatrix. */
#define XenoActorSlotIndex(a) (*(short *)(a)->attachSlotIndex)
/* The model pack of an actor (rsrc slot XAct_Rsrc_MDL). */
#define XenoActorModelPack(a) ((PxyModelHeader *)(a)->rsrc[XAct_Rsrc_MDL])
/* The offset table of rsrc slot `slot` (slots 4 and up hold the motion tables). */
#define XenoActorSlotTable(a, slot) (((OffsetTable **)&(a)->rsrc[4])[slot])
/* The local matrix at +0xB0 as an XenoMatrix. */
#define XenoActorLocalMatrix(a) ((XenoMatrix *)&(a)->localMatrix)
/* The aim vector at +0x590 (field colorIndex, which is not a colour index) read as a Vector4. */
#define XenoActorFocusVector(a) ((Vector4 *)(a)->aimVector)
/* The "pxy" tag of a model pack (PxyModelHeader.magic), read as a little-endian 24-bit word. */
#define XENO_PXY_TAG 0x797870

extern int XenoActorPoolCount;
extern XenoActor **XenoActorActiveTable;
extern const char gXenoActorExprPact[];
extern const char gXenoActorSourceFile[];
extern unsigned char xenoActorAssertExpr[];
extern int XenoActorHoldFlag;
extern int xenoActorHrcItemLabel[];
extern unsigned char xenoActorAssertExpr[8];
void *memset(void *dst, int value, unsigned int size);
void XenoActorInit(XenoActor *actor);

/* Scaffold .rodata strings of this TU; the names the asserts pass to assertFailed and the strings of the asm functions. */
const char gXenoActorSourceFile[16] = "xenoActor.euc.c";

const char gXenoActorAssertDynamicsNotNil[24] = "pAct->pDynamics != NIL";

const char gXenoActorAssertLocalMatNotNil[24] = "pAct->pLocalMat != NIL";

const char gXenoActorAssertGlobalMatNotNil[24] = "pAct->pGlobalMat != NIL";

const char gXenoActorAssertBlendMatNotNil[24] = "pAct->pBlendMat != NIL";

const char gXenoActorAssertPartsInfoNull[40] = "pAct->motionPack.pPartsInfo==NULL";

const char gXenoActorExprPact[8] = "pAct";

const char gXenoClusterTagErrorFormat[40] = "*** Cluster is not \"CLST\" %c%c%c%c\n";

const char gXenoActorExprBReleaseText[24] = "bRelease";

const char gXenoActorAssertHrcData[32] = "pAct->motionPack.pHrcData";

const char gXenoActorAssertMotionGlobalMat[32] = "pAct->motionPack.pGlobalMat";

const char gXenoActorAssertJointMatrixCount[80] = "pAct->motionPack.pHrcData->numTransform - 1 >= pPxyHead->nJointMatrix";

void *RgHeapAllocById(unsigned int heapId, unsigned int size, const char *pSourceFile, int line);

/* Allocates index * 0x40 bytes (one 4x4 float matrix per index) from RG heap 5, the actor matrix heap of XenoActorInitHeap. */
void *XenoActorAllocMatrixBlock(int matrixSetIndex) {
    return RgHeapAllocById(5, matrixSetIndex << 6, gXenoActorSourceFile, 35);
}

/* Frees a matrix block from XenoActorAllocMatrixBlock when it is not null. */
void XenoActorFreeMatrixBlock(void *matrixSetPtr) {
    if (matrixSetPtr != 0) {
        RgHeapFree(matrixSetPtr, gXenoActorSourceFile, 43);
    }
}

extern XenoActor *XenoActorPool;

/* Returns the pool record at index, or null when the index is outside the live pool. */
XenoActor *XenoActorPoolGet(int pooledActorIndex) {
    if (pooledActorIndex < 0 || pooledActorIndex >= XenoActorPoolCount) {
        return 0;
    }
    return &XenoActorPool[pooledActorIndex];
}

/* Pool record stride: 0x6D0 bytes (128 records fill 223232 bytes). */
/* Header of resource slot 0: only the offset of its extra block is read here. */
typedef struct XenoRsrcHeader {
    unsigned char unk_00[0xD0];
    int subPackOffset;
} XenoRsrcHeader;

#define XENO_ACTOR_POOL_STRIDE 0x6D0
/* Data-driven byte offset: the offset is read from a resource header at run time. */
#define BYTE_OFFSET(base, off) ((unsigned char *) (base) + (off))

extern unsigned char XenoActorHeapMemory[];
extern unsigned char XenoActorDefaultPool[];
void tiGlobalCollClearCounters(void);
void XenoActorSetFadeDistanceScale(float value);
void tiMRStateSetValue(TiMRState *motionState, float channelValue);
void tiMRPackageSetXstHeader(TiMRPackage *pMRPackage, int value);
/* Builds the actor transform on the matrix stack from its parent (or from itself), saves it in localMatrix and concatenates * the override matrix; a slot of 2 or more also multiplies by the parent's joint matrix and the pack's joint matrix. */
void XenoActorPushMatrix(XenoActor *actor);
void xglCurMatrixSet(void *matrix);
void xglCurApplyVector(Vector4 *in, Vector4 *out);
void xglCurSetTranslate(Vector4 *point);
void xglCurMatrixGet(void *matrix);
void tiDrawJointDrawAxes(void *matrix, float scale);
int strcmp(unsigned char *entry, const char *name);
void xglLightSetDefaults(void *block);
void tiWordClearBits(void *block, int mask);
void tiWordSetBits(void *block, int mask);

/* Sets the pool base and count, places the active table after the pool, initializes every record and clears the heap, the counters and the hold flag. */
unsigned char *XenoActorPoolInit(void *actorPoolMemory, int actorPoolCount) {
    void *actorPoolEnd;
    int i;
    XenoActor *pooledActor;
    XenoActor **activeSlot;

    actorPoolEnd = actorPoolMemory;
    XenoActorPoolCount = actorPoolCount;
    XenoActorPool = actorPoolEnd;
    actorPoolEnd += actorPoolCount * XENO_ACTOR_POOL_STRIDE;
    XenoActorActiveTable = actorPoolEnd;
    actorPoolEnd += actorPoolCount * 4;
    pooledActor = actorPoolMemory;
    for (i = 0; i < XenoActorPoolCount; i++) {
        XenoActorInit(pooledActor);
        pooledActor++;
    }
    if (XenoActorPoolCount > 0) {
        activeSlot = XenoActorActiveTable;
        i = XenoActorPoolCount;
        do {
            *activeSlot++ = 0;
        } while (--i);
    }
    XenoActorInitHeap(XenoActorHeapMemory, 0x40000);
    tiGlobalCollClearCounters();
    XenoActorClearHoldFlag();
    return actorPoolEnd;
}

/* Default pool init: clears the counters, sets the scale to 1.0 and initializes the pool at XenoActorDefaultPool with 128 records. */
unsigned char *XenoActorPoolInitDefault(void) {
    tiGlobalCollClearCounters();
    XenoActorSetFadeDistanceScale(1.0f);
    return XenoActorPoolInit(XenoActorDefaultPool, 128);
}

/* XenoActorInitHeap: initializes RG heap 5, the heap the actor matrices are allocated from, over the given memory block. */
void XenoActorInitHeap(void *memory, int heapSize) {
    InitRgHeap(InstanceOfRgHeapById(5), memory, heapSize);
}

/* Resets an actor record to its defaults: zeroes it, sets the unit scale, alpha and fade factors, the 0xFF block fills, the motion package, the light set and the collision block. */
void XenoActorInit(XenoActor *actor) {
    TiMRPackage *motionPackage = XenoActorPackageB(actor);

    if (actor == 0) {
        return;
    }
    memset(actor, 0, sizeof(XenoActor));
    actor->position.w = 1.0f;
    actor->unmodeled_0a0 = 0.2f;
    actor->vector60.w = 1.0f;
    actor->alpha = 1.0f;
    actor->cameraFalloff = 1.0f;
    actor->scale.w = 1.0f;
    actor->scale.z = 1.0f;
    actor->scale.y = 1.0f;
    actor->scale.x = 1.0f;
    actor->unmodeled_0ac = 1.0f;
    actor->alphaScale = 1.0f;
    actor->unmodeled_13c = 1.0f;
    actor->sweepSpeed = 1.0f;
    actor->clipPlaneScale = 1.0f;
    actor->clipValue3 = 1.0f;
    actor->unmodeled_12c = 1.0f;
    actor->unmodeled_124 = 0.5f;
    actor->unmodeled_128 = -1.0f;
    actor->shadowKind = 0;
    actor->requestedMotionSlot = -1;
    XenoActorSlotIndex(actor) = -1;
    actor->unmodeled_0fc = 0;
    actor->clipValue = 0;
    actor->sweepPhase = 0;
    actor->sweepActive = 0;
    actor->shadowPlaneA = 0;
    actor->shadowPlaneB = 0;
    actor->unmodeled_0f8 = 0;
    actor->unmodeled_130 = 0;
    actor->fadeRadius = 0;
    memset(&actor->sourceBlock, 255, 16);
    tiMRPackageInit(motionPackage);
    tiMRPackageSetAnimData(motionPackage, 0);
    tiMRPackageSetXstHeader(motionPackage, 0);
    memset(actor->geometryMask, 255, 32);
    memset(actor->partAlpha, 255, 256);
    actor->partFlags = 0;
    actor->partWeights = 0;
    xglLightSetDefaults(&actor->light);
    /* kept: XenoActor.collision is the byte block of the MapCollisionObject (xenoActor.h, +0x6A0); mapCollisionObjectInit takes that object. */
    mapCollisionObjectInit((MapCollisionObject *) actor->collision);
    actor->unmodeled_004 = 0;
    actor->unmodeled_010 = 0.3f;
}

/* Claims the first pool record whose attr bit 0 is clear: resets it, marks it live, puts it in the first free active-table slot and returns it; null when the pool is full. */
XenoActor *XenoActorAlloc(void) {
    unsigned int i;
    int slot;
    XenoActor *pool;
    XenoActor *actor = 0;

    for (i = 0; i < XenoActorPoolCount; i++) {
        if (XenoActorPool[i].attr & 1) {
            continue;
        }
        XenoActorInit(&XenoActorPool[i]);
        pool = XenoActorPool;
        /* kept: never true (actor is still 0 here); it splits the pool reload from the attr store (decides the emitted order). */
        if (actor != 0) {
            return actor;
        }
        pool[i].attr = 1;
        for (slot = 0; slot < XenoActorPoolCount; slot++) {
            if (XenoActorActiveTable[slot] == 0) {
                XenoActorActiveTable[slot] = &pool[i];
                break;
            }
        }
        XenoActorPool[i].resetFlags |= 0x200;
        return &XenoActorPool[i];
    }
    return 0;
}

void XenoActorSetMode(XenoActor *actor, int motionSlot);
void XenoActorSetFaceMode(XenoActor *actor, int selector);
void pxyUnscrambleHeader(void *header);

/* Frees and reallocates the matrix and dynamics buffers from the HRC data, rebinds the motion package to them, and rebuilds the parts info when the model pack has a clamp range. Always returns 1. */
int XenoActorRebuildBuffers(XenoActor *actor) {
    XenoHrc *hrc;
    PxyModelHeader *hdr;
    PxyModelHeader *modelSubPack;
    u8 *clamp;
    int xstHeader;
    void *animData;
    void *animTable;
    void *faceData;
    void *faceTable;
    void *entryTableCRsrc;

    if (actor->pLocalMat != 0) {
        RgHeapFree(actor->pLocalMat, gXenoActorSourceFile, 214);
        actor->pLocalMat = 0;
    }
    if (actor->pGlobalMat != 0) {
        RgHeapFree(actor->pGlobalMat, gXenoActorSourceFile, 215);
        actor->pGlobalMat = 0;
    }
    if (actor->pBlendMat != 0) {
        RgHeapFree(actor->pBlendMat, gXenoActorSourceFile, 216);
        actor->pBlendMat = 0;
    }
    if (actor->pDynamics != 0) {
        RgHeapFree(actor->pDynamics, gXenoActorSourceFile, 217);
        actor->pDynamics = 0;
    }
    if (actor->pPartsInfo != 0) {
        RgHeapFree(actor->pPartsInfo, gXenoActorSourceFile, 218);
        actor->pPartsInfo = 0;
    }

    hrc = (XenoHrc *) actor->rsrc[XAct_Rsrc_XHR];
    if (hrc != 0) {
        animData = (void *) actor->rsrc[XAct_Rsrc_3];
        animTable = (void *) actor->rsrc[XAct_Rsrc_XAP];
        entryTableCRsrc = (void *) actor->rsrc[XAct_Rsrc_EntryTableC];
        xstHeader = actor->xstHeader;
        faceData = (void *) actor->rsrc[XAct_Rsrc_SlotEntry];
        faceTable = (void *) actor->rsrc[XAct_Rsrc_SlotTableB];
        actor->pLocalMat = RgHeapAllocById(5, hrc->numTransform << 6, gXenoActorSourceFile, 235);
        actor->pGlobalMat = RgHeapAllocById(5, hrc->numTransform << 6, gXenoActorSourceFile, 236);
        actor->pBlendMat = RgHeapAllocById(5, hrc->numTransform << 6, gXenoActorSourceFile, 237);
        if (hrc->jointRecordCount != 0) {
            actor->pDynamics = RgHeapAllocById(5, hrc->jointRecordCount << 6, gXenoActorSourceFile, 241);
            if (actor->pDynamics == 0) {
                assertFailed(gXenoActorAssertDynamicsNotNil, gXenoActorSourceFile, 242);
            }
        }
        if (actor->pLocalMat == 0) {
            assertFailed(gXenoActorAssertLocalMatNotNil, gXenoActorSourceFile, 247);
        }
        if (actor->pGlobalMat == 0) {
            assertFailed(gXenoActorAssertGlobalMatNotNil, gXenoActorSourceFile, 248);
        }
        if (actor->pBlendMat == 0) {
            assertFailed(gXenoActorAssertBlendMatNotNil, gXenoActorSourceFile, 249);
        }
        tiMRPackageInit(XenoActorPackageB(actor));
        tiMRPackageSetLocalMat(XenoActorPackageB(actor), actor->pLocalMat);
        tiMRPackageSetGlobalMat(XenoActorPackageB(actor), actor->pGlobalMat);
        tiMRPackageSetBlendMat(XenoActorPackageB(actor), actor->pBlendMat);
        tiMRPackageSetHrcData(XenoActorPackageB(actor), hrc);
        tiMRPackageSetAnimData(XenoActorPackageB(actor), animData);
        tiMRPackageSetAnimTable(XenoActorPackageB(actor), animTable);
        tiMRPackageSetFaceAnimData(XenoActorPackageB(actor), faceData);
        tiMRPackageSetFaceAnimTable(XenoActorPackageB(actor), faceTable);
        tiMRPackageSetNodeTable(XenoActorPackageB(actor), entryTableCRsrc);
        tiMRPackageSetXstHeader(XenoActorPackageB(actor), xstHeader);
        tiMRPackageBindDynamics(XenoActorPackageB(actor), actor->pDynamics);
        XenoActorSetMode(actor, 0);
        XenoActorSetFaceMode(actor, 0);
        actor->resetFlags |= 0x200;
    }

    hdr = XenoActorModelPack(actor);
    if (hdr != 0) {
        pxyUnscrambleHeader(hdr);
        modelSubPack = (PxyModelHeader *) ((u8 *) hdr + hdr->subPackOffset);
        pxyUnscrambleHeader(modelSubPack);
        if (modelSubPack->geometryCount != 0 && *(int *) ((u8 *) modelSubPack + 248) != 0) {
            if (actor->pPartsInfo != 0) {
                assertFailed(gXenoActorAssertPartsInfoNull, gXenoActorSourceFile, 282);
            }
            actor->partsMatrix = (u8 *) modelSubPack + modelSubPack->entryMatrixOffset;
            clamp = (u8 *) hdr + *(int *) ((u8 *) hdr + 248);
            tiMRPackageInit(XenoActorPackageB(actor));
            tiMRPackageSetPartsMat(XenoActorPackageB(actor), actor->partsMatrix);
            tiMRPackageSetPartsAnimData(XenoActorPackageB(actor), clamp);
            if (*(int *) (clamp + 12) != 0) {
                actor->pPartsInfo = RgHeapAllocById(5, *(int *) (clamp + 12) * 12, gXenoActorSourceFile, 291);
                xrgPartsResetStates(XenoActorPackageB(actor));
            }
        }
    }
    return 1;
}

/* Links the child into the first free child slot of a live parent and sets child->parent; returns 1, or 0 when a record is not live, the child already has a parent or the slots are full. */
int XenoActorAttachChild(XenoActor *parent, XenoActor *child) {
    int i;

    if (parent != 0 && child != 0 && (parent->attr & 1) && (child->attr & 1) && child->parent == 0) {
        for (i = 0; i < 8; i++) {
            if (parent->children[i] == 0) {
                parent->children[i] = child;
                child->parent = parent;
                return 1;
            }
        }
    }
    return 0;
}

/* Attaches the child like XenoActorAttachChild; its overrideMatrix is the parent's joint matrix (joint * 64 bytes into jointMatrices), or null for a negative joint. */
int XenoActorAppendChildOnJoint(XenoActor *parent, XenoActor *child, int joint) {
    int i;

    if (parent != 0 && child != 0 && (parent->attr & 1) && (child->attr & 1) && child->parent == 0) {
        for (i = 0; i < 8; i++) {
            if (parent->children[i] == 0) {
                if (joint >= 0) {
                    child->overrideMatrix = parent->jointMatrices + joint;
                } else {
                    child->overrideMatrix = 0;
                }
                parent->children[i] = child;
                child->parent = parent;
                return 1;
            }
        }
    }
    return 0;
}

/* One entry of the static joint table of a hierarchy (0x40 bytes); only the joint id at +0x38 is read here. */
typedef struct TiHrcStatic {
    unsigned char unmodeled_00[0x38];
    int id;
    unsigned char unmodeled_3C[0x40 - 0x3C];
} TiHrcStatic;

/* Attaches the child to the joint with the given id: the joint is looked up in the static table of the hierarchy (an
 * index into the joint records), or by number when the hierarchy version is below 2.4. 0 when the joint is not found. */
int XenoActorAttachChildToJoint(XenoActor *actor, XenoActor *child, int jointId) {
    TiHrcData *resource;
    TiHrcStatic *joints;
    int found;
    u32 i;

    resource = (TiHrcData *)actor->rsrc[XAct_Rsrc_XHR];
    if (resource == 0) {
        return 0;
    }
    if (resource->version < 2.4f) {
        XenoHrc *hrc = actor->pHrcData;

        if (jointId >= hrc->jointCount) {
            return 0;
        }
        return XenoActorAppendChildOnJoint(actor, child, hrc->leadCountA + hrc->leadCountB + hrc->focus + hrc->jointRecordCount + jointId);
    }
    joints = (TiHrcStatic *)BYTE_OFFSET(resource, resource->staticOffset);
    found = -1;
    for (i = 0; i < resource->staticCount; i++) {
        if (joints[i].id == jointId) {
            found = i;
            break;
        }
    }
    if (found < 0) {
        return 0;
    }
    return XenoActorAppendChildOnJoint(actor, child, actor->pHrcData->leadCountA + actor->pHrcData->leadCountB + actor->pHrcData->focus + actor->pHrcData->jointRecordCount + found);
}

/* Stores attachSlot in the child, attaches it to the parent and returns 1; 0 on bad arguments. */
int XenoActorAttachAtSlot(XenoActor *parent, XenoActor *child, int attachSlot) {
    if (parent != 0 && child != 0 && attachSlot >= 0) {
        XenoActorSlotIndex(child) = attachSlot;
        XenoActorAttachChild(parent, child);
        return 1;
    }
    return 0;
}

/* Detaches the child from the parent's child slots, clears its parent, slot index and override matrix; returns 1 when it was attached. */
int XenoActorReleaseChild(XenoActor *parent, XenoActor *child) {
    XenoActor **childSlot;
    int n;

    if (parent != 0 && child != 0 && (parent->attr & 1) && (child->attr & 1) && child->parent != 0) {
        childSlot = parent->children;
        for (n = 0; n < 8; n++) {
            if (*childSlot == child) {
                *childSlot = 0;
                child->parent = 0;
                XenoActorSlotIndex(child) = -1;
                child->overrideMatrix = 0;
                return 1;
            }
            childSlot++;
        }
    }
    return 0;
}

/* ORs drawFlagMask into the drawFlags of every live pool record. */
/* kept: the do/while with the reloaded loop limit decides the emitted order; a plain for loop is NOTSTRICT. */
void XenoActorSetFlagAll(int drawFlagMask) {
    unsigned int i;
    unsigned int loopLimit;
    unsigned int poolCountCopy;
    XenoActor *pooledActor;

    loopLimit = XenoActorPoolCount;
    i = 0;
    if (loopLimit != 0) {
        poolCountCopy = loopLimit;
        pooledActor = XenoActorPool;
        do {
            i++;
            if (pooledActor->attr & 1) {
                pooledActor->drawFlags |= drawFlagMask;
                loopLimit = poolCountCopy;
            }
            pooledActor++;
        } while (i < loopLimit);
    }
}

extern int gXenoActorSuppressFogFlag;

/* Sets the global flag gXenoActorSuppressFogFlag (name unknown). */
void actorSuppressFogThisFrame(void) {
    gXenoActorSuppressFogFlag = 1;
}

/* Sets or clears bit 0x800 of state A (+0x570) by the flag; returns 1. */
int XenoActorSetStateBit800(XenoActor *actor, int setBitFlag) {
    if (setBitFlag != 0) {
        tiWordSetBits(XenoActorStateA(actor), 2048);
    } else {
        tiWordClearBits(XenoActorStateA(actor), 2048);
    }
    return 1;
}

/* Sets the value of state A (+0x570) through tiMRStateSetValue. */
void XenoActorSetBlendFrames(XenoActor *actor, float channelValue) {
    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 501);
    }
    tiMRStateSetValue(XenoActorStateA(actor), channelValue);
}

/* Sets the value of state B (+0x5C0) through tiMRStateSetValue; asserts the actor is set. */
void XenoActorSetFaceBlendFrames(XenoActor *actor, float channelValue) {
    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 511);
    }
    tiMRStateSetValue(XenoActorStateB(actor), channelValue);
}

/* Sets flag bits 4 and 2 of state A (+0x570). */
void XenoActorRequestLocalBlend(XenoActor *actor) {
    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 523);
    }
    tiWordSetBits(XenoActorStateA(actor), 4);
    tiWordSetBits(XenoActorStateA(actor), 2);
}

/* Clears flag bit 4 and sets bit 2 of state A (+0x570). */
void XenoActorRequestGlobalBlend(XenoActor *actor) {
    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 536);
    }
    tiWordClearBits(XenoActorStateA(actor), 4);
    tiWordSetBits(XenoActorStateA(actor), 2);
}

/* Sets flag bits 4 and 2 of state B (+0x5C0): requests a blend of the local matrices on the face channel (twin of XenoActorRequestLocalBlend); it does not switch the channel on. */
void XenoActorRequestLocalBlendB(XenoActor *actor) {
    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 547);
    }
    tiWordSetBits(XenoActorStateB(actor), 4);
    tiWordSetBits(XenoActorStateB(actor), 2);
}

/* Clears flag bit 4 and sets bit 2 of state B (+0x5C0): requests a blend of the global matrices on the face channel (twin of XenoActorRequestGlobalBlend); it does not switch the channel off. */
void XenoActorRequestGlobalBlendB(XenoActor *actor) {
    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 558);
    }
    tiWordClearBits(XenoActorStateB(actor), 4);
    tiWordSetBits(XenoActorStateB(actor), 2);
}

void tiMRStateSetRange(void *state, int start, int end);
void tiMRPackageSelectEntryB(TiMRPackage *pMRPackage, int index);
void tiDrawCollisionDrawObjectRing(float weight, void *payload, const char *text);
void XenoActorUpdateJointAttach(XenoActor *actor);
void XenoActorUpdateTree(XenoActor *actor);
void tiMRStateSetPosition(TiMRState *motionState, float position);
void tiMtnBlendSwapLocal(TiMRPackage *pMRPackage, int *blendStateFlags);
void tiMtnBlendSwapGlobal(TiMRPackage *pMRPackage, int *blendStateFlags);

/* Clears flag bits 2 and 64 of both states (A and B). */
void XenoActorResetChannelFlags(XenoActor *actor) {
    tiWordClearBits(XenoActorStateA(actor), 2);
    tiWordClearBits(XenoActorStateA(actor), 64);
    tiWordClearBits(XenoActorStateB(actor), 2);
    tiWordClearBits(XenoActorStateB(actor), 64);
}

/* Clears the anim table, the anim data and the xst header of package B (+0x560). */
void XenoActorClearChannel(XenoActor *actor) {
    tiMRPackageSetAnimTable(XenoActorPackageB(actor), 0);
    tiMRPackageSetAnimData(XenoActorPackageB(actor), 0);
    tiMRPackageSetXstHeader(XenoActorPackageB(actor), 0);
}

void XenoActorWrapRotation(XenoActor *actor);
void tiMRPackageSetAnimTableAndEntry(TiMRPackage *pMRPackage, int table, short slot);

/* Selects motion slot motionSlot of motion table 0 and resets the play position to the start of its range (its end when playing backwards). */
void XenoActorSetMode(XenoActor *actor, int motionSlot) {
    TiOffsetEntry *motionKey;

    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 589);
    }
    actor->requestedMotionSlot = -1;
    actor->currentMotionSlot = motionSlot;
    actor->currentMotionTable = 0;
    tiMRPackageSetAnimTableAndEntry(XenoActorPackageB(actor), actor->rsrc[XAct_Rsrc_XAP], motionSlot);
    actor->resetFlags &= ~0x40;
    tiWordClearBits(XenoActorStateA(actor), 8);
    tiWordClearBits(XenoActorStateB(actor), 8);
    motionKey = actor->motionKeys[0];
    if (motionKey != 0) {
        if (XenoActorStateA(actor)->speed < 0.0f) {
            actor->frame = motionKey->rangeMax;
        } else {
            actor->frame = motionKey->rangeMin;
        }
        tiMRStateSetPosition(XenoActorStateA(actor), actor->frame);
        if (!(actor->resetFlags & 0x10)) {
            if (XenoActorStateA(actor)->motionFlags & 2) {
                tiMtnBlendSwapLocal(XenoActorPackageB(actor), &XenoActorStateA(actor)->motionFlags);
                tiMtnBlendSwapGlobal(XenoActorPackageB(actor), &XenoActorStateA(actor)->motionFlags);
                actor->resetFlags |= 0x10;
            }
        }
    }
}

/* Calls XenoActorSetMode only when motionSlot is not the current slot. */
void XenoActorCheckMode(XenoActor *actor, int motionSlot) {
    if (actor->currentMotionSlot != motionSlot) {
        XenoActorSetMode(actor, motionSlot);
    }
}

/* Sets the play range of state A (stateFlags) and clamps the play position into [start, end]: outside it, a backward motion (speed < 0) restarts from end and a forward one from start. */
void XenoActorSetPlayRange(XenoActor *actor, int playStart, int playEnd) {
    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 647);
    }
    actor->resetFlags |= 0x40;
    if (actor->frame < playStart || playEnd < actor->frame) {
        if (XenoActorStateA(actor)->speed < 0.0f) {
            actor->frame = playEnd;
        } else {
            actor->frame = playStart;
        }
    }
    tiMRStateSetRange(XenoActorStateA(actor), playStart, playEnd);
}

void XenoActorConvertSourceRecord(XenoMotionState *record);

/* Sets the frame to the first range bound of state A and converts state A's source record. */
void XenoActorRewindToRange(XenoActor *actor) {
    actor->frame = XenoActorStateA(actor)->rangeMin;
    XenoActorConvertSourceRecord((XenoMotionState *)XenoActorStateA(actor));
}

/* Like XenoActorSetMode, with motion table motionTableIndex (0..3); does nothing for an index of 4 or more. */
void XenoActorSetModeInSlot(XenoActor *actor, u32 motionTableIndex, int motionSlot) {
    TiOffsetEntry *motionKey;

    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 677);
    }
    if (motionTableIndex >= 4) {
        return;
    }
    actor->requestedMotionSlot = -1;
    actor->currentMotionSlot = motionSlot;
    actor->currentMotionTable = motionTableIndex;
    tiMRPackageSetAnimTableAndEntry(XenoActorPackageB(actor), actor->rsrc[XAct_Rsrc_XAP + motionTableIndex], motionSlot);
    actor->resetFlags &= ~0x40;
    tiWordClearBits(XenoActorStateA(actor), 8);
    tiWordClearBits(XenoActorStateB(actor), 8);
    motionKey = actor->motionKeys[0];
    if (motionKey != 0) {
        if (XenoActorStateA(actor)->speed < 0.0f) {
            actor->frame = motionKey->rangeMax;
        } else {
            actor->frame = motionKey->rangeMin;
        }
        tiMRStateSetPosition(XenoActorStateA(actor), actor->frame);
        if (!(actor->resetFlags & 0x10)) {
            if (XenoActorStateA(actor)->motionFlags & 2) {
                tiMtnBlendSwapLocal(XenoActorPackageB(actor), &XenoActorStateA(actor)->motionFlags);
                tiMtnBlendSwapGlobal(XenoActorPackageB(actor), &XenoActorStateA(actor)->motionFlags);
                actor->resetFlags |= 0x10;
            }
        }
    }
}

/* Selects entry `selector` of package B (shadowB) and stores it as a halfword at +0x500, then copies the entry's range minimum into the cached float at +0x4FC. When state B (+0x5C0) has bit 2 and the blend is not swapped yet, the blend is swapped in and 0x10 is set. */
void XenoActorSetFaceMode(XenoActor *actor, int selector) {
    TiOffsetEntry *selectorEntry;
    float selectorRangeMin;

    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 725);
    }
    actor->selectedEntry = selector;
    tiMRPackageSelectEntryB(XenoActorPackageB(actor), (short)selector);
    selectorEntry = actor->motionKeys[2];
    if (selectorEntry != 0) {
        selectorRangeMin = selectorEntry->rangeMin;
        actor->selectorRangeMin = selectorRangeMin;
        tiMRStateSetPosition(XenoActorStateB(actor), selectorRangeMin);
        if (!(actor->resetFlags & 0x10) && (XenoActorStateB(actor)->motionFlags & 2)) {
            tiMtnBlendSwapLocal(XenoActorPackageB(actor), &XenoActorStateB(actor)->motionFlags);
            tiMtnBlendSwapGlobal(XenoActorPackageB(actor), &XenoActorStateB(actor)->motionFlags);
            actor->resetFlags |= 0x10;
        }
    }
}

/* Requests a mode for the actor: stores the mode as a halfword at +0x4F8. */
void XenoActorRequestMode(XenoActor *actor, int requestedMode) {
    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 754);
    }
    actor->requestedMotionSlot = requestedMode;
}

/* Returns 1 when state A (stateFlags) has bit 8 set, else 0. */
int XenoActorIsDone(XenoActor *actor) {
    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 765);
    }
    if ((XenoActorStateA(actor)->motionFlags & 8) != 0) {
        return 1;
    }
    return 0;
}

typedef struct XenoSubPack {
    u8 unmodeled_00[0x60];
    int matrixCount;
    u8 unmodeled_64[0x4];
    int matrixOffset;
} XenoSubPack;

typedef struct XenoPlacement {
    u8 unmodeled_00[0x14];
    int count;
    int dataOffset;
} XenoPlacement;

typedef struct XenoPlacementRecord {
    float translate[3];
    float rotate[3];
    float scale[3];
} XenoPlacementRecord;

typedef struct XenoMatrixSlot {
    float matrix[15];
    u32 flags;
} XenoMatrixSlot;

void tiVu0LoadIdentityMatrix(void);
void xglCurMulTranslate(float *translate);
void xglCurMulRotateX(float angle);
void xglCurMulRotateY(float angle);
void xglCurMulRotateZ(float angle);
void xglCurMulScaleXYZ(float *scale);

/* Stores the matrices of a placement list: for each record with a valid translate, builds its transform on the matrix stack (translate, then rotate Z, Y, X, then scale), saves it in matrix slot i and sets the slot's flag bit 1. Does nothing when the count differs from the sub-pack's matrix count. */
void XenoActorApplyPlacementMatrices(XenoActor *actor, XenoPlacement *placement, int frame) {
    XenoRsrcHeader *rsrcHeader;
    XenoSubPack *subPack;
    XenoMatrixSlot *matrices;
    XenoPlacementRecord placementRecord;
    u8 *cursor;
    u32 i;

    rsrcHeader = (XenoRsrcHeader *) actor->rsrc[0];
    if (placement->count == 0) {
        return;
    }
    pxyUnscrambleHeader(rsrcHeader);
    subPack = (XenoSubPack *) ((u8 *) rsrcHeader + rsrcHeader->subPackOffset);
    pxyUnscrambleHeader(subPack);
    if (placement->count != subPack->matrixCount) {
        return;
    }
    matrices = (XenoMatrixSlot *) ((u8 *) subPack + subPack->matrixOffset);
    cursor = (u8 *) placement + placement->dataOffset;
    for (i = 0; i < placement->count; i++) {
        tiMotionReadAnimatedValues(placementRecord.translate, &cursor, frame, 9);
        if (placementRecord.translate[0] > -99999.0f) {
            tiVu0LoadIdentityMatrix();
            if (placementRecord.translate[0] != 0.0f || placementRecord.translate[1] != 0.0f || placementRecord.translate[2] != 0.0f) {
                xglCurMulTranslate(placementRecord.translate);
            }
            if (placementRecord.rotate[2] != 0.0f) {
                xglCurMulRotateZ(placementRecord.rotate[2]);
            }
            if (placementRecord.rotate[1] != 0.0f) {
                xglCurMulRotateY(placementRecord.rotate[1]);
            }
            if (placementRecord.rotate[0] != 0.0f) {
                xglCurMulRotateX(placementRecord.rotate[0]);
            }
            xglCurMulScaleXYZ(placementRecord.scale);
            xglCurMatrixGet(&matrices[i]);
            matrices[i].flags |= 1;
        }
    }
}

/* The tag of a cluster entry, "CLST" in the file (the assert of XenoActorApplyClusterEntry prints it). */
#define XENO_CLUSTER_TAG_CLST 0x54534C43

typedef struct XenoClusterEntry {
    int tag;
    int startFrame;
    int endFrame;
    int stride;
    u8 unmodeled_010[0x38 - 0x10];
    int flag;
    int dataOffset;
} XenoClusterEntry;

typedef struct XenoCluster {
    u8 unmodeled_00[8];
    int count;
    u8 unmodeled_0C[0x40 - 0x0C];
    XenoClusterEntry entries[0];
} XenoCluster;

typedef struct XenoPlacementTail {
    u8 unmodeled_00[0x1C];
    int countB;
    int dataOffsetB;
} XenoPlacementTail;

int printf(const char *format, ...);

/* Applies the cluster of the actor's motion frame: finds the cluster entry whose frame range holds actor->frame, sets the
 * actor's position, rotation and scale from its placement record, stores the matrices and the two alpha/visibility flags. */
void XenoActorApplyClusterEntry(XenoActor *actor) {
    XenoCluster *cluster;
    XenoClusterEntry *clusterEntry;
    XenoPlacementRecord placementRecord;
    float visualParams[16];
    u8 *placement;
    u8 *entryFixedEnd;
    u8 *cursor;
    float frame;
    u32 k;
    int t;

    /* kept: the word at +0x53C is the xst header in the rebuild and the cluster pointer here */
    cluster = (XenoCluster *) actor->xstHeader;
    if (cluster == 0 || actor->rsrc[XAct_Rsrc_XHR] != 0) {
        return;
    }
    clusterEntry = cluster->entries;
    for (k = 0; k < cluster->count; k++) {
        if (clusterEntry->tag != XENO_CLUSTER_TAG_CLST) {
            printf(gXenoClusterTagErrorFormat, ((u8 *) &clusterEntry->tag)[0], ((u8 *) &clusterEntry->tag)[1], ((u8 *) &clusterEntry->tag)[2],
                   ((u8 *) &clusterEntry->tag)[3]);
            return;
        }
        frame = actor->frame;
        if ((float) clusterEntry->startFrame <= frame && frame <= (float) clusterEntry->endFrame) {
            if (clusterEntry->flag != 1) {
                return;
            }
            t = (int) (frame - (float) clusterEntry->startFrame);
            placement = (u8 *) cluster + clusterEntry->dataOffset;
            cursor = placement + 96;
            tiMotionReadAnimatedValues(placementRecord.translate, &cursor, t, 9);
            if (-99999.0f < placementRecord.translate[0]) {
                actor->position.x = placementRecord.translate[0];
                actor->position.y = placementRecord.translate[1];
                actor->position.z = placementRecord.translate[2];
                actor->rotation.x = placementRecord.rotate[0];
                actor->rotation.y = placementRecord.rotate[1];
                actor->rotation.z = placementRecord.rotate[2];
                actor->scale.x = placementRecord.scale[0];
                actor->scale.y = placementRecord.scale[1];
                actor->scale.z = placementRecord.scale[2];
            }
            XenoActorApplyPlacementMatrices(actor, (XenoPlacement *) placement, t);
            if (((XenoPlacementTail *) placement)->countB == 0) {
                return;
            }
            cursor = placement + ((XenoPlacementTail *) placement)->dataOffsetB;
            tiMotionReadAnimatedValues(visualParams, &cursor, t, 15);
            actor->alpha = visualParams[0];
            if (visualParams[0] < 0.999f) {
                actor->drawFlags |= 0x10000;
            } else {
                actor->drawFlags &= 0xFFFEFFFF;
            }
            if (0.99999f < visualParams[1]) {
                actor->drawFlags |= 0x1000;
            } else {
                actor->drawFlags &= 0xFFFFEFFF;
            }
            return;
        }
        /* kept: 176 is the fixed part of a cluster entry, the stride is added after it */
        entryFixedEnd = (u8 *) clusterEntry + 176;
        clusterEntry = (XenoClusterEntry *) (entryFixedEnd + clusterEntry->stride);
    }
}

void tiMRPackageAdvanceFrame(TiMRPackage *pMRPackage, float (*matrix)[4]);
void xrgPartsAdvance(int value, TiMRPackage *pMRPackage, int other);

/* Switches to the motion slot requested with XenoActorRequestMode once the current one is done, keeps state bit 0x400 in step with reset flag 0x4000 and advances the motion packages of an HRC actor. */
void XenoActorApplyRequestedMode(XenoActor *actor) {
    XenoRsrcHeader *resourceHeader;

    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 910);
    }
    if (actor->requestedMotionSlot >= 0) {
        if (XenoActorIsDone(actor)) {
            XenoActorRequestLocalBlend(actor);
            XenoActorSetMode(actor, actor->requestedMotionSlot);
            actor->requestedMotionSlot = -1;
        }
    }
    if (actor->resetFlags & 0x4000) {
        tiWordSetBits(XenoActorStateA(actor), 1024);
    } else {
        tiWordClearBits(XenoActorStateA(actor), 1024);
    }
    if (actor->pHrcData != 0) {
        actor->resetFlags &= ~0x80;
        actor->currentMatrix = actor->localMatrix;
        tiMRPackageAdvanceFrame(XenoActorPackageB(actor), actor->localMatrix);
        if ((XenoActorStateA(actor)->motionFlags & 0x20) || (XenoActorStateB(actor)->motionFlags & 0x20)) {
            actor->resetFlags |= 0x80;
        }
    }
    if (actor->unmodeled_658 != 0) {
        resourceHeader = (XenoRsrcHeader *)actor->rsrc[0];
        if (resourceHeader != 0) {
            xrgPartsAdvance((int) actor->partsMatrix, XenoActorPackageB(actor),
                          *(int *)BYTE_OFFSET(resourceHeader, resourceHeader->subPackOffset + 96));
        }
    }
    actor->resetFlags &= ~0x10;
    tiWordClearBits(XenoActorStateA(actor), 16);
}

/* Returns 1 when the motion range motionRangeIndex of motionSlot's table exists and its rangeMin is not above its rangeMax; otherwise 0. */
int XenoActorSlotRangeValid(XenoActor *actor, int motionSlot, unsigned int motionRangeIndex) {
    OffsetTable *motionTable;
    TiOffsetEntry *motionRangeEntry;

    motionTable = XenoActorSlotTable(actor, motionSlot);
    if (motionTable == 0) {
        return 0;
    }
    if (motionRangeIndex >= motionTable->count) {
        return 0;
    }
    motionRangeEntry = (TiOffsetEntry *)BYTE_OFFSET(motionTable, *(motionTable->entryOffsets + motionRangeIndex));
    if (motionRangeEntry->rangeMin <= motionRangeEntry->rangeMax) {
        return 1;
    }
    return 0;
}

/* XenoActorSetHoldFlag: sets the global update hold XenoActorHoldFlag; XenoActorDoit skips every tree update while it is set. */
void XenoActorSetHoldFlag(void) {
    XenoActorHoldFlag = 1;
}

/* XenoActorClearHoldFlag: clears the global update hold XenoActorHoldFlag; XenoActorPoolInit clears it when the pool is built. */
void XenoActorClearHoldFlag(void) {
    XenoActorHoldFlag = 0;
}

/* Flag bit 0x800 of resetFlags (+0x4EC): set by XenoActorWrapRotation; the next update only snapshots the joint rows. */
#define XENO_FLAG_SKIP_DELTA 0x800

/* Frees the actor's buffers, clears its active-table entry and its slot in the parent's children, detaches its children and re-initialises the record. Asserts when the actor is not in the active table. */
void XenoActorRelease(XenoActor *actor) {
    int i;
    int j;
    int found;
    XenoActor *parent;

    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 1016);
    }
    if (actor->pLocalMat != 0) {
        RgHeapFree(actor->pLocalMat, gXenoActorSourceFile, 1018);
        actor->pLocalMat = 0;
    }
    if (actor->pGlobalMat != 0) {
        RgHeapFree(actor->pGlobalMat, gXenoActorSourceFile, 1019);
        actor->pGlobalMat = 0;
    }
    if (actor->pBlendMat != 0) {
        RgHeapFree(actor->pBlendMat, gXenoActorSourceFile, 1020);
        actor->pBlendMat = 0;
    }
    if (actor->pDynamics != 0) {
        RgHeapFree(actor->pDynamics, gXenoActorSourceFile, 1021);
        actor->pDynamics = 0;
    }
    if (actor->pPartsInfo != 0) {
        RgHeapFree(actor->pPartsInfo, gXenoActorSourceFile, 1022);
        actor->pPartsInfo = 0;
    }
    found = 0;
    for (i = 0; i < XenoActorPoolCount; i++) {
        if (XenoActorActiveTable[i] == actor) {
            XenoActorActiveTable[i] = 0;
            found = 1;
            break;
        }
    }
    if (!found) {
        assertFailed(&gXenoActorExprPact[0x30], gXenoActorSourceFile, 1050);
    }
    parent = actor->parent;
    if (parent != 0) {
        for (j = 0; j < 8; j++) {
            if (parent->children[j] == actor) {
                parent->children[j] = 0;
                break;
            }
        }
    }
    for (j = 0; j < 8; j++) {
        if (actor->children[j] != 0) {
            actor->children[j]->parent = 0;
        }
    }
    XenoActorInit(actor);
}

void xglMatrixStackUnit(void);
void xglMatrixStackRotY(float angle);
void xglMatrixStackMulVector(Vector4 *destination, const Vector4 *source);

/* Updates the actor's sweep clip planes (clipPlaneA/B) from sweepPhase and moveState: the range is the model sphere radius (1.0 without a pxy pack), and the eight moveState patterns set the plane angles. */
void XenoActorUpdateClipSweep(XenoActor *actor) {
    float sweepFraction;
    float sweepRange;
    float sweepSpeed;

    if (actor->sweepActive == 0) {
        return;
    }
    sweepSpeed = 0.0f;
    sweepRange = 1.0f;
    actor->clipPlaneScale = sweepRange;
    if (XenoActorModelPack(actor) != 0 && XenoActorModelPack(actor)->magic[0] == 'p' &&
        XenoActorModelPack(actor)->magic[1] == 'x' && XenoActorModelPack(actor)->magic[2] == 'y') {
        sweepRange = XenoActorModelPack(actor)->sphere.w;
        if (sweepSpeed < sweepRange) {
            actor->clipPlaneScale = sweepRange;
        }
    }
    sweepSpeed = actor->sweepSpeed;
    actor->sweepPhase += __builtin_fabsf(sweepSpeed) * 0.033333335f;
    if (sweepSpeed < 0.0f) {
        if (actor->sweepPhase >= 1.0f) {
            actor->sweepPhase = 0.0f;
            actor->sweepActive = 0;
        }
    }
    switch (actor->moveState) {
    case 0:
        if (sweepSpeed < 0.0f) {
            sweepSpeed = actor->sweepPhase * sweepRange - sweepRange * 0.5f;
        } else {
            sweepSpeed = (1.0f - actor->sweepPhase) * sweepRange - sweepRange * 0.5f;
        }
        actor->clipPlaneB.y = actor->rotation.y;
        actor->clipPlaneA.z = sweepSpeed;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.x = 0.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.y = 0.0f;
        xglMatrixStackUnit();
        xglMatrixStackRotY(actor->rotation.y);
        xglMatrixStackMulVector(&actor->clipPlaneA, &actor->clipPlaneA);
        break;
    case 1:
        if (sweepSpeed < 0.0f) {
            sweepSpeed = actor->sweepPhase * sweepRange - sweepRange * 0.5f;
        } else {
            sweepSpeed = (1.0f - actor->sweepPhase) * sweepRange - sweepRange * 0.5f;
        }
        actor->clipPlaneB.y = actor->rotation.y + 3.1415920f;
        actor->clipPlaneA.z = sweepSpeed;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.x = 0.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.y = 0.0f;
        xglMatrixStackUnit();
        xglMatrixStackRotY(actor->rotation.y + 3.1415920f);
        xglMatrixStackMulVector(&actor->clipPlaneA, &actor->clipPlaneA);
        break;
    case 2:
        sweepFraction = (sweepSpeed < 0.0f ? actor->sweepPhase : 1.0f - actor->sweepPhase) * sweepRange * 2.0f;
        actor->clipPlaneB.x = -1.5707960f;
        actor->clipPlaneB.y = 0.0f;
        actor->clipPlaneA.y = sweepFraction;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.z = 0.0f;
        break;
    case 3:
        sweepFraction = (sweepSpeed < 0.0f ? 1.0f - actor->sweepPhase : actor->sweepPhase) * sweepRange * 2.0f;
        actor->clipPlaneB.x = 1.5707960f;
        actor->clipPlaneB.y = 0.0f;
        actor->clipPlaneA.y = sweepFraction;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.z = 0.0f;
        break;
    case 4:
        sweepFraction = (sweepSpeed < 0.0f ? actor->sweepPhase : 1.0f - actor->sweepPhase) * sweepRange * 2.0f;
        actor->clipPlaneB.x = -0.7853980f;
        actor->clipPlaneB.y = -1.5707960f;
        actor->clipPlaneA.y = sweepFraction;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.z = 0.0f;
        break;
    case 5:
        sweepFraction = (sweepSpeed < 0.0f ? 1.0f - actor->sweepPhase : actor->sweepPhase) * sweepRange * 2.0f;
        actor->clipPlaneB.x = 0.7853980f;
        actor->clipPlaneB.y = 1.5707960f;
        actor->clipPlaneA.y = sweepFraction;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.z = 0.0f;
        break;
    case 6:
        sweepFraction = (sweepSpeed < 0.0f ? actor->sweepPhase : 1.0f - actor->sweepPhase) * sweepRange * 2.0f;
        actor->clipPlaneB.x = -2.3561940f;
        actor->clipPlaneB.y = -1.5707960f;
        actor->clipPlaneA.y = sweepFraction;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.z = 0.0f;
        break;
    case 7:
        sweepFraction = (sweepSpeed < 0.0f ? 1.0f - actor->sweepPhase : actor->sweepPhase) * sweepRange * 2.0f;
        actor->clipPlaneB.x = 0.7853980f;
        actor->clipPlaneB.y = -1.5707960f;
        actor->clipPlaneA.y = sweepFraction;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.z = 0.0f;
        break;
    default:
        break;
    }
    actor->clipPlaneB.y += actor->rotation.y;
    Vu0AddVectorXYZ(&actor->clipPlaneA, &actor->clipPlaneA, &actor->vector70);
    Vu0AddVectorXYZ(&actor->clipPlaneA, &actor->clipPlaneA, (Vector4 *) actor->localMatrix[3]);
}

/* Sets the distance fade (unmodeled_13c) of a root actor with draw flag 0x4000 from its distance to the active camera: 1.0 inside 20 times unmodeled_010, fading out beyond. */
void XenoActorUpdateShadowFade(XenoActor *actor) {
    XglCamera *camera;
    PxyModelHeader *pack;
    DoublewordAlignedVector4 actorCenter;
    DoublewordVector4 cameraPosition;
    float radius;
    float distance;
    float alpha;

    if (actor->unmodeled_004 != 0) {
        return;
    }
    if ((actor->drawFlags & 0x4000) == 0) {
        return;
    }
    if (actor->parent != 0) {
        return;
    }
    camera = xglStudioSelectGetActiveCamera(0);
    pack = XenoActorModelPack(actor);
    if (pack == 0 || (*(u64 *) pack & 0xFFFFFF) != XENO_PXY_TAG || (pack->flags & 0x81) != 0) {
        return;
    }
    radius = actor->unmodeled_010 * 20.0f;
    actorCenter = actor->position;
    cameraPosition = *(DoublewordVector4 *) &camera->travel.position;
    actorCenter.w = 1.0f;
    distance = xglPointLength(&cameraPosition.vector, &actorCenter);
    if (radius < distance) {
        alpha = 1.0f - (distance - radius) / radius;
        actor->unmodeled_13c = alpha;
        if (actor->unmodeled_13c < 0.0f) {
            actor->unmodeled_13c = 0.0f;
        }
    } else {
        actor->unmodeled_13c = 1.0f;
    }
}

/* Sets the global fade distance scale (XenoActorFadeDistanceScale). */
void XenoActorSetFadeDistanceScale(float scale) {
    XenoActorFadeDistanceScale = scale;
}

/* Fades the actor with its distance to the active camera: alphaScale ramps from 0 at the fade radius to 1 at 1.6 times it
 * (drawFlags bit 0x8000000), or from 1 down to 0 past 25 * XenoActorFadeDistanceScale (bit 0x8000). */
void XenoActorUpdateDistanceFade(XenoActor *actor)
{
    XglCamera *camera;
    PxyModelHeader *pack;
    DoublewordAlignedVector4 fadeTarget;
    DoublewordVector4 cameraPosition;
    float radius;
    float distance;
    float fadeEnd;
    float alpha;

    camera = xglStudioSelectGetActiveCamera(0);
    if (camera == 0 || actor->parent != 0) {
        return;
    }
    if (actor->drawFlags & 0x8000000) {
        actor->alphaScale = 1.0f;
        pack = XenoActorModelPack(actor);
        if (pack != 0 && pack->magic[0] == 'p' && pack->magic[1] == 'x' && pack->magic[2] == 'y' && (pack->flags & 0x81) == 0) {
            radius = pack->sphere.w;
            fadeTarget = actor->position;
            cameraPosition = *(DoublewordVector4 *)&camera->travel.position;
            if (actor->fadeRadius != 0.0f) {
                radius = actor->fadeRadius;
            }
            Vu0AddVectorXYZ(&fadeTarget, &fadeTarget, &actor->vector70);
            fadeTarget.w = 1.0f;
            distance = xglPointLength(&cameraPosition.vector, &fadeTarget);
            if (distance < radius) {
                actor->alphaScale = 0.0f;
            } else {
                fadeEnd = radius * 1.6f;
                if (distance < fadeEnd) {
                    actor->alphaScale = 1.0f - (fadeEnd - distance) / (fadeEnd - radius);
                }
            }
            if (actor->alphaScale < 0.0f) {
                actor->alphaScale = 0.0f;
            }
        }
    }
    if (actor->drawFlags & 0x8000) {
        float alphaDistance;

        alpha = 1.0f;
        pack = XenoActorModelPack(actor);
        if (pack == 0 || pack->magic[0] != 'p' || pack->magic[1] != 'x' || pack->magic[2] != 'y' || (pack->flags & 0x81) != 0) {
            actor->alphaScale = alpha;
            return;
        }
        radius = XenoActorFadeDistanceScale * 25.0f;
        cameraPosition.vector = actor->position;
        cameraPosition.vector.w = 1.0f;
        alphaDistance = xglPointLength(&camera->travel.position, &cameraPosition.vector);
        if (radius < alphaDistance) {
            alpha = 1.0f - (alphaDistance - radius) / radius;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            }
        }
        actor->alphaScale = alpha;
    }
}

/* Fades the per-part alpha table (partAlpha) of the stage parts by their distance to the camera. The parts flagged in partFlags
 * are reset to 255 first; a part only lowers its alpha. */
void XenoActorUpdatePartDistanceFade(XenoActor *actor) {
    Vector4 *cameraPosition;
    PxyModelHeader *subPack;
    PxyPart *modelParts;
    PxyPart *modelPart;
    XenoMatrix *matrices;
    XenoMatrix *partMatrix;
    DoublewordVector4 minPoint;
    DoublewordVector4 maxPoint;
    DoublewordVector4 extent;
    Vector4 delta;
    float weight;
    float fade;
    float fullFade;
    float distance;
    float nearDistance;
    float farDistance;
    int i;

    if ((actor->drawFlags & 0x40000000) == 0) {
        return;
    }
    if (actor->partFlags == 0) {
        return;
    }
    cameraPosition = &xglStudioSelectGetActiveCamera(0)->travel.position;
    subPack =
        (PxyModelHeader *) BYTE_OFFSET(XenoActorModelPack(actor), XenoActorModelPack(actor)->subPackOffset);
    modelParts = (PxyPart *) BYTE_OFFSET(subPack, subPack->partOffset);
    matrices = (XenoMatrix *) BYTE_OFFSET(subPack, subPack->entryMatrixOffset);
    for (i = 0; i < 256; i++) {
        if (actor->partFlags[i] & 1) {
            actor->partAlpha[i] = 255;
        }
    }
    i = 0;
    if (subPack->partCount > 0) {
        fullFade = 1.0f;
        do {
            modelPart = &modelParts[i];
            weight = 1.0f;
            if (modelPart->matrixIndex >= 256 || (actor->partFlags[modelPart->matrixIndex] & 1) == 0) {
                continue;
            }
            if (actor->partWeights != 0) {
                weight = actor->partWeights[modelPart->matrixIndex];
            }
            minPoint = *(DoublewordVector4 *) &modelPart->boundsMin;
            maxPoint = *(DoublewordVector4 *) &modelPart->boundsMax;
            minPoint.vector.x += matrices[modelPart->matrixIndex].m[3][0];
            minPoint.vector.y += matrices[modelPart->matrixIndex].m[3][1];
            minPoint.vector.z += matrices[modelPart->matrixIndex].m[3][2];
            maxPoint.vector.x += matrices[modelPart->matrixIndex].m[3][0];
            maxPoint.vector.y += matrices[modelPart->matrixIndex].m[3][1];
            maxPoint.vector.z += matrices[modelPart->matrixIndex].m[3][2];
            extent.vector.x = __builtin_fabsf(maxPoint.vector.x - minPoint.vector.x);
            extent.vector.z = __builtin_fabsf(maxPoint.vector.z - minPoint.vector.z);
            extent.vector.w = extent.vector.x;
            extent.vector.w = extent.vector.w < extent.vector.z ? extent.vector.z : extent.vector.w;
            fade = 1.0f;
            partMatrix = matrices + modelPart->matrixIndex;
            delta.x = partMatrix->m[3][0] - cameraPosition->x;
            delta.z = partMatrix->m[3][2] - cameraPosition->z;
            distance = __builtin_sqrtf(delta.x * delta.x + delta.z * delta.z);
            nearDistance = weight * extent.vector.w;
            if (distance < nearDistance) {
                fade = 0.0f;
            } else {
                farDistance = weight * 1.5f * extent.vector.w;
                if (distance < farDistance) {
                    fade -= (farDistance - distance) / (farDistance - nearDistance);
                }
            }
            if (fade < 0.0f) {
                fade = 0.0f;
            }
            if (fade < fullFade) {
                unsigned char partAlphaByte = (unsigned int) (fade * 255.0f);

                if (partAlphaByte < actor->partAlpha[modelPart->matrixIndex]) {
                    actor->partAlpha[modelPart->matrixIndex] = partAlphaByte;
                }
            }
        } while (++i < subPack->partCount);
    }
}

/* Stores the stage-part flag table that XenoActorUpdatePartDistanceFade reads. */
void XenoActorSetPartFlags(XenoActor *actor, unsigned char *visibilityFlags) {
    actor->partFlags = visibilityFlags;
}

/* Stores the stage-part weight table that XenoActorUpdatePartDistanceFade reads (null = weight 1.0). */
void XenoActorSetPartWeights(XenoActor *actor, float *partWeights) {
    actor->partWeights = partWeights;
}

void xenoActorApplyXstVisuals(XenoActor *actor);

/* Re-attaches the actor to its parent at the joint of the last motion key whose frame has been reached (keys of format 1.6 and up),
 * then runs xenoActorApplyXstVisuals and XenoActorApplyClusterEntry. */
void XenoActorUpdateJointAttach(XenoActor *actor) {
    TiOffsetEntry *motionEntry;
    XenoActor *parent;
    XenoJointKeyTable *keyTable;
    int jointId;
    int i;
    int *idPtr;
    float *framePtr;

    if (actor != 0) {
        if (actor->pLocalMat != 0 && (motionEntry = actor->motionKeys[0]) != 0 && 1.6f <= motionEntry->version &&
            motionEntry->tables.second.flags != 0 && (parent = actor->parent) != 0) {
            keyTable = (XenoJointKeyTable *) BYTE_OFFSET(motionEntry, motionEntry->keyTableOffset);
            framePtr = &keyTable->keys[0].frame;
            idPtr = &keyTable->keys[0].jointId;
            if (keyTable->count != 0) {
                jointId = *idPtr;
                i = 0;
                if (keyTable->count > 0 && *framePtr <= actor->frame) {
                /* kept: the goto loop is the original's key scan; a for loop changes the emitted order */
                top:
                    jointId = *idPtr;
                    i++;
                    framePtr = (float *) idPtr + 1;
                    idPtr += 2;
                    if (i < keyTable->count && *framePtr <= actor->frame) {
                        goto top;
                    }
                }
                XenoActorReleaseChild(parent, actor);
                XenoActorAttachChildToJoint(parent, actor, jointId);
            }
        }
        xenoActorApplyXstVisuals(actor);
        XenoActorApplyClusterEntry(actor);
    }
}

/* Clears resetFlags bits 0x20000 and 0x40000. */
void XenoActorClearResetBits(XenoActor *actor) {
    actor->resetFlags &= 0xFFFDFFFF;
    actor->resetFlags &= 0xFFFBFFFF;
}

typedef struct XenoKey {
    float frame;
    int value;
} XenoKey;

typedef struct XenoKeyList {
    int count;
    XenoKey keys[1];
} XenoKeyList;

/* For the key tables flagged 2 and 4 of a version 1.6+ offset entry, sets resetFlags 0x20000 (table 2) or 0x40000 (table 4)
 * when a key of that table lies in [frame, frame + speed) of state A. The tables follow one another; flag 1 skips the first. */
void XenoActorUpdateResetKeyHits(XenoActor *actor) {
    TiOffsetEntry *motionEntry;
    XenoKeyList *keyList;
    float *frameCursor;
    int *valueCursor;
    int hitValue;
    int i;
    int keyCountA;
    int keyCountB;

    motionEntry = actor->motionKeys[0];
    if (motionEntry == 0) {
        return;
    }
    if (motionEntry->version < 1.6f) {
        return;
    }
    hitValue = 0;
    keyList = (XenoKeyList *) BYTE_OFFSET(motionEntry, motionEntry->keyTableOffset);
    frameCursor = &keyList->keys[0].frame;
    valueCursor = &keyList->keys[0].value;
    if (motionEntry->tables.second.flags & 1) {
        keyList = (XenoKeyList *) &keyList->keys[keyList->count];
        frameCursor = &keyList->keys[0].frame;
        valueCursor = &keyList->keys[0].value;
    }
    if (motionEntry->tables.second.flags & 2) {
        keyCountA = keyList->count;
        for (i = 0; i < keyCountA; i++) {
            if (actor->frame <= *frameCursor && *frameCursor < actor->frame + XenoActorStateA(actor)->speed) {
                hitValue = *valueCursor;
                break;
            }
            frameCursor = (float *) (valueCursor + 1);
            valueCursor += 2;
        }
        if (hitValue != 0) {
            actor->resetFlags |= 0x20000;
        }
        keyList = (XenoKeyList *) &keyList->keys[keyList->count];
        frameCursor = &keyList->keys[0].frame;
        valueCursor = &keyList->keys[0].value;
    }
    if (actor->motionKeys[0]->tables.second.flags & 4) {
        hitValue = 0;
        keyCountB = keyList->count;
        for (i = 0; i < keyCountB; i++) {
            if (actor->frame <= *frameCursor && *frameCursor < actor->frame + XenoActorStateA(actor)->speed) {
                hitValue = *valueCursor;
                break;
            }
            frameCursor = (float *) (valueCursor + 1);
            valueCursor += 2;
        }
        if (hitValue != 0) {
            actor->resetFlags |= 0x40000;
        }
        keyList = (XenoKeyList *) &keyList->keys[keyList->count];
        frameCursor = &keyList->keys[0].frame;
        valueCursor = &keyList->keys[0].value;
    }
}

void xglMatrixStackTrans(const Vector4 *vector);
void xglMatrixStackRotX(float angle);
void xglMatrixStackRotZ(float angle);
void xglMatrixStackScale(const Vector4 *vector);
void xglMatrixStackSave(Matrix4 matrix);
void xglMatrixInverse(Matrix4 *out, Matrix4 *in);
void xglVectorMulMat(Vector4 *dst, Matrix4 matrix, Vector4 *src);
void xglCurSetRotateZ(float angle);
void xglVectorAddXYZ(Vector4 *out, Vector4 *first, Vector4 *second);
void tiMRPackageAdvanceAnim(TiMRPackage *package);
void tiMRPackageAdvanceAnimUnwrapped(TiMRPackage *package);
void tiMRPackageAdvanceFaceAnim(TiMRPackage *package);
void tiMRPackageAdvanceFaceAnimUnwrapped(TiMRPackage *package);
void XenoActorUpdateShadowFade(XenoActor *actor);
void XenoActorShiftJoints(XenoActor *actor, int shiftDirection, int moveX, int moveY, int moveZ);

/* Advances the actor one frame: rebuilds its matrix stack, updates the joint rest rows and the root vector (vector70) from the
 * joint matrices, steps the motion of packages A and B, runs the sweep, fade and part-fade updates and recurses into the children. */
void XenoActorUpdateTree(XenoActor *actor) {
    Matrix4 stackMatrix;
    Matrix4 inverseMatrix;
    Vector4 posDelta;
    Vector4 angleDelta;
    Vector4 angles;
    Vector4 jointDelta;
    float fpOne;
    Vector4 *localPosition;
    float fpZero;
    unsigned char *subPack;
    XenoRsrcHeader *resourceHeader;
    int isActive;
    int hasSolver;
    XenoHrc *hrc;
    unsigned int i;
    Vector4 *previousPosition;
    Vector4 *position;
    XenoActor *child;
    XenoActor **childSlot;
    int remaining;

    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 1684);
    }
    hasSolver = 0;
    isActive = 1;
    actor->drawFlags &= 0xFDFFFFFF;
    resourceHeader = (XenoRsrcHeader *) actor->rsrc[XAct_Rsrc_MDL];
    XenoActorClearResetBits(actor);
    if (resourceHeader != 0) {
        subPack = BYTE_OFFSET(resourceHeader, resourceHeader->subPackOffset);
        hasSolver = *(int *) (subPack + 0xF8) != 0;
    }
    actor->animTime += actor->unmodeled_0ac;
    if (actor->pLocalMat == 0 || (actor->resetFlags & 0x2000)) {
        isActive = 0;
    } else if (actor->resetFlags & 0x8000) {
        if (actor->resetFlags & 0x10000) {
            isActive = 0;
        }
    }

    if (isActive) {
        XenoActorPushMatrix(actor);
        hrc = actor->pHrcData;
        if (hrc->jointRecordCount != 0) {
            if (actor->resetFlags & 0x1000) {
                XenoActorStateA(actor)->motionFlags |= 0x100;
            } else {
                XenoActorStateA(actor)->motionFlags &= ~0x100;
            }
            actor->resetFlags &= ~0x1000;
            position = &actor->position;
            previousPosition = &actor->previousPosition;
            xglMatrixStackUnit();
            xglMatrixStackTrans(position);
            xglMatrixStackRotZ(actor->rotation.z);
            xglMatrixStackRotY(actor->rotation.y);
            xglMatrixStackRotX(actor->rotation.x);
            xglMatrixStackScale(&actor->scale);
            xglMatrixStackSave(stackMatrix);
            xglMatrixInverse(&inverseMatrix, &stackMatrix);
            xglVectorMulMat(&posDelta, inverseMatrix, previousPosition);
            posDelta.x *= 0.15f;
            posDelta.y *= 0.15f;
            posDelta.z *= 0.15f;
            QuadwordCopy(&angles, &actor->rotation);
            while (angles.x < 0.0f) {
                angles.x = angles.x + 6.2831855f;
            }
            while (angles.y < 0.0f) {
                angles.y = angles.y + 6.2831855f;
            }
            while (angles.z < 0.0f) {
                angles.z = angles.z + 6.2831855f;
            }
            if ((actor->resetFlags & 0x800) == 0) {
                angleDelta.x = actor->angle[0] - angles.x;
                angleDelta.y = actor->angle[1] - angles.y;
                angleDelta.z = actor->angle[2] - angles.z;
                xglCurSetRotateZ(angleDelta.z);
                xglCurMulRotateY(angleDelta.y);
                xglCurMulRotateX(angleDelta.x);
                for (i = 0; i < actor->pHrcData->jointRecordCount; i++) {
                    xglVectorAddXYZ((Vector4 *) actor->jointRecords[i].rest,
                                    (Vector4 *) actor->jointRecords[i].rest, &posDelta);
                    xglCurApplyVector(&jointDelta, &actor->jointRecords[i].translation.vector);
                    jointDelta.x = (jointDelta.x - actor->jointRecords[i].translation.vector.x) * 0.3f;
                    jointDelta.y = (jointDelta.y - actor->jointRecords[i].translation.vector.y) * 0.3f;
                    jointDelta.z = (jointDelta.z - actor->jointRecords[i].translation.vector.z) * 0.3f;
                    Vu0AddVector(actor->jointRecords[i].rest, actor->jointRecords[i].rest, &jointDelta);
                }
            }
            QuadwordCopy(&actor->previousPosition, &actor->position);
            QuadwordCopy(actor->angle, &angles);
            actor->resetFlags &= ~0x800;
        }
        if (actor->resetFlags & 0x200) {
            XenoActorResetChannelFlags(actor);
            actor->resetFlags &= ~0x200;
        }
        tiMRStateSetPosition(XenoActorStateA(actor), actor->frame);
        tiMRStateSetPosition(XenoActorStateB(actor), actor->selectorRangeMin);
        XenoActorApplyRequestedMode(actor);
        if (actor->resetFlags & 0x400) {
            XenoActorShiftJoints(actor, 1, 1, 1, 1);
            actor->resetFlags &= ~0x400;
        }
        actor->vector70.x = actor->jointMatrices[1].m[3][0];
        actor->vector70.y = actor->jointMatrices[1].m[3][1];
        actor->vector70.z = actor->jointMatrices[1].m[3][2];
        actor->vector70.w = 1.0f;
        XenoActorUpdateResetKeyHits(actor);
    } else {
        if (hasSolver && !(actor->resetFlags & 0x2000)) {
            tiMRStateSetPosition(XenoActorStateA(actor), actor->frame);
            tiMRStateSetPosition(XenoActorStateB(actor), actor->selectorRangeMin);
            XenoActorApplyRequestedMode(actor);
            actor->resetFlags &= ~0x200;
            /* kept: fpZero and fpOne are loaded before the stores (decides the emitted order) */
            fpZero = 0.0f;
            fpOne = 1.0f;
            actor->vector70.z = fpZero;
            actor->vector70.y = fpZero;
            actor->vector70.x = fpZero;
            actor->vector70.w = fpOne;
        } else if (actor->jointMatrices != 0 && actor->pLocalMat != 0 && !(actor->resetFlags & 0x200)) {
            actor->vector70.x = actor->jointMatrices[1].m[3][0];
            actor->vector70.y = actor->jointMatrices[1].m[3][1];
            actor->vector70.z = actor->jointMatrices[1].m[3][2];
            actor->vector70.w = 1.0f;
        } else {
            /* kept: fpZero and fpOne are loaded before the stores (decides the emitted order) */
            fpZero = 0.0f;
            fpOne = 1.0f;
            actor->vector70.z = fpZero;
            actor->vector70.y = fpZero;
            actor->vector70.x = fpZero;
            actor->vector70.w = fpOne;
        }
    }

    actor->localPosition = actor->position;
    if ((((actor->pHrcData && (actor->motionKeys[0] || actor->motionKeys[1])) || hasSolver) ||
         (actor->unmodeled_63c != 0)) &&
        !(actor->resetFlags & 0x2000)) {
        ((DoublewordVector4 *) &actor->localPosition)->words[0] =
            ((DoublewordVector4 *) &actor->vector70)->words[0];
        ((DoublewordVector4 *) &actor->localPosition)->words[1] =
            ((DoublewordVector4 *) &actor->vector70)->words[1];
        actor->localPosition.y = 0.0f;
        localPosition = &actor->localPosition;
        xglVectorScaleXYZ(&angleDelta, localPosition, 1.0f / actor->scale.x);
        angleDelta.w = 1.0f;
        xglVectorMulMat(localPosition, actor->localMatrix, &angleDelta);
        QuadwordCopy(&angleDelta, localPosition);
        ((DoublewordVector4 *) localPosition)->words[0] = ((DoublewordVector4 *) &angleDelta)->words[0];
        ((DoublewordVector4 *) &actor->localPosition)->words[1] =
            ((DoublewordVector4 *) &angleDelta)->words[1];
        if ((actor->resetFlags & 1) == 0) {
            if (actor->resetFlags & 2) {
                tiMRPackageAdvanceAnimUnwrapped((TiMRPackage *) XenoActorPackageB(actor));
            } else {
                tiMRPackageAdvanceAnim((TiMRPackage *) XenoActorPackageB(actor));
            }
            actor->frame = ((XenoMotionState *) XenoActorStateA(actor))->frame;
        }
    }
    if (actor->pHrcData && ((actor->motionKeys[2] || actor->motionKeys[3])) &&
        !(actor->resetFlags & 0x2000)) {
        if (!(actor->resetFlags & 4)) {
            if (actor->resetFlags & 8) {
                tiMRPackageAdvanceFaceAnimUnwrapped((TiMRPackage *) XenoActorPackageB(actor));
            } else {
                tiMRPackageAdvanceFaceAnim((TiMRPackage *) XenoActorPackageB(actor));
            }
            actor->selectorRangeMin = ((XenoMotionState *) XenoActorStateB(actor))->frame;
        }
    }

    XenoActorUpdateClipSweep(actor);
    XenoActorUpdateDistanceFade(actor);
    XenoActorUpdateShadowFade(actor);
    XenoActorUpdatePartDistanceFade(actor);
    childSlot = actor->children;
    remaining = 7;
    do {
        child = *childSlot;
        childSlot++;
        if (child != 0) {
            XenoActorUpdateTree(child);
        }
        remaining--;
    } while (remaining >= 0);
}

/* One 0x30-byte item of the HRC table: a radius word and the ring data drawn with it. */
typedef struct XenoHrcItem {
    unsigned char unk_00[4];
    float radius;
    unsigned char unk_08[0x18];
    unsigned char ring[0x10];
} XenoHrcItem;

/* Draws each item of the HRC table at actor+0x630 (0x30 bytes each, from its dataOffset) at the item's weight through tiDrawCollisionDrawObjectRing. */
void XenoActorDrawCollisionRings(XenoActor *actor) {
    XenoHrc *hrcData;
    unsigned int hrcItemIndex;
    XenoHrcItem *hrcItem;

    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 0x77D);
    }
    hrcData = actor->pHrcData;
    hrcItemIndex = 0;
    if (hrcData != 0) {
        hrcItem = (XenoHrcItem *) BYTE_OFFSET(hrcData, hrcData->dataOffset);
        if (hrcData->count != 0) {
            do {
                tiDrawCollisionDrawObjectRing(hrcItem->radius, hrcItem->ring,
                                              (const char *) xenoActorHrcItemLabel);
                hrcItemIndex++;
                hrcItem++;
            } while (hrcItemIndex < actor->pHrcData->count);
        }
    }
}

int tiMRPackageGetNodeMatrix(Vector4 *block, void *arg);
void xglMatrixMul(XenoMatrix *dst, XenoMatrix *a, XenoMatrix *b);

/* Multiplies matrix by the override matrix, or by the local matrix when none is set, for the node named nodeKey. Returns 0 and leaves matrix alone when the node is not found. */
int XenoActorMulMatrix(XenoActor *actor, void *nodeKey, XenoMatrix *matrix) {
    if (tiMRPackageGetNodeMatrix(&actor->motionPack, nodeKey) == 0) {
        return 0;
    }
    if (actor->overrideMatrix != 0) {
        xglMatrixMul(matrix, matrix, actor->overrideMatrix);
    } else {
        xglMatrixMul(matrix, matrix, XenoActorLocalMatrix(actor));
    }
    return 1;
}

int tiMRPackageGetNodePoint(Vector4 *block, void *arg);

/* Transforms vector by the override matrix, or by the local matrix when none is set, for the node named nodeKey. Returns 0 and leaves vector alone when the node is not found. */
int XenoActorMulVector(XenoActor *actor, void *nodeKey, Vector4 *vector) {
    if (tiMRPackageGetNodePoint(&actor->motionPack, nodeKey) == 0) {
        return 0;
    }
    if (actor->overrideMatrix != 0) {
        xglVectorMulMat(vector, actor->overrideMatrix, vector);
    } else {
        xglVectorMulMat(vector, actor->localMatrix, vector);
    }
    return 1;
}

void xglMatrixStackLoad(Matrix4 matrix);
void xglMatrixStackMul(Matrix4 matrix);

/* Builds the actor transform on the matrix stack from its parent (or from itself), saves it in localMatrix and concatenates
 * the override matrix; a slot of 2 or more also multiplies by the parent's joint matrix and the pack's joint matrix. */
void XenoActorPushMatrix(XenoActor *actor) {
    XenoActor *transformOrigin;
    PxyModelHeader *pack;

    transformOrigin = actor->parent;
    xglMatrixStackUnit();
    if (transformOrigin == 0) {
        transformOrigin = actor;
    }
    xglMatrixStackTrans(&transformOrigin->position);
    xglMatrixStackRotZ(transformOrigin->rotation.z);
    xglMatrixStackRotY(transformOrigin->rotation.y);
    xglMatrixStackRotX(transformOrigin->rotation.x);
    xglMatrixStackScale(&transformOrigin->scale);
    xglMatrixStackTrans(&transformOrigin->vector60);
    xglMatrixStackSave(actor->localMatrix);
    if (actor->overrideMatrix != 0) {
        xglMatrixMul(XenoActorLocalMatrix(actor), XenoActorLocalMatrix(actor), actor->overrideMatrix);
    }
    if (XenoActorSlotIndex(actor) >= 2 && actor->parent != 0 && actor->parent->jointMatrices != 0) {
        pack = XenoActorModelPack(actor->parent);
        xglMatrixStackLoad(actor->localMatrix);
        xglMatrixStackMul(actor->parent->jointMatrices[XenoActorSlotIndex(actor)].m);
        xglMatrixStackMul(((XenoMatrix *)(BYTE_OFFSET(pack, pack->jointMatrixOffset)))[XenoActorSlotIndex(actor) - 2].m);
        xglMatrixStackSave(actor->localMatrix);
    }
}

void tiMRPackageSetSolverPassCount(TiMRPackage *pMRPackage, int value);

/* Sets the first word of package B (shadowB) of the actor. */
void XenoActorSetSolverPasses(XenoActor *actor, int value) {
    tiMRPackageSetSolverPassCount(XenoActorPackageB(actor), value);
}

void tiMRPackageSetVectorUniform(TiMRPackage *pMRPackage, float value);

/* Sets the uniform scale of package B (shadowB) of the actor to value. */
void XenoActorSetVectorUniform(XenoActor *actor, float value) {
    tiMRPackageSetVectorUniform(XenoActorPackageB(actor), value);
}

void tiMRPackageSetVector(TiMRPackage *pMRPackage, float x, float y, float z);

/* Sets the scale vector of package B (shadowB) of the actor. */
void XenoActorSetVector(XenoActor *actor, float x, float y, float z) {
    tiMRPackageSetVector(XenoActorPackageB(actor), x, y, z);
}

void pxySetClipPlaneWithAngle(Vector4 *plane, Vector4 *angle, Vector4 *rotation);
void pxyAddClipPlanePair(Vector4 *plane, Vector4 *angle);
void pxySetBreakup(Vector4 *plane, Vector4 *angle, int maskedPlaneCount, float x, float y, float z, u32 *planeMask);
void xenoActorLightBindActor(XenoActor *actor, unsigned char *data);
void tiDrawJointDrawActor(XenoActor *actor, XenoMatrix *joints, XenoMatrix *localMatrix);
void pxySetShadowMode(int mode, float a, float b, float c);
void pxySetTrackCallerValues(float x, float y);
void pxySetPlaneParams(float a, float b);
void pxySetJointMatrices(XenoMatrix *joints, XenoMatrix *global);
void pxySetMotionGlobalMatrices(XenoMatrix *global);
void nmlModelSetFogDist(float fogNear, float fogFar, float fogMin, float fogMax);
void nmlModelSetFogCol(void *color);
void nmlModelSetLight(XglLightSet *light);
void nmlModelSetScale(const Vector4 *scale);
void nmlModelSetSortOffset(float value);
void nmlModelSetHideMask(void *visibility);
void nmlModelSetTransparency(float value);
void nmlModelSetStencil(int value);
void nmlModelSetZwrite(int value);
void nmlModelSetFlagBit40(void);
void nmlModelSetFlagBit80000(void);
void nmlModelSetFlagBit200000(void);
void nmlModelSetDrawMatrix(float matrix[4][4]);
void nmlModelSetTexture(void *texture);
void nmlModelSetPartStrengths(void *mode);
void *xglPacketReserve(int size);
void pxySetModelPosition(Vector4 *position);
void pxySetAnimTime(float value);
void pxyAddRenderLevel(int level);
int pxySubmitModel(PxyModelHeader *pack);
void pxySetReceiverPartList(unsigned char *block);
void pxySetParentModel(void *light);
void pxyAbortModel(void);
void pxyEnableRenderFlag10000(void);
void pxyEnableRenderFlag20000(void);
void pxyEnableRenderFlag40000(void);
void pxyHideModel(void);
int pxyIsModelHidden(void);
void pxyStateSetFlag3E4Bit3(void);
void pxySetStateFlag4(void);
void pxyRenderStatusSetBit10(void);
void tiMotionUpdateVisibility(TiMRPackage *pMRPack, unsigned char *pVisible);

/* Draws one actor: sets the alpha and distance fade of its parts and shadow, then the joint matrices, focus and clip planes,
 * submits its model pack and draws its children. Returns early when the alpha reaches zero or the record is not a pxy model. */
void XenoActorDrawMotion(XenoActor *actor) {
    int keepDepthWrite;
    int renderLevel;
    float drawAlpha;
    float distanceFade;
    float alphaFactor;
    PxyModelHeader *pack;
    PxyModelHeader *submitPack;
    XenoMatrix *focusMatrix;
    XenoActor *child;
    unsigned char *visibility;
    XenoMatrix *localMatrix;
    int i;

    keepDepthWrite = 0;
    drawAlpha = 1.0f;
    distanceFade = 1.0f;
    alphaFactor = 1.0f;

    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 2061);
    }
    {
        int flags;

        flags = actor->drawFlags & ~0x20000000;
        actor->drawFlags = flags;
        if (flags & 0x6) {
            actor->drawFlags = flags & ~0x2;
            return;
        }
    }
    XenoActorPushMatrix(actor);
    if (actor->jointMatrices != 0 && (actor->attr & 0x2)) {
        if (actor->pHrcData == 0) {
            assertFailed(gXenoActorAssertHrcData, gXenoActorSourceFile, 2079);
        }
        if (actor->jointMatrices == 0) {
            assertFailed(gXenoActorAssertMotionGlobalMat, gXenoActorSourceFile, 2080);
        }
        tiDrawJointDrawActor(actor, actor->jointMatrices, XenoActorLocalMatrix(actor));
        if (actor->attr & 0x4) {
            XenoActorDrawCollisionRings(actor);
        }
    }
    if (actor != 0 && (pack = XenoActorModelPack(actor)) != 0 && (*(u64 *) pack & 0xFFFFFF) == XENO_PXY_TAG) {
        localMatrix = XenoActorLocalMatrix(actor);
        nmlModelSetDrawMatrix(localMatrix->m);
        nmlModelSetScale(&actor->scale);
        if (((unsigned char *) &actor->sourceBlock)[0] != 0xFF) {
            pxySetReceiverPartList((unsigned char *) &actor->sourceBlock);
        }
        if (actor->parent != 0) {
            pxySetParentModel(XenoActorModelPack(actor->parent));
            if (actor->parent->drawFlags & 0x08008000) {
                if (actor->parent->alphaScale < 1.0f) {
                    drawAlpha = actor->parent->alphaScale;
                    keepDepthWrite = 1;
                    if (drawAlpha <= 0.0f) {
                        pxyAbortModel();
                        return;
                    }
                }
            }
        } else {
            if (actor->drawFlags & 0x8) {
                xenoActorLightBindActor(actor, (unsigned char *) &actor->localPosition);
                nmlModelSetLight((XglLightSet *) &actor->light);
                if (actor->light.intensity > 0.0f) {
                    actor->drawFlags |= 0x20;
                } else {
                    actor->drawFlags &= ~0x20;
                }
                if (actor->drawFlags & 0x20) {
                    nmlModelSetFlagBit40();
                }
            }
            if (actor->drawFlags & 0x200000) {
                nmlModelSetFlagBit80000();
            }
            if (actor->drawFlags & 0x08008000) {
                if (actor->alphaScale < 1.0f) {
                    drawAlpha = actor->alphaScale;
                    keepDepthWrite = 1;
                    if (drawAlpha <= 0.0f) {
                        pxyAbortModel();
                        return;
                    }
                }
            }
        }
        if (actor->drawFlags & 0x1) {
            if (gXenoActorSuppressFogFlag == 0) {
                nmlModelSetFogCol(&actor->colorBlock);
                nmlModelSetFogDist(actor->fogDistances[0], actor->fogDistances[1], actor->fogDistances[2], actor->fogDistances[3]);
            }
        }
        if (actor->drawFlags & 0x30000) {
            int *rangeEntry;

            rangeEntry = (int *) ((unsigned char *) pack + pack->rangeOffset);
            if (rangeEntry[6] != 0) {
                keepDepthWrite = 1;
            }
            if (actor->drawFlags & 0x20000) {
                distanceFade = actor->cameraFalloff;
            }
            if (actor->drawFlags & 0x10000) {
                alphaFactor = actor->alpha;
            }
        }
        drawAlpha = drawAlpha * distanceFade * alphaFactor;
        if (drawAlpha <= 0.0f) {
            pxyAbortModel();
            return;
        }
        if (drawAlpha < 1.0f) {
            nmlModelSetStencil(1);
            if (keepDepthWrite != 0) {
                nmlModelSetZwrite(1);
            }
            nmlModelSetTransparency(drawAlpha);
        }
        if (actor->drawFlags & 0x400000) {
            pxyEnableRenderFlag10000();
        }
        visibility = (unsigned char *) actor->visibility;
        if (actor->drawFlags & 0x1000000) {
            pxyEnableRenderFlag20000();
        }
        nmlModelSetHideMask(visibility);
        nmlModelSetSortOffset(actor->unmodeled_0fc);
        {
            Vector4 modelPosition;

            modelPosition = actor->vector70;
            modelPosition.y = modelPosition.y + actor->unmodeled_118;
            pxySetModelPosition(&modelPosition);
        }
        if (actor->resetFlags & 0x80) {
            nmlModelSetFlagBit200000();
        }
        if (actor->drawFlags & 0x200) {
            pxyHideModel();
        }
        if (actor->pLocalMat != 0) {
            actor->unmodeled_124 = actor->vector70.y;
            actor->unmodeled_128 = ((XenoMatrix *) actor->pLocalMat)->m[3][1] - 0.5f;
        }
        if (0.0f < actor->unmodeled_0a0 * actor->unmodeled_13c &&
            ((actor->drawFlags & 0x4000) == 0 || 0.7f <= actor->cameraFalloff)) {
            switch (actor->shadowKind) {
            case 1:
                pxySetShadowMode(1, actor->unmodeled_0a0 * actor->unmodeled_13c, actor->unmodeled_0f8,
                                 actor->unmodeled_12c);
                if (actor->shadowPlaneA != 0.0f || actor->shadowPlaneB != 0.0f) {
                    pxySetPlaneParams(actor->shadowPlaneA, actor->shadowPlaneB);
                } else {
                    float planeScale;

                    planeScale = 1.0f;
                    if (3.0f <= pack->sphere.w) {
                        planeScale = 5.0f;
                    }
                    pxySetPlaneParams(actor->unmodeled_124 * planeScale, actor->unmodeled_128 * planeScale);
                }
                break;
            case 9:
                pxySetShadowMode(5, actor->unmodeled_0a0 * actor->unmodeled_13c, actor->unmodeled_0f8,
                                 actor->unmodeled_12c);
                break;
            case 8:
                pxySetShadowMode(4, actor->unmodeled_0a0 * actor->unmodeled_13c, actor->unmodeled_0f8,
                                 actor->unmodeled_12c);
                pxySetPlaneParams(actor->shadowPlaneA, actor->shadowPlaneB);
                break;
            case 2:
                pxySetShadowMode(2, actor->unmodeled_0a0 * actor->unmodeled_13c, actor->unmodeled_0f8,
                                 actor->unmodeled_12c);
                break;
            case 3:
                pxySetShadowMode(3, actor->unmodeled_0a0 * actor->unmodeled_13c, actor->unmodeled_0f8,
                                 actor->unmodeled_12c);
                break;
            default:
                break;
            }
        }
        if (actor->pHrcData != 0) {
            XenoHrc *hrc;
            PxyModelHeader *hrcPack;

            hrcPack = XenoActorModelPack(actor);
            hrc = actor->pHrcData;
            if (hrc->numTransform - 1 < (unsigned int) hrcPack->nJointMatrix) {
                assertFailed(gXenoActorAssertJointMatrixCount, gXenoActorSourceFile, 2327);
            }
            if (hrcPack->nJointMatrix != 0) {
                XenoMatrix *packet;
                XenoMatrix *srcMatrices;

                packet = (XenoMatrix *) xglPacketReserve(hrcPack->nJointMatrix * 4);
                srcMatrices = (XenoMatrix *) ((unsigned char *) hrcPack + hrcPack->jointMatrixOffset);
                for (i = 0; i < hrcPack->nJointMatrix; i++) {
                    xglMatrixMul(packet + i, actor->jointMatrices + i + 2, srcMatrices + i);
                }
                pxySetJointMatrices(packet, actor->jointMatrices + 2);
                pxySetMotionGlobalMatrices(actor->jointMatrices + 2);
            }
            if (actor->attr & 0x4) {
                XenoActorDrawCollisionRings(actor);
            }
            tiMotionUpdateVisibility(XenoActorPackageB(actor), visibility);
            if ((actor->drawFlags & 0x100) == 0) {
                if (actor->pHrcData->focus == 0) {
                    actor->focusX = 0.0f;
                    actor->focusY = 0.0f;
                } else {
                    if (actor->pHrcData->flags & 0x4) {
                        focusMatrix =
                            (XenoMatrix *) ((unsigned char *) actor->focusMatrices +
                                            ((actor->pHrcData->leadCountA + actor->pHrcData->leadCountB +
                                              actor->pHrcData->leadCountC)
                                             << 6));
                        actor->drawFlags |= 0x40;
                        actor->focusX = focusMatrix->m[3][2];
                        actor->focusY = focusMatrix->m[3][1];
                    } else {
                        actor->focusX = 0.0f;
                        actor->focusY = 0.0f;
                    }
                }
            }
        }
        if (actor->rsrc[1] != 0) {
            nmlModelSetTexture((void *) actor->rsrc[1]);
        }
        if ((actor->drawFlags & 0x141801C0) != 0 || actor->sweepActive != 0) {
            if (actor->drawFlags & 0x4000000) {
                pxyEnableRenderFlag40000();
            }
            if (actor->drawFlags & 0x140) {
                pxySetTrackCallerValues(actor->focusX, actor->focusY);
                actor->drawFlags &= ~0x40;
                actor->drawFlags &= ~0x100;
            }
            if (actor->drawFlags & 0x80) {
                pxySetTrackCallerValues(actor->unmodeled_0f8, actor->unmodeled_0fc);
            }
            if (actor->drawFlags & 0x80000) {
                nmlModelSetStencil(1);
                nmlModelSetZwrite(1);
                nmlModelSetTransparency(actor->alpha);
                pxySetClipPlaneWithAngle(&actor->clipPlaneA, &actor->clipPlaneB,
                                         &actor->clipRotation);
                actor->drawFlags &= ~0x80000;
            } else if (actor->drawFlags & 0x100000) {
                pxyAddClipPlanePair(&actor->clipPlaneA, &actor->clipPlaneB);
                pxyAddClipPlanePair(&actor->clipPlaneSecondA, &actor->clipPlaneSecondB);
                actor->drawFlags &= ~0x100000;
            }
            if (actor->sweepActive != 0) {
                if (pack->flags & 0x2000) {
                    unsigned char *geometry;
                    int geometryIndex;

                    geometry = (unsigned char *) pack + pack->geometryOffset;
                    memset(actor->geometryMask, 0, sizeof(actor->geometryMask));
                    for (geometryIndex = 0; geometryIndex < pack->geometryCount; geometryIndex++) {
                        if (*(u32 *) (geometry + 0x20) & 0x100000) {
                            actor->geometryMask[geometryIndex >> 5] |= 1 << (geometryIndex & 0x1F);
                        }
                        geometry += 0x70;
                    }
                }
                pxySetBreakup(&actor->clipPlaneA, &actor->clipPlaneB, actor->sweepActive,
                                      actor->clipValue, actor->clipPlaneScale, actor->clipValue3,
                                      actor->geometryMask);
            }
            if (actor->drawFlags & 0x10000000) {
                pxyRenderStatusSetBit10();
            }
        }
        renderLevel = actor->renderLevel;
        if (actor->drawFlags & 0x40000) {
            renderLevel = renderLevel | 0x2;
        }
        submitPack = XenoActorModelPack(actor);
        if (actor->drawFlags & 0x800) {
            pxySetStateFlag4();
        }
        if (actor->drawFlags & 0x1000) {
            pxyStateSetFlag3E4Bit3();
        }
        if (actor->drawFlags & 0x2000) {
            pxyStateSetDirty();
            renderLevel = renderLevel | 0x40;
        }
        if ((actor->drawFlags & 0x80000000) != 0) {
            pxyForceCameraVisibleSet();
        }
        pxySetAnimTime(actor->animTime);
        pxyAddRenderLevel(renderLevel);
        pxySubmitModel(submitPack);
        if (pxyIsModelHidden() != 0) {
            if ((actor->drawFlags & 0x80000000) == 0) {
                actor->resetFlags |= 0x10000;
            }
        } else {
            actor->resetFlags &= ~0x10000;
        }
        if (submitPack->subPackOffset != 0) {
            pxySetParentModel(submitPack);
            nmlModelSetDrawMatrix(localMatrix->m);
            if (actor->drawFlags & 0x1) {
                if (gXenoActorSuppressFogFlag == 0) {
                    nmlModelSetFogCol(&actor->colorBlock);
                    nmlModelSetFogDist(actor->fogDistances[0], actor->fogDistances[1], actor->fogDistances[2], actor->fogDistances[3]);
                }
            }
            if (actor->drawFlags & 0x8) {
                nmlModelSetLight((XglLightSet *) &actor->light);
            }
            if (actor->rsrc[1] != 0) {
                nmlModelSetTexture((void *) actor->rsrc[1]);
            }
            if (actor->drawFlags & 0x10000) {
                nmlModelSetStencil(1);
                nmlModelSetZwrite(1);
                nmlModelSetTransparency(actor->alpha);
                if (actor->alpha <= 0.0f) {
                    pxyAbortModel();
                    return;
                }
            } else if (actor->drawFlags & 0x40000000) {
                nmlModelSetPartStrengths(actor->partAlpha);
                nmlModelSetTransparency(1.0f);
            }
            nmlModelSetHideMask(actor->subVisibility);
            pxySetAnimTime(actor->animTime);
            pxyAddRenderLevel(renderLevel);
            pxySubmitModel((PxyModelHeader *) ((unsigned char *) submitPack + submitPack->subPackOffset));
        }
    }
    for (i = 0; i < 8; i++) {
        child = actor->children[i];
        if (child != 0) {
            XenoActorDrawMotion(child);
        }
    }
}

/* Sets the shadow plane parameters (shadowPlaneA, shadowPlaneB) of every active record. */
void XenoActorSetShadowPlanes(float planeA, float planeB) {
    int i;

    for (i = 0; i < XenoActorPoolCount; i++) {
        XenoActor *actor = ((XenoActor **) XenoActorActiveTable)[i];
        if (actor != 0) {
            actor->shadowPlaneA = planeA;
            actor->shadowPlaneB = planeB;
        }
    }
}

/* XenoActorReleaseAll: releases every record in the active table. */
void XenoActorReleaseAll(void) {
    int activeIndex;
    XenoActor *activeRecord;

    activeIndex = 0;
    if (XenoActorPoolCount > 0) {
        do {
            activeRecord = XenoActorActiveTable[activeIndex];
            activeIndex += 1;
            if (activeRecord != 0) {
                XenoActorRelease(activeRecord);
            }
        } while (activeIndex < XenoActorPoolCount);
    }
}

/* Per-frame update of the active records: XenoActorUpdateJointAttach for every live record without drawFlags 0x400, then, unless the hold
 * flag is set, XenoActorUpdateTree for every live root record (no parent) without drawFlags 0x400. */
void XenoActorDoit(void) {
    XenoActor *actor;
    int i;

    i = 0;
    if (XenoActorPoolCount > 0) {
        do {
            actor = XenoActorActiveTable[i];
            i++;
            if (actor != 0 && !(actor->attr & 0x8) && (actor->drawFlags & 0x400) == 0) {
                XenoActorUpdateJointAttach(actor);
            }
        } while (i < XenoActorPoolCount);
    }
    if (XenoActorHoldFlag == 0) {
        i = 0;
        if (XenoActorPoolCount > 0) {
            do {
                actor = XenoActorActiveTable[i];
                i++;
                if (actor != 0 && !(actor->attr & 0x8) && !(actor->drawFlags & 0x400) && !actor->parent) {
                    XenoActorUpdateTree(actor);
                }
            } while (i < XenoActorPoolCount);
        }
    }
}

void ACT_DrawShadowBegin(void);
void ACT_DrawShadowEnd(void);
void actorDrawShadowByType(XenoActor *actor);

/* Draws the root records of the active table (XenoActorDrawMotion), then their shadows when one has shadow mode 6 or 7
 * (ACT_DrawShadowBegin and ACT_DrawShadowEnd around actorDrawShadowByType). Clears gXenoActorSuppressFogFlag at the end. */
void XenoActorDisp(void) {
    int i;
    int drawShadows;
    XenoActor *actor;

    drawShadows = 0;
    pxyAbortModel();
    for (i = 0; i < XenoActorPoolCount; i++) {
        actor = ((XenoActor **) XenoActorActiveTable)[i];
        if (actor != 0 && !(actor->attr & 0x8) && actor->parent == 0) {
            XenoActorDrawMotion(actor);
            if (0.0f < actor->unmodeled_0a0 * actor->unmodeled_13c) {
                if ((unsigned short) (actor->shadowKind - 6) < 2) {
                    drawShadows = 1;
                }
            }
        }
    }
    if (drawShadows) {
        ACT_DrawShadowBegin();
        for (i = 0; i < XenoActorPoolCount; i++) {
            actor = ((XenoActor **) XenoActorActiveTable)[i];
            if (actor != 0 && !(actor->attr & 0x8)) {
                actorDrawShadowByType(actor);
            }
        }
        ACT_DrawShadowEnd();
    }
    gXenoActorSuppressFogFlag = 0;
}

/* Returns the index of the first geometry entry (112 bytes each, from the model pack's geometryOffset) whose name matches partName; -1 when none matches or the record has no pxy model. */
int XenoActorFindPart(XenoActor *actor, const char *partName) {
    PxyModelHeader *partPack;
    unsigned char *partGeometryEntry;
    int i;

    if (actor != 0 && partName != 0) {
        partPack = XenoActorModelPack(actor);
        if (partPack != 0 && (*(u64 *)partPack & 0xFFFFFF) == XENO_PXY_TAG) {
            partGeometryEntry = BYTE_OFFSET(partPack, partPack->geometryOffset);
            i = 0;
            if (partPack->geometryCount > 0) {
                for (; i < partPack->geometryCount; i++) {
                    if (strcmp(partGeometryEntry, partName) == 0) {
                        return i;
                    }
                    partGeometryEntry += 112;
                }
            }
        }
    }
    return -1;
}

/* Sets the visibility bit of the first geometry entry named partName (sub-pack first, then the main pack). Returns 1 when a part matched, otherwise 0. */
int XenoActorHidePart(XenoActor *actor, const char *partName) {
    PxyModelHeader *pack;
    PxyModelHeader *subPack;
    unsigned char *geom;
    unsigned char *subGeom;
    int i;

    if (actor != 0 && partName != 0 && (pack = XenoActorModelPack(actor)) != 0 && (*(u64 *)pack & 0xFFFFFF) == XENO_PXY_TAG) {
        geom = BYTE_OFFSET(pack, pack->geometryOffset);
        if (pack->subPackOffset != 0) {
            subPack = (PxyModelHeader *)BYTE_OFFSET(pack, pack->subPackOffset);
            subGeom = BYTE_OFFSET(subPack, subPack->geometryOffset);
            for (i = 0; i < subPack->geometryCount; i++) {
                if (strcmp(subGeom, partName) == 0) {
                    actor->subVisibility[i >> 5] |= 1 << (i & 31);
                    return 1;
                }
                subGeom += 112;
            }
        }
        for (i = 0; i < pack->geometryCount; i++) {
            if (strcmp(geom, partName) == 0) {
                actor->visibility[i >> 5] |= 1 << (i & 31);
                return 1;
            }
            geom += 112;
        }
    }
    return 0;
}

/* Clears the visibility bit of the first geometry entry named partName (sub-pack first, then the main pack). Returns 1 when a part matched, otherwise 0. */
int XenoActorShowPart(XenoActor *actor, const char *partName) {
    PxyModelHeader *pack;
    PxyModelHeader *subPack;
    unsigned char *geom;
    unsigned char *subGeom;
    int i;

    if (actor != 0 && partName != 0 && (pack = XenoActorModelPack(actor)) != 0 && (*(u64 *)pack & 0xFFFFFF) == XENO_PXY_TAG) {
        geom = BYTE_OFFSET(pack, pack->geometryOffset);
        if (pack->subPackOffset != 0) {
            subPack = (PxyModelHeader *)BYTE_OFFSET(pack, pack->subPackOffset);
            subGeom = BYTE_OFFSET(subPack, subPack->geometryOffset);
            for (i = 0; i < subPack->geometryCount; i++) {
                if (strcmp(subGeom, partName) == 0) {
                    actor->subVisibility[i >> 5] &= ~(1 << (i & 31));
                    return 1;
                }
                subGeom += 112;
            }
        }
        for (i = 0; i < pack->geometryCount; i++) {
            if (strcmp(geom, partName) == 0) {
                actor->visibility[i >> 5] &= ~(1 << (i & 31));
                return 1;
            }
            geom += 112;
        }
    }
    return 0;
}

/* Sets reset flag 0x400 so the next frame update shifts the joints with XenoActorShiftJoints. */
void XenoActorRequestJointShift(XenoActor *actor) {
    actor->resetFlags |= 0x400;
}

/* Adds (shiftDirection > 0) or subtracts the root offset vector70 from the translation of every joint record, on each axis whose flag is non-zero. Does nothing without an HRC. */
void XenoActorShiftJoints(XenoActor *actor, int shiftDirection, int moveX, int moveY, int moveZ) {
    XenoHrc *hrcData;
    XenoJointRecord *jointRecordBase;
    u32 i;

    hrcData = actor->pHrcData;
    if (hrcData == 0) {
        return;
    }
    if (shiftDirection > 0) {
        for (i = 0; i < hrcData->jointRecordCount; i++) {
            if (moveX) {
                jointRecordBase = actor->jointRecords;
                jointRecordBase[i].translation.vector.x += actor->vector70.x;
            }
            if (moveY) {
                jointRecordBase = actor->jointRecords;
                jointRecordBase[i].translation.vector.y += actor->vector70.y;
            }
            if (moveZ) {
                jointRecordBase = actor->jointRecords;
                jointRecordBase[i].translation.vector.z += actor->vector70.z;
            }
        }
    } else {
        for (i = 0; i < hrcData->jointRecordCount; i++) {
            if (moveX) {
                jointRecordBase = actor->jointRecords;
                jointRecordBase[i].translation.vector.x -= actor->vector70.x;
            }
            if (moveY) {
                jointRecordBase = actor->jointRecords;
                jointRecordBase[i].translation.vector.y -= actor->vector70.y;
            }
            if (moveZ) {
                jointRecordBase = actor->jointRecords;
                jointRecordBase[i].translation.vector.z -= actor->vector70.z;
            }
        }
    }
}

/* Resets the solver bodies of the actor's package from the hierarchy dynamics: runs XenoActorWrapRotation, then for each dynamics
 * body copies its position to the solver body's position and previous position and sets its accumulator to (0, 0, 0, 1). */
void XenoActorResetSolverBodies(XenoActor *actor) {
    TiMRPackage *package;
    TiHrcDynamics *dynamics;
    TiSolverState *solverBody;
    TiCollEntry *collEntries;
    unsigned int i;
    AlignedVector4 unitVector;

    package = XenoActorPackageB(actor);
    if (package->hrcData == 0) {
        return;
    }
    dynamics = (TiHrcDynamics *) BYTE_OFFSET(package->hrcData, package->hrcData->dynamicsOffset);
    solverBody = package->dynMat;
    XenoActorWrapRotation(actor);
    if (solverBody == 0) {
        return;
    }
    for (i = 0; i < package->hrcData->dynamicsCount; i++) {
        memset(&unitVector, 0, sizeof(unitVector));
        unitVector.w = 1.0f;
        QuadwordCopy(&solverBody[i].position, &dynamics->bodyPosition);
        QuadwordCopy(solverBody[i].previous_position, &dynamics->bodyPosition);
        QuadwordCopy(&solverBody[i].accumulator, &unitVector);
        collEntries = dynamics->entries;
        dynamics = (TiHrcDynamics *) BYTE_OFFSET(collEntries,
                               (dynamics->sphereCount + dynamics->matrixCount + dynamics->capsuleCount) *
                                   sizeof(TiCollEntry));
    }
}

/* Copies position to previousPosition and rotation to angle, wraps the three angles into [0, 2*pi) and sets XENO_FLAG_SKIP_DELTA. */
void XenoActorWrapRotation(XenoActor *actor) {
    QuadwordCopy(&actor->previousPosition, &actor->position);
    QuadwordCopy(actor->angle, &actor->rotation);
    while (actor->angle[0] < 0.0f) {
        actor->angle[0] += 6.2831855f;
    }
    while (actor->angle[1] < 0.0f) {
        actor->angle[1] += 6.2831855f;
    }
    while (actor->angle[2] < 0.0f) {
        actor->angle[2] += 6.2831855f;
    }
    actor->resetFlags |= XENO_FLAG_SKIP_DELTA;
}

/* Moves the actor to its transformed position on the selected axes (moveX, moveY, moveZ) and shifts every joint record
 * back by the actor's offset on those axes. */
void XenoActorApplyRootOffset(XenoActor *actor, int moveX, int moveY, int moveZ) {
    Vector4 point;
    XenoHrc *hrcData;
    XenoJointRecord *jointRecordBase;
    u32 i;

    hrcData = actor->pHrcData;
    XenoActorPushMatrix(actor);
    xglCurMatrixSet(actor->localMatrix);
    xglCurApplyVector(&point, &actor->vector70);
    if (moveX) {
        actor->position.x = point.x;
    }
    if (moveY) {
        actor->position.y = point.y;
    }
    if (moveZ) {
        actor->position.z = point.z;
    }
    for (i = 0; i < hrcData->jointRecordCount; i++) {
        if (moveX) {
            jointRecordBase = actor->jointRecords;
            jointRecordBase[i].translation.vector.x -= actor->vector70.x;
        }
        if (moveY) {
            jointRecordBase = actor->jointRecords;
            jointRecordBase[i].translation.vector.y -= actor->vector70.y;
        }
        if (moveZ) {
            jointRecordBase = actor->jointRecords;
            jointRecordBase[i].translation.vector.z -= actor->vector70.z;
        }
    }
}

/* Sets bit 0x200 of state A. */
void XenoActorSetStateBit200(XenoActor *actor) {
    tiWordSetBits(XenoActorStateA(actor), 512);
}

/* Sets flag 0x10 on the first state, copies the target into the state at +0x590 and shifts the point at +0x5B0 into +0x5A0;
 * with resetFlags bit 0x100, draws the point's axes at 1.5. */
void XenoActorSetFocusTarget(XenoActor *actor, Vector4 *focusPoint) {
    f32 matrix[4][4];

    tiWordSetBits(XenoActorStateA(actor), 16);
    QuadwordCopy(XenoActorFocusVector(actor), focusPoint);
    QuadwordCopy(&actor->focusCopy, &actor->focusSource);
    if (actor->resetFlags & 0x100) {
        xglCurSetTranslate(XenoActorFocusVector(actor));
        xglCurMatrixGet(matrix);
        tiDrawJointDrawAxes(matrix, 1.5f);
    }
}

/* Sets the node index that the aim solver of package B targets (TiMRPackage.targetNode, read by TiMotionSolver). */
void XenoActorSetAimTargetNode(XenoActor *actor, int value) {
    XenoActorPackageB(actor)->targetNode = value;
}

/* Reads the two bounds of entry idx of the slot's range table as ints; 0 when the table or entry is missing or the bounds are inverted. */
int XenoActorGetSlotRange(XenoActor *actor, int motionSlot, unsigned int motionRangeIndex, int *motionRangeStart, int *motionRangeEnd) {
    OffsetTable *motionTable;
    TiOffsetEntry *motionRangeEntry;

    if (actor == 0) {
        assertFailed(gXenoActorExprPact, gXenoActorSourceFile, 2988);
    }
    motionTable = XenoActorSlotTable(actor, motionSlot);
    if (motionTable == 0) {
        return 0;
    }
    if (motionRangeIndex < motionTable->count) {
        motionRangeEntry = (TiOffsetEntry *)BYTE_OFFSET(motionTable, *(motionTable->entryOffsets + motionRangeIndex));
        if (!(motionRangeEntry->rangeMin > motionRangeEntry->rangeMax)) {
            *motionRangeStart = motionRangeEntry->rangeMin;
            *motionRangeEnd = motionRangeEntry->rangeMax;
            return 1;
        }
    }
    return 0;
}

/* XenoActorGetPoolCount: returns the pool count XenoActorPoolCount. */
int XenoActorGetPoolCount(void) {
    return XenoActorPoolCount;
}

/* Calls XenoActorPushMatrix with the actor and vector, sets the matrix at +0xB0 and applies it to the vector through +0x70. */
void XenoActorTransformOffset(XenoActor *actor, Vector4 *vector) {
    XenoActorPushMatrix(actor);
    xglCurMatrixSet(&actor->localMatrix);
    xglCurApplyVector(vector, &actor->vector70);
}

/* Scaffold .bss items of this TU as objects; each run of items that starts off an 8-byte boundary is one object. */
unsigned char XenoActorDefaultPool[60896];
static unsigned char sXenoActorBuffer1952[1952];
static unsigned char sXenoActorBuffer2048[2048];
static unsigned char sXenoActorBuffer25720[25720];
static unsigned char sXenoActorBuffer37768[37768];
static unsigned char sXenoActorBuffer28784[28784];
static unsigned char sXenoActorBuffer36752[36752];
static unsigned char sXenoActorBuffer29312[29312];
XenoActor *gXenoActorActiveTableStorage[128];
unsigned char XenoActorHeapMemory[35712];
static unsigned char sXenoActorBufferFirst65536[65536];
static unsigned char sXenoActorBufferSecond65536[65536];
static unsigned char sXenoActorBufferThird65536[65536];
static unsigned char sXenoActorBuffer29824[29824];

int xenoActorHrcItemLabel[] = { 96, 170, 96, 255 };

XenoActor *XenoActorPool = (XenoActor *) XenoActorDefaultPool;

XenoActor **XenoActorActiveTable = gXenoActorActiveTableStorage;

int XenoActorHoldFlag = 0;

int gXenoActorSuppressFogFlag = 0;

float XenoActorFadeDistanceScale = 1.0f;

/* Strings of short names the original keeps in .sdata: no reader here, so each 4-byte word is its own int. */
int gXenoActorShortNameHan = 7233896;

int gXenoActorShortNameHanTail = 0;

int gXenoActorShortNameXx = 30840;

int gXenoActorShortNameXxTail = 0;

int gXenoActorShortNameBg = 26466;

int gXenoActorShortNameBgTail = 0;

int gXenoActorShortNameCol = 7106403;

int gXenoActorShortNameColTail = 0;

int gXenoActorShortNameRy = 31090;

int gXenoActorShortNameRyTail = 0;

int gXenoActorShortNameRx = 30834;

int gXenoActorShortNameRxTail = 0;

int gXenoActorShortNameAz = 31329;

int gXenoActorShortNameAzTail = 0;

int gXenoActorShortNameAy = 31073;

int gXenoActorShortNameAyTail = 0;

int gXenoActorShortNameAx = 30817;
