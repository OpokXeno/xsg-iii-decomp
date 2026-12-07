/* header_harvest: hand-maintained (the functions of ov02/mons_slot_run). */
#ifndef INCLUDE_OV02_BATTLEMAPRECORDS_H
#define INCLUDE_OV02_BATTLEMAPRECORDS_H

#include "ov02/battle_slot.h"

#include "shared.h"

void battleTaskRelease(void *task);
void battleMapRecordsClear(void);
void battleMapRecordsDraw(void);
void battleMapRecordsUpdate(void);
CallbackSlot *battleMapRecordClaim(void);

#endif /* INCLUDE_OV02_BATTLEMAPRECORDS_H */
