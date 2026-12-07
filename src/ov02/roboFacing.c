/*
 * Battle TU 84: 0x00aad1c8..0x00aad248 (3 functions). Light and facing offset helpers of the E.S. battle (RoboBattleState, BattleActor).
 */
#include "common.h"
#include "main/xgl_matrix_stack.h"
#include "shared.h"
#include "ov02/robo.h"
#include "ov02/robo_map.h"
#include "ov02/battleFogLight.h"

typedef int s32;
typedef unsigned char u8;
void pxyModelRenderStateLoadLight(const void *lightSet);

/* Loads the current battle light set into the model render state. */
void pxyLoadCurrentLight(void) {
    XenoLight *currentLight;
    currentLight = lightBlockGet();
    pxyModelRenderStateLoadLight(currentLight);
}

/* Clears applyFacingOffset (the word at +0x1B4) of the E.S. battle state. */
void roboFacingOffsetClear(RoboBattleState *monsterRecord) {
    monsterRecord->applyFacingOffset.value = 0;
}

/* Stores the facing offset of the source E.S. actor toward the target actor's home position and sets the flag that applies it. */
void roboFacingOffsetSet(RoboBattleState *monsterRecord, BattleActor *sourceActor, BattleActor *targetActor) {
    Vector4 rotation;

    xglVectorLookRotation(&rotation, &sourceActor->homePosition, &targetActor->homePosition);
    monsterRecord->facingOffset = rotation.y - sourceActor->homeRotation.vector.y;
    monsterRecord->applyFacingOffset.value = 1;
}
