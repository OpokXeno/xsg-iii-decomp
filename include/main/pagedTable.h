/* header_harvest: hand-maintained (owner header of main/tu185; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_PAGEDTABLE_H
#define INCLUDE_MAIN_PAGEDTABLE_H

/* Types owned by main/tu185 and shared with other TUs: PagedTable, the menu list record of the pagedTable* API. */

#include "shared.h"

/* One entry key of a PagedTable: the low bits are the key the entry was appended with (bits 0..2 its kind, 1 = the
   entry pointer is text); the flag bits are set per entry. */
#define PAGED_TABLE_KEY_KIND_MASK 0x7
#define PAGED_TABLE_KEY_DISABLED 0x100      /* a greyed entry (tu177's equip menu sets it) */
#define PAGED_TABLE_KEY_RULE 0x200          /* an extra gap follows the entry */
#define PAGED_TABLE_KEY_HIDDEN 0x400        /* neither frame nor text is drawn */
#define PAGED_TABLE_KEY_DIMMED 0x800        /* drawn in the disabled colours */
#define PAGED_TABLE_KEY_FIXED_FRAME 0x8000  /* the frame ignores the fade level */
typedef struct PagedTableKey {
    u16 flags;
} PagedTableKey;

/* PagedTable.flags: the cursor entry fades out like the others instead of pulsing. */
#define PAGED_TABLE_CURSOR_UNLIT 0x1

/* 0x3C-byte paged menu list: entry pointers, 16-bit keys, slot and flag bytes, the cursor and the page layout. */
typedef struct PagedTable {
    u16 cursor;             /* 0x00 */
    u16 filledEntryCount;   /* 0x02 */
    u16 pageSize;           /* 0x04 */
    u16 navOptions;        /* 0x06: navigation options (bit flags: 0x1 clamp, 0x4, 0x8, 0x10, 0x20, 0x40, 0x80, 0x100 select the pad handling), not a size */
    s32 textBox[4];         /* 0x08: x, y, width and height of the text box (pagedTableSetTextBox) */
    s32 headerSize;         /* 0x18 */
    s32 headerOffset;       /* 0x1C */
    s32 flags;              /* 0x20: PAGED_TABLE_CURSOR_UNLIT, 0x02 indices not page-relative, 0x10 wave phase held at 0 */
    void **entryPointers;   /* 0x24 */
    PagedTableKey *entryKeys; /* 0x28 */
    s8 *entrySlotBytes;     /* 0x2C */
    s8 *entryFlags;         /* 0x30 */
    u16 capacity;           /* 0x34 */
    u16 firstVisible;            /* 0x36: first visible entry of the page */
    float wavePhase;        /* 0x38 */
} PagedTable;

void pagedTableResetCounters(PagedTable *pagedTable);
void pagedTableSetLayout(PagedTable *pagedTable, s32 cursor, s32 filledEntryCount, s32 pageSize, s32 altPageSize);
void pagedTableClampFilledCount(PagedTable *pagedTable, s32 count);
void pagedTableIncrementCount(PagedTable *pagedTable);
void pagedTableSetCursor(PagedTable *pagedTable, s32 cursor);
u16 pagedTableGetPageLength(PagedTable *pagedTable);
u32 pagedTableGetPageIndex(PagedTable *pagedTable);
u32 pagedTableGetPageStart(PagedTable *pagedTable);
u32 pagedTableGetPageOffset(PagedTable *pagedTable);
s32 pagedTableGetPageCount(PagedTable *pagedTable);
s32 pagedTableUpdateCursorFromStatus(PagedTable *pagedTable, s32 *statusOut);
void *pagedTablePoolAlloc(s32 poolBytes);
void pagedTablePoolResetCounter(void);
void pagedTablePoolInit(void);
s32 pagedTablePoolShutdown(void);
void pagedTableInit(PagedTable *pagedTable, s32 capacity);
s32 pagedTableGetPageRelativeIndex(PagedTable *pagedTable, s32 entryIndex);
void pagedTableSetPageSizes(PagedTable *pagedTable, s32 pageSize, s32 altPageSize);
void pagedTableAppend(PagedTable *pagedTable, void *appendedPointer, s32 entryKey);
void pagedTableSetEntry(PagedTable *pagedTable, s32 entryIndex, void *entryPointer, s32 entryKey);
void pagedTableSetTextBox(PagedTable *pagedTable, u8 alignment, s32 width, s32 pageRows);
void pagedTableSetCount(PagedTable *pagedTable, s32 filledEntryCount);
u16 pagedTableSeek(PagedTable *pagedTable, s32 cursor);
void pagedTableMoveCursor(PagedTable *pagedTable, s32 delta);
void pagedTableStepCursorUnmasked(PagedTable *pagedTable, s32 delta, s32 mask);
void pagedTableUpdatePending(PagedTable *pagedTable);
void pagedTableAnimateSlots(PagedTable *pagedTable);
void pagedTableSetSlotByte(PagedTable *pagedTable, s32 entryIndex, s32 slotByte);
s32 pagedTableUpdate(PagedTable *pagedTable, s32 *statusOut);
void *pagedTableGetEntryAt(PagedTable *pagedTable, s32 entryIndex);
void *pagedTableGetCurrentEntry(PagedTable *pagedTable);
u16 pagedTableGetKeyAt(PagedTable *pagedTable, s32 entryIndex);
u8 pagedTableGetSlotByte(PagedTable *pagedTable, s32 entryIndex);
u8 pagedTableGetFlagByte(PagedTable *pagedTable, s32 entryIndex);
s32 pagedTableGetStatus(PagedTable *pagedTable);
s32 sbNativePartyInit(void);

#endif /* INCLUDE_MAIN_PAGEDTABLE_H */
