/*
 * OV04 original TU 7: 0x00a974e0..0x00a98450 (8 functions)
 */
#include "common.h"
#include "ov04/transform_pool.h"
#include "ov04/board.h"
#include "ov04/main_calls.h"
#include "gs.h"
#include "main/xgl_render.h"
#include "main/fontQueue.h"
#include "ov04/placed_record.h"
#include "ov04/hud.h"
#include "ov04/get.h"
#include "ov04/libc.h"
#include "ov04/minigame_main.h"
#include "ov04/text_util.h"
#include "main/pxy_packet_state.h"

extern char gRankTextPrefix[];
extern char gRankTextSuffix[];
extern char gBoardTextPrefix[];
extern char gBoardTextSuffix[];

/* Text table entries of the templates that stageTextTemplatesInit builds. */
#define TEXT_ENTRY_BEST_TIMES 0x376
#define TEXT_ENTRY_BEST_SCORES 0x377
#define TEXT_ENTRY_BOARD_STATUS 0x378
#define TEXT_ENTRY_BOARD_CURSOR 0x379

/* Digit fields of the template texts: the 5 best times with 3 fields each, 5 best scores, 6 board status fields and
 * 3 board cursor fields (the sizes of the arrays declared in the header). */

/* The placed records of gPlacedRecordTable that placedRecordsDraw steps and draws. */
/* Frames a placed record fades out after its lifetime ends (placed_record.h fadeFrames). */
/* Lifetime in frames of a particle (transformParticleSpawn). */

/* Fills the text templates of the best times, best scores, board status and board cursor (prefix, the entry text and
 * suffix) and the offsets of their digit fields. */
void stageTextTemplatesInit(void)
{
    char *timeText = TEXT_ENTRY(TEXT_ENTRY_BEST_TIMES);
    char *scoreText = TEXT_ENTRY(TEXT_ENTRY_BEST_SCORES);
    char *statusText = TEXT_ENTRY(TEXT_ENTRY_BOARD_STATUS);
    char *cursorText = TEXT_ENTRY(TEXT_ENTRY_BOARD_CURSOR);
    s16 i = 0;

    gBestTimesText[0] = 0;
    strcat(gBestTimesText, gRankTextPrefix);
    strcat(gBestTimesText, timeText);
    strcat(gBestTimesText, gRankTextSuffix);
    gBestScoresText[0] = 0;
    strcat(gBestScoresText, gRankTextPrefix);
    strcat(gBestScoresText, scoreText);
    strcat(gBestScoresText, gRankTextSuffix);
    gBoardStatusText[0] = 0;
    strcat(gBoardStatusText, gBoardTextPrefix);
    strcat(gBoardStatusText, statusText);
    strcat(gBoardStatusText, gBoardTextSuffix);
    gBoardCursorText[0] = 0;
    strcat(gBoardCursorText, gBoardTextPrefix);
    strcat(gBoardCursorText, cursorText);
    strcat(gBoardCursorText, gBoardTextSuffix);
    gBestTimesDigitOffsets[0][0] = textFindString(timeText, "h1");
    gBestTimesDigitOffsets[0][1] = textFindString(timeText, "m1");
    gBestTimesDigitOffsets[0][2] = textFindString(timeText, "s1");
    gBestTimesDigitOffsets[1][0] = textFindString(timeText, "h2");
    gBestTimesDigitOffsets[1][1] = textFindString(timeText, "m2");
    gBestTimesDigitOffsets[1][2] = textFindString(timeText, "s2");
    gBestTimesDigitOffsets[2][0] = textFindString(timeText, "h3");
    gBestTimesDigitOffsets[2][1] = textFindString(timeText, "m3");
    gBestTimesDigitOffsets[2][2] = textFindString(timeText, "s3");
    gBestTimesDigitOffsets[3][0] = textFindString(timeText, "h4");
    gBestTimesDigitOffsets[3][1] = textFindString(timeText, "m4");
    gBestTimesDigitOffsets[3][2] = textFindString(timeText, "s4");
    gBestTimesDigitOffsets[4][0] = textFindString(timeText, "h5");
    gBestTimesDigitOffsets[4][1] = textFindString(timeText, "m5");
    gBestTimesDigitOffsets[4][2] = textFindString(timeText, "s5");
    for (i = 0; i < BEST_TIMES_DIGIT_COUNT; i++) {
        gBestTimesDigitOffsets[0][i] += strlen(gRankTextPrefix);
    }
    gBestScoresDigitOffsets[0] = textFindString(scoreText, "num1");
    gBestScoresDigitOffsets[1] = textFindString(scoreText, "num2");
    gBestScoresDigitOffsets[2] = textFindString(scoreText, "num3");
    gBestScoresDigitOffsets[3] = textFindString(scoreText, "num4");
    gBestScoresDigitOffsets[4] = textFindString(scoreText, "num5");
    for (i = 0; i < BEST_SCORES_DIGIT_COUNT; i++) {
        gBestScoresDigitOffsets[i] += strlen(gRankTextPrefix);
    }
    gBoardStatusDigitOffsets[0] = textFindString(statusText, "#l");
    gBoardStatusDigitOffsets[1] = textFindString(statusText, "#n");
    gBoardStatusDigitOffsets[2] = textFindString(statusText, "#bl");
    gBoardStatusDigitOffsets[3] = textFindString(statusText, "#g");
    gBoardStatusDigitOffsets[4] = textFindString(statusText, "$");
    gBoardStatusDigitOffsets[5] = textFindString(statusText, "#m");
    for (i = 0; i < BOARD_STATUS_DIGIT_COUNT; i++) {
        gBoardStatusDigitOffsets[i] += strlen(gBoardTextPrefix);
    }
    gBoardStatusText[gBoardStatusDigitOffsets[0]] =
        gBoardStatusText[gBoardStatusDigitOffsets[0] + 1] =
        gBoardStatusText[gBoardStatusDigitOffsets[1]] =
        gBoardStatusText[gBoardStatusDigitOffsets[1] + 1] =
        gBoardStatusText[gBoardStatusDigitOffsets[2]] =
        gBoardStatusText[gBoardStatusDigitOffsets[2] + 1] =
        gBoardStatusText[gBoardStatusDigitOffsets[2] + 2] =
        gBoardStatusText[gBoardStatusDigitOffsets[3]] =
        gBoardStatusText[gBoardStatusDigitOffsets[3] + 1] =
        gBoardStatusText[gBoardStatusDigitOffsets[4]] =
        gBoardStatusText[gBoardStatusDigitOffsets[5]] =
        gBoardStatusText[gBoardStatusDigitOffsets[5] + 1] = '0';
    gBoardCursorDigitOffsets[0] = textFindString(cursorText, "xx");
    gBoardCursorDigitOffsets[1] = textFindString(cursorText, "yy");
    gBoardCursorDigitOffsets[2] = textFindString(cursorText, "zz");
    for (i = 0; i < BOARD_CURSOR_DIGIT_COUNT; i++) {
        gBoardCursorDigitOffsets[i] += strlen(gBoardTextPrefix);
    }
    gBoardCursorText[gBoardCursorDigitOffsets[0]] =
        gBoardCursorText[gBoardCursorDigitOffsets[0] + 1] =
        gBoardCursorText[gBoardCursorDigitOffsets[1]] =
        gBoardCursorText[gBoardCursorDigitOffsets[1] + 1] =
        gBoardCursorText[gBoardCursorDigitOffsets[2]] =
        gBoardCursorText[gBoardCursorDigitOffsets[2] + 1] = '0';
}

s32 XenoActorCheckMode(struct XenoActor *actor, int motionSlot);

/* Starts body motion motionIndex on the actor in slot actorIndex: blend length 5, a local blend requested, the motion
 * set only when it differs from the running one, and the body play speed set to playSpeed. */
void actorTableStartBodyMotion(s16 actorIndex, s16 motionIndex, f32 playSpeed) {
    MovingActorSlot *actorSlot;
    f32 stateSpeed;
    s16 requestedMotion;
    struct XenoActor *actor;

    requestedMotion = motionIndex;
    actorSlot = &gMovingActorSlots.slots[actorIndex];
    stateSpeed = playSpeed;
    actor = actorSlot->model;
    XenoActorSetBlendFrames(actor, 5.0f);
    XenoActorRequestLocalBlend(actor);
    XenoActorCheckMode(actor, requestedMotion);
    actor->stateSpeed = stateSpeed;
}

void XenoActorSetFaceBlendFrames(struct XenoActor *actor, float playSpeed);
void XenoActorRequestLocalBlendB(struct XenoActor *actor);
void XenoActorSetFaceMode(struct XenoActor *actor, int faceEntry);

/* Starts face entry faceEntry on the actor in slot actorIndex: blend length 5 for the second (face) channel and a
 * local blend requested. */
void actorTableStartFaceEntry(s16 actorIndex, s16 faceEntry) {
    MovingActorSlot *actorSlot;
    struct XenoActor *actor;

    actorSlot = gMovingActorSlots.slots + actorIndex;
    actor = actorSlot->model;
    XenoActorSetFaceBlendFrames(actor, 5.0f);
    XenoActorRequestLocalBlendB(actor);
    XenoActorSetFaceMode(actor, faceEntry);
}

/* Returns the actor in slot actorIndex to body motion 0 with blend length 4 and play speed 1 (no caller). */
void actorTableResetBodyMotion(s16 actorIndex) {
    MovingActorSlot *actorSlot;
    struct XenoActor *actor;

    actorSlot = &gMovingActorSlots.slots[actorIndex];
    actor = actorSlot->model;
    XenoActorCheckMode(actor, 0);
    XenoActorSetBlendFrames(actor, 4.0f);
    actor->stateSpeed = 1.0f;
}

/* Resets all 277 transform slots: hidden (kind -1), at the origin, unrotated, unit scale, at rest, opaque, unit matrix. */
void transformPoolInit(void)
{
    s32 i;
    TransformSlot *transform;

    for (i = 0; i < TRANSFORM_POOL_COUNT; i++) {
        transform = &gTransformPool->slots[i];
        transform->kind = -1;
        transform->flags = 0;
        transform->lifetime = -1;
        transform->phase = 0;
        transform->position.vector.x = transform->position.vector.y = transform->position.vector.z = 0.0f;
        transform->position.vector.w = 1.0f;
        transform->rotation.vector.x = transform->rotation.vector.y = transform->rotation.vector.z = 0.0f;
        transform->rotation.vector.w = 1.0f;
        transform->scale.vector.x = transform->scale.vector.y = transform->scale.vector.z = 1.0f;
        transform->scale.vector.w = 1.0f;
        transform->velocity.x = transform->velocity.y = transform->velocity.z = 0.0f;
        transform->velocity.w = 1.0f;
        transform->opacity = 1.0f;
        xglMatrixStackUnit();
        xglMatrixStackSave(transform->matrix);
    }
}

/* Sets up transform slot transformIndex: its kind, an optional position, no rotation, a uniform scale, at rest, a random phase
 * 0..59 and the unit matrix saved. */
void transformSlotSetup(s16 transformIndex, s16 transformKind, const Vector4 *position, f32 scale)
{
    TransformSlot *transform = &gTransformPool->slots[transformIndex];

    transform->kind = transformKind;
    transform->flags = 0;
    if (position != 0) {
        transform->position.vector = *position;
    }
    transform->rotation.vector.x = transform->rotation.vector.y = transform->rotation.vector.z = 0.0f;
    transform->rotation.vector.w = 1.0f;
    transform->scale.vector.x = transform->scale.vector.y = transform->scale.vector.z = scale;
    transform->scale.vector.w = 1.0f;
    transform->velocity.x = transform->velocity.y = transform->velocity.z = 0.0f;
    transform->velocity.w = 1.0f;
    transform->phase = Get_Rnd(0, 59);
    xglMatrixStackUnit();
    xglMatrixStackSave(transform->matrix);
}

/* Spawns a falling, shrinking particle of kind in the first free slot from PARTICLE_FIRST_SLOT, with velocity x, y, z
 * and a lifetime of 30 frames. Does nothing when the pool is full. */
void transformParticleSpawn(s16 transformKind, Vector4 *position, f32 x, f32 y, f32 z, f32 scale)
{
    s32 i;
    TransformSlot *transform;

    for (i = PARTICLE_FIRST_SLOT; i < TRANSFORM_POOL_COUNT; i++) {
        if ((&gTransformPool->slots[i])->kind == -1) {
            break;
        }
    }
    if (i == TRANSFORM_POOL_COUNT) {
        return;
    }
    transform = &gTransformPool->slots[i];
    transform->kind = transformKind;
    transform->flags = TRANSFORM_FLAG_FALLING | TRANSFORM_FLAG_SHRINKING;
    if (position != 0) {
        transform->position.vector = *position;
    }
    transform->rotation.vector.x = transform->rotation.vector.y = transform->rotation.vector.z = 0.0f;
    transform->rotation.vector.w = 1.0f;
    transform->scale.vector.x = transform->scale.vector.y = transform->scale.vector.z = scale;
    transform->scale.vector.w = 1.0f;
    transform->velocity.x = x;
    transform->velocity.y = y;
    transform->velocity.z = z;
    transform->velocity.w = 1.0f;
    transform->lifetime = TRANSFORM_PARTICLE_LIFETIME;
    xglMatrixStackUnit();
    xglMatrixStackSave(transform->matrix);
}

typedef struct RecordSprite {
    unsigned short x;
    unsigned short y;
    unsigned short u;
    unsigned short v;
    unsigned short width;
    unsigned short height;
    unsigned short clut;
    unsigned short z;
} RecordSprite;

/* Converts a pixel X to GS 12.4 fixed point and adds the constant offset 0x7000. */
static inline int gsPrimitiveX(int pixelX)
{
    pixelX <<= 4;
    pixelX += 0x7000;
    return pixelX;
}

/* Converts a pixel Y to GS 12.4 fixed point and adds the constant offset 0x7200. */
static inline int gsPrimitiveY(int pixelY)
{
    pixelY <<= 4;
    pixelY += 0x7200;
    return pixelY;
}

/* Converts a texel coordinate to GS 12.4 fixed point. */
static inline int gsTexel(int texel)
{
    texel <<= 4;
    return texel;
}

/* Steps and draws the placed records: each one is a sprite of the font texture, queued as GS packets. */
void placedRecordsDraw(void)
{
    s32 i;
    PlacedRecord *placedRecord;
    RecordSprite sprite;
    u64 *packetCursor;
    u64 *packetStart;
    s32 spriteColor;
    f32 spriteWidth;
    f32 spriteHeight;

    gsLetterboxFadeDraw();
    gsMenuDimFadeDraw();
    xglRenderClearFrame();
    backgroundNetUpdate();
    xglFontQueueTextureBind(gLoadedResources[1]);
    for (i = 0; i < PLACED_RECORD_COUNT; i++) {
        placedRecord = &gPlacedRecordTable[i];
        if (placedRecord->kind == -1) {
            continue;
        }
        placedRecord->currentX = floatApproach(placedRecord->currentX, placedRecord->targetX, placedRecord->speedX);
        placedRecord->currentY = floatApproach(placedRecord->currentY, placedRecord->targetY, placedRecord->speedY);
        placedRecord->pulseScale = floatApproach(placedRecord->pulseScale, placedRecord->targetPulseScale, placedRecord->pulseScaleSpeed);
        placedRecord->color.vector.x = floatApproach(placedRecord->color.vector.x, placedRecord->targetColor.vector.x, placedRecord->colorSpeed.vector.x);
        placedRecord->color.vector.y = floatApproach(placedRecord->color.vector.y, placedRecord->targetColor.vector.y, placedRecord->colorSpeed.vector.y);
        placedRecord->color.vector.z = floatApproach(placedRecord->color.vector.z, placedRecord->targetColor.vector.z, placedRecord->colorSpeed.vector.z);
        placedRecord->color.vector.w = floatApproach(placedRecord->color.vector.w, placedRecord->targetColor.vector.w, placedRecord->colorSpeed.vector.w);
        if (placedRecord->lifetime >= 0) {
            if (placedRecord->lifetime-- <= 0) {
                placedRecord->fadeFrames = PLACED_RECORD_FADE_FRAMES;
            }
        }
        if (placedRecord->fadeFrames == -1) {
            placedRecord->alpha = floatApproach(placedRecord->alpha, placedRecord->targetAlpha, placedRecord->alphaSpeed);
        } else {
            placedRecord->alpha = floatApproach(placedRecord->alpha, 0.0f, 4.0f);
        }
        /* kept: (gRecordImages + kind), not gRecordImages[kind], decides the address computation. */
        sprite.x = gsPrimitiveX(placedRecord->currentX - (gRecordImages + placedRecord->kind)->width * placedRecord->pulseScale * 0.5f) - 8;
        sprite.y = gsPrimitiveY(placedRecord->currentY - (gRecordImages + placedRecord->kind)->height * placedRecord->pulseScale * 0.5f) - 8;
        sprite.u = gsTexel((gRecordImages + placedRecord->kind)->u);
        sprite.v = gsTexel((gRecordImages + placedRecord->kind)->v);
        sprite.width = gsTexel((gRecordImages + placedRecord->kind)->width);
        sprite.height = gsTexel((gRecordImages + placedRecord->kind)->height);
        sprite.clut = (gRecordImages + placedRecord->kind)->clut;
        sprite.z = placedRecord->depth;
        spriteColor = (s32) placedRecord->color.vector.x + ((s32) placedRecord->color.vector.y << 8) + ((s32) placedRecord->color.vector.z << 16) + ((s32) placedRecord->color.vector.w << 24);
        fontQueueDepthTest(0);
        xglFontSetAlphaScale((u8) placedRecord->alpha);
        fontQueueColorState(spriteColor);
        xglFontSetDepthIndex(-1);
        xglFontSetColorScale(0x80);
        spriteWidth = sprite.width * placedRecord->pulseScale;
        spriteHeight = sprite.height * placedRecord->pulseScale;
        nmlPacketGsInit();
        packetStart = packetCursor = (u64 *) &xglDirectQueueBuffer[xglDirectQueueCount];
        GS_PUT(packetCursor, GS_TEX2_1, GS_SET_TEX0(0, 0, GS_PSMT8, 0, 0, 0, 0, (gRenderStateBlock.texture_base << 5) + sprite.clut, 0, 0, 0, 1));
        GS_PUT(packetCursor, GS_PRIM, GS_PRIM_TEXTURED_SPRITE);
        GS_PUT(packetCursor, GS_CLAMP_1, GS_SET_CLAMP(2, 2, sprite.u >> 4, ((sprite.u + sprite.width) >> 4) - 1, sprite.v >> 4,
                                     ((sprite.v + sprite.height) >> 4) - 1));
        GS_PUT(packetCursor, GS_UV, GS_SET_UV(sprite.u, sprite.v));
        GS_PUT(packetCursor, GS_XYZ2, GS_SET_XYZ(sprite.x, sprite.y, xglFontGetDepthIndex()));
        GS_PUT(packetCursor, GS_UV, GS_SET_UV(sprite.u + sprite.width, sprite.v + sprite.height));
        GS_PUT(packetCursor, GS_XYZ2, GS_SET_XYZ(sprite.x + spriteWidth, sprite.y + spriteHeight, xglFontGetDepthIndex()));
        xglDirectQueueCount += ((u32) packetCursor - (u32) packetStart) >> 4;
        xglDirectQueueSubmitRef();
        if (placedRecord->fadeFrames != -1) {
            if (placedRecord->fadeFrames-- <= 1) {
                placedRecord->kind = -1;
            }
        }
    }
}


/* OV04 data of this TU, in address order. */
s16 gBestTimesDigitOffsets[5][3] = { 0 };
s16 gBestScoresDigitOffsets[5] = { 0 };
s16 gBoardStatusDigitOffsets[6] = { 0 };
s16 gBoardCursorDigitOffsets[3] = { 0 };
char gStageMenuTexts[10][32] = { 0 };
s16 gTitleInputCharacters[8] = { 0 };
s16 gBackgroundColorPresets[10][3] = {
    { 0, 0, 128 },
    { 48, 128, 48 },
    { 128, 32, 32 },
    { 128, 128, 128 },
    { 0, 128, 128 },
    { 0, 128, 0 },
    { 128, 64, 128 },
    { 0, 128, 128 },
    { 0, 64, 128 },
    { 96, 96, 96 },
};

/* gBackgroundLightTable: the seven BackgroundLights (three DirectionalLight) records read by lights.c. */
typedef struct DirectionalLight {
    f32 directionX;
    f32 directionY;
    f32 directionZ;
    f32 colorR;
    f32 colorG;
    f32 colorB;
} DirectionalLight;
typedef struct BackgroundLights {
    DirectionalLight lights[3];
} BackgroundLights;
BackgroundLights gBackgroundLightTable[7] = {
    { { { 0.0f, 0.20000000298023224f, 0.0f, 1.0f, 1.0f, 1.0f }, { 0.0f, -0.5f, 1.0f, 0.0f, 1.0f, 1.0f }, { 1.0f, -0.5f, 0.0f, 0.25f, 0.25f, 1.0f } } },
    { { { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f }, { 0.0f, -1.0f, 0.0f, 0.5f, 0.5f, 0.5f } } },
    { { { 0.5f, 1.0f, 0.5f, 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 0.75f, 0.75f, 0.75f }, { 0.0f, -0.5f, 0.0f, 0.5f, 0.5f, 0.5f } } },
    { { { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f }, { 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f, 1.0f, 0.0f, 0.0f } } },
    { { { 1.0f, 5.0f, 1.0f, 0.6000000238418579f, 0.6000000238418579f, 1.0f }, { -1.0f, 5.0f, -1.0f, 0.6000000238418579f, 1.0f, 0.6000000238418579f }, { 0.0f, 0.0f, 0.0f, 0.5f, 0.5f, 0.5f } } },
    { { { 0.0f, -1.0f, 0.0f, 1.0f, 1.0f, 1.0f }, { -1.0f, -0.5f, 1.0f, 0.20000000298023224f, 0.20000000298023224f, 1.0f }, { 1.0f, -0.5f, -1.0f, 1.0f, 1.0f, 1.0f } } },
    { { { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.4000000059604645f, 1.0f, 0.5f, 1.0f, 0.5f }, { -1.0f, -0.20000000298023224f, -1.0f, 0.5f, 1.0f, 0.5f } } },
};

RecordImage gRecordImages[79] = {
    { 0, 0, 76, 48, 776 },
    { 125, 48, 58, 42, 776 },
    { 77, 0, 70, 48, 776 },
    { 0, 48, 60, 42, 776 },
    { 0, 48, 60, 42, 776 },
    { 61, 48, 63, 42, 776 },
    { 148, 0, 16, 48, 776 },
    { 165, 0, 52, 48, 776 },
    { 0, 210, 256, 10, 808 },
    { 0, 98, 95, 96, 796 },
    { 256, 0, 32, 32, 840 },
    { 288, 0, 32, 32, 840 },
    { 320, 0, 32, 32, 840 },
    { 352, 0, 32, 32, 840 },
    { 384, 0, 32, 32, 840 },
    { 416, 0, 32, 32, 840 },
    { 448, 0, 32, 32, 840 },
    { 480, 0, 32, 32, 840 },
    { 256, 32, 32, 32, 840 },
    { 288, 32, 32, 32, 840 },
    { 320, 32, 32, 32, 840 },
    { 352, 32, 32, 32, 840 },
    { 384, 32, 32, 32, 840 },
    { 416, 32, 32, 32, 840 },
    { 448, 32, 32, 32, 840 },
    { 480, 32, 32, 32, 840 },
    { 256, 64, 32, 32, 840 },
    { 288, 64, 32, 32, 840 },
    { 320, 64, 32, 32, 840 },
    { 352, 64, 32, 32, 840 },
    { 384, 64, 32, 32, 840 },
    { 416, 64, 32, 32, 840 },
    { 448, 64, 32, 32, 840 },
    { 480, 64, 32, 32, 840 },
    { 256, 96, 32, 32, 840 },
    { 288, 96, 32, 32, 840 },
    { 352, 128, 32, 32, 840 },
    { 320, 96, 32, 32, 840 },
    { 352, 96, 32, 32, 840 },
    { 384, 96, 32, 32, 840 },
    { 416, 96, 32, 32, 840 },
    { 448, 96, 32, 32, 840 },
    { 480, 96, 32, 32, 840 },
    { 256, 128, 32, 32, 840 },
    { 288, 128, 32, 32, 840 },
    { 320, 128, 32, 32, 840 },
    { 384, 128, 32, 32, 840 },
    { 384, 160, 32, 32, 840 },
    { 416, 160, 32, 32, 840 },
    { 448, 160, 32, 32, 840 },
    { 480, 128, 32, 32, 840 },
    { 256, 160, 32, 32, 840 },
    { 288, 160, 32, 32, 840 },
    { 320, 160, 32, 32, 840 },
    { 480, 160, 32, 32, 840 },
    { 0, 194, 14, 16, 780 },
    { 14, 194, 14, 16, 780 },
    { 28, 194, 14, 16, 780 },
    { 42, 194, 14, 16, 780 },
    { 56, 194, 14, 16, 780 },
    { 70, 194, 14, 16, 780 },
    { 84, 194, 14, 16, 780 },
    { 98, 194, 14, 16, 780 },
    { 112, 194, 14, 16, 780 },
    { 126, 194, 14, 16, 780 },
    { 140, 194, 14, 16, 780 },
    { 154, 194, 14, 16, 780 },
    { 256, 192, 26, 26, 844 },
    { 282, 192, 26, 26, 844 },
    { 334, 192, 26, 26, 844 },
    { 360, 192, 26, 26, 844 },
    { 386, 192, 26, 26, 844 },
    { 411, 192, 26, 26, 844 },
    { 308, 192, 26, 26, 844 },
    { 436, 192, 52, 26, 844 },
    { 96, 98, 37, 36, 812 },
    { 167, 98, 32, 31, 812 },
    { 134, 98, 32, 31, 812 },
    { 0, 0, 256, 187, 776 },
};
