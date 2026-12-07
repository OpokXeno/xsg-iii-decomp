# The main menu

The main menu is the screen the player opens on the field with the TRIANGLE button. It lists the party on the right, a list of commands on the left and the money and play time under it. From the list the player reaches the item list, the ethers, the skill board, the equipment, the status lists, the party order, the Segment File, the Database and the options. During a temporary scene the list has one more entry that returns to the place the scene left. The whole menu is one program in `src/main/mainMenu.c`. The save screen lives in `src/main/saveScreen.c` and is described with the save data.

The menu runs as its own loop inside the frame of the field. While it is open the field does not advance. The menu takes a private memory pool of 1 MiB, builds every list it needs, runs one frame at a time until the player closes it and then gives the memory back. Each command of the list opens a page. A page is a small state machine with numbered steps, one or two paged lists and a fade. The character cards, the stat tables, the play time box and most other windows of the menu are drawn by `src/main/menuStatusWindows.c`, which the shop, the save screen and a few other screens use too.

The rules behind the commands (what an item does, what an accessory may be worn by, what a skill board node costs) are in `src/main/equipSkill.c` and are described on [The party and growth](party-and-growth.md). The paged list widget (`PagedTable`) belongs to [Windows, balloons and menu widgets](../libraries/ui-windows.md). This page describes the menu itself: how it opens, how its frame runs, how each page reacts to the pad and what it draws.

[← Back to the overview](../README.md)

## Contents

- [Files](#files)
- [Opening the menu](#opening-the-menu)
- [The session step by step](#the-session-step-by-step)
- [Memory and the menu block](#memory-and-the-menu-block)
- [Pages](#pages)
- [Control bits](#control-bits)
- [One frame of the menu](#one-frame-of-the-menu)
- [Drawing a frame](#drawing-a-frame)
- [Entering a page](#entering-a-page)
- [Lists and cursors](#lists-and-cursors)
- [Key guide, help line and help text](#key-guide-help-line-and-help-text)
- [Message windows, the prompt and sounds](#message-windows-the-prompt-and-sounds)
- [The main page](#the-main-page)
- [The item page](#the-item-page)
- [The ether page](#the-ether-page)
- [The skill board page](#the-skill-board-page)
- [The equipment page](#the-equipment-page)
- [The status page](#the-status-page)
- [The party page](#the-party-page)
- [The Segment File and Database pages](#the-segment-file-and-database-pages)
- [The options page](#the-options-page)
- [The return prompt](#the-return-prompt)
- [After the menu closes](#after-the-menu-closes)
- [Status windows and cards](#status-windows-and-cards)
- [Other users of the status windows](#other-users-of-the-status-windows)
- [Misleading names](#misleading-names)

## Files

| File | Contents |
| --- | --- |
| `src/main/mainMenu.c` | The main menu: the run, open, allocate, init, loop and free functions, the frame update and the frame draw, the page switch, the scene helpers that move the roster bars and the active list, the fixed message windows, and the update, step and draw functions of every page |
| `include/main/mainMenu.h` | The menu block `MainMenu` (0x10E0 bytes), the page record `MainMenuPage` (0xB0 bytes), the page numbers `MAIN_MENU_PAGE_*`, the control bits `MAIN_MENU_CONTROL_*` and the prototypes of the menu functions |
| `src/main/menuStatusWindows.c` | The windows of the menu: character and E.S. status cards, the roster column, character panels, stat tables, option lists, text boxes, the help bar, page tabs, scroll bars, the play time and money boxes, the skill board cells and node list, the equipment slot row and the skill lists of accessories and unit skills. It also defines the save header `gSaveGameHeader` |
| `include/main/menuStatusWindows.h` | `StatusCardLayout` and the prototypes of the window functions, which other screens include |

The menu calls into many other files. The ones it leans on most are listed here so that the names in the text can be found.

| File | What the menu uses from it |
| --- | --- |
| `src/main/equipSkill.c` | Items, equipment slots, ethers, skill board rows, nodes and costs ([The party and growth](party-and-growth.md)) |
| `src/main/pagedTable.c` | The paged list widget `PagedTable` ([Windows, balloons and menu widgets](../libraries/ui-windows.md)) |
| `src/main/partyRoster.c` | The two rosters, their cursors, the guests and the unlock flags |
| `src/main/keyGuide.c` | The key guide at the bottom of the screen (`keyGuideSetStandard`) |
| `src/main/sheetFrame.c` | The help text sheet (`helpLineSetText`, `helpLineDrawRow`) |
| `src/main/shardField.c` | The moving background (`shardFieldInit`, `shardFieldUpdate`) |
| `src/main/cameraActor.c`, `src/main/skillBoardFade.c`, `src/main/skillBoardDraw.c`, `src/main/skillBoardBackground.c` | The 3D view of the skill board |
| `src/main/systemMessageTable.c` | `messageTextGet`, the menu message table |
| `src/main/segmentFile.c` and the Database files | The Segment File and Database screens ([The Database and the Segment File](database-and-segment-file.md)) |
| `src/main/game_movie.c` | `synopsisViewer` |
| `src/main/screenMonitor.c` | `monitorSetupRun`, the screen position setup (see [Debug tools](debug-tools.md)) |

## Opening the menu

Two places open the menu. Both call `mainMenuRun(startOptions)` and pass a small set of start options.

The field opens it in the frame loop of `src/main/gameScene.c`. The test runs late in the field frame, after the checks for a scene abort, a thread start and a paused loop. The menu may open when none of the loop flags 0x4800 is set, the player actor slot has flag 0x400000 (the slot allows the menu) and the slot word `unk_158` is 0. `unk_158` is the controller mode of the player unit, and 0 is free play (see [Field: Modes](field.md#modes)), so the menu stays closed while the player performs a field action, throws a trap or is moved by the trap natives. When the player then presses TRIANGLE, the field saves its camera slots with `cameraCaptureOrRestoreSlots(1)`, switches the sound with `soundDriverSetOutputMode(1)` and `soundSlotSetLevelIfStill(1, 1)`, and calls `mainMenuRun((actorSlot->flags >> 8) & 1)`. Bit 8 of the actor slot flags becomes start option 0x1, so the menu opens on the E.S. roster when the player is in an E.S. After the menu returns the field restores the camera slots (`cameraCaptureOrRestoreSlots(0)`) and the sound (`soundDriverSetOutputMode(0)`, `soundSlotSetLevelIfStill(1, 0)`), sets `waitFrames` to 5 and clears the bits 0x000D0000 of the actor slot word `flagsC`. During the five frames the field skips the step that follows in the same function, the call of `battleCurrentRosterCursorAdvance` that runs when the actor slot has flag 0x10000000.

The script native `OpenMenu` (`scriptOpenMenu` in `src/main/partyNatives.c`) opens it from an event. It sets option 0x1 when the current roster index is 1, adds `1 << arg` when the script passes an argument, and calls `mainMenuRun` between `cameraCaptureOrRestoreSlots(1)` and `cameraCaptureOrRestoreSlots(0)`. An argument of 1 gives 0x2 (the autoplay run), 2 gives 0x4 and 3 gives 0x8. The natives are listed on [Native functions](../scripting/natives.md).

The start options are defined at the top of `mainMenuInit`:

| Bit | Name | Effect |
| --- | --- | --- |
| 0x1 | `MAIN_MENU_START_ROSTER` | The menu opens on roster 1, the E.S. Dropped by `mainMenuScreenOpen` when roster 1 is empty |
| 0x2 | `MAIN_MENU_START_AUTOPLAY` | The autoplay run that opens the skill board by itself and shows its tutorial (see [Autoplay](#autoplay)) |
| 0x4 | `MAIN_MENU_START_SEGMENT_FILE` | The cursor starts on the Segment File entry and the message window of pair 0x167/0xE4 is shown first |
| 0x8 | `MAIN_MENU_START_DATABASE` | The cursor starts on the Database entry and the party order entry is disabled |
| 0x10 | none | Turned into 0x1 by `mainMenuScreenOpen` |

The native `EnSeg` (`scriptRosterUnlockSet`) sets or clears bit 0 of `gBattleRosterTable.unlockFlags`. That bit decides whether the main list has a Segment File entry at all.

The flowchart shows the field side of the opening.

```mermaid
flowchart TD
    A["Field frame"] --> B{"TRIANGLE pressed?"}
    B -- no --> A
    B -- yes --> C{"Loop flags 0x4800 clear,<br/>actor flag 0x400000 set,<br/>slot unk_158 is 0?"}
    C -- no --> A
    C -- yes --> D["cameraCaptureOrRestoreSlots(1)<br/>soundDriverSetOutputMode(1)<br/>soundSlotSetLevelIfStill(1, 1)"]
    D --> E["mainMenuRun(actor flags bit 8)"]
    E --> F["Restore camera slots and sound"]
    F --> G["waitFrames = 5<br/>clear flagsC bits 0x000D0000"]
    G --> A
    S["Script native OpenMenu"] --> T["options = roster index is 1<br/>plus 1 << argument"]
    T --> U["cameraCaptureOrRestoreSlots(1)"]
    U --> E2["mainMenuRun(options)"]
    E2 --> V["cameraCaptureOrRestoreSlots(0)"]
```

## The session step by step

`mainMenuRun` is the entry point. It makes the menu a sub-sequence of the game with its own memory and its own frame rate.

1. It saves `gVsyncsPerFrame` and sets it to 1, so the menu runs at one vertical blank per frame whatever rate the field used.
2. It sets up the menu memory pool with `memPoolInit(0x980000, 0x100000)`: 1 MiB at address 0x980000.
3. It calls `mainMenuScreenOpen(startOptions)`.
4. After the menu returns it shuts down the paged list pool (`pagedTablePoolShutdown`), resets the memory pool (`memPoolReset`) and puts the saved vertical blank count back.
5. It reads `gMainMenuExitActions`, the exit actions the menu left behind. Bit 0x1 runs `partyResourcesUpdate()` and bit 0x2 runs `sceneReturnRestore()` (see [After the menu closes](#after-the-menu-closes)).

`mainMenuScreenOpen(requested)` clears `gMainMenuExitActions`, turns option 0x10 into 0x1, and drops option 0x1 when `battleRosterEntryIdCountGet(1)` is 0. It then calls `mainMenuAllocate`. When that succeeds it starts the background with `shardFieldInit(&gMainMenu->backgroundBlock)`, plays sound 0xB (the opening sound), and runs `mainMenuInit`, `mainMenuLoop` and `mainMenuFree` in that order. It returns the result of the loop, which is always 0, or 0 when the allocation failed.

`mainMenuAllocate(startOptions)` prepares the memory:

1. It seeds the random number generator `xglFRandSeed` from the seconds of the console clock, so the background differs each time.
2. It refuses to open the menu when roster 0 is empty (`battleRosterEntryIdCountGet(0)` is 0).
3. It clears the completion callbacks with `menuDrawListInit` and starts the paged list pool with `pagedTablePoolInit`.
4. It sets the pad repeat of pad 0 with `xglPadSetRepeat(0, 0xF000, 0x12C, 3)`. The mask 0xF000 covers the four direction buttons. The long first delay of 0x12C keeps a held button from scrolling the lists while the menu fades in.
5. It allocates the menu block with `memPoolAlloc(0x10E0)`, clears it, stores it in `gMainMenu` and rewinds the text buffer pointers with `systemMessageTableEnable`.

`mainMenuInit` builds every list and opens page 0. It is described in [Building the lists](#building-the-lists).

`mainMenuLoop` runs the frames. Each pass of its loop does the following.

1. `mainMenuScreenUpdate()` reads the pad and runs the current page (see [One frame of the menu](#one-frame-of-the-menu)).
2. When `menuPadSoftReset()` reports the soft reset (L1, R1 and SELECT held while START is pressed) or the loop flag `LOOP_FLAG_ABORT` is set, it calls `gameAbortRequest()` and sets `startPending` to 2.
3. While `startPending` is set it sends `menuTransitionBegin(0x1E)` after a reset and `menuTransitionBegin(5)` after a normal close. The command is scratchpad command 0x0A, the CROSS FADE screen filter, with the pair (frames, 1): the last picture of the menu is captured at half size and fades out over the field in 30 frames after a reset and in 5 frames after a normal close (see [Screen effects](../libraries/screen-effects.md)).
4. It calls `pxyEnableFlag8()`, queues `mainMenuDraw` as the completion callback of the frame with `menuDrawListAdd`, calls `databaseNoop()` and ends the frame with `menuFrameStep()`.

The loop ends after the frame in which `startPending` became nonzero. `menuTransitionEnd()` then undoes the command of step 3.

`mainMenuFree` closes the session:

1. `xglPadSetDefaults()` gives the pad its normal repeat back.
2. The cursors of the main list, roster 0 and roster 1 are stored in `gSaveGameHeader.menuCursors[0..2]`, so the next opening starts where the player left.
3. `Vibration_Stop()` stops the vibration test of the options page.
4. It waits for the disc with `menuFrameStep()` until no read is pending.
5. `skillBgFlushEmpty()` (an empty function), `shardFieldRelease` on the background block, `memPoolFree` on the menu block, `statusCardShownStatSet(0)`, and the background colour `gEnvFlags.color` set to black.

The sequence diagram shows one session from the field to the field.

```mermaid
sequenceDiagram
    participant Field as Field or script
    participant Run as mainMenuRun
    participant Open as mainMenuScreenOpen
    participant Menu as Init, Loop, Free
    participant Frame as Frame end
    Field->>Run: startOptions
    Run->>Run: gVsyncsPerFrame = 1<br/>memPoolInit(0x980000, 0x100000)
    Run->>Open: startOptions
    Open->>Open: clear gMainMenuExitActions<br/>0x10 to 0x1, drop 0x1 if no E.S.
    Open->>Menu: mainMenuAllocate (0x10E0 bytes)
    Open->>Menu: shardFieldInit, sound 0xB
    Open->>Menu: mainMenuInit
    loop until startPending
        Menu->>Menu: mainMenuScreenUpdate
        Menu->>Frame: menuDrawListAdd(mainMenuDraw)
        Frame-->>Menu: menuFrameStep
    end
    Open->>Menu: mainMenuFree (cursors to gSaveGameHeader)
    Open-->>Run: 0
    Run->>Run: pagedTablePoolShutdown, memPoolReset<br/>restore gVsyncsPerFrame
    Run->>Field: bit 0x1: partyResourcesUpdate<br/>bit 0x2: sceneReturnRestore
```

## Memory and the menu block

The menu works in the region from 0x980000 to 0xA80000. `memPoolInit` turns it into the pool that `memPoolAlloc` serves while the menu is open. The menu block comes from this pool, and so do the buffers of the screens the menu starts. `pagedTablePoolInit` takes 0x4000 bytes for the entry keys of every paged list, the screen position setup of the options page takes 0x2800 bytes, and the Segment File screen takes 0x54000 and 0x20000 bytes in `segmentFileInit`. Because `mainMenuRun` resets the whole pool after the menu, none of these buffers outlives the session. The memory map and the pools are described on [Memory](../architecture/memory.md).

The global `gMainMenu` points to the menu block. It is null outside the menu: `sceneReset`, which `systemStateInit` in `src/main/padStatus.c` calls at start-up, sets it to 0, clears the text buffer cursor and the payload sections, and resets the options with `xglMcOptionsReset`.

The layout of the block, `MainMenu`, is fixed at 0x10E0 bytes.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x0000 | `PagedTable *` | `activeRecord` | The list that takes the pad this frame, set with `sceneSetActiveRecord` |
| 0x0004 | `BattleStats` | `savedStats` | A copy of the stats of the character the equipment page previews (0xE8 bytes) |
| 0x00EC | `u16` | `openingTick` | Frames since the menu opened, counted twice per vertical blank, stops at 0xFF |
| 0x00EE | `u8` | `currentPage` | The page shown |
| 0x00EF | `u8` | `previousPage` | The page before it, still drawn while it fades out |
| 0x00F0 | `MainMenuPage[11]` | `pages` | One record per page, 0xB0 bytes each |
| 0x0880 | `PagedTable[2]` | `rosterTable` | The cards of roster 0 and roster 1 as lists |
| 0x08F8 | `PagedTable[2]` | `rosterPickTable` | A second cursor on the same cards, used where two members are picked |
| 0x0970 | `PagedTable` | `inventoryTable` | The item list of the equipment page, keys `(category << 8) \| item` |
| 0x09AC | `SteppedValue` | `inventoryFade` | Alpha of the item list |
| 0x09B0 | `TiFrameSheet` | `inventorySheet` | Frame of the item list |
| 0x09D0 | `s16` | `inventoryBuiltKind` | The list kind plus 1 of the last build of the item list |
| 0x09D2 | `s16` | `applicableEntryCount` | How many roster members the item under the cursor applies to |
| 0x09D4 | `MainMenuPageDraw[11]` | `pageDraw` | The draw function of each page, null for page 10 |
| 0x0A00 | `MainMenuPageUpdate` | `pageUpdate` | The update function of the current page |
| 0x0A04 | `MainMenuMessageDraw` | `messageDraw` | The message window shown over the pages, null when none |
| 0x0A08 | `u8` | `requestedMode` | The roster the menu opened on (start option 0x1) |
| 0x0A09 | `u8` | `swapTargets` | The roster shown on the right |
| 0x0A0A | `SteppedValue` | `primaryStep` | Alpha of the roster 0 cards |
| 0x0A0E | `SteppedValue` | `secondaryStep` | Alpha of the roster 1 cards |
| 0x0A12 | `SteppedValue` | `colorScaleStep` | Brightness of the cards (0x80 full, 0x40 dimmed) |
| 0x0A16 | 10 bytes | none | Not used by the menu code |
| 0x0A20 | `ShardFieldBlock` | `backgroundBlock` | The state of the moving background (0x340 bytes) |
| 0x0D60 | `CameraActor` | `cameraActor` | The view of the skill board (0x60 bytes) |
| 0x0DC0 | `ChoicePrompt` | `prompt` | The Yes/No prompt of the return entry |
| 0x0DCC | `u8[0x200]` | `collectedIds` | The id list that the item, ether and equipment pages collect before they build a list |
| 0x0FCC | `char[0x100]` | `sheetText` | The formatted help text of the equipment page |
| 0x10CC | `u16` | `autoplayTick` | Frames of the autoplay run |
| 0x10CE | `u16` | `controlBits` | The control bits of the menu (see [Control bits](#control-bits)) |
| 0x10D0 | `u8` | `itemPageOpened` | Set the first time the item list is entered from step 1 |
| 0x10D1 | `u8` | `etherCursor` | The cursor the ether list returns to |
| 0x10D2 | `u8[2]` | `equipCursor` | By roster, the cursor the equipment list returns to |
| 0x10D4 | `u8[2]` | `page5Cursor` | By roster, the list kind the status page returns to |
| 0x10D6 | `u8` | `pendingMode` | Cleared by most page steps, set by the party page in one case |
| 0x10D7 | `u8` | `activeMode` | The roster the current page works on |
| 0x10D8 | `u8` | `gatedMainEntry` | The position of the skill board entry in the main list |
| 0x10D9 | `u8` | `equipPairOpen` | Result of `equipPairSlotOpen` stored by `equipPairSlotOpenStore` |
| 0x10DA | `u8` | `startPending` | Nonzero ends the loop: 1 for a normal close, 2 for a reset or the return prompt |
| 0x10DB | 5 bytes | none | Padding to 0x10E0 |

The eleven page records sit at fixed offsets, which makes a page easy to find in memory:

```
0x00F0  page 0   main list           0x0510  page 6   party order
0x01A0  page 1   items               0x05C0  page 7   Segment File
0x0250  page 2   ethers              0x0670  page 8   Database
0x0300  page 3   skill board         0x0720  page 9   options
0x03B0  page 4   equipment           0x07D0  page 10  return prompt
0x0460  page 5   status lists        0x0880  end of the pages
```

### The page record

Each page has the same record, `MainMenuPage`, 0xB0 bytes. A page shows at most two lists: a short one (`table`) and a long one (`detailTable`) with a frame sheet around it. Each list has its own fade, and the page has a third fade (`alpha`) that most pages use for a panel or a text box.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `PagedTable` | `table` | The short list of the page |
| 0x3C | `SteppedValue` | `tableFade` | Alpha of `table`, 0 to 0x80 |
| 0x40 | `u8` | `tableMode` | 0 when `table` is not animated, otherwise the form the draw function uses |
| 0x44 | `PagedTable` | `detailTable` | The long list |
| 0x80 | `SteppedValue` | `detailFade` | Alpha of `detailTable` and its sheet |
| 0x84 | `u8` | `detailMode` | 0 when the long list is hidden, 1 to 3 pick the form that is drawn |
| 0x88 | `TiFrameSheet` | `sheet` | The frame of the long list |
| 0xA8 | bits 0 to 3 | `step` | The step of the page's state machine |
| 0xA8 | bits 4 to 7 | `previousStep` | The step before it, used to go back after a message |
| 0xA8 | bits 8 to 11 | `selectedEntry` | A remembered entry (the equipment slot, the status list kind) |
| 0xA8 | bit 12 | `roster` | The roster the page works on |
| 0xA8 | bits 13 to 15 | `choice` | A small choice (the equipment category, the status window, the tutorial message) |
| 0xAA | `s16` | `drawAlpha` | 0 to 0x80, rises while the page is current and falls when it is not |
| 0xAC | `SteppedValue` | `alpha` | The third fade of the page |

A `SteppedValue` is a level that `stepValueTowardTarget` moves toward a target each frame. `setSteppedValue(v, level, target)` sets both, `setSteppedTarget(v, target)` only the target. The menu uses it for every fade.

## Pages

The menu has eleven pages, `MAIN_MENU_PAGE_COUNT`. The main list stores the values 0 to 9 as its entries, and entry `n` opens page `n + 1`. Pages 7 and 8 start a separate screen and have no list of their own. Page 10 is not a real page: it opens a Yes/No prompt over the main list.

| Page | Constant | Main list entry | What it is |
| --- | --- | --- | --- |
| 0 | `MAIN_MENU_PAGE_MAIN` | none | The main list with the money, the play time and the guests |
| 1 | `MAIN_MENU_PAGE_ITEM` | 0 | Items used on the party, and the key item list |
| 2 | `MAIN_MENU_PAGE_ETHER` | 1 | Ethers cast outside battle |
| 3 | `MAIN_MENU_PAGE_SKILL_BOARD` | 2 | The skill board in a 3D view |
| 4 | `MAIN_MENU_PAGE_EQUIP` | 3 | Equipment of characters and E.S. |
| 5 | `MAIN_MENU_PAGE_STATUS` | 4 | Lists of what a member has: equipment, ethers, tech attacks, skills, special attacks, unit skills |
| 6 | `MAIN_MENU_PAGE_ROSTER_ORDER` | 5 | Party order and the leader |
| 7 | `MAIN_MENU_PAGE_SEGMENT_FILE` | 6 | The Segment File screen |
| 8 | `MAIN_MENU_PAGE_DATABASE` | 7 | The Database screen |
| 9 | `MAIN_MENU_PAGE_OPTIONS` | 8 | The options |
| 10 | `MAIN_MENU_PAGE_PROMPT` | 9 | The prompt that leaves a temporary scene |

The names of the pages in the game come from the message table, so the source has no text for them. The entries are read with `messageTextGet(entry + 0x32)` for the page tab label and `messageTextGet(entry + 0xC8)` for the help text of each entry. The names Segment File and Database come from the screens these pages start.

Every page except 10 has an update function and a draw function. The update functions have the type `MainMenuPageUpdate(status, statusBits)`, where `status` is the result of the active list this frame. The draw functions have the type `MainMenuPageDraw(rawAlpha)` and receive the page's `drawAlpha`.

| Page | Update | Steps | Draw |
| --- | --- | --- | --- |
| 0 | `mainPageUpdate` | none | `mainPageDraw` |
| 1 | `itemPageUpdate` | `itemPageSetStep` | `itemPageDraw` |
| 2 | `etherPageUpdate` | `etherPageSetStep` | `etherPageDraw` |
| 3 | `skillBoardPageUpdate` | `skillBoardPageSetStep` | `skillBoardPageDraw` |
| 4 | `equipPageUpdate` | `func_00228E18` | `equipPageDraw` |
| 5 | `statusPageUpdate` | `statusPageSetStep` | `statusPageDraw` |
| 6 | `rosterOrderPageUpdate` | `rosterOrderPageSetStep` | `rosterOrderPageDraw` |
| 7 | `segmentFilePageUpdate` | none | `segmentFilePageDraw` |
| 8 | `databasePageUpdate` | none | `databasePageDraw` |
| 9 | `optionsPageUpdate` | none | `optionsPageDraw` |
| 10 | none | none | none |

The state diagram shows how the pages connect. Every page returns to page 0 when the player cancels at its first step. TRIANGLE closes the whole menu from any page that does not block it.

```mermaid
stateDiagram-v2
    [*] --> Main
    Main --> Items: entry 0
    Main --> Ethers: entry 1
    Main --> SkillBoard: entry 2
    Main --> Equipment: entry 3
    Main --> Status: entry 4
    Main --> Party: entry 5
    Main --> SegmentFile: entry 6
    Main --> Database: entry 7
    Main --> Options: entry 8
    Main --> ReturnPrompt: entry 9
    Items --> Main: cancel
    Ethers --> Main: cancel
    SkillBoard --> Main: cancel
    Equipment --> Main: cancel
    Status --> Main: cancel
    Party --> Main: cancel
    Options --> Main: cancel
    SegmentFile --> Main: screen ends
    Database --> Main: screen ends
    ReturnPrompt --> Main: No
    ReturnPrompt --> [*]: Yes
    Main --> [*]: TRIANGLE or CROSS
```

## Control bits

`controlBits` (offset 0x10CE) holds the menu-wide switches: the bits control the pad, the roster cards and the exit.

| Bit | Constant | Meaning |
| --- | --- | --- |
| 0x1 | `MAIN_MENU_CONTROL_ROSTER_KEYS` | L1 and R1 move the cursor of the roster shown. Mirrored from bit 0x8 of the key guide request |
| 0x2 | `MAIN_MENU_CONTROL_MAIN_KEYS` | L2 and R2 step the main list and switch the page. Mirrored from bit 0x10 of the key guide request |
| 0x4 | `MAIN_MENU_CONTROL_NO_EXIT` | TRIANGLE does not close the menu (set while the Segment File, the Database or the skill board tutorial runs) |
| 0x8 | `MAIN_MENU_CONTROL_ROSTER_MARKS` | The cards are drawn in target mode with corner marks. Set by the item and ether pages while a target is picked |
| 0x10 | `MAIN_MENU_CONTROL_ROSTER_MOVED` | Cleared at the start of each frame and set when L1 or R1 moved the roster cursor |
| 0x20 | `MAIN_MENU_CONTROL_ROSTER_LOCKED` | The roster ids 8 to 12 are disabled and skipped by the cursor |
| 0x40 | `MAIN_MENU_CONTROL_PROMPT_OPEN` | The return prompt is open |
| 0x80 | none | The cards show experience instead of HP and EP |
| 0x100 | `MAIN_MENU_CONTROL_AUTOPLAY` | The autoplay run is active |
| 0x200 | `MAIN_MENU_CONTROL_SYNOPSIS` | L2 or R2 on the main page opens the synopsis |
| 0x400 | `MAIN_MENU_CONTROL_ROSTER_ORDER_RETURN` | The party page starts at its roster choice and cancel returns there. No code sets this bit |

Bit 0x80 has no constant in the header. The main page toggles it with SQUARE, the item page sets it for items that give experience, and the skill board page sets it while the board is shown. `mainMenuDraw` turns it into flag 0x4 of `rosterCardsDraw`, which draws the experience points and the points to the next level on each character card. It is the experience view of the cards.

Bit 0x400 is tested by `mainMenuSetPage`, `rosterOrderPageUpdate` and `rosterOrderPageSetStep`, but nothing in the code sets it. The party page therefore always starts at step 2, and its step 1, a two-entry list that picks the roster, is never reached.

## One frame of the menu

`mainMenuScreenUpdate` runs once per frame before the frame is drawn. It reads the pad through `menuPadStatusGet()->pressed` and passes the pad to the active list and the current page. The order of its work matters, because a page that changes the active list or the page in its update sees the new state only in the next frame.

1. It clears `MAIN_MENU_CONTROL_ROSTER_MOVED`.
2. When `MAIN_MENU_CONTROL_ROSTER_KEYS` is set, L1 moves the cursor of `rosterTable[swapTargets]` back one card and R1 forward one card, each with sound 1 and the bit `MAIN_MENU_CONTROL_ROSTER_MOVED`. When the roster entries are locked and the roster shown is roster 0, `sceneRosterCursorSkipReserved` keeps moving the cursor in the same direction until it is off the ids 8 to 12.
3. When `MAIN_MENU_CONTROL_MAIN_KEYS` is set, L2 and R2 step the cursor of the main list back or forward with `pagedTableStepCursorUnmasked`, skipping entries with the keys `PAGED_TABLE_KEY_DISABLED` (0x100) or `PAGED_TABLE_KEY_FIXED_FRAME` (0x8000). The second mask skips the return entry, whose key is 0x8005. The page of the new entry is opened with `func_00227450(entry + 1)` and sound 6. This is how the player flips between the pages without going back to the main list.
4. The skill board entry is enabled when `skillBgIsReady()` reports the board model loaded and either the font debug print flag (`FONT_STATE_DEBUG_PRINT`) or bit 0x2 of `gBattleRosterTable.unlockFlags` is set. The test runs every frame, so the entry becomes available as soon as the model arrives.
5. When there is an active list, `pagedTableUpdate(activeRecord, &status)` moves its cursor and fills `status`: the entry plus 1 when CIRCLE chose an entry, a negative value when CROSS cancelled, 0 otherwise. Its return value is passed on as `statusBits`.
6. The current page's update runs with `pageUpdate(status, statusBits)`.
7. The four roster lists animate their cursor glow with `pagedTableAnimateSlots`.
8. Unless `MAIN_MENU_CONTROL_NO_EXIT` is set, TRIANGLE closes the menu: sound 7 and `startPending = 1`.
9. The autoplay run advances (see [Autoplay](#autoplay)).
10. `keyGuideUpdate()` runs the key guide, and the three card fades (`primaryStep`, `secondaryStep`, `colorScaleStep`) step toward their targets.
11. `openingTick` grows by `gVsyncsPerFrame << 1` until it reaches 0xFF. When it equals 0x50 the pad repeat becomes `xglPadSetRepeat(0, 0xF000, 10, 3)`, the normal quick repeat of the lists. From 0x62 on `skillBgClearEmpty()` is called, an empty function.
12. From an opening tick of 0x41 on, `helpLineUpdate()` moves the help text sheet.

The opening tick drives the staged opening of the screen. Because the menu runs at one vertical blank per frame, the tick grows by 2 each frame, so 0xFF is reached after about 128 frames. The thresholds are compared with the tick, not with a frame count.

| Tick | What happens |
| --- | --- |
| 0 to 0x0F | The background fades in (alpha `tick * 8`) |
| 9 | The main list starts to draw, one row more each tick |
| 0x15 to 0x23 | The money, play time and guest boxes fade in |
| 0x15 to 0x23 | The page tabs fade in |
| 0x31 to 0x3F | The help text sheet fades in |
| 0x41 | The help text sheet starts to move |
| 0x50 | The quick pad repeat starts |
| 0x51 to 0x5F | The key guide and the help line fade in |

The flowchart follows one frame of `mainMenuScreenUpdate`.

```mermaid
flowchart TD
    A["Clear ROSTER_MOVED"] --> B{"ROSTER_KEYS?"}
    B -- yes --> C["L1 / R1 move the roster cursor<br/>skip ids 8 to 12 when locked"]
    B -- no --> D
    C --> D{"MAIN_KEYS?"}
    D -- yes --> E["L2 / R2 step the main list<br/>func_00227450(entry + 1)"]
    D -- no --> F
    E --> F["Enable the skill board entry<br/>when the board model is loaded"]
    F --> G["pagedTableUpdate(activeRecord)<br/>gives status"]
    G --> H["pageUpdate(status, statusBits)"]
    H --> I["Animate the four roster lists"]
    I --> J{"NO_EXIT clear and<br/>TRIANGLE pressed?"}
    J -- yes --> K["startPending = 1"]
    J -- no --> L
    K --> L["Autoplay tick"]
    L --> M["keyGuideUpdate, card fades"]
    M --> N["openingTick += 2<br/>pad repeat at 0x50"]
    N --> O["helpLineUpdate from 0x41"]
```

## Drawing a frame

`mainMenuDraw` is the completion callback of the frame. It runs after the frame's other work and draws the whole menu with the font queue of the xgl library ([xgl](../libraries/xgl.md), [Fonts and text](../libraries/fonts-and-text.md)). It draws in this order.

1. The opening alpha is `openingTick * 8` below 0x10 and 0x80 after. It sets the digit step of the font to 0xA and calls `skillBoardFadeUpdate` on the skill board view, which steps its first value and sets the background colour from it (red and green `level * 0x17 >> 6`, blue `level * 0x13 >> 6`).
2. The background. When the skill board view is up (its first stepped value is above 0), it draws the board model through `skillBoardDrawModel` (which calls `skillBgDraw`), the moving background at the remaining alpha `0x80 - level`, and then the board grid with `skillBoardDrawPasses`. Otherwise it draws only the moving background with `shardFieldUpdate` at the opening alpha.
3. The pages that are neither current nor previous but still have a `drawAlpha` above 0. Each page's `drawAlpha` then moves by `gVsyncsPerFrame << 4`, up for the current page and down for the others, clamped to 0..0x80. A page therefore fades in or out over eight frames.
4. The previous page, then the current page, each with its own `drawAlpha`. The current page is drawn last and lies on top.
5. The roster cards with the brightness `colorScaleStep`. Roster 0 is drawn when `primaryStep` is above 0 with `rosterCardsDraw(0xEF, flags, &rosterTable[0], &rosterPickTable[0])`. Its flags are 2 in target mode (`MAIN_MENU_CONTROL_ROSTER_MARKS`) and get 4 with the experience view (bit 0x80). Roster 1 is drawn when `secondaryStep` is above 0 with flags 3 in target mode and 1 otherwise.
6. On page 0, the Yes/No prompt with `choicePromptDraw(&prompt, 0, 0xAE)`. The prompt draws only while it is open.
7. From tick 0x15, the page tabs at cell (0x1DB, 0xB). Their count is the number of filled main list entries, less one during a temporary scene so that the return entry has no tab. On page 0 no tab is lit and there is no label. On other pages the tab of the main list cursor is lit and the label is the page name, `messageTextGet(entry + 0x32)`.
8. From tick 0x31, the help text sheet with `helpLineDrawRow(0x19F)`.
9. From tick 0x51, the key guide with `keyGuideDrawAt(0x18E - helpLineGetOffset())` and the help line with `helpBarTextFlush()`. The key guide sits above the help text sheet, whose height can change.
10. The message window, when `messageDraw` is set.

Steps 7 to 9 fade in over 16 ticks each (`(tick - start) << 3`).

```mermaid
flowchart TD
    A["Opening alpha"] --> B{"Skill board view up?"}
    B -- yes --> C["Board model<br/>background at 0x80 - level<br/>board grid passes"]
    B -- no --> D["Moving background<br/>shardFieldUpdate"]
    C --> E["Fading pages"]
    D --> E
    E --> F["Previous page"]
    F --> G["Current page"]
    G --> H["Roster 0 cards<br/>Roster 1 cards"]
    H --> I["Yes/No prompt on page 0"]
    I --> J["Page tabs from tick 0x15"]
    J --> K["Help text sheet from 0x31"]
    K --> L["Key guide and help line from 0x51"]
    L --> M["Message window"]
```

### The moving background

The background of the menu is a field of slowly turning shapes with a block of random letters, drawn by `shardFieldUpdate` in `src/main/shardField.c`. Its state is the 0x340-byte block at `backgroundBlock` (offset 0xA20), which `mainMenuScreenOpen` initialises with `shardFieldInit`. The initialisation sets loop flag 0x400, loads the payload sections that hold the background model, aims studio camera 0 at the origin from a distance of 30 with a field of view of 0.698 radians (40 degrees), clears the background colour and fills the 512-byte text with random lower case letters, spaces and up to 16 line breaks. Four shards get random start times (1 to 64, 80 to 143, 160 to 223, 240 to 303 frames).

Each frame `shardFieldUpdate` moves five spring values toward random targets (two rotations, a vertical scroll, a horizontal offset and a distance), draws the background model four times one above the other so that the scroll wraps, prints the random text and moves the four shards through their states: waiting, flying in, holding and flying out. At the end of the session `shardFieldRelease` clears loop flag 0x400 and the payload sections again.

### The skill board view

The skill board is a 3D board seen through studio camera 1. Its state is `cameraActor` (offset 0xD60), a `CameraActor` of 0x60 bytes, the view of the skill board.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `CameraVector` | `position` | The camera position copied from studio camera 1 |
| 0x10 | `CameraVector` | `previousPosition` | The previous position, for the spring |
| 0x20 | `CameraVector` | `rotation` | The camera rotation |
| 0x30 | `CameraVector` | `previousRotation` | The previous rotation |
| 0x40 | `s32` | `character` | The character whose board is shown |
| 0x44 | `s32` | `page` | The board page under the cursor, 0 to 3 |
| 0x48 | `s32` | `row` | The row under the cursor, 0 to 7 |
| 0x4C | `s32` | `nodeListHidden` | Nonzero hides the node list over the board |
| 0x50 | `s32` | `cursorLit` | Nonzero draws the cell under the cursor in the selected colour |
| 0x54 | `SteppedValue[2]` | `steppedValues` | The fade of the board (0 to 0x80) and the zoom of the last row animation (0 to 0x1000) |

`skillBoardCameraAttach(actor, character, page, row)` resets the two values (the first to 0, the second to 0x1000), stores the character, page and row, and falls back to page 0 row 0 when `skillBoardRowVisible` rejects them. It puts studio camera 1 in mode 4, places it at the cell position of (page, row) with z 16 and a field of view of 0.698 radians, and copies its pose into the actor. `skillBoardFadeIn` sets the target of the fade to 0x80 and `skillBoardFadeOut` sets it to 0 and switches camera 1 off.

`skillBoardCellPosition(position, page, row)` gives the 3D position of a cell: x is `row * 4`, y comes from `gSkillBoardPageY[page & 3]` (2, -2, 6, -6) and is moved by `gSkillBoardRowOffset[row]` for pages 2 and 3, and row 0 sits 2 units lower. The board is a column of four pages, each a line of eight cells.

`skillBoardDrawPasses` draws the board in two passes. Before them it moves the camera once toward the cell under the cursor (`skillBoardAnchorUpdate`, a spring with factor 0.03). In each pass `skillBoardCellsRender` renders the cells into an offscreen page, and `skillBoardGridDraw` then draws the grid lines (in pass 0 only) and the quads that show that page in perspective (the drawing is followed step by step on [Fonts and text](../libraries/fonts-and-text.md)). Pass 0 covers pages 0 and 1 and pass 1 pages 2 and 3. The cells are drawn by `skillBoardCellDraw` from `src/main/menuStatusWindows.c` (see [Skill board cells](#skill-board-cells)). The lines between rows are bright when the row is available (alpha 160) and dark when it is not (alpha 32).

The board model behind the grid comes from the optional blocks that `skillBgLoadSections` resolves at the start of the menu. `skillBgIsReady()` reports them loaded once their load state reaches 3, and `skillBgDraw` draws the model with a tilt of -0.628 radians and the font alpha as its transparency.

## Entering a page

`mainMenuSetPage(page)` makes a page current. For page 10 it only opens the prompt. For every other page it does the common part first and then the part of the page.

The common part:

1. It clears `MAIN_MENU_CONTROL_PROMPT_OPEN`, removes the applicable marks from the roster cards (`rosterEntriesMarkApplicable(0)`) and clears flag 0x40 of both roster lists.
2. The current page becomes the previous page and the new page becomes current.
3. The page record is reset: step 0, previous step 0, roster `requestedMode & 1`, both modes 0, and all three fades at 0.
4. The card brightness returns to 0x80 and the roster entries are unlocked with `sceneUnlockRosterEntries`.

The part of each page:

| Page | Key guide | Active list | Then |
| --- | --- | --- | --- |
| 0 | 0x27 with synopsis, else 7. SQUARE text msg 0x24 when the menu opened on roster 0 | The main list | `sceneCommitMode`, update `mainPageUpdate`, the roster shown is the one the menu opened on, both card fades at 0x80, no help line |
| 1 | Set by the steps | none | Update `itemPageUpdate`, `itemPageSetStep(1)` |
| 2 | 0x17 | none | Update `etherPageUpdate`, `etherPageSetStep(2)` |
| 3 | 0x17 | none | Update `skillBoardPageUpdate`, roster 0 shown, `skillBoardPageSetStep(2)`, roster entries locked |
| 4 | 0x17 | none | Update `equipPageUpdate`, item list fade reset, `func_00228E18(1)`, roster entries locked |
| 5 | 0x17 | none | Update `statusPageUpdate`, `statusPageSetStep(1)` |
| 6 | Set by the steps | none | Update `rosterOrderPageUpdate`, `rosterOrderPageSetStep(2)` (step 1 when bit 0x400 is set) |
| 7 | unchanged | none | `segmentFileInit`, update `segmentFilePageUpdate`, both card fades to 0, `NO_EXIT`, no help line |
| 8 | unchanged | none | `databaseScreenInit`, help text cleared, update `databasePageUpdate`, both card fades to 0, `NO_EXIT`, no help line |
| 9 | 0x17 | The options list | Update `optionsPageUpdate`, both card fades to 0, cursor to the first option when the cursor reset option is on |

Page 10 sets `MAIN_MENU_CONTROL_PROMPT_OPEN`, starts the prompt with `choicePromptInit(&prompt, messageTextGet(0x310), 1, 0)`, shows msg 0x311 as the help text, sets key guide 7, dims the return entry under the cursor and takes the pad away from the main list. The page numbers do not change, so the main page stays current and its update handles the prompt (see [The return prompt](#the-return-prompt)).

### Switching pages with L2 and R2

`func_00227450(page)` is called only from `mainMenuScreenUpdate`, with the page of the main list entry that L2 or R2 just selected. Its body is not available in C. The header calls it the page switch that leaves the current page for the new one. From its call sites it receives a page number from 1 to 10 and is followed by sound 6, so it does for a running page what `mainMenuSetPage` does from the main list.

### Building the lists

`mainMenuInit(startOptions)` builds every list of the session before the first frame.

1. `inventoryMoneyAdd(0)` clamps the money to 0..99999999. The autoplay option sets bit 0x2 of `unlockFlags`. The background colour is set to black and the page update and active list are cleared.
2. The roster lists. `rosterTable[0]` and `rosterPickTable[0]` get a capacity and page size of 7 and one entry per member of roster 0. `rosterTable[1]` and `rosterPickTable[1]` get 4 and one entry per member of roster 1. `rosterTablePairFlagsSet` gives each roster list flag 1 (`PAGED_TABLE_CURSOR_UNLIT`) and each pick list flags 0x11. The roster cursors are restored from `gSaveGameHeader.menuCursors[1]` and `[2]`.
3. The capacities of the page lists:

| List | Capacity |
| --- | --- |
| Main list | 10 |
| Equipment slots (page 4 `table`) | 6 |
| Equipment candidates (page 4 `detailTable`) | 0x100 |
| Status choice (page 5 `table`) | 3 |
| Status list (page 5 `detailTable`) | 0x80 |
| Party choice (page 6 `table`) | 3 |
| Page 6 `detailTable` | 8 |
| Key items (page 1 `table`) | 0x38 |
| Items (page 1 `detailTable`) | 0xC0 |
| Ethers (page 2 `table`) | 10 |
| Skill board choice (page 3 `table`) | 2 |
| Skill board nodes (page 3 `detailTable`) | 0x40 |
| Options (page 9 `table`) | 8 |
| Inventory list | 0x200 |

4. The main list, with page size 10 (see [The main list](#the-main-list)). Its text box is set with `pagedTableSetTextBox(table, 0, 0xAC, 0x19)`, `altPageSize` gets 0x100 and the cursor is restored from `gSaveGameHeader.menuCursors[0]`.
5. The options list with the six entries 0, 1, 2, 3, 4 and 6, page size 10, text box `(0, 0xC0, 0x16)` and `altPageSize` 0x80.
6. The key item list of page 1. It has page sizes 9 and 0xB0 and holds every item 1 to 0x7F of category 8 that `itemCountGet(8, id)` counts above 0, then disabled entries (key 0x102) up to 0x38 entries. It gets flag 0x4 and the text box `(0, 0x154, 0x16)`.
7. The draw functions of pages 0 to 9. Page 10 keeps a null draw function.
8. `keyGuideReset` resets the key guide, `helpLineReset` the help text sheet and `skillBoardFadeClear` the board fade. The opening tick, both page numbers and `startPending` are set to 0.
9. `requestedMode` and `swapTargets` get start option 0x1. Both card fades target 0x80 through `sceneSetStepTargets(0x80)` and the brightness is set to 0x80.
10. `skillBgLoadSections` resolves the skill board model.
11. When `poolBlockLargestFree()` is above 0x1007FF, `MAIN_MENU_CONTROL_SYNOPSIS` is set. The synopsis viewer needs a free block of more than about 1 MiB, so the synopsis is offered only when the game has that much room.
12. `mainMenuSetPage(0)` opens the main page.
13. With autoplay, `clearStatusBits(0xFFFF, 0xFFFF)` clears the pad state, `MAIN_MENU_CONTROL_AUTOPLAY` is set and the main cursor goes to the skill board entry. With option 0x4 or 0x8 the main cursor goes to the Segment File or Database entry. With option 0x4 the message window `sceneShowMsgPair167` is shown and the main list loses the pad until the window is closed.

## Lists and cursors

Every list of the menu is a `PagedTable` (0x3C bytes), the paged list widget of [Windows, balloons and menu widgets](../libraries/ui-windows.md). A table holds an entry pointer, a 16-bit key, a slot byte and a flag byte per entry, a cursor, the page sizes and a text box. The menu uses the entry pointer as a plain value most of the time: the main list stores page numbers, the item lists store item ids, the inventory list stores `(category << 8) | item` keys, and only a few lists store text pointers.

The key flags the menu sets and tests:

| Flag | Constant | Meaning in the menu |
| --- | --- | --- |
| 0x0007 | `PAGED_TABLE_KEY_KIND_MASK` | The kind the entry was appended with (2 for a value, 1 for text, 5 for a main list entry) |
| 0x0100 | `PAGED_TABLE_KEY_DISABLED` | The entry is greyed. Choosing it plays sound 3 and gives status 0 |
| 0x0200 | `PAGED_TABLE_KEY_RULE` | A gap follows the entry |
| 0x0400 | `PAGED_TABLE_KEY_HIDDEN` | Neither frame nor text is drawn |
| 0x0800 | `PAGED_TABLE_KEY_DIMMED` | Drawn in the disabled colours (the entry whose sub-list is open) |
| 0x8000 | `PAGED_TABLE_KEY_FIXED_FRAME` | The frame ignores the fade. The menu also uses it as a mark: worn items, the special key items and the return entry |

Only one list takes the pad at a time. `sceneSetActiveRecord(table)` stores it in `activeRecord`, gives it table flag 0x8 and resets its wave phase, so its cursor starts to pulse. The previous active list loses flag 0x8. Passing null leaves no list active, which the pages do while a message window or a prompt is shown. Each frame `mainMenuScreenUpdate` calls `pagedTableUpdate` on the active list, and the page update receives its status.

Table flag 0x1 (`PAGED_TABLE_CURSOR_UNLIT`) makes the cursor of a list fade out like the other entries. The pages set it on a list they leave and clear it on the list they enter, so the player sees which list is live.

### The roster lists

The cards on the right are lists too. `rosterTable[0]` has one entry per member of roster 0 (the characters, at most 7) and `rosterTable[1]` one per member of roster 1 (the E.S., at most 4). The pages make them active when the player picks a member. `rosterPickTable[n]` is a second list over the same cards. The party page leaves it on the first member of a swap while the player moves the roster cursor to the second, and the ether page keeps the caster on it while the player picks the target on `rosterTable`. `rosterCardsDraw` draws the frame of both cursors, the pick cursor first.

Two helpers decide which roster is on screen. `sceneSetSwapTargets(shouldSwap)` stores the roster shown in `swapTargets`. When it changes, the fade targets of the two card columns trade places, so one column fades out while the other fades in. `sceneSetStepTargets(target)` gives `target` to the column of the roster shown and 0 to the other. A page that has no use for the cards calls it with 0.

Roster ids 8 to 12 are characters that the roster 0 cursor may not select (`BATTLE_ROSTER0_CURSOR_ENTRY_ID_LIMIT` is 8). Who they are is described on [The party and growth](party-and-growth.md). `sceneLockRosterEntries` disables their entries in `rosterTable[0]` and sets `MAIN_MENU_CONTROL_ROSTER_LOCKED`, and `sceneUnlockRosterEntries` undoes it. While the lock is on, `sceneRosterCursorSkipReserved(stepBackward)` moves the roster 0 cursor past such entries after L1 or R1 and stores the id it stops on as the character of the skill board view. The skill board and the equipment page lock the entries. The character cards of ids 8 to 12 are drawn with a brown fill instead of the dark one.

`rosterEntriesMarkApplicable(table)` marks the roster cards an item applies to. It reads the item key under the cursor of `table` and finds the item's roster from its equipment slot (slots 5 and up belong to the E.S.). It shows that roster, disables the card of every member that cannot equip the item (`itemCharacterCanEquip`), counts the others in `applicableEntryCount` and gives the cards of the members who wear it the `PAGED_TABLE_KEY_FIXED_FRAME` mark, which `rosterCardsDraw` draws as a small sprite beside the card. A null table clears both marks on both rosters. `rosterAnyCanEquip(category, item)` gives 1 when any member of either roster can equip the item. The equipment page uses both.

## Key guide, help line and help text

Three texts help the player at the bottom of the screen.

The key guide is the row of button icons with their labels. The menu builds it with `sceneKeyGuideSetup(setupFlags, buttonText)`, which mirrors bit 0x8 of `setupFlags` into `MAIN_MENU_CONTROL_ROSTER_KEYS` and bit 0x10 into `MAIN_MENU_CONTROL_MAIN_KEYS` and then calls `keyGuideSetStandard` in `src/main/keyGuide.c`. That function clears the guide and adds one entry per bit.

| Bit | Button | Text |
| --- | --- | --- |
| 0x1 | TRIANGLE | msg 0x20 |
| `buttonText` given | SQUARE | `buttonText` |
| 0x2 | CROSS | msg 0x1F |
| 0x4 | CIRCLE | msg 0x1E |
| 0x8 | R1 and L1 | msg 0x22 |
| 0x10 | R2 and L2 | msg 0x23 |
| 0x20 | R2 and L2 | msg 0x2C |

The values the menu passes are 7 (TRIANGLE, CROSS, CIRCLE), 0x17 (the same plus the page switch on L2 and R2), 0x1F (plus the roster cursor on L1 and R1), 0x13 (TRIANGLE, CROSS and the page switch) and 0x27 (the main page with the synopsis on L2 and R2). The guide fades between its old and new entries and scrolls when it is too wide. `keyGuideReset` clears it at the start of the session.

The help line is one line of text drawn with `helpBarTextFlush` near the key guide. `helpBarTextSet(text)` stores it in `gHelpBarText`. Each page sets its own line when it enters a step, and page 0 clears it.

The help text sheet is the larger box at the bottom (`src/main/sheetFrame.c`). `helpLineSetText(text)` shows a text in it, `helpLineUpdate` moves it and `helpLineDrawRow(0x19F)` draws it. The main page shows the help of the main list entry under the cursor (`messageTextGet(entry + 0xC8)`) and every page shows the help of its current step. The equipment page formats its own text into `sheetText` with `sheetShowFormattedMessage(sheetText, messageOffset)`. The sheet's height moves the key guide up through `helpLineGetOffset`.

### Menu texts

The menu has no text of its own. Every label, help line and message comes from `messageTextGet(index)` in `src/main/systemMessageTable.c`. It reads a table loaded into `gSystemMessageTable` (16384 bytes, defined in `src/main/playerSpawner.c`): word 0 is the count of texts and word `i + 1` the offset of text `i`. When no table is loaded or the index is out of range it returns an empty string. The table is the resource with key 0x09000004, loaded at start-up in `src/ov01/logo.c` and again by `xglMcLanguageCycle` when the language changes. The messages are written below as "msg" with their index. Their text is in the game data and not in the code, so the page gives the index and what the code does with it.

## Message windows, the prompt and sounds

A message window is a centred window with a title and a body drawn over the whole menu. `sceneShowMessagePair(bodyText, titleText)` draws a dark full-screen sprite (colour 0x40000000) and then `centeredTextWindowDraw(0x100, 0xA0, titleText, bodyText)`. A page shows a window by storing a function in `messageDraw` and taking the pad from its list. The fixed windows are small functions named after their message:

| Function | Body | Title | Shown by |
| --- | --- | --- | --- |
| `sceneShowMsgPair139` | msg 0x139 | msg 0x5A | The party page when the leader cannot be set |
| `sceneShowMsgPair1D1` | msg 0x1D1 | msg 0x5A | Step 7 of the skill board page |
| `sceneShowMsgPairD7` | msg 0xD7 | msg 0x5A | The shop (`src/main/shopScreen.c`) |
| `sceneShowMsgPairE5` | msg 0xE5 | msg 0xE4 | The shop |
| `sceneShowMsgPairE7` | msg 0xE7 | msg 0xE4 | The shop |
| `sceneShowMsgPairE8` | msg 0xE8 | msg 0xE9 | The shop |
| `sceneShowMsgPair166` | msg 0x166 | msg 0xE4 | The item page after a special key item is used |
| `sceneShowMsgPair167` | msg 0x167 | msg 0xE4 | The main page when the menu opens with option 0x4 |

The skill board and the equipment page also draw their own windows with `multiLineTextWindowDraw` or `centeredTextWindowDraw`.

The Yes/No prompt is the `ChoicePrompt` record `prompt` at offset 0xDC0 (0xC bytes). `choicePromptInit`, `choicePromptUpdate` and `choicePromptDraw` run it. Only the return entry uses it.

The menu plays its sounds with `seVoiceStartDefault(n)`. The numbers are consistent across the pages:

| Sound | When |
| --- | --- |
| 1 | The roster cursor moved with L1 or R1 |
| 2 | A choice was accepted |
| 3 | A choice was refused |
| 6 | A page switch with L2 or R2, the experience view toggled |
| 7 | The menu closes |
| 8 | A cancel, a message window closed |
| 0xB | The menu opens |
| 0x1E | A skill board node was learned, a special key item was used |

## The main page

Page 0 shows the main list on the left, the roster cards on the right and three boxes under the list. Its update is `mainPageUpdate` and its draw `mainPageDraw`.

### The main list

The main list holds up to ten entries. `mainMenuInit` appends them in a fixed order, and some are left out or disabled by the state of the game. The value of an entry is the page number minus one. The key of most entries is 5, the kind of a main list entry.

| Value | Page | Key | Present | Disabled |
| --- | --- | --- | --- | --- |
| 0 | 1, items | 5 | Always | Never |
| 1 | 2, ethers | 5 | Always | When the menu opened on the E.S. |
| 2 | 3, skill board | 0x105 | Always | Until the board model is loaded and `unlockFlags` bit 0x2 (or the debug print flag) is set |
| 3 | 4, equipment | 5 | Always | Never |
| 4 | 5, status lists | 5 | Always | Never |
| 5 | 6, party order | 5 | Always | When the opened roster has fewer than 2 members, or with start option 0x8 |
| 6 | 7, Segment File | 5 | Only when `unlockFlags` bit 0x1 is set (native `EnSeg`) | Never |
| 7 | 8, Database | 5 | Always | Never |
| 8 | 9, options | 5 | Always | Never |
| 9 | 10, return | 0x8005 | Only during a temporary scene (`LOOP_FLAG_SCENE_RETURN`) | Never |

The key 0x105 of the skill board entry is the kind 5 plus `PAGED_TABLE_KEY_DISABLED`, so the entry starts disabled and `mainMenuScreenUpdate` enables it each frame once the conditions hold. Its position in the list is kept in `gatedMainEntry`. Bit 0x2 of `unlockFlags` is set in the code only by the autoplay start option, so in a normal game it must come from the saved roster table. Where the game first sets it is not visible in the menu code.

The return entry has the key 0x8005, kind 5 plus `PAGED_TABLE_KEY_FIXED_FRAME`. L2 and R2 skip it, and the page tabs leave it out.

### Input on the main page

`mainPageUpdate` works in one of three modes.

1. A message window is shown (`messageDraw` is set). The list only animates. CIRCLE or CROSS closes the window with sound 8 and gives the pad back to the main list.
2. The return prompt is open (`MAIN_MENU_CONTROL_PROMPT_OPEN`). `choicePromptUpdate(&prompt, 1)` runs the prompt. When it reports an answer, the first answer (state 0) ends the menu with `startPending = 2`, sets bit 0x2 of `gMainMenuExitActions` and plays sound 7. The other answer clears the `DIMMED` mark of the return entry, reopens page 0 and plays sound 8.
3. Otherwise the help text sheet shows `messageTextGet(entry + 0xC8)` for the entry under the cursor. A chosen entry clears the experience view and opens page `entry + 1` with `mainMenuSetPage`. CROSS alone closes the menu with sound 7 and `startPending = 1`. SQUARE toggles the experience view (bit 0x80) with sound 6, but only when the menu opened on roster 0. With `MAIN_MENU_CONTROL_SYNOPSIS`, L2 or R2 opens the synopsis when no disc read is pending (`xglCdGetServicePending`): the save screen status word `gSavedStoryProgress[0]` gets `storyProgressGet()` and `synopsisViewer(0)` runs until the player closes it. At the end `choicePromptUpdate(&prompt, 0)` keeps the closed prompt animating.

The synopsis viewer in `src/main/game_movie.c` shows the story summary. Called with null, it allocates its own table with `poolBlockAlloc` and plays sound 4. `synopsisLoad` fills the table and returns the row to show, and the viewer draws the title, the text and its label over a picture each frame with its own `xglSleep` loop. The row follows the story position: `synopsisLoad` reads the progress word from `savedState.storyProgress` of the save image, which the menu has just set to `storyProgressGet()`, and searches the threshold table `gSynopsisStepTable` for the first row whose threshold is above it. The soft reset or CIRCLE or CROSS ends it. Because the viewer runs its own loop, the menu stands still while the synopsis is open. Its table needs a large free block, which is why the menu offers it only when `poolBlockLargestFree()` is above 0x1007FF.

### Drawing the main page

`mainPageDraw(rawAlpha)` draws in the staged order of the opening.

1. From an opening tick of 9, the main list with `pagedTableDrawPage(&table, 0x10, 0x2F, openingTick - 8)`. The last argument is the reveal count, so the rows appear one after the other from the cursor outward.
2. From tick 0x15 the boxes fade in until tick 0x24.
3. The guest box at cell (0x11, 0x120) with `rectDrawCaptionPairBox`, only when `gBattleRosterTable.firstGuestEntryId` or `secondGuestEntryId` is set and no temporary scene is running. The script native `ptSetGuest` sets these two ids. The box has the caption msg 0x5B and the portrait glyph of each guest (`portraitDrawPairHalf`), one centred when there is only one guest.
4. The money at (0x11, 0x14A) with `labelledValueBoxDraw(…, itemCountGet(0xA, 0))`. Item 0 of category 10 is the money. The number is drawn right-aligned and msg 0x5C follows it as its unit.
5. The play time at (0x11, 0x167) with `playTimeBoxDraw`. The time is the console clock (`xglClockReadBcd`, `xglClockDayTime2UInt`) less `gSaveGameHeader.startTime`, the clock value of the new game. The box shows hours, minutes and seconds and stops at 999:59:59.

The play time is therefore not counted by a timer. It is the distance between the console clock now and a start time. `xglClockShiftStartTime` in `src/main/optionsSceneReturn.c` moves `startTime` forward by the time since its last clock sample. `xglClockSampleDayTime` takes that sample. The movie player, the event viewer and the game loop take a sample before a stretch of time that should not count and shift the start time after it. The menu does neither, so time spent in the menu counts as play time.

## The item page

Page 1 uses the items of category 0 on the party and shows the key items of category 8 on a second list. Its functions are `itemPageListBuild`, `itemPageUpdate`, `itemPageSetStep` and `itemPageDraw`. The rules of each item (what it heals, which stat it raises) are on [The party and growth](party-and-growth.md).

### The item list

`itemPageListBuild` fills `pages[1].detailTable`. `inventoryHeldItemsCollect(collectedIds, 0)` writes the ids of every held item of category 0 into `collectedIds` and returns their count. Each item's `consumable.readyFlags` byte decides where it is listed and whether it is greyed.

| Bit of `readyFlags` | Meaning in the list |
| --- | --- |
| 0x01 | The item can be used from the menu. Without it the item is greyed |
| 0x04 | The item is greyed |
| 0x08 | The item works on characters. It is usable while roster 0 has members |
| 0x10 | The item works on E.S. It is usable while roster 1 has members |

When the menu opened on the E.S., the E.S. items that can be used (0x10 and 0x1) come first and are taken out of the id list. Every other item follows, greyed unless one of its rosters has members, it has bit 0x1 and it lacks bit 0x4.

Three items get special treatment: ids 0x39, 0x3A and 0x3B. While `gBattleRosterTable.unlockFlags` lacks bit 0x4, 0x8 or 0x10 respectively, the item is never greyed and gets the `PAGED_TABLE_KEY_FIXED_FRAME` mark. Using one sets its bit, and those bits open rows 1 and 2, 3 and 4, and 5 and 6 of the upper skill board pages (see [Board layout](#board-layout)). These three items therefore unlock parts of the skill board.

The list gets the text box `(0, 0xA0, 0x19)` and table flags 0x44. An empty list gets `altPageSize` 0x80, which the update reads as "nothing to choose".

### Steps of the item page

| Step | Active list | Help text | What happens |
| --- | --- | --- | --- |
| 1, 2, 3, 7, 9, 10, 11 | none | none | Redirect to step 4 (and the key item cursor goes to 0 when `gCursorMemoryOff[0]` is set) |
| 4 | The item list | msg 0x162 | Pick an item. The cards follow the item |
| 5 | The roster list | msg 0x164 | Pick the member an item is used on |
| 6 | The roster list | msg 0x164 | Confirm an item that works on the whole party |
| 8 | The key item list | msg 0x161 | Browse the key items |
| 12 | none | none | The message window `sceneShowMsgPair166` after a special item |

The help line is msg 0x15E for steps below 8 and msg 0x15F from step 8 on.

Step 4 is the heart of the page. The key guide is 0x17 with the SQUARE text msg 0x2A. The cards dim to brightness 0x40 and both rosters lose their target flags. The first time the list is entered from step 1 in a session, or always when `gCursorMemoryOff[0]` is set, the page sizes become (10, 0x30), which also puts the cursor back at the top. The list is rebuilt, faded in and made active. Its frame sheet has one column of ten rows at cell (0x10, 0x2F), the name cell 0x9E0 wide and the count cell 0x2A0 wide, the title msg 0x54 and the message msg 0x53.

While the cursor is in the list, the page follows the item under it:

- The roster shown becomes roster 1 when the item works only on E.S. (`readyFlags & 0x18` is 0x10) and roster 1 has members, and roster 0 otherwise.
- An item with `ITEM_RESTORES_EXPERIENCE` in its class flags turns on the experience view of the cards.
- An item with `ITEM_RESTORES_STATS` selects the stat the cards show in place of EP with `statusCardShownStatSet`. The first raised stat of its action mask wins.

| Action mask bit | Constant | Shown stat |
| --- | --- | --- |
| 0x0010 | `ITEM_RAISES_PHYS_ATTACK` | 1 |
| 0x0020 | `ITEM_RAISES_PHYS_DEFENCE` | 2 |
| 0x0040 | `ITEM_RAISES_HIT_RATE` | 3 |
| 0x0080 | `ITEM_RAISES_EVADE_RATE` | 4 |
| 0x0100 | `ITEM_RAISES_MAG_ATTACK` | 5 |
| 0x0200 | `ITEM_RAISES_MAG_DEFENCE` | 6 |
| 0x0400 | `ITEM_RAISES_ROLL_BIAS` | 7 |
| 0x0800 | `ITEM_RAISES_CRIT_RATE` | 8 |
| 0x4000 | `ITEM_RAISES_GAUGE` | 9 |

Choosing an item depends on its mark. An item with the `PAGED_TABLE_KEY_FIXED_FRAME` mark is used at once: sound 0x1E, one is taken from the inventory with `inventoryCountAdd(0, id, -1)`, the matching unlock bit is set, the entry turns from marked to disabled, and step 12 shows the message window. Any other item plays sound 2 and goes to step 6 when its flags have `ITEM_TARGETS_PARTY` and to step 5 otherwise. CROSS clears the experience view and target mode, resets the shown stat and returns to page 0. CIRCLE on an empty list plays sound 3. SQUARE opens the key item list (step 8) with sound 6.

In steps 5 and 6 the roster list of the page's roster takes the pad, with table flag 0x40 and target mode on the cards. Step 6 also sets table flag 0x20 and `altPageSize` 0x40 on the roster list, which mark every card at once. Choosing a member calls `itemCharacterUse(member, item)`. On success the page plays sound 2 and stays on the target list while the player still holds the item. When the last one is used it returns to step 4. On failure (the member is full or the item does nothing to it) it plays sound 3. CROSS returns to step 4. On every return to step 4 the slot byte of the item is set to 0x80, which makes its row flash.

Step 8 shows the key items. The key guide is 0x13, the cards fade out and the key item list (`pages[1].table`) takes the pad. The list only shows the items: CROSS returns to step 4. The list was built at the start of the session and holds every key item with a count above 0, padded with disabled entries to 0x38.

```mermaid
stateDiagram-v2
    [*] --> ItemList: page opened (step 1 redirects to 4)
    ItemList --> PickMember: item for one member (step 5)
    ItemList --> PickParty: party item (step 6)
    ItemList --> Message: special key item used (step 12)
    ItemList --> KeyItems: SQUARE (step 8)
    ItemList --> [*]: CROSS, back to page 0
    PickMember --> PickMember: used, some left
    PickMember --> ItemList: used up or CROSS
    PickParty --> PickParty: used, some left
    PickParty --> ItemList: used up or CROSS
    Message --> ItemList: CIRCLE or CROSS
    KeyItems --> ItemList: CROSS
```

### Drawing the item page

`itemPageDraw` draws the item list on its frame sheet at the detail fade, with the count beside each name and the help of the item under the cursor below it. In steps 5 to 7 and 12 the list is drawn highlighted, so the player sees which item is being used. Greyed entries blend their colour with black. The key item list is drawn on its own sheet of nine rows at cell (0x56, 0x2F) at the table fade, with `itemTextGet(8, id)` as the names. The disabled padding entries show msg 0x165 in place of a name and have no help text. The help of the key item under the cursor is drawn in a wide box at (0x10, 0x120).

## The ether page

Page 2 casts ethers outside battle. Only characters cast ethers, so the page always works on roster 0, and its main list entry is disabled when the menu opened on the E.S. Its functions are `etherPageListBuild`, `etherPageUpdate`, `etherPageSetStep` and `etherPageDraw`. What an ether does is described on [The party and growth](party-and-growth.md).

`etherPageListBuild` takes the caster from the cursor of `rosterTable[0]` in step 2 and from `rosterPickTable[0]` in the later steps. `characterSlotValuesCollect(caster, collectedIds)` collects the ethers the caster knows. Each becomes an entry of `pages[2].table` and is greyed when the caster's EP is below `battleEtherEntryGet(id)->baseCost`. The list has the text box `(0, 0xA0, 0x19)` and table flag 0x4. An empty list sets `altPageSize` 0x80.

| Step | Active list | Help text | What happens |
| --- | --- | --- | --- |
| 2 | Roster 0 cards | msg 0x190 | Pick the caster. The ether list follows the cursor |
| 4 | The ether list | msg 0x191 | Pick the ether. The cursor returns to `etherCursor` |
| 5 | Roster 0 cards | msg 0x192 | Pick the target |
| 6 | Roster 0 cards, all marked | msg 0x192 | Confirm an ether for the whole party |

The help line is msg 1 on every step.

In step 2 the page sets up the list with page sizes (10, 0x20) and a frame sheet of one column of ten rows with the value in column 3, the title msg 0x54 and the message msg 0x3E. Every frame in which the roster cursor moved rebuilds the list for the new caster. Choosing a caster with at least one ether copies the cursor to `rosterPickTable[0]`, which keeps the caster, and goes to step 4 with sound 2. A caster without ethers plays sound 3. CROSS returns to page 0.

In step 4 the ether list takes the pad and the caster's card keeps its pick cursor. The cursor is restored from `etherCursor` unless `gCursorMemoryOff[0]` is set, and every move stores it again. Choosing an ether goes to step 6 when `battleEtherEntryGet(id)->flags` has `ITEM_TARGETS_PARTY` and to step 5 otherwise. CROSS puts the roster cursor back on the caster and returns to step 2.

In steps 5 and 6 the roster list takes the pad in target mode. Choosing a target calls `etherHealUse(caster, target, ether)`. On success it plays sound 2, and when the caster's EP no longer covers `unitEtherCostGet(caster, ether)` it returns to step 4 with the ether row flashing. Otherwise it stays, so the player can cast the same ether again. On failure it plays sound 3. CROSS returns to step 4.

```mermaid
stateDiagram-v2
    [*] --> Caster: page opened (step 2)
    Caster --> Ethers: caster with ethers (step 4)
    Caster --> [*]: CROSS, back to page 0
    Ethers --> Target: single ether (step 5)
    Ethers --> Party: party ether (step 6)
    Ethers --> Caster: CROSS
    Target --> Target: cast, EP left
    Target --> Ethers: EP too low or CROSS
    Party --> Party: cast, EP left
    Party --> Ethers: EP too low or CROSS
```

`etherPageDraw` draws the ether list on its sheet with the name of each ether (`battleEtherEntryTextGet(id, 0)`) and its EP cost for the caster (`unitEtherCostGet`). Rows whose slot byte is above 0x10 (the flashing row) take a light green, the others grey, and greyed ethers blend with black. From step 5 on every row gets a highlight and the chosen ether a stronger one. The help of the ether under the cursor (`battleEtherEntryTextGet(id, 1)`) is drawn below at the page's third fade.

## The skill board page

Page 3 shows a character's skill board in 3D and lets the player learn its nodes with experience points. The rules of the board (what each node gives, the costs, the unlock flags) are in `src/main/equipSkill.c` and are described on [The party and growth](party-and-growth.md). This section describes the page that shows them. Its functions are `skillBoardPageListBuild`, `skillBoardPageUpdate`, `skillBoardPageSetStep` and `skillBoardPageDraw`.

### Board layout

A board has four pages, and each page is a line of up to eight cells (rows 0 to 7). Every cell except the last holds four nodes (columns 0 to 3). Row 7 is the last cell of a page and holds one node. The boards exist for characters 1 to 7 (`gSkillBoardNodes[7][2][8][4]` and `gSkillBoardUpperNodes[7][2][6]`), which is why the page locks the roster ids 8 to 12.

| Page | Rows shown | Opened by |
| --- | --- | --- |
| 0 | 0 to 7 | Row 0 is always open. Each later row opens when every node of the row before it is learned |
| 1 | 1 to 7 | The same rule. Row 1 follows row 0 of page 0, which pages 0 and 1 share |
| 2 | 1 to 6 | Rows 1 and 2 with `unlockFlags` 0x4, rows 3 and 4 with 0x8, rows 5 and 6 with 0x10 |
| 3 | 1 to 6 | The same flags as page 2 |

Row 7 of a page opens when rows 0 to 6 of that page are complete. The upper pages 2 and 3 have no row 7 in the list of shown cells and their row 0 never opens. The flags 0x4, 0x8 and 0x10 are set by using the items 0x39, 0x3A and 0x3B on the item page.

The learned nodes are kept as one nibble per (page, row) in `gRecordSlotBitTable`, which belongs to the character records of the roster table: pages 0 and 2 use the low nibble and pages 1 and 3 the high nibble of the byte. A nibble of 0xF means the row is complete.

The 3D positions follow `skillBoardCellPosition`: page 0 at y 2, page 1 at y -2, page 2 at y 6 and page 3 at y -6, so from top to bottom the pages are stacked 2, 0, 1, 3 and the rows run from left to right. Row 0 of page 0 sits a little lower, between pages 0 and 1, as the shared start. The cells of the upper pages are moved toward the middle by `gSkillBoardRowOffset` (0, 1.5, 0.5, 0, 0, 0.5, 1.5, 0 by row), so those pages curve.

```
            row  1    2    3    4    5    6
 page 2  (y  6)  [ ]--[ ]  [ ]--[ ]  [ ]--[ ]                 opened by items 0x39 / 0x3A / 0x3B
                  |
 page 0  (y  2)  [ ]--[ ]--[ ]--[ ]--[ ]--[ ]--[7]
                /
  row 0  [start]
                \
 page 1  (y -2)  [ ]--[ ]--[ ]--[ ]--[ ]--[ ]--[7]
                  |
 page 3  (y -6)  [ ]--[ ]  [ ]--[ ]  [ ]--[ ]                 opened by items 0x39 / 0x3A / 0x3B
```

### Node types and costs

`skillBoardNodeTypeGet` gives the high byte and `skillBoardNodeValueGet` the low byte of a node entry. The type decides what learning the node gives and which icon the node list shows.

| Type | What learning gives | Name from | Icon cell |
| --- | --- | --- | --- |
| 0 | A skill bit (`skillLearn`), or a stat bonus through `skillBoardItemNodeApply` for the values 0x5E to 0x66 or a skill already learned | `battlePoolEntryTextGet` | 0xE |
| 1 | An ether (`etherLearn`) | `battleEtherEntryTextGet` | 0xD |
| 2 | A tech attack (`techAttackLearn`) | `battleArtsEntryTextGet` | 0xC |
| 3 | A special attack (`specialAttackLearn`) | `battleSpecialEntryTextGet` | 0xF |

On pages 0 and 1 the cost of a node depends on its row only: `gSkillBoardRowCosts` holds 25, 35, 50, 70, 100, 200, 300 and 0 for rows 0 to 7. On pages 2 and 3 each node has its own cost in `gSkillBoardUpperNodes`. `skillBoardNodeLearn` sets the node's bit, applies it and subtracts the cost from `expRecordGet(character)->expPoints`, clamped at 0.

### Steps of the skill board page

| Step | Active list | Help text | What happens |
| --- | --- | --- | --- |
| 2 (also 1, 3, 4) | Roster 0 cards | msg 0x1C3 | Pick the character. The board view attaches to it |
| 5 | none | none | Autoplay waits for the board model |
| 6 | none | none | Autoplay tutorial messages |
| 7 | none | none | The message window `sceneShowMsgPair1D1` |
| 8 | none (the pad moves the board cursor) | msg 0x1C8 | Move over the board |
| 9 | The node list | msg 0x1C9 | Pick a node of the cell |
| 10 | none | msg 0x1CD | The Yes/No prompt msg 0x1CC |
| 11 | none | none | The window that the node cannot be afforded |
| 12 | none | none | The animation and window of a completed page |

The help line is msg 2, except in steps 5 and 6, which have none.

Step 2 is the entry of the page. It sets the experience view, clears target mode, sets key guide 0x17, picks roster 0, brings the cards to full brightness and makes `rosterTable[0]` active. It attaches the board view with `skillBoardCameraAttach(&cameraActor, character, page, row)` to the character under the roster cursor. When the cursor reset option is on (`gSaveImage.cursorMemoryOff`) the view starts at page 0 row 0, otherwise at the page and row it showed last. The node list gets four entries 0 to 3, page sizes (4, 0x80) and the text box `(0, 0xEC, 0x16)`. Choosing a character goes to step 8. CROSS clears the experience view and returns to page 0. CIRCLE on a locked card (ids 8 to 12, which have no board) gives status 0, and the page then shows the window of step 7. CIRCLE or CROSS closes that window and returns to step 2.

Step 8 raises the board with `skillBoardFadeIn`, fades the cards out, gives the node list display mode 2 and lights the cursor cell. The key guide is 0x1F (with L1 and R1, so the player can change the character while looking at the board) and its SQUARE text is msg 0x26 or 0x2D depending on whether the node list is hidden. When the roster cursor moves in steps 8 and 9 the view takes the new character and the list is rebuilt.

In step 8 the directions move the cursor with the pad repeat:

- UP and DOWN change the page through the tables `{2, 0, 2, 1}` and `{1, 3, 0, 3}`, indexed by the current page. They walk the column 2, 0, 1, 3 and stop at its ends.
- LEFT and RIGHT step the row.
- Row 0 always means page 0.
- The move is taken only when `skillBoardRowVisible` accepts the new cell, with sound 1 when the cell changed.

SQUARE toggles `nodeListHidden` (sound 6). CIRCLE turns off the cursor light and goes to step 9 (sound 2). CROSS lowers the board with `skillBoardFadeOut` and returns to step 2 (sound 8).

`skillBoardPageListBuild` runs after every move. When the cell is not visible it walks the row back until it is, and resets the page when it reaches row 0. The node list gets one entry for row 7 and four for the other rows. All entries are disabled when `skillBoardRowAvailable` refuses the row, and all enabled otherwise. With `gCursorMemoryOff[0]` set, the list cursor goes back to the first node.

In step 9 the node list takes the pad. CIRCLE on a node of a row that is not available plays sound 3. On a node not yet learned (`skillBoardRowBitTest`) it reads the cost with `skillBoardNodeCostGet`. When the character's experience points are below the cost it plays sound 3 and shows step 11, the window with title msg 0x5A and body msg `0x1CA + selectedEntry` (`selectedEntry` is set to 0). Otherwise it plays sound 2 and goes to step 10. CIRCLE on a learned node does nothing. CROSS returns to step 8.

Step 10 dims the node, sets key guide 7 and opens the prompt with `choicePromptInit(&prompt, messageTextGet(0x1CC), 1, 0x100)`. When the prompt answers, the node's dim mark is cleared and its row flashes. The second answer returns to step 9 with sound 8. The first answer plays sound 0x1E and calls `skillBoardNodeLearn`. When that completes the last row of page 0 or 1 (the page is below 2, its row 7 node is not learned yet and row 7 is now available), the page hides the node list, learns the row 7 node for free with `skillBoardLastRowNodeLearn` and goes to step 12. Otherwise it returns to step 9.

Step 12 animates the board's second stepped value from 0 to 0x1000. At 0x400 the view jumps to row 7, the list is rebuilt and sound 0x1E plays again. At 0x1000 a window shows the title msg 0x1CE, formatted with the page name msg `0x1FB + page`, over the body msg `0x1CF + page`. CIRCLE or CROSS then returns to step 9 with sound 2.

In steps 8 and 9 the page counts idle frames in the level of `tableFade`. Any held button or a hidden node list in step 8 resets the count. After 0x5A idle frames the detail fade starts toward 0x1E0, and the legend of the three node icons appears.

```mermaid
stateDiagram-v2
    [*] --> PickCharacter: page opened (step 2)
    PickCharacter --> NoBoard: CIRCLE on a locked card (step 7)
    NoBoard --> PickCharacter: CIRCLE or CROSS
    PickCharacter --> Board: character chosen (step 8)
    PickCharacter --> [*]: CROSS, back to page 0
    Board --> Nodes: CIRCLE (step 9)
    Board --> PickCharacter: CROSS, board lowered
    Nodes --> Board: CROSS
    Nodes --> TooExpensive: cost above experience (step 11)
    TooExpensive --> Nodes: CIRCLE or CROSS
    Nodes --> Confirm: affordable node (step 10)
    Confirm --> Nodes: No
    Confirm --> Nodes: Yes, node learned
    Confirm --> PageComplete: Yes, last row opened (step 12)
    PageComplete --> Nodes: CIRCLE or CROSS after the animation
```

### Drawing the skill board page

`skillBoardPageDraw` draws over the 3D board that `mainMenuDraw` has already drawn.

1. At the page's third fade, the experience panel of the character at cell (0x10, 0x2F) with `characterExpPanelDraw`.
2. For rows above 0, the two help lines of the cell with `slotHelpTextDraw(0xB0, 0x2F, character, page)`. They are msg `0x208 + row * 2 + page` and msg `0x216 + row * 2 + page`, and pages 2 and up have none.
3. The node list with `skillBoardNodeListDraw` at y 0x11E, or at y 0x80 on page 3 with a hidden list. It is drawn in step 8 when the list is not hidden and always from step 9.
4. From step 9, the description of the node under the cursor in a text box at (0x110, y). A disabled row 7 node shows msg 0x165. Any other node shows its description through `entryTextBoxDrawByTable(…, type, value)`.
5. At the detail fade, the legend at (0x10, 0x8E): the icon cells 0xC, 0xD and 0xE with the texts msg 0x1F8, 0x1F9 and 0x1FA (tech attack, ether and skill, by the icon table above).
6. The windows of steps 11, 12 and 6 over a dark full-screen sprite, and the prompt of step 10.

### Autoplay

The start option 0x2 makes the menu show the skill board by itself, the way a tutorial does. An event opens it with `OpenMenu(1)`. `mainMenuInit` sets `unlockFlags` bit 0x2 (so the skill board entry is enabled for good), clears the pad state, sets `MAIN_MENU_CONTROL_AUTOPLAY` and puts the main cursor on the skill board entry. `mainMenuScreenUpdate` then counts `autoplayTick` up to 0x400 and acts at fixed ticks:

1. Tick 0x3C: sound 2 and `mainMenuSetPage(3)`. The skill board page opens on its character list.
2. Tick 0x64: sound 2 and `skillBoardPageSetStep(5)`. The key guide, the cards and the help text go away and `NO_EXIT` is set.
3. Step 5 waits for `skillBgIsReady()`. Then it sets the tick to 0x90 and goes to step 8, which raises the board.
4. While the page is at step 8 and the tick is 0xB5 or more, `skillBoardPageSetStep(6)` starts the tutorial: the pad state is set (`setStatusBits(0xFFFF, 0xFFFF)`), `MAIN_MENU_CONTROL_AUTOPLAY` is cleared and `choice` is 0.
5. Step 6 shows the window with title msg `0x352 + choice * 2` and body msg `0x353 + choice * 2` with `multiLineTextWindowDraw`. Each CIRCLE or CROSS advances `choice` and plays sound 2. When the next title text is the single letter "e", the tutorial ends: `NO_EXIT` is cleared and the page returns to step 8, where the player has the board.

The tutorial therefore has as many pages as the message table has pairs before the "e" marker, and its length is set by the game data, not by the code.

```mermaid
sequenceDiagram
    participant Event as Event script
    participant Menu as mainMenuScreenUpdate
    participant Board as Skill board page
    Event->>Menu: OpenMenu(1), option 0x2
    Menu->>Menu: unlockFlags |= 0x2, AUTOPLAY
    Menu->>Board: tick 0x3C: open page 3
    Menu->>Board: tick 0x64: step 5, NO_EXIT
    Board->>Board: wait for the board model
    Board->>Menu: tick = 0x90, step 8
    Menu->>Board: tick 0xB5: step 6
    loop each CIRCLE or CROSS
        Board->>Board: show msg 0x352 + 2n and 0x353 + 2n
    end
    Board->>Board: title "e": clear NO_EXIT, step 8
```

## The equipment page

Page 4 changes the equipment of characters and E.S. It has two ways in: by member (pick a member, then a slot, then an item) and by item (pick an item from the whole inventory, then the member who wears it). Its functions are `equipPageUpdate`, `func_00228E18` (the step function), `equipPageFillDetail`, `equipPageSelectItem`, `equipPageDrawPanel` and `equipPageDraw`. The rules of the slots (what may go where, who may wear what, how the E.S. weapons pair up) are in `src/main/equipSkill.c` and are described on [The party and growth](party-and-growth.md).

### Slots

The slot list of the page shows five slots per roster. The slot number is the cursor of the slot list, plus 5 on roster 1 (`EQUIP_SLOTS_PER_ROSTER`). The E.S. have a sixth row, slot 10, the list of installed unit skills.

| Slot | Roster | What it holds | Item category |
| --- | --- | --- | --- |
| 0 | Characters | Weapon | 1 |
| 1 | Characters | Armour | 2 |
| 2 to 4 | Characters | Accessories | 3 |
| 5, 6 | E.S. | The two weapons | 1 (ids from 0x6C) |
| 7 | E.S. | Frame | 4 |
| 8 | E.S. | Generator | 5 |
| 9 | E.S. | The part whose capacity bounds the unit skills | 6 |
| 10 | E.S. | Unit skills (disks) | 7 |

`slotKindResolve(slot)` gives the category of a slot. The help text of the slot list is msg `0xD5 + cursor` on roster 0, msg `0xD6 - cursor` on roster 1 for the first two rows and msg `0x384 + cursor` from the third row on. The step 3 help is msg 0xF2.

### The step function

The steps are entered with `func_00228E18(step)`. Its body is not available in C. What each step does is known from `equipPageUpdate`, which handles the pad in each step, and from `equipPageDrawPanel`, which draws it. A better name for the function is `equipPageSetStep`, after the step functions of the other pages. Its callers use the steps 1, 2, 3, 4, 7, 8, 9, 10 and 12, plus `previousStep` to go back after a message.

### Steps of the equipment page

| Step | Active list (by the update) | What happens |
| --- | --- | --- |
| 1 (also 5, 6, 11) | The page's first list | Choose the roster to work on, or one of the item views |
| 2 | Roster cards | Pick the member. Help msg `0xF4 + roster` |
| 3 | The slot list | Pick the slot. SQUARE shows the skills of an accessory |
| 4 | The candidate list | Pick the item for the slot, which is put on at once |
| 7 | none | A refusal window, back to the previous step |
| 8 | none | A notice after a change that moved other parts, back to step 4 |
| 9 | The inventory list | Pick an item from the whole inventory |
| 10 | Roster cards | Pick who wears the item |
| 12 | none | A notice about the paired E.S. weapon slot, back to step 4 |

Step 1 reads the result of the first list. Entry 1 (status 1) works on the roster the menu opened on and entry 2 on the other roster, both with `choice` 0 and step 2. Any later entry sets `choice` to `status - 2` and goes to step 9, the item views. CROSS clears `choice` and returns to page 0. The list is built by the step function `func_00228E18` from `menutext.txd`. Its first two entries are "Equipment" and "E.S. Equipment" (messages 210 and 211), one per roster. The two later entries are "All Equipment" (message 900) and "Newly Acquired" (message 901), with the help texts "Display all equipment in possession." and "Display recently acquired equipment (maximum 50)." So `choice` 1 opens the full inventory list and `choice` 2 the list of recently obtained items (see [The inventory list](#the-inventory-list)).

Step 2 moves the pad to the roster cards. A chosen member leads to step 3, CROSS back to step 1. CIRCLE on a card that cannot be chosen (status 0) shows the refusal of step 7.

Step 3 shows the slot list next to the member's panel. Whenever the cursor moves, `equipCursor[roster]` stores it. On the accessory slots 2 to 4 the SQUARE text of key guide 0x1F is msg 0x21, and SQUARE opens the skill list of the accessory (`selectedEntry` 1, sound 6). Moving off those slots closes it. A chosen slot goes to step 4. CROSS first closes the skill list when it is open, and otherwise clears target mode and returns to step 2.

Step 4 is where the item is changed. The help text sheet shows the formatted msg 0xF3 with the slot name (msg `0x7B + slot`), or msg 0xE6 for the unit skills of slot 10. When the roster cursor moved, `equipPageFillDetail` rebuilds the candidate list for the new member. The slot list still takes UP and DOWN in this step through its own `pagedTableUpdate`, so the player can move between slots while the candidates follow (sound 1). SQUARE on slots 2 to 4 or 10 shows the skill list of the item under the cursor.

CIRCLE on a candidate calls `equipSlotCommand(character, slot, item)`:

- On success it plays sound 2 and sets bit 0x1 of `gMainMenuExitActions`, so the field refreshes its models after the menu.
- On slot 9, `unitSkillsClear(character)` returns every installed unit skill to the inventory. When there were any, step 8 tells the player.
- On slot 5, when the other weapon slot (6) changed with it, step 8 tells the player.
- `equipPairSlotOpenStore(&equipPairOpen, character)` stores whether the paired weapon slot is now open. It clears status bits 0x1F while it is and sets them otherwise.
- On failure it plays sound 3.

CROSS in step 4 closes an open skill list, or shows step 12 when the paired slot is open, or returns to step 9 when the page came from an item view, or returns to step 3. While the paired slot is open, L2, R2, L1, R1 or TRIANGLE also lead to step 12 (`padButtonPressedIf`), so the player cannot leave the page with one weapon slot of a pair empty without the notice.

Step 9 shows the inventory list. Each time its cursor moves, `rosterEntriesMarkApplicable(&inventoryTable)` shows the item's roster and disables the cards of the members who cannot wear it. CIRCLE needs a non-empty list and at least one member who can wear the item. When the roster cursor is on a disabled card it first moves to the first enabled one. With exactly one candidate the page goes straight on: a roster id 8 to 12 is refused (sound 3, step 7), anyone else gets the item through `equipPageSelectItem`. With more than one, the item is dimmed and step 10 lets the player pick the member. CROSS clears the marks, locks the roster entries again and returns to step 1.

Step 10 waits for a member from the cards. Roster ids 8 to 12 are refused with step 7, anyone else continues with `equipPageSelectItem`. CROSS returns to step 9.

`equipPageSelectItem(key)` jumps into the member path with the item already chosen. It sets the page's roster to the roster shown, clears the marks, locks the roster entries, enters step 3, moves the slot cursor to the item's slot (`itemEquipSlotGet`), enters step 4 with the candidate list fully faded in, and moves the candidate cursor onto the item. The player then confirms with CIRCLE as in the member path.

```mermaid
stateDiagram-v2
    [*] --> Choose: page opened (step 1)
    Choose --> Member: a roster (step 2)
    Choose --> Inventory: an item view (step 9)
    Choose --> [*]: CROSS, back to page 0
    Member --> Slot: member chosen (step 3)
    Member --> Choose: CROSS
    Member --> Refused: card cannot be chosen (step 7)
    Refused --> Member: CIRCLE or CROSS
    Slot --> Candidates: slot chosen (step 4)
    Slot --> Member: CROSS
    Candidates --> Candidates: CIRCLE, item put on
    Candidates --> Notice: parts moved (step 8)
    Candidates --> PairNotice: pair slot open (step 12)
    Notice --> Candidates: CIRCLE or CROSS
    PairNotice --> Candidates: CIRCLE or CROSS
    Candidates --> Slot: CROSS
    Candidates --> Inventory: CROSS after an item view
    Inventory --> Wearer: several can wear it (step 10)
    Inventory --> Candidates: one can wear it
    Inventory --> Choose: CROSS
    Wearer --> Candidates: wearer chosen
    Wearer --> Inventory: CROSS
```

### The inventory list

`inventoryTableBuild(table, recentOnly, roster)` fills `inventoryTable` with keys `(category << 8) | item`. It does nothing when `inventoryBuiltKind` already equals `recentOnly + 1`, so the list is built once per view and session. Its page sizes are (7, 0x30).

With `recentOnly` it walks the aged entries of the memory card options (`xglMcTableGetAgedEntry(i)` for `i` below `XGL_MC_AGED_ENTRY_COUNT`), the list of recently obtained items, until the first empty one. Without it, it walks ten list entries of `gInventoryListEntries`, the first ten for roster 0 and the next ten for roster 1. Each list entry names a category and, for weapons and accessories, a range of ids:

| Category | Range bit | Ids |
| --- | --- | --- |
| 1 (weapons) | first range | 1 to 0x6B (character weapons) |
| 1 (weapons) | second range | 0x6C to the last (E.S. weapons) |
| 3 (accessories) | first range | 1 to 0x30 |
| 3 (accessories) | second range | 0x31 to 0x60 |
| 3 (accessories) | neither | 0x61 to 0x80 |
| others | | 1 to `gInventoryCategoryLastItem[category]` |

An item is listed when the inventory holds at least one (`itemCountGet`) or a member wears it (`equipItemWornByParty`). `gInventoryCategoryLastItem` holds 0, 174, 80, 128, 32, 16, 16 and 46 for the categories 0 to 7. Both halves of `gInventoryListEntries` name all ten groups, so the full list always shows every piece of equipment. Only the order differs. For roster 0 it is 1, 2, 3, 0x13, 0x23, 0x11, 4, 5, 6, 7: character weapons, armour, the three accessory ranges (0x61 to 0x80 first), E.S. weapons, frames, generators, category 6 parts and unit skills. For roster 1 it is 0x11, 4, 5, 6, 7, 1, 2, 3, 0x13, 0x23, with the E.S. groups first.

`equipPageFillDetail` fills the candidate list (`pages[4].detailTable`) for the member under the roster cursor and the slot under the slot cursor with `equipMenuTableFill` from `src/main/equipSkill.c`. That function adds a blank "take off" row for slots 1 to 4 and 9 and greys items that only another wearer has.

### Drawing the equipment page

`equipPageDrawPanel` draws the member path.

1. At the detail fade, when the candidate list is shown: a row of slot icons centred around cell x 0x180 at y 0x2F with an arrow at each end, each icon at a brightness that follows the slot list's glow. Then the candidate list on its sheet. A candidate is drawn in the worn colour 0x807F4743 when the member wears it in this slot (for slot 10, when it is installed, with a marker), blended with black when it is greyed, and in blue 0x80284680 when it is an armour of id 0x41 or above. Category 6 candidates show their capacity and count, category 7 candidates their cost and count, all others their count. The blank row shows msg 0xF0.
2. At the table fade, the slot list. In mode 1 it is drawn as a list at (0x10, 0x2F). In mode 2 each slot is a row drawn with `equipSlotRowDraw(0x110, 0x2F + i * 0x2F, …)` inside a panel frame.
3. While the candidate list is shown, the row of the chosen slot slides from its place in the list toward y 0x5A as the candidate list fades in.
4. At the page's third fade, the member's panel: `characterPanelDraw(0x29, 0x2F)` for an E.S. and `characterStatusPanelDraw(0x42, 0x2F)` for a character, with a frame cap above or below depending on whether the member is one of the first three.
5. The stat table and the item's description. In step 4 the page previews the change: it copies the member's stats to `savedStats`, puts the candidate on with `equipSlotItemSet` (for slot 10 it installs the skill with `unitSkillInstallUnchecked`), draws the stat table against `savedStats` so that the changed values are coloured, and then takes the candidate off again and restores HP and EP. For the second E.S. weapon slot the preview is skipped when the first weapon is a pair item. The table is `statTableShortDraw(0x10, 0xA1)` for an E.S. and `statTableDraw(0x10, 0x8D)` for a character. The description is the candidate's (`itemTextGet(category, id, 1)`) in step 4 and the worn item's otherwise. Accessory descriptions are blue.
6. With `selectedEntry` set, the skill list of the item with `poolEntryListDraw(0x10, 0x2F, category, item)`.

`equipPageDraw` calls `equipPageDrawPanel` and then, while the inventory list is shown, draws the slot row of the item under its cursor at (0x10, 0x2F), the item's description in a tall box at (0x10, 0x12D) and the list itself. While it draws, it gives each entry the `PAGED_TABLE_KEY_FIXED_FRAME` mark when a member wears it and `PAGED_TABLE_KEY_DISABLED` when nobody can wear it. A dimmed entry is red (0x807C4440), a worn one has the worn colour and an armour of id 0x41 or above is blue.

## The status page

Page 5 shows what a member has, one list at a time: the equipment, the ethers, the tech attacks, the skills, the special attacks, and for the E.S. the unit skills. The functions are `statusPageUpdate`, `statusPageSetStep`, `statusPageCanConfirm`, `statusPageDraw`, `func_0022A888` and `func_0022A928`.

### List kinds

The table `gStatusPageListKinds` (ten bytes) gives the kinds the page cycles through, five for roster 0 from index 0 and five for roster 1 from index 5. Roster 0 uses all five of its slots and roster 1 only the first three:

| Roster | Kinds in order |
| --- | --- |
| 0, characters | 0, 1, 2, 3, 4 |
| 1, E.S. | 0, 5, 4 |

| Kind | Contents | Texts from | Caption |
| --- | --- | --- | --- |
| 0 | The five equipment slots, with the stat table and the description of the worn item | `itemTextGet` | none |
| 1 | Ethers | `battleEtherEntryTextGet` | Icon 13, msg 0x100 |
| 2 | Tech attacks | `battleArtsEntryTextGet` | Icon 12, msg 0x101 |
| 3 | Skills | `battlePoolEntryTextGet` | Icon 14, msg 0x102 |
| 4 | Special attacks with their level | `battleSpecialEntryTextGet` | Icon 15, msg 0x103 |
| 5 | Unit skills with their cost | `battleEsDiskEntryTextGet` | The slot row of slot 10 |

The caption is drawn with `iconCaptionDraw(x, y, kind)`, which draws the icon `gCaptionIconCells[kind]` and the text msg `0xFF + kind`. The icon cells 12 to 15 are the same cells the skill board uses for its node types, so the lists and the board share their symbols.

`func_0022A928(kind)` fills the list for a kind. Its body is not available in C. From its callers it receives a value of `gStatusPageListKinds` and fills `pages[5].detailTable` for the member under the roster cursor. A better name is `statusPageListBuild`. `func_0022A888(character, kind, id)` has no caller in C and its body is not available either. The header describes it as a search that gives 1 when one of the records 1 to 0x3C holds the pair (kind, id) for a character from 1 to 12. Its machine code reads each record through `battleLevelLearnEntryGet` of the battle overlay. The machine code of `func_0022A928` calls it three times while it fills the list, each time for an entry of a different kind, and a better name is `statusPageEntryFind`. Entries with the `PAGED_TABLE_KEY_FIXED_FRAME` mark are drawn in the colour 0x80AC5B5A.

### Steps of the status page

| Step | Active list | Help text | What happens |
| --- | --- | --- | --- |
| 1 | A two-entry roster list | msg `0xFA + cursor` (reversed on the E.S.) | Pick characters or E.S. |
| 2 | Roster cards | msg `0xF4 + roster` | Pick the member |
| 3 | The status list | none | Browse the lists of the member |

The help line is msg 4.

Step 1 builds the page's own list from msg 0x51 and msg 0x52, in reverse order when the menu opened on the E.S., so the opened roster is always first. The second entry is disabled when roster 1 is empty. The cards dim to 0x40. Choosing an entry sets the page's roster to `requestedMode ^ (status - 1)` and goes to step 2. CROSS returns to page 0.

Step 2 shows the chosen roster's cards at full brightness and makes them active. A chosen member leads to step 3, CROSS back to step 1.

Step 3 fades the cards out and shows the list. The kind starts at `page5Cursor[roster]`, or at the first kind when the cursor reset option is on. The list has page sizes (0xD, 0x20). The key guide is 0x1B: TRIANGLE, CROSS, the roster cursor on L1 and R1 and the page switch, with the SQUARE text msg 0x21 when `statusPageCanConfirm` allows the skill list.

- LEFT and RIGHT step the kind with wrap-around, rebuild the list, save the kind in `page5Cursor[roster]` and play sound 1. The list slides in from the side: the page's third fade is set to -0x80 or 0x80 and runs back to 0.
- L1 and R1 change the member, and the list is rebuilt for the new member.
- SQUARE, when `statusPageCanConfirm()` agrees, opens the skill list of the entry: `choice` becomes 1 on roster 0 and 2 on roster 1, and sound 6 plays.
- CROSS closes the skill list when it is open, and otherwise returns to step 2.

`statusPageCanConfirm` agrees when no skill list is open and either the kind is 5 (a unit skill) or the kind is 0 on roster 0 with the list cursor on slot 2 or later (an accessory). When the cursor moves to an entry that has no skill list, the open one closes.

```mermaid
stateDiagram-v2
    [*] --> RosterChoice: page opened (step 1)
    RosterChoice --> Member: roster chosen (step 2)
    RosterChoice --> [*]: CROSS, back to page 0
    Member --> Lists: member chosen (step 3)
    Member --> RosterChoice: CROSS
    Lists --> Lists: LEFT / RIGHT kind, L1 / R1 member
    Lists --> SkillList: SQUARE on an accessory or unit skill
    SkillList --> Lists: CROSS or cursor moved
    Lists --> Member: CROSS
```

### Drawing the status page

`statusPageDraw` draws the list of the current kind at the detail fade, scaled again by `0x80 - |alpha|` so that it fades while it slides, and moved by `alpha >> 1` cells.

- Kind 0 draws the five slot rows with `equipSlotRowDraw` at x 0x110, each in a panel frame lit by the list's glow, then the stat table (short for an E.S.) and the description of the item in the slot under the cursor.
- Kinds 1 to 5 draw the list on the page's sheet with the name of each entry and the description of the entry under the cursor below. Kind 4 moves the names to the right and draws each special attack's level before it: `slotLevelGet(character)` for the entries 0x11 and 0x15 and `specialAttackLevelGet(character, entry)` for the others. It adds the heading msg 0xFF and, for characters 6 and 7, the skill points panel (`skillPointsPanelDraw`). Kind 5 draws each unit skill's cost and, in place of a caption, the slot row of slot 10 and the short stat table.
- The member's panel is drawn after the list: `characterPanelDraw` for an E.S. and `characterStatusPanelDraw` for a character.
- In mode 2 of the page's own list (step 3), two arrows at cells 2 and 0x1EC show that LEFT and RIGHT change the list. They move outward with the slide.
- With `choice` set, everything behind dims to 0x40 and `poolEntryListDraw(0x10, 0x2F, 3 or 7, id)` draws the skill list of the accessory (from the worn item of the slot) or of the unit skill (from the list entry).

## The party page

Page 6 changes the order of a roster and its leader. Its functions are `rosterOrderPageUpdate`, `rosterOrderPageSetStep` and `rosterOrderPageDraw`. The main list entry is disabled when the roster the menu opened on has fewer than two members.

The page works on the roster the menu opened on. It starts at step 2 (step 1, a roster choice built from msg 0x51 and msg 0x52 like the status page's, is reachable only with `MAIN_MENU_CONTROL_ROSTER_ORDER_RETURN`, which nothing sets).

| Step | Active list | Help text | What happens |
| --- | --- | --- | --- |
| 1 | A two-entry roster list | msg 0x12F | Pick the roster (unreached) |
| 2 | Roster cards | msg `0x132 + roster` | Pick the first member, or set the leader with SQUARE |
| 5 | Roster cards, with the pick cursor left on the first member | unchanged | Pick the member to swap with |
| 7 | none | none | The message window `sceneShowMsgPair139` |

The help line is msg 5 in step 1 and msg 0x12C from step 2 on. The key guide is 0x17, with the SQUARE text msg 0x25 in step 2.

In step 2 SQUARE makes the member under the cursor the leader with `battleRosterCursorSet(cursor, roster)`. The cursor must be on one of the first three cards (`BATTLE_ROSTER_CURSOR_ENTRY_COUNT` is 3), and on roster 0 the member's id must be below 8. Success plays sound 2 and sets bit 0x1 of `gMainMenuExitActions`, so the field changes the character it shows after the menu. A refusal by `battleRosterCursorSet` plays sound 3 and shows the message window of step 7. A cursor on the fourth card or later only plays sound 3. The leader is the card with the cursor mark (atlas cell 5) on the status cards.

Choosing a member goes to step 5, which puts the pick cursor (`rosterPickTable[roster]`) on the same card and lights it. The roster cursor stays active, and choosing a second member with it calls `battleRosterEntrySwap(second, first, roster)`, sets bit 0x1 of `gMainMenuExitActions` and returns to step 2. `battleRosterEntrySwap` swaps the two entries and moves the leader with them when both are among the first three. On roster 0, when the leader ends up on an id of 8 or more, the leader moves to the first of the first three members with a lower id. CROSS in step 5 returns to step 2 without a swap. CROSS in step 2 unlights the roster cursor and returns to page 0.

The first three members of a roster are the ones on the red bar of the cards and the others are on the blue bar (see [The roster column](#the-roster-column)). The swap is therefore how the player chooses the active party.

```mermaid
stateDiagram-v2
    [*] --> First: page opened (step 2)
    First --> First: SQUARE, leader set
    First --> Refused: SQUARE refused (step 7)
    Refused --> First: CIRCLE or CROSS
    First --> Second: member chosen (step 5)
    Second --> First: second member chosen, swapped
    Second --> First: CROSS
    First --> [*]: CROSS, back to page 0
```

`rosterOrderPageDraw` draws only the page's own list at (0x10, 0x2F) when it is shown, and a text box with msg 0x138 at (0x10, 0x12A) at the third fade. The cards that carry the page are drawn by `mainMenuDraw`.

## The Segment File and Database pages

Pages 7 and 8 hand the screen to two separate programs, which are described on [The Database and the Segment File](database-and-segment-file.md). The menu only starts them, runs them each frame and takes the screen back.

Page 7 is the Segment File. Entering it calls `segmentFileInit`, fades both card columns out, sets `NO_EXIT` and clears the help line. Its update `segmentFilePageUpdate` calls `segmentFileStep` each frame and sets `MAIN_MENU_CONTROL_MAIN_KEYS`. Once `segmentFileDone()` reports the screen finished, it clears `NO_EXIT` and releases the screen's buffers with `segmentFileRelease`. When TRIANGLE is pressed in that frame the whole menu closes (sound 7), otherwise page 0 returns. Its draw `segmentFilePageDraw` sets the font alpha, calls `segmentFileDraw`, which draws the screen, and ends with `fontQueueSpriteBlack`.

Page 8 is the Database. Entering it calls `databaseScreenInit` and clears the help text. Its update `databasePageUpdate` calls `databaseScreenFrame` each frame and sets or clears `MAIN_MENU_CONTROL_MAIN_KEYS` with `databaseTopChoiceShown()`. Once `databaseExitRequested()` reports the screen finished, it clears `NO_EXIT`, calls `databaseScreenShutdown` and leaves the same way as page 7. Its draw `databasePageDraw` runs `databaseScreenDraw` only when the page is fully faded in.

## The options page

Page 9 holds the options of the game. They live in `gSaveImage`, the options record that the save image stores, and are described with the save data on [Save data](../architecture/save-data.md). The functions are `optionsPageUpdate` and `optionsPageDraw`, and the page is called the voice page in the source. Nothing on it concerns voices.

The list holds the six entries 0, 1, 2, 3, 4 and 6. The name of an option is msg `0x19A + entry` and its help text msg `0x1A4 + entry`. LEFT or RIGHT changes the value of entries 0 to 3 with sound 1. CIRCLE runs entries 4 and 6 with sound 2. CROSS returns to page 0.

| Entry | Field | What it does | Value text |
| --- | --- | --- | --- |
| 0 | `soundMode` | Toggles the audio output between mono (0) and stereo (1) and calls `soundDriverSetStreamMode(soundMode)` | msg `0x1B0 + flag`, "Mono" or "Stereo" |
| 1 | `subtitlesOn` | Toggles the movie subtitles. The movie player of `src/main/game_movie.c` prints the caption texts of a movie only while it is 1 | msg `0x1AF - flag` |
| 2 | `vibrationOff` | Toggles the vibration. When it becomes 0 the pad plays a test: `Vibration_Stop`, `padVibrationSmallStart(10)`, `Vibration_Set_Strong(0x80, 0x10, 0x3C)` | msg `0x1AE + flag` |
| 3 | `cursorMemoryOff` | Toggles the cursor reset. When it is 1 the lists start at their first entry instead of the remembered one | msg `0x1AE + flag` |
| 4 | none | The screen position setup: `monitorSetupRun` with a 0x2800-byte buffer from the menu pool, freed afterwards | none |
| 6 | none | Resets all options with `xglMcOptionsReset` and the screen position with `monitorSetupRun(MONITOR_RESET)` | none |

The texts come from `menutext.txd`. The six row labels are "Audio Output", "Subtitles", "Vibration Function", "Cursor Memory", "Display Adjustment" and "Default" (msg 0x19A, 0x19B, 0x19C, 0x19D, 0x19E and 0x1A0). Msg 0x1AE is "ON" and msg 0x1AF "OFF", so the page shows "ON" for the subtitles at `subtitlesOn` 1, for the vibration at `vibrationOff` 0 (the state in which the vibration test runs) and for the cursor memory at `cursorMemoryOff` 0. With `cursorMemoryOff` at 1 the cursor memory shows "OFF" and the lists start at the top. The defaults set by `xglMcOptionsReset` in `src/main/optionsSceneReturn.c` are `soundMode` 1, `subtitlesOn` 1, `vibrationOff` 0, `cursorMemoryOff` 1, `language` 0 and `messageSkip` 0.

The update also handles three entries that the list does not contain, and `menutext.txd` still names them. Entry 5 is "Language Select" (help msg 0x1A9, "????????"). It would cycle the language with `xglMcLanguageCycle`, which reloads the message table, and its value text would be msg `0x1B1 + language` (with 0 shown as 2), one of "English", "English", "German", "French", "Italian" and "Spanish" (msg 0x1B3 to 0x1B8). Entry 7 is "Game Controls" (help "Press %button5 to display game controls.") and only plays the refusal sound. Entry 8 is "Message Skip" (help "Set message skip function.") and would toggle `messageSkip` (byte +0x47 of the save image), the message mode of the event windows (`gMessageMode`, see [Save data](../architecture/save-data.md)). The page also has a second mode for `tableMode` not 0, with the help line msg 0x1C1 "Game Controls" and CIRCLE or CROSS to leave it (the same words as entry 7), but no code sets `tableMode` on this page. The help line is msg 8, "Options", in the normal mode.

The same options are handled a second time in the save screen, `src/main/saveScreen.c`, so the player can change them before loading a game.

`optionsPageDraw` draws the list with `optionListDraw(0x30, 0x30, &table, 0)` (see [Option lists](#option-lists)) at an alpha that falls as the page's third fade rises.

## The return prompt

When the game is in a temporary scene, the main list has a tenth entry. A temporary scene is entered with `sceneEnterWithReturn` in `src/main/optionsSceneReturn.c`, which the scene list of `src/main/sceneList.c` calls, sets `LOOP_FLAG_SCENE_RETURN` and keeps the place to return to in `gSaveImage.sceneReturn`. The shop page [Shop](shop.md) describes the scene list.

Choosing the entry opens page 10. The Yes/No prompt asks msg 0x310 with msg 0x311 as the help text and key guide 7, and the main list loses the pad. The first answer ends the menu with `startPending = 2` and sets bit 0x2 of `gMainMenuExitActions`. The second answer reopens page 0.

After the menu, `mainMenuRun` sees bit 0x2 and calls `sceneReturnRestore`. That function puts back a roster snapshot when one was taken (both rosters when `snapshotFlags` has `SAVE_SNAPSHOT_ALL_ROSTERS`, roster 0 otherwise), clears `LOOP_FLAG_SCENE_RETURN`, restores the roster index, moves the value slot saved with the scene back to its saved position and resets the scene effects. The snapshot is taken by the native `ptSaveUMNParty` (`scriptPartySnapshotSave`).

## After the menu closes

The menu leaves two requests in `gMainMenuExitActions` for `mainMenuRun` to carry out after the menu memory is gone. The byte is the exit action set of the menu.

| Bit | Set by | Action after the menu |
| --- | --- | --- |
| 0x1 | A successful equipment change, a new leader, a party swap | `partyResourcesUpdate()` refreshes the roster cache, drops the effects of the old shown character when the leader changed, rewrites the roster registers, updates the scale of the player and polls the streams |
| 0x2 | The first answer of the return prompt | `sceneReturnRestore()` leaves the temporary scene |

`startPending` tells how the loop ended:

| Value | Meaning | Fade command |
| --- | --- | --- |
| 1 | Closed by TRIANGLE, by CROSS on the main page, or by TRIANGLE after a Segment File or Database screen | `menuTransitionBegin(5)` |
| 2 | Soft reset, `LOOP_FLAG_ABORT`, or the return prompt | `menuTransitionBegin(0x1E)` |

After a soft reset `gameAbortRequest()` is set too, and the game reacts to it outside the menu.

## Status windows and cards

`src/main/menuStatusWindows.c` holds the drawing functions that the menu pages share: the status cards of the roster column, the member panels, the stat tables, the text windows and help bar, the list frames, the boxes of the main page, the skill board cells, the equipment slot rows and the skill lists of accessories and unit skills. None of these functions reads the pad or changes game state. Each one draws at a position given in cells and queues its boxes, sprites and text through the font module, which is described on [Fonts and text](../libraries/fonts-and-text.md). The colours are written as GS colour words, `0xAABBGGRR`, so 0x80713F37 is red 0x37, green 0x3F, blue 0x71 at full alpha 0x80.

Positions come in two units. A cell is one screen pixel of the 512-wide menu layout. The GS units used inside the functions are sixteenths of a pixel, with the screen origin moved by the constants of `CELL_GS_X` and `CELL_GS_Y`. So a box 0xD30 GS units wide is 211 cells wide.

### Status cards

A status card is the small box of one roster member in the card column. `rosterEntryStatusCardDraw(position, id, layout, highlight, extended)` chooses the card by the roster id: ids 1 to 12 are characters and get `characterStatusCardDraw`, ids 13 to 17 are E.S. and get `unitStatusCardDraw`. Any other id draws nothing. The placement of the parts of each card comes from a `StatusCardLayout` record (0x2C bytes, declared in `include/main/menuStatusWindows.h`). Each table has a single layout, `gCharacterStatusCardLayouts` and `gUnitStatusCardLayouts`, and every caller passes layout 0.

| Offset | Character card | Unit card |
| --- | --- | --- |
| +0x00 | Box x, y (0, 0) | Box x, y (0, 0) |
| +0x04 | Box size 0xD30 by 0x300 (211 by 48 cells) | Box size 0xD30 by 0x490 (211 by 73 cells) |
| +0x08 | Portrait (-0x200, 0) | Portrait (-0x200, 0x40) |
| +0x0C | Level gauge (0x740, 0x70) | Cursor mark (0x20, 0x60) |
| +0x10 | Cursor mark (0x20, 0x60) | Name cell (0x13, 4) |
| +0x14 | Name cell (0x13, 4) | HP caption (0x60, 0x1D0) |
| +0x18 | Level caption (0xA60, 0x70) | EP caption (0x60, 0x320) |
| +0x1C | HP caption (0x50, 0x1D0) | HP value (0x4A0, 0x1B0) |
| +0x20 | EP caption (0x780, 0x1D0) | EP value (0x4A0, 0x300) |
| +0x24 | HP value (0x3F0, 0x1A0) | First pilot glyph (0x8B0, 0x190) |
| +0x28 | EP value (0xA60, 0x1A0) | Second pilot glyph (0xAD0, 0x190) |

The portrait sits 0x20 cells left of the box. The two card heights, 48 and 73 cells, are the spacing of the card column.

The character card is drawn in this order:

1. The box in 0x73221E1D, then two gradient fills over it. The first runs in the colour 0x71802F with an alpha of the high byte of `highlight` halved, the second in 0x805450 with the low byte halved. The roster column passes the slot bytes of its two lists in these bytes, so the card glows when a cursor lands on it.
2. The portrait glyph of the character (`portraitDrawCrop48`).
3. The name strip, a gradient from 0x3A2827 for characters 1 to 7 or from 0x584130 for characters 8 to 12.
4. The cursor mark: atlas cell 5 when the character is the one the roster 0 cursor points at (`battleRosterCursorEntryIdGet(0)`), otherwise a `'*'` in 0x80804443. The cursor of roster 0 is the party leader set on [the party page](#the-party-page).
5. The level gauge, `(expForLevel - expToNext) * 40 / expForLevel` out of 40, from the experience table entry of the level. The gauge is not drawn when the table gives 0.
6. The level caption msg 0x3C and the level in 0x80AC5B5A.
7. The two value lines, which have three forms.
8. The name from `batUnitNameGet`, printed in the colour (0x5A, 0x5B, 0xAC).

| Form | When | Captions | Values |
| --- | --- | --- | --- |
| Extended | `extended` not 0 | msg 0x3F and msg 0x5D | Experience points, and the experience left to the next level |
| Shown stat | `gStatusCardShownStat` from 1 to 9 | One caption from the stat table (below) | That one stat |
| Normal | Otherwise | msg 0x3D (HP) and msg 0x3E (EP) | `hp / maxHp` and `ep / maxEp` |

HP is drawn in 0x801D115A when it is 0 or less and in 0x80146771 when it is at most a quarter of the maximum.

| Shown stat | Caption | Field |
| --- | --- | --- |
| 1 | msg 0x41 | `physAttack` |
| 2 | msg 0x42 | `physDefence` |
| 3 | msg 0x43 | `hitRate` |
| 4 | msg 0x44 | `evadeRate` |
| 5 | msg 0x46 | `magAttack` |
| 6 | msg 0x47 | `magDefence` |
| 7 | msg 0x45 | `rollBias` |
| 8 | msg 0x48 | `critRate` |
| 9 | msg 0x49 | `gaugePercent`, followed by a percent sprite |

`gStatusCardShownStat` is set with `statusCardShownStatSet`. The item page sets it while the cursor is on an item that raises a stat, so the cards show the stat the item changes (see [The item page](#the-item-page)). `mainMenuFree` and the other item page steps set it back to 0. The comment on `statusCardShownStatSet` says that nothing calls it, which is wrong.

The unit card has the same box, gradients and name. Its portrait comes from `portraitDrawFull`, and the two glyphs of its linked pilots from `battleRosterLinkedEntryIdGet(unit, 0)` and `(unit, 1)` are drawn at the right of the box when they are not 0. Its cursor mark follows the roster 1 cursor. The captions are msg 0x3D for HP and msg 0x4C for EP. The unit card shows only the maximum EP, and HP as `hp / maxHp` with the same warning colours. It has no level and no extended form.

```mermaid
flowchart TD
    A["rosterEntryStatusCardDraw(id)"] --> B{"id 1 to 12?"}
    B -- yes --> C["characterStatusCardDraw"]
    B -- no --> D{"id 13 to 17?"}
    D -- yes --> E["unitStatusCardDraw"]
    D -- no --> Z["nothing"]
    C --> F{"extended?"}
    F -- yes --> G["experience and<br/>experience to next level"]
    F -- no --> H{"gStatusCardShownStat?"}
    H -- "1 to 9" --> I["one stat with its caption"]
    H -- 0 --> J["HP and EP"]
    E --> K["pilot glyphs, max EP, HP"]
```

### The roster column

`rosterCardsDraw(x, flags, primaryTable, secondaryTable)` draws a whole roster as a column of cards at cell x. Bit 0 of `flags` picks the roster, bit 1 replaces the glowing frames with arrows, and bit 2 asks for the extended character cards. The two tables are the lists that walk over the cards, usually the roster list of the page and the pick list (see [The roster lists](#the-roster-lists)). Either may be null.

The top of card `i` comes from `rosterCardYGet(wideLayout, i)`, called with the roster index as `wideLayout`. The function returns a y. The first three cards start at y 0x2F. Later cards start a little lower so that a gap separates them from the first three:

| Roster | Card height and spacing | Cards 0 to 2 | Cards 3 and on |
| --- | --- | --- | --- |
| 0, characters | 48 | `0x2F + 48 * i`: 47, 95, 143 | `0x34 + 48 * i`: 196, 244, ... |
| 1, E.S. | 73 | `0x2F + 73 * i`: 47, 120, 193 | `0x4D + 73 * i`: 296, 369, ... |

Behind the cards two bars mark the groups. The red bar (`xglFontQueueBarRed`) starts at y 0x2F and covers the first three cards, the active party. The blue bar (`xglFontQueueBarBlue`) covers the rest, from y 0xC4 on roster 0 and from y 0x119 on roster 1. With fewer than four members only the red bar is drawn, as long as the members. With four or more the red bar is 0x90 (roster 0) or 0xDB (roster 1) long, and the blue bar is `count * 48 - 0x90` (roster 0) or always 0x67 (roster 1). Each bar is at least 0x6A long.

For each member the function then:

1. builds `highlight` from the slot byte of the primary table in the high byte and of the secondary table in the low byte, unless bit 1 of `flags` is set,
2. sets the colour scale to the flag byte of the primary table times the current scale, so that disabled members are drawn darker,
3. draws the card at x + 0x2C,
4. draws sprite 16 at the left of the card when the primary table marks the entry with `PAGED_TABLE_KEY_FIXED_FRAME`.

Last come the cursor frames. For every entry with a slot byte the secondary table draws a panel frame of the card size at x + 0xC in 0x805450, and the primary table draws its own frame in 0x71802F on top. With bit 1 of `flags` the primary table draws an arrow (a rotated sprite) at x - 8 next to the card instead.

```mermaid
flowchart TD
    A["rosterCardsDraw(x, flags, primary, secondary)"] --> B["count = members of roster flags & 1"]
    B --> C{"count < 4?"}
    C -- yes --> D["red bar count * spacing<br/>no blue bar"]
    C -- no --> E["red bar 0x90 or 0xDB<br/>blue bar for the rest"]
    D --> F["bars at least 0x6A long"]
    E --> F
    F --> G["for each member:<br/>highlight, colour scale,<br/>card at rosterCardYGet(roster, i)"]
    G --> H["secondary table frames"]
    H --> I{"flags & 2?"}
    I -- yes --> J["arrows from the primary table"]
    I -- no --> K["primary table frames"]
```

The column is drawn by `mainMenuDraw` for every page that shows cards, by the battle result screen of `src/main/battleResultScreen.c` (roster 1 at x 124, and single cards with `rosterEntryStatusCardDraw`), and by the shop screen of `src/main/shopScreen.c`.

### Member panels

Three larger panels show one member in more detail.

| Function | Size | Used by | Contents |
| --- | --- | --- | --- |
| `characterStatusPanelDraw(x, y, character)` | 0xAE by 0x5E cells | The equipment and status pages for a character | Portrait, cursor mark of roster 0, level, HP, EP, and msg 0x3F and msg 0x40 with the experience points and the experience |
| `characterExpPanelDraw(x, y, character)` | 0x80 by 0x30 cells beside the portrait | The skill board page | Portrait, level and experience points |
| `characterPanelDraw(x, y, character)` | 0xC7 by 0x72 cells | The equipment and status pages for an E.S. | Portrait, the two pilot glyphs, cursor mark of roster 1, HP (msg 0x3D), maximum EN (msg 0x4C, the energy of the E.S., kept in the `maxEp` field), the caption msg 0x4D, and the name |

The name strips use the same two fills as the cards (0x584130 for characters 8 to 12 on the status panel), and HP takes the same warning colours.

### Stat tables

`statTableDraw(x, y, character, comparedStats)` draws the stats of a character in a box of 0xE0 by 0x87 cells with two columns. `statTableShortDraw` draws the first ten in a box 0x65 cells high, and the menu uses it for the E.S.

| Row | Left caption | Left value | Right caption | Right value |
| --- | --- | --- | --- | --- |
| 1 | msg 0x3D | `maxHp` | msg 0x44 | `evadeRate` |
| 2 | msg 0x3E (short table msg 0x4C) | `maxEp` | msg 0x45 | `rollBias` |
| 3 | msg 0x41 (short table msg 0x4E) | `physAttack` | msg 0x46 | `magAttack` |
| 4 | msg 0x42 (short table msg 0x4F) | `physDefence` | msg 0x47 | `magDefence` |
| 5 | msg 0x43 | `hitRate` | msg 0x48 | `critRate` |
| 6 | | | msg 0x4A | `maxBreak` (full table only) |
| 7 | | | msg 0x49 | `gaugePercent` with a percent sprite (full table only) |

Each value goes through `statValueDraw(x, y, value, reference)` with the matching field of `comparedStats` as the reference, or of the character's own stats when `comparedStats` is null. A value above the reference is drawn in 0x80713F37 with arrow sprite 0 beside it, a value below in 0x8016164A with arrow sprite 2, and an equal value in grey. The equipment page passes the stats saved before the change here, so that the player sees what the change does (see [The equipment page](#the-equipment-page)). The item page and the status page pass null.

### Text windows

| Function | Shape | Used by |
| --- | --- | --- |
| `centeredTextWindowDraw(x, y, title, body)` | A window centred on x, as wide as the wider text plus 0x20 cells, 0x3D cells high, with the title centred on the top line in (0x2D, 0x2D, 0x56) and the body 0x1E cells lower in grey | The message windows of the menu (`sceneShowMessagePair`), two windows of the skill board page, the scene list of `src/main/sceneList.c` |
| `multiLineTextWindowDraw(x, y, title, body)` | A window 0x1C0 cells wide centred on (x, y), as high as the body has lines, with a ruled line under each | The skill board page, for msg `choice * 2 + 0x353` |
| `entryTextBoxDraw(x, y, text, width)` | A four-line description box with the caption msg 0x5F, the text in grey | The party page and the skill board page |
| `entryTextBoxDrawKeepColour(x, y, text, width)` | The same box with the caption msg 0x50, the text in the colour the caller set | The item, ether, equipment, status and skill board pages and the shop |
| `entryTextBoxTallDrawKeepColour(x, y, text, width)` | A five-line box that starts 0x16 cells higher | The status page for an E.S., and the shop |
| `entryTextBoxDrawByTable(x, y, table, id)` | `entryTextBoxDrawKeepColour` with the description of a skill board node, 0xE0 cells wide. Table 0 is the skills, 1 the ethers, 2 the tech attacks and 3 the special attacks | The skill board page |
| `slotHelpTextDraw(x, y, row, slot)` | A box 0x140 by 0x3A cells with two help lines for slot 0 or 1 of a one-based row: msg `(row - 1) * 2 + slot + 0x208` and msg `(row - 1) * 2 + slot + 0x216` above it in a slot colour. Slots 2 and up draw nothing | The skill board page |

The message windows and the help text of the menu are described in [Message windows, the prompt and sounds](#message-windows-the-prompt-and-sounds) and [Key guide, help line and help text](#key-guide-help-line-and-help-text).

### Help bar, page tabs and scroll bar

`helpBarDraw(x, y, text, minWidth)` draws the help line at the top of the screen: a small dark box at x with a highlight panel, then a bar from x + 0x20 that is `minWidth` cells wide (0x90 when 0) or wider when the text needs it (`width * 14 / 16 + 0x20`), and the text at x + 0x2C. `helpBarTextSet` keeps a text pointer in `gHelpBarText` and `helpBarTextFlush` draws it at row 0xB when it is not null. The menu draws its help line this way each frame, and the Database and Segment File screens set their own text with `helpBarTextSet` from `src/main/databaseScreen.c` and `src/main/segmentFile.c`. The battle result screen, the save screen, the shop and the scene list call `helpBarDraw` directly.

`pageTabsDraw(position, selectedPage, pageCount, label)` draws a row of `pageCount` page markers, 8 cells apart, ending left of `position`, with an arrow at each end. With a label the marker of `selectedPage` is lit and the label is drawn over it on a shade whose alpha follows the first status byte of the font module (`menuPulseFastGet`). Without a label the row is dimmed. The menu header uses it to show where L2 and R2 lead (see [Switching pages with L2 and R2](#switching-pages-with-l2-and-r2)).

`scrollBarDraw(rect, total, visible, first)` draws a vertical scroll bar inside a box: two arrows at the ends, a dark track, and a thumb whose top is `trackHeight * first / total` and whose length is `trackHeight * visible / total`, clipped to the track. The menu does not call it. The Database viewers, the timing panel, the sound effect envelope screen, the battle scene slots and the sheet frame of `src/main/sheetFrame.c` do.

### List frames and the staggered reveal

`pagedTableDrawPage(table, x, y, reveal)` draws the visible page of a list (a `PagedTable`, see [Lists and cursors](#lists-and-cursors)) at its text box position. Each entry gets a level frame and its text. The text is either a pointer or a message number, depending on the kind bits of the entry key. Hidden entries are skipped but keep their place. Entries run in a column, or in a row when bit 3 of `altPageSize` is set, and an entry with the `RULE` key leaves an extra gap after it.

`reveal` counts frames since the list opened, and the entries appear one after another outward from the cursor. Each entry waits four frames per row of distance from the cursor. Its text then fades in over 16 frames and grows out of a scissor box from the side of the cursor, and 16 frames later its highlight colour comes in. The frames light up after all entries, `pageLength * 4 + 8` frames in. The whole list is also faded with `reveal * 8` during its first 16 frames.

`rectDrawLevelFrame(rect, level, dimmed)` is the frame of one entry: a small dark box at the left with a highlight panel lit by `level`, and a framed rectangle over the text whose glow is `level / 2`, in 0xA8B234 or, when dimmed, 0xF98980. The entry under the cursor gets the most light because `level` is its slot byte. `rectDrawLevelFrameFixed` draws the same frame with the panel always fully lit, for entries with the `PAGED_TABLE_KEY_FIXED_FRAME` key, and it counts an entry that is not under the cursor as dimmed. The text under the cursor gains green and blue with its slot byte, a dimmed entry under the cursor (0x40, 0x44, 0x7C), and the others grey.

`highlightBarDraw(x, y, width, height)` is the bar that marks a row in the option list and the skill board node list: two half-width rectangles in the current colour, blended toward the middle. The battle gauges of `src/main/partyRoster.c`, the shop and the save screen use it too.

### Boxes of the main page

| Function | Box | Contents |
| --- | --- | --- |
| `rectDrawCaptionPairBox(x, y, first, second)` | 0xAC by 0x2A cells | The caption msg 0x5B and one or two glyph pairs drawn with `portraitDrawPairHalf`. With only one pair it sits further right |
| `labelledValueBoxDraw(x, y, number)` | 0xAC by 0x1D cells | The number right-aligned, then msg 0x5C after it as its unit |
| `playTimeBoxDraw(x, y, seconds)` | 0xAC by 0x1D cells | Hours, minutes and seconds as `H:MM:SS`, clamped to 3599999 seconds, which is 999:59:59 |

The main page fills them with the guest members, the money (`itemCountGet(0xA, 0)`) and the play time (see [Drawing the main page](#drawing-the-main-page)). The save screen draws its own play time with `playTimeBoxDraw` too.

### Skill board cells

`skillBoardCellDraw(position, character, cellIndex, cellFlags)` draws one cell of the skill board. The index packs the page in its high bits and the row in its low three bits, the same pages and rows as on [the skill board page](#board-layout). The only caller is the drawing of the skill board view in `src/main/skillBoardDraw.c`, which sets bit 0 for the cell the view marks (its `passCell`) and bit 1 from the view's `flags50` (see [The skill board view](#the-skill-board-view)).

1. When the row is the last one (row 7) or all four nodes of the row are learned (`skillBoardRowNibbleGet` gives 0xF), a shade is drawn under the cell.
2. The cell itself is drawn with `fontDrawQuarterTurnSquares`, or with `fontDrawSpinningSquares` when bit 0 of `cellFlags` is set. Its alpha is 0x4D when `skillBoardRowAvailable` allows the row and 0x26 when not.
3. On the last row the caption msg 0x1F6 is drawn above the cell and the function ends.
4. On the other rows four marks (atlas cell 0x10) are drawn above the cell, one per node, at full alpha for a learned node and at alpha 0x20 for the others.
5. A label is printed under the cell: `"%s %s-%d"` from msg 0x1F4, msg `0x1FB + page` and the row number from 1 on pages 0 and 1, or `"%s %s-%s"` from msg 0x1F4, msg 0x1F5 and msg `page * 6 + row + 0x1EE` on pages 2 and up.

The colours come from `skillBoardCellColourGet(page, row, useRowColour, colourSet)`. Colour set 0 is the cell, 1 the marks and 2 the label. With `cellFlags` equal to 3 every part takes the row colour of its set. Otherwise the last row is 0x7D6A5A and the other rows take the colour of their page within its group of four, `gCellColourRows[set].cellColours[page & 3]`.

`skillBoardNodeListDraw(x, y, actor, table)` draws the list of the four nodes of the row the board cursor is on, which the skill board page shows beside the board. The heading is the same row label (the last row names only its page, after msg 0x1F6), with msg 0x1F7 in 0x80432E7F when the row is complete, and the column heading msg 0x3F. Each line has the icon of the node type (cells 12 to 15), the name of the node, and its cost, or `gNoCostText` (`"---"`) when the node is learned or on the last row. A learned node gets a highlight panel whose light follows the second status byte of the font module (`menuPulseMidGet`). The page describes the node types in [Node types and costs](#node-types-and-costs).

### Equipment slot rows

`equipSlotRowDraw(x, y, character, slot)` draws one slot of the equipment page and of kind 0 of the status page: an icon box 0x2D cells wide, a name box 0xB3 cells wide with a gradient strip, the slot's icon (atlas cell `slot`) and the slot caption msg `slot + 0xD8`, then the contents:

- For character 0 (no member) a placeholder, msg 0x388 for slots 0 to 4 and msg 0x389 for slots 5 and up.
- For slot 10 of an E.S. high on the screen (y below 0x5B) the caption msg 0xE3 and `skillCost / capacity`, where `skillCost` is the summed cost of the installed unit skills and `capacity` comes from the part in slot 9. Lower on the screen the same slot shows msg 0xF1 with the number of installed unit skills put in place of its `%`.
- For every other slot the name of the item in it (`itemTextGet(slotKindResolve(slot), id, 0)`), drawn in (0x80, 0x46, 0x28) when the slot is 1 and the item id is 0x41 or more, and in grey otherwise. An empty slot shows nothing.

The slots themselves are listed in [Slots](#slots).

### Skill lists of accessories and unit skills

Some accessories and unit skills carry skills of their own. `poolEntryListDraw(x, y, category, entry)` draws them. Category 3 reads the record of the entry with `battleAccessoryEntryGet` (accessories) and category 7 with `battleEsDiskEntryGet` (unit skills). The record holds up to four skill numbers. The list draws one row per skill with `poolEntryRowDraw` and stops at the first empty one after the first row. When the record does not exist one empty row is drawn.

`poolEntryRowDraw(x, y, index, skill)` draws row `index` 0x77 cells below the previous one. The first row is 0x77 cells high and starts with a heading strip with msg 0xF7. The others are 0x64 cells high, and from the third row on they move up by 0x13 cells so that four rows fit. Each row has five ruled lines, the name of the skill in (0x80, 0x46, 0x28) and its description in grey, both from `battlePoolEntryTextGet`.

The status page draws this list when SQUARE is pressed on an accessory or a unit skill (see [Drawing the status page](#drawing-the-status-page)), and the shop draws it for the goods on sale.

### Option lists

`optionListDraw(x, y, table, separateLast)` draws the option list of the options page and of the save screen. Each row is 22 cells high. The name column is 0xC0 cells wide and shows msg `0x19A + entry`. The value column is 0xE0 cells wide and shows the value text of the entry. With `separateLast` the last entry would sit apart in its own box under the list, but both callers, `optionsPageDraw` and the save screen, pass 0.

| Entry | Value text |
| --- | --- |
| 0 | msg `0x1B0 + soundMode` |
| 1 | msg `0x1AF - subtitlesOn` |
| 2 | msg `0x1AE + vibrationOff` |
| 3 | msg `0x1AE + cursorMemoryOff` |
| 5 | msg `0x1B1 + language`, with 0 shown as 2 |
| 8 | msg `0x1AF - messageSkip` |
| others | none |

Each row gets a highlight bar coloured by its slot byte, or 0x80F98980 when the entry is dimmed. The row under the cursor puts two arrows (rotated sprites 3 and 1) around its value to show that LEFT and RIGHT change it, and its value is drawn in (0x5D, 0x7B, 0x76), or (0x40, 0x44, 0x7C) when dimmed. The options are described in [The options page](#the-options-page).

### Smaller pieces

- `iconCaptionDraw(x, y, id)` draws the heading of a list: an icon box, a strip, the icon `gCaptionIconCells[id]` and msg `0xFF + id`. The status page uses it for list kinds 1 to 4.
- `skillPointsPanelDraw(x, y, unit)` draws a box with msg 0x12B, a colon and the skill points of a member. The status page shows it for characters 6 and 7 in the special attack list.
- `gStatColonText` (`":"`) is the colon between a stat name and its value in the stat tables.

## Other users of the status windows

The status windows are shared with the other screens of the game that show the party or lists. The table lists every user outside the menu.

| File | Screen | What it uses |
| --- | --- | --- |
| `src/main/battleResultScreen.c` | The battle result screen | `rosterCardsDraw`, `rosterEntryStatusCardDraw`, `helpBarDraw` |
| `src/main/shopScreen.c` | The shop | `rosterCardsDraw`, `pagedTableDrawPage`, `poolEntryListDraw`, `entryTextBoxDrawKeepColour`, `entryTextBoxTallDrawKeepColour`, `highlightBarDraw`, `helpBarDraw` |
| `src/main/sceneList.c` | The scene list | `centeredTextWindowDraw`, `helpBarDraw` |
| `src/main/saveScreen.c` | The save screen | `optionListDraw`, `playTimeBoxDraw`, `highlightBarDraw`, `helpBarDraw` |
| `src/main/databaseScreen.c`, `src/main/segmentFile.c` | The Database and the Segment File | `helpBarTextSet` |
| `src/main/dataMode.c`, `src/main/modelViewer.c`, `src/main/dbEntryViewer.c`, `src/main/dbEntryList.c` | The Database viewers | `scrollBarDraw`, and `rectDrawLevelFrame` in `dataMode.c` |
| `src/main/categoryList.c` | A Database or Segment File screen | `scrollBarDraw`, `rectDrawLevelFrame` |
| `src/main/hudPanels.c` | The battle scene layer | `scrollBarDraw` |
| `src/main/sheetFrame.c` | Sheet frames | `scrollBarDraw` |
| `src/main/partyRoster.c` | Gauges | `highlightBarDraw` |
| `src/main/skillBoardDraw.c` | The skill board view | `skillBoardCellDraw` |

The pages that describe these screens are [The party and growth](party-and-growth.md) for the battle results, [Shop](shop.md) for the shop and the scene list, [Save data](../architecture/save-data.md) for the save screen, [The Database and the Segment File](database-and-segment-file.md), [The Database viewers](database-viewer.md) and [Battle HUD](battle-hud.md).

## Misleading names

Some names in these files describe something else than what the code does. The page uses them because they are the identifiers in the source, and the table says what each one is.

| Name | What it is |
| --- | --- |
| `func_00227450` | Switches pages with L2 and R2 |
| `func_00228E18` | Sets the step of the equipment page |
| `func_0022A928` | Builds the list of the status page |
| `func_0022A888` | Searches the entries for the status page |
| `MAIN_MENU_CONTROL_ROSTER_ORDER_RETURN` | A bit that nothing sets |
