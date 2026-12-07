#include "common.h"

typedef unsigned char u8;

typedef int s32;

typedef float f32;

typedef signed char s8;

#include "main/xgl_render.h"
#include "main/xgl_direct_queue.h"
#include "gs.h"
#include "main/fontQueue.h"

extern XglDirectQueueEntry *xglDirectQueueBuffer;
extern XglRenderStateBlock gRenderStateBlock;

/* kept: the union view makes the matrix reads alias set 0, which decides the emitted order of the queue stores */
typedef union NjMatrixRowView {
    f32 v[4];
    s32 rowBits[4];
} NjMatrixRowView;

typedef struct NjMatrix {
    NjMatrixRowView rows[4];
} NjMatrix;

/* Plane record: the 0x80-byte block this TU initialises; xglMatrixUnit takes the sub-record at offset 0x80. */
typedef struct NjPlane {
    f32 offset_x;           /* 0x00 */
    f32 offset_y;           /* 0x04 */
    f32 tint[3];            /* 0x08, passed as a vector to njPlaneTintVectorSet */
    f32 level;              /* 0x14, clamped to 0..127 */
    f32 width;              /* 0x18 size in pixels (mode bit 0x2 copies it from the glyph cell) */
    f32 height;             /* 0x1C */
    s32 depth;              /* 0x20 GS Z value of the plane (also the font colour index) */
    s32 modeBits;           /* 0x24 */
    s32 bounds[4];          /* 0x28..0x37 */
    u8 unk_38[8];
    NjMatrix matrix;        /* 0x40 */
} NjPlane;

/* Stack buffer for one plane and the sub-record that njPlaneInit passes on (the 0xC0-byte block). */
typedef struct NjPlaneBuffer {
    NjPlane plane;
    u8 planeMatrix[0x40];    /* offset 0x80 */
} NjPlaneBuffer;

/* Plane mode bits (NjPlane.modeBits). */
#define NJ_PLANE_MODE_CELL_SIZE 0x2
#define NJ_PLANE_MODE_FLIP_X 0x4
#define NJ_PLANE_MODE_FLIP_Y 0x8
#define NJ_PLANE_MODE_BOUNDS 0x10
#define NJ_PLANE_MODE_ALT_BLEND 0x20
/* GS origin of plane coordinates in pixels, and the FontRect origin in 1/16 pixel (16 * (origin - 0.5)). */
#define NJ_GS_ORIGIN_X 1792.0f
#define NJ_GS_ORIGIN_Y 1824.0f
#define NJ_FONT_RECT_ORIGIN_X 0x6FF8
#define NJ_FONT_RECT_ORIGIN_Y 0x71F8

const char gNjPlaneAssertCondition[8] = "plane";

const char gNjPlaneSourceFileName[16] = "njPlane.euc.c";

s32 assertFailedWithFormat();
s32 xglMatrixUnit(void *planeMatrix);
void njPlaneSetOffset(NjPlane *plane, f32 x, f32 y);
void njPlaneSetColor(NjPlane *plane, s32 depth);
void njPlaneSetSize(NjPlane *plane, f32 width, f32 height);
void njPlaneSetTint(NjPlane *plane, f32 r, f32 g, f32 b);
void njPlaneSetLevel(NjPlane *plane, f32 level);
void njPlaneSetMode(NjPlane *plane, s32 mode);

/* Initialises a plane: offset (0, 0), depth 0xFFFF00, size (0, 0), tint 128, level 128, mode 0, then
 * xglMatrixUnit on the sub-record at offset 0x80 (plane + 1). */
void njPlaneInit(NjPlane *plane) {
    if (plane == 0) {
        /* JP: >> Init 板ポリデータがありません
         * EN: >> Init: no plate polygon data. */
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 0x22D, ">> Init \310\304\245\335\245\352\245\307\241\274\245\277\244\254\244\242\244\352\244\336\244\273\244\363");
    }
    njPlaneSetOffset(plane, 0.0f, 0.0f);
    njPlaneSetColor(plane, 0xFFFF00);
    njPlaneSetSize(plane, 0.0f, 0.0f);
    njPlaneSetTint(plane, 128.0f, 128.0f, 128.0f);
    njPlaneSetLevel(plane, 128.0f);
    njPlaneSetMode(plane, 0);
    xglMatrixUnit(plane + 1);
}

/* Stores the plane offset (x, y); asserts the plane pointer is not null (message SetPos). */
void njPlaneSetOffset(NjPlane *plane, f32 x, f32 y) {
    if (plane == 0) {
        /* JP: >> SetPos 板ポリデータがありません
         * EN: >> SetPos: no plate polygon data. */
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 0x242, ">> SetPos \310\304\245\335\245\352\245\307\241\274\245\277\244\254\244\242\244\352\244\336\244\273\244\363");
    }
    plane->offset_x = x;
    plane->offset_y = y;
}

/* Stores the plane depth (the GS Z value, not a colour); asserts the plane pointer is not null (message SetPos, as in the original). */
void njPlaneSetColor(NjPlane *plane, s32 depth) {
    if (plane == 0) {
        /* JP: >> SetPos 板ポリデータがありません
         * EN: >> SetPos: no plate polygon data. */
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 0x252, ">> SetPos \310\304\245\335\245\352\245\307\241\274\245\277\244\254\244\242\244\352\244\336\244\273\244\363");
    }
    plane->depth = depth;
}

/* Stores the plane size (width, height) in pixels, which NJ_PLANE_MODE_CELL_SIZE replaces by the glyph cell size; asserts the plane (message SetSize). */
void njPlaneSetSize(NjPlane *plane, f32 width, f32 height) {
    if (plane == 0) {
        /* JP: >> SetSize 板ポリデータがありません
         * EN: >> SetSize: no plate polygon data. */
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 0x261, ">> SetSize \310\304\245\335\245\352\245\307\241\274\245\277\244\254\244\242\244\352\244\336\244\273\244\363");
    }
    plane->width = width;
    plane->height = height;
}

extern const char gNjPlaneSetVecAssertMessage[40];

/* JP: >> SetVec 板ポリデータがありません
 * EN: >> SetVec: no plate polygon data. */
const char gNjPlaneSetVecAssertMessage[40] = ">> SetVec \xc8" "\xc4" "\xa5" "\xdd" "\xa5" "\xea" "\xa5" "\xc7" "\xa1" "\xbc" "\xa5" "\xbf" "\xa4" "\xac" "\xa4" "\xa2" "\xa4" "\xea" "\xa4" "\xde" "\xa4" "\xbb" "\xa4" "\xf3" "";

/* JP: >> SetColor 板ポリデータがありません
 * EN: >> SetColor: no plate polygon data. */
const char gNjPlaneSetTintAssertMessage[40] = ">> SetColor \xc8" "\xc4" "\xa5" "\xdd" "\xa5" "\xea" "\xa5" "\xc7" "\xa1" "\xbc" "\xa5" "\xbf" "\xa4" "\xac" "\xa4" "\xa2" "\xa4" "\xea" "\xa4" "\xde" "\xa4" "\xbb" "\xa4" "\xf3" "";

/* Copies the 4x4 matrix (16 floats) into the plane matrix block at offset 0x40; asserts the plane (message SetVec). */
void njPlaneSetMatrix(NjPlane *plane, const NjMatrix *matrix) {
    if (plane == 0) {
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 625, gNjPlaneSetVecAssertMessage);
    }
    plane->matrix.rows[0] = matrix->rows[0];
    plane->matrix.rows[1] = matrix->rows[1];
    plane->matrix.rows[2] = matrix->rows[2];
    plane->matrix.rows[3] = matrix->rows[3];
}

s32 njPlaneTintVectorSet(f32 *tint, s32 r, s32 g, s32 b);

/* Sets the plane tint (r, g, b) through njPlaneTintVectorSet; asserts the plane (message SetColor). */
void njPlaneSetTint(NjPlane *plane, f32 r, f32 g, f32 b) {
    if (plane == 0) {
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 0x282, gNjPlaneSetTintAssertMessage);
    }
    njPlaneTintVectorSet(plane->tint, r, g, b);
}

void njPlaneTintVectorSetRgba(f32 *tint, s32 r, s32 g, s32 b, s32 alpha);

/* Sets the plane tint from a packed colour word (red, green, blue, alpha from the low byte up); alpha is clamped to 128. */
void njPlaneSetTintWord(NjPlane *plane, unsigned long long color) {
    s32 alpha;
    unsigned long long red;
    s32 green;
    unsigned long long blue;

    if (plane == 0) {
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 656,
                                     gNjPlaneSetTintAssertMessage);
    }
    red = color & 0xFF;
    green = (color >> 8) & 0xFF;
    blue = (color >> 16) & 0xFF;
    alpha = (color >> 24) & 0xFF;
    if ((f32) alpha > 128.0f) {
        alpha = 128;
    }
    njPlaneTintVectorSetRgba(plane->tint, red, green, blue, alpha);
}

/* Stores the plane level, clamped to 0..127; asserts the plane (message SetAlpha). */
void njPlaneSetLevel(NjPlane *plane, f32 level) {
    if (plane == 0) {
        /* JP: >> SetAlpha 板ポリデータがありません
         * EN: >> SetAlpha: no plate polygon data. */
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 0x2A5, ">> SetAlpha \310\304\245\335\245\352\245\307\241\274\245\277\244\254\244\242\244\352\244\336\244\273\244\363");
    }
    if (level < 0.0f) {
        level = 0.0f;
    }
    if (level > 127.0f) {
        level = 127.0f;
    }
    plane->level = level;
}

/* Stores the plane mode bits (NJ_PLANE_MODE_*); asserts the plane (message SetFlag). */
void njPlaneSetMode(NjPlane *plane, s32 modeBits) {
    if (plane == 0) {
        /* JP: >> SetFlag 板ポリデータがありません
         * EN: >> SetFlag: no plate polygon data. */
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 0x2B8, ">> SetFlag \310\304\245\335\245\352\245\307\241\274\245\277\244\254\244\242\244\352\244\336\244\273\244\363");
    }
    plane->modeBits = modeBits;
}

/* Stores the four texture trim bounds (x, y, width, height) used by NJ_PLANE_MODE_BOUNDS; asserts the plane (message SetTexTrim). */
void njPlaneSetBounds(NjPlane *plane, s32 boundX, s32 boundY, s32 boundWidth, s32 boundHeight) {
    if (plane == 0) {
        /* JP: >> SetTexTrim 板ポリデータがありません
         * EN: >> SetTexTrim: no plate polygon data. */
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 0x2C7, ">> SetTexTrim \310\304\245\335\245\352\245\307\241\274\245\277\244\254\244\242\244\352\244\336\244\273\244\363");
    }
    plane->bounds[0] = boundX;
    plane->bounds[1] = boundY;
    plane->bounds[2] = boundWidth;
    plane->bounds[3] = boundHeight;
}

extern const char gNjPlaneDisp2DTexAssertMessage[40];

/* JP: >> Disp_2D_Tex 板ポリデータがありません
 * EN: >> Disp_2D_Tex: no plate polygon data. */
const char gNjPlaneDisp2DTexAssertMessage[40] = ">> Disp_2D_Tex \xc8" "\xc4" "\xa5" "\xdd" "\xa5" "\xea" "\xa5" "\xc7" "\xa1" "\xbc" "\xa5" "\xbf" "\xa4" "\xac" "\xa4" "\xa2" "\xa4" "\xea" "\xa4" "\xde" "\xa4" "\xbb" "\xa4" "\xf3" "";

/* JP: >> Disp_3D 板ポリデータがありません
 * EN: >> Disp_3D: no plate polygon data. */
const char gNjPlaneDisp3DAssertMessage[40] = ">> Disp_3D \xc8" "\xc4" "\xa5" "\xdd" "\xa5" "\xea" "\xa5" "\xc7" "\xa1" "\xbc" "\xa5" "\xbf" "\xa4" "\xac" "\xa4" "\xa2" "\xa4" "\xea" "\xa4" "\xde" "\xa4" "\xbb" "\xa4" "\xf3" "";

/* JP: >> Disp_Frame 板ポリデータがありません
 * EN: >> Disp_Frame: no plate polygon data. */
const char gNjPlaneDispFrameAssertMessage[40] = ">> Disp_Frame \xc8" "\xc4" "\xa5" "\xdd" "\xa5" "\xea" "\xa5" "\xc7" "\xa1" "\xbc" "\xa5" "\xbf" "\xa4" "\xac" "\xa4" "\xa2" "\xa4" "\xea" "\xa4" "\xde" "\xa4" "\xbb" "\xa4" "\xf3" "";

/* JP: >> Disp_JPG 板ポリデータがありません
 * EN: >> Disp_JPG: no plate polygon data. */
const char gNjPlaneDispJpgAssertMessage[48] = ">> Disp_JPG \xc8" "\xc4" "\xa5" "\xdd" "\xa5" "\xea" "\xa5" "\xc7" "\xa1" "\xbc" "\xa5" "\xbf" "\xa4" "\xac" "\xa4" "\xa2" "\xa4" "\xea" "\xa4" "\xde" "\xa4" "\xbb" "\xa4" "\xf3" "";

extern int xglDirectQueueCount;

#define QUEUE_COUNT_AS_LONG (*(long *) &xglDirectQueueCount)
/* Number of 16-byte queue entries from the cursor first up to last. */
#define QUEUE_ENTRIES_BETWEEN(first, last) ((u32) ((u8 *) (last) - (u8 *) (first)) / sizeof(XglDirectQueueEntry))

extern char gNjFontCellGroups[16];
extern u16 gFontClutBase[];
void nmlPacketGsInit(void);
u64 __fixunssfdi(f32 value);
void xglDirectQueueSubmitRef(void);
void njPlaneDrawGlyph(NjPlane *plane, s32 entry, s32 group);

/* One 20-byte glyph cell of the font tables: the glyph rectangle in whole pixels and the CLUT block offset. */
typedef struct NjFontCell {
    s32 x;
    s32 y;
    s32 width;
    s32 height;
    s32 clutOffset;
} NjFontCell;

/* Queues one glyph sprite (assert Disp_2D_Tex): the 20-byte cell record of the glyph in cellGroup gives the rectangle;
 * mode bits flip it (0x4, 0x8), offset it by the plane bounds (0x10) and copy the cell size to the plane size (0x2). */
void njPlaneDrawGlyph(NjPlane *plane, s32 glyph, s32 cellGroup) {
    s32 planeMode;
    s32 screenLeft;
    s32 screenRight;
    s32 screenTop;
    s32 screenBottom;
    s32 swapped;
    s32 alpha;
    s32 red;
    s32 green;
    s32 blue;
    u64 fixedX;
    u64 fixedY;
    s32 depth;
    f32 offsetX;
    f32 offsetY;
    f32 planeWidth;
    f32 planeHeight;
    u64 *queueStart;
    u64 *cursor;
    u64 xEnd;
    u64 yEnd;
    int queueIndex;

    if (plane == 0) {
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 735, gNjPlaneDisp2DTexAssertMessage);
    }
    planeMode = plane->modeBits;
    if (planeMode & NJ_PLANE_MODE_BOUNDS) {
        NjFontCell *cellTable = ((NjFontCell **) gNjFontCellGroups)[cellGroup];
        NjFontCell *cell = (NjFontCell *) (glyph * 20 + (u32) cellTable);

        screenLeft = (cell->x + plane->bounds[0]) << 4;
        screenRight = (cell->x + plane->bounds[0] + plane->bounds[2]) << 4;
        screenTop = (cell->y + plane->bounds[1]) << 4;
        screenBottom = (cell->y + plane->bounds[1] + plane->bounds[3]) << 4;
    } else {
        NjFontCell *cellTable = ((NjFontCell **) gNjFontCellGroups)[cellGroup];
        NjFontCell *cell = (NjFontCell *) (glyph * 20 + (u32) cellTable);

        screenLeft = cell->x << 4;
        screenRight = (cell->x + cell->width) << 4;
        screenTop = cell->y << 4;
        screenBottom = (cell->y + cell->height) << 4;
    }
    if (planeMode & NJ_PLANE_MODE_FLIP_X) {
        swapped = screenLeft;
        screenLeft = screenRight;
        screenRight = swapped;
    }
    if (planeMode & NJ_PLANE_MODE_FLIP_Y) {
        swapped = screenTop;
        screenTop = screenBottom;
        screenBottom = swapped;
    }
    if (planeMode & NJ_PLANE_MODE_CELL_SIZE) {
        NjFontCell *originCell = (NjFontCell *) (glyph * 20 + (u32) ((NjFontCell **) gNjFontCellGroups)[cellGroup]);

        plane->width = (f32) originCell->width;
        plane->height = (f32) originCell->height;
    }
    nmlPacketGsInit();
    queueIndex = xglDirectQueueCount;
    cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
    queueStart = cursor;
    if (cellGroup == 0) {
        NjFontCell *zeroGroupCell = (NjFontCell *) (glyph * 20 + (u32) ((NjFontCell **) gNjFontCellGroups)[0]);

        GS_PUT(cursor, 22, (((u64) ((gFontClutBase[0] << 5) + zeroGroupCell->clutOffset)) << 37) | 0x2000000001300000ULL);
    } else {
        NjFontCell *groupCell = (NjFontCell *) (glyph * 20 + (u32) ((NjFontCell **) gNjFontCellGroups)[cellGroup]);

        GS_PUT(cursor, 6,
               0x29340000ULL | ((u64) (gFontClutBase[0] << 5)) |
                   (((u64) ((gFontClutBase[0] << 5) + groupCell->clutOffset)) << 37) | 0x2000000640000000ULL);
    }
    GS_PUT(cursor, 64, 0x01BF000001FF0000ULL);
    GS_PUT(cursor, 71, 0x30003ULL);
    GS_PUT(cursor, 70, 1);
    if (plane->modeBits & NJ_PLANE_MODE_ALT_BLEND) {
        GS_PUT(cursor, 66, 0x8000000048ULL);
    } else {
        GS_PUT(cursor, 66, 0x8000000044ULL);
    }
    GS_PUT(cursor, 0, 342);
    GS_PUT(cursor, 8, 5);
    alpha = xglFontScaleAlpha((u32) plane->level & 0xff) & 0xff;
    red = (s32) plane->tint[0];
    blue = (s32) plane->tint[2];
    green = (s32) plane->tint[1];
    GS_PUT(cursor, 1, GS_SET_RGBAQ(red, green, blue, alpha, 1));
    GS_PUT(cursor, 3, (u64) screenLeft | ((u64) screenTop << 16));
    offsetX = plane->offset_x;
    fixedX = __fixunssfdi((offsetX + NJ_GS_ORIGIN_X) * 16.0f);
    offsetY = plane->offset_y;
    fixedY = __fixunssfdi((offsetY + NJ_GS_ORIGIN_Y) * 16.0f);
    depth = plane->depth;
    GS_PUT(cursor, 13, (u64) fixedX | ((u64) fixedY << 16) | ((u64) depth << 32));
    GS_PUT(cursor, 3, (u64) screenRight | ((u64) screenBottom << 16));
    planeWidth = plane->width;
    xEnd = __fixunssfdi((offsetX + planeWidth + NJ_GS_ORIGIN_X) * 16.0f);
    planeHeight = plane->height;
    yEnd = __fixunssfdi((offsetY + planeHeight + NJ_GS_ORIGIN_Y) * 16.0f);
    GS_PUT(cursor, 5, (u64) xEnd | ((u64) yEnd << 16) | ((u64) depth << 32));
    GS_PUT(cursor, 66, 0x8000000044ULL);
    xglDirectQueueCount = QUEUE_COUNT_AS_LONG + QUEUE_ENTRIES_BETWEEN(queueStart, cursor);
    xglDirectQueueSubmitRef();
}

/* Queues the four matrix rows of the plane as GS vertex records (assert Disp_3D), after the state packets. */
void njPlaneQueueMatrixRows(NjPlane *plane) {
    s32 alpha;
    s32 red;
    s32 green;
    s32 blue;
    s32 depth;
    u64 *queueStart;
    u64 *cursor;
    int queueIndex;

    if (plane == 0) {
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 826, gNjPlaneDisp3DAssertMessage);
    }
    nmlPacketGsInit();
    queueIndex = xglDirectQueueCount;
    cursor = (u64 *) &QUEUE_BUFFER[queueIndex];
    queueStart = cursor;
    GS_PUT(cursor, 8, 5);
    GS_PUT(cursor, 64, 0x01BF000001FF0000ULL);
    GS_PUT(cursor, 71, 0x30003ULL);
    GS_PUT(cursor, 70, 1);
    if (plane->modeBits & NJ_PLANE_MODE_ALT_BLEND) {
        GS_PUT(cursor, 66, 0x8000000048ULL);
    } else {
        GS_PUT(cursor, 66, 0x8000000044ULL);
    }
    GS_PUT(cursor, 0, 76);
    alpha = xglFontScaleAlpha((u32) plane->level & 0xff) & 0xff;
    red = (s32) plane->tint[0];
    blue = (s32) plane->tint[2];
    green = (s32) plane->tint[1];
    GS_PUT(cursor, 1, GS_SET_RGBAQ(red, green, blue, alpha, 1));
    {
        u64 fixedX = __fixunssfdi((plane->matrix.rows[0].v[0] + NJ_GS_ORIGIN_X) * 16.0f);
        u64 fixedY = __fixunssfdi((plane->matrix.rows[0].v[1] + NJ_GS_ORIGIN_Y) * 16.0f);
        depth = plane->depth;
        GS_PUT(cursor, 13, fixedX | fixedY << 16 | (u64) depth << 32);
    }
    {
        u64 fixedX = __fixunssfdi((plane->matrix.rows[1].v[0] + NJ_GS_ORIGIN_X) * 16.0f);
        u64 fixedY = __fixunssfdi((plane->matrix.rows[1].v[1] + NJ_GS_ORIGIN_Y) * 16.0f);
        GS_PUT(cursor, 13, fixedX | fixedY << 16 | (u64) depth << 32);
    }
    {
        u64 fixedX = __fixunssfdi((plane->matrix.rows[2].v[0] + NJ_GS_ORIGIN_X) * 16.0f);
        u64 fixedY = __fixunssfdi((plane->matrix.rows[2].v[1] + NJ_GS_ORIGIN_Y) * 16.0f);
        GS_PUT(cursor, 5, fixedX | fixedY << 16 | (u64) depth << 32);
    }
    {
        u64 fixedX = __fixunssfdi((plane->matrix.rows[3].v[0] + NJ_GS_ORIGIN_X) * 16.0f);
        u64 fixedY = __fixunssfdi((plane->matrix.rows[3].v[1] + NJ_GS_ORIGIN_Y) * 16.0f);
        GS_PUT(cursor, 5, fixedX | fixedY << 16 | (u64) depth << 32);
    }
    GS_PUT(cursor, 66, 0x8000000044ULL);
    xglDirectQueueCount = QUEUE_COUNT_AS_LONG + QUEUE_ENTRIES_BETWEEN(queueStart, cursor);
    xglDirectQueueSubmitRef();
}

/* kept apart: a plain struct, not the union XglDirectQueueEntry, decides the emitted store order. */
typedef struct GsRegisterRecord {
    u64 registerValue;
    u64 registerAddress;
} GsRegisterRecord;

#define GS_XYZF3 0x0D

/*
 * Queues one font cell of a plane as a GS quad: the cell's 20-byte record gives the texture rectangle (the
 * mode bits flip it, 0x10 offsets it by the plane bounds, 0x2 copies the cell size to the plane size); the four
 * corners of plane->matrix are converted to GS coordinates (NJ_GS_ORIGIN) and the packet is submitted.
 */
void njPlaneDrawFontCellQuad(NjPlane *plane, s32 rowIndex, s32 cellGroupIndex) {
    s32 uLeft;
    s32 uRight;
    s32 vTop;
    s32 vBottom;
    GsRegisterRecord *queueRecord;
    GsRegisterRecord *firstQueueRecord;
    u64 colour;
    f32 levelValue;
    u64 cornerX;
    u64 cornerY;
    u64 vertex0XWord;
    u64 vertex1XWord;
    u64 vertex2XWord;
    u64 vertex3XWord;
    u64 vertex0YWord;
    u64 vertex1YWord;
    u64 vertex2YWord;
    u64 vertex3YWord;
    u64 depthWord;
    s32 alpha;
    s32 tintRed;
    s32 tintGreen;
    s32 tintBlue;

    if (plane == 0) {
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 867, gNjPlaneDisp3DAssertMessage);
    }
    if (plane->modeBits & NJ_PLANE_MODE_BOUNDS) {
        s32 *cellTable = ((s32 **) gNjFontCellGroups)[cellGroupIndex];
        NjFontCell *cell = (NjFontCell *) (rowIndex * 20 + (s32) cellTable);
        uRight = (cell->x + plane->bounds[0] + plane->bounds[2]) * 16;
        vBottom = (cell->y + plane->bounds[1] + plane->bounds[3]) * 16;
        uLeft = (cell->x + plane->bounds[0]) * 16;
        vTop = (cell->y + plane->bounds[1]) * 16;
    } else {
        s32 *cellTable = ((s32 **) gNjFontCellGroups)[cellGroupIndex];
        NjFontCell *cell = (NjFontCell *) (rowIndex * 20 + (s32) cellTable);
        uRight = (cell->x + cell->width) * 16;
        vBottom = (cell->y + cell->height) * 16;
        uLeft = cell->x * 16;
        vTop = cell->y * 16;
    }
    if (plane->modeBits & NJ_PLANE_MODE_FLIP_X) {
        s32 swapX = uLeft;
        uLeft = uRight;
        uRight = swapX;
    }
    if (plane->modeBits & NJ_PLANE_MODE_FLIP_Y) {
        s32 swapY = vTop;
        vTop = vBottom;
        vBottom = swapY;
    }
    if (plane->modeBits & NJ_PLANE_MODE_CELL_SIZE) {
        s32 *cellTable = ((s32 **) gNjFontCellGroups)[cellGroupIndex];
        NjFontCell *cell = (NjFontCell *) (rowIndex * 20 + (s32) cellTable);
        plane->width = (f32) cell->width;
        plane->height = (f32) cell->height;
    }
    nmlPacketGsInit();
    firstQueueRecord = queueRecord = (GsRegisterRecord *) &xglDirectQueueBuffer[xglDirectQueueCount];
    if (cellGroupIndex == 0) {
        s32 *cellTable = ((s32 **) gNjFontCellGroups)[cellGroupIndex];
        NjFontCell *cell = (NjFontCell *) (rowIndex * 20 + (s32) cellTable);
        queueRecord->registerValue = 0x2000000001300000ULL | ((u64) ((gFontClutBase[0] << 5) + cell->clutOffset) << 37);
        queueRecord->registerAddress = 0x16;
    } else {
        s32 *cellTable = ((s32 **) gNjFontCellGroups)[cellGroupIndex];
        NjFontCell *cell = (NjFontCell *) (rowIndex * 20 + (s32) cellTable);
        queueRecord->registerValue = (0x20000006A9343800ULL) | ((u64) cell->clutOffset << 37);
        queueRecord->registerAddress = GS_TEX0_1;
    }
    queueRecord++;
    /* kept: the empty do/while (0) is the record boundary that decides the store order (NOTSTRICT without it). */
    do {
    } while (0);
    queueRecord->registerValue = ((u64) 0x1BF << 48) | ((u64) 0x1FF << 16);
    queueRecord->registerAddress = GS_SCISSOR_1;
    queueRecord++;
    queueRecord->registerValue = ((u64) 0x3 << 16) | 0x3;
    queueRecord->registerAddress = GS_TEST_1;
    queueRecord++;
    queueRecord->registerValue = 1;
    queueRecord->registerAddress = 0x46;
    queueRecord++;
    if (plane->modeBits & NJ_PLANE_MODE_ALT_BLEND) {
        queueRecord->registerValue = ((u64) 128 << 32) | 0x48;
        queueRecord->registerAddress = GS_ALPHA_1;
    } else {
        queueRecord->registerValue = ((u64) 128 << 32) | 0x44;
        queueRecord->registerAddress = GS_ALPHA_1;
    }
    queueRecord++;
    /* kept: the empty do/while (0) is the record boundary that decides the store order (NOTSTRICT without it). */
    do {
    } while (0);
    levelValue = plane->level;
    queueRecord->registerValue = 348;
    queueRecord->registerAddress = GS_PRIM;
    queueRecord++;
    queueRecord->registerValue = 5;
    queueRecord->registerAddress = GS_CLAMP_1;
    queueRecord++;
    alpha = xglFontScaleAlpha((u32) levelValue & 0xFF) & 0xFF;
    tintRed = (s32) plane->tint[0];
    tintBlue = (s32) plane->tint[2];
    tintGreen = (s32) plane->tint[1];
    colour = ((u64) 1 << 32) | (u64) tintRed;
    colour |= ((u64) tintBlue << 16) | ((u64) tintGreen << 8);
    colour |= (u64) alpha << 24;
    queueRecord->registerValue = colour;
    queueRecord->registerAddress = GS_RGBAQ;
    queueRecord++;
    queueRecord->registerValue = (u64) uLeft | ((u64) vTop << 16);
    queueRecord->registerAddress = GS_UV;
    queueRecord++;
    vertex0XWord = __fixunssfdi((plane->matrix.rows[0].v[0] + NJ_GS_ORIGIN_X) * 16.0f);
    vertex0YWord = __fixunssfdi((plane->matrix.rows[0].v[1] + NJ_GS_ORIGIN_Y) * 16.0f);
    depthWord = (u64) plane->depth << 32;
    vertex0XWord |= vertex0YWord << 16;
    vertex0XWord |= depthWord;
    queueRecord->registerValue = vertex0XWord;
    queueRecord->registerAddress = GS_XYZF3;
    queueRecord++;
    queueRecord->registerValue = (u64) uLeft | ((u64) vBottom << 16);
    queueRecord->registerAddress = GS_UV;
    queueRecord++;
    vertex1XWord = __fixunssfdi((plane->matrix.rows[1].v[0] + NJ_GS_ORIGIN_X) * 16.0f);
    vertex1YWord = __fixunssfdi((plane->matrix.rows[1].v[1] + NJ_GS_ORIGIN_Y) * 16.0f);
    vertex1XWord |= vertex1YWord << 16;
    vertex1XWord |= depthWord;
    queueRecord->registerValue = vertex1XWord;
    queueRecord->registerAddress = GS_XYZF3;
    queueRecord++;
    queueRecord->registerValue = (u64) uRight | ((u64) vTop << 16);
    queueRecord->registerAddress = GS_UV;
    queueRecord++;
    vertex2XWord = __fixunssfdi((plane->matrix.rows[2].v[0] + NJ_GS_ORIGIN_X) * 16.0f);
    vertex2YWord = __fixunssfdi((plane->matrix.rows[2].v[1] + NJ_GS_ORIGIN_Y) * 16.0f);
    vertex2XWord |= vertex2YWord << 16;
    vertex2XWord |= depthWord;
    queueRecord->registerValue = vertex2XWord;
    queueRecord->registerAddress = GS_XYZ2;
    queueRecord++;
    queueRecord->registerValue = (u64) uRight | ((u64) vBottom << 16);
    queueRecord->registerAddress = GS_UV;
    queueRecord++;
    vertex3XWord = __fixunssfdi((plane->matrix.rows[3].v[0] + NJ_GS_ORIGIN_X) * 16.0f);
    vertex3YWord = __fixunssfdi((plane->matrix.rows[3].v[1] + NJ_GS_ORIGIN_Y) * 16.0f);
    vertex3XWord |= vertex3YWord << 16;
    vertex3XWord |= depthWord;
    queueRecord->registerValue = vertex3XWord;
    queueRecord->registerAddress = GS_XYZ2;
    queueRecord++;
    queueRecord->registerValue = ((u64) 128 << 32) | 0x44;
    queueRecord->registerAddress = GS_ALPHA_1;
    queueRecord++;
    xglDirectQueueCount = QUEUE_COUNT_AS_LONG + QUEUE_ENTRIES_BETWEEN(firstQueueRecord, queueRecord);
    xglDirectQueueSubmitRef();
}

void fontQueueAlphaBlend(s32 alphaBlendMode);

/* Draws the plane rectangle as a blended box with xglFontDrawBoxBlend in the tint colour (assert Disp_Frame);
 * mode bit 0x20 selects the alpha blend. */
void njPlaneDrawBoxBlend(NjPlane *plane, s32 inset, u32 colour, u32 blendMode) {
    FontRect rect;
    s32 stateMask;
    s32 alpha;
    u64 colourWord;
    u64 packed;
    f32 right;
    f32 bottom;

    stateMask = xglFontGetStateMask();
    if (plane == 0) {
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 964, gNjPlaneDispFrameAssertMessage);
    }
    rect.left = (s32) plane->offset_x * 16 + NJ_FONT_RECT_ORIGIN_X;
    rect.top = (s32) plane->offset_y * 16 + NJ_FONT_RECT_ORIGIN_Y;
    right = plane->offset_x + plane->width;
    bottom = plane->offset_y + plane->height;
    rect.right = (s32) right * 16 + NJ_FONT_RECT_ORIGIN_X;
    rect.bottom = (s32) bottom * 16 + NJ_FONT_RECT_ORIGIN_Y;
    if (plane->modeBits & NJ_PLANE_MODE_ALT_BLEND) {
        fontQueueAlphaBlend(1);
    } else {
        fontQueueAlphaBlend(0);
    }
    fontQueueDepthTest(0);
    alpha = xglFontScaleAlpha((u32) plane->level & 0xFF);
    colourWord = __fixunssfdi(plane->tint[0]) | ((u64) (alpha & 0xFF) << 24);
    packed = __fixunssfdi(plane->tint[2]) << 16;
    packed |= __fixunssfdi(plane->tint[1]) << 8;
    colourWord |= packed;
    fontQueueColorState(colourWord);
    xglFontDrawBoxBlend(&rect, inset, colour, blendMode);
    fontQueueColorState(stateMask);
}

s32 xglFontGetDepthIndex(void);
s32 xglFontGetAlphaScale(void);
void xglFontSetDepthIndex(s32 colorIndex);

/* Draws the plane rectangle with xglFontDrawDefault at level, restoring the font colour index and alpha scale. */
void njPlaneDrawDefault(NjPlane *plane, s32 level) {
    FontRect rect;
    s32 savedColorIndex;
    s32 savedAlphaScale;
    s32 alpha;
    u64 colour;
    u64 packed;
    f32 right;
    f32 bottom;

    savedColorIndex = xglFontGetDepthIndex();
    savedAlphaScale = xglFontGetAlphaScale();
    xglFontSetDepthIndex(plane->depth);
    alpha = xglFontScaleAlpha((u32) plane->level & 0xFF);
    colour = __fixunssfdi(plane->tint[0]) | ((u64) (alpha & 0xFF) << 24);
    packed = __fixunssfdi(plane->tint[2]) << 16;
    packed |= __fixunssfdi(plane->tint[1]) << 8;
    colour |= packed;
    fontQueueColorState(colour);
    rect.left = (s32) plane->offset_x * 16 + NJ_FONT_RECT_ORIGIN_X;
    rect.top = (s32) plane->offset_y * 16 + NJ_FONT_RECT_ORIGIN_Y;
    right = plane->offset_x + plane->width;
    bottom = plane->offset_y + plane->height;
    rect.bottom = (s32) bottom * 16 + NJ_FONT_RECT_ORIGIN_Y;
    rect.right = (s32) right * 16 + NJ_FONT_RECT_ORIGIN_X;
    xglFontDrawDefault(&rect, level);
    fontQueueDepthTest(0);
    xglFontSetAlphaScale(savedAlphaScale & 0xFF);
    xglFontSetDepthIndex(savedColorIndex);
}

/* Writes the plane as a fixed list of GS register records (alpha, scissor, clamp, test, primitive, colour, two
 * vertices) at the queue tail and submits them. No assertion. */
void njPlaneSubmitGsRecords(NjPlane *plane) {
    GsRegisterRecord *cursor;
    GsRegisterRecord *queueStart;
    u64 colour;
    u64 cornerX;
    u64 cornerY;
    u64 zWord;
    u64 endCornerX;
    u64 endCornerY;
    f32 offsetX;
    f32 offsetY;
    s32 alpha;
    f32 levelValue;
    s32 tintRed;
    s32 tintGreen;
    s32 tintBlue;
    f32 right;
    f32 bottom;

    nmlPacketGsInit();
    queueStart = cursor = (GsRegisterRecord *) &xglDirectQueueBuffer[xglDirectQueueCount];
    if (plane->modeBits & NJ_PLANE_MODE_ALT_BLEND) {
        cursor->registerValue = (128ULL << 32) | 0x48;
        cursor->registerAddress = GS_ALPHA_1;
    } else {
        cursor->registerValue = (128ULL << 32) | 0x44;
        cursor->registerAddress = GS_ALPHA_1;
    }
    cursor++;
    /* kept: the empty do { } while (0) is a scheduling barrier before the level read */
    do {
    } while (0);
    levelValue = plane->level;
    cursor->registerValue = (0x1BFULL << 48) | (0x1FFULL << 16);
    cursor->registerAddress = GS_SCISSOR_1;
    cursor++;
    cursor->registerValue = 5;
    cursor->registerAddress = GS_CLAMP_1;
    cursor++;
    cursor->registerValue = 0x30000;
    cursor->registerAddress = GS_TEST_1;
    cursor++;
    cursor->registerValue = 0x146;
    cursor->registerAddress = GS_PRIM;
    cursor++;
    alpha = xglFontScaleAlpha((u32) levelValue & 0xFF);
    tintRed = (s32) plane->tint[0];
    tintBlue = (s32) plane->tint[2];
    tintGreen = (s32) plane->tint[1];
    colour = ((u64) 1 << 32) | (u64) tintRed;
    colour |= ((u64) tintBlue << 16) | ((u64) tintGreen << 8);
    colour |= (u64) (alpha & 0xFF) << 24;
    cursor->registerValue = colour;
    cursor->registerAddress = GS_RGBAQ;
    cursor++;
    offsetX = plane->offset_x;
    cornerX = __fixunssfdi((offsetX + NJ_GS_ORIGIN_X) * 16.0f);
    offsetY = plane->offset_y;
    cornerY = __fixunssfdi((offsetY + NJ_GS_ORIGIN_Y) * 16.0f);
    zWord = (u64) plane->depth << 32;
    cornerX |= cornerY << 16;
    cursor->registerValue = cornerX | zWord;
    cursor->registerAddress = GS_XYZF3;
    cursor++;
    right = offsetX + plane->width;
    endCornerX = __fixunssfdi((right + NJ_GS_ORIGIN_X) * 16.0f);
    bottom = offsetY + plane->height;
    endCornerY = __fixunssfdi((bottom + NJ_GS_ORIGIN_Y) * 16.0f);
    endCornerX |= endCornerY << 16;
    cursor->registerValue = endCornerX | zWord;
    cursor->registerAddress = GS_XYZ2;
    cursor++;
    cursor->registerValue = (128ULL << 32) | 0x44;
    cursor->registerAddress = GS_ALPHA_1;
    cursor++;
    xglDirectQueueCount += QUEUE_ENTRIES_BETWEEN(queueStart, cursor);
    xglDirectQueueSubmitRef();
}


/* Draws the plane rectangle as two halves with fontQueueRectTwoColors (assert Disp_Frame): the left half up to
 * offset_x + width / 2, the right half from there to offset_x + width. */
void njPlaneDrawRectTwoColors(NjPlane *plane) {
    FontRect rect;
    s32 stateMask;
    u64 redWord;
    u64 alphaWord;
    u64 blueWord;
    u64 greenWord;
    u64 colourPlainFirst;
    u64 colourAlphaFirst;
    s32 alphaScaleFirst;
    u64 redSecond;
    u64 alphaWordSecond;
    u64 blueWordSecond;
    u64 greenWordSecond;
    u64 colourPlainSecond;
    u64 colourAlphaSecond;
    s32 alphaScaleSecond;

    stateMask = xglFontGetStateMask();
    if (plane == 0) {
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 1045, gNjPlaneDispFrameAssertMessage);
    }
    if (plane->modeBits & NJ_PLANE_MODE_ALT_BLEND) {
        fontQueueAlphaBlend(1);
    } else {
        fontQueueAlphaBlend(0);
    }
    rect.left = (s32) plane->offset_x * 16 + NJ_FONT_RECT_ORIGIN_X;
    rect.top = (s32) plane->offset_y * 16 + NJ_FONT_RECT_ORIGIN_Y;
    rect.bottom = (s32) (plane->offset_y + plane->height) * 16 + NJ_FONT_RECT_ORIGIN_Y;
    rect.right = (s32) (plane->offset_x + plane->width * 0.5f) * 16 + NJ_FONT_RECT_ORIGIN_X;
    alphaScaleFirst = xglFontScaleAlpha((u32) plane->level & 0xFF);
    redWord = __fixunssfdi(plane->tint[0]);
    alphaScaleFirst &= 0xFF;
    blueWord = __fixunssfdi(plane->tint[2]) << 16;
    alphaWord = (u64) alphaScaleFirst << 24;
    greenWord = __fixunssfdi(plane->tint[1]) << 8;
    colourAlphaFirst = redWord | alphaWord;
    colourPlainFirst = redWord | greenWord;
    colourAlphaFirst |= blueWord | greenWord;
    colourPlainFirst |= blueWord;
    fontQueueRectTwoColors(&rect, colourPlainFirst, colourAlphaFirst, 0x101);
    rect.left = (s32) (plane->offset_x + plane->width * 0.5f) * 16 + NJ_FONT_RECT_ORIGIN_X;
    rect.right = (s32) (plane->offset_x + plane->width) * 16 + NJ_FONT_RECT_ORIGIN_X;
    alphaScaleSecond = xglFontScaleAlpha((u32) plane->level & 0xFF);
    redSecond = __fixunssfdi(plane->tint[0]);
    alphaScaleSecond &= 0xFF;
    blueWordSecond = __fixunssfdi(plane->tint[2]) << 16;
    alphaWordSecond = (u64) alphaScaleSecond << 24;
    greenWordSecond = __fixunssfdi(plane->tint[1]) << 8;
    colourAlphaSecond = redSecond | alphaWordSecond;
    colourPlainSecond = redSecond | greenWordSecond;
    colourAlphaSecond |= blueWordSecond | greenWordSecond;
    colourPlainSecond |= blueWordSecond;
    fontQueueRectTwoColors(&rect, colourAlphaSecond, colourPlainSecond, 0x101);
    fontQueueColorState(stateMask);
}

void njPlaneInit(NjPlane *plane);

/* Draws the decimal digits of number with the units digit at the source offset and each higher digit one step to its right (so a number of two or more digits reads backwards; the callers draw one digit): mode 0
 * steps 16 pixels with glyphs 43 + digit, mode 1 steps 18 pixels with glyphs 53 + digit. Stops before leading zeros. */
void njPlaneDrawDigitsReversed(NjPlane *plane, s32 number, s32 digitCount, s32 spacingMode) {
    NjPlaneBuffer digitBuffer;
    s32 digit;
    s32 digitIndex;

    for (digitIndex = 0; digitIndex < digitCount; digitIndex++) {
        digit = number % 10;
        number = number / 10;
        if (digit == 0 && number == 0 && digitIndex > 0) {
            break;
        }
        njPlaneInit(&digitBuffer.plane);
        njPlaneSetMode(&digitBuffer.plane, 2);
        njPlaneSetTint(&digitBuffer.plane, plane->tint[0], plane->tint[1], plane->tint[2]);
        njPlaneSetLevel(&digitBuffer.plane, xglFontScaleAlpha((u8) (u32) plane->level));
        switch (spacingMode) {
        case 0:
            njPlaneSetOffset(&digitBuffer.plane, plane->offset_x + (digitIndex << 4), plane->offset_y);
            njPlaneDrawGlyph(&digitBuffer.plane, digit + 43, 0);
            break;
        case 1:
            njPlaneSetOffset(&digitBuffer.plane, plane->offset_x + (digitIndex * 18), plane->offset_y);
            njPlaneDrawGlyph(&digitBuffer.plane, digit + 53, 0);
            break;
        }
    }
}

/* Same as njPlaneDrawDigitsReversed but steps left, from a 24 (mode 0) or 18 (mode 1) pixel base shift. */
void njPlaneDrawDigitsLeft(NjPlane *plane, s32 number, s32 digitCount, s32 spacingMode) {
    NjPlaneBuffer digitBuffer;
    s32 digit;
    s32 digitIndex;

    for (digitIndex = 0; digitIndex < digitCount; digitIndex++) {
        digit = number % 10;
        number = number / 10;
        if (digit == 0 && number == 0 && digitIndex > 0) {
            break;
        }
        njPlaneInit(&digitBuffer.plane);
        njPlaneSetMode(&digitBuffer.plane, 2);
        njPlaneSetTint(&digitBuffer.plane, plane->tint[0], plane->tint[1], plane->tint[2]);
        njPlaneSetLevel(&digitBuffer.plane, xglFontScaleAlpha((u8) (u32) plane->level));
        switch (spacingMode) {
        case 0:
            njPlaneSetOffset(&digitBuffer.plane, plane->offset_x - (digitIndex << 4) - 24.0f, plane->offset_y);
            njPlaneDrawGlyph(&digitBuffer.plane, digit + 43, 0);
            break;
        case 1:
            njPlaneSetOffset(&digitBuffer.plane, plane->offset_x - (digitIndex * 18) - 18.0f, plane->offset_y);
            njPlaneDrawGlyph(&digitBuffer.plane, digit + 53, 0);
            break;
        }
    }
}

/* Queues one JPG texture quad (assert Disp_JPG): state packets, tint and alpha, then the source corner records. width and height are the size of the picture in texels (the bottom-right texel; width also sets the texture buffer width).
 * The empty for loop is kept: it decides the emitted code. */
void njPlaneDrawJpgQuad(NjPlane *plane, s32 width, s32 height) {
    u64 *packet;
    u64 *packetStart;
    u64 cornerX;
    u64 cornerY;
    u64 endX;
    u64 depthBits;
    s32 alpha;
    s32 i;
    f32 offsetX;
    f32 offsetY;
    s32 widthBits;
    s32 heightBits;

    if (plane == 0) {
        assertFailedWithFormat(gNjPlaneAssertCondition, gNjPlaneSourceFileName, 0x485, gNjPlaneDispJpgAssertMessage);
    }
    for (i = width; i >= 2; i /= 2) {
    }
    widthBits = width << 4;
    nmlPacketGsInit();
    heightBits = height << 4;
    packet = (u64 *) &xglDirectQueueBuffer[xglDirectQueueCount];
    packetStart = packet;
    packet[0] = ((u64) (width / 64 + 1) << 14) | 0x6a8103800ULL;
    packet[1] = 6;
    packet += 2;
    packet[0] = 0x1bf000001ff0000ULL;
    packet[1] = 0x40;
    packet += 2;
    packet[0] = 0x30003;
    packet[1] = 0x47;
    packet += 2;
    packet[0] = 1;
    packet[1] = 0x46;
    packet += 2;
    packet[0] = 0x8000000044ULL;
    packet[1] = 0x42;
    packet += 2;
    packet[0] = 0x156;
    packet[1] = 0;
    packet += 2;
    packet[0] = 5;
    packet[1] = 8;
    packet += 2;
    alpha = xglFontScaleAlpha((u8) (u32) plane->level);
    packet[0] = (u64) (s32) plane->tint[0] | ((u64) (s32) plane->tint[1] << 8) |
                ((u64) (s32) plane->tint[2] << 16) | ((u64) (alpha & 0xff) << 24) | 0x100000000ULL;
    packet[1] = 1;
    packet += 2;
    packet[0] = 0;
    packet[1] = 3;
    packet += 2;
    offsetX = plane->offset_x;
    cornerX = __fixunssfdi((offsetX + NJ_GS_ORIGIN_X) * 16.0f);
    offsetY = plane->offset_y;
    cornerY = __fixunssfdi((offsetY + NJ_GS_ORIGIN_Y) * 16.0f);
    depthBits = (u64) (s32) plane->depth << 32;
    packet[0] = cornerX | (cornerY << 16) | depthBits;
    packet[1] = 0xd;
    packet += 2;
    packet[0] = ((u64) heightBits << 16) | (u64) widthBits;
    packet[1] = 3;
    packet += 2;
    endX = __fixunssfdi((offsetX + plane->width + NJ_GS_ORIGIN_X) * 16.0f);
    cornerY = __fixunssfdi((offsetY + plane->height + NJ_GS_ORIGIN_Y) * 16.0f);
    packet[0] = endX | (cornerY << 16) | depthBits;
    packet[1] = 5;
    packet += 2;
    xglDirectQueueCount = QUEUE_COUNT_AS_LONG + QUEUE_ENTRIES_BETWEEN(packetStart, packet);
    xglDirectQueueSubmitRef();
}

/* Queues a textured rectangle as a list of corner records (no assertion); mode bit 0x20 picks the alpha blend. */
void njPlaneQueueTexturedRect(NjPlane *plane) {
    u64 *packet;
    u64 *packetStart;
    f32 offsetX;
    f32 startYArg;
    f32 offsetY;
    f32 midXArg;
    u64 startX;
    u64 startY;
    u64 baseY;
    u64 midX;
    u64 endX;
    u64 rowBits;
    u64 depthBits;
    s32 alpha;

    nmlPacketGsInit();
    packet = (u64 *) &xglDirectQueueBuffer[xglDirectQueueCount];
    packetStart = packet;
    if ((plane->modeBits & NJ_PLANE_MODE_ALT_BLEND) != 0) {
        packet[0] = 0x8000000048ULL;
        packet[1] = 0x42;
        packet += 2;
    } else {
        packet[0] = 0x8000000044ULL;
        packet[1] = 0x42;
        packet += 2;
    }
    packet[0] = 0x1bf000001ff0000ULL;
    packet[1] = 0x40;
    packet += 2;
    packet[0] = 5;
    packet[1] = 8;
    packet += 2;
    packet[0] = 0x30003;
    packet[1] = 0x47;
    packet += 2;
    packet[0] = 0x144;
    packet[1] = 0;
    packet += 2;
    alpha = xglFontScaleAlpha((u8) (u32) plane->level);
    packet[0] = (u64) (s32) plane->tint[0] | ((u64) (s32) plane->tint[1] << 8) |
                ((u64) (s32) plane->tint[2] << 16) | ((u64) (alpha & 0xff) << 24) | 0x100000000ULL;
    packet[1] = 1;
    packet += 2;
    offsetX = plane->offset_x;
    startX = __fixunssfdi((offsetX + NJ_GS_ORIGIN_X) * 16.0f);
    offsetY = plane->offset_y;
    startYArg = (offsetY + plane->height + NJ_GS_ORIGIN_Y) * 16.0f;
    midXArg = offsetX + plane->height + NJ_GS_ORIGIN_X;
    startY = __fixunssfdi(startYArg);
    rowBits = startY << 16;
    depthBits = (u64) plane->depth << 32;
    packet[0] = startX | rowBits | depthBits;
    packet[1] = 13;
    packet += 2;
    midX = __fixunssfdi(midXArg * 16.0f);
    baseY = __fixunssfdi((offsetY + NJ_GS_ORIGIN_Y) * 16.0f);
    packet[0] = midX | (baseY << 16) | depthBits;
    packet[1] = 5;
    packet += 2;
    packet[0] = midX | rowBits | depthBits;
    packet[1] = 5;
    packet += 2;
    endX = __fixunssfdi((offsetX + plane->width + NJ_GS_ORIGIN_X) * 16.0f);
    packet[0] = endX | (baseY << 16) | depthBits;
    packet[1] = 5;
    packet += 2;
    packet[0] = endX | rowBits | depthBits;
    packet[1] = 5;
    packet += 2;
    packet[0] = 0x8000000044ULL;
    packet[1] = 0x42;
    packet += 2;
    xglDirectQueueCount += QUEUE_ENTRIES_BETWEEN(packetStart, packet);
    xglDirectQueueSubmitRef();
}

/* Draws the decimal digits of number centred on the source offset, spaced by scale*2/3; zero draws one glyph 43. */
void njPlaneDrawNumberCentred(NjPlane *plane, s32 number, s32 scale) {
    NjPlaneBuffer digitBuffer;
    s32 digits;
    s32 remaining;
    s32 digit;
    s32 spacing;
    s32 firstX;
    s32 i;
    s32 alpha;

    spacing = (scale * 2) / 3;
    digits = 0;
    remaining = number;
    if (number != 0) {
        do {
            if (remaining != 0) {
                digits++;
            }
            remaining /= 10;
        } while (remaining != 0);
    }
    if (digits == 0) {
        firstX = plane->offset_x - (f32) (spacing / 2);
        njPlaneInit(&digitBuffer.plane);
        njPlaneSetSize(&digitBuffer.plane, scale, scale);
        njPlaneSetTint(&digitBuffer.plane, plane->tint[0], plane->tint[1], plane->tint[2]);
        alpha = xglFontScaleAlpha((u8) (u32) plane->level);
        njPlaneSetLevel(&digitBuffer.plane, alpha);
        njPlaneSetOffset(&digitBuffer.plane, firstX, plane->offset_y);
        njPlaneDrawGlyph(&digitBuffer.plane, 43, 0);
    } else {
        firstX = (s32) (plane->offset_x + (f32) ((digits * spacing) / 2) - (f32) scale);
        for (i = 0; i < digits; i++) {
            digit = number % 10;
            number = number / 10;
            njPlaneInit(&digitBuffer.plane);
            njPlaneSetSize(&digitBuffer.plane, scale, scale);
            njPlaneSetTint(&digitBuffer.plane, plane->tint[0], plane->tint[1], plane->tint[2]);
            alpha = xglFontScaleAlpha((u8) (u32) plane->level);
            njPlaneSetLevel(&digitBuffer.plane, alpha);
            njPlaneSetOffset(&digitBuffer.plane, (firstX - i * spacing), plane->offset_y);
            njPlaneDrawGlyph(&digitBuffer.plane, digit + 43, 0);
        }
    }
}

/* Draws the decimal digits of number left to right, starting a third of a digit left of the plane offset (units digit last), spaced by scale*2/3, one glyph 43 + digit each. Zero draws nothing. */
void njPlaneDrawNumberFrom(NjPlane *plane, s32 number, s32 scale) {
    NjPlaneBuffer digitBuffer;
    s32 spacing = scale * 2 / 3;
    s32 digits = 0;
    s32 remaining;
    s32 firstX;
    s32 digit;
    s32 i;

    remaining = number;
    if (number != 0) {
        do {
            if (remaining != 0) {
                digits++;
            }
            remaining /= 10;
        } while (remaining != 0);
    }
    firstX = (s32) (plane->offset_x + (f32) (digits * spacing) - (f32) scale);

    for (i = 0; i < digits; i++) {
        digit = number % 10;
        number /= 10;
        njPlaneInit(&digitBuffer);
        njPlaneSetSize(&digitBuffer, scale, scale);
        njPlaneSetTint(&digitBuffer, plane->tint[0], plane->tint[1], plane->tint[2]);
        njPlaneSetLevel(&digitBuffer, xglFontScaleAlpha((u8) (u32) plane->level));
        njPlaneSetOffset(&digitBuffer, (firstX - i * spacing), plane->offset_y);
        njPlaneDrawGlyph(&digitBuffer, digit + 43, 0);
    }
}

typedef struct NjTextRecord {
    s32 x;            /* 0x00, pen x: moved left by the measured width */
    s32 y;            /* 0x04 */
    s32 planeMode;    /* 0x08 */
    s32 fontSize;     /* 0x0C */
    const char *text; /* 0x10 */
    f32 tint[3];      /* 0x14 */
    f32 level;        /* 0x20 */
} NjTextRecord;

/* Draws one character of a text record at (x, y): letters map to glyph codes 0..25 (+63 upper, +89 lower), some
 * punctuation to s, t, u, x; glyph 75 moves y by 1, other lowercase characters by 2. */
void njPlaneDrawTextChar(s32 x, s32 y, s8 character, NjTextRecord *textRecordSource) {
    NjTextRecord snapshot = *textRecordSource;
    NjTextRecord *textRecord = &snapshot;
    NjPlaneBuffer charBuffer;
    u32 glyph = (u32) -1;
    s32 isUpper = 0;
    s32 glyphKind;
    s32 drawMode = textRecord->planeMode;

    if ((u8) (character - 65) < 26) {
        glyph = character - 65;
        isUpper = 1;
    } else if ((u8) (character - 97) < 26) {
        glyph = character - 97;
    }
    if (glyph < 26) {
        glyphKind = 0;
    } else if (character == ':') {
        glyphKind = 1;
    } else if (character == '.') {
        glyphKind = 2;
    } else if (character == '!') {
        glyphKind = 3;
    } else if (character == '-') {
        glyphKind = 4;
    } else {
        glyphKind = glyph;
    }
    switch (glyphKind) {
    case 0:
        glyph = isUpper ? glyph + 63 : glyph + 89;
        break;
    case 1:
        glyph = 's';
        break;
    case 2:
        glyph = 't';
        break;
    case 3:
        glyph = 'u';
        break;
    case 4:
        glyph = 'x';
        break;
    }

    njPlaneInit(&charBuffer.plane);
    if (glyph == 75) {
        y += 1;
    } else if (!isUpper) {
        y += 2;
    }
    njPlaneSetOffset(&charBuffer.plane, x, y);
    njPlaneSetMode(&charBuffer.plane, drawMode);
    njPlaneSetTint(&charBuffer.plane, textRecord->tint[0], textRecord->tint[1], textRecord->tint[2]);
    njPlaneSetLevel(&charBuffer.plane, textRecord->level);
    njPlaneSetSize(&charBuffer.plane, textRecord->fontSize, textRecord->fontSize);
    njPlaneDrawGlyph(&charBuffer, glyph, 0);
}

void xglFontBindAtlas(void);

/* Draws a string from a text record: the advance is size*14/18 per character, halved for a space and shortened or
 * lengthened for f/j/l, i, t and m. Flushes the font buffer first. */
void njPlaneDrawTextRecord(NjTextRecord *textRecordSource) {
    NjTextRecord snapshot = *textRecordSource;
    NjTextRecord *textRecord = &snapshot;
    s32 x = snapshot.x;
    s32 y = snapshot.y;
    const u8 *text = snapshot.text;
    s32 charUnit = snapshot.fontSize * 14 / 18;
    s32 textChar;
    s16 textCode;

    xglFontBindAtlas();
    for (textCode = textChar = *text; textCode != 0; textChar = textCode = *++text) {
        switch ((s8) textCode) {
        case ' ':
            x += charUnit / 2;
            break;
        case 'S':
            x -= 1;
            njPlaneDrawTextChar(x, y, 'S', textRecord);
            x += charUnit;
            break;
        case 'i':
            njPlaneDrawTextChar(x, y, 'i', textRecord);
            x += charUnit - 6;
            break;
        case 'f':
        case 'j':
        case 'l':
            njPlaneDrawTextChar(x, y, textChar, textRecord);
            x += charUnit - 4;
            break;
        case 't':
            njPlaneDrawTextChar(x, y, 't', textRecord);
            x += charUnit - 2;
            break;
        case 'm':
            njPlaneDrawTextChar(x, y, 'm', textRecord);
            x += charUnit + 2;
            break;
        default:
            njPlaneDrawTextChar(x, y, textChar, textRecord);
            x += charUnit;
            break;
        }
    }
}

/* Draws the text of a record centred on its x: measures the advance width, moves x left by half, then draws. */
void njPlaneDrawTextRecordCentred(NjTextRecord *textRecordSource) {
    NjTextRecord snapshot = *textRecordSource;
    NjTextRecord *textRecord = &snapshot;
    const char *text = snapshot.text;
    s32 charUnit = snapshot.fontSize * 14 / 18;
    s32 width = 0;

    for (; *text != 0; text++) {
        switch (*text) {
        case ' ':
            width += charUnit / 2;
            break;
        case 'i':
            width += charUnit - 6;
            break;
        case 'f':
        case 'j':
        case 'l':
            width += charUnit - 4;
            break;
        case 't':
            width += charUnit - 2;
            break;
        case 'm':
            width += charUnit + 2;
            break;
        default:
            width += charUnit;
            break;
        }
    }
    textRecord->x -= width / 2;
    njPlaneDrawTextRecord(textRecord);
}

/* Draws the text of a record right-aligned at its x: measures the advance width, moves x left by all of it, then draws. */
void njPlaneDrawTextRecordRight(NjTextRecord *textRecordSource) {
    NjTextRecord snapshot = *textRecordSource;
    NjTextRecord *textRecord = &snapshot;
    const char *text = snapshot.text;
    s32 charUnit = snapshot.fontSize * 14 / 18;
    s32 width = 0;

    for (; *text != 0; text++) {
        switch (*text) {
        case ' ':
            width += charUnit / 2;
            break;
        case 'f':
        case 'i':
        case 'j':
        case 'l':
            width += charUnit - 4;
            break;
        case 't':
            width += charUnit - 2;
            break;
        case 'm':
            width += charUnit + 2;
            break;
        default:
            width += charUnit;
            break;
        }
    }
    textRecord->x -= width;
    njPlaneDrawTextRecord(textRecord);
}

void njPlaneDrawRangeIndicator(void);

/* Installs njPlaneDrawRangeIndicator in final packet callback slot 10 of gRenderStateBlock (nonzero), or clears the slot. */
void njPlaneSetHook(s32 installHook) {
    if (installHook != 0) {
        if (gRenderStateBlock.finalPacketCallbacks[10] != njPlaneDrawRangeIndicator) {
            gRenderStateBlock.finalPacketCallbacks[10] = njPlaneDrawRangeIndicator;
        }
    } else {
        gRenderStateBlock.finalPacketCallbacks[10] = 0;
    }
}

static s32 gNjPlaneRequestedRange;
static s32 gNjPlaneClampedRange;
static s32 gNjPlaneRangeExtent;

const char gGetCompleteMethodName[16] = "getComplete";

const char gGetAddrOnMethodName[16] = "getAddrOn";

const char gAddrOnMethodName[8] = "addrOn";

const char gSetFlagMethodName[8] = "setFlag";

/* Stores the requested range and the extent, and the clamped range (the requested one, limited to rangeLimit). */
void njPlaneSetClampedRange(s32 requestedRange, s32 rangeLimit, s32 rangeExtent) {
    gNjPlaneRequestedRange = requestedRange;
    gNjPlaneRangeExtent = rangeExtent;
    gNjPlaneClampedRange = requestedRange;
    if (requestedRange >= rangeLimit) {
        gNjPlaneClampedRange = rangeLimit;
    }
}

/* Stores the requested range and the extent without clamping. */
void njPlaneSetRange(s32 requestedRange, s32 rangeExtent) {
    gNjPlaneRequestedRange = requestedRange;
    gNjPlaneRangeExtent = rangeExtent;
}

extern int gNjPlaneSpriteRecordTable[700];
void njPlaneSubmitGsRecords(NjPlane *plane);

/* Draws a range gauge: two background planes, then for each unit of the requested range a marker pair (planeC/planeD),
 * whose colour depends on the clamped range. */
void njPlaneDrawRangeGauge(void) {
    NjPlaneBuffer planeA;
    NjPlaneBuffer planeB;
    NjPlaneBuffer planeC;
    NjPlaneBuffer planeD;
    s32 extent;
    extern void njPlaneDrawGlyph();
    s32 i;
    s32 barX;
    s32 barWidth;

    extent = gNjPlaneSpriteRecordTable[657] * (gNjPlaneRequestedRange + 1);
    njPlaneInit(&planeA.plane);
    barX = 506 - extent;
    barWidth = extent + 6;
    njPlaneSetOffset(&planeA.plane, barX, 402.0f);
    njPlaneSetSize(&planeA.plane, barWidth, 5.0f);
    njPlaneSetTint(&planeA.plane, 0.0f, 0.0f, 0.0f);
    njPlaneSetLevel(&planeA.plane, 128.0f);

    njPlaneInit(&planeB.plane);
    extent += 2;
    njPlaneSetOffset(&planeB.plane, (barX + 2), 404.0f);
    njPlaneSetSize(&planeB.plane, extent, 1.0f);
    njPlaneSetTint(&planeB.plane, 165.0f, 165.0f, 165.0f);
    njPlaneSetLevel(&planeB.plane, 128.0f);

    njPlaneSubmitGsRecords(&planeA.plane);
    njPlaneSubmitGsRecords(&planeB.plane);
    xglFontBindAtlas();

    for (i = 0; i < gNjPlaneRequestedRange; i++) {
        njPlaneInit(&planeC.plane);
        njPlaneSetOffset(&planeC.plane, (508 - gNjPlaneSpriteRecordTable[657] * (i + 2)), 406.0f);
        njPlaneSetMode(&planeC.plane, 2);
        njPlaneSetTint(&planeC.plane, 128.0f, 128.0f, 128.0f);
        njPlaneSetLevel(&planeC.plane, 32.0f);

        njPlaneInit(&planeD.plane);
        njPlaneSetOffset(&planeD.plane, (510 - gNjPlaneSpriteRecordTable[657] * (i + 2)), 407.0f);
        njPlaneSetMode(&planeD.plane, 2);
        njPlaneSetTint(&planeD.plane, 128.0f, 0.0f, 0.0f);
        if (gNjPlaneRangeExtent != 0) {
            if (i < gNjPlaneClampedRange) {
                njPlaneSetTint(&planeC.plane, 96.0f, 64.0f, 256.0f);
                njPlaneSetLevel(&planeC.plane, 128.0f);
            }
            njPlaneSetLevel(&planeD.plane, 0.0f);
        } else {
            if (i < gNjPlaneClampedRange) {
                njPlaneSetTint(&planeC.plane, 96.0f, 64.0f, 256.0f);
                njPlaneSetLevel(&planeC.plane, 48.0f);
            }
            njPlaneSetLevel(&planeD.plane, 0.0f);
        }
        njPlaneDrawGlyph(&planeC.plane, 0x83, 0);
        njPlaneDrawGlyph(&planeD.plane, 0x77, 0);
    }
}

/* FontRect left/right of an x in plane units: 16 per unit from NJ_FONT_RECT_ORIGIN_X (1/16 pixel). */
static __inline__ s32 njFontRectX(s32 x) {
    return x * 16 + NJ_FONT_RECT_ORIGIN_X;
}

/* FontRect top/bottom of a y in plane units: 16 per unit from NJ_FONT_RECT_ORIGIN_Y (1/16 pixel). */
static __inline__ s32 njFontRectY(s32 y) {
    return y * 16 + NJ_FONT_RECT_ORIGIN_Y;
}

extern int njRangeIndicatorLayout[12];

s32 messageTextGet(s32 id);
void njPlaneDrawTextRecordRight(NjTextRecord *textRecordSource);

/*
 * Draws the ten-slot range indicator: a dark plate behind a lighter one, the message 27 right-aligned on
 * it, then a pair of marker glyphs per slot, lit up while the slot is below the requested range.
 */
void njPlaneDrawRangeIndicator(void) {
    NjPlaneBuffer plateBack;
    NjPlaneBuffer plateFront;
    FontRect rect;
    NjTextRecord label;
    NjPlaneBuffer markerLight;
    NjPlaneBuffer markerDark;
    s32 savedColorIndex;
    s32 savedStateMask;
    s32 rangeIndex;
    s32 markerShift;
    s32 plateBottom;
    s32 labelX;

    s32 *rangeLayout = njRangeIndicatorLayout;

    markerShift = 0;
    rangeIndex = 0;
    labelX = 0x200;
    savedColorIndex = xglFontGetDepthIndex();
    savedStateMask = xglFontGetStateMask();
    plateBottom = rangeLayout[1] + rangeLayout[5];
    njPlaneInit(&plateBack.plane);
    njPlaneSetOffset(&plateBack.plane, 300.0f, plateBottom - 2);
    njPlaneSetSize(&plateBack.plane, 212.0f, 5.0f);
    njPlaneSetTint(&plateBack.plane, 0.0f, 0.0f, 0.0f);
    njPlaneSetLevel(&plateBack.plane, 128.0f);
    njPlaneInit(&plateFront.plane);
    njPlaneSetOffset(&plateFront.plane, 302.0f, plateBottom);
    njPlaneSetSize(&plateFront.plane, 208.0f, 1.0f);
    njPlaneSetTint(&plateFront.plane, 165.0f, 165.0f, 165.0f);
    njPlaneSetLevel(&plateFront.plane, 128.0f);
    njPlaneSubmitGsRecords(&plateBack.plane);
    njPlaneSubmitGsRecords(&plateFront.plane);
    xglFontSetDepthIndex(0xFFFF01);
    rect.left = njFontRectX((*(u16 *) &rangeLayout[6]) + 300);
    rect.top = njFontRectY((*(u16 *) &rangeLayout[1]) + (*(u16 *) &rangeLayout[7]));
    rect.right = njFontRectX((*(u16 *) &rangeLayout[6]) + 514);
    rect.bottom = njFontRectY((*(u16 *) &rangeLayout[1]) + (*(u16 *) &rangeLayout[7]) + 34);
    fontQueueRectTwoColors(&rect, 0, 0x40000000, 0x101);
    xglFontBindAtlas();
    label.x = labelX - njRangeIndicatorLayout[2];
    label.y = njRangeIndicatorLayout[1] + njRangeIndicatorLayout[3];
    label.planeMode = 0;
    label.fontSize = 0x10;
    label.level = 128.0f;
    label.tint[2] = 128.0f;
    label.tint[1] = 128.0f;
    label.tint[0] = 128.0f;
    label.text = (const char *) messageTextGet(27);
    njPlaneDrawTextRecordRight(&label);
    do {
        njPlaneInit(&markerLight.plane);
        njPlaneSetOffset(&markerLight.plane, njRangeIndicatorLayout[0] + njRangeIndicatorLayout[10] - markerShift,
                         njRangeIndicatorLayout[1] + njRangeIndicatorLayout[11]);
        njPlaneSetMode(&markerLight.plane, 2);
        njPlaneInit(&markerDark.plane);
        njPlaneSetOffset(&markerDark.plane, njRangeIndicatorLayout[0] + njRangeIndicatorLayout[10] - markerShift + 2,
                         njRangeIndicatorLayout[1] + njRangeIndicatorLayout[11] - 1);
        markerShift += 20;
        njPlaneSetMode(&markerDark.plane, 2);
        njPlaneSetTint(&markerDark.plane, 128.0f, 0.0f, 0.0f);
        if (gNjPlaneRangeExtent != 0) {
            if (rangeIndex < gNjPlaneRequestedRange) {
                njPlaneSetTint(&markerLight.plane, 96.0f, 64.0f, 256.0f);
                njPlaneSetLevel(&markerLight.plane, 128.0f);
            } else {
                njPlaneSetTint(&markerLight.plane, 128.0f, 128.0f, 128.0f);
                njPlaneSetLevel(&markerLight.plane, 32.0f);
            }
            njPlaneSetLevel(&markerDark.plane, 0.0f);
        } else {
            if (rangeIndex < gNjPlaneRequestedRange) {
                njPlaneSetTint(&markerLight.plane, 96.0f, 64.0f, 256.0f);
                njPlaneSetLevel(&markerLight.plane, 80.0f);
            } else {
                njPlaneSetTint(&markerLight.plane, 128.0f, 128.0f, 128.0f);
                njPlaneSetLevel(&markerLight.plane, 32.0f);
            }
            njPlaneSetLevel(&markerDark.plane, 128.0f);
        }
        njPlaneDrawGlyph(&markerLight.plane, 0x83, 0);
        njPlaneDrawGlyph(&markerDark.plane, 0x77, 0);
        rangeIndex++;
    } while (rangeIndex < 10);
    fontQueueColorState(savedStateMask);
    xglFontSetDepthIndex(savedColorIndex);
}

/* Spawns two planes at (baseX, baseY) with size 12x12 and draws glyphs 0x87 and 0x88 into them; the first
 * sits 4 pixels higher when layer is below 0x10. */
void njPlaneSpawnPair(s32 baseX, s32 baseY, s32 layer) {
    NjPlaneBuffer firstPlane;
    NjPlaneBuffer secondPlane;
    f32 x;
    f32 y;

    njPlaneInit(&firstPlane.plane);
    if (layer < 0x10) {
        x = baseX;
        y = baseY;
        njPlaneSetOffset(&firstPlane.plane, x, baseY - 4);
    } else {
        x = baseX;
        y = baseY;
        njPlaneSetOffset(&firstPlane.plane, x, y);
    }
    njPlaneSetSize(&firstPlane.plane, 12.0f, 12.0f);
    njPlaneInit(&secondPlane.plane);
    njPlaneSetOffset(&secondPlane.plane, x, y);
    njPlaneSetSize(&secondPlane.plane, 12.0f, 12.0f);
    njPlaneDrawGlyph(&firstPlane.plane, 0x87, 0);
    njPlaneDrawGlyph(&secondPlane.plane, 0x88, 0);
}

void njStringReset(u8 *stringHeader);
void njStringSetFlags(u8 *stringHeader, s32 styleFlags);
void njStringSetLineText(u8 *stringHeader, s32 limit);
void njStringSetTint(u8 *stringHeader, u64 color);
void njStringSetPosition(u8 *stringHeader, f32 x, f32 y);
void njStringSetDepth(u8 *stringHeader, s32 text);
s32 njStringDraw(u8 *stringHeader);

/* Draws message 343 through an njString header at (256, 224) with the scissor, colour clamp, alpha and primitive packets. */
void njPlaneDrawMessage343(void) {
    u8 stringHeader[0x100];
    s32 queueIndex;
    u64 *packet;
    u64 *packetStart;

    xglFontSetAlphaScale(0x80);
    njStringReset(stringHeader);
    njStringSetFlags(stringHeader, 0x10C);
    njStringSetLineText(stringHeader, messageTextGet(343));
    njStringSetTint(stringHeader, 0x80808080);
    njStringSetPosition(stringHeader, 256.0f, 224.0f);
    njStringSetDepth(stringHeader, 0x00FFFFFF);
    nmlPacketGsInit();
    queueIndex = xglDirectQueueCount;
    packet = (u64 *) &xglDirectQueueBuffer[queueIndex];
    packetStart = packet;
    GS_PUT(packet, GS_SCISSOR_1, GS_SET_SCISSOR(0, 0x200, 0, 0x1C0));
    GS_PUT(packet, GS_COLCLAMP, 1);
    GS_PUT(packet, GS_ALPHA_1, GS_SET_ALPHA(1, 2, 2, 2, 0x40));
    GS_PUT(packet, GS_PRIM, GS_SET_PRIM(6, 0, 0, 0, 1, 0, 1, 0, 0));
    GS_PUT(packet, GS_CLAMP_1, GS_SET_CLAMP(1, 1, 0, 0, 0, 0));
    GS_PUT(packet, GS_RGBAQ, GS_SET_RGBAQ(0x80, 0x80, 0x80, 0x80, 1));
    GS_PUT(packet, 0x0D, GS_SET_XYZ(0x7000, 0x7200, 0xFFFFFF));
    GS_PUT(packet, GS_XYZ2, GS_SET_XYZ(0x9000, 0x8E00, 0xFFFFFF));
    xglDirectQueueCount = queueIndex + QUEUE_ENTRIES_BETWEEN(packetStart, packet);
    xglDirectQueueSubmitRef();
    njStringDraw(stringHeader);
}

/* Draws message 344 like njPlaneDrawMessage343, with a TEST_1 record in the state packets. */
void njPlaneDrawMessageZTest(void) {
    u8 stringHeader[0x100];
    s32 queueIndex;
    u64 *packet;
    u64 *packetStart;

    xglFontSetAlphaScale(0x80);
    njStringReset(stringHeader);
    njStringSetFlags(stringHeader, 0x10C);
    njStringSetLineText(stringHeader, messageTextGet(344));
    njStringSetTint(stringHeader, 0x80808080);
    njStringSetPosition(stringHeader, 256.0f, 224.0f);
    njStringSetDepth(stringHeader, 0x00FFFFFF);
    nmlPacketGsInit();
    queueIndex = xglDirectQueueCount;
    packet = (u64 *) &xglDirectQueueBuffer[queueIndex];
    packetStart = packet;
    GS_PUT(packet, GS_SCISSOR_1, GS_SET_SCISSOR(0, 0x200, 0, 0x1C0));
    GS_PUT(packet, GS_COLCLAMP, 1);
    GS_PUT(packet, GS_TEST_1, GS_SET_TEST(1, 1, 0, 0, 0, 0, 1, 1));
    GS_PUT(packet, GS_ALPHA_1, GS_SET_ALPHA(1, 2, 2, 2, 0x40));
    GS_PUT(packet, GS_PRIM, GS_SET_PRIM(6, 0, 0, 0, 1, 0, 1, 0, 0));
    GS_PUT(packet, GS_CLAMP_1, GS_SET_CLAMP(1, 1, 0, 0, 0, 0));
    GS_PUT(packet, GS_RGBAQ, GS_SET_RGBAQ(0x80, 0x80, 0x80, 0x80, 1));
    GS_PUT(packet, 0x0D, GS_SET_XYZ(0x7000, 0x7200, 0xFFFFFF));
    GS_PUT(packet, GS_XYZ2, GS_SET_XYZ(0x9000, 0x8E00, 0xFFFFFF));
    xglDirectQueueCount = queueIndex + QUEUE_ENTRIES_BETWEEN(packetStart, packet);
    xglDirectQueueSubmitRef();
    njStringDraw(stringHeader);
}

int gNjPlaneSpriteRecordTable[700] = {
    0, 9, 0, 0, 0, 259, 9, 26,
    45, 840, 291, 9, 26, 45, 840, 323,
    9, 26, 45, 844, 355, 9, 26, 45,
    844, 387, 9, 26, 45, 856, 419, 9,
    26, 45, 856, 451, 9, 26, 45, 860,
    483, 9, 26, 45, 860, 259, 73, 26,
    45, 872, 291, 73, 26, 45, 872, 323,
    73, 26, 45, 876, 355, 73, 26, 45,
    876, 387, 73, 26, 45, 888, 419, 73,
    26, 45, 888, 321, 129, 25, 44, 880,
    347, 129, 25, 44, 880, 373, 129, 25,
    44, 880, 513, 54, 87, 17, 952, 600,
    54, 67, 17, 952, 667, 54, 101, 17,
    952, 513, 71, 61, 17, 952, 574, 71,
    67, 17, 952, 581, 162, 63, 10, 920,
    581, 173, 63, 10, 920, 581, 184, 63,
    10, 920, 644, 154, 34, 22, 908, 398,
    128, 92, 10, 868, 398, 138, 92, 10,
    868, 204, 119, 19, 6, 816, 204, 125,
    19, 6, 816, 227, 54, 29, 32, 812,
    513, 114, 67, 15, 924, 513, 130, 67,
    15, 924, 513, 146, 67, 15, 924, 513,
    162, 67, 15, 924, 513, 178, 67, 15,
    924, 645, 114, 39, 39, 904, 724, 114,
    40, 39, 904, 685, 114, 39, 39, 904,
    223, 119, 9, 8, 816, 223, 127, 9,
    8, 816, 322, 175, 59, 15, 880, 728,
    89, 24, 24, 940, 513, 89, 23, 24,
    940, 536, 89, 24, 24, 940, 560, 89,
    24, 24, 940, 584, 89, 24, 24, 940,
    608, 89, 24, 24, 940, 632, 89, 24,
    24, 940, 656, 89, 24, 24, 940, 680,
    89, 24, 24, 940, 704, 89, 24, 24,
    940, 674, 0, 18, 18, 956, 513, 0,
    17, 18, 956, 530, 0, 18, 18, 956,
    548, 0, 18, 18, 956, 566, 0, 18,
    18, 956, 584, 0, 18, 18, 956, 602,
    0, 18, 18, 956, 620, 0, 18, 18,
    956, 638, 0, 18, 18, 956, 656, 0,
    18, 18, 956, 513, 18, 17, 18, 956,
    530, 18, 18, 18, 956, 548, 18, 18,
    18, 956, 566, 18, 18, 18, 956, 584,
    18, 18, 18, 956, 602, 18, 18, 18,
    956, 620, 18, 18, 18, 956, 638, 18,
    18, 18, 956, 656, 18, 18, 18, 956,
    674, 18, 18, 18, 956, 692, 18, 18,
    18, 956, 710, 18, 18, 18, 956, 728,
    19, 18, 17, 956, 746, 18, 18, 18,
    956, 513, 36, 17, 18, 956, 530, 36,
    18, 18, 956, 548, 36, 18, 18, 956,
    567, 36, 17, 18, 956, 584, 36, 18,
    18, 956, 602, 36, 18, 18, 956, 620,
    36, 18, 18, 956, 638, 36, 18, 18,
    956, 656, 36, 18, 18, 956, 674, 36,
    18, 18, 956, 692, 36, 18, 18, 956,
    710, 36, 18, 18, 956, 768, 33, 18,
    17, 972, 786, 32, 18, 18, 972, 804,
    32, 18, 18, 972, 822, 32, 18, 18,
    972, 840, 32, 18, 18, 972, 858, 32,
    18, 18, 972, 876, 32, 18, 18, 972,
    894, 32, 18, 18, 972, 912, 32, 18,
    18, 972, 930, 32, 18, 18, 972, 948,
    32, 18, 18, 972, 966, 32, 18, 18,
    972, 984, 32, 18, 17, 972, 1002, 32,
    18, 18, 972, 769, 50, 17, 18, 972,
    786, 50, 18, 18, 972, 804, 50, 18,
    18, 972, 822, 50, 17, 18, 972, 840,
    50, 18, 18, 972, 858, 50, 18, 18,
    972, 876, 50, 18, 18, 972, 894, 50,
    18, 18, 972, 912, 50, 18, 18, 972,
    930, 50, 18, 18, 972, 948, 50, 18,
    18, 972, 966, 50, 18, 18, 972, 692,
    0, 18, 18, 956, 710, 0, 18, 18,
    956, 728, 0, 18, 18, 956, 136, 135,
    16, 15, 796, 152, 119, 16, 15, 796,
    152, 135, 16, 15, 796, 136, 119, 16,
    15, 796, 399, 148, 30, 41, 864, 678,
    154, 17, 22, 908, 696, 154, 12, 11,
    908, 696, 165, 12, 11, 908, 709, 154,
    17, 22, 908, 644, 176, 44, 15, 908,
    430, 149, 20, 17, 864, 449, 149, 20,
    17, 864, 430, 168, 20, 17, 864, 451,
    169, 18, 17, 864, 483, 149, 1, 24,
    864, 472, 149, 13, 24, 864, 487, 149,
    16, 24, 864, 181, 135, 15, 16, 816,
    197, 135, 15, 16, 816, 237, 146, 18,
    4, 816, 165, 151, 24, 25, 800, 189,
    151, 22, 22, 800
};

int gNjPlaneLargeRectTable[90] = {
    0, 0, 124, 140, 1800, 0, 140, 124,
    140, 1804, 0, 280, 124, 140, 1816, 124,
    0, 124, 140, 1820, 124, 140, 124, 140,
    1832, 124, 280, 124, 140, 1836, 256, 0,
    124, 140, 1864, 256, 140, 124, 140, 1868,
    256, 280, 124, 140, 1880, 380, 0, 124,
    140, 1884, 380, 140, 124, 140, 1896, 380,
    280, 124, 140, 1900, 512, 0, 124, 140,
    1928, 512, 140, 124, 140, 1932, 512, 280,
    124, 140, 1944, 512, 280, 124, 140, 1944,
    512, 280, 124, 140, 1944, 512, 280, 124,
    140, 1944
};

int gNjPlaneSmallRectTable[90] = {
    0, 0, 75, 65, 776, 75, 0, 75,
    65, 780, 150, 0, 75, 65, 792, 0,
    65, 75, 65, 796, 75, 65, 75, 65,
    808, 150, 65, 75, 65, 812, 0, 130,
    75, 65, 824, 75, 130, 75, 65, 828,
    256, 0, 75, 65, 840, 331, 0, 75,
    65, 844, 406, 0, 75, 65, 856, 256,
    65, 75, 65, 860, 331, 65, 75, 65,
    872, 406, 65, 75, 65, 876, 256, 130,
    75, 65, 888, 256, 130, 75, 65, 888,
    256, 130, 75, 65, 888, 256, 130, 75,
    65, 888
};

char gNjFontCellGroups[16] = "8,@\x00" "(7@\x00" "\x90" "8@";

int njRangeIndicatorLayout[12] = {
    399, 397, 32, 1, 2, 17, 0, 17,
    80, 20, 81, 21
};
