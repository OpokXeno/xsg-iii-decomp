/*
 * Original TU 94: 0x00ab3200..0x00ab4ab8 (29 functions)
 */
#include "common.h"
#include "ov02/robo.h"
#include "ov02/battle_data_records.h"
#include "ov02/battle_inventory.h"
#include "ov02/battle_stat_flags.h"
#include "ov02/command_usable.h"
#include "main/assert_fail.h"
#include "ov02/kmisc.h"
#include "ov02/robo_battle.h"
#include "ov02/robo_cmd.h"
#include "main/find_native_method.h"

typedef int s32;

typedef unsigned char u8;

typedef float f32;

typedef unsigned int u32;

typedef short s16;

/* The hp percent scale: hp * 100 / maxHp (the hit threshold uses 100 - percent as the rest). */
#define ROBO_HP_PERCENT_FULL 0x64

typedef struct RoboThinkTable {
    f32 keys[8];
    s32 targetModes[5];     /* the target modes of rolls 0 to 4; roll 9 is the last of targetModesTail: one table of ten, */
    s32 targetModesTail[5]; /* indexed by the rolls 0 to 9 (declared as two arrays, kept for the codegen) */
} RoboThinkTable;

typedef struct RoboThinkRow {
    s32 unk_00[3];
    RoboThinkTable thinkTable;
} RoboThinkRow;

s32 roboAttackSeqKindGet();
s32 roboScriptNativeNoOp();
s32 roboScriptNativeSetUnitIndex();
s32 roboScriptNativeAddPoints();
s32 roboScriptNativeStopWait();
s32 roboScriptNativeFindByKey();
s32 roboMethodSearchTarget();
s32 roboScriptNativeCanStartMode();
s32 roboScriptNativeModeActive();
s32 roboScriptFirstLivingPartyIndex();
s32 roboScriptNativeShowCursor();
s32 roboVmObjectSetValue();
s32 roboVmObjectReset();
s32 roboVmUnitStoreResult();
s32 roboScriptNativeEventEndWait();
s32 roboVmDispatchFourArgs();
s32 roboVmDispatchKeyed();
s32 roboScriptNativeFaceCutInsWait();
s32 roboVmUnitGetValue();
s32 roboVmUnitAddFlags();
s32 roboVmStartEntry();
s32 roboVmMessageWindowStart();
s32 roboWaitMessageWindowEnabled();
s32 roboVmMessageWindowStop();
s32 roboScriptNativeMenuCtrl();
s32 roboScriptNativeTutorial();
s32 roboScriptNativeHideCursor();
s32 roboScriptNativeMapRotXY();
s32 roboScriptNativeSpecialFlag();
s32 roboScriptNativeIsManual();
s32 roboScriptNativeSetAlpha();
int sbNativeOwnerAdd(const char *name, SbNativeMethod *methods);
extern SbNativeMethod gRoboNativeMethods[];

const char gRoboMethodNameDamageKind[16] = "damageKind";

const char gRoboMethodNameSetAlpha[16] = "setAlpha";

const char gRoboMethodNameIsManual[16] = "isManual";

const char gRoboMethodNameSpecialFlag[16] = "specialFlag";

const char gRoboMethodNameMapRotXY[16] = "mapRotXY";

const char gRoboMethodNameHideCursor[16] = "hideCursor";

const char gRoboMethodNameShowCursor[16] = "showCursor";

const char gRoboMethodNameTutorial[16] = "tutorial";

const char gRoboMethodNameMenuCtrl[16] = "menuCtrl";

const char gRoboMethodNameCheckLeader[16] = "checkLeader";

const char gRoboMethodNameMsgClose[16] = "msgClose";

const char gRoboMethodNameMsgWait[8] = "msgWait";

const char gRoboMethodNameMsgOpen[8] = "msgOpen";

const char gRoboMethodNameDispSkillName[16] = "dispSkillName";

const char gRoboMethodNameFlagOn[8] = "flagOn";

const char gRoboMethodNameCheckSpecial[16] = "checkSpecial";

const char gRoboMethodNameCheckAnima[16] = "checkAnima";

const char gRoboMethodNameGetInstance[16] = "getInstance";

const char gRoboMethodNameSearch[8] = "search";

const char gRoboMethodNameSearchBIC[16] = "searchBIC";

const char gRoboMethodNameKaoWait[8] = "kaoWait";

const char gRoboMethodNameKaoOpen2[16] = "kaoOpen2";

const char gRoboMethodNameKaoOpen[8] = "kaoOpen";

const char gRoboMethodNameEventEnd[16] = "eventEnd";

const char gRoboMethodNameEventStart[16] = "eventStart";

const char gRoboMethodNameAddAnimaPoint[16] = "addAnimaPoint";

const char gRoboMethodNameSetTargetBIC[16] = "setTargetBIC";

const char gRoboMethodNameSetTarget[16] = "setTarget";

const char gRoboMethodNameDispTecList[16] = "dispTecList";

const char gRoboMethodNameTerminateCmd[16] = "terminateCmd";

const char gRoboMethodNameAddCmd[8] = "addCmd";

/* The script native damageKind (an empty stub that only calls roboAttackSeqKindGet). */
void roboScriptNativeDamageKind(void) {
    roboAttackSeqKindGet();
}

/* Registers the robo native owner. */
void sbRegisterNativeOwner(void) {
    sbNativeOwnerAdd("robo", gRoboNativeMethods);
}

const char gRoboConsoleColorOn[16] = "\x1b" "[1;37m\x1b" "[42m";

const char gRoboLineFormat[8] = "%s\n";

const char gRoboConsoleColorOff[16] = "\x1b" "[40m\x1b" "[m";

const s32 gRoboStateClassA[10] = { 0, 0, 0, 0, 0, 0, 0, 2, 2, 2 };

const s32 gRoboStateClassB[10] = { 0, 0, 2, 2, 2, 1, 1, 2, 2, 2 };

const RoboThinkRow gRoboThinkWeightRows[4] = {
    { { 1, 1, 20 }, { { 0.0f, 0.0f, 30.0f, 20.0f, 60.0f, 60.0f, 100.0f, 100.0f }, { 3, 3, 3, 3, 3 }, { 1, 1, 4, 2, 2 } } },
    { { 1, 0, 0 }, { { 0.0f, 0.0f, 30.0f, 0.0f, 60.0f, 40.0f, 100.0f, 80.0f }, { 3, 3, 3, 3, 3 }, { 3, 3, 3, 2, 2 } } },
    { { 0, 1, 60 }, { { 0.0f, 0.0f, 30.0f, 30.0f, 60.0f, 75.0f, 100.0f, 100.0f }, { 3, 3, 3, 3, 4 }, { 4, 4, 2, 2, 2 } } },
    { { 1, 1, 0 }, { { 0.0f, 0.0f, 30.0f, 20.0f, 60.0f, 75.0f, 100.0f, 100.0f }, { 2, 2, 2, 2, 2 }, { 2, 2, 2, 2, 2 } } },
};

const s32 gRoboStatIds[6] = { 8, 16, 32, 64, 128, 256 };

const s32 gRoboOwnedStatIdsC[4] = { 21, 22, 23, 24 };

const s32 gRoboOwnedStatIdsD[4] = { 22, 24, 21, 23 };

const s32 gRoboOwnedStatIdsA[2] = { 23, 24 };

const s32 gRoboOwnedStatIdsB[2] = { 24, 23 };

const s32 gRoboOwnedStatIdsE[2] = { 25, 0 };

const char gRoboDebugVarNameRobo[8] = "pRobo";

const char gRoboThinkSourceFile[24] = "robo_think.euc.c";

const char gRoboDebugVarNameThinkData[16] = "pThinkData";

/* JP: pThinkData取得に失敗 %s
 * EN: Failed to get pThinkData %s */
const char gRoboDebugFailThinkData[24] = "pThinkData\xbc" "\xe8" "\xc6" "\xc0" "\xa4" "\xcb" "\xbc" "\xba" "\xc7" "\xd4" " %s";

const char gRoboThinkDataFormat[16] = "thinkData:0x%X";

const char gRoboAssertCmdNotEmpty[24] = "!RoboCmdIsEmpty(pRobo)";

/* JP: BIC:%s 何も出来ないのはおかしいぞ
 * EN: BIC:%s Nothing can be done here, that is odd */
const char gRoboBicNoActionMessage[40] = "BIC:%s \xb2" "\xbf" "\xa4" "\xe2" "\xbd" "\xd0" "\xcd" "\xe8" "\xa4" "\xca" "\xa4" "\xa4" "\xa4" "\xce" "\xa4" "\xcf" "\xa4" "\xaa" "\xa4" "\xab" "\xa4" "\xb7" "\xa4" "\xa4" "\xa4" "\xbe" "";

const char gRoboAssertListCount[24] = "nCount < nListSize";

/* JP: アニマを使うまでもない target:%d my:%d diff:%d
 * EN: Not worth using anima: target:%d my:%d diff:%d */
const char gRoboAnimaSkipMessage[48] = "\xa5" "\xa2" "\xa5" "\xcb" "\xa5" "\xde" "\xa4" "\xf2" "\xbb" "\xc8" "\xa4" "\xa6" "\xa4" "\xde" "\xa4" "\xc7" "\xa4" "\xe2" "\xa4" "\xca" "\xa4" "\xa4" " target:%d my:%d diff:%d";

const char gRoboCmdDebugFormat[32] = "cmd:%d %s cost:%d/%d rnd:%d";

const s32 gRoboAttackPercentTable[12] = { 50, 80, 100, 80, 100, 0, 60, 95, 100, 85, 100, 0 };

const char gRoboAssertAttackPerCount[32] = "nFlag < NUM_OF(s_aAttackPer)";

const char gRoboTargetDebugFormat[24] = "%s t[%d] %d,%d,%d";

#include "main/ee_stdarg.h"

int printf(const char *format, ...);
int vsprintf(char *output, const char *format, va_list formatArgs);

/* Debug log with a source position (file, line, format, ...): formats the message and prints it between the
 * colour-on and colour-off escapes. The source position is not printed. */
void roboDebugLog(const char *file, s32 line, const char *format, ...) {
    va_list formatArgs;
    char formattedText[0x100];

    va_start(formatArgs, format);
    vsprintf(formattedText, format, formatArgs);
    printf(gRoboConsoleColorOn);
    printf(gRoboLineFormat, formattedText);
    va_end(formatArgs);
    printf(gRoboConsoleColorOff);
}


void roboDebugLog(const char *file, s32 line, const char *format, ...);
u32 xglSRand();
void roboThinkPartyHeal(BattleActor *roboActor, s32 targetId, s32 actionMode);
void roboThinkAnimaOrSpecial(BattleActor *roboActor, s32 chance);
void roboStartModeAction(s32 actorId, s32 actionMode);
s32 roboLevelDeltaChance(BattleActor *roboActor);
void roboSelectTargetByMode(s32 roboActor, u32 targetMode);
void roboThinkHealMostEndangered(BattleActor *roboActor, s32 restartFlag, const ScalarKey *keys, s32 keyCount);
void roboThinkCureStatus(BattleActor *roboActor, s32 chancePercent);

/* Think step of one actor: rolls 0 to 9 and picks a state id, from the class A/B tables when the actor is an enemy (the
 * entry of battleEnemyFlagsGet decides the action mode), else from its weight row, then starts the status and mode actions. */
void roboThinkActor(BattleActor *roboActor) {
    unsigned short roll;
    s16 *shortEntry;
    s16 thinkDataValue;
    s32 actionMode;
    const RoboThinkRow *row;
    const RoboThinkTable *weightTable;
    s32 stateId;

    roll = xglSRand() % 10U;
    if (roboActor == 0) {
        assertFailed(gRoboDebugVarNameRobo, gRoboThinkSourceFile, 201);
    }
    if (roboCurrentIsEnemy(roboActor) != 0) {
        shortEntry = battleEnemyFlagsGet(roboActor->battleKey);
        if (shortEntry == 0) {
            assertFailedWithFormat(gRoboDebugVarNameThinkData, gRoboThinkSourceFile, 211, gRoboDebugFailThinkData,
                          roboActor->name);
        }
        thinkDataValue = *shortEntry;
        roboDebugLog(gRoboThinkSourceFile, 214, gRoboThinkDataFormat, thinkDataValue);
        actionMode = ((thinkDataValue & 0xf) == 1);
        if ((thinkDataValue & 0xf0) == 0) {
            stateId = gRoboStateClassA[roll];
        } else {
            stateId = gRoboStateClassB[roll];
        }
        roboSelectTargetByMode(roboActor, stateId);
        roboThinkAnimaOrSpecial(roboActor, 50);
        roboStartModeAction(roboActor, actionMode);
    } else {
        row = &gRoboThinkWeightRows[ROBO_ACTOR_STATS(roboActor)->unk_8E];
        weightTable = &row->thinkTable;
        roboSelectTargetByMode(roboActor, weightTable->targetModes[roll]);
        roboThinkPartyHeal(roboActor, (s32) weightTable, 4);
        roboThinkHealMostEndangered(roboActor, row->unk_00[1], weightTable, 4);
        roboThinkCureStatus(roboActor, row->unk_00[2]);
        roboThinkAnimaOrSpecial(roboActor, roboLevelDeltaChance(roboActor));
        roboStartModeAction(roboActor, 2);
    }
    if (queueIsEmpty(roboActor) != 0) {
        assertFailedWithFormat(gRoboAssertCmdNotEmpty, gRoboThinkSourceFile, 261, gRoboBicNoActionMessage,
                      roboActor->name);
    }
}

/* Does nothing: the body of an empty native (it is never listed in the native table). */
void roboNoOp(void) {

}

/* Collects the slots of roboGetSideRange's side range whose unit has a battle handle into targets, up to capacity;
 * an overflow reports the assertion "nCount < nListSize" at line 299 and still stores the slot. Returns the count. */
void roboGetSideRange(BattleActor *actor, s32 sameSide, s32 *sideFirstSlot, s32 *sideEndSlot);

s32 roboCollectSideTargets(BattleActor *roboActor, s32 sameSide, s32 *targets, s32 capacity) {
    s32 sideFirstSlot;
    s32 sideEndSlot;
    s32 battleSlot;
    s32 count;
    BattleActor *actor;

    count = 0;
    roboGetSideRange(roboActor, sameSide, &sideFirstSlot, &sideEndSlot);
    for (battleSlot = sideFirstSlot; battleSlot < sideEndSlot; battleSlot++) {
        actor = roboBattleUnitGet(battleSlot, gRoboThinkSourceFile, 298);
        if (battleActorHasUnitHandle(actor) != 0) {
            if (count >= capacity) {
                assertFailed(gRoboAssertListCount, gRoboThinkSourceFile, 299);
            }
            targets[count] = battleSlot;
            count++;
        }
    }
    return count;
}

s32 roboCollectSideTargets(BattleActor *roboActor, s32 sameSide, s32 *targets, s32 capacity);

/* Collects the target slots of the own side of the actor (no command is started). */
s32 roboCollectOwnSide(s32 actorId, s32 targetId, s32 commandValue) {
    return roboCollectSideTargets(actorId, 1, targetId, commandValue);
}

/* Collects the target slots of the opposing side of the actor (no command is started). */
s32 roboCollectOtherSide(s32 actorId, s32 targetId, s32 commandValue) {
    return roboCollectSideTargets(actorId, 0, targetId, commandValue);
}

typedef struct RoboWeaponEntry {
    s32 statId;
    CombatCommand *command;
    const char *name;
} RoboWeaponEntry;

/* Collects the affordable weapon commands of the unit into entries, up to capacity (an overflow asserts); each entry
 * holds the stat id, the command name and the command. Returns the count. */
s32 roboCollectAffordableWeapons(BattleActor *roboActor, RoboWeaponEntry *weaponEntries, s32 capacity) {
    RoboCommandInfo commandInfo;
    RoboWeaponEntry *weaponEntry;
    s32 count;
    s32 statId;

    count = 0;
    weaponEntry = weaponEntries;
    for (statId = ROBO_COMMAND_WEAPON_FIRST; statId < ROBO_COMMAND_WEAPON_FIRST + ROBO_COMMAND_WEAPON_COUNT;
         statId++) {
        queueGetCommandInfo(roboActor, statId, &commandInfo);
        if (commandInfo.affordable == 0) {
            continue;
        }
        if (count >= capacity) {
            assertFailed(gRoboAssertListCount, gRoboThinkSourceFile, 332);
        }
        weaponEntry->statId = statId;
        weaponEntry->name = commandInfo.name;
        count++;
        weaponEntry->command = roboTechGet(queueGetTechNumber(roboActor, statId));
        weaponEntry++;
    }
    return count;
}

/* The hp of the left unit minus the hp of the right unit (a side without stats counts as 0 hp). */
s32 roboPairStatDelta(s32 *leftId, s32 *rightId) {
    BattleActor *leftUnit;
    BattleActor *rightUnit;
    BattleUnitSide *rightSide;
    BattleUnitSide *leftSide;
    BattleStats *leftStats;
    BattleStats *rightStats;

    leftUnit = roboBattleUnitGet(*leftId, gRoboThinkSourceFile, 0x15B);
    rightUnit = roboBattleUnitGet(*rightId, gRoboThinkSourceFile, 0x15C);
    rightStats = 0;
    leftSide = leftUnit->battleUnit;
    leftStats = 0;
    if (leftSide != 0) {
        leftStats = leftSide->stats;
    }
    rightSide = rightUnit->battleUnit;
    if (rightSide != 0) {
        rightStats = rightSide->stats;
    }
    return leftStats->hp - rightStats->hp;
}

/* Chance percent of the action roll: 50 for an enemy actor, 0 when the target is at a lower level (a debug line reports the
 * level gap), else 20 (gap below 5), 30 (gap 5 to 9) or 40 (gap 10 or more). */
s32 roboLevelDeltaChance(BattleActor *roboActor) {
    BattleActor *targetActor;
    s32 levelDelta;
    s32 chancePercent;

    if (roboCurrentIsEnemy(roboActor) != 0) {
        return 50;
    }
    targetActor = roboBattleUnitGet(roboActor->targetSlot, gRoboThinkSourceFile, 361);
    levelDelta = ROBO_ACTOR_STATS(targetActor)->expLevel - ROBO_ACTOR_STATS(roboActor)->expLevel;
    if (levelDelta < 0) {
        roboDebugLog(gRoboThinkSourceFile, 365, gRoboAnimaSkipMessage,
                      ROBO_ACTOR_STATS(targetActor)->expLevel, ROBO_ACTOR_STATS(roboActor)->expLevel,
                      levelDelta);
    }
    if (levelDelta < 0) {
        return 0;
    }
    chancePercent = 30;
    if (levelDelta < 5) {
        return 20;
    }
    if (levelDelta >= 10) {
        chancePercent = 40;
    }
    return chancePercent;
}

/* The combat command of statId when the unit can use that stat and the item count is positive, else 0. */
CombatCommand *roboUnitOwnedStat(BattleActor *roboActor, s32 statId) {
    s32 isUsable;
    CombatCommand *ownedStat;

    isUsable = unitItemUsable(roboActor->battleUnit, statId);
    ownedStat = battleItemRecordGet(statId);
    if ((isUsable != 0) && (battleItemCountGet(statId) > 0)) {
        return ownedStat;
    }
    return 0;
}

/* The OR of the stat ids (gRoboStatIds, six of them) that the unit's calcStatGet reports as set. */
s32 roboUnitOwnedStatMask(BattleActor *roboActor) {
    s32 statIdIndex;
    s32 ownedStatMask;
    const s32 *statIdCursor;

    statIdCursor = gRoboStatIds;
    ownedStatMask = 0;
    for (statIdIndex = 0; statIdIndex < 6; statIdIndex++) {
        if (calcStatGet(roboActor->battleUnit, 0, *statIdCursor) != 0) {
            ownedStatMask |= *statIdCursor;
        }
        statIdCursor += 1;
    }
    return ownedStatMask;
}

/* The first stat id from 1 to 64 whose owned command has its actionKind sharing a bit with actionMask; with
 * requireFlag set the command's flags must also have bit 0x8. Returns that id, or 0 when none matches. */
s32 roboFindOwnedStatId(BattleActor *roboActor, s32 actionMask, s32 requireFlag) {
    s32 statId;
    s32 foundStatId;
    CombatCommand *ownedStat;

    foundStatId = 0;
    for (statId = 1; statId < 65; statId++) {
        ownedStat = roboUnitOwnedStat(roboActor, statId);
        if (ownedStat == 0) {
            continue;
        }
        if ((ownedStat->actionKind & actionMask) == 0) {
            continue;
        }
        if ((requireFlag == 0) || ((ownedStat->flags & 0x8) != 0)) {
            foundStatId = statId;
            break;
        }
    }
    return foundStatId;
}

void roboQueueWeaponCommands(BattleActor *roboActor, s32 actionMode);
void roboQueueAttackRoll(BattleActor *roboActor);

/* Starts the action for actorId: modes 0 and 1 through roboQueueWeaponCommands, any other mode through roboQueueAttackRoll. */
void roboStartModeAction(s32 actorId, s32 actionMode) {
    if (actionMode == 0) {
        roboQueueWeaponCommands(actorId, actionMode);
        return;
    }
    if (actionMode == 1) {
        roboQueueWeaponCommands(actorId, actionMode);
        return;
    }
    roboQueueAttackRoll(actorId);
}

void roboQueueWeaponCommands(BattleActor *roboActor, s32 actionMode) {
    RoboCommandInfo commandInfo;
    s32 affordable[ROBO_COMMAND_WEAPON_COUNT];
    s32 affordableCount;
    s32 i;
    s32 statId;
    s32 pickIndex;
    s32 pickWeight;

    if (queueIsEmpty(roboActor) != 0) {
        for (;;) {
            affordableCount = 0;
            for (i = 0; i < 3; i++) {
                statId = ROBO_COMMAND_WEAPON_FIRST + i;
                queueGetCommandInfo(roboActor, statId, &commandInfo);
                if (commandInfo.affordable != 0) {
                    affordable[affordableCount] = statId;
                    affordableCount++;
                }
            }
            if (affordableCount == 0) {
                break;
            }
            for (i = 0; i < affordableCount; i++) {
                pickWeight = (i == affordableCount - 1) ? 100 : (5 - i) * 10;
                if ((s32) (xglSRand() % 100U) < pickWeight) {
                    pickIndex = (actionMode == 0) ? i : affordableCount - 1 - i;
                    queueGetCommandInfo(roboActor, affordable[pickIndex], &commandInfo);
                    roboDebugLog(gRoboThinkSourceFile, 473, gRoboCmdDebugFormat, pickIndex, commandInfo.name, commandInfo.cost,
                                  ROBO_ACTOR_STATS(roboActor)->maxEp, pickWeight);
                    queuePush(roboActor, affordable[pickIndex]);
                    break;
                }
            }
        }
        queueAssertNotEmptyAndFlag(roboActor);
    }
}

/* Fills the queue with random affordable weapon commands while the queue is empty and some weapon is affordable,
 * then asserts the queue is not empty. */
void roboQueueRandomWeapon(BattleActor *roboActor) {
    RoboCommandInfo commandInfo;
    s32 affordable[ROBO_COMMAND_WEAPON_COUNT];
    s32 affordableCount;
    s32 i;
    s32 statId;

    if (queueIsEmpty(roboActor) != 0) {
        for (;;) {
            affordableCount = 0;
            for (i = 0; i < 3; i++) {
                statId = ROBO_COMMAND_WEAPON_FIRST + i;
                queueGetCommandInfo(roboActor, statId, &commandInfo);
                if (commandInfo.affordable != 0) {
                    affordable[affordableCount] = statId;
                    affordableCount++;
                }
            }
            if (affordableCount == 0) {
                break;
            }
            queuePush(roboActor, affordable[(s32) xglSRand() % affordableCount]);
        }
        queueAssertNotEmptyAndFlag(roboActor);
    }
}

/* Queues attack commands for an empty queue: each round rolls against the attack percent row of the unit (mode from unk_8E and
 * the tech flag). An affordable pick is queued and the round repeats; an unaffordable pick falls back to a random affordable
 * weapon, and the loop ends when none is affordable. */
void roboQueueAttackRoll(BattleActor *roboActor) {
    RoboCommandInfo commandInfo;
    s32 affordable[ROBO_COMMAND_WEAPON_COUNT];
    s32 percentMode;
    const s32 *percentRow;
    s32 affordableCount;
    s32 i;
    s32 selectedIndex;
    const s32 *rowEntry;
    s32 statId;
    unsigned short roll;

    if (queueIsEmpty(roboActor) != 0) {
        queueGetCommandInfo(roboActor, ROBO_COMMAND_WEAPON_FIRST + 1, &commandInfo);
        if (ROBO_ACTOR_STATS(roboActor)->unk_8E != 1) {
            percentMode = 0;
        } else {
            percentMode = 2;
        }
        if (commandInfo.hasTech == 0) {
            percentMode |= 1;
        }
        if ((unsigned int) percentMode >= 4) {
            assertFailed(gRoboAssertAttackPerCount, gRoboThinkSourceFile, 537);
        }
        percentRow = &gRoboAttackPercentTable[percentMode * 3];
        debugLogSourcePosition(gRoboThinkSourceFile, 540, gRoboTargetDebugFormat, roboActor->name, percentMode,
                      percentRow[0], percentRow[1], percentRow[2]);
        for (;;) {
            roll = xglSRand() % 100U;
            selectedIndex = 0;
            affordableCount = 0;
            for (i = 0; i < 3; i++) {
                rowEntry = &percentRow[i];
                if (roll < *rowEntry) {
                    selectedIndex = i;
                    break;
                }
            }
            statId = ROBO_COMMAND_WEAPON_FIRST + selectedIndex;
            queueGetCommandInfo(roboActor, statId, &commandInfo);
            if (commandInfo.affordable != 0) {
                queuePush(roboActor, statId);
                continue;
            }
            for (i = 0; i < 3; i++) {
                queueGetCommandInfo(roboActor, ROBO_COMMAND_WEAPON_FIRST + i, &commandInfo);
                if (commandInfo.affordable != 0) {
                    affordable[affordableCount] = ROBO_COMMAND_WEAPON_FIRST + i;
                    affordableCount++;
                }
            }
            if (affordableCount == 0) {
                break;
            }
            queuePush(roboActor, affordable[(s32) xglSRand() % affordableCount]);
        }
        queueAssertNotEmptyAndFlag(roboActor);
    }
}

/* Interpolates the danger threshold for the unit's hp percent (hp * 100 / maxHp) and writes the threshold
 * and the percent through the out parameters; a failed interpolation reports a message instead. */
void roboUnitDangerPercent(BattleActor *roboActor, const ScalarKey *keys, s32 keyCount, s32 *thresholdOut,
                              s32 *percentOut) {
    f32 hitThreshold;
    BattleStats *ownerStats;
    BattleStats *ownerBase;
    s32 percent;
    s32 divisor;
    s32 scaledTotal;
    s32 hitThresholdInt;
    BattleUnitSide *owner;

    ownerStats = 0;
    owner = roboActor->battleUnit;
    if (owner != 0) {
        ownerStats = owner->stats;
    }
    ownerBase = 0;
    scaledTotal = ownerStats->hp * ROBO_HP_PERCENT_FULL;
    if (owner != 0) {
        ownerBase = owner->stats;
    }
    divisor = ownerBase->maxHp;
    percent = scaledTotal / divisor;
    if (scalarKeysInterpolate(keys, keyCount, &hitThreshold, (ROBO_HP_PERCENT_FULL - percent)) == 0) {
        /* JP: 危険度判定に失敗！！ %s
         * EN: Danger level judgment failed!! %s */
        debugLogSourcePosition(gRoboThinkSourceFile, 0x253, "\264\355\270\261\305\331\310\275\304\352\244\313\274\272\307\324\241\252\241\252 %s", roboActor->name);
        return;
    }
    hitThresholdInt = (s32) hitThreshold;
    *thresholdOut = hitThresholdInt;
    *percentOut = percent;
}

/* Calculates the hit threshold of every unit of the list (the own-side slot list of roboCollectOwnSide, 13 entries) that reaches the threshold
 * floor, and writes the averages through the out parameters. Returns the number of units that counted. */
s32 roboAverageHitThreshold(BattleActor *roboActor, const ScalarKey *keys, s32 keyCount, s32 *thresholdOut,
                  s32 *percentOut) {
    s32 commandList[16];
    s32 commandCount;
    s32 listPosition;
    s32 matchCount;
    s32 hitThreshold;
    s32 hitPercent;
    BattleActor *unit;

    commandCount = roboCollectOwnSide(roboActor, commandList, 13);
    *thresholdOut = 0;
    *percentOut = 0;
    matchCount = 0;
    for (listPosition = 0; listPosition < commandCount; listPosition++) {
        unit = roboBattleUnitGet(commandList[listPosition], gRoboThinkSourceFile, 614);
        roboUnitDangerPercent(unit, keys, keyCount, &hitThreshold, &hitPercent);
        if (hitThreshold >= 31) {
            *thresholdOut += hitThreshold;
            matchCount++;
            *percentOut += hitPercent;
        }
    }
    if (matchCount != 0) {
        *thresholdOut = *thresholdOut / matchCount;
        *percentOut = *percentOut / matchCount;
    }
    return matchCount;
}

/* Walks the stat id list and applies the first stat the unit owns to the target: queues the pair and
 * restarts the queue with command value 0x12 (the original's id). */
void roboUnitApplyFirstOwned(BattleActor *roboActor, s32 targetId, s32 *statIdList, s32 statIdCount) {
    s32 *statIdCursor;
    s32 statIdIndex;
    s32 hasMore;
    s32 statId;
    s32 battleSlot;

    statIdCursor = statIdList;
    statIdIndex = 0;
    for (;;) {
        hasMore = statIdIndex < statIdCount;
        statIdIndex += 1;
        if (hasMore == 0) {
            break;
        }
        statId = *statIdCursor;
        statIdCursor += 1;
        if (roboUnitOwnedStat(roboActor, statId) != 0) {
            battleSlot = roboBattleUnitSlot(targetId);
            queueSetPair(roboActor, statId, battleSlot);
            queueRestartWithValue(roboActor, 0x12);
            break;
        }
    }
}

void roboDebugLog(const char *file, s32 line, const char *format, ...);
s32 roboAverageHitThreshold(BattleActor *roboActor, const ScalarKey *keys, s32 keyCount, s32 *thresholdOut, s32 *percentOut);

/* Party-wide healing decision: when the roll under the threshold hits, applies stat set A if hpPercent >= limit, else set B.
 * limit is 0x2D plus a roll of 0 to 9 (kept: the 0x2D base is the original's). The condition below keeps the
 * original's evaluation order, which decides the emitted code. */
void roboThinkPartyHeal(BattleActor *roboActor, s32 targetId, s32 actionMode) {
    s32 hitThreshold;
    s32 hpPercent;
    s32 isHit;
    s32 limit;
    u32 hitRoll;
    u32 limitRoll;
    u32 hitRollPercent;

/* JP: 全体 危険度:%d％ HP:%d％
 * EN: Overall danger:%d%% HP:%d%% */
    if ((queueIsEmpty(roboActor) != 0) && (roboAverageHitThreshold(roboActor, targetId, actionMode, &hitThreshold, &hpPercent) >= 2) && (roboDebugLog(gRoboThinkSourceFile, 0x299, "\301\264\302\316 \264\355\270\261\305\331:%d\241\363 HP:%d\241\363", hitThreshold, hpPercent), hitRoll = xglSRand(), hitRollPercent = hitRoll % 100U, isHit = (s32) hitRollPercent < hitThreshold, (isHit != 0))) {
        limitRoll = xglSRand();
        limit = (limitRoll % 10U) + 0x2D;
        if (hpPercent >= limit) {
            roboUnitApplyFirstOwned(roboActor, roboActor, gRoboOwnedStatIdsA, 2);
            return;
        }
        roboUnitApplyFirstOwned(roboActor, roboActor, gRoboOwnedStatIdsB, 2);
    }
}

/* JP: %s 危険度:%d％ HP:%d/%d(%d％)
 * EN: %s danger:%d%% HP:%d/%d(%d%%) */
const char gRoboDangerFormat[32] = "%s \xb4" "\xed" "\xb8" "\xb1" "\xc5" "\xd9" ":%d\xa1" "\xf3" " HP:%d/%d(%d\xa1" "\xf3" ")";

const char gRoboAssertCountPositive[16] = "0 < nCount";

const char gRoboAssertTargetSet[24] = "pRobo->nTarget != -1";

/* JP: 多分、勝敗がついてるのに思考を実行しようとしました
 * EN: Probably tried to run the thinking although the battle outcome was already decided */
const char gRoboMsgThinkAfterEnd[56] = "\xc2" "\xbf" "\xca" "\xac" "\xa1" "\xa2" "\xbe" "\xa1" "\xc7" "\xd4" "\xa4" "\xac" "\xa4" "\xc4" "\xa4" "\xa4" "\xa4" "\xc6" "\xa4" "\xeb" "\xa4" "\xce" "\xa4" "\xcb" "\xbb" "\xd7" "\xb9" "\xcd" "\xa4" "\xf2" "\xbc" "\xc2" "\xb9" "\xd4" "\xa4" "\xb7" "\xa4" "\xe8" "\xa4" "\xa6" "\xa4" "\xc8" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb7" "\xa4" "\xbf" "";

const char gRoboTargetLabelHpMax[32] = "==== thinkTarget:HPMAX ====";

const char gRoboTargetLabelHpMin[32] = "==== thinkTarget:HPMIN ====";

const char gRoboTargetLabelRandom[32] = "==== thinkTarget:RANDOM ====";

const char gRoboTargetLabelLeader[32] = "==== thinkTarget:LEADER ====";

const char gRoboTargetLabelLast[40] = "==== thinkTarget:LAST ====";

/* Heals the most endangered ally: the own-side unit with the highest danger threshold (at least 16) is the target, when the list is the flagged command list: the unit with the highest threshold (at least 16) is the target. The
 * danger line is printed, then the roll under that threshold applies the owned stats of the target. */
void roboThinkHealMostEndangered(BattleActor *roboActor, s32 restartFlag, const ScalarKey *keys, s32 keyCount) {
    s32 commandList[16];
    s32 commandCount;
    s32 listPosition;
    s32 hitThreshold;
    s32 hitPercent;
    s32 bestThreshold;
    s32 bestPercent;
    s32 limit;
    BattleActor *bestUnit;
    BattleActor *unit;
    BattleUnitSide *owner;
    BattleStats *ownerStats;
    BattleStats *ownerBase;

    bestUnit = 0;
    bestThreshold = 0;
    bestPercent = 0;
    if (queueIsEmpty(roboActor) != 0) {
        commandCount = roboCollectOwnSide(roboActor, commandList, 13);
        for (listPosition = 0; listPosition < commandCount; listPosition++) {
            unit = roboBattleUnitGet(commandList[listPosition], gRoboThinkSourceFile, 694);
            roboUnitDangerPercent(unit, keys, keyCount, &hitThreshold, &hitPercent);
            if (hitThreshold >= 16 && bestThreshold < hitThreshold) {
                bestUnit = roboBattleUnitGet(commandList[listPosition], gRoboThinkSourceFile, 697);
                bestPercent = hitPercent;
                bestThreshold = hitThreshold;
            }
        }
        if (bestUnit != 0) {
            owner = bestUnit->battleUnit;
            roboDebugLog(gRoboThinkSourceFile, 0x2C1, gRoboDangerFormat, bestUnit->name,
                          bestThreshold, (owner != 0 ? owner->stats : 0)->hp,
                          (owner != 0 ? owner->stats : 0)->maxHp, bestPercent);
            if ((s32) (xglSRand() % 100U) < bestThreshold) {
                limit = (s32) (xglSRand() % 10U) + 0x2D;
                if (bestPercent >= limit) {
                    roboUnitApplyFirstOwned(roboActor, bestUnit, gRoboOwnedStatIdsC, 4);
                } else {
                    roboUnitApplyFirstOwned(roboActor, bestUnit, gRoboOwnedStatIdsD, 4);
                }
                if (queueIsEmpty(roboActor) != 0 && roboActor == bestUnit && restartFlag != 0) {
                    queueRestartWithValue(roboActor, 5);
                }
            }
        }
    }
}

/* Status cure decision: walks the own-side slot list for the first unit that owns a stat. On a hit of the chance roll,
 * the owner's self branch restarts the queue with value 5 when the pool bonus is set, else the first owned stat is applied. */
void roboThinkCureStatus(BattleActor *roboActor, s32 chancePercent) {
    s32 commandList[16];
    s32 commandCount;
    s32 index;
    s32 rollPercent;
    s32 poolBonus;
    BattleActor *owner;
    BattleActor *unit;

    owner = 0;
    if (queueIsEmpty(roboActor) != 0) {
        commandCount = roboCollectOwnSide(roboActor, commandList, 13);
        for (index = 0; index < commandCount; index++) {
            unit = roboBattleUnitGet(commandList[index], gRoboThinkSourceFile, 733);
            if (roboUnitOwnedStatMask(unit) != 0) {
                owner = unit;
                break;
            }
        }
        if (owner != 0) {
            rollPercent = (s32) (xglSRand() % 100U);
            if (rollPercent < chancePercent) {
                if (owner == roboActor) {
                    if (unitPoolBonusGet(owner->battleUnit, 13, 4, &poolBonus) != 0) {
                        queueRestartWithValue(owner, 5);
                        return;
                    }
                }
                roboUnitApplyFirstOwned(roboActor, owner, gRoboOwnedStatIdsE, 1);
            }
        }
    }
}

s32 roboParamCanStartMode(BattleActor *actor, s32 modeNumber);
s32 roboModeIsActive(void *, s16);

/* Decides the Anima start or the special: this reads the unit's mode fields (BattleStats modeNumber and activeMode): while activeMode is 0 it
 * may queue command modeNumber + 0xB (chance percent), otherwise, if roboModeIsActive accepts activeMode, activeMode + 0xE. */
void roboThinkAnimaOrSpecial(BattleActor *roboActor, s32 chance)
{
    BattleUnitSide *startSide;
    BattleUnitSide *activeSide;
    BattleUnitSide *unitSide;
    BattleStats *modeStats;
    BattleStats *activeCheckStats;
    BattleStats *modeCheckStats;
    BattleStats *activeStats;
    BattleStats *startEntryStats;
    BattleStats *activeEntryStats;

    if (!(queueIsEmpty(roboActor) != 0))
    {
        return;
    }
    unitSide = roboActor->battleUnit;
    modeStats = 0;
    if (unitSide != 0)
    {
        modeStats = unitSide->stats;
    }
    if ((modeStats->modeNumber) != 0)
    {
        activeCheckStats = 0;
        if (unitSide != 0)
        {
            activeCheckStats = unitSide->stats;
        }
        if ((activeCheckStats->activeMode) == 0)
        {
            modeCheckStats = 0;
            if (unitSide != 0)
            {
                modeCheckStats = unitSide->stats;
            }
            if ((roboParamCanStartMode(roboActor, modeCheckStats->modeNumber) != 0) && (((s32) (xglSRand() % 100U)) < chance))
            {
                startSide = roboActor->battleUnit;
                startEntryStats = 0;
                if (startSide != 0)
                {
                    startEntryStats = startSide->stats;
                }
                queueRestartWithValue(roboActor, (startEntryStats->modeNumber) + 0xB);
            }
        }
        else
        {
            activeStats = 0;
            if (unitSide != 0)
            {
                activeStats = unitSide->stats;
            }
            if (roboModeIsActive(roboActor, activeStats->activeMode) != 0)
            {
                activeSide = roboActor->battleUnit;
                activeEntryStats = 0;
                if (activeSide != 0)
                {
                    activeEntryStats = activeSide->stats;
                }
                queueRestartWithValue(roboActor, (activeEntryStats->activeMode) + 0xE);
            }
        }
    }
}

/* Starts a command with the flag clear, then stores a random slot of its list as the unit target (asserts when the list is empty;
 * a -1 target reports a message). */
s32 roboPickRandomTarget(BattleActor *roboActor) {
    s32 commandList[16];
    s32 commandCount;
    s32 listByteOffset;
    s32 chosenTarget;

    commandCount = roboCollectOtherSide(roboActor, commandList, 13);
    if (commandCount <= 0) {
        assertFailed(gRoboAssertCountPositive, gRoboThinkSourceFile, 788);
    }
    listByteOffset = ((s32) xglSRand() % commandCount) << 2;
    chosenTarget = commandList[listByteOffset >> 2];
    roboActor->targetSlot = chosenTarget;
    if (chosenTarget != -1) {
        return;
    }
    assertFailedWithFormat(gRoboAssertTargetSet, gRoboThinkSourceFile, 792, gRoboMsgThinkAfterEnd, listByteOffset);
}

/* Starts a command of the unit with the flag set and stores the slot of the first active unit in its list. */
void roboPickActiveTarget(BattleActor *roboActor) {
    s32 commandList[16];
    s32 commandCount;
    s32 index;
    BattleActor *unit;

    commandCount = roboCollectOwnSide(roboActor, commandList, 13);
    if (commandCount <= 0) {
        assertFailed(gRoboAssertCountPositive, gRoboThinkSourceFile, 805);
    }
    for (index = 0; index < commandCount; index++) {
        unit = roboBattleUnitGet(commandList[index], gRoboThinkSourceFile, 808);
        if (unit->isLeader != 0) {
            roboActor->targetSlot = unit->targetSlot;
            break;
        }
    }
    if (roboActor->targetSlot == -1) {
        assertFailedWithFormat(gRoboAssertTargetSet, gRoboThinkSourceFile, 817, gRoboMsgThinkAfterEnd);
    }
}

/* Starts a command of the unit and stores the slot picked from its list: the last one or the first one. */
void roboPickTargetByRank(BattleActor *roboActor, s32 useLast) {
    s32 commandList[16];
    s32 commandCount;

    commandCount = roboCollectOtherSide(roboActor, commandList, 13);
    if (commandCount <= 0) {
        assertFailed(gRoboAssertCountPositive, gRoboThinkSourceFile, 830);
    }
    qsort(commandList, commandCount, 4, roboPairStatDelta);
    if (useLast != 0) {
        roboActor->targetSlot = commandList[commandCount - 1];
    } else {
        roboActor->targetSlot = commandList[0];
    }
    if (roboActor->targetSlot == -1) {
        assertFailedWithFormat(gRoboAssertTargetSet, gRoboThinkSourceFile, 848, gRoboMsgThinkAfterEnd);
    }
}

/* Picks a target by the think mode: HPMAX, HPMIN, RANDOM, LEADER or LAST. */
void roboSelectTargetByMode(s32 roboActor, u32 targetMode) {
    switch (targetMode) {
    case 0:
        roboDebugLog(gRoboThinkSourceFile, 0x358, gRoboTargetLabelHpMax);
        roboPickTargetByRank(roboActor, 1);
        return;
    case 1:
        roboDebugLog(gRoboThinkSourceFile, 0x35C, gRoboTargetLabelHpMin);
        roboPickTargetByRank(roboActor, 0);
        return;
    case 2:
        roboDebugLog(gRoboThinkSourceFile, 0x360, gRoboTargetLabelRandom);
        roboPickRandomTarget(roboActor);
        return;
    case 3:
        roboDebugLog(gRoboThinkSourceFile, 0x364, gRoboTargetLabelLeader);
        roboPickActiveTarget(roboActor);
        return;
    case 4:
        roboDebugLog(gRoboThinkSourceFile, 0x368, gRoboTargetLabelLast);
        break;
    }
}

const char gRoboStateNameDummy[8] = "DUMMY";

const char gRoboStateNameTurnStart[16] = "TURNSTART";

const char gRoboStateNameReserverLoad[16] = "RESERVER_LOAD";

const char gRoboStateNameReserverCreate[16] = "RESERVER_CREATE";

const char gRoboStateNameWinner[8] = "WINNER";

const char gRoboStateNameNeedleWait[16] = "NEEDLE_WAIT";

const char gRoboStateNameDeadseqWait[16] = "DEADSEQ_WAIT";

const char gRoboStateNameStart[8] = "START";

const char gRoboStateNameDisable[8] = "DISABLE";

SbNativeMethod gRoboNativeMethods[32] = {
    { gRoboMethodNameAddCmd, roboVmObjectSetValue, 2 },
    { gRoboMethodNameTerminateCmd, roboVmObjectReset, 1 },
    { gRoboMethodNameDispTecList, roboScriptNativeNoOp, 1 },
    { gRoboMethodNameSetTarget, roboVmUnitStoreResult, 2 },
    { gRoboMethodNameSetTargetBIC, roboScriptNativeSetUnitIndex, 2 },
    { gRoboMethodNameAddAnimaPoint, roboScriptNativeAddPoints, 2 },
    { gRoboMethodNameEventStart, roboScriptNativeStopWait, 1 },
    { gRoboMethodNameEventEnd, roboScriptNativeEventEndWait, 0 },
    { gRoboMethodNameKaoOpen, roboVmDispatchFourArgs, 4 },
    { gRoboMethodNameKaoOpen2, roboVmDispatchKeyed, 4 },
    { gRoboMethodNameKaoWait, roboScriptNativeFaceCutInsWait, 0 },
    { gRoboMethodNameSearchBIC, roboScriptNativeFindByKey, 2 },
    { gRoboMethodNameSearch, roboMethodSearchTarget, 2 },
    { gRoboMethodNameGetInstance, roboVmUnitGetValue, 1 },
    { gRoboMethodNameCheckAnima, roboScriptNativeCanStartMode, 2 },
    { gRoboMethodNameCheckSpecial, roboScriptNativeModeActive, 2 },
    { gRoboMethodNameFlagOn, roboVmUnitAddFlags, 2 },
    { gRoboMethodNameDispSkillName, roboVmStartEntry, 1 },
    { gRoboMethodNameMsgOpen, roboVmMessageWindowStart, 4 },
    { gRoboMethodNameMsgWait, roboWaitMessageWindowEnabled, 0 },
    { gRoboMethodNameMsgClose, roboVmMessageWindowStop, 0 },
    { gRoboMethodNameCheckLeader, roboScriptFirstLivingPartyIndex, 0 },
    { gRoboMethodNameMenuCtrl, roboScriptNativeMenuCtrl, 2 },
    { gRoboMethodNameTutorial, roboScriptNativeTutorial, 0 },
    { gRoboMethodNameShowCursor, roboScriptNativeShowCursor, 2 },
    { gRoboMethodNameHideCursor, roboScriptNativeHideCursor, 0 },
    { gRoboMethodNameMapRotXY, roboScriptNativeMapRotXY, 2 },
    { gRoboMethodNameSpecialFlag, roboScriptNativeSpecialFlag, 1 },
    { gRoboMethodNameIsManual, roboScriptNativeIsManual, 1 },
    { gRoboMethodNameSetAlpha, roboScriptNativeSetAlpha, 2 },
    { gRoboMethodNameDamageKind, roboScriptNativeDamageKind, 0 },
    { 0, 0, 0 },
};

/* Names of the battle flow states; no function reads this table. */
const char *gRoboStateNames[10] = {
    gRoboStateNameDisable,
    gRoboStateNameStart,
    gRoboStateNameDeadseqWait,
    gRoboStateNameNeedleWait,
    gRoboStateNameWinner,
    gRoboStateNameReserverCreate,
    gRoboStateNameReserverLoad,
    gRoboStateNameTurnStart,
    gRoboStateNameDummy,
    0,
};
