/* header_harvest: hand-maintained (the functions of ov02/calc). */
#ifndef INCLUDE_OV02_CALC_H
#define INCLUDE_OV02_CALC_H

#include "main/battle_shared.h"
#include "shared.h"
#include "ov02/robo.h"
#include "ov02/unit_tbl.h"

void battleEntryClearPools(void);
void calcPara2Org(void);

void battleEntryCopy(BattleStats *keySlot, BattleStats *ownerPoolEntry);
BattleStats *battleEntryAcquire(void *unused, int key);
int battleEntryRelease(BattleUnit *owner);
void calcPara2OrgSub(BattleUnit *owner);
void unitSideInitEntry(BattleUnit *owner, s32 key);
BattleStats *battleEntryFindByKey(int key);
BattleStats *battleEntrySlot(int key);
BattleUnit *unitSideGet(s32 unitId);
BattleUnit *unitSideTouch(s32 unitId);

#endif /* INCLUDE_OV02_CALC_H */
