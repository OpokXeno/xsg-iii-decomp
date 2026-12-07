/* header_harvest: hand-maintained (the functions of ov02/target_queue). */
#ifndef INCLUDE_OV02_TARGET_QUEUE_H
#define INCLUDE_OV02_TARGET_QUEUE_H

#include "ov02/robo.h"
#include "shared.h"
#include "ov02/unit_tbl.h"
#include "ov02/calc_hit.h"

void targetQueueClear(void);
void targetQueueShow(BattleUnit *unit);
BattleUnit *targetQueuePeekNext(BattleUnit *unit);
void targetQueueNoOp(void);
BattleUnit *targetQueueCursorTarget(BattleUnit *unit);
void targetQueueBuild(BattleUnit *unit, CombatCommand *entry);

#endif /* INCLUDE_OV02_TARGET_QUEUE_H */
