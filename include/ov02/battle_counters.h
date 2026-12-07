/* header_harvest: hand-maintained (the functions of ov02/battle_counters). */
#ifndef INCLUDE_OV02_BATTLE_COUNTERS_H
#define INCLUDE_OV02_BATTLE_COUNTERS_H

#include "main/battle_shared.h"
#include "shared.h"
#include "ov02/calc_hit.h"
#include "ov02/unit_tbl.h"

void battleCountersClear(void);
BattleCounterBlock *battleCountersGet(void);
void counterBlockIncrementBoost(void);
void counterBlockIncrementById(s32 counterId);
void battleCountersAddAction(BattleUnit *actorUnit, CombatCommand *command, s32 id);

#endif /* INCLUDE_OV02_BATTLE_COUNTERS_H */
