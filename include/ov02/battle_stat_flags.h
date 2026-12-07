/* header_harvest: hand-maintained (the functions of ov02/battle_stat_flags). */
#ifndef INCLUDE_OV02_BATTLE_STAT_FLAGS_H
#define INCLUDE_OV02_BATTLE_STAT_FLAGS_H

#include "ov02/unit_tbl.h"
#include "shared.h"
#include "ov02/calc_hit.h"

s32 statCodeFromIndex(s32 statNumber);
s32 statFlagBitIndex(u32 mask);
void calcStatSetBit(BattleUnit *battleUnit, s32 row, s32 statMask, s32 bitIndex);
void calcStatClearBit(BattleUnit *battleUnit, s32 row, s32 statMaskUnused, s32 bitIndex);
/* Auto-revive of the defeated units that carry a revive status (row 1, bits 1 and 2). */
void battleUnitsAutoRevive(void);

void unitTurnEndDrains(BattleUnit *battleUnit, CombatTarget *target);
int calcStatGet(BattleUnit *battleUnit, int row, int statMask);
void calcStatReset(BattleUnit *battleUnit, int row, int statMask);
s32 calcStatRowMask(BattleUnit *battleUnit, s32 row);
void calcStatSet(BattleUnit *unit, s32 row, s32 statMask);
void calcStatTurn(BattleUnit *battleUnit);

#endif /* INCLUDE_OV02_BATTLE_STAT_FLAGS_H */
