#include "common.h"
#include "shared.h"
#include "ov02/battle_slot.h"
#include "ov02/unit_side_table.h"
#include "ov02/battle_task.h"
#include "ov02/battleMapRecords.h"

void unitSideClearAll(void);
void dataObjResetAll(void);

#define OBJ_SLOT_COUNT 64         /* slots in objSlotTable */

/* Bits of a unit side slot's claimAndSkipFlags word: the claim bit of battleSlotClaim, 0x2 and 0x4 the update and draw skip bits. */
#define UNIT_SIDE_SKIP_UPDATE 0x2
#define UNIT_SIDE_SKIP_DRAW 0x4

struct ObjSlot;

/* One 0xB0-byte slot of the 64-slot table objSlotTable.
 * claimAndSkipFlags bit 0x1: in use (the claim in objSlotAlloc sets it, battleSlotClear clears the word);
 * bit 0x2 skips the update pass (objSlotRunUpdate), bit 0x4 skips the draw pass (objSlotRunDraw). */
struct ObjSlot {
    int claimAndSkipFlags;
    void (*update)(struct ObjSlot *);  /* +0x04: first callback, run by the update pass */
    void (*draw)(struct ObjSlot *);    /* +0x08: second callback, run by the draw pass */
    unsigned char unmodeled_0c[0xA4];
};

extern struct ObjSlot objSlotTable[OBJ_SLOT_COUNT];
void objSlotClearAll(void);
void battleSlotRelease();
struct BattleUnit;

/*
 * Releases one battle map record slot (battleMapRecordRelease): the only caller is battleMapRelease (battleMapRecord.c), which calls it
 * before it releases the actor. It takes no argument, so battleSlotRelease frees whatever slot the caller left in the argument
 * register (the record being released). Same body as the other release wrappers.
 */
void battleMapRecordRelease(void)
{
    battleSlotRelease();
}

/* Entries in the unit side table gUnitSideSlotTable (the unit-side slots of the battle units). */
#define UNIT_SIDE_COUNT 9

struct UnitSideSlot {
    int claimAndSkipFlags;
    void (*update)(struct UnitSideSlot *);
    void (*draw)(struct UnitSideSlot *);
    unsigned char unmodeled_0c[0x304];
};

static struct UnitSideSlot gUnitSideSlotTable[UNIT_SIDE_COUNT];

/* Clears every unit side slot (battleSlotClear on each). */
void unitSideClearAll(void)
{
    int i;

    for (i = 0; i < UNIT_SIDE_COUNT; i++) {
        battleSlotClear(&gUnitSideSlotTable[i]);
    }
}

/* Update sweep over the unit side table: runs each slot's update unless flags & UNIT_SIDE_SKIP_UPDATE. */
void unitSideRunUpdate(void)
{
    struct UnitSideSlot *unitSideSlot;
    int i;

    unitSideSlot = gUnitSideSlotTable;
    for (i = 0; i < UNIT_SIDE_COUNT; i++) {
        if (unitSideSlot->update != 0 && !(unitSideSlot->claimAndSkipFlags & UNIT_SIDE_SKIP_UPDATE)) {
            unitSideSlot->update(unitSideSlot);
        }
        unitSideSlot++;
    }
}

/* Draw sweep over the unit side table: runs each slot's draw unless flags & UNIT_SIDE_SKIP_DRAW. */
void unitSideRunDraw(void)
{
    struct UnitSideSlot *unitSideSlot;
    int i;

    unitSideSlot = gUnitSideSlotTable;
    for (i = 0; i < UNIT_SIDE_COUNT; i++) {
        if (unitSideSlot->draw != 0 && !(unitSideSlot->claimAndSkipFlags & UNIT_SIDE_SKIP_DRAW)) {
            unitSideSlot->draw(unitSideSlot);
        }
        unitSideSlot++;
    }
}

/* Claims the first free unit side slot and returns it as a unit, or 0 when all slots are claimed. */
BattleUnit *unitSideClaim(void)
{
    struct UnitSideSlot *unitSideSlot;
    int i;

    unitSideSlot = gUnitSideSlotTable;
    for (i = 0; i < UNIT_SIDE_COUNT; i++) {
        if (battleSlotClaim(&unitSideSlot->claimAndSkipFlags)) {
            return (BattleUnit *) unitSideSlot;
        }
        unitSideSlot++;
    }
    return 0;
}

/* Releases the unit side slot of a unit (unitRemove calls it). */
void unitSideRelease(struct BattleUnit *battleUnit) {
    battleSlotRelease(battleUnit);
}

void unitSideClearAll(void);

/* Clears the task table, the battle map record table and the unit side table. */
void battleClearTaskAndSlotTables(void)
{
    battleTaskClearAll();
    battleMapRecordsClear();
    unitSideClearAll();
}

/* battleResetCallbacksAndTables: clears the two-slot callback table of battle_slot.c, then every table (battleClearTaskAndSlotTables). */
void battleResetCallbacksAndTables(void) {
    battleCallbackSlotsClear();
    battleClearTaskAndSlotTables();
}

void unitSideRunUpdate(void);

/*
 * Per-frame update of every table (callback slots, tasks, map records and unit side slots), called once a frame by
 * battleSceneLoop (battleMapRecord.c).
 */
void battleRunUpdateAll(void)
{
    battleCallbackSlotsRunUpdate();
    battleTaskRunUpdate();
    battleMapRecordsUpdate();
    unitSideRunUpdate();
}

void unitSideRunDraw(void);

/* Draw pass over every table, in the order the map record, unit side and task sweeps run. */
void battleRunDrawAll(void)
{
    battleMapRecordsDraw();
    unitSideRunDraw();
    battleTaskRunDraw();
}
