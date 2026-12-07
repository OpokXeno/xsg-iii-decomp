#include "common.h"
#include "main/menuStatusWindows.h"
#include "main/partyRoster.h"
#include "main/pagedTable.h"
#include "main/keyGuide.h"
#include "main/mainMenu.h"
#include "main/optionsSceneReturn.h"
#include "main/systemMessageTable.h"
#include "main/padStatus.h"
#include "main/fontQueue.h"
#include "main/xglFontDraw.h"
#include "main/battle_stats.h"
#include "main/game_movie.h"
#include "main/nml_model_set.h"
#include "main/runtime.h"
#include "main/sound_driver.h"
#include "main/xgl_pad.h"
#include "main/vibration.h"
#include "main/screenMonitor.h"
#include "main/poolBlock.h"
#include "main/gameLoopRuntime.h"
#include "main/gameLoop.h"
#include "main/xglFontEscape.h"
#include "main/shardField.h"
#include "main/skillBoardBackground.h"
#include "main/cameraActor.h"
#include "main/sheetFrame.h"
#include "main/helpLine.h"
#include "main/equipSkill.h"
#include "main/mcSaveImage.h"
#include "main/xglFontQueue.h"
#include "main/fontSprite.h"
#include "main/databaseScreen.h"
#include "main/segmentFile.h"
#include "main/xgl_cd.h"
#include "main/xgl_font.h"
#include "main/xgl_light.h"
#include "main/xgl_render.h"
#include "ov02/battle_data_records.h"
#include "ov02/battle_text.h"
#include "ov02/battle_unit_slots.h"
#include "ov02/calc.h"
#include "ov02/exp_record.h"

/* PagedTable.flags bit of the table that takes the pad. */
#define SCENE_RECORD_ACTIVE 0x8

void systemMessageTableDisable(void);
void menuBgClearSections(void);

/* The pool functions are defined over s32 addresses; the menu block is handed over as a pointer. */
void *memPoolAlloc(s32 size);
void memPoolFree(void *block);
void memPoolInit(s32 address, s32 size);
void memPoolReset(void);
/* Defined over a partial view of the skill-board camera actor. */
void skillBoardFadeIn(CameraActor *cameraActor);
void skillBoardFadeOut(CameraActor *cameraActor);
void skillBoardFadeUpdate(CameraActor *cameraActor);
void skillBoardDrawModel(CameraActor *cameraActor);
void skillBoardDrawPasses(CameraActor *cameraActor);

extern u16 gPadDataPressed[];
extern s8 gVsyncsPerFrame;
/* Read as an array: a u8 scalar is reached gp-relative, the original addresses it with lui. */
extern u8 gCursorMemoryOff[];
extern s32 gSavedStoryProgress[];

/* An entry of gInventoryListEntries: the inventory category and the range of its item ids the list shows (items
   1..0x6B and 0x6C.. of category 1; 1..0x30, 0x31..0x60 and 0x61..0x80 of category 3). */
#define INVENTORY_LIST_CATEGORY_MASK 0xF
#define INVENTORY_LIST_SECOND_RANGE 0x10
#define INVENTORY_LIST_FIRST_RANGE 0x20
/* By list entry (INVENTORY_LIST_*): ten entries for roster 0, then ten for roster 1. */
s8 gInventoryListEntries[20] = {
    0x01, 0x02, 0x03, 0x13, 0x23, 0x11, 0x04, 0x05, 0x06, 0x07,
    0x11, 0x04, 0x05, 0x06, 0x07, 0x01, 0x02, 0x03, 0x13, 0x23,
};
/* By inventory category: the last item id the list shows. */
u8 gInventoryCategoryLastItem[8] = { 0x00, 0xAE, 0x50, 0x80, 0x20, 0x10, 0x10, 0x2E };
/* The list kind of each entry of page 5's list: five entries for roster 0, then five for roster 1. */
s8 gStatusPageListKinds[10] = { 0, 1, 2, 3, 4, 0, 5, 4, 0, 0 };

/* The menu block (mainMenuAllocate), used only here. */
static MainMenu *gMainMenu;
/* The follow-up actions mainMenuRun runs once the menu closes. */
s8 gMainMenuExitActions = 0;

#define MONITOR_RESET ((MonitorMenuBuffer *) 1)

/* Set / clear keyBits in entry keyIndex's key of keyTable. Written out in place (or with a table pointer local) the
   address goes to another register; an s32 keyBits keeps 0x8000 in a register (or, not ori). */
static inline void pagedTableKeySet(PagedTable *keyTable, s32 keyIndex, u16 keyBits) {
    if (keyTable->capacity != 0) {
        keyTable->entryKeys[keyIndex].flags |= keyBits;
    }
}

static inline void pagedTableKeyClear(PagedTable *keyTable, s32 keyIndex, u16 keyBits) {
    if (keyTable->capacity != 0) {
        keyTable->entryKeys[keyIndex].flags &= ~keyBits;
    }
}

/* Set / clear bits of a table's flags; plain flags |= / &= ~ in place did not match. */
static inline void tableSetFlags(PagedTable *table, s32 flags) {
    table->flags |= flags;
}

static inline void tableClearFlags(PagedTable *table, s32 flags) {
    table->flags &= ~flags;
}

/* Stores shouldSwap (nonzero: swap) in swapTargets; when the flag changes, the primary and secondary step goals trade places. */
void sceneSetSwapTargets(s32 shouldSwap) {
    MainMenu *menu = gMainMenu;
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

/* Sets the step goals of the field main menu: activeStepTarget goes to the primary step, or to the secondary step while
   swapTargets is set; the other step gets 0. */
void sceneSetStepTargets(s32 activeStepTarget) {

    if (gMainMenu->swapTargets != 0) {
        setSteppedTarget(&gMainMenu->primaryStep, 0);
        setSteppedTarget(&gMainMenu->secondaryStep, activeStepTarget);
        return;
    }
    setSteppedTarget(&gMainMenu->primaryStep, activeStepTarget);
    setSteppedTarget(&gMainMenu->secondaryStep, 0);
}

/* Makes recordToActivate the menu's active record: the previous record loses SCENE_RECORD_ACTIVE, the new one gets it and
   its wavePhase is reset. A null record only clears the previous one. */
void sceneSetActiveRecord(PagedTable *recordToActivate) {
    PagedTable *previousRecord;
    s32 previousStatusBits;
    s32 activeStatusBits;

    previousRecord = gMainMenu->activeRecord;
    if (previousRecord != 0) {
        previousStatusBits = previousRecord->flags & ~SCENE_RECORD_ACTIVE;
        previousRecord->flags = previousStatusBits;
    }
    gMainMenu->activeRecord = recordToActivate;
    if (recordToActivate != 0) {
        recordToActivate->wavePhase = 0;
        activeStatusBits = recordToActivate->flags | SCENE_RECORD_ACTIVE;
        recordToActivate->flags = activeStatusBits;
    }
}

/* Mirrors setupFlags bits 0x8 and 0x10 into controlBits bits 0x1 and 0x2, then forwards the request to
   keyGuideSetStandard. The menu pointer is read in each arm of the first test and kept for the second: the
   original loads the global once per arm and never again. */
void sceneKeyGuideSetup(s32 setupFlags, const char *buttonText) {
    MainMenu *menu;

    if (setupFlags & 8) {
        menu = gMainMenu;
        menu->controlBits |= MAIN_MENU_CONTROL_ROSTER_KEYS;
    } else {
        menu = gMainMenu;
        menu->controlBits &= ~MAIN_MENU_CONTROL_ROSTER_KEYS;
    }
    if (setupFlags & 0x10) {
        menu->controlBits |= MAIN_MENU_CONTROL_MAIN_KEYS;
    } else {
        menu->controlBits &= ~MAIN_MENU_CONTROL_MAIN_KEYS;
    }
    keyGuideSetStandard(setupFlags, buttonText);
}

/* Clears pendingMode and moves the requested mode into activeMode. */
void sceneCommitMode(void) {
    gMainMenu->pendingMode = 0;
    gMainMenu->activeMode = gMainMenu->requestedMode;
}

/* Moves the cursor of rosterTable[0] one entry per step until its roster id is not one of the ids 8..12 the cursor may
   not select, and stores that id as the character of cameraActor. */
void sceneRosterCursorSkipReserved(s32 stepBackward) {
    s32 rosterId;

    rosterId = battleRosterEntryIdGet(gMainMenu->rosterTable[0].cursor, 0);
    while (rosterId >= BATTLE_ROSTER0_CURSOR_ENTRY_ID_LIMIT && rosterId < BATTLE_ROSTER1_FIRST_ENTRY_ID) {
        if (stepBackward != 0) {
            pagedTableMoveCursor(&gMainMenu->rosterTable[0], -1);
        } else {
            pagedTableMoveCursor(&gMainMenu->rosterTable[0], 1);
        }
        rosterId = battleRosterEntryIdGet(gMainMenu->rosterTable[0].cursor, 0);
    }
    gMainMenu->skillBoardView.character = rosterId;
}

/* Sets controlBits 0x20 and marks (key flag disabled) every rosterTable entry whose roster id is one of 8..12. */
void sceneLockRosterEntries(void) {
    s32 filledEntryCount = gMainMenu->rosterTable[0].filledEntryCount;
    s32 i;
    s32 id;

    gMainMenu->controlBits |= MAIN_MENU_CONTROL_ROSTER_LOCKED;
    for (i = 0; i < filledEntryCount; i++) {
        id = battleRosterEntryIdGet(i, 0);
        if (id >= BATTLE_ROSTER0_CURSOR_ENTRY_ID_LIMIT && id < BATTLE_ROSTER1_FIRST_ENTRY_ID) {
            PagedTable *table = &gMainMenu->rosterTable[0];

            if (table->capacity != 0) {
                table->entryKeys[i].flags |= PAGED_TABLE_KEY_DISABLED;
            }
        }
    }
}

/* Clears controlBits 0x20 and the disabled key flag of every rosterTable entry. */
void sceneUnlockRosterEntries(void) {
    s32 filledEntryCount = gMainMenu->rosterTable[0].filledEntryCount;
    s32 i;

    gMainMenu->controlBits &= ~MAIN_MENU_CONTROL_ROSTER_LOCKED;
    for (i = 0; i < filledEntryCount; i++) {
        PagedTable *table = &gMainMenu->rosterTable[0];
        /* plain flags &= ~PAGED_TABLE_KEY_DISABLED did not match */
        s32 disabledMask = ~PAGED_TABLE_KEY_DISABLED;

        if (table->capacity != 0) {
            table->entryKeys[i].flags &= disabledMask;
        }
    }
}

/* Forgets the field main menu and clears the buffer cursor, the payload sections and the memory-card options. */
void sceneReset(void) {
    gMainMenu = 0;
    systemMessageTableDisable();
    menuBgClearSections();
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

/* Shows message 0x139 as the body under message 0x5A as the title in the centred window. */
void sceneShowMsgPair139(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0x139);
    titleText = messageTextGet(0x5A);
    sceneShowMessagePair(bodyText, titleText);
}

/* Shows message 0x1D1 as the body under message 0x5A as the title in the centred window. */
void sceneShowMsgPair1D1(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0x1D1);
    titleText = messageTextGet(0x5A);
    sceneShowMessagePair(bodyText, titleText);
}

/* Shows message 0xD7 as the body under message 0x5A as the title in the centred window. */
void sceneShowMsgPairD7(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0xD7);
    titleText = messageTextGet(0x5A);
    sceneShowMessagePair(bodyText, titleText);
}

/* Shows message 0xE5 as the body under message 0xE4 as the title in the centred window. */
void sceneShowMsgPairE5(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0xE5);
    titleText = messageTextGet(0xE4);
    sceneShowMessagePair(bodyText, titleText);
}

/* Shows message 0xE7 as the body under message 0xE4 as the title in the centred window. */
void sceneShowMsgPairE7(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0xE7);
    titleText = messageTextGet(0xE4);
    sceneShowMessagePair(bodyText, titleText);
}

/* Shows message 0xE8 as the body under message 0xE9 as the title in the centred window. */
void sceneShowMsgPairE8(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0xE8);
    titleText = messageTextGet(0xE9);
    sceneShowMessagePair(bodyText, titleText);
}

/* Shows message 0x166 as the body under message 0xE4 as the title in the centred window. */
void sceneShowMsgPair166(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0x166);
    titleText = messageTextGet(0xE4);
    sceneShowMessagePair(bodyText, titleText);
}

/* Shows message 0x167 as the body under message 0xE4 as the title in the centred window. */
void sceneShowMsgPair167(void) {
    const char *bodyText;
    const char *titleText;

    bodyText = messageTextGet(0x167);
    titleText = messageTextGet(0xE4);
    sceneShowMessagePair(bodyText, titleText);
}

/* Seeds the random generator from the clock and, when roster 0 has entries, allocates and clears the 0x10E0-byte
 * field main menu block. Returns 1 on success, 0 when roster 0 is empty. mainMenuScreenOpen passes its start options,
 * which are not read. */
s32 mainMenuAllocate(s32 startOptions) {
    XglClock clock;
    MainMenu *menu;
    s32 rosterZeroCount;
    s32 succeeded;

    xglClockReadBcd(&clock);
    xglFRandSeed(clock.second);
    rosterZeroCount = battleRosterEntryIdCountGet(0);
    succeeded = rosterZeroCount;
    if (succeeded != 0) {
        menuDrawListInit();
        pagedTablePoolInit();
        xglPadSetRepeat(0, 0xF000, 0x12C, 3);
        menu = memPoolAlloc(sizeof(MainMenu));
        gMainMenu = menu;
        memset(menu, 0, sizeof(MainMenu));
        systemMessageTableEnable();
        succeeded = 1;
    }
    return succeeded;
}

/* Sets the flags of a roster table pair: 0x1 on the roster table, 0x11 on its pick table. A helper because the
   original takes both table addresses first; the four field statements in place fold the offsets into the loads. */
static inline void rosterTablePairFlagsSet(PagedTable *rosterTable, PagedTable *pickTable) {
    rosterTable->flags |= 1;
    pickTable->flags |= 0x11;
}

/* Start options of mainMenuInit (startOptions bits). */
#define MAIN_MENU_START_ROSTER 0x1
#define MAIN_MENU_START_AUTOPLAY 0x2
#define MAIN_MENU_START_SEGMENT_FILE 0x4
#define MAIN_MENU_START_DATABASE 0x8

/* Opens the field main menu: the roster and roster-pick tables of both rosters, the tables of every page, the main
   list (entry 6 only when the roster is unlocked, entry 9 only during a scene return), the draw callbacks and
   page 0. Start options: 0x1 the roster the menu opens on, 0x2 autoplay from the gated entry, 0x4 the main list
   starts on entry 6 with the message window, 0x8 on the entry after it. */
void mainMenuInit(s32 startOptions) {
    PagedTable *pageTable;
    s32 i;
    s32 itemId;
    s32 openRoster;
    s32 autoplay;
    s32 systemEntryRequested;
    s32 startCursor;

    autoplay = startOptions & MAIN_MENU_START_AUTOPLAY;
    inventoryMoneyAdd(0);
    startCursor = 0;
    if (autoplay) {
        gBattleRosterTable.unlockFlags |= 2;
    }
    gEnvFlags.color.red = 0;
    gEnvFlags.color.green = 0;
    gEnvFlags.color.blue = 0;
    gMainMenu->pageUpdate = 0;
    gMainMenu->activeRecord = 0;
    pagedTableInit(&gMainMenu->rosterTable[0], 7);
    pagedTableSetPageSizes(&gMainMenu->rosterTable[0], 7, 0);
    pagedTableInit(&gMainMenu->rosterPickTable[0], 7);
    pagedTableSetPageSizes(&gMainMenu->rosterPickTable[0], 7, 0);
    for (i = 0; i < battleRosterEntryIdCountGet(0); i++) {
        pagedTableAppend(&gMainMenu->rosterTable[0], (void *) i, 2);
        pagedTableAppend(&gMainMenu->rosterPickTable[0], (void *) i, 2);
    }
    rosterTablePairFlagsSet(&gMainMenu->rosterTable[0], &gMainMenu->rosterPickTable[0]);
    pagedTableInit(&gMainMenu->rosterTable[1], 4);
    pagedTableSetPageSizes(&gMainMenu->rosterTable[1], 4, 0);
    pagedTableInit(&gMainMenu->rosterPickTable[1], 4);
    pagedTableSetPageSizes(&gMainMenu->rosterPickTable[1], 4, 0);
    for (i = 0; i < battleRosterEntryIdCountGet(1); i++) {
        pagedTableAppend(&gMainMenu->rosterTable[1], (void *) i, 2);
        pagedTableAppend(&gMainMenu->rosterPickTable[1], (void *) i, 2);
    }
    rosterTablePairFlagsSet(&gMainMenu->rosterTable[1], &gMainMenu->rosterPickTable[1]);
    openRoster = startOptions & MAIN_MENU_START_ROSTER;
    pagedTableSeek(&gMainMenu->rosterTable[0], gSaveGameHeader.menuCursors[1]);
    pagedTableSeek(&gMainMenu->rosterTable[1], gSaveGameHeader.menuCursors[2]);
    pagedTableInit(&gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table, 10);
    pagedTableInit(&gMainMenu->pages[MAIN_MENU_PAGE_EQUIP].lists[0].table, 6);
    pagedTableInit(&gMainMenu->pages[MAIN_MENU_PAGE_EQUIP].lists[1].table, 0x100);
    pagedTableInit(&gMainMenu->pages[MAIN_MENU_PAGE_STATUS].lists[0].table, 3);
    pagedTableInit(&gMainMenu->pages[MAIN_MENU_PAGE_STATUS].lists[1].table, 0x80);
    pagedTableInit(&gMainMenu->pages[MAIN_MENU_PAGE_ROSTER_ORDER].lists[0].table, 3);
    pagedTableInit(&gMainMenu->pages[MAIN_MENU_PAGE_ROSTER_ORDER].lists[1].table, 8);
    pagedTableInit(&gMainMenu->pages[MAIN_MENU_PAGE_ITEM].lists[0].table, 0x38);
    pagedTableInit(&gMainMenu->pages[MAIN_MENU_PAGE_ITEM].lists[1].table, 0xC0);
    pagedTableInit(&gMainMenu->pages[MAIN_MENU_PAGE_ETHER].lists[0].table, 10);
    pagedTableInit(&gMainMenu->pages[MAIN_MENU_PAGE_SKILL_BOARD].lists[0].table, 2);
    pagedTableInit(&gMainMenu->pages[MAIN_MENU_PAGE_SKILL_BOARD].lists[1].table, 0x40);
    pagedTableInit(&gMainMenu->pages[MAIN_MENU_PAGE_OPTIONS].lists[0].table, 8);
    pagedTableInit(&gMainMenu->inventoryTable, 0x200);

    /* the main list: entry n opens page n + 1; i counts the positions filled so far */
    pageTable = &gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table;
    pagedTableSetPageSizes(pageTable, 10, 0);
    i = 0;
    pagedTableAppend(pageTable, (void *) 0, 5);
    i++;
    pagedTableAppend(pageTable, (void *) 1, 5);
    if (openRoster) {
        pageTable->entryKeys[i].flags |= PAGED_TABLE_KEY_DISABLED;
    }
    i++;
    pagedTableAppend(pageTable, (void *) 2, 0x105);
    gMainMenu->gatedMainEntry = i;
    i++;
    systemEntryRequested = startOptions & MAIN_MENU_START_DATABASE;
    pagedTableAppend(pageTable, (void *) 3, 5);
    i++;
    pagedTableAppend(pageTable, (void *) 4, 5);
    i++;
    pagedTableAppend(pageTable, (void *) 5, 5);
    if (battleRosterEntryIdCountGet(openRoster) < 2 || systemEntryRequested) {
        pageTable->entryKeys[i].flags |= PAGED_TABLE_KEY_DISABLED;
    }
    i++;
    if (gBattleRosterTable.unlockFlags & 1) {
        pagedTableAppend(pageTable, (void *) 6, 5);
        if (startOptions & MAIN_MENU_START_SEGMENT_FILE) {
            startCursor = i;
        }
        i++;
    }
    pagedTableAppend(pageTable, (void *) 7, 5);
    if (systemEntryRequested) {
        startCursor = i;
    }
    pagedTableAppend(pageTable, (void *) 8, 5);
    if (GAME_LOOP_BLOCK->loopFlags & LOOP_FLAG_SCENE_RETURN) {
        pagedTableAppend(pageTable, (void *) 9, 0x8005);
    }
    pagedTableSetTextBox(pageTable, 0, 0xAC, 0x19);
    pageTable->navOptions |= 0x100;
    /* called as returning nothing: with pagedTableSeek's u16 return the next menu load takes another register */
    ((void (*)(PagedTable *, s32)) pagedTableSeek)(pageTable, gSaveGameHeader.menuCursors[0]);

    pageTable = &gMainMenu->pages[MAIN_MENU_PAGE_OPTIONS].lists[0].table;
    pagedTableSetPageSizes(pageTable, 10, 0);
    pagedTableAppend(pageTable, (void *) 0, 2);
    pagedTableAppend(pageTable, (void *) 1, 2);
    pagedTableAppend(pageTable, (void *) 2, 2);
    pagedTableAppend(pageTable, (void *) 3, 2);
    pagedTableAppend(pageTable, (void *) 4, 2);
    pagedTableAppend(pageTable, (void *) 6, 2);
    pagedTableSetTextBox(pageTable, 0, 0xC0, 0x16);
    pageTable->navOptions |= 0x80;

    /* the item page lists the held items of category 8, padded with hidden entries to 0x38 */
    pageTable = &gMainMenu->pages[MAIN_MENU_PAGE_ITEM].lists[0].table;
    pagedTableSetPageSizes(pageTable, 9, 0xB0);
    for (i = 0; i < 0x7F; i++) {
        itemId = i + 1;
        if (itemCountGet(8, itemId) > 0) {
            pagedTableAppend(pageTable, (void *) itemId, 2);
        }
    }
    for (i = pageTable->filledEntryCount; i < 0x38; i++) {
        pagedTableAppend(pageTable, (void *) 0, 0x102);
    }
    pageTable->flags |= 4;
    pagedTableSetTextBox(pageTable, 0, 0x154, 0x16);

    for (i = MAIN_MENU_PAGE_COUNT - 1; i >= 0; i--) {
        gMainMenu->pageDraw[i] = 0;
    }
    gMainMenu->pageDraw[MAIN_MENU_PAGE_MAIN] = mainPageDraw;
    gMainMenu->pageDraw[MAIN_MENU_PAGE_EQUIP] = equipPageDraw;
    gMainMenu->pageDraw[MAIN_MENU_PAGE_STATUS] = statusPageDraw;
    gMainMenu->pageDraw[7] = segmentFilePageDraw;
    gMainMenu->pageDraw[8] = databasePageDraw;
    gMainMenu->pageDraw[MAIN_MENU_PAGE_ROSTER_ORDER] = rosterOrderPageDraw;
    gMainMenu->pageDraw[MAIN_MENU_PAGE_ITEM] = itemPageDraw;
    gMainMenu->pageDraw[MAIN_MENU_PAGE_ETHER] = etherPageDraw;
    gMainMenu->pageDraw[MAIN_MENU_PAGE_SKILL_BOARD] = skillBoardPageDraw;
    gMainMenu->pageDraw[MAIN_MENU_PAGE_OPTIONS] = optionsPageDraw;
    keyGuideReset();
    helpLineReset();
    skillBoardFadeClear(&gMainMenu->skillBoardView);
    gMainMenu->openingTick = 0;
    gMainMenu->previousPage = 0;
    gMainMenu->currentPage = 0;
    gMainMenu->startPending = 0;
    gMainMenu->requestedMode = openRoster;
    gMainMenu->swapTargets = gMainMenu->requestedMode;
    sceneSetStepTargets(0x80);
    setSteppedValue(&gMainMenu->colorScaleStep, 0x80, 0x80);
    skillBgLoadSections();
    if (poolBlockLargestFree() > 0x1007FF) {
        gMainMenu->controlBits |= MAIN_MENU_CONTROL_SYNOPSIS;
    }
    mainMenuSetPage(MAIN_MENU_PAGE_MAIN);
    if (autoplay) {
        clearStatusBits(0xFFFF, 0xFFFF);
        gMainMenu->controlBits |= MAIN_MENU_CONTROL_AUTOPLAY;
        pagedTableSeek(&gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table, gMainMenu->gatedMainEntry);
        return;
    }
    if (startOptions & (MAIN_MENU_START_SEGMENT_FILE | MAIN_MENU_START_DATABASE)) {
        /* called as returning nothing, as above */
        ((void (*)(PagedTable *, s32)) pagedTableSeek)(&gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table,
                                                       startCursor & 0xFFFF);
        if (startOptions & MAIN_MENU_START_SEGMENT_FILE) {
            gMainMenu->messageDraw = sceneShowMsgPair167;
            sceneSetActiveRecord(0);
            return;
        }
    }
}

/* Stores the cursors of the main list and the two rosters in gSaveGameHeader, waits for the CD, frees the menu block
   and clears the background colour. */
void mainMenuFree(void) {
    xglPadSetDefaults();
    gSaveGameHeader.menuCursors[0] = gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table.cursor;
    gSaveGameHeader.menuCursors[1] = gMainMenu->rosterTable[0].cursor;
    gSaveGameHeader.menuCursors[2] = gMainMenu->rosterTable[1].cursor;
    Vibration_Stop();
    while (xglCdServiceIfPending()) {
        menuFrameStep();
    }
    skillBgFlushEmpty();
    shardFieldRelease(&gMainMenu->backgroundBlock);
    memPoolFree(gMainMenu);
    gMainMenu = 0;
    statusCardShownStatSet(0);
    gEnvFlags.color.red = 0;
    gEnvFlags.color.green = 0;
    gEnvFlags.color.blue = 0;
}

/* Draws one frame of the menu: the skill-board camera or the shard field, every page that still fades out, the
   previous and the current page, the two roster bars, the Yes/No prompt on the main list and, as openingTick
   passes 0x15, 0x31 and 0x51, the page counter, the frame and the help bar; then the message window. */
void mainMenuDraw(void) {
    u32 openingAlpha;
    s32 page;
    s32 drawAlpha;
    s32 pageCount;
    s32 rosterDrawFlags;
    /* a byte: as an s32 masked with 0xFF the fades load the tick as a halfword and call the setter twice */
    u8 fadeAlpha;
    ScreenPoint position;

    if (gMainMenu->openingTick < 0x10) {
        openingAlpha = gMainMenu->openingTick << 3;
    } else {
        openingAlpha = 0x80;
    }
    xglFontFlush();
    xglFontSetDigitStep(0xA);
    xglFontSetAlphaScale(0x80);
    fontQueueSpriteReset();
    skillBoardFadeUpdate(&gMainMenu->skillBoardView);
    if (gMainMenu->skillBoardView.steppedValues[0].level > 0) {
        /* the low byte of the level: "& 0xFF" loads the halfword and masks it */
        xglFontSetAlphaScale((u8) gMainMenu->skillBoardView.steppedValues[0].level);
        skillBoardDrawModel(&gMainMenu->skillBoardView);
        drawAlpha = 0x80 - gMainMenu->skillBoardView.steppedValues[0].level;
        if (drawAlpha > 0) {
            xglFontSetAlphaScale(((openingAlpha * drawAlpha) >> 7) & 0xFF);
            /* shardFieldUpdate takes the ShardField view of the same block */
            shardFieldUpdate((ShardField *) &gMainMenu->backgroundBlock);
        }
        xglFontBindAtlas();
        xglFontSetAlphaScale((u8) gMainMenu->skillBoardView.steppedValues[0].level);
        skillBoardDrawPasses(&gMainMenu->skillBoardView);
    } else {
        xglFontSetAlphaScale(openingAlpha & 0xFF);
        shardFieldUpdate((ShardField *) &gMainMenu->backgroundBlock);
    }
    xglFontSetAlphaScale(0x80);

    for (page = 0; page < MAIN_MENU_PAGE_COUNT; page++) {
        if (gMainMenu->currentPage != page && gMainMenu->previousPage != page &&
            gMainMenu->pageDraw[page] != 0 && gMainMenu->pages[page].drawAlpha != 0) {
            xglFontResetState();
            gMainMenu->pageDraw[page]((u8) gMainMenu->pages[page].drawAlpha);
        }
        if (gMainMenu->currentPage == page) {
            gMainMenu->pages[page].drawAlpha += gVsyncsPerFrame << 4;
            if (gMainMenu->pages[page].drawAlpha >= 0x80) {
                gMainMenu->pages[page].drawAlpha = 0x80;
            }
        } else {
            gMainMenu->pages[page].drawAlpha -= gVsyncsPerFrame << 4;
            if (gMainMenu->pages[page].drawAlpha <= 0) {
                gMainMenu->pages[page].drawAlpha = 0;
            }
        }
    }

    drawAlpha = gMainMenu->pages[gMainMenu->previousPage].drawAlpha;
    if (gMainMenu->currentPage != gMainMenu->previousPage &&
        gMainMenu->pageDraw[gMainMenu->previousPage] != 0 && drawAlpha != 0) {
        xglFontResetState();
        gMainMenu->pageDraw[gMainMenu->previousPage](drawAlpha & 0xFF);
    }
    drawAlpha = gMainMenu->pages[gMainMenu->currentPage].drawAlpha;
    if (gMainMenu->pageDraw[gMainMenu->currentPage] != 0 && drawAlpha != 0) {
        xglFontResetState();
        gMainMenu->pageDraw[gMainMenu->currentPage](drawAlpha & 0xFF);
    }

    xglFontSetColorScale(gMainMenu->colorScaleStep.level);
    if (gMainMenu->primaryStep.level != 0) {
        xglFontResetState();
        xglFontSetAlphaScale(gMainMenu->primaryStep.level & 0xFF);
        rosterDrawFlags = (gMainMenu->controlBits & MAIN_MENU_CONTROL_ROSTER_MARKS) >> 2;
        if (gMainMenu->controlBits & 0x80) {
            rosterDrawFlags |= 4;
        }
        rosterCardsDraw(0xEF, rosterDrawFlags, &gMainMenu->rosterTable[0], &gMainMenu->rosterPickTable[0]);
    }
    if (gMainMenu->secondaryStep.level != 0) {
        xglFontResetState();
        xglFontSetAlphaScale(gMainMenu->secondaryStep.level & 0xFF);
        rosterCardsDraw(0xEF, (gMainMenu->controlBits & MAIN_MENU_CONTROL_ROSTER_MARKS) ? 3 : 1,
                      &gMainMenu->rosterTable[1], &gMainMenu->rosterPickTable[1]);
    }
    xglFontSetColorScale(0x80);
    xglFontResetState();
    if (gMainMenu->currentPage == MAIN_MENU_PAGE_MAIN) {
        choicePromptDraw(&gMainMenu->prompt, 0, 0xAE);
    }

    if (gMainMenu->openingTick > 0x14) {
        pageCount = gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table.filledEntryCount;
        if (GAME_LOOP_BLOCK->loopFlags & LOOP_FLAG_SCENE_RETURN) {
            pageCount--;
        }
        if (gMainMenu->openingTick < 0x24) {
            fadeAlpha = (gMainMenu->openingTick - 0x14) << 3;
        } else {
            fadeAlpha = 0x80;
        }
        xglFontSetAlphaScale(fadeAlpha);
        position.x = CELL_GS_X(0x1DB);
        position.y = CELL_GS_Y(0xB);
        if (gMainMenu->currentPage != MAIN_MENU_PAGE_MAIN) {
            pageTabsDraw(&position, gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table.cursor, pageCount,
                          messageTextGet((s32) pagedTableGetCurrentEntry(
                                             &gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table) + 0x32));
        } else {
            pageTabsDraw(&position, 0, pageCount, 0);
        }
        xglFontSetAlphaScale(0x80);
    }
    if (gMainMenu->openingTick > 0x30) {
        if (gMainMenu->openingTick < 0x40) {
            fadeAlpha = (gMainMenu->openingTick - 0x30) << 3;
        } else {
            fadeAlpha = 0x80;
        }
        xglFontSetAlphaScale(fadeAlpha);
        helpLineDrawRow(0x19F);
        xglFontSetAlphaScale(0x80);
    }
    if (gMainMenu->openingTick > 0x50) {
        if (gMainMenu->openingTick < 0x60) {
            fadeAlpha = (gMainMenu->openingTick - 0x50) << 3;
        } else {
            fadeAlpha = 0x80;
        }
        xglFontSetAlphaScale(fadeAlpha);
        keyGuideDrawAt(0x18E - helpLineGetOffset());
        helpBarTextFlush();
    }
    if (gMainMenu->messageDraw != 0) {
        gMainMenu->messageDraw();
    }
    xglFontSetAlphaScale(0x80);
}

/* Makes page current and enters it: clears the page's steps, fades and modes, then sets the page's update callback,
   pad record, roster bars and help text. Page 10 opens the Yes/No prompt over the main list instead. */
void mainMenuSetPage(s32 page) {
    MainMenuPage *pageState;
    PagedTable *mainPageTable;
    s32 mainCursor;
    PagedTable *firstRoster;
    PagedTable *secondRoster;

    if (page == MAIN_MENU_PAGE_PROMPT) {
        gMainMenu->controlBits |= MAIN_MENU_CONTROL_PROMPT_OPEN;
        choicePromptInit(&gMainMenu->prompt, messageTextGet(0x310), 1, 0);
        helpLineSetText(messageTextGet(0x311));
        sceneKeyGuideSetup(7, 0);
        /* the cursor is read before the capacity test: reading it inside the if loads it from mainPageTable after the
           branch */
        mainCursor = gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table.cursor;
        mainPageTable = &gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table;
        if (mainPageTable->capacity != 0) {
            mainPageTable->entryKeys[mainCursor].flags |= PAGED_TABLE_KEY_DIMMED;
        }
        sceneSetActiveRecord(0);
        return;
    }
    gMainMenu->controlBits &= ~MAIN_MENU_CONTROL_PROMPT_OPEN;
    rosterEntriesMarkApplicable(0);
    /* through pointers: indexed rosterTable[n].flags folds the offsets and moves the stores after the page change */
    firstRoster = &gMainMenu->rosterTable[0];
    secondRoster = &gMainMenu->rosterTable[1];
    firstRoster->flags &= ~0x40;
    secondRoster->flags &= ~0x40;
    gMainMenu->previousPage = gMainMenu->currentPage;
    gMainMenu->currentPage = page;
    pageState = &gMainMenu->pages[page];
    pageState->step = 0;
    pageState->previousStep = 0;
    pageState->roster = gMainMenu->requestedMode & 1;
    pageState->lists[0].mode = 0;
    pageState->lists[1].mode = 0;
    setSteppedValue(&pageState->alpha, 0, 0);
    setSteppedValue(&pageState->lists[0].fade, 0, 0);
    setSteppedValue(&pageState->lists[1].fade, 0, 0);
    setSteppedTarget(&gMainMenu->colorScaleStep, 0x80);
    sceneUnlockRosterEntries();
    switch (page) {
    case MAIN_MENU_PAGE_MAIN:
    default:
        sceneCommitMode();
        if (gMainMenu->controlBits & MAIN_MENU_CONTROL_SYNOPSIS) {
            sceneKeyGuideSetup(0x27, gMainMenu->requestedMode != 0 ? 0 : messageTextGet(0x24));
        } else {
            sceneKeyGuideSetup(7, gMainMenu->requestedMode != 0 ? 0 : messageTextGet(0x24));
        }
        sceneSetActiveRecord(&gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table);
        gMainMenu->pageUpdate = mainPageUpdate;
        sceneSetSwapTargets(gMainMenu->requestedMode);
        sceneSetStepTargets(0x80);
        helpBarTextSet(0);
        break;
    case MAIN_MENU_PAGE_EQUIP:
        sceneKeyGuideSetup(0x17, 0);
        sceneSetActiveRecord(0);
        gMainMenu->pageUpdate = equipPageUpdate;
        setSteppedValue(&gMainMenu->inventoryFade, 0, 0);
        sceneSetSwapTargets(gMainMenu->requestedMode);
        equipPageSetStep(1);
        sceneLockRosterEntries();
        break;
    case MAIN_MENU_PAGE_STATUS:
        sceneKeyGuideSetup(0x17, 0);
        sceneSetActiveRecord(0);
        gMainMenu->pageUpdate = statusPageUpdate;
        sceneSetSwapTargets(gMainMenu->requestedMode);
        statusPageSetStep(1);
        break;
    case MAIN_MENU_PAGE_ROSTER_ORDER:
        gMainMenu->pageUpdate = rosterOrderPageUpdate;
        sceneSetActiveRecord(0);
        sceneSetSwapTargets(gMainMenu->requestedMode);
        if (gMainMenu->controlBits & MAIN_MENU_CONTROL_ROSTER_ORDER_RETURN) {
            rosterOrderPageSetStep(1);
        } else {
            rosterOrderPageSetStep(2);
        }
        break;
    case MAIN_MENU_PAGE_ITEM:
        gMainMenu->pageUpdate = itemPageUpdate;
        sceneSetActiveRecord(0);
        sceneSetSwapTargets(gMainMenu->requestedMode);
        itemPageSetStep(1);
        break;
    case MAIN_MENU_PAGE_ETHER:
        sceneKeyGuideSetup(0x17, 0);
        gMainMenu->pageUpdate = etherPageUpdate;
        sceneSetActiveRecord(0);
        sceneSetSwapTargets(gMainMenu->requestedMode);
        etherPageSetStep(2);
        break;
    case MAIN_MENU_PAGE_SKILL_BOARD:
        sceneKeyGuideSetup(0x17, 0);
        gMainMenu->pageUpdate = skillBoardPageUpdate;
        sceneSetActiveRecord(0);
        sceneSetSwapTargets(0);
        skillBoardPageSetStep(2);
        sceneLockRosterEntries();
        break;
    case MAIN_MENU_PAGE_OPTIONS:
        sceneKeyGuideSetup(0x17, 0);
        gMainMenu->pageUpdate = optionsPageUpdate;
        sceneSetStepTargets(0);
        sceneSetActiveRecord(&gMainMenu->pages[MAIN_MENU_PAGE_OPTIONS].lists[0].table);
        setSteppedValue(&gMainMenu->pages[MAIN_MENU_PAGE_OPTIONS].alpha, 0, 0);
        if (gSaveImage.cursorMemoryOff) {
            pagedTableSeek(&gMainMenu->pages[MAIN_MENU_PAGE_OPTIONS].lists[0].table, 0);
        }
        break;
    case MAIN_MENU_PAGE_SEGMENT_FILE:
        segmentFileInit();
        gMainMenu->pageUpdate = segmentFilePageUpdate;
        sceneSetActiveRecord(0);
        sceneSetStepTargets(0);
        gMainMenu->controlBits |= MAIN_MENU_CONTROL_NO_EXIT;
        helpBarTextSet(0);
        break;
    case MAIN_MENU_PAGE_DATABASE:
        databaseScreenInit();
        helpLineSetText(0);
        gMainMenu->pageUpdate = databasePageUpdate;
        sceneSetActiveRecord(0);
        sceneSetStepTargets(0);
        gMainMenu->controlBits |= MAIN_MENU_CONTROL_NO_EXIT;
        helpBarTextSet(0);
        break;
    }
}

/* Leaves the current page for page: shuts down what the old page started, resets the four roster tables (cursor
   unlit, bit 0x40 of altPageSize and bits 0x20/0x40 of flags cleared) and animates them for 8 frames, hands the
   page's draw alpha over and enters page, then the step the pending mode asks for. */
void saveLoadMenuSwitchPage(s32 page) {
    MainMenu *menu;
    MainMenu *pendingMenu;
    PagedTable *roster0Pick;
    PagedTable *roster1Pick;
    PagedTable *roster0Table;
    PagedTable *roster1Table;
    s32 frame;
    s32 keepRosterBars;

    /* Never set; an unconditional reset did not match. */
    keepRosterBars = 0;

    switch (gMainMenu->currentPage) {
    case MAIN_MENU_PAGE_ITEM:
    case MAIN_MENU_PAGE_SKILL_BOARD:
        gMainMenu->controlBits &= ~0x80;
        statusCardShownStatSet(0);
        break;
    case 7:
        gMainMenu->controlBits &= ~MAIN_MENU_CONTROL_NO_EXIT;
        segmentFileRelease();
        break;
    case 8:
        gMainMenu->controlBits &= ~MAIN_MENU_CONTROL_NO_EXIT;
        databaseScreenShutdown();
        break;
    }
    sceneSetSwapTargets(gMainMenu->requestedMode);
    sceneSetStepTargets(0x80);
    setSteppedValue(&gMainMenu->skillBoardView.steppedValues[0], 0, 0);
    menu = gMainMenu;
    if (!keepRosterBars) {
        roster0Pick = &menu->rosterPickTable[0];
        roster1Pick = &menu->rosterPickTable[1];
        roster0Table = &menu->rosterTable[0];
        roster1Table = &menu->rosterTable[1];
        /* altPageSize is a u16; plain altPageSize &= ~0x40 did not match. */
        roster0Pick->flags |= PAGED_TABLE_CURSOR_UNLIT;
        roster0Pick->navOptions = (s16) roster0Pick->navOptions & ~0x40;
        roster1Pick->flags |= PAGED_TABLE_CURSOR_UNLIT;
        roster1Pick->navOptions = (s16) roster1Pick->navOptions & ~0x40;
        roster0Table->flags |= PAGED_TABLE_CURSOR_UNLIT;
        roster0Table->navOptions = (s16) roster0Table->navOptions & ~0x40;
        roster1Table->flags |= PAGED_TABLE_CURSOR_UNLIT;
        roster1Table->navOptions = (s16) roster1Table->navOptions & ~0x40;
        roster0Pick->flags &= ~0x60;
        roster1Pick->flags &= ~0x60;
        roster0Table->flags &= ~0x60;
        roster1Table->flags &= ~0x60;
    }
    for (frame = 0; frame < 8; frame++) {
        pagedTableAnimateSlots(&gMainMenu->rosterPickTable[0]);
        pagedTableAnimateSlots(&gMainMenu->rosterPickTable[1]);
        pagedTableAnimateSlots(&gMainMenu->rosterTable[0]);
        pagedTableAnimateSlots(&gMainMenu->rosterTable[1]);
    }
    gMainMenu->pages[page].drawAlpha =
        gMainMenu->pages[gMainMenu->currentPage].drawAlpha;
    gMainMenu->pages[gMainMenu->currentPage].drawAlpha = 0;
    /* Read through a local: reading gMainMenu->pendingMode directly did not match. */
    pendingMenu = gMainMenu;
    if (pendingMenu->pendingMode == 0) {
        mainMenuSetPage(page);
    } else {
        switch (page) {
        case MAIN_MENU_PAGE_EQUIP:
            if (pendingMenu->pendingMode == 2) {
                mainMenuSetPage(page);
                equipPageSetStep(2);
                equipPageSetStep(3);
            } else {
                mainMenuSetPage(page);
                equipPageSetStep(2);
            }
            break;
        case MAIN_MENU_PAGE_STATUS:
            if (pendingMenu->pendingMode == 2) {
                mainMenuSetPage(page);
                statusPageSetStep(2);
                statusPageSetStep(3);
            } else {
                mainMenuSetPage(page);
                statusPageSetStep(2);
            }
            break;
        case MAIN_MENU_PAGE_SKILL_BOARD:
            if (pendingMenu->pendingMode == 2) {
                mainMenuSetPage(page);
                skillBoardPageSetStep(8);
            } else {
                mainMenuSetPage(page);
            }
            break;
        case MAIN_MENU_PAGE_ROSTER_ORDER:
            mainMenuSetPage(page);
            rosterOrderPageSetStep(2);
            break;
        default:
            mainMenuSetPage(page);
            break;
        /* one body shared with default did not match */
        case 8:
            mainMenuSetPage(page);
            break;
        }
    }
    gMainMenu->pages[page].alpha.level = gMainMenu->pages[page].alpha.targetLevel;
    gMainMenu->pages[page].lists[0].fade.level = gMainMenu->pages[page].lists[0].fade.targetLevel;
    gMainMenu->pages[page].lists[1].fade.level = gMainMenu->pages[page].lists[1].fade.targetLevel;
}

/* The equip page slots: 0..4 are roster 0, 5..9 roster 1 (slot 10 is the skill list). */
#define EQUIP_SLOTS_PER_ROSTER 5

/* Update of the main list: shows the help text of the current entry and opens the page of a chosen entry; with
   the message window shown it only waits for it to be closed, with the prompt open for the answer. */
void mainPageUpdate(s32 status, s32 statusBits) {
    PagedTable *table = &gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table;
    s32 entry = (s32) pagedTableGetCurrentEntry(table);

    if (gMainMenu->messageDraw != 0) {
        pagedTableAnimateSlots(table);
        if (menuPadConfirmPressed() || menuPadCancelPressed()) {
            seVoiceStartDefault(8);
            gMainMenu->messageDraw = 0;
            sceneSetActiveRecord(table);
            return;
        }
    } else if (gMainMenu->controlBits & MAIN_MENU_CONTROL_PROMPT_OPEN) {
        if (choicePromptUpdate(&gMainMenu->prompt, 1)) {
            if (gMainMenu->prompt.state == 0) {
                gMainMenu->startPending = 2;
                gMainMenuExitActions |= 2;
                seVoiceStartDefault(7);
            } else {
                pagedTableKeyClear(&gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table,
                                  gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table.cursor,
                                  PAGED_TABLE_KEY_DIMMED);
                mainMenuSetPage(MAIN_MENU_PAGE_MAIN);
                seVoiceStartDefault(8);
            }
        }
    } else {
        helpLineSetText(messageTextGet(entry + 0xC8));
        pagedTableAnimateSlots(table);
        if (status != 0) {
            if (status > 0) {
                gMainMenu->controlBits &= ~0x80;
                mainMenuSetPage(entry + 1);
            }
        } else if (menuPadCancelPressed()) {
            seVoiceStartDefault(7);
            gMainMenu->startPending = 1;
        }
        if (menuPadStatusGet()->pressed & PAD_SQUARE) {
            if (gMainMenu->requestedMode == 0) {
                if (gMainMenu->controlBits & 0x80) {
                    gMainMenu->controlBits &= ~0x80;
                } else {
                    gMainMenu->controlBits |= 0x80;
                }
                seVoiceStartDefault(6);
            }
        }
        if (gMainMenu->controlBits & MAIN_MENU_CONTROL_SYNOPSIS) {
            if ((menuPadStatusGet()->pressed & (PAD_L2 | PAD_R2)) && !xglCdGetServicePending()) {
                gSavedStoryProgress[0] = storyProgressGet();
                synopsisViewer(0);
            }
        }
        choicePromptUpdate(&gMainMenu->prompt, 0);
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
    if (gMainMenu->openingTick >= 9) {
        pagedTableDrawPage(&gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table, 0x10, 0x2F,
                            gMainMenu->openingTick - 8);
    }
    if (gMainMenu->openingTick < 0x15) {
        return;
    }
    if (gMainMenu->openingTick < 0x24) {
        s32 fadeLevel = gMainMenu->openingTick - 0x14;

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
    MainMenu *menu = gMainMenu;
    PagedTable *detailTable = &menu->pages[MAIN_MENU_PAGE_EQUIP].lists[1].table;
    MainMenuPage *page = &menu->pages[MAIN_MENU_PAGE_EQUIP];
    s32 roster = page->roster;
    s32 cursor = page->lists[0].table.cursor;
    s32 slot;

    slot = cursor + EQUIP_SLOTS_PER_ROSTER;
    if (roster == 0) {
        slot = cursor;
    }
    equipMenuTableFill(detailTable, battleRosterEntryIdGet(menu->rosterTable[roster].cursor, roster),
                       gMainMenu->collectedIds, slot);
}

/* Formats message 0xF3 with the text of message 0x7B + messageOffset into sheetText and shows it as the sheet. */
void sheetShowFormattedMessage(char *sheetText, s32 messageOffset) {
    const char *formatText;
    const char *entryText;

    formatText = messageTextGet(0xF3);
    entryText = messageTextGet(messageOffset + 0x7B);
    sprintf(sheetText, formatText, entryText);
    helpLineSetText(0);
    helpLineSetText(sheetText);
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

    if (gMainMenu->inventoryBuiltKind == recentOnly + 1) {
        return;
    }
    gMainMenu->inventoryBuiltKind = recentOnly + 1;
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

    gMainMenu->applicableEntryCount = 0;
    if (table != 0 && table->filledEntryCount != 0) {
        rosterEntriesMarkApplicable(0);
        /* itemId holds the whole key first: a separate key local moves the item id to another register */
        itemId = (s32) pagedTableGetCurrentEntry(table);
        category = itemId >> 8;
        itemId &= 0xFF;
        roster = itemEquipSlotGet(category, itemId) >= EQUIP_SLOTS_PER_ROSTER;
        sceneSetSwapTargets(roster);
        entryCount = battleRosterEntryIdCountGet(roster);
        for (i = 0; i < entryCount; i++) {
            character = battleRosterEntryIdGet(i, roster);
            if (itemCharacterCanEquip(character, category, itemId)) {
                gMainMenu->applicableEntryCount++;
            } else {
                pagedTableKeySet(&gMainMenu->rosterTable[roster], i, PAGED_TABLE_KEY_DISABLED);
            }
            if (equipItemIsWorn(character, category, itemId)) {
                pagedTableKeySet(&gMainMenu->rosterTable[roster], i, PAGED_TABLE_KEY_FIXED_FRAME);
            }
        }
    } else {
        /* a separate index: reusing roster here gives the roster of the item branch a lower register */
        s32 clearedRoster;

        for (clearedRoster = 0; clearedRoster < 2; clearedRoster++) {
            entryCount = battleRosterEntryIdCountGet(clearedRoster);
            for (i = 0; i < entryCount; i++) {
                pagedTableKeyClear(&gMainMenu->rosterTable[clearedRoster], i,
                                  PAGED_TABLE_KEY_DISABLED | PAGED_TABLE_KEY_FIXED_FRAME);
            }
        }
    }
}

/* 1 when some entry of roster 0 or roster 1 can equip the item (category, itemId), else 0. */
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
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_EQUIP];
    PagedTable *detailTable;
    s32 itemId = itemKey & 0xFF;
    s32 slot;
    s32 entryCount;
    s32 i;

    /* the category stays in the parameter: a local for it copies the key to another register first */
    itemKey >>= 8;
    page->roster = gMainMenu->swapTargets & 1;
    rosterEntriesMarkApplicable(0);
    sceneLockRosterEntries();
    page->lists[0].mode = 0;
    equipPageSetStep(3);
    slot = itemEquipSlotGet(itemKey, itemId);
    if (slot >= EQUIP_SLOTS_PER_ROSTER) {
        pagedTableSeek(&page->lists[0].table, (slot - EQUIP_SLOTS_PER_ROSTER) & 0xFFFF);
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
    gMainMenu->pendingMode = 0;
}

/* Stores equipPairSlotOpen(statusIndex) in statusOut; the status bits 0x1F are cleared when that result is nonzero
   and set when it is zero. */
void equipPairSlotOpenStore(u8 *statusOut, s32 statusIndex) {
    s8 statusByte;

    statusByte = equipPairSlotOpen(statusIndex);
    *statusOut = statusByte;
    /* kept: the original tests the low byte of the stored s8 (andi 0xFF) */
    if (statusByte & 0xFF) {
        clearStatusBits(0x1F, 0);
        return;
    }
    setStatusBits(0x1F, 0);
}

/* 1 when enabled is nonzero and pad 0 holds L2, R2, L1, R1 or Triangle, else 0. */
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
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_EQUIP];
    MainMenu *menu;
    PagedTable *inventoryTable;
    PagedTable *firstRosterTable;
    PagedTable *secondRosterTable;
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
    stepValueTowardTarget(&gMainMenu->inventoryFade);

    switch (page->step) {
    case 1:
    case 5:
    case 6:
    case 11:
    default:
        if (page->lists[0].table.cursor >= 2) {
            helpLineSetText(messageTextGet(page->lists[0].table.cursor + 0x384));
        } else if (gMainMenu->requestedMode != 0) {
            helpLineSetText(messageTextGet(0xD6 - page->lists[0].table.cursor));
        } else {
            helpLineSetText(messageTextGet(page->lists[0].table.cursor + 0xD5));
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
                    menu = gMainMenu;
                    page->roster = menu->requestedMode;
                } else {
                    menu = gMainMenu;
                    page->roster = 1 - menu->requestedMode;
                }
                menu->activeMode = page->roster;
                equipPageSetStep(2);
            }
        } else {
            page->choice = 0;
            mainMenuSetPage(0);
        }
        break;

    case 2:
        helpLineSetText(messageTextGet(page->roster + 0xF4));
        if (status != 0) {
            if (status > 0) {
                equipPageSetStep(3);
            } else {
                equipPageSetStep(1);
            }
        } else if (menuPadConfirmPressed()) {
            equipPageSetStep(7);
        }
        break;

    case 3:
        helpLineSetText(messageTextGet(0xF2));
        if (statusBits != 0) {
            gMainMenu->equipCursor[page->roster] = page->lists[0].table.cursor;
            slot = page->lists[0].table.cursor;
            if (page->roster) {
                slot += EQUIP_SLOTS_PER_ROSTER;
            }
            if (page->selectedEntry != 0) {
                if (slot < 2 || slot > 4) {
                    page->selectedEntry = 0;
                }
            }
            if (page->selectedEntry == 0 && (slot >= 2 && slot <= 4)) {
                sceneKeyGuideSetup(0x1F, messageTextGet(0x21));
            } else {
                sceneKeyGuideSetup(0x1F, 0);
            }
        }
        slot = page->lists[0].table.cursor;
        if (page->roster) {
            slot += EQUIP_SLOTS_PER_ROSTER;
        }
        if (page->selectedEntry != 0) {
            if (slot < 2 || slot > 4) {
                page->selectedEntry = 0;
                sceneKeyGuideSetup(0x1F, 0);
            }
        } else if (menuPadStatusGet()->pressed & PAD_SQUARE) {
            if (slot >= 2 && slot <= 4) {
                page->selectedEntry = 1;
                sceneKeyGuideSetup(0x1F, 0);
                seVoiceStartDefault(6);
            }
        }
        if (page->lists[1].fade.level == 0) {
            page->lists[0].table.navOptions &= ~0x40;
        }
        if (status == 0) {
            break;
        }
        if (status > 0) {
            equipPageSetStep(4);
            page->lists[0].table.navOptions &= ~0x40;
        } else {
            if (page->selectedEntry != 0) {
                page->selectedEntry = 0;
                sceneKeyGuideSetup(0x1F, messageTextGet(0x21));
                break;
            }
            gMainMenu->controlBits &= ~MAIN_MENU_CONTROL_ROSTER_MARKS;
            equipPageSetStep(2);
            page->lists[0].table.navOptions &= ~0x40;
        }
        break;

    case 4:
        slot = page->lists[0].table.cursor;
        if (page->roster) {
            slot += EQUIP_SLOTS_PER_ROSTER;
        }
        if (slot == 10) {
            helpLineSetText(messageTextGet(0xE6));
        } else {
            sheetShowFormattedMessage(gMainMenu->sheetText, slot);
        }
        if (gMainMenu->controlBits & MAIN_MENU_CONTROL_ROSTER_MOVED) {
            equipPageFillDetail();
            tiSheetCopyFields(&page->sheet, &page->lists[1].table);
        }
        if (pagedTableUpdate(&page->lists[0].table, &status) != 0 && status == 0) {
            gMainMenu->equipCursor[page->roster] = page->lists[0].table.cursor;
            equipPageSetStep(4);
            seVoiceStartDefault(1);
            if (page->selectedEntry == 0) {
                slot = page->lists[0].table.cursor;
                if (page->roster) {
                    slot += EQUIP_SLOTS_PER_ROSTER;
                }
                if ((slot >= 2 && slot <= 4) || slot == 10) {
                    text = messageTextGet(0x21);
                } else {
                    text = 0;
                }
                sceneKeyGuideSetup(0x1F, text);
            }
        }
        tiSheetCopyTrailingField(&page->sheet, &page->lists[1].table);
        slot = page->lists[0].table.cursor;
        if (page->roster) {
            slot += EQUIP_SLOTS_PER_ROSTER;
        }
        if (page->selectedEntry != 0) {
            if ((slot < 2 || slot > 4) && slot != 10) {
                page->selectedEntry = 0;
                sceneKeyGuideSetup(0x1F, 0);
            }
        } else if (menuPadStatusGet()->pressed & PAD_SQUARE) {
            if ((slot >= 2 && slot <= 4) || slot == 10) {
                page->selectedEntry = 1;
                sceneKeyGuideSetup(0x1F, 0);
                seVoiceStartDefault(6);
            }
        }
        if (menuPadConfirmPressed() && page->lists[1].table.filledEntryCount != 0) {
            previousPartId = 0;
            character = battleRosterEntryIdGet(gMainMenu->rosterTable[page->roster].cursor, page->roster);
            if (slot == 5) {
                previousPartId = *equipSlotGet(character, 6);
            }
            if (equipSlotCommand(character, slot, (s32) pagedTableGetCurrentEntry(&page->lists[1].table)) != 0) {
                seVoiceStartDefault(2);
                gMainMenuExitActions |= 1;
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
                equipPairSlotOpenStore(&gMainMenu->equipPairOpen, character);
            } else {
                seVoiceStartDefault(3);
            }
            break;
        }
        if (menuPadCancelPressed()) {
            if (page->selectedEntry != 0) {
                page->selectedEntry = 0;
                if ((slot >= 2 && slot <= 4) || slot == 10) {
                    text = messageTextGet(0x21);
                } else {
                    text = 0;
                }
                sceneKeyGuideSetup(0x1F, text);
            } else if (gMainMenu->equipPairOpen != 0) {
                equipPageSetStep(12);
            } else if (page->choice != 0) {
                equipPageSetStep(9);
            } else {
                equipPageSetStep(3);
                page->lists[0].table.navOptions |= 0x40;
            }
        } else if (padButtonPressedIf(gMainMenu->equipPairOpen) != 0) {
            equipPageSetStep(12);
        }
        break;

    case 7:
        if (menuPadConfirmPressed() || menuPadCancelPressed()) {
            seVoiceStartDefault(8);
            equipPageSetStep(page->previousStep);
        }
        break;

    case 8:
    case 12:
        if (menuPadConfirmPressed() || menuPadCancelPressed()) {
            seVoiceStartDefault(8);
            equipPageSetStep(4);
        }
        break;

    case 9:
        tiSheetCopyTrailingField(&gMainMenu->inventorySheet, &gMainMenu->inventoryTable);
        pagedTableAnimateSlots(&gMainMenu->inventoryTable);
        pagedTableAnimateSlots(&gMainMenu->rosterTable[0]);
        pagedTableAnimateSlots(&gMainMenu->rosterTable[1]);
        if (statusBits != 0) {
            rosterEntriesMarkApplicable(&gMainMenu->inventoryTable);
        }
        if (menuPadConfirmPressed()) {
            if (gMainMenu->inventoryTable.filledEntryCount != 0) {
                if (gMainMenu->applicableEntryCount != 0) {
                    entryCount =
                        gMainMenu->rosterTable[gMainMenu->swapTargets].filledEntryCount;
                    if ((pagedTableGetKeyAt(
                             &gMainMenu->rosterTable[gMainMenu->swapTargets],
                             gMainMenu->rosterTable[gMainMenu->swapTargets].cursor) &
                         PAGED_TABLE_KEY_DISABLED)) {
                        for (i = 0; i < entryCount; i++) {
                            if (!(pagedTableGetKeyAt(
                                      &gMainMenu->rosterTable[gMainMenu->swapTargets], i) &
                                  PAGED_TABLE_KEY_DISABLED)) {
                                /* the index is passed as a u16 (andi 0xFFFF), as every pagedTableSeek caller here */
                                pagedTableSeek(&gMainMenu->rosterTable[gMainMenu->swapTargets],
                                               i & 0xFFFF);
                                break;
                            }
                        }
                    }
                    if (gMainMenu->applicableEntryCount == 1) {
                        character = battleRosterEntryIdGet(
                            gMainMenu->rosterTable[gMainMenu->swapTargets].cursor,
                            gMainMenu->swapTargets);
                        if (character >= 8 && character <= 12) {
                            seVoiceStartDefault(3);
                            equipPageSetStep(7);
                        } else {
                            seVoiceStartDefault(2);
                            equipPageSelectItem((u32) pagedTableGetCurrentEntry(&gMainMenu->inventoryTable));
                        }
                        break;
                    }
                    /* the cursor is read before the table pointer exists: through the pointer it shares its base */
                    cursor = gMainMenu->inventoryTable.cursor;
                    inventoryTable = &gMainMenu->inventoryTable;
                    if (inventoryTable->capacity != 0) {
                        inventoryTable->entryKeys[cursor].flags |= PAGED_TABLE_KEY_DIMMED;
                    }
                    seVoiceStartDefault(2);
                    equipPageSetStep(10);
                }
            } else {
                seVoiceStartDefault(3);
            }
        } else if (menuPadCancelPressed()) {
            rosterEntriesMarkApplicable(0);
            sceneLockRosterEntries();
            /* two table pointers: indexing the global directly interleaves the two read-modify-writes */
            firstRosterTable = &gMainMenu->rosterTable[0];
            secondRosterTable = &gMainMenu->rosterTable[1];
            firstRosterTable->flags &= ~0x40;
            secondRosterTable->flags &= ~0x40;
            seVoiceStartDefault(8);
            equipPageSetStep(1);
        }
        break;

    case 10:
        if (status > 0) {
            character = battleRosterEntryIdGet(
                gMainMenu->rosterTable[gMainMenu->swapTargets].cursor,
                gMainMenu->swapTargets);
            if (character >= 8 && character <= 12) {
                seVoiceStartDefault(3);
                equipPageSetStep(7);
            } else {
                seVoiceStartDefault(2);
                equipPageSelectItem((u32) pagedTableGetCurrentEntry(&gMainMenu->inventoryTable));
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
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_EQUIP];
    PagedTable *detailTable;
    PagedTable *inventoryTable;
    MainMenu *menu;
    s32 slot;
    s32 count;
    s32 i;

    page->previousStep = page->step;
    page->step = step;
    gMainMenu->messageDraw = 0;
    if (step != 7) {
        setSteppedTarget(&gMainMenu->inventoryFade, 0);
    }
    switch (step) {
    case 1:
    default:
        gMainMenu->controlBits &= ~MAIN_MENU_CONTROL_ROSTER_MARKS;
        page->roster = gMainMenu->activeMode & 1;
        setSteppedTarget(&gMainMenu->colorScaleStep, 0x40);
        tableSetFlags(&gMainMenu->rosterTable[gMainMenu->swapTargets],
                      PAGED_TABLE_CURSOR_UNLIT);
        pagedTableSetPageSizes(&page->lists[0].table, 4, 0);
        for (i = 0; i < 2; i++) {
            if (gMainMenu->requestedMode) {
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
            pagedTableSeek(&page->lists[0].table, gMainMenu->requestedMode ^ page->roster);
        }
        page->lists[0].mode = 1;
        setSteppedTarget(&page->lists[0].fade, 0x80);
        if (battleRosterEntryIdCountGet(1) == 0) {
            pagedTableKeySet(&page->lists[0].table, 1, PAGED_TABLE_KEY_DISABLED);
        }
        sceneSetActiveRecord(&page->lists[0].table);
        gMainMenu->pendingMode = 0;
        break;
    case 2:
        sceneKeyGuideSetup(0x17, 0);
        sceneSetSwapTargets(page->roster);
        setSteppedTarget(&gMainMenu->colorScaleStep, 0x80);
        sceneSetStepTargets(0x80);
        tableClearFlags(&gMainMenu->rosterTable[page->roster], PAGED_TABLE_CURSOR_UNLIT);
        sceneSetActiveRecord(&gMainMenu->rosterTable[page->roster]);
        setSteppedTarget(&page->lists[0].fade, 0);
        setSteppedTarget(&page->alpha, 0);
        page->lists[1].mode = 0;
        gMainMenu->pendingMode = 1;
        break;
    case 3:
        sceneKeyGuideSetup(0x1F, 0);
        sceneSetStepTargets(0);
        tableSetFlags(&gMainMenu->rosterTable[page->roster], PAGED_TABLE_CURSOR_UNLIT);
        if (page->lists[0].mode != 2) {
            count = page->roster ? 6 : 5;
            pagedTableSetPageSizes(&page->lists[0].table, count, 0);
            for (i = 0; i < count; i++) {
                pagedTableAppend(&page->lists[0].table, (void *) i, 2);
            }
            pagedTableSetTextBox(&page->lists[0].table, 0, 0xE0, 0x2F);
        }
        page->lists[0].table.navOptions &= ~0x88;
        if (gCursorMemoryOff[0] == 0) {
            pagedTableSeek(&page->lists[0].table, gMainMenu->equipCursor[page->roster]);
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
            sceneKeyGuideSetup(0x1F, messageTextGet(0x21));
        } else {
            sceneKeyGuideSetup(0x1F, 0);
        }
        gMainMenu->pendingMode = 2;
        break;
    case 4:
        detailTable = &page->lists[1].table;
        if (page->previousStep != 8 && page->previousStep != 12) {
            pagedTableSetPageSizes(detailTable, 0xA, 0x20);
            equipPageFillDetail();
            tiSheetCopyFields(&page->sheet, detailTable);
        }
        sceneSetActiveRecord(detailTable);
        page->lists[0].table.navOptions |= 0x88;
        page->lists[0].mode = 2;
        setSteppedTarget(&page->lists[0].fade, 0);
        setSteppedTarget(&page->lists[1].fade, 0x80);
        slot = page->lists[0].table.cursor;
        if (page->roster) {
            slot += 5;
        }
        sceneKeyGuideSetup(0x1F, (page->selectedEntry == 0 && ((slot >= 2 && slot <= 4) || slot == 0xA))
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
        sceneKeyGuideSetup(7, 0);
        sceneSetActiveRecord(0);
        gMainMenu->messageDraw = sceneShowMsgPairD7;
        break;
    case 8:
        slot = page->lists[0].table.cursor;
        if (page->roster) {
            slot += 5;
        }
        sceneKeyGuideSetup(7, 0);
        sceneSetActiveRecord(0);
        gMainMenu->messageDraw = (slot == 5) ? sceneShowMsgPairE7 : sceneShowMsgPairE5;
        break;
    case 12:
        sceneKeyGuideSetup(6, 0);
        sceneSetActiveRecord(0);
        gMainMenu->messageDraw = sceneShowMsgPairE8;
        seVoiceStartDefault(3);
        break;
    case 9:
        inventoryTable = &gMainMenu->inventoryTable;
        gMainMenu->controlBits |= MAIN_MENU_CONTROL_ROSTER_MARKS;
        sceneKeyGuideSetup(0x17, 0);
        helpLineSetText(messageTextGet(0x38A));
        tableSetFlags(&gMainMenu->rosterTable[0], PAGED_TABLE_CURSOR_UNLIT | 0x40);
        tableSetFlags(&gMainMenu->rosterTable[1], PAGED_TABLE_CURSOR_UNLIT | 0x40);
        sceneSetStepTargets(0x80);
        setSteppedTarget(&page->lists[0].fade, 0);
        setSteppedTarget(&page->alpha, 0);
        setSteppedTarget(&gMainMenu->inventoryFade, 0x80);
        page->lists[1].mode = 0;
        inventoryTableBuild(inventoryTable, page->choice == 2, gMainMenu->requestedMode);
        /* Using menu everywhere or gMainMenu everywhere did not match. */
        menu = gMainMenu;
        pagedTableKeyClear(&menu->inventoryTable, menu->inventoryTable.cursor, PAGED_TABLE_KEY_DIMMED);
        if (page->previousStep == 1) {
            if (gCursorMemoryOff[0] != 0) {
                pagedTableSeek(inventoryTable, 0);
                menu = gMainMenu;
            }
        }
        inventoryTable->flags |= 0x44;
        menu->inventorySheet.originX = CELL_GS_X(0x10);
        menu->inventorySheet.originY = CELL_GS_Y(0x5E);
        menu->inventorySheet.columns = 1;
        gMainMenu->inventorySheet.rows = 7;
        gMainMenu->inventorySheet.valueColumn = 2;
        gMainMenu->inventorySheet.valueColumnB = 2;
        gMainMenu->inventorySheet.cellWidthA = 0xB00;
        gMainMenu->inventorySheet.cellWidthB = 0x200;
        gMainMenu->inventorySheet.cellWidthC = 0;
        gMainMenu->inventorySheet.title = 0;
        gMainMenu->inventorySheet.messageText = messageTextGet(0x53);
        gMainMenu->inventorySheet.textB = 0;
        tiSheetCopyFields(&gMainMenu->inventorySheet, inventoryTable);
        rosterEntriesMarkApplicable(inventoryTable);
        setSteppedTarget(&gMainMenu->colorScaleStep, 0x80);
        sceneSetActiveRecord(inventoryTable);
        break;
    case 10:
        sceneKeyGuideSetup(0x17, 0);
        helpLineSetText(messageTextGet(gMainMenu->swapTargets + 0x38B));
        tableClearFlags(&gMainMenu->rosterTable[gMainMenu->swapTargets],
                        PAGED_TABLE_CURSOR_UNLIT);
        sceneSetActiveRecord(&gMainMenu->rosterTable[gMainMenu->swapTargets]);
        setSteppedTarget(&gMainMenu->inventoryFade, 0x80);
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
void equipPageDrawPanel(u8 rawAlpha, MainMenuPage *page, PagedTable *rosterTable, BattleStats *savedStats) {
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
            xglFontSetColorScale(menuPulseMidGet() + 0x40);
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
    MainMenu *menu = gMainMenu;
    MainMenuPage *page = &menu->pages[MAIN_MENU_PAGE_EQUIP];
    PagedTable *inventoryTable;
    s32 category;
    /* holds the key (category << 8) | item until the split: a separate key local moves the item id to another
       register */
    s32 itemId;
    s32 entry;
    u32 colour;

    equipPageDrawPanel(alpha, page, &menu->rosterTable[page->roster], &menu->savedStats);
    if (gMainMenu->inventoryFade.level == 0) {
        return;
    }
    inventoryTable = &gMainMenu->inventoryTable;
    xglFontSetAlphaScale(((alpha * gMainMenu->inventoryFade.level) >> 7) & 0xFF);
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
    sheetFrameDrawGrid(&gMainMenu->inventorySheet);
    sheetFrameDrawBox(&gMainMenu->inventorySheet);
    for (entry = 0; entry < inventoryTable->filledEntryCount; entry++) {
        itemId = (s32) pagedTableGetEntryAt(inventoryTable, entry);
        category = itemId >> 8;
        itemId &= 0xFF;
        if (sheetFramePosition(0, &gMainMenu->inventorySheet, entry) == 0) {
            continue;
        }
        /* the first slot byte read is not used */
        pagedTableGetSlotByte(inventoryTable, entry);
        colour = 0x80767B5D;
        if (pagedTableGetSlotByte(inventoryTable, entry) < 0x11) {
            colour = 0x80626262;
        }
        if (pagedTableGetKeyAt(inventoryTable, entry) & PAGED_TABLE_KEY_DIMMED) {
            sheetFrameDrawHighlight(&gMainMenu->inventorySheet, entry, 0x5AF98980);
        } else {
            sheetFrameSetCellAlpha(&gMainMenu->inventorySheet, entry,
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
        sheetFrameDrawText(&gMainMenu->inventorySheet, entry, colour, itemTextGet(category, itemId, 0));
        sheetFrameDrawValue(&gMainMenu->inventorySheet, entry, colour, itemCountGet(category, itemId));
    }
}

/* 1 when page 5's selection can be confirmed: list kind 5, or list kind 0 with the detail cursor at 2 or more on
   roster 0; never while choice is set. */
s32 statusPageCanConfirm(void) {
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_STATUS];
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
                group = battleLevelLearnEntryGet(groupNumber);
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
    MainMenu *menu = gMainMenu;
    MainMenuPage *page = &menu->pages[MAIN_MENU_PAGE_STATUS];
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
            if (etherIsLearned(character, i)) {
                pagedTableSetEntry(detailTable, entryCount++, (void *) i,
                                   learnGroupHasEntry(character, GROUP_KIND_ETHER, i) == 0 ? baseKey : fixedKey);
            }
        }
        break;
    case 2:
        for (i = 0; i <= ITEM_NUMBER_COUNT; i++) {
            baseKey = 2;
            fixedKey = baseKey | PAGED_TABLE_KEY_FIXED_FRAME;
            if (techAttackIsLearned(character, i)) {
                pagedTableSetEntry(detailTable, entryCount++, (void *) i,
                                   learnGroupHasEntry(character, GROUP_KIND_TECH_ATTACK, i) == 0 ? baseKey : fixedKey);
            }
        }
        break;
    case 3:
        stats = unitGetValueById(character);
        for (i = 1; i < 0x3D; i++) {
            group = battleLevelLearnEntryGet(i);
            if (group != 0 && group->entries[character - 1].kind == GROUP_KIND_SKILL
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
            if (specialAttackIsLearned(character, i)) {
                pagedTableSetEntry(detailTable, entryCount++, (void *) i,
                                   learnGroupHasEntry(character, GROUP_KIND_SPECIAL_ATTACK, i) == 0 ? baseKey : fixedKey);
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
    detailTable->navOptions |= 0x80;
    pagedTableSetCount(detailTable, entryCount);
    pagedTableSeek(detailTable, savedCursor);
    tiSheetCopyFields(&page->sheet, detailTable);
    kindIndex = page->selectedEntry;
    if (page->roster) {
        kindIndex += 5;
    }
    helpLineSetText(messageTextGet(gStatusPageListKinds[kindIndex] + 0x104));
    if (statusPageCanConfirm()) {
        sceneKeyGuideSetup(0x1B, messageTextGet(0x21));
    } else {
        sceneKeyGuideSetup(0x1B, 0);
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
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_STATUS];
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
        if (gMainMenu->requestedMode) {
            helpLineSetText(messageTextGet(0xFB - page->lists[0].table.cursor));
        } else {
            helpLineSetText(messageTextGet(page->lists[0].table.cursor + 0xFA));
        }
        if (status != 0) {
            if (status > 0) {
                page->roster = gMainMenu->requestedMode ^ (status - 1);
                gMainMenu->activeMode = page->roster;
                statusPageSetStep(2);
            } else {
                mainMenuSetPage(MAIN_MENU_PAGE_MAIN);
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
                sceneKeyGuideSetup(0x1B, messageTextGet(0x21));
            } else {
                sceneKeyGuideSetup(0x1B, 0);
            }
        }
        if (gMainMenu->controlBits & MAIN_MENU_CONTROL_ROSTER_MOVED) {
            s32 kindIndex = page->selectedEntry;

            if (page->roster) {
                kindIndex += 5;
            }
            statusPageListBuild(gStatusPageListKinds[kindIndex]);
        }
        if ((menuPadStatusGet()->pressed & PAD_SQUARE) && statusPageCanConfirm()) {
            page->choice = page->roster ? 2 : 1;
            sceneKeyGuideSetup(0x1B, 0);
            seVoiceStartDefault(6);
        } else {
            if (menuPadStatusGet()->pressed & PAD_LEFT) {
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
                gMainMenu->page5Cursor[page->roster] = page->selectedEntry;
            }
            if (menuPadStatusGet()->pressed & PAD_RIGHT) {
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
                gMainMenu->page5Cursor[page->roster] = page->selectedEntry;
            }
        }
        tiSheetCopyTrailingField(&page->sheet, &page->lists[1].table);
        if (status < 0) {
            if (page->choice != 0) {
                page->choice = 0;
                if (statusPageCanConfirm()) {
                    sceneKeyGuideSetup(0x1B, messageTextGet(0x21));
                } else {
                    sceneKeyGuideSetup(0x1B, 0);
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
    MainMenu *menu = gMainMenu;
    MainMenuPage *page = &menu->pages[MAIN_MENU_PAGE_STATUS];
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
        menu->controlBits &= ~MAIN_MENU_CONTROL_ROSTER_MARKS;
        page->roster = menu->activeMode & 1;
        setSteppedTarget(&menu->colorScaleStep, 0x40);
        /* plain rosterTable[swapTargets].flags |= 1 folds the 0x20 field offset into the index sum */
        (gMainMenu->rosterTable + gMainMenu->swapTargets)->flags |= 1;
        pagedTableSetPageSizes(&page->lists[0].table, 2, 0);
        for (i = 0; i < 2; i++) {
            if (gMainMenu->requestedMode) {
                pagedTableAppend(&page->lists[0].table, messageTextGet(0x52 - i), 1);
            } else {
                pagedTableAppend(&page->lists[0].table, messageTextGet(i + 0x51), 1);
            }
        }
        pagedTableSetTextBox(&page->lists[0].table, 0, 0xA0, 0x19);
        /* called as returning nothing: calling through the u16 prototype did not match */
        ((void (*)(PagedTable *, s32)) pagedTableSeek)(&page->lists[0].table,
                                                        gMainMenu->requestedMode ^ page->roster);
        page->lists[0].mode = 1;
        setSteppedTarget(&page->lists[0].fade, 0x80);
        setSteppedValue(&page->lists[1].fade, 0, 0);
        if (battleRosterEntryIdCountGet(1) == 0 && page->lists[0].table.capacity != 0) {
            /* plain entryKeys[1].flags |= ... moves the +2 into the lhu/sh offset */
            key = &page->lists[0].table.entryKeys[1];
            key->flags |= PAGED_TABLE_KEY_DISABLED;
        }
        sceneSetActiveRecord(&page->lists[0].table);
        gMainMenu->pendingMode = 0;
        break;
    case 2:
        helpLineSetText(messageTextGet(page->roster + 0xF4));
        sceneKeyGuideSetup(0x17, 0);
        sceneSetSwapTargets(page->roster);
        setSteppedTarget(&gMainMenu->colorScaleStep, 0x80);
        sceneSetStepTargets(0x80);
        (gMainMenu->rosterTable + page->roster)->flags &= ~1;
        sceneSetActiveRecord(&gMainMenu->rosterTable[page->roster]);
        setSteppedTarget(&page->lists[0].fade, 0);
        setSteppedTarget(&page->lists[1].fade, 0);
        gMainMenu->pendingMode = 1;
        break;
    case 3:
        if (gSaveImage.cursorMemoryOff == 0) {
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
        gMainMenu->pendingMode = 2;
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
    s32 fadeScaled;
    s32 slideX;
    char *helpText;
    MainMenu *menu = gMainMenu;
    MainMenuPage *page = &menu->pages[MAIN_MENU_PAGE_STATUS];
    PagedTable *detailTable;
    void (*textBoxDraw)(s32 x, s32 y, char *text, s32 width);
    s32 character;
    s32 listKind;
    s32 kindIndex;
    s32 level;
    s32 entryNumber;
    s32 slot;
    s32 slotKind;
    u32 color;
    char *text;
    s32 i;

    fontQueueColorState(0x80808080);
    character = battleRosterEntryIdGet(gMainMenu->rosterTable[page->roster].cursor, page->roster);
    level = page->lists[1].fade.level;
    if (level != 0) {
        fadeScaled = alpha * level;
        detailAlpha = fadeScaled >> 7;
        fadeScaled = (0x80 - __builtin_abs(page->alpha.level)) * detailAlpha;
        xglFontSetAlphaScale((fadeScaled >> 7) & 0xFF);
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
                fontQueueColorState(((u64) pagedTableGetSlotByte(&page->lists[1].table, i) << 24)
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
            slotKind = slotKindResolve(slot);
            textBoxDraw = page->roster ? entryTextBoxTallDrawKeepColour : entryTextBoxDrawKeepColour;
            if (slotKind == 3) {
                fontQueueColorState(0x80284680);
            } else {
                fontQueueColorState(0x80626262);
            }
            textBoxDraw(slideX + 0x10, 0x121, itemTextGet(slotKind, *equipSlotGet(character, slot), 1), 0xE0);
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
            detailTable = &menu->pages[MAIN_MENU_PAGE_STATUS].lists[1].table;
            helpText = 0;
            sheetFrameDrawGrid(&menu->pages[MAIN_MENU_PAGE_STATUS].sheet);
            sheetFrameDrawBox(&menu->pages[MAIN_MENU_PAGE_STATUS].sheet);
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
                    text = battleEtherEntryTextGet(entryNumber, 0);
                    if (i == detailTable->cursor) {
                        helpText = battleEtherEntryTextGet(entryNumber, 1);
                    }
                    break;
                case 2:
                    text = battleArtsEntryTextGet(entryNumber, 0);
                    if (i == detailTable->cursor) {
                        helpText = battleArtsEntryTextGet(entryNumber, 1);
                    }
                    break;
                case 3:
                    text = battlePoolEntryTextGet(entryNumber, 0);
                    if (i == detailTable->cursor) {
                        helpText = battlePoolEntryTextGet(entryNumber, 1);
                    }
                    break;
                case 4:
                    text = battleSpecialEntryTextGet(entryNumber, 0);
                    if (i == detailTable->cursor) {
                        helpText = battleSpecialEntryTextGet(entryNumber, 1);
                    }
                    break;
                case 5:
                    text = battleEsDiskEntryTextGet(entryNumber, 0);
                    if (i == detailTable->cursor) {
                        helpText = battleEsDiskEntryTextGet(entryNumber, 1);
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
                            level = specialAttackLevelGet(character, entryNumber);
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
            if (gMainMenu->rosterTable[page->roster].cursor < 3) {
                xglFontQueueFrameCapUpper(CELL_GS_X(0x18), CELL_GS_Y(0x40));
            } else {
                xglFontQueueFrameCapLower(CELL_GS_X(0x18), CELL_GS_Y(0x40));
            }
            characterPanelDraw(0x29, 0x2F, character);
        } else {
            if (gMainMenu->rosterTable[page->roster].cursor < 3) {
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
            xglFontSetColorScale(menuPulseMidGet() + 0x40);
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
void rosterOrderPageUpdate(s32 menuAction, s32 statusBits) {
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_ROSTER_ORDER];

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
        helpLineSetText(messageTextGet(0x12F));
        if (menuAction != 0) {
            if (menuAction > 0) {
                page->roster = gMainMenu->requestedMode ^ (menuAction - 1);
                gMainMenu->activeMode = page->roster;
                rosterOrderPageSetStep(2);
            } else {
                mainMenuSetPage(MAIN_MENU_PAGE_MAIN);
            }
        }
        return;
    case 2:
        if (menuPadStatusGet()->pressed & PAD_SQUARE) {
            if (gMainMenu->rosterTable[page->roster].cursor < BATTLE_ROSTER_CURSOR_ENTRY_COUNT) {
                if (battleRosterCursorSet(gMainMenu->rosterTable[page->roster].cursor, page->roster)) {
                    seVoiceStartDefault(2);
                    gMainMenuExitActions |= 1;
                } else {
                    seVoiceStartDefault(3);
                    rosterOrderPageSetStep(7);
                }
            } else {
                seVoiceStartDefault(3);
            }
        }
        if (menuAction != 0) {
            if (menuAction > 0) {
                rosterOrderPageSetStep(5);
            } else {
                /* "gMainMenu->rosterTable[page->roster].flags" does not match */
                (gMainMenu->rosterTable + page->roster)->flags |= PAGED_TABLE_CURSOR_UNLIT;
                if (gMainMenu->controlBits & MAIN_MENU_CONTROL_ROSTER_ORDER_RETURN) {
                    rosterOrderPageSetStep(1);
                } else {
                    mainMenuSetPage(MAIN_MENU_PAGE_MAIN);
                }
            }
        }
        return;
    case 5:
        if (menuAction != 0) {
            if (menuAction > 0) {
                battleRosterEntrySwap(menuAction - 1, gMainMenu->rosterPickTable[page->roster].cursor,
                                      page->roster);
                gMainMenuExitActions |= 1;
                rosterOrderPageSetStep(2);
            } else {
                /* one call after the if does not match */
                rosterOrderPageSetStep(2);
            }
        }
        return;
    case 7:
        if (menuPadConfirmPressed() || menuPadCancelPressed()) {
            seVoiceStartDefault(8);
            rosterOrderPageSetStep(2);
        }
        break;
    }
}

/* Enters a step of page 6: step 2 hands the pad to the roster table, step 5 to the second cursor on it, step 7 shows
   message 0x139; every other step shows the page's own two-entry list that picks the roster. */
void rosterOrderPageSetStep(s32 pageStep) {
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_ROSTER_ORDER];
    /* kept where the original does not reload the global; the global itself reloads it at every statement */
    MainMenu *menu;
    PagedTableKey *key;
    /* the test reads the bits through a local: tested in place, the clear below reuses the load */
    u16 controlBits;
    s32 i;

    if (page->step != pageStep) {
        page->previousStep = page->step;
        page->step = pageStep;
    }
    sceneKeyGuideSetup(0x17, pageStep == 2 ? messageTextGet(0x25) : 0);
    menu = gMainMenu;
    menu->messageDraw = 0;
    /* "case 1" kept: without it the step tests run in another order */
    switch (pageStep) {
    case 1:
    default:
        menu->controlBits &= ~MAIN_MENU_CONTROL_ROSTER_MARKS;
        page->roster = menu->activeMode & 1;
        setSteppedTarget(&menu->colorScaleStep, 0x40);
        /* "rosterTable[x].flags" does not match at any of the four flag sites */
        (gMainMenu->rosterTable + gMainMenu->swapTargets)->flags |= PAGED_TABLE_CURSOR_UNLIT;
        pagedTableSetPageSizes(&page->lists[0].table, 2, 0);
        for (i = 0; i < 2; i++) {
            if (gMainMenu->requestedMode) {
                pagedTableAppend(&page->lists[0].table, (void *) messageTextGet(0x52 - i), 1);
            } else {
                pagedTableAppend(&page->lists[0].table, (void *) messageTextGet(i + 0x51), 1);
            }
        }
        pagedTableSetTextBox(&page->lists[0].table, 0, 0xA0, 0x19);
        /* the result is not read; with the u16 prototype the constant stored next takes another register */
        ((void (*)(PagedTable *, s32)) pagedTableSeek)(&page->lists[0].table,
                                                        gMainMenu->requestedMode ^ page->roster);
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
        gMainMenu->pendingMode = 0;
        break;
    case 2:
        controlBits = menu->controlBits;
        if (!(controlBits & MAIN_MENU_CONTROL_ROSTER_ORDER_RETURN)) {
            page->roster = menu->requestedMode & 1;
        }
        menu->controlBits &= ~MAIN_MENU_CONTROL_ROSTER_MARKS;
        sceneSetSwapTargets(page->roster);
        setSteppedTarget(&gMainMenu->colorScaleStep, 0x80);
        sceneSetStepTargets(0x80);
        (gMainMenu->rosterTable + page->roster)->flags &= ~PAGED_TABLE_CURSOR_UNLIT;
        sceneSetActiveRecord(&gMainMenu->rosterTable[page->roster]);
        setSteppedTarget(&gMainMenu->colorScaleStep, 0x80);
        setSteppedTarget(&page->lists[0].fade, 0);
        helpLineSetText(messageTextGet(page->roster + 0x132));
        (gMainMenu->rosterPickTable + page->roster)->flags |= PAGED_TABLE_CURSOR_UNLIT;
        setSteppedTarget(&page->alpha, 0x80);
        helpBarTextSet(messageTextGet(0x12C));
        if (gMainMenu->controlBits & MAIN_MENU_CONTROL_ROSTER_ORDER_RETURN) {
            gMainMenu->pendingMode = 1;
        }
        break;
    case 5:
        pagedTableSeek(&menu->rosterPickTable[page->roster], menu->rosterTable[page->roster].cursor);
        (gMainMenu->rosterPickTable + page->roster)->flags &= ~PAGED_TABLE_CURSOR_UNLIT;
        setSteppedTarget(&page->alpha, 0);
        break;
    case 7:
        sceneKeyGuideSetup(7, 0);
        sceneSetActiveRecord(0);
        gMainMenu->messageDraw = sceneShowMsgPair139;
        break;
    }
}

/* Draw callback of page 6: draws the roster order table, then the help text, each at its own alpha. */
void rosterOrderPageDraw(s32 rawAlpha) {
    s32 fontAlpha = rawAlpha & 0xFF;
    /* needed so fontAlpha has a second live copy across the first xglFontSetAlphaScale call: a single fontAlpha
       used in both branches puts it in one register and drops one instruction. */
    s32 textAlpha = fontAlpha;
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_ROSTER_ORDER];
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
    PagedTable *detailTable = &gMainMenu->pages[MAIN_MENU_PAGE_ITEM].lists[1].table;
    s32 heldCount = inventoryHeldItemsCollect(gMainMenu->collectedIds, 0);
    ItemData *heldItem;
    s32 placedIndex;
    s32 key;
    s32 itemId;
    s32 i;

    pagedTableSetCount(detailTable, heldCount);
    if (heldCount != 0) {
        placedIndex = 0;
        if (gMainMenu->requestedMode != 0) {
            for (i = 0; i < heldCount; i++) {
                heldItem = itemDataGet(0, gMainMenu->collectedIds[i]);
                if ((heldItem->consumable.readyFlags & 0x10) && battleRosterEntryIdCountGet(1) > 0
                    && (heldItem->consumable.readyFlags & 0x1)) {
                    pagedTableSetEntry(detailTable, placedIndex++,
                                       (void *) (s32) gMainMenu->collectedIds[i], 2);
                    gMainMenu->collectedIds[i] = 0;
                }
            }
        }
        for (i = 0; i < heldCount; i++) {
            if (gMainMenu->collectedIds[i] != 0) {
                heldItem = itemDataGet(0, gMainMenu->collectedIds[i]);
                key = 2 | PAGED_TABLE_KEY_DISABLED;
                /* clearing the bit keeps the original's branch; "key = 2" here compiles to a movn */
                if ((heldItem->consumable.readyFlags & 0x8) && battleRosterEntryIdCountGet(0) > 0) {
                    key &= ~PAGED_TABLE_KEY_DISABLED;
                }
                if ((heldItem->consumable.readyFlags & 0x10) && battleRosterEntryIdCountGet(1) > 0) {
                    key &= ~PAGED_TABLE_KEY_DISABLED;
                }
                if (heldItem->consumable.readyFlags & 0x4) {
                    key |= PAGED_TABLE_KEY_DISABLED;
                }
                if (!(heldItem->consumable.readyFlags & 0x1)) {
                    key |= PAGED_TABLE_KEY_DISABLED;
                }
                itemId = gMainMenu->collectedIds[i];
                if ((itemId == 0x39 && !(gBattleRosterTable.unlockFlags & 0x4))
                    || (itemId == 0x3A && !(gBattleRosterTable.unlockFlags & 0x8))
                    || (itemId == 0x3B && !(gBattleRosterTable.unlockFlags & 0x10))) {
                    key &= ~PAGED_TABLE_KEY_DISABLED;
                    key |= PAGED_TABLE_KEY_FIXED_FRAME;
                }
                pagedTableSetEntry(detailTable, placedIndex++, (void *) (s32) gMainMenu->collectedIds[i],
                                   (u16) key);
            }
        }
        pagedTableSetTextBox(detailTable, 0, 0xA0, 0x19);
        detailTable->flags |= 0x44;
    } else {
        detailTable->navOptions |= 0x80;
    }
}

/* Update of the item page. In the item list the shown roster, the experience bit of the control bits and the stat
   marker follow the current item; choosing an item uses it at once (an entry keyed PAGED_TABLE_KEY_FIXED_FRAME) or
   opens the roster pick, cancel returns to the main list. */
void itemPageUpdate(s32 menuAction, s32 statusBits) {
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_ITEM];
    PagedTable *detailTable;
    ItemData *shownItem = 0;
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
            shownItem = itemDataGet(0, (s32) pagedTableGetCurrentEntry(detailTable));
            /* readyFlags bits 0x08 and 0x10: 0x10 alone marks an item for roster 1, shown while roster 1 has entries */
            if ((shownItem->consumable.readyFlags & 0x18) == 0x10 && battleRosterEntryIdCountGet(1) > 0) {
                page->roster = 1;
            } else {
                page->roster = 0;
            }
            sceneSetSwapTargets(page->roster);
            if (shownItem->consumable.classFlags & ITEM_RESTORES_EXPERIENCE) {
                gMainMenu->controlBits |= 0x80;
            } else {
                gMainMenu->controlBits &= ~0x80;
            }
            if (shownItem->consumable.classFlags & ITEM_RESTORES_STATS) {
                if (shownItem->consumable.actionMask & ITEM_RAISES_PHYS_ATTACK) {
                    statusCardShownStatSet(1);
                } else if (shownItem->consumable.actionMask & ITEM_RAISES_PHYS_DEFENCE) {
                    statusCardShownStatSet(2);
                } else if (shownItem->consumable.actionMask & ITEM_RAISES_HIT_RATE) {
                    statusCardShownStatSet(3);
                } else if (shownItem->consumable.actionMask & ITEM_RAISES_EVADE_RATE) {
                    statusCardShownStatSet(4);
                } else if (shownItem->consumable.actionMask & ITEM_RAISES_MAG_ATTACK) {
                    statusCardShownStatSet(5);
                } else if (shownItem->consumable.actionMask & ITEM_RAISES_MAG_DEFENCE) {
                    statusCardShownStatSet(6);
                } else if (shownItem->consumable.actionMask & ITEM_RAISES_ROLL_BIAS) {
                    statusCardShownStatSet(7);
                } else if (shownItem->consumable.actionMask & ITEM_RAISES_CRIT_RATE) {
                    statusCardShownStatSet(8);
                } else if (shownItem->consumable.actionMask & ITEM_RAISES_GAUGE) {
                    statusCardShownStatSet(9);
                } else {
                    statusCardShownStatSet(0);
                }
            } else {
                statusCardShownStatSet(0);
            }
        }
        if (menuAction != 0) {
            if (menuAction > 0) {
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
                    if (shownItem != 0 && (shownItem->consumable.flags & ITEM_TARGETS_PARTY)) {
                        itemPageSetStep(6);
                        return;
                    } else {
                        itemPageSetStep(5);
                        return;
                    }
                }
            } else {
                gMainMenu->controlBits &= ~0x88;
                statusCardShownStatSet(0);
                mainMenuSetPage(0);
                return;
            }
        } else {
            if ((page->lists[1].table.navOptions & 0x80) && menuPadConfirmPressed()) {
                seVoiceStartDefault(3);
                return;
            }
            if (menuPadStatusGet()->pressed & PAD_SQUARE) {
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
        if (menuAction == 0) {
            return;
        }
        if (menuAction > 0) {
            if (itemCharacterUse(battleRosterEntryIdGet(gMainMenu->rosterTable[page->roster].cursor,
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
        if (menuAction < 0) {
            itemPageSetStep(4);
            return;
        }
        break;
    case 12:
        if (menuPadConfirmPressed() || menuPadCancelPressed()) {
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
void itemPageSetStep(s32 pageStep) {
    MainMenu *menu = gMainMenu;
    MainMenuPage *page = &menu->pages[MAIN_MENU_PAGE_ITEM];
    PagedTable *activeTable;
    PagedTable *firstRosterTable;
    PagedTable *secondRosterTable;

    if (page->step != pageStep) {
        page->previousStep = page->step;
        page->step = pageStep;
    }
    menu->messageDraw = 0;
    switch (pageStep) {
    case 1:
    case 2:
    case 3:
    case 7:
    case 9:
    case 10:
    case 11:
    default:
        if (gCursorMemoryOff[0]) {
            pagedTableSeek(&page->lists[0].table, 0);
        }
        itemPageSetStep(4);
        break;
    case 4:
        activeTable = &page->lists[1].table;
        sceneKeyGuideSetup(0x17, messageTextGet(0x2A));
        helpLineSetText(messageTextGet(0x162));
        setSteppedTarget(&gMainMenu->colorScaleStep, 0x40);
        sceneSetStepTargets(0x80);
        /* menu is read again after the calls and each roster table has its own pointer: with
           gMainMenu->rosterTable[n] the stores fold into menu offsets and the block is loaded again */
        menu = gMainMenu;
        firstRosterTable = &menu->rosterTable[0];
        secondRosterTable = &menu->rosterTable[1];
        firstRosterTable->flags = (firstRosterTable->flags | 1) & ~0x60;
        /* signed: "altPageSize &= ~0x40" masks with andi 0xFFBF, the original with a register -0x41 */
        firstRosterTable->navOptions = (s16) firstRosterTable->navOptions & ~0x40;
        secondRosterTable->flags = (secondRosterTable->flags | 1) & ~0x60;
        secondRosterTable->navOptions = (s16) secondRosterTable->navOptions & ~0x40;
        if (page->previousStep == 1) {
            if (menu->itemPageOpened == 0 || gCursorMemoryOff[0]) {
                pagedTableSetPageSizes(activeTable, 10, 0x30);
                menu = gMainMenu;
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
        sceneKeyGuideSetup(0x17, 0);
        helpLineSetText(messageTextGet(0x164));
        activeTable = &gMainMenu->rosterTable[page->roster];
        activeTable->flags = (activeTable->flags & ~1) | 0x40;
        if (pageStep == 6) {
            activeTable->flags |= 0x20;
            activeTable->navOptions |= 0x40;
        }
        sceneSetActiveRecord(activeTable);
        setSteppedTarget(&gMainMenu->colorScaleStep, 0x80);
        gMainMenu->controlBits |= MAIN_MENU_CONTROL_ROSTER_MARKS;
        break;
    case 8:
        sceneKeyGuideSetup(0x13, 0);
        helpLineSetText(messageTextGet(0x161));
        sceneSetStepTargets(0);
        page->lists[0].mode = 1;
        setSteppedTarget(&page->lists[1].fade, 0);
        setSteppedTarget(&page->lists[0].fade, 0x80);
        sceneSetActiveRecord(&page->lists[0].table);
        break;
    case 12:
        sceneKeyGuideSetup(7, 0);
        sceneSetActiveRecord(0);
        gMainMenu->messageDraw = sceneShowMsgPair166;
        break;
    }
    helpBarTextSet(messageTextGet(page->step >= 8 ? 0x15F : 0x15E));
}

/* Draws the item page: the item list (lists[1].table on the page's frame sheet, highlighted in steps 5..7 and 12,
   the item count beside each name, the help text of the current item below) at lists[1].fade, then the target list
   of the page's table on a sheet of its own at lists[0].fade, the help text of its current entry below. Greyed
   entries blend their colour with black. */
void itemPageDraw(s32 rawAlpha) {
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_ITEM];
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
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_ETHER];
    PagedTable *rosterTable;
    s32 character;
    BattleStats *characterStats;
    s32 etherCount;
    s32 i;
    s32 key;

    if (page->step == 2) {
        rosterTable = &gMainMenu->rosterTable[page->roster];
    } else {
        rosterTable = &gMainMenu->rosterPickTable[page->roster];
    }
    character = battleRosterEntryIdGet((s32) pagedTableGetCurrentEntry(rosterTable), 0);
    characterStats = unitGetValueById(character);
    etherCount = characterSlotValuesCollect(character, gMainMenu->collectedIds);
    pagedTableSetCount(&page->lists[0].table, etherCount);
    if (etherCount != 0) {
        for (i = 0; i < etherCount; i++) {
            key = 2;
            if (characterStats->ep < battleEtherEntryGet(gMainMenu->collectedIds[i])->baseCost) {
                key |= PAGED_TABLE_KEY_DISABLED;
            }
            pagedTableSetEntry(&page->lists[0].table, i, (void *) (s32) gMainMenu->collectedIds[i], key);
        }
        pagedTableSetTextBox(&page->lists[0].table, 0, 0xA0, 0x19);
        page->lists[0].table.flags |= 4;
        page->lists[0].table.navOptions &= ~0x80;
    } else {
        page->lists[0].table.navOptions |= 0x80;
    }
}

/* Update callback of the ether page: step 2 picks the caster in rosterTable, step 4 the ether, steps 5 and 6 the
   target (6: an ether for the whole party), which etherHealUse then heals. Back on the list when the caster's EP no
   longer covers the ether. Each case returns instead of breaking: with break its last calls are not tail calls. */
void etherPageUpdate(s32 menuAction, s32 statusBits) {
    MainMenu *menu = gMainMenu;
    MainMenuPage *page = &menu->pages[MAIN_MENU_PAGE_ETHER];
    PagedTable *casterTable;
    BattleStats *casterStats;
    s32 targetRosterId;
    s32 casterRosterId;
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
        if (menuAction == 0) {
            return;
        }
        if (menuAction > 0) {
            if (page->lists[0].table.filledEntryCount != 0) {
                pagedTableSeek(&gMainMenu->rosterPickTable[page->roster],
                               gMainMenu->rosterTable[page->roster].cursor);
                etherPageSetStep(4);
                seVoiceStartDefault(2);
            } else {
                seVoiceStartDefault(3);
            }
        } else {
            /* through the table's address: rosterTable[roster].flags folds the two offsets into one */
            (&gMainMenu->rosterTable[page->roster])->flags |= 0x1;
            (&gMainMenu->rosterTable[page->roster])->flags &= ~0x40;
            mainMenuSetPage(MAIN_MENU_PAGE_MAIN);
        }
        return;
    case 4:
        tiSheetCopyTrailingField(&page->sheet, &page->lists[0].table);
        if (statusBits) {
            gMainMenu->etherCursor = page->lists[0].table.cursor;
        }
        if (menuAction == 0) {
            return;
        }
        if (menuAction > 0) {
            if (battleEtherEntryGet((s32) pagedTableGetEntryAt(&page->lists[0].table, menuAction - 1))->flags
                & ITEM_TARGETS_PARTY) {
                etherPageSetStep(6);
            } else {
                etherPageSetStep(5);
            }
        } else {
            gMainMenu->controlBits &= ~MAIN_MENU_CONTROL_ROSTER_MARKS;
            pagedTableSeek(&gMainMenu->rosterTable[page->roster],
                           gMainMenu->rosterPickTable[page->roster].cursor);
            etherPageSetStep(2);
        }
        return;
    case 5:
    case 6:
        /* the last call of this case is not a tail call: an early return for menuAction 0 makes it one */
        if (menuAction != 0) {
            if (menuAction > 0) {
                targetRosterId = battleRosterEntryIdGet(gMainMenu->rosterTable[page->roster].cursor,
                                                page->roster);
                casterRosterId = battleRosterEntryIdGet(gMainMenu->rosterPickTable[page->roster].cursor,
                                                page->roster);
                if (etherHealUse(casterRosterId, targetRosterId, (s32) pagedTableGetCurrentEntry(&page->lists[0].table))) {
                    casterStats = unitGetValueById(casterRosterId);
                    if (page->step == 2) {
                        casterTable = &gMainMenu->rosterTable[page->roster];
                    } else {
                        casterTable = &gMainMenu->rosterPickTable[page->roster];
                    }
                    etherId = (s32) pagedTableGetCurrentEntry(&page->lists[0].table);
                    if (casterStats->ep <
                        unitEtherCostGet(battleRosterEntryIdGet((s32) pagedTableGetCurrentEntry(casterTable), 0),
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
void etherPageSetStep(s32 pageStep) {
    MainMenu *menu = gMainMenu;
    MainMenuPage *page = &menu->pages[MAIN_MENU_PAGE_ETHER];
    PagedTable *table;

    if (page->step != pageStep) {
        page->previousStep = page->step;
        page->step = pageStep;
    }
    switch (pageStep) {
    /* the caster pageStep; without its label the dispatch tests pageStep < 4 instead of pageStep < 5 */
    case 2:
    default:
        page->roster = 0;
        setSteppedTarget(&menu->colorScaleStep, 0x80);
        gMainMenu->controlBits &= ~MAIN_MENU_CONTROL_ROSTER_MARKS;
        helpLineSetText(messageTextGet(0x190));
        /* through the table's address: rosterTable[roster].flags folds the two offsets into one */
        (&gMainMenu->rosterTable[page->roster])->flags &= ~0x1;
        (&gMainMenu->rosterTable[page->roster])->flags |= 0x40;
        (&gMainMenu->rosterPickTable[page->roster])->flags |= 0x1;
        /* one table local for the list here and the target roster in steps 5 and 6: with &page->lists[0].table in both
           calls the page pointer is not copied */
        table = &page->lists[0].table;
        pagedTableSetPageSizes(table, 10, 0x20);
        etherPageListBuild();
        page->lists[0].mode = 1;
        page->lists[0].table.flags |= 0x5;
        setSteppedTarget(&page->lists[0].fade, 0x80);
        sceneSetActiveRecord(&gMainMenu->rosterTable[page->roster]);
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
        helpLineSetText(messageTextGet(0x191));
        (&gMainMenu->rosterTable[page->roster])->flags &= ~0x60;
        (&gMainMenu->rosterPickTable[page->roster])->flags &= ~0x1;
        (&gMainMenu->rosterTable[page->roster])->flags |= 0x1;
        page->lists[0].table.flags &= ~0x1;
        (&gMainMenu->rosterTable[page->roster])->navOptions &= ~0x40;
        sceneSetActiveRecord(&page->lists[0].table);
        etherPageListBuild();
        if (!gCursorMemoryOff[0]) {
            pagedTableSeek(&page->lists[0].table, gMainMenu->etherCursor);
        }
        setSteppedTarget(&page->alpha, 0x80);
        break;
    case 5:
    case 6:
        helpLineSetText(messageTextGet(0x192));
        setSteppedTarget(&gMainMenu->colorScaleStep, 0x80);
        gMainMenu->controlBits |= MAIN_MENU_CONTROL_ROSTER_MARKS;
        table = &gMainMenu->rosterTable[page->roster];
        table->flags &= ~0x1;
        table->flags |= 0x40;
        if (pageStep == 6) {
            table->flags |= 0x20;
            table->navOptions |= 0x40;
        }
        sceneSetActiveRecord(table);
        break;
    }
    helpBarTextSet(messageTextGet(0x1));
}

/* Draw callback of the ether page: the ethers with their EP cost for the caster (highlighted while a target is
   picked), then the help text of the current ether. */
void etherPageDraw(s32 rawAlpha) {
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_ETHER];
    PagedTable *casterTable;
    s32 alpha = rawAlpha & 0xFF;
    /* the faded alpha in its own local: inside the call's argument the product lands in another register */
    s32 fadedAlpha;
    s32 etherId;
    u32 colour;
    s32 i;

    fontQueueColorState(0x80808080);
    if (page->step == 2) {
        casterTable = &gMainMenu->rosterTable[page->roster];
    } else {
        casterTable = &gMainMenu->rosterPickTable[page->roster];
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
            battleEtherEntryGet(etherId);
            sheetFrameDrawText(&page->sheet, i, colour, battleEtherEntryTextGet(etherId, 0));
            sheetFrameDrawValue(
                &page->sheet, i, colour,
                unitEtherCostGet(battleRosterEntryIdGet((s32) pagedTableGetCurrentEntry(casterTable), 0), etherId));
        }
    }
    if (page->alpha.level != 0) {
        fadedAlpha = (alpha * page->alpha.level) >> 7;
        xglFontSetAlphaScale(fadedAlpha & 0xFF);
        etherId = (s32) pagedTableGetCurrentEntry(&page->lists[0].table);
        fontQueueColorState(0x80626262);
        entryTextBoxDrawKeepColour(0x10, 0x12A, battleEtherEntryTextGet(etherId, 1), 0xD8);
    }
    xglFontSetAlphaScale(alpha);
}

/* Moves the skill-board cursor up to the nearest visible row (row 0 also resets the page), sizes the detail list
   (one entry for the last row, four otherwise) and greys its entries when the row cannot be learned. */
void skillBoardPageListBuild(void) {
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_SKILL_BOARD];
    s32 i;

    for (;;) {
        if (skillBoardRowVisible(gMainMenu->skillBoardView.character, gMainMenu->skillBoardView.page,
                                 gMainMenu->skillBoardView.row)) {
            break;
        }
        gMainMenu->skillBoardView.row--;
        if (gMainMenu->skillBoardView.row == 0) {
            gMainMenu->skillBoardView.page = 0;
            break;
        }
    }
    /* read as an array: the plain u8 declaration gives a gp-relative load, the original loads it by %hi/%lo */
    if (gCursorMemoryOff[0]) {
        pagedTableSeek(&page->lists[1].table, 0);
    }
    /* row 7 is the last row of a board page: one detail entry (the last-row learn), four otherwise */
    if (gMainMenu->skillBoardView.row == 7) {
        pagedTableSetCount(&page->lists[1].table, 1);
    } else {
        pagedTableSetCount(&page->lists[1].table, 4);
    }
    if (skillBoardRowAvailable(gMainMenu->skillBoardView.character, gMainMenu->skillBoardView.page,
                               gMainMenu->skillBoardView.row)) {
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
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_SKILL_BOARD];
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
    if (gMainMenu->controlBits & MAIN_MENU_CONTROL_ROSTER_MOVED) {
        if (page->step == 8 || page->step == 9) {
            roster = page->roster;
            gMainMenu->skillBoardView.character =
                battleRosterEntryIdGet(gMainMenu->rosterTable[roster].cursor, roster);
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
                gMainMenu->controlBits &= ~0x80;
                /* pointer form: rosterTable[page->roster].flags folds the offset into the load, swapping registers */
                (gMainMenu->rosterTable + page->roster)->flags |= 1;
                mainMenuSetPage(0);
            }
        } else if (menuPadConfirmPressed()) {
            skillBoardPageSetStep(7);
        }
        break;
    case 8:
        boardPage = gMainMenu->skillBoardView.page;
        boardRow = gMainMenu->skillBoardView.row;
        /* the board pages sit in a column 2, 0, 1, 3; up and down pick the neighbour, left and right step the row.
           The tables are unsized: with [4] both share one stack slot */
        if (menuPadStatusGet()->repeated & PAD_UP) {
            s32 pageAbove[] = { 2, 0, 2, 1 };
            boardPage = pageAbove[boardPage & 3];
        } else if (menuPadStatusGet()->repeated & PAD_DOWN) {
            s32 pageBelow[] = { 1, 3, 0, 3 };
            boardPage = pageBelow[boardPage & 3];
        }
        if (menuPadStatusGet()->repeated & PAD_LEFT) {
            boardRow--;
        }
        if (menuPadStatusGet()->repeated & PAD_RIGHT) {
            boardRow++;
        }
        if (boardRow == 0) {
            boardPage = 0;
        }
        if (menuPadStatusGet()->repeated & (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT)) {
            if (skillBoardRowVisible(gMainMenu->skillBoardView.character, boardPage, boardRow)) {
                if (gMainMenu->skillBoardView.page != boardPage ||
                    gMainMenu->skillBoardView.row != boardRow) {
                    seVoiceStartDefault(1);
                }
                gMainMenu->skillBoardView.page = boardPage;
                gMainMenu->skillBoardView.row = boardRow;
                skillBoardPageListBuild();
            }
        }
        tiSheetCopyTrailingField(&page->sheet, &page->lists[1].table);
        if (menuPadStatusGet()->pressed & PAD_SQUARE) {
            seVoiceStartDefault(6);
            gMainMenu->skillBoardView.nodeListHidden ^= 1;
            sceneKeyGuideSetup(0x1F,
                                     messageTextGet(gMainMenu->skillBoardView.nodeListHidden ? 0x2D : 0x26));
        } else if (menuPadConfirmPressed()) {
            seVoiceStartDefault(2);
            gMainMenu->skillBoardView.cursorLit = 0;
            skillBoardPageSetStep(9);
        } else if (menuPadCancelPressed()) {
            seVoiceStartDefault(8);
            skillBoardFadeOut(&gMainMenu->skillBoardView);
            skillBoardPageSetStep(2);
        }
        break;
    case 9:
        tiSheetCopyTrailingField(&page->sheet, &page->lists[1].table);
        if (menuPadStatusGet()->pressed & PAD_SQUARE) {
            seVoiceStartDefault(6);
            gMainMenu->skillBoardView.nodeListHidden ^= 1;
            sceneKeyGuideSetup(0x1F,
                                     messageTextGet(gMainMenu->skillBoardView.nodeListHidden ? 0x2D : 0x26));
        } else if (menuPadConfirmPressed()) {
            if (!skillBoardRowAvailable(gMainMenu->skillBoardView.character,
                                        gMainMenu->skillBoardView.page,
                                        gMainMenu->skillBoardView.row)) {
                seVoiceStartDefault(3);
            } else if (!skillBoardRowBitTest(gMainMenu->skillBoardView.character,
                                             gMainMenu->skillBoardView.page,
                                             gMainMenu->skillBoardView.row, page->lists[1].table.cursor)) {
                cost = skillBoardNodeCostGet(gMainMenu->skillBoardView.character,
                                             gMainMenu->skillBoardView.page,
                                             gMainMenu->skillBoardView.row, page->lists[1].table.cursor);
                if (expRecordGet(gMainMenu->skillBoardView.character)->skillPoints < cost) {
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
        if (choicePromptUpdate(&gMainMenu->prompt, 1)) {
            detailTable = &page->lists[1].table;
            cursor = detailTable->cursor;
            if (detailTable->capacity != 0) {
                detailTable->entryKeys[cursor].flags &= ~PAGED_TABLE_KEY_DIMMED;
            }
            /* the cursor is read again here: passing the local drops the reload after the key store */
            pagedTableSetSlotByte(detailTable, detailTable->cursor, 0x80);
            if (gMainMenu->prompt.state != 0) {
                seVoiceStartDefault(8);
                skillBoardPageSetStep(9);
            } else {
                seVoiceStartDefault(0x1E);
                skillBoardNodeLearn(gMainMenu->skillBoardView.character,
                                    gMainMenu->skillBoardView.page, gMainMenu->skillBoardView.row,
                                    page->lists[1].table.cursor);
                if (gMainMenu->skillBoardView.page < 2 &&
                    !skillBoardLastRowNodeTest(gMainMenu->skillBoardView.character,
                                               gMainMenu->skillBoardView.page) &&
                    skillBoardRowAvailable(gMainMenu->skillBoardView.character,
                                           gMainMenu->skillBoardView.page, 7)) {
                    gMainMenu->skillBoardView.nodeListHidden = 0;
                    skillBoardLastRowNodeLearn(gMainMenu->skillBoardView.character,
                                               gMainMenu->skillBoardView.page);
                    skillBoardPageSetStep(12);
                } else {
                    skillBoardPageSetStep(9);
                }
            }
        }
        break;
    case 11:
        if (menuPadConfirmPressed() || menuPadCancelPressed()) {
            seVoiceStartDefault(8);
            skillBoardPageSetStep(9);
        }
        break;
    case 12:
        stepValueTowardTarget(&gMainMenu->skillBoardView.steppedValues[1]);
        if (gMainMenu->skillBoardView.row != 7 &&
            gMainMenu->skillBoardView.steppedValues[1].level >= 0x400) {
            gMainMenu->skillBoardView.row = 7;
            skillBoardPageListBuild();
            seVoiceStartDefault(0x1E);
        }
        if (gMainMenu->skillBoardView.steppedValues[1].level == 0x1000) {
            if (menuPadConfirmPressed() || menuPadCancelPressed()) {
                seVoiceStartDefault(2);
                skillBoardPageSetStep(9);
            }
        }
        break;
    case 5:
        if (skillBgIsReady()) {
            gMainMenu->autoplayTick = 0x90;
            skillBoardPageSetStep(8);
        }
        break;
    case 6:
        if (menuPadConfirmPressed() || menuPadCancelPressed()) {
            page->choice++;
            text = messageTextGet(page->choice * 2 + 0x352);
            seVoiceStartDefault(2);
            if (text[0] == 'e' && text[1] == 0) {
                gMainMenu->controlBits &= ~MAIN_MENU_CONTROL_NO_EXIT;
                skillBoardPageSetStep(8);
            }
        }
        break;
    case 7:
        if (menuPadConfirmPressed() || menuPadCancelPressed()) {
            seVoiceStartDefault(8);
            skillBoardPageSetStep(2);
        }
        break;
    }
    if (page->step == 8 || page->step == 9) {
        if (menuPadStatusGet()->held != 0 ||
            (gMainMenu->skillBoardView.nodeListHidden != 0 && page->step == 8)) {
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
        choicePromptUpdate(&gMainMenu->prompt, 0);
    }
}

/* Enters a step of the skill-board page: steps 1 to 4 build the four-entry node list and attach the board camera,
   5 and 6 leave the page, 7 shows the message window, 8 and 9 move the pad between the board and the node list,
   10 opens the Yes/No prompt, 11 shows the cannot-afford window and 12 starts the last-row animation. The menu local is read once before the switch; writing the global at each
   use reloads it inside the cases. */
void skillBoardPageSetStep(s32 step) {
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_SKILL_BOARD];
    MainMenu *menu;
    PagedTable *detailTable;
    s32 cursor;
    s32 flagMask;

    setSteppedValue(&page->lists[0].fade, 0, 0);
    setSteppedValue(&page->lists[1].fade, 0, 0);
    if (page->step != step) {
        page->previousStep = page->step;
        page->step = step;
    }
    menu = gMainMenu;
    menu->messageDraw = 0;
    switch (step) {
    case 2:
    case 3:
    case 4:
    default:
        detailTable = &page->lists[1].table;
        menu->controlBits = (menu->controlBits & ~MAIN_MENU_CONTROL_ROSTER_MARKS) | 0x80;
        sceneKeyGuideSetup(0x17, 0);
        page->roster = 0;
        setSteppedTarget(&gMainMenu->colorScaleStep, 0x80);
        sceneSetStepTargets(0x80);
        setSteppedTarget(&page->alpha, 0);
        helpLineSetText(messageTextGet(0x1C3));
        /* pointer sum: the indexed form folds the field offset into the address */
        (gMainMenu->rosterTable + page->roster)->flags &= ~PAGED_TABLE_CURSOR_UNLIT;
        page->lists[0].mode = 0;
        sceneSetActiveRecord(&gMainMenu->rosterTable[page->roster]);
        if (gSaveImage.cursorMemoryOff) {
            skillBoardCameraAttach(&gMainMenu->skillBoardView,
                              battleRosterEntryIdGet(gMainMenu->rosterTable[page->roster].cursor,
                                                     page->roster),
                              0, 0);
        } else {
            skillBoardCameraAttach(&gMainMenu->skillBoardView,
                              battleRosterEntryIdGet(gMainMenu->rosterTable[page->roster].cursor,
                                                     page->roster),
                              gMainMenu->skillBoardView.page, gMainMenu->skillBoardView.row);
        }
        pagedTableSetPageSizes(detailTable, 4, 0x80);
        pagedTableAppend(detailTable, (void *) 0, 2);
        pagedTableAppend(detailTable, (void *) 1, 2);
        pagedTableAppend(detailTable, (void *) 2, 2);
        pagedTableAppend(detailTable, (void *) 3, 2);
        pagedTableSetTextBox(detailTable, 0, 0xEC, 0x16);
        detailTable->flags |= PAGED_TABLE_CURSOR_UNLIT;
        gMainMenu->pendingMode = 0;
        break;
    case 8:
        detailTable = &page->lists[1].table;
        sceneKeyGuideSetup(0x1F, messageTextGet(menu->skillBoardView.nodeListHidden ? 0x2D : 0x26));
        helpLineSetText(messageTextGet(0x1C8));
        sceneSetStepTargets(0);
        skillBoardFadeIn(&gMainMenu->skillBoardView);
        setSteppedTarget(&page->alpha, 0x80);
        sceneSetActiveRecord(0);
        page->lists[1].mode = 2;
        gMainMenu->skillBoardView.character =
            battleRosterEntryIdGet(gMainMenu->rosterTable[page->roster].cursor, page->roster);
        skillBoardPageListBuild();
        detailTable->flags |= PAGED_TABLE_CURSOR_UNLIT;
        gMainMenu->skillBoardView.cursorLit = 1;
        gMainMenu->pendingMode = 2;
        break;
    case 9:
        detailTable = &page->lists[1].table;
        sceneKeyGuideSetup(0x1F, messageTextGet(menu->skillBoardView.nodeListHidden ? 0x2D : 0x26));
        helpLineSetText(messageTextGet(0x1C9));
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
        sceneKeyGuideSetup(7, 0);
        helpLineSetText(messageTextGet(0x1CD));
        sceneSetActiveRecord(0);
        choicePromptInit(&gMainMenu->prompt, messageTextGet(0x1CC), 1, 0x100);
        break;
    case 11:
        sceneKeyGuideSetup(7, 0);
        sceneSetActiveRecord(0);
        break;
    case 12:
        sceneKeyGuideSetup(7, 0);
        sceneSetActiveRecord(0);
        setSteppedValue(&gMainMenu->skillBoardView.steppedValues[1], 0, 0x1000);
        break;
    case 5:
        sceneKeyGuideSetup(0, 0);
        sceneSetStepTargets(0);
        setSteppedTarget(&page->alpha, 0);
        helpLineSetText(0);
        gMainMenu->controlBits |= MAIN_MENU_CONTROL_NO_EXIT;
        break;
    case 6:
        sceneKeyGuideSetup(0, 0);
        sceneSetStepTargets(0);
        setSteppedTarget(&page->alpha, 0x80);
        helpLineSetText(0);
        setStatusBits(0xFFFF, 0xFFFF);
        gMainMenu->controlBits &= ~MAIN_MENU_CONTROL_AUTOPLAY;
        page->choice = 0;
        break;
    case 7:
        sceneKeyGuideSetup(7, 0);
        sceneSetActiveRecord(0);
        gMainMenu->messageDraw = sceneShowMsgPair1D1;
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
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_SKILL_BOARD];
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
        characterExpPanelDraw(0x10, 0x2F, gMainMenu->skillBoardView.character);
        if (gMainMenu->skillBoardView.row > 0) {
            slotHelpTextDraw(0xB0, 0x2F, gMainMenu->skillBoardView.character,
                          gMainMenu->skillBoardView.page);
        }
        if (gMainMenu->skillBoardView.page == 3 && gMainMenu->skillBoardView.nodeListHidden) {
            listY = 0x80;
        } else {
            listY = 0x11E;
        }
        if ((!gMainMenu->skillBoardView.nodeListHidden && page->step >= 8) || page->step >= 9) {
            detailTable = &page->lists[1].table;
            skillBoardNodeListDraw(0x10, listY, &gMainMenu->skillBoardView, detailTable);
            if (page->step >= 9) {
                /* row 7 is the last row of a board page */
                if (gMainMenu->skillBoardView.row == 7
                    && (pagedTableGetKeyAt(detailTable, detailTable->cursor) & PAGED_TABLE_KEY_DISABLED)) {
                    fontQueueColorState(0x80626262);
                    entryTextBoxDrawKeepColour(0x110, listY, messageTextGet(0x165), 0xE0);
                } else {
                    nodeType = skillBoardNodeTypeGet(gMainMenu->skillBoardView.character,
                                                     gMainMenu->skillBoardView.page,
                                                     gMainMenu->skillBoardView.row, page->lists[1].table.cursor);
                    entryTextBoxDrawByTable(0x110, listY, nodeType,
                                      skillBoardNodeValueGet(gMainMenu->skillBoardView.character,
                                                             gMainMenu->skillBoardView.page,
                                                             gMainMenu->skillBoardView.row,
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
        xglFontPrintScaleEscape(0xE);
        xglFontPrintShadowEffect(0, 0, 0);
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
        choicePromptDraw(&gMainMenu->prompt, 0, 0xAE);
    }
    if (page->step == 12 && gMainMenu->skillBoardView.steppedValues[1].level == 0x1000) {
        xglFontResetState();
        fontQueueColorState(0x40000000);
        fontQueueSprite(CELL_GS_X(0), CELL_GS_Y(0), CELL_GS_X(0x200), CELL_GS_Y(0x1C0));
        formatText = messageTextGet(0x1CE);
        sprintf(gFontNumberBuffer, formatText, messageTextGet(gMainMenu->skillBoardView.page + 0x1FB));
        centeredTextWindowDraw(0x100, 0xA0, gFontNumberBuffer,
                               messageTextGet(gMainMenu->skillBoardView.page + 0x1CF));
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
void optionsPageUpdate(s32 status, s32 statusBits) {
    MainMenuPage *page = &gMainMenu->pages[MAIN_MENU_PAGE_OPTIONS];
    s32 entry;
    void *monitorBuffer;

    helpBarTextSet(messageTextGet(page->lists[0].mode != 0 ? 0x1C1 : 8));
    if (page->lists[0].mode == 0) {
        pagedTableAnimateSlots(&page->lists[0].table);
        if (status < 0) {
            mainMenuSetPage(MAIN_MENU_PAGE_MAIN);
        } else {
            entry = (s32) pagedTableGetCurrentEntry(&page->lists[0].table);
            helpLineSetText(messageTextGet(entry + 0x1A4));
            if (menuPadConfirmPressed()) {
                switch (entry) {
                case 4:
                    monitorBuffer = memPoolAlloc(0x2800);
                    seVoiceStartDefault(2);
                    menuFrameStep();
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
            } else if (menuPadStatusGet()->pressed & (PAD_RIGHT | PAD_LEFT)) {
                switch (entry) {
                case 0:
                    gSaveImage.soundMode ^= 1;
                    soundDriverSetStreamMode(gSaveImage.soundMode);
                    seVoiceStartDefault(1);
                    break;
                case 1:
                    gSaveImage.subtitlesOn ^= 1;
                    seVoiceStartDefault(1);
                    break;
                case 2:
                    gSaveImage.vibrationOff ^= 1;
                    if (gSaveImage.vibrationOff == 0) {
                        Vibration_Stop();
                        padVibrationSmallStart(10);
                        Vibration_Set_Strong(0x80, 0x10, 0x3C);
                    }
                    seVoiceStartDefault(1);
                    break;
                case 3:
                    gSaveImage.cursorMemoryOff ^= 1;
                    seVoiceStartDefault(1);
                    break;
                case 5:
                    xglMcLanguageCycle(menuPadStatusGet()->pressed & PAD_LEFT ? -1 : 1);
                    seVoiceStartDefault(1);
                    break;
                case 8:
                    gSaveImage.messageSkip ^= 1;
                    seVoiceStartDefault(1);
                    break;
                }
            }
        }
    } else if (menuPadConfirmPressed() || menuPadCancelPressed()) {
        page->lists[0].mode = 0;
        setSteppedTarget(&page->alpha, 0);
        sceneKeyGuideSetup(0x17, 0);
        sceneSetActiveRecord(&page->lists[0].table);
        seVoiceStartDefault(8);
    }
    stepValueTowardTarget(&page->alpha);
}

/* Draw slot of MAIN_MENU_PAGE_OPTIONS: the option list at (0x30, 0x30), faded as page alpha rises (0x80 is invisible). */
void optionsPageDraw(s32 rawAlpha) {
    s32 fontAlpha;
    MainMenuPage *options;

    fontAlpha = rawAlpha & 0xFF;
    options = &gMainMenu->pages[MAIN_MENU_PAGE_OPTIONS];
    xglFontSetAlphaScale(((fontAlpha * (0x80 - options->alpha.level)) >> 7) & 0xFF);
    optionListDraw(0x30, 0x30, &options->lists[0].table, 0);
    xglFontSetAlphaScale(fontAlpha);
}

/* Page update of page 7, the Segment File screen (set up after segmentFileInit): ticks the screen and waits for segmentFileDone, then
   triangle starts the exit (startPending = 1) and any other state returns to page 0. */
void segmentFilePageUpdate(s32 status, s32 statusBits) {
    segmentFileStep();
    gMainMenu->controlBits |= MAIN_MENU_CONTROL_MAIN_KEYS;
    if (segmentFileDone() == 0) {
        return;
    }
    gMainMenu->controlBits &= ~MAIN_MENU_CONTROL_NO_EXIT;
    segmentFileRelease();
    if (menuPadStatusGet()->pressed & PAD_TRIANGLE) {
        gMainMenu->startPending = 1;
        seVoiceStartDefault(7);
        return;
    }
    mainMenuSetPage(0);
}

/* Draw slot 7 (the Segment File page that segmentFilePageUpdate runs): sets the font alpha, updates the frame state and queues the black sprite. */
void segmentFilePageDraw(s32 rawAlpha) {
    xglFontSetAlphaScale(rawAlpha & 0xFF);
    segmentFileDraw();
    fontQueueSpriteBlack();
}

/* Page update of page 8, the Database screen (set up after databaseScreenInit): ticks the screen and mirrors databaseTopChoiceShown into the main-keys
   control bit; once databaseExitRequested, it shuts the Database screen down, then triangle starts the exit (startPending = 1) and
   any other state returns to page 0. */
void databasePageUpdate(s32 status, s32 statusBits) {
    s32 controlBits;

    databaseScreenFrame();
    if (databaseTopChoiceShown() != 0) {
        controlBits = gMainMenu->controlBits | MAIN_MENU_CONTROL_MAIN_KEYS;
    } else {
        controlBits = gMainMenu->controlBits & ~MAIN_MENU_CONTROL_MAIN_KEYS;
    }
    gMainMenu->controlBits = controlBits;
    if (databaseExitRequested() == 0) {
        return;
    }
    gMainMenu->controlBits &= ~MAIN_MENU_CONTROL_NO_EXIT;
    databaseScreenShutdown();
    if (menuPadStatusGet()->pressed & PAD_TRIANGLE) {
        seVoiceStartDefault(7);
        gMainMenu->startPending = 1;
        return;
    }
    mainMenuSetPage(0);
}

/* Draw slot 8 (the Database page): sets the font alpha; only at full alpha (0x80) it runs databaseScreenDraw and queues the black sprite. */
void databasePageDraw(s32 rawAlpha) {
    s32 fontAlpha;

    fontAlpha = rawAlpha & 0xFF;
    xglFontSetAlphaScale(fontAlpha);
    if (fontAlpha != 0x80) {
        return;
    }
    databaseScreenDraw();
    fontQueueSpriteBlack();
}

/* One frame of the menu: the roster and main-list keys, the gated main entry, the active table and the page update,
   the roster animations, the exit key, the autoplay run, the fades and the staged opening. */
void mainMenuScreenUpdate(void) {
    /* holds the global where the original keeps it in one register, read again after each call; a statement that
       passes a field to a call reads the global itself */
    MainMenu *menu;
    /* the LOCKED and NO_EXIT tests read the bits through a local: tested in place, the branch slots reuse the load */
    u16 controlBits;
    s32 statusBits = 0;
    s32 status = 0;

    menu = gMainMenu;
    menu->controlBits &= ~MAIN_MENU_CONTROL_ROSTER_MOVED;
    if (menu->controlBits & MAIN_MENU_CONTROL_ROSTER_KEYS) {
        if (menuPadStatusGet()->pressed & PAD_L1) {
            pagedTableMoveCursor(&gMainMenu->rosterTable[gMainMenu->swapTargets], -1);
            gMainMenu->controlBits |= MAIN_MENU_CONTROL_ROSTER_MOVED;
            seVoiceStartDefault(1);
        }
        if (menuPadStatusGet()->pressed & PAD_R1) {
            pagedTableMoveCursor(&gMainMenu->rosterTable[gMainMenu->swapTargets], 1);
            gMainMenu->controlBits |= MAIN_MENU_CONTROL_ROSTER_MOVED;
            seVoiceStartDefault(1);
        }
        menu = gMainMenu;
        controlBits = menu->controlBits;
        if ((controlBits & MAIN_MENU_CONTROL_ROSTER_LOCKED) && menu->swapTargets == 0) {
            sceneRosterCursorSkipReserved(menuPadStatusGet()->pressed & PAD_L1);
            menu = gMainMenu;
        }
    }
    if (menu->controlBits & MAIN_MENU_CONTROL_MAIN_KEYS) {
        if (menuPadStatusGet()->pressed & PAD_L2) {
            pagedTableStepCursorUnmasked(&gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table, -1,
                                         PAGED_TABLE_KEY_FIXED_FRAME | PAGED_TABLE_KEY_DISABLED);
            saveLoadMenuSwitchPage((s32) pagedTableGetCurrentEntry(&gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table) + 1);
            seVoiceStartDefault(6);
        }
        if (menuPadStatusGet()->pressed & PAD_R2) {
            pagedTableStepCursorUnmasked(&gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table, 1,
                                         PAGED_TABLE_KEY_FIXED_FRAME | PAGED_TABLE_KEY_DISABLED);
            saveLoadMenuSwitchPage((s32) pagedTableGetCurrentEntry(&gMainMenu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table) + 1);
            seVoiceStartDefault(6);
        }
    }
    /* the gated main entry opens once a record is loaded and the font debug-print flag or unlock bit 0x2 is set */
    if (skillBgIsReady() && ((xglFontGetFlags() & FONT_STATE_DEBUG_PRINT) || (gBattleRosterTable.unlockFlags & 0x2))) {
        menu = gMainMenu;
        pagedTableKeyClear(&menu->pages[MAIN_MENU_PAGE_MAIN].lists[0].table, menu->gatedMainEntry, PAGED_TABLE_KEY_DISABLED);
    } else {
        /* read in both arms: a single read after the if compiles to a register copy */
        menu = gMainMenu;
    }
    if (menu->activeRecord != 0) {
        statusBits = pagedTableUpdate(menu->activeRecord, &status);
        menu = gMainMenu;
    }
    if (menu->pageUpdate != 0) {
        menu->pageUpdate(status, statusBits);
        menu = gMainMenu;
    }
    pagedTableAnimateSlots(&menu->rosterTable[0]);
    pagedTableAnimateSlots(&gMainMenu->rosterPickTable[0]);
    pagedTableAnimateSlots(&gMainMenu->rosterTable[1]);
    pagedTableAnimateSlots(&gMainMenu->rosterPickTable[1]);
    menu = gMainMenu;
    controlBits = menu->controlBits;
    if (!(controlBits & MAIN_MENU_CONTROL_NO_EXIT)) {
        if (menuPadStatusGet()->pressed & PAD_TRIANGLE) {
            seVoiceStartDefault(7);
            gMainMenu->startPending = 1;
        }
        menu = gMainMenu;
    }
    if ((menu->controlBits & MAIN_MENU_CONTROL_AUTOPLAY) && menu->autoplayTick < 0x400) {
        switch (++menu->autoplayTick) {
        case 0x3C:
            seVoiceStartDefault(2);
            mainMenuSetPage(MAIN_MENU_PAGE_SKILL_BOARD);
            menu = gMainMenu;
            break;
        case 0x64:
            seVoiceStartDefault(2);
            skillBoardPageSetStep(5);
            menu = gMainMenu;
            break;
        }
        if (menu->pages[MAIN_MENU_PAGE_SKILL_BOARD].step == 8 && menu->autoplayTick >= 0xB5) {
            skillBoardPageSetStep(6);
        }
    }
    keyGuideUpdate();
    stepValueTowardTarget(&gMainMenu->primaryStep);
    stepValueTowardTarget(&gMainMenu->secondaryStep);
    stepValueTowardTarget(&gMainMenu->colorScaleStep);
    /* the global itself: through menu the last test reuses the stored tick instead of reading it again */
    if (gMainMenu->openingTick < 0xFF) {
        /* "* 2" loads the byte signed and shifts once */
        gMainMenu->openingTick += gVsyncsPerFrame << 1;
        if (gMainMenu->openingTick == 0x50) {
            xglPadSetRepeat(0, 0xF000, 10, 3);
        } else if (gMainMenu->openingTick >= 0x62) {
            skillBgClearEmpty();
        }
    }
    if (gMainMenu->openingTick >= 0x41) {
        helpLineUpdate();
    }
}

/* Runs the menu as a sub-sequence: one vsync per frame and a freshly initialised memory pool while mainMenuScreenOpen runs.
   Afterwards the pool is shut down and reset, the vsync count is restored, and gMainMenuExitActions bit 1 runs
   partyResourcesUpdate and bit 2 runs sceneReturnRestore. */
s32 mainMenuRun(s32 startOptions) {
    s8 savedVsyncsPerFrame;
    s32 sequenceResult;
    u8 inProgressFlags;

    savedVsyncsPerFrame = gVsyncsPerFrame;
    gVsyncsPerFrame = 1;
    memPoolInit(0x980000, 0x100000);
    sequenceResult = mainMenuScreenOpen(startOptions);
    pagedTablePoolShutdown();
    memPoolReset();
    gVsyncsPerFrame = savedVsyncsPerFrame;
    inProgressFlags = gMainMenuExitActions;
    if (inProgressFlags & 1) {
        partyResourcesUpdate();
        inProgressFlags = gMainMenuExitActions;
    }
    if (inProgressFlags & 2) {
        sceneReturnRestore();
    }
    return sequenceResult;
}

/* Opens the field main menu: option 0x10 becomes option 1, and option 1 is dropped when roster 1 is empty. When the
   menu block is allocated it runs mainMenuInit, mainMenuLoop and mainMenuFree and returns the loop's
   result, otherwise 0. */
s32 mainMenuScreenOpen(s32 requested) {
    s32 sequenceResult;
    s32 startOptions;
    s32 isStarted;

    gMainMenuExitActions = 0;
    startOptions = requested;
    if (startOptions & 0x10) {
        startOptions = startOptions | 1;
        startOptions = startOptions & ~0x10;
    }
    if ((startOptions & 1) && battleRosterEntryIdCountGet(1) == 0) {
        startOptions &= ~1;
    }
    isStarted = mainMenuAllocate(startOptions);
    if (isStarted != 0) {
        shardFieldInit(&gMainMenu->backgroundBlock);
        seVoiceStartDefault(0xB);
        mainMenuInit(startOptions);
        sequenceResult = mainMenuLoop(startOptions);
        mainMenuFree();
        isStarted = sequenceResult;
    }
    return isStarted;
}

/* Runs the menu one frame at a time until startPending is set: a status or loop abort sets it to 2, and while it is
   set swap command 0x1E (after an abort) or 5 is sent. Returns 0. */
s32 mainMenuLoop(s32 startOptions) {
    do {
        mainMenuScreenUpdate();
        if (menuPadSoftReset() != 0 || (GAME_LOOP_BLOCK->loopFlags & LOOP_FLAG_ABORT) != 0) {
            gameAbortRequest();
            gMainMenu->startPending = 2;
        }
        if (gMainMenu->startPending != 0) {
            menuTransitionBegin(gMainMenu->startPending == 2 ? 0x1E : 5);
        }
        pxyEnableFlag8();
        menuDrawListAdd(mainMenuDraw);
        databaseNoop();
        menuFrameStep();
    } while (gMainMenu->startPending == 0);
    menuTransitionEnd();
    return 0;
}
