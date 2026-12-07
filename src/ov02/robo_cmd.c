/*
 * OV02 original TU 81: 0x00aabe08..0x00aaca68 (26 functions)
 */
#include "common.h"
#include "main/assert_fail.h"
#include "ov02/robo_battle.h"
#include "ov02/robo_param.h"
#include "ov02/battle_data_records.h"
#include "ov02/robo.h"
#include "ov02/battle_inventory.h"
#include "ov02/robo_motion.h"
#include "ov02/robo_cmd.h"
#include "ov02/robo_menu.h"
#include "ov02/sound_effect.h"
#include "main/runtime.h"

/* Command index limit of queueIsValidSlot and queueIsSlotEightCommand: the valid command indices are 0 to 17. */
#define ROBO_COMMAND_INDEX_LIMIT 0x12

/* .rodata: the named data of this file in address order (the strings and the table the asm function reads). */
const char gQueueRoboName[8] = "pRobo";

const char queueSourceFile[16] = "robo_cmd.euc.c";

const char gQueueCommandCountAssert[24] = "0 < pRobo->Cmd.nNum";

/* JP: 入力されてないのに実行しようとした %s
 * EN: Tried to execute %s although no input was given */
const char gQueueNoInputFormat[40] ="\xc6" "\xfe" "\xce" "\xcf" "\xa4" "\xb5" "\xa4" "\xec" "\xa4" "\xc6" "\xa4" "\xca" "\xa4" "\xa4" "\xa4" "\xce" "\xa4" "\xcb" "\xbc" "\xc2" "\xb9" "\xd4" "\xa4" "\xb7" "\xa4" "\xe8" "\xa4" "\xa6" "\xa4" "\xc8" "\xa4" "\xb7" "\xa4" "\xbf" " %s";

const char gQueueTargetName[8] = "pTarget";

/* JP: 次の攻撃目標を設定し、攻撃
 * EN: Set the next attack target, then attack */
const char gQueueTargetSetMessage[32] ="\xbc" "\xa1" "\xa4" "\xce" "\xb9" "\xb6" "\xb7" "\xe2" "\xcc" "\xdc" "\xc9" "\xb8" "\xa4" "\xf2" "\xc0" "\xdf" "\xc4" "\xea" "\xa4" "\xb7" "\xa1" "\xa2" "\xb9" "\xb6" "\xb7" "\xe2" "";

const char gQueueZeroName[8] = "0";

/* JP: 無効なコマンドをプッシュするのは禁止 %s %d
 * EN: Pushing an invalid command is forbidden: %s %d */
const char gQueueInvalidPushFormat[56] ="\xcc" "\xb5" "\xb8" "\xfa" "\xa4" "\xca" "\xa5" "\xb3" "\xa5" "\xde" "\xa5" "\xf3" "\xa5" "\xc9" "\xa4" "\xf2" "\xa5" "\xd7" "\xa5" "\xc3" "\xa5" "\xb7" "\xa5" "\xe5" "\xa4" "\xb9" "\xa4" "\xeb" "\xa4" "\xce" "\xa4" "\xcf" "\xb6" "\xd8" "\xbb" "\xdf" " %s %d";

const char gQueueCommandLimitAssert[48] = "pRobo->Cmd.nNum < (int)NUM_OF(pRobo->Cmd.aCmd)";

/* JP: %s コマンド追加限界 %d
 * EN: %s command queue limit %d */
const char gQueueCommandLimitAssertFormat[24] ="%s \xa5" "\xb3" "\xa5" "\xde" "\xa5" "\xf3" "\xa5" "\xc9" "\xc4" "\xc9" "\xb2" "\xc3" "\xb8" "\xc2" "\xb3" "\xa6" " %d";

/* Clears the 0x7C bytes from commandCount on and sets both command targets to -1. */
void queueReset(BattleActor *commandUnit)
{
  memset(&commandUnit->commandCount, 0, 0x7C);
  commandUnit->commandArgB = -1;
  commandUnit->commandArgA = -1;
  queueClearCommands(commandUnit);
}

/*
 * Clears the command state and sets unk_270 to -1. The statement order is codegen-forcing: ascending offset order
 * (count, index, flag, +0x26C, +0x270) differs by 3 words.
 */
void queueClearCommands(BattleActor *commandUnit) {
    commandUnit->unk_270 = -1;
    commandUnit->commandCount = 0;
    commandUnit->execRequested = 0;
    commandUnit->unk_26C = 0;
    commandUnit->commandIndex = 0;
}

s32 roboDeadseqIsDone(void *unit);
void roboCommandSubmitFromHome(BattleActor *commandUnit);
void queueRunQueuedAttack();
void queueRunLookupAttack();
void queueCommitWithMode(BattleActor *commandUnit, s32 commitMode);
void queueCommitCharge(BattleActor *commandUnit);
void queueSkipCurrent(BattleActor *commandUnit);
void queueRunItemAttack(BattleActor *commandUnit);
void queueCommitEscape(BattleActor *commandUnit);

/* Runs the current command of the unit's queue once an execution is requested. Command ids 6 to 11 go to the target path
 * (the primary action, or the home submit once the target unit is done); the others go to their commit, skip or secondary
 * handler (id 4 is Escape, id 5 is Charge). */
void queueExecuteCurrent(BattleActor *commandUnit) {
    extern s32 roboBattleFlowSetState(s32, const char *, s32);
    void *targetRobo;
    s32 commandId;

    if (commandUnit == 0) {
        assertFailed(gQueueRoboName, queueSourceFile, 51);
    }
    if (commandUnit->execRequested == 0) {
        return;
    }
    if (queueIsExhausted(commandUnit) != 0) {
        commandUnit->execRequested = 0;
    }
    if (commandUnit->execRequested == 0) {
        return;
    }
    if (commandUnit->commandCount <= 0) {
        assertFailedWithFormat(gQueueCommandCountAssert, queueSourceFile, 62, gQueueNoInputFormat,
                      commandUnit->name);
    }
    commandId = queueGetCurrent(commandUnit);
    if ((u32) (commandId - 6) < 6) {
        targetRobo = roboBattleUnitGet(commandUnit->targetSlot, queueSourceFile, 67);
        if (targetRobo == 0) {
            assertFailed(gQueueTargetName, queueSourceFile, 69);
        }
        if (commandUnit->unk_26C != 0) {
            if (roboDeadseqIsDone(targetRobo) == 0) {
                return;
            }
            commandUnit->targetSlot = commandUnit->unk_270;
            commandUnit->unk_270 = -1;
            commandUnit->unk_26C = 0;
            roboCommandSubmitFromHome(commandUnit);
            roboBattleFlowSetState(2, queueSourceFile, 81);
            debugLogSourcePosition(queueSourceFile, 82, gQueueTargetSetMessage);
            return;
        }
        queueRunQueuedAttack(commandUnit);
        return;
    }
    switch ((u32) commandId) {
    case 5:
        queueCommitCharge(commandUnit);
        return;
    case 15:
        queueRunLookupAttack(commandUnit, 0);
        return;
    case 16:
        queueRunLookupAttack(commandUnit, 1);
        return;
    case 17:
        queueRunLookupAttack(commandUnit, 2);
        return;
    case 12:
        queueCommitWithMode(commandUnit, 1);
        return;
    case 13:
        queueCommitWithMode(commandUnit, 2);
        return;
    case 14:
        queueCommitWithMode(commandUnit, 3);
        return;
    case 1:
        queueSkipCurrent(commandUnit);
        return;
    case 18:
        queueRunItemAttack(commandUnit);
        return;
    case 4:
        queueCommitEscape(commandUnit);
        return;
    default:
        assertFailedWithFormat(gQueueZeroName, queueSourceFile, 132, gQueueInvalidPushFormat,
                      commandUnit->name, commandId);
        return;
    }
}

/* The command at commandIndex, or 0 when the index is past the end of the queue. */
s32 queueGetCurrent(BattleActor *commandUnit) {
    s32 commandIndex;
    s32 commandCount;

    commandCount = commandUnit->commandCount;
    if (commandCount > 0) {
        commandIndex = commandUnit->commandIndex;
        if (commandIndex < commandCount) {
            return commandUnit->commands[commandIndex];
        }
    }
    return 0;
}

/* Moves the command index one step on, up to the end of the queue. */
void queueAdvance(BattleActor *commandUnit) {
    s32 commandIndex;

    commandIndex = commandUnit->commandIndex;
    if (commandIndex < commandUnit->commandCount) {
        commandUnit->commandIndex = commandIndex + 1;
    }
}

void queueRestartWithValue(BattleActor *commandUnit, s32 commandId) {
    queueClearCommands(commandUnit);
    queuePush(commandUnit, commandId);
    queueAssertNotEmptyAndFlag(commandUnit);
}

void queuePush(BattleActor *commandUnit, s32 commandId) {
    RoboCommandInfo info;
    s32 commandCount;
    s32 *countPtr;

    if (commandUnit->commandCount >= (s32) (sizeof(commandUnit->commands) / sizeof(commandUnit->commands[0]))) {
        assertFailedWithFormat(gQueueCommandLimitAssert, queueSourceFile, 0xA8, gQueueCommandLimitAssertFormat,
                      commandUnit->name, commandId);
    }
    if (commandUnit->execRequested != 0) {
        /* JP: すでにbExecRequestが来ています。入力をスキップしました
         * EN: bExecRequest is already set; the input was skipped. */
        debugLogSourcePosition(queueSourceFile, 0xAB, "\244\271\244\307\244\313bExecRequest\244\254\315\350\244\306\244\244\244\336\244\271\241\243\306\376\316\317\244\362\245\271\245\255\245\303\245\327\244\267\244\336\244\267\244\277");
        return;
    }
    if ((u32) (commandId - ROBO_COMMAND_WEAPON_FIRST) < ROBO_COMMAND_WEAPON_COUNT) {
        queueGetCommandInfo(commandUnit, commandId, &info);
        if (info.hasTech == 0) {
            /* JP: %s cmd:%d 対応する技を持っていません。入力をスキップしました
             * EN: %s cmd:%d: the unit has no matching technique; the input was skipped. */
            debugLogSourcePosition(queueSourceFile, 0xB4, "%s cmd:%d \302\320\261\376\244\271\244\353\265\273\244\362\273\375\244\303\244\306\244\244\244\336\244\273\244\363\241\243\306\376\316\317\244\362\245\271\245\255\245\303\245\327\244\267\244\336\244\267\244\277", commandUnit->name, commandId);
            return;
        }
        if (info.affordable == 0) {
            /* JP: %s %s cost:%d エネルギーが足りません。入力をスキップしました
             * EN: %s %s cost:%d: not enough energy; the input was skipped. */
            debugLogSourcePosition(queueSourceFile, 0xB9, "%s %s cost:%d \245\250\245\315\245\353\245\256\241\274\244\254\302\255\244\352\244\336\244\273\244\363\241\243\306\376\316\317\244\362\245\271\245\255\245\303\245\327\244\267\244\336\244\267\244\277", commandUnit->name, info.name,
                          info.cost);
            return;
        }
    }
    /* Plain commands[commandCount++] (9 words) and the other plain increment forms (6 words or more) differ; the count
     * is updated through a pointer. */
    countPtr = &commandUnit->commandCount;
    commandCount = *countPtr;
    *countPtr = commandCount + 1;
    commandUnit->commands[commandCount] = commandId;
}

void queueSetPair(BattleActor *commandUnit, s32 commandTargetIndex, s32 secondarySlot) {
    commandUnit->commandTargetIndex = commandTargetIndex;
    commandUnit->secondarySlot = secondarySlot;
}

void queuePop(BattleActor *commandUnit) {
    s32 commandCount;

    commandCount = commandUnit->commandCount;
    if (commandCount > 0) {
        commandUnit->commandCount = commandCount - 1;
    }
}

void queueAssertNotEmptyAndFlag(BattleActor *commandUnit) {
    if (queueIsEmpty(commandUnit) != 0) {
        /* JP: コマンドが空なのに終了させようとしています
         * EN: Tried to end the command although the queue is empty. */
        debugLogSourcePosition(queueSourceFile, 0xD3, "\245\263\245\336\245\363\245\311\244\254\266\365\244\312\244\316\244\313\275\252\316\273\244\265\244\273\244\350\244\246\244\310\244\267\244\306\244\244\244\336\244\271");
    }
    commandUnit->execRequested = 1;
}

s32 queueIsEmpty(BattleActor *commandUnit) {
    return commandUnit->commandCount == 0;
}

s32 queueIsAtStart(BattleActor *commandUnit) {
    s32 isOnFirstCommand;

    isOnFirstCommand = 0;
    if (commandUnit->commandCount > 0) {
        isOnFirstCommand = commandUnit->commandIndex == 0;
    }
    return isOnFirstCommand;
}

s32 queueIsExhausted(BattleActor *commandUnit)
{
  return commandUnit->commandCount <= commandUnit->commandIndex;
}

s32 roboCommandSubmitQueued();

/* Submits the queued command to the attack sequence (roboCommandSubmitQueued), then sets flow state 2. */
void queueRunQueuedAttack(void) {
    extern s32 roboBattleFlowSetState(s32, const char *, s32);
    roboCommandSubmitQueued();
    roboBattleFlowSetState(2, queueSourceFile, 0xF2);
}

s32 roboCommandSubmitLookup();

/* Submits the weapon command looked up by index to the attack sequence (roboCommandSubmitLookup), then sets flow state 2. */
void queueRunLookupAttack(void) {
    extern s32 roboBattleFlowSetState(s32, const char *, s32);
    roboCommandSubmitLookup();
    roboBattleFlowSetState(2, queueSourceFile, 0xFA);
}

void roboActorModeStart(void *, s32);
void battleCameraShotSet(s32, void *, void *, const char *, s32);

/* Commits the Anima mode commands (ids 12 to 14): camera shot 0x16, voice 0x24, mode start, then flow state 3. */
void queueCommitWithMode(BattleActor *commandUnit, s32 commitMode) {
    extern void roboBattleFlowSetState(s32, const char *, s32);
    void *primaryUnit;
    primaryUnit = roboBattleUnitGet(commandUnit->targetSlot, queueSourceFile, 0x100);
    battleCameraShotSet(0x16, commandUnit, primaryUnit, queueSourceFile, 0x100);
    seStartDefaultVoice(0x24);
    roboActorModeStart(commandUnit, commitMode);
    publishEntryRecords();
    roboBattleFlowSetState(3, queueSourceFile, 0x108);
    queueAdvance(commandUnit);
}

/* The Charge command (id 5): plays voice 0x25, spawns the actor event 0x13, starts motion 3 and sets flow state 6. */
void queueCommitCharge(BattleActor *commandUnit) {
    extern s32 roboBattleFlowSetState(s32, const char *, s32);
    void *primaryUnit;

    seStartDefaultVoice(0x25);
    primaryUnit = roboBattleUnitGet(commandUnit->targetSlot, queueSourceFile, 0x112);
    battleCameraShotSet(0x16, commandUnit, primaryUnit, queueSourceFile, 0x112);
    battleActorFaceHome(commandUnit, 1);
    battleActorSpawnEvent(commandUnit, commandUnit, ROBO_EFFECT_CATEGORY, 0x13);
    battleActorStateSet(commandUnit, 3, 0, 0);
    roboBattleFlowSetState(6, queueSourceFile, 0x11B);
    queueAdvance(commandUnit);
}

void queueSkipCurrent(BattleActor *commandUnit) {
    extern s32 roboBattleFlowSetState(s32, const char *, s32);
    roboBattleFlowSetState(5, queueSourceFile, 0x123);
    queueAdvance(commandUnit);
}

s32 roboCommandSubmitSlot(void *);

/* Takes one item from the inventory, submits the item slot command to the attack sequence and sets flow state 2. */
void queueRunItemAttack(BattleActor *commandUnit) {
    extern s32 roboBattleFlowSetState(s32, const char *, s32);
    battleInventoryTakeOne(1, commandUnit->commandTargetIndex);
    roboCommandSubmitSlot(commandUnit);
    roboBattleFlowSetState(2, queueSourceFile, 0x131);
}

/* The Escape command (id 4): sets camera shot 0x1B and flow state 0xC, then moves the queue on. */
void queueCommitEscape(BattleActor *commandUnit) {
    extern void roboBattleFlowSetState(s32, const char *, s32);
    void *primaryUnit;
    primaryUnit = roboBattleUnitGet(commandUnit->targetSlot, queueSourceFile, 0x137);
    battleCameraShotSet(0x1B, commandUnit, primaryUnit, queueSourceFile, 0x137);
    battleActorFaceHome(commandUnit, 1);
    roboBattleFlowSetState(0xC, queueSourceFile, 0x13B);
    queueAdvance(commandUnit);
}

/* A command index below ROBO_COMMAND_INDEX_LIMIT with a slot number below 8 is a valid slot. */
s32 queueIsValidSlot(s32 commandIndex, u32 slotNumber) {
    s32 isValid;

    if ((commandIndex >= ROBO_COMMAND_INDEX_LIMIT) || (isValid = 1, ((slotNumber < 8U) == 0))) {
        isValid = 0;
    }
    return isValid;
}

/* True when the command index is below ROBO_COMMAND_INDEX_LIMIT and the slot is 8. Returning the && expression
 * itself differs by 6 words. */
s32 queueIsSlotEightCommand(s32 commandIndex, s32 slotNumber) {
    if (commandIndex < ROBO_COMMAND_INDEX_LIMIT && slotNumber == 8) {
        return 1;
    }
    return 0;
}

const int queueSlotValueIndices[4] = {
    1, 0, 2, 0
};

s16 queueGetSlotValue(BattleActor *commandUnit, s32 slotId) {
    BattleUnitSide *unitSide;
    BattleStats *stats;
    u32 parameterIndex;

    parameterIndex = slotId - ROBO_COMMAND_WEAPON_FIRST;
    if (parameterIndex >= ROBO_COMMAND_WEAPON_COUNT) {
        return 0;
    }
    unitSide = commandUnit->battleUnit;
    stats = 0;
    if (unitSide != 0) {
        stats = unitSide->stats;
    }
    return stats->weapons[queueSlotValueIndices[parameterIndex]];
}

s32 queueGetTechNumber(BattleActor *commandUnit, s32 commandId) {
    s16 *normalTechs;
    s32 techIndex;
    s32 slotValue;
    s16 *techEntry;
    EquipRecord *weapon;

    techIndex = -1;
    normalTechs = roboKeyTableEntryGet(commandUnit);
    if (normalTechs == 0) {
        assertFailed("pNorm", queueSourceFile, 0x166);
    }
    if (roboCurrentIsPlayer(commandUnit) != 0) {
        if (queueIsValidSlot(commandUnit->battleKey, commandId) != 0) {
            slotValue = queueGetSlotValue(commandUnit, commandId);
            if (slotValue != 0) {
                weapon = battleWeaponEntryGet(slotValue);
                if (weapon == 0) {
                    assertFailed("pWpnData", queueSourceFile, 0x170);
                }
                techIndex = weapon->techNumber - 1;
            }
        } else if (queueIsSlotEightCommand(commandUnit->battleKey, commandId) != 0) {
            techIndex = ROBO_NORMAL_TECH_COUNT - 1;
        }
    } else {
        techIndex = commandId - ROBO_COMMAND_WEAPON_FIRST;
    }
    /* Plain normalTechs[techIndex] compiled one word off (addu operand order); a local element pointer fixes the order. */
    if ((u32) techIndex < ROBO_NORMAL_TECH_COUNT) {
        techEntry = normalTechs + techIndex;
        return *techEntry;
    }
    return 0;
}

s32 roboCommandWeaponFirstGet(BattleActor *unusedActor) {
    return ROBO_COMMAND_WEAPON_FIRST;
}

s32 roboTechEnCost(BattleActor *commandUnit, CombatCommand *touchEntry);
extern const char gQueueUnknownNameText[];
extern const char gQueueOrzName[];

/* Fills info for a command: its tech number and cost (with the cost of the queued commands, so it is affordable when the
 * unit's ep covers both), then its name and second text from the slot value, the eight-command table or the chunked text. */
void queueGetCommandInfo(BattleActor *commandUnit, int commandId, RoboCommandInfo *commandDetails) {
    s32 techNumber;
    s32 sumCost;
    s32 totalCost;
    s32 weaponEntryId;
    s32 queueIndex;
    BattleUnitSide *unitSide;
    BattleStats *unitRecord;

    techNumber = queueGetTechNumber(commandUnit, commandId);
    memset(commandDetails, 0, sizeof(*commandDetails));
    if (techNumber == 0) {
        return;
    }
    sumCost = 0;
    for (queueIndex = 0; queueIndex < commandUnit->commandCount; queueIndex++) {
        sumCost += roboTechEnCost(
            commandUnit, roboTechGet(queueGetTechNumber(commandUnit, commandUnit->commands[queueIndex])));
    }
    commandDetails->hasTech = 1;
    commandDetails->cost = roboTechEnCost(commandUnit, roboTechGet(queueGetTechNumber(commandUnit, commandId)));
    totalCost = sumCost + commandDetails->cost;
    unitSide = commandUnit->battleUnit;
    unitRecord = unitSide != 0 ? unitSide->stats : 0;
    if (unitRecord->ep >= totalCost) {
        commandDetails->affordable = 1;
    }
    commandDetails->name = gQueueUnknownNameText;
    commandDetails->secondText = gQueueOrzName;
    if (queueIsValidSlot(commandUnit->battleKey, commandId) != 0) {
        weaponEntryId = queueGetSlotValue(commandUnit, commandId);
        if (weaponEntryId == 0) {
            return;
        }
        commandDetails->name = battleWeaponEntryTextGet(weaponEntryId, 0);
        commandDetails->secondText = battleChunkedEntryTextGet(techNumber, 0);
    } else if (queueIsSlotEightCommand(commandUnit->battleKey, commandId) != 0) {
        switch ((u32) commandUnit->battleKey) {
        case 13:
            commandDetails->name = stringTableEntryGet(98);
            break;
        case 15:
            commandDetails->name = stringTableEntryGet(99);
            break;
        case 14:
            commandDetails->name = stringTableEntryGet(100);
            break;
        case 16:
            commandDetails->name = stringTableEntryGet(101);
            break;
        default:
            break;
        }
        commandDetails->secondText = battleChunkedEntryTextGet(techNumber, 0);
    } else {
        commandDetails->name = battleChunkedEntryTextGet(techNumber, 0);
        commandDetails->secondText = battleChunkedEntryTextGet(techNumber, 1);
    }
}

const char gQueueUnknownNameText[8] = "dummy";

const char gQueueOrzName[8] = "orz";
