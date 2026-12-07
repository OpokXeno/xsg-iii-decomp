/*
 * The Boost rolls of the units: a roll that gives the Boost when the check allows it, the roll by the kind bits of the enemy
 * entry, and an empty hook.
 */
#include "common.h"
#include "ov02/calc_hit.h"
#include "ov02/battleMapRecord.h"
#include "ov02/unit_tbl.h"
#include "ov02/battle_advance.h"
#include "ov02/battle_turn_order.h"
#include "ov02/battle_boost_roll.h"
#include "ov02/battle_data_records.h"
#include "ov02/battle_think.h"

/* The kind bits of the first halfword of a short entry (battleEnemyFlagsGet). */
#define SHORT_ENTRY_KIND_MASK 0xF00

/* Rolls percent once; on success, when calcBoostChk allows it, the owner gets the Boost (column 1) and thinks the
 * Boost pose command (kind 0x19, argument 0x1E). */
void unitRollBoost(BattleUnit *owner, s32 percent) {
    BattleCommand boostCommand;

    if ((battleRollPercent(percent) != 0) && (calcBoostChk(owner, 1) != 0)) {
        unitBoostApply(owner, 1);
        boostCommand.kind = 0x19;
        boostCommand.argument = 0x1E;
        thinkDispatch(owner, &boostCommand);
    }
}

/* Rolls percent once; on success, when calcBoostChk allows it, the unit gets the Boost (column 1). */
void unitRollChanceApply(BattleUnit *battleUnit, s32 percent) {
    if ((battleRollPercent(percent) != 0) && (calcBoostChk(battleUnit, 1) != 0)) {
        unitBoostApply(battleUnit, 1);
    }
}

/* An empty hook: the function exists in the table and does nothing. */
void battleUnitBoostHookEmpty(BattleUnit *battleUnit) {

}

/* Takes the kind bits (SHORT_ENTRY_KIND_MASK) of the unit's short entry: 0x400 rolls 20 percent, 0x500 rolls 50
 * percent, other kinds do nothing. */
void unitRollBoostByEntry(BattleUnit *battleUnit) {
    s16 *shortEntry;
    s16 entryKind;

    shortEntry = battleEnemyFlagsGet(battleUnit->stats->lookupKey);
    entryKind = shortEntry[0];
    switch (entryKind & SHORT_ENTRY_KIND_MASK) {
    case 0x400:
        unitRollChanceApply(battleUnit, 0x14);
        return;
    case 0x500:
        unitRollChanceApply(battleUnit, 0x32);
        break;
    }
}
