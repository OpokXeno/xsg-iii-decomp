/* header_harvest: hand-maintained (the functions of ov02/battle_menu). */
#ifndef INCLUDE_OV02_BATTLE_MENU_H
#define INCLUDE_OV02_BATTLE_MENU_H

#include "ov02/unit_tbl.h"
#include "shared.h"
#include "ov02/calc_hit.h"

void vpadArtsMenuClose(void);
void vpadEtherMenuClose(void);
void vpadBattleItemMenuClose(void);
void vpadActionMenuClose(void);
void vpadReserveMenuClose(void);
void vpadSmallMenuClose(void);
void vpadArtsMenuBuild(BattleUnit *battleUnit);
void buildSmallSlotTable(BattleUnit *battleUnit);
void unitShowCommandName(BattleUnit *battleUnit, s32 slotIndex, CombatCommand *action);
void vpadActionMenuBuild(BattleUnit *battleUnit);
void vpadBattleItemMenuBuild(BattleUnit *battleUnit);
void vpadReservePanelsUpdate(BattleUnit *battleUnit);
void vpadEtherMenuBuild(BattleUnit *battleUnit);
s8 vpadEtherMenuSelect(BattleUnit *battleUnit);
s32 activeSlotGetNumber(BattleUnit *unit);
s32 activeSlotGetValue(BattleUnit *unit);
s8 vpadActionMenuSelect(BattleUnit *unit);
s8 vpadBattleItemMenuSelect(BattleUnit *unit);
s8 vpadArtsMenuSelect(BattleUnit *unit);

#endif /* INCLUDE_OV02_BATTLE_MENU_H */
