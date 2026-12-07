/*
 * Original TU 93: 0x00ab2f40..0x00ab3200 (8 functions)
 */
#include "common.h"
#include "shared.h"
#include "main/battle_shared.h"
#include "ov02/robo.h"
#include "ov02/robo_map.h"
#include "ov02/robo_battle.h"

typedef int s32;

typedef float f32;

typedef unsigned char u8;

void *roboCurrentBattleUnitGet(s32 battleSlot);
void battleMenuCommandRun(void *battleUnit, s32 unitSetting);
s32 vmArgGet(s32 thread, s32 argIndex);

/* VM native menuCtrl: runs the menu command (second argument) on the battle unit named by the first argument. */
s32 roboScriptNativeMenuCtrl(s32 thread) {
    BattleActor *battleUnit;
    s32 unitId;
    s32 valueToSet;

    unitId = vmArgGet(thread, 1);
    battleUnit = roboCurrentBattleUnitGet(unitId);
    valueToSet = vmArgGet(thread, 2);
    battleMenuCommandRun(battleUnit, valueToSet);
    return 1;
}

/* VM native tutorial: the current thread slot of gBattleRequest, or -1 when the slot is not saved. */
s32 roboScriptNativeTutorial(void) {
    if (!(gBattleRequest.battleFlags & BATTLE_REQUEST_SLOT_SAVED)) {
        return -1;
    }
    return gBattleRequest.enemySlot;
}

#include "main/battleHudWidgets.h"

void pointerRingSetActive(s32 newValue);

/* VM native showCursor: sets the message window origin from arguments 1 (x) and 2 (y) and turns the cursor on. */
s32 roboScriptNativeShowCursor(s32 thread) {
    PointerRingOrigin position;
    s32 x = vmArgGet(thread, 1);
    s32 y = vmArgGet(thread, 2);

    position.y = y;
    position.x = x;
    pointerRingSetOrigin(position);
    pointerRingSetActive(1);
    return 1;
}

/* VM native hideCursor: turns the cursor off. */
void roboScriptNativeHideCursor(void) {
    pointerRingSetActive(0);
}

void roboMapSetAngles(RoboBattleState *battleState, f32 rotationX, f32 rotationY);

/* VM native mapRotXY: sets the rotation of the battle map from two arguments given in hundredths of a degree. */
void roboScriptNativeMapRotXY(s32 thread) {
    f32 yawArg;
    f32 pitchArg;
    float unitsPerDegree;
    RoboBattleState *battleState;

    yawArg = vmArgGet(thread, 1);
    pitchArg = vmArgGet(thread, 2);
    unitsPerDegree = 100.0f;
    battleState = roboBattleStateBlockGet();
    roboMapSetAngles(battleState, ((yawArg / unitsPerDegree) / 180.0f) * PI_F, ((pitchArg / 100.0f) / 180.0f) * PI_F);
}

void roboSpecialFlagsSet();

/* VM native specialFlag: writes the first argument into the special flag word of the battle (no unit is selected). */
void roboScriptNativeSpecialFlag(s32 thread) {
    s32 specialFlags;

    specialFlags = vmArgGet(thread, 1);
    roboSpecialFlagsSet(specialFlags);
}

s32 roboActorIsManual();

/* VM native isManual: 1 when the unit named by the first argument is under manual control (or the leader), else 0. */
s32 roboScriptNativeIsManual(s32 thread) {
    s32 unitId;
    BattleActor *battleUnit;

    unitId = vmArgGet(thread, 1);
    battleUnit = roboCurrentBattleUnitGet(unitId);
    return roboActorIsManual(battleUnit) != 0;
}

/* VM native setAlpha: sets the opacity (current and target) of the unit named by the first argument from a percent
 * (second argument). */
s32 roboScriptNativeSetAlpha(s32 thread) {
    f32 alpha;
    s32 unitId;
    s32 percent;
    BattleActor *actor;

    unitId = vmArgGet(thread, 1);
    percent = vmArgGet(thread, 2);
    actor = roboCurrentBattleUnitGet(unitId);
    if (battleActorHasUnitHandle(actor) != 0) {
        alpha = percent / 100.0f;
        actor->targetAlpha = alpha;
        actor->alpha = alpha;
    }
    return 1;
}
