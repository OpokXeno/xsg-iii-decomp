/* header_harvest: hand-maintained (the functions of ov02/battle_roster). */
#ifndef INCLUDE_OV02_BATTLE_ROSTER_H
#define INCLUDE_OV02_BATTLE_ROSTER_H

#include "ov02/unit_tbl.h"
#include "shared.h"

int battleStartBoostAward(void);
int reserveMembersGet(BattleUnit *unit, int *found);

#endif /* INCLUDE_OV02_BATTLE_ROSTER_H */
