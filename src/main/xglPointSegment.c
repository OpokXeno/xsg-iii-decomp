#include "common.h"

#include "shared.h"
typedef float f32;

void *memset(void *destination, int value, unsigned int size);
void xglMatrixUnit(f32 *matrix);
void xglMatrixRotX(f32 *matrix, f32 *source, f32 angle);
void xglMatrixRotY(f32 *matrix, f32 *source, f32 angle);
void xglVectorMulMat(f32 *destination, f32 *matrix, f32 *vector);

/*
 * Writes into resultPoint basePoint plus the offset (0, 0, offsetZ) turned by angles[1] about Y and then by angles[0]
 * about X.
 */
void xglPointAddRotatedOffset(void *resultPoint, void *basePoint, f32 *angles, f32 offsetZ) {
    f32 unrotatedOffset[4];
    f32 rotatedOffset[4];
    f32 rotation[0x10];
    f32 rotationY[0x10];

    memset(&unrotatedOffset[0], 0, 0x10);
    unrotatedOffset[2] = offsetZ;
    xglMatrixUnit(&rotation[0]);
    xglMatrixRotY(&rotationY[0], &rotation[0], angles[1]);
    xglMatrixRotX(&rotation[0], &rotationY[0], angles[0]);
    xglVectorMulMat(&rotatedOffset[0], &rotation[0], &unrotatedOffset[0]);
    __asm__ __volatile__("lqc2 vf20, 0(%0)" : : "r"(basePoint) : "memory");
    __asm__ __volatile__("lqc2 vf21, 0(%0)" : : "r"(&rotatedOffset[0]) : "memory");
    __asm__ __volatile__("vadd.xyzw vf20, vf20, vf21" : : : "memory");
    __asm__ __volatile__("sqc2 vf20, 0(%0)" : : "r"(resultPoint) : "memory");
}

f32 xglPointLength(f32 *firstPoint, f32 *secondPoint);
void xglVectorNormal(f32 *destination, f32 *source);
void xglPointProjectOnLine(f32 *resultPoint, f32 *linePoint, f32 *unitDirection, f32 *point);

/*
 * Writes into resultPoint the projection of referencePoint on the line through startPoint and endPoint
 * (xglPointProjectOnLine). When the projection lies strictly between the end points on none of the three axes,
 * the end point nearer to referencePoint is written instead.
 */
void xglPointClampToSegment(f32 *resultPoint, f32 *startPoint, f32 *endPoint, f32 *referencePoint) {
    f32 toPoint[4];
    f32 startDistance;

    __asm__ __volatile__("lqc2 vf20, 0(%0)" : : "r"(endPoint) : "memory");
    __asm__ __volatile__("lqc2 vf21, 0(%0)" : : "r"(startPoint) : "memory");
    __asm__ __volatile__("vsub.xyzw vf20, vf20, vf21" : : : "memory");
    __asm__ __volatile__("sqc2 vf20, 0(%0)" : : "r"(toPoint) : "memory");
    xglVectorNormal(&toPoint[0], &toPoint[0]);
    xglPointProjectOnLine(resultPoint, startPoint, &toPoint[0], referencePoint);
    if (startPoint[0] < resultPoint[0] && resultPoint[0] < endPoint[0]) {
        return;
    }
    if (endPoint[0] < resultPoint[0] && resultPoint[0] < startPoint[0]) {
        return;
    }
    if (startPoint[1] < resultPoint[1] && resultPoint[1] < endPoint[1]) {
        return;
    }
    if (endPoint[1] < resultPoint[1] && resultPoint[1] < startPoint[1]) {
        return;
    }
    if (startPoint[2] < resultPoint[2] && resultPoint[2] < endPoint[2]) {
        return;
    }
    if (endPoint[2] < resultPoint[2] && resultPoint[2] < startPoint[2]) {
        return;
    }
    startDistance = xglPointLength(startPoint, referencePoint);
    if (startDistance < xglPointLength(endPoint, referencePoint)) {
        *(Vector4 *) resultPoint = *(Vector4 *) startPoint;
    } else {
        *(Vector4 *) resultPoint = *(Vector4 *) endPoint;
    }
}

void xglVectorInner(f32 *destination, f32 *left, f32 *right);
void xglVectorScaleAddXYZ(f32 *destination, f32 *first, f32 *addend, f32 scale);

/*
 * Projects point on the line through linePoint with the unit direction unitDirection and writes the foot to resultPoint:
 * linePoint + unitDirection * (|point - linePoint| * dot(unitDirection, normalize(point - linePoint))).
 */
void xglPointProjectOnLine(f32 *resultPoint, f32 *linePoint, f32 *unitDirection, f32 *point) {
    f32 toPoint[4];
    f32 projectionDot;
    f32 distanceToPoint;

    __asm__ __volatile__("lqc2 vf20, 0(%0)" : : "r"(point) : "memory");
    __asm__ __volatile__("lqc2 vf21, 0(%0)" : : "r"(linePoint) : "memory");
    __asm__ __volatile__("vsub.xyzw vf20, vf20, vf21" : : : "memory");
    __asm__ __volatile__("sqc2 vf20, 0(%0)" : : "r"(toPoint) : "memory");
    xglVectorNormal(&toPoint[0], &toPoint[0]);
    distanceToPoint = xglPointLength(linePoint, point);
    xglVectorInner(&projectionDot, unitDirection, &toPoint[0]);
    xglVectorScaleAddXYZ(resultPoint, unitDirection, linePoint, distanceToPoint * projectionDot);
}