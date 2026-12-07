#include "common.h"
#include "main/battle_stats.h"
#include "main/game_movie.h"
#include "main/nml_model_set.h"
#include "main/runtime.h"
#include "main/sound_driver.h"
#include "main/tu007.h"
#include "main/tu011.h"
#include "main/tu051.h"
#include "main/tu055.h"
#include "main/tu060.h"
#include "main/tu065.h"
#include "main/tu158.h"
#include "main/tu160.h"
#include "main/tu161.h"
#include "main/tu162.h"
#include "main/tu163.h"
#include "main/tu165.h"
#include "main/tu166.h"
#include "main/tu169.h"
#include "main/tu172.h"
#include "main/tu173.h"
#include "main/tu174.h"
#include "main/tu175.h"
#include "main/tu176.h"
#include "main/tu177.h"
#include "main/tu178.h"
#include "main/tu183.h"
#include "main/tu185.h"
#include "main/tu188.h"
#include "main/tu189.h"
#include "main/tu191.h"
#include "main/tu387.h"
#include "main/tu392.h"
#include "main/xgl_cd.h"
#include "main/xgl_cd_clock.h"
#include "main/xgl_font.h"
#include "main/xgl_light_030.h"
#include "main/xgl_pad.h"
#include "main/xgl_render.h"
#include "ov02/battle_data_records.h"
#include "ov02/battle_text.h"
#include "ov02/battle_unit_slots.h"
#include "ov02/calc.h"
#include "ov02/exp_record.h"

/* The pool functions are defined over s32 addresses; the menu block is handed over as a pointer. */
void *memPoolAlloc(s32 size);
void memPoolFree(void *block);
void memPoolInit(s32 address, s32 size);
void memPoolReset(void);
/* Defined over a partial view of the skill-board camera actor. */
void steppedObjectRaise(CameraActor *cameraActor);
void steppedObjectLower(CameraActor *cameraActor);
void steppedObjectUpdateColors(CameraActor *cameraActor);
void steppedObjectStepSecondary(CameraActor *cameraActor);
void xglFontDrawObjectPasses(CameraActor *cameraActor);

void bufferCursorClear(void);
void xcClearPayloadSections(void);
extern u16 gPadDataPressed[];
extern s8 gVsyncsPerFrame;
/* Read as an array: a u8 scalar is reached gp-relative, the original addresses it with lui. */
extern u8 gTargetingSlotsDisabled[];
extern s32 D_004B4F8C[];

/* An entry of gInventoryListEntries: the inventory category and the range of its item ids the list shows (items
   1..0x6B and 0x6C.. of category 1; 1..0x30, 0x31..0x60 and 0x61..0x80 of category 3). */
#define INVENTORY_LIST_CATEGORY_MASK 0xF
#define INVENTORY_LIST_SECOND_RANGE 0x10
#define INVENTORY_LIST_FIRST_RANGE 0x20
/* By list entry (INVENTORY_LIST_*): ten entries for roster 0, then ten for roster 1. */
extern s8 gInventoryListEntries[];
/* By inventory category: the last item id the list shows. */
extern u8 gInventoryCategoryLastItem[];
/* The list kind of each entry of page 5's list: five entries for roster 0, then five for roster 1. */
extern s8 gStatusPageListKinds[];

/* PagedTable.flags bit of the table that takes the pad. */
#define SCENE_RECORD_ACTIVE 0x8

#define MONITOR_RESET ((HeapOverviewRecord *) 1)

/* Set / clear keyBits in entry entryIndex's key of table. Written out in place (or with a table pointer local) the
   address goes to another register; an s32 keyBits keeps 0x8000 in a register (or, not ori). */
static inline void pagedTableKeySet(PagedTable *table, s32 entryIndex, u16 keyBits) {
    if (table->capacity != 0) {
        table->entryKeys[entryIndex].flags |= keyBits;
    }
}

static inline void pagedTableKeyClear(PagedTable *table, s32 entryIndex, u16 keyBits) {
    if (table->capacity != 0) {
        table->entryKeys[entryIndex].flags &= ~keyBits;
    }
}

/* Set / clear bits of a table's flags; plain flags |= / &= ~ in place did not match. */
static inline void tableSetFlags(PagedTable *table, s32 flags) {
    table->flags |= flags;
}

static inline void tableClearFlags(PagedTable *table, s32 flags) {
    table->flags &= ~flags;
}

void sceneSetSwapTargets(s32 shouldSwap) {
    SaveLoadMenu *menu = gSaveLoadMenuStorage;
    s16 primaryTarget;
    u16 secondaryTarget;
    s32 swap;

    swap = shouldSwap > 0;
    if (menu->swapTargets != swap) {
        primaryTarget = menu->primaryStep.targetLevel;
        secondaryTarget = menu->secondaryStep.targetLevel;
        menu->swapTargets = swap;
        menu->secondaryStep.targetLevel = primaryTarget;
        menu->primaryStep.targetLevel = secondaryTarget;
    }
}

void sceneSetStepTargets(s32 activeStepTarget) {

    if (gSaveLoadMenuStorage->swapTargets != 0) {
        setSteppedTarget(&gSaveLoadMenuStorage->primaryStep, 0);
        setSteppedTarget(&gSaveLoadMenuStorage->secondaryStep, activeStepTarget);
        return;
    }
    setSteppedTarget(&gSaveLoadMenuStorage->primaryStep, activeStepTarget);
    setSteppedTarget(&gSaveLoadMenuStorage->secondaryStep, 0);
}

void sceneSetActiveRecord(PagedTable *recordToActivate) {
    PagedTable *previousRecord;
    s32 previousStatusBits;
    s32 activeStatusBits;

    previousRecord = gSaveLoadMenuStorage->activeRecord;
    if (previousRecord != 0) {
        previousStatusBits = previousRecord->flags & ~SCENE_RECORD_ACTIVE;
        previousRecord->flags = previousStatusBits;
    }
    gSaveLoadMenuStorage->activeRecord = recordToActivate;
    if (recordToActivate != 0) {
        recordToActivate->wavePhase = 0;
        activeStatusBits = recordToActivate->flags | SCENE_RECORD_ACTIVE;
        recordToActivate->flags = activeStatusBits;
    }
}

/* Mirrors setupFlags bits 0x8 and 0x10 into SAVE_LOAD_CONTROL_ROSTER_KEYS and SAVE_LOAD_CONTROL_MAIN_KEYS, then
   forwards the request to mcStateSetupRequest. Reading gSaveLoadMenuStorage once before the first if did not match. */
void sceneMcStateSetupRequest(s32 setupFlags, const char *buttonText) {
    SaveLoadMenu *menu;

    if (setupFlags & 8) {
        menu = gSaveLoadMenuStorage;
        menu->voiceControlBits |= SAVE_LOAD_CONTROL_ROSTER_KEYS;
    } else {
        menu = gSaveLoadMenuStorage;
        menu->voiceControlBits &= ~SAVE_LOAD_CONTROL_ROSTER_KEYS;
    }
    if (setupFlags & 0x10) {
        menu->voiceControlBits |= SAVE_LOAD_CONTROL_MAIN_KEYS;
    } else {
        menu->voiceControlBits &= ~SAVE_LOAD_CONTROL_MAIN_KEYS;
    }
    mcStateSetupRequest(setupFlags, buttonText);
}

void sceneCommitMode(void) {
    gSaveLoadMenuStorage->pendingMode = 0;
    gSaveLoadMenuStorage->activeMode = gSaveLoadMenuStorage->requestedMode;

}

/* Moves the cursor of rosterTable[0] one entry per step until its roster id is not one of the ids 8..12 the cursor may
   not select, and stores that id as the character of cameraActor. */
void sceneRosterCursorSkipReserved(s32 stepBackward) {
    s32 rosterId;

    rosterId = battleRosterEntryIdGet(gSaveLoadMenuStorage->rosterTable[0].cursor, 0);
    while (rosterId >= BATTLE_ROSTER0_CURSOR_ENTRY_ID_LIMIT && rosterId < BATTLE_ROSTER1_FIRST_ENTRY_ID) {
        if (stepBackward != 0) {
            pagedTableMoveCursor(&gSaveLoadMenuStorage->rosterTable[0], -1);
        } else {
            pagedTableMoveCursor(&gSaveLoadMenuStorage->rosterTable[0], 1);
        }
        rosterId = battleRosterEntryIdGet(gSaveLoadMenuStorage->rosterTable[0].cursor, 0);
    }
    gSaveLoadMenuStorage->cameraActor.character = rosterId;
}

/* Sets SAVE_LOAD_CONTROL_ROSTER_LOCKED and marks (PAGED_TABLE_KEY_DISABLED) every rosterTable entry whose roster id
   is one of 8..12. */
void sceneLockRosterEntries(void) {
    s32 filledEntryCount = gSaveLoadMenuStorage->rosterTable[0].filledEntryCount;
    s32 i;
    s32 id;

    gSaveLoadMenuStorage->voiceControlBits |= SAVE_LOAD_CONTROL_ROSTER_LOCKED;
    for (i = 0; i < filledEntryCount; i++) {
        id = battleRosterEntryIdGet(i, 0);
        if (id >= BATTLE_ROSTER0_CURSOR_ENTRY_ID_LIMIT && id < BATTLE_ROSTER1_FIRST_ENTRY_ID) {
            PagedTable *table = &gSaveLoadMenuStorage->rosterTable[0];

            if (table->capacity != 0) {
                table->entryKeys[i].flags |= PAGED_TABLE_KEY_DISABLED;
            }
        }
    }
}

/* Clears SAVE_LOAD_CONTROL_ROSTER_LOCKED and PAGED_TABLE_KEY_DISABLED of every rosterTable entry. */
void sceneUnlockRosterEntries(void) {
    s32 filledEntryCount = gSaveLoadMenuStorage->rosterTable[0].filledEntryCount;
    s32 i;

    gSaveLoadMenuStorage->voiceControlBits &= ~SAVE_LOAD_CONTROL_ROSTER_LOCKED;
    for (i = 0; i < filledEntryCount; i++) {
        PagedTable *table = &gSaveLoadMenuStorage->rosterTable[0];
        /* plain flags &= ~PAGED_TABLE_KEY_DISABLED did not match */
        s32 disabledMask = ~PAGED_TABLE_KEY_DISABLED;

        if (table->capacity != 0) {
            table->entryKeys[i].flags &= disabledMask;
        }
    }
}

void sceneReset(void) {
    gSaveLoadMenuStorage = 0;
    bufferCursorClear();
    xcClearPayloadSections();
    xglMcOptionsReset();
}

/* Shows bodyText under titleText in the centred window; the callers pass messageTextGet results. */
void sceneShowMessagePair(const char *bodyText, const char *titleText) {
    xglFontSetAlphaScale(0x80);
    xglFontResetState();
    fontQueueColorState(0x40000000);
    fontQueueSprite(CELL_GS_X(0), CELL_GS_Y(0), CELL_GS_X(0x200), CELL_GS_Y(0x1C0));
    centeredTextWindowDraw(0x100, 0xA0, titleText, bodyText);
}

void sceneShowMsgPair139(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0x139);
    titleText = messageTextGet(0x5A);
    sceneShowMessagePair(bodyText, titleText);
}

void sceneShowMsgPair1D1(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0x1D1);
    titleText = messageTextGet(0x5A);
    sceneShowMessagePair(bodyText, titleText);
}

void sceneShowMsgPairD7(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0xD7);
    titleText = messageTextGet(0x5A);
    sceneShowMessagePair(bodyText, titleText);
}

void sceneShowMsgPairE5(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0xE5);
    titleText = messageTextGet(0xE4);
    sceneShowMessagePair(bodyText, titleText);
}

void sceneShowMsgPairE7(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0xE7);
    titleText = messageTextGet(0xE4);
    sceneShowMessagePair(bodyText, titleText);
}

void sceneShowMsgPairE8(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0xE8);
    titleText = messageTextGet(0xE9);
    sceneShowMessagePair(bodyText, titleText);
}

void sceneShowMsgPair166(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0x166);
    titleText = messageTextGet(0xE4);
    sceneShowMessagePair(bodyText, titleText);
}

void sceneShowMsgPair167(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0x167);
    titleText = messageTextGet(0xE4);
    sceneShowMessagePair(bodyText, titleText);
}

/* Seeds the random generator from the clock and, when roster 0 has entries, allocates and clears the 0x10E0-byte
 * save/load menu block. Returns 1 on success, 0 when roster 0 is empty. seStartEngine passes its start options,
 * which are not read. */
s32 seEngineAllocate(s32 startOptions) {
    XglClock clock;
    SaveLoadMenu *saveLoadMenu;
    s32 soundTableRecords;
    s32 initSucceeded;

    xglClockReadBcd(&clock);
    xglFRandSeed(clock.second);
    soundTableRecords = battleRosterEntryIdCountGet(0);
    initSucceeded = soundTableRecords;
    if (initSucceeded != 0) {
        completionBlockClear();
        pagedTablePoolInit();
        xglPadSetRepeat(0, 0xF000, 0x12C, 3);
        saveLoadMenu = memPoolAlloc(sizeof(SaveLoadMenu));
        gSaveLoadMenuStorage = saveLoadMenu;
        memset(saveLoadMenu, 0, sizeof(SaveLoadMenu));
        bufferPointersRewind();
        initSucceeded = 1;
    }
    return initSucceeded;
}

/* Sets the flags of a roster table pair: 0x1 on the roster table, 0x11 on its pick table. A helper because the
   original takes both table addresses first; the four field statements in place fold the offsets into the loads. */
static inline void rosterTablePairFlagsSet(PagedTable *rosterTable, PagedTable *pickTable) {
    rosterTable->flags |= 1;
    pickTable->flags |= 0x11;
}

/* Opens the save/load menu: the roster and roster-pick tables of both rosters, the tables of every page, the main
   list (entry 6 only when the roster is unlocked, entry 9 only during a scene return), the draw callbacks and
   page 0. Start options: 0x1 the roster the menu opens on, 0x2 autoplay from the gated entry, 0x4 the main list
   starts on entry 6 with the message window, 0x8 on the entry after it. */
void saveLoadMenuInit(s32 startOptions) {
    PagedTable *table;
    s32 i;
    s32 itemId;
    s32 requestedMode;
    s32 autoplay;
    s32 systemEntryRequested;
    s32 startCursor;

    autoplay = startOptions & 2;
    inventoryMoneyAdd(0);
    startCursor = 0;
    if (autoplay) {
        gBattleRosterTable.unlockFlags |= 2;
    }
    gEnvFlags.color.red = 0;
    gEnvFlags.color.green = 0;
    gEnvFlags.color.blue = 0;
    gSaveLoadMenuStorage->pageUpdate = 0;
    gSaveLoadMenuStorage->activeRecord = 0;
    pagedTableInit(&gSaveLoadMenuStorage->rosterTable[0], 7);
    pagedTableSetPageSizes(&gSaveLoadMenuStorage->rosterTable[0], 7, 0);
    pagedTableInit(&gSaveLoadMenuStorage->rosterPickTable[0], 7);
    pagedTableSetPageSizes(&gSaveLoadMenuStorage->rosterPickTable[0], 7, 0);
    for (i = 0; i < battleRosterEntryIdCountGet(0); i++) {
        pagedTableAppend(&gSaveLoadMenuStorage->rosterTable[0], (void *) i, 2);
        pagedTableAppend(&gSaveLoadMenuStorage->rosterPickTable[0], (void *) i, 2);
    }
    rosterTablePairFlagsSet(&gSaveLoadMenuStorage->rosterTable[0], &gSaveLoadMenuStorage->rosterPickTable[0]);
    pagedTableInit(&gSaveLoadMenuStorage->rosterTable[1], 4);
    pagedTableSetPageSizes(&gSaveLoadMenuStorage->rosterTable[1], 4, 0);
    pagedTableInit(&gSaveLoadMenuStorage->rosterPickTable[1], 4);
    pagedTableSetPageSizes(&gSaveLoadMenuStorage->rosterPickTable[1], 4, 0);
    for (i = 0; i < battleRosterEntryIdCountGet(1); i++) {
        pagedTableAppend(&gSaveLoadMenuStorage->rosterTable[1], (void *) i, 2);
        pagedTableAppend(&gSaveLoadMenuStorage->rosterPickTable[1], (void *) i, 2);
    }
    rosterTablePairFlagsSet(&gSaveLoadMenuStorage->rosterTable[1], &gSaveLoadMenuStorage->rosterPickTable[1]);
    requestedMode = startOptions & 1;
    pagedTableSeek(&gSaveLoadMenuStorage->rosterTable[0], gSaveGameHeader.menuCursors[1]);
    pagedTableSeek(&gSaveLoadMenuStorage->rosterTable[1], gSaveGameHeader.menuCursors[2]);
    pagedTableInit(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table, 10);
    pagedTableInit(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_EQUIP].lists[0].table, 6);
    pagedTableInit(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_EQUIP].lists[1].table, 0x100);
    pagedTableInit(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_STATUS].lists[0].table, 3);
    pagedTableInit(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_STATUS].lists[1].table, 0x80);
    pagedTableInit(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_ROSTER_ORDER].lists[0].table, 3);
    pagedTableInit(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_ROSTER_ORDER].lists[1].table, 8);
    pagedTableInit(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_ITEM].lists[0].table, 0x38);
    pagedTableInit(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_ITEM].lists[1].table, 0xC0);
    pagedTableInit(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_ETHER].lists[0].table, 10);
    pagedTableInit(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_SKILL_BOARD].lists[0].table, 2);
    pagedTableInit(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_SKILL_BOARD].lists[1].table, 0x40);
    pagedTableInit(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_VOICE].lists[0].table, 8);
    pagedTableInit(&gSaveLoadMenuStorage->inventoryTable, 0x200);

    /* the main list: entry n opens page n + 1; i counts the positions filled so far */
    table = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table;
    pagedTableSetPageSizes(table, 10, 0);
    i = 0;
    pagedTableAppend(table, (void *) 0, 5);
    i++;
    pagedTableAppend(table, (void *) 1, 5);
    if (requestedMode) {
        table->entryKeys[i].flags |= PAGED_TABLE_KEY_DISABLED;
    }
    i++;
    pagedTableAppend(table, (void *) 2, 0x105);
    gSaveLoadMenuStorage->gatedMainEntry = i;
    i++;
    systemEntryRequested = startOptions & 8;
    pagedTableAppend(table, (void *) 3, 5);
    i++;
    pagedTableAppend(table, (void *) 4, 5);
    i++;
    pagedTableAppend(table, (void *) 5, 5);
    if (battleRosterEntryIdCountGet(requestedMode) < 2 || systemEntryRequested) {
        table->entryKeys[i].flags |= PAGED_TABLE_KEY_DISABLED;
    }
    i++;
    if (gBattleRosterTable.unlockFlags & 1) {
        pagedTableAppend(table, (void *) 6, 5);
        if (startOptions & 4) {
            startCursor = i;
        }
        i++;
    }
    pagedTableAppend(table, (void *) 7, 5);
    if (systemEntryRequested) {
        startCursor = i;
    }
    pagedTableAppend(table, (void *) 8, 5);
    if (GAME_LOOP_BLOCK->loopFlags & LOOP_FLAG_SCENE_RETURN) {
        pagedTableAppend(table, (void *) 9, 0x8005);
    }
    pagedTableSetTextBox(table, 0, 0xAC, 0x19);
    table->altPageSize |= 0x100;
    /* called as returning nothing: with pagedTableSeek's u16 return the next menu load takes another register */
    ((void (*)(PagedTable *, s32)) pagedTableSeek)(table, gSaveGameHeader.menuCursors[0]);

    table = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_VOICE].lists[0].table;
    pagedTableSetPageSizes(table, 10, 0);
    pagedTableAppend(table, (void *) 0, 2);
    pagedTableAppend(table, (void *) 1, 2);
    pagedTableAppend(table, (void *) 2, 2);
    pagedTableAppend(table, (void *) 3, 2);
    pagedTableAppend(table, (void *) 4, 2);
    pagedTableAppend(table, (void *) 6, 2);
    pagedTableSetTextBox(table, 0, 0xC0, 0x16);
    table->altPageSize |= 0x80;

    /* the item page lists the held items of category 8, padded with hidden entries to 0x38 */
    table = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_ITEM].lists[0].table;
    pagedTableSetPageSizes(table, 9, 0xB0);
    for (i = 0; i < 0x7F; i++) {
        itemId = i + 1;
        if (itemCountGet(8, itemId) > 0) {
            pagedTableAppend(table, (void *) itemId, 2);
        }
    }
    for (i = table->filledEntryCount; i < 0x38; i++) {
        pagedTableAppend(table, (void *) 0, 0x102);
    }
    table->flags |= 4;
    pagedTableSetTextBox(table, 0, 0x154, 0x16);

    for (i = SAVE_LOAD_PAGE_COUNT - 1; i >= 0; i--) {
        gSaveLoadMenuStorage->pageDraw[i] = 0;
    }
    gSaveLoadMenuStorage->pageDraw[SAVE_LOAD_PAGE_MAIN] = mainPageDraw;
    gSaveLoadMenuStorage->pageDraw[SAVE_LOAD_PAGE_EQUIP] = equipPageDraw;
    gSaveLoadMenuStorage->pageDraw[SAVE_LOAD_PAGE_STATUS] = statusPageDraw;
    gSaveLoadMenuStorage->pageDraw[7] = seFontApplyAlpha;
    gSaveLoadMenuStorage->pageDraw[8] = seFontApplyFullAlpha;
    gSaveLoadMenuStorage->pageDraw[SAVE_LOAD_PAGE_ROSTER_ORDER] = rosterOrderPageDraw;
    gSaveLoadMenuStorage->pageDraw[SAVE_LOAD_PAGE_ITEM] = itemPageDraw;
    gSaveLoadMenuStorage->pageDraw[SAVE_LOAD_PAGE_ETHER] = etherPageDraw;
    gSaveLoadMenuStorage->pageDraw[SAVE_LOAD_PAGE_SKILL_BOARD] = skillBoardPageDraw;
    gSaveLoadMenuStorage->pageDraw[SAVE_LOAD_PAGE_VOICE] = seVoiceDrawAlpha;
    mcModuleReset();
    sheetStateReset();
    actorSteppedValueClear(&gSaveLoadMenuStorage->cameraActor);
    gSaveLoadMenuStorage->openingTick = 0;
    gSaveLoadMenuStorage->previousPage = 0;
    gSaveLoadMenuStorage->currentPage = 0;
    gSaveLoadMenuStorage->startPending = 0;
    gSaveLoadMenuStorage->requestedMode = requestedMode;
    gSaveLoadMenuStorage->swapTargets = gSaveLoadMenuStorage->requestedMode;
    sceneSetStepTargets(0x80);
    setSteppedValue(&gSaveLoadMenuStorage->colorScaleStep, 0x80, 0x80);
    xcLoadOptionalBlockPointers();
    if (func_001B6840() > 0x1007FF) {
        gSaveLoadMenuStorage->voiceControlBits |= SAVE_LOAD_CONTROL_SYNOPSIS;
    }
    saveLoadMenuSetPage(SAVE_LOAD_PAGE_MAIN);
    if (autoplay) {
        clearStatusBits(0xFFFF, 0xFFFF);
        gSaveLoadMenuStorage->voiceControlBits |= SAVE_LOAD_CONTROL_AUTOPLAY;
        pagedTableSeek(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table,
                       gSaveLoadMenuStorage->gatedMainEntry);
        return;
    }
    if (startOptions & 0xC) {
        /* called as returning nothing, as above */
        ((void (*)(PagedTable *, s32)) pagedTableSeek)(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table,
                                                        startCursor & 0xFFFF);
        if (startOptions & 4) {
            gSaveLoadMenuStorage->messageDraw = sceneShowMsgPair167;
            sceneSetActiveRecord(0);
            return;
        }
    }
}

/* Stores the cursors of the main list and the two rosters in gSaveGameHeader, waits for the CD, frees the menu block
   and clears the background colour. */
void saveLoadMenuFree(void) {
    xglPadSetDefaults();
    gSaveGameHeader.menuCursors[0] = gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table.cursor;
    gSaveGameHeader.menuCursors[1] = gSaveLoadMenuStorage->rosterTable[0].cursor;
    gSaveGameHeader.menuCursors[2] = gSaveLoadMenuStorage->rosterTable[1].cursor;
    Vibration_Stop();
    while (xglCdServiceIfPending()) {
        statusBlockFrameUpdate();
    }
    recordFlushEmpty();
    xcBlockFlagsReset(&gSaveLoadMenuStorage->voiceStartBlock);
    memPoolFree(gSaveLoadMenuStorage);
    gSaveLoadMenuStorage = 0;
    setPendingByte(0);
    gEnvFlags.color.red = 0;
    gEnvFlags.color.green = 0;
    gEnvFlags.color.blue = 0;
}

/* Draws one frame of the menu: the skill-board camera or the shard field, every page that still fades out, the
   previous and the current page, the two roster bars, the Yes/No prompt on the main list and, as openingTick
   passes 0x15, 0x31 and 0x51, the page counter, the frame and the help bar; then the message window. */
void saveLoadMenuDraw(void) {
    u32 openingAlpha;
    s32 page;
    s32 drawAlpha;
    s32 pageCount;
    s32 flags;
    /* a byte: as an s32 masked with 0xFF the fades load the tick as a halfword and call the setter twice */
    u8 fadeAlpha;
    ScreenPoint position;

    if (gSaveLoadMenuStorage->openingTick < 0x10) {
        openingAlpha = gSaveLoadMenuStorage->openingTick << 3;
    } else {
        openingAlpha = 0x80;
    }
    xglFontFlush();
    xglFontSetDigitStep(0xA);
    xglFontSetAlphaScale(0x80);
    fontQueueSpriteReset();
    steppedObjectUpdateColors(&gSaveLoadMenuStorage->cameraActor);
    if (gSaveLoadMenuStorage->cameraActor.steppedValues[0].level > 0) {
        /* the low byte of the level: "& 0xFF" loads the halfword and masks it */
        xglFontSetAlphaScale((u8) gSaveLoadMenuStorage->cameraActor.steppedValues[0].level);
        steppedObjectStepSecondary(&gSaveLoadMenuStorage->cameraActor);
        drawAlpha = 0x80 - gSaveLoadMenuStorage->cameraActor.steppedValues[0].level;
        if (drawAlpha > 0) {
            xglFontSetAlphaScale(((openingAlpha * drawAlpha) >> 7) & 0xFF);
            /* shardFieldUpdate takes the ShardField view of the same block */
            shardFieldUpdate((ShardField *) &gSaveLoadMenuStorage->voiceStartBlock);
        }
        xglFontFreeBuffer();
        xglFontSetAlphaScale((u8) gSaveLoadMenuStorage->cameraActor.steppedValues[0].level);
        xglFontDrawObjectPasses(&gSaveLoadMenuStorage->cameraActor);
    } else {
        xglFontSetAlphaScale(openingAlpha & 0xFF);
        shardFieldUpdate((ShardField *) &gSaveLoadMenuStorage->voiceStartBlock);
    }
    xglFontSetAlphaScale(0x80);

    for (page = 0; page < SAVE_LOAD_PAGE_COUNT; page++) {
        if (gSaveLoadMenuStorage->currentPage != page && gSaveLoadMenuStorage->previousPage != page &&
            gSaveLoadMenuStorage->pageDraw[page] != 0 && gSaveLoadMenuStorage->pages[page].drawAlpha != 0) {
            xglFontResetState();
            gSaveLoadMenuStorage->pageDraw[page]((u8) gSaveLoadMenuStorage->pages[page].drawAlpha);
        }
        if (gSaveLoadMenuStorage->currentPage == page) {
            gSaveLoadMenuStorage->pages[page].drawAlpha += gVsyncsPerFrame << 4;
            if (gSaveLoadMenuStorage->pages[page].drawAlpha >= 0x80) {
                gSaveLoadMenuStorage->pages[page].drawAlpha = 0x80;
            }
        } else {
            gSaveLoadMenuStorage->pages[page].drawAlpha -= gVsyncsPerFrame << 4;
            if (gSaveLoadMenuStorage->pages[page].drawAlpha <= 0) {
                gSaveLoadMenuStorage->pages[page].drawAlpha = 0;
            }
        }
    }

    drawAlpha = gSaveLoadMenuStorage->pages[gSaveLoadMenuStorage->previousPage].drawAlpha;
    if (gSaveLoadMenuStorage->currentPage != gSaveLoadMenuStorage->previousPage &&
        gSaveLoadMenuStorage->pageDraw[gSaveLoadMenuStorage->previousPage] != 0 && drawAlpha != 0) {
        xglFontResetState();
        gSaveLoadMenuStorage->pageDraw[gSaveLoadMenuStorage->previousPage](drawAlpha & 0xFF);
    }
    drawAlpha = gSaveLoadMenuStorage->pages[gSaveLoadMenuStorage->currentPage].drawAlpha;
    if (gSaveLoadMenuStorage->pageDraw[gSaveLoadMenuStorage->currentPage] != 0 && drawAlpha != 0) {
        xglFontResetState();
        gSaveLoadMenuStorage->pageDraw[gSaveLoadMenuStorage->currentPage](drawAlpha & 0xFF);
    }

    xglFontSetColorScale(gSaveLoadMenuStorage->colorScaleStep.level);
    if (gSaveLoadMenuStorage->primaryStep.level != 0) {
        xglFontResetState();
        xglFontSetAlphaScale(gSaveLoadMenuStorage->primaryStep.level & 0xFF);
        flags = (gSaveLoadMenuStorage->voiceControlBits & SAVE_LOAD_CONTROL_ROSTER_MARKS) >> 2;
        if (gSaveLoadMenuStorage->voiceControlBits & 0x80) {
            flags |= 4;
        }
        rosterCardsDraw(0xEF, flags, &gSaveLoadMenuStorage->rosterTable[0], &gSaveLoadMenuStorage->rosterPickTable[0]);
    }
    if (gSaveLoadMenuStorage->secondaryStep.level != 0) {
        xglFontResetState();
        xglFontSetAlphaScale(gSaveLoadMenuStorage->secondaryStep.level & 0xFF);
        rosterCardsDraw(0xEF, (gSaveLoadMenuStorage->voiceControlBits & SAVE_LOAD_CONTROL_ROSTER_MARKS) ? 3 : 1,
                      &gSaveLoadMenuStorage->rosterTable[1], &gSaveLoadMenuStorage->rosterPickTable[1]);
    }
    xglFontSetColorScale(0x80);
    xglFontResetState();
    if (gSaveLoadMenuStorage->currentPage == SAVE_LOAD_PAGE_MAIN) {
        choicePromptDraw(&gSaveLoadMenuStorage->prompt, 0, 0xAE);
    }

    if (gSaveLoadMenuStorage->openingTick > 0x14) {
        pageCount = gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table.filledEntryCount;
        if (GAME_LOOP_BLOCK->loopFlags & LOOP_FLAG_SCENE_RETURN) {
            pageCount--;
        }
        if (gSaveLoadMenuStorage->openingTick < 0x24) {
            fadeAlpha = (gSaveLoadMenuStorage->openingTick - 0x14) << 3;
        } else {
            fadeAlpha = 0x80;
        }
        xglFontSetAlphaScale(fadeAlpha);
        position.x = CELL_GS_X(0x1DB);
        position.y = CELL_GS_Y(0xB);
        if (gSaveLoadMenuStorage->currentPage != SAVE_LOAD_PAGE_MAIN) {
            pageTabsDraw(&position, gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table.cursor, pageCount,
                          messageTextGet((s32) pagedTableGetCurrentEntry(
                                             &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table) + 0x32));
        } else {
            pageTabsDraw(&position, 0, pageCount, 0);
        }
        xglFontSetAlphaScale(0x80);
    }
    if (gSaveLoadMenuStorage->openingTick > 0x30) {
        if (gSaveLoadMenuStorage->openingTick < 0x40) {
            fadeAlpha = (gSaveLoadMenuStorage->openingTick - 0x30) << 3;
        } else {
            fadeAlpha = 0x80;
        }
        xglFontSetAlphaScale(fadeAlpha);
        sheetDrawFrame(0x19F);
        xglFontSetAlphaScale(0x80);
    }
    if (gSaveLoadMenuStorage->openingTick > 0x50) {
        if (gSaveLoadMenuStorage->openingTick < 0x60) {
            fadeAlpha = (gSaveLoadMenuStorage->openingTick - 0x50) << 3;
        } else {
            fadeAlpha = 0x80;
        }
        xglFontSetAlphaScale(fadeAlpha);
        mcStateSeekEntry(0x18E - sheetLatchedPositionGet());
        helpBarTextFlush();
    }
    if (gSaveLoadMenuStorage->messageDraw != 0) {
        gSaveLoadMenuStorage->messageDraw();
    }
    xglFontSetAlphaScale(0x80);
}

/* Makes page current and enters it: clears the page's steps, fades and modes, then sets the page's update callback,
   pad record, roster bars and help text. Page 10 opens the Yes/No prompt over the main list instead. */
void saveLoadMenuSetPage(s32 page) {
    SaveLoadPage *opened;
    PagedTable *mainTable;
    s32 mainCursor;
    PagedTable *firstRoster;
    PagedTable *secondRoster;

    if (page == SAVE_LOAD_PAGE_PROMPT) {
        gSaveLoadMenuStorage->voiceControlBits |= SAVE_LOAD_CONTROL_PROMPT_OPEN;
        choicePromptInit(&gSaveLoadMenuStorage->prompt, messageTextGet(0x310), 1, 0);
        sheetSetIndex(messageTextGet(0x311));
        sceneMcStateSetupRequest(7, 0);
        /* the cursor is read before the capacity test: reading it inside the if loads it from mainTable after the
           branch */
        mainCursor = gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table.cursor;
        mainTable = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table;
        if (mainTable->capacity != 0) {
            mainTable->entryKeys[mainCursor].flags |= PAGED_TABLE_KEY_DIMMED;
        }
        sceneSetActiveRecord(0);
        return;
    }
    gSaveLoadMenuStorage->voiceControlBits &= ~SAVE_LOAD_CONTROL_PROMPT_OPEN;
    rosterEntriesMarkApplicable(0);
    /* through pointers: indexed rosterTable[n].flags folds the offsets and moves the stores after the page change */
    firstRoster = &gSaveLoadMenuStorage->rosterTable[0];
    secondRoster = &gSaveLoadMenuStorage->rosterTable[1];
    firstRoster->flags &= ~0x40;
    secondRoster->flags &= ~0x40;
    gSaveLoadMenuStorage->previousPage = gSaveLoadMenuStorage->currentPage;
    gSaveLoadMenuStorage->currentPage = page;
    opened = &gSaveLoadMenuStorage->pages[page];
    opened->step = 0;
    opened->previousStep = 0;
    opened->roster = gSaveLoadMenuStorage->requestedMode & 1;
    opened->lists[0].mode = 0;
    opened->lists[1].mode = 0;
    setSteppedValue(&opened->alpha, 0, 0);
    setSteppedValue(&opened->lists[0].fade, 0, 0);
    setSteppedValue(&opened->lists[1].fade, 0, 0);
    setSteppedTarget(&gSaveLoadMenuStorage->colorScaleStep, 0x80);
    sceneUnlockRosterEntries();
    switch (page) {
    case SAVE_LOAD_PAGE_MAIN:
    default:
        sceneCommitMode();
        if (gSaveLoadMenuStorage->voiceControlBits & SAVE_LOAD_CONTROL_SYNOPSIS) {
            sceneMcStateSetupRequest(0x27, gSaveLoadMenuStorage->requestedMode != 0 ? 0 : messageTextGet(0x24));
        } else {
            sceneMcStateSetupRequest(7, gSaveLoadMenuStorage->requestedMode != 0 ? 0 : messageTextGet(0x24));
        }
        sceneSetActiveRecord(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table);
        gSaveLoadMenuStorage->pageUpdate = mainPageUpdate;
        sceneSetSwapTargets(gSaveLoadMenuStorage->requestedMode);
        sceneSetStepTargets(0x80);
        helpBarTextSet(0);
        break;
    case SAVE_LOAD_PAGE_EQUIP:
        sceneMcStateSetupRequest(0x17, 0);
        sceneSetActiveRecord(0);
        gSaveLoadMenuStorage->pageUpdate = equipPageUpdate;
        setSteppedValue(&gSaveLoadMenuStorage->inventoryFade, 0, 0);
        sceneSetSwapTargets(gSaveLoadMenuStorage->requestedMode);
        equipPageSetStep(1);
        sceneLockRosterEntries();
        break;
    case SAVE_LOAD_PAGE_STATUS:
        sceneMcStateSetupRequest(0x17, 0);
        sceneSetActiveRecord(0);
        gSaveLoadMenuStorage->pageUpdate = statusPageUpdate;
        sceneSetSwapTargets(gSaveLoadMenuStorage->requestedMode);
        statusPageSetStep(1);
        break;
    case SAVE_LOAD_PAGE_ROSTER_ORDER:
        gSaveLoadMenuStorage->pageUpdate = rosterOrderPageUpdate;
        sceneSetActiveRecord(0);
        sceneSetSwapTargets(gSaveLoadMenuStorage->requestedMode);
        if (gSaveLoadMenuStorage->voiceControlBits & SAVE_LOAD_CONTROL_ROSTER_ORDER_RETURN) {
            rosterOrderPageSetStep(1);
        } else {
            rosterOrderPageSetStep(2);
        }
        break;
    case SAVE_LOAD_PAGE_ITEM:
        gSaveLoadMenuStorage->pageUpdate = itemPageUpdate;
        sceneSetActiveRecord(0);
        sceneSetSwapTargets(gSaveLoadMenuStorage->requestedMode);
        itemPageSetStep(1);
        break;
    case SAVE_LOAD_PAGE_ETHER:
        sceneMcStateSetupRequest(0x17, 0);
        gSaveLoadMenuStorage->pageUpdate = etherPageUpdate;
        sceneSetActiveRecord(0);
        sceneSetSwapTargets(gSaveLoadMenuStorage->requestedMode);
        etherPageSetStep(2);
        break;
    case SAVE_LOAD_PAGE_SKILL_BOARD:
        sceneMcStateSetupRequest(0x17, 0);
        gSaveLoadMenuStorage->pageUpdate = skillBoardPageUpdate;
        sceneSetActiveRecord(0);
        sceneSetSwapTargets(0);
        skillBoardPageSetStep(2);
        sceneLockRosterEntries();
        break;
    case SAVE_LOAD_PAGE_VOICE:
        sceneMcStateSetupRequest(0x17, 0);
        gSaveLoadMenuStorage->pageUpdate = voicePageUpdate;
        sceneSetStepTargets(0);
        sceneSetActiveRecord(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_VOICE].lists[0].table);
        setSteppedValue(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_VOICE].alpha, 0, 0);
        if (gXglMcAgedEntries.flag46) {
            pagedTableSeek(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_VOICE].lists[0].table, 0);
        }
        break;
    case 7:
        soundDriverInit();
        gSaveLoadMenuStorage->pageUpdate = seVoiceRestart;
        sceneSetActiveRecord(0);
        sceneSetStepTargets(0);
        gSaveLoadMenuStorage->voiceControlBits |= SAVE_LOAD_CONTROL_NO_EXIT;
        helpBarTextSet(0);
        break;
    case 8:
        seSystemInit();
        sheetSetIndex(0);
        gSaveLoadMenuStorage->pageUpdate = seVoiceRefreshState;
        sceneSetActiveRecord(0);
        sceneSetStepTargets(0);
        gSaveLoadMenuStorage->voiceControlBits |= SAVE_LOAD_CONTROL_NO_EXIT;
        helpBarTextSet(0);
        break;
    }
}

/* Leaves the current page for page: shuts down what the old page started, resets the four roster tables (cursor
   unlit, bit 0x40 of altPageSize and bits 0x20/0x40 of flags cleared) and animates them for 8 frames, hands the
   page's draw alpha over and enters page, then the step the pending mode asks for. */
void saveLoadMenuSwitchPage(s32 page) {
    SaveLoadMenu *menu;
    SaveLoadMenu *pendingMenu;
    PagedTable *roster0Pick;
    PagedTable *roster1Pick;
    PagedTable *roster0Table;
    PagedTable *roster1Table;
    s32 frame;
    s32 keepRosterBars;

    /* Never set; an unconditional reset did not match. */
    keepRosterBars = 0;

    switch (gSaveLoadMenuStorage->currentPage) {
    case SAVE_LOAD_PAGE_ITEM:
    case SAVE_LOAD_PAGE_SKILL_BOARD:
        gSaveLoadMenuStorage->voiceControlBits &= ~0x80;
        setPendingByte(0);
        break;
    case 7:
        gSaveLoadMenuStorage->voiceControlBits &= ~SAVE_LOAD_CONTROL_NO_EXIT;
        releaseStateBuffers();
        break;
    case 8:
        gSaveLoadMenuStorage->voiceControlBits &= ~SAVE_LOAD_CONTROL_NO_EXIT;
        seSystemShutdown();
        break;
    }
    sceneSetSwapTargets(gSaveLoadMenuStorage->requestedMode);
    sceneSetStepTargets(0x80);
    setSteppedValue(&gSaveLoadMenuStorage->cameraActor.steppedValues[0], 0, 0);
    menu = gSaveLoadMenuStorage;
    if (!keepRosterBars) {
        roster0Pick = &menu->rosterPickTable[0];
        roster1Pick = &menu->rosterPickTable[1];
        roster0Table = &menu->rosterTable[0];
        roster1Table = &menu->rosterTable[1];
        /* altPageSize is a u16; plain altPageSize &= ~0x40 did not match. */
        roster0Pick->flags |= PAGED_TABLE_CURSOR_UNLIT;
        roster0Pick->altPageSize = (s16) roster0Pick->altPageSize & ~0x40;
        roster1Pick->flags |= PAGED_TABLE_CURSOR_UNLIT;
        roster1Pick->altPageSize = (s16) roster1Pick->altPageSize & ~0x40;
        roster0Table->flags |= PAGED_TABLE_CURSOR_UNLIT;
        roster0Table->altPageSize = (s16) roster0Table->altPageSize & ~0x40;
        roster1Table->flags |= PAGED_TABLE_CURSOR_UNLIT;
        roster1Table->altPageSize = (s16) roster1Table->altPageSize & ~0x40;
        roster0Pick->flags &= ~0x60;
        roster1Pick->flags &= ~0x60;
        roster0Table->flags &= ~0x60;
        roster1Table->flags &= ~0x60;
    }
    for (frame = 0; frame < 8; frame++) {
        pagedTableAnimateSlots(&gSaveLoadMenuStorage->rosterPickTable[0]);
        pagedTableAnimateSlots(&gSaveLoadMenuStorage->rosterPickTable[1]);
        pagedTableAnimateSlots(&gSaveLoadMenuStorage->rosterTable[0]);
        pagedTableAnimateSlots(&gSaveLoadMenuStorage->rosterTable[1]);
    }
    gSaveLoadMenuStorage->pages[page].drawAlpha =
        gSaveLoadMenuStorage->pages[gSaveLoadMenuStorage->currentPage].drawAlpha;
    gSaveLoadMenuStorage->pages[gSaveLoadMenuStorage->currentPage].drawAlpha = 0;
    /* Read through a local: reading gSaveLoadMenuStorage->pendingMode directly did not match. */
    pendingMenu = gSaveLoadMenuStorage;
    if (pendingMenu->pendingMode == 0) {
        saveLoadMenuSetPage(page);
    } else {
        switch (page) {
        case SAVE_LOAD_PAGE_EQUIP:
            if (pendingMenu->pendingMode == 2) {
                saveLoadMenuSetPage(page);
                equipPageSetStep(2);
                equipPageSetStep(3);
            } else {
                saveLoadMenuSetPage(page);
                equipPageSetStep(2);
            }
            break;
        case SAVE_LOAD_PAGE_STATUS:
            if (pendingMenu->pendingMode == 2) {
                saveLoadMenuSetPage(page);
                statusPageSetStep(2);
                statusPageSetStep(3);
            } else {
                saveLoadMenuSetPage(page);
                statusPageSetStep(2);
            }
            break;
        case SAVE_LOAD_PAGE_SKILL_BOARD:
            if (pendingMenu->pendingMode == 2) {
                saveLoadMenuSetPage(page);
                skillBoardPageSetStep(8);
            } else {
                saveLoadMenuSetPage(page);
            }
            break;
        case SAVE_LOAD_PAGE_ROSTER_ORDER:
            saveLoadMenuSetPage(page);
            rosterOrderPageSetStep(2);
            break;
        default:
            saveLoadMenuSetPage(page);
            break;
        /* one body shared with default did not match */
        case 8:
            saveLoadMenuSetPage(page);
            break;
        }
    }
    gSaveLoadMenuStorage->pages[page].alpha.level = gSaveLoadMenuStorage->pages[page].alpha.targetLevel;
    gSaveLoadMenuStorage->pages[page].lists[0].fade.level = gSaveLoadMenuStorage->pages[page].lists[0].fade.targetLevel;
    gSaveLoadMenuStorage->pages[page].lists[1].fade.level = gSaveLoadMenuStorage->pages[page].lists[1].fade.targetLevel;
}

/* Update of the main list: shows the help text of the current entry and opens the page of a chosen entry; with
   the message window shown it only waits for it to be closed, with the prompt open for the answer. */
void mainPageUpdate(s32 status, s32 statusBits) {
    PagedTable *table = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table;
    s32 entry = (s32) pagedTableGetCurrentEntry(table);

    if (gSaveLoadMenuStorage->messageDraw != 0) {
        pagedTableAnimateSlots(table);
        if (statusHeaderIsReadyMode20() || statusHeaderIsReadyMode40()) {
            seVoiceStartDefault(8);
            gSaveLoadMenuStorage->messageDraw = 0;
            sceneSetActiveRecord(table);
            return;
        }
    } else if (gSaveLoadMenuStorage->voiceControlBits & SAVE_LOAD_CONTROL_PROMPT_OPEN) {
        if (choicePromptUpdate(&gSaveLoadMenuStorage->prompt, 1)) {
            if (gSaveLoadMenuStorage->prompt.state == 0) {
                gSaveLoadMenuStorage->startPending = 2;
                gSeStartInProgress |= 2;
                seVoiceStartDefault(7);
            } else {
                pagedTableKeyClear(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table,
                                  gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table.cursor,
                                  PAGED_TABLE_KEY_DIMMED);
                saveLoadMenuSetPage(SAVE_LOAD_PAGE_MAIN);
                seVoiceStartDefault(8);
            }
        }
    } else {
        sheetSetIndex(messageTextGet(entry + 0xC8));
        pagedTableAnimateSlots(table);
        if (status != 0) {
            if (status > 0) {
                gSaveLoadMenuStorage->voiceControlBits &= ~0x80;
                saveLoadMenuSetPage(entry + 1);
            }
        } else if (statusHeaderIsReadyMode40()) {
            seVoiceStartDefault(7);
            gSaveLoadMenuStorage->startPending = 1;
        }
        if (getStatusHeader()->pressed & PAD_SQUARE) {
            if (gSaveLoadMenuStorage->requestedMode == 0) {
                if (gSaveLoadMenuStorage->voiceControlBits & 0x80) {
                    gSaveLoadMenuStorage->voiceControlBits &= ~0x80;
                } else {
                    gSaveLoadMenuStorage->voiceControlBits |= 0x80;
                }
                seVoiceStartDefault(6);
            }
        }
        if (gSaveLoadMenuStorage->voiceControlBits & SAVE_LOAD_CONTROL_SYNOPSIS) {
            if ((getStatusHeader()->pressed & (PAD_L2 | PAD_R2)) && !xglCdGetServicePending()) {
                D_004B4F8C[0] = saveStateIndexGet();
                synopsisViewer(0);
            }
        }
        choicePromptUpdate(&gSaveLoadMenuStorage->prompt, 0);
    }
}

/* Draws page 0: the main list once the menu has been open 9 frames, then from frame 21 the guest caption box, the
   item count and the play time, fading in over frames 21 to 35. */
void mainPageDraw(s32 rawAlpha) {
    s32 fontAlpha = rawAlpha & 0xFF;
    s32 fadeAlpha;
    XglClock clock;

    fontQueueColorState(0x80808080);
    xglFontSetAlphaScale(fontAlpha);
    if (gSaveLoadMenuStorage->openingTick >= 9) {
        pagedTableDrawPage(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table, 0x10, 0x2F,
                            gSaveLoadMenuStorage->openingTick - 8);
    }
    if (gSaveLoadMenuStorage->openingTick < 0x15) {
        return;
    }
    if (gSaveLoadMenuStorage->openingTick < 0x24) {
        s32 fadeLevel = gSaveLoadMenuStorage->openingTick - 0x14;

        /* scaled in its own statement: "(openingTick - 0x14) * 8" folds to "openingTick * 8 - 0xA0" */
        fadeLevel *= 8;
        fadeAlpha = ((fadeLevel * fontAlpha) >> 7) & 0xFF;
    } else {
        fadeAlpha = fontAlpha;
    }
    xglFontSetAlphaScale(fadeAlpha);
    if (gBattleRosterTable.firstGuestEntryId != 0 || gBattleRosterTable.secondGuestEntryId != 0) {
        if (!(GAME_LOOP_BLOCK->loopFlags & LOOP_FLAG_SCENE_RETURN)) {
            /* the ids are read unsigned (lbu): the s8 fields alone load them signed */
            rectDrawCaptionPairBox(0x11, 0x120, (u8) gBattleRosterTable.firstGuestEntryId,
                                    (u8) gBattleRosterTable.secondGuestEntryId);
        }
    }
    labelledValueBoxDraw(0x11, 0x14A, itemCountGet(0xA, 0));
    xglClockReadBcd(&clock);
    playTimeBoxDraw(0x11, 0x167, xglClockDayTime2UInt(&clock) - gSaveGameHeader.startTime);
    xglFontSetAlphaScale(0x80);
}

/* Fills the equip page's detail list for the selected roster entry; the slots of roster 1 follow the five of
   roster 0. */
void equipPageFillDetail(void) {
    SaveLoadMenu *menu = gSaveLoadMenuStorage;
    PagedTable *detailTable = &menu->pages[SAVE_LOAD_PAGE_EQUIP].lists[1].table;
    SaveLoadPage *page = &menu->pages[SAVE_LOAD_PAGE_EQUIP];
    s32 roster = page->roster;
    s32 cursor = page->lists[0].table.cursor;
    s32 slot;

    slot = cursor + 5;
    if (roster == 0) {
        slot = cursor;
    }
    equipMenuTableFill(detailTable, battleRosterEntryIdGet(menu->rosterTable[roster].cursor, roster),
                       gSaveLoadMenuStorage->collectedIds, slot);
}

/* Formats message 0xF3 with the text of message audioTrack + 0x7B into sheetText and shows it as the sheet. */
void movieStartPlayback(char *sheetText, s32 audioTrack) {
    const char *formatText;
    const char *trackText;

    formatText = messageTextGet(0xF3);
    trackText = messageTextGet(audioTrack + 0x7B);
    sprintf(sheetText, formatText, trackText);
    sheetSetIndex(0);
    sheetSetIndex(sheetText);
}

/* Fills table with the keys (category << 8) | item of the items held or worn: with recentOnly the aged entries from
   the newest one, otherwise every item of the ten categories of the roster's list. Nothing is done when the table
   already holds the same kind of list. */
void inventoryTableBuild(PagedTable *table, s32 recentOnly, s32 roster) {
    AgedEntry entry;
    s32 i;
    s32 listEntry;
    s32 category;
    s32 firstItemId;
    s32 itemId;
    s32 lastItemId;

    if (gSaveLoadMenuStorage->inventoryBuiltKind == recentOnly + 1) {
        return;
    }
    gSaveLoadMenuStorage->inventoryBuiltKind = recentOnly + 1;
    pagedTableSetPageSizes(table, 7, 0x30);
    if (recentOnly != 0) {
        for (i = 0; i < XGL_MC_AGED_ENTRY_COUNT; i++) {
            entry = *xglMcTableGetAgedEntry(i);
            if (entry.category == 0 || entry.itemId == 0) {
                break;
            }
            if (itemCountGet(entry.category, entry.itemId) > 0 || equipItemWornByParty(entry.category, entry.itemId)) {
                pagedTableAppend(table, (void *) ((entry.category << 8) | entry.itemId), 2);
            }
        }
    } else {
        for (i = 0; i < 10; i++) {
            listEntry = gInventoryListEntries[roster ? i + 10 : i];
            category = listEntry & INVENTORY_LIST_CATEGORY_MASK;
            firstItemId = 1;
            lastItemId = gInventoryCategoryLastItem[category] + 1;
            if (category == 1) {
                if (listEntry & INVENTORY_LIST_SECOND_RANGE) {
                    firstItemId = 0x6C;
                } else {
                    lastItemId = 0x6C;
                }
            } else if (category == 3) {
                if (listEntry & INVENTORY_LIST_SECOND_RANGE) {
                    firstItemId = 0x31;
                    lastItemId = 0x61;
                } else if (listEntry & INVENTORY_LIST_FIRST_RANGE) {
                    lastItemId = 0x31;
                } else {
                    firstItemId = 0x61;
                    lastItemId = 0x81;
                }
            }
            for (itemId = firstItemId; itemId < lastItemId; itemId++) {
                if (itemCountGet(category, itemId) > 0 || equipItemWornByParty(category, itemId)) {
                    pagedTableAppend(table, (void *) ((category << 8) | itemId), 2);
                }
            }
        }
    }
}

/* With a table: counts in applicableEntryCount the entries of the item's roster that can equip the table's current
   item, disables the others and marks the ones that wear it. Without one: clears both marks in both rosters. */
void rosterEntriesMarkApplicable(PagedTable *table) {
    s32 category;
    s32 itemId;
    s32 roster;
    s32 entryCount;
    s32 i;
    s32 character;

    gSaveLoadMenuStorage->applicableEntryCount = 0;
    if (table != 0 && table->filledEntryCount != 0) {
        rosterEntriesMarkApplicable(0);
        /* itemId holds the whole key first: a separate key local moves the item id to another register */
        itemId = (s32) pagedTableGetCurrentEntry(table);
        category = itemId >> 8;
        itemId &= 0xFF;
        roster = itemEquipSlotGet(category, itemId) >= 5;
        sceneSetSwapTargets(roster);
        entryCount = battleRosterEntryIdCountGet(roster);
        for (i = 0; i < entryCount; i++) {
            character = battleRosterEntryIdGet(i, roster);
            if (itemCharacterCanEquip(character, category, itemId)) {
                gSaveLoadMenuStorage->applicableEntryCount++;
            } else {
                pagedTableKeySet(&gSaveLoadMenuStorage->rosterTable[roster], i, PAGED_TABLE_KEY_DISABLED);
            }
            if (equipItemIsWorn(character, category, itemId)) {
                pagedTableKeySet(&gSaveLoadMenuStorage->rosterTable[roster], i, PAGED_TABLE_KEY_FIXED_FRAME);
            }
        }
    } else {
        /* a separate index: reusing roster here gives the roster of the item branch a lower register */
        s32 clearedRoster;

        for (clearedRoster = 0; clearedRoster < 2; clearedRoster++) {
            entryCount = battleRosterEntryIdCountGet(clearedRoster);
            for (i = 0; i < entryCount; i++) {
                pagedTableKeyClear(&gSaveLoadMenuStorage->rosterTable[clearedRoster], i,
                                  PAGED_TABLE_KEY_DISABLED | PAGED_TABLE_KEY_FIXED_FRAME);
            }
        }
    }
}

s32 rosterAnyCanEquip(s32 category, s32 itemId) {
    s32 roster;
    s32 character;
    s32 entryCount;
    s32 characterId;

    for (roster = 0; roster < 2; roster++) {
        entryCount = battleRosterEntryIdCountGet(roster);
        for (character = 0; character < entryCount; character++) {
            characterId = battleRosterEntryIdGet(character, roster);
            if (itemCharacterCanEquip(characterId, category, itemId)) {
                return 1;
            }
        }
    }
    return 0;
}

/* Opens the equip page on the item (category << 8) | item: the roster shown, the item's slot in the list and the
   item in the detail list. */
void equipPageSelectItem(u32 itemKey) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_EQUIP];
    PagedTable *detailTable;
    s32 itemId = itemKey & 0xFF;
    s32 slot;
    s32 entryCount;
    s32 i;

    /* the category stays in the parameter: a local for it copies the key to another register first */
    itemKey >>= 8;
    page->roster = gSaveLoadMenuStorage->swapTargets & 1;
    rosterEntriesMarkApplicable(0);
    sceneLockRosterEntries();
    page->lists[0].mode = 0;
    equipPageSetStep(3);
    slot = itemEquipSlotGet(itemKey, itemId);
    if (slot >= 5) {
        pagedTableSeek(&page->lists[0].table, (slot - 5) & 0xFFFF);
    } else {
        pagedTableSeek(&page->lists[0].table, slot & 0xFFFF);
    }
    /* the index is cleared before the page step: "for (i = 0; ...)" clears it after setSteppedValue */
    i = 0;
    equipPageSetStep(4);
    setSteppedValue(&page->lists[1].fade, 0x80, 0x80);
    entryCount = page->lists[1].table.filledEntryCount;
    detailTable = &page->lists[1].table;
    while (i < entryCount) {
        if (itemId == (s32) pagedTableGetEntryAt(detailTable, i)) {
            pagedTableSeek(detailTable, i & 0xFFFF);
            break;
        }
        i++;
    }
    pagedTableUpdatePending(detailTable);
    tiSheetCopyFields(&page->sheet, detailTable);
    gSaveLoadMenuStorage->pendingMode = 0;
}

void statusReadSync(u8 *statusOut, s32 statusIndex) {
    s8 statusByte;

    statusByte = equipPairSlotOpen(statusIndex);
    *statusOut = statusByte;
    /* the low-byte mask is what the original tests (andi 0xFF on the s8 it stored) */
    if (statusByte & 0xFF) {
        clearStatusBits(0x1F, 0);
        return;
    }
    setStatusBits(0x1F, 0);
}

s32 padButtonPressedIf(s32 enabled) {
    if (enabled && (gPadDataPressed[0] & (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1 | PAD_TRIANGLE))) {
        return 1;
    }
    return 0;
}

/* Update of the equip page: animates its lists and fades, then steps the page's state machine on the status of
   the active table, the pad and the sheet. The equipment slot is the list cursor, plus 5 for roster 1 (the E.S.
   units: slot 9 is the part that bounds the unit skills, slot 10 the skill list). */
void equipPageUpdate(s32 status, s32 statusBits) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_EQUIP];
    SaveLoadMenu *menu;
    PagedTable *inventoryTable;
    PagedTable *roster0Table;
    PagedTable *roster1Table;
    const char *text;
    s32 cursor;
    s32 slot;
    s32 character;
    s32 previousPartId;
    s32 entryCount;
    s32 i;

    if (page->lists[0].mode != 0) {
        pagedTableAnimateSlots(&page->lists[0].table);
    }
    if (page->lists[1].mode != 0) {
        pagedTableAnimateSlots(&page->lists[1].table);
    }
    stepValueTowardTarget(&page->lists[0].fade);
    stepValueTowardTarget(&page->lists[1].fade);
    stepValueTowardTarget(&page->alpha);
    stepValueTowardTarget(&gSaveLoadMenuStorage->inventoryFade);

    switch (page->step) {
    case 1:
    case 5:
    case 6:
    case 11:
    default:
        if (page->lists[0].table.cursor >= 2) {
            sheetSetIndex(messageTextGet(page->lists[0].table.cursor + 0x384));
        } else if (gSaveLoadMenuStorage->requestedMode != 0) {
            sheetSetIndex(messageTextGet(0xD6 - page->lists[0].table.cursor));
        } else {
            sheetSetIndex(messageTextGet(page->lists[0].table.cursor + 0xD5));
        }
        if (status == 0) {
            break;
        }
        if (status > 0) {
            if (status > 2) {
                page->choice = status - 2;
                equipPageSetStep(9);
            } else {
                page->choice = 0;
                /* the menu pointer is read in each arm: read once before the if, the load is hoisted above the
                   branch */
                if (status == 1) {
                    menu = gSaveLoadMenuStorage;
                    page->roster = menu->requestedMode;
                } else {
                    menu = gSaveLoadMenuStorage;
                    page->roster = 1 - menu->requestedMode;
                }
                menu->activeMode = page->roster;
                equipPageSetStep(2);
            }
        } else {
            page->choice = 0;
            saveLoadMenuSetPage(0);
        }
        break;

    case 2:
        sheetSetIndex(messageTextGet(page->roster + 0xF4));
        if (status != 0) {
            if (status > 0) {
                equipPageSetStep(3);
            } else {
                equipPageSetStep(1);
            }
        } else if (statusHeaderIsReadyMode20()) {
            equipPageSetStep(7);
        }
        break;

    case 3:
        sheetSetIndex(messageTextGet(0xF2));
        if (statusBits != 0) {
            gSaveLoadMenuStorage->equipCursor[page->roster] = page->lists[0].table.cursor;
            slot = page->lists[0].table.cursor;
            if (page->roster) {
                slot += 5;
            }
            if (page->selectedEntry != 0) {
                if (slot < 2 || slot > 4) {
                    page->selectedEntry = 0;
                }
            }
            if (page->selectedEntry == 0 && (slot >= 2 && slot <= 4)) {
                sceneMcStateSetupRequest(0x1F, messageTextGet(0x21));
            } else {
                sceneMcStateSetupRequest(0x1F, 0);
            }
        }
        slot = page->lists[0].table.cursor;
        if (page->roster) {
            slot += 5;
        }
        if (page->selectedEntry != 0) {
            if (slot < 2 || slot > 4) {
                page->selectedEntry = 0;
                sceneMcStateSetupRequest(0x1F, 0);
            }
        } else if (getStatusHeader()->pressed & PAD_SQUARE) {
            if (slot >= 2 && slot <= 4) {
                page->selectedEntry = 1;
                sceneMcStateSetupRequest(0x1F, 0);
                seVoiceStartDefault(6);
            }
        }
        if (page->lists[1].fade.level == 0) {
            page->lists[0].table.altPageSize &= ~0x40;
        }
        if (status == 0) {
            break;
        }
        if (status > 0) {
            equipPageSetStep(4);
            page->lists[0].table.altPageSize &= ~0x40;
        } else {
            if (page->selectedEntry != 0) {
                page->selectedEntry = 0;
                sceneMcStateSetupRequest(0x1F, messageTextGet(0x21));
                break;
            }
            gSaveLoadMenuStorage->voiceControlBits &= ~SAVE_LOAD_CONTROL_ROSTER_MARKS;
            equipPageSetStep(2);
            page->lists[0].table.altPageSize &= ~0x40;
        }
        break;

    case 4:
        slot = page->lists[0].table.cursor;
        if (page->roster) {
            slot += 5;
        }
        if (slot == 10) {
            sheetSetIndex(messageTextGet(0xE6));
        } else {
            movieStartPlayback(gSaveLoadMenuStorage->sheetText, slot);
        }
        if (gSaveLoadMenuStorage->voiceControlBits & SAVE_LOAD_CONTROL_ROSTER_MOVED) {
            equipPageFillDetail();
            tiSheetCopyFields(&page->sheet, &page->lists[1].table);
        }
        if (pagedTableUpdate(&page->lists[0].table, &status) != 0 && status == 0) {
            gSaveLoadMenuStorage->equipCursor[page->roster] = page->lists[0].table.cursor;
            equipPageSetStep(4);
            seVoiceStartDefault(1);
            if (page->selectedEntry == 0) {
                slot = page->lists[0].table.cursor;
                if (page->roster) {
                    slot += 5;
                }
                if ((slot >= 2 && slot <= 4) || slot == 10) {
                    text = messageTextGet(0x21);
                } else {
                    text = 0;
                }
                sceneMcStateSetupRequest(0x1F, text);
            }
        }
        tiSheetCopyTrailingField(&page->sheet, &page->lists[1].table);
        slot = page->lists[0].table.cursor;
        if (page->roster) {
            slot += 5;
        }
        if (page->selectedEntry != 0) {
            if ((slot < 2 || slot > 4) && slot != 10) {
                page->selectedEntry = 0;
                sceneMcStateSetupRequest(0x1F, 0);
            }
        } else if (getStatusHeader()->pressed & PAD_SQUARE) {
            if ((slot >= 2 && slot <= 4) || slot == 10) {
                page->selectedEntry = 1;
                sceneMcStateSetupRequest(0x1F, 0);
                seVoiceStartDefault(6);
            }
        }
        if (statusHeaderIsReadyMode20() && page->lists[1].table.filledEntryCount != 0) {
            previousPartId = 0;
            character = battleRosterEntryIdGet(gSaveLoadMenuStorage->rosterTable[page->roster].cursor, page->roster);
            if (slot == 5) {
                previousPartId = *equipSlotGet(character, 6);
            }
            if (equipSlotCommand(character, slot, (s32) pagedTableGetCurrentEntry(&page->lists[1].table)) != 0) {
                seVoiceStartDefault(2);
                gSeStartInProgress |= 1;
                tiSheetCopyTrailingField(&page->sheet, &page->lists[1].table);
                if (slot == 9) {
                    if (unitSkillsClear(character) != 0) {
                        equipPageSetStep(8);
                    }
                } else if (slot == 5) {
                    if (previousPartId != *equipSlotGet(character, 6)) {
                        equipPageSetStep(8);
                    }
                }
                statusReadSync(&gSaveLoadMenuStorage->equipPairOpen, character);
            } else {
                seVoiceStartDefault(3);
            }
            break;
        }
        if (statusHeaderIsReadyMode40()) {
            if (page->selectedEntry != 0) {
                page->selectedEntry = 0;
                if ((slot >= 2 && slot <= 4) || slot == 10) {
                    text = messageTextGet(0x21);
                } else {
                    text = 0;
                }
                sceneMcStateSetupRequest(0x1F, text);
            } else if (gSaveLoadMenuStorage->equipPairOpen != 0) {
                equipPageSetStep(12);
            } else if (page->choice != 0) {
                equipPageSetStep(9);
            } else {
                equipPageSetStep(3);
                page->lists[0].table.altPageSize |= 0x40;
            }
        } else if (padButtonPressedIf(gSaveLoadMenuStorage->equipPairOpen) != 0) {
            equipPageSetStep(12);
        }
        break;

    case 7:
        if (statusHeaderIsReadyMode20() || statusHeaderIsReadyMode40()) {
            seVoiceStartDefault(8);
            equipPageSetStep(page->previousStep);
        }
        break;

    case 8:
    case 12:
        if (statusHeaderIsReadyMode20() || statusHeaderIsReadyMode40()) {
            seVoiceStartDefault(8);
            equipPageSetStep(4);
        }
        break;

    case 9:
        tiSheetCopyTrailingField(&gSaveLoadMenuStorage->inventorySheet, &gSaveLoadMenuStorage->inventoryTable);
        pagedTableAnimateSlots(&gSaveLoadMenuStorage->inventoryTable);
        pagedTableAnimateSlots(&gSaveLoadMenuStorage->rosterTable[0]);
        pagedTableAnimateSlots(&gSaveLoadMenuStorage->rosterTable[1]);
        if (statusBits != 0) {
            rosterEntriesMarkApplicable(&gSaveLoadMenuStorage->inventoryTable);
        }
        if (statusHeaderIsReadyMode20()) {
            if (gSaveLoadMenuStorage->inventoryTable.filledEntryCount != 0) {
                if (gSaveLoadMenuStorage->applicableEntryCount != 0) {
                    entryCount =
                        gSaveLoadMenuStorage->rosterTable[gSaveLoadMenuStorage->swapTargets].filledEntryCount;
                    if ((pagedTableGetKeyAt(
                             &gSaveLoadMenuStorage->rosterTable[gSaveLoadMenuStorage->swapTargets],
                             gSaveLoadMenuStorage->rosterTable[gSaveLoadMenuStorage->swapTargets].cursor) &
                         PAGED_TABLE_KEY_DISABLED)) {
                        for (i = 0; i < entryCount; i++) {
                            if (!(pagedTableGetKeyAt(
                                      &gSaveLoadMenuStorage->rosterTable[gSaveLoadMenuStorage->swapTargets], i) &
                                  PAGED_TABLE_KEY_DISABLED)) {
                                /* the index is passed as a u16 (andi 0xFFFF), as every pagedTableSeek caller here */
                                pagedTableSeek(&gSaveLoadMenuStorage->rosterTable[gSaveLoadMenuStorage->swapTargets],
                                               i & 0xFFFF);
                                break;
                            }
                        }
                    }
                    if (gSaveLoadMenuStorage->applicableEntryCount == 1) {
                        character = battleRosterEntryIdGet(
                            gSaveLoadMenuStorage->rosterTable[gSaveLoadMenuStorage->swapTargets].cursor,
                            gSaveLoadMenuStorage->swapTargets);
                        if (character >= 8 && character <= 12) {
                            seVoiceStartDefault(3);
                            equipPageSetStep(7);
                        } else {
                            seVoiceStartDefault(2);
                            equipPageSelectItem((u32) pagedTableGetCurrentEntry(&gSaveLoadMenuStorage->inventoryTable));
                        }
                        break;
                    }
                    /* the cursor is read before the table pointer exists: through the pointer it shares its base */
                    cursor = gSaveLoadMenuStorage->inventoryTable.cursor;
                    inventoryTable = &gSaveLoadMenuStorage->inventoryTable;
                    if (inventoryTable->capacity != 0) {
                        inventoryTable->entryKeys[cursor].flags |= PAGED_TABLE_KEY_DIMMED;
                    }
                    seVoiceStartDefault(2);
                    equipPageSetStep(10);
                }
            } else {
                seVoiceStartDefault(3);
            }
        } else if (statusHeaderIsReadyMode40()) {
            rosterEntriesMarkApplicable(0);
            sceneLockRosterEntries();
            /* two table pointers: indexing the global directly interleaves the two read-modify-writes */
            roster0Table = &gSaveLoadMenuStorage->rosterTable[0];
            roster1Table = &gSaveLoadMenuStorage->rosterTable[1];
            roster0Table->flags &= ~0x40;
            roster1Table->flags &= ~0x40;
            seVoiceStartDefault(8);
            equipPageSetStep(1);
        }
        break;

    case 10:
        if (status > 0) {
            character = battleRosterEntryIdGet(
                gSaveLoadMenuStorage->rosterTable[gSaveLoadMenuStorage->swapTargets].cursor,
                gSaveLoadMenuStorage->swapTargets);
            if (character >= 8 && character <= 12) {
                seVoiceStartDefault(3);
                equipPageSetStep(7);
            } else {
                seVoiceStartDefault(2);
                equipPageSelectItem((u32) pagedTableGetCurrentEntry(&gSaveLoadMenuStorage->inventoryTable));
            }
        } else if (status < 0) {
            equipPageSetStep(9);
        }
        break;
    }
}

/* Enters step of page 4 (equip): 1 the page's choice list, 2 the roster table, 3 the slot list, 4 the detail list of
   the slot, 7, 8 and 12 a message pair, 9 the inventory with the roster marks, 10 the roster table over the
   inventory; then sets the help bar text of the step. */
void equipPageSetStep(s32 step) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_EQUIP];
    PagedTable *detailTable;
    PagedTable *inventoryTable;
    SaveLoadMenu *menu;
    s32 slot;
    s32 count;
    s32 i;

    page->previousStep = page->step;
    page->step = step;
    gSaveLoadMenuStorage->messageDraw = 0;
    if (step != 7) {
        setSteppedTarget(&gSaveLoadMenuStorage->inventoryFade, 0);
    }
    switch (step) {
    case 1:
    default:
        gSaveLoadMenuStorage->voiceControlBits &= ~SAVE_LOAD_CONTROL_ROSTER_MARKS;
        page->roster = gSaveLoadMenuStorage->activeMode & 1;
        setSteppedTarget(&gSaveLoadMenuStorage->colorScaleStep, 0x40);
        tableSetFlags(&gSaveLoadMenuStorage->rosterTable[gSaveLoadMenuStorage->swapTargets],
                      PAGED_TABLE_CURSOR_UNLIT);
        pagedTableSetPageSizes(&page->lists[0].table, 4, 0);
        for (i = 0; i < 2; i++) {
            if (gSaveLoadMenuStorage->requestedMode) {
                pagedTableAppend(&page->lists[0].table, messageTextGet(0xD3 - i), 1);
            } else {
                pagedTableAppend(&page->lists[0].table, messageTextGet(i + 0xD2), 1);
            }
        }
        pagedTableKeySet(&page->lists[0].table, page->lists[0].table.filledEntryCount - 1, PAGED_TABLE_KEY_RULE);
        pagedTableAppend(&page->lists[0].table, messageTextGet(0x384), 1);
        pagedTableAppend(&page->lists[0].table, messageTextGet(0x385), 1);
        pagedTableSetTextBox(&page->lists[0].table, 0, 0xB4, 0x19);
        if (page->choice != 0) {
            pagedTableSeek(&page->lists[0].table, page->choice + 1);
        } else {
            pagedTableSeek(&page->lists[0].table, gSaveLoadMenuStorage->requestedMode ^ page->roster);
        }
        page->lists[0].mode = 1;
        setSteppedTarget(&page->lists[0].fade, 0x80);
        if (battleRosterEntryIdCountGet(1) == 0) {
            pagedTableKeySet(&page->lists[0].table, 1, PAGED_TABLE_KEY_DISABLED);
        }
        sceneSetActiveRecord(&page->lists[0].table);
        gSaveLoadMenuStorage->pendingMode = 0;
        break;
    case 2:
        sceneMcStateSetupRequest(0x17, 0);
        sceneSetSwapTargets(page->roster);
        setSteppedTarget(&gSaveLoadMenuStorage->colorScaleStep, 0x80);
        sceneSetStepTargets(0x80);
        tableClearFlags(&gSaveLoadMenuStorage->rosterTable[page->roster], PAGED_TABLE_CURSOR_UNLIT);
        sceneSetActiveRecord(&gSaveLoadMenuStorage->rosterTable[page->roster]);
        setSteppedTarget(&page->lists[0].fade, 0);
        setSteppedTarget(&page->alpha, 0);
        page->lists[1].mode = 0;
        gSaveLoadMenuStorage->pendingMode = 1;
        break;
    case 3:
        sceneMcStateSetupRequest(0x1F, 0);
        sceneSetStepTargets(0);
        tableSetFlags(&gSaveLoadMenuStorage->rosterTable[page->roster], PAGED_TABLE_CURSOR_UNLIT);
        if (page->lists[0].mode != 2) {
            count = page->roster ? 6 : 5;
            pagedTableSetPageSizes(&page->lists[0].table, count, 0);
            for (i = 0; i < count; i++) {
                pagedTableAppend(&page->lists[0].table, (void *) i, 2);
            }
            pagedTableSetTextBox(&page->lists[0].table, 0, 0xE0, 0x2F);
        }
        page->lists[0].table.altPageSize &= ~0x88;
        if (gTargetingSlotsDisabled[0] == 0) {
            pagedTableSeek(&page->lists[0].table, gSaveLoadMenuStorage->equipCursor[page->roster]);
        }
        sceneSetActiveRecord(&page->lists[0].table);
        page->lists[0].mode = 2;
        setSteppedTarget(&page->lists[0].fade, 0x80);
        setSteppedTarget(&page->lists[1].fade, 0);
        setSteppedTarget(&page->alpha, 0x80);
        page->selectedEntry = 0;
        slot = page->lists[0].table.cursor;
        if (page->roster) {
            slot += 5;
        }
        if (slot >= 2 && slot <= 4) {
            sceneMcStateSetupRequest(0x1F, messageTextGet(0x21));
        } else {
            sceneMcStateSetupRequest(0x1F, 0);
        }
        gSaveLoadMenuStorage->pendingMode = 2;
        break;
    case 4:
        detailTable = &page->lists[1].table;
        if (page->previousStep != 8 && page->previousStep != 12) {
            pagedTableSetPageSizes(detailTable, 0xA, 0x20);
            equipPageFillDetail();
            tiSheetCopyFields(&page->sheet, detailTable);
        }
        sceneSetActiveRecord(detailTable);
        page->lists[0].table.altPageSize |= 0x88;
        page->lists[0].mode = 2;
        setSteppedTarget(&page->lists[0].fade, 0);
        setSteppedTarget(&page->lists[1].fade, 0x80);
        slot = page->lists[0].table.cursor;
        if (page->roster) {
            slot += 5;
        }
        sceneMcStateSetupRequest(0x1F, (page->selectedEntry == 0 && ((slot >= 2 && slot <= 4) || slot == 0xA))
                                           ? messageTextGet(0x21)
                                           : 0);
        page->sheet.originX = CELL_GS_X(0x110);
        page->sheet.originY = CELL_GS_Y(0x89);
        page->sheet.columns = 1;
        page->sheet.rows = 0xA;
        page->sheet.valueColumn = 2;
        page->sheet.valueColumnB = 2;
        if (page->roster) {
            if (page->lists[0].table.cursor == 4) {
                page->sheet.cellWidthA = 0x900;
                page->sheet.cellWidthB = 0x200;
                page->sheet.cellWidthC = 0x200;
                page->sheet.title = 0;
                page->sheet.messageText = messageTextGet(0xE3);
                page->sheet.textB = messageTextGet(0x53);
                page->lists[1].mode = 2;
                break;
            } else if (page->lists[0].table.cursor == 5) {
                page->sheet.cellWidthA = 0x900;
                page->sheet.cellWidthB = 0x200;
                page->sheet.cellWidthC = 0x200;
                page->sheet.title = 0;
                page->sheet.messageText = messageTextGet(0xEF);
                page->sheet.textB = messageTextGet(0x53);
                page->lists[1].mode = 3;
                break;
            }
        }
        page->sheet.cellWidthA = 0xB00;
        page->sheet.cellWidthB = 0x200;
        page->sheet.cellWidthC = 0;
        page->sheet.title = 0;
        page->sheet.messageText = messageTextGet(0x53);
        page->sheet.textB = 0;
        page->lists[1].mode = 1;
        break;
    case 7:
        sceneMcStateSetupRequest(7, 0);
        sceneSetActiveRecord(0);
        gSaveLoadMenuStorage->messageDraw = sceneShowMsgPairD7;
        break;
    case 8:
        slot = page->lists[0].table.cursor;
        if (page->roster) {
            slot += 5;
        }
        sceneMcStateSetupRequest(7, 0);
        sceneSetActiveRecord(0);
        gSaveLoadMenuStorage->messageDraw = (slot == 5) ? sceneShowMsgPairE7 : sceneShowMsgPairE5;
        break;
    case 12:
        sceneMcStateSetupRequest(6, 0);
        sceneSetActiveRecord(0);
        gSaveLoadMenuStorage->messageDraw = sceneShowMsgPairE8;
        seVoiceStartDefault(3);
        break;
    case 9:
        inventoryTable = &gSaveLoadMenuStorage->inventoryTable;
        gSaveLoadMenuStorage->voiceControlBits |= SAVE_LOAD_CONTROL_ROSTER_MARKS;
        sceneMcStateSetupRequest(0x17, 0);
        sheetSetIndex(messageTextGet(0x38A));
        tableSetFlags(&gSaveLoadMenuStorage->rosterTable[0], PAGED_TABLE_CURSOR_UNLIT | 0x40);
        tableSetFlags(&gSaveLoadMenuStorage->rosterTable[1], PAGED_TABLE_CURSOR_UNLIT | 0x40);
        sceneSetStepTargets(0x80);
        setSteppedTarget(&page->lists[0].fade, 0);
        setSteppedTarget(&page->alpha, 0);
        setSteppedTarget(&gSaveLoadMenuStorage->inventoryFade, 0x80);
        page->lists[1].mode = 0;
        inventoryTableBuild(inventoryTable, page->choice == 2, gSaveLoadMenuStorage->requestedMode);
        /* Using menu everywhere or gSaveLoadMenuStorage everywhere did not match. */
        menu = gSaveLoadMenuStorage;
        pagedTableKeyClear(&menu->inventoryTable, menu->inventoryTable.cursor, PAGED_TABLE_KEY_DIMMED);
        if (page->previousStep == 1) {
            if (gTargetingSlotsDisabled[0] != 0) {
                pagedTableSeek(inventoryTable, 0);
                menu = gSaveLoadMenuStorage;
            }
        }
        inventoryTable->flags |= 0x44;
        menu->inventorySheet.originX = CELL_GS_X(0x10);
        menu->inventorySheet.originY = CELL_GS_Y(0x5E);
        menu->inventorySheet.columns = 1;
        gSaveLoadMenuStorage->inventorySheet.rows = 7;
        gSaveLoadMenuStorage->inventorySheet.valueColumn = 2;
        gSaveLoadMenuStorage->inventorySheet.valueColumnB = 2;
        gSaveLoadMenuStorage->inventorySheet.cellWidthA = 0xB00;
        gSaveLoadMenuStorage->inventorySheet.cellWidthB = 0x200;
        gSaveLoadMenuStorage->inventorySheet.cellWidthC = 0;
        gSaveLoadMenuStorage->inventorySheet.title = 0;
        gSaveLoadMenuStorage->inventorySheet.messageText = messageTextGet(0x53);
        gSaveLoadMenuStorage->inventorySheet.textB = 0;
        tiSheetCopyFields(&gSaveLoadMenuStorage->inventorySheet, inventoryTable);
        rosterEntriesMarkApplicable(inventoryTable);
        setSteppedTarget(&gSaveLoadMenuStorage->colorScaleStep, 0x80);
        sceneSetActiveRecord(inventoryTable);
        break;
    case 10:
        sceneMcStateSetupRequest(0x17, 0);
        sheetSetIndex(messageTextGet(gSaveLoadMenuStorage->swapTargets + 0x38B));
        tableClearFlags(&gSaveLoadMenuStorage->rosterTable[gSaveLoadMenuStorage->swapTargets],
                        PAGED_TABLE_CURSOR_UNLIT);
        sceneSetActiveRecord(&gSaveLoadMenuStorage->rosterTable[gSaveLoadMenuStorage->swapTargets]);
        setSteppedTarget(&gSaveLoadMenuStorage->inventoryFade, 0x80);
        break;
    }
    if (page->step == 1) {
        helpBarTextSet(messageTextGet(3));
    } else if (page->step >= 9) {
        helpBarTextSet(messageTextGet(page->choice + 0x383));
    } else {
        helpBarTextSet(messageTextGet(page->roster + 0xD2));
    }
}

/* Draws an equip page: the slot row of the character (one cell per slot, the two arrows and a panel frame per
   cell), the detail list of the items for the selected slot with their values and counts, the slot list of
   the table, the character panel and the caption of the item shown. At step 4 the item under the cursor is put
   on for the stats panel and taken off again; the stats before it are kept in savedStats. */
void equipPageDrawPanel(u8 rawAlpha, SaveLoadPage *page, PagedTable *rosterTable, BattleStats *savedStats) {
    ScreenPoint arrowPos;
    ScreenPoint framePos;
    void (*captionDraw)(s32 x, s32 y, char *text, s32 width);
    s32 character;
    s32 slot;
    s32 slotKind;
    s32 i;
    u32 colour;
    s32 itemId;
    s32 shownItem;
    s32 fadeAlpha; /* s32: as a u8 the product lands in the argument register at the two fade sites */
    s32 rowY;
    BattleStats *liveStats;

    if (page->roster) {
        captionDraw = entryTextBoxTallDrawKeepColour;
    } else {
        captionDraw = entryTextBoxDrawKeepColour;
    }
    fontQueueColorState(0x80808080);
    character = battleRosterEntryIdGet(rosterTable->cursor, page->roster);
    slot = page->roster ? page->lists[0].table.cursor + 5 : page->lists[0].table.cursor;
    slotKind = slotKindResolve(slot);

    if (page->lists[1].fade.level != 0) {
        fadeAlpha = (rawAlpha * page->lists[1].fade.level) >> 7;
        xglFontSetAlphaScale(fadeAlpha & 0xFF);
        if (page->lists[1].mode != 0) {
            if (page->lists[1].mode == 3) {
                sheetFrameDrawLabelColumn(&page->sheet);
            }
            for (i = 0; i < page->lists[0].table.filledEntryCount; i++) {
                xglFontSetColorScale((pagedTableGetSlotByte(&page->lists[0].table, i) >> 1) + 0x40);
                fontQueueColorState(0x80808080);
                fontDrawRectOfCell(CELL_GS_X(0x180 + i * 0x1E - page->lists[0].table.filledEntryCount * 15),
                                   CELL_GS_Y(0x2F), page->roster ? i + 5 : i);
            }
            xglFontSetColorScale(statusByte1Get() + 0x40);
            arrowPos.x = CELL_GS_X(0x180 - page->lists[0].table.filledEntryCount * 15 - 17);
            arrowPos.y = CELL_GS_Y(0x2F) + (7 << 4);
            fontQueueColorState(0x80562E2D);
            fontDrawRotatedSpriteU143(&arrowPos, 3, 0x110, 0x110);
            arrowPos.x = CELL_GS_X(0x180 + page->lists[0].table.filledEntryCount * 15);
            fontDrawRotatedSpriteU143(&arrowPos, 1, 0x110, 0x110);
            xglFontSetColorScale(0x80);
            for (i = 0; i < page->lists[0].table.filledEntryCount; i++) {
                framePos.x = CELL_GS_X(0x180 + i * 0x1E - page->lists[0].table.filledEntryCount * 15);
                framePos.y = CELL_GS_Y(0x2F);
                /* the slot byte is shifted as a 64-bit value; a 32-bit shift gives a different sequence */
                fontQueueColorState(((u64) pagedTableGetSlotByte(&page->lists[0].table, i) << 24) | 0x71802F);
                fontDrawPanelFrame(&framePos, 0x1E0, 0x200);
            }
            sheetFrameDrawGrid(&page->sheet);
            sheetFrameDrawBox(&page->sheet);
            for (i = 0; i < page->lists[1].table.filledEntryCount; i++) {
                itemId = (s32) pagedTableGetEntryAt(&page->lists[1].table, i);
                if (sheetFramePosition(0, &page->sheet, i) != 0) {
                    /* a first slot-byte read whose value is not used precedes the colour choice */
                    pagedTableGetSlotByte(&page->lists[1].table, i);
                    colour = pagedTableGetSlotByte(&page->lists[1].table, i) >= 0x11 ? 0x80767B5D : 0x80626262;
                    if (itemId != 0) {
                        if (slotKind == 2 && itemId >= 0x41) {
                            colour = 0x80284680;
                        }
                        if (slotKind == 7) {
                            if (unitSkillHas(character, itemId)) {
                                colour = 0x807F4743;
                                sheetFrameDrawMarker(&page->sheet, i);
                            } else if (pagedTableGetKeyAt(&page->lists[1].table, i) & PAGED_TABLE_KEY_DISABLED) {
                                colour = colorBlendAverage(0x80000000, colour);
                            }
                        } else {
                            if (equipSlotGet(character, slot)[0] == itemId) {
                                colour = 0x807F4743;
                            } else if (pagedTableGetKeyAt(&page->lists[1].table, i) & PAGED_TABLE_KEY_DISABLED) {
                                colour = colorBlendAverage(0x80000000, colour);
                            }
                        }
                    }
                    sheetFrameSetCellAlpha(&page->sheet, i, pagedTableGetSlotByte(&page->lists[1].table, i) >> 1);
                    if (itemId != 0) {
                        sheetFrameDrawText(&page->sheet, i, colour, itemTextGet(slotKind, itemId, 0));
                        switch (slotKind) {
                        case 6:
                            sheetFrameDrawValue(&page->sheet, i, colour, itemDataGet(6, itemId)->equipment.capacity);
                            sheetFrameDrawValueB(&page->sheet, i, colour, itemCountGet(6, itemId));
                            break;
                        case 7:
                            sheetFrameDrawValue(&page->sheet, i, colour, itemDataGet(7, itemId)->equipment.cost);
                            sheetFrameDrawValueB(&page->sheet, i, colour, itemCountGet(7, itemId));
                            break;
                        default:
                            sheetFrameDrawValue(&page->sheet, i, colour, itemCountGet(slotKind, itemId));
                            break;
                        }
                    } else {
                        sheetFrameDrawText(&page->sheet, i, colour, messageTextGet(0xF0));
                    }
                }
            }
            xglFontResetState();
        }
    }

    if (page->lists[0].fade.level != 0) {
        fadeAlpha = (rawAlpha * page->lists[0].fade.level) >> 7;
        xglFontSetAlphaScale(fadeAlpha & 0xFF);
        switch (page->lists[0].mode) {
        case 1:
            pagedTableDrawPage(&page->lists[0].table, 0x10, 0x2F, 0x80);
            break;
        case 2:
            for (i = 0; i < page->lists[0].table.filledEntryCount; i++) {
                if (page->lists[1].mode != 1 || i != page->lists[0].table.cursor) {
                    xglFontSetColorScale((pagedTableGetSlotByte(&page->lists[0].table, i) >> 1) + 0x40);
                    equipSlotRowDraw(0x110, 0x2F + i * 0x2F, character, page->roster ? i + 5 : i);
                }
            }
            xglFontResetState();
            xglFontSetColorScale(0x80);
            for (i = 0; i < page->lists[0].table.filledEntryCount; i++) {
                framePos.x = CELL_GS_X(0x110);
                framePos.y = CELL_GS_Y(0x2F + i * 0x2F);
                /* the slot byte is shifted as a 64-bit value; a 32-bit shift gives a different sequence */
                fontQueueColorState(((u64) pagedTableGetSlotByte(&page->lists[0].table, i) << 24) | 0x71802F);
                fontDrawPanelFrame(&framePos, 0xE00, 0x2F0);
            }
            break;
        }
    }

    if (page->lists[1].mode != 0) {
        rowY = page->lists[0].table.cursor * 0x2F + 0x2F;
        rowY += ((0x5A - rowY) * page->lists[1].fade.level) >> 7;
        xglFontSetAlphaScale(rawAlpha);
        equipSlotRowDraw(0x110, rowY, character, slot);
    }

    if (page->alpha.level != 0) {
        if (page->selectedEntry != 0) {
            xglFontSetColorScale(0x40);
        }
        xglFontSetAlphaScale(((rawAlpha * page->alpha.level) >> 7) & 0xFF);
        fontQueueColorState(0x80808080);
        if (page->roster) {
            if (rosterTable->cursor < 3) {
                xglFontQueueFrameCapUpper(CELL_GS_X(0x18), CELL_GS_Y(0x40));
            } else {
                xglFontQueueFrameCapLower(CELL_GS_X(0x18), CELL_GS_Y(0x40));
            }
            characterPanelDraw(0x29, 0x2F, character);
        } else {
            if (rosterTable->cursor < 3) {
                xglFontQueueFrameCapUpper(CELL_GS_X(0x11), CELL_GS_Y(0x35));
            } else {
                xglFontQueueFrameCapLower(CELL_GS_X(0x11), CELL_GS_Y(0x35));
            }
            characterStatusPanelDraw(0x42, 0x2F, character);
        }
        if (page->step == 4) {
            s32 wornItem;
            s32 pairedItem = 0;
            s32 savedHp = 0;
            s32 savedEp = 0;
            s32 needsRestore = 1;

            liveStats = battleEntrySlot(character);
            *savedStats = *unitGetValueById(character);
            wornItem = equipSlotGet(character, slot)[0];
            shownItem = (s32) pagedTableGetEntryAt(&page->lists[1].table, page->lists[1].table.cursor);
            if (slot == 5) {
                pairedItem = equipSlotGet(character, 6)[0];
            }
            if (slot == 6) {
                pairedItem = equipSlotGet(character, 5)[0];
                needsRestore = equipDescriptorGet(pairedItem)->pairedItemId == 0;
            }
            if (needsRestore != 0) {
                savedHp = liveStats->hp;
                savedEp = liveStats->ep;
                if (slot == 0xA) {
                    if (unitSkillHas(character, shownItem)) {
                        needsRestore = 0;
                    } else if (unitSkillInstallUnchecked(character, shownItem) == 0) {
                        needsRestore = 0;
                    }
                } else {
                    equipSlotItemSet(character, slot, shownItem, 0);
                }
            }
            if (slotKind == 3) {
                fontQueueColorState(0x80284680);
            } else {
                fontQueueColorState(0x80626262);
            }
            if (shownItem != 0) {
                captionDraw(0x10, 0x121, itemTextGet(slotKind, shownItem, 1), 0xE0);
            } else {
                captionDraw(0x10, 0x121, slotKind == 6 ? messageTextGet(0xD4) : 0, 0xE0);
            }
            if (page->roster) {
                statTableShortDraw(0x10, 0xA1, character, savedStats);
            } else {
                statTableDraw(0x10, 0x8D, character, savedStats);
            }
            if (needsRestore != 0) {
                if (slot == 0xA) {
                    if (unitSkillHas(character, shownItem)) {
                        unitSkillRemove(character, shownItem);
                    }
                } else {
                    equipSlotItemSet(character, slot, wornItem, 0);
                    if (slot == 5) {
                        equipSlotItemSet(character, 6, pairedItem, 0);
                    }
                    if (slot == 6) {
                        equipSlotItemSet(character, 5, pairedItem, 0);
                    }
                }
                liveStats->hp = savedHp;
                liveStats->ep = savedEp;
            }
            if (page->selectedEntry != 0) {
                xglFontResetState();
                xglFontSetColorScale(0x80);
                poolEntryListDraw(0x10, 0x2F, slotKind, shownItem);
            }
        } else {
            shownItem = equipSlotGet(character, slot)[0];
            if (page->roster) {
                statTableShortDraw(0x10, 0xA1, character, 0);
            } else {
                statTableDraw(0x10, 0x8D, character, 0);
            }
            if (slotKind == 3) {
                fontQueueColorState(0x80284680);
            } else {
                fontQueueColorState(0x80626262);
            }
            if (shownItem != 0 && slotKind != 7) {
                captionDraw(0x10, 0x121, itemTextGet(slotKind, shownItem, 1), 0xE0);
            } else {
                captionDraw(0x10, 0x121, 0, 0xE0);
            }
            if (page->selectedEntry != 0) {
                xglFontResetState();
                xglFontSetColorScale(0x80);
                poolEntryListDraw(0x10, 0x2F, slotKind, shownItem);
            }
        }
        if (page->selectedEntry != 0) {
            xglFontSetColorScale(0x80);
        }
    }
    xglFontSetAlphaScale(rawAlpha);
}

/* Draws the equip page, then, while the inventory list is faded in, the selected item's slot panel and name and
   every visible inventory entry with its name and count. Entries worn by the party get PAGED_TABLE_KEY_FIXED_FRAME,
   items no roster entry can equip PAGED_TABLE_KEY_DISABLED. */
void equipPageDraw(s32 rawAlpha) {
    s32 alpha = rawAlpha & 0xFF;
    SaveLoadMenu *menu = gSaveLoadMenuStorage;
    SaveLoadPage *page = &menu->pages[SAVE_LOAD_PAGE_EQUIP];
    PagedTable *inventoryTable;
    s32 category;
    /* holds the key (category << 8) | item until the split: a separate key local moves the item id to another
       register */
    s32 itemId;
    s32 entry;
    u32 colour;

    equipPageDrawPanel(alpha, page, &menu->rosterTable[page->roster], &menu->savedStats);
    if (gSaveLoadMenuStorage->inventoryFade.level == 0) {
        return;
    }
    inventoryTable = &gSaveLoadMenuStorage->inventoryTable;
    xglFontSetAlphaScale(((alpha * gSaveLoadMenuStorage->inventoryFade.level) >> 7) & 0xFF);
    xglFontResetState();
    if (inventoryTable->filledEntryCount != 0) {
        itemId = (s32) pagedTableGetCurrentEntry(inventoryTable);
    } else {
        itemId = 0;
    }
    category = itemId >> 8;
    itemId &= 0xFF;
    equipSlotRowDraw(0x10, 0x2F, 0, itemEquipSlotGet(category, itemId));
    if (category == 3) {
        fontQueueColorState(0x80284680);
    } else {
        fontQueueColorState(0x80626262);
    }
    entryTextBoxTallDrawKeepColour(0x10, 0x12D, itemTextGet(category, itemId, 1), 0xE0);
    sheetFrameDrawGrid(&gSaveLoadMenuStorage->inventorySheet);
    sheetFrameDrawBox(&gSaveLoadMenuStorage->inventorySheet);
    for (entry = 0; entry < inventoryTable->filledEntryCount; entry++) {
        itemId = (s32) pagedTableGetEntryAt(inventoryTable, entry);
        category = itemId >> 8;
        itemId &= 0xFF;
        if (sheetFramePosition(0, &gSaveLoadMenuStorage->inventorySheet, entry) == 0) {
            continue;
        }
        /* the first slot byte read is not used */
        pagedTableGetSlotByte(inventoryTable, entry);
        colour = 0x80767B5D;
        if (pagedTableGetSlotByte(inventoryTable, entry) < 0x11) {
            colour = 0x80626262;
        }
        if (pagedTableGetKeyAt(inventoryTable, entry) & PAGED_TABLE_KEY_DIMMED) {
            sheetFrameDrawHighlight(&gSaveLoadMenuStorage->inventorySheet, entry, 0x5AF98980);
        } else {
            sheetFrameSetCellAlpha(&gSaveLoadMenuStorage->inventorySheet, entry,
                                   (pagedTableGetSlotByte(inventoryTable, entry) >> 1) & 0xFF);
        }
        if (itemId == 0) {
            continue;
        }
        if (equipItemWornByParty(category, itemId)) {
            if (inventoryTable->capacity != 0) {
                inventoryTable->entryKeys[entry].flags |= PAGED_TABLE_KEY_FIXED_FRAME;
            }
        } else {
            if (inventoryTable->capacity != 0) {
                inventoryTable->entryKeys[entry].flags &= ~PAGED_TABLE_KEY_FIXED_FRAME;
            }
        }
        if (!rosterAnyCanEquip(category, itemId)) {
            if (inventoryTable->capacity != 0) {
                inventoryTable->entryKeys[entry].flags |= PAGED_TABLE_KEY_DISABLED;
            }
        }
        if (pagedTableGetKeyAt(inventoryTable, entry) & PAGED_TABLE_KEY_DIMMED) {
            colour = 0x807C4440;
        } else if (pagedTableGetKeyAt(inventoryTable, entry) & PAGED_TABLE_KEY_FIXED_FRAME) {
            colour = 0x807F4743;
        } else if (category == 2 && itemId >= 0x41) {
            colour = 0x80284680;
        }
        if (pagedTableGetKeyAt(inventoryTable, entry) & PAGED_TABLE_KEY_DISABLED) {
            colour = colorBlendAverage(0x80000000, colour);
        }
        sheetFrameDrawText(&gSaveLoadMenuStorage->inventorySheet, entry, colour, itemTextGet(category, itemId, 0));
        sheetFrameDrawValue(&gSaveLoadMenuStorage->inventorySheet, entry, colour, itemCountGet(category, itemId));
    }
}

/* 1 when page 5's selection can be confirmed: list kind 5, or list kind 0 with the detail cursor at 2 or more on
   roster 0; never while choice is set. */
s32 statusPageCanConfirm(void) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_STATUS];
    s32 kindIndex = page->selectedEntry;
    s32 listKind;
    s32 canConfirm;

    if (page->roster) {
        kindIndex += 5;
    }
    listKind = gStatusPageListKinds[kindIndex];
    canConfirm = 0;
    if (page->choice == 0) {
        if (listKind == 5 || (listKind == 0 && page->lists[1].table.cursor >= 2 && !page->roster)) {
            canConfirm = 1;
        }
    }
    return canConfirm;
}

/* 1 when one of the learn groups 1..0x3C gives character 1..12 the entry (kind, id). */
s32 learnGroupHasEntry(s32 character, s32 kind, s32 id) {
    s32 groupNumber;
    LearnGroup *group;

    if (character != 0 && character < 13) {
        character--;
        groupNumber = 1;
        /* Entered at the test: a plain for loop did not match. */
        switch (0) {
            do {
                group = battleGroupEntryGet(groupNumber);
                if (group != 0 && group->entries[character].kind == kind && group->entries[character].id == id) {
                    return 1;
                }
                groupNumber++;
            case 0:;
            } while (groupNumber < 0x3D);
        }
    }
    return 0;
}

/* Fills page 5's detail list with what the selected roster entry has of one list kind, keeps the detail cursor and
   lays out the frame sheet of the list. */
void statusPageListBuild(s32 listKind) {
    SaveLoadMenu *menu = gSaveLoadMenuStorage;
    SaveLoadPage *page = &menu->pages[SAVE_LOAD_PAGE_STATUS];
    s32 entryCount = 0;
    PagedTable *detailTable = &page->lists[1].table;
    s32 character = battleRosterEntryIdGet(menu->rosterTable[page->roster].cursor, page->roster);
    s32 savedCursor = detailTable->cursor;
    BattleStats *stats;
    LearnGroup *group;
    s32 row;
    s32 column;
    s32 kindIndex;
    s32 i;
    /* Locals, not constants in the ternary: `? 2 : PAGED_TABLE_KEY_FIXED_FRAME | 2` did not match. */
    s32 baseKey;
    s32 fixedKey;

    switch (listKind) {
    /* list kind 0 and any other: a case 0 label next to default changes the switch dispatch */
    default:
        for (i = 0; i < 5; i++) {
            pagedTableSetEntry(detailTable, entryCount++, (void *) (page->roster ? i + 5 : i), 2);
        }
        break;
    case 1:
        for (i = 0; i <= SLOT_NUMBER_COUNT; i++) {
            baseKey = 2;
            fixedKey = baseKey | PAGED_TABLE_KEY_FIXED_FRAME;
            if (slotFlagIsSet(character, i)) {
                pagedTableSetEntry(detailTable, entryCount++, (void *) i,
                                   learnGroupHasEntry(character, GROUP_KIND_SLOT_FLAG, i) == 0 ? baseKey : fixedKey);
            }
        }
        break;
    case 2:
        for (i = 0; i <= ITEM_NUMBER_COUNT; i++) {
            baseKey = 2;
            fixedKey = baseKey | PAGED_TABLE_KEY_FIXED_FRAME;
            if (battleItemFlagIsSet(character, i)) {
                pagedTableSetEntry(detailTable, entryCount++, (void *) i,
                                   learnGroupHasEntry(character, GROUP_KIND_ITEM_FLAG, i) == 0 ? baseKey : fixedKey);
            }
        }
        break;
    case 3:
        stats = unitGetValueById(character);
        for (i = 1; i < 0x3D; i++) {
            group = battleGroupEntryGet(i);
            if (group != 0 && group->entries[character - 1].kind == GROUP_KIND_EXP_FLAG
                && i <= stats->expLevel) {
                pagedTableSetEntry(detailTable, entryCount++, (void *) (s32) group->entries[character - 1].id,
                                   PAGED_TABLE_KEY_FIXED_FRAME | 2);
            }
        }
        for (i = 0; i < 4; i++) {
            for (row = 0; row < 8; row++) {
                for (column = 0; column < 4; column++) {
                    if (skillBoardNodeTypeGet(character, i, row, column) == 0
                        && skillBoardNodeValueGet(character, i, row, column) > 0
                        && skillBoardRowBitTest(character, i, row, column)) {
                        pagedTableSetEntry(detailTable, entryCount++,
                                           (void *) skillBoardNodeValueGet(character, i, row, column), 2);
                    }
                }
            }
        }
        break;
    case 4:
        for (i = 0; i <= ACTION_KEY_NUMBER_COUNT; i++) {
            baseKey = 2;
            fixedKey = baseKey | PAGED_TABLE_KEY_FIXED_FRAME;
            if (battleActionKeyIsHeld(character, i)) {
                pagedTableSetEntry(detailTable, entryCount++, (void *) i,
                                   learnGroupHasEntry(character, GROUP_KIND_ACTION_KEY, i) == 0 ? baseKey : fixedKey);
            }
        }
        break;
    case 5:
        for (i = 0; i < 10; i++) {
            s16 *slot = equipSlotGet(character, i + 10);

            if (*slot != 0) {
                pagedTableSetEntry(detailTable, entryCount++, (void *) (s32) *slot, 2);
            }
        }
        break;
    }
    detailTable->flags |= 4;
    detailTable->altPageSize |= 0x80;
    pagedTableSetCount(detailTable, entryCount);
    pagedTableSeek(detailTable, savedCursor);
    tiSheetCopyFields(&page->sheet, detailTable);
    kindIndex = page->selectedEntry;
    if (page->roster) {
        kindIndex += 5;
    }
    sheetSetIndex(messageTextGet(gStatusPageListKinds[kindIndex] + 0x104));
    if (statusPageCanConfirm()) {
        sceneMcStateSetupRequest(0x1B, messageTextGet(0x21));
    } else {
        sceneMcStateSetupRequest(0x1B, 0);
    }
    if (listKind == 4) {
        page->sheet.originX = CELL_GS_X(0x110);
        page->sheet.originY = CELL_GS_Y(0x4B);
        page->sheet.columns = 1;
        page->sheet.rows = 0xD;
        page->sheet.cellWidthA = 0x200;
        page->sheet.cellWidthB = 0xB00;
        page->sheet.cellWidthC = 0;
        page->sheet.valueColumn = 0;
        page->sheet.title = 0;
        page->sheet.messageText = 0;
    } else if (listKind == 5) {
        page->sheet.originX = CELL_GS_X(0x110);
        page->sheet.originY = CELL_GS_Y(0x5E);
        page->sheet.columns = 1;
        page->sheet.rows = 0xC;
        page->sheet.cellWidthA = 0xB00;
        page->sheet.cellWidthB = 0x200;
        page->sheet.valueColumn = 2;
        page->sheet.cellWidthC = 0;
        page->sheet.title = 0;
        page->sheet.messageText = messageTextGet(0xEF);
    } else {
        page->sheet.originX = CELL_GS_X(0x110);
        page->sheet.originY = CELL_GS_Y(0x4B);
        page->sheet.columns = 1;
        page->sheet.rows = 0xD;
        page->sheet.cellWidthA = 0xD00;
        page->sheet.cellWidthB = 0;
        page->sheet.cellWidthC = 0;
        page->sheet.valueColumn = 0;
        page->sheet.title = 0;
        page->sheet.messageText = 0;
    }
}

/* Page 5: the main list's entry picks the roster, then left and right step through the list kinds of that roster
   (five for roster 0, three for roster 1) and the detail list is rebuilt for the kind shown. */
void statusPageUpdate(s32 status, s32 statusBits) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_STATUS];
    s32 kindCount;
    s32 listKind;

    if (page->lists[0].mode) {
        pagedTableAnimateSlots(&page->lists[0].table);
    }
    if (page->lists[1].mode) {
        pagedTableAnimateSlots(&page->lists[1].table);
    }
    stepValueTowardTarget(&page->lists[0].fade);
    stepValueTowardTarget(&page->lists[1].fade);
    stepValueTowardTarget(&page->alpha);
    /* "case 1" kept: without it the step tests run in another order; "break" instead of "return" in all but the
       last case does not match */
    switch (page->step) {
    case 1:
    default:
        if (gSaveLoadMenuStorage->requestedMode) {
            sheetSetIndex(messageTextGet(0xFB - page->lists[0].table.cursor));
        } else {
            sheetSetIndex(messageTextGet(page->lists[0].table.cursor + 0xFA));
        }
        if (status != 0) {
            if (status > 0) {
                page->roster = gSaveLoadMenuStorage->requestedMode ^ (status - 1);
                gSaveLoadMenuStorage->activeMode = page->roster;
                statusPageSetStep(2);
            } else {
                saveLoadMenuSetPage(SAVE_LOAD_PAGE_MAIN);
            }
        }
        return;
    case 2:
        if (status != 0) {
            if (status > 0) {
                statusPageSetStep(3);
            } else {
                statusPageSetStep(1);
            }
        }
        return;
    case 3:
        kindCount = page->roster ? 3 : 5;
        if (statusBits != 0) {
            if (page->choice != 0) {
                /* one kindIndex per block: one function-wide local does not match */
                s32 kindIndex = page->selectedEntry;

                if (page->roster) {
                    kindIndex += 5;
                }
                listKind = gStatusPageListKinds[kindIndex];
                if (!(listKind == 5 || (listKind == 0 && page->lists[1].table.cursor >= 2 && !page->roster))) {
                    page->choice = 0;
                }
            }
            if (statusPageCanConfirm()) {
                sceneMcStateSetupRequest(0x1B, messageTextGet(0x21));
            } else {
                sceneMcStateSetupRequest(0x1B, 0);
            }
        }
        if (gSaveLoadMenuStorage->voiceControlBits & SAVE_LOAD_CONTROL_ROSTER_MOVED) {
            s32 kindIndex = page->selectedEntry;

            if (page->roster) {
                kindIndex += 5;
            }
            statusPageListBuild(gStatusPageListKinds[kindIndex]);
        }
        if ((getStatusHeader()->pressed & PAD_SQUARE) && statusPageCanConfirm()) {
            page->choice = page->roster ? 2 : 1;
            sceneMcStateSetupRequest(0x1B, 0);
            seVoiceStartDefault(6);
        } else {
            if (getStatusHeader()->pressed & PAD_LEFT) {
                if (page->selectedEntry != 0) {
                    page->selectedEntry--;
                } else {
                    page->selectedEntry = kindCount - 1;
                }
                setSteppedValue(&page->alpha, -0x80, 0);
                page->choice = 0;
                {
                    s32 kindIndex = page->selectedEntry;

                    if (page->roster) {
                        kindIndex += 5;
                    }
                    statusPageListBuild(gStatusPageListKinds[kindIndex]);
                }
                seVoiceStartDefault(1);
                gSaveLoadMenuStorage->page5Cursor[page->roster] = page->selectedEntry;
            }
            if (getStatusHeader()->pressed & PAD_RIGHT) {
                if (page->selectedEntry == kindCount - 1) {
                    page->selectedEntry = 0;
                } else {
                    page->selectedEntry = page->selectedEntry + 1;
                }
                setSteppedValue(&page->alpha, 0x80, 0);
                page->choice = 0;
                {
                    s32 kindIndex = page->selectedEntry;

                    if (page->roster) {
                        kindIndex += 5;
                    }
                    statusPageListBuild(gStatusPageListKinds[kindIndex]);
                }
                seVoiceStartDefault(1);
                gSaveLoadMenuStorage->page5Cursor[page->roster] = page->selectedEntry;
            }
        }
        tiSheetCopyTrailingField(&page->sheet, &page->lists[1].table);
        if (status < 0) {
            if (page->choice != 0) {
                page->choice = 0;
                if (statusPageCanConfirm()) {
                    sceneMcStateSetupRequest(0x1B, messageTextGet(0x21));
                } else {
                    sceneMcStateSetupRequest(0x1B, 0);
                }
                return;
            }
            statusPageSetStep(2);
        }
        break;
    }
}

/* Enters step of page 5: the list of the two rosters, the roster bar of the page's roster, or the detail list of
   the selected entry. */
void statusPageSetStep(s32 step) {
    SaveLoadMenu *menu = gSaveLoadMenuStorage;
    SaveLoadPage *page = &menu->pages[SAVE_LOAD_PAGE_STATUS];
    PagedTable *rosterTable;
    PagedTableKey *key;
    s32 kindIndex;
    s32 i;

    if (page->step != step) {
        page->previousStep = page->step;
        page->step = step;
    }
    switch (step) {
    case 1:
    default:
        menu->voiceControlBits &= ~SAVE_LOAD_CONTROL_ROSTER_MARKS;
        page->roster = menu->activeMode & 1;
        setSteppedTarget(&menu->colorScaleStep, 0x40);
        /* plain rosterTable[swapTargets].flags |= 1 folds the 0x20 field offset into the index sum */
        (gSaveLoadMenuStorage->rosterTable + gSaveLoadMenuStorage->swapTargets)->flags |= 1;
        pagedTableSetPageSizes(&page->lists[0].table, 2, 0);
        for (i = 0; i < 2; i++) {
            if (gSaveLoadMenuStorage->requestedMode) {
                pagedTableAppend(&page->lists[0].table, messageTextGet(0x52 - i), 1);
            } else {
                pagedTableAppend(&page->lists[0].table, messageTextGet(i + 0x51), 1);
            }
        }
        pagedTableSetTextBox(&page->lists[0].table, 0, 0xA0, 0x19);
        /* called as returning nothing: calling through the u16 prototype did not match */
        ((void (*)(PagedTable *, s32)) pagedTableSeek)(&page->lists[0].table,
                                                        gSaveLoadMenuStorage->requestedMode ^ page->roster);
        page->lists[0].mode = 1;
        setSteppedTarget(&page->lists[0].fade, 0x80);
        setSteppedValue(&page->lists[1].fade, 0, 0);
        if (battleRosterEntryIdCountGet(1) == 0 && page->lists[0].table.capacity != 0) {
            /* plain entryKeys[1].flags |= ... moves the +2 into the lhu/sh offset */
            key = &page->lists[0].table.entryKeys[1];
            key->flags |= PAGED_TABLE_KEY_DISABLED;
        }
        sceneSetActiveRecord(&page->lists[0].table);
        gSaveLoadMenuStorage->pendingMode = 0;
        break;
    case 2:
        sheetSetIndex(messageTextGet(page->roster + 0xF4));
        sceneMcStateSetupRequest(0x17, 0);
        sceneSetSwapTargets(page->roster);
        setSteppedTarget(&gSaveLoadMenuStorage->colorScaleStep, 0x80);
        sceneSetStepTargets(0x80);
        (gSaveLoadMenuStorage->rosterTable + page->roster)->flags &= ~1;
        sceneSetActiveRecord(&gSaveLoadMenuStorage->rosterTable[page->roster]);
        setSteppedTarget(&page->lists[0].fade, 0);
        setSteppedTarget(&page->lists[1].fade, 0);
        gSaveLoadMenuStorage->pendingMode = 1;
        break;
    case 3:
        if (gXglMcAgedEntries.flag46 == 0) {
            page->selectedEntry = menu->page5Cursor[page->roster];
        } else {
            page->selectedEntry = 0;
        }
        sceneSetStepTargets(0);
        pagedTableSetPageSizes(&page->lists[1].table, 0xD, 0x20);
        kindIndex = page->selectedEntry;
        if (page->roster) {
            kindIndex += 5;
        }
        statusPageListBuild(gStatusPageListKinds[kindIndex]);
        sceneSetActiveRecord(&page->lists[1].table);
        page->choice = 0;
        page->lists[1].mode = 2;
        page->lists[0].mode = 2;
        setSteppedTarget(&page->lists[0].fade, 0x80);
        setSteppedTarget(&page->lists[1].fade, 0x80);
        setSteppedValue(&page->alpha, 0, 0);
        gSaveLoadMenuStorage->pendingMode = 2;
        break;
    }
    helpBarTextSet(messageTextGet(4));
}

/* Draws page 5 for the selected roster entry: the list of the selected kind (0: the five equipment slots with the
   worn item's help text; 1..5: the entry texts of the slot, item, pool, action or motion table on the page's frame
   sheet, with the action levels or the motion costs beside them and the current entry's help text below), the
   character panel beside it, then the page's own list, the two scroll arrows and, while a choice is open, the
   entry list of the chosen slot. */
void statusPageDraw(s32 rawAlpha) {
    ScreenPoint pos;
    s32 alpha = rawAlpha & 0xFF;
    s32 detailAlpha;
    s32 fade;
    s32 slideX;
    char *helpText;
    SaveLoadMenu *menu = gSaveLoadMenuStorage;
    SaveLoadPage *page = &menu->pages[SAVE_LOAD_PAGE_STATUS];
    PagedTable *detailTable;
    void (*textBoxDraw)(s32 x, s32 y, char *text, s32 width);
    s32 character;
    s32 listKind;
    s32 kindIndex;
    s32 level;
    s32 entryNumber;
    s32 slot;
    s32 kind;
    u32 color;
    char *text;
    s32 i;

    fontQueueColorState(0x80808080);
    character = battleRosterEntryIdGet(gSaveLoadMenuStorage->rosterTable[page->roster].cursor, page->roster);
    level = page->lists[1].fade.level;
    if (level != 0) {
        fade = alpha * level;
        detailAlpha = fade >> 7;
        fade = (0x80 - __builtin_abs(page->alpha.level)) * detailAlpha;
        xglFontSetAlphaScale((fade >> 7) & 0xFF);
        slideX = page->alpha.level >> 1;
        kindIndex = page->selectedEntry;
        if (page->roster) {
            kindIndex += 5;
        }
        listKind = gStatusPageListKinds[kindIndex];
        switch (listKind) {
        case 0:
            for (i = 0; i < 5; i++) {
                equipSlotRowDraw(slideX + 0x110, 0x2F + i * 0x2F, character, page->roster ? i + 5 : i);
            }
            xglFontResetState();
            for (i = 0; i < page->lists[1].table.filledEntryCount; i++) {
                /* the original shifts the sum: CELL_GS_X(slideX) + (0x110 << 4) changes the code */
                pos.x = CELL_GS_X(slideX + 0x110);
                pos.y = CELL_GS_Y(0x2F + i * 0x2F);
                fontQueueColorState(((unsigned long long) pagedTableGetSlotByte(&page->lists[1].table, i) << 24)
                                    | 0x71802F);
                fontDrawPanelFrame(&pos, 0xE00, 0x2F0);
            }
            if (page->choice) {
                xglFontSetColorScale(0x40);
            }
            if (page->roster) {
                statTableShortDraw(slideX + 0x10, 0xA1, character, 0);
            } else {
                statTableDraw(slideX + 0x10, 0x8D, character, 0);
            }
            slot = page->lists[1].table.cursor;
            if (page->roster) {
                slot += 5;
            }
            kind = slotKindResolve(slot);
            textBoxDraw = page->roster ? entryTextBoxTallDrawKeepColour : entryTextBoxDrawKeepColour;
            if (kind == 3) {
                fontQueueColorState(0x80284680);
            } else {
                fontQueueColorState(0x80626262);
            }
            textBoxDraw(slideX + 0x10, 0x121, itemTextGet(kind, *equipSlotGet(character, slot), 1), 0xE0);
            if (page->choice) {
                xglFontSetColorScale(0x80);
            }
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            /* the original shifts the sum: CELL_GS_X(slideX) + (0x110 << 4) changes the code */
            page->sheet.originX = CELL_GS_X(slideX + 0x110);
            detailTable = &menu->pages[SAVE_LOAD_PAGE_STATUS].lists[1].table;
            helpText = 0;
            sheetFrameDrawGrid(&menu->pages[SAVE_LOAD_PAGE_STATUS].sheet);
            sheetFrameDrawBox(&menu->pages[SAVE_LOAD_PAGE_STATUS].sheet);
            for (i = 0; i < detailTable->filledEntryCount; i++) {
                color = pagedTableGetSlotByte(detailTable, i);
                entryNumber = (s32) pagedTableGetEntryAt(detailTable, i);
                sheetFrameSetCellAlpha(&page->sheet, i, (u8) (color >> 1));
                color = color > 0x10 ? 0x80767B5D : 0x80626262;
                if (pagedTableGetKeyAt(detailTable, i) & PAGED_TABLE_KEY_FIXED_FRAME) {
                    color = 0x80AC5B5A;
                }
                switch (listKind) {
                case 1:
                default:
                    text = battleSlotEntryTextGet(entryNumber, 0);
                    if (i == detailTable->cursor) {
                        helpText = battleSlotEntryTextGet(entryNumber, 1);
                    }
                    break;
                case 2:
                    text = battleItemEntryTextGet(entryNumber, 0);
                    if (i == detailTable->cursor) {
                        helpText = battleItemEntryTextGet(entryNumber, 1);
                    }
                    break;
                case 3:
                    text = battlePoolEntryTextGet(entryNumber, 0);
                    if (i == detailTable->cursor) {
                        helpText = battlePoolEntryTextGet(entryNumber, 1);
                    }
                    break;
                case 4:
                    text = battleActionEntryTextGet(entryNumber, 0);
                    if (i == detailTable->cursor) {
                        helpText = battleActionEntryTextGet(entryNumber, 1);
                    }
                    break;
                case 5:
                    text = battleMotionEntryTextGet(entryNumber, 0);
                    if (i == detailTable->cursor) {
                        helpText = battleMotionEntryTextGet(entryNumber, 1);
                    }
                    sheetFrameDrawValue(&page->sheet, i, color, itemDataGet(7, entryNumber)->equipment.cost);
                    break;
                }
                if (listKind == 4) {
                    page->sheet.originX += 0x200;
                    sheetFrameDrawText(&page->sheet, i, color, text);
                    page->sheet.originX -= 0x200;
                    if (sheetFramePosition(&pos, &page->sheet, i)) {
                        fontQueueColorState(color);
                        if (entryNumber == 0x11 || entryNumber == 0x15) {
                            level = slotLevelGet(character);
                        } else {
                            level = battleGetClampedLevel(character, entryNumber);
                        }
                        xglFontDrawDigitsLower((pos.x + 0x160) & 0xFFFF, (pos.y + 0x20) & 0xFFFF, level, 0x10);
                    }
                } else {
                    sheetFrameDrawText(&page->sheet, i, color, text);
                }
            }
            if (listKind == 5) {
                equipSlotRowDraw(slideX + 0x110, 0x2F, character, 0xA);
                if (page->choice) {
                    xglFontSetColorScale(0x40);
                }
                statTableShortDraw(slideX + 0x10, 0xA1, character, 0);
                if (page->choice) {
                    xglFontSetColorScale(0x80);
                }
            } else {
                iconCaptionDraw(slideX + 0x110, 0x2F, listKind);
            }
            if (listKind == 4) {
                text = messageTextGet(0xFF);
                fontQueueColorState(0x80562E2D);
                xglFontDrawStringScaled(page->sheet.originX - xglFontTextWidth(text, 0xD) * 8 + 0x100,
                                        page->sheet.originY + 0x20, text, 0xD);
                if (character == 6 || character == 7) {
                    skillPointsPanelDraw(slideX + 0x30, 0x100, character);
                }
            }
            fontQueueColorState(0x80626262);
            if (page->choice) {
                xglFontSetColorScale(0x40);
            }
            entryTextBoxDrawKeepColour(slideX + 0x10, 0x121, helpText, 0xE0);
            if (page->choice) {
                xglFontSetColorScale(0x80);
            }
            break;
        }
        xglFontResetState();
        xglFontSetAlphaScale(detailAlpha & 0xFF);
        fontQueueColorState(0x80808080);
        if (page->choice) {
            xglFontSetColorScale(0x40);
        }
        if (page->roster) {
            if (gSaveLoadMenuStorage->rosterTable[page->roster].cursor < 3) {
                xglFontQueueFrameCapUpper(CELL_GS_X(0x18), CELL_GS_Y(0x40));
            } else {
                xglFontQueueFrameCapLower(CELL_GS_X(0x18), CELL_GS_Y(0x40));
            }
            characterPanelDraw(0x29, 0x2F, character);
        } else {
            if (gSaveLoadMenuStorage->rosterTable[page->roster].cursor < 3) {
                xglFontQueueFrameCapUpper(CELL_GS_X(0x11), CELL_GS_Y(0x35));
            } else {
                xglFontQueueFrameCapLower(CELL_GS_X(0x11), CELL_GS_Y(0x35));
            }
            characterStatusPanelDraw(0x42, 0x2F, character);
        }
        if (page->choice) {
            xglFontSetColorScale(0x80);
        }
    }
    level = page->lists[0].fade.level;
    if (level != 0) {
        level = (alpha * level) >> 7;
        xglFontSetAlphaScale(level & 0xFF);
        switch (page->lists[0].mode) {
        case 1:
            pagedTableDrawPage(&page->lists[0].table, 0x10, 0x2F, 0x80);
            break;
        case 2:
            xglFontSetColorScale(statusByte1Get() + 0x40);
            fontQueueColorState(0x80562E2D);
            level = page->alpha.level;
            pos.x = level < 0 ? CELL_GS_X((level >> 5) + 2) : CELL_GS_X(2);
            pos.y = CELL_GS_Y(0xC8);
            fontDrawRotatedSpriteU143(&pos, 3, 0x110, 0x110);
            level = page->alpha.level;
            pos.x = level > 0 ? CELL_GS_X((level >> 5) + 0x1EC) : CELL_GS_X(0x1EC);
            fontDrawRotatedSpriteU143(&pos, 1, 0x110, 0x110);
            xglFontSetColorScale(0x80);
            if (page->choice != 0) {
                if (page->choice == 1) {
                    slideX = *equipSlotGet(character, page->lists[1].table.cursor);
                } else {
                    slideX = (s32) pagedTableGetCurrentEntry(&page->lists[1].table);
                    if (page->lists[1].table.filledEntryCount == 0) {
                        slideX = 0;
                    }
                }
                xglFontResetState();
                poolEntryListDraw(0x10, 0x2F, page->choice == 1 ? 3 : 7, slideX);
            }
            break;
        }
    }
    xglFontSetAlphaScale(alpha);
}

/* Page 6: the main list's entry picks the roster; square on one of the first three roster entries moves the battle
   cursor to it, and a chosen entry is swapped with the one picked first. */
void rosterOrderPageUpdate(s32 status, s32 statusBits) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_ROSTER_ORDER];

    if (page->lists[0].mode) {
        pagedTableAnimateSlots(&page->lists[0].table);
    }
    stepValueTowardTarget(&page->lists[0].fade);
    stepValueTowardTarget(&page->lists[1].fade);
    stepValueTowardTarget(&page->alpha);
    /* "case 1" kept: without it the step tests run in another order; "break" instead of "return" in all but the
       last case does not match */
    switch (page->step) {
    case 1:
    default:
        sheetSetIndex(messageTextGet(0x12F));
        if (status != 0) {
            if (status > 0) {
                page->roster = gSaveLoadMenuStorage->requestedMode ^ (status - 1);
                gSaveLoadMenuStorage->activeMode = page->roster;
                rosterOrderPageSetStep(2);
            } else {
                saveLoadMenuSetPage(SAVE_LOAD_PAGE_MAIN);
            }
        }
        return;
    case 2:
        if (getStatusHeader()->pressed & PAD_SQUARE) {
            if (gSaveLoadMenuStorage->rosterTable[page->roster].cursor < BATTLE_ROSTER_CURSOR_ENTRY_COUNT) {
                if (battleRosterCursorSet(gSaveLoadMenuStorage->rosterTable[page->roster].cursor, page->roster)) {
                    seVoiceStartDefault(2);
                    gSeStartInProgress |= 1;
                } else {
                    seVoiceStartDefault(3);
                    rosterOrderPageSetStep(7);
                }
            } else {
                seVoiceStartDefault(3);
            }
        }
        if (status != 0) {
            if (status > 0) {
                rosterOrderPageSetStep(5);
            } else {
                /* "gSaveLoadMenuStorage->rosterTable[page->roster].flags" does not match */
                (gSaveLoadMenuStorage->rosterTable + page->roster)->flags |= PAGED_TABLE_CURSOR_UNLIT;
                if (gSaveLoadMenuStorage->voiceControlBits & SAVE_LOAD_CONTROL_ROSTER_ORDER_RETURN) {
                    rosterOrderPageSetStep(1);
                } else {
                    saveLoadMenuSetPage(SAVE_LOAD_PAGE_MAIN);
                }
            }
        }
        return;
    case 5:
        if (status != 0) {
            if (status > 0) {
                battleRosterEntrySwap(status - 1, gSaveLoadMenuStorage->rosterPickTable[page->roster].cursor,
                                      page->roster);
                gSeStartInProgress |= 1;
                rosterOrderPageSetStep(2);
            } else {
                /* one call after the if does not match */
                rosterOrderPageSetStep(2);
            }
        }
        return;
    case 7:
        if (statusHeaderIsReadyMode20() || statusHeaderIsReadyMode40()) {
            seVoiceStartDefault(8);
            rosterOrderPageSetStep(2);
        }
        break;
    }
}

/* Enters a step of page 6: step 2 hands the pad to the roster table, step 5 to the second cursor on it, step 7 shows
   message 0x139; every other step shows the page's own two-entry list that picks the roster. */
void rosterOrderPageSetStep(s32 step) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_ROSTER_ORDER];
    /* kept where the original does not reload the global; the global itself reloads it at every statement */
    SaveLoadMenu *menu;
    PagedTableKey *key;
    /* the test reads the bits through a local: tested in place, the clear below reuses the load */
    u16 controlBits;
    s32 entry;

    if (page->step != step) {
        page->previousStep = page->step;
        page->step = step;
    }
    sceneMcStateSetupRequest(0x17, step == 2 ? messageTextGet(0x25) : 0);
    menu = gSaveLoadMenuStorage;
    menu->messageDraw = 0;
    /* "case 1" kept: without it the step tests run in another order */
    switch (step) {
    case 1:
    default:
        menu->voiceControlBits &= ~SAVE_LOAD_CONTROL_ROSTER_MARKS;
        page->roster = menu->activeMode & 1;
        setSteppedTarget(&menu->colorScaleStep, 0x40);
        /* "rosterTable[x].flags" does not match at any of the four flag sites */
        (gSaveLoadMenuStorage->rosterTable + gSaveLoadMenuStorage->swapTargets)->flags |= PAGED_TABLE_CURSOR_UNLIT;
        pagedTableSetPageSizes(&page->lists[0].table, 2, 0);
        for (entry = 0; entry < 2; entry++) {
            if (gSaveLoadMenuStorage->requestedMode) {
                pagedTableAppend(&page->lists[0].table, (void *) messageTextGet(0x52 - entry), 1);
            } else {
                pagedTableAppend(&page->lists[0].table, (void *) messageTextGet(entry + 0x51), 1);
            }
        }
        pagedTableSetTextBox(&page->lists[0].table, 0, 0xA0, 0x19);
        /* the result is not read; with the u16 prototype the constant stored next takes another register */
        ((void (*)(PagedTable *, s32)) pagedTableSeek)(&page->lists[0].table,
                                                        gSaveLoadMenuStorage->requestedMode ^ page->roster);
        page->lists[0].mode = 1;
        setSteppedTarget(&page->lists[0].fade, 0x80);
        setSteppedTarget(&page->lists[1].fade, 0);
        if (battleRosterEntryIdCountGet(1) == 0 && page->lists[0].table.capacity != 0) {
            /* "page->lists[0].table.entryKeys[1].flags |= ..." does not match */
            key = &page->lists[0].table.entryKeys[1];
            key->flags |= PAGED_TABLE_KEY_DISABLED;
        }
        sceneSetActiveRecord(&page->lists[0].table);
        helpBarTextSet(messageTextGet(5));
        gSaveLoadMenuStorage->pendingMode = 0;
        break;
    case 2:
        controlBits = menu->voiceControlBits;
        if (!(controlBits & SAVE_LOAD_CONTROL_ROSTER_ORDER_RETURN)) {
            page->roster = menu->requestedMode & 1;
        }
        menu->voiceControlBits &= ~SAVE_LOAD_CONTROL_ROSTER_MARKS;
        sceneSetSwapTargets(page->roster);
        setSteppedTarget(&gSaveLoadMenuStorage->colorScaleStep, 0x80);
        sceneSetStepTargets(0x80);
        (gSaveLoadMenuStorage->rosterTable + page->roster)->flags &= ~PAGED_TABLE_CURSOR_UNLIT;
        sceneSetActiveRecord(&gSaveLoadMenuStorage->rosterTable[page->roster]);
        setSteppedTarget(&gSaveLoadMenuStorage->colorScaleStep, 0x80);
        setSteppedTarget(&page->lists[0].fade, 0);
        sheetSetIndex(messageTextGet(page->roster + 0x132));
        (gSaveLoadMenuStorage->rosterPickTable + page->roster)->flags |= PAGED_TABLE_CURSOR_UNLIT;
        setSteppedTarget(&page->alpha, 0x80);
        helpBarTextSet(messageTextGet(0x12C));
        if (gSaveLoadMenuStorage->voiceControlBits & SAVE_LOAD_CONTROL_ROSTER_ORDER_RETURN) {
            gSaveLoadMenuStorage->pendingMode = 1;
        }
        break;
    case 5:
        pagedTableSeek(&menu->rosterPickTable[page->roster], menu->rosterTable[page->roster].cursor);
        (gSaveLoadMenuStorage->rosterPickTable + page->roster)->flags &= ~PAGED_TABLE_CURSOR_UNLIT;
        setSteppedTarget(&page->alpha, 0);
        break;
    case 7:
        sceneMcStateSetupRequest(7, 0);
        sceneSetActiveRecord(0);
        gSaveLoadMenuStorage->messageDraw = sceneShowMsgPair139;
        break;
    }
}

/* SaveLoadPageDraw of page 6: draws the roster order table, then the help text, each at its own alpha. */
void rosterOrderPageDraw(s32 rawAlpha) {
    s32 fontAlpha = rawAlpha & 0xFF;
    /* needed so fontAlpha has a second live copy across the first xglFontSetAlphaScale call: a single fontAlpha
       used in both branches puts it in one register and drops one instruction. */
    s32 textAlpha = fontAlpha;
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_ROSTER_ORDER];
    s32 scaledAlpha;

    fontQueueColorState(0x80808080);
    if (page->lists[0].fade.level != 0) {
        scaledAlpha = (fontAlpha * page->lists[0].fade.level) >> 7;
        xglFontSetAlphaScale(scaledAlpha & 0xFF);
        pagedTableDrawPage(&page->lists[0].table, 0x10, 0x2F, 0x80);
    }
    if (page->alpha.level != 0) {
        scaledAlpha = (textAlpha * page->alpha.level) >> 7;
        xglFontSetAlphaScale(scaledAlpha & 0xFF);
        entryTextBoxDraw(0x10, 0x12A, messageTextGet(0x138), 0xD8);
    }
}

/* Fills page 1's detail list with the held category 0 items. When the menu opened on roster 1, the items of that
   roster (readyFlags 0x10) that are usable (0x1) come first and are taken out of the id list; every other held item
   follows, greyed unless its roster has members, usable and not 0x4. Items 0x39, 0x3A and 0x3B are drawn with a
   fixed frame and not greyed while gBattleRosterTable.unlockFlags lacks their bit. */
void itemPageListBuild(void) {
    PagedTable *detailTable = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_ITEM].lists[1].table;
    s32 count = inventoryHeldItemsCollect(gSaveLoadMenuStorage->collectedIds, 0);
    ItemData *item;
    s32 entry;
    s32 key;
    s32 itemId;
    s32 i;

    pagedTableSetCount(detailTable, count);
    if (count != 0) {
        entry = 0;
        if (gSaveLoadMenuStorage->requestedMode != 0) {
            for (i = 0; i < count; i++) {
                item = itemDataGet(0, gSaveLoadMenuStorage->collectedIds[i]);
                if ((item->consumable.readyFlags & 0x10) && battleRosterEntryIdCountGet(1) > 0
                    && (item->consumable.readyFlags & 0x1)) {
                    pagedTableSetEntry(detailTable, entry++, (void *) (s32) gSaveLoadMenuStorage->collectedIds[i], 2);
                    gSaveLoadMenuStorage->collectedIds[i] = 0;
                }
            }
        }
        for (i = 0; i < count; i++) {
            if (gSaveLoadMenuStorage->collectedIds[i] != 0) {
                item = itemDataGet(0, gSaveLoadMenuStorage->collectedIds[i]);
                key = 2 | PAGED_TABLE_KEY_DISABLED;
                /* clearing the bit keeps the original's branch; "key = 2" here compiles to a movn */
                if ((item->consumable.readyFlags & 0x8) && battleRosterEntryIdCountGet(0) > 0) {
                    key &= ~PAGED_TABLE_KEY_DISABLED;
                }
                if ((item->consumable.readyFlags & 0x10) && battleRosterEntryIdCountGet(1) > 0) {
                    key &= ~PAGED_TABLE_KEY_DISABLED;
                }
                if (item->consumable.readyFlags & 0x4) {
                    key |= PAGED_TABLE_KEY_DISABLED;
                }
                if (!(item->consumable.readyFlags & 0x1)) {
                    key |= PAGED_TABLE_KEY_DISABLED;
                }
                itemId = gSaveLoadMenuStorage->collectedIds[i];
                if ((itemId == 0x39 && !(gBattleRosterTable.unlockFlags & 0x4))
                    || (itemId == 0x3A && !(gBattleRosterTable.unlockFlags & 0x8))
                    || (itemId == 0x3B && !(gBattleRosterTable.unlockFlags & 0x10))) {
                    key &= ~PAGED_TABLE_KEY_DISABLED;
                    key |= PAGED_TABLE_KEY_FIXED_FRAME;
                }
                pagedTableSetEntry(detailTable, entry++, (void *) (s32) gSaveLoadMenuStorage->collectedIds[i],
                                   (u16) key);
            }
        }
        pagedTableSetTextBox(detailTable, 0, 0xA0, 0x19);
        detailTable->flags |= 0x44;
    } else {
        detailTable->altPageSize |= 0x80;
    }
}

/* Update of the item page. In the item list the shown roster, the experience bit of the control bits and the stat
   marker follow the current item; choosing an item uses it at once (an entry keyed PAGED_TABLE_KEY_FIXED_FRAME) or
   opens the roster pick, cancel returns to the main list. */
void itemPageUpdate(s32 status, s32 statusBits) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_ITEM];
    PagedTable *detailTable;
    ItemData *item = 0;
    s32 itemId;

    if (page->lists[0].mode) {
        pagedTableAnimateSlots(&page->lists[0].table);
    }
    if (page->lists[1].mode) {
        pagedTableAnimateSlots(&page->lists[1].table);
    }
    stepValueTowardTarget(&page->lists[0].fade);
    stepValueTowardTarget(&page->lists[1].fade);
    switch (page->step) {
    case 4:
    case 7:
    case 9:
    case 10:
    case 11:
    default:
        detailTable = &page->lists[1].table;
        tiSheetCopyTrailingField(&page->sheet, detailTable);
        if (page->lists[1].table.filledEntryCount != 0) {
            item = itemDataGet(0, (s32) pagedTableGetCurrentEntry(detailTable));
            /* readyFlags bits 0x08 and 0x10: 0x10 alone marks an item for roster 1, shown while roster 1 has entries */
            if ((item->consumable.readyFlags & 0x18) == 0x10 && battleRosterEntryIdCountGet(1) > 0) {
                page->roster = 1;
            } else {
                page->roster = 0;
            }
            sceneSetSwapTargets(page->roster);
            if (item->consumable.classFlags & ITEM_RESTORES_EXPERIENCE) {
                gSaveLoadMenuStorage->voiceControlBits |= 0x80;
            } else {
                gSaveLoadMenuStorage->voiceControlBits &= ~0x80;
            }
            if (item->consumable.classFlags & ITEM_RESTORES_STATS) {
                if (item->consumable.actionMask & ITEM_RAISES_PHYS_ATTACK) {
                    setPendingByte(1);
                } else if (item->consumable.actionMask & ITEM_RAISES_PHYS_DEFENCE) {
                    setPendingByte(2);
                } else if (item->consumable.actionMask & ITEM_RAISES_HIT_RATE) {
                    setPendingByte(3);
                } else if (item->consumable.actionMask & ITEM_RAISES_EVADE_RATE) {
                    setPendingByte(4);
                } else if (item->consumable.actionMask & ITEM_RAISES_MAG_ATTACK) {
                    setPendingByte(5);
                } else if (item->consumable.actionMask & ITEM_RAISES_MAG_DEFENCE) {
                    setPendingByte(6);
                } else if (item->consumable.actionMask & ITEM_RAISES_ROLL_BIAS) {
                    setPendingByte(7);
                } else if (item->consumable.actionMask & ITEM_RAISES_CRIT_RATE) {
                    setPendingByte(8);
                } else if (item->consumable.actionMask & ITEM_RAISES_GAUGE) {
                    setPendingByte(9);
                } else {
                    setPendingByte(0);
                }
            } else {
                setPendingByte(0);
            }
        }
        if (status != 0) {
            if (status > 0) {
                itemId = (s32) pagedTableGetCurrentEntry(detailTable);
                if (pagedTableGetKeyAt(detailTable, detailTable->cursor) & PAGED_TABLE_KEY_FIXED_FRAME) {
                    seVoiceStartDefault(0x1E);
                    inventoryCountAdd(0, itemId, -1);
                    if (itemId == 0x39) {
                        gBattleRosterTable.unlockFlags |= 0x4;
                    }
                    if (itemId == 0x3A) {
                        gBattleRosterTable.unlockFlags |= 0x8;
                    }
                    if (itemId == 0x3B) {
                        gBattleRosterTable.unlockFlags |= 0x10;
                    }
                    pagedTableKeyClear(detailTable, detailTable->cursor, PAGED_TABLE_KEY_FIXED_FRAME);
                    pagedTableKeySet(detailTable, detailTable->cursor, PAGED_TABLE_KEY_DISABLED);
                    itemPageSetStep(12);
                    return;
                } else {
                    seVoiceStartDefault(2);
                    if (item != 0 && (item->consumable.flags & ITEM_TARGETS_PARTY)) {
                        itemPageSetStep(6);
                        return;
                    } else {
                        itemPageSetStep(5);
                        return;
                    }
                }
            } else {
                gSaveLoadMenuStorage->voiceControlBits &= ~0x88;
                setPendingByte(0);
                saveLoadMenuSetPage(0);
                return;
            }
        } else {
            if ((page->lists[1].table.altPageSize & 0x80) && statusHeaderIsReadyMode20()) {
                seVoiceStartDefault(3);
                return;
            }
            if (getStatusHeader()->pressed & PAD_SQUARE) {
                seVoiceStartDefault(6);
                itemPageSetStep(8);
                return;
            }
        }
        break;
    case 5:
    case 6:
        detailTable = &page->lists[1].table;
        itemId = (s32) pagedTableGetCurrentEntry(detailTable);
        if (status == 0) {
            return;
        }
        if (status > 0) {
            if (itemCharacterUse(battleRosterEntryIdGet(gSaveLoadMenuStorage->rosterTable[page->roster].cursor,
                                                        page->roster),
                                 itemId)) {
                seVoiceStartDefault(2);
                if (inventoryCountGet(0, itemId) != 0) {
                    return;
                }
                itemPageSetStep(4);
                pagedTableSetSlotByte(detailTable, detailTable->cursor, 0x80);
                return;
            }
            seVoiceStartDefault(3);
            return;
        }
        itemPageSetStep(4);
        pagedTableSetSlotByte(detailTable, detailTable->cursor, 0x80);
        return;
    case 8:
        if (status < 0) {
            itemPageSetStep(4);
            return;
        }
        break;
    case 12:
        if (statusHeaderIsReadyMode20() || statusHeaderIsReadyMode40()) {
            seVoiceStartDefault(8);
            itemPageSetStep(4);
            pagedTableSetSlotByte(&page->lists[1].table, page->lists[1].table.cursor, 0x80);
        }
        break;
    }
}

/* Enters step of the item page: 4 the item list, 5 and 6 the roster pick of an item used on one entry or on the
   whole party, 8 the page's own list (pad 0x80 in the item list), 12 the message after an item was used at once;
   any other step returns to the item list. Then shows the help text of the step. */
void itemPageSetStep(s32 step) {
    SaveLoadMenu *menu = gSaveLoadMenuStorage;
    SaveLoadPage *page = &menu->pages[SAVE_LOAD_PAGE_ITEM];
    PagedTable *activeTable;
    PagedTable *roster0Table;
    PagedTable *roster1Table;

    if (page->step != step) {
        page->previousStep = page->step;
        page->step = step;
    }
    menu->messageDraw = 0;
    switch (step) {
    case 1:
    case 2:
    case 3:
    case 7:
    case 9:
    case 10:
    case 11:
    default:
        if (gTargetingSlotsDisabled[0]) {
            pagedTableSeek(&page->lists[0].table, 0);
        }
        itemPageSetStep(4);
        break;
    case 4:
        activeTable = &page->lists[1].table;
        sceneMcStateSetupRequest(0x17, messageTextGet(0x2A));
        sheetSetIndex(messageTextGet(0x162));
        setSteppedTarget(&gSaveLoadMenuStorage->colorScaleStep, 0x40);
        sceneSetStepTargets(0x80);
        /* menu is read again after the calls and each roster table has its own pointer: with
           gSaveLoadMenuStorage->rosterTable[n] the stores fold into menu offsets and the block is loaded again */
        menu = gSaveLoadMenuStorage;
        roster0Table = &menu->rosterTable[0];
        roster1Table = &menu->rosterTable[1];
        roster0Table->flags = (roster0Table->flags | 1) & ~0x60;
        /* signed: "altPageSize &= ~0x40" masks with andi 0xFFBF, the original with a register -0x41 */
        roster0Table->altPageSize = (s16) roster0Table->altPageSize & ~0x40;
        roster1Table->flags = (roster1Table->flags | 1) & ~0x60;
        roster1Table->altPageSize = (s16) roster1Table->altPageSize & ~0x40;
        if (page->previousStep == 1) {
            if (menu->itemPageOpened == 0 || gTargetingSlotsDisabled[0]) {
                pagedTableSetPageSizes(activeTable, 10, 0x30);
                menu = gSaveLoadMenuStorage;
            }
            menu->itemPageOpened = 1;
        }
        itemPageListBuild();
        page->lists[1].mode = 1;
        setSteppedTarget(&page->lists[1].fade, 0x80);
        setSteppedTarget(&page->lists[0].fade, 0);
        sceneSetActiveRecord(activeTable);
        tiSheetCopyFields(&page->sheet, activeTable);
        page->sheet.originX = CELL_GS_X(0x10);
        page->sheet.originY = CELL_GS_Y(0x2F);
        page->sheet.columns = 1;
        page->sheet.rows = 10;
        page->sheet.valueColumn = 2;
        page->sheet.valueColumnB = 2;
        page->sheet.cellWidthA = 0x9E0;
        page->sheet.cellWidthB = 0x2A0;
        page->sheet.cellWidthC = 0;
        page->sheet.title = messageTextGet(0x54);
        page->sheet.messageText = messageTextGet(0x53);
        page->sheet.textB = 0;
        break;
    case 5:
    case 6:
        sceneMcStateSetupRequest(0x17, 0);
        sheetSetIndex(messageTextGet(0x164));
        activeTable = &gSaveLoadMenuStorage->rosterTable[page->roster];
        activeTable->flags = (activeTable->flags & ~1) | 0x40;
        if (step == 6) {
            activeTable->flags |= 0x20;
            activeTable->altPageSize |= 0x40;
        }
        sceneSetActiveRecord(activeTable);
        setSteppedTarget(&gSaveLoadMenuStorage->colorScaleStep, 0x80);
        gSaveLoadMenuStorage->voiceControlBits |= SAVE_LOAD_CONTROL_ROSTER_MARKS;
        break;
    case 8:
        sceneMcStateSetupRequest(0x13, 0);
        sheetSetIndex(messageTextGet(0x161));
        sceneSetStepTargets(0);
        page->lists[0].mode = 1;
        setSteppedTarget(&page->lists[1].fade, 0);
        setSteppedTarget(&page->lists[0].fade, 0x80);
        sceneSetActiveRecord(&page->lists[0].table);
        break;
    case 12:
        sceneMcStateSetupRequest(7, 0);
        sceneSetActiveRecord(0);
        gSaveLoadMenuStorage->messageDraw = sceneShowMsgPair166;
        break;
    }
    helpBarTextSet(messageTextGet(page->step >= 8 ? 0x15F : 0x15E));
}

/* Draws the item page: the item list (lists[1].table on the page's frame sheet, highlighted in steps 5..7 and 12,
   the item count beside each name, the help text of the current item below) at lists[1].fade, then the target list
   of the page's table on a sheet of its own at lists[0].fade, the help text of its current entry below. Greyed
   entries blend their colour with black. */
void itemPageDraw(s32 rawAlpha) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_ITEM];
    PagedTable *detailTable;
    TiFrameSheet targetSheet;
    u32 color;
    s32 i;
    s32 alpha = rawAlpha & 0xFF;
    s32 fade; /* shared by both scaled alphas: the product written out at each call changes the code */

    fontQueueColorState(0x80808080);
    if (page->lists[1].fade.level != 0) {
        /* assigned here: initialised at its declaration, the address is computed before the test */
        detailTable = &page->lists[1].table;
        fade = alpha * page->lists[1].fade.level >> 7;
        xglFontSetAlphaScale(fade & 0xFF);
        sheetFrameDrawGrid(&page->sheet);
        sheetFrameDrawBox(&page->sheet);
        for (i = 0; i < detailTable->filledEntryCount; i++) {
            pagedTableGetSlotByte(detailTable, i); /* read twice; the first value is not used */
            color = pagedTableGetSlotByte(detailTable, i) > 0x10 ? 0x80767B5D : 0x80626262;
            if ((page->step >= 5 && page->step <= 7) || page->step == 12) {
                sheetFrameDrawHighlight(&page->sheet, i, i == detailTable->cursor ? 0x5AF98980 : 0xF98980);
                if (i == detailTable->cursor) {
                    color = 0x80785C5A;
                }
            } else {
                sheetFrameSetCellAlpha(&page->sheet, i, (pagedTableGetSlotByte(detailTable, i) >> 1) & 0xFF);
            }
            if (pagedTableGetKeyAt(detailTable, i) & PAGED_TABLE_KEY_DISABLED) {
                color = colorBlendAverage(0x80000000, color);
            }
            sheetFrameDrawText(&page->sheet, i, color,
                               itemTextGet(0, (s32) pagedTableGetEntryAt(detailTable, i), 0));
            sheetFrameDrawValue(&page->sheet, i, color,
                                inventoryCountGet(0, (s32) pagedTableGetEntryAt(detailTable, i)));
        }
        fontQueueColorState(0x80626262);
        entryTextBoxDrawKeepColour(0x10, 0x12A, itemTextGet(0, (s32) pagedTableGetCurrentEntry(detailTable), 1), 0xD8);
    }
    xglFontResetState();
    fontQueueColorState(0x80808080);
    if (page->lists[0].fade.level != 0) {
        targetSheet.originX = CELL_GS_X(0x56);
        targetSheet.originY = CELL_GS_Y(0x2F);
        targetSheet.columns = 1;
        targetSheet.cellWidthB = 0;
        targetSheet.rows = 9;
        targetSheet.cellWidthC = 0;
        targetSheet.cellWidthA = 0x1440;
        targetSheet.title = messageTextGet(0x54);
        targetSheet.messageText = 0;
        targetSheet.textB = 0;
        tiSheetCopyFields(&targetSheet, &page->lists[0].table);
        fade = alpha * page->lists[0].fade.level >> 7;
        xglFontSetAlphaScale(fade & 0xFF);
        sheetFrameDrawGrid(&targetSheet);
        sheetFrameDrawBox(&targetSheet);
        for (i = 0; i < page->lists[0].table.filledEntryCount; i++) {
            pagedTableGetSlotByte(&page->lists[0].table, i); /* read twice; the first value is not used */
            color = pagedTableGetSlotByte(&page->lists[0].table, i) > 0x10 ? 0x80767B5D : 0x80626262;
            sheetFrameSetCellAlpha(&targetSheet, i, (pagedTableGetSlotByte(&page->lists[0].table, i) >> 1) & 0xFF);
            if (pagedTableGetKeyAt(&page->lists[0].table, i) & PAGED_TABLE_KEY_DISABLED) {
                color = colorBlendAverage(0x80000000, color);
                sheetFrameDrawText(&targetSheet, i, color, messageTextGet(0x165));
            } else {
                sheetFrameDrawText(&targetSheet, i, color,
                                   itemTextGet(8, (s32) pagedTableGetEntryAt(&page->lists[0].table, i), 0));
            }
        }
        fontQueueColorState(0x80626262);
        entryTextBoxDrawKeepColour(0x10, 0x120,
                      (pagedTableGetKeyAt(&page->lists[0].table, page->lists[0].table.cursor)
                       & PAGED_TABLE_KEY_DISABLED)
                          ? 0
                          : itemTextGet(8, (s32) pagedTableGetCurrentEntry(&page->lists[0].table), 1),
                      0x1DE);
    }
    xglFontSetAlphaScale(alpha);
}

/* Fills the ether page's table with the commands characterSlotValuesCollect gives for the character under the
   roster cursor; a command whose cost exceeds the character's EP is greyed. An empty list sets altPageSize bit 0x80. */
void etherPageListBuild(void) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_ETHER];
    PagedTable *rosterTable;
    s32 character;
    BattleStats *characterStats;
    s32 count;
    s32 i;
    s32 key;

    if (page->step == 2) {
        rosterTable = &gSaveLoadMenuStorage->rosterTable[page->roster];
    } else {
        rosterTable = &gSaveLoadMenuStorage->rosterPickTable[page->roster];
    }
    character = battleRosterEntryIdGet((s32) pagedTableGetCurrentEntry(rosterTable), 0);
    characterStats = unitGetValueById(character);
    count = characterSlotValuesCollect(character, gSaveLoadMenuStorage->collectedIds);
    pagedTableSetCount(&page->lists[0].table, count);
    if (count != 0) {
        for (i = 0; i < count; i++) {
            key = 2;
            if (characterStats->ep < battleSlotEntryGet(gSaveLoadMenuStorage->collectedIds[i])->baseCost) {
                key |= PAGED_TABLE_KEY_DISABLED;
            }
            pagedTableSetEntry(&page->lists[0].table, i, (void *) (s32) gSaveLoadMenuStorage->collectedIds[i], key);
        }
        pagedTableSetTextBox(&page->lists[0].table, 0, 0xA0, 0x19);
        page->lists[0].table.flags |= 4;
        page->lists[0].table.altPageSize &= ~0x80;
    } else {
        page->lists[0].table.altPageSize |= 0x80;
    }
}

/* SaveLoadPageUpdate of the ether page: step 2 picks the caster in rosterTable, step 4 the ether, steps 5 and 6 the
   target (6: an ether for the whole party), which etherHealUse then heals. Back on the list when the caster's EP no
   longer covers the ether. Each case returns instead of breaking: with break its last calls are not tail calls. */
void etherPageUpdate(s32 status, s32 statusBits) {
    SaveLoadMenu *menu = gSaveLoadMenuStorage;
    SaveLoadPage *page = &menu->pages[SAVE_LOAD_PAGE_ETHER];
    PagedTable *casterTable;
    BattleStats *casterStats;
    s32 target;
    s32 caster;
    s32 etherId;

    if (page->lists[0].mode) {
        pagedTableAnimateSlots(&page->lists[0].table);
    }
    stepValueTowardTarget(&page->lists[0].fade);
    stepValueTowardTarget(&page->alpha);
    switch (page->step) {
    /* the caster step; without its label the dispatch tests step < 4 instead of step < 5 */
    case 2:
    default:
        if (statusBits) {
            etherPageListBuild();
        }
        if (status == 0) {
            return;
        }
        if (status > 0) {
            if (page->lists[0].table.filledEntryCount != 0) {
                pagedTableSeek(&gSaveLoadMenuStorage->rosterPickTable[page->roster],
                               gSaveLoadMenuStorage->rosterTable[page->roster].cursor);
                etherPageSetStep(4);
                seVoiceStartDefault(2);
            } else {
                seVoiceStartDefault(3);
            }
        } else {
            /* through the table's address: rosterTable[roster].flags folds the two offsets into one */
            (&gSaveLoadMenuStorage->rosterTable[page->roster])->flags |= 0x1;
            (&gSaveLoadMenuStorage->rosterTable[page->roster])->flags &= ~0x40;
            saveLoadMenuSetPage(SAVE_LOAD_PAGE_MAIN);
        }
        return;
    case 4:
        tiSheetCopyTrailingField(&page->sheet, &page->lists[0].table);
        if (statusBits) {
            gSaveLoadMenuStorage->etherCursor = page->lists[0].table.cursor;
        }
        if (status == 0) {
            return;
        }
        if (status > 0) {
            if (battleSlotEntryGet((s32) pagedTableGetEntryAt(&page->lists[0].table, status - 1))->flags
                & ITEM_TARGETS_PARTY) {
                etherPageSetStep(6);
            } else {
                etherPageSetStep(5);
            }
        } else {
            gSaveLoadMenuStorage->voiceControlBits &= ~SAVE_LOAD_CONTROL_ROSTER_MARKS;
            pagedTableSeek(&gSaveLoadMenuStorage->rosterTable[page->roster],
                           gSaveLoadMenuStorage->rosterPickTable[page->roster].cursor);
            etherPageSetStep(2);
        }
        return;
    case 5:
    case 6:
        /* the last call of this case is not a tail call: an early return for status 0 makes it one */
        if (status != 0) {
            if (status > 0) {
                target = battleRosterEntryIdGet(gSaveLoadMenuStorage->rosterTable[page->roster].cursor,
                                                page->roster);
                caster = battleRosterEntryIdGet(gSaveLoadMenuStorage->rosterPickTable[page->roster].cursor,
                                                page->roster);
                if (etherHealUse(caster, target, (s32) pagedTableGetCurrentEntry(&page->lists[0].table))) {
                    casterStats = unitGetValueById(caster);
                    if (page->step == 2) {
                        casterTable = &gSaveLoadMenuStorage->rosterTable[page->roster];
                    } else {
                        casterTable = &gSaveLoadMenuStorage->rosterPickTable[page->roster];
                    }
                    etherId = (s32) pagedTableGetCurrentEntry(&page->lists[0].table);
                    if (casterStats->ep <
                        unitEntryCostCheck(battleRosterEntryIdGet((s32) pagedTableGetCurrentEntry(casterTable), 0),
                                           etherId)) {
                        etherPageSetStep(4);
                        pagedTableSetSlotByte(&page->lists[0].table, page->lists[0].table.cursor, 0x80);
                    }
                    seVoiceStartDefault(2);
                } else {
                    seVoiceStartDefault(3);
                }
                return;
            }
            etherPageSetStep(4);
            pagedTableSetSlotByte(&page->lists[0].table, page->lists[0].table.cursor, 0x80);
        }
        break;
    }
}

/* Enters step of the ether page: 4 lists the caster's ethers, 5 and 6 pick the target (6 marks the whole party),
   any other step picks the caster and lays out the ether list. */
void etherPageSetStep(s32 step) {
    SaveLoadMenu *menu = gSaveLoadMenuStorage;
    SaveLoadPage *page = &menu->pages[SAVE_LOAD_PAGE_ETHER];
    PagedTable *table;

    if (page->step != step) {
        page->previousStep = page->step;
        page->step = step;
    }
    switch (step) {
    /* the caster step; without its label the dispatch tests step < 4 instead of step < 5 */
    case 2:
    default:
        page->roster = 0;
        setSteppedTarget(&menu->colorScaleStep, 0x80);
        gSaveLoadMenuStorage->voiceControlBits &= ~SAVE_LOAD_CONTROL_ROSTER_MARKS;
        sheetSetIndex(messageTextGet(0x190));
        /* through the table's address: rosterTable[roster].flags folds the two offsets into one */
        (&gSaveLoadMenuStorage->rosterTable[page->roster])->flags &= ~0x1;
        (&gSaveLoadMenuStorage->rosterTable[page->roster])->flags |= 0x40;
        (&gSaveLoadMenuStorage->rosterPickTable[page->roster])->flags |= 0x1;
        /* one table local for the list here and the target roster in steps 5 and 6: with &page->lists[0].table in both
           calls the page pointer is not copied */
        table = &page->lists[0].table;
        pagedTableSetPageSizes(table, 10, 0x20);
        etherPageListBuild();
        page->lists[0].mode = 1;
        page->lists[0].table.flags |= 0x5;
        setSteppedTarget(&page->lists[0].fade, 0x80);
        sceneSetActiveRecord(&gSaveLoadMenuStorage->rosterTable[page->roster]);
        tiSheetCopyFields(&page->sheet, table);
        page->sheet.originX = CELL_GS_X(0x10);
        page->sheet.originY = CELL_GS_Y(0x2F);
        page->sheet.rows = 10;
        page->sheet.valueColumn = 3;
        page->sheet.valueColumnB = 2;
        page->sheet.cellWidthA = 0x9E << 4;
        page->sheet.cellWidthB = 0x2A << 4;
        page->sheet.columns = 1;
        page->sheet.cellWidthC = 0;
        page->sheet.title = messageTextGet(0x54);
        page->sheet.messageText = messageTextGet(0x3E);
        page->sheet.textB = 0;
        setSteppedTarget(&page->alpha, 0);
        break;
    case 4:
        sheetSetIndex(messageTextGet(0x191));
        (&gSaveLoadMenuStorage->rosterTable[page->roster])->flags &= ~0x60;
        (&gSaveLoadMenuStorage->rosterPickTable[page->roster])->flags &= ~0x1;
        (&gSaveLoadMenuStorage->rosterTable[page->roster])->flags |= 0x1;
        page->lists[0].table.flags &= ~0x1;
        (&gSaveLoadMenuStorage->rosterTable[page->roster])->altPageSize &= ~0x40;
        sceneSetActiveRecord(&page->lists[0].table);
        etherPageListBuild();
        if (!gTargetingSlotsDisabled[0]) {
            pagedTableSeek(&page->lists[0].table, gSaveLoadMenuStorage->etherCursor);
        }
        setSteppedTarget(&page->alpha, 0x80);
        break;
    case 5:
    case 6:
        sheetSetIndex(messageTextGet(0x192));
        setSteppedTarget(&gSaveLoadMenuStorage->colorScaleStep, 0x80);
        gSaveLoadMenuStorage->voiceControlBits |= SAVE_LOAD_CONTROL_ROSTER_MARKS;
        table = &gSaveLoadMenuStorage->rosterTable[page->roster];
        table->flags &= ~0x1;
        table->flags |= 0x40;
        if (step == 6) {
            table->flags |= 0x20;
            table->altPageSize |= 0x40;
        }
        sceneSetActiveRecord(table);
        break;
    }
    helpBarTextSet(messageTextGet(0x1));
}

/* SaveLoadPageDraw of the ether page: the ethers with their EP cost for the caster (highlighted while a target is
   picked), then the help text of the current ether. */
void etherPageDraw(s32 rawAlpha) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_ETHER];
    PagedTable *casterTable;
    s32 alpha = rawAlpha & 0xFF;
    /* the faded alpha in its own local: inside the call's argument the product lands in another register */
    s32 fadedAlpha;
    s32 etherId;
    u32 colour;
    s32 i;

    fontQueueColorState(0x80808080);
    if (page->step == 2) {
        casterTable = &gSaveLoadMenuStorage->rosterTable[page->roster];
    } else {
        casterTable = &gSaveLoadMenuStorage->rosterPickTable[page->roster];
    }
    if (page->lists[0].fade.level != 0) {
        fadedAlpha = (alpha * page->lists[0].fade.level) >> 7;
        xglFontSetAlphaScale(fadedAlpha & 0xFF);
        sheetFrameDrawGrid(&page->sheet);
        sheetFrameDrawBox(&page->sheet);
        for (i = 0; i < page->lists[0].table.filledEntryCount; i++) {
            /* the slot byte is read twice; this first result is not used */
            pagedTableGetSlotByte(&page->lists[0].table, i);
            if (pagedTableGetSlotByte(&page->lists[0].table, i) > 0x10) {
                colour = 0x80767B5D;
            } else {
                colour = 0x80626262;
            }
            if (page->step >= 5) {
                sheetFrameDrawHighlight(&page->sheet, i, (i == page->lists[0].table.cursor) ? 0x5AF98980 : 0xF98980);
                if (i == page->lists[0].table.cursor) {
                    colour = 0x80785C5A;
                }
            } else {
                sheetFrameSetCellAlpha(&page->sheet, i, pagedTableGetSlotByte(&page->lists[0].table, i) >> 1);
            }
            if (pagedTableGetKeyAt(&page->lists[0].table, i) & PAGED_TABLE_KEY_DISABLED) {
                colour = colorBlendAverage(0x80000000, colour);
            }
            etherId = (s32) pagedTableGetEntryAt(&page->lists[0].table, i);
            /* the record itself is not used: only its name is drawn */
            battleSlotEntryGet(etherId);
            sheetFrameDrawText(&page->sheet, i, colour, battleSlotEntryTextGet(etherId, 0));
            sheetFrameDrawValue(
                &page->sheet, i, colour,
                unitEntryCostCheck(battleRosterEntryIdGet((s32) pagedTableGetCurrentEntry(casterTable), 0), etherId));
        }
    }
    if (page->alpha.level != 0) {
        fadedAlpha = (alpha * page->alpha.level) >> 7;
        xglFontSetAlphaScale(fadedAlpha & 0xFF);
        etherId = (s32) pagedTableGetCurrentEntry(&page->lists[0].table);
        fontQueueColorState(0x80626262);
        entryTextBoxDrawKeepColour(0x10, 0x12A, battleSlotEntryTextGet(etherId, 1), 0xD8);
    }
    xglFontSetAlphaScale(alpha);
}

/* Moves the skill-board cursor up to the nearest visible row (row 0 also resets the page), sizes the detail list
   (one entry for the last row, four otherwise) and greys its entries when the row cannot be learned. */
void skillBoardPageListBuild(void) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_SKILL_BOARD];
    s32 i;

    for (;;) {
        if (skillBoardRowVisible(gSaveLoadMenuStorage->cameraActor.character, gSaveLoadMenuStorage->cameraActor.page,
                                 gSaveLoadMenuStorage->cameraActor.row)) {
            break;
        }
        gSaveLoadMenuStorage->cameraActor.row--;
        if (gSaveLoadMenuStorage->cameraActor.row == 0) {
            gSaveLoadMenuStorage->cameraActor.page = 0;
            break;
        }
    }
    /* read as an array: the plain u8 declaration gives a gp-relative load, the original loads it by %hi/%lo */
    if (gTargetingSlotsDisabled[0]) {
        pagedTableSeek(&page->lists[1].table, 0);
    }
    if (gSaveLoadMenuStorage->cameraActor.row == 7) {
        pagedTableSetCount(&page->lists[1].table, 1);
    } else {
        pagedTableSetCount(&page->lists[1].table, 4);
    }
    if (skillBoardRowAvailable(gSaveLoadMenuStorage->cameraActor.character, gSaveLoadMenuStorage->cameraActor.page,
                               gSaveLoadMenuStorage->cameraActor.row)) {
        for (i = 0; i < page->lists[1].table.filledEntryCount; i++) {
            /* without table the capacity is read at +0x78 from page instead of through a copy of the table */
            PagedTable *table = &page->lists[1].table;
            /* the mask stays in a register: plain "flags &= ~PAGED_TABLE_KEY_DISABLED" compiles to andi */
            s32 disabledMask = ~PAGED_TABLE_KEY_DISABLED;

            if (table->capacity != 0) {
                table->entryKeys[i].flags &= disabledMask;
            }
        }
    } else {
        for (i = 0; i < page->lists[1].table.filledEntryCount; i++) {
            PagedTable *table = &page->lists[1].table;

            if (table->capacity != 0) {
                table->entryKeys[i].flags |= PAGED_TABLE_KEY_DISABLED;
            }
        }
    }
}

/* One frame of the skill-board page: fades, the step's input (8 moves the board cursor, 9 picks a node, 10 runs the
   Yes/No prompt, 12 plays the last-row animation) and the detail list fade while the cursor rests. */
void skillBoardPageUpdate(s32 status, s32 statusBits) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_SKILL_BOARD];
    PagedTable *detailTable;
    s32 roster;
    s32 boardPage;
    s32 boardRow;
    s32 cursor;
    s32 cost;
    const char *text;

    stepValueTowardTarget(&page->alpha);
    stepValueTowardTarget(&page->lists[1].fade);
    if (page->lists[0].mode != 0) {
        pagedTableAnimateSlots(&page->lists[0].table);
    }
    if (page->lists[1].mode != 0) {
        pagedTableAnimateSlots(&page->lists[1].table);
    }
    if (gSaveLoadMenuStorage->voiceControlBits & SAVE_LOAD_CONTROL_ROSTER_MOVED) {
        if (page->step == 8 || page->step == 9) {
            roster = page->roster;
            gSaveLoadMenuStorage->cameraActor.character =
                battleRosterEntryIdGet(gSaveLoadMenuStorage->rosterTable[roster].cursor, roster);
            skillBoardPageListBuild();
        }
    }
    switch (page->step) {
    case 2:
    case 3:
    case 4:
    default:
        if (status != 0) {
            if (status > 0) {
                skillBoardPageSetStep(8);
            } else {
                gSaveLoadMenuStorage->voiceControlBits &= ~0x80;
                /* pointer form: rosterTable[page->roster].flags folds the offset into the load, swapping registers */
                (gSaveLoadMenuStorage->rosterTable + page->roster)->flags |= 1;
                saveLoadMenuSetPage(0);
            }
        } else if (statusHeaderIsReadyMode20()) {
            skillBoardPageSetStep(7);
        }
        break;
    case 8:
        boardPage = gSaveLoadMenuStorage->cameraActor.page;
        boardRow = gSaveLoadMenuStorage->cameraActor.row;
        /* the board pages sit in a column 2, 0, 1, 3; up and down pick the neighbour, left and right step the row.
           The tables are unsized: with [4] both share one stack slot */
        if (getStatusHeader()->repeated & PAD_UP) {
            s32 pageAbove[] = { 2, 0, 2, 1 };
            boardPage = pageAbove[boardPage & 3];
        } else if (getStatusHeader()->repeated & PAD_DOWN) {
            s32 pageBelow[] = { 1, 3, 0, 3 };
            boardPage = pageBelow[boardPage & 3];
        }
        if (getStatusHeader()->repeated & PAD_LEFT) {
            boardRow--;
        }
        if (getStatusHeader()->repeated & PAD_RIGHT) {
            boardRow++;
        }
        if (boardRow == 0) {
            boardPage = 0;
        }
        if (getStatusHeader()->repeated & (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT)) {
            if (skillBoardRowVisible(gSaveLoadMenuStorage->cameraActor.character, boardPage, boardRow)) {
                if (gSaveLoadMenuStorage->cameraActor.page != boardPage ||
                    gSaveLoadMenuStorage->cameraActor.row != boardRow) {
                    seVoiceStartDefault(1);
                }
                gSaveLoadMenuStorage->cameraActor.page = boardPage;
                gSaveLoadMenuStorage->cameraActor.row = boardRow;
                skillBoardPageListBuild();
            }
        }
        tiSheetCopyTrailingField(&page->sheet, &page->lists[1].table);
        if (getStatusHeader()->pressed & PAD_SQUARE) {
            seVoiceStartDefault(6);
            gSaveLoadMenuStorage->cameraActor.nodeListHidden ^= 1;
            sceneMcStateSetupRequest(0x1F,
                                     messageTextGet(gSaveLoadMenuStorage->cameraActor.nodeListHidden ? 0x2D : 0x26));
        } else if (statusHeaderIsReadyMode20()) {
            seVoiceStartDefault(2);
            gSaveLoadMenuStorage->cameraActor.cursorLit = 0;
            skillBoardPageSetStep(9);
        } else if (statusHeaderIsReadyMode40()) {
            seVoiceStartDefault(8);
            steppedObjectLower(&gSaveLoadMenuStorage->cameraActor);
            skillBoardPageSetStep(2);
        }
        break;
    case 9:
        tiSheetCopyTrailingField(&page->sheet, &page->lists[1].table);
        if (getStatusHeader()->pressed & PAD_SQUARE) {
            seVoiceStartDefault(6);
            gSaveLoadMenuStorage->cameraActor.nodeListHidden ^= 1;
            sceneMcStateSetupRequest(0x1F,
                                     messageTextGet(gSaveLoadMenuStorage->cameraActor.nodeListHidden ? 0x2D : 0x26));
        } else if (statusHeaderIsReadyMode20()) {
            if (!skillBoardRowAvailable(gSaveLoadMenuStorage->cameraActor.character,
                                        gSaveLoadMenuStorage->cameraActor.page,
                                        gSaveLoadMenuStorage->cameraActor.row)) {
                seVoiceStartDefault(3);
            } else if (!skillBoardRowBitTest(gSaveLoadMenuStorage->cameraActor.character,
                                             gSaveLoadMenuStorage->cameraActor.page,
                                             gSaveLoadMenuStorage->cameraActor.row, page->lists[1].table.cursor)) {
                cost = skillBoardNodeCostGet(gSaveLoadMenuStorage->cameraActor.character,
                                             gSaveLoadMenuStorage->cameraActor.page,
                                             gSaveLoadMenuStorage->cameraActor.row, page->lists[1].table.cursor);
                if (expRecordGet(gSaveLoadMenuStorage->cameraActor.character)->expPoints < cost) {
                    seVoiceStartDefault(3);
                    page->selectedEntry = 0;
                    skillBoardPageSetStep(11);
                } else {
                    seVoiceStartDefault(2);
                    skillBoardPageSetStep(10);
                }
            }
        } else if (status < 0) {
            skillBoardPageSetStep(8);
        }
        break;
    case 10:
        if (choicePromptUpdate(&gSaveLoadMenuStorage->prompt, 1)) {
            detailTable = &page->lists[1].table;
            cursor = detailTable->cursor;
            if (detailTable->capacity != 0) {
                detailTable->entryKeys[cursor].flags &= ~PAGED_TABLE_KEY_DIMMED;
            }
            /* the cursor is read again here: passing the local drops the reload after the key store */
            pagedTableSetSlotByte(detailTable, detailTable->cursor, 0x80);
            if (gSaveLoadMenuStorage->prompt.state != 0) {
                seVoiceStartDefault(8);
                skillBoardPageSetStep(9);
            } else {
                seVoiceStartDefault(0x1E);
                skillBoardNodeLearn(gSaveLoadMenuStorage->cameraActor.character,
                                    gSaveLoadMenuStorage->cameraActor.page, gSaveLoadMenuStorage->cameraActor.row,
                                    page->lists[1].table.cursor);
                if (gSaveLoadMenuStorage->cameraActor.page < 2 &&
                    !skillBoardLastRowNodeTest(gSaveLoadMenuStorage->cameraActor.character,
                                               gSaveLoadMenuStorage->cameraActor.page) &&
                    skillBoardRowAvailable(gSaveLoadMenuStorage->cameraActor.character,
                                           gSaveLoadMenuStorage->cameraActor.page, 7)) {
                    gSaveLoadMenuStorage->cameraActor.nodeListHidden = 0;
                    skillBoardLastRowNodeLearn(gSaveLoadMenuStorage->cameraActor.character,
                                               gSaveLoadMenuStorage->cameraActor.page);
                    skillBoardPageSetStep(12);
                } else {
                    skillBoardPageSetStep(9);
                }
            }
        }
        break;
    case 11:
        if (statusHeaderIsReadyMode20() || statusHeaderIsReadyMode40()) {
            seVoiceStartDefault(8);
            skillBoardPageSetStep(9);
        }
        break;
    case 12:
        stepValueTowardTarget(&gSaveLoadMenuStorage->cameraActor.steppedValues[1]);
        if (gSaveLoadMenuStorage->cameraActor.row != 7 &&
            gSaveLoadMenuStorage->cameraActor.steppedValues[1].level >= 0x400) {
            gSaveLoadMenuStorage->cameraActor.row = 7;
            skillBoardPageListBuild();
            seVoiceStartDefault(0x1E);
        }
        if (gSaveLoadMenuStorage->cameraActor.steppedValues[1].level == 0x1000) {
            if (statusHeaderIsReadyMode20() || statusHeaderIsReadyMode40()) {
                seVoiceStartDefault(2);
                skillBoardPageSetStep(9);
            }
        }
        break;
    case 5:
        if (recordIsLoaded()) {
            gSaveLoadMenuStorage->autoplayTick = 0x90;
            skillBoardPageSetStep(8);
        }
        break;
    case 6:
        if (statusHeaderIsReadyMode20() || statusHeaderIsReadyMode40()) {
            page->choice++;
            text = messageTextGet(page->choice * 2 + 0x352);
            seVoiceStartDefault(2);
            if (text[0] == 'e' && text[1] == 0) {
                gSaveLoadMenuStorage->voiceControlBits &= ~SAVE_LOAD_CONTROL_NO_EXIT;
                skillBoardPageSetStep(8);
            }
        }
        break;
    case 7:
        if (statusHeaderIsReadyMode20() || statusHeaderIsReadyMode40()) {
            seVoiceStartDefault(8);
            skillBoardPageSetStep(2);
        }
        break;
    }
    if (page->step == 8 || page->step == 9) {
        if (getStatusHeader()->held != 0 ||
            (gSaveLoadMenuStorage->cameraActor.nodeListHidden != 0 && page->step == 8)) {
            page->lists[0].fade.level = 0;
            setSteppedValue(&page->lists[1].fade, 0, 0);
        } else if (page->lists[1].fade.targetLevel == 0) {
            page->lists[0].fade.level++;
            if (page->lists[0].fade.level >= 0x5A) {
                setSteppedValue(&page->lists[1].fade, 0, 0x1E0);
            }
        }
    }
    if (page->step != 10) {
        choicePromptUpdate(&gSaveLoadMenuStorage->prompt, 0);
    }
}

/* Enters a step of the skill-board page: steps 1 to 4 build the four-entry node list and attach the board camera,
   5 and 6 leave the page, 7 shows the message window, 8 and 9 move the pad between the board and the node list
   and 10 to 12 run the Yes/No prompt. The menu local is read once before the switch; writing the global at each
   use reloads it inside the cases. */
void skillBoardPageSetStep(s32 step) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_SKILL_BOARD];
    SaveLoadMenu *menu;
    PagedTable *detailTable;
    s32 cursor;
    s32 flagMask;

    setSteppedValue(&page->lists[0].fade, 0, 0);
    setSteppedValue(&page->lists[1].fade, 0, 0);
    if (page->step != step) {
        page->previousStep = page->step;
        page->step = step;
    }
    menu = gSaveLoadMenuStorage;
    menu->messageDraw = 0;
    switch (step) {
    case 2:
    case 3:
    case 4:
    default:
        detailTable = &page->lists[1].table;
        menu->voiceControlBits = (menu->voiceControlBits & ~0x8) | 0x80;
        sceneMcStateSetupRequest(0x17, 0);
        page->roster = 0;
        setSteppedTarget(&gSaveLoadMenuStorage->colorScaleStep, 0x80);
        sceneSetStepTargets(0x80);
        setSteppedTarget(&page->alpha, 0);
        sheetSetIndex(messageTextGet(0x1C3));
        /* pointer sum: the indexed form folds the field offset into the address */
        (gSaveLoadMenuStorage->rosterTable + page->roster)->flags &= ~PAGED_TABLE_CURSOR_UNLIT;
        page->lists[0].mode = 0;
        sceneSetActiveRecord(&gSaveLoadMenuStorage->rosterTable[page->roster]);
        if (gXglMcAgedEntries.flag46) {
            cameraActorAttach(&gSaveLoadMenuStorage->cameraActor,
                              battleRosterEntryIdGet(gSaveLoadMenuStorage->rosterTable[page->roster].cursor,
                                                     page->roster),
                              0, 0);
        } else {
            cameraActorAttach(&gSaveLoadMenuStorage->cameraActor,
                              battleRosterEntryIdGet(gSaveLoadMenuStorage->rosterTable[page->roster].cursor,
                                                     page->roster),
                              gSaveLoadMenuStorage->cameraActor.page, gSaveLoadMenuStorage->cameraActor.row);
        }
        pagedTableSetPageSizes(detailTable, 4, 0x80);
        pagedTableAppend(detailTable, (void *) 0, 2);
        pagedTableAppend(detailTable, (void *) 1, 2);
        pagedTableAppend(detailTable, (void *) 2, 2);
        pagedTableAppend(detailTable, (void *) 3, 2);
        pagedTableSetTextBox(detailTable, 0, 0xEC, 0x16);
        detailTable->flags |= PAGED_TABLE_CURSOR_UNLIT;
        gSaveLoadMenuStorage->pendingMode = 0;
        break;
    case 8:
        detailTable = &page->lists[1].table;
        sceneMcStateSetupRequest(0x1F, messageTextGet(menu->cameraActor.nodeListHidden ? 0x2D : 0x26));
        sheetSetIndex(messageTextGet(0x1C8));
        sceneSetStepTargets(0);
        steppedObjectRaise(&gSaveLoadMenuStorage->cameraActor);
        setSteppedTarget(&page->alpha, 0x80);
        sceneSetActiveRecord(0);
        page->lists[1].mode = 2;
        gSaveLoadMenuStorage->cameraActor.character =
            battleRosterEntryIdGet(gSaveLoadMenuStorage->rosterTable[page->roster].cursor, page->roster);
        skillBoardPageListBuild();
        detailTable->flags |= PAGED_TABLE_CURSOR_UNLIT;
        gSaveLoadMenuStorage->cameraActor.cursorLit = 1;
        gSaveLoadMenuStorage->pendingMode = 2;
        break;
    case 9:
        detailTable = &page->lists[1].table;
        sceneMcStateSetupRequest(0x1F, messageTextGet(menu->cameraActor.nodeListHidden ? 0x2D : 0x26));
        sheetSetIndex(messageTextGet(0x1C9));
        /* the mask local is needed: detailTable->flags &= ~PAGED_TABLE_CURSOR_UNLIT loads the word before the mask */
        flagMask = ~PAGED_TABLE_CURSOR_UNLIT;
        detailTable->flags &= flagMask;
        sceneSetActiveRecord(detailTable);
        break;
    case 10:
        detailTable = &page->lists[1].table;
        cursor = detailTable->cursor; /* read before the capacity test, as the original orders the loads */
        if (detailTable->capacity != 0) {
            detailTable->entryKeys[cursor].flags |= PAGED_TABLE_KEY_DIMMED;
        }
        sceneMcStateSetupRequest(7, 0);
        sheetSetIndex(messageTextGet(0x1CD));
        sceneSetActiveRecord(0);
        choicePromptInit(&gSaveLoadMenuStorage->prompt, messageTextGet(0x1CC), 1, 0x100);
        break;
    case 11:
        sceneMcStateSetupRequest(7, 0);
        sceneSetActiveRecord(0);
        break;
    case 12:
        sceneMcStateSetupRequest(7, 0);
        sceneSetActiveRecord(0);
        setSteppedValue(&gSaveLoadMenuStorage->cameraActor.steppedValues[1], 0, 0x1000);
        break;
    case 5:
        sceneMcStateSetupRequest(0, 0);
        sceneSetStepTargets(0);
        setSteppedTarget(&page->alpha, 0);
        sheetSetIndex(0);
        gSaveLoadMenuStorage->voiceControlBits |= SAVE_LOAD_CONTROL_NO_EXIT;
        break;
    case 6:
        sceneMcStateSetupRequest(0, 0);
        sceneSetStepTargets(0);
        setSteppedTarget(&page->alpha, 0x80);
        sheetSetIndex(0);
        setStatusBits(0xFFFF, 0xFFFF);
        gSaveLoadMenuStorage->voiceControlBits &= ~SAVE_LOAD_CONTROL_AUTOPLAY;
        page->choice = 0;
        break;
    case 7:
        sceneMcStateSetupRequest(7, 0);
        sceneSetActiveRecord(0);
        gSaveLoadMenuStorage->messageDraw = sceneShowMsgPair1D1;
        break;
    }
    if (step == 5 || step == 6) {
        helpBarTextSet(0);
    } else {
        helpBarTextSet(messageTextGet(2));
    }
}

/* Draws the skill-board page: the character and the board with the node list, the description of the node under
   the cursor, the legend of the three node cells, and the message window or prompt of steps 6, 10, 11 and 12. */
void skillBoardPageDraw(s32 rawAlpha) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_SKILL_BOARD];
    s32 fontAlpha = rawAlpha & 0xFF;
    s32 fadedAlpha;
    s32 listY;
    PagedTable *detailTable;
    s32 nodeType;
    const char *titleText;
    const char *formatText;

    if (page->alpha.level != 0) {
        fadedAlpha = (fontAlpha * page->alpha.level) >> 7;
        xglFontResetState();
        xglFontSetAlphaScale(fadedAlpha & 0xFF);
        fontQueueColorState(0x80808080);
        characterExpPanelDraw(0x10, 0x2F, gSaveLoadMenuStorage->cameraActor.character);
        if (gSaveLoadMenuStorage->cameraActor.row > 0) {
            slotHelpTextDraw(0xB0, 0x2F, gSaveLoadMenuStorage->cameraActor.character,
                          gSaveLoadMenuStorage->cameraActor.page);
        }
        if (gSaveLoadMenuStorage->cameraActor.page == 3 && gSaveLoadMenuStorage->cameraActor.nodeListHidden) {
            listY = 0x80;
        } else {
            listY = 0x11E;
        }
        if ((!gSaveLoadMenuStorage->cameraActor.nodeListHidden && page->step >= 8) || page->step >= 9) {
            detailTable = &page->lists[1].table;
            skillBoardNodeListDraw(0x10, listY, &gSaveLoadMenuStorage->cameraActor, detailTable);
            if (page->step >= 9) {
                /* row 7 is the last row of a board page */
                if (gSaveLoadMenuStorage->cameraActor.row == 7
                    && (pagedTableGetKeyAt(detailTable, detailTable->cursor) & PAGED_TABLE_KEY_DISABLED)) {
                    fontQueueColorState(0x80626262);
                    entryTextBoxDrawKeepColour(0x110, listY, messageTextGet(0x165), 0xE0);
                } else {
                    nodeType = skillBoardNodeTypeGet(gSaveLoadMenuStorage->cameraActor.character,
                                                     gSaveLoadMenuStorage->cameraActor.page,
                                                     gSaveLoadMenuStorage->cameraActor.row,
                                                     page->lists[1].table.cursor);
                    lookupEntryByKind(0x110, listY, nodeType,
                                      skillBoardNodeValueGet(gSaveLoadMenuStorage->cameraActor.character,
                                                             gSaveLoadMenuStorage->cameraActor.page,
                                                             gSaveLoadMenuStorage->cameraActor.row,
                                                             page->lists[1].table.cursor));
                }
            }
        }
    }
    if (page->lists[1].fade.level != 0) {
        fadedAlpha = (fontAlpha * page->lists[1].fade.level) >> 9;
        xglFontSetAlphaScale(fadedAlpha & 0xFF);
        entryTextBoxDraw(0x10, 0x8E, 0, 0x90);
        fontQueueColorState(0x80808080);
        fontDrawRectOfCell(CELL_GS_X(0x17), CELL_GS_Y(0xA1), 0xC);
        fontDrawRectOfCell(CELL_GS_X(0x17), CELL_GS_Y(0xB7), 0xD);
        fontDrawRectOfCell(CELL_GS_X(0x17), CELL_GS_Y(0xCD), 0xE);
        xglFontPrintTitle();
        xglFontPrintEscapeByte(0xE);
        xglFontPrintExtendedColor(0, 0, 0);
        xglFontSetColor(0x62, 0x62, 0x62);
        xglFontPrintAlphaCommand(0x44, 0, 0x80);
        xglFontPrintIndexed(0x3C, 0xA0, messageTextGet(0x1F8));
        xglFontPrintIndexed(0x3C, 0xB6, messageTextGet(0x1F9));
        xglFontPrintIndexed(0x3C, 0xCC, messageTextGet(0x1FA));
    }
    xglFontSetAlphaScale(fontAlpha);
    if (page->step == 11) {
        xglFontResetState();
        fontQueueColorState(0x40000000);
        fontQueueSprite(CELL_GS_X(0), CELL_GS_Y(0), CELL_GS_X(0x200), CELL_GS_Y(0x1C0));
        titleText = messageTextGet(0x5A);
        centeredTextWindowDraw(0x100, 0xA0, titleText, messageTextGet(page->selectedEntry + 0x1CA));
    }
    if (page->step == 10) {
        xglFontResetState();
        choicePromptDraw(&gSaveLoadMenuStorage->prompt, 0, 0xAE);
    }
    if (page->step == 12 && gSaveLoadMenuStorage->cameraActor.steppedValues[1].level == 0x1000) {
        xglFontResetState();
        fontQueueColorState(0x40000000);
        fontQueueSprite(CELL_GS_X(0), CELL_GS_Y(0), CELL_GS_X(0x200), CELL_GS_Y(0x1C0));
        formatText = messageTextGet(0x1CE);
        sprintf(gFontNumberBuffer, formatText, messageTextGet(gSaveLoadMenuStorage->cameraActor.page + 0x1FB));
        centeredTextWindowDraw(0x100, 0xA0, gFontNumberBuffer,
                               messageTextGet(gSaveLoadMenuStorage->cameraActor.page + 0x1CF));
    }
    if (page->step == 6) {
        xglFontResetState();
        fontQueueColorState(0x40000000);
        fontQueueSprite(CELL_GS_X(0), CELL_GS_Y(0), CELL_GS_X(0x200), CELL_GS_Y(0x1C0));
        titleText = messageTextGet(page->choice * 2 + 0x352);
        multiLineTextWindowDraw(0x100, 0xA0, titleText, messageTextGet(page->choice * 2 + 0x353));
    }
    xglFontSetAlphaScale(fontAlpha);
}

/* Update of the options page: the selected entry's help text, the monitor setup, the option reset and the toggles of
   the save-image options; cancel closes the page. */
void voicePageUpdate(s32 status, s32 statusBits) {
    SaveLoadPage *page = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_VOICE];
    s32 entry;
    void *monitorBuffer;

    helpBarTextSet(messageTextGet(page->lists[0].mode != 0 ? 0x1C1 : 8));
    if (page->lists[0].mode == 0) {
        pagedTableAnimateSlots(&page->lists[0].table);
        if (status < 0) {
            saveLoadMenuSetPage(SAVE_LOAD_PAGE_MAIN);
        } else {
            entry = (s32) pagedTableGetCurrentEntry(&page->lists[0].table);
            sheetSetIndex(messageTextGet(entry + 0x1A4));
            if (statusHeaderIsReadyMode20()) {
                switch (entry) {
                case 4:
                    monitorBuffer = memPoolAlloc(0x2800);
                    seVoiceStartDefault(2);
                    statusBlockFrameUpdate();
                    monitorSetupRun(monitorBuffer);
                    memPoolFree(monitorBuffer);
                    break;
                case 6:
                    xglMcOptionsReset();
                    monitorSetupRun(MONITOR_RESET);
                    seVoiceStartDefault(2);
                    break;
                case 7:
                    seVoiceStartDefault(3);
                    break;
                }
            } else if (getStatusHeader()->pressed & (PAD_RIGHT | PAD_LEFT)) {
                switch (entry) {
                case 0:
                    gXglMcAgedEntries.flag28 ^= 1;
                    soundDriverSetStreamMode(gXglMcAgedEntries.flag28);
                    seVoiceStartDefault(1);
                    break;
                case 1:
                    gXglMcAgedEntries.flag3F ^= 1;
                    seVoiceStartDefault(1);
                    break;
                case 2:
                    gXglMcAgedEntries.flag42 ^= 1;
                    if (gXglMcAgedEntries.flag42 == 0) {
                        Vibration_Stop();
                        padSetLatchedValue(10);
                        Vibration_Set_Strong(0x80, 0x10, 0x3C);
                    }
                    seVoiceStartDefault(1);
                    break;
                case 3:
                    gXglMcAgedEntries.flag46 ^= 1;
                    seVoiceStartDefault(1);
                    break;
                case 5:
                    xglMcOption3ECycle(getStatusHeader()->pressed & PAD_LEFT ? -1 : 1);
                    seVoiceStartDefault(1);
                    break;
                case 8:
                    gXglMcAgedEntries.flag47 ^= 1;
                    seVoiceStartDefault(1);
                    break;
                }
            }
        }
    } else if (statusHeaderIsReadyMode20() || statusHeaderIsReadyMode40()) {
        page->lists[0].mode = 0;
        setSteppedTarget(&page->alpha, 0);
        sceneMcStateSetupRequest(0x17, 0);
        sceneSetActiveRecord(&page->lists[0].table);
        seVoiceStartDefault(8);
    }
    stepValueTowardTarget(&page->alpha);
}

void seVoiceDrawAlpha(s32 rawAlpha) {
    s32 fontAlpha;
    SaveLoadPage *voice;

    fontAlpha = rawAlpha & 0xFF;
    voice = &gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_VOICE];
    xglFontSetAlphaScale(((fontAlpha * (0x80 - voice->alpha.level)) >> 7) & 0xFF);
    optionListDraw(0x30, 0x30, &voice->lists[0].table, 0);
    xglFontSetAlphaScale(fontAlpha);
}

void seVoiceRestart(s32 status, s32 statusBits) {
    func_002D3D38();
    gSaveLoadMenuStorage->voiceControlBits |= SAVE_LOAD_CONTROL_MAIN_KEYS;
    if (soundFlagAIsSet() == 0) {
        return;
    }
    gSaveLoadMenuStorage->voiceControlBits &= ~SAVE_LOAD_CONTROL_NO_EXIT;
    releaseStateBuffers();
    if (getStatusHeader()->pressed & PAD_TRIANGLE) {
        gSaveLoadMenuStorage->startPending = 1;
        seVoiceStartDefault(7);
        return;
    }
    saveLoadMenuSetPage(0);
}

void seFontApplyAlpha(s32 rawAlpha) {
    xglFontSetAlphaScale(rawAlpha & 0xFF);
    frameStateUpdate();
    fontQueueSpriteBlack();
}

void seVoiceRefreshState(s32 status, s32 statusBits)
{
  s32 voiceControlBitsRefreshed;
  seFrameUpdate();
  if (seIsEnabled() != 0)
  {
    voiceControlBitsRefreshed = gSaveLoadMenuStorage->voiceControlBits | SAVE_LOAD_CONTROL_MAIN_KEYS;
  }
  else
  {
    voiceControlBitsRefreshed = gSaveLoadMenuStorage->voiceControlBits & ~SAVE_LOAD_CONTROL_MAIN_KEYS;
  }
  gSaveLoadMenuStorage->voiceControlBits = voiceControlBitsRefreshed;
  if (!(seIsInitialized() != 0))
  {
    return;
  }
  gSaveLoadMenuStorage->voiceControlBits &= ~SAVE_LOAD_CONTROL_NO_EXIT;
  seSystemShutdown();
  if (getStatusHeader()->pressed & PAD_TRIANGLE)
  {
    seVoiceStartDefault(7);
    gSaveLoadMenuStorage->startPending = 1;
    return;
  }
  saveLoadMenuSetPage(0);
}

void seFontApplyFullAlpha(s32 rawAlpha) {
    s32 fontAlpha;

    fontAlpha = rawAlpha & 0xFF;
    xglFontSetAlphaScale(fontAlpha);
    if (fontAlpha != 0x80) {
        return;
    }
    seSettingsHookUpdate();
    fontQueueSpriteBlack();
}

/* One frame of the menu: the roster and main-list keys, the gated main entry, the active table and the page update,
   the roster animations, the exit key, the autoplay run, the fades and the staged opening. */
void saveLoadMenuUpdate(void) {
    /* holds the global where the original keeps it in one register, read again after each call; a statement that
       passes a field to a call reads the global itself */
    SaveLoadMenu *menu;
    /* the LOCKED and NO_EXIT tests read the bits through a local: tested in place, the branch slots reuse the load */
    u16 controlBits;
    s32 statusBits = 0;
    s32 status = 0;

    menu = gSaveLoadMenuStorage;
    menu->voiceControlBits &= ~SAVE_LOAD_CONTROL_ROSTER_MOVED;
    if (menu->voiceControlBits & SAVE_LOAD_CONTROL_ROSTER_KEYS) {
        if (getStatusHeader()->pressed & PAD_L1) {
            pagedTableMoveCursor(&gSaveLoadMenuStorage->rosterTable[gSaveLoadMenuStorage->swapTargets], -1);
            gSaveLoadMenuStorage->voiceControlBits |= SAVE_LOAD_CONTROL_ROSTER_MOVED;
            seVoiceStartDefault(1);
        }
        if (getStatusHeader()->pressed & PAD_R1) {
            pagedTableMoveCursor(&gSaveLoadMenuStorage->rosterTable[gSaveLoadMenuStorage->swapTargets], 1);
            gSaveLoadMenuStorage->voiceControlBits |= SAVE_LOAD_CONTROL_ROSTER_MOVED;
            seVoiceStartDefault(1);
        }
        menu = gSaveLoadMenuStorage;
        controlBits = menu->voiceControlBits;
        if ((controlBits & SAVE_LOAD_CONTROL_ROSTER_LOCKED) && menu->swapTargets == 0) {
            sceneRosterCursorSkipReserved(getStatusHeader()->pressed & PAD_L1);
            menu = gSaveLoadMenuStorage;
        }
    }
    if (menu->voiceControlBits & SAVE_LOAD_CONTROL_MAIN_KEYS) {
        if (getStatusHeader()->pressed & PAD_L2) {
            pagedTableStepCursorUnmasked(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table, -1,
                                         PAGED_TABLE_KEY_FIXED_FRAME | PAGED_TABLE_KEY_DISABLED);
            saveLoadMenuSwitchPage(
                (s32) pagedTableGetCurrentEntry(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table) + 1);
            seVoiceStartDefault(6);
        }
        if (getStatusHeader()->pressed & PAD_R2) {
            pagedTableStepCursorUnmasked(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table, 1,
                                         PAGED_TABLE_KEY_FIXED_FRAME | PAGED_TABLE_KEY_DISABLED);
            saveLoadMenuSwitchPage(
                (s32) pagedTableGetCurrentEntry(&gSaveLoadMenuStorage->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table) + 1);
            seVoiceStartDefault(6);
        }
    }
    /* the gated main entry opens once a record is loaded and the font debug-print flag or unlock bit 0x2 is set */
    if (recordIsLoaded() && ((xglFontGetFlags() & FONT_STATE_DEBUG_PRINT) || (gBattleRosterTable.unlockFlags & 0x2))) {
        menu = gSaveLoadMenuStorage;
        pagedTableKeyClear(&menu->pages[SAVE_LOAD_PAGE_MAIN].lists[0].table, menu->gatedMainEntry,
                           PAGED_TABLE_KEY_DISABLED);
    } else {
        /* read in both arms: a single read after the if compiles to a register copy */
        menu = gSaveLoadMenuStorage;
    }
    if (menu->activeRecord != 0) {
        statusBits = pagedTableUpdate(menu->activeRecord, &status);
        menu = gSaveLoadMenuStorage;
    }
    if (menu->pageUpdate != 0) {
        menu->pageUpdate(status, statusBits);
        menu = gSaveLoadMenuStorage;
    }
    pagedTableAnimateSlots(&menu->rosterTable[0]);
    pagedTableAnimateSlots(&gSaveLoadMenuStorage->rosterPickTable[0]);
    pagedTableAnimateSlots(&gSaveLoadMenuStorage->rosterTable[1]);
    pagedTableAnimateSlots(&gSaveLoadMenuStorage->rosterPickTable[1]);
    menu = gSaveLoadMenuStorage;
    controlBits = menu->voiceControlBits;
    if (!(controlBits & SAVE_LOAD_CONTROL_NO_EXIT)) {
        if (getStatusHeader()->pressed & PAD_TRIANGLE) {
            seVoiceStartDefault(7);
            gSaveLoadMenuStorage->startPending = 1;
        }
        menu = gSaveLoadMenuStorage;
    }
    if ((menu->voiceControlBits & SAVE_LOAD_CONTROL_AUTOPLAY) && menu->autoplayTick < 0x400) {
        switch (++menu->autoplayTick) {
        case 0x3C:
            seVoiceStartDefault(2);
            saveLoadMenuSetPage(SAVE_LOAD_PAGE_SKILL_BOARD);
            menu = gSaveLoadMenuStorage;
            break;
        case 0x64:
            seVoiceStartDefault(2);
            skillBoardPageSetStep(5);
            menu = gSaveLoadMenuStorage;
            break;
        }
        if (menu->pages[SAVE_LOAD_PAGE_SKILL_BOARD].step == 8 && menu->autoplayTick >= 0xB5) {
            skillBoardPageSetStep(6);
        }
    }
    keyGuideUpdate();
    stepValueTowardTarget(&gSaveLoadMenuStorage->primaryStep);
    stepValueTowardTarget(&gSaveLoadMenuStorage->secondaryStep);
    stepValueTowardTarget(&gSaveLoadMenuStorage->colorScaleStep);
    /* the global itself: through menu the last test reuses the stored tick instead of reading it again */
    if (gSaveLoadMenuStorage->openingTick < 0xFF) {
        /* "* 2" loads the byte signed and shifts once */
        gSaveLoadMenuStorage->openingTick += gVsyncsPerFrame << 1;
        if (gSaveLoadMenuStorage->openingTick == 0x50) {
            xglPadSetRepeat(0, 0xF000, 10, 3);
        } else if (gSaveLoadMenuStorage->openingTick >= 0x62) {
            recordClearEmpty();
        }
    }
    if (gSaveLoadMenuStorage->openingTick >= 0x41) {
        sheetUpdate();
    }
}

s32 saveLoadMenuRun(s32 startOptions) {
    s8 savedVsyncsPerFrame;
    s32 sequenceResult;
    u8 inProgressFlags;

    savedVsyncsPerFrame = gVsyncsPerFrame;
    gVsyncsPerFrame = 1;
    memPoolInit(0x980000, 0x100000);
    sequenceResult = seStartEngine(startOptions);
    pagedTablePoolShutdown();
    memPoolReset();
    gVsyncsPerFrame = savedVsyncsPerFrame;
    inProgressFlags = gSeStartInProgress;
    if (inProgressFlags & 1) {
        func_001B9228();
        inProgressFlags = gSeStartInProgress;
    }
    if (inProgressFlags & 2) {
        sceneReturnRestore();
    }
    return sequenceResult;
}

s32 seStartEngine(s32 requested)
{
  s32 sequenceResult;
  s32 startOptions;
  s32 isStarted;
  gSeStartInProgress = 0;
  startOptions = requested;
  if (startOptions & 0x10)
  {
    startOptions = startOptions | 1;
    startOptions = startOptions & (~0x10);
  }
  if ((startOptions & 1) && (battleRosterEntryIdCountGet(1) == 0))
  {
    startOptions &= ~1;
  }
  isStarted = seEngineAllocate(startOptions);
  if (isStarted != 0)
  {
    shardFieldInit(&gSaveLoadMenuStorage->voiceStartBlock);
    seVoiceStartDefault(0xB);
    saveLoadMenuInit(startOptions);
    sequenceResult = saveLoadMenuLoop(startOptions);
    saveLoadMenuFree();
    isStarted = sequenceResult;
  }
  return isStarted;
}

/* Runs the menu one frame at a time until startPending is set: a status or loop abort sets it to 2, and while it is
   set swap command 0x1E (after an abort) or 5 is sent. Returns 0. */
s32 saveLoadMenuLoop(s32 startOptions) {
    do {
        saveLoadMenuUpdate();
        if (statusHeaderTestFlags() != 0 || (GAME_LOOP_BLOCK->loopFlags & LOOP_FLAG_BIT26) != 0) {
            sefFlagSetBit26();
            gSaveLoadMenuStorage->startPending = 2;
        }
        if (gSaveLoadMenuStorage->startPending != 0) {
            swapWordsSendCommand(gSaveLoadMenuStorage->startPending == 2 ? 0x1E : 5);
        }
        pxyEnableFlag8();
        completionCallbackAdd(saveLoadMenuDraw);
        seNoop();
        statusBlockFrameUpdate();
    } while (gSaveLoadMenuStorage->startPending == 0);
    swapWordsRestore();
    return 0;
}
