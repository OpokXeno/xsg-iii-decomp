/*
 * Original TU 63 of the battle overlay: 0x00a9acf0..0x00a9ba10 (14 functions)
 */
#include "common.h"
#include "shared.h"
#include "quadword.h"
#include "ov02/kmisc.h"
#include "main/assert_fail.h"
#include "main/xgl_font_codes.h"
#include "main/runtime.h"

typedef signed char s8;

typedef int s32;

typedef float f32;

typedef unsigned char u8;

typedef unsigned int u32;

struct XglCamera *xglStudioGetCamera2(s32);

/* The part of the camera record xglCameraGetFrameStep reads: the float at +0x5F4 (XglCamera.defaultScale in include/main/xgl_2.h), which move scripts and E.S. actors use as their frame step. */
typedef struct CameraTail {
    unsigned char unmodeled_000[0x5F4];
    f32 defaultScale;                    /* +0x5F4 */
} CameraTail;

f32 xglCameraGetFrameStep(void) {
    return ((CameraTail *) xglStudioGetCamera2(0))->defaultScale;
}

static char gTextBuildBuffer[264];

/* Font colour components and the scale are fixed point: 1.0 is 0x80 for a colour component and 16 for the scale. */
#define FONT_COLOR_ONE 128.0f
#define FONT_SCALE_ONE 16.0f
/* The ASCII letter blocks: the lowercase letter is 0x20 above the capital, and each block holds 26 letters. */
#define ASCII_CASE_OFFSET 0x20
#define ASCII_LETTER_COUNT 26

/* Builds gTextBuildBuffer: font control codes for the colour and the scale (xgl_font_codes.h), then text.
 * Codegen: indexed stores (out[n] = ...) with a separate buffer local differ by 57 words; the running cursor (*out++)
 * with the global returned directly matches the original.
 */
char *textBuildColored(const char *text, f32 red, f32 green, f32 blue, f32 scale) {
    char *cursor = gTextBuildBuffer;

    *cursor++ = FONT_OP_COLOR;
    *cursor++ = (u32) (red * FONT_COLOR_ONE);
    *cursor++ = (u32) (green * FONT_COLOR_ONE);
    *cursor++ = (u32) (blue * FONT_COLOR_ONE);
    *cursor++ = FONT_OP_STYLE;
    *cursor++ = FONT_STYLE_PROPORTIONAL | FONT_STYLE_WIDE_ASCII;
    *cursor++ = FONT_OP_EFFECT_MODE;
    *cursor++ = 3;
    *cursor++ = FONT_OP_EFFECT_PARAMS;
    *cursor++ = 1;
    *cursor++ = 1;
    *cursor++ = 0;
    *cursor++ = 0;
    *cursor++ = 0;
    *cursor++ = FONT_OP_SCALE;
    *cursor++ = (s32) (scale * FONT_SCALE_ONE);
    *cursor = (s32) (scale * FONT_SCALE_ONE);
    strcpy(cursor + 1, text);
    return gTextBuildBuffer;
}

/* K&R form for these callers; src/main/tu058.c declares the prototype. */
char *strncpy();

char *formatCopyName(char *nameBuffer, s32 nameBufferSize) {
    char formattedName[0x200];

    sprintf(formattedName, "%s\\%s");
    strncpy(nameBuffer, formattedName, nameBufferSize);
    return nameBuffer;
}

extern const char gPathCopyAssertFile[];
s8 *stringFindLastChar(const s8 *, s32);

/* Copies the directory part of the path source (everything before its last '\\' or '/') into destination. */
s8 *pathDirectoryCopy(s8 *dirBuffer, s32 dirBufferSize, const s8 *pathSource) {
    s32 dirLength;
    s32 maxLength;
    s8 *lastBackslash;
    s8 *lastSlash;
    s8 *lastSeparator;

    lastBackslash = stringFindLastChar(pathSource, '\\');
    lastSlash = stringFindLastChar(pathSource, '/');
    lastSeparator = lastBackslash;
    if (lastBackslash < lastSlash) {
        lastSeparator = lastSlash;
    }
    if (dirBufferSize <= 0) {
        assertFailed("0 < nBufSize", gPathCopyAssertFile, 0xA4);
    }
    *dirBuffer = 0;
    if (lastSeparator != 0) {
        dirLength = lastSeparator - pathSource;
        maxLength = dirBufferSize - 1;
        strncpy(dirBuffer, pathSource, (maxLength >= dirLength) ? dirLength : maxLength);
    } else {
        strncpy(dirBuffer, pathSource, dirBufferSize);
    }
    return dirBuffer;
}

/* Copies the file name part of the path source (everything after its last '\\' or '/') into destination. */
s8 *pathFileNameCopy(s8 *nameBuffer, s32 nameBufferSize, const s8 *pathSource) {
    s8 *lastBackslash;
    s8 *lastSlash;
    s8 *lastSeparator;

    lastBackslash = stringFindLastChar(pathSource, '\\');
    lastSlash = stringFindLastChar(pathSource, '/');
    lastSeparator = lastBackslash;
    if (lastBackslash < lastSlash) {
        lastSeparator = lastSlash;
    }
    if (nameBufferSize <= 0) {
        assertFailed("0 < nBufSize", gPathCopyAssertFile, 0xBA);
    }
    *nameBuffer = 0;
    if (lastSeparator != 0) {
        strncpy(nameBuffer, lastSeparator + 1, nameBufferSize);
    } else {
        strncpy(nameBuffer, pathSource, nameBufferSize);
    }
    return nameBuffer;
}

/* Builds a file name in destination (size maxLength): stem up to its '.', followed by ext. */
s8 *pathSetExtension(s8 *destination, s32 maxLength, const s8 *stem, const s8 *ext) {
    s32 i;

    i = 0;
    while (*stem != 0 && i < maxLength - 1 && *stem != '.') {
        destination[i++] = *stem++;
    }
    while (*ext != 0 && i < maxLength - 1) {
        destination[i++] = *ext++;
    }
    destination[i] = 0;
    return destination;
}

/* Copies at most byteCount bytes of source into destination and lowercases its ASCII capitals. The two-sided range test was
 * compiled as separate comparisons first (4 rows); one unsigned compare of c - 'A' against 26 matches. */
s8 *stringCopyLower(s8 *destination, s32 byteCount, const s8 *source) {
    s32 i;
    s32 len;
    u8 c;

    strncpy(destination, source, byteCount);
    len = strlen(destination);
    for (i = 0; i < len; i++) {
        c = destination[i];
        if ((u32)(c - 'A') < ASCII_LETTER_COUNT) {
            destination[i] = c + ASCII_CASE_OFFSET;
        }
    }
    return destination;
}

/* Copies at most byteCount bytes of source into destination and uppercases its ASCII lowercase letters. Storing c - 0x20 directly
 * compiled one row off (the byte store was folded to addiu +0xE0); the difference is cleared by the upper temporary. */
s8 *stringCopyUpper(s8 *destination, s32 byteCount, const s8 *source) {
    s32 i;
    s32 len;
    u8 c;
    s32 upper;

    strncpy(destination, source, byteCount);
    len = strlen(destination);
    for (i = 0; i < len; i++) {
        c = destination[i];
        if ((u32)(c - 'a') < ASCII_LETTER_COUNT) {
            upper = c - ASCII_CASE_OFFSET;
            destination[i] = upper;
        }
    }
    return destination;
}

s8 *pathCopyWithSeparator(s8 *destination, s32 byteCount, const s8 *source, s8 separator) {
    s32 i;
    s32 len;
    s8 c;

    strncpy(destination, source, byteCount);
    len = strlen(destination);
    for (i = 0; i < len; i++) {
        c = destination[i];
        if (c == '\\' || c == '/') {
            destination[i] = separator;
        }
    }
    return destination;
}

/* Written by keysFindSegment: the four keys around a time (indices clamped to the table) and the
 * fraction of the way from the second to the third. */
typedef struct KeySegment {
    s32 keyIndex[4];
    f32 fraction;
} KeySegment;

extern const char gKeysFindSegmentAssertIndex0[64];
extern const char gKeysFindSegmentAssertIndex1[64];
extern const char gKeysFindSegmentAssertIndex2[64];
extern const char gKeysFindSegmentAssertIndex3[64];

/* Returns the key at position keyNumber of keys, where every key is stride bytes. */
static inline const ScalarKey *keyAt(const void *keys, s32 stride, s32 keyNumber) {
    return (const ScalarKey *) ((const u8 *) keys + stride * keyNumber);
}

/* Finds the four keys around time (keyIndex 0..3, clamped to the key table) and the fraction of time between the
 * middle two. Returns 0 without keys, and 1 otherwise. */
s32 keysFindSegment(const void *keys, s32 stride, s32 keyCount, KeySegment *segment, f32 time) {
    s32 lastKeyIndex;
    s32 keyAfterTime;
    s32 i;
    f32 previousTime;
    f32 nextTime;
    f32 keyTimeSpan;

    lastKeyIndex = keyCount - 1;
    keyAfterTime = lastKeyIndex;
    if (keyCount <= 0) {
        return 0;
    }
    if (keyCount == 1) {
        segment->keyIndex[3] = 0;
        segment->keyIndex[2] = 0;
        segment->keyIndex[1] = 0;
        segment->keyIndex[0] = 0;
        segment->fraction = 0.0f;
        return 1;
    }
    for (i = 0; i < keyCount; i++) {
        if (time < keyAt(keys, stride, i)->time) {
            keyAfterTime = i;
            break;
        }
    }
    segment->keyIndex[0] = keyAfterTime - 2;
    segment->keyIndex[1] = keyAfterTime - 1;
    segment->keyIndex[2] = keyAfterTime;
    segment->keyIndex[3] = keyAfterTime + 1;
    if (segment->keyIndex[0] < 0) {
        segment->keyIndex[0] = 0;
    }
    if (segment->keyIndex[1] < 0) {
        segment->keyIndex[1] = 0;
    }
    if (segment->keyIndex[2] >= keyCount) {
        segment->keyIndex[2] = lastKeyIndex;
    }
    if (segment->keyIndex[3] >= keyCount) {
        segment->keyIndex[3] = lastKeyIndex;
    }
    previousTime = keyAt(keys, stride, segment->keyIndex[1])->time;
    nextTime = keyAt(keys, stride, segment->keyIndex[2])->time;
    keyTimeSpan = nextTime - previousTime;
    if (keyTimeSpan == 0.0f) {
        segment->fraction = 0.0f;
    } else {
        f32 fraction = (time - previousTime) / keyTimeSpan;
        segment->fraction = fraction;
        if (1.0f < fraction) {
            segment->fraction = 1.0f;
        }
    }
    if (segment->keyIndex[0] < 0 || segment->keyIndex[0] >= keyCount) {
        assertFailed(gKeysFindSegmentAssertIndex0, gPathCopyAssertFile, 321);
    }
    if (segment->keyIndex[1] < 0 || segment->keyIndex[1] >= keyCount) {
        assertFailed(gKeysFindSegmentAssertIndex1, gPathCopyAssertFile, 322);
    }
    if (segment->keyIndex[2] < 0 || segment->keyIndex[2] >= keyCount) {
        assertFailed(gKeysFindSegmentAssertIndex2, gPathCopyAssertFile, 323);
    }
    if (segment->keyIndex[3] < 0 || segment->keyIndex[3] >= keyCount) {
        assertFailed(gKeysFindSegmentAssertIndex3, gPathCopyAssertFile, 324);
    }
    return 1;
}

void *memset(void *s, int c, unsigned int n);

void vectorRowsZero(VectorRows *rows) {
    memset(rows, 0, sizeof(VectorRows));
}

extern const char gVectorRowsKeyAssert[];

/* "pKey && (0 < nKeyNum)" */
void vectorRowsInit(VectorRows *rows, void *keys, s32 keyCount, const Vector4 *initial, f32 scale) {
    vectorRowsZero(rows);
    if (keys == 0 || keyCount <= 0) {
        assertFailed(gVectorRowsKeyAssert, gPathCopyAssertFile, 0x155);
    }
    QuadwordCopy(&rows->current, initial);
    rows->keys = keys;
    rows->keyCount = keyCount;
    rows->scale = scale;
    rows->unk_20 = 1;
    rows->unk_18 = 0;
}

extern const AlignedVector4 gDefaultSpringOffset;
void xglMatrixStackUnit(void);
void xglMatrixStackRotX(f32 angle);
void xglMatrixStackRotY(f32 angle);
void xglMatrixStackMulVector(Vector4 *destination, const Vector4 *source);
s32 xglWithinTolerance(f32 a, f32 b, f32 tolerance);
s32 keysFindSegment(const void *keys, s32 stride, s32 keyCount, KeySegment *segment, f32 time);

/* Advances the spring offset of rows by frameTime: the key values at the current time and one frame earlier give the
 * change over the frame, which is rotated by rows->current into springOffset after a copy of gDefaultSpringOffset.
 * Returns the active flag rows->unk_20, which is cleared once the time passes the last key. */
s32 vectorRowsUpdate(VectorRows *rows, Vector4 *springOffset, f32 frameTime) {
    KeySegment keySegment;
    f32 sampleTime;
    f32 valueBefore;
    f32 valueAfter;
    s32 found;

    /* kept: the cast-and-index spelling of the key reads; the keyAt() spelling is NOTSTRICT. */
    QuadwordCopy(springOffset, &gDefaultSpringOffset);
    if (rows->unk_20 == 0) {
        return 0;
    }
    if (((const ScalarKey *) ((const u8 *) rows->keys + rows->keyCount * 8 - 8))->time < rows->unk_18) {
        rows->unk_20 = 0;
    } else {
        sampleTime = rows->unk_18 - frameTime;
        valueBefore = 0.0f;
        valueAfter = valueBefore;
        found = keysFindSegment(rows->keys, sizeof(ScalarKey), rows->keyCount, &keySegment, sampleTime);
        if (found) {
            f32 fraction = keySegment.fraction;
            f32 fractionSquared = fraction * fraction;
            f32 fractionCubed = fractionSquared * fraction;

            valueBefore = 0.5f * ((-1.0f * fractionCubed + 2.0f * fractionSquared - 1.0f * fraction + 0.0f) *
                                      ((const ScalarKey *) rows->keys)[keySegment.keyIndex[0]].value +
                                  (3.0f * fractionCubed - 5.0f * fractionSquared + 0.0f * fraction + 2.0f) *
                                      ((const ScalarKey *) rows->keys)[keySegment.keyIndex[1]].value +
                                  (-3.0f * fractionCubed + 4.0f * fractionSquared + 1.0f * fraction + 0.0f) *
                                      ((const ScalarKey *) rows->keys)[keySegment.keyIndex[2]].value +
                                  (1.0f * fractionCubed - 1.0f * fractionSquared + 0.0f * fraction + 0.0f) *
                                      ((const ScalarKey *) rows->keys)[keySegment.keyIndex[3]].value);
        }
        found = keysFindSegment(rows->keys, sizeof(ScalarKey), rows->keyCount, &keySegment, rows->unk_18);
        if (found) {
            f32 fraction = keySegment.fraction;
            f32 fractionSquared = fraction * fraction;
            f32 fractionCubed = fractionSquared * fraction;

            valueAfter = 0.5f * ((-1.0f * fractionCubed + 2.0f * fractionSquared - 1.0f * fraction + 0.0f) *
                                     ((const ScalarKey *) rows->keys)[keySegment.keyIndex[0]].value +
                                 (3.0f * fractionCubed - 5.0f * fractionSquared + 0.0f * fraction + 2.0f) *
                                     ((const ScalarKey *) rows->keys)[keySegment.keyIndex[1]].value +
                                 (-3.0f * fractionCubed + 4.0f * fractionSquared + 1.0f * fraction + 0.0f) *
                                     ((const ScalarKey *) rows->keys)[keySegment.keyIndex[2]].value +
                                 (1.0f * fractionCubed - 1.0f * fractionSquared + 0.0f * fraction + 0.0f) *
                                     ((const ScalarKey *) rows->keys)[keySegment.keyIndex[3]].value);
        }
        if (xglWithinTolerance(valueBefore, valueAfter, 0.1f) == 0) {
            DoublewordAlignedVector4 delta = {0.0f, 0.0f, (valueAfter - valueBefore) * rows->scale, 1.0f};
            xglMatrixStackUnit();
            xglMatrixStackRotY(rows->current.y);
            xglMatrixStackRotX(rows->current.x);
            xglMatrixStackMulVector(springOffset, &delta);
        }
        rows->unk_18 = rows->unk_18 + frameTime;
    }
    return rows->unk_20;
}

s32 scalarKeysInterpolate(const ScalarKey *keys, s32 keyCount, f32 *interpolatedValue, f32 time) {
    KeySegment keySegment;
    f32 t;
    f32 tSquared;
    f32 tCubed;

    if (keysFindSegment(keys, sizeof(ScalarKey), keyCount, &keySegment, time) == 0) {
        return 0;
    }
    t = keySegment.fraction;
    tSquared = t * t;
    tCubed = tSquared * t;
    /* Every basis row keeps all four coefficients: writing the first as -t3 + 2t2 - t differs in 39 words. */
    *interpolatedValue = 0.5f * ((-1.0f * tCubed + 2.0f * tSquared - 1.0f * t + 0.0f) * keys[keySegment.keyIndex[0]].value
                      + (3.0f * tCubed - 5.0f * tSquared + 0.0f * t + 2.0f) * keys[keySegment.keyIndex[1]].value
                      + (-3.0f * tCubed + 4.0f * tSquared + 1.0f * t + 0.0f) * keys[keySegment.keyIndex[2]].value
                      + (1.0f * tCubed - 1.0f * tSquared + 0.0f * t + 0.0f) * keys[keySegment.keyIndex[3]].value);
    return 1;
}

/* .rodata: the assert messages and the file name of this file, in address order. */
const char gPathCopyAssertFile[16] = "kmisc.euc.c";

const char gKeysFindSegmentAssertIndex0[64] = "0 <= pResult->anIndex[0] && pResult->anIndex[0] < nKeyNum";

const char gKeysFindSegmentAssertIndex1[64] = "0 <= pResult->anIndex[1] && pResult->anIndex[1] < nKeyNum";

const char gKeysFindSegmentAssertIndex2[64] = "0 <= pResult->anIndex[2] && pResult->anIndex[2] < nKeyNum";

const char gKeysFindSegmentAssertIndex3[64] = "0 <= pResult->anIndex[3] && pResult->anIndex[3] < nKeyNum";

const char gVectorRowsKeyAssert[120] = "pKey && (0 < nKeyNum)\x00" "\x00" "\x00" "\x00" "\x01" "\x00" "\x00" "\x00" "\x01" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x01" "\x00" "\x00" "\x00" "\x01" "\x00" "\x00" "\x01" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x01" "\x00" "\x00" "\x00" "\x01" "\x00" "\x00" "\x13" "\x00" "\x00" "\x00" "\x10" "\x00" "\x00" "\x00" "\x00" "\x01" "\x00" "\x00" "\x00" "\x01" "\x00" "\x00" "\x14" "\x00" "\x00" "\x00" "\x10" "\x00" "\x00" "\x00" "\x00" "\x01" "\x00" "\x00" "\x80" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x01" "\x00" "\x00" "\x80" "\x00" "\x00" "\x00" "\x01" "";

/* The two texture descriptors of the face pictures (width, height, psm, dbp; 128 by 128 and 128 by 64), used by the face cut-in drawing (faceCutInsDraw of ov02/kaogura). */
const s32 gFaceCutInTextureDescriptors[8] = {
    128, 128, 1, 0,
    128, 64, 0, 0,
};
