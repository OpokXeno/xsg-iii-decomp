#include "common.h"
#include "main/xenoActor.h"
#include "main/xgl_camera.h"

typedef int s32;

void xglMatrixMul(Matrix4 destination, Matrix4 left, Matrix4 right);
void xglVectorMulMat(Vector4 *destination, Matrix4 matrix, const Vector4 *vector);

/* Multiplies the actor local matrix by the matrix of joint jointIndex and maps gDefaultSpringOffset through the product
 * into jointPosition (tu362.c calls it with joint 1). */
void xenoActorTransformJointPoint(XenoActor *actor, s32 jointIndex, Vector4 *jointPosition) {
    Matrix4 matrix;

    xglMatrixMul(matrix, actor->localMatrix, actor->jointMatrices[jointIndex].m);
    xglVectorMulMat(jointPosition, matrix, &gDefaultSpringOffset);
}

extern XenoActor **XenoActorActiveTable;
extern s32 XenoActorPoolCount;

/* Sets attribute bit 0x8 (bitIsSet != 0) or clears it on every live actor of the active table (null slots skipped). */
void xenoActorFreezeAll(s32 bitIsSet) {
    s32 remaining;
    XenoActor **activeSlot;
    XenoActor *activeActor;

    if (XenoActorPoolCount > 0) {
        activeSlot = XenoActorActiveTable;
        remaining = XenoActorPoolCount;
        do {
            activeActor = *activeSlot;
            activeSlot += 1;
            if (activeActor != 0) {
                if (bitIsSet != 0) {
                    activeActor->attr |= 8;
                } else {
                    activeActor->attr &= 0xFFF7;
                }
            }
            remaining -= 1;
        } while (remaining != 0);
    }
}

void xrgPartsResetStates(Vector4 *vector);

/* Resets the parts states of the actor motion package (shadowB, +0x560) through xrgPartsResetStates. */
void xenoActorResetParts(XenoActor *actor) {
    xrgPartsResetStates(&actor->motionPack);
}
