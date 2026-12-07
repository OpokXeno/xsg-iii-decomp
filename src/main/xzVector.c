#include "common.h"

#include "shared.h"
const char xzDebugNameFormat[8] = "%s \n";

const char xzDebugRowFormat[16] = " %f %f %f %f \n";

const char xzDebugVectorFormat[32] = " %s %f %f %f %f \n";

typedef float f32;

/* A direction on the ground plane (y is up); the y lane is never read here. */
typedef struct XzPoint {
    f32 x;
    f32 y;
    f32 z;
} XzPoint;

/* Shortens the xz part of point to maxLength when it is longer, keeping its direction.
   kept: lengthSquared is reused as the inverse length; a separate local changes the order. */
void xzClampVectorLength(XzPoint *point, f32 maxLength) {
    f32 lengthSquared = point->x * point->x + point->z * point->z;

    if (maxLength * maxLength < lengthSquared) {
        lengthSquared = 1.0f / __builtin_sqrtf(lengthSquared);

        point->x = point->x * lengthSquared * maxLength;
        point->z = point->z * lengthSquared * maxLength;
    }
}

typedef int s32;

/* Returns 1 when threshold <= the xz dot product of the two directions + 1.0f, else 0. */
s32 xzDotWithinLimit(XzPoint *firstDirection, XzPoint *secondDirection, f32 threshold) {
    return threshold <= (firstDirection->x * secondDirection->x) + (firstDirection->z * secondDirection->z) + 1.0f;
}

int printf(const char *format, ...);
/* Debug print: a name line, then the four rows of a 4x4 float matrix. */
void xzDebugPrintMatrix4(const char *name, const f32 (*rows)[4]) {
    unsigned int row;
    const f32 *rowLast;

    printf(xzDebugNameFormat, name);
    for (row = 0, rowLast = &rows[0][3]; row < 4; row++, rowLast += 4) {
        printf(xzDebugRowFormat, rowLast[-3], rowLast[-2], rowLast[-1], rowLast[0]);
    }
}

/* Debug print: a name followed by the four components of a Vector4. */
void xzDebugPrintLabeledVector(const char *name, const Vector4 *vector) {
    printf(xzDebugVectorFormat, name, vector->x, vector->y, vector->z, vector->w);
}