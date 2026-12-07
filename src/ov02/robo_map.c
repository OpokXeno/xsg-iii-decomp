/*
 * Battle TU 83: 0x00aace98..0x00aad1c8 (9 functions). The battle map record: its model, light directions, field type and transform.
 */
#include "common.h"
#include "quadword.h"
#include "main/xgl_camera.h"
#include "main/xc_decode.h"
#include "main/assert_fail.h"
#include "ov02/robo_map.h"
#include "ov02/robo_battle.h"
#include "ov02/battle_sound_slots.h"
#include "ov02/battleMapRecord.h"
#include "ov02/robo_res.h"
#include "ov02/sound_effect.h"
#include "main/xeno_actor_motion.h"
#include "main/runtime.h"

typedef int s32;
typedef float f32;
typedef unsigned int u32;
typedef unsigned char u8;

void roboMapSpawnModel(RoboBattleState *mapRecord);

/* Clears the battle map record, stores the map model name, sets position and rotation to the zero vector (default
 * spring offset) and spawns the map model. */
void roboMapInit(RoboBattleState *mapRecord, const char *modelName) {

    memset(mapRecord, 0, sizeof(RoboBattleState));
    mapRecord->modelName = modelName;
    QuadwordCopy(&mapRecord->position, &gDefaultSpringOffset);
    QuadwordCopy(&mapRecord->rotation, &gDefaultSpringOffset);
    roboMapSpawnModel(mapRecord);
}

/* Stores the field type of the map record (the value of the native mapFieldType). */
void roboMapSetFieldType(RoboBattleState *actor, s32 battleMode) {
    actor->battleMode = battleMode;
}

/* Copies a 16-byte position into the map record (+0x10). */
void roboMapSetPosition(RoboBattleState *actor, const Vector4 *srcVector) {
    QuadwordCopy(&actor->position, srcVector);
}

/* Sets the yaw of the map record. */
void roboMapSetYaw(RoboBattleState *actor, f32 rotationY) {
    actor->rotation.y = rotationY;
}

/* Sets the pitch and the yaw of the map record (the native mapAngle). */
void roboMapSetAngles(RoboBattleState *actor, f32 rotationX, f32 rotationY) {
    actor->rotation.x = rotationX;
    actor->rotation.y = rotationY;
}

/* True when the field type (1 or 2) of the battle's own map record makes every unit fly. It reads the current state
 * block itself, not the one passed in (every call site passes one). Tried: the plain
 * `return (u32)(mapRecord->battleMode - 1) < 2;` is 4 words, the original is 10 (it calls roboBattleStateBlockGet). */
s32 roboMapIsAirField(RoboBattleState *unused) {
    return (roboBattleStateBlockGet()->battleMode - 1) < 2U;
}

/* Not declared in main/xc_decode.h: the definition's envelope parameter type (XcBlockEnvelope) is private to xc_decode.c,
 * and each caller reads the payload through its own view (XcPayloadLinks here; PayloadBlock, XcPayloadSections and others
 * elsewhere), so the pointee types differ between TUs. */
int xcLocatePayload(XcPayloadLinks **payload, u8 *source);
void xglLightSetDefaults(XenoLight *light);
void cfeDirectionFromAngles(float *direction, const float *angles);

/* Spawns the map's model (the engine calls it a monster), attaches the sections of its model payload to the actor and sets up the four light
 * directions of the record's light set (angles in radians). */
void roboMapSpawnModel(RoboBattleState *mapRecord) {
    XenoLight *light = &mapRecord->light;
    XenoActor *actor;
    XcPayloadLinks *modelPayload;
    XcPayloadLinks *links;
    void *fourthSection;

    mapRecord->monster = battleMapRecordCreate((void *) mapRecord->modelName);
    actor = mapRecord->monster->actor;
    xglLightSetDefaults(light);
    /* The dispModel handle is the record's address in this engine, reused as a pointer here. */
    if (xcLocatePayload(&modelPayload, (u8 *)RgDispModelFindByName(mapRecord->modelName)) == 0) {
        assertFailed("bSuccess", "robo_map.euc.c", 127);
    }
    /* The local copy: reading `payload` directly was compiled and is 112 words instead of 114. */
    links = modelPayload;
    actor->rsrc[XAct_Rsrc_MDL] = links->firstPresent != 0 ? (u8 *)links + links->firstOffset : 0;
    actor->rsrc[XAct_Rsrc_TEX] = links->secondPresent != 0 ? (u8 *)links + links->secondOffset : 0;
    fourthSection = links->fourthPresent != 0 ? (u8 *)links + links->fourthOffset : 0;
    if (fourthSection != 0) {
        seLoadEventBank(fourthSection);
    }
    actor->shadowKind = 0;
    actor->unmodeled_0a0 = 0.4f;
    XenoActorRebuildBuffers(actor);

    light->directions[0][1] = 1.57079637f;
    light->directions[0][0] = -1.30899692f;
    light->directions[0][3] = 1.0f;
    cfeDirectionFromAngles(light->directions[0], light->directions[0]);

    light->directions[1][0] = -0.785398185f;
    light->directions[1][1] = 4.71238899f;
    light->directions[1][3] = 1.0f;
    cfeDirectionFromAngles(light->directions[1], light->directions[1]);

    light->directions[2][0] = -0.785398185f;
    light->directions[2][1] = 0.0f;
    light->directions[2][3] = 1.0f;
    cfeDirectionFromAngles(light->directions[2], light->directions[2]);

    light->fourthDirection[0] = -1.30899692f;
    light->fourthDirection[1] = 0.34906587f;
    light->fourthDirection[3] = 1.0f;
    cfeDirectionFromAngles(light->fourthDirection, light->fourthDirection);

    battleMapShowActor(mapRecord->monster);
}

/* Stops the battle sound, releases the record's monster and clears the record. */
void roboMapDestroy(RoboBattleState *mapRecord) {
    BattleMapRecord *releasedMonster;

    soundSlotStopEvent();
    releasedMonster = mapRecord->monster;
    if (releasedMonster != 0) {
        battleMapRelease(releasedMonster);
    }
    memset(mapRecord, 0, sizeof(RoboBattleState));
}

/* Copies x, y and z, leaving the destination w. With the three assignments written out in roboMapApplyTransform it differs by
 * 14 words (21 words instead of 22). */
static inline void vectorSetXYZ(DoublewordAlignedVector4 *dstVector, const Vector4 *srcVector) {
    dstVector->x = srcVector->x;
    dstVector->y = srcVector->y;
    dstVector->z = srcVector->z;
}

/* Copies the record's position and rotation to its monster actor; the y rotation drops the facing offset when it is set. */
void roboMapApplyTransform(RoboBattleState *mapRecord) {
    XenoActor *actor;

    if (mapRecord->monster != 0) {
        actor = mapRecord->monster->actor;
        vectorSetXYZ(&actor->position, &mapRecord->position);
        actor->rotation.x = mapRecord->rotation.x;
        actor->rotation.y = mapRecord->rotation.y;
        if (mapRecord->applyFacingOffset.value != 0) {
            actor->rotation.y -= mapRecord->facingOffset;
        }
    }
}
