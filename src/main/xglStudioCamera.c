#include "common.h"
#include "shared.h"
#include "main/xgl_2.h"

extern Vector4 xglStudioCameraAxisX;
extern Vector4 xglStudioCameraAxisY;
extern Vector4 xglStudioCameraAxisZ;
extern Vector4 xglStudioUnitAxisX;
extern Vector4 xglStudioUnitAxisY;
extern Vector4 xglStudioUnitAxisZ;
void xglMatrixStackMulVector(Vector4 *destination, const Vector4 *source);
void xglMatrixStackRotX(f32 angle);
void xglMatrixStackRotY(f32 angle);
void xglMatrixStackRotZ(f32 angle);
void xglMatrixStackUnit(void);

/* Rebuilds the cached camera axes: the unit axes are rotated by the camera rotation (Y, then X, then Z)
 * through the matrix stack into the camera X, Y and Z axis vectors. */
void xglStudioTransformCameraVectors(void) {
    Vector4 *cameraRotation;

    cameraRotation = &xglStudioGetCamera2(0)->travel.rotation;
    xglMatrixStackUnit();
    xglMatrixStackRotY(cameraRotation->y);
    xglMatrixStackRotX(cameraRotation->x);
    xglMatrixStackRotZ(cameraRotation->z);
    xglMatrixStackMulVector(&xglStudioCameraAxisX, &xglStudioUnitAxisX);
    xglMatrixStackMulVector(&xglStudioCameraAxisY, &xglStudioUnitAxisY);
    xglMatrixStackMulVector(&xglStudioCameraAxisZ, &xglStudioUnitAxisZ);
}

extern Vector4 xglStudioCachedCameraRotation;

void xglVectorScaleAdd(Vector4 *scaledSum, const Vector4 *vector, const Vector4 *addend, float scale);
void *memset(void *destination, int value, unsigned int count);

/* Writes planeX * camera X axis + planeY * camera Y axis to planeOffset. */
void xglStudioCameraPlaneOffset(Vector4 *planeOffset, float planeX, float planeY) {
    Vector4 *cameraRotation;

    cameraRotation = &xglStudioGetCamera2(0)->travel.rotation;
    if (xglStudioCachedCameraRotation.x != cameraRotation->x || xglStudioCachedCameraRotation.y != cameraRotation->y ||
        xglStudioCachedCameraRotation.z != cameraRotation->z) {
        xglStudioTransformCameraVectors();
        xglStudioCachedCameraRotation = *cameraRotation;
    }
    memset(planeOffset, 0, 16);
    xglVectorScaleAdd(planeOffset, &xglStudioCameraAxisX, planeOffset, planeX);
    xglVectorScaleAdd(planeOffset, &xglStudioCameraAxisY, planeOffset, planeY);
}

/* Writes scale.x * camera X axis + scale.y * Y axis + scale.z * Z axis to cameraVector. */
void xglStudioCameraVectorFromScale(Vector4 *cameraVector, const Vector4 *scale) {
    Vector4 *cameraRotation;

    cameraRotation = &xglStudioGetCamera2(0)->travel.rotation;
    if (xglStudioCachedCameraRotation.x != cameraRotation->x || xglStudioCachedCameraRotation.y != cameraRotation->y ||
        xglStudioCachedCameraRotation.z != cameraRotation->z) {
        xglStudioTransformCameraVectors();
        xglStudioCachedCameraRotation = *cameraRotation;
    }
    memset(cameraVector, 0, 16);
    xglVectorScaleAdd(cameraVector, &xglStudioCameraAxisX, cameraVector, scale->x);
    xglVectorScaleAdd(cameraVector, &xglStudioCameraAxisY, cameraVector, scale->y);
    xglVectorScaleAdd(cameraVector, &xglStudioCameraAxisZ, cameraVector, scale->z);
}

/* Cached camera rotation, the camera axes and the unit axes, in address order. */
Vector4 xglStudioCachedCameraRotation = { 0.0f, 0.0f, 0.0f, 0.0f };

Vector4 xglStudioCameraAxisX = { 1.0f, 0.0f, 0.0f, 0.0f };

Vector4 xglStudioCameraAxisY = { 0.0f, 1.0f, 0.0f, 0.0f };

Vector4 xglStudioCameraAxisZ = { 0.0f, 0.0f, 1.0f, 0.0f };

Vector4 xglStudioUnitAxisX = { 1.0f, 0.0f, 0.0f, 0.0f };

Vector4 xglStudioUnitAxisY = { 0.0f, 1.0f, 0.0f, 0.0f };

Vector4 xglStudioUnitAxisZ = { 0.0f, 0.0f, 1.0f, 0.0f };