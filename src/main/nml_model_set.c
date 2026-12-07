#include "common.h"
#include "shared.h"
#include "main/nml_model_set.h"
#include "main/sv_get_image_item.h"
#include "main/xgl_2.h"
#include "main/xgl_render.h"
#include "vu0_macro.h"
#include "quadword.h"
#include "main/pxyProfile.h"

typedef int s32;

typedef signed char s8;

/* Row-major 4x4 float matrix. */
/* A vector kept as a plain float[4] (like sceVu0FVECTOR); its w is element 3. Vector4 here changes the
 * address arithmetic of the w stores, so the casts to Vector4 * at the calls stay. */
void xglMatrixUnit(Matrix4 destination);
struct PxyDrawPartRange;
union Matrix;
struct PxyShadow;
struct PxyHideMask;
void *nmlPacketSetAttributeData16N(void *matrices, int count);
void nmlModelDirectSend(int key, void *packetData, int qwc);
void pxyAbortModel(void);
struct PxyModelHeader;
void *memset(void *destination, int value, unsigned int size);

/* pxySetClipPlaneWithAngle fills it (at most two entries, five quadwords allocated). It is the PxyClipPlanes of a packet
 * with float-array rows: indexing a row as v[i] folds the field offset into the address the way the original does, a
 * vector member does not (pxyClipPlanes, the table under construction, is the only user). */
/* A plane or angle row as pxySetBreakup reads it: words 0..2 are compared as integers. */
typedef union PxyRowBits {
    Vector4Elements row;
    u32 rowWords[4];
} PxyRowBits;

typedef struct PxyPlaneTable {
    PxyRowBits plane[2]; /* +0x00: plane normal and distance */
    PxyRowBits angle[2]; /* +0x20: rotX, rotY, then the next rotX, rotY */
} PxyPlaneTable;

#define PXY_SLOT_COUNT 4 /* ring of recently drawn packets */

typedef struct PxyDrawSlot {
    struct PxyDrawPacket *packet;
    int batch;
    int translucentBatch;
    int unk0C;
} PxyDrawSlot;

typedef union PxyBestRecord {
    struct {
        float best;  /* +0x00 */
        int bestIndex;   /* +0x04 */
        int bestCount;   /* +0x08 */
        int unk0C;   /* +0x0c: not read here */
    };
    int rawWords[4];
    u64 doublewords[2]; /* the records are doubleword aligned */
} PxyBestRecord;

typedef struct PxyBatch {
    s16 firstDrawEntry; /* +0x00: first entry in pxyDrawEntryTable */
    s16 drawEntryCount;
    float depth;
    u32 batchFlags;
    struct PxyDrawPacket *packet; /* +0x0c */
    s16 unk10;
    s16 nextBatch; /* +0x12: index of the next batch, < 0 at the end */
    struct PxyBatch *translucent; /* +0x14 */
    u8 unk18[8];
} PxyBatch;

typedef struct PxyBatchTableTail {
    int unk2000;
    int unk2004;
    int count; /* +0x2008 */
    int unk200C;
} PxyBatchTableTail;

typedef struct PxyBatchTable {
    PxyBatch batches[256];
    PxyBatchTableTail tail; /* +0x2000 */
} PxyBatchTable;

/* One 16-byte record of the pxy entry table pxyEntryQueue. */
typedef struct PxyPacketRequest {
    void *packetData; /* +0x00: the packet data, copied to the attribute buffer when the key is even */
    unsigned short quadwordCount; /* +0x04: low half of the second argument */
    unsigned char groupBit; /* +0x06: bit index into pxyEntryGroupMask */
    unsigned char sendFlag; /* +0x07 */
    int sendState; /* +0x08 */
    unsigned char row; /* +0x0C: key / 12 */
    unsigned char unmodeled_0d[3];
} PxyPacketRequest;

/* The entry queue fills the block up to flagSearchHeaders (+0x10880). */
#define PXY_ENTRY_QUEUE_SIZE 3035
/* The original stops queueing at this count, beyond the end of the queue it reserves (the X2 bound as well). */
#define PXY_ENTRY_QUEUE_LIMIT 3048
/* A direct send key: bit 0 keeps the data in place (else it is copied to the packet buffer), key % 12 / 2 is the
 * entry group and key / 12 the row. */
#define PXY_DIRECT_BY_REFERENCE 1 /* key bit 0: the data stays in place (it is not copied to the packet buffer) */
/* Row of the send key (key / 12) whose entries go to pxyPacketQueueAdPair. */
#define PXY_SEND_ROW_AD_PAIRS 1
#define PXY_BEST_INDEX 1 /* rawWords[]: index of the highest branch */

#define PXY_SEND_KEY_ROW 12
/* Entries of this row go to pxyPacketQueueAdPair instead of being referenced. */

typedef struct PxyModelRenderState {
    XglLightSet light;
    float lightSlotTable[24][4];  /* +0x180 (X2 pxyLightSlotTable) */
    u32 renderStatus;             /* +0x300: nmlRenderStatus, the flag word of the model code */
    int activeCameraIndex;        /* +0x304: studio of the camera the model is entered for */
    int shadowMode;               /* +0x308: pxyShadowMode */
    PxyHideMask *hideMask;        /* +0x30c: one bit per part matrix */
    u8 *secondPartMask;           /* +0x310: per part matrix, zero hides the part */
    PxyModelHeader *modelHeader;  /* +0x314: pxyCurrentHeader */
    PxyDrawPartRange *partRanges; /* +0x318: [0] opaque, [1] translucent */
    void *headerTable58;          /* +0x31c */
    void *headerTable6C;          /* +0x320 */
    PxyPart *parts;               /* +0x324 */
    Matrix *defaultPartMatrices;  /* +0x328 */
    Matrix *defaultJointMatrices; /* +0x32c */
    Matrix *jointMatrices;        /* +0x330 */
    void *headerTable64;          /* +0x334 */
    u8 *partVisibilityFlags;      /* +0x338: one byte per part, bit 0x80 visible */
    u8 *secondPartFlags;          /* +0x33c: per part, the secondPartMask byte of its matrix */
    TxyBlock *txyBlock;           /* +0x340 */
    void *headerTable3C;          /* +0x344 */
    PxyModelHeader *parentHeader; /* +0x348 */
    float reflTransparency;       /* +0x34c */
    float transparency;           /* +0x350 */
    float mainAlpha;      /* +0x354: the main alpha of the model (set with transparency by nmlModelSetTransparency) */
    void *headerTable74;          /* +0x358 */
    void *headerTable78;          /* +0x35c */
    float shadowAlpha;            /* +0x360 */
    Matrix *partMatrices;         /* +0x364 */
    float trackCallerA;          /* +0x368 */
    float trackCallerB;          /* +0x36c */
    void *geometryFogFactors;     /* +0x370 */
    XglLightSet *currentLight;    /* +0x374 */
    u8 unk378[8];
    long long alphaRegValue;       /* +0x380 */
    long long alphaRegAddress;        /* +0x388 */
    PxyShadow *currentShadow;     /* +0x390 */
    int renderLevel;              /* +0x394: pxyRenderLevel */
    float modelScaleMax;          /* +0x398 */
    float animTime;               /* +0x39c */
    int clipEnabled;              /* +0x3a0 */
    float shadowPlaneHeight;      /* +0x3a4 */
    float (*shadowMatrix)[4];     /* +0x3a8: pxyShadowMatrix, the rows of a 4x4 matrix */
    int frameMask;          /* +0x3ac */
    Matrix *motionGlobalMatrices; /* +0x3b0 */
    s16 clipPlaneCount;           /* +0x3b4 */
    u16 breakupMode;     /* +0x3b6 */
    PxyPlaneTable *clipPlanes;    /* +0x3b8 */
    Matrix *globalMatrices;       /* +0x3bc: pxyGlobalMatrices, one 0x40-byte matrix per joint */
    float breakupProgress;       /* +0x3c0 */
    u32 *breakupMask;           /* +0x3c4 */
    float breakupScale;       /* +0x3c8 */
    float breakupPush;       /* +0x3cc */
    float shadowHeightLower;      /* +0x3d0 */
    int secondPartBitMask;            /* +0x3d4 */
    float shadowHeightUpper;      /* +0x3d8 */
    float fadeMetric;             /* +0x3dc: pxyCalcFadeMetric of the model */
    u8 *receiverPartList;         /* +0x3e0 */
    int stateFlags3E4;            /* +0x3e4: bit 0x8 is set by pxyStateSetFlag3E4Bit3 */
    float fadeAlpha;              /* +0x3e8 */
    u8 unk3EC[4];
    Matrix drawMatrix;        /* +0x3f0: nmlModelDrawMatrix */
    Matrix drawInverseMatrix; /* +0x430 */
    Vector4 modelScale;       /* +0x470 */
    u32 cameraVisible[4];     /* +0x480: per camera, nonzero when the model is visible */
    int cameraFog[4];         /* +0x490: per camera, the fog factor << 4 (0xA00 under white fog) */
    PxyVector fogColor;       /* +0x4a0 */
    AlignedVector4 fogParams; /* +0x4b0 */
    Vector4 modelPosition;    /* +0x4c0 */
    int preDrawHook;    /* +0x4d0 */
    u8 unk4D4[0x4E0 - 0x4D4];
    int postDrawHook; /* +0x4e0 */
    u8 unk4E4[0x4F0 - 0x4E4];
    float trackValues[7][4];           /* +0x4f0 */
    PxyBestRecord bestRecords[13];     /* +0x560: the rest of the 20-quadword track area sent to VU1 0x370 (trackValues is its start); not accessed here */
    PxyBestRecord trackBestRecords[4]; /* +0x630: written by pxyUpdateHeaderTracks for the header flag 0x10 entries */
    int overlayBatchCount;             /* +0x670: batches of pxyState.overlayBatches */
    int shadowBatchCount;              /* +0x674 (X2 pxyShadowBatchCount) */
    int separateBatchCount;            /* +0x678 (X2 pxySeparateBatchCount) */
    int extraBatchCount;               /* +0x67c (X2 pxyExtraBatchCount) */
    int slotWriteIndex;                /* +0x680: next slot of the ring */
    PxyBatch *firstBatch;              /* +0x684: head of the sorted batch list, linked by nextBatch */
    float sortOffset;                  /* +0x688: nmlModelSortOffset */
    int batchedModelCount;             /* +0x68c */
    int unk690;
    int paused;            /* +0x694: pause flag of the animation clocks and the water update; also stops the break-up rotation */
    u32 drawFlags;              /* +0x698: the pxy flag word, bit 0x1000 is set by pxyForceCameraVisibleSet */
    int drawCallbackCount;      /* +0x69c: counted up by pxyRegisterDrawCallback */
    int alphaCorrectionFlag;    /* +0x6a0: FBA_1 value of the parts without part flag 0x40 */
    int drawCallback;           /* +0x6a4 */
    int hideRequested;        /* +0x6a8: set by pxyHideModel: the model is hidden (status 0x10) unless frameMask is set */
    int shadowCasterMode;       /* +0x6ac: 1 draws the opaque pass only */
    int camera;                 /* +0x6b0: camera being drawn */
    int drawPass;               /* +0x6b4: 0 opaque, 1 translucent; selects batchTables */
    XglCamera *activeCamera;    /* +0x6b8: camera of the studio being drawn */
    u32 entryGroupMask;         /* +0x6bc: one bit per entry group */
    int entryCount;             /* +0x6c0 */
    int frameCopyRequest;       /* +0x6c4: set by pxyStatFrameCopyRequestSet, cleared by nmlModelConstruct */
    int flushSubmitCount;       /* +0x6c8: packets submitted by the last flush */
    float packetFillPercent;    /* +0x6cc */
    float packetBufferPercent;  /* +0x6d0 */
    int flushDoneFlag;          /* +0x6d4: set once the frame's flush ran; the direct sends are dropped */
    int opaqueEntryCursor;      /* +0x6d8 */
    int translucentEntryCursor; /* +0x6dc */
    float opaqueEntryUsagePercent;      /* +0x6e0 */
    float translucentEntryUsagePercent; /* +0x6e4 */
    float shadowScale;                  /* +0x6e8 */
    int modelHiddenFlag;                /* +0x6ec: set when the model is hidden */
    PxyBatch *lastBatch;                /* +0x6f0 (X2 pxyLastBatch) */
    int unk6F4;
    u8 unk6F8[8];
    void (*drawCallbacks[16])(int); /* +0x700: registered by pxyRegisterDrawCallback */
    DoublewordVector4 boundSphere;  /* +0x740: pxyBoundSphere, centre and radius */
    PxyVector globalFogColor;       /* +0x750 */
    AlignedVector4 globalFogParams; /* +0x760 */
    PxyBatch *overlayBatches[32];   /* +0x770: drawn before and after the sorted batches */
    PxyBatch *shadowBatches[32];    /* +0x7f0: batches of the shadow casters */
    u8 unk870[0x8F0 - 0x870];
    PxyBatch
        *separateBatches[32]; /* +0x8f0: batches drawn apart from the sorted list (batch flag 0x100000) */
    u8 unk970[0xA70 - 0x970];
    PxyBatchTable batchTables[2];                      /* +0xa70: one per draw pass */
    PxyDrawSlot slots[PXY_SLOT_COUNT];                 /* +0x4a90 */
    PxyPacketRequest entryQueue[PXY_ENTRY_QUEUE_SIZE]; /* +0x4ad0 */
    int flagSearchHeaders
        [256]; /* +0x10880: headers of the flags-0x10 search, count at +0x5c0; bound from the object extent up to pxyDrawEntryTable at 0x97A980 */
    u8 unk10C80[0x10D50 - 0x10C80];
    PxyDrawEntry drawEntryTable[6656]; /* +0x10d50: opaque entries below 4096, translucent from 4096 */
    u8 resetWork[0x30];                /* +0x1dd50 */
} PxyModelRenderState;

void pxyResetGlobals(void);
extern PxyModelRenderState gPxyModelRenderStateStorage;
extern int pxyCameraEnabled[4];

/* The 16-byte tail of a batch table as the reset addresses it. As in X2's PxyBatchTableTail the record is doubleword
 * aligned: with a word-aligned record GCC folds the field offset into the loop pointer, the original keeps it as the
 * store offset. */
typedef union PxyBatchTableTailRecord {
    struct {
        int unk2000;
        int unk2004;
        int count; /* +0x2008 */
        int unk200C;
    };
    u64 doublewords[2];
} PxyBatchTableTailRecord;

/* The state as 16-byte records: batch table i ends at record i * 513 + 0x2A7. */
typedef struct PxyStateRecords {
    PxyBatchTableTailRecord records[1];
} PxyStateRecords;

#define PXY_BATCH_TABLE_TAIL(i) \
    (((PxyStateRecords *) &gPxyModelRenderStateStorage)->records[(i) * 513 + 0x2A7])

/* Empties both batch tables and the batch list words (X2 pxyResetBatchTables). */
void pxyResetBatchTables(void) {
    int i;

    for (i = 0; i < 2; i++) {
        PXY_BATCH_TABLE_TAIL(i).count = 0;
        PXY_BATCH_TABLE_TAIL(i).unk2000 = 0;
        PXY_BATCH_TABLE_TAIL(i).unk2004 = 0;
        memset(gPxyModelRenderStateStorage.batchTables[i].batches, 0,
               sizeof(gPxyModelRenderStateStorage.batchTables[i].batches));
    }
    gPxyModelRenderStateStorage.separateBatchCount = 0;
    gPxyModelRenderStateStorage.overlayBatchCount = 0;
    gPxyModelRenderStateStorage.shadowBatchCount = 0;
    gPxyModelRenderStateStorage.firstBatch = 0;
    gPxyModelRenderStateStorage.lastBatch = 0;
    gPxyModelRenderStateStorage.extraBatchCount = 0;
}

/* Last step of the module init: resets the batch tables. */
void pxyFinishInit(void) {
    pxyResetBatchTables();
}

/* Zeroes the write index and the first word of each of the four packet slots (16 bytes apart). */
void pxyClearPacketSlots(void) {
    s32 packetSlotNumber;
    s32 *slotPacket;

    gPxyModelRenderStateStorage.slotWriteIndex = 0;
    slotPacket = &((s32 *) &gPxyModelRenderStateStorage)[0x12B0];
    for (packetSlotNumber = 0; packetSlotNumber < 4; packetSlotNumber++) {
        *slotPacket = 0;
        slotPacket -= 4;
    }
}

void pxyClearPacketSlots();

/* Clears the packet slots (pxyClearPacketSlots). */
void pxyInitPacketSlots(void) {
    pxyClearPacketSlots();
}

#define pxyState gPxyModelRenderStateStorage

/* Restores every render-state field to its default: identity matrices, unit scales, cleared pointers. */
void pxyResetGlobals(void)
{
    xglMatrixUnit(pxyState.drawMatrix.rows);
    xglMatrixUnit(pxyState.drawInverseMatrix.rows);
    pxyState.renderStatus = 0;
    pxyState.stateFlags3E4 = 0;
    pxyState.shadowMode = 0;
    pxyState.activeCameraIndex = 0;
    pxyState.reflTransparency = 1.0f;
    pxyState.transparency = 1.0f;
    pxyState.mainAlpha = 1.0f;
    pxyState.modelScaleMax = 1.0f;
    pxyState.modelScale.x = 1.0f;
    pxyState.modelScale.y = 1.0f;
    pxyState.modelScale.z = 1.0f;
    pxyState.modelScale.w = 1.0f;
    pxyState.cameraFog[0] = 0xFF0;
    pxyState.cameraFog[1] = 0xFF0;
    pxyState.cameraFog[2] = 0xFF0;
    pxyState.cameraFog[3] = 0xFF0;
    pxyState.trackCallerA = 0;
    pxyState.trackCallerB = 0;
    pxyState.renderLevel = 0;
    pxyState.frameMask = 0;
    pxyState.clipPlaneCount = 0;
    pxyState.shadowHeightUpper = 0.5f;
    pxyState.shadowHeightLower = -1.0f;
    QuadwordZero(&pxyState.modelPosition);
    pxyState.fadeAlpha = 1.0f;
    pxyState.hideMask = 0;
    pxyState.modelHeader = 0;
    pxyState.partRanges = 0;
    pxyState.headerTable58 = 0;
    pxyState.headerTable6C = 0;
    pxyState.parts = 0;
    pxyState.defaultPartMatrices = 0;
    pxyState.defaultJointMatrices = 0;
    pxyState.jointMatrices = 0;
    pxyState.headerTable64 = 0;
    pxyState.partVisibilityFlags = 0;
    pxyState.txyBlock = 0;
    pxyState.headerTable3C = 0;
    pxyState.parentHeader = 0;
    pxyState.headerTable74 = 0;
    pxyState.headerTable78 = 0;
    pxyState.partMatrices = 0;
    pxyState.geometryFogFactors = 0;
    pxyState.currentLight = &pxyState.light;
    pxyState.currentShadow = 0;
    pxyState.clipEnabled = 0;
    pxyState.shadowMatrix = 0;
    pxyState.motionGlobalMatrices = 0;
    pxyState.clipPlanes = 0;
    pxyState.globalMatrices = 0;
    pxyState.secondPartBitMask = 0;
    pxyState.breakupMask = 0;
    pxyState.receiverPartList = 0;
    pxyState.preDrawHook = 0;
    pxyState.postDrawHook = 0;
    pxyState.secondPartMask = 0;
    pxyState.sortOffset = 0;
    pxyState.hideRequested = 0;
    pxyState.shadowScale = 1.0f;
    memset(pxyState.resetWork, 0, sizeof(pxyState.resetWork));
}

/* Resets the render state, then sets the shadow caster mode to 1, the translucent entry cursor to 0x1000 and clears the model counters. */
void pxyInitGlobals(void) {
    PxyModelRenderState *renderBlock;

    pxyResetGlobals();
    renderBlock = &gPxyModelRenderStateStorage;
    renderBlock->shadowCasterMode = 1;
    renderBlock->translucentEntryCursor = 0x1000;
    renderBlock->batchedModelCount = 0;
    renderBlock->unk690 = 0;
    renderBlock->opaqueEntryCursor = 0;
    renderBlock->unk6F4 = 0;
}

void pxyInitGlobals();

/* Initialises the model counters through pxyInitGlobals. */
void pxyInitModelCounters(void) {
    pxyInitGlobals();
}

/* The global colour scale pxySetColorScale sets (X2 pxyGlobalColor). */
extern Vector4 pxyGlobalColor;

/* X2 pxyClearEntryTable. */
void pxyClearEntryTable(void)
{
    int i;

    pxyGlobalColor.x = 1.0f;
    pxyGlobalColor.y = 1.0f;
    pxyGlobalColor.z = 1.0f;
    pxyGlobalColor.w = 1.0f;
    gPxyModelRenderStateStorage.entryCount = 0;
    gPxyModelRenderStateStorage.entryGroupMask = 0;
    gPxyModelRenderStateStorage.paused = 0;
    for (i = 0; i < 16; i++) {
        gPxyModelRenderStateStorage.drawCallbacks[i] = 0;
    }
    gPxyModelRenderStateStorage.drawCallbackCount = 0;
    gPxyModelRenderStateStorage.drawFlags = 0;
    gPxyModelRenderStateStorage.drawCallback = 0;
}

void xglLightSetDefaults(void *block);

/* X2 pxyInitTables: camera 0 on, the default light at the start of the block, the light slot table cleared with
 * unit x in its first seven rows, the usage percentages cleared, then the entry table. */
void pxyInitTables(void)
{
    pxyCameraEnabled[0] = 1;
    pxyCameraEnabled[1] = 0;
    pxyCameraEnabled[2] = 0;
    pxyCameraEnabled[3] = 0;
    xglLightSetDefaults(&gPxyModelRenderStateStorage);
    memset(gPxyModelRenderStateStorage.lightSlotTable, 0, sizeof(gPxyModelRenderStateStorage.lightSlotTable));
    gPxyModelRenderStateStorage.lightSlotTable[0][0] = 1.0f;
    gPxyModelRenderStateStorage.lightSlotTable[1][0] = 1.0f;
    gPxyModelRenderStateStorage.lightSlotTable[2][0] = 1.0f;
    gPxyModelRenderStateStorage.lightSlotTable[3][0] = 1.0f;
    gPxyModelRenderStateStorage.lightSlotTable[4][0] = 1.0f;
    gPxyModelRenderStateStorage.lightSlotTable[5][0] = 1.0f;
    gPxyModelRenderStateStorage.lightSlotTable[6][0] = 1.0f;
    gPxyModelRenderStateStorage.opaqueEntryUsagePercent = 0;
    gPxyModelRenderStateStorage.translucentEntryUsagePercent = 0;
    pxyClearEntryTable();
}

extern int gPxyFadeRampIndexTable[];
extern int gPxyFadeRampTable[];

/* Fills the fade ramp (through the index table) with 32 steps: the first is 0x80000000, then 128 minus the
 * accumulated fade level in the top byte, and 0 once the level reaches 129. */
void pxyBuildFadeRamp(float spread)
{
    int *ramp;
    int i;
    float fadeLevel;
    float fadeStep;

    ramp = gPxyFadeRampTable;
    fadeLevel = 0.0f;
    fadeStep = spread;
    ramp[gPxyFadeRampIndexTable[0]] = 0x80000000;
    for (i = 1; i < 32; i++) {
        if ((int)fadeLevel < 129) {
            ramp[gPxyFadeRampIndexTable[i]] = (128 - (int)fadeLevel) << 24;
        } else {
            ramp[gPxyFadeRampIndexTable[i]] = 0;
        }
        fadeLevel = fadeLevel + fadeStep;
        fadeStep = fadeStep + (spread * 0.2f + 0.0f);
    }
}

/* The upload header of a circle shadow packet: four VIF codes (the last one DIRECT) and the GIF tag of the
 * image transfer. */
typedef struct PxyUploadHeader {
    unsigned int vifCode[4];
    unsigned int gifTag[4];
} PxyUploadHeader;

/* The circle shadow texture: its upload header and 64x64 PSMT8 levels, a filled disc that fades out to the edge. */
typedef struct PxyCircleShadowTexture {
    PxyUploadHeader header;
    unsigned char level[64][64];
} PxyCircleShadowTexture;

extern PxyCircleShadowTexture pxyCircleShadowTexture;
/* The palette upload header of the circle shadow; the colours are pxyBuildFadeRamp's table right after it. */
extern PxyUploadHeader pxyCircleShadowClut;
/* Set once CONSTRUCT_CIRCLR_SHADOW has built the circle shadow texture and its palette. */
extern int pxyShadowTexturesReady;

/* Radius (in texels) of the circle shadow and its fade width. */
#define PXY_CIRCLE_SHADOW_RADIUS 32.0f
#define PXY_CIRCLE_SHADOW_FADE 31.0f
/* The darkest level of the shadow texture. */
/* The fade ramp spread of the shadow palette. */
#define PXY_CIRCLE_SHADOW_RAMP_SPREAD 0.3f

/* Builds the 64x64 circle shadow levels once (full inside radius 1, fading to 0 at
 * radius 32), the upload headers of the texture and palette, and the palette's fade ramp. */
void CONSTRUCT_CIRCLR_SHADOW(void)
{
    int row;
    float maxLevel;
    int column;
    PxyUploadHeader *packet;

    maxLevel = PXY_CIRCLE_SHADOW_FADE;
    if (pxyShadowTexturesReady != 0) {
        return;
    }
    for (row = 0; row < 64; row++) {
        for (column = 0; column < 64; column++) {
            float x;
            float y;
            float radius;

            x = (float) column - PXY_CIRCLE_SHADOW_RADIUS;
            y = (float) row - PXY_CIRCLE_SHADOW_RADIUS;
            radius = __builtin_sqrtf(x * x + y * y);
            if (radius <= 1.0f) {
                radius = 0.0f;
            } else if (PXY_CIRCLE_SHADOW_RADIUS < radius) {
                radius = 1.0f;
            } else {
                radius = (radius - 1.0f) / PXY_CIRCLE_SHADOW_FADE;
            }
            radius = (1.0f - radius) * maxLevel;
            pxyCircleShadowTexture.level[row][column] = (unsigned int) radius;
        }
    }
    packet = &pxyCircleShadowClut;
    packet->vifCode[0] = 0;
    packet->vifCode[1] = 0;
    packet->vifCode[2] = 0;
    packet->vifCode[3] = 0x50000041;
    packet->gifTag[0] = 0x8040;
    packet->gifTag[1] = 0x08000000;
    packet->gifTag[2] = 0;
    packet->gifTag[3] = 0;
    packet = &pxyCircleShadowTexture.header;
    packet->vifCode[0] = 0;
    packet->vifCode[1] = 0;
    packet->vifCode[2] = 0;
    packet->vifCode[3] = 0x50000101;
    packet->gifTag[0] = 0x8100;
    packet->gifTag[1] = 0x08000000;
    packet->gifTag[2] = 0;
    packet->gifTag[3] = 0;
    pxyBuildFadeRamp(PXY_CIRCLE_SHADOW_RAMP_SPREAD);
    pxyShadowTexturesReady = 1;
}

extern s32 gPxyLightDirtyFlag;

/* Marks the light set dirty. */
void pxyStateSetLightDirty(void) {
    gPxyLightDirtyFlag = 1;
}

extern s32 gPxyDirtyFlag;

/* Marks the render state dirty. */
void pxyStateSetDirty(void) {
    gPxyDirtyFlag = 1;
}

/* Episode I calls this nmlModelSetTexProreal. */
#define PXY_TEX_PROREAL 0x1

/* Sets the PROREAL texture flag (bit 0) in stateFlags3E4 and returns the new flags. */
int nmlModelSetTexProreal(void)
{
    int stateFlags = gPxyModelRenderStateStorage.stateFlags3E4 | PXY_TEX_PROREAL;

    gPxyModelRenderStateStorage.stateFlags3E4 = stateFlags;
    return stateFlags;
}

/* Stores the part index list of the shadow receivers (up to 16 part indices ended by 0xFF). */
void pxySetReceiverPartList(u8 *colourIndexSource)
{
    gPxyModelRenderStateStorage.receiverPartList = colourIndexSource;
}

/* Sets render status bit 0x400. */
void pxyRenderStatusSetBit10(void)
{
    gPxyModelRenderStateStorage.renderStatus |= 0x400;
}

/* Copies a 0x180-byte light set over the start of the render state. */
void pxyModelRenderStateLoadLight(const void *lightSet)
{
    __builtin_memcpy(&gPxyModelRenderStateStorage, lightSet, 0x180);
}

/* Returns the address of the render state block. */
PxyModelRenderState *pxyModelRenderStateGet(void) {
    return &gPxyModelRenderStateStorage;
}

/* Loads the default light set into the render state. */
void pxyModelRenderStateInitLight(void) {
    xglLightSetDefaults(&gPxyModelRenderStateStorage);
}

void cfeDirectionFromAngles(float *direction, const float *angles);
void xglVectorMulMat(Vector4 *destination, Matrix4 matrix, const Vector4 *vector);
void xglMatrixStackUnit(void);
void xglMatrixStackRotX(float angle);
void xglMatrixStackRotY(float angle);
void xglMatrixStackSave(Matrix4 matrix);
extern const AlignedVector4 cfeForwardVector;

const AlignedVector4 cfeForwardVector = { 0.0f, 0.0f, 1.0f, 1.0f };

/* Stores the shadow caster mode (the sync mode). */
void pxySetSyncMode(s32 syncMode) {
    gPxyModelRenderStateStorage.shadowCasterMode = syncMode;
}

/* The vector cfeForwardVector rotated by angles[0] about X and angles[1] about Y. */
void cfeDirectionFromAngles(float *direction, const float *angles)
{
    Matrix4 matrix;
    AlignedVector4 vector = cfeForwardVector;

    xglMatrixStackUnit();
    xglMatrixStackRotX(angles[0]);
    xglMatrixStackRotY(angles[1]);
    xglMatrixStackSave(matrix);
    xglVectorMulMat(&vector, matrix, &vector);
    QuadwordCopy(direction, &vector);
}

int strcmp(unsigned char *geometryEntry, const char *name);

/* Index of the first geometry geometryEntry (112 bytes each) of a "pxy" pack whose name matches partName; -1 when none does. */
/* A "pxy" pack as cfeModelFindPart reads it: the first doubleword holds the "pxy" magic in its low three bytes. */
typedef union PxyPackView {
    u64 signature;
    PxyModelHeader header;
} PxyPackView;

/* Index of the first geometry of a "pxy" pack whose name is partName; -1 when none does (layout above). */
int cfeModelFindPart(PxyPackView *pack, const char *partName) {
    unsigned char *geometryEntry;
    int i;

    if (partName != 0 && pack != 0 && (pack->signature & 0xFFFFFF) == 0x797870) {
        geometryEntry = (unsigned char *)pack + pack->header.geometryOffset;
        for (i = 0; i < pack->header.geometryCount; i++) {
            if (strcmp(geometryEntry, partName) == 0) {
                return i;
            }
            geometryEntry += 112;
        }
    }
    return -1;
}

/* The address of geometry entry `index` (112 bytes each) of a "pxy" pack, 0 when the pack is not one or the
 * index is out of range (X2 pxyGetEntry). */
unsigned char *pxyGetEntry(PxyPackView *pack, int entryIndex) {
    unsigned char *geometryEntry;

    if (pack != 0 && (pack->signature & 0xFFFFFF) == 0x797870) {
        geometryEntry = (unsigned char *)pack + pack->header.geometryOffset;
        if (pack->header.geometryCount > entryIndex) {
            return geometryEntry + entryIndex * 112;
        }
    }
    return 0;
}

/* Stores the two caller values of the animated tracks (track records of value mode 1 read them: kind 0 the first, kind 1
 * the second, e.g. an actor focus point). Nothing to do with shadows. */
void pxySetTrackCallerValues(f32 offsetX, f32 offsetY)
{
    gPxyModelRenderStateStorage.trackCallerA = offsetX;
    gPxyModelRenderStateStorage.trackCallerB = offsetY;
}

/* Sets draw flag 0x2 (texture copy pass). */
void pxyRequestTextureCopyPass(void)
{
    gPxyModelRenderStateStorage.drawFlags |= 0x2;
}

/* Sets draw flag 0x8. */
void pxyEnableFlag8(void)
{
    gPxyModelRenderStateStorage.drawFlags |= 0x8;
}

/* Sets draw flag 0x800000. */
void pxyEnableFlag800000(void) {
    gPxyModelRenderStateStorage.drawFlags |= 0x800000;
}

/* Sets draw flag 0x2000 (overlay alpha mask mode). */
void pxySetOverlayAlphaMaskMode(void) {
    gPxyModelRenderStateStorage.drawFlags |= 0x2000;
}

/* Sets draw flag 0x200 (the glow pass into the work buffer draws nothing). */
void pxySkipGlowDraw(void) {
    gPxyModelRenderStateStorage.drawFlags |= 0x200;
}

/* Sets draw flag 0x4000 (frame clear only). */
void pxyRequestFrameClearOnly(void) {
    gPxyModelRenderStateStorage.drawFlags |= 0x4000;
}

/* Sets draw flag 0x20000 (shadow upload). */
void pxySetShadowUploadFlag(void) {
    gPxyModelRenderStateStorage.drawFlags |= 0x20000;
}

/* Marks the model hidden (hideRequested = 1; pxyCalcCameraVisibility sets status 0x10 unless frameMask is set) and sets render
 * status bit 0x2. The animation is not frozen. */
void pxyHideModel(void)
{
    gPxyModelRenderStateStorage.hideRequested = 1;
    gPxyModelRenderStateStorage.renderStatus |= 0x2;
}

/* Sets draw flag 0x10 when enabled is nonzero: the field mode. */
void pxySetFieldMode(s32 enabled) {
    if (enabled != 0) {
        gPxyModelRenderStateStorage.drawFlags |= 0x10;
    }
}

/* Sets draw flag 0x80000. */
void pxyEnableFlag80000(void) {
    gPxyModelRenderStateStorage.drawFlags |= 0x80000;
}

/* Sets draw flag 0x40000: no height clip planes on the shadow receivers in field mode. */
void pxySetReceiverHeightPlanesOff(void) {
    gPxyModelRenderStateStorage.drawFlags |= 0x40000;
}

/* Sets draw flag 0x40 (skip the texture upload). */
void pxySkipTextureUpload(void) {
    gPxyModelRenderStateStorage.drawFlags |= 0x40;
}

/* Sets draw flag 0x80 (black fog). */
void pxySetBlackFog(void) {
    gPxyModelRenderStateStorage.drawFlags |= 0x80;
}

/* Sets state flag 0x4 in stateFlags3E4. */
void pxySetStateFlag4(void)
{
    gPxyModelRenderStateStorage.stateFlags3E4 |= 0x4;
}

/* Sets render status bit 0x800. */
void pxyEnableRenderFlag800(void) {
    gPxyModelRenderStateStorage.renderStatus |= 0x800;
}

/* Sets render status bit 0x20000 and draw flag 0x8000. */
void pxyEnableRenderFlag20000(void)
{
    gPxyModelRenderStateStorage.renderStatus |= 0x20000;
    gPxyModelRenderStateStorage.drawFlags |= 0x8000;
}

/* Stores the value in clipEnabled (nothing reads it). */
void pxySetClipEnabled(s32 storedValue) {
    gPxyModelRenderStateStorage.clipEnabled = storedValue;
}

/* Stores the animation time and sets render status bit 0x100. */
void pxySetAnimTime(float time)
{
    gPxyModelRenderStateStorage.animTime = time;
    gPxyModelRenderStateStorage.renderStatus |= 0x100;
}

/* Sets render status bit 0x40000 and draw flag 0x100000. */
void pxyEnableRenderFlag40000(void)
{
    gPxyModelRenderStateStorage.renderStatus |= 0x40000;
    gPxyModelRenderStateStorage.drawFlags |= 0x100000;
}

/* Sets render status bit 0x10000. */
void pxyEnableRenderFlag10000(void) {
    gPxyModelRenderStateStorage.renderStatus |= 0x10000;
}

/* Sets paused to 1 (the animation clocks and the break-up rotation stop). */
void pxySetPaused(void) {
    gPxyModelRenderStateStorage.paused = 1;
}

/* Latches valueToLatch as the pre-draw hook of the packet (+0x1D0), unless one is already set. */
void pxyLatchValueA(s32 valueToLatch)
{
    if (gPxyModelRenderStateStorage.preDrawHook == 0)
    {
        gPxyModelRenderStateStorage.preDrawHook = valueToLatch;
    }
}

/* Latches valueToLatch as the post-draw hook of the packet (+0x1E0), unless one is already set. */
void pxyLatchValueB(s32 valueToLatch)
{
    if (gPxyModelRenderStateStorage.postDrawHook == 0)
    {
        gPxyModelRenderStateStorage.postDrawHook = valueToLatch;
    }
}

/* The draw callback slots of the render state (drawCallbacks). */
#define PXY_DRAW_CALLBACK_SLOTS 16

/* Registers a draw callback in the first free slot unless it is registered already; nothing happens when
 * all slots hold other callbacks. */
void pxyRegisterDrawCallback(void (*callback)(int))
{
    int i;

    i = 0;
    if (gPxyModelRenderStateStorage.drawCallbacks[i] == 0) {
        gPxyModelRenderStateStorage.drawCallbacks[i] = callback;
        gPxyModelRenderStateStorage.drawCallbackCount++;
        return;
    }
    /* kept: the backward goto; as a do-while or for loop the index becomes a running pointer, the original
     * recomputes the slot address from i on every pass. */
next:
    if (gPxyModelRenderStateStorage.drawCallbacks[i] == callback) {
        return;
    }
    i++;
    if (i >= PXY_DRAW_CALLBACK_SLOTS) {
        return;
    }
    if (gPxyModelRenderStateStorage.drawCallbacks[i] != 0) {
        goto next;
    }
    gPxyModelRenderStateStorage.drawCallbacks[i] = callback;
    gPxyModelRenderStateStorage.drawCallbackCount++;
}

/* Sets draw flag 0x400000 when enabled is nonzero. */
void pxyEnableFlag400000(s32 enabled) {
    if (enabled != 0) {
        gPxyModelRenderStateStorage.drawFlags |= 0x400000;
    }
}

/* Stores the draw callback selector (drawCallback). */
void pxySetDrawCallback(s32 drawCallback) {
    gPxyModelRenderStateStorage.drawCallback = drawCallback;
}

/* Enables (nonzero) or disables camera slot camera in pxyCameraEnabled. */
void pxySetCameraEnabled(s32 camera, s32 enabled) {
    pxyCameraEnabled[camera] = enabled;
}

/* ORs levelBits into renderLevel. */
void pxyAddRenderLevel(int levelBits)
{
    gPxyModelRenderStateStorage.renderLevel |= levelBits;
}

/* Stores the shadow scale, alpha, plane height and mode; does nothing unless alpha is positive.
 * Modes 1, 4 and 5 also set render status bit 0x2. */
void pxySetShadowMode(int shadowMode, float alpha, float planeHeight, float scale)
{
    if (alpha <= 0.0f) {
        return;
    }
    gPxyModelRenderStateStorage.shadowScale = scale;
    gPxyModelRenderStateStorage.shadowAlpha = alpha;
    gPxyModelRenderStateStorage.shadowPlaneHeight = planeHeight;
    gPxyModelRenderStateStorage.shadowMode = shadowMode;
    if (shadowMode == 4 || shadowMode == 1 || shadowMode == 5) {
        gPxyModelRenderStateStorage.renderStatus |= 0x2;
    }
}

/* Stores the two shadow height bounds (upper and lower). */
void pxySetPlaneParams(f32 paramX, f32 paramY)
{
    gPxyModelRenderStateStorage.shadowHeightUpper = paramX;
    gPxyModelRenderStateStorage.shadowHeightLower = paramY;
}

/* Stores the joint matrices and the global matrices. */
void pxySetJointMatrices(Matrix *joints, Matrix *globalMatrices)
{
    gPxyModelRenderStateStorage.jointMatrices = joints;
    gPxyModelRenderStateStorage.globalMatrices = globalMatrices;
}

/* Stores the motion global matrices. */
void pxySetMotionGlobalMatrices(Matrix *motionMatrices)
{
  gPxyModelRenderStateStorage.motionGlobalMatrices = motionMatrices;
}

/* Stores the part matrices pointer (partMatrices). */
void nmlModelSetPartMatrices(Matrix *storedValue) {
    gPxyModelRenderStateStorage.partMatrices = storedValue;
}

/* Stores the fog colour and sets render status bit 0x1 (fog). */
void nmlModelSetFogCol(Vector4 *color)
{
    gPxyModelRenderStateStorage.fogColor.vector = *color;
    gPxyModelRenderStateStorage.renderStatus |= 1;
}

/* A vector kept as a plain float[4] (like sceVu0FVECTOR); its w is element 3. Vector4 here changes the
 * address arithmetic of the w stores, so the casts to Vector4 * at the calls stay. */
XglCamera *xglStudioSelectGetActiveCamera(int studio_index);

/* Fog parameters from the near and far distances and the min and max fog: out.x and out.y are the clamped
 * shade maximum and minimum (0..255), out.z and out.w the fog terms. */
void nmlModelFogPara(Vector4 *fogOut, f32 fogNear, f32 fogFar, f32 fogMin, f32 fogMax) {
    f32 shadeMin;
    f32 shadeMax;

    shadeMin = (1.0f - fogMin) * 255.0f;
    shadeMax = (1.0f - fogMax) * 255.0f;
    if (shadeMax < 0.0f) {
        shadeMax = 0.0f;
    }
    if (255.0f < shadeMax) {
        shadeMax = 255.0f;
    }
    if (shadeMin < 0.0f) {
        shadeMin = 0.0f;
    }
    if (255.0f < shadeMin) {
        shadeMin = 255.0f;
    }
    fogOut->x = shadeMax;
    fogOut->y = shadeMin;
    fogOut->z = (((shadeMax - shadeMin) * (fogFar + fogNear)) / (fogFar - fogNear) + (shadeMax + shadeMin)) * 0.5f;
    fogOut->w = (fogFar * fogNear) * (shadeMin - shadeMax) / (fogFar - fogNear);
}

/* Computes the fog parameters of the render state and sets render status bit 0x1. */
void nmlModelSetFogDist(f32 fogNear, f32 fogFar, f32 fogMin, f32 fogMax) {
    nmlModelFogPara((Vector4 *)&gPxyModelRenderStateStorage.fogParams, fogNear, fogFar, fogMin, fogMax);
    gPxyModelRenderStateStorage.renderStatus |= 1;
}

void _CurMatrixSet(Matrix4 *matrix);
void _CurRotTransPersFog(Vector4 *projected, const Vector4 *position, const Vector4 *fog);

/* Fog shade of a position for a studio camera: 255 without a camera, otherwise the projected fog term,
 * or the fog minimum when the point lies behind the camera. */
int nmlModelGetFogParaStudio(const Vector4 *position, int studio)
{
    int fogShade;
    Vector4 projected;
    XglCamera *camera;
    Vector4 *fogPara;

    fogShade = 255;
    fogPara = (Vector4 *)&gPxyModelRenderStateStorage.fogParams;
    camera = xglStudioSelectGetActiveCamera(studio);
    if (camera != 0) {
        _CurMatrixSet(&camera->volume[0].viewMatrix);
        _CurRotTransPersFog(&projected, position, fogPara);
        fogShade = (u32)projected.w;
        if (projected.z < 0.0f) {
            fogShade = (u32)fogPara->y;
        }
    }
    return fogShade;
}

/* Computes the global fog parameters and sets draw flag 0x20. */
void nmlModelSetFogFarDist(f32 fogNear, f32 fogFar, f32 fogMin, f32 fogMax) {
    nmlModelFogPara((Vector4 *)&gPxyModelRenderStateStorage.globalFogParams, fogNear, fogFar, fogMin, fogMax);
    gPxyModelRenderStateStorage.drawFlags |= 0x20;
}

/* Stores the global fog colour and sets draw flag 0x20. */
void nmlModelSetGlobalFogCol(Vector4 *color)
{
    gPxyModelRenderStateStorage.globalFogColor.vector = *color;
    gPxyModelRenderStateStorage.drawFlags |= 0x20;
}

/* Stores the sort offset. */
void nmlModelSetSortOffset(f32 sortOffset) {
    gPxyModelRenderStateStorage.sortOffset = sortOffset;
}

/* Stores the global colour scale (pxyGlobalColor). */
void pxySetColorScale(Vector4 *color)
{
    pxyGlobalColor = *color;
}

/* Stores the hide mask pointer (hideMask): one bit per part matrix, a set bit hides the part. */
void nmlModelSetHideMask(void *modelSetCurrent)
{
    gPxyModelRenderStateStorage.hideMask = modelSetCurrent;
}

/* Stores the second part bit mask (one bit per part matrix; a pointer kept as an int). */
void nmlModelSetSecondPartBitMask(int secondPartBitMask) {
    gPxyModelRenderStateStorage.secondPartBitMask = secondPartBitMask;
}

/* Stores a txy block as the current texture. A block not aligned to 16 bytes or without the txy magic is
 * rejected. The first time (flag 0x80000000 set) its bytes after the 16-byte header are decremented, if nonzero,
 * and the flag is cleared. */
void nmlModelSetTexture(TxyBlock *texture)
{
    u8 *bytes;
    u32 byteIndex;

    if ((u32)texture & 0xF) {
        return;
    }
    if (texture != 0 && texture->magic[0] == 't' && texture->magic[1] == 'x' && texture->magic[2] == 'y') {
        if (texture->flags & 0x80000000) {
            bytes = (u8 *)texture;
            byteIndex = 16;
            while (byteIndex < texture->size) {
                if (bytes[byteIndex] == 1) {
                    bytes[byteIndex] = -1;
                } else if (bytes[byteIndex] != 0) {
                    bytes[byteIndex] = bytes[byteIndex] + 0xFF;
                }
                byteIndex++;
            }
            texture->flags &= 0x7FFFFFFF;
        }
        gPxyModelRenderStateStorage.txyBlock = texture;
    }
}

/* Stores the model position. */
void pxySetModelPosition(Vector4 *modelPosition)
{
    gPxyModelRenderStateStorage.modelPosition = *modelPosition;
}

/* Stores the parent model header (parentHeader). */
void pxySetParentModel(PxyModelHeader *light)
{
    gPxyModelRenderStateStorage.parentHeader = light;
}

/* Copies the 4x4 matrix into the draw matrix rows. */
void nmlModelSetDrawMatrix(Matrix4 matrix)
{
    QuadwordCopyMatrix(gPxyModelRenderStateStorage.drawMatrix.rows, matrix);
}

/* X2 nmlModelSetScale: keeps the scale and its largest component. */
void nmlModelSetScale(const Vector4 *scale)
{
    gPxyModelRenderStateStorage.modelScale = *scale;
    gPxyModelRenderStateStorage.modelScaleMax = scale->x;
    if (gPxyModelRenderStateStorage.modelScaleMax < scale->y) {
        gPxyModelRenderStateStorage.modelScaleMax = scale->y;
    }
    if (gPxyModelRenderStateStorage.modelScaleMax < scale->z) {
        gPxyModelRenderStateStorage.modelScaleMax = scale->z;
    }
}

/* Sets render status bit 0x8 when zwrite is nonzero. */
void nmlModelSetZwrite(int zwrite) {
    if (zwrite != 0) {
        gPxyModelRenderStateStorage.renderStatus |= 8;
    }
}

/* Clamps transparency to 0..1 and stores it as the transparency and the main alpha. */
void nmlModelSetTransparency(f32 transparency)
{
    f32 clamped;

    clamped = transparency;
    if (clamped < 0.0f)
    {
        clamped = 0.0f;
    }
    if (clamped > 1.0f)
    {
        clamped = 1.0f;
    }
    gPxyModelRenderStateStorage.transparency = clamped;
    gPxyModelRenderStateStorage.mainAlpha = clamped;
}

/* Stores the second part strength list (secondPartMask): one byte per part matrix, zero hides the part. */
void nmlModelSetPartStrengths(u8 *storedMode) {
    gPxyModelRenderStateStorage.secondPartMask = storedMode;
}

/* Clamps alpha to 0..1 and stores it as reflTransparency (the transparency of the break-up pieces). */
void nmlModelSetReflectTransparency(f32 alpha) {
    f32 clamped;

    clamped = alpha;
    if (clamped < 0.0f) {
        clamped = 0.0f;
    }
    if (clamped > 1.0f) {
        clamped = 1.0f;
    }
    gPxyModelRenderStateStorage.reflTransparency = clamped;
}

/* Sets render status bit 0x4 (translucent) when stencil is nonzero. */
void nmlModelSetStencil(int stencil) {
    if (stencil != 0) {
        gPxyModelRenderStateStorage.renderStatus |= 4;
    }
}

/* Stores the current light set (currentLight). */
void nmlModelSetLight(XglLightSet *storedFlag) {
    gPxyModelRenderStateStorage.currentLight = storedFlag;
}

void *xglPacketReserve(int count);

/* Copies the light set into the packet and keeps the copy's address (X2 pxySetLightCopy). */
void pxySetLightCopy(XglLightSet *light)
{
    XglLightSet *copy;

    copy = xglPacketReserve(0x19);
    gPxyModelRenderStateStorage.currentLight = copy;
    *copy = *light;
}

/* Sets render status bit 0x40. */
void nmlModelSetFlagBit40(void) {
    gPxyModelRenderStateStorage.renderStatus |= 0x40;
}

/* Stores the data value and the register address 0x42 (ALPHA_1) of an A+D pair of the packet, and sets render status bit 0x80. */
void nmlModelSetAlphaReg(long long alpha)
{
    unsigned int renderFlags;

    renderFlags = gPxyModelRenderStateStorage.renderStatus | 0x80;
    gPxyModelRenderStateStorage.alphaRegValue = alpha;
    gPxyModelRenderStateStorage.alphaRegAddress = 0x42;
    gPxyModelRenderStateStorage.renderStatus = renderFlags;
}

/* Sets render status bit 0x80000. */
void nmlModelSetFlagBit80000(void) {
    gPxyModelRenderStateStorage.renderStatus |= 0x80000;
}

/* Sets render status bit 0x200000. */
void nmlModelSetFlagBit200000(void)
{
    gPxyModelRenderStateStorage.renderStatus |= 0x200000;
}

/* Stores the value as the active camera index. */
void nmlModelSetCamera(int storedValue) {
    gPxyModelRenderStateStorage.activeCameraIndex = storedValue;
}

/* Aborts the model: resets all render state globals. */
void pxyAbortModel(void) {
    pxyResetGlobals();
}

extern unsigned char gPxyBoundSphereBuffer[];

/* Returns the bound sphere buffer. */
u8 *pxyGetBoundSphere(void) {
    return gPxyBoundSphereBuffer;
}

extern s32 pxyModelHiddenFlag[];

/* Returns the model hidden flag. */
s32 pxyIsModelHidden(void) {
    return pxyModelHiddenFlag[0];
}

extern s32 gPxyFlushDoneFlag[];
void pxyInitModuleState();
void pxyPacketDisablePending();

/* Re-initialises the module state, clears the flag gPxyFlushDoneFlag and disables the pending packet. */
void pxyResetAndDisablePending(void) {
    pxyInitModuleState();
    gPxyFlushDoneFlag[0] = 0;
    pxyPacketDisablePending();
}

/* Sets draw flag 0x400: every model gets render status 0x40000 (translucent parts drawn before the shadows). */
void pxySetTranslucentFirstAll(void) {
    gPxyModelRenderStateStorage.drawFlags |= 0x400;
}

/* Sets draw flag 0x800. */
void pxyEnableFrameMaskPass(void) {
    gPxyModelRenderStateStorage.drawFlags |= 0x800;
}

/* Sets draw flag 0x1000 (forces the model visible to the cameras). */
void pxyForceCameraVisibleSet(void) {
    gPxyModelRenderStateStorage.drawFlags |= 0x1000;
}

/* Sets draw flag 0x4 (glow pending). */
void pxyGlowPendingSet(void) {
    gPxyModelRenderStateStorage.drawFlags |= 4;
}

extern s32 pxyModelFlags[];

/* Returns bit 0x4 of the model flags word (glow pending). */
s32 pxyGlowPendingGet(void) {
    return pxyModelFlags[0] & 4;
}

/* Sets state flag 0x8 in stateFlags3E4. */
void pxyStateSetFlag3E4Bit3(void)
{
  gPxyModelRenderStateStorage.stateFlags3E4 |= 8;
}

/* Returns bit 0x1 of the model flags word (water reflection pending). */
s32 pxyWaterReflectionPendingGet(void) {
    return pxyModelFlags[0] & 1;
}

/* renderStatus bit of a clip plane pair. */
#define NML_RENDER_CLIP_PLANE_PAIR 0x4000
/* Clip planes a table holds (PxyPlaneTable, five quadwords reserved). */
#define PXY_BEST_COUNT 2 /* rawWords[]: number of branches searched */
/* Clip planes a packet holds. */
#define PXY_CLIP_PLANE_MAX 2

#define PXY_CLIP_TABLE_QUADWORDS 5
/* renderStatus bit of a clip plane with an angle row. */
#define NML_RENDER_CLIP_PLANE_ANGLE 0x2000

/* The two angles pxySetClipPlaneWithAngle stores after the angle row's own two. */
typedef struct PxyAngle {
    float rotX;
    float rotY;
} PxyAngle;

/* Adds a clip plane with its angle row; the rotation fills the row's last two components (X2
 * pxySetClipPlaneWithAngle). */
void pxySetClipPlaneWithAngle(PxyRowBits *plane, PxyRowBits *angle, PxyAngle *rotation)
{
    if (pxyState.clipPlanes == 0) {
        pxyState.clipPlanes = xglPacketReserve(PXY_CLIP_TABLE_QUADWORDS);
    }
    if (pxyState.clipPlaneCount < PXY_CLIP_PLANE_MAX) {
        pxyState.clipPlanes->plane[pxyState.clipPlaneCount] = *plane;
        pxyState.clipPlanes->angle[pxyState.clipPlaneCount] = *angle;
        pxyState.clipPlanes->angle[pxyState.clipPlaneCount].row.component[2] = rotation->rotX;
        {
            /* kept: rotY read into a local; the original loads it before the second slot address. */
            float rotY = rotation->rotY;

            pxyState.clipPlanes->angle[pxyState.clipPlaneCount].row.component[3] = rotY;
        }
        pxyState.clipPlaneCount++;
        pxyState.renderStatus |= NML_RENDER_CLIP_PLANE_ANGLE;
    }
}

/* Adds a clip plane pair unless both rows are zero; the first pair also fills the second entry. */
void pxyAddClipPlanePair(PxyRowBits *plane, PxyRowBits *angle)
{
    if (plane->rowWords[0] != 0 || plane->rowWords[1] != 0 || plane->rowWords[2] != 0 || angle->rowWords[0] != 0
        || angle->rowWords[1] != 0 || angle->rowWords[2] != 0) {
        if (pxyState.clipPlanes == 0) {
            pxyState.clipPlanes = xglPacketReserve(PXY_CLIP_TABLE_QUADWORDS);
        }
        if (pxyState.clipPlaneCount < PXY_CLIP_PLANE_MAX) {
            pxyState.clipPlanes->plane[pxyState.clipPlaneCount] = *plane;
            pxyState.clipPlanes->angle[pxyState.clipPlaneCount] = *angle;
            if (pxyState.clipPlaneCount == 0) {
                pxyState.clipPlanes->plane[1] = *plane;
                pxyState.clipPlanes->angle[1] = *angle;
            }
            pxyState.renderStatus |= NML_RENDER_CLIP_PLANE_PAIR;
            pxyState.clipPlaneCount++;
        }
    }
}

/* Stores one clip plane with its angle row as the only plane, together with the break-up parameters
 * (mode, progress, scale, push and the part mask), and sets render status 0x8000 and render level 0x8. Nothing is stored unless
 * a row is nonzero. */
void pxySetBreakup(PxyRowBits *plane, PxyRowBits *angle, int maskedPlaneCount, float x, float y, float z, u32 *planeMask) {
    if (plane->rowWords[0] != 0 || plane->rowWords[1] != 0 || plane->rowWords[2] != 0 || angle->rowWords[0] != 0 || angle->rowWords[1] != 0 || angle->rowWords[2] != 0) {
        PxyModelRenderState *renderState = &gPxyModelRenderStateStorage;
        PxyPlaneTable *planes;

        if (renderState->clipPlanes == 0) {
            renderState->clipPlanes = xglPacketReserve(5);
        }
        planes = renderState->clipPlanes;
        planes->plane[0] = *plane;
        renderState->clipPlaneCount = 1;
        planes->angle[0] = *angle;
        renderState->breakupMode = maskedPlaneCount;
        renderState->breakupMask = planeMask;
        renderState->breakupPush = z;
        renderState->breakupProgress = x;
        renderState->renderStatus |= 0x8000;
        renderState->breakupScale = y;
        renderState->renderLevel |= 8;
    }
}

float pxyKeyInterpolate(const Vector4 *keyA, const Vector4 *keyB, float time, float blend);

/* A key value with bit 0 set is held (not interpolated) when the weight reaches PXY_KEY_HOLD_WEIGHT. */
#define PXY_KEY_HOLD_WEIGHT 0.2f
/* Bit 0 of the key value (read as an integer) marks a held key. */
#define PXY_KEY_HELD_BIT 1

/* The value of a key track (x time, y value) at time. */
float pxyInterpolateKeys(int count, Vector4 *keyframes, float time, float weight)
{
    int i;

    if (time <= keyframes[0].x) {
        return keyframes[0].y;
    }
    if (time >= keyframes[count - 1].x) {
        return keyframes[count - 1].y;
    }
    if (count == 1) {
        return keyframes[0].y;
    }
    i = 0;
    while (i < count) {
        if (time < keyframes[i].x) {
            break;
        }
        i++;
    }
    i--;
    if (i < 0) {
        return keyframes[0].y;
    }
    if (weight >= PXY_KEY_HOLD_WEIGHT) {
        union {
            float value;
            u32 bits;
        } key;

        key.value = keyframes[i].y;
        if (key.bits & PXY_KEY_HELD_BIT) {
            return keyframes[i].y;
        }
    }
    return pxyKeyInterpolate(&keyframes[i], &keyframes[i + 1], time, 1.0f);
}

#include "gs.h"

extern XglRenderStateBlock gRenderStateBlock;

#define PXY_SHADOW_QUADWORDS 0x36

/* A vector the pxy code also moves as four words. */
void xglVectorNormal(Vector4 *destination, const Vector4 *source);
void xglVectorScale(Vector4 *destination, Vector4 *source, float scale);
void xglVectorScaleXYZ(Vector4 *destination, const Vector4 *source, float scale);
f32 xglPointLength(void *from, void *to);
void xglMatrixScale(Matrix *destination, Matrix *source, Vector4 *scale);
void xglMatrixStackTrans(Vector4 *translation);
void xglMatrixStackRotZ(float angle);
void xglMatrixStackScale(Vector4 *scale);
void xglMatrixStackInverse(void);
void xglMatrixStackMul(Matrix4 matrix);
void xglMatrixInverse(Matrix4 inverseMatrix, Matrix4 matrix);
void xglVectorMulMat(Vector4 *transformedVector, Matrix4 matrix, const Vector4 *vector);
struct XglCamera *xglStudioSelectGetActiveCamera(int cameraIndex);
void _ModelCalcClipInitMat1(float (*planeSet)[4], Matrix4 matrix);
int _ModelCalcClipMat1(Vector4 *point);
int xglCullingPollCheck(XglCamera *camera, Vector4 *sphere);
float atan2f(float, float);

/* Sets up the shadow projector of the current model: its bounds from the light direction, the light, view and
 * projection matrices, and the texture and lighting data the shadow pass draws with. */
void pxySetupShadowProjector(PxyModelHeader *modelHeader)
{
    int texWidth = 0x400;
    int texHeight = 0x200;
    PxyShadow *shadow = pxyState.currentShadow;
    volatile float rotX;
    volatile float rotY;
    volatile float horizontal;
    Matrix inverse;
    PxyVector scale = { { pxyState.shadowScale * 128.0f, pxyState.shadowScale * -128.0f, 8000.0f, 1.0f } };
    PxyVector size = { { 128.0f, 64.0f, 1.0f, 1.0f } };
    PxyVector offset = { { 2045.0f, 2045.0f, 0.0f, 1.0f } };
    AlignedVector4 direction;
    float zoom = 1.0f;
    float extent = modelHeader->sphere.w;

    if (pxyState.drawFlags & 0x10) {
        if (pxyState.drawMatrix.rows[3][0] != 0.0f || pxyState.drawMatrix.rows[3][1] != 0.0f || pxyState.drawMatrix.rows[3][2] != 0.0f) {
        }
        if (pxyState.fadeMetric < 139000.0f) {
            pxyState.shadowMode = 0;
            return;
        } else if (pxyState.fadeMetric < 173000.0f) {
            pxyState.shadowAlpha *= 1.0f - (173000.0f - pxyState.fadeMetric) / 34000.0f;
        }
    }
    if (pxyState.currentShadow == 0) {
        pxyState.currentShadow = xglPacketReserve(PXY_SHADOW_QUADWORDS);
    }
    shadow = pxyState.currentShadow;
    QuadwordCopy(&shadow->center, &pxyState.modelPosition);
    extent = modelHeader->sphere.w * 3.0f;
    if (modelHeader->sphere.w >= 1.0f) {
        extent = modelHeader->sphere.w * 5.0f;
    }
    if (extent < 0.968f) {
        extent = 0.968f;
    }
    zoom = 0.968f / extent;
    scale.vector.x *= zoom;
    scale.vector.y *= zoom;
    if (pxyState.currentLight->shadows[0].w == 0.0f) {
        direction.x = pxyState.currentLight->directions[0][0];
        direction.y = 2.0f;
        direction.z = pxyState.currentLight->directions[0][2];
        direction.w = 1.0f;
        if (pxyState.drawFlags & 0x10) {
            direction.y = pxyState.currentLight->directions[0][1];
        }
    } else {
        direction.x = pxyState.currentLight->shadows[0].x;
        direction.y = pxyState.currentLight->shadows[0].y;
        direction.z = pxyState.currentLight->shadows[0].z;
        direction.w = 1.0f;
    }
    xglVectorNormal(&direction, &direction);
    QuadwordCopy(&shadow->min, &shadow->center);
    QuadwordCopy(&shadow->max, &shadow->center);
    if (pxyState.drawFlags & 0x10) {
        float tilt;

        shadow->min.x -= modelHeader->sphere.w;
        shadow->min.y -= modelHeader->sphere.w;
        shadow->min.z -= modelHeader->sphere.w;
        shadow->max.x += modelHeader->sphere.w;
        shadow->max.y += modelHeader->sphere.w;
        shadow->max.z += modelHeader->sphere.w;
        tilt = 1.0f;
        if (direction.y != 0.0f) {
            tilt = __builtin_fabsf((direction.x * direction.x + direction.z * direction.z) / direction.y);
        }
        if (tilt < 1.0f) {
            tilt = 1.0f;
        }
        if (direction.x > 0.0f) {
            shadow->min.x -= direction.x * tilt * modelHeader->sphere.w * 1.3f;
            shadow->max.x += direction.x * tilt * modelHeader->sphere.w * 0.3f;
        } else {
            shadow->max.x -= direction.x * tilt * modelHeader->sphere.w * 1.3f;
            shadow->min.x += direction.x * tilt * modelHeader->sphere.w * 0.3f;
        }
        if (direction.z > 0.0f) {
            shadow->min.z -= direction.z * tilt * modelHeader->sphere.w * 1.3f;
            shadow->max.z += direction.z * tilt * modelHeader->sphere.w * 0.3f;
        } else {
            shadow->max.z -= direction.z * tilt * modelHeader->sphere.w * 1.3f;
            shadow->min.z += direction.z * tilt * modelHeader->sphere.w * 0.3f;
        }
        if (!(direction.y > 0.0f)) {
            shadow->max.y += modelHeader->sphere.w;
            shadow->min.y -= modelHeader->sphere.w * 0.5f;
        } else {
            shadow->min.y -= modelHeader->sphere.w * 1.5f;
            shadow->max.y -= modelHeader->sphere.w * 0.5f;
        }
    } else {
        float tilt;
        float lift;

        shadow->min.x -= modelHeader->sphere.w;
        shadow->min.y -= modelHeader->sphere.w;
        shadow->min.z -= modelHeader->sphere.w;
        shadow->max.x += modelHeader->sphere.w;
        shadow->max.y += modelHeader->sphere.w;
        shadow->max.z += modelHeader->sphere.w;
        tilt = 1.0f;
        lift = 0.0f;
        if (modelHeader->sphere.w >= 5.0f) {
            lift = modelHeader->sphere.w * 1.9f;
        } else if (modelHeader->sphere.w >= 2.0f) {
            lift = modelHeader->sphere.w;
        }
        if (direction.y != 0.0f) {
            tilt = __builtin_fabsf((direction.x * direction.x + direction.z * direction.z) / direction.y);
        }
        if (tilt < 1.0f) {
            tilt = 1.0f;
        }
        if (direction.x != 0.0f || direction.z != 0.0f) {
            if (direction.x > 0.0f) {
                shadow->min.x -= __builtin_fabsf(direction.x * tilt * modelHeader->sphere.w * 1.5f + lift);
                shadow->max.x += __builtin_fabsf(direction.x * tilt * modelHeader->sphere.w * 0.3f);
            } else {
                shadow->max.x += __builtin_fabsf(direction.x * tilt * modelHeader->sphere.w * 1.5f + lift);
                shadow->min.x -= __builtin_fabsf(direction.x * tilt * modelHeader->sphere.w * 0.3f);
            }
            if (direction.z > 0.0f) {
                shadow->min.z -= __builtin_fabsf(direction.z * tilt * modelHeader->sphere.w * 1.5f + lift);
                shadow->max.z += __builtin_fabsf(direction.z * tilt * modelHeader->sphere.w * 0.3f);
            } else {
                shadow->max.z += __builtin_fabsf(direction.z * tilt * modelHeader->sphere.w * 1.5f + lift);
                shadow->min.z -= __builtin_fabsf(direction.z * tilt * modelHeader->sphere.w * 0.3f);
            }
        }
        if (direction.y > 0.0f) {
            shadow->min.y -= modelHeader->sphere.w * 1.5f;
            shadow->max.y -= modelHeader->sphere.w * 0.5f;
        } else {
            shadow->max.y += modelHeader->sphere.w;
            shadow->min.y -= modelHeader->sphere.w * 0.5f;
        }
    }
    shadow->bounds.x = (shadow->max.x + shadow->min.x) * 0.5f;
    shadow->bounds.y = (shadow->max.y + shadow->min.y) * 0.5f;
    shadow->bounds.z = (shadow->max.z + shadow->min.z) * 0.5f;
    shadow->bounds.w = xglPointLength(&shadow->max, &shadow->min) * 0.5f;
    {
        XglCamera *camera = xglStudioSelectGetActiveCamera(0);

        if (camera != 0) {
            Matrix clip;

            xglMatrixUnit(clip.rows);
            _ModelCalcClipInitMat1(camera->volume[0].planeSet[0], clip.rows);
            if (_ModelCalcClipMat1(&shadow->bounds) == 0) {
                pxyState.renderStatus &= ~0x2;
            } else if ((pxyState.drawFlags & 0x10) && xglCullingPollCheck(camera, &shadow->bounds)) {
                pxyState.renderStatus &= ~0x2;
            }
            if ((pxyState.renderStatus & 0x20) && (pxyState.renderStatus & 0x10)) {
                pxyState.renderStatus &= ~0x2;
            }
        }
    }
    horizontal = __builtin_sqrtf(direction.x * direction.x + direction.z * direction.z);
    rotY = -atan2f(direction.x, -direction.z);
    rotX = atan2f(direction.y, horizontal);
    {
        AlignedVector4 eye = direction;

        xglVectorScale(&eye, &eye, 0.0f);
        Vu0AddVectorXYZ(&eye, &eye, &shadow->center);
        xglMatrixStackUnit();
        xglMatrixStackTrans(&eye);
        xglMatrixStackRotY(rotY);
        xglMatrixStackRotX(rotX);
        xglMatrixStackInverse();
        xglMatrixStackSave(shadow->view.rows);
        xglVectorNormal(&direction, &direction);
        xglVectorScale(&direction, &direction, 3.0f);
        Vu0AddVectorXYZ(&direction, &direction, &shadow->center);
        xglMatrixStackUnit();
        xglMatrixStackTrans(&direction);
        xglMatrixStackRotY(rotY);
        xglMatrixStackRotX(rotX);
        xglMatrixStackRotZ(1.5707964f);
        xglMatrixStackSave(shadow->light.rows);
        xglMatrixStackInverse();
        xglMatrixStackSave(inverse.rows);
        xglMatrixStackUnit();
        offset.vector.x -= (gRenderStateBlock.frame_width - size.vector.x) * 0.5f;
        offset.vector.y -= (gRenderStateBlock.frame_height - size.vector.y) * 0.5f;
        xglMatrixStackTrans(&offset.vector);
        xglMatrixStackScale(&scale.vector);
        xglMatrixStackMul(inverse.rows);
        xglMatrixStackSave(shadow->project.rows);
        memset(&shadow->lighting, 0, sizeof(shadow->lighting));
        if (pxyState.shadowMode == 4) {
            shadow->alphaData = 0x42;
        } else {
            shadow->alphaData = 0x89;
        }
        shadow->x = 0;
        shadow->y = 0;
        shadow->width = 0x80;
        shadow->height = 0x40;
        shadow->repeatU = 0;
        shadow->repeatV = 0;
        shadow->frameBase = gRenderStateBlock.texture_base;
        shadow->scale.vector.x = 64.0f / (zoom * 128.0f);
        shadow->scale.vector.y = 64.0f / (zoom * 128.0f);
        shadow->unk330 = 0;
        shadow->clutOffset = 0;
        shadow->psm = GS_PSMCT32;
        {
            PxyVector depth = { { 0.0f, 0.0f, 1000.0f, 1.0f } };
            Matrix texture;
            int wrapU;
            int wrapV;
            int minU;
            int maxU;
            int minV;
            int maxV;

            scale.vector.x = (float)shadow->width * 0.015625f * shadow->scale.vector.x;
            scale.vector.y = (float)shadow->height * 0.015625f * shadow->scale.vector.y;
            scale.vector.z = scale.vector.w = 1.0f;
            xglMatrixScale(&texture, &shadow->light, &scale.vector);
            xglVectorMulMat(&shadow->unk2D0, texture.rows, &depth.vector);
            Vu0SubVectorXYZ(&shadow->direction, &shadow->unk2D0, texture.rows[3]);
            xglMatrixInverse(shadow->textureInverse.rows, texture.rows);
            xglVectorNormal(&shadow->direction, &shadow->direction);
            switch (shadow->psm) {
            case GS_PSMT4:
                shadow->tex0 = GS_SET_TEX0(shadow->frameBase << 5, 16, GS_PSMT4, 10, 9, 1, 0,
                                           (shadow->frameBase << 5) + shadow->clutOffset, 0, 0, 0, 1);
                break;
            case GS_PSMT8:
                shadow->tex0 = GS_SET_TEX0(shadow->frameBase << 5, 16, GS_PSMT8, 10, 9, 1, 0,
                                           (shadow->frameBase << 5) + shadow->clutOffset, 0, 0, 0, 1);
                break;
            case GS_PSMCT32:
                shadow->tex0 = GS_SET_TEX0(shadow->frameBase << 5, 8, GS_PSMCT32, 9, 9, 1, 0, 0, 0, 0, 0, 1);
                texWidth = 0x200;
                texHeight = 0x200;
                break;
            }
            wrapU = shadow->repeatU ? GS_REGION_REPEAT : GS_REGION_CLAMP;
            wrapV = shadow->repeatV ? GS_REGION_REPEAT : GS_REGION_CLAMP;
            minU = shadow->repeatU ? shadow->width - 1 : shadow->x;
            maxU = shadow->repeatU ? shadow->x : shadow->x + shadow->width - 1;
            minV = shadow->repeatV ? shadow->height - 1 : shadow->y;
            maxV = shadow->repeatV ? shadow->y : shadow->y + shadow->height - 1;
            shadow->clamp = GS_SET_CLAMP(wrapU, wrapV, minU, maxU, minV, maxV);
            shadow->uv.vector.y = (float)shadow->width / (float)texWidth;
            shadow->uv.vector.x = (float)shadow->x / (float)texWidth + shadow->uv.vector.y * 0.5f;
            shadow->uv.vector.w = -(float)shadow->height / (float)texHeight;
            shadow->uv.vector.z = (float)shadow->y / (float)texHeight - shadow->uv.vector.w * 0.5f;
            xglVectorScaleXYZ(&shadow->direction, &shadow->direction, -1.0f);
            shadow->lighting.direction.x = shadow->direction.x;
            shadow->lighting.direction.y = shadow->direction.y;
            shadow->lighting.direction.z = shadow->direction.z;
            shadow->lighting.color[0] = shadow->lighting.color[1] = shadow->lighting.color[2] = 1.0f;
        }
    }
}

extern f32 pxyTrackValueWindow[];

/* One track record: the kind and mode bytes are the only fields read here. */
typedef struct PxyTrackRecord {
    int keyCount; /* +0x00 */
    int minTime; /* +0x04 */
    int maxTime; /* +0x08 */
    u8 unk0C[4];
    int time; /* +0x10: 24.8 fixed point */
    float leafValue; /* +0x14: the value when there are no keys */
    s8 trackValueKind; /* +0x18 */
    s8 trackValueMode; /* +0x19: nonzero when the value is taken from the render state */
    u8 unk1A[6];
    Vector4 keys[1]; /* +0x20 */
} PxyTrackRecord;

/* Writes the track value of slot trackIndex + 1 for a record whose value mode is 1: kind 0 takes the
 * value at render state +0x368, a kind equal to the mode takes +0x36c. */
void pxyTrackValueFromRecord(s32 unused_arg0, PxyTrackRecord *trackRecord, s32 trackIndex)
{
  f32 *trackValueSlot;
  f32 zeroKindTrackValue;
  f32 matchedKindValue;
  s32 trackValueMode;
  s32 trackValueKind;
  s32 trackValueIndex;
  trackValueMode = trackRecord->trackValueMode;
  if (trackValueMode == 1)
  {
    trackValueKind = trackRecord->trackValueKind;
    trackValueIndex = trackIndex + 1;
    trackValueSlot = &pxyTrackValueWindow[trackValueIndex];
    if (trackValueKind == 0)
    {
      zeroKindTrackValue = pxyTrackValueWindow[-98]; /* gPxyModelRenderState +0x368 */
      *trackValueSlot = zeroKindTrackValue;
      return;
    }
    if (trackValueKind == trackValueMode)
    {
      matchedKindValue = pxyTrackValueWindow[-97]; /* gPxyModelRenderState +0x36c */
      *trackValueSlot = matchedKindValue;
    }
  }
}

/* Header of a track table: the blend weight and the number of records. */
typedef struct PxyTrackHeader {
    float weight; /* +0x00 */
    int count; /* +0x04 */
} PxyTrackHeader;

/* One flags-0x10 entry: a looping time and the offsets of its branch records. */
typedef struct PxyTrackEntry {
    int count; /* +0x00 */
    int loopStart; /* +0x04 */
    int loopEnd; /* +0x08 */
    int time; /* +0x0c: 24.8 fixed point */
    int partOffsets[31]; /* +0x10 */
    signed char frozen; /* +0x8c */
} PxyTrackEntry;

#define PXY_TRACKED_HEADER_BASE 52 /* the tracked-header list is flagSearchHeaders + 52 (+0x10950) */

float fmodf(float, float);
void tiWaterObjectUpdate(PxyModelHeader *pxyModelPack, int isPaused);

/* Advances the track values of a model header. A header with PXY_HEADER_TRACK_VALUES gets each track record
 * interpolated at animTime into trackValues (kinds 0 and 1 wrapped into [-8, 8]); a header with
 * PXY_HEADER_BEST_RECORDS gets its loop times advanced and its best branch stored in trackBestRecords. The
 * update runs when the header is not in the tracked list yet or render status 0x100 is set; a water header is then
 * updated too. */
void pxyUpdateHeaderTracks(PxyModelHeader *header)
{
    int i;
    int trackedIndex;

    trackedIndex = -1;
    for (i = 0; i < gPxyModelRenderStateStorage.unk690; i++) {
        if (gPxyModelRenderStateStorage.flagSearchHeaders[PXY_TRACKED_HEADER_BASE + i] == (int)header) {
            trackedIndex = i;
            break;
        }
    }
    if (trackedIndex < 0 || (gPxyModelRenderStateStorage.renderStatus & PXY_STATUS_FLAG_100) != 0) {
        if ((header->flags & PXY_HEADER_TRACK_VALUES) != 0) {
            int k;
            PxyTrackHeader *track;
            int *offsets;
            PxyTrackRecord *trackPart;
            float result;
            float value;

            track = (PxyTrackHeader *)((u8 *)header + header->offset74);
            offsets = (int *)((u8 *)header + header->offset78);
            for (k = 0; k < track->count; k++) {
                trackPart = (PxyTrackRecord *)((u8 *)header + offsets[k]);
                value = gPxyModelRenderStateStorage.animTime;
                if (trackPart->trackValueMode != 0) {
                    pxyTrackValueFromRecord((s32) header, trackPart, k);
                    continue;
                }
                if (gPxyModelRenderStateStorage.paused == 0) {
                    trackPart->time = trackPart->time + 256;
                }
                if ((gPxyModelRenderStateStorage.renderStatus & PXY_STATUS_FLAG_100) == 0) {
                    value = (float)(trackPart->time / 256)
                        + (float)(trackPart->time % 256) / 256.0f;
                }
                value = fmodf(value, (float)(trackPart->maxTime - trackPart->minTime)) + (float)trackPart->minTime;
                result = pxyInterpolateKeys(trackPart->keyCount, trackPart->keys, value, track->weight);
                if (trackPart->trackValueKind == 2) {
                    float fraction;
                    fraction = result - (float)(int)result;
                    if (fraction >= 0.5f) {
                        result = result + 0.5f;
                    }
                } else if (trackPart->trackValueKind == 0 || trackPart->trackValueKind == 1) {
                    /* Wrap into [-8, 8]. Plain while loops compile differently, hence the break form. */
                    while (1) {
                        if (result > 8.0f) {
                            result = result - 8.0f;
                        } else {
                            break;
                        }
                    }
                    while (1) {
                        if (result < -8.0f) {
                            result = result + 8.0f;
                        } else {
                            break;
                        }
                    }
                }
                gPxyModelRenderStateStorage.trackValues[(k + 1) / 4][(k + 1) % 4] = result;
            }
        }
        if ((header->flags & PXY_HEADER_BEST_RECORDS) != 0) {
            float best;
            float value;
            int k;
            PxyTrackHeader *track;
            int *offsets;
            int i;
            PxyTrackEntry *entry;
            int bestIndex;
            PxyTrackRecord *branch;

            track = (PxyTrackHeader *)((u8 *)header + header->trackOffset);
            offsets = (int *)((u8 *)header + header->entryOffsets);
            for (k = 0; k < track->count; k++) {
                entry = (PxyTrackEntry *)((u8 *)header + offsets[k]);
                bestIndex = 0;
                best = 0.0f;
                if (entry->frozen != 0) {
                    continue;
                }
                if (gPxyModelRenderStateStorage.paused == 0) {
                    entry->time = entry->time + 256;
                }
                if (entry->time > (entry->loopEnd << 8)) {
                    entry->time = entry->time - (entry->loopEnd << 8) + (entry->loopStart << 8);
                }
                if (entry->time < (entry->loopStart << 8)) {
                    entry->time = entry->loopStart << 8;
                }
                for (i = 0; i < entry->count; i++) {
                    value = 0.0f;
                    branch = (PxyTrackRecord *)((u8 *)header + entry->partOffsets[i]);
                    if (branch->keyCount == 0) {
                        value = branch->leafValue;
                    } else {
                        value = pxyInterpolateKeys(branch->keyCount, branch->keys,
                                              (float)(entry->time / 256) + (float)(entry->time % 256) / 256.0f,
                                              track->weight);
                    }
                    if (best < value) {
                        best = value;
                        bestIndex = i;
                    }
                }
                gPxyModelRenderStateStorage.trackBestRecords[k].best = best;
                gPxyModelRenderStateStorage.trackBestRecords[k].rawWords[PXY_BEST_INDEX] = bestIndex;
                gPxyModelRenderStateStorage.trackBestRecords[k].rawWords[PXY_BEST_COUNT] = entry->count;
            }
        }
    }
    if (header->waterFlag != 0) {
        tiWaterObjectUpdate(header, gPxyModelRenderStateStorage.paused);
    }
}

/* Places one draw slot's batch: overlay packets (header flags 0x81) and separate batches (batch flag 0x100000) go to their own
 * lists; other batches are linked into the depth-sorted list through nextBatch, from the list head at tail.unk2000. */
void pxyDrawSlotSortBatch(PxyDrawSlot *drawSlot, PxyDrawPacket *packet) {
    PxyBatchTable *batchTable;
    PxyBatch *batch;
    int sortCursor;

    if (drawSlot == 0) {
        return;
    }
    batchTable = &pxyState.batchTables[0];
    batch = &batchTable->batches[batchTable->tail.count];
    if (packet->header->flags & 0x81) {
        pxyState.overlayBatches[pxyState.overlayBatchCount++] = batch;
        drawSlot->packet = packet;
        drawSlot->batch = pxyState.batchTables[0].tail.count++;
        drawSlot->translucentBatch = pxyState.batchTables[1].tail.count++;
        return;
    }
    if (batch->batchFlags & 0x100000) {
        pxyState.separateBatches[pxyState.separateBatchCount++] = batch;
        drawSlot->packet = packet;
        drawSlot->batch = pxyState.batchTables[0].tail.count++;
        drawSlot->translucentBatch = pxyState.batchTables[1].tail.count++;
        return;
    }
    if (packet->shadowMode) {
        pxyState.shadowBatches[pxyState.shadowBatchCount++] = batch;
    }
    if (pxyState.firstBatch == 0) {
        batchTable->tail.unk2000 = batchTable->tail.count;
        batchTable->tail.unk2004 = batchTable->tail.count;
        pxyState.firstBatch = batch;
        pxyState.lastBatch = batch;
    } else {
        sortCursor = batchTable->tail.unk2000;
        while (1) {
            if (sortCursor < 0 || sortCursor >= 256) {
                break;
            }
            if ((batchTable->batches[sortCursor].depth < batch->depth &&
                 !(batchTable->batches[sortCursor].packet->renderLevel & 0x10)) ||
                (packet->renderLevel & 0x10)) {
                if (batchTable->batches[sortCursor].unk10 < 0) {
                    batchTable->batches[sortCursor].unk10 = batchTable->tail.count;
                    batch->nextBatch = sortCursor;
                    batchTable->tail.unk2000 = batchTable->tail.count;
                    pxyState.firstBatch = batch;
                    break;
                }
                if (batchTable->batches[sortCursor].unk10 < 0 || batchTable->batches[sortCursor].unk10 >= 256) {
                    break;
                }
                batchTable->batches[batchTable->batches[sortCursor].unk10].nextBatch = batchTable->tail.count;
                batch->unk10 = batchTable->batches[sortCursor].unk10;
                batch->nextBatch = sortCursor;
                batchTable->batches[sortCursor].unk10 = batchTable->tail.count;
                break;
            }
            if (batchTable->batches[sortCursor].nextBatch < 0) {
                batchTable->batches[sortCursor].nextBatch = batchTable->tail.count;
                batch->unk10 = sortCursor;
                batch->nextBatch = -1;
                pxyState.lastBatch = batch;
                break;
            }
            sortCursor = batchTable->batches[sortCursor].nextBatch;
        }
    }
    drawSlot->packet = packet;
    drawSlot->batch = pxyState.batchTables[0].tail.count++;
    drawSlot->translucentBatch = pxyState.batchTables[1].tail.count++;
}

/* Appends one draw slot's batch at the end of the sorted list (no depth search), then sets the slot's batch indices. */
void pxyDrawSlotAppendBatch(PxyDrawSlot *drawSlot, PxyDrawPacket *packet) {
    PxyBatchTable *batchTable;
    PxyBatch *batch;

    if (drawSlot == 0) {
        return;
    }
    batchTable = &pxyState.batchTables[0];
    batch = &batchTable->batches[batchTable->tail.count];
    if (pxyState.firstBatch == 0) {
        batchTable->tail.unk2000 = batchTable->tail.count;
        batchTable->tail.unk2004 = batchTable->tail.count;
        pxyState.firstBatch = batch;
        pxyState.lastBatch = batch;
    } else if (pxyState.lastBatch != 0) {
        pxyState.lastBatch->nextBatch = (u16) batchTable->tail.count;
        batch->unk10 = (u16) batchTable->tail.unk2000;
        batch->nextBatch = -1;
        pxyState.lastBatch = batch;
    }
    drawSlot->packet = packet;
    drawSlot->batch = pxyState.batchTables[0].tail.count++;
    drawSlot->translucentBatch = pxyState.batchTables[1].tail.count++;
}

void _CurSetViewScaleTrans(Vector4 *scale, Vector4 *translation);
int _CurRotTransPersClipScreen(ScreenVector4 *screenOut, const Vector4 *point);
float tanf(float x);

/* Fade metric of a point for a camera: its view depth scaled by scale over tan(half the field of view);
 * 10000000 when the point is behind the camera, 0 when there is no camera. */
float pxyCalcFadeMetric(int cameraIndex, const Vector4 *point, float scale) {
    ScreenVector4 screen;
    float fadeMetric;
    XglCamera *camera;

    fadeMetric = 0.0f;
    camera = xglStudioSelectGetActiveCamera(cameraIndex);
    if (camera == 0) {
        return fadeMetric;
    }
    _CurMatrixSet(&camera->volume[0].viewMatrix);
    _CurSetViewScaleTrans(&camera->screen.screenScale, &camera->screen.screenOffset);
    _CurRotTransPersClipScreen(&screen, point);
    fadeMetric = (float)screen.z * scale / tanf(camera->travel.fov * 0.5f);
    if (fadeMetric < 0.0f) {
        fadeMetric = 10000000.0f;
    }
    return fadeMetric;
}

#define BYTE_OFFSET(base, off) ((u8 *) (base) + (off))

/* The model's bounding sphere in world space: the centre through the draw matrix, the radius
 * the larger one of the pack and its sub pack, scaled; the shadow heights follow the model's height. */
void pxyCalcModelBounds(PxyModelHeader *modelHeader)
{
    DoublewordVector4 sphere;
    PxyModelHeader *subPack;

    xglVectorScaleXYZ(&sphere.vector, &pxyState.modelPosition, 1.0f / pxyState.modelScaleMax);
    if (pxyState.jointMatrices == 0) {
        QuadwordCopy(&sphere, &modelHeader->sphere);
    }
    sphere.vector.w = 1.0f;
    xglVectorMulMat(&pxyState.modelPosition, pxyState.drawMatrix.rows, &sphere.vector);
    QuadwordCopy(&sphere, &pxyState.modelPosition);
    subPack = (PxyModelHeader *) BYTE_OFFSET(modelHeader, modelHeader->subPackOffset);
    if (subPack->sphere.w < modelHeader->sphere.w) {
        sphere.vector.w = modelHeader->sphere.w * pxyState.modelScaleMax;
    } else {
        sphere.vector.w = subPack->sphere.w * pxyState.modelScaleMax;
    }
    pxyState.modelPosition.w = sphere.vector.w;
    pxyState.boundSphere = sphere;
    pxyState.shadowHeightLower += pxyState.drawMatrix.rows[3][1];
    pxyState.shadowHeightUpper += pxyState.drawMatrix.rows[3][1];
    pxyState.fadeMetric = pxyCalcFadeMetric(0, &pxyState.modelPosition, sphere.vector.w);
}

/* Per-camera visibility of the model from its bound sphere and joint matrices. A model no camera sees is
 * hidden (render status 0x10 and modelHiddenFlag) unless it is forced visible. */
void pxyCalcCameraVisibility(void)
{
    int i;
    int anyVisible;
    Matrix4 clipMatrix;
    PxyModelHeader *modelHeader;
    int forceMask;
    XglCamera *camera;
    int visible;

    anyVisible = 0;
    modelHeader = gPxyModelRenderStateStorage.modelHeader;
    forceMask = (gPxyModelRenderStateStorage.renderStatus & 0x200000) | (gPxyModelRenderStateStorage.drawFlags & 0x1000);
    xglMatrixUnit(clipMatrix);
    for (i = 0; i < 4; i++) {
        camera = xglStudioSelectGetActiveCamera(i);
        if (pxyCameraEnabled[i] != 0 && camera != 0) {
            if ((gPxyModelRenderStateStorage.renderStatus & 0x800) || (gPxyModelRenderStateStorage.renderLevel & 0x8) || (modelHeader->flags & 0x88) || forceMask != 0) {
                gPxyModelRenderStateStorage.cameraVisible[i] = 1;
            } else {
                _ModelCalcClipInitMat1(camera->volume[0].planeSet[0], clipMatrix);
                visible = _ModelCalcClipMat1(&gPxyModelRenderStateStorage.boundSphere.vector);
                if (visible && (modelHeader->flags & 2)) {
                    visible = xglCullingPollCheck(camera, &gPxyModelRenderStateStorage.boundSphere.vector) == 0;
                }
                if ((gPxyModelRenderStateStorage.cameraVisible[i] = visible)) {
                    anyVisible = 1;
                } else if ((gPxyModelRenderStateStorage.renderLevel & 0x80) && gPxyModelRenderStateStorage.globalMatrices != 0 && !(gPxyModelRenderStateStorage.drawFlags & 0x10)) {
                    int j;

                    _ModelCalcClipInitMat1(camera->volume[0].planeSet[0], clipMatrix);
                    for (j = 0; j < modelHeader->nJointMatrix; j++) {
                        if (_ModelCalcClipMat1(&gPxyModelRenderStateStorage.globalMatrices[j].vectors[3])) {
                            gPxyModelRenderStateStorage.cameraVisible[i] = 1;
                            anyVisible = 1;
                            break;
                        }
                    }
                }
            }
            if (gPxyModelRenderStateStorage.renderStatus & 0x2) {
                gPxyModelRenderStateStorage.cameraVisible[i] = 1;
            }
        }
    }
    if (anyVisible == 0) {
        if (!(gPxyModelRenderStateStorage.renderStatus & 0x800) && !(gPxyModelRenderStateStorage.renderLevel & 0x8) && !(modelHeader->flags & 0x88) && forceMask == 0) {
            gPxyModelRenderStateStorage.renderStatus |= 0x10;
        }
    }
    if (gPxyModelRenderStateStorage.hideRequested != 0 && gPxyModelRenderStateStorage.frameMask == 0) {
        gPxyModelRenderStateStorage.renderStatus |= 0x10;
    }
    if (gPxyModelRenderStateStorage.renderStatus & 0x10) {
        gPxyModelRenderStateStorage.modelHiddenFlag = 1;
    }
}

/* The per-camera fog factors of one geometry, at pxyState.geometryFogFactors. */
typedef struct PxyGeometryFog {
    int camera[4];
} PxyGeometryFog;

int nmlModelGetFogParaStudio(const Vector4 *position, int studio);

/* Adds the XYZ parts of first and second into destination. */
/* Adds the XYZ parts of first and second into destination. */
static inline void pxyVectorAddXYZ(Vector4 *destinationVector, Vector4 *leftVector, Vector4 *rightVector)
{
    Vu0AddVectorXYZ(destinationVector, leftVector, rightVector);
}

/* pxyCalcFogFactors: under fog, the fog factor of every enabled camera for the model and for each geometry. */
void pxyCalcFogFactors(PxyModelHeader *modelHeader)
{
    int i;
    int j;

    if (!(pxyState.renderStatus & 1)) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (pxyCameraEnabled[i] != 0) {
            if (pxyState.renderStatus & 0x400) {
                pxyState.cameraFog[i] = 0xA00;
            } else {
                pxyState.cameraFog[i] =
                    nmlModelGetFogParaStudio(&pxyState.boundSphere.vector, i) << 4;
            }
            if (pxyState.geometryFogFactors != 0) {
                for (j = 0; j < modelHeader->geometryCount; j++) {
                    AlignedVector4 position;

                    pxyVectorAddXYZ(&position, (Vector4 *) pxyState.partMatrices[j].rows[3],
                                    &pxyState.boundSphere.vector);
                    ((PxyGeometryFog *) pxyState.geometryFogFactors)[j].camera[i] =
                        nmlModelGetFogParaStudio(&position, i) << 4;
                }
            }
        }
    }
}

#define SPHERE_RADIUS 3 /* element index of the bound sphere radius (w) */

s32 xglCullingVolumeCount(void);
void xglMatrixMul(Matrix4 productMatrix, Matrix4 left, Matrix4 right);

/* Per-part visibility bits of the model for each enabled camera: each part sphere is scaled, tested against the
 * camera planes and the camera bit is OR-ed into partVisibilityFlags. */
void pxyCalcPartVisibility(PxyModelHeader *header)
{
    int camera;
    XglCamera *cam;
    int k;
    int mask64;
    PxyPart *part;
    Matrix4 product;
    Vector4 center;
    /* The scaled sphere is kept in a union with its element array: the original's radius store is
     * ordered against the following header loads as an any-type (union) access, not as a plain float. */
    union {
        AlignedVector4 vector;
        float elements[4];
    } sphere;
    u8 *visBits;

    for (camera = 0; camera < 4; camera++) {
        cam = xglStudioSelectGetActiveCamera(camera);
        if (pxyCameraEnabled[camera] == 0 || cam == 0) {
            continue;
        }
        part = gPxyModelRenderStateStorage.parts;
        mask64 = 0;
        if ((header->nJointMatrix != 0 && gPxyModelRenderStateStorage.jointMatrices != 0) || (gPxyModelRenderStateStorage.renderLevel & PXY_LEVEL_FLAG_8)) {
            mask64 = 0xF;
        }
        _ModelCalcClipInitMat1(cam->volume[0].planeSet[0], gPxyModelRenderStateStorage.drawMatrix.rows);
        if ((gPxyModelRenderStateStorage.renderStatus & PXY_STATUS_FLAG_800) || (header->flags & (PXY_HEADER_FLAG_8 | PXY_HEADER_FLAG_80))) {
            int bits = (1 << camera) & 0xFF;
            int visible;
            int partBits;
            int hit;
            for (k = 0; k < header->partCount; k++, part++) {
                partBits = (part->flags & (PXY_PART_FLAG_20 | PXY_PART_FLAG_40)) ? bits : 0;
                xglMatrixMul(product, gPxyModelRenderStateStorage.drawMatrix.rows, gPxyModelRenderStateStorage.partMatrices[part->matrixIndex].rows);
                visible = 1;
                if (xglCullingVolumeCount()) {
                    center = part->sphere;
                    center.w = 1.0f;
                    xglVectorMulMat(&center, product, &center);
                    center.w = part->sphere.w;
                    visible = xglCullingPollCheck(cam, &center) == 0;
                }
                _ModelCalcClipInitMat1(cam->volume[0].planeSet[0], product);
                hit = _ModelCalcClipMat1(&part->sphere);
                gPxyModelRenderStateStorage.partVisibilityFlags[k] |= ((visible & hit) << camera) | mask64 | partBits;
            }
        } else {
            int bits = (1 << camera) & 0xFF;
            int visible;
            int partBits;
            int hit;
            visBits = gPxyModelRenderStateStorage.partVisibilityFlags;
            for (k = 0; k < header->partCount; part++, k++) {
                visible = 1;
                partBits = (part->flags & (PXY_PART_FLAG_20 | PXY_PART_FLAG_40)) ? bits : 0;
                /* QuadwordCopy: the original copies the 16-byte sphere with lq/sq; plain C struct copies compile to ld/sd or lwl/lwr */
                QuadwordCopy(&sphere.vector, &part->sphere);
                sphere.elements[SPHERE_RADIUS] *= gPxyModelRenderStateStorage.modelScaleMax;
                if (gPxyModelRenderStateStorage.modelHeader->flags & PXY_HEADER_FLAG_1) {
                    if (xglCullingVolumeCount()) {
                        visible = xglCullingPollCheck(cam, &sphere.vector) == 0;
                    }
                }
                _ModelCalcClipInitMat1(cam->volume[0].planeSet[0], gPxyModelRenderStateStorage.drawMatrix.rows);
                hit = _ModelCalcClipMat1(&sphere.vector);
                *visBits++ |= ((visible & hit) << camera) | mask64 | partBits;
            }
        }
    }
}

typedef struct PxyShuffleTable {
    int pairs[8][2];
} PxyShuffleTable;

extern const PxyShuffleTable pxyHeaderShuffleTable;

const PxyShuffleTable pxyHeaderShuffleTable = { {
    { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 0, 2 }, { 1, 3 }, { 2, 0 }, { 3, 1 } } };

/* Undoes the in-place scramble of a pxy modelHeader when flags bit 31 is set. */
void pxyUnscrambleHeader(PxyModelHeader *modelHeader)
{
    u8 *scrambledHeaderBytes;
    int i;
    u32 j;
    u8 pairSwapTemp;
    PxyShuffleTable shuffleTable;
    u8 shuffleTemp;

    if (modelHeader->flags & 0x80000000) {
        scrambledHeaderBytes = (u8 *)modelHeader;
        shuffleTable = pxyHeaderShuffleTable;
        for (i = *modelHeader->fileSize - 1; i >= 16; i--) {
            j = (2121 * i - 909) * (i - 1) + 0x16253495;
            j = j - 1;
            j = j % i;
            if (scrambledHeaderBytes[i] && scrambledHeaderBytes[j] && j >= 16) {
                shuffleTemp = scrambledHeaderBytes[i];
                scrambledHeaderBytes[i] = scrambledHeaderBytes[j];
                scrambledHeaderBytes[j] = shuffleTemp;
            }
        }
        for (i = 4; i < (*modelHeader->fileSize >> 2); i++) {
            if (i * 4 >= *modelHeader->fileSize) {
                continue;
            }
            if (scrambledHeaderBytes[i * 4] || scrambledHeaderBytes[i * 4 + 1] || scrambledHeaderBytes[i * 4 + 2] || scrambledHeaderBytes[i * 4 + 3]) {
                pairSwapTemp = scrambledHeaderBytes[i * 4 + shuffleTable.pairs[i % 8][0]];
                scrambledHeaderBytes[i * 4 + shuffleTable.pairs[i % 8][0]] = scrambledHeaderBytes[i * 4 + shuffleTable.pairs[i % 8][1]];
                scrambledHeaderBytes[i * 4 + shuffleTable.pairs[i % 8][1]] = pairSwapTemp;
            }
        }
        modelHeader->flags &= 0x7fffffff;
    }
}

#define PXY_BATCH_MAX 256
#define PXY_OPAQUE_ENTRY_END 4096      /* end of the opaque draw-entry range */
#define PXY_TRANSLUCENT_ENTRY_END 6656 /* end of the translucent draw-entry range */
/* Bits of the per-part flag bytes (PxyDrawPacket.partFlags). */
#define PXY_PART_VISIBLE 0x80 /* set for every part when the model is entered */
#define PXY_PART_MERGED 0x40  /* translucent part already attached to the previous entry */
#define PXY_PART_CAMERA_MASK 0xF /* per-camera visibility bits of a part, tested for header flag 1 */

/* The depth-sort record of a model with header flags 0x1000, at header->sortEntryOffset, one per part matrix. */
typedef struct PxySortEntry {
    u8 unk00[0xC];
    s16 matrix; /* +0x0c */
    s16 key; /* +0x0e */
} PxySortEntry;

typedef struct PxySortItem {
    Vector4Elements position;
    s16 start; /* +0x10 */
    s16 count;
    s16 key;
    s16 matrix;
    float depth; /* +0x18 */
    u8 unk1C[4];
} PxySortItem;

typedef struct PxySortGroup {
    int count;
    s16 start; /* +0x04 */
    s16 entryCount; /* +0x06 */
    u8 unk08[8];
    PxySortItem items[32]; /* +0x10 */
    PxySortItem *sorted[32]; /* +0x410 */
} PxySortGroup;

typedef struct PxySortWork {
    PxySortGroup groups[8];
    int groupCount; /* +0x2480 */
    int entryCount;
    PxyDrawEntry *entries; /* +0x2488 */
    PxySortItem *item; /* +0x248c */
    PxySortGroup *group; /* +0x2490 */
    int i; /* +0x2494 */
    PxySortEntry *sortEntries; /* +0x2498 */
    PxySortEntry *sortEntry; /* +0x249c */
    int j; /* +0x24a0 */
    PxyDrawEntry *out; /* +0x24a4 */
    PxySortItem **cursor; /* +0x24a8 */
    PxySortItem *swapped; /* +0x24ac */
    Matrix *matrixSet; /* +0x24b0 */
    Matrix *matrices; /* +0x24b4 */
    u8 unk24B8[8];
    float matrix[4][4]; /* +0x24c0 */
    Vector4 eye; /* +0x2500 */
    PxyDrawEntry buffer[0x35E]; /* +0x2510 */
} PxySortWork;

/* Address of draw entry INDEX of ENTRIES, computed as an integer with the scaled index first. */
#define PXY_ENTRY_AT(entries, index) ((PxyDrawEntry *) ((index) * sizeof(PxyDrawEntry) + (u32) (entries)))
#define PXY_HEADER_AT(header, offset) ((void *)((u8 *)(header) + (offset)))

void pxyUpdateHeaderTracks(PxyModelHeader *header);
void pxyCalcFogFactors(PxyModelHeader *header);
void pxyCalcPartVisibility(PxyModelHeader *header);
void pxySetupShadowProjector(PxyModelHeader *header);
void pxyDrawSlotSortBatch(PxyDrawSlot *slot, PxyDrawPacket *packet);
void xglMatrixStackLoad(Matrix4 matrix);
void xglMatrixStackMulVector(Vector4 *transformedVector, const Vector4 *vector);
void *xglPacketCopy16(const void *data, unsigned int qwc);
void *memcpy(void *destination, const void *source, unsigned int size);

/* Validates a "pxy" model, sets up its per-model state and queues its parts as draw batches; 1 when the model is
 * rejected. */
int pxySubmitModel(PxyModelHeader *modelHeader)
{
    XglCamera *camera;
    PxyDrawSlot *newSlot;
    PxyDrawSlot *slot;
    PxyRowBits vector;
    Vector4 direction;
    PxySortWork work;
    PxyDrawPacket *parentPacket;
    int i;
    float fadeFullDistance;
    float fadeZeroDistance;
    float fadeFactor;
    PxyDrawPacket *packet;
    PxyDrawPartRange *range;
    PxyDrawPartRange *translucentRange;
    PxyDrawEntry *entry;
    PxyDrawEntry *translucentEntry;
    PxyBatchTable *table;
    PxyBatch *batch;
    PxyBatchTable *translucentTable;
    PxyBatch *translucentBatch;
    PxySortWork *w;

    camera = xglStudioSelectGetActiveCamera(pxyState.activeCameraIndex);
    newSlot = 0;
    slot = 0;
    pxyState.modelHiddenFlag = 0;
    if (camera == 0) {
        pxyResetGlobals();
        return 1;
    }
    if (pxyState.batchedModelCount >= PXY_BATCH_MAX) {
        pxyResetGlobals();
        return 1;
    }
    if (pxyState.batchTables[0].tail.count >= PXY_BATCH_MAX) {
        pxyResetGlobals();
        return 1;
    }
    if ((u32)modelHeader & 0xF) {
        pxyResetGlobals();
        return 1;
    }
    if (modelHeader == 0 || modelHeader->magic[0] != 'p' || modelHeader->magic[1] != 'x' || modelHeader->magic[2] != 'y' || (int)(modelHeader->version * 10.0f) <= 0) {
        pxyResetGlobals();
        return 1;
    }
    pxyUnscrambleHeader(modelHeader);
    pxyUpdateHeaderTracks(modelHeader);
    if ((modelHeader->flags & 0x40) && (pxyState.drawFlags & 2)) {
        pxyState.drawFlags |= 1;
    }
    if (((modelHeader->flags & 0x100) && (pxyState.drawFlags & 8)) || (pxyState.stateFlags3E4 & 8)) {
        pxyState.drawFlags |= 4;
    }
    if (modelHeader->flags & 0x800) {
        pxyState.drawFlags |= 0x8000;
    }
    if ((pxyState.drawFlags & 0x20) && !(pxyState.renderLevel & 0x100)) {
        pxyState.fogParams = pxyState.globalFogParams;
        pxyState.fogColor = pxyState.globalFogColor;
        pxyState.renderStatus |= 1;
    }
    if (modelHeader->flags & 0x400) {
        pxyState.renderStatus |= 0x1000;
    } else if (modelHeader->flags & 0x481) {
        pxyState.renderStatus |= 0x1000;
    }
    if (modelHeader->flags & 2) {
        if (pxyState.shadowMode == 1 || pxyState.shadowMode == 5 || pxyState.shadowMode == 4) {
            pxyState.renderLevel |= 0x80;
        }
    }
    if (pxyState.renderLevel & 0x10) {
        pxyState.frameMask = -1;
    }
    if (pxyState.drawFlags & 0x80) {
        pxyState.fogColor.vector.x = 0;
        pxyState.fogColor.vector.y = 0;
        pxyState.fogColor.vector.z = 0;
    }
    if (pxyState.drawFlags & 0x400) {
        pxyState.renderStatus |= 0x40000;
    }
    if (pxyState.renderStatus & 0x400) {
        pxyState.renderStatus |= 1;
        pxyState.fogColor.vector.x = 255.0f;
        pxyState.fogColor.vector.y = 255.0f;
        pxyState.fogColor.vector.z = 255.0f;
    }
    if (pxyState.currentLight->shadows[0].w == 0.0f) {
        vector.row.component[0] = pxyState.currentLight->directions[0][0];
        vector.row.component[2] = pxyState.currentLight->directions[0][2];
    } else {
        vector.row.component[0] = pxyState.currentLight->shadows[0].x;
        vector.row.component[2] = pxyState.currentLight->shadows[0].z;
    }
    if (vector.row.component[0] == 0.0f && vector.row.component[2] == 0.0f) {
        pxyState.renderStatus |= 0x20;
    }
    pxyState.batchedModelCount++;
    pxyState.modelHeader = modelHeader;
    pxyState.parts = PXY_HEADER_AT(modelHeader, modelHeader->partOffset);
    pxyState.partRanges = PXY_HEADER_AT(modelHeader, modelHeader->rangeOffset);
    pxyState.headerTable58 = PXY_HEADER_AT(modelHeader, modelHeader->offset58);
    pxyState.headerTable6C = PXY_HEADER_AT(modelHeader, modelHeader->geometryOffset);
    pxyState.headerTable3C = PXY_HEADER_AT(modelHeader, modelHeader->offset3C);
    pxyState.defaultPartMatrices = PXY_HEADER_AT(modelHeader, modelHeader->entryMatrixOffset);
    pxyState.defaultJointMatrices = PXY_HEADER_AT(modelHeader, modelHeader->offset70);
    pxyState.headerTable64 = PXY_HEADER_AT(modelHeader, modelHeader->jointMatrixOffset);
    pxyState.headerTable74 = PXY_HEADER_AT(modelHeader, modelHeader->offset74);
    pxyState.headerTable78 = PXY_HEADER_AT(modelHeader, modelHeader->offset78);
    if ((pxyState.renderStatus & 0x800) || (modelHeader->flags & 0x88)) {
        if (pxyState.renderStatus & 1) {
            pxyState.geometryFogFactors = xglPacketReserve(modelHeader->geometryCount);
        }
    }
    pxyState.partVisibilityFlags = xglPacketReserve(modelHeader->partCount / 16 + 1);
    xglVectorScaleXYZ(&pxyState.modelPosition, &pxyState.modelPosition, pxyState.modelScaleMax);
    memset(pxyState.partVisibilityFlags, PXY_PART_VISIBLE, modelHeader->partCount);
    if (pxyState.secondPartMask != 0) {
        pxyState.secondPartFlags = xglPacketReserve(modelHeader->partCount / 16 + 1);
        memset(pxyState.secondPartFlags, 0xFF, modelHeader->partCount);
    } else {
        pxyState.secondPartFlags = 0;
    }
    if (pxyState.partMatrices == 0) {
        pxyState.partMatrices = pxyState.defaultPartMatrices;
    }
    xglMatrixInverse(pxyState.drawInverseMatrix.rows, pxyState.drawMatrix.rows);
    if ((pxyState.renderStatus & 0xE000) && pxyState.clipPlanes != 0) {
        vector.row = (Vector4Elements){ { 0.0f, 0.0f, 1.0f, 0.0f } };
        for (i = 0; i < pxyState.clipPlaneCount; i++) {
            pxyState.clipPlanes->plane[i].row.component[3] = 1.0f;
            xglMatrixStackLoad(pxyState.drawInverseMatrix.rows);
            xglMatrixStackMulVector(&pxyState.clipPlanes->plane[i].row.vector, &pxyState.clipPlanes->plane[i].row.vector);
            xglMatrixStackRotY(pxyState.clipPlanes->angle[i].row.component[1]);
            xglMatrixStackRotX(pxyState.clipPlanes->angle[i].row.component[0]);
            xglMatrixStackMulVector(&vector.row.vector, &vector.row.vector);
            vector.row.component[3] = -(vector.row.component[0] * pxyState.clipPlanes->plane[i].row.component[0]
                                    + vector.row.component[1] * pxyState.clipPlanes->plane[i].row.component[1]
                                    + vector.row.component[2] * pxyState.clipPlanes->plane[i].row.component[2]);
            pxyState.clipPlanes->plane[i] = vector;
            pxyState.clipPlanes->angle[i].row.component[0] = pxyState.clipPlanes->angle[i].row.component[2];
            pxyState.clipPlanes->angle[i].row.component[1] = pxyState.clipPlanes->angle[i].row.component[3];
            pxyState.clipPlanes->angle[i].row.component[2] = pxyState.clipPlanes->angle[i].row.component[0]
                                                             + pxyState.clipPlanes->angle[i].row.component[1];
        }
    }
    if (pxyState.parentHeader != 0) {
        int index;
        int remaining;

        index = pxyState.slotWriteIndex;
        remaining = PXY_SLOT_COUNT;
        do {
            if (--index < 0) {
                index = PXY_SLOT_COUNT - 1;
            }
            remaining--;
            if (pxyState.slots[index].packet != 0 && pxyState.slots[index].packet->header == pxyState.parentHeader) {
                slot = &pxyState.slots[index];
                parentPacket = slot->packet;
                pxyState.currentLight = parentPacket->light;
                pxyState.currentShadow = parentPacket->shadow;
                pxyState.shadowMatrix = parentPacket->shadowMatrix;
                if (pxyState.txyBlock == 0) {
                    pxyState.txyBlock = parentPacket->textureTable;
                }
                break;
            }
        } while (remaining > 0);
        pxyCalcFogFactors(modelHeader);
    } else {
        newSlot = &pxyState.slots[pxyState.slotWriteIndex++];
        if (pxyState.slotWriteIndex >= PXY_SLOT_COUNT) {
            pxyState.slotWriteIndex = 0;
        }
        pxyCalcModelBounds(modelHeader);
        pxyCalcCameraVisibility();
        pxyCalcFogFactors(modelHeader);
    }
    if ((pxyState.drawFlags & 0x80010) && (modelHeader->flags & 2)) {
        fadeFullDistance = 1073000.0f;
        fadeZeroDistance = 839000.0f;
        if (pxyState.fadeMetric < fadeZeroDistance) {
            pxyState.reflTransparency = 0;
            pxyState.fadeAlpha = 0;
        } else if (pxyState.fadeMetric < fadeFullDistance) {
            pxyState.reflTransparency *= 1.0f - (fadeFullDistance - pxyState.fadeMetric) / (fadeFullDistance - fadeZeroDistance);
            pxyState.fadeAlpha *= 1.0f - (fadeFullDistance - pxyState.fadeMetric) / (fadeFullDistance - fadeZeroDistance);
        }
        if (pxyState.renderLevel & 0x800) {
            pxyState.reflTransparency = 0;
        }
        if (pxyState.reflTransparency == 0.0f) {
            pxyState.renderLevel |= 0x800;
        }
    }
    if (pxyState.renderLevel & 0x1000) {
        float visibleDistance;
        float hiddenDistance;

        visibleDistance = 223000.0f;
        hiddenDistance = 209000.0f;
        fadeFactor = 1.0f;
        if (pxyState.fadeMetric < hiddenDistance) {
            fadeFactor = 0;
        } else if (pxyState.fadeMetric < visibleDistance) {
            fadeFactor *= 1.0f - (visibleDistance - pxyState.fadeMetric) / (visibleDistance - hiddenDistance);
        }
        if (fadeFactor <= 0.0f) {
            pxyResetGlobals();
            return 0;
        }
        if (fadeFactor < 1.0f) {
            pxyState.renderStatus |= 4;
            pxyState.reflTransparency *= fadeFactor;
            pxyState.transparency *= fadeFactor;
            pxyState.mainAlpha *= fadeFactor;
            pxyState.fadeAlpha *= fadeFactor;
        }
    }
    if (!(pxyState.renderStatus & 0x10) || (pxyState.renderStatus & 2)) {
        pxyCalcPartVisibility(modelHeader);
        if (modelHeader->geometryCount < 0x100 && pxyState.hideMask != 0) {
            int index;
            PxyPart *part;

            part = pxyState.parts;
            for (index = 0; index < modelHeader->partCount; index++, part++) {
                if (pxyState.hideMask->bits[(s16)(part->matrixIndex >> 5)] & (1 << (s16)(part->matrixIndex & 0x1F))) {
                    pxyState.partVisibilityFlags[index] &= ~PXY_PART_VISIBLE;
                }
            }
        }
    }
    if ((modelHeader->flags & 0x80) && modelHeader->geometryCount < 0x100 && pxyState.secondPartMask != 0) {
        int index;
        PxyPart *part;

        part = pxyState.parts;
        for (index = 0; index < modelHeader->partCount; index++, part++) {
            u8 *mask = pxyState.secondPartMask;

            pxyState.secondPartFlags[index] = mask[part->matrixIndex];
            if (pxyState.secondPartFlags[index] == 0) {
                pxyState.partVisibilityFlags[index] &= ~PXY_PART_VISIBLE;
            }
        }
    }
    if (modelHeader->nJointMatrix != 0 && pxyState.jointMatrices == 0) {
        pxyState.jointMatrices = pxyState.defaultJointMatrices;
    }
    if (pxyState.parentHeader == 0) {
        switch (pxyState.shadowMode) {
        case 1:
        case 4:
        case 5:
            if (!(modelHeader->flags & 1)) {
                pxySetupShadowProjector(modelHeader);
            }
            break;
        case 3:
            pxyState.shadowMatrix = xglPacketReserve(4);
            xglMatrixUnit(pxyState.shadowMatrix);
            if (pxyState.currentLight->shadows[0].w == 0.0f) {
                direction.x = pxyState.currentLight->directions[0][0];
                direction.y = 2.0f;
                direction.z = pxyState.currentLight->directions[0][2];
                if (pxyState.drawFlags & 0x10) {
                    direction.y = pxyState.currentLight->directions[0][1];
                }
            } else {
                direction.x = pxyState.currentLight->shadows[0].x;
                direction.y = pxyState.currentLight->shadows[0].y;
                direction.z = pxyState.currentLight->shadows[0].z;
            }
            xglVectorNormal(&direction, &direction);
            if (direction.y != 0.0f) {
                pxyState.shadowMatrix[1][0] = -direction.x / direction.y;
                pxyState.shadowMatrix[1][2] = -direction.z / direction.y;
            } else {
                pxyState.shadowMatrix[1][0] = 0;
                pxyState.shadowMatrix[1][2] = 0;
            }
            pxyState.shadowMatrix[1][1] = 0;
            pxyState.shadowMatrix[3][1] = pxyState.drawMatrix.rows[3][1] + 0.01f;
            pxyState.shadowMatrix[3][0] = -pxyState.drawMatrix.rows[3][1] * pxyState.shadowMatrix[1][0];
            pxyState.shadowMatrix[3][2] = -pxyState.drawMatrix.rows[3][1] * pxyState.shadowMatrix[1][2];
            pxyState.shadowMatrix[3][1] = pxyState.shadowPlaneHeight + 0.01f;
            pxyState.shadowMatrix[3][0] = -pxyState.shadowPlaneHeight * pxyState.shadowMatrix[1][0];
            pxyState.shadowMatrix[3][2] = -pxyState.shadowPlaneHeight * pxyState.shadowMatrix[1][2];
            break;
        case 2:
            break;
        }
    }
    packet = xglPacketCopy16(&pxyState.renderStatus, 0x37);
    range = packet->ranges;
    translucentRange = &packet->ranges[1];
    entry = &pxyState.drawEntryTable[pxyState.opaqueEntryCursor];
    translucentEntry = &pxyState.drawEntryTable[pxyState.translucentEntryCursor];
    table = &pxyState.batchTables[0];
    batch = &table->batches[table->tail.count];
    translucentTable = &pxyState.batchTables[1];
    translucentBatch = &translucentTable->batches[translucentTable->tail.count];
    if (slot == 0) {
        batch->firstDrawEntry = pxyState.opaqueEntryCursor;
        batch->drawEntryCount = 0;
        batch->depth = xglPointLength(&packet->center, &camera->travel.position) + pxyState.sortOffset;
        batch->batchFlags = packet->renderStatus;
        batch->unk10 = -1;
        batch->nextBatch = -1;
        batch->packet = packet;
        batch->translucent = translucentBatch;
        translucentBatch->firstDrawEntry = pxyState.translucentEntryCursor;
        translucentBatch->drawEntryCount = 0;
        translucentBatch->depth = 0;
        translucentBatch->batchFlags = packet->renderStatus;
        translucentBatch->unk10 = -1;
        translucentBatch->nextBatch = -1;
        translucentBatch->packet = packet;
    } else {
        batch = &table->batches[slot->batch];
        translucentBatch = &translucentTable->batches[slot->translucentBatch];
        translucentBatch->batchFlags |= 0x80000000;
        batch->batchFlags |= 0x400000;
        translucentBatch->batchFlags |= 0x400000;
        translucentBatch->batchFlags |= packet->renderStatus & 8;
        entry = &pxyState.drawEntryTable[batch->firstDrawEntry + batch->drawEntryCount];
        translucentEntry = &pxyState.drawEntryTable[translucentBatch->firstDrawEntry + translucentBatch->drawEntryCount];
    }
    if ((pxyState.renderStatus & 0x8800) || (modelHeader->flags & 0x88)) {
        batch->batchFlags |= 0x40000000;
        translucentBatch->batchFlags |= 0x40000000;
    }
    if (modelHeader->flags & 0x40) {
        batch->batchFlags |= 0x4000000;
        translucentBatch->batchFlags |= 0x4000000;
    }
    if (modelHeader->flags & 0x100) {
        batch->batchFlags |= 0x2000000;
        translucentBatch->batchFlags |= 0x2000000;
    }
    if (pxyState.stateFlags3E4 & 8) {
        batch->batchFlags |= 0x2000000;
        translucentBatch->batchFlags |= 0x2000000;
    }
    if ((modelHeader->flags & 0x800) || (pxyState.renderStatus & 0x20000)) {
        batch->batchFlags |= 0x20000;
        translucentBatch->batchFlags |= 0x20000;
    }
    if (pxyState.renderLevel & 0x40) {
        batch->batchFlags |= 0x100000;
        translucentBatch->batchFlags |= 0x100000;
    }
    if (modelHeader->flags & 0x200) {
        batch->batchFlags |= 0x800000;
        translucentBatch->batchFlags |= 0x800000;
    }
    if (packet->geometryFogFactors != 0) {
        batch->batchFlags |= 0x80000000;
        translucentBatch->batchFlags |= 0x80000000;
    }
    if ((modelHeader->flags & 0x20) || (pxyState.renderStatus & 8)) {
        batch->batchFlags |= 0x8000000;
        translucentBatch->batchFlags |= 0x8000000;
    }
    if (!(packet->renderStatus & 4)) {
        int layer;
        int count;
        int k;
        PxyPart *part;

        for (layer = 0; layer < modelHeader->layerCount; layer++) {
            part = &packet->parts[range->first];
            count = range->count;
            if (!(pxyState.renderStatus & 0x10) || (pxyState.renderStatus & 2)) {
                for (k = 0; k < count; k++, part++) {
                    if (part->layer == layer) {
                        if (!(packet->partFlags[part->index] & PXY_PART_VISIBLE)) {
                            continue;
                        }
                        if ((modelHeader->flags & 1) && !(packet->partFlags[part->index] & PXY_PART_CAMERA_MASK)) {
                            continue;
                        }
                        if (batch->firstDrawEntry + batch->drawEntryCount >= PXY_OPAQUE_ENTRY_END) {
                            break;
                        }
                        entry->part = part;
                        (entry++)->packet = packet;
                        batch->drawEntryCount++;
                    }
                }
            }
        }
    }
    if (packet->renderStatus & 4) {
        int layer;
        int count;
        int k;
        PxyPart *part;

        for (layer = 0; layer < modelHeader->layerCount; layer++) {
            part = &packet->parts[range->first];
            count = range->count;
            if (!(pxyState.renderStatus & 0x10) || (pxyState.renderStatus & 2)) {
                for (k = 0; k < count; k++, part++) {
                    if (part->layer == layer) {
                        if (!(packet->partFlags[part->index] & PXY_PART_VISIBLE)) {
                            continue;
                        }
                        if (part->flags & 0x10) {
                            continue;
                        }
                        if ((modelHeader->flags & 1) && !(packet->partFlags[part->index] & PXY_PART_CAMERA_MASK)) {
                            continue;
                        }
                        if (translucentBatch->firstDrawEntry + translucentBatch->drawEntryCount >= PXY_TRANSLUCENT_ENTRY_END) {
                            break;
                        }
                        translucentEntry->part = part;
                        (translucentEntry++)->packet = packet;
                        translucentBatch->drawEntryCount++;
                    }
                }
            }
        }
    }
    if (!(packet->flags & 1)) {
        int layer;
        int count;
        int k;
        int m;
        PxyPart *part;

        if (!(pxyState.renderStatus & 0x10) || (pxyState.renderStatus & 2)) {
            for (layer = modelHeader->layerCount - 1; layer >= 0; layer--) {
                part = &packet->parts[translucentRange->first];
                if (modelHeader->flags & 0x200) {
                    for (k = 0; k < translucentRange->count; k++, part++) {
                        if (part->layer == layer) {
                            if (packet->partFlags[part->index] & PXY_PART_MERGED) {
                                continue;
                            }
                            if (((part->flags & 0x80) || !(part->flags & 0x40)) && !(part->flags & 0x200)) {
                                if (!(part->flags & 0x240)) {
                                    if (!(packet->partFlags[part->index] & PXY_PART_VISIBLE)) {
                                        continue;
                                    }
                                    if ((modelHeader->flags & 1) && !(packet->partFlags[part->index] & PXY_PART_CAMERA_MASK)) {
                                        continue;
                                    }
                                }
                                if (translucentBatch->firstDrawEntry + translucentBatch->drawEntryCount >= PXY_TRANSLUCENT_ENTRY_END) {
                                    break;
                                }
                                translucentEntry->part = part;
                                (translucentEntry++)->packet = packet;
                                translucentBatch->drawEntryCount++;
                                if (part->flags & 0x80) {
                                    for (m = k + 1; m < translucentRange->count; m++) {
                                        if (part[1].flags & 0x80) {
                                            break;
                                        }
                                        if (part[1].flags & 0x240) {
                                            if (translucentBatch->firstDrawEntry + translucentBatch->drawEntryCount >= PXY_TRANSLUCENT_ENTRY_END) {
                                                break;
                                            }
                                            k++;
                                            part++;
                                            translucentEntry->part = part;
                                            (translucentEntry++)->packet = packet;
                                            packet->partFlags[part->index] |= PXY_PART_MERGED;
                                            translucentBatch->drawEntryCount++;
                                        } else {
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (packet->renderLevel & 2) {
                        break;
                    }
                } else {
                    count = translucentRange->count;
                    if (!(modelHeader->flags & 0x1000) || modelHeader->sortEntryOffset == 0) {
                        for (k = 0; k < count; k++, part++) {
                            if (part->layer == layer) {
                                if (!(packet->partFlags[part->index] & PXY_PART_VISIBLE)) {
                                    continue;
                                }
                                if ((modelHeader->flags & 1) && !(packet->partFlags[part->index] & PXY_PART_CAMERA_MASK)) {
                                    continue;
                                }
                                if (translucentBatch->firstDrawEntry + translucentBatch->drawEntryCount >= PXY_TRANSLUCENT_ENTRY_END) {
                                    break;
                                }
                                translucentEntry->part = part;
                                (translucentEntry++)->packet = packet;
                                translucentBatch->drawEntryCount++;
                            }
                        }
                    } else {
                        w = &work;
                        w->sortEntries = PXY_HEADER_AT(modelHeader, modelHeader->sortEntryOffset);
                        w->entryCount = 0;
                        w->group = w->groups;
                        w->entries = translucentEntry;
                        w->groupCount = 0;
                        w->group->count = 0;
                        w->item = w->group->items;
                        w->item->count = 0;
                        w->matrixSet = pxyState.globalMatrices;
                        w->matrices = pxyState.jointMatrices;
                        QuadwordCopyMatrix(w->matrix, pxyState.drawMatrix.rows);
                        QuadwordCopy(&w->eye, &camera->travel.position);
                        for (k = 0; k < count; k++, part++) {
                            if (part->layer == layer) {
                                if (!(packet->partFlags[part->index] & PXY_PART_VISIBLE)) {
                                    continue;
                                }
                                if ((modelHeader->flags & 1) && !(packet->partFlags[part->index] & PXY_PART_CAMERA_MASK)) {
                                    continue;
                                }
                                if (translucentBatch->firstDrawEntry + translucentBatch->drawEntryCount >= PXY_TRANSLUCENT_ENTRY_END) {
                                    break;
                                }
                                translucentEntry->part = part;
                                (translucentEntry++)->packet = packet;
                                translucentBatch->drawEntryCount++;
                                w->entryCount++;
                            }
                        }
                        for (w->i = 0; w->i < w->entryCount; w->i++) {
                            w->sortEntry = &w->sortEntries[w->entries[w->i].part->matrixIndex];
                            if (w->sortEntry->key >= 0) {
                                if (w->item->count == 0 || w->item->key != w->sortEntry->key) {
                                    if (w->item->count != 0) {
                                        w->item++;
                                        w->group->count++;
                                    }
                                    w->item->start = w->i;
                                    w->item->count = 1;
                                    w->item->key = w->sortEntry->key;
                                    w->item->matrix = w->sortEntry->matrix;
                                    QuadwordCopy(w->item, w->sortEntry);
                                } else {
                                    w->item->count++;
                                }
                                if (w->i == w->entryCount - 1) {
                                    w->group->count++;
                                    w->group++;
                                    w->groupCount++;
                                    w->group->count = 0;
                                    w->item = w->group->items;
                                    w->item->count = 0;
                                }
                            } else if (w->item->count != 0) {
                                w->group->count++;
                                w->group++;
                                w->groupCount++;
                                w->group->count = 0;
                                w->item = w->group->items;
                                w->item->count = 0;
                            }
                        }
                        w->group = w->groups;
                        for (w->i = 0; w->i < w->groupCount; w->i++, w->group++) {
                            w->item = w->group->items;
                            w->group->start = w->group->items[0].start;
                            w->group->entryCount = 0;
                            for (w->j = 0; w->j < w->group->count; w->j++, w->item++) {
                                w->group->entryCount += w->item->count;
                                w->group->sorted[w->j] = w->item;
                                w->item->position.component[3] = 1.0f;
                                if (w->item->matrix >= 0 && w->matrixSet != 0 && w->matrices != 0) {
                                    xglMatrixStackLoad(w->matrix);
                                    xglMatrixStackMul(w->matrices[w->item->matrix].rows);
                                    xglMatrixStackMulVector(&w->item->position.vector, &w->item->position.vector);
                                    w->item->depth = xglPointLength(&w->item->position.vector, &w->eye);
                                } else {
                                    xglMatrixStackLoad(w->matrix);
                                    xglMatrixStackMulVector(&w->item->position.vector, &w->item->position.vector);
                                    w->item->depth = xglPointLength(&w->item->position.vector, &w->eye);
                                }
                            }
                            do {
                                w->swapped = 0;
                                w->cursor = w->group->sorted;
                                for (w->j = 0; w->j < w->group->count - 1; w->j++, w->cursor++) {
                                    if (w->cursor[0]->depth < w->cursor[1]->depth) {
                                        w->swapped = *w->cursor;
                                        *w->cursor = w->cursor[1];
                                        w->cursor[1] = w->swapped;
                                    }
                                }
                            } while (w->swapped != 0);
                            w->out = w->buffer;
                            w->cursor = w->group->sorted;
                            for (w->j = 0; w->j < w->group->count; w->j++, w->cursor++) {
                                memcpy(w->out, PXY_ENTRY_AT(w->entries, (*w->cursor)->start), (*w->cursor)->count * 8);
                                w->out += (*w->cursor)->count;
                            }
                            memcpy(PXY_ENTRY_AT(w->entries, w->group->start), w->buffer, w->group->entryCount * 8);
                        }
                    }
                }
            }
        }
    }
    pxyDrawSlotSortBatch(newSlot, packet);
    pxyState.opaqueEntryCursor += batch->drawEntryCount;
    pxyState.translucentEntryCursor += translucentBatch->drawEntryCount;
    pxyResetGlobals();
    return 0;
}

#define PXY_HIDE_MASK_GEOMETRY_MAX 0x100 /* the hide mask is applied to models with fewer geometries */
#define PXY_PACKET_QUADWORDS 0x37        /* render state words +0x300.. copied as the draw packet */

void pxyDrawSlotAppendBatch(PxyDrawSlot *slot, PxyDrawPacket *packet);

/* Queues the parts of a "pxy" model as draw batches without the validation and lighting setup of pxySubmitModel;
 * 1 when the batch tables are full. */
/* Queues one model for drawing: loads its header tables into pxyState, copies the packet and writes the opaque and translucent
 * batches and their draw entries. Returns 1 without queuing when the batch tables are full, 0 otherwise. */
int pxyModelEnqueue(PxyModelHeader *modelHeader) {
    XglCamera *camera;
    PxyDrawSlot *drawSlot;
    PxyDrawPacket *packet;
    PxyDrawPartRange *opaqueParts;
    PxyDrawPartRange *translucentParts;
    PxyDrawEntry *entry;
    PxyDrawEntry *translucentEntry;
    PxyBatchTable *table;
    PxyBatch *batch;
    PxyBatchTable *translucentTable;
    PxyBatch *translucentBatch;

    camera = xglStudioSelectGetActiveCamera(pxyState.activeCameraIndex);
    drawSlot = 0;
    pxyState.modelHiddenFlag = 0;
    if (pxyState.batchedModelCount >= PXY_BATCH_MAX || pxyState.batchTables[0].tail.count >= PXY_BATCH_MAX) {
        pxyResetGlobals();
        return 1;
    }
    pxyUpdateHeaderTracks(modelHeader);
    if ((modelHeader->flags & 0x100) && (pxyState.drawFlags & 8)) {
        pxyState.drawFlags |= 4;
    }
    if (pxyState.renderLevel & 0x10) {
        pxyState.frameMask = -1;
    }
    if (pxyState.drawFlags & 0x80) {
        pxyState.fogColor.vector.x = 0;
        pxyState.fogColor.vector.y = 0;
        pxyState.fogColor.vector.z = 0;
    }
    if (pxyState.drawFlags & 0x400) {
        pxyState.renderStatus |= 0x40000;
    }
    pxyState.batchedModelCount++;
    pxyState.modelHeader = modelHeader;
    pxyState.parts = PXY_HEADER_AT(modelHeader, modelHeader->partOffset);
    pxyState.partRanges = PXY_HEADER_AT(modelHeader, modelHeader->rangeOffset);
    pxyState.headerTable58 = PXY_HEADER_AT(modelHeader, modelHeader->offset58);
    pxyState.headerTable6C = PXY_HEADER_AT(modelHeader, modelHeader->geometryOffset);
    pxyState.headerTable3C = PXY_HEADER_AT(modelHeader, modelHeader->offset3C);
    pxyState.defaultPartMatrices = PXY_HEADER_AT(modelHeader, modelHeader->entryMatrixOffset);
    pxyState.defaultJointMatrices = PXY_HEADER_AT(modelHeader, modelHeader->offset70);
    pxyState.headerTable64 = PXY_HEADER_AT(modelHeader, modelHeader->jointMatrixOffset);
    pxyState.headerTable74 = PXY_HEADER_AT(modelHeader, modelHeader->offset74);
    pxyState.headerTable78 = PXY_HEADER_AT(modelHeader, modelHeader->offset78);
    pxyState.partVisibilityFlags = xglPacketReserve(modelHeader->partCount / 16 + 1);
    xglVectorScaleXYZ(&pxyState.modelPosition, &pxyState.modelPosition, pxyState.modelScaleMax);
    memset(pxyState.partVisibilityFlags, PXY_PART_VISIBLE, modelHeader->partCount);
    pxyState.partMatrices = pxyState.defaultPartMatrices;
    xglMatrixInverse(pxyState.drawInverseMatrix.rows, pxyState.drawMatrix.rows);
    drawSlot = &pxyState.slots[pxyState.slotWriteIndex++];
    if (pxyState.slotWriteIndex >= PXY_SLOT_COUNT) {
        pxyState.slotWriteIndex = 0;
    }
    pxyCalcModelBounds(modelHeader);
    pxyCalcCameraVisibility();
    if (!(pxyState.renderStatus & 0x10) || (pxyState.renderStatus & 2)) {
        pxyCalcPartVisibility(modelHeader);
        if (modelHeader->geometryCount < 0x100 && pxyState.hideMask != 0) {
            int index;
            PxyPart *part;

            part = pxyState.parts;
            for (index = 0; index < modelHeader->partCount; index++, part++) {
                if (pxyState.hideMask->bits[(s16) (part->matrixIndex >> 5)] &
                    (1 << (s16) (part->matrixIndex & 0x1F))) {
                    pxyState.partVisibilityFlags[index] &= ~PXY_PART_VISIBLE;
                }
            }
        }
    }
    packet = xglPacketCopy16(&pxyState.renderStatus, PXY_PACKET_QUADWORDS);
    opaqueParts = packet->ranges;
    translucentParts = &packet->ranges[1];
    entry = &pxyState.drawEntryTable[pxyState.opaqueEntryCursor];
    translucentEntry = &pxyState.drawEntryTable[pxyState.translucentEntryCursor];
    table = &pxyState.batchTables[0];
    batch = &table->batches[table->tail.count];
    translucentTable = &pxyState.batchTables[1];
    translucentBatch = &translucentTable->batches[translucentTable->tail.count];
    batch->firstDrawEntry = pxyState.opaqueEntryCursor;
    batch->drawEntryCount = 0;
    batch->depth = xglPointLength(&packet->center, &camera->travel.position) + pxyState.sortOffset;
    batch->batchFlags = packet->renderStatus;
    batch->unk10 = -1;
    batch->nextBatch = -1;
    batch->packet = packet;
    batch->translucent = translucentBatch;
    translucentBatch->firstDrawEntry = pxyState.translucentEntryCursor;
    translucentBatch->drawEntryCount = 0;
    translucentBatch->depth = 0;
    translucentBatch->batchFlags = packet->renderStatus;
    translucentBatch->unk10 = -1;
    translucentBatch->nextBatch = -1;
    translucentBatch->packet = packet;
    if (modelHeader->flags & 0x100) {
        batch->batchFlags |= 0x2000000;
        translucentBatch->batchFlags |= 0x2000000;
    }
    if (pxyState.stateFlags3E4 & 8) {
        batch->batchFlags |= 0x2000000;
        translucentBatch->batchFlags |= 0x2000000;
    }
    if (pxyState.renderLevel & 0x40) {
        batch->batchFlags |= 0x100000;
        translucentBatch->batchFlags |= 0x100000;
    }
    if ((modelHeader->flags & 0x20) || (pxyState.renderStatus & 8)) {
        batch->batchFlags |= 0x8000000;
        translucentBatch->batchFlags |= 0x8000000;
    }
    if (!(packet->renderStatus & 4)) {
        int layer;
        int count;
        int k;
        PxyPart *part;

        for (layer = 0; layer < modelHeader->layerCount; layer++) {
            part = &packet->parts[opaqueParts->first];
            count = opaqueParts->count;
            if (!(pxyState.renderStatus & 0x10) || (pxyState.renderStatus & 2)) {
                for (k = 0; k < count; k++, part++) {
                    if (part->layer == layer) {
                        if (!(packet->partFlags[part->index] & PXY_PART_VISIBLE)) {
                            continue;
                        }
                        if (batch->firstDrawEntry + batch->drawEntryCount >= PXY_OPAQUE_ENTRY_END) {
                            break;
                        }
                        entry->part = part;
                        (entry++)->packet = packet;
                        batch->drawEntryCount++;
                    }
                }
            }
        }
    }
    if (packet->renderStatus & 4) {
        int layer;
        int count;
        int k;
        PxyPart *part;

        for (layer = 0; layer < modelHeader->layerCount; layer++) {
            part = &packet->parts[opaqueParts->first];
            count = opaqueParts->count;
            if (!(pxyState.renderStatus & 0x10) || (pxyState.renderStatus & 2)) {
                for (k = 0; k < count; k++, part++) {
                    if (part->layer == layer) {
                        if (!(packet->partFlags[part->index] & PXY_PART_VISIBLE)) {
                            continue;
                        }
                        if (part->flags & 0x10) {
                            continue;
                        }
                        if (translucentBatch->firstDrawEntry + translucentBatch->drawEntryCount >=
                            PXY_TRANSLUCENT_ENTRY_END) {
                            break;
                        }
                        translucentEntry->part = part;
                        (translucentEntry++)->packet = packet;
                        translucentBatch->drawEntryCount++;
                    }
                }
            }
        }
    }
    if (!(packet->flags & 1)) {
        int layer;
        int count;
        int k;
        PxyPart *part;

        if (!(pxyState.renderStatus & 0x10) || (pxyState.renderStatus & 2)) {
            for (layer = modelHeader->layerCount - 1; layer >= 0; layer--) {
                part = &packet->parts[translucentParts->first];
                count = translucentParts->count;
                for (k = 0; k < count; k++, part++) {
                    if (part->layer == layer) {
                        if (!(packet->partFlags[part->index] & PXY_PART_VISIBLE)) {
                            continue;
                        }
                        if (translucentBatch->firstDrawEntry + translucentBatch->drawEntryCount >=
                            PXY_TRANSLUCENT_ENTRY_END) {
                            break;
                        }
                        translucentEntry->part = part;
                        (translucentEntry++)->packet = packet;
                        translucentBatch->drawEntryCount++;
                    }
                }
            }
        }
    }
    pxyDrawSlotAppendBatch(drawSlot, packet);
    pxyState.opaqueEntryCursor += batch->drawEntryCount;
    pxyState.translucentEntryCursor += translucentBatch->drawEntryCount;
    pxyResetGlobals();
    return 0;
}

void xglPacketAddRefFlagged(void *refDmaBytes, u32 qwc, u32 refControlBits);

/* Sends the queued entries of one group. */
void pxyPlayEntryGroup(int group)
{
    int i;
    PxyPacketRequest *entry;

    if ((pxyState.entryGroupMask & (1 << group)) != 0) {
        for (i = 0; i < pxyState.entryCount; i++) {
            entry = &pxyState.entryQueue[i];
            if (entry->groupBit == group) {
                xglPacketAddRefFlagged(entry->packetData, entry->quadwordCount, entry->sendState);
            }
        }
    }
}

void pxyPacketQueueAdPair(void *data, unsigned int qwc);

/* Sends the queued entries of one group whose send flag is filter: the entries of row PXY_SEND_ROW_AD_PAIRS through
 * pxyPacketQueueAdPair, the others by reference. */
void pxyPlayEntryGroupFiltered(int group, int filter)
{
    int i;
    PxyPacketRequest *entry;

    if ((pxyState.entryGroupMask & (1 << group)) != 0) {
        for (i = 0; i < pxyState.entryCount; i++) {
            entry = &pxyState.entryQueue[i];
            if (entry->groupBit == group) {
                if (entry->sendFlag == filter) {
                    if ((signed char) entry->row == PXY_SEND_ROW_AD_PAIRS) {
                        pxyPacketQueueAdPair(entry->packetData, entry->quadwordCount);
                    } else {
                        xglPacketAddRefFlagged(entry->packetData, entry->quadwordCount, entry->sendState);
                    }
                }
            }
        }
    }
}

/* Queues a direct packet with no send flag and no send state (nmlModelDirectSendFull). */
void nmlModelDirectSend(int key, void *packetData, int qwc)
{
    nmlModelDirectSendFull(key, packetData, qwc, 0, 0);
}

/* Queues a direct packet with a send state (nmlModelDirectSendFull). */
void nmlModelDirectSendWithState(s32 key, void *packetData, s32 qwc, s32 sendState) {
    nmlModelDirectSendFull(key, packetData, qwc, 0, sendState);
}

/* Queues a direct packet with a send flag (nmlModelDirectSendFull). */
void nmlModelDirectSendWithFlag(s32 key, void *packetData, s32 qwc, s32 sendFlag) {
    nmlModelDirectSendFull(key, packetData, qwc, sendFlag, 0);
}

/* Appends a request to the entry queue: a copy of the packet unless bit 0 of key is set, else the packet itself.
 * The group is key % 12 / 2 and the row is key / 12. */
void nmlModelDirectSendFull(int key, void *packetData, int qwc, int sendFlag, int sendState)
{
    PxyPacketRequest *entry;

    if (pxyState.flushDoneFlag != 0) {
        return;
    }
    if (pxyState.entryCount < PXY_ENTRY_QUEUE_LIMIT) {
        entry = &pxyState.entryQueue[pxyState.entryCount];
        entry->quadwordCount = qwc;
        entry->sendFlag = sendFlag;
        if ((key & PXY_DIRECT_BY_REFERENCE) == 0) {
            entry->packetData = xglPacketCopy16(packetData, qwc);
        } else {
            entry->packetData = packetData;
        }
        entry->groupBit = (key % PXY_SEND_KEY_ROW) >> 1;
        entry->row = key / PXY_SEND_KEY_ROW;
        entry->sendState = sendState;
        pxyState.entryGroupMask |= 1 << entry->groupBit;
        pxyState.entryCount++;
    }
}

int pxyPacketExcludesPart(PxyDrawPacket *packet, PxyDrawWork *work);

/* Returns 1 when the packet has a part index list (partIndexList, ended by 0xFF) that does not contain the part of the
 * work record, 0 otherwise: the part is excluded from the packet. */
int pxyPacketExcludesPart(PxyDrawPacket *packet, PxyDrawWork *work) {
    if (packet->partIndexList != 0) {
        int i;

        for (i = 0; i < 16; i++) {
            if (packet->partIndexList[i] == 0xFF) {
                break;
            }
            if (work->part->index == packet->partIndexList[i]) {
                return 0;
            }
        }
        return 1;
    }
    return 0;
}

#include "main/xgl_direct_queue.h"

/* ---- pxyDrawBatches ---- */
extern XglDirectQueueEntry *xglDirectQueueBuffer;
extern int xglDirectQueueCount;

/* Per-pass values of the frame blur, copied to the stack (unsized: .rodata, not gp data): the scaffold .rodata images at 0x541E78 (alphas 40, 48)
 * and 0x541E80 (texel shifts 2, 1). */
typedef struct BlurPassValues {
    int value[2];
} BlurPassValues;

extern const BlurPassValues pxyBlurPassAlphaTable[];
extern const BlurPassValues gPxyBlurTexelShifts[];

const BlurPassValues pxyBlurPassAlphaTable[] = { { 40, 48 } };

const BlurPassValues gPxyBlurTexelShifts[] = { { 2, 1 } };

const char gPxyFlushText[24] = "pxyFlush";

void nmlPacketClrModelCache(void);
void nmlPacketClrMatrixCache(void);
void nmlPacketClrTextureCache(void);
void pxyPacketSetSecondPass(s32 cacheValue);
void pxyPacketUploadGifTemplates(s32 alternate);
float xglPacketUsedPercentBySize(void);
float xglPacketUsedPercentByCursor(void);
void nmlPacketGsInit(void);
void nmlPacketAddGsFlush(void);
void nmlPacketAddGsFlushWide(void);

typedef struct XglPacket XglPacket;

typedef unsigned int XglQuadword __attribute__((mode(TI)));

extern PxyDrawEntry gPxyDrawEntryTable[];
void pxyPacketUploadModelState(int mode, PxyDrawPacket *packet);
void pxyPacketSelectMode(PxyDrawPacket *packet);
void pxyPacketUploadBoneMatrices(void);
void pxyPacketUploadMatrices(void);
void pxyDrawPartData(void);
XglPacket *xglPacketGetCurrent(void);
void sceVif1PkCnt(XglPacket *packet, unsigned int count);
void sceVif1PkOpenUpkCode(XglPacket *packet, unsigned int address, unsigned int format, unsigned int a3,
                          unsigned int a4);
void sceVif1PkAddUpkData128N(XglPacket *packet, const void *data, unsigned int count);
void sceVif1PkAddUpkData128(XglPacket *packet, XglQuadword data);
void sceVif1PkCloseUpkCode(XglPacket *packet);

/* Draws the shadow receivers (overlay models) of shadow `caster` with the shadow texture of the caster, at frameBase. */
void pxyDrawShadowReceivers(int caster, u32 frameBase)
{
    PxyDrawWork *drawWork;
    PxyDrawEntry *drawEntries;
    int overlayIndex;
    PxyDrawPacket *packet;
    PxyShadow *shadow;
    int savedPass;

    packet = pxyState.shadowBatches[caster]->packet;
    shadow = packet->shadow;
    savedPass = pxyState.drawPass;
    /* One pointer to the scratchpad block, set once; every access goes through it. */
    drawWork = pxyDrawWork;
    drawWork->frameBase = frameBase;
    drawWork->unk28 = 0;
    nmlPacketClrModelCache();
    nmlPacketClrMatrixCache();
    {
        u64 *gifWrite;
        u64 *gifStart;
        int queueIndex;

        nmlPacketGsInit();
        queueIndex = xglDirectQueueCount;
        gifWrite = (u64 *)&xglDirectQueueBuffer[queueIndex];
        gifStart = gifWrite;
        GS_PUT(gifWrite, GS_ZBUF_1, GS_SET_ZBUF(gRenderStateBlock.zbuf_base, 1, 1));
        GS_PUT(gifWrite, GS_FBA_1, 0);
        GS_PUT(gifWrite, GS_TEST_1, GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 2));
        GS_PUT(gifWrite, GS_CLAMP_1, shadow->clamp);
        GS_PUT(gifWrite, GS_TEX0_1, shadow->tex0);
        GS_PUT(gifWrite, GS_ALPHA_1, shadow->alphaData);
        xglDirectQueueCount = queueIndex + (((u32)gifWrite - (u32)gifStart) >> 4);
    }
    nmlPacketAddGsFlushWide();
    for (overlayIndex = 0; overlayIndex < pxyState.overlayBatchCount; overlayIndex++) {
        int pass;
        PxyVector clipPlane;
        XglPacket *shadowQueue;
        Matrix4 uploadMatrix;
        AlignedVector4 partBounds[2];
        AlignedVector4 position;
        AlignedVector4 sphere;
        Matrix4 partMatrix;

        drawWork->batch = pxyState.overlayBatches[overlayIndex];
        if ((pxyState.drawFlags & 0x10) && !(pxyState.drawFlags & 0x40000)
            && (packet->shadowMode == 1 || packet->shadowMode == 4) && packet->lowerClipHeight < packet->upperClipHeight) {
            clipPlane.vector = (AlignedVector4){ 0.0f, -1.0f, 0.0f, 0.0f };
            clipPlane.vector.w = -(clipPlane.vector.x * packet->center.x + clipPlane.vector.y * packet->lowerClipHeight + clipPlane.vector.z * packet->center.z);
            if (drawWork->batch->packet->planes == 0) {
                drawWork->batch->packet->planes = xglPacketReserve(5);
            }
            drawWork->batch->packet->planes->plane[0] = clipPlane;
            drawWork->batch->packet->planes->plane[1] = clipPlane;
            clipPlane.vector = (AlignedVector4){ 0.0f, 1.0f, 0.0f, 0.0f };
            clipPlane.vector.w = -(clipPlane.vector.x * packet->center.x + clipPlane.vector.y * packet->upperClipHeight + clipPlane.vector.z * packet->center.z);
            if (drawWork->batch->packet->planes == 0) {
                drawWork->batch->packet->planes = xglPacketReserve(5);
            }
            drawWork->batch->packet->planes->plane[1] = clipPlane;
            drawWork->batch->packet->planeCount = 2;
            drawWork->batch->packet->renderStatus |= 0x4000;
        }
        nmlPacketGsInit();
        {
            u64 *gifWrite;
            u64 *gifStart;
            int queueIndex;

            queueIndex = xglDirectQueueCount;
            gifWrite = (u64 *)&xglDirectQueueBuffer[queueIndex];
            gifStart = gifWrite;
            GS_PUT(gifWrite, GS_FRAME_1, GS_SET_FRAME(frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm,
                                               drawWork->batch->packet->frameMask | 0xFF000000));
            GS_PUT(gifWrite, GS_FRAME_2, GS_SET_FRAME(frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm,
                                               drawWork->batch->packet->frameMask | 0xFF000000));
            xglDirectQueueCount = queueIndex + (((u32)gifWrite - (u32)gifStart) >> 4);
        }
        nmlPacketAddGsFlush();
        for (pass = 0; pass < 2; pass++) {
            drawWork->lastPacket = drawWork->batch->packet;
            pxyState.drawPass = pass;
            pxyPacketSetSecondPass(pxyState.drawPass);
            if (pass != 0) {
                drawWork->batch = drawWork->batch->translucent;
            }
            if (!((pxyCameraEnabled[pxyState.camera] == 1
                   || pxyState.camera == drawWork->batch->packet->camera)
                  && drawWork->batch->packet->cameraMask[pxyState.camera] != 0)) {
                continue;
            }
            drawWork->batch->packet->renderStatus |= 0x20000000;
            pxyPacketUploadModelState(drawWork->batch->packet->renderStatus & 4, drawWork->batch->packet);
            pxyPacketSelectMode(drawWork->batch->packet);
            shadowQueue = xglPacketGetCurrent();
            xglMatrixStackLoad(shadow->textureInverse.rows);
            xglMatrixStackMul(drawWork->batch->packet->localMatrix);
            xglMatrixStackSave(uploadMatrix);
            sceVif1PkCnt(shadowQueue, 0);
            sceVif1PkOpenUpkCode(shadowQueue, 0x39E, 0x6C, 1, 1);
            sceVif1PkAddUpkData128N(shadowQueue, uploadMatrix, 4);
            sceVif1PkCloseUpkCode(shadowQueue);
            sceVif1PkOpenUpkCode(shadowQueue, 0x3C3, 0x6C, 1, 1);
            sceVif1PkAddUpkData128(shadowQueue, shadow->uv.quadword);
            sceVif1PkCloseUpkCode(shadowQueue);
            xglMatrixUnit(uploadMatrix);
            shadow->center.w = 1.0f;
            shadow->lighting.direction.w = 0;
            QuadwordCopy(uploadMatrix[3], &shadow->lighting.direction);
            uploadMatrix[0][3] = uploadMatrix[3][0];
            uploadMatrix[1][3] = uploadMatrix[3][1];
            uploadMatrix[2][3] = uploadMatrix[3][2];
            uploadMatrix[0][2] = shadow->center.x;
            uploadMatrix[1][2] = shadow->center.y;
            uploadMatrix[2][2] = shadow->center.z;
            uploadMatrix[0][0] = 128.0f / (packet->center.w * 2.0f);
            /* Two words of the uploaded matrix are integer flags, written through the Matrix view. */
            if (packet->shadowMode == 4) {
                ((Matrix *)uploadMatrix)->words[0][1] = 1;
            }
            ((Matrix *)uploadMatrix)->words[1][0] = 1;
            sceVif1PkOpenUpkCode(shadowQueue, 0x392, 0x6C, 1, 1);
            sceVif1PkAddUpkData128N(shadowQueue, uploadMatrix, 4);
            sceVif1PkCloseUpkCode(shadowQueue);
            /* The parts of this batch in the draw entry table. */
            drawEntries = gPxyDrawEntryTable;
            drawWork->entry = &drawEntries[drawWork->batch->firstDrawEntry];
            for (drawWork->i = 0; drawWork->i < drawWork->batch->drawEntryCount;
                 drawWork->i++, drawWork->entry++) {
                drawWork->packet = drawWork->entry->packet;
                drawWork->part = drawWork->entry->part;
                if (drawWork->packet->header->flags & 0x80) {
                    break;
                }
                if (pxyPacketExcludesPart(packet, drawWork)) {
                    continue;
                }
                if (drawWork->part->flags & 0x1000) {
                    continue;
                }
                if (pxyState.drawFlags & 0x10) {
                    if (drawWork->part->flags & 0x200000) {
                        continue;
                    }
                    if (pxyState.shadowCasterMode == 2) {
                        if (pass != 0 && !(drawWork->part->flags & 0x20000)) {
                            continue;
                        }
                        if (pass == 0 && !(drawWork->part->flags & 0x20000)
                            && (drawWork->part->flags & 0x10)) {
                            continue;
                        }
                    } else if (pxyState.shadowCasterMode == 1 && (drawWork->part->flags & 0x10)) {
                        continue;
                    }
                } else if (pxyState.shadowCasterMode == 1 && (drawWork->part->flags & 0x10)) {
                    continue;
                }
                if (!(pxyState.drawFlags & 0x400000)) {
                    if (pxyState.drawFlags & 0x10) {
                        Vu0AddVectorXYZ(&partBounds[0], &drawWork->part->boundsMax, drawWork->batch->packet->localMatrix[3]);
                        Vu0AddVectorXYZ(&partBounds[1], &drawWork->part->boundsMin, drawWork->batch->packet->localMatrix[3]);
                        if (shadow->min.x > partBounds[0].x || shadow->min.y > partBounds[0].y || shadow->min.z > partBounds[0].z
                            || shadow->max.x < partBounds[1].x || shadow->max.y < partBounds[1].y || shadow->max.z < partBounds[1].z) {
                            continue;
                        }
                    } else {
                        clipPlane.vector = drawWork->part->sphere;
                        clipPlane.vector.w = 1.0f;
                        xglVectorMulMat(&partBounds[0], drawWork->batch->packet->localMatrix, &clipPlane.vector);
                        if (shadow->min.x > partBounds[0].x + drawWork->part->sphere.w
                            || shadow->min.y > partBounds[0].y + drawWork->part->sphere.w
                            || shadow->min.z > partBounds[0].z + drawWork->part->sphere.w
                            || shadow->max.x < partBounds[0].x - drawWork->part->sphere.w
                            || shadow->max.y < partBounds[0].y - drawWork->part->sphere.w
                            || shadow->max.z < partBounds[0].z - drawWork->part->sphere.w) {
                            continue;
                        }
                    }
                }
                drawWork->packet->renderStatus |= 0x20000000;
                pxyPacketUploadBoneMatrices();
                if ((drawWork->batch->batchFlags & 0x40000000) || drawWork->lastPacket != drawWork->packet) {
                    pxyPacketUploadMatrices();
                }
                pxyDrawPartData();
                drawWork->packet->renderStatus &= ~0x20000000;
                drawWork->lastPacket = drawWork->packet;
            }
            if (drawWork->i < drawWork->batch->drawEntryCount) {
                for (; drawWork->i < drawWork->batch->drawEntryCount; drawWork->i++, drawWork->entry++) {
                    Matrix *boneMatrix = &drawWork->entry->packet->boneMatrices[drawWork->entry->part->matrixIndex];
                    XglPacket *partQueue;

                    drawWork->packet = drawWork->entry->packet;
                    drawWork->part = drawWork->entry->part;
                    if (drawWork->part->flags & 0x1000) {
                        continue;
                    }
                    if (pxyState.drawFlags & 0x10) {
                        if (drawWork->part->flags & 0x200000) {
                            continue;
                        }
                        if (pxyState.shadowCasterMode == 2) {
                            if (pass != 0 && !(drawWork->part->flags & 0x20000)) {
                                continue;
                            }
                            if (pass == 0 && !(drawWork->part->flags & 0x20000)
                                && (drawWork->part->flags & 0x10)) {
                                continue;
                            }
                        } else if (pxyState.shadowCasterMode == 1
                                   && (drawWork->part->flags & 0x10)) {
                            continue;
                        }
                    } else if (pxyState.shadowCasterMode == 1 && (drawWork->part->flags & 0x10)) {
                        continue;
                    }
                    if (!(pxyState.drawFlags & 0x400000)) {
                        if (pxyState.drawFlags & 0x10) {
                            clipPlane.vector = drawWork->part->sphere;
                            clipPlane.vector.w = 1.0f;
                            xglMatrixStackLoad(drawWork->entry->packet->localMatrix);
                            xglMatrixStackMul(boneMatrix->rows);
                            xglMatrixStackMulVector(&clipPlane.vector, &clipPlane.vector);
                            clipPlane.vector.w = drawWork->part->sphere.w;
                            if (shadow->min.x > clipPlane.vector.x + drawWork->part->sphere.w
                                || shadow->min.y > clipPlane.vector.y + drawWork->part->sphere.w
                                || shadow->min.z > clipPlane.vector.z + drawWork->part->sphere.w
                                || shadow->max.x < clipPlane.vector.x - drawWork->part->sphere.w
                                || shadow->max.y < clipPlane.vector.y - drawWork->part->sphere.w
                                || shadow->max.z < clipPlane.vector.z - drawWork->part->sphere.w) {
                                continue;
                            }
                        } else {
                            sphere = drawWork->part->sphere;
                            sphere.w = 1.0f;
                            xglVectorMulMat(&position, boneMatrix->rows, &sphere);
                            if (shadow->min.x > position.x + drawWork->part->sphere.w
                                || shadow->min.y > position.y + drawWork->part->sphere.w
                                || shadow->min.z > position.z + drawWork->part->sphere.w
                                || shadow->max.x < position.x - drawWork->part->sphere.w
                                || shadow->max.y < position.y - drawWork->part->sphere.w
                                || shadow->max.z < position.z - drawWork->part->sphere.w) {
                                continue;
                            }
                        }
                    }
                    partQueue = xglPacketGetCurrent();
                    xglMatrixMul(partMatrix, shadow->textureInverse.rows, drawWork->packet->localMatrix);
                    xglMatrixMul(partMatrix, partMatrix,
                                 drawWork->packet->boneMatrices[drawWork->part->matrixIndex].rows);
                    sceVif1PkCnt(partQueue, 0);
                    sceVif1PkOpenUpkCode(partQueue, 0x39E, 0x6C, 1, 1);
                    sceVif1PkAddUpkData128N(partQueue, partMatrix, 4);
                    sceVif1PkCloseUpkCode(partQueue);
                    sceVif1PkOpenUpkCode(partQueue, 0x3C3, 0x6C, 1, 1);
                    sceVif1PkAddUpkData128(partQueue, shadow->uv.quadword);
                    sceVif1PkCloseUpkCode(partQueue);
                    xglMatrixMul(partMatrix, drawWork->packet->localMatrix,
                                 drawWork->packet->boneMatrices[drawWork->part->matrixIndex].rows);
                    xglMatrixInverse(partMatrix, partMatrix);
                    shadow->center.w = 1.0f;
                    xglVectorMulMat(&sphere, partMatrix, &shadow->center);
                    shadow->lighting.direction.w = 0;
                    xglVectorMulMat((Vector4 *)partMatrix[3], partMatrix, &shadow->lighting.direction);
                    partMatrix[0][3] = partMatrix[3][0];
                    partMatrix[1][3] = partMatrix[3][1];
                    partMatrix[2][3] = partMatrix[3][2];
                    partMatrix[0][2] = sphere.x;
                    partMatrix[1][2] = sphere.y;
                    partMatrix[2][2] = sphere.z;
                    partMatrix[0][0] = 128.0f / (packet->center.w * 2.0f);
                    if (packet->shadowMode == 4) {
                        ((Matrix *)partMatrix)->words[0][1] = 1;
                    }
                    ((Matrix *)partMatrix)->words[1][0] = 1;
                    sceVif1PkOpenUpkCode(partQueue, 0x392, 0x6C, 1, 1);
                    sceVif1PkAddUpkData128N(partQueue, partMatrix, 4);
                    sceVif1PkCloseUpkCode(partQueue);
                    drawWork->packet->renderStatus |= 0x20000000;
                    pxyPacketUploadBoneMatrices();
                    if ((drawWork->batch->batchFlags & 0x40000000) || drawWork->lastPacket != drawWork->packet) {
                        pxyPacketUploadMatrices();
                    }
                    pxyDrawPartData();
                    drawWork->packet->renderStatus &= ~0x20000000;
                    drawWork->lastPacket = drawWork->packet;
                }
            }
            drawWork->batch->packet->renderStatus &= ~0x20000000;
            if (pxyState.shadowCasterMode == 1) {
                break;
            }
        }
        if ((pxyState.drawFlags & 0x10) && (packet->shadowMode == 1 || packet->shadowMode == 4)) {
            drawWork->batch->packet->renderStatus &= ~0x4000;
        }
    }
    nmlPacketClrTextureCache();
    nmlPacketClrModelCache();
    nmlPacketClrMatrixCache();
    pxyState.drawPass = savedPass;
    pxyPacketSetSecondPass(pxyState.drawPass);
}

void nmlPacketSendCircleTexture(const void *indices, void *palette);
void pxyDrawCircleShadowQuad(PxyDrawPacket *packet);

/* The circle shadows of the shadow batches in draw mode 2 that the current camera draws. */
void pxyDrawCircleShadows(int frameBase)
{
    int i;

    nmlPacketGsInit();
    {
        u64 *cursor;
        u64 *start;
        int queueIndex;

        queueIndex = xglDirectQueueCount;
        cursor = (u64 *) &xglDirectQueueBuffer[queueIndex];
        start = cursor;
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFF000000));
        xglDirectQueueCount = queueIndex + (((u32) cursor - (u32) start) >> 4);
    }
    nmlPacketAddGsFlush();
    for (i = 0; i < pxyState.shadowBatchCount; i++) {
        PxyBatch *batch = pxyState.shadowBatches[i];

        if (batch->packet->renderStatus & 4) {
            batch = batch->translucent;
        }
        if (!((pxyCameraEnabled[pxyState.camera] == 1 || pxyState.camera == batch->packet->camera)
              && batch->packet->cameraMask[pxyState.camera] != 0 && batch->packet->shadowMode == 2)) {
            continue;
        }
        pxyBuildFadeRamp(batch->packet->shadowAlpha * batch->packet->mainAlpha);
        nmlPacketSendCircleTexture(&pxyCircleShadowTexture, &pxyCircleShadowClut);
        pxyDrawCircleShadowQuad(batch->packet);
    }
}

void pxyPacketQueueAlphaMsbSprite(int frameBuffer);
void pxyPacketQueueShadowFade(int frameBuffer, PxyDrawPacket *packet);
void pxyPacketQueueCameraScissor(void);

/* Height of the shadow texture page the casters are drawn into. */
#define PXY_SHADOW_PAGE_HEIGHT 64

/* The shadow casters of the current camera: each caster batch drawn into the texture page, softened, then its
 * shadow texture drawn (X2 pxyDrawShadowPass). */
void pxyDrawShadowPass(u32 frameBase)
{
    int i;
    int savedPass;
    int translucent;
    int frameBuffer;
    PxyDrawWork *drawWork;

    drawWork = pxyDrawWork;
    savedPass = pxyState.drawPass;
    drawWork->frameBase = frameBase;
    drawWork->unk28 = 0;
    nmlPacketClrModelCache();
    nmlPacketClrMatrixCache();
    for (i = 0; i < pxyState.shadowBatchCount; i++) {
        translucent = 0;
        frameBuffer = gRenderStateBlock.texture_base;
        drawWork->batch = pxyState.shadowBatches[i];
        drawWork->lastPacket = drawWork->batch->packet;
        if (drawWork->batch->packet->renderStatus & 4) {
            translucent = 1;
            drawWork->batch = drawWork->batch->translucent;
        }
        if (!((pxyCameraEnabled[pxyState.camera] == 1 || pxyState.camera == drawWork->batch->packet->camera)
              && (drawWork->batch->packet->renderStatus & 2)
              && drawWork->batch->packet->cameraMask[pxyState.camera] != 0
              && (drawWork->batch->packet->shadowMode == 1 || drawWork->batch->packet->shadowMode == 5
                  || drawWork->batch->packet->shadowMode == 4))) {
            continue;
        }
        if (xglPacketUsedPercentBySize() > 85.0f || xglPacketUsedPercentByCursor() > 85.0f) {
            return;
        }
        pxyState.drawPass = translucent;
        pxyPacketSetSecondPass(pxyState.drawPass);
        nmlPacketGsInit();
        {
            u64 *cursor;
            u64 *start;
            int queueIndex;

            queueIndex = xglDirectQueueCount;
            cursor = (u64 *) &xglDirectQueueBuffer[queueIndex];
            start = cursor;
            GS_PUT(cursor, GS_ZBUF_1, GS_SET_ZBUF(gRenderStateBlock.zbuf_base, 1, 1));
            GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(frameBuffer, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
            GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(frameBuffer, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFFFFFFFF));
            xglDirectQueueCount = queueIndex + (((u32) cursor - (u32) start) >> 4);
        }
        nmlPacketAddGsFlush();
        nmlPacketGsInit();
        {
            u64 *cursor;
            u64 *start;
            int queueIndex;

            queueIndex = xglDirectQueueCount;
            cursor = (u64 *) &xglDirectQueueBuffer[queueIndex];
            start = cursor;
            GS_PUT(cursor, GS_CLAMP_1, GS_SET_CLAMP(0, 0, 0, 0, 0, 0)); /* repeat in u and v */
            GS_PUT(cursor, GS_SCISSOR_1, GS_SET_SCISSOR(0, gRenderStateBlock.frame_width - 1, 0, PXY_SHADOW_PAGE_HEIGHT - 1));
            xglDirectQueueCount = queueIndex + (((u32) cursor - (u32) start) >> 4);
        }
        nmlPacketAddGsFlush();
        pxyPacketQueueAlphaMsbSprite(frameBuffer);
        drawWork->batch->packet->renderStatus |= 0x10000000;
        nmlPacketClrModelCache();
        pxyPacketUploadModelState(drawWork->batch->packet->renderStatus & 4, drawWork->batch->packet);
        pxyPacketSelectMode(drawWork->batch->packet);
        drawWork->entry = &pxyState.drawEntryTable[drawWork->batch->firstDrawEntry];
        for (drawWork->i = 0; drawWork->i < drawWork->batch->drawEntryCount;
             drawWork->i++, drawWork->entry++) {
            drawWork->packet = drawWork->entry->packet;
            drawWork->part = drawWork->entry->part;
            drawWork->packet->renderStatus |= 0x10000000;
            pxyPacketUploadBoneMatrices();
            if ((drawWork->batch->batchFlags & 0x40000000) || drawWork->lastPacket != drawWork->packet) {
                pxyPacketUploadMatrices();
            }
            pxyDrawPartData();
            drawWork->packet->renderStatus &= ~0x10000000;
            drawWork->lastPacket = drawWork->packet;
        }
        drawWork->batch->packet->renderStatus &= ~0x10000000;
        pxyPacketQueueShadowFade(frameBuffer, drawWork->batch->packet);
        pxyPacketQueueCameraScissor();
        pxyDrawShadowReceivers(i, drawWork->frameBase);
    }
    nmlPacketClrTextureCache();
    nmlPacketClrModelCache();
    nmlPacketClrMatrixCache();
    pxyState.drawPass = savedPass;
    pxyPacketSetSecondPass(pxyState.drawPass);
}

void pxyFillFrameAlpha80(u32 frameMask, u32 frameBase);
void pxyModulateFrameByAlpha(int frameBase, float scale);

/* The mode 3 shadow casters of the current camera: the first one fills the frame alpha, then each caster batch is
 * drawn into the alpha bits only; at the end the frame is modulated by its alpha (X2 pxyDrawMode3Pass). The queue
 * accesses go through QUEUE_COUNT / QUEUE_BUFFER where the original's store order shows their alias sets. */
void pxyDrawMode3Pass(u32 frameBase)
{
    int batchIndex;
    int started;
    int savedPass;
    PxyDrawWork *drawWork;

    drawWork = pxyDrawWork;
    started = 0;
    savedPass = pxyState.drawPass;
    drawWork->frameBase = frameBase;
    drawWork->unk28 = 0;
    nmlPacketGsInit();
    {
        u64 *cursor;
        u64 *start;
        int queueIndex;

        queueIndex = QUEUE_COUNT;
        cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
        start = cursor;
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFF000000));
        xglDirectQueueCount = queueIndex + (((u32) cursor - (u32) start) >> 4);
    }
    nmlPacketAddGsFlush();
    nmlPacketClrModelCache();
    nmlPacketClrMatrixCache();
    for (batchIndex = 0; batchIndex < pxyState.shadowBatchCount; batchIndex++) {
        int translucent;

        translucent = 0;
        drawWork->batch = pxyState.shadowBatches[batchIndex];
        drawWork->lastPacket = drawWork->batch->packet;
        if (drawWork->lastPacket->renderStatus & 4) {
            translucent = 1;
            drawWork->batch = drawWork->batch->translucent;
        }
        if (!((pxyCameraEnabled[pxyState.camera] == 1 || pxyState.camera == drawWork->batch->packet->camera)
              && drawWork->batch->packet->cameraMask[pxyState.camera] != 0
              && drawWork->batch->packet->shadowMode == 3
              && drawWork->batch->packet->shadowMatrix != 0)) {
            continue;
        }
        if (!started) {
            pxyFillFrameAlpha80(drawWork->batch->packet->frameMask, drawWork->frameBase);
            nmlPacketGsInit();
            {
                u64 *cursor;
                u64 *start;
                int queueIndex;

                queueIndex = xglDirectQueueCount;
                cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
                start = cursor;
                GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0x00FFFFFF));
                GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFFFFFFFF));
                QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
            }
            nmlPacketAddGsFlush();
            started = 1;
        }
        nmlPacketGsInit();
        {
            u64 *cursor;
            u64 *start;
            int queueIndex;

            queueIndex = xglDirectQueueCount;
            cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
            start = cursor;
            GS_PUT(cursor, GS_ZBUF_1, GS_SET_ZBUF(gRenderStateBlock.zbuf_base, 1, 1));
            QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
        }
        nmlPacketAddGsFlush();
        drawWork->batch->packet->renderStatus |= 0x01000000;
        pxyPacketSetSecondPass(0);
        nmlPacketClrModelCache();
        pxyPacketUploadModelState(drawWork->batch->packet->renderStatus & 0x01000000, drawWork->batch->packet);
        pxyPacketSelectMode(drawWork->batch->packet);
        pxyState.drawPass = translucent;
        pxyPacketSetSecondPass(pxyState.drawPass);
        drawWork->entry = &pxyState.drawEntryTable[drawWork->batch->firstDrawEntry];
        for (drawWork->i = 0; drawWork->i < drawWork->batch->drawEntryCount; drawWork->i++, drawWork->entry++) {
            drawWork->packet = drawWork->entry->packet;
            drawWork->part = drawWork->entry->part;
            if (drawWork->packet->shadowMatrix == 0) {
                continue;
            }
            drawWork->packet->renderStatus |= 0x01000000;
            pxyPacketUploadBoneMatrices();
            if ((drawWork->batch->batchFlags & 0x40000000) || drawWork->lastPacket != drawWork->packet) {
                pxyPacketUploadMatrices();
            }
            pxyDrawPartData();
            drawWork->packet->renderStatus &= ~0x01000000;
            drawWork->lastPacket = drawWork->packet;
        }
        drawWork->batch->packet->renderStatus &= ~0x01000000;
    }
    if (started) {
        nmlPacketGsInit();
        {
            u64 *cursor;
            u64 *start;
            int queueIndex;

            queueIndex = xglDirectQueueCount;
            cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
            start = cursor;
            GS_PUT(cursor, GS_FBA_1, 0);
            GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
            GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFF000000));
            QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
        }
        nmlPacketAddGsFlush();
        pxyModulateFrameByAlpha(drawWork->frameBase, 1.0f);
    }
    nmlPacketClrModelCache();
    nmlPacketClrMatrixCache();
    pxyState.drawPass = savedPass;
    pxyPacketSetSecondPass(pxyState.drawPass);
}

void nmlPacketSendScreenSampleState(void);

/* The screen-sampled parts of a batch (packet renderStatus 0x1000): the shown frame is copied into the texture
 * page first, then the parts with flag 0x8000 are drawn sampling it (X2 pxyDrawScreenSampledParts). The first
 * queue block reads the buffer pointer through QUEUE_BUFFER, as the original's store order shows. */
void pxyDrawScreenSampledParts(PxyBatch *batch, u32 frameBase)
{
    PxyDrawWork *drawWork;

    drawWork = pxyDrawWork;
    drawWork->cameraBit = 1 << pxyState.camera;
    drawWork->batch = batch;
    drawWork->frameBase = frameBase;
    drawWork->unk28 = 0;
    if (!(drawWork->batch->packet->renderStatus & 0x1000)) {
        return;
    }
    nmlPacketGsInit();
    {
        u64 *cursor;
        u64 *start;
        int queueIndex;

        queueIndex = xglDirectQueueCount;
        cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
        start = cursor;
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(gRenderStateBlock.texture_base, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
        GS_PUT(cursor, GS_TEXFLUSH, 0);
        GS_PUT(cursor, GS_ZBUF_1, GS_SET_ZBUF(gRenderStateBlock.zbuf_base, 1, 1));
        GS_PUT(cursor, GS_TEST_1, GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 1));
        GS_PUT(cursor, GS_TEX0_1, GS_SET_TEX0(gRenderStateBlock.display_buffer_base << 5, 8, 0, 9, 9, 1, 0, 0, 0, 0, 0, 1));
        GS_PUT(cursor, GS_CLAMP_1, 0);
        GS_PUT(cursor, GS_TEX1_1, GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0));
        GS_PUT(cursor, GS_RGBAQ, GS_SET_RGBAQ(0x80, 0x80, 0x80, 0x80, 0x3F800000));
        GS_PUT(cursor, GS_PRIM, GS_SET_PRIM(6, 0, 1, 0, 0, 0, 1, 0, 0));
        /* A 128 x 128 sprite at the GS origin (0x800), vertically centred on the frame, sampling the whole frame. */
        GS_PUT(cursor, GS_UV, 0);
        GS_PUT(cursor, GS_XYZF2, GS_SET_XYZ(0x800 << 4, (0x880 - (s16) (gRenderStateBlock.frame_height / 2)) << 4, 0));
        GS_PUT(cursor, GS_UV, GS_SET_UV(gRenderStateBlock.frame_width << 4, gRenderStateBlock.frame_height << 4));
        GS_PUT(cursor, GS_XYZF2, GS_SET_XYZ(0x880 << 4, (0x900 - (s16) (gRenderStateBlock.frame_height / 2)) << 4, 0));
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(gRenderStateBlock.display_buffer_base, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
        GS_PUT(cursor, GS_TEST_1, GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 2));
        xglDirectQueueCount = queueIndex + (((u32) cursor - (u32) start) >> 4);
    }
    nmlPacketAddGsFlushWide();
    nmlPacketClrMatrixCache();
    nmlPacketClrModelCache();

    nmlPacketGsInit();
    {
        u64 *cursor;
        u64 *start;
        int queueIndex;

        queueIndex = xglDirectQueueCount;
        cursor = (u64 *) &xglDirectQueueBuffer[queueIndex];
        start = cursor;
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm,
                                           (u32) drawWork->batch->packet->frameMask));
        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm,
                                           drawWork->batch->packet->frameMask | 0xFF000000));
        xglDirectQueueCount = queueIndex + (((u32) cursor - (u32) start) >> 4);
    }
    nmlPacketAddGsFlush();
    pxyPacketUploadModelState(0x1000, drawWork->batch->packet);
    pxyPacketSelectMode(drawWork->batch->packet);
    drawWork->entry = &pxyState.drawEntryTable[drawWork->batch->firstDrawEntry];
    nmlPacketSendScreenSampleState();
    for (drawWork->i = 0; drawWork->i < drawWork->batch->drawEntryCount;
         drawWork->i++, drawWork->entry++) {
        u32 status;

        drawWork->packet = drawWork->entry->packet;
        drawWork->part = drawWork->entry->part;
        status = drawWork->entry->packet->renderStatus & 1;
        drawWork->entry->packet->renderStatus &= ~1;
        pxyPacketUploadFlagsAndFade(drawWork->packetFlags & 4);
        drawWork->entry->packet->renderStatus |= status;
        if (!(drawWork->part->flags & 0x8000)) {
            continue;
        }
        if (!(drawWork->packet->partFlags[drawWork->part->index] & drawWork->cameraBit)) {
            continue;
        }
        if ((drawWork->batchFlags & 0x40000000) || drawWork->lastPacket != drawWork->packet) {
            pxyPacketUploadMatrices();
        }
        pxyPacketUploadBoneMatrices();
        pxyDrawPartData();
    }

    nmlPacketGsInit();
    {
        u64 *cursor;
        u64 *start;
        int queueIndex;

        queueIndex = xglDirectQueueCount;
        cursor = (u64 *) &xglDirectQueueBuffer[queueIndex];
        start = cursor;
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFF000000));
        xglDirectQueueCount = queueIndex + (((u32) cursor - (u32) start) >> 4);
    }
    nmlPacketAddGsFlush();
    nmlPacketClrModelCache();
    nmlPacketClrTextureCache();
}

/* A secondPartFlags byte of a part that has no second part. */
#define PXY_SECOND_PART_NONE 0xFF

void pxyPacketUploadTextureFog(void);
void pxyPacketUploadFlagsAndFade(int translucent);

/* The z-write parts of a translucent batch (batch flags 0x08000008), drawn in the translucent pass with every
 * frame bit masked. */
void pxyDrawZwriteParts(PxyBatch *batch, u32 frameBase)
{
    PxyDrawWork *drawWork;

    drawWork = pxyDrawWork;
    drawWork->cameraBit = 1 << pxyState.camera;
    drawWork->lastPacket = 0;
    drawWork->batch = batch;
    drawWork->frameBase = frameBase;
    drawWork->batchFlags = drawWork->batch->batchFlags;
    drawWork->unk28 = 0;
    if (!(drawWork->batchFlags & 0x08000008) || pxyState.drawPass != 1) {
        return;
    }
    nmlPacketClrModelCache();
    nmlPacketGsInit();
    {
        u64 *cursor;
        u64 *start;
        int queueIndex;

        queueIndex = xglDirectQueueCount;
        cursor = (u64 *) &xglDirectQueueBuffer[queueIndex];
        start = cursor;
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, -1));
        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, -1));
        xglDirectQueueCount = queueIndex + (((u32) cursor - (u32) start) >> 4);
    }
    nmlPacketAddGsFlush();
    pxyPacketUploadModelState(8, drawWork->batch->packet);
    pxyPacketSelectMode(drawWork->batch->packet);
    drawWork->entry = &pxyState.drawEntryTable[drawWork->batch->firstDrawEntry];
    for (drawWork->i = 0; drawWork->i < drawWork->batch->drawEntryCount;
         drawWork->i++, drawWork->entry++) {
        drawWork->packet = drawWork->entry->packet;
        drawWork->part = drawWork->entry->part;
        if (drawWork->packet->secondPartFlags != 0
            && drawWork->packet->secondPartFlags[drawWork->part->index] != PXY_SECOND_PART_NONE) {
            continue;
        }
        if (!(drawWork->packet->partFlags[drawWork->part->index] & drawWork->cameraBit)) {
            continue;
        }
        if (!(drawWork->packet->renderStatus & 0x8) && !(drawWork->part->flags & 0x2)) {
            continue;
        }
        if (drawWork->part->flags & 0x100000) {
            continue;
        }
        if (!(pxyState.drawFlags & 0x40) && !(drawWork->packet->flags & 4)) {
            pxyPacketUploadTextureFog();
        }
        pxyPacketUploadBoneMatrices();
        if ((drawWork->batchFlags & 0x40000000) || drawWork->lastPacket != drawWork->packet) {
            pxyPacketUploadMatrices();
        }
        if (drawWork->batchFlags & 0x80000000) {
            pxyPacketUploadFlagsAndFade(drawWork->packet->renderStatus & 4);
        }
        pxyDrawPartData();
        drawWork->lastPacket = drawWork->packet;
    }
    nmlPacketGsInit();
    {
        u64 *start;
        u64 *cursor;
        int queueIndex;

        queueIndex = xglDirectQueueCount;
        cursor = (u64 *) &xglDirectQueueBuffer[queueIndex];
        start = cursor;
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFF000000));
        xglDirectQueueCount = queueIndex + (((u32) cursor - (u32) start) >> 4);
    }
    nmlPacketAddGsFlush();
    nmlPacketClrModelCache();
}

void pxyPacketUploadPartStyle(void);
void pxyPacketSetAlphaRef(s32 index);

/* Alpha reference of the frame mask pass, then the default one. */
#define PXY_FRAME_MASK_ALPHA_REF 64
#define PXY_DEFAULT_ALPHA_REF 117

/* The parts of a batch with part flag 0x10 (not 0x800), drawn depth only: every frame bit is masked when the pxy flag 0x800
 * is set. */
void pxyDrawFrameMaskParts(PxyBatch *batch, u32 frameBase)
{
    PxyDrawWork *drawWork;

    drawWork = pxyDrawWork;
    drawWork->cameraBit = 1 << pxyState.camera;
    drawWork->lastPacket = 0;
    drawWork->batch = batch;
    drawWork->frameBase = frameBase;
    drawWork->unk28 = 0;
    if (!(pxyState.drawFlags & 0x800)) {
        return;
    }
    nmlPacketClrModelCache();
    nmlPacketClrMatrixCache();
    nmlPacketGsInit();
    {
        u64 *cursor;
        u64 *start;
        int queueIndex;

        queueIndex = xglDirectQueueCount;
        cursor = (u64 *) &xglDirectQueueBuffer[queueIndex];
        start = cursor;
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFFFFFFFF));
        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFFFFFFFF));
        xglDirectQueueCount = queueIndex + (((u32) cursor - (u32) start) >> 4);
    }
    nmlPacketAddGsFlush();
    pxyPacketSetAlphaRef(PXY_FRAME_MASK_ALPHA_REF);
    pxyPacketUploadModelState(drawWork->batch->packet->renderStatus & 4, drawWork->batch->packet);
    pxyPacketSelectMode(drawWork->batch->packet);
    drawWork->entry = &pxyState.drawEntryTable[drawWork->batch->firstDrawEntry];
    for (drawWork->i = 0; drawWork->i < drawWork->batch->drawEntryCount; drawWork->i++, drawWork->entry++) {
        drawWork->packet = drawWork->entry->packet;
        drawWork->part = drawWork->entry->part;
        if (!(drawWork->packet->partFlags[drawWork->part->index] & drawWork->cameraBit)) {
            continue;
        }
        if (!(drawWork->part->flags & 0x10)) {
            continue;
        }
        if (drawWork->part->flags & 0x800) {
            continue;
        }
        if (!(pxyState.drawFlags & 0x40) && !(drawWork->packet->flags & 4)) {
            pxyPacketUploadTextureFog();
        }
        pxyPacketUploadBoneMatrices();
        if ((drawWork->batch->batchFlags & 0x40000000) || drawWork->lastPacket != drawWork->packet) {
            pxyPacketUploadMatrices();
        }
        if (drawWork->batch->batchFlags & 0x80000000) {
            pxyPacketUploadFlagsAndFade(drawWork->packet->renderStatus & 4);
        }
        pxyPacketUploadPartStyle();
        pxyDrawPartData();
        drawWork->lastPacket = drawWork->packet;
    }
    nmlPacketGsInit();
    {
        u64 *start;
        u64 *cursor;
        int queueIndex;

        queueIndex = xglDirectQueueCount;
        cursor = (u64 *) &xglDirectQueueBuffer[queueIndex];
        start = cursor;
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFF000000));
        xglDirectQueueCount = queueIndex + (((u32) cursor - (u32) start) >> 4);
    }
    nmlPacketAddGsFlush();
    pxyPacketSetAlphaRef(PXY_DEFAULT_ALPHA_REF);
    nmlPacketClrMatrixCache();
}

void pxyFrameClearAlphaMsb(int frameMask, u32 frameBase);
void pxyFrameOpenDepthByAlphaMsb(int frameMask, u32 frameBase);

/* Draws the entries of `batch` in draw mode `mode` into the frame at frameBase; `frameMask` is or-ed into the FRAME
 * write mask of the batch (X2 pxyDrawBatch). A part is drawn only in the modes its flags select: flag 4 parts in mode 1
 * and only there, flag 0x2000 parts in mode 2, and hidden-capable parts (packet 0x20000 or part 0x10000) in mode 4;
 * mode 3 stops at the first entry unless the batch has flag 0x100000. Parts with flag 0x4000 write their own FRAME
 * masks, parts with flag 0x80000 draw with render status bit 0 cleared. The queue blocks read the index plainly
 * and the buffer pointer and the count update through QUEUE_BUFFER / QUEUE_COUNT, as the original's store
 * order shows. */
void pxyDrawBatch(int mode, PxyBatch *batch, u32 frameBase, int frameMask)
{
    PxyDrawWork *drawWork;
    int renderBit;

    drawWork = pxyDrawWork;
    renderBit = 0;
    drawWork->cameraBit = 1 << pxyState.camera;
    drawWork->lastPacket = 0;
    drawWork->batch = batch;
    drawWork->mode = mode;
    drawWork->frameBase = frameBase;
    drawWork->frameMask = frameMask;
    drawWork->unk28 = 0;
    nmlPacketClrModelCache();
    nmlPacketClrMatrixCache();
    nmlPacketGsInit();
    {
        u64 *cursor;
        u64 *start;
        int queueIndex;

        queueIndex = xglDirectQueueCount;
        cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
        start = cursor;
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, drawWork->frameMask | drawWork->batch->packet->frameMask));
        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, drawWork->frameMask | drawWork->batch->packet->frameMask | 0xFF000000));
        QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
    }
    nmlPacketAddGsFlush();
    pxyPacketUploadModelState(drawWork->batch->packet->renderStatus & 4, drawWork->batch->packet);
    pxyPacketSelectMode(drawWork->batch->packet);
    if ((drawWork->batch->batchFlags & 0x6920000) || (drawWork->batch->packet->flags & 8)) {
        drawWork->entry = &pxyState.drawEntryTable[drawWork->batch->firstDrawEntry];
        drawWork->count = drawWork->batch->drawEntryCount;
        drawWork->batchFlags = drawWork->batch->batchFlags;
        drawWork->mode = mode;
        for (drawWork->i = 0; drawWork->i < drawWork->count; drawWork->i++, drawWork->entry++) {
            drawWork->unk28 = 0;
            drawWork->packet = drawWork->entry->packet;
            drawWork->part = drawWork->entry->part;
            drawWork->partFlags = drawWork->part->flags;
            drawWork->packetFlags = drawWork->packet->renderStatus;
            if (drawWork->packet->secondPartFlags != 0
                && drawWork->packet->secondPartFlags[drawWork->part->index] != PXY_SECOND_PART_NONE) {
                continue;
            }
            if (!(drawWork->packet->partFlags[drawWork->part->index] & drawWork->cameraBit)) {
                continue;
            }
            if ((drawWork->mode == 1) ^ ((drawWork->partFlags & 4) != 0)) {
                continue;
            }
            if (drawWork->mode == 2) {
                if (!(drawWork->partFlags & 0x2000) && !(drawWork->batch->packet->flags & 8)) {
                    continue;
                }
            } else if (drawWork->partFlags & 0x2000) {
                continue;
            }
            if (drawWork->mode == 3 && !(drawWork->batchFlags & 0x100000)) {
                break;
            }
            if (drawWork->packet->secondPartBitMask != 0) {
                if (drawWork->mode != 4
                    && !(drawWork->packet->secondPartBitMask->bits[(s16)(drawWork->part->matrixIndex >> 5)]
                         & (1 << (s16)(drawWork->part->matrixIndex & 0x1F)))
                    && ((drawWork->packetFlags & 0x20000) || (drawWork->partFlags & 0x10000))) {
                    continue;
                }
                if (drawWork->mode == 4
                    && ((drawWork->packet->secondPartBitMask->bits[(s16)(drawWork->part->matrixIndex >> 5)]
                         & (1 << (s16)(drawWork->part->matrixIndex & 0x1F)))
                        || !((drawWork->packetFlags & 0x20000) || (drawWork->partFlags & 0x10000)))) {
                    continue;
                }
            } else if ((drawWork->mode == 4)
                       ^ (((drawWork->packetFlags & 0x20000) || (drawWork->partFlags & 0x10000)) != 0)) {
                continue;
            }
            if (pxyState.drawPass != 0 && (drawWork->partFlags & 0x80)) {
                pxyFrameClearAlphaMsb(drawWork->batch->packet->frameMask, drawWork->frameBase);
            }
            if (drawWork->partFlags & 0x4000) {
                if (!(drawWork->partFlags & 0x1000)) {
                    nmlPacketGsInit();
                    {
                        u64 *cursor;
                        u64 *start;
                        int queueIndex;

                        queueIndex = xglDirectQueueCount;
                        cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
                        start = cursor;
                        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFFFFFFFF));
                        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFFFFFFFF));
                        QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
                    }
                    nmlPacketAddGsFlush();
                    drawWork->unk28 = 1;
                } else {
                    nmlPacketGsInit();
                    {
                        u64 *cursor;
                        u64 *start;
                        int queueIndex;

                        queueIndex = xglDirectQueueCount;
                        cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
                        start = cursor;
                        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFF000000));
                        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFFFFFFFF));
                        QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
                    }
                    nmlPacketAddGsFlush();
                }
            } else if ((drawWork->partFlags & 0x200) && (drawWork->partFlags & 0x1000)) {
                continue;
            }
            if (drawWork->partFlags & 0x40) {
                    nmlPacketGsInit();
                    {
                        u64 *cursor;
                        u64 *start;
                        int queueIndex;

                        queueIndex = xglDirectQueueCount;
                        cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
                        start = cursor;
                        GS_PUT(cursor, GS_FBA_1, 1);
                        QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
                    }
                    nmlPacketAddGsFlush();
            } else {
                    nmlPacketGsInit();
                    {
                        u64 *cursor;
                        u64 *start;
                        int queueIndex;

                        queueIndex = xglDirectQueueCount;
                        cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
                        start = cursor;
                        GS_PUT(cursor, GS_FBA_1, pxyState.alphaCorrectionFlag);
                        QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
                    }
                    nmlPacketAddGsFlush();
            }
            if (!(pxyState.drawFlags & 0x40) && !(drawWork->packet->flags & 4)) {
                pxyPacketUploadTextureFog();
            }
            pxyPacketUploadBoneMatrices();
            if ((drawWork->batchFlags & 0x40000000) || drawWork->lastPacket != drawWork->packet) {
                pxyPacketUploadMatrices();
            }
            if (drawWork->batchFlags & 0x80000000) {
                pxyPacketUploadFlagsAndFade(drawWork->packetFlags & 4);
            }
            if (drawWork->part->flags & 0x80000) {
                u32 status;

                status = drawWork->packet->renderStatus;
                renderBit = status & 1;
                if (renderBit) {
                    drawWork->packet->renderStatus = status & ~1;
                    pxyPacketUploadFlagsAndFade(drawWork->packetFlags & 4);
                }
            }
            pxyPacketUploadPartStyle();
            pxyDrawPartData();
            if (drawWork->partFlags & 0x4000) {
            nmlPacketGsInit();
            {
                u64 *cursor;
                u64 *start;
                int queueIndex;

                queueIndex = xglDirectQueueCount;
                cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
                start = cursor;
                GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, (u32) drawWork->batch->packet->frameMask));
                GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, drawWork->batch->packet->frameMask | 0xFF000000));
                QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
            }
            nmlPacketAddGsFlush();
            }
            if (pxyState.drawPass != 0 && (drawWork->partFlags & 0x100)) {
                pxyFrameOpenDepthByAlphaMsb(drawWork->batch->packet->frameMask, drawWork->frameBase);
            }
            if (renderBit) {
                drawWork->packet->renderStatus |= 1;
                pxyPacketUploadFlagsAndFade(drawWork->packetFlags & 4);
                renderBit = 0;
            }
            drawWork->lastPacket = drawWork->packet;
        }
    } else {
        drawWork->entry = &gPxyDrawEntryTable[drawWork->batch->firstDrawEntry];
        drawWork->count = drawWork->batch->drawEntryCount;
        drawWork->batchFlags = drawWork->batch->batchFlags;
        if (drawWork->batchFlags & 0xC0400000) {
            for (drawWork->i = 0; drawWork->i < drawWork->count; drawWork->i++, drawWork->entry++) {
                drawWork->packet = drawWork->entry->packet;
                drawWork->part = drawWork->entry->part;
                if (drawWork->packet->secondPartFlags != 0
                    && drawWork->packet->secondPartFlags[drawWork->part->index] != PXY_SECOND_PART_NONE) {
                    continue;
                }
                if (!(drawWork->packet->partFlags[drawWork->part->index] & drawWork->cameraBit)) {
                    continue;
                }
                if (!(pxyState.drawFlags & 0x40) && !(drawWork->packet->flags & 4)) {
                    pxyPacketUploadTextureFog();
                }
                pxyPacketUploadBoneMatrices();
                if ((drawWork->batchFlags & 0x40000000) || drawWork->lastPacket != drawWork->packet) {
                    pxyPacketUploadMatrices();
                }
                if (drawWork->batchFlags & 0x80000000) {
                    pxyPacketUploadFlagsAndFade(drawWork->packet->renderStatus & 4);
                }
                if (drawWork->part->flags & 0x80000) {
                    u32 status;

                    status = drawWork->packet->renderStatus;
                    renderBit = status & 1;
                    if (renderBit) {
                        drawWork->packet->renderStatus = status & ~1;
                        pxyPacketUploadFlagsAndFade(status & 4);
                    }
                }
                pxyPacketUploadPartStyle();
                pxyDrawPartData();
                if (renderBit) {
                    drawWork->packet->renderStatus |= 1;
                    pxyPacketUploadFlagsAndFade(drawWork->packetFlags & 4);
                    renderBit = 0;
                }
                drawWork->lastPacket = drawWork->packet;
            }
        } else {
            for (drawWork->i = 0; drawWork->i < drawWork->count; drawWork->i++, drawWork->entry++) {
                drawWork->packet = drawWork->entry->packet;
                drawWork->part = drawWork->entry->part;
                if (!(drawWork->packet->partFlags[drawWork->part->index] & drawWork->cameraBit)) {
                    continue;
                }
                if (!(pxyState.drawFlags & 0x40) && !(drawWork->packet->flags & 4)) {
                    pxyPacketUploadTextureFog();
                }
                pxyPacketUploadBoneMatrices();
                pxyPacketUploadPartStyle();
                pxyDrawPartData();
            }
        }
    }
    nmlPacketGsInit();
    {
        u64 *cursor;
        u64 *start;
        int queueIndex;

        queueIndex = xglDirectQueueCount;
        cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
        start = cursor;
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFF000000));
        QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
    }
    nmlPacketAddGsFlush();
    nmlPacketClrMatrixCache();
}

s32 pxyPacketGetSecondPass(void);
void pxyPacketUploadFlagsWithStrength(int translucent, int secondPart);

/* Draws the entries of `batch` in draw mode `mode` into the frame at frameBase; `frameMask` is or-ed into the FRAME
 * write mask of the batch; the second part pass of pxyDrawBatch. A part is drawn only in the modes its flags select: flag 4 parts in mode 1
 * and only there, flag 0x2000 parts in mode 2, and hidden-capable parts (packet 0x20000 or part 0x10000) in mode 4;
 * mode 3 stops at the first entry unless the batch has flag 0x100000. Parts with flag 0x4000 write their own FRAME
 * masks, parts with flag 0x80000 draw with render status bit 0 cleared. Only parts that have a second part are
 * drawn, each with the cache value 1 and the second part's state uploaded (pxyPacketUploadFlagsWithStrength). The queue blocks are
 * written as in pxyDrawBatch. */
void pxyDrawBatchPass(int mode, PxyBatch *batch, u32 frameBase, int frameMask)
{
    PxyDrawWork *drawWork;
    int renderBit;

    drawWork = pxyDrawWork;
    renderBit = 0;
    drawWork->cameraBit = 1 << pxyState.camera;
    drawWork->lastPacket = 0;
    drawWork->batch = batch;
    drawWork->mode = mode;
    drawWork->frameBase = frameBase;
    drawWork->frameMask = frameMask;
    drawWork->unk28 = 0;
    nmlPacketClrModelCache();
    nmlPacketClrMatrixCache();
    nmlPacketGsInit();
    {
        u64 *cursor;
        u64 *start;
        int queueIndex;

        queueIndex = xglDirectQueueCount;
        cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
        start = cursor;
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, drawWork->frameMask | drawWork->batch->packet->frameMask));
        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, drawWork->frameMask | drawWork->batch->packet->frameMask | 0xFF000000));
        QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
    }
    nmlPacketAddGsFlush();
    pxyPacketUploadModelState(drawWork->batch->packet->renderStatus & 4, drawWork->batch->packet);
    pxyPacketSelectMode(drawWork->batch->packet);
    if (drawWork->batch->batchFlags & 0x6920000) {
        drawWork->entry = &pxyState.drawEntryTable[drawWork->batch->firstDrawEntry];
        drawWork->count = drawWork->batch->drawEntryCount;
        drawWork->batchFlags = drawWork->batch->batchFlags;
        drawWork->mode = mode;
        for (drawWork->i = 0; drawWork->i < drawWork->count; drawWork->i++, drawWork->entry++) {
            drawWork->unk28 = 0;
            drawWork->packet = drawWork->entry->packet;
            drawWork->part = drawWork->entry->part;
            drawWork->partFlags = drawWork->part->flags;
            drawWork->packetFlags = drawWork->packet->renderStatus;
            if (drawWork->packet->secondPartFlags == 0
                || drawWork->packet->secondPartFlags[drawWork->part->index] == PXY_SECOND_PART_NONE) {
                continue;
            }
            if (!(drawWork->packet->partFlags[drawWork->part->index] & drawWork->cameraBit)) {
                continue;
            }
            if ((drawWork->mode == 1) ^ ((drawWork->partFlags & 4) != 0)) {
                continue;
            }
            if ((drawWork->mode == 2) ^ ((drawWork->partFlags & 0x2000) != 0)) {
                continue;
            }
            if (drawWork->mode == 3 && !(drawWork->batchFlags & 0x100000)) {
                break;
            }
            if (drawWork->packet->secondPartBitMask != 0) {
                if (drawWork->mode != 4
                    && !(drawWork->packet->secondPartBitMask->bits[(s16)(drawWork->part->matrixIndex >> 5)]
                         & (1 << (s16)(drawWork->part->matrixIndex & 0x1F)))
                    && ((drawWork->packetFlags & 0x20000) || (drawWork->partFlags & 0x10000))) {
                    continue;
                }
                if (drawWork->mode == 4
                    && ((drawWork->packet->secondPartBitMask->bits[(s16)(drawWork->part->matrixIndex >> 5)]
                         & (1 << (s16)(drawWork->part->matrixIndex & 0x1F)))
                        || !((drawWork->packetFlags & 0x20000) || (drawWork->partFlags & 0x10000)))) {
                    continue;
                }
            } else if ((drawWork->mode == 4)
                       ^ (((drawWork->packetFlags & 0x20000) || (drawWork->partFlags & 0x10000)) != 0)) {
                continue;
            }
            if (pxyState.drawPass != 0 && (drawWork->partFlags & 0x80)) {
                pxyFrameClearAlphaMsb(drawWork->batch->packet->frameMask, drawWork->frameBase);
            }
            if (drawWork->partFlags & 0x4000) {
                if (!(drawWork->partFlags & 0x1000)) {
                    nmlPacketGsInit();
                    {
                        u64 *cursor;
                        u64 *start;
                        int queueIndex;

                        queueIndex = xglDirectQueueCount;
                        cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
                        start = cursor;
                        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFFFFFFFF));
                        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFFFFFFFF));
                        QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
                    }
                    nmlPacketAddGsFlush();
                    drawWork->unk28 = 1;
                } else {
                    nmlPacketGsInit();
                    {
                        u64 *cursor;
                        u64 *start;
                        int queueIndex;

                        queueIndex = xglDirectQueueCount;
                        cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
                        start = cursor;
                        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFF000000));
                        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFFFFFFFF));
                        QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
                    }
                    nmlPacketAddGsFlush();
                }
            } else if ((drawWork->partFlags & 0x200) && (drawWork->partFlags & 0x1000)) {
                continue;
            }
            if (drawWork->partFlags & 0x40) {
                    nmlPacketGsInit();
                    {
                        u64 *cursor;
                        u64 *start;
                        int queueIndex;

                        queueIndex = xglDirectQueueCount;
                        cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
                        start = cursor;
                        GS_PUT(cursor, GS_FBA_1, 1);
                        QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
                    }
                    nmlPacketAddGsFlush();
            } else {
                    nmlPacketGsInit();
                    {
                        u64 *cursor;
                        u64 *start;
                        int queueIndex;

                        queueIndex = xglDirectQueueCount;
                        cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
                        start = cursor;
                        GS_PUT(cursor, GS_FBA_1, pxyState.alphaCorrectionFlag);
                        QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
                    }
                    nmlPacketAddGsFlush();
            }
            if (!(pxyState.drawFlags & 0x40) && !(drawWork->packet->flags & 4)) {
                pxyPacketUploadTextureFog();
            }
            pxyPacketUploadBoneMatrices();
            if ((drawWork->batchFlags & 0x40000000) || drawWork->lastPacket != drawWork->packet) {
                pxyPacketUploadMatrices();
            }
            if (drawWork->batchFlags & 0x80000000) {
                pxyPacketUploadFlagsAndFade(drawWork->packetFlags & 4);
            }
            if (drawWork->part->flags & 0x80000) {
                u32 status;

                status = drawWork->packet->renderStatus;
                renderBit = status & 1;
                if (renderBit) {
                    drawWork->packet->renderStatus = status & ~1;
                    pxyPacketUploadFlagsAndFade(drawWork->packetFlags & 4);
                }
            }
            pxyPacketGetSecondPass();
            pxyPacketSetSecondPass(1);
            pxyPacketUploadFlagsWithStrength(drawWork->packet->renderStatus & 4, drawWork->packet->secondPartFlags[drawWork->part->index]);
            pxyPacketUploadPartStyle();
            pxyDrawPartData();
            if (drawWork->partFlags & 0x4000) {
            nmlPacketGsInit();
            {
                u64 *cursor;
                u64 *start;
                int queueIndex;

                queueIndex = xglDirectQueueCount;
                cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
                start = cursor;
                GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, (u32) drawWork->batch->packet->frameMask));
                GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, drawWork->batch->packet->frameMask | 0xFF000000));
                QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
            }
            nmlPacketAddGsFlush();
            }
            if (pxyState.drawPass != 0 && (drawWork->partFlags & 0x100)) {
                pxyFrameOpenDepthByAlphaMsb(drawWork->batch->packet->frameMask, drawWork->frameBase);
            }
            if (renderBit) {
                drawWork->packet->renderStatus |= 1;
                pxyPacketUploadFlagsAndFade(drawWork->packetFlags & 4);
                renderBit = 0;
            }
            drawWork->lastPacket = drawWork->packet;
        }
    } else {
        drawWork->entry = &gPxyDrawEntryTable[drawWork->batch->firstDrawEntry];
        drawWork->count = drawWork->batch->drawEntryCount;
        drawWork->batchFlags = drawWork->batch->batchFlags;
        if (drawWork->batchFlags & 0xC0400000) {
            for (drawWork->i = 0; drawWork->i < drawWork->count; drawWork->i++, drawWork->entry++) {
                drawWork->packet = drawWork->entry->packet;
                drawWork->part = drawWork->entry->part;
                if (drawWork->packet->secondPartFlags == 0
                    || drawWork->packet->secondPartFlags[drawWork->part->index] == PXY_SECOND_PART_NONE) {
                    continue;
                }
                if (!(drawWork->packet->partFlags[drawWork->part->index] & drawWork->cameraBit)) {
                    continue;
                }
                if (!(pxyState.drawFlags & 0x40) && !(drawWork->packet->flags & 4)) {
                    pxyPacketUploadTextureFog();
                }
                pxyPacketUploadBoneMatrices();
                if ((drawWork->batchFlags & 0x40000000) || drawWork->lastPacket != drawWork->packet) {
                    pxyPacketUploadMatrices();
                }
                if (drawWork->batchFlags & 0x80000000) {
                    pxyPacketUploadFlagsAndFade(drawWork->packet->renderStatus & 4);
                }
                if (drawWork->part->flags & 0x80000) {
                    u32 status;

                    status = drawWork->packet->renderStatus;
                    renderBit = status & 1;
                    if (renderBit) {
                        drawWork->packet->renderStatus = status & ~1;
                        pxyPacketUploadFlagsAndFade(status & 4);
                    }
                }
                pxyPacketGetSecondPass();
                pxyPacketSetSecondPass(1);
                pxyPacketUploadFlagsWithStrength(drawWork->packet->renderStatus & 4, drawWork->packet->secondPartFlags[drawWork->part->index]);
                pxyPacketUploadPartStyle();
                pxyDrawPartData();
                if (renderBit) {
                    drawWork->packet->renderStatus |= 1;
                    pxyPacketUploadFlagsAndFade(drawWork->packetFlags & 4);
                    renderBit = 0;
                }
                drawWork->lastPacket = drawWork->packet;
            }
        }
    }
    nmlPacketGsInit();
    {
        u64 *cursor;
        u64 *start;
        int queueIndex;

        queueIndex = xglDirectQueueCount;
        cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
        start = cursor;
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(drawWork->frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFF000000));
        QUEUE_COUNT = queueIndex + (((u32) cursor - (u32) start) >> 4);
    }
    nmlPacketAddGsFlush();
    nmlPacketClrMatrixCache();
}

#define SCREEN_HALF_W (gRenderStateBlock.frame_width / 2)
#define SCREEN_HALF_H (gRenderStateBlock.frame_height / 2)

/* Draws the overlay batches and the draw entries of one pass: drawMode selects the pass and frameBase the frame.
 * Returns early when the packet buffers are more than 85% full. */
void pxyDrawBatches(int drawMode, u32 frameBase)
{
    XglDirectQueueEntry **queueBuffer = &xglDirectQueueBuffer;
    int *queueCount = &xglDirectQueueCount;
    int lightFlags;
    PxyBatchTable *batchTable;
    int i;
    PxyBatch *batch;

    nmlPacketClrModelCache();
    nmlPacketClrMatrixCache();
    pxyState.drawPass = 0;
    pxyPacketSetSecondPass(pxyState.drawPass);
    for (i = 0; i < pxyState.overlayBatchCount; i++) {
        batch = pxyState.overlayBatches[i];
        if (!((pxyCameraEnabled[pxyState.camera] == 1 || pxyState.camera == batch->packet->camera)
              && batch->packet->cameraMask[pxyState.camera] != 0)
            || (drawMode == 4 && !(batch->packet->renderStatus & 0x20000) && !(batch->batchFlags & 0x20000))
            || (drawMode == 1 && !(batch->batchFlags & 0x4000000)) || (drawMode == 2 && !(batch->batchFlags & 0x2000000))) {
            continue;
        }
        if (xglPacketUsedPercentBySize() > 85.0f || xglPacketUsedPercentByCursor() > 85.0f) {
            return;
        }
        if (drawMode == 0 && batch->packet->preDraw != 0) {
            batch->packet->preDraw(pxyState.camera, pxyState.drawPass);
        }
        pxyDrawBatch(drawMode, batch, frameBase, 0);
        if (drawMode == 0 && batch->packet->postDraw != 0) {
            batch->packet->postDraw(pxyState.camera, pxyState.drawPass);
        }
    }
    if (drawMode == 0) {
        pxyPlayEntryGroupFiltered(4, pxyState.camera);
    }
    lightFlags = 0;
    batchTable = &pxyState.batchTables[pxyState.drawPass];
    batch = pxyState.firstBatch;
    while (pxyState.firstBatch != 0) {
        if (!((pxyCameraEnabled[pxyState.camera] == 1 || pxyState.camera == batch->packet->camera)
              && batch->packet->cameraMask[pxyState.camera] != 0 && !(batch->packet->renderStatus & 0x10))
            || (drawMode == 4 && !(batch->packet->renderStatus & 0x20000) && !(batch->batchFlags & 0x20000))
            || (drawMode == 1 && !(batch->batchFlags & 0x4000000)) || (drawMode == 2 && !(batch->batchFlags & 0x2000000))) {
            if (batch->nextBatch < 0) {
                break;
            }
            batch = &batchTable->batches[batch->nextBatch];
            continue;
        }
        if (xglPacketUsedPercentBySize() > 85.0f || xglPacketUsedPercentByCursor() > 85.0f) {
            return;
        }
        if ((lightFlags & 1) && !(batch->packet->flags & 4)) {
            pxyPacketUploadGifTemplates(0);
            lightFlags &= ~1;
        }
        if (batch->packet->flags & 4) {
            pxyPacketUploadGifTemplates(1);
            lightFlags |= 1;
        }
        if (drawMode == 0 && batch->packet->preDraw != 0) {
            batch->packet->preDraw(pxyState.camera, pxyState.drawPass);
        }
        if (batch->packet->renderStatus & 0x80000) {
            u64 *queueWrite;
            u64 *queueStart;
            int queueIndex;

            pxyFrameClearAlphaMsb(batch->packet->frameMask, frameBase);
            nmlPacketGsInit();
            queueIndex = xglDirectQueueCount;
            queueWrite = (u64 *)&(*queueBuffer)[queueIndex];
            queueStart = queueWrite;
            GS_PUT(queueWrite, GS_FBA_1, 1);
            *queueCount = queueIndex + (((u32)queueWrite - (u32)queueStart) >> 4);
            nmlPacketAddGsFlush();
        }
        pxyDrawBatch(drawMode, batch, frameBase, 0);
        if (batch->packet->renderStatus & 0x80000) {
            int y;
            union { int rgba[4]; } color;

            color.rgba[0] = 0x80;
            color.rgba[1] = 0x80;
            color.rgba[2] = 0x80;
            color.rgba[3] = 0x80;
            {
                u64 *queueWrite;
                u64 *queueStart;
                int queueIndex;

                nmlPacketGsInit();
                queueIndex = xglDirectQueueCount;
                queueWrite = (u64 *)&(*queueBuffer)[queueIndex];
                queueStart = queueWrite;
                GS_PUT(queueWrite, GS_FBA_1, 0);
                *queueCount = queueIndex + (((u32)queueWrite - (u32)queueStart) >> 4);
                nmlPacketAddGsFlush();
            }
            for (y = 0; y < gRenderStateBlock.frame_height; y += SCREEN_HALF_H) {
                int pass;

                {
                    u64 *queueWrite;
                    u64 *queueStart;
                    int queueIndex;

                    nmlPacketGsInit();
                    queueIndex = xglDirectQueueCount;
                    queueWrite = (u64 *)&(*queueBuffer)[queueIndex];
                    queueStart = queueWrite;
                    GS_PUT(queueWrite, GS_FRAME_1, GS_SET_FRAME(gRenderStateBlock.texture_base, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
                    GS_PUT(queueWrite, GS_TEXFLUSH, 0);
                    GS_PUT(queueWrite, GS_ZBUF_1, GS_SET_ZBUF(gRenderStateBlock.zbuf_base, 1, 1));
                    GS_PUT(queueWrite, GS_CLAMP_1, 0);
                    GS_PUT(queueWrite, GS_RGBAQ, GS_SET_RGBAQ(0x80, 0x80, 0x80, 0, 0x3F800000));
                    GS_PUT(queueWrite, GS_TEST_1, GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 1));
                    GS_PUT(queueWrite, GS_TEX0_1, GS_SET_TEX0(frameBase << 5, 8, 0, 9, 9, 1, 0, 0, 0, 0, 0, 1));
                    GS_PUT(queueWrite, GS_TEX1_1, 0);
                    GS_PUT(queueWrite, GS_PRIM, GS_SET_PRIM(6, 0, 1, 0, 0, 0, 1, 0, 0));
                    GS_PUT(queueWrite, GS_UV, GS_SET_UV(0, (y << 4)));
                    GS_PUT(queueWrite, GS_XYZF2, GS_SET_XYZ(((0x800 - SCREEN_HALF_W) << 4), ((0x800 - SCREEN_HALF_H) << 4), 0));
                    GS_PUT(queueWrite, GS_UV, GS_SET_UV((gRenderStateBlock.frame_width << 4), ((SCREEN_HALF_H + y) << 4)));
                    GS_PUT(queueWrite, GS_XYZF2, GS_SET_XYZ(((gRenderStateBlock.frame_width - SCREEN_HALF_W + 0x7FF) << 4), (0x7FF << 4), 0));
                    GS_PUT(queueWrite, GS_RGBAQ, GS_SET_RGBAQ(color.rgba[0], color.rgba[1], color.rgba[2], color.rgba[3], 0x3F800000));
                    GS_PUT(queueWrite, GS_TEST_1, GS_SET_TEST(1, 5, 0x80, 0, 0, 0, 1, 1));
                    GS_PUT(queueWrite, GS_TEX1_1, GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0));
                    GS_PUT(queueWrite, GS_FBA_1, 1);
                    *queueCount = queueIndex + (((u32)queueWrite - (u32)queueStart) >> 4);
                    nmlPacketAddGsFlushWide();
                }
                for (pass = 0; pass < 1; pass++) {
                    BlurPassValues alphas = pxyBlurPassAlphaTable[0];
                    BlurPassValues shifts = gPxyBlurTexelShifts[0];
                    int alpha;
                    int shift;

                    alpha = alphas.value[pass];
                    shift = shifts.value[pass];
                    {
                        u64 *queueWrite;
                        u64 *queueStart;
                        int queueIndex;

                        nmlPacketGsInit();
                        queueIndex = xglDirectQueueCount;
                        queueWrite = (u64 *)&(*queueBuffer)[queueIndex];
                        queueStart = queueWrite;
                        GS_PUT(queueWrite, GS_ALPHA_1, GS_SET_ALPHA(0, 1, 2, 1, alpha));
                        GS_PUT(queueWrite, GS_PRIM, GS_SET_PRIM(6, 0, 1, 0, 1, 0, 1, 0, 0));
                        GS_PUT(queueWrite, GS_UV, GS_SET_UV(9, (y << 4) + 9));
                        GS_PUT(queueWrite, GS_XYZF2, GS_SET_XYZ(((shift - SCREEN_HALF_W + 0x800) << 4), ((0x800 - SCREEN_HALF_H) << 4), 0));
                        GS_PUT(queueWrite, GS_UV, GS_SET_UV(((gRenderStateBlock.frame_width - shift) << 4) + 9, ((SCREEN_HALF_H + y) << 4) + 9));
                        GS_PUT(queueWrite, GS_XYZF2, GS_SET_XYZ(((gRenderStateBlock.frame_width - SCREEN_HALF_W + 0x800) << 4), 0x8000, 0));
                        *queueCount = queueIndex + (((u32)queueWrite - (u32)queueStart) >> 4);
                        nmlPacketAddGsFlushWide();
                    }
                    {
                        u64 *queueWrite;
                        u64 *queueStart;
                        int queueIndex;

                        nmlPacketGsInit();
                        queueIndex = xglDirectQueueCount;
                        queueWrite = (u64 *)&(*queueBuffer)[queueIndex];
                        queueStart = queueWrite;
                        GS_PUT(queueWrite, GS_PRIM, GS_SET_PRIM(6, 0, 1, 0, 1, 0, 1, 0, 0));
                        GS_PUT(queueWrite, GS_UV, GS_SET_UV((shift << 4) + 9, (y << 4) + 9));
                        GS_PUT(queueWrite, GS_XYZF2, GS_SET_XYZ(((0x800 - SCREEN_HALF_W) << 4), ((0x800 - SCREEN_HALF_H) << 4), 0));
                        GS_PUT(queueWrite, GS_UV, GS_SET_UV((gRenderStateBlock.frame_width << 4) + 9, ((SCREEN_HALF_H + y) << 4) + 9));
                        GS_PUT(queueWrite, GS_XYZF2, GS_SET_XYZ(((gRenderStateBlock.frame_width - SCREEN_HALF_W - shift + 0x800) << 4), 0x8000, 0));
                        *queueCount = queueIndex + (((u32)queueWrite - (u32)queueStart) >> 4);
                        nmlPacketAddGsFlushWide();
                    }
                    {
                        u64 *queueWrite;
                        u64 *queueStart;
                        int queueIndex;

                        nmlPacketGsInit();
                        queueIndex = xglDirectQueueCount;
                        queueWrite = (u64 *)&(*queueBuffer)[queueIndex];
                        queueStart = queueWrite;
                        GS_PUT(queueWrite, GS_PRIM, GS_SET_PRIM(6, 0, 1, 0, 1, 0, 1, 0, 0));
                        GS_PUT(queueWrite, GS_UV, GS_SET_UV(8, ((shift + y) << 4) + 9));
                        GS_PUT(queueWrite, GS_XYZF2, GS_SET_XYZ(((0x800 - SCREEN_HALF_W) << 4), ((0x800 - SCREEN_HALF_H) << 4), 0));
                        GS_PUT(queueWrite, GS_UV, GS_SET_UV((gRenderStateBlock.frame_width << 4) + 8, ((SCREEN_HALF_H + y) << 4) + 9));
                        GS_PUT(queueWrite, GS_XYZF2, GS_SET_XYZ(((gRenderStateBlock.frame_width - SCREEN_HALF_W + 0x800) << 4), ((0x800 - shift) << 4), 0));
                        *queueCount = queueIndex + (((u32)queueWrite - (u32)queueStart) >> 4);
                        nmlPacketAddGsFlushWide();
                    }
                    {
                        u64 *queueWrite;
                        u64 *queueStart;
                        int queueIndex;

                        nmlPacketGsInit();
                        queueIndex = xglDirectQueueCount;
                        queueWrite = (u64 *)&(*queueBuffer)[queueIndex];
                        queueStart = queueWrite;
                        GS_PUT(queueWrite, GS_PRIM, GS_SET_PRIM(6, 0, 1, 0, 1, 0, 1, 0, 0));
                        GS_PUT(queueWrite, GS_UV, GS_SET_UV(8, (y << 4) + 9));
                        GS_PUT(queueWrite, GS_XYZF2, GS_SET_XYZ(((0x800 - SCREEN_HALF_W) << 4), ((shift - SCREEN_HALF_H + 0x800) << 4), 0));
                        GS_PUT(queueWrite, GS_UV, GS_SET_UV((gRenderStateBlock.frame_width << 4) + 8, ((SCREEN_HALF_H + y - shift) << 4) + 9));
                        GS_PUT(queueWrite, GS_XYZF2, GS_SET_XYZ(((gRenderStateBlock.frame_width - SCREEN_HALF_W + 0x800) << 4), 0x8000, 0));
                        *queueCount = queueIndex + (((u32)queueWrite - (u32)queueStart) >> 4);
                        nmlPacketAddGsFlushWide();
                    }
                }
                {
                    u64 *queueWrite;
                    u64 *queueStart;
                    int queueIndex;

                    nmlPacketGsInit();
                    queueIndex = xglDirectQueueCount;
                    queueWrite = (u64 *)&(*queueBuffer)[queueIndex];
                    queueStart = queueWrite;
                    GS_PUT(queueWrite, GS_FBA_1, 0);
                    GS_PUT(queueWrite, GS_RGBAQ, GS_SET_RGBAQ(0x80, 0x80, 0x80, 0x80, 0x3F800000));
                    GS_PUT(queueWrite, GS_TEST_1, GS_SET_TEST(1, 5, 0x80, 0, 0, 0, 1, 1));
                    GS_PUT(queueWrite, GS_TEX1_1, 0);
                    GS_PUT(queueWrite, GS_PRIM, GS_SET_PRIM(6, 0, 1, 0, 0, 0, 1, 0, 0));
                    GS_PUT(queueWrite, GS_UV, GS_SET_UV(0, (y << 4)));
                    GS_PUT(queueWrite, GS_XYZF2, GS_SET_XYZ(((0x800 - SCREEN_HALF_W) << 4), ((0x800 - SCREEN_HALF_H) << 4), 0));
                    GS_PUT(queueWrite, GS_UV, GS_SET_UV((gRenderStateBlock.frame_width << 4), ((SCREEN_HALF_H + y) << 4)));
                    GS_PUT(queueWrite, GS_XYZF2, GS_SET_XYZ(((gRenderStateBlock.frame_width - SCREEN_HALF_W + 0x7FF) << 4), (0x7FF << 4), 0));
                    *queueCount = queueIndex + (((u32)queueWrite - (u32)queueStart) >> 4);
                    nmlPacketAddGsFlushWide();
                }
                {
                    u64 *queueWrite;
                    u64 *queueStart;
                    int queueIndex;

                    nmlPacketGsInit();
                    queueIndex = xglDirectQueueCount;
                    queueWrite = (u64 *)&(*queueBuffer)[queueIndex];
                    queueStart = queueWrite;
                    GS_PUT(queueWrite, GS_FRAME_1, GS_SET_FRAME(frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
                    GS_PUT(queueWrite, GS_TEXFLUSH, 0);
                    GS_PUT(queueWrite, GS_RGBAQ, GS_SET_RGBAQ(0x80, 0x80, 0x80, 0x80, 0x3F800000));
                    GS_PUT(queueWrite, GS_TEX0_1, GS_SET_TEX0(gRenderStateBlock.texture_base << 5, 8, 0, 9, 9, 1, 0, 0, 0, 0, 0, 1));
                    GS_PUT(queueWrite, GS_TEST_1, GS_SET_TEST(1, 5, 0x80, 0, 1, 0, 1, 1));
                    GS_PUT(queueWrite, GS_TEX1_1, GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0));
                    GS_PUT(queueWrite, GS_PRIM, GS_SET_PRIM(6, 0, 1, 0, 0, 0, 1, 0, 0));
                    GS_PUT(queueWrite, GS_UV, GS_SET_UV(0, 0));
                    GS_PUT(queueWrite, GS_XYZF2, GS_SET_XYZ(((0x800 - SCREEN_HALF_W) << 4), ((y - SCREEN_HALF_H + 0x800) << 4), 0));
                    GS_PUT(queueWrite, GS_UV, GS_SET_UV((gRenderStateBlock.frame_width << 4), (SCREEN_HALF_H << 4)));
                    GS_PUT(queueWrite, GS_XYZF2, GS_SET_XYZ(((gRenderStateBlock.frame_width - SCREEN_HALF_W + 0x7FF) << 4), ((y + 0x7FF) << 4), 0));
                    GS_PUT(queueWrite, GS_TEST_1, GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 2));
                    *queueCount = queueIndex + (((u32)queueWrite - (u32)queueStart) >> 4);
                    nmlPacketAddGsFlushWide();
                }
            }
            nmlPacketClrTextureCache();
        }
        if (drawMode == 0 && batch->packet->postDraw != 0) {
            batch->packet->postDraw(pxyState.camera, pxyState.drawPass);
        }
        if (batch->nextBatch < 0) {
            break;
        }
        batch = &batchTable->batches[batch->nextBatch];
    }
    if (!(pxyState.drawFlags & 0x40)) {
        pxyPacketUploadGifTemplates(0);
    }
    {
        u64 *queueWrite;
        u64 *queueStart;
        int queueIndex;

        nmlPacketGsInit();
        queueIndex = xglDirectQueueCount;
        queueWrite = (u64 *)&(*queueBuffer)[queueIndex];
        queueStart = queueWrite;
        GS_PUT(queueWrite, GS_FRAME_1, GS_SET_FRAME(frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
        GS_PUT(queueWrite, GS_FRAME_2, GS_SET_FRAME(frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFF000000));
        *queueCount = queueIndex + (((u32)queueWrite - (u32)queueStart) >> 4);
        nmlPacketAddGsFlush();
    }
    if (drawMode == 0) {
        pxyPlayEntryGroupFiltered(0, pxyState.camera);
    }
    pxyState.drawPass = 1;
    pxyPacketSetSecondPass(pxyState.drawPass);
    batch = pxyState.firstBatch;
    lightFlags = 0;
    batchTable = &pxyState.batchTables[0];
    while (pxyState.firstBatch != 0) {
        if (!((pxyCameraEnabled[pxyState.camera] == 1 || pxyState.camera == batch->packet->camera)
              && batch->packet->cameraMask[pxyState.camera] != 0 && (batch->packet->renderStatus & 0x40000)
              && !(batch->packet->renderStatus & 0x10) && !(batch->packet->flags & 1))
            || (drawMode == 4 && !(batch->packet->renderStatus & 0x20000) && !(batch->batchFlags & 0x20000))
            || (drawMode == 1 && !(batch->batchFlags & 0x4000000)) || (drawMode == 2 && !(batch->batchFlags & 0x2000000))) {
            if (batch->nextBatch < 0) {
                break;
            }
            batch = &batchTable->batches[batch->nextBatch];
            continue;
        }
        if ((lightFlags & 1) && !(batch->packet->flags & 4)) {
            pxyPacketUploadGifTemplates(0);
            lightFlags &= ~1;
        }
        if (batch->packet->flags & 4) {
            pxyPacketUploadGifTemplates(1);
            lightFlags |= 1;
        }
        if (xglPacketUsedPercentBySize() > 85.0f || xglPacketUsedPercentByCursor() > 85.0f) {
            return;
        }
        if (drawMode == 0 || drawMode == 2 || drawMode == 4) {
            pxyDrawZwriteParts(batch->translucent, frameBase);
        }
        if (drawMode == 0 || drawMode == 2 || drawMode == 4) {
            pxyDrawScreenSampledParts(batch->translucent, frameBase);
        }
        pxyDrawBatch(drawMode, batch->translucent, frameBase, 0);
        if (drawMode == 0 || drawMode == 2 || drawMode == 4) {
            pxyState.drawPass = 0;
            pxyPacketSetSecondPass(pxyState.drawPass);
            pxyDrawFrameMaskParts(batch, frameBase);
            pxyState.drawPass = 1;
            pxyPacketSetSecondPass(pxyState.drawPass);
        }
        if (batch->nextBatch < 0) {
            break;
        }
        batch = &batchTable->batches[batch->nextBatch];
    }
    if (!(pxyState.drawFlags & 0x40)) {
        pxyPacketUploadGifTemplates(0);
    }
    if ((pxyState.drawFlags & 0x100000) && drawMode == 0) {
        if (xglPacketUsedPercentBySize() > 85.0f || xglPacketUsedPercentByCursor() > 85.0f) {
            return;
        }
        pxyDrawShadowPass(frameBase);
        pxyDrawCircleShadows(frameBase);
        pxyDrawMode3Pass(frameBase);
    }
    for (i = 0; i < pxyState.overlayBatchCount; i++) {
        batch = pxyState.overlayBatches[i];
        if (!((pxyCameraEnabled[pxyState.camera] == 1 || pxyState.camera == batch->packet->camera)
              && batch->packet->cameraMask[pxyState.camera] != 0)
            || (drawMode == 4 && !(batch->packet->renderStatus & 0x20000) && !(batch->batchFlags & 0x20000))
            || (drawMode == 1 && !(batch->batchFlags & 0x4000000)) || (drawMode == 2 && !(batch->batchFlags & 0x2000000))) {
            continue;
        }
        if (xglPacketUsedPercentBySize() > 85.0f || xglPacketUsedPercentByCursor() > 85.0f) {
            return;
        }
        if (drawMode == 0 || drawMode == 2 || drawMode == 4) {
            pxyDrawZwriteParts(batch->translucent, frameBase);
        }
        pxyState.drawPass = 0;
        pxyPacketSetSecondPass(pxyState.drawPass);
        if (drawMode == 0 || drawMode == 4) {
            pxyDrawScreenSampledParts(batch->translucent, frameBase);
        }
        pxyState.drawPass = 1;
        pxyPacketSetSecondPass(pxyState.drawPass);
        pxyDrawBatch(drawMode, batch->translucent, frameBase, 0);
    }
    pxyState.drawPass = 0;
    pxyPacketSetSecondPass(pxyState.drawPass);
    for (i = 0; i < pxyState.overlayBatchCount; i++) {
        batch = pxyState.overlayBatches[i];
        if (!((pxyCameraEnabled[pxyState.camera] == 1 || pxyState.camera == batch->packet->camera)
              && batch->packet->cameraMask[pxyState.camera] != 0)
            || (drawMode == 4 && !(batch->packet->renderStatus & 0x20000) && !(batch->batchFlags & 0x20000))
            || (drawMode == 1 && !(batch->batchFlags & 0x4000000)) || (drawMode == 2 && !(batch->batchFlags & 0x2000000))) {
            continue;
        }
        if (xglPacketUsedPercentBySize() > 85.0f || xglPacketUsedPercentByCursor() > 85.0f) {
            return;
        }
        pxyDrawBatchPass(drawMode, batch, frameBase, 0);
    }
    pxyState.drawPass = 1;
    pxyPacketSetSecondPass(pxyState.drawPass);
    for (i = 0; i < pxyState.overlayBatchCount; i++) {
        batch = pxyState.overlayBatches[i];
        if (!((pxyCameraEnabled[pxyState.camera] == 1 || pxyState.camera == batch->packet->camera)
              && batch->packet->cameraMask[pxyState.camera] != 0)
            || (drawMode == 4 && !(batch->packet->renderStatus & 0x20000) && !(batch->batchFlags & 0x20000))
            || (drawMode == 1 && !(batch->batchFlags & 0x4000000)) || (drawMode == 2 && !(batch->batchFlags & 0x2000000))) {
            continue;
        }
        if (xglPacketUsedPercentBySize() > 85.0f || xglPacketUsedPercentByCursor() > 85.0f) {
            return;
        }
        if (drawMode == 0 || drawMode == 2 || drawMode == 4) {
            pxyDrawZwriteParts(batch->translucent, frameBase);
        }
        if (drawMode == 0 || drawMode == 4) {
            pxyDrawScreenSampledParts(batch->translucent, frameBase);
        }
        pxyDrawBatchPass(drawMode, batch->translucent, frameBase, 0);
    }
    if (!(pxyState.drawFlags & 0x100000) && drawMode == 0) {
        if (xglPacketUsedPercentBySize() > 85.0f || xglPacketUsedPercentByCursor() > 85.0f) {
            return;
        }
        pxyDrawShadowPass(frameBase);
        pxyDrawCircleShadows(frameBase);
        pxyDrawMode3Pass(frameBase);
    }
    lightFlags = 0;
    batchTable = &pxyState.batchTables[0];
    batch = pxyState.firstBatch;
    while (pxyState.firstBatch != 0) {
        if (!((pxyCameraEnabled[pxyState.camera] == 1 || pxyState.camera == batch->packet->camera)
              && batch->packet->cameraMask[pxyState.camera] != 0 && !(batch->packet->renderStatus & 0x40000)
              && !(batch->packet->renderStatus & 0x10) && !(batch->packet->flags & 1))
            || (drawMode == 4 && !(batch->packet->renderStatus & 0x20000) && !(batch->batchFlags & 0x20000))
            || (drawMode == 1 && !(batch->batchFlags & 0x4000000)) || (drawMode == 2 && !(batch->batchFlags & 0x2000000))) {
            if (batch->nextBatch < 0) {
                break;
            }
            batch = &batchTable->batches[batch->nextBatch];
            continue;
        }
        if (xglPacketUsedPercentBySize() > 85.0f || xglPacketUsedPercentByCursor() > 85.0f) {
            return;
        }
        if ((lightFlags & 1) && !(batch->packet->flags & 4)) {
            pxyPacketUploadGifTemplates(0);
            lightFlags &= ~1;
        }
        if (batch->packet->flags & 4) {
            pxyPacketUploadGifTemplates(1);
            lightFlags |= 1;
        }
        if (drawMode == 0 || drawMode == 2 || drawMode == 4) {
            pxyDrawZwriteParts(batch->translucent, frameBase);
        }
        if (drawMode == 0 || drawMode == 2 || drawMode == 4) {
            pxyDrawScreenSampledParts(batch->translucent, frameBase);
        }
        pxyDrawBatch(drawMode, batch->translucent, frameBase, 0);
        if (drawMode == 0 || drawMode == 2 || drawMode == 4) {
            pxyState.drawPass = 0;
            pxyPacketSetSecondPass(pxyState.drawPass);
            pxyDrawFrameMaskParts(batch, frameBase);
            pxyState.drawPass = 1;
            pxyPacketSetSecondPass(pxyState.drawPass);
        }
        if (batch->nextBatch < 0) {
            break;
        }
        batch = &batchTable->batches[batch->nextBatch];
    }
    if (!(pxyState.drawFlags & 0x40)) {
        pxyPacketUploadGifTemplates(0);
    }
    {
        u64 *queueWrite;
        u64 *queueStart;
        int queueIndex;

        nmlPacketGsInit();
        queueIndex = xglDirectQueueCount;
        queueWrite = (u64 *)&(*queueBuffer)[queueIndex];
        queueStart = queueWrite;
        GS_PUT(queueWrite, GS_FRAME_1, GS_SET_FRAME(frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
        GS_PUT(queueWrite, GS_FRAME_2, GS_SET_FRAME(frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFF000000));
        *queueCount = queueIndex + (((u32)queueWrite - (u32)queueStart) >> 4);
        nmlPacketAddGsFlush();
    }
    if (drawMode == 0) {
        if (xglPacketUsedPercentBySize() > 85.0f || xglPacketUsedPercentByCursor() > 85.0f) {
            return;
        }
        pxyPlayEntryGroupFiltered(1, pxyState.camera);
    }
}

/* Draws the separate batches (pxyFlush draws them alone when the pxy flag 0x100 is set): the opaque pass, then the
 * translucent one with its z-write and screen-sampled parts (X2 pxyDrawSeparateBatches). */
void pxyDrawSeparateBatches(int drawMode, u32 frameBase)
{
    int i;
    PxyBatch *batch = 0;

    nmlPacketClrModelCache();
    nmlPacketClrMatrixCache();
    pxyState.drawPass = 0;
    pxyPacketSetSecondPass(pxyState.drawPass);
    for (i = 0; i < pxyState.separateBatchCount; i++) {
        batch = pxyState.separateBatches[i];
        if (!((pxyCameraEnabled[pxyState.camera] == 1 || pxyState.camera == batch->packet->camera)
              && batch->packet->cameraMask[pxyState.camera] != 0)) {
            continue;
        }
        if (xglPacketUsedPercentBySize() > 85.0f) {
            return;
        }
        if (xglPacketUsedPercentByCursor() > 85.0f) {
            return;
        }
        pxyDrawBatch(drawMode, batch, frameBase, 0);
    }
    nmlPacketGsInit();
    {
        u64 *cursor;
        u64 *start;
        int queueIndex;

        queueIndex = xglDirectQueueCount;
        cursor = (u64 *) &xglDirectQueueBuffer[queueIndex];
        start = cursor;
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFF000000));
        xglDirectQueueCount = queueIndex + (((u32) cursor - (u32) start) >> 4);
    }
    nmlPacketAddGsFlush();
    pxyState.drawPass = 1;
    pxyPacketSetSecondPass(pxyState.drawPass);
    for (i = 0; i < pxyState.separateBatchCount; i++) {
        batch = pxyState.separateBatches[i];
        if (!((pxyCameraEnabled[pxyState.camera] == 1 || pxyState.camera == batch->packet->camera)
              && batch->packet->cameraMask[pxyState.camera] != 0)) {
            continue;
        }
        if (xglPacketUsedPercentBySize() > 85.0f) {
            return;
        }
        if (xglPacketUsedPercentByCursor() > 85.0f) {
            return;
        }
        pxyDrawZwriteParts(batch->translucent, frameBase);
        pxyDrawScreenSampledParts(batch->translucent, frameBase);
        pxyDrawBatch(drawMode, batch->translucent, frameBase, 0);
    }
    nmlPacketGsInit();
    {
        u64 *cursor;
        u64 *start;
        int queueIndex;

        queueIndex = xglDirectQueueCount;
        cursor = (u64 *) &xglDirectQueueBuffer[queueIndex];
        start = cursor;
        GS_PUT(cursor, GS_FRAME_1, GS_SET_FRAME(frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0));
        GS_PUT(cursor, GS_FRAME_2, GS_SET_FRAME(frameBase, gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0xFF000000));
        xglDirectQueueCount = queueIndex + (((u32) cursor - (u32) start) >> 4);
    }
    nmlPacketAddGsFlush();
}

void pxyPacketQueueFullScissor(void);
void pxyPacketQueueFrameClear(u32 frameBase, u32 flags);
void pxyPacketQueueTextureQuad(u32 texBase, Vector4 *srcRect, u32 frameBase, Vector4 *dstRect);
void pxyPacketCacheCamera(s32 cameraArg);
void xglPacketModeReset(void);
void xglPacketInitVuState(void);
void pxyPacketQueueDefaultDrawState(void);
void pxyPacketEnterPlainMode(void);

/* Draws one camera's frame: the screen clears and the batches of the pxy flags, the draw callbacks and the alpha
 * pass. */
/* Draws the queued model batches of the active camera: the pass order follows gPxyModelRenderStateStorage.drawFlags, with the
 * draw callbacks and the batch lists of both passes. */
void pxyRenderModelBatches(void) {
    int i;

    gPxyModelRenderStateStorage.activeCamera =
        xglStudioSelectGetActiveCamera(gPxyModelRenderStateStorage.camera);
    gPxyModelRenderStateStorage.alphaCorrectionFlag = 0;
    pxyPacketCacheCamera(gPxyModelRenderStateStorage.camera);
    nmlPacketClrTextureCache();
    nmlPacketClrModelCache();
    xglPacketModeReset();
    nmlPacketClrMatrixCache();
    if (gPxyModelRenderStateStorage.activeCamera == 0) {
        return;
    }
    if (pxyCameraEnabled[gPxyModelRenderStateStorage.camera] == 0) {
        return;
    }
    pxyPacketEnterPlainMode();
    pxyPacketQueueDefaultDrawState();
    if (!(gPxyModelRenderStateStorage.drawFlags & 0x100)) {
        if (gPxyModelRenderStateStorage.drawFlags & 1) {
            XglRenderStateBlock *renderState = &gRenderStateBlock;
            /* Rectangle (0, 0, half frame width, half frame height). */
            DoublewordVector4 clipRect = {{0.0f, 0.0f, (float) (renderState->frame_width / 2),
                                       (float) (renderState->frame_height / 2)}};

            pxyPacketQueueCameraScissor();
            xglPacketInitVuState();
            pxyPacketQueueFrameClear(renderState->work_buffer_base, 3);
            if (!(gPxyModelRenderStateStorage.drawFlags & 0x4000)) {
                pxyDrawBatches(1, renderState->work_buffer_base);
                pxyPacketQueueTextureQuad(renderState->work_buffer_base,
                              &gPxyModelRenderStateStorage.activeCamera->screen.window,
                              renderState->display_buffer_base, &clipRect.vector);
                pxyPacketQueueTextureQuad(renderState->display_buffer_base, &clipRect, renderState->work_buffer_base,
                              &clipRect.vector);
            }
            pxyPacketQueueFullScissor();
        }
        if (gPxyModelRenderStateStorage.drawFlags & 0x8000) {
            pxyPacketQueueCameraScissor();
            xglPacketInitVuState();
            if (gPxyModelRenderStateStorage.camera != 0 || (gPxyModelRenderStateStorage.drawFlags & 1)) {
                pxyPacketQueueFrameClear(gRenderStateBlock.display_buffer_base, 3);
            }
            if (!(gPxyModelRenderStateStorage.drawFlags & 0x4000)) {
                pxyDrawBatches(4, gRenderStateBlock.display_buffer_base);
            }
            if (gPxyModelRenderStateStorage.drawCallback != 0) {
                ((void (*)(int)) gPxyModelRenderStateStorage.drawCallback)(
                    gPxyModelRenderStateStorage.camera);
            }
            pxyPacketQueueFullScissor();
        }
        pxyPacketQueueCameraScissor();
        xglPacketInitVuState();
        if (!(gPxyModelRenderStateStorage.drawFlags & 0x8000)) {
            if (!(gPxyModelRenderStateStorage.drawFlags & 0x800000)) {
                pxyPacketQueueFrameClear(gRenderStateBlock.display_buffer_base, 11);
            }
        }
        pxyDrawBatches(0, gRenderStateBlock.display_buffer_base);
        for (i = 0; i < 16; i++) {
            if (gPxyModelRenderStateStorage.drawCallbacks[i] != 0) {
                gPxyModelRenderStateStorage.drawCallbacks[i](gPxyModelRenderStateStorage.camera);
            }
        }
        if (!(gPxyModelRenderStateStorage.drawFlags & 0x8000)) {
            if (gPxyModelRenderStateStorage.drawCallback != 0) {
                ((void (*)(int)) gPxyModelRenderStateStorage.drawCallback)(
                    gPxyModelRenderStateStorage.camera);
            }
        }
        pxyPacketQueueFullScissor();
        if (gPxyModelRenderStateStorage.drawFlags & 0x4000) {
            pxyPacketQueueFrameClear(gRenderStateBlock.display_buffer_base, 2);
        }
        if (gPxyModelRenderStateStorage.drawFlags & 4) {
            if (gPxyModelRenderStateStorage.drawFlags & 0x2000) {
                pxyPacketQueueCameraScissor();
                xglPacketInitVuState();
                pxyFrameClearAlphaMsb(0, gRenderStateBlock.display_buffer_base);
                gPxyModelRenderStateStorage.alphaCorrectionFlag = 1;
                pxyDrawBatches(2, gRenderStateBlock.display_buffer_base);
                pxyPacketQueueFullScissor();
                gPxyModelRenderStateStorage.alphaCorrectionFlag = 0;
            } else {
                pxyPacketQueueCameraScissor();
                xglPacketInitVuState();
                pxyPacketQueueFrameClear(gRenderStateBlock.work_buffer_base, 7);
                if (!(gPxyModelRenderStateStorage.drawFlags & 0x200)) {
                    pxyDrawBatches(2, gRenderStateBlock.work_buffer_base);
                }
                pxyPacketQueueFullScissor();
            }
            pxyPacketQueueDefaultDrawState();
        }
    } else {
        pxyPacketQueueCameraScissor();
        xglPacketInitVuState();
        pxyDrawSeparateBatches(3, gRenderStateBlock.display_buffer_base);
        pxyPacketQueueFullScissor();
    }
}

/* Profile draw flag of the pxy module (X2 pxyProfileDrawFlag). */
extern s32 pxyProfileDrawFlag;
void pxyPacketResetCount(void);
void pxyPacketSetUploadVector(Vector4 *color);
void pxySetBlackFogFlag(s32 value);
void pxyPacketStepRotation(int enabled);
void pxyPacketSetModeFlagThree(s32 modeThreeEnabled);
void pxyPacketSetModeFlagFour(s32 modeFourEnabled);
void pxyPacketSetRotationPaused(s32 pendingValue);
void xglCullingIdleHook(void);
/* Draws one camera's frame: the screen clears and the batches of the pxy flags, the draw callbacks and the alpha * pass. */ void pxyRenderModelBatches(void);
void xglLightColorScaleInvalidate(void);
s32 pxyPacketGetCount(void);
void pxyPacketEnablePending(void);

/* Entry groups the flush sends before and after the cameras' batches. */
#define PXY_ENTRY_GROUP_BEFORE_CAMERAS 3
#define PXY_ENTRY_GROUP_AFTER_CAMERAS 2

/* Flushes the frame's models: the packet state from the pxy flags, the entry groups, every camera's batches, the
 * profile and the usage statistics. */
void pxyFlush(void)
{
    pxyProfileBegin(gPxyFlushText);
    pxyPacketResetCount();
    pxyPacketEnterPlainMode();
    pxyPacketSetUploadVector(&pxyGlobalColor);
    pxySetBlackFogFlag(pxyState.drawFlags & 0x80);
    pxyPacketStepRotation(pxyState.drawFlags & 0x40);
    pxyPacketSetModeFlagThree(pxyState.drawFlags & 0x10);
    pxyPacketSetModeFlagFour(pxyState.drawFlags & 0x80000);
    pxyPacketSetRotationPaused(pxyState.paused);
    if (gPxyLightDirtyFlag != 0) {
        xglCullingIdleHook();
        gPxyLightDirtyFlag = 0;
    }
    pxyPacketQueueDefaultDrawState();
    pxyPlayEntryGroup(PXY_ENTRY_GROUP_BEFORE_CAMERAS);
    if (pxyState.batchedModelCount != 0 || pxyState.entryCount != 0 || pxyState.drawCallbackCount != 0) {
        for (pxyState.camera = 0; pxyState.camera < 4; pxyState.camera++) {
            pxyRenderModelBatches();
        }
    }
    pxyPlayEntryGroup(PXY_ENTRY_GROUP_AFTER_CAMERAS);
    xglLightColorScaleInvalidate();
    pxyProfileEnd(gPxyFlushText);
    if (pxyProfileDrawFlag != 0) {
        pxyProfileDrawEntries();
    }
    pxyProfileClearEntries();
    pxyState.flushSubmitCount = pxyPacketGetCount();
    pxyState.packetFillPercent = xglPacketUsedPercentBySize();
    pxyState.packetBufferPercent = xglPacketUsedPercentByCursor();
    pxyState.flushDoneFlag = 1;
    pxyState.opaqueEntryUsagePercent = ((float) pxyState.opaqueEntryCursor / PXY_OPAQUE_ENTRY_END) * 100.0f;
    pxyState.translucentEntryUsagePercent =
        ((float) (pxyState.translucentEntryCursor - PXY_OPAQUE_ENTRY_END)
         / (PXY_TRANSLUCENT_ENTRY_END - PXY_OPAQUE_ENTRY_END)) * 100.0f;
    pxyPacketEnablePending();
}

/* When the dirty flag is set, sets draw flag 0x100, flushes (pxyFlush) and clears the flag. */
void pxyStateConsumeDirty(void) {
    if (gPxyDirtyFlag != 0) {
        gPxyModelRenderStateStorage.drawFlags |= 0x100;
        pxyFlush();
        gPxyDirtyFlag = 0;
    }
}

void pxyFinishInit();
void pxyInitPacketSlots();
void pxyClearEntryTable(void);

/* Re-initialises the module: packet slots, globals, entry table, then pxyFinishInit. */
void pxyInitModuleState(void) {
    pxyInitPacketSlots();
    pxyInitGlobals();
    pxyClearEntryTable();
    pxyFinishInit();
}

void xglPacketAddVifFlushIrq(void);

/* Adds a VIF flush interrupt to the current packet. */
void pxyVif1EmptyPacketStart(void) {
    xglPacketAddVifFlushIrq();
}

/* Adds a VIF flush interrupt to the current packet (restart). */
void pxyVif1EmptyPacketRestart(void) {
    xglPacketAddVifFlushIrq();
}

extern s32 gPxyFlushSubmitCount[];

/* Returns the int work word gPxyFlushSubmitCount. */
s32 pxyStatFlushSubmitCountGet(void) {
    return gPxyFlushSubmitCount[0];
}

extern f32 gPxyPacketFillPercent[];

/* Returns the float work word gPxyPacketFillPercent. */
f32 pxyStatPacketFillPercentGet(void) {
    return gPxyPacketFillPercent[0];
}

extern f32 gPxyPacketBufferPercent[];

/* Returns the float work word gPxyPacketBufferPercent. */
f32 pxyStatPacketBufferPercentGet(void) {
    return gPxyPacketBufferPercent[0];
}

extern f32 gPxyOpaqueEntryUsagePercent[];

/* Returns the float work word gPxyOpaqueEntryUsagePercent. */
f32 pxyStatOpaqueEntryUsagePercentGet(void) {
    return gPxyOpaqueEntryUsagePercent[0];
}

extern f32 gPxyTranslucentEntryUsagePercent[];

/* Returns the float work word gPxyTranslucentEntryUsagePercent. */
f32 pxyStatTranslucentEntryUsagePercentGet(void) {
    return gPxyTranslucentEntryUsagePercent[0];
}

/* Requests a frame copy (frameCopyRequest = 1). */
void pxyStatFrameCopyRequestSet(void) {
    pxyState.frameCopyRequest = 1;
}

void pxyFrameCopyCallback(XglPacket *packet);
void sceVif1PkOpenDirectHLCode(XglPacket *packet, unsigned int count);
void sceVif1PkAddDirectDataN(XglPacket *packet, const void *data, unsigned int qwc);
void sceVif1PkCloseDirectHLCode(XglPacket *packet);

#define GIF_TAG_AD_EOP_NO_LOOPS 0x1000000000008000ULL
#define FRAME_COPY_BUFFER_WIDTH 8

/* frameCopyCallback: when a frame copy was requested, sends the GS a local-to-local transfer of the displayed frame
 * (page unk_18) into the display buffer, then clears the request. The pairs are written through the direct queue
 * entry union, which the original's aliasing (scheduling) requires. */
void pxyFrameCopyCallback(XglPacket *packet) {
    XglDirectQueueEntry pairs[7];
    int count;

    if (gPxyModelRenderStateStorage.frameCopyRequest != 0) {
        count = 0;
        pairs[count].registerValue = GIF_TAG_AD_EOP_NO_LOOPS;
        pairs[count++].registerAddress = GIF_AD;
        pairs[count].registerValue = 0;
        pairs[count++].registerAddress = GS_TEXFLUSH;
        pairs[count].registerValue =
            GS_SET_BITBLTBUF(gRenderStateBlock.flip_base << 5, FRAME_COPY_BUFFER_WIDTH, gRenderStateBlock.psm,
                             gRenderStateBlock.display_buffer_base << 5, FRAME_COPY_BUFFER_WIDTH, gRenderStateBlock.psm);
        pairs[count++].registerAddress = GS_BITBLTBUF;
        pairs[count].registerValue = 0;
        pairs[count++].registerAddress = GS_TRXPOS;
        pairs[count].registerValue = GS_SET_TRXREG(gRenderStateBlock.frame_width, gRenderStateBlock.frame_height);
        pairs[count++].registerAddress = GS_TRXREG;
        pairs[count].registerValue = GS_TRXDIR_LOCAL_TO_LOCAL;
        pairs[count++].registerAddress = GS_TRXDIR;
        /* NLOOP: every pair after the tag itself. */
        pairs[0].registerValue += count - 1;
        sceVif1PkCnt(packet, 0);
        sceVif1PkOpenDirectHLCode(packet, 0);
        sceVif1PkAddDirectDataN(packet, pairs, count);
        sceVif1PkCloseDirectHLCode(packet);
    }
    gPxyModelRenderStateStorage.frameCopyRequest = 0;
}

/* Plays entry group 5 (pxyPlayEntryGroup). */
void pxyPlayEntryGroupFive(XglPacket *packet) {
    pxyPlayEntryGroup(5);
}

/* Init the pxy module: the reset helpers, then its two final packet callbacks (frame copy, entry group 5). */
void nmlModelConstruct(void)
{
    pxyProfileDrawFlag = 0;
    pxyClearPacketSlots();
    pxyInitModelCounters();
    pxyInitTables();
    pxyResetBatchTables();
    CONSTRUCT_CIRCLR_SHADOW();
    pxyState.frameCopyRequest = 0;
    gRenderStateBlock.finalPacketCallbacks[RENDER_CALLBACK_PXY_FRAME_COPY] = pxyFrameCopyCallback;
    gRenderStateBlock.finalPacketCallbacks[RENDER_CALLBACK_PXY_ENTRY_GROUP] = pxyPlayEntryGroupFive;
}

/* ---- data of this TU (scaffold items recovered in C) ---- */
int gPxyFadeRampIndexTable[32] = {
    0, 1, 2, 3, 4, 5, 6, 7,
    16, 17, 18, 19, 20, 21, 22, 23,
    8, 9, 10, 11, 12, 13, 14, 15,
    24, 25, 26, 27, 28, 29, 30, 31
};

int pxyCameraEnabled[4] = { 0 };

Vector4 pxyGlobalColor = { 0 };

s32 pxyProfileDrawFlag = 0;

s32 gPxyDirtyFlag = 0;

int pxyShadowTexturesReady = 0;

/* .bss: the render state (its inner labels are fields), then the shadow texture, its CLUT and the fade ramp table. */
PxyModelRenderState gPxyModelRenderStateStorage;
PxyCircleShadowTexture pxyCircleShadowTexture;
PxyUploadHeader pxyCircleShadowClut;
int gPxyFadeRampTable[1024];
