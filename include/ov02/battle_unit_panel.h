/* header_harvest: hand-maintained (the functions of ov02/battle_unit_panel). */
#ifndef INCLUDE_OV02_BATTLE_UNIT_PANEL_H
#define INCLUDE_OV02_BATTLE_UNIT_PANEL_H

#include "ov02/robo.h"
#include "ov02/unit_tbl.h"
#include "shared.h"

void sceneEnableBlockFlags(void);
void sceneDisableBlockFlags(void);
void sceneActorResetFlags(BattleUnit *sceneUnit);
void sceneResetBlockFlags(void);
void sceneRunDefault(BattleUnit *unit);
void sceneResetAndRun(BattleUnit *unit);

#endif /* INCLUDE_OV02_BATTLE_UNIT_PANEL_H */
