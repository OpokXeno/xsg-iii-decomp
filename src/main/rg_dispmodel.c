#include "common.h"

#include "shared.h"
#include "vu0_macro.h"
#include "main/xenoActor.h"
#include "main/rg_dispmodel.h"
extern float gEffectScaleConstant[];
extern const AlignedVector4 MMathUnitVector;
void sefRequestInitPlaced(void *effectObject);
void sefSpawnEffectFromRequest(void *request);

typedef int s32;

typedef struct RgEffectRequest {
    unsigned char unmodeled_00[0x2c];
    s32 effectId; /* +0x2c */
    unsigned char unmodeled_30[0x40 - 0x30];
    AlignedVector4 position; /* +0x40 */
    AlignedVector4 zeroVector; /* +0x50 */
    AlignedVector4 scale; /* +0x60 */
    unsigned char unmodeled_70[0x80 - 0x70];
} RgEffectRequest;

/* Copies one 16-byte vector through $8 with lq/sq: the quadword copy of the matrix and slot code. */
static inline void RgCopyQuadword(AlignedVector4 *storedVector, const AlignedVector4 *loadedVector) {
    __asm__ __volatile__("lq $8, 0(%1)\n"
                         "sq $8, 0(%0)\n"
                         :
                         : "r"(storedVector), "r"(loadedVector)
                         : "$8");
}

/* Stores the float splatted to x, y and z (vf0 supplies w): the scalar-to-vector form used for scales. */
static inline void RgVu0SplatScalarXyz(AlignedVector4 *splatTarget, float splatScalar) {
    __asm__ __volatile__("mfc1 $8, %1\n"
                         "qmtc2 $8, vf1\n"
                         "vaddx.xyz vf2, vf0, vf1x\n"
                         "vmove.w vf2, vf0\n"
                         "sqc2 vf2, 0(%0)\n"
                         :
                         : "r"(splatTarget), "f"(splatScalar)
                         : "$8");
}

/* Starts an effect at the position (unit vector when null) with the scale constant gEffectScaleConstant[0]; returns through sefSpawnEffectFromRequest. */
void mapUnitEffectSpawn(s32 effectId, AlignedVector4 *spawnPosition) {
    RgEffectRequest effectRequest;
    const AlignedVector4 *effectPosition;

    sefRequestInitPlaced(&effectRequest);
    effectRequest.effectId = effectId;
    effectPosition = spawnPosition;
    if (effectPosition == 0) {
        effectPosition = &MMathUnitVector;
    }
    RgCopyQuadword(&effectRequest.position, effectPosition);
    RgVu0SplatScalarXyz(&effectRequest.scale, gEffectScaleConstant[0]);
    sefSpawnEffectFromRequest(&effectRequest);
}

typedef unsigned char u8;


extern RgDispModel gMapUnitTable[RG_DISPMODEL_SLOT_COUNT];

void *memset(void *clearedVector, int value, unsigned int size);
/* Scaffold data of rg_dispmodel, named by its splat label (no config/symbols name exists). */
static int gMapUnitCount;

/* Empties the unit table: sets the unit count gMapUnitCount to 0 and clears all 255 slots (called when the field starts and when a scene is set up or left, so units never survive a change of place). */
void mapUnitTableClear(void)
{
    gMapUnitCount = 0;
    memset(gMapUnitTable, 0, sizeof(gMapUnitTable));
}

/* Copies one vector through the scratch register $8 with lq/sq. */
static inline void rgCopyT0(AlignedVector4 *storedVector, AlignedVector4 *loadedVector) {
    __asm__ __volatile__("lq $8,0(%1)\n sq $8,0(%0)" : : "r"(storedVector), "r"(loadedVector) : "$8", "memory");
}

/* Same copy as rgCopyT0, with the source lanes also listed as memory inputs so the sq stays ordered after the reads. */
static inline void rgCopyWithMemInputs(AlignedVector4 *storedVector, AlignedVector4 *loadedVector) {
    __asm__ __volatile__("lq $8,0(%1)\n sq $8,0(%0)"
                         :
                         : "r"(storedVector), "r"(loadedVector), "m"(loadedVector->x), "m"(loadedVector->y), "m"(loadedVector->z), "m"(loadedVector->w)
                         : "$8", "memory");
}

/* Latches the previous-frame copies of every live unit (state, position, rotation, scale) and clears the per-frame flags (updated this frame, in the examine list, chosen target, chosen talk target). */
void RgDispModelLatchPrevious() {
    RgDispModel *model;
    s32 modelIndex;
    model = gMapUnitTable;
    for (modelIndex = 0; modelIndex < RG_DISPMODEL_SLOT_COUNT; modelIndex++, model++) {
        s32 modelFlags = model->modelFlags;
        if (modelFlags & 1) {
            model->previousModelFlags = modelFlags;
            model->previousStateBits = model->stateBits;
            rgCopyT0(&model->prevPosition, &model->position);
            rgCopyT0(&model->prevRotation, &model->rotation);
            rgCopyWithMemInputs(&model->prevScale, &model->scale);
            model->modelFlags = modelFlags & 0xf4fffffd;
        }
    }
}

void sefEffectHandleRelease(s32 handle);

/* Kept apart from XenoActor: the enum-typed draw flags decide the emitted order of the blink update. */
enum BlinkDrawFlags {
    BLINK_DRAW_FLAGS_NONE = 0,
    BLINK_DRAW_FLAGS_WIDTH = 0x7fffffff /* only forces an int-wide enum */
};

/* The actor fields the blink countdown of mapUnitEffectsPass touches. */
typedef struct BlinkActorView {
    unsigned char unmodeled_00[0x90];
    enum BlinkDrawFlags drawFlags; /* +0x90 */
    f32 alpha;                     /* +0x94 */
} BlinkActorView;

typedef struct RgDispLoopBlock {
    unsigned char unmodeled_000[0x16C];
    f32 scale16C; /* +0x16C */
} RgDispLoopBlock;

extern RgDispLoopBlock gGameLoopRuntimeStorage;
s32 mapUnitTopPointGet(AlignedVector4 *out, RgDispModel *model);
void sefHandleSetPosition(s32 effectHandle, AlignedVector4 *offset);

void RgDispModelRelease(RgDispModel *model);

/* Copies one vector through $8 with lq/sq; the four lanes are listed as memory outputs. */
static inline void RgDispCopyVector(AlignedVector4 *storedVector, AlignedVector4 *loadedVector) {
    __asm__ __volatile__("lq $8,0(%5)\n sq $8,0(%4)"
                         : "=m"(storedVector->x), "=m"(storedVector->y), "=m"(storedVector->z), "=m"(storedVector->w)
                         : "r"(storedVector), "r"(loadedVector)
                         : "$8");
}

/* Stores the VU0 constant vf0 (zero on xyz) into the vector; the lanes are listed as memory outputs. */
static inline void RgDispZeroVector(AlignedVector4 *clearedVector) {
    __asm__ __volatile__("sqc2 $vf0, 0(%4)"
                         : "=m"(clearedVector->x), "=m"(clearedVector->y), "=m"(clearedVector->z), "=m"(clearedVector->w)
                         : "r"(clearedVector));
}

/* Stores the float splatted to xyz with w from vf0: the scale vector of a scalar. */
static inline void RgDispScaleVector(AlignedVector4 *scaleTarget, f32 scaleFactor) {
    __asm__ __volatile__(
        "mfc1 $8, %5\n qmtc2 $8, $vf1\n vaddx.xyz $vf2, $vf0, $vf1x\n vmove.w $vf2, $vf0\n sqc2 $vf2, 0(%4)"
        : "=m"(scaleTarget->x), "=m"(scaleTarget->y), "=m"(scaleTarget->z), "=m"(scaleTarget->w)
        : "r"(scaleTarget), "f"(scaleFactor)
        : "$8");
}

/* Stores firstTerm + secondTerm on xyz with VU0 (w is kept from the first term). */
static inline void RgDispAddVector(AlignedVector4 *sumVector, AlignedVector4 *firstTerm, AlignedVector4 *secondTerm) {
    __asm__ __volatile__("lqc2 $vf1,0(%1)\n lqc2 $vf2,0(%2)\n vadd.xyz $vf1,$vf1,$vf2\n sqc2 $vf1,0(%0)"
                         :
                         : "r"(sumVector), "r"(firstTerm), "r"(secondTerm)
                         : "memory");
}

/* Effects pass of the frame, over the live units: frees the released ones (RgDispModelRelease), spawns or releases the marker effect (0x1006401E chosen target, 0x1006401F in reach) when the examine bits change, moves it to the top of the unit, and runs the blink of flag 0x200 on the actor alpha. */
void mapUnitEffectsPass(void) {
    s32 modelIndex;
    RgDispModel *model;
    AlignedVector4 effectPosition;
    RgEffectRequest spawnRequest;
    s32 effectMode;
    BlinkActorView *actor;
    model = gMapUnitTable;
    for (modelIndex = 0; modelIndex < RG_DISPMODEL_SLOT_COUNT; modelIndex++, model++) {
        if (!(model->modelFlags & 1)) {
            continue;
        }
        if (model->modelFlags & 4) {
            RgDispModelRelease(model);
            gMapUnitCount--;
            continue;
        }
        effectMode = model->modelFlags & 0x03000000;
        if (effectMode != (model->previousModelFlags & 0x03000000)) {
            if (model->effectHandle != 0) {
                sefEffectHandleRelease(model->effectHandle);
                model->effectHandle = 0;
            }
            if (effectMode != 0) {
                sefRequestInitPlaced(&spawnRequest);
                spawnRequest.effectId = (effectMode & 0x02000000) ? 0x1006401E : 0x1006401F;
                RgDispCopyVector(&spawnRequest.position, &model->position);
                RgDispZeroVector(&spawnRequest.zeroVector);
                RgDispScaleVector(&spawnRequest.scale, gGameLoopRuntimeStorage.scale16C);
                model->effectHandle = ((s32 (*)(RgEffectRequest *spawn)) sefSpawnEffectFromRequest)(&spawnRequest);
            }
        }
        if (model->effectHandle != 0) {
            mapUnitTopPointGet(&effectPosition, model);
            RgDispAddVector(&effectPosition, &effectPosition, &model->effectOffset);
            sefHandleSetPosition(model->effectHandle, &effectPosition);
        }
        if ((model->modelFlags & 0x200) && (actor = (BlinkActorView *) model->actor) != 0) {
            if (--model->effectFramesLeft <= 0) {
                model->modelFlags &= ~0x200;
                actor->drawFlags &= ~0x10000;
                actor->alpha = 1.0f;
            } else if (--model->blinkFramesLeft <= 0) {
                actor->alpha = 0.5f;
                model->blinkFramesLeft = (s16) (model->effectFramesLeft < 46 ? (45 - model->effectFramesLeft) / 4 + 2 : 2);
            } else {
                actor->alpha = 1.0f;
            }
        }
    }
}

void XenoActorRelease(XenoActor *actor);
void slotReleaseBinding(s32 modelId);

/* Frees a released unit: calls the release handler of its kind, clears the live bit, frees its effects, its binding and its actor. */
void RgDispModelRelease(RgDispModel *model) {
    void (*callback)(void);
    s32 effectHandle;
    s32 auxEffectHandle;
    s32 modelId;
    XenoActor *actor;

    callback = model->release;
    if (callback != 0) {
        callback();
    }
    effectHandle = model->effectHandle;
    model->modelFlags &= ~1;
    if (effectHandle != 0) {
        sefEffectHandleRelease(effectHandle);
    }
    auxEffectHandle = model->auxEffectHandle;
    if (auxEffectHandle != 0) {
        sefEffectHandleRelease(auxEffectHandle);
    }
    modelId = model->modelId;
    if (modelId != -1) {
        slotReleaseBinding(modelId);
    }
    actor = model->actor;
    if (actor != 0) {
        XenoActorRelease(actor);
    }
}

/* Camera of the game loop; only the fields the model label code reads. */
typedef struct RgCamera {
    unsigned char unk_00[0x94];
    float depthBias; /* +0x94 */
    unsigned char unk_98[0xD0 - 0x98];
    unsigned char cameraViewBlock[0x10]; /* +0xD0: passed to MMathCalcDirVector */
} RgCamera;

typedef struct GameLoopRuntimeStorage {
    unsigned char unk_00[0x4];
    s32 labelFlags; /* +0x04, bits 0x10000 and 0x20000 tested by RgDispModelDrawDebugLabels */
    unsigned char unk_08[0x28 - 0x08];
    RgCamera *camera; /* +0x28 */
    unsigned char unk_2C[0x30 - 0x2C];
    AlignedVector4 viewDirection; /* +0x30, read by the dot product */
    AlignedVector4 clipPoint;     /* +0x40, the Vector4 passed to the clip */
    unsigned char unk_50[0x16C - 0x50];
    float unk_16C; /* +0x16C, the float pool entry 91 used by RgDispModelReset */
} GameLoopRuntimeStorage;

void MMathCalcDirVector(AlignedVector4 *clearedVector, void *source, AlignedVector4 *extra);
float MMathVectorDotProduct(AlignedVector4 *left, AlignedVector4 *right);
s32 MMathRotTransPersClip(s32 *screen, RgCamera *camera, void *left, void *right);
void sprintf(void *clearedVector, void *source, s32 actorId);
extern const char gRgDispLabelKeyFormatText[];
extern const char gRgDispLabelStateFormatText[];
void xglFontDebugPrintf(s32 x, s32 y, void *text, ...);

/* Debug label of a unit: draws its key and state bits at its projected screen position when the camera sees it. */
void RgDispModelDrawDebugLabels(RgDispModel *model) {
    AlignedVector4 direction;
    s32 projected[4];
    char labelText[16];
    float dot;
    s32 cellX;
    s32 cellY;
    s32 labelX;
    s32 labelY;
    GameLoopRuntimeStorage *loopRuntime = &gGameLoopRuntimeStorage;

    MMathCalcDirVector(&direction, loopRuntime->camera->cameraViewBlock, &model->position);
    dot = MMathVectorDotProduct(&loopRuntime->viewDirection, &direction);
    if (dot + loopRuntime->camera->depthBias * 0.15915495f < 1.0f) {
        return;
    }
    if (MMathRotTransPersClip(projected, loopRuntime->camera, &loopRuntime->clipPoint,
                              &model->position) != 0) {
        return;
    }
    cellX = projected[0] >> 5;
    cellY = projected[1] >> 5;
    labelX = cellX - 902;
    labelY = cellY - 916;
    if ((loopRuntime->labelFlags & 0x10000) != 0) {
        sprintf(labelText, gRgDispLabelKeyFormatText, model->lookupKey);
        xglFontDebugPrintf(labelX, labelY, labelText);
    }
    if ((loopRuntime->labelFlags & 0x20000) != 0) {
        sprintf(labelText, gRgDispLabelStateFormatText, model->stateBits);
        xglFontDebugPrintf(cellX - 912, cellY - 911, labelText);
    }
}

void RgDispModelUpdate(RgDispModel *model);

#define RG_DISPMODEL_SLOT_SIZE 0x230

/* Calls RgDispModelUpdate on every slot of the unit table. */
void mapUnitUpdateAll(void)
{
  s32 modelSlotIndex;
  RgDispModel *modelSlot;
  modelSlot = gMapUnitTable;
  for (modelSlotIndex = 0; modelSlotIndex < RG_DISPMODEL_SLOT_COUNT; modelSlotIndex++)
  {
    RgDispModelUpdate(modelSlot);
    modelSlot++;
  }

}

void *MMathRotateMatrixYXZ(void *matrix, void *angles, void *rotation);
void MMathApplyMatrix(void *dst, void *matrix, void *src);
void MMathScaleMatrix(void *dst, void *src, void *scale);
void MMathTranslateMatrix(void *dst, void *src, void *offset);
void XenoActorWrapRotation(XenoActor *actor);

void RgDispModelAdvanceMoves(RgDispModel *self);
void mapUnitSetPosition(RgDispModel *model, void *transformed);
void mapUnitLightBuild(RgDispModel *model);

/* Updates one unit (map-units.md Updating one unit): skips dead or already updated units, hides released ones, stops dormant ones, updates the parent first, runs the update handler of its kind and the timed moves, copies the actor pose back, builds the light of the unit and places it relative to its parent. */
void RgDispModelUpdate(RgDispModel *model) {
    Matrix4 rotation;
    AlignedVector4 transformed;
    XenoActor *actor;
    RgDispModel *owner;
    void (*update)(RgDispModel *);
    s32 modelFlags;
    s32 flagsAfterMark;
    void *matrix;
    RgDispPlayback *playback;

    actor = model->actor;
    modelFlags = model->modelFlags;
    if ((modelFlags & 1) == 0) {
        return;
    }
    if ((modelFlags & 2) != 0) {
        return;
    }
    model->modelFlags = modelFlags | 2;
    modelFlags = model->modelFlags;
    if ((modelFlags & 4) != 0) {
        if (actor != 0) {
            actor->attr |= 8;
            actor->resetFlags |= 0x2000;
            actor->drawFlags |= 4;
        }
        return;
    }
    if (actor != 0) {
        actor->attr &= ~8;
    }
    flagsAfterMark = model->modelFlags;
    if ((flagsAfterMark & 8) != 0) {
        if ((flagsAfterMark & 0x40) == 0) {
            if (actor != 0) {
                actor->attr |= 8;
            }
            return;
        }
    }
    if (actor != 0) {
        if ((model->stateBits & 0x100000) != 0) {
            XenoActorWrapRotation(model->actor);
        }
    }
    owner = model->ownerModel;
    if (owner != 0) {
        RgDispModelUpdate(owner);
    }
    update = model->update;
    if (update != 0) {
        update(model);
    }
    RgDispModelAdvanceMoves(model);
    if (actor != 0) {
        RgCopyQuadword(&model->position, (AlignedVector4 *) &actor->position);
        RgCopyQuadword(&model->rotation, (AlignedVector4 *) &actor->rotation);
        RgCopyQuadword(&model->scale, (AlignedVector4 *) &actor->scale);
        mapUnitLightBuild(model);
    }
    if (model->ownerModel != 0) {
        MMathRotateMatrixYXZ(rotation, 0, &model->ownerModel->rotation);
        Vu0MMathSetTranslation(rotation, &model->ownerModel->position);
        MMathApplyMatrix(&transformed, rotation, &model->linkedOffset);
        mapUnitSetPosition(model, &transformed);
    }
    switch (model->spawnKind) {
    case 0x10:
        playback = &model->playback;
        MMathRotateMatrixYXZ(playback->playbackObject, &model->modelAngles, &model->rotation);
        MMathScaleMatrix(playback->playbackObject, playback->playbackObject, &model->scale);
        matrix = playback->playbackObject;
        Vu0MMathSetTranslation(matrix, &model->position);
        MMathTranslateMatrix(matrix, matrix, &actor->vector60);
        break;
    case 0x20000:
        playback = &model->playback;
        MMathRotateMatrixYXZ(playback->playbackObject, &model->modelAngles, &model->rotation);
        MMathScaleMatrix(playback->playbackObject, playback->playbackObject, &model->scale);
        Vu0MMathSetTranslation(playback->playbackObject, &model->position);
        break;
    }
}

void mapUnitSetRotation(RgDispModel *model, Vector4 *vector);
void mapUnitSetScale(RgDispModel *model, Vector4 *vector);
void stagePartAlphaSet(s32 handle);
void sefHandleSetAlpha(void *linkedObject, float value);

/* Advances the timed moves (position, rotation, scale, alpha) of a unit by one frame each. */
void RgDispModelAdvanceMoves(RgDispModel *self) {
    RgDispModelState *moveState;
    s32 framesLeft;
    XenoActor *actor;
    Vector4 movedPosition;
    float alphaNow;
    s32 drawFlags;
    float alpha;

    moveState = &self->moveState;
    actor = self->actor;
    if (moveState->moveFlags & 0x1) {
        Vu0SefAddVectorXYZ(&movedPosition, actor ? &actor->position : &self->position, &moveState->offsetPosition);
        mapUnitSetPosition(self, &movedPosition);
        framesLeft = moveState->framesLeft[0] - 1;
        moveState->framesLeft[0] = framesLeft;
        if ((s16) framesLeft <= 0) {
            moveState->moveFlags &= ~0x1;
        }
    }
    if (moveState->moveFlags & 0x4) {
        Vu0SefAddVectorXYZ(&movedPosition, actor ? &actor->rotation : &self->rotation, &moveState->offsetRotation);
        mapUnitSetRotation(self, &movedPosition);
        framesLeft = moveState->framesLeft[1] - 1;
        moveState->framesLeft[1] = framesLeft;
        if ((s16) framesLeft <= 0) {
            moveState->moveFlags &= ~0x4;
        }
    }
    if (moveState->moveFlags & 0x10) {
        Vu0SefAddVectorXYZ(&movedPosition, actor ? &actor->scale : &self->scale, &moveState->offsetScale);
        mapUnitSetScale(self, &movedPosition);
        framesLeft = moveState->framesLeft[2] - 1;
        moveState->framesLeft[2] = framesLeft;
        if ((s16) framesLeft <= 0) {
            moveState->moveFlags &= ~0x10;
        }
    }
    if (moveState->moveFlags & 0x40) {
        framesLeft = moveState->framesLeft[3] - 1;
        moveState->framesLeft[3] = framesLeft;
        if ((s16) framesLeft <= 0) {
            moveState->moveFlags &= ~0x40;
        }
        if ((s16) moveState->framesLeft[3] <= 0) {
            alphaNow = moveState->alphaTarget;
        } else {
            alphaNow = self->alpha + moveState->alphaStep;
        }
        self->alpha = alphaNow;
        switch (self->spawnKind) {
        case 0x4000:
            if (self->playback.playbackObject != 0) {
                sefHandleSetAlpha(self->playback.playbackObject, alphaNow);
            }
            break;
        case 0x10:
        case 0x100:
        case 0x2000:
        case 0x20000:
            stagePartAlphaSet(self->playback.effectHandleId);
            break;
        default:
            if (actor != 0) {
                alpha = self->alpha;
                actor->alpha = alpha;
                if (0.999f <= alpha) {
                    drawFlags = actor->drawFlags;
                    drawFlags &= ~0x10000;
                } else {
                    drawFlags = actor->drawFlags;
                    drawFlags |= 0x10000;
                }
                actor->drawFlags = drawFlags;
            }
            break;
        }
    }
}

extern s32 rgDispModelIdCounter;

/* Returns the next unit key for traps and other engine-made units: the counter plus 1 masked to 16 bits, tagged with 0x10000 (never collides with the keys of scripts). */
s32 mapUnitNextKey(void) {
    s32 nextModelId;

    nextModelId = (rgDispModelIdCounter + 1) & 0xFFFF;
    rgDispModelIdCounter = nextModelId;
    return nextModelId | 0x10000;
}

void RgDispModelReset(RgDispModel *model);

/* Allocates a unit by key: starts at key % 255 and steps two slots (modulo 255) until a free slot (bit 0x1 of the flags clear) is found; resets it and stores the key; returns 0 when the table is full. */
RgDispModel *RgDispModelAlloc(s32 key) {
    RgDispModel *freeModel;
    s32 modelIndex;
    s32 slotsLeft;

    if (key > 0xFFFFFF) {
        key &= 0xFFFFFF;
    }
    slotsLeft = 255;
    modelIndex = key % 255;
    while (slotsLeft--) {
        freeModel = &(gMapUnitTable)[modelIndex];
        if ((freeModel->modelFlags & 1) == 0) {
            gMapUnitCount++;
            RgDispModelReset(freeModel);
            freeModel->lookupKey = key;
            return freeModel;
        }
        modelIndex = (modelIndex + 2) % 255;
    }
    return 0;
}

float *stateBlockGet(RgDispModel *model);

/* Clears the vector by storing vf0. */
static inline void RgVu0ClearVector(AlignedVector4 *clearedVector) {
    __asm__ __volatile__("sqc2 $vf0, 0(%0)\n" : : "r"(clearedVector));
}

/* Stores the all-ones vector: vf0 lanes maxed against vf0.w (1.0). */
static inline void RgVu0SetOnesVector(AlignedVector4 *clearedVector) {
    __asm__ __volatile__("vmaxw.xyzw vf1, vf0, vf0w\n"
                         "sqc2 $vf1, 0(%0)\n"
                         :
                         : "r"(clearedVector));
}

/* Prepares a slot for a new unit: clears it, sets the flags to live, the ground mesh id and the binding id to -1, scale and alpha to 1.0, the range, height band and bounce damping from the stage state, and the sector mask to 0x11111111. */
void RgDispModelReset(RgDispModel *model) {
    float *gameStateFloats;
    s32 unsetId;

    gameStateFloats = stateBlockGet(model);
    memset(model, 0, sizeof(RgDispModel));
    model->modelFlags = 1;
    unsetId = -1;
    model->id = unsetId;
    model->modelId = unsetId;
    RgVu0ClearVector(&model->position);
    RgVu0ClearVector(&model->prevPosition);
    RgVu0ClearVector(&model->rotation);
    RgVu0ClearVector(&model->prevRotation);
    RgVu0SetOnesVector(&model->scale);
    RgVu0SetOnesVector(&model->prevScale);
    RgVu0ClearVector(&model->linkedOffset);
    RgVu0ClearVector(&model->vectorB0);
    RgVu0ClearVector(&model->effectOffset);
    model->alpha = 1.0f;
    model->unk_146 = (s16) unsetId;
    model->unk_13C = 0x11111111;
    model->unk_130 = gameStateFloats[526];
    model->halfScale0 = gameStateFloats[527] * gGameLoopRuntimeStorage.scale16C;
    model->halfScale1 = gameStateFloats[528] * gGameLoopRuntimeStorage.scale16C;
}

void mapUnitReleaseLinked(RgDispModel *model);

/* First step of releasing a unit: marks the unit released through mapUnitReleaseLinked; the effects pass frees it at the end of the frame. A null unit is ignored. */
void mapUnitRelease(RgDispModel *model) {
    if (model != 0) {
        mapUnitReleaseLinked(model);
    }
}

void RgDispModelLink(RgDispModel *model, RgDispModel *partner);

/* Marks the unit released (bit 4), unlinks its partner and releases it too, then releases every unit owned by it (a door releases both leaves, a parent its children). */
void mapUnitReleaseLinked(RgDispModel *model) {
    RgDispModel *childModel;
    s32 modelIndex;

    if (model->modelFlags & 1) {
        model->modelFlags |= 4;
    }
    if (model->partnerModel != 0) {
        childModel = model->partnerModel;
        RgDispModelLink(model, 0);
        mapUnitRelease(childModel);
    }
    childModel = gMapUnitTable;
    for (modelIndex = 0; modelIndex < RG_DISPMODEL_SLOT_COUNT; modelIndex++, childModel++) {
        if ((childModel->modelFlags & 1) && childModel->ownerModel == model) {
            mapUnitReleaseLinked(childModel);
        }
    }
}

extern RgDispModel *gMapUnitPlayerPointers[];

/* Finds the live, unreleased unit with this key, probing like RgDispModelAlloc (key 0 returns the player unit at +0x100 of the game loop block, gMapUnitPlayerPointers[0]). */
RgDispModel *RgDispModelFindByKey(s32 key) {
    RgDispModel *foundModel;
    s32 modelIndex;
    s32 slotsLeft;

    slotsLeft = 255;
    modelIndex = key % 255;
    if (key == 0) {
        return gMapUnitPlayerPointers[0];
    }
    while (slotsLeft--) {
        foundModel = &(gMapUnitTable)[modelIndex];
        if ((foundModel->modelFlags & 1) != 0 && foundModel->lookupKey == key) {
            return ((foundModel->modelFlags & 4) == 0) ? foundModel : 0;
        }
        modelIndex = (modelIndex + 2) % 255;
    }
    return 0;
}

/* Finds the live unit whose actor is the given actor, by a linear search. */
RgDispModel *RgDispModelFindByActor(XenoActor *actor) {
    RgDispModel *modelSlot;
    s32 modelIndex;
    s32 liveFlags;

    if (actor == 0) {
        return 0;
    }
    modelSlot = gMapUnitTable;
    for (modelIndex = 0; modelIndex < RG_DISPMODEL_SLOT_COUNT; modelIndex++) {
        liveFlags = modelSlot->modelFlags;
        if ((liveFlags & 1) != 0 && modelSlot->actor == actor) {
            return ((liveFlags & 4) == 0) ? modelSlot : 0;
        }
        modelSlot++;
    }
    return 0;
}

extern unsigned char gLightSetBuffer[]; /* one past the end of gMapUnitTable */

/* Next live, unreleased unit after previousModel (or from the table start) whose kind shares a bit with kindMask: the "for all units of kind X" loop. */
RgDispModel *RgDispModelNextByKind(s32 kindMask, RgDispModel *previousModel) {
    RgDispModel *modelSlot;
    RgDispModel *modelsEnd;
    s32 liveFlags;

    modelSlot = previousModel ? previousModel + 1 : gMapUnitTable;
    modelsEnd = (RgDispModel *) gLightSetBuffer;
    while (modelSlot != modelsEnd) {
        liveFlags = modelSlot->modelFlags;
        if ((liveFlags & 1) != 0 && (modelSlot->spawnKind & kindMask) != 0) {
            if ((liveFlags & 4) == 0) {
                return modelSlot;
            }
        }
        modelSlot++;
    }
    return 0;
}

/* Kept as a wrapper: the macro argument order decides the emitted address order. */
static inline void RgLinkedVectorSubtractTo(AlignedVector4 *difference, AlignedVector4 *minuend,
                                            AlignedVector4 *subtrahend) {
    Vu0SubVectorXYZ12(difference, minuend, subtrahend);
}

/* Links this unit to its parent and stores the offset of its position from the parent position. */
void RgDispModelSetOwner(RgDispModel *model, RgDispModel *owner) {
    model->ownerModel = owner;
    if (owner != 0) {
        RgLinkedVectorSubtractTo(&model->linkedOffset, &model->position, &owner->position);
    }
}

/* Pairs two units as partners (the two leaves of a door), or unpairs when partner is null. */
void RgDispModelLink(RgDispModel *model, RgDispModel *partner) {
    RgDispModel *oldPartner;

    if (partner == 0) {
        oldPartner = model->partnerModel;
        if (oldPartner != 0) {
            model->partnerModel = 0;
            oldPartner->partnerModel = 0;
        }
    } else {
        if (model->partnerModel != 0) {
            RgDispModelLink(model, 0);
        }
        model->partnerModel = partner;
        partner->partnerModel = model;
    }
}

/* Read-only strings of the debug label text (the 8-byte packet heads are followed by a printf format). */
const char gRgDispLabelKeyFormatText[8] = "\x12\x08\x08%03d";
const char gRgDispLabelStateFormatText[8] = "\x12\x08\x08%08X";

/* Slot table and its end sentinel, the model pointers of RgDispModelFindByKey, the counters. */
RgDispModel gMapUnitTable[RG_DISPMODEL_SLOT_COUNT];
unsigned char gLightSetBuffer[384];
RgDispModel *gMapUnitPlayerPointers[27] = { 0 };
float gEffectScaleConstant[] = { 0.0f };
s32 rgDispModelIdCounter = 0;
