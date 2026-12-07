/* header_harvest: hand-maintained (the functions of ov02/battle_sef). */
#ifndef INCLUDE_OV02_BATTLE_SEF_H
#define INCLUDE_OV02_BATTLE_SEF_H

#include "ov02/robo.h"
#include "shared.h"
#include "ov02/unit_tbl.h"
#include "ov02/calc_hit.h"

s32 battleAttackCodeFromFlags(s32 attackFlags);
void unitSpawnSef(BattleUnit *battleUnit, s32 category, s32 event);
void unitSendAttackSefs(BattleUnit *battleUnit);
void unitRestartAttackSefs(BattleUnit *battleUnit);
void battleUnitRefreshActionCode(BattleUnit *battleUnit);
void unitUpdateStatSefs(BattleUnit *battleUnit);
void combatSessionSpawnSef(CombatSession *session);

#endif /* INCLUDE_OV02_BATTLE_SEF_H */
