/* header_harvest: hand-maintained (the functions of ov02/unit_cmd). */
#ifndef INCLUDE_OV02_UNIT_CMD_H
#define INCLUDE_OV02_UNIT_CMD_H

#include "ov02/unit_tbl.h"
#include "ov02/command_queue.h"
#include "main/saveScreen.h"
#include "shared.h"

void unitReleaseResources(BattleUnit *battleUnit);
int unitCommandQueueDone(BattleUnit *battleUnit);
void unitCommandQueueReset(BattleUnit *battleUnit);
void unitCommandQueuePush(BattleUnit *battleUnit, BattleUnitCommand *command);
void unitClearDrawFlagTree(BattleUnit *battleUnit);
BattleUnit *unitEnemyCreate(int id);
BattleUnit *unitPlayerCreate(int id);
void unitSetChildFlags(BattleUnit *battleUnit);
void unitSetDrawFlagTree(BattleUnit *battleUnit);
void unitSetFacing(BattleUnit *battleUnit, f32 rotationY);
void unitSetPositionPercent(BattleUnit *battleUnit, s32 xPercent, s32 zPercent);
void unitSetTargetPercent(BattleUnit *battleUnit, s32 targetXPercent, s32 targetZPercent);
void unitSnapActorToTarget(BattleUnit *battleUnit);

#endif /* INCLUDE_OV02_UNIT_CMD_H */
