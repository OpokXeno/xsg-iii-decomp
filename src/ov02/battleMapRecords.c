#include "common.h"
#include "shared.h"
#include "ov02/battle_slot.h"
#include "ov02/battleMapRecords.h"

void battleSlotRelease();

/* Ends a task: the fade steps, screenFlashTick, screenFillEnd and msgObjRelease call it. It releases a task slot (battleSlotRelease), not the map table of this file. */
void battleTaskRelease(void *task)
{
    battleSlotRelease(task);
}

/* Bits of a slot record's flags word: 0x1 the claim bit of battleSlotClaim, 0x2 and 0x4 the update and draw sweep skip bits. */
/* The two-entry table of battle map records (MonsActorRecord, 0x60 bytes each); static, so its name cannot change in a STRICT copy (proposal: gBattleMapRecords). */


static CallbackSlot gBattleMapRecords[BATTLE_CALLBACK_SLOT_COUNT];

/* Clears both entries of the map record table (battleSlotClear on each). */
void battleMapRecordsClear(void)
{
    int i;

    for (i = 0; i < BATTLE_CALLBACK_SLOT_COUNT; i++) {
        battleSlotClear(&gBattleMapRecords[i]);
    }
}

/* Update sweep over the map record table: runs each entry's update unless flags has the update-skip bit. */
void battleMapRecordsUpdate(void)
{
    SlotCallback updateHook;
    int i;

    for (i = 0; i < BATTLE_CALLBACK_SLOT_COUNT; i++) {
        updateHook = gBattleMapRecords[i].updateHook;
        if (updateHook != 0 && !(gBattleMapRecords[i].claimAndSkipFlags & BATTLE_SLOT_SKIP_UPDATE)) {
            updateHook(&gBattleMapRecords[i]);
        }
    }
}

/* Draw sweep over the map record table: runs each entry's draw unless flags has the draw-skip bit. */
void battleMapRecordsDraw(void)
{
    SlotCallback drawHook;
    int i;

    for (i = 0; i < BATTLE_CALLBACK_SLOT_COUNT; i++) {
        drawHook = gBattleMapRecords[i].drawHook;
        if (drawHook != 0 && !(gBattleMapRecords[i].claimAndSkipFlags & BATTLE_SLOT_SKIP_DRAW)) {
            drawHook(&gBattleMapRecords[i]);
        }
    }
}

/* Claims the first free entry of the map record table: returns it, or 0 when both entries are claimed. */
CallbackSlot *battleMapRecordClaim(void)
{
    int i;

    for (i = 0; i < BATTLE_CALLBACK_SLOT_COUNT; i++) {
        if (battleSlotClaim(&gBattleMapRecords[i].claimAndSkipFlags)) {
            return &gBattleMapRecords[i];
        }
    }
    return 0;
}
