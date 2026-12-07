#include "common.h"
#include "main/ee_stdarg.h"

typedef int s32;

typedef float f32;

#include "gs.h"

/* Glyph stroke data of the debug text: a glyph is its advance, then (x, y) byte pairs; GLYPH_BREAK lifts the pen
 * and DEBUG_GLYPH_END ends it. Each glyph array is named after its character; the pointer tables are indexed by
 * character code minus a base (the compiler folds the base into the table address). The strokes are lines drawn by the
 * developer tools (event viewer, profile list). */
extern u16 gRenderDepthBase[];
extern u64 (*xglDirectQueueBuffer)[2];
extern int xglDirectQueueCount;

/* kept: the one-member views keep the int queue count and the buffer pointer in their own alias sets. */
typedef struct DirectQueueBufferView {
    u64 (*records)[2];
} DirectQueueBufferView;

typedef struct DirectQueueCountView {
    int queueCount;
} DirectQueueCountView;

#define DEBUG_GLYPH_STROKE_BREAK 0xFE
#define DEBUG_GLYPH_END 0xFF
#define GLYPH_BREAK DEBUG_GLYPH_STROKE_BREAK, DEBUG_GLYPH_STROKE_BREAK

#define QUEUE_COUNT (((DirectQueueCountView *) &xglDirectQueueCount)->queueCount)

/* The next free A+D record of the direct queue, as two words. */
static inline u64 *queueBegin(void) {
    return ((DirectQueueBufferView *) &xglDirectQueueBuffer)->records[QUEUE_COUNT];
}

/* Adds the quadwords written between packetStart and cursor to the queue count. */
static inline void queueCommit(u64 *cursor, u64 *packetStart) {
    QUEUE_COUNT += ((u32) cursor - (u32) packetStart) >> 4;
}

/* The digit glyphs '0'..'9' (the first ten entries of the upper-case table). */

/* '0' */
u8 gDebugGlyphZero[28] = {
    7,  /* advance */
    1, 2,  1, 6,  2, 7,  4, 7,  5, 6,  5, 2,
    4, 1,  2, 1,  1, 2,  GLYPH_BREAK,  5, 2,  1, 6,
    5, 2,
    DEBUG_GLYPH_END,
};

/* '1' */
u8 gDebugGlyphOne[10] = {
    7,  /* advance */
    2, 2,  3, 1,  3, 7,  3, 1,
    DEBUG_GLYPH_END,
};

/* '2' */
u8 gDebugGlyphTwo[18] = {
    7,  /* advance */
    1, 2,  2, 1,  4, 1,  5, 2,  5, 3,  1, 7,
    5, 7,  1, 7,
    DEBUG_GLYPH_END,
};

/* '3' */
u8 gDebugGlyphThree[30] = {
    7,  /* advance */
    1, 2,  2, 1,  4, 1,  5, 2,  5, 3,  4, 4,
    2, 4,  4, 4,  5, 5,  5, 6,  4, 7,  2, 7,
    1, 6,  2, 7,
    DEBUG_GLYPH_END,
};

/* '4' */
u8 gDebugGlyphFour[12] = {
    7,  /* advance */
    4, 7,  4, 1,  1, 6,  5, 6,  1, 6,
    DEBUG_GLYPH_END,
};

/* '5' */
u8 gDebugGlyphFive[22] = {
    7,  /* advance */
    5, 1,  1, 1,  1, 4,  4, 4,  5, 5,  5, 6,
    4, 7,  2, 7,  1, 6,  2, 7,
    DEBUG_GLYPH_END,
};

/* '6' */
u8 gDebugGlyphSix[24] = {
    7,  /* advance */
    5, 2,  4, 1,  2, 1,  1, 2,  1, 6,  2, 7,
    4, 7,  5, 6,  5, 5,  4, 4,  1, 4,
    DEBUG_GLYPH_END,
};

/* '7' */
u8 gDebugGlyphSeven[10] = {
    7,  /* advance */
    1, 1,  5, 1,  2, 7,  5, 1,
    DEBUG_GLYPH_END,
};

/* '8' */
u8 gDebugGlyphEight[36] = {
    7,  /* advance */
    2, 1,  4, 1,  5, 2,  5, 3,  4, 4,  2, 4,
    1, 5,  1, 6,  2, 7,  4, 7,  5, 6,  5, 5,
    4, 4,  2, 4,  1, 3,  2, 3,  2, 1,
    DEBUG_GLYPH_END,
};

/* '9' */
u8 gDebugGlyphNine[24] = {
    7,  /* advance */
    1, 6,  2, 7,  4, 7,  5, 6,  5, 2,  4, 1,
    2, 1,  1, 2,  1, 3,  2, 4,  5, 4,
    DEBUG_GLYPH_END,
};

u8 gDebugGlyphUnderscore[8] = {
    7,  /* advance */
    0, 7,  6, 7,  0, 7,
    DEBUG_GLYPH_END,
};

u8 gDebugGlyphPeriod[12] = {
    7,  /* advance */
    2, 6,  3, 6,  3, 7,  2, 7,  2, 6,
    DEBUG_GLYPH_END,
};

u8 gDebugGlyphSlash[8] = {
    7,  /* advance */
    5, 1,  1, 7,  5, 1,
    DEBUG_GLYPH_END,
};

u8 gDebugGlyphParenOpen[12] = {
    7,  /* advance */
    4, 1,  3, 2,  3, 6,  4, 7,  3, 6,
    DEBUG_GLYPH_END,
};

u8 gDebugGlyphParenClose[12] = {
    7,  /* advance */
    2, 1,  3, 2,  3, 6,  2, 7,  3, 6,
    DEBUG_GLYPH_END,
};

/* 'A' */
u8 gDebugGlyphUpperA[18] = {
    7,  /* advance */
    1, 7,  1, 3,  3, 1,  5, 3,  5, 7,  5, 5,
    1, 5,  5, 5,
    DEBUG_GLYPH_END,
};

/* 'B' */
u8 gDebugGlyphUpperB[26] = {
    7,  /* advance */
    1, 7,  1, 1,  4, 1,  5, 2,  5, 3,  4, 4,
    1, 4,  4, 4,  5, 5,  5, 6,  4, 7,  1, 7,
    DEBUG_GLYPH_END,
};

/* 'C' */
u8 gDebugGlyphUpperC[20] = {
    7,  /* advance */
    5, 2,  4, 1,  2, 1,  1, 2,  1, 6,  2, 7,
    4, 7,  5, 6,  4, 7,
    DEBUG_GLYPH_END,
};

/* 'D' */
u8 gDebugGlyphUpperD[18] = {
    7,  /* advance */
    1, 7,  1, 1,  4, 1,  5, 2,  5, 6,  4, 7,
    1, 7,  4, 7,
    DEBUG_GLYPH_END,
};

/* 'E' */
u8 gDebugGlyphUpperE[20] = {
    7,  /* advance */
    5, 1,  1, 1,  1, 7,  5, 7,  1, 7,  GLYPH_BREAK,
    1, 4,  4, 4,  1, 4,
    DEBUG_GLYPH_END,
};

/* 'F' */
u8 gDebugGlyphUpperF[14] = {
    7,  /* advance */
    5, 1,  1, 1,  1, 7,  1, 4,  4, 4,  1, 4,
    DEBUG_GLYPH_END,
};

/* 'G' */
u8 gDebugGlyphUpperG[24] = {
    7,  /* advance */
    5, 2,  4, 1,  2, 1,  1, 2,  1, 6,  2, 7,
    4, 7,  5, 6,  5, 4,  4, 4,  5, 4,
    DEBUG_GLYPH_END,
};

/* 'H' */
u8 gDebugGlyphUpperH[16] = {
    7,  /* advance */
    1, 1,  1, 7,  1, 4,  5, 4,  5, 1,  5, 7,
    5, 1,
    DEBUG_GLYPH_END,
};

/* 'I' */
u8 gDebugGlyphUpperI[16] = {
    7,  /* advance */
    2, 1,  4, 1,  3, 1,  3, 7,  4, 7,  2, 7,
    4, 7,
    DEBUG_GLYPH_END,
};

/* 'J' */
u8 gDebugGlyphUpperJ[16] = {
    7,  /* advance */
    3, 1,  5, 1,  4, 1,  4, 6,  3, 7,  2, 7,
    1, 6,
    DEBUG_GLYPH_END,
};

/* 'K' */
u8 gDebugGlyphUpperK[18] = {
    7,  /* advance */
    1, 1,  1, 7,  1, 4,  2, 4,  5, 1,  2, 4,
    5, 7,  2, 4,
    DEBUG_GLYPH_END,
};

/* 'L' */
u8 gDebugGlyphUpperL[10] = {
    7,  /* advance */
    1, 1,  1, 7,  5, 7,  1, 7,
    DEBUG_GLYPH_END,
};

/* 'M' */
u8 gDebugGlyphUpperM[14] = {
    7,  /* advance */
    1, 7,  1, 1,  3, 7,  5, 1,  5, 7,  5, 1,
    DEBUG_GLYPH_END,
};

/* 'N' */
u8 gDebugGlyphUpperN[12] = {
    7,  /* advance */
    1, 7,  1, 1,  5, 7,  5, 1,  5, 7,
    DEBUG_GLYPH_END,
};

/* 'O' */
u8 gDebugGlyphUpperO[20] = {
    7,  /* advance */
    1, 2,  1, 6,  2, 7,  4, 7,  5, 6,  5, 2,
    4, 1,  2, 1,  1, 2,
    DEBUG_GLYPH_END,
};

/* 'P' */
u8 gDebugGlyphUpperP[18] = {
    7,  /* advance */
    1, 7,  1, 1,  4, 1,  5, 2,  5, 3,  4, 4,
    1, 4,  4, 4,
    DEBUG_GLYPH_END,
};

/* 'Q' */
u8 gDebugGlyphUpperQ[28] = {
    7,  /* advance */
    1, 2,  1, 6,  2, 7,  4, 7,  5, 6,  5, 2,
    4, 1,  2, 1,  1, 2,  GLYPH_BREAK,  3, 5,  5, 7,
    3, 5,
    DEBUG_GLYPH_END,
};

/* 'R' */
u8 gDebugGlyphUpperR[26] = {
    7,  /* advance */
    1, 7,  1, 1,  4, 1,  5, 2,  5, 3,  4, 4,
    1, 4,  4, 4,  GLYPH_BREAK,  2, 4,  5, 7,  2, 4,
    DEBUG_GLYPH_END,
};

/* 'S' */
u8 gDebugGlyphUpperS[28] = {
    7,  /* advance */
    5, 2,  4, 1,  2, 1,  1, 2,  1, 3,  2, 4,
    4, 4,  5, 5,  5, 6,  4, 7,  2, 7,  1, 6,
    2, 7,
    DEBUG_GLYPH_END,
};

/* 'T' */
u8 gDebugGlyphUpperT[12] = {
    7,  /* advance */
    1, 1,  5, 1,  3, 1,  3, 7,  3, 1,
    DEBUG_GLYPH_END,
};

/* 'U' */
u8 gDebugGlyphUpperU[16] = {
    7,  /* advance */
    1, 1,  1, 6,  2, 7,  4, 7,  5, 6,  5, 1,
    5, 6,
    DEBUG_GLYPH_END,
};

/* 'V' */
u8 gDebugGlyphUpperV[10] = {
    7,  /* advance */
    1, 1,  3, 7,  5, 1,  3, 7,
    DEBUG_GLYPH_END,
};

/* 'W' */
u8 gDebugGlyphUpperW[14] = {
    7,  /* advance */
    1, 1,  2, 7,  3, 1,  4, 7,  5, 1,  4, 7,
    DEBUG_GLYPH_END,
};

/* 'X' */
u8 gDebugGlyphUpperX[16] = {
    7,  /* advance */
    1, 1,  5, 7,  1, 1,  GLYPH_BREAK,  1, 7,  5, 1,
    1, 7,
    DEBUG_GLYPH_END,
};

/* 'Y' */
u8 gDebugGlyphUpperY[14] = {
    7,  /* advance */
    1, 1,  3, 4,  3, 7,  3, 4,  5, 1,  3, 4,
    DEBUG_GLYPH_END,
};

typedef struct DebugGlyphUpperZAndTable {
    u8 glyph[16];  /* 'Z', padded to the table's alignment */
    u8 *glyphs[36];  /* indexed by character code minus 48 (digits) or minus 55 (upper case) */
} DebugGlyphUpperZAndTable;

typedef struct DebugGlyphLowerZAndTable {
    u8 glyph[16];  /* 'z', padded to the table's alignment */
    u8 *glyphs[28];  /* indexed by character code minus 97; the last two entries are null */
} DebugGlyphLowerZAndTable;

DebugGlyphUpperZAndTable gDebugGlyphUpperZAndTable = {
    {
        7,  /* advance */
        1, 1,  5, 1,  1, 7,  5, 7,  1, 7,
        DEBUG_GLYPH_END,
    },
    {
        gDebugGlyphZero,
        gDebugGlyphOne,
        gDebugGlyphTwo,
        gDebugGlyphThree,
        gDebugGlyphFour,
        gDebugGlyphFive,
        gDebugGlyphSix,
        gDebugGlyphSeven,
        gDebugGlyphEight,
        gDebugGlyphNine,
        gDebugGlyphUpperA,
        gDebugGlyphUpperB,
        gDebugGlyphUpperC,
        gDebugGlyphUpperD,
        gDebugGlyphUpperE,
        gDebugGlyphUpperF,
        gDebugGlyphUpperG,
        gDebugGlyphUpperH,
        gDebugGlyphUpperI,
        gDebugGlyphUpperJ,
        gDebugGlyphUpperK,
        gDebugGlyphUpperL,
        gDebugGlyphUpperM,
        gDebugGlyphUpperN,
        gDebugGlyphUpperO,
        gDebugGlyphUpperP,
        gDebugGlyphUpperQ,
        gDebugGlyphUpperR,
        gDebugGlyphUpperS,
        gDebugGlyphUpperT,
        gDebugGlyphUpperU,
        gDebugGlyphUpperV,
        gDebugGlyphUpperW,
        gDebugGlyphUpperX,
        gDebugGlyphUpperY,
        gDebugGlyphUpperZAndTable.glyph,
    },
};

/* 'a' */
u8 gDebugGlyphLowerA[20] = {
    7,  /* advance */
    2, 2,  4, 2,  5, 3,  5, 7,  2, 7,  1, 6,
    1, 5,  2, 4,  5, 4,
    DEBUG_GLYPH_END,
};

/* 'b' */
u8 gDebugGlyphLowerB[16] = {
    7,  /* advance */
    1, 1,  1, 7,  4, 7,  5, 6,  5, 5,  4, 4,
    1, 4,
    DEBUG_GLYPH_END,
};

/* 'c' */
u8 gDebugGlyphLowerC[20] = {
    7,  /* advance */
    5, 4,  4, 3,  2, 3,  1, 4,  1, 6,  2, 7,
    4, 7,  5, 6,  4, 7,
    DEBUG_GLYPH_END,
};

/* 'd' */
u8 gDebugGlyphLowerD[16] = {
    7,  /* advance */
    5, 1,  5, 7,  2, 7,  1, 6,  1, 5,  2, 4,
    5, 4,
    DEBUG_GLYPH_END,
};

/* 'e' */
u8 gDebugGlyphLowerE[22] = {
    7,  /* advance */
    1, 5,  5, 5,  5, 4,  4, 3,  2, 3,  1, 4,
    1, 6,  2, 7,  5, 7,  2, 7,
    DEBUG_GLYPH_END,
};

/* 'f' */
u8 gDebugGlyphLowerF[18] = {
    7,  /* advance */
    5, 1,  4, 1,  3, 2,  3, 7,  3, 3,  1, 3,
    5, 3,  4, 3,
    DEBUG_GLYPH_END,
};

/* 'g' */
u8 gDebugGlyphLowerG[22] = {
    7,  /* advance */
    2, 8,  4, 8,  5, 7,  5, 4,  4, 3,  2, 3,
    1, 4,  1, 5,  2, 6,  5, 6,
    DEBUG_GLYPH_END,
};

/* 'h' */
u8 gDebugGlyphLowerH[16] = {
    7,  /* advance */
    1, 0,  1, 7,  1, 3,  4, 3,  5, 4,  5, 7,
    5, 4,
    DEBUG_GLYPH_END,
};

/* 'i' */
u8 gDebugGlyphLowerI[14] = {
    7,  /* advance */
    3, 7,  3, 4,  3, 7,  GLYPH_BREAK,  3, 2,  3, 1,
    DEBUG_GLYPH_END,
};

/* 'j' */
u8 gDebugGlyphLowerJ[18] = {
    7,  /* advance */
    1, 7,  2, 7,  3, 6,  3, 4,  3, 6,  GLYPH_BREAK,
    3, 2,  3, 1,
    DEBUG_GLYPH_END,
};

/* 'k' */
u8 gDebugGlyphLowerK[30] = {
    7,  /* advance */
    1, 1,  1, 7,  1, 5,  2, 5,  3, 4,  4, 4,
    5, 3,  4, 4,  GLYPH_BREAK,  2, 5,  3, 6,  4, 6,
    5, 7,  4, 6,
    DEBUG_GLYPH_END,
};

/* 'l' */
u8 gDebugGlyphLowerL[10] = {
    7,  /* advance */
    3, 1,  3, 6,  4, 7,  3, 6,
    DEBUG_GLYPH_END,
};

/* 'm' */
u8 gDebugGlyphLowerM[26] = {
    7,  /* advance */
    1, 7,  1, 3,  2, 3,  3, 4,  4, 3,  5, 4,
    5, 7,  5, 6,  GLYPH_BREAK,  3, 4,  3, 7,  3, 4,
    DEBUG_GLYPH_END,
};

/* 'n' */
u8 gDebugGlyphLowerN[14] = {
    7,  /* advance */
    1, 7,  1, 3,  4, 3,  5, 4,  5, 7,  5, 4,
    DEBUG_GLYPH_END,
};

/* 'o' */
u8 gDebugGlyphLowerO[20] = {
    7,  /* advance */
    1, 6,  2, 7,  4, 7,  5, 6,  5, 4,  4, 3,
    2, 3,  1, 4,  1, 6,
    DEBUG_GLYPH_END,
};

/* 'p' */
u8 gDebugGlyphLowerP[16] = {
    7,  /* advance */
    1, 8,  1, 3,  4, 3,  5, 4,  5, 5,  4, 6,
    1, 6,
    DEBUG_GLYPH_END,
};

/* 'q' */
u8 gDebugGlyphLowerQ[16] = {
    7,  /* advance */
    5, 8,  5, 3,  2, 3,  1, 4,  1, 5,  2, 6,
    5, 6,
    DEBUG_GLYPH_END,
};

/* 'r' */
u8 gDebugGlyphLowerR[14] = {
    7,  /* advance */
    1, 3,  1, 7,  1, 5,  3, 3,  5, 3,  3, 3,
    DEBUG_GLYPH_END,
};

/* 's' */
u8 gDebugGlyphLowerS[20] = {
    7,  /* advance */
    5, 3,  2, 3,  1, 4,  2, 5,  4, 5,  5, 6,
    4, 7,  1, 7,  4, 7,
    DEBUG_GLYPH_END,
};

/* 't' */
u8 gDebugGlyphLowerT[14] = {
    7,  /* advance */
    3, 1,  3, 7,  3, 3,  1, 3,  5, 3,  1, 3,
    DEBUG_GLYPH_END,
};

/* 'u' */
u8 gDebugGlyphLowerU[14] = {
    7,  /* advance */
    1, 3,  1, 6,  2, 7,  5, 7,  5, 3,  5, 7,
    DEBUG_GLYPH_END,
};

/* 'v' */
u8 gDebugGlyphLowerV[14] = {
    7,  /* advance */
    1, 3,  1, 5,  3, 7,  5, 5,  5, 3,  5, 5,
    DEBUG_GLYPH_END,
};

/* 'w' */
u8 gDebugGlyphLowerW[26] = {
    7,  /* advance */
    1, 3,  1, 6,  2, 7,  3, 6,  4, 7,  5, 6,
    5, 3,  5, 4,  GLYPH_BREAK,  3, 3,  3, 6,  3, 3,
    DEBUG_GLYPH_END,
};

/* 'x' */
u8 gDebugGlyphLowerX[16] = {
    7,  /* advance */
    1, 3,  5, 7,  1, 3,  GLYPH_BREAK,  1, 7,  5, 3,
    1, 7,
    DEBUG_GLYPH_END,
};

/* 'y' */
u8 gDebugGlyphLowerY[16] = {
    7,  /* advance */
    1, 3,  3, 7,  5, 3,  3, 7,  2, 8,  1, 8,
    2, 8,
    DEBUG_GLYPH_END,
};

DebugGlyphLowerZAndTable gDebugGlyphLowerZAndTable = {
    {
        7,  /* advance */
        1, 3,  5, 3,  4, 4,  1, 7,  5, 7,  1, 7,
        DEBUG_GLYPH_END,
    },
    {
        gDebugGlyphLowerA,
        gDebugGlyphLowerB,
        gDebugGlyphLowerC,
        gDebugGlyphLowerD,
        gDebugGlyphLowerE,
        gDebugGlyphLowerF,
        gDebugGlyphLowerG,
        gDebugGlyphLowerH,
        gDebugGlyphLowerI,
        gDebugGlyphLowerJ,
        gDebugGlyphLowerK,
        gDebugGlyphLowerL,
        gDebugGlyphLowerM,
        gDebugGlyphLowerN,
        gDebugGlyphLowerO,
        gDebugGlyphLowerP,
        gDebugGlyphLowerQ,
        gDebugGlyphLowerR,
        gDebugGlyphLowerS,
        gDebugGlyphLowerT,
        gDebugGlyphLowerU,
        gDebugGlyphLowerV,
        gDebugGlyphLowerW,
        gDebugGlyphLowerX,
        gDebugGlyphLowerY,
        gDebugGlyphLowerZAndTable.glyph,
    },
};

void nmlPacketGsInit(void);
void xglDirectQueueSubmitRef(void);
void xglDirectQueueDefer(int sendFlag, int key);

/* Draws one glyph of the debug text at (penX, penY) as one GS packet in the direct queue: submitted now when
 * flushNow is set, deferred otherwise. Returns the advance: the glyph's first byte, 7 for a space, 0 for a
 * character without a glyph. */
u8 debugDrawChar(u8 character, int penX, int penY, float scale, u32 color, u32 z, int flushNow) {
    u8 advance = 0;
    u8 *glyph = 0;
    int charCode = character;

    if (charCode >= 48 && charCode < 58) {
        glyph = gDebugGlyphUpperZAndTable.glyphs[charCode - 48];
    } else if (charCode >= 65 && charCode < 91) {
        glyph = gDebugGlyphUpperZAndTable.glyphs[charCode - 55];
    } else if (charCode >= 97 && charCode < 123) {
        glyph = gDebugGlyphLowerZAndTable.glyphs[charCode - 97];
    } else if (charCode == 46) {
        glyph = gDebugGlyphPeriod;
    } else if (charCode == 47) {
        glyph = gDebugGlyphSlash;
    } else if (charCode == 95) {
        glyph = gDebugGlyphUnderscore;
    } else if (charCode == 40) {
        glyph = gDebugGlyphParenOpen;
    } else if (charCode == 41) {
        glyph = gDebugGlyphParenClose;
    } else if (charCode == 32) {
        return 7;
    }
    if (glyph == 0) {
        return advance;
    }
    advance = *glyph++;

    if (flushNow != 0) {
        u64 *cursor;

        nmlPacketGsInit();
        cursor = queueBegin();
        {
            u64 *packetStart = cursor;
            cursor[0] = 0x50000;
            cursor[1] = 0x47;
            cursor += 2;
            GS_PUT(cursor, GS_ZBUF_1, GS_SET_ZBUF(gRenderDepthBase[0], 1, 0));
            GS_PUT(cursor, GS_RGBAQ,
                   GS_SET_RGBAQ(color & 0xFF, (color >> 8) & 0xFF, (color >> 16) & 0xFF, color >> 24,
                                0x3F800000));
            GS_PUT(cursor, GS_PRIM, 2);
            while (*glyph != DEBUG_GLYPH_END) {
                if (*glyph == DEBUG_GLYPH_STROKE_BREAK) {
                    GS_PUT(cursor, GS_PRIM, 2);
                } else {
                    GS_PUT(cursor, GS_XYZF2,
                           GS_SET_XYZ((penX + (int) (scale * (float) glyph[0]) + 0x700) << 4,
                                      (penY + (int) (scale * (float) glyph[1]) + 0x720) << 4, z));
                }
                glyph += 2;
            }
            queueCommit(cursor, packetStart);
        }
        xglDirectQueueSubmitRef();
    } else {
        u64 *cursor;

        nmlPacketGsInit();
        cursor = queueBegin();
        {
            u64 *packetStart = cursor;
            cursor[0] = 0x50000;
            cursor[1] = 0x47;
            cursor += 2;
            GS_PUT(cursor, GS_ZBUF_1, GS_SET_ZBUF(gRenderDepthBase[0], 1, 0));
            GS_PUT(cursor, GS_RGBAQ,
                   GS_SET_RGBAQ(color & 0xFF, (color >> 8) & 0xFF, (color >> 16) & 0xFF, color >> 24,
                                0x3F800000));
            GS_PUT(cursor, GS_PRIM, 2);
            while (*glyph != DEBUG_GLYPH_END) {
                if (*glyph == DEBUG_GLYPH_STROKE_BREAK) {
                    GS_PUT(cursor, GS_PRIM, 2);
                } else {
                    GS_PUT(cursor, GS_XYZF2,
                           GS_SET_XYZ((penX + (int) (scale * (float) glyph[0]) + 0x700) << 4,
                                      (penY + (int) (scale * (float) glyph[1]) + 0x720) << 4, z));
                }
                glyph += 2;
            }
            queueCommit(cursor, packetStart);
        }
        xglDirectQueueDefer(0, 10);
    }
    return advance;
}

unsigned int strlen(const char *text);
u8 debugDrawChar(u8 ch, int x, int y, float scale, u32 color, u32 z, int flush);

/* Draws text from x: each character goes to debugDrawChar at x plus the width so far times weight;
 * returns the total width. strlen (the length of text) is called again on every pass. */
s32 debugDrawString(const char *text, s32 x, s32 y, f32 weight, s32 color, s32 depth, s32 flushNow)
{
    unsigned int i;
    s32 width;

    width = 0;
    for (i = 0; i < strlen(text); i++) {
        width += debugDrawChar(text[i], (f32) x + width * weight, y, weight, color, depth, flushNow);
    }
    return width;
}

/* debugDrawString with a shadow: the text is drawn first at x + 1, y + 1 in color 0, then at x, y in color;
 * returns the width of the second pass. */
s32 debugDrawStringShadow(const char *text, s32 x, s32 y, f32 weight, s32 color, s32 depth, s32 flushNow)
{
    unsigned int i;
    s32 width;

    width = 0;
    for (i = 0; i < strlen(text); i++) {
        width += debugDrawChar(text[i], (f32) (x + 1) + width * weight, y + 1, weight, 0, depth, flushNow);
    }
    width = 0;
    for (i = 0; i < strlen(text); i++) {
        width += debugDrawChar(text[i], (f32) x + width * weight, y, weight, color, depth, flushNow);
    }
    return width;
}

/* Debug text color, scale (weight) and depth set by debugDrawStyleSet. */
s32 gDebugTextColor = -1;
f32 gDebugTextScale = 1.0f;
s32 gDebugTextDepth = 0xFFFFFF;
/* Not debug text: the light change flag that the model library tests in pxyFlush; it is defined in this file although it is not debug text. */
s32 gPxyLightDirtyFlag = 0;

/* Stores the color, scale (weight) and depth that debugDrawPrintf draws its text with, in gDebugTextColor, gDebugTextScale
 * and gDebugTextDepth. */
void debugDrawStyleSet(s32 color, s32 depth, f32 weight) {
    gDebugTextColor = color;
    gDebugTextScale = weight;
    gDebugTextDepth = depth;
}

int vsprintf(char *destination, const char *format, va_list formatArgs);

#define DEBUG_TEXT_BUFFER_SIZE 0x200

/* printf-style front end of debugDrawString: formats into a local buffer and draws it at x, y with the
 * color, scale and depth debugDrawStyleSet stored (flushNow 1). */
void debugDrawPrintf(s32 x, s32 y, const char *format, ...)
{
    char text[DEBUG_TEXT_BUFFER_SIZE];
    va_list formatArgs;

    va_start(formatArgs, format);
    vsprintf(text, format, formatArgs);
    debugDrawString(text, x, y, gDebugTextScale, gDebugTextColor, gDebugTextDepth, 1);
}
