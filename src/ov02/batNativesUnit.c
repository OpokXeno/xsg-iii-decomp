/*
 * Battle overlay original TU 31: 0x00a8c5e8..0x00a8cfb0 (21 script natives of the "bat" module that work on battle units: thinking, targets, parameters, status, boost)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/battle_target_pick.h"
#include "ov02/calc_hit.h"
#include "ov02/battle_think.h"
#include "ov02/exp_record.h"
#include "ov02/battleMapRecord.h"
#include "ov02/robo.h"
#include "ov02/unit_tbl.h"
#include "ov02/battle_stat_flags.h"
#include "ov02/battle_action_pick.h"
#include "ov02/battle_advance.h"
#include "ov02/battle_turn_order.h"

/* Target pick kinds of batTgtGet (the case of pickKind selects the battleTargetPick* function). */
#define TARGET_PICK_RANDOM 0
#define TARGET_PICK_HIGHEST_BREAK 1
#define TARGET_PICK_HIGHEST_HP 2
#define TARGET_PICK_LOWEST_HP 3
#define TARGET_PICK_MOST_SLOTS 4
#define TARGET_PICK_LAST_BROKEN 5
#define TARGET_PICK_LAST_AT_QUARTER 6
#define TARGET_PICK_LOWEST_BREAK 7

s32 vmArgGet(s32 vm, s32 index);
/* Script native thinkG: starts the unit's thinking (unitThinkStart) for the unit named by argument 1; returns 1. */
s32 batThinkG(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    unitThinkStart(battleUnit);
    return 1;
}

/* Script native thinkDmgG: runs unitThinkBoost (the thinking after damage) for the unit named by argument 1; returns 1. */
s32 batThinkDmgG(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    unitThinkBoost(battleUnit);
    return 1;
}

/* Script native thinkSet: runs the unit's command. A linked command goes to targetPickLinked; otherwise the command is checked with unitCommandUsable and dispatched. Sends the end of the thinking and returns the result. */
s32 batThinkSet(s32 vm) {
    BattleCommand command;
    BattleUnit *battleUnit;
    s32 result;

    result = 1;
    battleUnit = unitTblEntryGet(vmArgGet(vm, 1));
    command.kind = vmArgGet(vm, 2);
    command.argument = vmArgGet(vm, 3);
    command.target = vmArgGet(vm, 4);
    if (calcStatGet(battleUnit, 0, 2) != 0) {
        targetPickLinked(battleUnit, &command);
    } else {
        result = unitCommandUsable(battleUnit, &command);
        if (result == 0) {
            return result;
        }
        thinkDispatch(battleUnit, &command);
    }
    thinkSendEnd(battleUnit);
    return result;
}

/* Script native tgtGet: picks a target for the unit (argument 1) with the pick kind of argument 2 (TARGET_PICK_*); returns 0 for an unknown kind. */
s32 batTgtGet(s32 vm) {
    BattleUnit *unit;
    s32 pickKind;
    BattleCommand choice;

    unit = unitTblEntryGet(vmArgGet(vm, 1));
    pickKind = vmArgGet(vm, 2);
    switch (pickKind) {
    case TARGET_PICK_RANDOM:
        battleTargetPickRandom(unit, &choice);
        return choice.target;
    case TARGET_PICK_HIGHEST_BREAK:
        battleTargetPickHighestBreak(unit, &choice);
        return choice.target;
    case TARGET_PICK_HIGHEST_HP:
        battleTargetPickHighestHp(unit, &choice);
        return choice.target;
    case TARGET_PICK_LOWEST_HP:
        battleTargetPickLowestHp(unit, &choice);
        return choice.target;
    case TARGET_PICK_MOST_SLOTS:
        targetPickMostSlots(unit, &choice);
        return choice.target;
    case TARGET_PICK_LAST_BROKEN:
        battleTargetPickLastBroken(unit, &choice);
        return choice.target;
    case TARGET_PICK_LAST_AT_QUARTER:
        battleTargetPickLastAtQuarter(unit, &choice);
        return choice.target;
    case TARGET_PICK_LOWEST_BREAK:
        battleTargetPickLowestBreak(unit, &choice);
        return choice.target;
    }
    return 0;
}

/* Script native tgtBicGet: finds a unit for the lookup key of argument 2. Argument 3 selects side 2 (the lookup key match, returns its table slot) or the other units (a random slot among them); returns -1 when none is found. */
s32 batTgtBicGet(s32 vm)
{
    s32 tblSlots[8];
    BattleUnit **units[1];
    BattleUnit *unit;
    s32 lookupKey;
    s32 count;
    s32 candidateCount;
    s32 i;

    unitTblEntryGet(vmArgGet(vm, 1));
    lookupKey = vmArgGet(vm, 2);
    if (vmArgGet(vm, 3) != 0) {
        count = unitTblGet(2, units);
        for (i = 0; i < count; i++) {
            unit = units[0][i];
            if (unit != 0 && !(unit->targetingFlags & BATTLE_UNIT_UNTARGETABLE) && unit->stats->lookupKey == lookupKey) {
                return unit->stats->tblSlot;
            }
        }
    } else {
        candidateCount = 0;
        count = unitTblGet(lookupKey >= BATTLE_UNIT_COUNT, units);
        for (i = 0; i < count; i++) {
            unit = units[0][i];
            if (unit != 0 && !(unit->targetingFlags & BATTLE_UNIT_UNTARGETABLE) && unit->stats->lookupKey != lookupKey) {
                tblSlots[candidateCount++] = unit->stats->tblSlot;
            }
        }
        if (candidateCount > 0) {
            return tblSlots[rnd(candidateCount - 1)];
        }
    }
    return -1;
}

/* Script native tgtBicOnlyChk: returns 0 when a targetable unit of the side named by argument 2 has another lookup key, otherwise 1. */
s32 batTgtBicOnlyChk(s32 vm)
{
    BattleUnit *unit;
    BattleUnit **table;
    s32 lookupKey;
    s32 count;
    s32 i;

    unitTblEntryGet(vmArgGet(vm, 1));
    lookupKey = vmArgGet(vm, 2);
    count = unitTblGet(lookupKey >= BATTLE_UNIT_COUNT, &table);
    for (i = 0; i < count; i++)
    {
        unit = table[i];
        if (unit != 0 && (unit->targetingFlags & BATTLE_UNIT_UNTARGETABLE) == 0)
        {
            if (unit->stats->lookupKey != lookupKey)
            {
                return 0;
            }
        }
    }
    return 1;
}

/* Script native unitParaGet: unitParaFieldGet(unitIndex, fieldId) on the two arguments. The function is declared void, but the value of the call is left in the return register and reaches the script. */
void batUnitParaGet(s32 vm) {
    s32 unitIndex;
    s32 fieldId;

    unitIndex = vmArgGet(vm, 1);
    fieldId = vmArgGet(vm, 2);
    unitParaFieldGet(unitIndex, fieldId);
}

/* Script native unitParaSet: unitParaFieldSet(unitIndex, fieldId, fieldValue) on arguments 1 to 3; returns 1. */
s32 batUnitParaSet(s32 vm) {
    s32 unitIndex;
    s32 fieldId;
    s32 fieldValue;

    unitIndex = vmArgGet(vm, 1);
    fieldId = vmArgGet(vm, 2);
    fieldValue = vmArgGet(vm, 3);
    unitParaFieldSet(unitIndex, fieldId, fieldValue);
    return 1;
}

/* Script native tecParaGet: reads combatCommandFieldSelect to the command pointer (argument 1) with the field of argument 2. */
void batTecParaGet(s32 vm) {
    s32 command;
    s32 field;

    command = vmArgGet(vm, 1);
    field = vmArgGet(vm, 2);
    combatCommandFieldSelect((CombatCommand *) command, field);
}

/* Script native partyParaGet: boostGaugeGetField(gaugeIndex, gaugeFieldId) on arguments 1 and 2; the value reaches the script (declared void, value left in the return register). */
void batPartyParaGet(s32 vm) {
    s32 gaugeIndex;
    s32 gaugeFieldId;

    gaugeIndex = vmArgGet(vm, 1);
    gaugeFieldId = vmArgGet(vm, 2);
    boostGaugeGetField(gaugeIndex, gaugeFieldId);
}

/* Script native partyParaSet: boostGaugeSetField on arguments 1 to 3; returns 1. */
s32 batPartyParaSet(s32 vm) {
    s32 gaugeIndex;
    s32 gaugeFieldId;
    s32 gaugeByteValue;

    gaugeIndex = vmArgGet(vm, 1);
    gaugeFieldId = vmArgGet(vm, 2);
    gaugeByteValue = vmArgGet(vm, 3);
    boostGaugeSetField(gaugeIndex, gaugeFieldId, gaugeByteValue);
    return 1;
}

/* Script native thinkChk: checks the command given by arguments 2 and 3 for the unit of argument 1 (unitCommandUsable); the value reaches the script (declared void, value left in the return register). */
void batThinkChk(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    BattleCommand command;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    command.kind = vmArgGet(vm, 2);
    command.argument = vmArgGet(vm, 3);
    unitCommandUsable(battleUnit, &command);
}

/* Script native statGet: calcStatRowMask for the unit of argument 1 and the row of argument 2; the value reaches the script (declared void, value left in the return register). */
void batStatGet(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 statRow;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    statRow = vmArgGet(vm, 2);
    calcStatRowMask(battleUnit, statRow);
}

/* Script native statSet: calcStatSet on the unit of argument 1 with the row of argument 2 and the mask of argument 3; returns 1. */
s32 batStatSet(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 statRow;
    s32 statMask;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    statRow = vmArgGet(vm, 2);
    statMask = vmArgGet(vm, 3);
    calcStatSet(battleUnit, statRow, statMask);
    return 1;
}

/* Script native statClr: calcStatReset (clears the mask) on the unit of argument 1 with the row of argument 2 and the mask of argument 3; returns 1. */
s32 batStatClr(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 statRow;
    s32 statMask;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    statRow = vmArgGet(vm, 2);
    statMask = vmArgGet(vm, 3);
    calcStatReset(battleUnit, statRow, statMask);
    return 1;
}

/* Script native boost: calcBoostChk on the unit of argument 1 with the level mode of argument 2; when it applies, unitBoostApply runs. Returns its result. */
s32 batBoost(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 levelMode;
    s32 effectApplied;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    levelMode = vmArgGet(vm, 2);
    effectApplied = calcBoostChk(battleUnit, levelMode);
    if (effectApplied != 0) {
        unitBoostApply(battleUnit, levelMode);
    }
    return effectApplied;
}

/* Script native boostChk: calcBoostChk on the unit of argument 1 with the level mode of argument 2, without applying it; the value reaches the script (declared void). */
void batBoostChk(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 levelMode;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    levelMode = vmArgGet(vm, 2);
    calcBoostChk(battleUnit, levelMode);
}

/* Script native boostAct: returns 1 when the unit of argument 1 has targetingFlags bit 0x800 set, otherwise 0. */
s32 batBoostAct(s32 vm)
{
    s32 battleUnitIndex;

    battleUnitIndex = vmArgGet(vm, 1);
    if ((unitTblEntryGet(battleUnitIndex)->targetingFlags & 0x800) != 0)
    {
        return 1;
    }
    return 0;
}

/* Script native statBadProtect: clears (argument 3 is 0) or sets the mask of argument 2 in the stats word unk_24 of the unit of argument 1; returns 1. */
s32 batStatBadProtect(s32 vm)
{
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 statBitMask;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    statBitMask = vmArgGet(vm, 2);
    if (vmArgGet(vm, 3) == 0)
    {
        battleUnit->stats->unk_24 &= ~statBitMask;
    }
    else
    {
        battleUnit->stats->unk_24 |= statBitMask;
    }
    return 1;
}

/* Script native spAdd: skillPointsAdd(recordNumber, pointsDelta) with arguments 1 and 2; returns 1. */
s32 batSpAdd(s32 vm) {
    s32 recordNumber;
    s32 pointsDelta;

    recordNumber = vmArgGet(vm, 1);
    pointsDelta = vmArgGet(vm, 2);
    skillPointsAdd(recordNumber, pointsDelta);
    return 1;
}

/* Script native rnd: a random number below argument 1; the value reaches the script (declared void, value left in the return register). */
void batRnd(s32 vm) {
    s32 randomLimit;

    randomLimit = vmArgGet(vm, 1);
    rnd(randomLimit);
}
