/* header_harvest: hand-maintained (the special actions of the commands: Steal, the special sequences 0x41 to 0x44 and their prompts). */
#ifndef INCLUDE_OV02_BATTLE_SPECIAL_ACTION_H
#define INCLUDE_OV02_BATTLE_SPECIAL_ACTION_H

#include "ov02/calc_hit.h"
#include "ov02/unit_tbl.h"
#include "shared.h"

void battleSpecialActionArm(Combatant *unit);
s32 battleSpecialActionUpdate(Combatant *attacker);
void battleSpecialActionPromptArm(int handle);
s32 battleSpecialActionPromptConsume(void);
void battleUnitTrySteal(BattleUnit *battleUnit, int percent);
s32 battleStealMessageDone(void);

#endif /* INCLUDE_OV02_BATTLE_SPECIAL_ACTION_H */
