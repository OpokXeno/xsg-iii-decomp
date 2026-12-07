#include "common.h"
#include "shared.h"
#include "main/TiDynamicsColl.h"
#include "main/TiGlobalColl.h"
#include "main/TiMRPackage.h"
#include "main/TiMotionSolver.h"

/* Sample block written by tiMotionReadAnimatedValues: the x and z of the scale and the blend, then the translate and the
 * three rotation angles. The tail is written by the callee and not read here. */
typedef struct TiSampleBlock {
    f32 scaleX;                 /* +0x00 */
    f32 scaleZ;                 /* +0x04 */
    f32 blend;                  /* +0x08 */
    TiVector3 translate;        /* +0x0c */
    TiVector3 rotate;           /* +0x18 */
    unsigned char unmodeled_24[0x0c];
} TiSampleBlock;

/* Transform cell written by tiTransformCellBuild: unit weight, blend, zero, then the matrix and its inverse. */
typedef struct TiTransformCell {
    f32 unitWeight;             /* +0x00: set to 1.0f */
    f32 blend;                  /* +0x04 */
    f32 reservedZero;           /* +0x08 */
    unsigned char unmodeled_0C[0x4];
    Matrix4 matrix;             /* +0x10 */
    Matrix4 inverse;            /* +0x50 */
} TiTransformCell;

void xglCurSetTranslate(f32 *translate);
void xglCurMulRotateX(f32 angle);
void xglCurMulRotateY(f32 angle);
void xglCurMulRotateZ(f32 angle);
void xglCurMulScaleXYZ(f32 *scale);
void xglCurMatrixGet(Matrix4 matrix);
void xglMatrixInverse(Matrix4 destination, Matrix4 source);
void xglCurMatrixSet(Matrix4 matrix);
void xglCurApplyVector(Vector4 *dst, Vector4 *src);
void xglVectorMulMat(Vector4 *dst, Matrix4 matrix, const Vector4 *src);
void xglCurMulTranslate(f32 *translate);
void tiVu0LoadIdentityMatrix(void);

/* Below this threshold the node slots are indexed by key; otherwise the keyed entries are searched. */
#define TI_NODE_INDEXED_THRESHOLD 1.1f

/* Builds the current matrix of the node entry for key: the entry's global matrix when useGlobalMatrix is set (else the
 * identity), then its translate and its rotations Z, Y and X, stored into nodeMatrix. Below the threshold the slots are
 * indexed by key; otherwise the first keyed entry with that id is used. */
int tiMRPackageGetNodeMatrix(TiMRPackage *pMRPack, u32 key, Matrix4 nodeMatrix, int useGlobalMatrix) {
    struct TiNodeTable *nodePointTable;
    TiNodeSlot *indexedEntries;
    TiNodeKey *keyedEntries;
    TiNodeKey *found;
    u32 keyedNodeIndex;
    int isNodeFound;

    isNodeFound = 0;
    nodePointTable = pMRPack->nodeTable;
    if (nodePointTable == 0) {
        return isNodeFound;
    }
    if (nodePointTable->version < TI_NODE_INDEXED_THRESHOLD) {
        indexedEntries = nodePointTable->slots;
        if (key >= nodePointTable->count) {
            return isNodeFound;
        }
        if (useGlobalMatrix != 0) {
            xglCurMatrixSet(pMRPack->globalMat[indexedEntries[key].matrixIndex]);
        } else {
            tiVu0LoadIdentityMatrix();
        }
        if (indexedEntries[key].offset[0] != 0.0f || indexedEntries[key].offset[1] != 0.0f || indexedEntries[key].offset[2] != 0.0f) {
            xglCurMulTranslate(indexedEntries[key].offset);
        }
        if (indexedEntries[key].rotation[2] != 0.0f) {
            xglCurMulRotateZ(indexedEntries[key].rotation[2]);
        }
        if (indexedEntries[key].rotation[1] != 0.0f) {
            xglCurMulRotateY(indexedEntries[key].rotation[1]);
        }
        if (indexedEntries[key].rotation[0] != 0.0f) {
            xglCurMulRotateX(indexedEntries[key].rotation[0]);
        }
        xglCurMatrixGet(nodeMatrix);
        isNodeFound = 1;
    } else {
        keyedEntries = (TiNodeKey *) nodePointTable->slots;
        found = 0;
        for (keyedNodeIndex = 0; keyedNodeIndex < pMRPack->nodeTable->count; keyedNodeIndex++) {
            if (keyedEntries[keyedNodeIndex].id == key) {
                found = &keyedEntries[keyedNodeIndex];
                break;
            }
        }
        if (found == 0) {
            return isNodeFound;
        }
        if (useGlobalMatrix != 0) {
            xglCurMatrixSet(pMRPack->globalMat[found->matrixIndex]);
        } else {
            tiVu0LoadIdentityMatrix();
        }
        if (found->offset[0] != 0.0f || found->offset[1] != 0.0f || found->offset[2] != 0.0f) {
            xglCurMulTranslate(found->offset);
        }
        if (found->rotation[2] != 0.0f) {
            xglCurMulRotateZ(found->rotation[2]);
        }
        if (found->rotation[1] != 0.0f) {
            xglCurMulRotateY(found->rotation[1]);
        }
        if (found->rotation[0] != 0.0f) {
            xglCurMulRotateX(found->rotation[0]);
        }
        xglCurMatrixGet(nodeMatrix);
        isNodeFound = 1;
    }
    return isNodeFound;
}

/* Writes the position of the node entry for key into nodePoint with w = 1. Below the threshold the slots are indexed by
 * key; otherwise the first keyed entry with that id is used. With useGlobalMatrix set, nodePoint is then transformed by the
 * global matrix that the entry names. */
int tiMRPackageGetNodePoint(TiMRPackage *pMRPack, u32 key, Vector4 *nodePoint, int useGlobalMatrix) {
    struct TiNodeTable *nodePointTable;
    TiNodeSlot *indexedEntries;
    TiNodeKey *keyedEntries;
    TiNodeKey *found;
    u32 keyedNodeIndex;

    nodePointTable = pMRPack->nodeTable;
    if (nodePointTable == 0) {
        return 0;
    }
    if (nodePointTable->version < TI_NODE_INDEXED_THRESHOLD) {
        indexedEntries = nodePointTable->slots;
        if (key >= nodePointTable->count) {
            return 0;
        }
        nodePoint->x = indexedEntries[key].offset[0];
        nodePoint->y = indexedEntries[key].offset[1];
        nodePoint->z = indexedEntries[key].offset[2];
        nodePoint->w = 1.0f;
        if (useGlobalMatrix != 0) {
            xglCurMatrixSet(pMRPack->globalMat[indexedEntries[key].matrixIndex]);
            xglCurApplyVector(nodePoint, nodePoint);
            return 1;
        }
        return 1;
    } else {
        keyedEntries = (TiNodeKey *) nodePointTable->slots;
        found = 0;
        for (keyedNodeIndex = 0; keyedNodeIndex < pMRPack->nodeTable->count; keyedNodeIndex++) {
            if (keyedEntries[keyedNodeIndex].id == key) {
                found = &keyedEntries[keyedNodeIndex];
                break;
            }
        }
        if (found == 0) {
            return 0;
        }
        nodePoint->x = found->offset[0];
        nodePoint->y = found->offset[1];
        nodePoint->z = found->offset[2];
        nodePoint->w = 1.0f;
        if (useGlobalMatrix != 0) {
            xglCurMatrixSet(pMRPack->globalMat[found->matrixIndex]);
            xglCurApplyVector(nodePoint, nodePoint);
        }
        return 1;
    }
}

/* Sphere entry of a global collision set (0x20 bytes): the radius at +0x00 and the centre at +0x10. */
typedef struct TiGlobalCollSphere {
    float radius;               /* +0x00 */
    unsigned char unmodeled_04[12];
    Vector4 centre;             /* +0x10 */
} TiGlobalCollSphere;

typedef struct TiGlobalCollPlane {
    Matrix4 toWorld; /* +0x00 */
    Matrix4 toLocal; /* +0x40 */
} TiGlobalCollPlane;

typedef int s32;

extern s32 gTiGlobalCollState[];

/* The global collision state gTiGlobalCollState in words: the sphere, plane and cylinder counts at words 0, 1 and 2, the sphere
 * entries from word 4, the plane entries from word 84 and the cylinder records from word 404 (0x90 bytes each, the
 * transform cells of tiTransformCellBuild are the same records). */
typedef struct TiGlobalCollState {
    s32 sphereCount;                    /* word 0 */
    s32 planeCount;                     /* word 1 */
    s32 cylinderCount;                  /* word 2 */
    s32 unmodeled_0C;                   /* word 3 */
    TiGlobalCollSphere spheres[10];     /* words 4..83 */
    TiGlobalCollPlane planes[10];       /* words 84..403 */
    union {
        TiGlobalCollCylinder cylinders[12];  /* collision cylinders (tiGlobalCollPushOutCylinders) */
        TiTransformCell cells[12];           /* transform cells (tiTransformCellBuild) */
    } records;                           /* words 404..835 */
} TiGlobalCollState;

#define TI_GLOBAL_COLL_STATE ((TiGlobalCollState *) gTiGlobalCollState)

/* Resets the sphere, plane and cylinder counts (words 0, 1 and 2) of the global collision state. */
void tiGlobalCollClearCounters(void) {
    TI_GLOBAL_COLL_STATE->sphereCount = 0;
    TI_GLOBAL_COLL_STATE->planeCount = 0;
    TI_GLOBAL_COLL_STATE->cylinderCount = 0;
}

void assertFailed(const char *message, const char *file, int line);
TiGlobalCollSet *tiGlobalCollGetHandle(void);
void tiGlobalCollPushOutSpheres(TiGlobalCollSet *collisionSet, TiHrcDynamics *dynamicsNode, TiSolverState *solverBody);
void tiGlobalCollPushOutPlanes(TiGlobalCollSet *collisionSet, TiHrcDynamics *dynamicsNode, TiSolverState *solverBody);
void tiGlobalCollPushOutCylinders(TiGlobalCollSet *collisionSet, TiHrcDynamics *dynamicsNode, TiSolverState *solverBody);

/* Pushes the body out of one sphere: inside the sphere the body moves to its surface along the unit direction
 * from the centre, and its accumulator gains the push scaled by the penetration depth. */
void tiGlobalCollPushOutSphere(TiGlobalCollSphere *sphere, void *unused1, TiSolverState *solverBody) {
    Vector4 centreToBody;
    float lengthSquared;
    float distance;
    float depth;

    centreToBody.x = solverBody->position.vector.x - sphere->centre.x;
    centreToBody.y = solverBody->position.vector.y - sphere->centre.y;
    centreToBody.z = solverBody->position.vector.z - sphere->centre.z;
    if (__builtin_fabsf(centreToBody.x) < sphere->radius) {
        if (__builtin_fabsf(centreToBody.y) < sphere->radius) {
            if (__builtin_fabsf(centreToBody.z) < sphere->radius) {
                lengthSquared = centreToBody.x * centreToBody.x + centreToBody.y * centreToBody.y + centreToBody.z * centreToBody.z;
                distance = __builtin_sqrtf(lengthSquared);
                if (distance == 0.0f) {
                    distance = 0.000001f;
                }
                if (distance < sphere->radius) {
                    depth = sphere->radius - distance;
                    distance = 1.0f / distance;
                    centreToBody.x = centreToBody.x * distance;
                    centreToBody.y = centreToBody.y * distance;
                    centreToBody.z = centreToBody.z * distance;
                    solverBody->accumulator.vector.x = solverBody->accumulator.vector.x + centreToBody.x * sphere->radius * depth;
                    solverBody->accumulator.vector.y = solverBody->accumulator.vector.y + centreToBody.y * sphere->radius * depth;
                    solverBody->accumulator.vector.z = solverBody->accumulator.vector.z + centreToBody.z * sphere->radius * depth;
                    solverBody->position.vector.x = centreToBody.x * sphere->radius + sphere->centre.x;
                    solverBody->position.vector.y = centreToBody.y * sphere->radius + sphere->centre.y;
                    solverBody->position.vector.z = centreToBody.z * sphere->radius + sphere->centre.z;
                }
            }
        }
    }
}

/* Pushes the body out of every sphere of the collision set (its own sphere entries), then of the global
 * spheres in gTiGlobalCollState: their count is word 0 and the entries start at word 4. */
void tiGlobalCollPushOutSpheres(TiGlobalCollSet *collisionSet, TiHrcDynamics *dynamicsNode, TiSolverState *solverBody) {
    TiGlobalCollSphere *sphere;
    TiGlobalCollSphere *globalSphereEntries;
    u32 sphereIndex;

    if (collisionSet != 0) {
        sphere = (TiGlobalCollSphere *) ((unsigned char *) collisionSet + collisionSet->sphereEntriesOffset);
        sphereIndex = 0;
        if (collisionSet->sphereCount != 0) {
            do {
                tiGlobalCollPushOutSphere(sphere, dynamicsNode, solverBody);
                sphere++;
                sphereIndex++;
            } while (sphereIndex < collisionSet->sphereCount);
        }
    }
    sphereIndex = 0;
    if (TI_GLOBAL_COLL_STATE->sphereCount != 0) {
        globalSphereEntries = TI_GLOBAL_COLL_STATE->spheres;
        sphere = globalSphereEntries;
        /* kept: the bound is the count word read back through the entries pointer (-16 bytes); the typed count changes the base register. */
        do {
            tiGlobalCollPushOutSphere(sphere, dynamicsNode, solverBody);
            sphere++;
            sphereIndex++;
        } while (sphereIndex < ((s32 *) globalSphereEntries)[-4]);
    }
}

/* Pushes the body onto a plane: a point below the plane (y < 0 in plane space) is clamped to y = 0, a zero x and z
 * get 0.0001 in x, and the point is mapped back to world space. */
void tiGlobalCollPushOutPlane(TiGlobalCollPlane *plane, void *unused1, TiSolverState *solverBody) {
    Vector4 localPoint;

    localPoint.x = solverBody->position.vector.x;
    localPoint.y = solverBody->position.vector.y;
    localPoint.z = solverBody->position.vector.z;
    localPoint.w = 1.0f;
    xglVectorMulMat(&localPoint, plane->toLocal, &localPoint);
    if (localPoint.y < 0.0f) {
        localPoint.y = 0.0f;
        if (localPoint.x == 0.0f && localPoint.z == 0.0f) {
            localPoint.x = 0.0001f;
        }
        xglVectorMulMat(&localPoint, plane->toWorld, &localPoint);
        solverBody->position.vector.x = localPoint.x;
        solverBody->position.vector.y = localPoint.y;
        solverBody->position.vector.z = localPoint.z;
    }
}

/* Pushes the body out of every plane of the collision set (its own plane entries), then of the global planes:
 * their count is word 1 and the entries start at word 84. */
void tiGlobalCollPushOutPlanes(TiGlobalCollSet *collisionSet, TiHrcDynamics *dynamicsNode, TiSolverState *solverBody) {
    TiGlobalCollPlane *plane;
    u32 planeIndex;

    if (collisionSet != 0) {
        plane = (TiGlobalCollPlane *) ((unsigned char *) collisionSet + collisionSet->planeEntriesOffset);
        planeIndex = 0;
        if (collisionSet->planeCount != 0) {
            do {
                tiGlobalCollPushOutPlane(plane, dynamicsNode, solverBody);
                plane++;
                planeIndex++;
            } while (planeIndex < collisionSet->planeCount);
        }
    }
    planeIndex = 0;
    if (TI_GLOBAL_COLL_STATE->planeCount != 0) {
        do {
            tiGlobalCollPushOutPlane(TI_GLOBAL_COLL_STATE->planes + planeIndex, dynamicsNode, solverBody);
            planeIndex++;
        } while (planeIndex < TI_GLOBAL_COLL_STATE->planeCount);
    }
}

/* Pushes the body out of one cylinder: its position is taken into the cylinder space with toLocal; inside the half
 * height and the radius, the horizontal distance is pulled back to the radius and the point is mapped back with
 * toWorld. */
void tiGlobalCollPushOutCylinder(TiGlobalCollCylinder *cylinder, void *unused1, TiSolverState *solverBody) {
    Vector4 localPoint;
    float radialDistance;

    localPoint.x = solverBody->position.vector.x;
    localPoint.y = solverBody->position.vector.y;
    localPoint.z = solverBody->position.vector.z;
    localPoint.w = 1.0f;
    xglVectorMulMat(&localPoint, cylinder->toLocal, &localPoint);
    if (__builtin_fabsf(localPoint.y) < cylinder->halfHeight) {
        radialDistance = localPoint.x;
        radialDistance = radialDistance * localPoint.x;
        radialDistance = radialDistance + localPoint.z * localPoint.z;
        radialDistance = __builtin_sqrtf(radialDistance);
        if (radialDistance < cylinder->radius) {
            if (radialDistance == 0.0f) {
                radialDistance = 0.0000001f;
            }
            radialDistance = 1.0f / radialDistance;
            localPoint.x = localPoint.x * radialDistance * cylinder->radius;
            localPoint.z = localPoint.z * radialDistance * cylinder->radius;
            xglVectorMulMat(&localPoint, cylinder->toWorld, &localPoint);
            solverBody->position.vector.x = localPoint.x;
            solverBody->position.vector.y = localPoint.y;
            solverBody->position.vector.z = localPoint.z;
        }
    }
}

/* Pushes the body out of every cylinder of the collision set (its own cylinder entries), then of the global
 * cylinders: their count is word 2 and the entries start at word 404. */
void tiGlobalCollPushOutCylinders(TiGlobalCollSet *collisionSet, TiHrcDynamics *dynamicsNode, TiSolverState *solverBody) {
    TiGlobalCollCylinder *cylinder;
    u32 cylinderIndex;

    if (collisionSet != 0) {
        cylinder =
            (TiGlobalCollCylinder *) ((unsigned char *) collisionSet + collisionSet->cylinderEntriesOffset);
        cylinderIndex = 0;
        if (collisionSet->cylinderCount != 0) {
            do {
                tiGlobalCollPushOutCylinder(cylinder, dynamicsNode, solverBody);
                cylinder++;
                cylinderIndex++;
            } while (cylinderIndex < collisionSet->cylinderCount);
        }
    }
    cylinderIndex = 0;
    if (TI_GLOBAL_COLL_STATE->cylinderCount != 0) {
        do {
            tiGlobalCollPushOutCylinder(TI_GLOBAL_COLL_STATE->records.cylinders + cylinderIndex, dynamicsNode, solverBody);
            cylinderIndex++;
        } while (cylinderIndex < TI_GLOBAL_COLL_STATE->cylinderCount);
    }
}

/* Solves one body against the shapes of the current collision set: the three solver passes take the handle, the
 * node and the body in turn. */
void tiGlobalCollSolveBody(TiHrcDynamics *dynamicsNode, TiSolverState *solverBody) {
    TiGlobalCollSet *collisionSet;

    collisionSet = tiGlobalCollGetHandle();
    if (dynamicsNode == 0) {
        assertFailed("pNode", "TiGlobalColl.euc.c", 197);
    }
    tiGlobalCollPushOutSpheres(collisionSet, dynamicsNode, solverBody);
    tiGlobalCollPushOutPlanes(collisionSet, dynamicsNode, solverBody);
    tiGlobalCollPushOutCylinders(collisionSet, dynamicsNode, solverBody);
}

/* Reads one sphere record from the sample stream: the radius, then the centre (four sampled words). */
void tiGlobalCollSampleSphere(void *unused0, int sampleMode, void *unused2, int sampleCursor,
                   TiGlobalCollSphere *sphere) {
    f32 sampledBlock[4];
    unsigned char *sampleParam;

    /* kept: the callback receives the stream cursor as an int word */
    sampleParam = (unsigned char *) sampleCursor;
    tiMotionReadAnimatedValues(sampledBlock, &sampleParam, sampleMode, 4);
    sphere->centre.x = sampledBlock[1];
    sphere->centre.y = sampledBlock[2];
    sphere->centre.z = sampledBlock[3];
    sphere->radius = sampledBlock[0];
}

/* Reads one transform record from the sample stream: the translate, then the rotations Z, Y and X; matrices[0]
 * receives the current matrix and matrices[1] its inverse. */
void tiGlobalCollSamplePlane(void *unused0, int sampleMode, void *unused2, int sampleCursor, Matrix4 *matrices) {
    f32 sampledBlock[8];
    unsigned char *sampleParam;

    /* kept: the callback receives the stream cursor as an int word */
    sampleParam = (unsigned char *) sampleCursor;
    tiMotionReadAnimatedValues(sampledBlock, &sampleParam, sampleMode, 6);
    xglCurSetTranslate(&sampledBlock[0]);
    xglCurMulRotateZ(sampledBlock[5]);
    xglCurMulRotateY(sampledBlock[4]);
    xglCurMulRotateX(sampledBlock[3]);
    xglCurMatrixGet(matrices[0]);
    xglMatrixInverse(matrices[1], matrices[0]);
}

/* Builds the cell's current matrix from the sampled translate, rotation and scale, then its inverse. */
void tiTransformCellBuild(void *unused0, int sampleMode, void *unused2, int sampleCursor, TiTransformCell *cell) {
    TiSampleBlock sampledBlock;
    TiVector3 scale;
    TiVector3 sample;
    unsigned char *sampleParam;

    /* kept: the callback receives the stream cursor as an int word */
    sampleParam = (unsigned char *) sampleCursor;
    tiMotionReadAnimatedValues(&sampledBlock.scaleX, &sampleParam, sampleMode, 9);
    xglCurSetTranslate(&sampledBlock.translate.x);
    xglCurMulRotateZ(sampledBlock.rotate.z);
    xglCurMulRotateY(sampledBlock.rotate.y);
    xglCurMulRotateX(sampledBlock.rotate.x);
    sample.x = sampledBlock.scaleX;
    sample.y = 1.0f;
    sample.z = sampledBlock.scaleZ;
    scale = sample;
    xglCurMulScaleXYZ(&scale.x);
    xglCurMatrixGet(cell->matrix);
    xglMatrixInverse(cell->inverse, cell->matrix);
    cell->unitWeight = 1.0f;
    cell->reservedZero = 0.0f;
    cell->blend = sampledBlock.blend;
}

/* Fills the global tables from the entries of the collision set: the three counts are reset, then kind 54 appends a
 * sphere, 55 a plane and 56 a transform cell, in entry order. */
void tiGlobalCollBuildTables(unsigned char *collisionSet, int sampleMode) {
    TiGlobalCollState *globalState;
    TiGlobalCollSphere *sphere;
    u32 entryIndex;
    u32 entryCount;
    u32 entryKind;
    int slotIndex;
    int *entryWordCursor;
    s32 *sphereCountWord;
    s32 *planeCountWord;
    s32 *cellCountWord;
    TiTransformCell *cellTable;
    Matrix4 *planeTable;

    TI_GLOBAL_COLL_STATE->sphereCount = 0;
    TI_GLOBAL_COLL_STATE->planeCount = 0;
    TI_GLOBAL_COLL_STATE->cylinderCount = 0;
    if (collisionSet != 0) {
        entryCount = *(int *) (collisionSet + 12);
        entryIndex = 0;
        if (entryCount != 0) {
            entryWordCursor = (int *) (collisionSet + 144);
            do {
                globalState = TI_GLOBAL_COLL_STATE;
                sphereCountWord = &globalState->sphereCount;
                entryKind = entryWordCursor[-32];
                /* kept: the comma expressions that set the counts and table pointers inside the call arguments; the
                 * statement forms are NOTSTRICT (argument order decides the emitted code). */
                switch (entryKind) {
                case 54:
                    slotIndex = *sphereCountWord;
                    entryKind = (u32) globalState->spheres;
                    sphere = (TiGlobalCollSphere *) (entryKind + (slotIndex << 5));
                    tiGlobalCollSampleSphere(collisionSet, sampleMode, (void *) slotIndex++,
                                  (int) (collisionSet + entryWordCursor[0]), (*sphereCountWord = slotIndex, sphere));
                    break;
                case 55:
                    tiGlobalCollSamplePlane(collisionSet, sampleMode, (void *) globalState->planeCount,
                                  (int) (collisionSet + entryWordCursor[0]),
                                  (planeCountWord = &globalState->planeCount, slotIndex = *planeCountWord, *planeCountWord = slotIndex + 1,
                                   (planeTable = (Matrix4 *) globalState->planes) + slotIndex * 2));
                    break;
                case 56:
                    tiTransformCellBuild(
                        collisionSet, sampleMode, (void *) globalState->cylinderCount, (int) (collisionSet + entryWordCursor[0]),
                        (cellCountWord = &globalState->cylinderCount, slotIndex = *cellCountWord, *cellCountWord = slotIndex + 1,
                         (cellTable = globalState->records.cells) + slotIndex));
                    break;
                }
                entryIndex++;
                entryWordCursor++;
            } while (entryIndex < *(int *) (collisionSet + 12));
        }
    }
}

/* Global collision state read by the asm of this TU: three entry counts at +0x00, +0x04 and +0x08, then the sphere,
 * the cylinder and the transform arrays that the asm walks. The layout is not modeled yet; it is zero at load. */
s32 gTiGlobalCollState[836] = { 0 };

/* Handle of the global collision set, read by tiGlobalCollGetHandle in src/main/TiDynamicsColl.c. */
TiGlobalCollSet *tiGlobalCollHandle = 0;
