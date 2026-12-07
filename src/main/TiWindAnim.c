#include "common.h"
#include "shared.h"

void assertFailed(const char *message, const char *file, int line);
void tiWindDirSetEnabled(u32 windSlot, int enabled);
void tiWindDirSetDirection(u32 windSlot, float x, float y, float z);
void tiWindDirSetPosition(u32 windSlot, const float *position);
void tiWindDirSetSpeed(u32 windSlot, float speed);
void tiWindDirSetRange(u32 windSlot, float phaseMin, float phaseMax);
void tiWindDirSetRadius(u32 windSlot, float radius, int global);
void tiWindPointSetEnabled(u32 windSlot, int enabled);
void tiWindPointSetPosition(u32 windSlot, const float *position);
void tiWindPointSetSpeed(u32 windSlot, float speed);
void tiWindPointSetRange(u32 windSlot, float phaseMin, float phaseMax);
void tiWindPointSetRadius(u32 windSlot, float radius, int global);

#include "main/TiGlobalColl.h"
#include "main/TiMotionSolver.h"

TiGlobalCollSet *tiGlobalCollGetHandle(void);
void xglCurMulRotateX(float angle);
void xglCurMulRotateY(float angle);
void xglCurApplyVector(Vector4 *destination, const Vector4 *vector);
void xglCurSetRotateZ(f32 angle);
void xacReadWindDirCurves(f32 *windFields, u8 **ppJointHeader, f32 curveParam);
void xacReadWindPointCurves(f32 *windFields, u8 **ppJointHeader, f32 curveParam);
extern const char tiWindAnimHeaderAssertText[];
extern const char tiWindAnimSourceFile[];
extern const DoublewordAlignedVector4 tiWindAnimDefaultDirVector;

/* The 12 floats that xacReadWindDirCurves and xacReadWindPointCurves fill from a wind header. */
enum WindAnimField {
    WIND_ANIM_ENABLED = 0,
    WIND_ANIM_POSITION = 1,   /* 1..3: x, y, z */
    WIND_ANIM_ROTATE_X = 4,
    WIND_ANIM_ROTATE_Y = 5,
    WIND_ANIM_ROTATE_Z = 6,
    WIND_ANIM_SPEED = 7,
    WIND_ANIM_UPPER = 8,
    WIND_ANIM_LOWER = 9,
    WIND_ANIM_GLOBAL = 10,    /* nonzero: no falloff with distance */
    WIND_ANIM_RADIUS = 11,
    WIND_ANIM_FIELD_COUNT = 12
};

/* Directional and point slots per collision set. */
#define WIND_ANIM_SLOT_COUNT 4
/* The radius mode argument of tiWindDirSetRadius and tiWindPointSetRadius: nonzero is global (no falloff). */
#define WIND_RADIUS_GLOBAL 1
#define WIND_RADIUS_FALLOFF 0

void tiWindAnimApplyDir(u32 windSlot, u8 *windHeader, f32 time);
void tiWindAnimApplyPoint(u32 windSlot, u8 *windHeader, f32 time);
/* .rodata: the wind direction the wind curves start from. */
const DoublewordAlignedVector4 gTiWindDefaultDirection = { 0.0f, 0.0f, 1.0f, 1.0f };

/* Reads the directional wind curves of one header at time, then sets the slot's enable, position, direction (the header
   rotations applied to the unit Z vector), speed, range and radius. */
void tiWindAnimApplyDir(u32 windSlot, u8 *windHeader, f32 time)
{
    DoublewordAlignedVector4 windDirection = gTiWindDefaultDirection;
    f32 windFields[WIND_ANIM_FIELD_COUNT];

    if (windHeader == 0) {
        assertFailed("pHeader", "TiWindAnim.euc.c", 16);
    }
    xacReadWindDirCurves(windFields, &windHeader, time);
    if (windFields[WIND_ANIM_ENABLED] == 0.0f) {
        tiWindDirSetEnabled(windSlot, 0);
        return;
    }
    tiWindDirSetEnabled(windSlot, 1);
    tiWindDirSetPosition(windSlot, &windFields[WIND_ANIM_POSITION]);
    xglCurSetRotateZ(windFields[WIND_ANIM_ROTATE_Z]);
    xglCurMulRotateY(windFields[WIND_ANIM_ROTATE_Y]);
    xglCurMulRotateX(windFields[WIND_ANIM_ROTATE_X]);
    xglCurApplyVector(&windDirection, &windDirection);
    tiWindDirSetDirection(windSlot, windDirection.x, windDirection.y, windDirection.z);
    tiWindDirSetSpeed(windSlot, windFields[WIND_ANIM_SPEED]);
    tiWindDirSetRange(windSlot, windFields[WIND_ANIM_UPPER], windFields[WIND_ANIM_LOWER]);
    if (windFields[WIND_ANIM_GLOBAL] != 0.0f) {
        tiWindDirSetRadius(windSlot, 0.0f, WIND_RADIUS_GLOBAL);
    } else {
        tiWindDirSetRadius(windSlot, windFields[WIND_ANIM_RADIUS], WIND_RADIUS_FALLOFF);
    }
}

/* Reads the point wind curves of one header at time, then sets the slot's enable, position, speed, range and radius. */
void tiWindAnimApplyPoint(u32 windSlot, u8 *windHeader, f32 time)
{
    f32 windFields[WIND_ANIM_FIELD_COUNT];

    if (windHeader == 0) {
        assertFailed("pHeader", "TiWindAnim.euc.c", 50);
    }
    xacReadWindPointCurves(windFields, &windHeader, time);
    if (windFields[WIND_ANIM_ENABLED] == 0.0f) {
        tiWindPointSetEnabled(windSlot, 0);
        return;
    }
    tiWindPointSetEnabled(windSlot, 1);
    tiWindPointSetPosition(windSlot, &windFields[WIND_ANIM_POSITION]);
    tiWindPointSetSpeed(windSlot, windFields[WIND_ANIM_SPEED]);
    tiWindPointSetRange(windSlot, windFields[WIND_ANIM_UPPER], windFields[WIND_ANIM_LOWER]);
    if (windFields[WIND_ANIM_GLOBAL] != 0.0f) {
        tiWindPointSetRadius(windSlot, 0.0f, WIND_RADIUS_GLOBAL);
    } else {
        tiWindPointSetRadius(windSlot, windFields[WIND_ANIM_RADIUS], WIND_RADIUS_FALLOFF);
    }
}

/* Applies every directional and point wind slot of the global collision set. The offsets are bytes from the handle,
   so the entries are reached through a byte base. */
void tiWindAnimUpdate(f32 time)
{
    TiGlobalCollSet *collisionSet;
    int windSlot;

    collisionSet = tiGlobalCollGetHandle();
    if (collisionSet != 0) {
        for (windSlot = 0; windSlot < WIND_ANIM_SLOT_COUNT; windSlot++) {
            tiWindAnimApplyDir(windSlot, (u8 *)collisionSet + collisionSet->windDirOffsets[windSlot], time);
        }
        for (windSlot = 0; windSlot < WIND_ANIM_SLOT_COUNT; windSlot++) {
            tiWindAnimApplyPoint(windSlot, (u8 *)collisionSet + collisionSet->windPointOffsets[windSlot], time);
        }
    }
}

/* .rodata: the unit vector the asm function tiWindDirReadAndApply reads. */
const AlignedVector4 gTiWindUnitZVector = { 0.0f, 0.0f, 1.0f, 1.0f };

/* Wind-curve layout read by tiMotionReadAnimatedValues (tu338): a point reads nine values, a direction reads twelve. */
enum WindCurveField {
    WIND_CURVE_ENABLED = 0,
    WIND_CURVE_SPEED = 1,
    WIND_CURVE_UPPER = 2,
    WIND_CURVE_LOWER = 3,
    WIND_CURVE_GLOBAL = 4,
    WIND_CURVE_RADIUS = 5,
    WIND_CURVE_POSITION = 6, /* 6..8: x, y, z */
    WIND_CURVE_ROTATE_X = 9,
    WIND_CURVE_ROTATE_Y = 10,
    WIND_CURVE_ROTATE_Z = 11,
    WIND_CURVE_POINT_COUNT = 9,
    WIND_CURVE_DIR_COUNT = 12
};

/* Leaf reader in main/tu338: fills count floats from the cursor at *ppCursor; the third argument is a word offset. */

/* Directional wind reader for entry kind WIND_ENTRY_DIR: reads the twelve curve values and sets the direction slot. */
void tiWindDirReadAndApply(TiGlobalCollSet *collisionSet, int time, u32 windSlot, u8 *windHeader) {
    AlignedVector4 windDirection = gTiWindUnitZVector;
    f32 windFields[WIND_CURVE_DIR_COUNT];

    tiMotionReadAnimatedValues(windFields, &windHeader, time, WIND_CURVE_DIR_COUNT);
    if (windFields[WIND_CURVE_ENABLED] != 0.0f) {
        tiWindDirSetEnabled(windSlot, 1);
    } else {
        tiWindDirSetEnabled(windSlot, 0);
    }
    tiWindDirSetPosition(windSlot, &windFields[WIND_CURVE_POSITION]);
    xglCurSetRotateZ(windFields[WIND_CURVE_ROTATE_Z]);
    xglCurMulRotateY(windFields[WIND_CURVE_ROTATE_Y]);
    xglCurMulRotateX(windFields[WIND_CURVE_ROTATE_X]);
    xglCurApplyVector(&windDirection, &windDirection);
    tiWindDirSetDirection(windSlot, windDirection.x, windDirection.y, windDirection.z);
    tiWindDirSetSpeed(windSlot, windFields[WIND_CURVE_SPEED]);
    tiWindDirSetRange(windSlot, windFields[WIND_CURVE_UPPER], windFields[WIND_CURVE_LOWER]);
    if (windFields[WIND_CURVE_GLOBAL] != 0.0f) {
        tiWindDirSetRadius(windSlot, 0.0f, WIND_RADIUS_GLOBAL);
    } else {
        tiWindDirSetRadius(windSlot, windFields[WIND_CURVE_RADIUS], WIND_RADIUS_FALLOFF);
    }
}

/* Point wind reader for entry kind WIND_ENTRY_POINT: reads the nine curve values and sets the point slot. */
void tiWindPointReadAndApply(TiGlobalCollSet *collisionSet, int time, u32 windSlot, u8 *windHeader) {
    f32 windFields[WIND_CURVE_POINT_COUNT];

    tiMotionReadAnimatedValues(windFields, &windHeader, time, WIND_CURVE_POINT_COUNT);
    if (windFields[WIND_CURVE_ENABLED] == 0.0f) {
        tiWindPointSetEnabled(windSlot, 0);
        return;
    }
    tiWindPointSetEnabled(windSlot, 1);
    tiWindPointSetPosition(windSlot, &windFields[WIND_CURVE_POSITION]);
    tiWindPointSetSpeed(windSlot, windFields[WIND_CURVE_SPEED]);
    tiWindPointSetRange(windSlot, windFields[WIND_CURVE_UPPER], windFields[WIND_CURVE_LOWER]);
    if (windFields[WIND_CURVE_GLOBAL] != 0.0f) {
        tiWindPointSetRadius(windSlot, 0.0f, WIND_RADIUS_GLOBAL);
    } else {
        tiWindPointSetRadius(windSlot, windFields[WIND_CURVE_RADIUS], WIND_RADIUS_FALLOFF);
    }
}

/* Entry table of a global collision set: the count at +0x0c, eight kind words at +0x10 and eight entry offsets at +0x30. */
enum WindEntryKind {
    WIND_ENTRY_DIR = 51,
    WIND_ENTRY_POINT = 52
};

typedef struct TiWindSetEntries {
    u32 unk_00[3];
    u32 windEntryCount;
    u32 kinds[8];
    int windEntryOffsets[8];
} TiWindSetEntries;

void tiWindDisableAll(void);

/* Disables every wind slot, then walks the set's entry table: kind WIND_ENTRY_DIR entries feed tiWindDirReadAndApply and
   WIND_ENTRY_POINT entries feed tiWindPointReadAndApply, stopping once four slots of either kind are filled. */
void tiWindApplySetEntries(TiGlobalCollSet *collisionSet, int time) {
    TiWindSetEntries *windEntries;
    u32 windEntryIndex;
    int dirSlot;
    int pointSlot;

    tiWindDisableAll();
    dirSlot = 0;
    pointSlot = 0;
    if (collisionSet != 0) {
        windEntries = (TiWindSetEntries *) collisionSet;
        for (windEntryIndex = 0; windEntryIndex < windEntries->windEntryCount; windEntryIndex++) {
            switch (windEntries->kinds[windEntryIndex]) {
            case WIND_ENTRY_DIR:
                tiWindDirReadAndApply(collisionSet, time, dirSlot,
                              (u8 *) collisionSet + windEntries->windEntryOffsets[windEntryIndex]);
                dirSlot++;
                break;
            case WIND_ENTRY_POINT:
                tiWindPointReadAndApply(collisionSet, time, pointSlot,
                              (u8 *) collisionSet + windEntries->windEntryOffsets[windEntryIndex]);
                pointSlot++;
                break;
            }
            if (dirSlot >= WIND_ANIM_SLOT_COUNT || pointSlot >= WIND_ANIM_SLOT_COUNT) {
                break;
            }
        }
    }
}
