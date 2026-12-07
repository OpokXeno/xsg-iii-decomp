/* header_harvest: hand-maintained (the functions of ov02/exp_record). */
#ifndef INCLUDE_OV02_EXP_RECORD_H
#define INCLUDE_OV02_EXP_RECORD_H

#include "main/battle_shared.h"
#include "ov02/robo.h"
#include "shared.h"
#include "ov02/unit_tbl.h"
#include "ov02/battle_data_records.h"

/* Growth records of the party: learned ethers (slot flags), tech attacks (item flags), skills (flag bits) and special
 * attacks (action keys) of each character, skill points, levels and stat growth. */
void expRecordsInit(void);
ExpRecord *expRecordGet(s32 recordNumber);
s32 etherLearn(s32 recordNumber, s32 flagNumber);
s32 etherIsLearned(s32 recordNumber, s32 flagNumber);
s32 skillIsLearned(s32 recordNumber, s32 flagNumber);
s32 techAttackIsLearned(s32 recordNumber, s32 slotNumber);
s32 techAttackLearn(s32 recordNumber, s32 itemId);
s32 specialAttackLearn(s32 recordNumber, s32 ownerSlot);
s32 specialAttackIsLearned(s32 recordNumber, s32 ownerSlot);
void specialAttackUseCountIncrement(s32 recordNumber, s32 key);
/* Level of a use count or kill tally (thresholds 6, 15, 27, ...). */
s32 levelFromTally(s32 expPoints);
s32 slotLevelGet(s32 slotNumber);
s32 specialAttackLevelGet(s32 recordNumber, s32 key);
s32 expAdd(s32 key, s32 gain);
void growthApply(s32 key);
/* Adds skill points (ExpRecord.expPoints). */
void skillPointsAdd(s32 recordNumber, s32 pointsDelta);
s32 battleSlotAmountGet(BattleUnit *attacker, BattleUnit *unit, s32 slotNumber, s32 kind);
s32 skillLearn(s32 recordNumber, s32 flagNumber);
void battleSlotApply(BattleUnit *attacker, BattleUnit *unit, s32 slotNumber);
s32 battleGetRecordClass(BattleUnit *unit, BattleUnit *target, s32 slotNumber);
LearnGroupEntry *groupEntryApply(s32 key, s32 groupNumber);

#endif /* INCLUDE_OV02_EXP_RECORD_H */
