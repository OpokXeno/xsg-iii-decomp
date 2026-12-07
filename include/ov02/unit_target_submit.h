/* header_harvest: hand-maintained (the functions of ov02/unit_target_submit). */
#ifndef INCLUDE_OV02_UNIT_TARGET_SUBMIT_H
#define INCLUDE_OV02_UNIT_TARGET_SUBMIT_H

#include "ov02/unit_tbl.h"
#include "shared.h"

void unitCamShotAllFlagged(void);
void unitCamShotFinish(void);
void unitCamShotTargetIfSet(BattleUnit *targetBattleUnit);
void unitCamShotTargetLatched(BattleUnit *targetBattleUnit);
void unitCamShotTargetLatchedSecond(BattleUnit *targetBattleUnit);
void unitCamShotTargetPrimary(BattleUnit *targetBattleUnit);
void unitCamShotTargetSecondary(BattleUnit *targetBattleUnit);
void unitCamShotTargetTertiary(BattleUnit *targetBattleUnit);

#endif /* INCLUDE_OV02_UNIT_TARGET_SUBMIT_H */
