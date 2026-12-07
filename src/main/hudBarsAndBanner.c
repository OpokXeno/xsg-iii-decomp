#include "common.h"

typedef signed char s8;

typedef int s32;

typedef float f32;

typedef unsigned char u8;

#include "main/njPlane.h"

/* 0x1C-byte gauge bar: position, length, filled length (fill), inner length (length - 2), opacity and palette (1 HP, 2 EP, 3 break). DrawObject embeds three of them (leftEntry, middleEntry, rightEntry). */
typedef struct DrawEntry {
    /* 0x00 */ s32 x;
    /* 0x04 */ s32 y;
    /* 0x08 */ s32 length;
    /* 0x0C */ f32 fill;
    /* 0x10 */ f32 innerLength;
    /* 0x14 */ f32 alpha;
    /* 0x18 */ s8 palette;
    /* 0x19 */ u8 unk_19[0x3];
} DrawEntry;

/* 0x190-byte line of the reserve member panel: position, name string, name text, three bars (break, HP, EP) and the HP, EP and break values with their maxima. */
typedef struct DrawObject {
    /* 0x000 */ f32 posX;
    /* 0x004 */ f32 posY;
    /* 0x008 */ u8 unk_08[0x8];
    /* 0x010 */ u8 stringHeader[0x100];
    /* 0x110 */ s32 nameText;
    /* 0x114 */ DrawEntry leftEntry;
    /* 0x130 */ DrawEntry middleEntry;
    /* 0x14C */ DrawEntry rightEntry;
    /* 0x168 */ s32 hp;
    /* 0x16C */ s32 maxHp;
    /* 0x170 */ s32 ep;
    /* 0x174 */ s32 maxEp;
    /* 0x178 */ s32 breakValue;
    /* 0x17C */ s32 maxBreak;
    /* 0x180 */ s32 unmodeled_180;
    /* 0x184 */ u8 unmodeled_184[0xC];
} DrawObject;

/* A reserve panel line seen through the value pairs it starts with: the views gReservePanelHpView and gReservePanelEpView start 0x160 and 0x170 bytes into the first line, so pair B of table A is the HP pair, pair A of table B the EP pair and pair B of table B the break pair. */
typedef struct DrawTableRecord {
    /* 0x00 */ s32 pairAFirst;
    /* 0x04 */ s32 pairASecond;
    /* 0x08 */ s32 pairBFirst;
    /* 0x0C */ s32 pairBSecond;
    /* 0x10 */ u8 unk_10[0x180];
} DrawTableRecord;

/* Zeroes one bar entry: position, length, alpha, fill, inner length and palette. */
void drawEntryReset(DrawEntry *drawEntry) {
    drawEntry->y = 0;
    drawEntry->x = 0;
    drawEntry->length = 0;
    drawEntry->alpha = 0;
    drawEntry->fill = 0;
    drawEntry->innerLength = 0;
    drawEntry->palette = 0;
}

/* Stores the screen position (x, y) of a bar. */
void drawEntrySetPosition(DrawEntry *drawEntry, s32 x, s32 y) {
    drawEntry->x = x;
    drawEntry->y = y;
}

/* Stores the length of a bar and its inner length, which is the length minus 2. */
void drawEntrySetLength(DrawEntry *drawEntry, s32 length) {
    drawEntry->length = length;
    drawEntry->innerLength = length - 2;
}

/* Stores the opacity of a bar. */
void drawEntrySetAlpha(DrawEntry *drawEntry, s32 alpha) {
    drawEntry->alpha = alpha;
}

/* Stores the filled length of a bar. */
void drawEntrySetScale(DrawEntry *drawEntry, s32 fill) {
    drawEntry->fill = fill;
}

/* Stores the palette of a bar. */
void drawEntrySetFlag(DrawEntry *drawEntry, s8 palette) {
    drawEntry->palette = palette;
}

#include "gs.h"
#include "main/pxy_packet_state.h"

extern u16 gRenderDepthBase[];
void njPlaneTintVectorSetRgba(f32 *color, s32 red, s32 green, s32 blue, s32 alpha);
void xglDirectQueueSubmitRef(void);

typedef struct GaugeGsRecord {
    u64 value;
    u64 address;
} GaugeGsRecord;

#define GAUGE_GS_PUT(cursor, registerValue, registerAddress) \
    (cursor)->value = (registerValue);                       \
    (cursor)->address = (registerAddress);                   \
    (cursor)++
#define GS_XYZF3 0x0D

/* Number of 16-byte GS records already queued in xglDirectQueueBuffer. */
static inline s32 gaugeQueueCount(void) {
    return QUEUE_COUNT;
}

/* Adds the quadwords written from queueStart up to recordCursor to the direct queue count. */
static inline void gaugeQueueCommit(GaugeGsRecord *recordCursor, GaugeGsRecord *queueStart) {
    QUEUE_COUNT += ((u32) recordCursor - (u32) queueStart) >> 4;
}

/* Draws one framed gauge bar entry into the direct GS queue: clamps its fill, picks the colours from the palette field,
 * queues the background frame and inner fill/highlight primitives, and draws the filled portion when fill > 0. */
s32 hudGaugeBarDraw(DrawEntry *drawEntry) {
    f32 fillColor[4];
    f32 topColor[4];
    f32 bottomColor[4];
    s32 frameAlpha;
    GaugeGsRecord *gaugeRecord;

    if (drawEntry->fill > drawEntry->innerLength) {
        drawEntry->fill = drawEntry->innerLength;
    }
    if (drawEntry->fill < 1.0f) {
        drawEntry->fill = 1.0f;
    }
    frameAlpha = (s32) drawEntry->alpha;
    switch (drawEntry->palette) {
    case 0:
        break;
    case 1:
        njPlaneTintVectorSetRgba(fillColor, 69, 129, 117, frameAlpha);
        njPlaneTintVectorSetRgba(topColor, 109, 167, 155, (s32) drawEntry->alpha);
        njPlaneTintVectorSetRgba(bottomColor, 34, 64, 58, (s32) drawEntry->alpha);
        if (frameAlpha > 48) {
            frameAlpha = 48;
        }
        break;
    case 2:
        njPlaneTintVectorSetRgba(fillColor, 80, 82, 150, frameAlpha);
        njPlaneTintVectorSetRgba(topColor, 126, 128, 194, (s32) drawEntry->alpha);
        njPlaneTintVectorSetRgba(bottomColor, 40, 41, 75, (s32) drawEntry->alpha);
        if (frameAlpha > 48) {
            frameAlpha = 48;
        }
        break;
    case 3:
        njPlaneTintVectorSetRgba(fillColor, 115, 71, 80, frameAlpha);
        njPlaneTintVectorSetRgba(topColor, 149, 88, 100, (s32) drawEntry->alpha);
        njPlaneTintVectorSetRgba(bottomColor, 72, 50, 55, (s32) drawEntry->alpha);
        if (frameAlpha > 56) {
            frameAlpha = 56;
        }
        break;
    }
    nmlPacketGsInit();
    gaugeRecord = (GaugeGsRecord *) &xglDirectQueueBuffer[gaugeQueueCount()];
    {
        GaugeGsRecord *queueStart = gaugeRecord;
        s32 x;
        s32 y;
        s32 right;
        u64 fillRgb;
        u64 topRgb;
        u64 bottomRgb;
        u64 edgeX;
        u64 left;
        f32 fill;

        GAUGE_GS_PUT(gaugeRecord, GS_SET_SCISSOR(0, 0x1FF, 0, 0x1BF), GS_SCISSOR_1);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_CLAMP(GS_CLAMP, GS_CLAMP, 0, 0, 0, 0), GS_CLAMP_1);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_TEST(1, 1, 0, 0, 0, 0, 1, 1), GS_TEST_1);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_ZBUF(gRenderDepthBase[0], GS_PSMCT24, 0), GS_ZBUF_1);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_ALPHA(0, 1, 0, 1, 0x80), GS_ALPHA_1);
        GAUGE_GS_PUT(gaugeRecord, GS_PRIM_SPRITE_ABE, GS_PRIM);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_RGBAQ(0, 0, 0, (u64) drawEntry->alpha, 1), GS_RGBAQ);
        x = drawEntry->x;
        y = drawEntry->y << 4;
        right = x + drawEntry->length;
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ((x << 4) + 0x7000, y + 0x7200, 0xFFFF00), GS_XYZF3);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ((right << 4) + 0x7000, y + 0x7280, 0xFFFF00), GS_XYZ2);
        left = (x << 4) + 0x7010;
        GAUGE_GS_PUT(gaugeRecord, GS_PRIM_SPRITE_ABE, GS_PRIM);
        {
            u64 red = (u64) fillColor[0] | ((u64) 1 << 32);
            u64 blue = (u64) fillColor[2] << 16;
            fillRgb = red | (blue | ((u64) fillColor[1] << 8));
        }
        GAUGE_GS_PUT(gaugeRecord, fillRgb | ((u64) frameAlpha << 24), GS_RGBAQ);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(left, y + 0x7210, 0xFFFF00), GS_XYZF3);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ((right << 4) + 0x6FF0, y + 0x7270, 0xFFFF00), GS_XYZ2);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_PRIM(GS_PRIM_LINE, 0, 0, 0, 1, 0, 0, 0, 0), GS_PRIM);
        {
            u64 red = (u64) topColor[0] | ((u64) 1 << 32);
            u64 blue = (u64) topColor[2] << 16;
            topRgb = red | (blue | ((u64) topColor[1] << 8));
        }
        GAUGE_GS_PUT(gaugeRecord, topRgb | ((u64) frameAlpha << 24), GS_RGBAQ);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(left, y + 0x7210, 0xFFFF00), GS_XYZF3);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ((right << 4) + 0x6FF0, y + 0x7210, 0xFFFF00), GS_XYZ2);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_PRIM(GS_PRIM_LINE, 0, 0, 0, 1, 0, 0, 0, 0), GS_PRIM);
        {
            u64 red = (u64) bottomColor[0] | ((u64) 1 << 32);
            u64 blue = (u64) bottomColor[2] << 16;
            bottomRgb = red | (blue | ((u64) bottomColor[1] << 8));
        }
        GAUGE_GS_PUT(gaugeRecord, bottomRgb | ((u64) frameAlpha << 24), GS_RGBAQ);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(left, y + 0x7270, 0xFFFF00), GS_XYZF3);
        GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ((right << 4) + 0x6FF0, y + 0x7270, 0xFFFF00), GS_XYZ2);
        fill = drawEntry->fill;
        if (fill > 0.0f) {
            GAUGE_GS_PUT(gaugeRecord, GS_PRIM_SPRITE_ABE, GS_PRIM);
            GAUGE_GS_PUT(gaugeRecord, fillRgb | ((u64) fillColor[3] << 24), GS_RGBAQ);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(left, y + 0x7210, 0xFFFF00), GS_XYZF3);
            edgeX = (u64) (((f32) (x + 1) + fill + 1792.0f) * 16.0f);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(edgeX, y + 0x7270, 0xFFFF00), GS_XYZ2);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_PRIM(GS_PRIM_LINE, 0, 0, 0, 1, 0, 0, 0, 0), GS_PRIM);
            GAUGE_GS_PUT(gaugeRecord, topRgb | ((u64) topColor[3] << 24), GS_RGBAQ);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(left, y + 0x7220, 0xFFFF00), GS_XYZF3);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(edgeX, y + 0x7220, 0xFFFF00), GS_XYZ2);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_PRIM(GS_PRIM_LINE, 0, 0, 0, 1, 0, 0, 0, 0), GS_PRIM);
            GAUGE_GS_PUT(gaugeRecord, bottomRgb | ((u64) bottomColor[3] << 24), GS_RGBAQ);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(left, y + 0x7260, 0xFFFF00), GS_XYZF3);
            GAUGE_GS_PUT(gaugeRecord, GS_SET_XYZ(edgeX, y + 0x7260, 0xFFFF00), GS_XYZ2);
        }
        gaugeQueueCommit(gaugeRecord, queueStart);
    }
    xglDirectQueueSubmitRef();
}

#include "main/selectPanel.h"

void njPlaneInit(NjPlane *plane);
void njPlaneSetMode(NjPlane *plane, s32 count);
void njPlaneSetTintWord(void *plane, unsigned long long color);
void njStringReset(void *string);
void njStringSetFlags(void *string, s32 flags);

/* Initialises the action banner block gActionBannerPlanes: frame pieces 0-8 (tint 0x80808080, slots 5-8 in mode 4), the tinted
 * glow pieces 9-17 and the text string slot 18, then clears the clear vector and sets the 256x112 extent. */
void actionBannerInit(void) {
    DrawPlaneBlock *planeBlock;
    f32 zeroConst;

    planeBlock = &gActionBannerPlanes;
    zeroConst = 0.0f;
    planeBlock->extentY = zeroConst;
    planeBlock->extentX = zeroConst;
    njPlaneInit(&planeBlock->planeSlots[0].plane);
    njPlaneInit(&planeBlock->planeSlots[1].plane);
    njPlaneInit(&planeBlock->planeSlots[2].plane);
    njPlaneInit(&planeBlock->planeSlots[3].plane);
    njPlaneInit(&planeBlock->planeSlots[4].plane);
    njPlaneInit(&planeBlock->planeSlots[5].plane);
    njPlaneSetMode(&planeBlock->planeSlots[5].plane, 4);
    njPlaneInit(&planeBlock->planeSlots[6].plane);
    njPlaneSetMode(&planeBlock->planeSlots[6].plane, 4);
    njPlaneInit(&planeBlock->planeSlots[7].plane);
    njPlaneSetMode(&planeBlock->planeSlots[7].plane, 4);
    njPlaneInit(&planeBlock->planeSlots[8].plane);
    njPlaneSetMode(&planeBlock->planeSlots[8].plane, 4);
    njPlaneSetTintWord(&planeBlock->planeSlots[0].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[1].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[2].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[3].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[4].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[5].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[6].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[7].plane, 0x80808080);
    njPlaneSetTintWord(&planeBlock->planeSlots[8].plane, 0x80808080);
    njPlaneInit(&planeBlock->planeSlots[9].plane);
    njPlaneSetTint(&planeBlock->planeSlots[9].plane, 153.0f, 153.0f, 153.0f);
    njPlaneSetMode(&planeBlock->planeSlots[9].plane, 32);
    njPlaneInit(&planeBlock->planeSlots[17].plane);
    njPlaneSetTint(&planeBlock->planeSlots[17].plane, 153.0f, 153.0f, 153.0f);
    njPlaneSetMode(&planeBlock->planeSlots[17].plane, 36);
    njPlaneInit(&planeBlock->planeSlots[10].plane);
    njPlaneSetTint(&planeBlock->planeSlots[10].plane, 204.0f, 204.0f, 204.0f);
    njPlaneSetMode(&planeBlock->planeSlots[10].plane, 32);
    njPlaneInit(&planeBlock->planeSlots[16].plane);
    njPlaneSetTint(&planeBlock->planeSlots[16].plane, 204.0f, 204.0f, 204.0f);
    njPlaneSetMode(&planeBlock->planeSlots[16].plane, 36);
    njPlaneInit(&planeBlock->planeSlots[11].plane);
    njPlaneSetTint(&planeBlock->planeSlots[11].plane, 255.0f, 255.0f, 255.0f);
    njPlaneSetMode(&planeBlock->planeSlots[11].plane, 32);
    njPlaneInit(&planeBlock->planeSlots[15].plane);
    njPlaneSetTint(&planeBlock->planeSlots[15].plane, 255.0f, 255.0f, 255.0f);
    njPlaneSetMode(&planeBlock->planeSlots[15].plane, 36);
    njPlaneInit(&planeBlock->planeSlots[12].plane);
    njPlaneSetTint(&planeBlock->planeSlots[12].plane, 255.0f, 255.0f, 255.0f);
    njPlaneSetMode(&planeBlock->planeSlots[12].plane, 32);
    njPlaneInit(&planeBlock->planeSlots[14].plane);
    njPlaneSetTint(&planeBlock->planeSlots[14].plane, 255.0f, 255.0f, 255.0f);
    njPlaneSetMode(&planeBlock->planeSlots[14].plane, 36);
    njPlaneInit(&planeBlock->planeSlots[13].plane);
    njPlaneSetTint(&planeBlock->planeSlots[13].plane, 255.0f, 255.0f, 255.0f);
    njPlaneSetMode(&planeBlock->planeSlots[13].plane, 32);
    njStringReset(&planeBlock->planeSlots[18].plane);
    njStringSetFlags(&planeBlock->planeSlots[18].plane, 0x88C);
    planeBlock->clearVector[0] = zeroConst;
    planeBlock->clearVector[1] = zeroConst;
    planeBlock->clearVector[2] = zeroConst;
    planeBlock->clearVector[3] = zeroConst;
    planeBlock->stateWord = 0;
    planeBlock->extentX = 256.0f;
    planeBlock->extentY = 112.0f;
}

typedef struct ActionBannerLayout {
    /* 0x000 */ f32 posX;
    /* 0x004 */ f32 posY;
    /* 0x008 */ s32 frameWidth;
    /* 0x00C */ s32 pieceHeight;
    /* 0x010 */ u8 planes[18][0xC0];
    /* 0xD90 */ u8 stringBlock[0xE8B - 0xD90];
    /* 0xE8B */ u8 lineCount;
    /* 0xE8C */ u8 unmodeled_E8C[0xE90 - 0xE8C];
    /* 0xE90 */ f32 level0;
    /* 0xE94 */ f32 level1;
    /* 0xE98 */ f32 level2;
    /* 0xE9C */ f32 level3;
    /* 0xEA0 */ s32 frame;
} ActionBannerLayout;

#define gActionBannerLayout (*(ActionBannerLayout *) &gActionBannerPlanes)

s32 njStringLayoutAll(void *);
s32 njStringSetLineText(u8 *, s32);
void njStringSetPosition(void *string, f32 x, f32 y);
void njPlaneSetOffset(void *plane, f32 x, f32 y);
void njPlaneSetSize(void *plane, f32 x, f32 y);

/* Sets the text of the action banner block gActionBannerPlanes (gActionBannerLayout): stores it in the line-API string, measures it,
 * sets frameWidth (even text width + 64) and pieceHeight (24 per line), places the frame pieces 0-8 and the glow pieces 9-17
 * around posX/posY, sets their sizes and tints, and clears the fade values and frame. Does nothing when text is 0. */
void actionBannerSetText(s32 text) {
    if (text != 0) {
        njStringSetLineText(gActionBannerLayout.stringBlock, text);
        gActionBannerLayout.frameWidth = njStringLayoutAll(gActionBannerLayout.stringBlock);
        if (gActionBannerLayout.frameWidth & 1) {
            gActionBannerLayout.frameWidth = gActionBannerLayout.frameWidth - 1;
        }
        gActionBannerLayout.frameWidth += 0x40;
        gActionBannerLayout.pieceHeight = gActionBannerLayout.lineCount * 0x18;
        njStringSetPosition(gActionBannerLayout.stringBlock, gActionBannerLayout.posX,
                            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[0],
            (((gActionBannerLayout.posX - (f32) (gActionBannerLayout.frameWidth / 2)) -
              10.0f) -
             18.0f) +
                1.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[1],
            (((gActionBannerLayout.posX - (f32) (gActionBannerLayout.frameWidth / 2)) -
              10.0f) -
             12.0f) +
                1.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[2],
            (((gActionBannerLayout.posX - (f32) (gActionBannerLayout.frameWidth / 2)) -
              10.0f) -
             6.0f) +
                1.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[3],
            (gActionBannerLayout.posX - (f32) (gActionBannerLayout.frameWidth / 2)) -
                10.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[5],
            (gActionBannerLayout.posX + (f32) (gActionBannerLayout.frameWidth / 2)) - 4.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[6],
            (((gActionBannerLayout.posX + (f32) (gActionBannerLayout.frameWidth / 2)) -
              4.0f) +
             6.0f) -
                4.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[7],
            (((gActionBannerLayout.posX + (f32) (gActionBannerLayout.frameWidth / 2)) -
              4.0f) +
             12.0f) -
                4.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[8],
            (((gActionBannerLayout.posX + (f32) (gActionBannerLayout.frameWidth / 2)) -
              4.0f) +
             18.0f) -
                4.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[4],
            (gActionBannerLayout.posX - (f32) (gActionBannerLayout.frameWidth / 2)) + 3.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetSize(gActionBannerLayout.planes[0], 16.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[1], 16.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[2], 16.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[3], 13.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[5], 13.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[6], 16.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[7], 16.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[8], 16.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[4],
                         (f32) (gActionBannerLayout.frameWidth - 7),
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetOffset(
            gActionBannerLayout.planes[9],
            (((gActionBannerLayout.posX - (f32) (gActionBannerLayout.frameWidth / 2)) -
              10.0f) -
             18.0f) +
                1.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[10],
            (((gActionBannerLayout.posX - (f32) (gActionBannerLayout.frameWidth / 2)) -
              10.0f) -
             12.0f) +
                1.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[11],
            (((gActionBannerLayout.posX - (f32) (gActionBannerLayout.frameWidth / 2)) -
              10.0f) -
             6.0f) +
                1.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[12],
            (gActionBannerLayout.posX - (f32) (gActionBannerLayout.frameWidth / 2)) -
                10.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[14],
            (gActionBannerLayout.posX + (f32) (gActionBannerLayout.frameWidth / 2)) - 4.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[15],
            (((gActionBannerLayout.posX + (f32) (gActionBannerLayout.frameWidth / 2)) -
              4.0f) +
             6.0f) -
                4.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[16],
            (((gActionBannerLayout.posX + (f32) (gActionBannerLayout.frameWidth / 2)) -
              4.0f) +
             12.0f) -
                4.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[17],
            (((gActionBannerLayout.posX + (f32) (gActionBannerLayout.frameWidth / 2)) -
              4.0f) +
             18.0f) -
                4.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetOffset(
            gActionBannerLayout.planes[13],
            (gActionBannerLayout.posX - (f32) (gActionBannerLayout.frameWidth / 2)) + 3.0f,
            gActionBannerLayout.posY - 12.0f);
        njPlaneSetSize(gActionBannerLayout.planes[9], 16.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[10], 16.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[11], 16.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[12], 13.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[14], 13.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[15], 16.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[16], 16.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[17], 16.0f,
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetSize(gActionBannerLayout.planes[13],
                         (f32) (gActionBannerLayout.frameWidth - 7),
                         (f32) gActionBannerLayout.pieceHeight);
        njPlaneSetTintWord(gActionBannerLayout.planes[0], 0x80808080);
        njPlaneSetTintWord(gActionBannerLayout.planes[1], 0x80808080);
        njPlaneSetTintWord(gActionBannerLayout.planes[2], 0x80808080);
        njPlaneSetTintWord(gActionBannerLayout.planes[3], 0x80808080);
        njPlaneSetTintWord(gActionBannerLayout.planes[4], 0x80808080);
        njPlaneSetTintWord(gActionBannerLayout.planes[5], 0x80808080);
        njPlaneSetTintWord(gActionBannerLayout.planes[6], 0x80808080);
        njPlaneSetTintWord(gActionBannerLayout.planes[7], 0x80808080);
        njPlaneSetTintWord(gActionBannerLayout.planes[8], 0x80808080);
        njPlaneSetTint(gActionBannerLayout.planes[9], 153.0f, 153.0f, 153.0f);
        njPlaneSetTint(gActionBannerLayout.planes[17], 153.0f, 153.0f, 153.0f);
        njPlaneSetTint(gActionBannerLayout.planes[10], 204.0f, 204.0f, 204.0f);
        njPlaneSetTint(gActionBannerLayout.planes[16], 204.0f, 204.0f, 204.0f);
        njPlaneSetTint(gActionBannerLayout.planes[11], 255.0f, 255.0f, 255.0f);
        njPlaneSetTint(gActionBannerLayout.planes[15], 255.0f, 255.0f, 255.0f);
        njPlaneSetTint(gActionBannerLayout.planes[12], 255.0f, 255.0f, 255.0f);
        njPlaneSetTint(gActionBannerLayout.planes[14], 255.0f, 255.0f, 255.0f);
        njPlaneSetTint(gActionBannerLayout.planes[13], 255.0f, 255.0f, 255.0f);
        gActionBannerLayout.level0 = 0.0f;
        gActionBannerLayout.level1 = 0.0f;
        gActionBannerLayout.level2 = 0.0f;
        gActionBannerLayout.level3 = 0.0f;
        gActionBannerLayout.frame = 0;
    }
}

extern unsigned char gActionBannerColour[];

/* Stores the banner colour kind (1, 2 or other) as the first byte of gActionBannerColour. */
void actionBannerSetColour(s32 bannerColour) {
    gActionBannerColour[0] = bannerColour;
}

extern unsigned char gActionBannerIconBytes[];

/* Stores the banner icon mode (1, 2 or 3 selects icon 7, 8 or 9) as the first byte of gActionBannerIconBytes. */
void actionBannerSetIcon(s32 bannerIcon) {
    gActionBannerIconBytes[0] = bannerIcon;
}

typedef struct ActionBannerFade {
    /* 0x000 */ u8 unmodeled_000[0xD90];
    /* 0xD90 */ u8 header[0x100];
    /* 0xE90 */ f32 level0;
    /* 0xE94 */ f32 level1;
    /* 0xE98 */ f32 level2;
    /* 0xE9C */ f32 level3;
    /* 0xEA0 */ s32 frame;
} ActionBannerFade;

#define gActionBannerFade (*(ActionBannerFade *) &gActionBannerPlanes)

/* Per-frame fade-in of the action banner (gActionBannerFade), run only while its text is set: while frame is
 * below 60, level0 rises to 128, level1-3 follow frame with a 2-frame offset each and clamp to 0..128; then
 * frame advances. Once frame reaches 60 the four levels are cleared and the banner vanishes. */
void actionBannerFadeUpdate(void) {
    if (njStringLayoutAll(gActionBannerFade.header) == 0) {
        return;
    }
    if ((f32) gActionBannerFade.frame < 60.0f) {
        gActionBannerFade.level0 = gActionBannerFade.level0 + 42.666668f;
        if (gActionBannerFade.level0 > 128.0f) {
            gActionBannerFade.level0 = 128.0f;
        }
        gActionBannerFade.level1 =
            ((((f32) gActionBannerFade.frame - 3.0f) - 0.0f) + 1.0f) * 64.0f;
        if (gActionBannerFade.level1 < 0.0f) {
            gActionBannerFade.level1 = 0.0f;
        }
        if (gActionBannerFade.level1 > 128.0f) {
            gActionBannerFade.level1 = 128.0f;
        }
        gActionBannerFade.level2 =
            ((((f32) gActionBannerFade.frame - 3.0f) - 2.0f) + 1.0f) * 64.0f;
        if (gActionBannerFade.level2 < 0.0f) {
            gActionBannerFade.level2 = 0.0f;
        }
        if (gActionBannerFade.level2 > 128.0f) {
            gActionBannerFade.level2 = 128.0f;
        }
        gActionBannerFade.level3 =
            ((((f32) gActionBannerFade.frame - 3.0f) - 4.0f) + 1.0f) * 64.0f;
        if (gActionBannerFade.level3 < 0.0f) {
            gActionBannerFade.level3 = 0.0f;
        }
        if (gActionBannerFade.level3 > 128.0f) {
            gActionBannerFade.level3 = 128.0f;
        }
        gActionBannerFade.frame = gActionBannerFade.frame + 1;
    } else {
        gActionBannerFade.level0 = 0.0f;
        gActionBannerFade.level1 = 0.0f;
        gActionBannerFade.level2 = 0.0f;
        gActionBannerFade.level3 = 0.0f;
    }
}

typedef struct ActionBanner {
    /* 0x000 */ f32 posX;
    /* 0x004 */ f32 posY;
    /* 0x008 */ u8 unmodeled_008[0x6C8];
    /* 0x6D0 */ u8 glowPieces[9][0xC0];
    /* 0xD90 */ u8 header[0x100];
    /* 0xE90 */ f32 fade[4];
    /* 0xEA0 */ s32 stage;
    /* 0xEA4 */ s8 kind;
    /* 0xEA5 */ u8 kindByte;
} ActionBanner;

#define gActionBanner (*(ActionBanner *) &gActionBannerPlanes)

s32 fontQueueColorState(s32 value);
void njPlaneDrawGlyph(u8 *target, s32 a, s32 b);
float xglSin(float angle);

/* Action banner glow: while gActionBanner.header is set, four passes compute sin(step * pi/6) (step = stage minus 9, 7, 5 or 3, clamped
 * to 0..6) scaled to an alpha byte and write the banner colours of kind 1, 2 or 0/other onto the glow piece pairs 0/8,
 * 1/7, 2/6 and 3/4/5, then njPlaneDrawGlyph runs on glowPieces 0-8 with arguments 0x84-0x86. */
void actionBannerDrawGlow(void) {
    s32 sinStep;
    s32 alpha;

    if (njStringLayoutAll(gActionBanner.header) != 0) {
        fontQueueColorState(0x80808080);

        sinStep = (s32) (((f32) gActionBanner.stage - 6.0f) - 3.0f);
        if (sinStep < 0) {
            sinStep = 0;
        }
        if (sinStep >= 7) {
            sinStep = 6;
        }
        alpha = (s32) (xglSin((f32) sinStep * 0.5235987902f) * 128.0f * 0.6f);
        switch (gActionBanner.kind) {
        case 1:
            njPlaneSetTintWord(gActionBanner.glowPieces[0],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gActionBanner.glowPieces[8],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gActionBanner.glowPieces[0],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gActionBanner.glowPieces[8],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gActionBanner.glowPieces[0],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gActionBanner.glowPieces[8],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        sinStep = (s32) (((f32) gActionBanner.stage - 4.0f) - 3.0f);
        if (sinStep < 0) {
            sinStep = 0;
        }
        if (sinStep >= 7) {
            sinStep = 6;
        }
        alpha = (s32) (xglSin((f32) sinStep * 0.5235987902f) * 128.0f * 0.8f);
        switch (gActionBanner.kind) {
        case 1:
            njPlaneSetTintWord(gActionBanner.glowPieces[1],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gActionBanner.glowPieces[7],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gActionBanner.glowPieces[1],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gActionBanner.glowPieces[7],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gActionBanner.glowPieces[1],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gActionBanner.glowPieces[7],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        sinStep = (s32) (((f32) gActionBanner.stage - 2.0f) - 3.0f);
        if (sinStep < 0) {
            sinStep = 0;
        }
        if (sinStep >= 7) {
            sinStep = 6;
        }
        alpha = (s32) (xglSin((f32) sinStep * 0.5235987902f) * 128.0f);
        switch (gActionBanner.kind) {
        case 1:
            njPlaneSetTintWord(gActionBanner.glowPieces[2],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gActionBanner.glowPieces[6],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gActionBanner.glowPieces[2],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gActionBanner.glowPieces[6],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gActionBanner.glowPieces[2],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gActionBanner.glowPieces[6],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        sinStep = (s32) ((f32) gActionBanner.stage - 3.0f);
        if (sinStep < 0) {
            sinStep = 0;
        }
        if (sinStep >= 7) {
            sinStep = 6;
        }
        alpha = (s32) (xglSin((f32) sinStep * 0.5235987902f) * 128.0f);
        switch (gActionBanner.kind) {
        case 1:
            njPlaneSetTintWord(gActionBanner.glowPieces[3],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gActionBanner.glowPieces[4],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gActionBanner.glowPieces[5],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gActionBanner.glowPieces[3],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gActionBanner.glowPieces[5],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gActionBanner.glowPieces[4],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gActionBanner.glowPieces[3],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gActionBanner.glowPieces[5],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gActionBanner.glowPieces[4],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        njPlaneDrawGlyph(gActionBanner.glowPieces[0], 0x86, 0);
        njPlaneDrawGlyph(gActionBanner.glowPieces[8], 0x86, 0);
        njPlaneDrawGlyph(gActionBanner.glowPieces[1], 0x86, 0);
        njPlaneDrawGlyph(gActionBanner.glowPieces[7], 0x86, 0);
        njPlaneDrawGlyph(gActionBanner.glowPieces[2], 0x86, 0);
        njPlaneDrawGlyph(gActionBanner.glowPieces[6], 0x86, 0);
        njPlaneDrawGlyph(gActionBanner.glowPieces[3], 0x85, 0);
        njPlaneDrawGlyph(gActionBanner.glowPieces[5], 0x85, 0);
        njPlaneDrawGlyph(gActionBanner.glowPieces[4], 0x84, 0);
    }
}

typedef struct ActionBannerView {
    /* 0x000 */ f32 posX;
    /* 0x004 */ f32 posY;
    /* 0x008 */ u8 unmodeled_008[0x8];
    /* 0x010 */ u8 framePieces[9][0xC0];
    /* 0x6D0 */ u8 glowPieces[9][0xC0];
    /* 0xD90 */ u8 header[0x100];
    /* 0xE90 */ f32 fade[4];
    /* 0xEA0 */ s32 stage;
    /* 0xEA4 */ s8 kind;
    /* 0xEA5 */ s8 mode;
} ActionBannerView;

#define gActionBannerView (*(ActionBannerView *) &gActionBannerPlanes)

typedef struct DrawCallParams {
    s32 x;
    s32 y;
    s32 z;
    s32 iconSize;
    s32 unmodeled_10[4];
    f32 alpha;
    s32 icon;
} DrawCallParams;

s32 njStringDraw(u8 *);
void njStringSetAlpha(u8 *, s32);
void hudLabelDraw(DrawCallParams *params);

/* Draws the action banner: while gActionBannerView.header is set, colours the frame pieces 0-8 (alpha from fade[3..0], banner colour from kind), sets the
 * header alpha, runs actionBannerDrawGlow and draws the mode icon (mode 1, 2 or 3 = icon 7, 8 or 9) at x = min(posX,
 * posX - (5 - stage) * 30), y = posY - 24. */
void actionBannerDraw(void) {
    s32 alpha;
    DrawCallParams iconParams;

    if (njStringLayoutAll(gActionBannerView.header) != 0) {
        fontQueueColorState(0x80808080);

        alpha = (s32) gActionBannerView.fade[3];
        if (0.6f * 0.8f * 128.0f < (f32) alpha) {
            alpha = 61;
        }
        switch (gActionBannerView.kind) {
        case 1:
            njPlaneSetTintWord(gActionBannerView.framePieces[0],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gActionBannerView.framePieces[8],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gActionBannerView.framePieces[0],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gActionBannerView.framePieces[8],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gActionBannerView.framePieces[0],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gActionBannerView.framePieces[8],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        alpha = (s32) gActionBannerView.fade[2];
        if (0.8f * 0.8f * 128.0f < (f32) alpha) {
            alpha = 81;
        }
        switch (gActionBannerView.kind) {
        case 1:
            njPlaneSetTintWord(gActionBannerView.framePieces[1],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gActionBannerView.framePieces[7],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gActionBannerView.framePieces[1],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gActionBannerView.framePieces[7],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gActionBannerView.framePieces[1],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gActionBannerView.framePieces[7],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        alpha = (s32) gActionBannerView.fade[1];
        if (0.8f * 128.0f < (f32) alpha) {
            alpha = 102;
        }
        switch (gActionBannerView.kind) {
        case 1:
            njPlaneSetTintWord(gActionBannerView.framePieces[2],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gActionBannerView.framePieces[6],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gActionBannerView.framePieces[2],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gActionBannerView.framePieces[6],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gActionBannerView.framePieces[2],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gActionBannerView.framePieces[6],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        alpha = (s32) gActionBannerView.fade[0];
        if (102.4f < (f32) alpha) {
            alpha = 102;
        }
        switch (gActionBannerView.kind) {
        case 1:
            njPlaneSetTintWord(gActionBannerView.framePieces[3],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gActionBannerView.framePieces[5],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            njPlaneSetTintWord(gActionBannerView.framePieces[4],
                          ((unsigned long long) alpha << 0x18) | 0x453050);
            break;
        case 2:
            njPlaneSetTintWord(gActionBannerView.framePieces[3],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gActionBannerView.framePieces[5],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            njPlaneSetTintWord(gActionBannerView.framePieces[4],
                          ((unsigned long long) alpha << 0x18) | 0x544C2C);
            break;
        case 0:
        default:
            njPlaneSetTintWord(gActionBannerView.framePieces[3],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gActionBannerView.framePieces[5],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            njPlaneSetTintWord(gActionBannerView.framePieces[4],
                          ((unsigned long long) alpha << 0x18) | 0x2B3A54);
            break;
        }

        njStringSetAlpha(gActionBannerView.header,
                         (s32) gActionBannerView.fade[0]);
        njPlaneDrawGlyph(gActionBannerView.framePieces[0], 0x86, 0);
        njPlaneDrawGlyph(gActionBannerView.framePieces[8], 0x86, 0);
        njPlaneDrawGlyph(gActionBannerView.framePieces[1], 0x86, 0);
        njPlaneDrawGlyph(gActionBannerView.framePieces[7], 0x86, 0);
        njPlaneDrawGlyph(gActionBannerView.framePieces[2], 0x86, 0);
        njPlaneDrawGlyph(gActionBannerView.framePieces[6], 0x86, 0);
        njPlaneDrawGlyph(gActionBannerView.framePieces[3], 0x85, 0);
        njPlaneDrawGlyph(gActionBannerView.framePieces[5], 0x85, 0);
        njPlaneDrawGlyph(gActionBannerView.framePieces[4], 0x84, 0);
        njStringDraw(gActionBannerView.header);
        actionBannerDrawGlow();

        alpha = (s32) (gActionBannerView.posX -
                       ((5.0f - (f32) gActionBannerView.stage) * 30.0f));
        if (gActionBannerView.posX < (f32) alpha) {
            alpha = (s32) gActionBannerView.posX;
        }
        if (gActionBannerView.mode == 1) {
            iconParams.x = alpha;
            iconParams.y = (s32) (gActionBannerView.posY - 24.0f);
            iconParams.z = 0;
            iconParams.iconSize = 18;
            iconParams.alpha = gActionBannerView.fade[0];
            iconParams.icon = 7;
            hudLabelDraw(&iconParams);
        }
        if (gActionBannerView.mode == 2) {
            iconParams.x = alpha;
            iconParams.y = (s32) (gActionBannerView.posY - 24.0f);
            iconParams.z = 0;
            iconParams.iconSize = 18;
            iconParams.alpha = gActionBannerView.fade[0];
            iconParams.icon = 8;
            hudLabelDraw(&iconParams);
        }
        if (gActionBannerView.mode == 3) {
            iconParams.x = alpha;
            iconParams.y = (s32) (gActionBannerView.posY - 24.0f);
            iconParams.icon = 9;
            iconParams.alpha = gActionBannerView.fade[0];
            iconParams.z = 0;
            iconParams.iconSize = 18;
            hudLabelDraw(&iconParams);
        }
    }
}

void njStringSetZoom(u8 *stringHeader, s32 zoomX, s32 zoomY);

/* Resets a reserve panel line to zero: position and values, the header string (flags 2060, zoom 14x14) and the
 * three bars. */
void drawObjectReset(DrawObject *drawObject) {
    drawObject->posX = drawObject->posY = 0.0f;
    drawObject->maxBreak = 0;
    drawObject->breakValue = 0;
    drawObject->maxEp = 0;
    drawObject->ep = 0;
    drawObject->maxHp = 0;
    drawObject->hp = 0;
    drawObject->unmodeled_180 = 0;
    njStringReset(drawObject->stringHeader);
    njStringSetFlags(drawObject->stringHeader, 2060);
    njStringSetZoom(drawObject->stringHeader, 14, 14);
    drawEntryReset(&drawObject->leftEntry);
    drawEntryReset(&drawObject->middleEntry);
    drawEntryReset(&drawObject->rightEntry);
}

/* Sets the line position (x, y) and rebuilds its three bars: break (length 54, palette 3) at x + 139,
 * HP (length 65, palette 1) at x + 199 and EP (length 54, palette 2) at x + 270, all on the row y + 13. kept:
 * rowY is assigned inside the first call argument; splitting it out is NOTSTRICT. */
void drawObjectSetPosition(DrawObject *drawObject, f32 x, f32 y) {
    s32 rowY;

    drawObject->posX = x;
    drawObject->posY = y;
    njStringSetPosition(drawObject->stringHeader, x + 9.0f, y);
    drawEntrySetPosition(&drawObject->leftEntry, (s32) (x + 139.0f), rowY = (s32) (y + 13.0f));
    drawEntrySetLength(&drawObject->leftEntry, 54);
    drawEntrySetFlag(&drawObject->leftEntry, 3);
    drawEntryReset(&drawObject->middleEntry);
    drawEntrySetPosition(&drawObject->middleEntry, (s32) (x + 199.0f), rowY);
    drawEntrySetLength(&drawObject->middleEntry, 65);
    drawEntrySetFlag(&drawObject->middleEntry, 1);
    drawEntryReset(&drawObject->rightEntry);
    drawEntrySetPosition(&drawObject->rightEntry, (s32) (x + 270.0f), rowY);
    drawEntrySetLength(&drawObject->rightEntry, 54);
    drawEntrySetFlag(&drawObject->rightEntry, 2);
}

/* For each of the three bars whose maximum is positive, sets its fill to value / max times its
 * bar length (54, 65, 54), at least 1. */
void drawObjectUpdateScales(DrawObject *drawObject) {
    f32 fill;
    f32 barValue;
    f32 barMax;

    if (drawObject->maxBreak > 0) {
        barValue = (f32) drawObject->breakValue;
        barMax = (f32) drawObject->maxBreak;
        fill = barValue / barMax * 54.0f;
        if (fill < 1.0f) {
            fill = 1.0f;
        }
        if (fill <= 0.0f) {
            fill = 0.0f;
        }
        drawEntrySetScale(&drawObject->leftEntry, (s32) fill);
    }
    if (drawObject->maxHp > 0) {
        barValue = (f32) drawObject->hp;
        barMax = (f32) drawObject->maxHp;
        fill = barValue / barMax * 65.0f;
        if (fill < 1.0f) {
            fill = 1.0f;
        }
        if (fill <= 0.0f) {
            fill = 0.0f;
        }
        drawEntrySetScale(&drawObject->middleEntry, (s32) fill);
    }
    if (drawObject->maxEp > 0) {
        barValue = (f32) drawObject->ep;
        barMax = (f32) drawObject->maxEp;
        fill = barValue / barMax * 54.0f;
        if (fill < 1.0f) {
            fill = 1.0f;
        }
        if (fill <= 0.0f) {
            fill = 0.0f;
        }
        drawEntrySetScale(&drawObject->rightEntry, (s32) fill);
    }
}

s32 xglFontDrawStringScaled(s32 startX, s32 startY, s8 *text, s32 scale);
s32 xglFontDrawDigits(s32, s32, s32, s32);
void drawEntrySetAlpha(DrawEntry *drawEntry, s32 alpha);
/* Draws one framed gauge bar entry into the direct GS queue: clamps its fill, picks the colours from the palette field, * queues the background frame and inner fill/highlight primitives, and draws the filled portion when fill > 0. */ s32 hudGaugeBarDraw(DrawEntry *drawEntry);
s32 hudTextLookup(s32 index);

/* Draws one reserve panel line: its three bars (break, HP, EP), the three bar labels (hudTextLookup 2, 0 and 1), the
 * digit readouts of hp and ep, and the name string. */
void drawObjectRefresh(DrawObject *drawObject) {
    DrawEntry *leftEntry;
    DrawEntry *middleEntry;
    u8 *stringHeader;
    DrawEntry *rightEntry;
    s32 leftSpriteIndex;
    s32 middleSpriteIndex;
    s32 rightSpriteIndex;

    leftEntry = &drawObject->leftEntry;
    middleEntry = &drawObject->middleEntry;
    stringHeader = drawObject->stringHeader;
    drawEntrySetAlpha(leftEntry, 0x80);
    rightEntry = &drawObject->rightEntry;
    drawEntrySetAlpha(middleEntry, 0x80);
    drawEntrySetAlpha(rightEntry, 0x80);
    hudGaugeBarDraw(leftEntry);
    hudGaugeBarDraw(middleEntry);
    hudGaugeBarDraw(rightEntry);
    fontQueueColorState(0x80322955);
    leftSpriteIndex = hudTextLookup(2);
    xglFontDrawStringScaled((((s32) drawObject->posX * 0x10) + 0x78A8) & 0xFFF8,
                            (((s32) drawObject->posY * 0x10) + 0x7228) & 0xFFF8, leftSpriteIndex, 0xD);
    fontQueueColorState(0x80545934);
    middleSpriteIndex = hudTextLookup(0);
    xglFontDrawStringScaled((((s32) drawObject->posX * 0x10) + 0x7C68) & 0xFFF8,
                            (((s32) drawObject->posY * 0x10) + 0x7228) & 0xFFF8, middleSpriteIndex, 0xD);
    fontQueueColorState(0x80562E2D);
    rightSpriteIndex = hudTextLookup(1);
    xglFontDrawStringScaled((((s32) drawObject->posX * 0x10) + 0x80D8) & 0xFFF8,
                            (((s32) drawObject->posY * 0x10) + 0x7228) & 0xFFF8, rightSpriteIndex, 0xD);
    fontQueueColorState(0x80808080);
    xglFontDrawDigits((((s32) drawObject->posX * 0x10) + 0x8058) & 0xFFF8,
                      (((s32) drawObject->posY * 0x10) + 0x7208) & 0xFFF8, drawObject->hp, 0xF);
    xglFontDrawDigits((((s32) drawObject->posX * 0x10) + 0x8418) & 0xFFF8,
                      (((s32) drawObject->posY * 0x10) + 0x7208) & 0xFFF8, drawObject->ep, 0xF);
    njStringSetLineText(stringHeader, drawObject->nameText);
    njStringDraw(stringHeader);
}

/* The reserve panel registry gNjPlaneRegistryStorage: panel offsets, the four reserve member lines and their active flags. */
typedef struct DrawObjectRegistry {
    /* 0x00000 */ u8 unk_00000[0x11010];
    /* 0x11010 */ f32 offsetX;
    /* 0x11014 */ f32 offsetY;
    /* 0x11018 */ u8 unk_11018[0x8];
    /* 0x11020 */ DrawObject drawObjects[4];
    /* 0x11660 */ s32 drawObjectActive[4];
} DrawObjectRegistry;

extern u8 gNjPlaneRegistryStorage[];

#define gDrawObjectRegistry (*(DrawObjectRegistry *) gNjPlaneRegistryStorage)

/* Sets the name text of reserve panel line drawObjectIndex and marks it active; a zero name marks it inactive. */
void reservePanelSetName(s32 drawObjectIndex, s32 nameText) {
    if (nameText != 0) {
        gDrawObjectRegistry.drawObjects[drawObjectIndex].nameText = nameText;
        gDrawObjectRegistry.drawObjectActive[drawObjectIndex] = 1;
    } else {
        gDrawObjectRegistry.drawObjectActive[drawObjectIndex] = 0;
    }
}

extern DrawTableRecord gReservePanelHpView[];

/* Sets the HP and maximum HP of reserve panel line drawTableIndex (pair B of the gReservePanelHpView view). */
void reservePanelSetHp(s32 drawTableIndex, s32 pairFirst, s32 pairSecond) {
    DrawTableRecord *drawTableRecord;

    drawTableRecord = &gReservePanelHpView[drawTableIndex];
    drawTableRecord->pairBFirst = pairFirst;
    drawTableRecord->pairBSecond = pairSecond;
}

extern DrawTableRecord gReservePanelEpView[];

/* Sets the EP and maximum EP of reserve panel line drawTableIndex (pair A of the gReservePanelEpView view). */
void reservePanelSetEp(s32 drawTableIndex, s32 pairFirst, s32 pairSecond) {
    DrawTableRecord *drawTableRecord;

    drawTableRecord = &gReservePanelEpView[drawTableIndex];
    drawTableRecord->pairAFirst = pairFirst;
    drawTableRecord->pairASecond = pairSecond;
}

/* Sets the break amount and maximum break of reserve panel line drawTableIndex (pair B of the gReservePanelEpView view). */
void reservePanelSetBreak(s32 drawTableIndex, s32 pairFirst, s32 pairSecond) {
    DrawTableRecord *drawTableRecord;

    drawTableRecord = &gReservePanelEpView[drawTableIndex];
    drawTableRecord->pairBFirst = pairFirst;
    drawTableRecord->pairBSecond = pairSecond;
}

/* Resets the four reserve panel lines and clears the panel offsets. */
void reservePanelReset(void) {
    s32 drawObjectSlot;

    for (drawObjectSlot = 0; drawObjectSlot < 4; drawObjectSlot++) {
        drawObjectReset(&gDrawObjectRegistry.drawObjects[drawObjectSlot]);
    }
    gDrawObjectRegistry.offsetX = gDrawObjectRegistry.offsetY = 0.0f;
}

typedef struct DrawObjectPackCall {
    s32 nameText;
    s32 unk_04;
    s32 unk_08;
    s32 unk_0C;
    s32 unk_10;
    s32 drawIndex;
} DrawObjectPackCall;

void commandListClearStatusLatch(void);
void commandListModeBAppendEntry(void *call);

/* Per frame: clears the status latch, then for every active reserve panel line packs (index, name text) into a call,
 * sends it through commandListModeBAppendEntry and updates its bar fills with drawObjectUpdateScales. */
void reservePanelUpdate(void) {
    DrawObjectPackCall drawCall;
    s32 drawObjectSlot;

    commandListClearStatusLatch();
    for (drawObjectSlot = 0; drawObjectSlot < 4; drawObjectSlot++) {
        if (gDrawObjectRegistry.drawObjectActive[drawObjectSlot] != 0) {
            drawCall.drawIndex = drawObjectSlot;
            drawCall.nameText = gDrawObjectRegistry.drawObjects[drawObjectSlot].nameText;
            drawCall.unk_04 = 0;
            commandListModeBAppendEntry(&drawCall);
            drawObjectUpdateScales(&gDrawObjectRegistry.drawObjects[drawObjectSlot]);
        }
    }
}

u8 gReservePanelLines[352];
DrawTableRecord gReservePanelHpView[3];
u8 gReservePanelActiveSlots[16];
