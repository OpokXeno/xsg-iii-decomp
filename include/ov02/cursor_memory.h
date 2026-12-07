/* header_harvest: hand-maintained (the functions of ov02/targeting_slot). */
#ifndef INCLUDE_OV02_CURSOR_MEMORY_H
#define INCLUDE_OV02_CURSOR_MEMORY_H

#include "ov02/robo.h"
#include "shared.h"
#include "ov02/unit_tbl.h"

/* Cursor memory: where the cursor of a command menu of a unit was left, the line and the entry number on it. */
typedef struct CursorMemoryEntry {
    s32 line;                           /* +0x00 */
    s32 entryNumber;                    /* +0x04 */
} CursorMemoryEntry;

void cursorMemoryReset(void);
void cursorMemoryClearWhenEnabled(BattleUnit *targetingUnit);
void cursorMemoryClearWhenDisabled(BattleUnit *targetingUnit);
void cursorMemorySet(BattleUnit *unit, s32 mode, s32 first, s32 second);
CursorMemoryEntry *cursorMemoryGet(BattleUnit *unit, s32 mode);

/* Menu modes: the mode argument of the cursor memory functions (cursorMemoryGet and cursorMemorySet), and the cases of
 * unitShowCommandName. */
#define BATTLE_MENU_ITEM 1
#define BATTLE_MENU_SLOT 2
#define BATTLE_MENU_BATTLE_SLOT 3
#define BATTLE_MENU_ACTION 4

#endif /* INCLUDE_OV02_CURSOR_MEMORY_H */
