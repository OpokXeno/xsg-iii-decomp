/* header_harvest: hand-maintained (the functions of ov02/battle_action_state). */
#ifndef INCLUDE_OV02_BATTLE_ACTION_STATE_H
#define INCLUDE_OV02_BATTLE_ACTION_STATE_H

#include "ov02/calc_hit.h"
#include "shared.h"
#include "ov02/unit_tbl.h"

void combatSessionSetupChain(CombatSession *state);
void battleStateEnterStep2(CombatSession *session);
void battleStateEnterStep3(CombatSession *session);
void unitShowTurnDamage(BattleUnit *unit, s32 value, s32 mode);
void unitPayCommandCost(BattleUnit *unit, BattleCommand *request);
void battleActionBlockStart(CombatSession *session);

#endif /* INCLUDE_OV02_BATTLE_ACTION_STATE_H */
