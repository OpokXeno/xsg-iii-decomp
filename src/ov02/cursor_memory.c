/*
 * The cursor memory of the battle command menus: for each party unit and each menu mode, the line and the entry number
 * where the cursor was left, so the menu opens there again. The options page can turn it off.
 */
#include "common.h"
#include "main/battle_shared.h"
#include "shared.h"
#include "ov02/battle_inventory.h"
#include "ov02/data_vpad.h"
#include "ov02/robo.h"
#include "ov02/cursor_memory.h"

/* Table size: one row per battle unit table slot (tblSlot), one column per menu mode. */
#define CURSOR_MEMORY_ROWS 3
#define CURSOR_MEMORY_MODES 5

extern CursorMemoryEntry gCursorMemory[CURSOR_MEMORY_ROWS][CURSOR_MEMORY_MODES];
extern CursorMemoryEntry gCursorMemorySharedEntry;
void *memset(void *destination, int value, unsigned int count);

/* Starts the virtual pad task, then clears the per-unit cursor memory table and the shared entry gCursorMemorySharedEntry. */
void cursorMemoryReset(void) {
    vpadTaskStart();
    memset(gCursorMemory, 0, sizeof(gCursorMemory));
    memset(&gCursorMemorySharedEntry, 0, sizeof(gCursorMemorySharedEntry));
}

/* gCursorMemoryOff is the "cursor memory" option of the options page: nonzero turns off the memory of the modes 1 to 4
 * (see cursorMemorySet). */
extern u8 gCursorMemoryOff;

s32 cursorMemoryIsEnabled(void)
{
    return gCursorMemoryOff == 0;
}

/* Remembers the line and entry number of the cursor of a unit in a menu mode. Mode 0 is always stored; mode 3 goes to the
 * shared entry gCursorMemorySharedEntry; modes 1, 2 and 4 are stored only while the cursor memory is enabled. Other modes are
 * ignored. */
void cursorMemorySet(BattleUnit *battleUnit, s32 menuMode, s32 line, s32 entryNumber)
{
    s32 slotRow = battleUnit->stats->tblSlot;

    if (battleUnit->stats->lookupKey >= BATTLE_UNIT_COUNT) {
        return;
    }
    if (menuMode == 0) {
        gCursorMemory[slotRow][menuMode].line = line;
        gCursorMemory[slotRow][menuMode].entryNumber = entryNumber;
    } else if (cursorMemoryIsEnabled() != 0) {
        switch (menuMode) {
        case 1:
        case 2:
        case 4:
            gCursorMemory[slotRow][menuMode].line = line;
            gCursorMemory[slotRow][menuMode].entryNumber = entryNumber;
            break;
        case 3:
            gCursorMemorySharedEntry.line = line;
            gCursorMemorySharedEntry.entryNumber = entryNumber;
            break;
        }
    }
}

extern CursorMemoryEntry gCursorMemoryEmptyEntry;

/* Returns the remembered cursor of a unit for a menu mode. Returns gCursorMemoryEmptyEntry when the unit is not in the table, when
 * the cursor memory is disabled (modes 1 to 4), or when mode 3 has no item left in the shared entry. */
CursorMemoryEntry *cursorMemoryGet(BattleUnit *battleUnit, s32 menuMode)
{
    s32 slotRow = battleUnit->stats->tblSlot;
    CursorMemoryEntry *sharedSlot;

    if (battleUnit->stats->lookupKey >= BATTLE_UNIT_COUNT) {
        return &gCursorMemoryEmptyEntry;
    }
    if (menuMode == 0) {
        return &gCursorMemory[slotRow][menuMode];
    }
    if (cursorMemoryIsEnabled() == 0) {
        return &gCursorMemoryEmptyEntry;
    }
    switch (menuMode) {
    case 1:
    case 2:
    case 4:
        return &gCursorMemory[slotRow][menuMode];
    case 3:
        sharedSlot = &gCursorMemorySharedEntry;
        if (battleItemCountGet(sharedSlot->entryNumber) <= 0) {
            return &gCursorMemoryEmptyEntry;
        }
        return sharedSlot;
    }
    return 0;
}

/* Clears the unit's row of the cursor memory table, but only while the memory is enabled. */
void cursorMemoryClearWhenEnabled(BattleUnit *menuUnit) {
    if ((menuUnit->stats->lookupKey < BATTLE_UNIT_COUNT) && (cursorMemoryIsEnabled() != 0)) {
        memset(gCursorMemory[menuUnit->stats->tblSlot], 0, sizeof(gCursorMemory[0]));
    }
}

/* Clears the unit's row of the cursor memory table, but only while the memory is disabled (the opposite of
 * cursorMemoryClearWhenEnabled). */
void cursorMemoryClearWhenDisabled(BattleUnit *menuUnit) {
    if ((menuUnit->stats->lookupKey < BATTLE_UNIT_COUNT) && (cursorMemoryIsEnabled() == 0)) {
        memset(gCursorMemory[menuUnit->stats->tblSlot], 0, sizeof(gCursorMemory[0]));
    }
}

CursorMemoryEntry gCursorMemoryEmptyEntry = { 0 };
