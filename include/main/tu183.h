/* header_harvest: hand-maintained (owner header of main/tu183; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU183_H
#define INCLUDE_MAIN_TU183_H

/* Types and functions owned by main/tu183: SaveLoadMenu, the 0x10E0-byte menu block at gSaveLoadMenuStorage, and
   SaveLoadPage, its 0xB0-byte page record. */

#include "shared.h"
#include "main/battle_stats.h"
#include "main/tu160.h"
#include "main/tu163.h"
#include "main/tu166.h"
#include "main/tu173.h"
#include "main/tu176.h"
#include "main/tu185.h"

/* Number of pages (SaveLoadMenu.pages, SaveLoadMenu.pageDraw). */
#define SAVE_LOAD_PAGE_COUNT 11

/* Page numbers (SaveLoadMenu.currentPage). Main list entry n opens page n + 1. Only the pages whose role the code
   shows have a name; 7 and 8 are still numbers. */
#define SAVE_LOAD_PAGE_MAIN 0           /* +0x0F0: the main list */
#define SAVE_LOAD_PAGE_ITEM 1           /* +0x1A0: category 0 items (itemCharacterUse, inventoryCountAdd) */
#define SAVE_LOAD_PAGE_ETHER 2          /* +0x250: a caster's ethers and their target (etherHealUse) */
#define SAVE_LOAD_PAGE_SKILL_BOARD 3    /* +0x300: cameraActorAttach, skillBoardRow* */
#define SAVE_LOAD_PAGE_EQUIP 4          /* +0x3B0: equipMenuTableFill, equipSlotGet, savedStats */
#define SAVE_LOAD_PAGE_STATUS 5         /* +0x460: the lists of the selected roster entry (statusPage*) */
#define SAVE_LOAD_PAGE_ROSTER_ORDER 6   /* +0x510: battleRosterEntrySwap, battleRosterCursorSet */
#define SAVE_LOAD_PAGE_VOICE 9          /* +0x720: vibration and stream-mode settings (seVoiceDrawAlpha draws it) */
#define SAVE_LOAD_PAGE_PROMPT 10        /* +0x7D0: no page functions; opening it starts the Yes/No prompt */

/* SaveLoadMenu.voiceControlBits. */
#define SAVE_LOAD_CONTROL_ROSTER_KEYS 0x1       /* pad 0x4/0x8 move the cursor of rosterTable[swapTargets] */
#define SAVE_LOAD_CONTROL_MAIN_KEYS 0x2         /* pad 0x1/0x2 step the main list and switch the page */
#define SAVE_LOAD_CONTROL_NO_EXIT 0x4           /* pad 0x10 does not close the menu */
#define SAVE_LOAD_CONTROL_ROSTER_MARKS 0x8      /* set by the item pages, cleared by page 6: roster bars draw with flags 3 */
#define SAVE_LOAD_CONTROL_ROSTER_MOVED 0x10     /* cleared every frame, set when the roster cursor moved */
#define SAVE_LOAD_CONTROL_ROSTER_LOCKED 0x20    /* sceneLockRosterEntries: roster ids 8..12 are skipped */
#define SAVE_LOAD_CONTROL_PROMPT_OPEN 0x40      /* set while page 10 is current, cleared by every other page */
#define SAVE_LOAD_CONTROL_AUTOPLAY 0x100        /* startOptions bit 0x2: autoplayTick runs */
#define SAVE_LOAD_CONTROL_SYNOPSIS 0x200        /* set at init when the pool has room: PAD_L2 / PAD_R2 opens synopsisViewer */
#define SAVE_LOAD_CONTROL_ROSTER_ORDER_RETURN 0x400 /* page 6: cancel on the roster returns to step 1, not page 0 */
/* Bit 0x80 is read and written too; its role is not settled. */

/* One list of a page, 0x44 bytes: the table, the fade level and the mode byte its drawing uses. */
typedef struct SaveLoadList {
    PagedTable table;               /* +0x00 */
    SteppedValue fade;              /* +0x3C: alpha of table; for lists[1] also of the page's sheet */
    u8 mode;                        /* +0x40: 0 = table is not animated or drawn; 1, 2 (3 for the detail list) pick
                                       the form the draw callback draws */
} SaveLoadList;

/* One page of the menu, 0xB0 bytes: a short list and a long (detail) list, the frame sheet of the detail list, the
   step of the page's own state machine and the two alpha values of the page. */
typedef struct SaveLoadPage {
    /* [0] the list of the page, [1] the second, long list (equipMenuTableFill fills the equip page's) */
    /* An array, not two named lists: saveLoadMenuSwitchPage addresses the detail fade through lists[1]. */
    SaveLoadList lists[2];          /* +0x00 */
    TiFrameSheet sheet;             /* +0x88: frame sheet of lists[1] */
    u32 step : 4;                   /* +0xA8 bits 0..3: step of the page, the argument of its enter function */
    u32 previousStep : 4;           /* +0xA8 bits 4..7: the step before it */
    u32 selectedEntry : 4;          /* +0xA8 bits 8..11: pages 4 and 5; page 5 restores it from page5Cursor */
    u32 roster : 1;                 /* +0xA8 bit 12: the roster the page works on (0 or 1, index of rosterTable) */
    u32 choice : 3;                 /* +0xA8 bits 13..15: pages 3, 4 and 5; page 4 shows message 0x383 + choice */
    s16 drawAlpha;                  /* +0xAA: 0..0x80, raised while the page is current; the draw callback gets it */
    SteppedValue alpha;             /* +0xAC: the table is drawn at (0x80 - alpha.level) / 0x80 of the page alpha */
} SaveLoadPage;

/* Draw callback of a page: rawAlpha is the page's drawAlpha (the callbacks mask it with 0xFF). */
typedef void (*SaveLoadPageDraw)(s32 rawAlpha);
/* Update callback of the current page: status is what pagedTableUpdate stored for the active table (entry + 1 when
   one was chosen, negative on cancel, 0 otherwise) and statusBits is its return value. Every page's update has
   both parameters, also the two that read neither (seVoiceRestart, seVoiceRefreshState). */
typedef void (*SaveLoadPageUpdate)(s32 status, s32 statusBits);
/* Draws the message window shown over the pages (one of the sceneShowMsgPair* functions). */
typedef void (*SaveLoadMessageDraw)(void);

/* The menu block at gSaveLoadMenuStorage: 0x10E0 bytes, allocated and cleared by seEngineAllocate. */
typedef struct SaveLoadMenu {
    PagedTable *activeRecord;                   /* 0x0000: the table that takes the pad (sceneSetActiveRecord) */
    BattleStats savedStats;                     /* 0x0004: stats of the character before the previewed change */
    u16 openingTick;                            /* 0x00EC: frames since the menu opened, stops at 0xFF */
    u8 currentPage;                             /* 0x00EE: index of pages and pageDraw */
    u8 previousPage;                            /* 0x00EF: the page that was current before */
    SaveLoadPage pages[SAVE_LOAD_PAGE_COUNT];   /* 0x00F0 */
    PagedTable rosterTable[2];                  /* 0x0880: the entries of roster 0 and roster 1 */
    PagedTable rosterPickTable[2];              /* 0x08F8: second cursor on the same entries (the one picked first) */
    PagedTable inventoryTable;                  /* 0x0970: keys (category << 8) | item */
    SteppedValue inventoryFade;                 /* 0x09AC: alpha of inventoryTable and inventorySheet */
    TiFrameSheet inventorySheet;                /* 0x09B0: frame sheet of inventoryTable */
    s16 inventoryBuiltKind;                     /* 0x09D0: list kind + 1 of the last build of inventoryTable */
    s16 applicableEntryCount;                   /* 0x09D2: roster entries the current item applies to */
    SaveLoadPageDraw pageDraw[SAVE_LOAD_PAGE_COUNT]; /* 0x09D4: by page; null for page 10 */
    SaveLoadPageUpdate pageUpdate;              /* 0x0A00: update of the current page, called every frame */
    SaveLoadMessageDraw messageDraw;            /* 0x0A04: null when no message window is shown */
    u8 requestedMode;                           /* 0x0A08: startOptions bit 0x1: the roster the menu opened on */
    u8 swapTargets;                             /* 0x0A09: the roster shown (index of rosterTable) */
    SteppedValue primaryStep;                   /* 0x0A0A: alpha of the roster 0 bar */
    SteppedValue secondaryStep;                 /* 0x0A0E: alpha of the roster 1 bar */
    SteppedValue colorScaleStep;                /* 0x0A12: xglFontSetColorScale level of the roster bars */
    u8 unmodeled_A16[0xA20 - 0xA16];
    DecodeBlock voiceStartBlock;                /* 0x0A20: the block of shardFieldInit / shardFieldUpdate */
    CameraActor cameraActor;                    /* 0x0D60: skill-board camera; its character (0x0DA0) is the roster
                                                   id sceneRosterCursorSkipReserved stores */
    McGauge prompt;                             /* 0x0DC0: Yes/No prompt (choicePromptInit / Update / Draw) */
    u8 collectedIds[0xFCC - 0xDCC];             /* 0x0DCC: id list of inventoryHeldItemsCollect,
                                                   characterSlotValuesCollect and equipMenuTableFill */
    char sheetText[0x10CC - 0xFCC];             /* 0x0FCC: the text movieStartPlayback formats and shows as the sheet */
    u16 autoplayTick;                           /* 0x10CC: frames of the SAVE_LOAD_CONTROL_AUTOPLAY run */
    u16 voiceControlBits;                       /* 0x10CE: SAVE_LOAD_CONTROL_* */
    u8 itemPageOpened;                          /* 0x10D0: set on the first entry of the item list from step 1 */
    u8 etherCursor;                             /* 0x10D1: cursor the ether list returns to */
    u8 equipCursor[2];                          /* 0x10D2: by roster, cursor pages[4].lists[0].table returns to */
    u8 page5Cursor[2];                          /* 0x10D4: by roster, selectedEntry pages[5] returns to at step 3 */
    u8 pendingMode;                             /* 0x10D6: cleared by every page's enter function */
    u8 activeMode;                              /* 0x10D7: the roster bit the current page keeps (sceneCommitMode) */
    u8 gatedMainEntry;                          /* 0x10D8: main list entry kept disabled until recordIsLoaded */
    u8 equipPairOpen;                           /* 0x10D9: equipPairSlotOpen result stored by statusReadSync */
    u8 startPending;                            /* 0x10DA: nonzero ends the frame loop (1 closed, 2 aborted) */
    u8 unmodeled_10DB[0x10E0 - 0x10DB];
} SaveLoadMenu;

extern SaveLoadMenu *gSaveLoadMenuStorage;
/* Bits 0x1 and 0x2 are read after the menu closed; seStartEngine clears it. */
extern s8 gSeStartInProgress;

/* Swaps the target levels of the two stepped values when the swap state (shouldSwap > 0) changes. */
/* 0x00225BD8 */ void sceneSetSwapTargets(s32 shouldSwap);
/* Gives activeStepTarget to the stepped value of the roster shown and 0 to the other one. */
/* 0x00225C08 */ void sceneSetStepTargets(s32 activeStepTarget);
/* Makes recordToActivate the table that takes the pad (flag 0x8, wave phase 0); the previous one loses the flag. */
/* 0x00225C80 */ void sceneSetActiveRecord(PagedTable *recordToActivate);
/* Mirrors setupFlags bits 0x8/0x10 into voiceControlBits and forwards to mcStateSetupRequest. */
/* 0x00225CC0 */ void sceneMcStateSetupRequest(s32 setupFlags, const char *buttonText);
/* Clears pendingMode and copies requestedMode to activeMode. */
/* 0x00225D20 */ void sceneCommitMode(void);
/* Moves the roster table cursor past the roster ids 8..12 and stores the id it stops on. */
/* 0x00225D38 */ void sceneRosterCursorSkipReserved(s32 stepBackward);
/* Marks the roster table entries of roster ids 8..12 (PAGED_TABLE_KEY_DISABLED) and sets
   SAVE_LOAD_CONTROL_ROSTER_LOCKED. */
/* 0x00225DB8 */ void sceneLockRosterEntries(void);
/* Clears PAGED_TABLE_KEY_DISABLED of every roster table entry and SAVE_LOAD_CONTROL_ROSTER_LOCKED. */
/* 0x00225E50 */ void sceneUnlockRosterEntries(void);
/* Clears gSaveLoadMenuStorage, the buffer cursor and the payload sections, and resets the memory-card options. */
/* 0x00225EB0 */ void sceneReset(void);
/* Draws bodyText under titleText (both messageTextGet results) on a plain box at (0x100, 0xA0). */
/* 0x00225ED8 */ void sceneShowMessagePair(const char *bodyText, const char *titleText);
/* sceneShowMessagePair with the fixed message pairs their names give (body text; title 0x5A, 0xE4 or 0xE9). */
/* 0x00225F40 */ void sceneShowMsgPair139(void);
/* 0x00225F78 */ void sceneShowMsgPair1D1(void);
/* 0x00225FB0 */ void sceneShowMsgPairD7(void);
/* 0x00225FE8 */ void sceneShowMsgPairE5(void);
/* 0x00226020 */ void sceneShowMsgPairE7(void);
/* 0x00226058 */ void sceneShowMsgPairE8(void);
/* 0x00226090 */ void sceneShowMsgPair166(void);
/* 0x002260C8 */ void sceneShowMsgPair167(void);
/* 0x00226100 */ s32 seEngineAllocate(s32 startOptions);
/* builds every table, sets the callbacks and opens page 0 */
/* 0x00226190 */ void saveLoadMenuInit(s32 startOptions);
/* stores the three cursors in gSaveGameHeader and frees the block */
/* 0x00226958 */ void saveLoadMenuFree(void);
/* CompletionCallback: draws the frame (pages, roster bars, prompt, help) */
/* 0x002269F8 */ void saveLoadMenuDraw(void);
/* makes page current and enters it */
/* 0x00226F18 */ void saveLoadMenuSetPage(s32 page);
/* leaves the current page for page (main list stepped) */
/* 0x00227450 */ void saveLoadMenuSwitchPage(s32 page);
/* SaveLoadPageUpdate of page 0 */
/* 0x002277E0 */ void mainPageUpdate(s32 status, s32 statusBits);
/* SaveLoadPageDraw of page 0 */
/* 0x00227A38 */ void mainPageDraw(s32 rawAlpha);
/* equipMenuTableFill for the selected roster entry and slot */
/* 0x00227B60 */ void equipPageFillDetail(void);
/* 0x00227BD8 */ void movieStartPlayback(char *sheetText, s32 audioTrack);
/* fills table with (category << 8) | item keys */
/* 0x00227C40 */ void inventoryTableBuild(PagedTable *table, s32 recentOnly, s32 roster);
/* marks the roster entries the table's current item applies to; null clears the marks */
/* 0x00227E60 */ void rosterEntriesMarkApplicable(PagedTable *table);
/* 1 when any entry of either roster can equip the item */
/* 0x00228058 */ s32 rosterAnyCanEquip(s32 category, s32 itemId);
/* opens the equip page on the item (category << 8) | item */
/* 0x00228110 */ void equipPageSelectItem(u32 itemKey);
/* 0x00228248 */ void statusReadSync(u8 *statusOut, s32 statusIndex);
/* 1 when enabled is nonzero and L2, R2, L1, R1 or TRIANGLE is pressed on pad 0. Parameter is s32, not u8: the asm
   never masks it on entry, which a u8 parameter would. */
/* 0x002282A0 */ s32 padButtonPressedIf(s32 enabled);
/* SaveLoadPageUpdate of page 4 */
/* 0x002282C8 */ void equipPageUpdate(s32 status, s32 statusBits);
/* enters step 1..12 of page 4 */
/* 0x00228E18 */ void equipPageSetStep(s32 step);
/* draws an equip page */
/* 0x00229828 */ void equipPageDrawPanel(u8 rawAlpha, SaveLoadPage *page, PagedTable *rosterTable,
                                    BattleStats *savedStats);
/* SaveLoadPageDraw of page 4 */
/* 0x0022A490 */ void equipPageDraw(s32 rawAlpha);
/* 1 when page 5's selection can be confirmed (list kind of selectedEntry, choice 0) */
/* 0x0022A810 */ s32 statusPageCanConfirm(void);
/* 1 when one of the learn groups 1..0x3C gives character 1..12 the entry (kind, id) */
/* 0x0022A888 */ s32 learnGroupHasEntry(s32 character, s32 kind, s32 id);
/* fills pages[5].lists[1].table for a gStatusPageListKinds kind */
/* 0x0022A928 */ void statusPageListBuild(s32 listKind);
/* SaveLoadPageUpdate of page 5 */
/* 0x0022AE58 */ void statusPageUpdate(s32 status, s32 statusBits);
/* enters a step of page 5 */
/* 0x0022B3A0 */ void statusPageSetStep(s32 step);
/* SaveLoadPageDraw of page 5 */
/* 0x0022B768 */ void statusPageDraw(s32 rawAlpha);
/* SaveLoadPageUpdate of page 6 */
/* 0x0022C130 */ void rosterOrderPageUpdate(s32 status, s32 statusBits);
/* enters a step of page 6 */
/* 0x0022C438 */ void rosterOrderPageSetStep(s32 step);
/* SaveLoadPageDraw of page 6 */
/* 0x0022C878 */ void rosterOrderPageDraw(s32 rawAlpha);
/* fills pages[1].lists[1].table from collectedIds */
/* 0x0022C938 */ void itemPageListBuild(void);
/* SaveLoadPageUpdate of page 1 */
/* 0x0022CBC0 */ void itemPageUpdate(s32 status, s32 statusBits);
/* enters a step of page 1 */
/* 0x0022D1C8 */ void itemPageSetStep(s32 step);
/* SaveLoadPageDraw of page 1 */
/* 0x0022D540 */ void itemPageDraw(s32 rawAlpha);
/* fills pages[2].lists[0].table from characterSlotValuesCollect */
/* 0x0022D970 */ void etherPageListBuild(void);
/* SaveLoadPageUpdate of page 2 */
/* 0x0022DAF8 */ void etherPageUpdate(s32 status, s32 statusBits);
/* enters a step of page 2 */
/* 0x0022DF20 */ void etherPageSetStep(s32 step);
/* SaveLoadPageDraw of page 2 */
/* 0x0022E320 */ void etherPageDraw(s32 rawAlpha);
/* fills pages[3].lists[1].table for cameraActor's page and row */
/* 0x0022E5D8 */ void skillBoardPageListBuild(void);
/* SaveLoadPageUpdate of page 3 */
/* 0x0022E740 */ void skillBoardPageUpdate(s32 status, s32 statusBits);
/* enters a step of page 3 */
/* 0x0022EF20 */ void skillBoardPageSetStep(s32 step);
/* SaveLoadPageDraw of page 3 */
/* 0x0022F498 */ void skillBoardPageDraw(s32 rawAlpha);
/* SaveLoadPageUpdate of page 9 (vibration, stream mode) */
/* 0x0022F910 */ void voicePageUpdate(s32 status, s32 statusBits);
/* 0x0022FBF8 */ void seVoiceDrawAlpha(s32 rawAlpha);
/* 0x0022FC60 */ void seVoiceRestart(s32 status, s32 statusBits);
/* 0x0022FCF0 */ void seFontApplyAlpha(s32 rawAlpha);
/* 0x0022FD18 */ void seVoiceRefreshState(s32 status, s32 statusBits);
/* 0x0022FDC0 */ void seFontApplyFullAlpha(s32 rawAlpha);
/* one frame of input, page update and fades */
/* 0x0022FE10 */ void saveLoadMenuUpdate(void);
/* VM entry: pool, seStartEngine, gSeStartInProgress follow-up */
/* 0x00230218 */ s32 saveLoadMenuRun(s32 startOptions);
/* 0x002302B0 */ s32 seStartEngine(s32 requested);
/* frame loop until startPending; returns 0 */
/* 0x00230348 */ s32 saveLoadMenuLoop(s32 startOptions);

#endif /* INCLUDE_MAIN_TU183_H */
