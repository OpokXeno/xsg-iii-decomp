/* header_harvest: hand-maintained (the functions of ov02/battle_target_pick). */
#ifndef INCLUDE_OV02_BATTLE_TARGET_PICK_H
#define INCLUDE_OV02_BATTLE_TARGET_PICK_H

#include "ov02/calc_hit.h"
#include "ov02/unit_tbl.h"
#include "shared.h"

void battleTargetPickLastBroken(BattleUnit *attacker, BattleCommand *targetChoice);
void battleTargetPickLastAtQuarter(BattleUnit *attacker, BattleCommand *targetChoice);
void battleTargetPickLowestBreak(BattleUnit *attacker, BattleCommand *targetChoice);
void battleTargetPickHighestHp(BattleUnit *attacker, BattleCommand *targetChoice);
void battleTargetPickHighestBreak(BattleUnit *attacker, BattleCommand *targetChoice);
void battleTargetPickLowestHp(BattleUnit *attacker, BattleCommand *targetChoice);
void battleTargetPickRandom(BattleUnit *attacker, BattleCommand *targetChoice);
void battleTargetPickRandomOrHighestHp(BattleUnit *attacker, BattleCommand *targetChoice);
void battleTargetPickRolledHighest(BattleUnit *attacker, BattleCommand *targetChoice);
void battleTargetPickRolledHighestOrLowest(BattleUnit *attacker, BattleCommand *targetChoice);
void targetPickMostSlots(BattleUnit *attacker, BattleCommand *targetChoice);
void targetPickRolled(BattleUnit *attacker, BattleCommand *targetChoice);

#endif /* INCLUDE_OV02_BATTLE_TARGET_PICK_H */
