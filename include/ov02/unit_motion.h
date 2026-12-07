/* header_harvest: hand-maintained (the functions of ov02/unit_motion). */
#ifndef INCLUDE_OV02_UNIT_MOTION_H
#define INCLUDE_OV02_UNIT_MOTION_H

#include "shared.h"
#include "ov02/unit_tbl.h"
#include "ov02/calc_hit.h"
#include "main/xenoActor.h"
s32 unitActorKeyNext(BattleUnit *battleUnit);
void unitClearSlotCounters(BattleUnit *battleUnit);
void unitResetActor(struct XenoActor *actor);
void unitResetMotion(BattleUnit *battleUnit);
void unitSetMotionPhase(BattleUnit *battleUnit, s32 phase);
int unitSetupPhaseActor(BattleUnit *battleUnit, int selector);
void unitStartDeadMotion(BattleUnit *battleUnit);
s32 unitIsActorDone(BattleUnit *battleUnit);
void unitRefreshPhase(BattleUnit *battleUnit);
void unitSetModeMotion(BattleUnit *battleUnit, CombatCommand *command, s32 mode, s32 flag);

#endif /* INCLUDE_OV02_UNIT_MOTION_H */
