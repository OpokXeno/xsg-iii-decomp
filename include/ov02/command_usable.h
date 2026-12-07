/* header_harvest: hand-maintained (the functions of ov02/command_usable). */
#ifndef INCLUDE_OV02_COMMAND_USABLE_H
#define INCLUDE_OV02_COMMAND_USABLE_H

#include "ov02/unit_tbl.h"
#include "shared.h"

s32 unitTechAttackUsable(BattleUnit *battleUnit, s32 itemNumber);
s32 unitItemUsable(BattleUnit *battleUnit, s32 statNumber);
s32 unitEtherUsable(BattleUnit *battleUnit, s32 slotNumber);
s32 unitSpecialAttackUsable(BattleUnit *battleUnit, s32 actionNumber);

#endif /* INCLUDE_OV02_COMMAND_USABLE_H */
