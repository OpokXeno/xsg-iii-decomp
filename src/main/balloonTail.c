#include "common.h"
#include "shared.h"

typedef struct { unsigned char bytes[8]; } TailTarget;

typedef int s32;

typedef unsigned char u8;

typedef struct BalloonTailState {
    /* 0x00 */ u8 primaryDest[0x10];
    /* 0x10 */ u8 gateDest[0x10];
    /* 0x20 */ u8 secondaryDest[0x10];
    /* 0x30 */ s32 primaryResult;
    /* 0x34 */ s32 secondaryResult;
    /* 0x38 */ s32 valid;
    /* 0x3C */ s32 tailKind;
    /* 0x40 */ u8 primarySource[0x10];
    /* 0x50 */ u8 gateSource[0x10];
    /* 0x60 */ u8 secondarySource[0x10];
    /* 0x70 */ TailTarget sourceSnapshot;
    /* 0x78 */ u8 unk78[8];
} BalloonTailState;

s32 balloonBoxContains(Vector4 *point);
typedef struct Corner {
    f32 x;
    f32 y;
} Corner;

s32 balloonBoxEdgeHit(Corner *edgePoint, s32 *edgeIndex, Corner *startPoint, s32 scanSide);

void balloonTailPairInset(Corner *cornerPair, Corner *sourceCorner, s32 edgeSide);
void balloonTailEndpointInset(f32 *edgeSegment, s32 edgeSide, s32 shortPush);
void balloonBoxSet(f32 *bounds);
s32 balloonTailEdgeIsRightOrBottom(s32 mode);
s32 memset();

/* Builds the balloon tail state for a speaker point outside the balloon box (the balloon rectangle is balloonRect): when the gate edge (balloonBoxEdgeHit, scanSide 1) is hit, it sets the primary, gate and secondary destinations and their results, copies the source and sets valid to 1; otherwise valid is 0. Returns valid. */
s32 balloonTailStateBuild(BalloonTailState *tailState, s32 balloonRect, TailTarget *speakerPoint, s32 tailKind) {
    s32 primaryValue;
    s32 gateValue;
    s32 secondaryValue;
    s32 primaryResult;
    s32 secondaryResult;
    u8 *primarySourceBlock;
    u8 *gateDestBlock;
    u8 *secondarySourceBlock;
    u8 *secondaryDestBlock;
    s32 *primaryValuePtr;
    u8 *gateSourceBlock;
    memset(tailState, 0, 0x80);
    tailState->tailKind = tailKind;
    if (speakerPoint != 0) {
        primaryValuePtr = &primaryValue;
        balloonBoxSet(balloonRect);
        /* the original call passes a TailTarget *; the definition is src/main/tu291.c:93 */
        if (balloonBoxContains((Vector4 *) speakerPoint) == 0) {
            gateSourceBlock = tailState->gateSource;
            if (balloonBoxEdgeHit(gateSourceBlock, &gateValue, speakerPoint, 1) != 0) {
                primarySourceBlock = tailState->primarySource;
                secondarySourceBlock = tailState->secondarySource;
                gateDestBlock = tailState->gateDest;
                secondaryDestBlock = tailState->secondaryDest;
                balloonBoxEdgeHit(primarySourceBlock, primaryValuePtr, speakerPoint, 0);
                balloonBoxEdgeHit(secondarySourceBlock, &secondaryValue, speakerPoint, 2);
                balloonTailPairInset(tailState, primarySourceBlock, primaryValue);
                balloonTailEndpointInset(tailState, primaryValue, 0);
                balloonTailPairInset(gateDestBlock, gateSourceBlock, gateValue);
                balloonTailEndpointInset(gateDestBlock, gateValue, 1);
                balloonTailPairInset(secondaryDestBlock, secondarySourceBlock, secondaryValue);
                balloonTailEndpointInset(secondaryDestBlock, secondaryValue, 0);
                primaryResult = balloonTailEdgeIsRightOrBottom(primaryValue);
                tailState->primaryResult = primaryResult;
                secondaryResult = balloonTailEdgeIsRightOrBottom(secondaryValue);
                tailState->sourceSnapshot = *speakerPoint;
                tailState->secondaryResult = secondaryResult;
                tailState->valid = 1;
                return 1;
            }
        }
    }
    tailState->valid = 0;
    return 0;
}

Corner gBalloonBoxCorners[6];

/* 1 when the point lies inside the box spanned by gBalloonBoxCorners[0] and [2]. */
s32 balloonBoxContains(Vector4 *point) {
    if (point->x < gBalloonBoxCorners[0].x) {
        return 0;
    }
    if (gBalloonBoxCorners[2].x < point->x) {
        return 0;
    }
    if (point->y < gBalloonBoxCorners[0].y) {
        return 0;
    }
    if (gBalloonBoxCorners[2].y < point->y) {
        return 0;
    }
    return 1;
}

double dpmul(double value, double factor);
float dptofp(double value);
f32 CheckDist2DXY(const Vector4 *fromPos, const Vector4 *toPos);
void xglVectorNormal(Vector4 *dst, Vector4 *src);
void xglVectorScale(Vector4 *dst, Vector4 *src, f32 scale);

/* Edge hit of the line from src through the box centre (gBalloonBoxCorners[0] and [2]); scanSide
 * 0 or 2 first moves the centre 15 units along its normal. The nearest hit inside the box is
 * written to edgePoint with its edge index: 0 on y = corner 0 y, 1 on x = corner 2 x, 2 on
 * y = corner 2 y, 3 on x = corner 0 x. Returns 1 when a hit was found.
 * kept: the (u64 *) store of words[0] and the (f32 *) view of scanOffset stay (a Corner struct
 * copy and the .z/.w spelling compile differently). */
s32 balloonBoxEdgeHit(Corner *edgePoint, s32 *edgeIndex, Corner *startPoint, s32 scanSide) {
    f32 bestDistance;
    Corner scanPoint;
    DoublewordVector4 edgeHit;
    DoublewordAlignedVector4 scanDir;
    DoublewordAlignedVector4 scanOffset;
    f32 deltaX;
    f32 slope;
    f32 lineOffset;
    f32 distance;
    s32 zIndex;
    f32 *tp;

    bestDistance = 9999.0f;
    scanPoint.x = dptofp(dpmul(gBalloonBoxCorners[2].x + gBalloonBoxCorners[0].x, 0.5));
    scanPoint.y = dptofp(dpmul(gBalloonBoxCorners[2].y + gBalloonBoxCorners[0].y, 0.5));
    if (scanSide == 0 || scanSide == 2) {
        zIndex = 2;
        tp = (f32 *) &scanOffset;
        tp[zIndex] = 0.0f;
        tp[zIndex + 1] = 1.0f;
        scanOffset.x = scanPoint.x - startPoint->x;
        scanOffset.y = scanPoint.y - startPoint->y;
        scanDir = scanOffset;
        xglVectorNormal(&scanDir, &scanDir);
        if (scanSide != 0) {
            xglVectorScale(&scanDir, &scanDir, 15.0f);
        } else {
            xglVectorScale(&scanDir, &scanDir, -15.0f);
        }
        scanPoint.x -= scanDir.y;
        scanPoint.y += scanDir.x;
    }
    deltaX = scanPoint.x - startPoint->x;
    if (deltaX != 0.0f) {
        slope = (scanPoint.y - startPoint->y) / deltaX;
    } else {
        slope = 100.0f;
    }
    lineOffset = startPoint->y - slope * startPoint->x;

    edgeHit.vector.x = (gBalloonBoxCorners[0].y - lineOffset) / slope;
    edgeHit.vector.y = gBalloonBoxCorners[0].y;
    distance = CheckDist2DXY(&edgeHit.vector, (const Vector4 *) startPoint); /* the original call passes Corner *; the definition is src/main/vec2.c:9 */
    if (balloonBoxContains(&edgeHit.vector) != 0) {
        if (distance < bestDistance) {
            *edgeIndex = 0;
            bestDistance = distance;
            *(u64 *) edgePoint = edgeHit.words[0];
        }
    }

    edgeHit.vector.x = gBalloonBoxCorners[2].x;
    edgeHit.vector.y = slope * gBalloonBoxCorners[2].x + lineOffset;
    distance = CheckDist2DXY(&edgeHit.vector, (const Vector4 *) startPoint); /* the original call passes Corner *; the definition is src/main/vec2.c:9 */
    if (balloonBoxContains(&edgeHit.vector) != 0) {
        if (distance < bestDistance) {
            *edgeIndex = 1;
            bestDistance = distance;
            *(u64 *) edgePoint = edgeHit.words[0];
        }
    }

    edgeHit.vector.x = (gBalloonBoxCorners[2].y - lineOffset) / slope;
    edgeHit.vector.y = gBalloonBoxCorners[2].y;
    distance = CheckDist2DXY(&edgeHit.vector, (const Vector4 *) startPoint); /* the original call passes Corner *; the definition is src/main/vec2.c:9 */
    if (balloonBoxContains(&edgeHit.vector) != 0) {
        if (distance < bestDistance) {
            *edgeIndex = 2;
            bestDistance = distance;
            *(u64 *) edgePoint = edgeHit.words[0];
        }
    }

    edgeHit.vector.x = gBalloonBoxCorners[0].x;
    edgeHit.vector.y = slope * gBalloonBoxCorners[0].x + lineOffset;
    distance = CheckDist2DXY(&edgeHit.vector, (const Vector4 *) startPoint); /* the original call passes Corner *; the definition is src/main/vec2.c:9 */
    if (balloonBoxContains(&edgeHit.vector) != 0) {
        if (distance < bestDistance) {
            *edgeIndex = 3;
            bestDistance = distance;
            *(u64 *) edgePoint = edgeHit.words[0];
        }
    }
    if (bestDistance == 9999.0f) {
        return 0;
    }
    return 1;
}

/* Copies src into dst[0] and dst[1], then moves them across the edge edgeSide names: 0 and 3
 * move dst[0] by -1 and dst[1] by +2, 1 and 2 move dst[0] by +1 and dst[1] by -2 (y for 0 and
 * 2, x for 1 and 3). */
void balloonTailPairInset(Corner *cornerPair, Corner *sourceCorner, s32 edgeSide) {
    cornerPair[0] = *sourceCorner;
    cornerPair[1] = *sourceCorner;
    switch (edgeSide) {
    case 3:
        cornerPair[0].x = cornerPair[0].x - 1.0f;
        cornerPair[1].x = cornerPair[1].x + 2.0f;
        break;
    case 0:
        cornerPair[0].y = cornerPair[0].y - 1.0f;
        cornerPair[1].y = cornerPair[1].y + 2.0f;
        break;
    case 1:
        cornerPair[0].x = cornerPair[0].x + 1.0f;
        cornerPair[1].x = cornerPair[1].x - 2.0f;
        break;
    case 2:
        cornerPair[0].y = cornerPair[0].y + 1.0f;
        cornerPair[1].y = cornerPair[1].y - 2.0f;
        break;
    }
}

void vec2Sub(f32 *targetPoint, f32 *a, f32 *b);
void vec2Normalize(f32 *targetPoint, f32 *source);
void vec2ScaleAdd(f32 *targetPoint, f32 *scaled, f32 *addend, f32 scale);
f32 gBalloonBoxSize[2];

/* Normalizes a 2D vector in place. */
static inline void vec2NormalizeInPlace(f32 *vector) {
    vec2Normalize(vector, vector);
}

/* targetPoint = left - right (2D), the vec2Sub call. */
static inline void vec2SubInto(f32 *targetPoint, f32 *left, f32 *right) {
    vec2Sub(targetPoint, left, right);
}

/* targetPoint = addend + scaled * scale (2D), the vec2ScaleAdd call. */
static inline void vec2ScaleAddInto(f32 *targetPoint, f32 *scaled, f32 *addend, f32 scale) {
    vec2ScaleAdd(targetPoint, scaled, addend, scale);
}

/* The edge segment end (edgeSegment[2], edgeSegment[3]) becomes clampedEnd + direction * push,
 * where clampedEnd is the 8-unit inset of gBalloonBoxSize on the edgeSide axis and direction is
 * the normalized vector from the edgeSegment start to clampedEnd. The push is 3 units when
 * useThreeUnitPush is nonzero, else 4. Returns without change when clampedEnd has a zero
 * component. */
void balloonTailEndpointInset(f32 *edgeSegment, s32 edgeSide, s32 useThreeUnitPush) {
    DoublewordVector4 clampedEnd;
    f32 direction[4];
    f32 pushScale;

    clampedEnd.words[0] = 0;
    switch (edgeSide) {
    case 3:
        clampedEnd.vector.x = 8.0f;
        break;
    case 1:
        clampedEnd.vector.x = gBalloonBoxSize[0] - 8.0f;
        break;
    case 0:
        clampedEnd.vector.y = 8.0f;
        break;
    case 2:
        clampedEnd.vector.y = gBalloonBoxSize[3] - 8.0f;
        break;
    }
    switch (edgeSide) {
    case 1:
    case 3:
        if (edgeSegment[3] < 8.0f) {
            clampedEnd.vector.y = 8.0f;
        } else if (gBalloonBoxSize[3] - 8.0f < edgeSegment[3]) {
            clampedEnd.vector.y = gBalloonBoxSize[3] - 8.0f;
        }
        break;
    case 0:
    case 2:
        if (edgeSegment[2] < 8.0f) {
            clampedEnd.vector.x = 8.0f;
        } else if (gBalloonBoxSize[0] - 8.0f < edgeSegment[2]) {
            clampedEnd.vector.x = gBalloonBoxSize[0] - 8.0f;
        }
        break;
    }
    if (clampedEnd.vector.x == 0.0f || clampedEnd.vector.y == 0.0f) {
        return;
    }
    vec2SubInto(direction, edgeSegment, &clampedEnd.vector);
    vec2NormalizeInPlace(direction);
    pushScale = 3.0f;
    if (useThreeUnitPush == 0) {
        pushScale = 4.0f;
    }
    vec2ScaleAddInto(&edgeSegment[2], direction, &clampedEnd.vector, pushScale);
}

/* Sets the box from bounds: corner 0 is (bounds[0], bounds[1]), corner 2 is (maxX, maxY) with
 * maxX = bounds[2] and maxY = bounds[3]; corner 1 is (maxX, corner 0 y), corner 3 is
 * (corner 0 x, maxY) and corner 4 repeats corner 0. gBalloonBoxSize gets the width and height
 * from corner 0. */
void balloonBoxSet(f32 *bounds) {
    f32 maxX;
    f32 maxY;

    gBalloonBoxCorners[0].x = bounds[0];
    gBalloonBoxCorners[0].y = bounds[1];
    gBalloonBoxCorners[4] = gBalloonBoxCorners[0];
    maxX = bounds[2];
    gBalloonBoxCorners[2].x = maxX;
    maxY = bounds[3];
    gBalloonBoxCorners[3].y = maxY;
    gBalloonBoxCorners[2].y = maxY;
    gBalloonBoxCorners[1].y = gBalloonBoxCorners[0].y;
    gBalloonBoxSize[0] = maxX - gBalloonBoxCorners[0].x;
    gBalloonBoxCorners[1].x = maxX;
    gBalloonBoxSize[3] = maxY - gBalloonBoxCorners[0].y;
    /* kept: the empty do/while(0) orders the gBalloonBoxCorners[3].x store after the span stores. */
    do {
    } while (0);
    gBalloonBoxCorners[3].x = gBalloonBoxCorners[0].x;
}
