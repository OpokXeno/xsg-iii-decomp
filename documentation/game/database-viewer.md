# The Data mode and the Database viewers

*Xenosaga Episode III* has two places where the player looks back at the
story instead of playing it. The **Data** option of the title screen opens a
small program of its own. It asks for a save file, then offers four entries:
the **Memory Code**, which replays the cutscenes already seen in that save,
a **model viewer** that shows the characters, enemies and E.S. of the game in
3D with a free camera, and the narrated summaries of *Episode I* and
*Episode II*. The **Database** page of the main menu, on the other hand, is a
browser of encyclopedia entries that unlock as the story advances. Its
category list belongs to [The Database and the Segment File](database-and-segment-file.md).
This page describes the two screens behind that list: the entry list and the
entry viewer, with its pictures and its links between entries.

The five files of this page share one more thing: a small list cursor with a
visible window, a wrap rule and page jumps. Every list of the Data mode and of
the Database is driven by it. It is described first, because the rest of the
page refers to it constantly.

All Data mode screens run on a save that the player loads at the start. The
story progress value of that save decides which chapters, events and models
are offered, the items of the party decide which costumes can be viewed, and
whether the game was cleared decides whether the swimsuit mode is offered for
replayed scenes.

[← Back to the overview](../README.md)

## Contents

- [Files](#files)
- [Official names and the names in the code](#official-names-and-the-names-in-the-code)
- [How the parts fit together](#how-the-parts-fit-together)
- [The list cursor](#the-list-cursor)
- [Small helpers of listCursor.c](#small-helpers-of-listcursorc)
- [The Data mode](#the-data-mode)
- [The Data menu](#the-data-menu)
- [The Memory Code](#the-memory-code)
- [The narrated episodes](#the-narrated-episodes)
- [The model viewer](#the-model-viewer)
- [The Database entry list](#the-database-entry-list)
- [The Database entry viewer](#the-database-entry-viewer)
- [Memory used by these screens](#memory-used-by-these-screens)
- [Functions without callers](#functions-without-callers)
- [Summary of numbers](#summary-of-numbers)

## Files

| File | Contents |
| --- | --- |
| `src/main/dataMode.c` | The Data mode of the title screen. Its state machine `dataModeStateMachine`, the load step, the Data menu with its four entries, the whole Memory Code (chapters, events, scenes, pictures, disc checks, the start of a replay), the hand-over to the narrated episodes and the menu of the three model lists. It also defines `gModelViewerSeenFlags`, the seen flags of the model viewer |
| `src/main/modelViewer.c` | The model viewer. It reads the model records (`MVD`) of `MVtext.bin`, builds the three model lists, maps a model key to its motion, face and effect files through the 718-row table `gModelViewerKeyTable`, loads them, lights the model, runs the free camera and draws the panels |
| `src/main/dbEntryViewer.c` | The entry viewer of the Database: one entry with its number, its name, a scrolling text, a picture `jpg\<language>\dtimg_NNNN.jpg` and a list of linked entries with a back history of ten steps |
| `src/main/dbEntryList.c` | The entry list of the Database: fifteen rows of entry names, the short text of the selected entry and the percentage panel. The file also defines the shared block that holds `gModelViewerListCounts`, `gDbEntryListState` and the two cursors `gDbEntryListCursorSet` |
| `src/main/listCursor.c` | The list cursor used by every list of this page, the item ownership test `partyOwnsItem` and an unused soft-reset test |
| `include/main/listCursor.h` | Three accessors of the list cursor |
| `include/main/modelViewer.h` | The prototype of `modelViewerStart` |

The category list of the Database, its data files, its flag bytes and the bank
scan that unlocks entries are on
[The Database and the Segment File](database-and-segment-file.md). The title
screen that starts the Data mode is on
[Title screen and boot](title-and-boot.md#the-third-entry). The narrated
episodes are played by `src/main/NarrEv.c`, described in
[Cutscenes](../scripting/cutscenes.md#narrated-events). The replayed scenes run
inside an ordinary play session, see [The field](field.md) and
[Cutscenes](../scripting/cutscenes.md).

## Official names and the names in the code

The released game and the code do not use the same words. The official names
of the Data option, the Memory Code, its chapters and its swimsuit mode were
checked on the Xeno Series Wiki. The words on screen are not in the code:
they come from the language-bound menu files `njDataText.bin`, `MVtext.bin`
and `njDBcommon.bin` (see [Files and resources](../architecture/files-and-resources.md#the-key-table)).

| In the released game | In the code | Notes |
| --- | --- | --- |
| The **Data** option of the title screen | The third entry of the title menu, `TITLE_ENTRY(2, dataModeRun)`, the state block `gDataModeScreen`, functions `dataMode*` | The key `0x0900000A` that holds all its texts is the file `njDataText.bin`, which matches the official name |
| **Memory Code** | Entry 0 of the Data menu, `memoryCodeChapterList*`, `memoryCodeEventScreenInit`, `memoryCodeEventScreenTick` | The wiki describes it as the replay of cutscenes seen in the loaded save |
| Chapters 1 to 10 | The ten chapter rows of table word 3 of `njDataText.bin` | Disc 1 holds chapters 1 to 7, disc 2 chapters 8 to 10. The code agrees: rows 0 to 6 want disc 1, rows 7 to 9 disc 2 |
| Events and cutscenes | `"EVE"` records, the "event" and "scene" lists of this page | One record per scene, an event is a run of scenes |
| Textbox, animated and pre-rendered cutscenes (wiki descriptions, not official names) | The type word of a scene record, 0, 1 and 2 | Drawn in grey, blue and gold |
| **Swimsuit Mode** | The toggle `+0x408` of `gDataModeScreen`, bit 0x1 of `gReplayRequest[0]`, loop flag 0x01000000 | Offered when the loaded save has cleared the game |
| **Character Viewer** | Entry 1 of the Data menu, all of `src/main/modelViewer.c`, the `MVD` records of `MVtext.bin` | The name on screen is the label of the second `TOP` record of `njDataText.bin`, "Character Viewer", with the help text "View character models in Xenosaga Episode III." The letters "MV" of `MVtext.bin`, the `MVD` records and the motion files `mv_*.xap` stand for model viewer: the game registers the script module `modelviewer`, whose method `setFlag` sets the seen flags of these records (see [The script modules](database-and-segment-file.md#the-script-modules-seg-database-and-modelviewer)) |
| The summaries of Episode I and Episode II | Entries 2 and 3 of the Data menu, `narrEvPlayEpisode(0)` and `narrEvPlayEpisode(1)` | Script files `mnu/pse/episode1.txt` and `episode2.txt` |
| **Database** | Page 8 of the main menu, `src/main/databaseScreen.c` and the files of this page | Entries, categories and tiers are described on the [Database page](database-and-segment-file.md#the-database-screen) |

## How the parts fit together

The files of this page serve two different places of the game. Three of them
belong to the Data mode of the title screen, two belong to the Database page
of the main menu, and the list cursor is shared by both.

The Data mode starts when the player picks the third entry of the title menu.
`Title()` in `src/ov01/title.c` sets the boot mode `gGameBootMode` to 2 and
returns `dataModeRun`, a function of `src/main/dataMode.c`. From there
on, the Data mode runs its own loop with its own screens until the player
leaves it. It asks for a save file with the save screen, shows the Data menu,
and runs the Memory Code, the model viewer or the narrated episodes. When the
player starts a replay from the Memory Code, the Data mode calls `Game()`, the
ordinary game session, and takes over again when the replayed scenes are
over.

The Database is the eighth page of the main menu. Its first two screens (a
choice between two lists and the list of categories) are described on
[The Database and the Segment File](database-and-segment-file.md#the-database-screen).
The third screen, the list of the unlocked entries of one category, lives in
`src/main/dbEntryList.c`. The fourth screen, the entry itself with its text,
its picture and its links, lives in `src/main/dbEntryViewer.c`. Both work
on the Database context block at `gDatabaseContextBlock` (address `0x5F0730`),
which the bank scan of the Database page fills.

The diagram shows the two entry points and the screens behind them. The
boxes with a file name are described on this page.

```mermaid
flowchart TD
    T["Title menu<br/>third entry"] --> RG["dataModeRun<br/>dataMode.c"]
    RG --> LOAD["Save screen<br/>saveScreenRun(1)"]
    LOAD --> MENU["Data menu<br/>four rows"]
    MENU -->|row 0| MC["Memory Code<br/>chapters, events, scenes"]
    MENU -->|row 1| MV["Model viewer<br/>modelViewer.c"]
    MENU -->|"rows 2 and 3"| EP["Narrated episodes<br/>NarrEv.c"]
    MC -->|replay| GAME["Game()<br/>boot mode 2"]
    GAME --> MC
    MM["Main menu<br/>Database page"] --> TOP["Top choice and<br/>category list<br/>databaseScreen.c"]
    TOP --> EL["Entry list<br/>dbEntryList.c"]
    EL --> EV["Entry viewer<br/>dbEntryViewer.c"]
    EV -->|link| EV
```

Both halves share a style. Every list is a window of rows over a longer list,
driven by the list cursor of `src/main/listCursor.c`. Every screen uses
the menu pad snapshot `gMenuPad` of `src/main/menuPad.c` for its
input (described on
[The Database and the Segment File](database-and-segment-file.md#the-menu-pad-snapshot)),
the key guide at the bottom of the screen, the framed list windows of the
Database page and the shared sine waves of `src/main/sineWaves.c` for the
pulsing highlight bars.

## The list cursor

`ListCursor` is a small record of 0x28 bytes that moves a cursor through a
list that is longer than the window on screen. It keeps two numbers for the
position: the first row of the window (`windowStart`) and the row of the
cursor inside the window (`cursorRow`). The absolute position in the
list is their sum, stored in `position`. Every list of this page uses
it: the Data menu, the chapter list, the event and scene lists, the three
model lists and the model list itself, the entry list of the Database with
its category switch, and the links and the text of the entry viewer.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| +0x00 | `s32` | `movedPending` | Set while a step moves the cursor. When it is still set at the end of the step, the cursor plays system sound 1 |
| +0x04 | `s32` | `position` | Absolute position, the window start plus the row in the window |
| +0x08 | `s32` | `lastItemIndex` | Index of the last item of the list (item count minus 1) |
| +0x0C | `s32` | `windowStart` | First item shown in the window |
| +0x10 | `s32` | `cursorRow` | Row of the cursor inside the window, 0 at the top |
| +0x14 | `s32` | `lastRowIndex` | Last row of the window (visible rows minus 1) |
| +0x18 | `s32` | `positionSaved` | Copy of the position after the last step |
| +0x1C | `s32` | `buttonPair` | Row of the button table, the two buttons that move the cursor |
| +0x20 | `s32` | `pageJumpSource` | Which buttons jump a whole window at a time |
| +0x24 | `s8` | `wrapMode` | What happens at the two ends of the list |

The functions around the record are plain accessors. `listCursorClear`
zeroes every field except the wrap mode. `listCursorSet(c, start, row, visible)`
sets the window start, the cursor row and the window size (it stores
`visible - 1`). `listCursorSetItemCount(c, count)` stores the size
of the list (as `count - 1`), and `listCursorSetWindowSize(c, visible)` the
size of the window. `listCursorSetWindowStart`, `listCursorSetRow` and
`listCursorSetPosition` store one field each, and `listCursorGetWindowStart`,
`listCursorGetRow` and `listCursorGetPosition` read them. The three
setters with letters in their names choose the behaviour:
`listCursorSetButtonPair` stores the button pair, `listCursorSetPageJumpSource` the
page jump source and `listCursorSetWrapMode` the wrap mode.
`include/main/listCursor.h` declares three of these accessors
(`listCursorGetRow`, `listCursorSetWindowStart` and `listCursorSetRow`)
for the model viewer. The other files declare what they use themselves.

The size of the window is usually the smaller of the list length and the
number of rows on screen. A list of three items in a window of fifteen rows
gets a window of three. The callers do this themselves before they call
`listCursorSet`, so the cursor never reaches an empty row.

The text drawing below shows a list of 20 items in a window of 5 rows, with
the window starting at item 7 and the cursor on the third visible row.

```text
list item:   0  1  2  3  4  5  6 [7  8  9 10 11]12 13 14 15 16 17 18 19
                                  ^        ^
                                  |        cursor row 2 (cursorRow)
                                  window start 7 (windowStart)
position      = 7 + 2 = 9
lastRowIndex  = 4   (5 visible rows)
lastItemIndex = 19  (20 items)
```

### The buttons

`gListCursorButtonMasks` holds eight pairs of buttons. The first button of a
pair moves the cursor back (up the list), the second one moves it forward.
The bits are those of the controller words described on
[The graphics library](../libraries/xgl.md#the-pad-record).

| Pair | Back | Forward | Used by |
| --- | --- | --- | --- |
| 0 | UP (0x1000) | DOWN (0x4000) | Almost every list |
| 1 | LEFT (0x8000) | RIGHT (0x2000) | No list of this page |
| 2 | L1 (0x0004) | R1 (0x0008) | Switching categories, chapters and models |
| 3 | none | none | Unused |
| 4 | none | none | Unused |
| 5 | LEFT (0x8000) | RIGHT (0x2000) | Read as the page jump buttons (below) |
| 6 | SQUARE (0x0080) | CIRCLE (0x0020) | Read as the page jump buttons of the stick word (below) |
| 7 | none | none | Unused |

The step reads these buttons from the repeated word of the menu pad snapshot
(offset +4), so a held button moves the cursor again at the repeat rate. The
last eight halfwords of the table have a second name, `gListCursorPageJumpMasks`, and
the page jumps read them through that name. Entries 2 and 3 of
`gListCursorPageJumpMasks` are LEFT and RIGHT, entries 4 and 5 are SQUARE and CIRCLE.

### One step

`listCursorStep(c)` runs once per frame for each active list. It first
looks at the back button. Only when the back button is not down does it look
at the forward button. A move of the cursor works like this:

1. The cursor row moves by one inside the window.
2. When it leaves the window, it is put back on the edge row and the window
   start moves instead, so the list scrolls.
3. When the window start leaves the list, the wrap mode decides.

| Wrap mode | At the top, going back | At the bottom, going forward |
| --- | --- | --- |
| 0 | Stays on item 0 and plays no sound | Stays on the last item and plays no sound |
| 1 | Jumps to the last item, window at the end | Jumps to item 0, window at the start |
| 2 | Jumps to the last item only when the button was pressed this frame. A repeated press stays on item 0 | Jumps to item 0 only on a fresh press. A repeated press stays on the last item |

Every list of this page uses wrap mode 2. Holding a direction runs to the
end of the list and stops there. Pressing the direction again wraps around.

After the move, the page jump source (`pageJumpSource`) may move the window by a
whole page. A page jump back moves the window start up by the window size
(clamped at 0). When the window is already at the top, the cursor goes to
row 0 instead. A page jump forward moves the window down by the window size
(clamped at the last full window), and at the bottom the cursor goes to the
last item.

| Source | Page back | Page forward |
| --- | --- | --- |
| 0 | No page jumps | |
| 1 | LEFT in the repeated word | RIGHT in the repeated word |
| 2 | The right stick pushed left (SQUARE bit of the stick word, repeated) | The right stick pushed right (CIRCLE bit of the stick word, repeated) |
| 3 | Either of the two above | Either of the two above |

The stick word is the fourth button word of the controller, where the right
stick sets the face button bits. The page jumps are used by the Database
entry list (source 3) and by the model list of the model viewer (source 1).

At the end, the step stores the absolute position in `position`. If the
cursor or the window has moved, it plays system sound 1 with
`seVoiceStartDefault(1)`, the cursor click of the menus. A step that hits a
clamped end clears the flag first, so pushing against the end of a list is
silent.

`listCursorUpdate(c)` is the call the screens make. It runs one step,
copies the new position into `positionSaved` and returns it.

```mermaid
flowchart TD
    A["listCursorUpdate(c)"] --> B{"back button in<br/>repeated word?"}
    B -- yes --> C["row - 1<br/>scroll or wrap<br/>by wrapMode"]
    B -- no --> D{"forward button?"}
    D -- yes --> E["row + 1<br/>scroll or wrap<br/>by wrapMode"]
    D -- no --> F["no move"]
    C --> G{"pageJumpSource"}
    E --> G
    F --> G
    G -->|"1, 2, 3"| H["page jump by<br/>one window"]
    G -->|0| I["position =<br/>start + row"]
    H --> I
    I --> J{"moved?"}
    J -- yes --> K["system sound 1"]
    J -- no --> L["silent"]
    K --> M["positionSaved =<br/>position"]
    L --> M
```

## Small helpers of listCursor.c

Two more functions live in `src/main/listCursor.c`.

`partyOwnsItem(category, item)` answers whether the party owns an item. It
returns 1 when `itemCountGet(category, item)` reports the item in the
inventory. Otherwise it asks `equipItemIsWorn(character, category, item)` for
the characters 1 to 7 and then for the characters 13 to 16, and returns the
first non-zero answer, or 0 when nobody wears it. Nothing in the function is
random. The model viewer uses it to
offer the costume models of the party (see
[Which models are offered](#which-models-are-offered)). The inventory and the
equipment are described on [Party and growth](party-and-growth.md).

```mermaid
flowchart LR
    A["partyOwnsItem(category, item)"] --> B{"itemCountGet<br/>non-zero?"}
    B -- yes --> R1["1"]
    B -- no --> C["equipItemIsWorn<br/>characters 1 to 7"]
    C -->|"found"| R2["that answer"]
    C -->|"none"| D["equipItemIsWorn<br/>characters 13 to 16"]
    D -->|"found"| R2
    D -->|"none"| R0["0"]
```

`softResetButtonsHeld()` returns 1 when the four buttons L1, R1, SELECT
and START (the mask 0x90C) are all held on controller 0. It reads the held
word of the pad record at `0x4B3498`, whose label in the source is
`gPad0HeldButtons`. The four buttons form the soft reset combination of
the game (see [Title screen and boot](title-and-boot.md)). Nothing in the
game calls this function.

## The Data mode

### Entering and leaving

`dataModeRun()` is the whole Data mode seen from the title screen. It saves
the frame rate byte `gVsyncsPerFrame`, sets it to 1 (one frame per screen
refresh, 60 frames per second), and calls three functions in a row:
`dataModeEnter()` prepares the state block, `dataModeStateMachine()` runs the
mode until the player leaves, and `dataModeLeave()` cleans up. Then it puts
the frame rate back. The title screen gets control again and shows its menu.

`dataModeRunFromDebugMenu()` does the same and returns 0. When the state
machine returns non-zero, it also sets `gRenderCallback` to
`battleHudBenchOpen`. It is the handler of the row "Battle test Robo" in the
render step table of `src/main/battleHudBench.c`, a developer menu (see
[Debug tools](debug-tools.md)). The label of the row speaks of a battle
test, and its handler opens the same Data mode.

`dataModeEnter()` calls `dataModeRebuild()` and then clears the
fields of the state block that must start fresh for each visit: the decode
phase, the saved cursors of every list, the swimsuit toggle, the progress
value, and `gDataModeSaveAnswer` (set to -1, the answer of the save screen).
It sets `swimsuitShown` to 1 and `stateIndex` to 1, the load step.

`dataModeRebuild()` prepares the hardware side. It is called again every
time the Data mode comes back from a replay or a narrated episode.

1. The frame rate goes back to 1, the pads are reinitialised
   (`xglPadInitial`), the menu pad snapshot is reset and the frame is
   cleared to black (`gEnvFlags.color` all 0).
2. The memory pool is set up with `poolInit(0xF00000, 0x1100000)`, the read
   queue and the load tables are cleared.
3. `tableSubmitRequest()` loads the file with key `0x0900000A` into
   `stateKeyTableRoot` (`0x5F2500`) and waits for it. That key is
   `mnu\<language>\njDataText.bin`, the text and data file of the whole Data
   mode (see [The data file](#the-data-file)).
4. `xcBlockPointersReload()` loads the moving background, the same one the
   main menu uses (`shardFieldInit` on `gXcShardBlock`, see
   [The main menu](main-menu.md#the-moving-background)).
5. `initStateTable()` fills the key guide pairs (below), the help sheet and
   the key guide are reset, and the frame callback becomes
   `dataMenuInit`, the Data menu.
6. The sine waves are reset and the draw callback slot
   `gGameLoopCallbacks[0]` gets `dataModeDraw`.

`dataModeLeave()` undoes the special settings when the mode ends. It sets
the pad repeat back to the normal menu values (`xglPadSetRepeat(0, 0xF00C, 5, 1)`,
a delay of 5 frames and a repeat every frame), clears the draw callback,
releases the background payload (`xcBlockFlagsRefresh`), sets the frame
colour back to opaque black and clears the frame. While the Data mode runs,
the repeat of the d-pad, L1, R1, L2 and R2 (the mask 0xF00C) is slower: a
delay of 10 frames and a repeat every 3 frames.

### The state machine

`dataModeStateMachine()` loops until `frameCallbackFlag` of the state block
becomes non-zero, and returns that flag. In each pass it runs the handler of
`stateIndex`. The state numbers are those of the code.

| State | Handler | What it does |
| --- | --- | --- |
| 1 | Load | Clears the save tables, the first word of `gGameLoopRuntimeStorage` and the 256 seen flags of the model viewer, then runs the save screen with `saveScreenRun(1)`. The answer of the save screen decides the next step (below) |
| 2 | Menu frame | Runs one frame of the current screen with `runFrameCallbackAndGetFlag()` and waits for the next frame with `xglSleep()`. Every screen of the Data mode runs in this state |
| 3 | Replay | Frees the picture buffers, waits for the reads, sets the frame rate to 2 and calls `Game()`. When the game session returns, it resets the camera, rebuilds everything with `dataModeRebuild` and `allocateBuffers`, and goes straight back to the event screen of the Memory Code (`memoryCodeEventScreenInit`) |
| 4 | Episode I | Clears the draw hook, plays `narrEvPlayEpisode(0)`, restores the hook, rebuilds the mode and returns to state 2, which shows the Data menu again |
| 5 | Episode II | The same with `narrEvPlayEpisode(1)` |
| 6 | Third episode | The same with `narrEvPlayEpisode(3)`, without the rebuild. No row of the Data menu reaches this state |

The load step reads the answer of the save screen from `gDataModeSaveAnswer`
(byte +0x41C of the state block). The save screen of
`src/main/saveScreen.c` writes it only when the boot mode is 2, and its key
guide then shows message 0x9E for CROSS instead of the usual message 0x1F.

| Answer | Set by | Result |
| --- | --- | --- |
| -1 | Nothing (the value left by `dataModeEnter`), so a save was loaded | Pad repeat set, the save is unpacked with `stateRestore` and `xglMcImageUnpack`, the cleared-game test runs (`dataModeSwimsuitAllowed`, stored in `swimsuitAllowed`), the progress value is read, state 2 |
| 0 | Picking the row after the memory card ports | The progress value is read from the empty tables, state 2 |
| 1 | TRIANGLE on the port list | The Data mode ends and the title screen returns |
| 2 | CROSS on the port list | The same as 0: the Data menu opens without a save |

The progress value is stored in `progressValue`. It comes from
`storyProgressOrClearGet()`: the story progress of the save, or 393 (0x189) when
the save counts as a cleared game. Every threshold of the Data mode is
compared with this one number. The cleared-game test and the story progress
are described on
[The Database and the Segment File](database-and-segment-file.md#story-progress-and-the-cleared-game).

```mermaid
stateDiagram-v2
    [*] --> Load: dataModeEnter
    Load --> [*]: TRIANGLE<br/>answer 1
    Load --> Menu: save loaded<br/>or no save
    Menu --> Menu: one frame of<br/>the current screen
    Menu --> Replay: scene confirmed<br/>stateIndex 3
    Replay --> Menu: Game() returns<br/>event screen
    Menu --> EpisodeI: Data menu row 2
    Menu --> EpisodeII: Data menu row 3
    EpisodeI --> Menu: show ends<br/>Data menu rebuilt
    EpisodeII --> Menu: show ends<br/>Data menu rebuilt
    Menu --> [*]: CROSS on the<br/>Data menu
```

### One frame

`runFrameCallbackAndGetFlag()` is the frame of state 2.

1. `sineWavesAdvance()` moves the shared sine waves one step.
2. `menuPadUpdate()` takes a new menu pad snapshot.
3. The frame callback of the state block runs, after
   `frameCallbackFlag` has been cleared. The frame callback is the current
   screen (the Data menu, the chapter list, the event screen, a model list
   and so on). It can install another screen by storing a new function in
   `frameCallback` and usually calls it at once.
4. `advanceCounter()` moves the background status and counts the frames of
   the fade-in (`fadeInFrame`).
5. The key guide is updated, and the help sheet takes the text in
   `sheetIndex` (0 for none).

Drawing happens in `dataModeDraw()`, the draw callback of the game loop. It
draws the moving background first, but only while the model viewer is not
showing a model (`modelViewerStatusGet()` returns 0). The background fades in over
16 frames: the alpha scale is `fadeInFrame * 8` until the frame counter
reaches 16, then 0x80. After the background come the key guide, the help
sheet at y 415, the draw function of the current screen (`drawCallback`)
and the title box.

The title box (`dataModeTitleBoxDraw()`) is a small dark box in the top
left corner with a highlight bar and a text. The text is `groupOneKeyOneLookup`
of the state block, which each screen sets to its own title: text 0 of the
text table on the Data menu, the label of group 0 on the Memory Code screens,
the label of group 1 in the model viewer and the name of the model category in
the model lists. It is drawn at (44, 13) with a zoom of 14 in light grey
(196, 196, 196).

### The state block

The state block `gDataModeScreen` (`0x5FA500`, 0x420 bytes) holds everything
the Data mode keeps between frames.
Only the fields the code reads or writes are listed.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| +0x000 | `s32` | `jpegSource` | Pool block of 0x9800 bytes that receives a picture file of the Memory Code |
| +0x004 | `s32` | `jpegDestination` | Pool block of 0x25000 bytes that receives the decoded picture |
| +0x008 to +0x074 | `s32[28]` | `keyGuideMask0` to `keyGuideMask13`, `keyGuideText0` to `keyGuideText13` | Fourteen pairs of a button mask and a text for the key guide (below) |
| +0x080 | | `gXcShardBlock` | The state of the moving background, 0x344 bytes |
| +0x3C0 | `s32` | `fadeInFrame` | Frames since the start, for the fade-in of the background |
| +0x3C4 | `s32` | `progressValue` | The progress value, compared with every threshold |
| +0x3C8 | function | `frameCallback` | The current screen, run once per frame |
| +0x3CC | function | `drawCallback` | The draw function of the current screen |
| +0x3D0 | `s32` | `sheetIndex` | The help text of the help sheet, 0 for none |
| +0x3D4 | `s32` | `groupOneKeyOneLookup` | The text of the title box |
| +0x3D8 | `s32` | `stateIndex` | The state of the state machine, 1 to 6 |
| +0x3DC | `s32` | `modelViewerHelpShown` | 1 while the help panels of the model viewer are shown |
| +0x3E0 | `s32` | `unk_3E0` | Saved cursor row of the chapter list |
| +0x3E8 | `s32` | `unk_3E8` | Saved window start of the chapter list |
| +0x3EC | `s32` | `unk_3EC` | Saved cursor row of the event list |
| +0x3F4 | `s32` | `unk_3F4` | Saved window start of the event list |
| +0x3F8 | `s32` | `unk_3F8` | Saved cursor row of the scene list |
| +0x400 | `s32` | `unk_400` | Saved window start of the scene list |
| +0x404 | `s32` | `swimsuitAllowed` | 1 when the loaded save counts as a cleared game, the condition of the swimsuit mode |
| +0x408 | `s32` | `swimsuitOn` | The swimsuit toggle, 1 when on |
| +0x40C | `s32` | `swimsuitShown` | The toggle value the key guide was built for |
| +0x410 | `s32` | `discCheck` | The answer of the disc check this frame |
| +0x414 | `s32` | `discCheckPrevious` | The answer of the disc check in the frame before |
| +0x418 | `s8` | `eventScreenPhase` | Phase of the event screen: 0 or 1 normal, 2 waiting for the disc, 3 starting the replay |
| +0x419 | `s8[2]` | | Saved cursor rows of the Data menu and of the model category menu |
| +0x41B | `s8` | `frameCallbackFlag` | Non-zero ends the state machine |
| +0x41C | `s8` | `gDataModeSaveAnswer` | The answer of the save screen |

The block is the state of the Data mode.

### The data file

`njDataText.bin` holds all texts and tables of the Data mode except those of
the model viewer. The file is a table of words. Word `n` holds the byte
offset of a sub-table. `tableGetWord(table, n)` reads word `n` of a table, and
`tableResolveEntry(table, n)` reads it and turns it into an address inside
the table (for texts). Five kinds of sub-tables are used.

```text
njDataText.bin at stateKeyTableRoot (0x5F2500)
word 1            offset of the group table (8 words per Data menu row)
word 3            offset of the chapter table (4 words per chapter)
word 2r + 5       offset of the scene table of chapter row r (r = 0 to 9),
                  so words 5, 7, 9 ... 23
word 0x19 (25)    offset of the text table (texts 0 to 26)

group table, row g (words 8g + k)
  k = 1           label of the row (text)
  k = 2           help text of the row (text)
  k = 3           notice shown when the row is locked (text)
  k = 4           progress threshold of the row (number)

chapter table, chapter row c (words 4c + k)
  k = 1           label of the chapter (text)
  k = 2           progress threshold of the chapter (number)
  k = 3           help text of the chapter (text)
```

The helper functions read these tables:
`groupKeyLookup(g, k)` reads text `k` of group `g`,
`groupKeySecondWordGet(g)` the threshold, `groupPairKeyValueGet(c, 0)` and
`groupPairKeyValueGet(c, 1)` the label and the help text of a chapter,
`groupPairKeyAuxWordGet(c)` its threshold, `stateSlotKeyLookup(n)` text `n` of
the text table, and `groupSlotKeyRecordFill(out, table, r)` the eight words
of record `r` of a scene table. The scene tables are described with the
[Memory Code](#scene-records).

The texts of the text table that the code asks for are the following. The
words on screen are not in the code.

| Text | Used for |
| --- | --- |
| 0 | Title box of the Data menu |
| 1, 2, 3, 4 | Key guide texts of CIRCLE, CROSS, TRIANGLE and R1 |
| 6 | Title of the notice box of a locked Data menu row |
| 7 | Title of the event list window |
| 8 | Title of the scene list window |
| 9 | Text shown in the picture frame when there is no picture |
| 10 | Header row of the scene list, the row that plays the whole event |
| 11, 13, 14, 15, 16, 26 | Key guide texts of SQUARE and R1 in the model viewer and the scene list |
| 17 | Title of every disc message |
| 18, 20 to 25 | The disc messages (see [The disc check](#the-disc-check)) |

### The key guide

`initStateTable()` fills fourteen pairs of a button mask and a text in the
state block. `dataModeKeyGuideSet(set)` clears the key guide at the
bottom of the screen and adds the pairs of one set. A pair with text 0 shows
only the button glyph. The key guide itself is described on
[The Database and the Segment File](database-and-segment-file.md#the-key-guide).

| Set | Pairs (button and text) | Used on |
| --- | --- | --- |
| 0 | CROSS 2, CIRCLE 1 | The Data menu |
| 1 | TRIANGLE 3, CROSS 2, CIRCLE 1 | The chapter list |
| 2 | TRIANGLE 3, CROSS 2, CIRCLE 1, R1 4, L1 | The event list |
| 3 | TRIANGLE 3, CROSS 2, CIRCLE 1, R1 16, L1 | The scene list without the swimsuit mode |
| 4 | TRIANGLE 3, CROSS 2, CIRCLE 1, SQUARE 14, R1 16, L1 | The scene list, swimsuit mode off |
| 5 | TRIANGLE 3, CROSS 2, CIRCLE 1, SQUARE 15, R1 16, L1 | The scene list, swimsuit mode on |
| 6 | CROSS 2 | Nothing |
| 7 | TRIANGLE 3, CROSS 2, CIRCLE 1 | The model categories |
| 8 | TRIANGLE 3, CROSS 2, CIRCLE 1, R1 26, L1 | The model list |
| 9 | TRIANGLE 3, CROSS 2, SQUARE 11, R1 13, L1 | The model viewer |
| 10 | TRIANGLE 3, CROSS 2, CIRCLE 1 | Nothing |

The L1 pairs have no text, so only the L1 glyph appears next to the R1
entry and its text.

## The Data menu

The Data menu is the first screen after the load step. It has four rows, one
per entry of the mode.

| Row | Opens | Memory |
| --- | --- | --- |
| 0 | The Memory Code | `poolInit(0xF00000, 0x1100000)` and two picture buffers |
| 1 | The model viewer | `poolInit(0xE00000, 0x1200000)` |
| 2 | Episode I, state 4 | `poolInit(0xE00000, 0x1200000)` |
| 3 | Episode II, state 5 | `poolInit(0xE00000, 0x1200000)` |

`dataMenuInit()` builds the rows in `gDataMenuBlock` (`0x5FA920`).
Each row is a text string with the label of its group (word 1 of the group
table) at x 44 and y 48 + 25 per row (layout point `(16, 47)` plus 28 and 1),
with a zoom of 15. A row whose threshold (word 4) is at most the progress
value is unlocked: its text is grey (0x80626262) and its bit is set in a mask
at +0x6E4. A locked row is dark (0x80323232). The widest text sets the width
of the row frames. The cursor of the menu is a list cursor with four rows,
wrap mode 2 and the UP and DOWN buttons, and it starts on the row that was
selected last time (byte +0x419 of the state block). The title box shows
text 0, and the notice box is prepared with text 6 as its title.

`dataMenuTick()` is the frame callback of the menu.

1. The cursor moves, unless a notice box is open.
2. Every unlocked row is grey, the selected unlocked row gets the highlight
   colour 0x80767B5D, and locked rows stay dark.
3. The help sheet shows the help text of the selected row (word 2).
4. CIRCLE plays system sound 2. When a notice is open, it closes the notice.
   Otherwise an unlocked row opens its part of the mode (table above). A
   locked row opens the notice box, which shows word 3 of the row's group,
   the text that tells why the row is locked.
5. CROSS plays system sound 8. It closes an open notice, or else ends the
   Data mode (`frameCallbackFlag` = 1), which returns to the title screen.
6. The cursor row is saved for the next visit.

The rows are drawn by `dataMenuFramesDraw()`. Each row gets a framed bar
(`rectDrawLevelFrame`). The bar under the cursor pulses with the level
`0x7F - menuPulseFastGet() / 2`, the others have level 0. Then comes the text,
and on top of everything the notice box when it is open. The notice box is
the one of the Database page (`noticeBoxLayout` and `noticeBoxDraw`,
see [The notice box](database-and-segment-file.md#the-notice-box)).

The code has a fifth case for a row 4 that would open state 6, the third
episode. The cursor of the menu stops at row 3, so this case is never
reached. The data file still holds the row: `njDataText.bin` has six `TOP`
records, "Memory Code", "Character Viewer", "Episode I", "Episode II",
"Pied Piper" ("View summary of Pied Piper.") and "Bonus Data" ("Acquire bonus
data by loading special save data."), and the menu builds only the first
four. Row 4 is therefore the summary of *Pied Piper*. Its files are
`ep_pp.txt` and `logo_pp.tm2` (see
[The narrated episodes](#the-narrated-episodes)).

```mermaid
flowchart TD
    A["dataMenuTick"] --> B{"notice open?"}
    B -- no --> C["move cursor<br/>UP / DOWN"]
    B -- yes --> D
    C --> D{"button"}
    D -->|CIRCLE| E{"notice open?"}
    E -- yes --> F["close notice"]
    E -- no --> G{"row unlocked?<br/>progress >= threshold"}
    G -- no --> H["open notice<br/>group word 3"]
    G -- "row 0" --> I["Memory Code<br/>memoryCodeChapterListInit"]
    G -- "row 1" --> J["model categories<br/>modelListMenuInit"]
    G -- "row 2" --> K["stateIndex 4<br/>Episode I"]
    G -- "row 3" --> L["stateIndex 5<br/>Episode II"]
    D -->|CROSS| M{"notice open?"}
    M -- yes --> F
    M -- no --> N["leave the Data mode"]
```

## The Memory Code

The Memory Code replays cutscenes of the loaded save. It has three levels:
the chapters, the events of a chapter, and the scenes of an event. An event is
a run of scenes that form one story moment. The player can replay a single
scene or a whole event. The replay runs in the real game engine, so a
replayed scene is the scene itself, with its map, its actors and its script.

### The chapter list

`memoryCodeChapterListInit()` builds the chapter list in `gMemoryCodeEventBlockSet` (`0x5FB010`,
0x2000 bytes). The chapter table of `njDataText.bin` has ten rows. A chapter
is listed when its threshold (word 2 of its row) is at most the progress
value. Its label (word 1) is set at x 44 and y 48 + 25 per row, in grey. The
list cursor covers the listed chapters, wrap mode 2, UP and DOWN, and starts
on the row saved in `unk_3E0`. The title box shows the label of Data menu
group 0, which names the Memory Code.

Each listed chapter keeps the row of its own number: the text of chapter 4 is
always on the fifth row. The cursor covers only the first rows, as many as
there are listed chapters. The list therefore works only because the chapters
unlock in order, one after the other. A locked chapter between two unlocked
ones would leave an empty row in the cursor's range and hide the last one.

`memoryCodeChapterListTick()` runs the list. The selected chapter gets the highlight
colour, the others stay grey, and the help sheet shows the chapter's help text
(word 3). The selected row is stored in byte +0x1FF5 of the block
(`gMemoryCodeChapterRow`), and the rest of the Memory Code reads the chapter from
there.

| Button | Sound | Effect |
| --- | --- | --- |
| CIRCLE | 2 | Opens the event screen of the chapter, with the event cursor reset to the top |
| CROSS | 8 | Frees the picture buffers and goes back to the Data menu |
| TRIANGLE | 8 | The same as CROSS |

The rows are drawn by `memoryCodeChapterListFramesDraw()` as 213-pixel framed bars, the
selected one pulsing like the rows of the Data menu.

### The event screen

`memoryCodeEventScreenInit()` builds the event screen. The screen has two windows side
by side and a picture below the left one.

| Part | Position | Contents |
| --- | --- | --- |
| Chapter strip | (16, 47) | A dark box with the chapter name, drawn by `memoryCodeChapterListTitleDraw()` in light grey with a zoom of 14 |
| Event window | (16, 72) | Title text 7, five rows 22 pixels apart from y 88, zoom 13 by 15. Scroll bar at (213, 72), 16 by 142 pixels |
| Scene window | (245, 72) | Title text 8, fourteen rows 22 pixels apart from y 88. Scroll bar at (478, 72), 16 by 340 pixels |
| Picture | (16, 232) | 205 by 179 pixels |

The two windows are plane hosts, the framed list windows of the Database page
(`linedPanelInit`, `listFrameDraw`, see
[List window frames](database-and-segment-file.md#list-window-frames)).
All positions come from `gDataModeLayoutTable`, twenty words at `0x402A58`:

| Words | Values | Used for |
| --- | --- | --- |
| 0, 1 | 16, 47 | Rows of the Data menu, the chapter list and the model categories |
| 2, 3 | 16, 47 | The chapter strip |
| 4, 5 | 16, 72 | The event window and its highlight bar |
| 6 to 9 | 213, 72, 16, 142 | The scroll bar of the event window |
| 10, 11 | 245, 72 | The scene window and its highlight bar |
| 12 to 15 | 478, 72, 16, 340 | The scroll bar of the scene window |
| 16 to 19 | 16, 232, 205, 179 | The picture |

The event screen uses three list cursors. The chapter cursor of the chapter
list stays alive and now listens to L1 and R1 (button pair 2). The event
cursor (`gMemoryCodeEventCursor`, at +0x28 of the block) shows five rows, and
the scene cursor (`gMemoryCodeSceneCursor`, at +0x50) shows fourteen. All
three use wrap mode 2.

### Scene records

The scenes of chapter row `r` are in the sub-table at word `2r + 5` of
`njDataText.bin`. A scene is a record of eight words (0x20 bytes), and the
table ends at the first record that does not start with the bytes `EVE`.

| Word | Field | Meaning |
| --- | --- | --- |
| 0 | magic | The bytes `EVE` and one more byte |
| 1 | event name | A text. Set only on the first scene of an event, which starts a new event |
| 2 | scene name | A text. Every record that has one counts as a scene |
| 3 | type | 0, 1 or 2, the kind of cutscene. It sets the colour of the scene's row |
| 4 | start id | The scene where the replay starts. Also the picture number of the scene |
| 5 | end id | The scene where the replay of this single scene ends |
| 6 | threshold | The progress value that unlocks the event, read on the last scene of each event |
| 7 | picture | The picture number of the event, read on its first scene |

| Type | Row colour | Kind of cutscene |
| --- | --- | --- |
| 0 | 0x80626262 (grey) | The wiki calls the white titles textbox cutscenes |
| 1 | 0x8080781A (blue) | Real-time cutscenes |
| 2 | 0x80105580 (gold) | Pre-rendered cutscenes, which cannot be played in the swimsuit mode |

The colours are packed as alpha, blue, green and red, from the high byte to
the low byte. The kinds come from the Xeno Series Wiki, which describes the
same three colours on the Memory Code screen.

The start id and the end id are the numbers of the game's scenes (the value
slots of the game loop, where a scene id is also the number of a map file).
The start id is the map that the replay loads first. The end id is the scene
whose end finishes the replay. Both are explained in
[Starting a replay](#starting-a-replay).

### Events and how they unlock

`memoryCodeBuildEvents(table)` walks the scene table of the chapter and
groups the records into events. It keeps a running count of scenes. When a
record has an event name, the current scene count is stored as the first
scene of a new event in `slots[]` (at +0x1D88 of the block). When it has a
scene name, the scene count goes up by one. At the end, the total of scenes
is stored after the last event as an end marker. `slots` has room for 20
words. The number of events is kept in `slotCount` (+0x1FF6) and the number
of scenes in `ordinal` (+0x1FF7).

```text
records:   EVE(event A, scene 1) EVE(scene 2) EVE(event B, scene 3) EVE(scene 4) EVE(scene 5)
scene no.        0                    1              2                  3              4
slots[]:   [0] = 0   (event A starts at scene 0)
           [1] = 2   (event B starts at scene 2)
           [2] = 5   (end marker, total scenes)
slotCount = 2, ordinal = 5
event k covers scenes slots[k] to slots[k + 1] - 1
```

`memoryCodeCountUnlockedEvents()` then decides how many events are shown. For each
event it reads the threshold (word 6) of the event's last scene, the record
just before the next event starts. When the progress value reaches it, the
count goes up. The count replaces `slotCount`. The filter only counts, so
the list shows the first events of the chapter, as many as have unlocked.
This again relies on the order of the story: an event unlocks after the last
of its scenes has been seen, and the events of a chapter are seen one after
the other. The Xeno Series Wiki describes the same rule: an event appears
once its last cutscene has been viewed.

Inside a shown event, every scene is listed, whatever its own threshold.

### The two lists

The event window shows the names of the shown events. `memoryCodeEventRowsFill()`
fills its five rows from the event cursor: the event under the cursor is in
the highlight colour 0x80767B5D while the event list has the focus and in
0x80AC5B5A while the scene list has it, the others are grey. The scroll bar
covers the shown events.

The scene window shows the scenes of the selected event. Its first row is a
fixed header with text 10, in 0x80351399. The header stands for the whole
event. The thirteen rows below show the scenes, each in the colour of its
type. The scene cursor therefore has one item more than the event has scenes:
item 0 is the header, item `k` is scene `k - 1`. When the event has more
than 13 scenes, the window scrolls (fourteen visible items, the header row
included). `memoryCodeSceneCursorUpdate()` sets up this cursor whenever the event
changes. It reads the first and the end scene of the event from `slots` into
`seedFirst` and `seedSecond` (+0x1FF0 and +0x1FF2). `memoryCodeSceneRowsFill()`
fills the rows and stores the type of the row under the cursor in `ctlA`
(+0x1FFA), with 0 for the header.

The scene list draws its header at the top of the window at all times, while
the scene rows below it scroll. With the cursor on the header and the window
scrolled down, the window start still moves when UP is pressed, so the
header row stays selected while the scenes scroll back to the top.

The highlight bars are drawn by `memoryCodeEventBarDraw()` and `memoryCodeSceneBarDraw()`.
The list with the focus gets a pulsing bar in 0xE3FF5F, whose alpha follows
`sineWaveMidGet() / 2 + 42`, made of two gradient rectangles. The event list
keeps a static bar in 0xF98980 at alpha 0x4A while the scene list has the
focus, so the player sees which event the scenes belong to.

### Moving around

The event screen has two focus states, kept in `stateA` (+0x1FE0): 1 while
the event list has the focus, 0 while the scene list has it. The frame
callback `memoryCodeEventScreenTick()` asks for the disc every frame. The chapter
switch works at any time, but the event and scene cursors move only while a
disc of the game is in the drive (the answer of the disc check is above 0).
The face buttons wait for one more thing: the picture of the selection must
have been decoded (`jpegDecodeStatus`, byte +0x1FFC of the block).
`memoryCodeEventScreenStep()` handles them.

| Focus | Button | Sound | Effect |
| --- | --- | --- | --- |
| Events | UP, DOWN | 1 | Moves through the events |
| Events | L1, R1 | 1 | Changes the chapter. The event list is rebuilt for the new chapter, with the cursor at the top |
| Events | CIRCLE | 2 | Gives the focus to the scene list |
| Events | CROSS | 8 | Goes back to the chapter list |
| Scenes | UP, DOWN | 1 | Moves through the header and the scenes |
| Scenes | L1, R1 | 1 | Changes the event, the scene list follows |
| Scenes | CIRCLE | 2 | Confirms the selection. The decode phase becomes 2, the disc request |
| Scenes | CROSS | 8 | Gives the focus back to the event list |
| Scenes | SQUARE | 7 | Turns the swimsuit mode on or off, except on a row of type 2 |
| Both | TRIANGLE | 8 | Frees the picture buffers and goes back to the Data menu |

```mermaid
stateDiagram-v2
    [*] --> Events: memoryCodeEventScreenInit
    Events --> Scenes: CIRCLE
    Scenes --> Events: CROSS
    Events --> Chapters: CROSS
    Scenes --> DiscRequest: CIRCLE<br/>eventScreenPhase 2
    DiscRequest --> Scenes: CROSS
    DiscRequest --> Start: right disc<br/>eventScreenPhase 3
    Start --> [*]: memoryCodeStartReplay<br/>stateIndex 3
    Events --> DataMenu: TRIANGLE
    Scenes --> DataMenu: TRIANGLE
```

The key guide follows the focus. Without a cleared save it shows set 2 for
the event list and set 3 for the scene list. With a cleared save,
`memoryCodeKeyGuideUpdate()` shows set 4 or 5 on the scene list (with the
SQUARE entry, text 14 when the swimsuit mode is off, text 15 when it is on)
and set 3 on rows of type 2.

### The pictures

Every event and every scene has a picture, a JPEG file
`jpg\mcimg_NNNN.jpg`, where `NNNN` is the picture number in four digits.
The folder has no language part. `memoryCodePictureSelect()` picks the number:

- While the event list has the focus: word 7 of the event's first scene.
- On the header row of the scene list: the same, word 7 of the first scene.
- On a scene row: word 4 of the scene, its start id.

When the number changes, or when the disc has just become readable,
`memoryCodePictureRead(number)` builds the path in `gMemoryCodePicturePath` from the
prefix `jpg\mcimg_`, the number formatted with `"%04d"` and `".jpg"`. It
clears both picture buffers, clears `jpegDecodeStatus` and queues a read of
the file into the source buffer (`xglCdReadRecordPrepare`, see
[Files and resources](../architecture/files-and-resources.md#reading-a-file)).
When the read is complete, its callback `runJpegDecode()` decodes the file
into the destination buffer with `xglJpegDecode` and sets `jpegDecodeStatus`
to 1. The destination buffer of 0x25000 bytes holds 205 by 179 pixels of 4
bytes each.

`memoryCodePictureDraw()` draws the picture area. With a decoded picture it
uploads the image (`xglDirectQueueLoadImage`) and draws it at (16, 232) over a
black frame 2 pixels larger. Without one it draws three nested frames (black,
the dark brown 0x80562E2D, black) and text 9 in the middle.

### The disc check

The chapters of the Memory Code are spread over the two discs of the game, so
the screen asks for the right disc before a replay. `xglCdDiskCheck()` runs
every frame and its answer goes to `pendingCount`. The answers are described
on [Files and resources](../architecture/files-and-resources.md#disc-identification-and-disc-change).
Chapter rows 0 to 6 need disc 1 (`x3.10`), rows 7 to 9 need disc 2
(`x3.20`). This matches the official split: chapters 1 to 7 on disc 1 and
chapters 8 to 10 on disc 2.

`memoryCodeDiscMessage()` prepares a message box with the title text 17 and
one of these texts:

| Disc check | Chapter rows 0 to 6 | Chapter rows 7 to 9 |
| --- | --- | --- |
| -3, the drive is busy | Text 18 | Text 18 |
| -2, the lid is open | An empty box | An empty box |
| -1, another disc | Text 20 | Text 21 |
| 0, no disc | Text 24 | Text 25 |
| 1, disc 1 | Ready | Text 22 |
| 2, disc 2 | Text 23 | Ready |

The box is drawn every frame while the answer is -3, -1 or 0, so the screen
tells the player at once when no usable disc is in the drive. A disc of the
wrong number is reported only after CIRCLE, in decode phase 2. The draw
callback `memoryCodeEventScreenDraw()` moves the phase from 2 to 3 as soon as the box
reports "ready". In phase 3, `memoryCodeEventScreenTick()` calls `xglCdArcReset()`,
which reloads the archive directories for the disc in the drive, and starts
the replay. CROSS cancels phase 2 while a disc of the game is in the drive.

```mermaid
flowchart TD
    A["CIRCLE on a scene row<br/>eventScreenPhase = 2"] --> B["xglCdDiskCheck<br/>every frame"]
    B --> C{"answer"}
    C -->|"-3, -2, -1, 0"| D["message box<br/>texts 18 to 25"]
    D --> B
    C -->|"1 and chapter row below 7"| E["ready"]
    C -->|"2 and chapter row 7 or more"| E
    C -->|"wrong disc"| F["text 22 or 23"]
    F --> B
    E --> G["eventScreenPhase = 3"]
    G --> H["xglCdArcReset"]
    H --> I["memoryCodeStartReplay"]
```

### The swimsuit mode

The swimsuit mode replays a scene with the party in swimsuits. The Xeno Series
Wiki says it is unlocked by clearing the game and that it cannot be used on
pre-rendered scenes. The code agrees on both points.

- The load step runs `dataModeSwimsuitAllowed()` on the loaded save and stores
  the answer in `swimsuitAllowed`. The function returns the cleared-game flag
  (`gameClearedTest()`). Only with this flag set does the key guide of the
  scene list offer SQUARE.
- SQUARE toggles `swimsuitOn` with system sound 7 on every row whose type is not
  2. The toggle itself does not test the cleared-game flag, only the key guide
  does.
- When the replay starts, the toggle becomes bit 0x1 of
  `gReplayRequest[0]`. `gameStartRequestedMap` turns it into bit 0x01000000
  of the game loop flags. With that bit set, the event loader replaces the
  models of the party members by their alternative costume models, for each
  member whose costume item is owned. The table of models and items is on
  [Cutscenes](../scripting/cutscenes.md#costume-swap).

`dataModeSwimsuitAllowed()` also loops over the items 65 to 74 (0x41 to 0x4A)
of category 2 and item 49 (0x31) of category 8 with `partyOwnsItem`, but it
throws the answers away and returns 1 for every cleared save (0 when the
flag is clear). Items 0x41 to
0x47 of category 2 and item 0x31 of category 8 are exactly the costume items
of the swap table, so the loops look like the remains of a test that once
asked for at least one costume. `masterFlagIsSet()` is a second wrapper of
`gameClearedTest()` that nothing calls.

### Starting a replay

`memoryCodeStartReplay()` prepares the replay and hands over to the game.

1. It saves the window start and the cursor row of the event list
   (`unk_3F4` and `unk_3EC`), so the screen comes back to the same event.
2. With the cursor on the header row, the start id is word 4 of the event's
   first scene and the end id is word 4 of its last scene. With the cursor on
   a scene, the start id is word 4 and the end id is word 5 of that scene.
3. It writes three halfwords at `0x3E46A8`: the swimsuit toggle, the start id
   and the end id.
4. It sets the boot mode `gGameBootMode` to 2, clears the draw callback and
   sets `stateIndex` to 3 and the decode phase to 1.

The source declares the three halfwords in two pieces: `gReplayRequest` in
`src/main/gameLoopRuntime.c` holds the first two, and the third one has the
label `gPreviousPlaceNumbers` in `src/main/gameLoop.c`.

State 3 of the state machine frees the picture buffers, sets the frame rate
to 2 (30 frames per second, the rate of the game) and calls `Game()`. The
game session starts as described on
[Title screen and boot](title-and-boot.md#7-starting-a-session): with boot
mode 2 it skips the synopsis and calls `gameStartRequestedMap()` in
`src/main/gameScene.c`. That function takes the start id as the first map,
restores the loaded save into the game state, resets the battle roster to
entry 1, sets the costume bit when the swimsuit toggle is on and continues in
the normal map load.

The replay then plays like the game itself. Each time the game moves to
another scene, `placeChangeRequest()` in `src/main/gameLoop.c` compares
the scene being left with the end id. When the boot mode is 2 and they are
equal, it ends the session through `gameSceneEndShutdown` instead of
loading the next scene, and `Game()` returns.

Back in state 3, the frame rate returns to 1, the render lock is cleared, the
camera is set back, the Data mode is rebuilt with `dataModeRebuild()` and
new picture buffers, and the event screen opens again with the decode phase
1. In that phase `memoryCodeEventScreenInit()` runs one frame of the event screen and
puts the focus on the scene list, so the player is back on the scene that was
just replayed.

```mermaid
sequenceDiagram
    participant MC as Memory Code
    participant SM as dataModeStateMachine
    participant G as Game()
    participant GS as gameStartRequestedMap
    participant GL as placeChangeRequest
    MC->>MC: memoryCodeStartReplay<br/>flags, start id, end id
    MC->>SM: stateIndex = 3, boot mode 2
    SM->>G: frame rate 2, Game()
    G->>GS: boot mode 2
    GS->>GS: map = start id<br/>restore the save<br/>costume bit
    loop each scene change
        G->>GL: leave scene
        GL-->>G: next scene, or end when<br/>the scene left = end id
    end
    G-->>SM: return
    SM->>MC: rebuild, memoryCodeEventScreenInit<br/>scene list focus
```

## The narrated episodes

Rows 2 and 3 of the Data menu play the narrated summaries of the first two
games of the series. The player itself is `narrEvPlayEpisode(episode)` in
`src/main/NarrEv.c`: still pictures that fade over a black screen while a
narrator speaks and the text appears line by line. It is described on
[Cutscenes](../scripting/cutscenes.md#narrated-events). The Data mode only
starts it and takes over again afterwards.

| Data menu row | State | Episode | Script | Logo |
| --- | --- | --- | --- | --- |
| 2 | 4 | 0 | `mnu/pse/episode1.txt` | `logo_ep1.tm2` |
| 3 | 5 | 1 | `mnu/pse/episode2.txt` | `logo_ep2.tm2` |
| none | 6 | 3 | `mnu/pse/ep_pp.txt` | `logo_pp.tm2` |

When the player picks row 2 or 3, `dataMenuTick()` prepares the
memory with `poolInit(0xE00000, 0x1200000)`, clears the read queue and the
load tables, clears the draw callback of the game loop and sets the state.
The state handler then does the following.

1. It clears word 17 of `gRenderStateBlock`, the draw hook of the Data mode,
   so that nothing of the Data mode is drawn during the episode.
2. It plays the episode. `narrEvPlayEpisode` returns when the show is over.
3. It puts `dataModeDraw` back into the draw hook and rebuilds the Data mode
   with `dataModeRebuild()` (states 4 and 5 only), which also makes the
   Data menu the frame callback again. It sets `stateIndex` to 2 and the slow
   pad repeat.
4. It calls `tuSceneSetupPoll()` once. The function takes a new pad snapshot.
   When CROSS or TRIANGLE was just pressed, it rebuilds the mode a second
   time, selects the Data menu and clears the help sheet. Otherwise the
   handler sleeps for one frame. In both cases the next pass of the state
   machine runs state 2, so the Data menu is back on screen right after the
   episode.

State 6 skips the rebuild in step 3, so after the third episode the screen
would keep the frame callback it had before. Since no row of the Data menu
leads to state 6, this difference never shows. The "pp" of `ep_pp` is
*Pied Piper*: the fifth `TOP` record of `njDataText.bin`, the row that would
lead to state 6, is "Pied Piper" with the help text "View summary of Pied
Piper." The files of this episode are placeholders. `ep_pp.txt` is headed, in
Japanese, "sample synopsis script" and shows three cuts of the
picture `haikei.tm2` with the message file `test.mes`. `logo_pp.tm2` is a
copy of the Episode I logo with its Japanese subtitle, and `mnu\pse\us\PP.mes`
holds test texts in Japanese.

## The model viewer

Row 1 of the Data menu opens the model viewer. It shows the 3D models of the
game one at a time on a backdrop picture, lit by fixed lights, with a free
camera. The models come in three lists. The labels of the lists are texts of
`MVtext.bin` and are not in the code. A model appears in its list once the
save has reached its threshold, or once the party owns the item that belongs
to it. All of it is in `src/main/modelViewer.c`, plus the menu functions
`modelListMenuInit`, `modelListMenuTick`, `modelListInit`, `modelListTick`, `modelViewerScreenInit`, `modelViewerScreenUpdate`
and `modelViewerScreenDrawTick` and `modelViewerScreenUpdateTick` in `src/main/dataMode.c`.

### Opening

When the player picks row 1, `dataMenuTick()` calls
`poolInit(0xE00000, 0x1200000)`, clears the read queue and the load tables
and runs `modelListMenuInit()`. That function starts with
`modelViewerEnter(progress)`:

1. The state block `gModelViewerStateBlock` (`0x6052A0`, 0x1E60 bytes) is
   cleared, and bit 0x400 of the game loop flags is cleared.
2. `modelViewerTextFileOpen()` allocates 0xC800 bytes and loads the file with key
   `0x0900000B` into it, `mnu\<language>\MVtext.bin`. Its handle is kept in
   `textFileHandle` (+0x1740).
3. `modelViewerBuffersAlloc()` allocates three blocks: 0x190000 bytes for a model
   pack, 0x214000 bytes for a motion pack and 0x7800 bytes for a face
   motion file.
4. The backdrop picture `wall.jpg` (key `0x0900000C`) is decoded into a new
   pool block of 0xE0000 bytes, 512 by 448 pixels, with `xglJpegLoadDecode`.
   The pool block is the word `gVmHandle`.
5. `modelViewerRecordsCount()` counts the model records of the three lists,
   and `modelViewerBuildLists()` decides which of them are offered (below).

`modelViewerShutdown()` undoes all of this when the player leaves the model
viewer: it sets bit 0x400 of the loop flags again, frees the file, the three
buffers and the backdrop, releases every actor and lets the pool report its
blocks (`poolBlockWalkReport`).

### MVtext.bin

`MVtext.bin` is a table of words like `njDataText.bin`. Word `2t + 1` (`t` = 0
to 2) holds the offset of model list `t`, and word 7 the offset of a text
table. `modelViewerTextGet(n)` returns text `n` of that table.

| Text | String in the file | Used for |
| --- | --- | --- |
| 0 | "LIST" | Title of the model list window |
| 1 | "DETAILS" | Title of the description window |
| 2 | "No. " | Prefix of the model number, put in front of the number |
| 3, 4, 5 | "Characters", "Machines", "Enemies" | Labels of the three model lists, also the title box in the list |
| 6 to 9 | "Left analog stick", "Right analog stick", "Directional buttons", "SELECT button" | Titles of the four help panels |
| 10 to 13 | "Rotate Camera", "Zoom In/Out", "Up/Down", "Reset Camera" | Texts of the four help panels |
| 14 + list | "CHARACTERS", "MACHINES", "ENEMIES" | Caption of the header strip above the model |

A model list is a run of records of twelve words (48 bytes), ending at the
first record that does not start with `MVD`. `modelViewerRecordRead(out, list, index)`
copies one record into nine words.

| Word | Field | Meaning |
| --- | --- | --- |
| 0 | magic | `MVD` and one more byte |
| 1 | `flagIndex` | Index of the model's seen flag in `gModelViewerSeenFlags` |
| 2 | number | The model number shown in the header strip |
| 3 | name | The name of the model (text) |
| 4 | description | The description shown in the side window (text) |
| 5 | `mode` | Threshold: the progress value that unlocks the model. 512 means that an item unlocks it |
| 6 | key | Resource key of the model, the row of `gModelViewerKeyTable` to use |
| 7 | `category` | Item category for a threshold of 512 |
| 8 | `itemId` | Item number for a threshold of 512 |
| 9 to 11 | | Not read |

### Which models are offered

`modelViewerBuildLists()` fills the table `listEntries` (+0x1270 of the state
block, 300 words for the three lists, 100 per list) with the indexes of the
offered records. It keeps a record when one of these holds:

- Its threshold is between 0 and the progress value. The seen flag (bit 0x02
  of `gModelViewerSeenFlags[flagIndex]`) is set.
- Its threshold is 512 and `partyOwnsItem(category, item)` finds the item in the
  inventory or on a character. The seen flag is set.
- Its threshold is 512 and the seen flag is already set.

A negative threshold, or a threshold above the progress value other than 512,
hides the record. The record counts of the three lists are stored after the
grid in `listEntries[300..302]` and the kept counts in `listEntries[303..305]`.
`listEntries[306]` and `listEntries[307]` hold the number and the name of the
current model for the header strip. The source gives the kept counts a
second name, `gModelViewerListCounts`, defined in `src/main/dbEntryList.c`, and the
category menu reads them through `modelViewerListCountGet(list)`.

The seen flags `gModelViewerSeenFlags` (256 bytes at `0x402B38`, defined in
`src/main/dataMode.c`) are part of the save image, together with the flag
bytes of the Database (see
[The Database and the Segment File](database-and-segment-file.md#the-flag-tables-in-the-save)).
The load step of the Data mode clears them, and loading a save brings back
the flags of that save. During play, the script native `modelviewer.setFlag`
marks a model as seen, described on
[The Database and the Segment File](database-and-segment-file.md#modelviewersetflag).
A model with the threshold 512 is therefore offered when the loaded save owns
its item, or when a script has marked the model in that save. The flags that
`modelViewerBuildLists` sets itself last only until the next save is loaded,
because the Data mode never writes a save.

```mermaid
flowchart TD
    A["MVD record"] --> B{"threshold<br/>0 to progress?"}
    B -- yes --> K["keep<br/>set seen bit 0x02"]
    B -- no --> C{"threshold<br/>= 512?"}
    C -- no --> H["hide"]
    C -- yes --> D{"partyOwnsItem<br/>(category, item)"}
    D -- owned --> K
    D -- "not owned" --> E{"seen bit<br/>already set?"}
    E -- yes --> K2["keep"]
    E -- no --> H
```

### The menus

`modelListMenuInit()` builds a menu of three rows, one per list, with the
labels 3 to 5 of `MVtext.bin` at the same positions as the rows of the Data
menu. A list with kept models is grey and can be opened, an empty list is
dark. The cursor (`gModelListMenuState`, `0x5FD010`) starts on the list chosen
last time. The title box shows the label of Data menu group 1, and the key
guide uses set 7.

| Screen | Button | Sound | Effect |
| --- | --- | --- | --- |
| List menu | CIRCLE | 2 | Opens the model list, when it has models. An empty list plays sound 3 |
| List menu | CROSS, TRIANGLE | 8 | Closes the model viewer (`modelViewerShutdown`) and goes back to the Data menu |
| Model list | UP, DOWN, LEFT, RIGHT | 1 | Moves through the models, LEFT and RIGHT by a page of fifteen |
| Model list | L1, R1 | 1 | Changes the list |
| Model list | CIRCLE | 2 | Shows the model (`modelViewerScreenInit`) |
| Model list | CROSS | 8 | Closes the model viewer and goes back to the list menu, which opens it again |
| Model list | TRIANGLE | 8 | Closes the model viewer and goes back to the Data menu |
| Model | L1, R1 | 1 | Shows the previous or the next model of the list |
| Model | SQUARE | 4 or 5 | Shows or hides the help panels (sound 4 to show, 5 to hide) |
| Model | SELECT | | Puts the camera back to its start position |
| Model | CROSS | 8 | Back to the model list |
| Model | TRIANGLE | 8 | Closes the model viewer and goes back to the Data menu |

The model list (`modelListInit` and `modelListTick`) is built by
`modelViewerPlanesSetup()` and filled by `modelViewerListRefresh()`. It has two
windows, laid out from `modelViewerLayout` (twenty floats at `0x407990`).

| Part | Position | Contents |
| --- | --- | --- |
| List window | (13, 47) | Title text 0, fifteen rows 22 pixels apart from (27, 64), zoom 15. The selected name is in (0xBA, 0xF7, 0xEC), the others in (0x65, 0x65, 0x65) |
| Highlight bar | Row of the cursor | A pulsing bar in 0xE3FF5F, 80 and then 210 pixels wide |
| Scroll bar | (303, 47) | 16 by 362 pixels, for 15 visible rows |
| Description window | (327, 47) | Title text 1, the description of the selected model at (336, 64) in light grey, zoom 13, seven lines |

The cursor of the list is the record `modelCursor` (+0x1210 of the state
block): fifteen rows, UP and DOWN, LEFT and RIGHT for pages. Its window start,
its row and its position are copied into the state block every frame, so the
list keeps its place when the player comes back from a model. When the list
changes, `modelViewerListSet(list)` clears the fifteen rows and puts the cursor
back to the top.

### The model key table

The resource key of a model (word 6 of its record) names a model file.
`modelViewerFindKeyRow(key)` looks the key up in `gModelViewerKeyTable` (`0x4040A0`), a
table of 718 rows of five words followed by a zero row. A key that is not in
the table finds the zero row.

| Word | Field | Meaning |
| --- | --- | --- |
| 0 | key | The model key, a model file of the `0x0200xxxx` records |
| 1 | `motionKey` | The motion key. Either a motion pack of `pac\cf\` or `pac\bat\` (keys `0x0300xxxx` and `0x0301xxxx`), a motion file of `jpg\` (keys `0x0A00xxxx`, the `mv_*.xap` files), or 0 for none |
| 2 | `faceKey` | The face motion key, a `C3_*.fap` file of `jpg\` (keys `0x0A00xxxx`), or 0 |
| 3 | `distanceFactor` | A float that scales the start distance of the camera, 0 for 1.0 |
| 4 | `baseY` | A float that lowers the model, in model units |

The folders and the meaning of the key ranges are described on
[Files and resources](../architecture/files-and-resources.md#the-key-table).
The 718 rows cover these model groups:

| Key range | Folder | Rows | Contents |
| --- | --- | --- | --- |
| `0x0200xxxx` | `mdl\chr\pc\` | 72 | The party and their costumes |
| `0x0201xxxx` | `mdl\chr\npc\` | 83 | Story characters |
| `0x0204xxxx` | `mdl\obj\` | 389 | Field objects |
| `0x0205xxxx` | `mdl\ene\` | 158 | Enemies |
| `0x0206xxxx` | `mdl\rob\pcr\` | 6 | The E.S. of the party |
| `0x0207xxxx` | `mdl\rob\npr\` | 6 | Other robot models (`M3npcr*`) |
| `0x0208xxxx` | `mdl\etc\` | 4 | Other models |

Of the 718 rows, 338 have a motion key (25 of them a single `jpg\` motion
file), 43 have a face motion key, and 15 carry one or both floats. The
floats are listed here because they show which models needed a correction.

| Key | Distance factor | Lowered by |
| --- | --- | --- |
| `0x02060001` | 0.8 | |
| `0x02050008` | 1.4 | 1.0 |
| `0x0205002B` | | 1.0 |
| `0x02050037` | | 1.0 |
| `0x02050048` | 1.5 | |
| `0x0205004A` | | 13.0 |
| `0x0205004C` | 1.5 | |
| `0x02050055` | | 0.5 |
| `0x02050057` | | 0.5 |
| `0x02050075` | | 13.0 |
| `0x02050076` | | 13.0 |
| `0x0205007C` | 0.8 | -1.0 |
| `0x0205007F` | 0.8 | |
| `0x0205008F` | 0.6 | -10.0 |
| `0x02050093` | 1.5 | 10.0 |

The face motion key is used only for the 47 models listed in `gModelViewerFaceModels`
(`0x4078D0`): 27 party models (`0x0200002C` to `0x02000047` without
`0x02000045`), 19 story characters (`0x02010041` to `0x02010053`) and one E.S.
model (`0x02060006`). `modelViewerHasFaceMotion(key)` tests the list. The other models
get the shared facial motion file `gCharacterFaceTable` (`0x31A5C0`).

### Loading a model

`modelViewerScreenInit()` opens the model screen. `modelViewerShowInit()` allocates an
actor (`XenoActorAlloc`), marks the viewer as ready, saves the camera of the
studio (`modelViewerCameraSave`: a copy of the whole camera, then the camera's
state and pad port are cleared and `sdvStoreValue(1)` runs), sets up the
viewer camera, reads the record of the selected model and calls
`modelViewerModelLoad()`. The model cursor switches to L1 and R1 without
page jumps. The effect system is reset and set to scene mode 2
(`sefSetSceneMode(2)`, see [Effects](../libraries/sef.md)). The key guide uses
set 9 and the help panels start hidden.

`modelViewerModelLoad()` clears the resource links of the actor (slots 0,
1, 2, 4, 9 and 11), looks the model key up in the key table and starts a
chain of loads. Each load is an `xcLoadFile` with a completion callback
(see [Files and resources](../architecture/files-and-resources.md#loading-by-key)),
and each callback writes the next step into `loadStage` (+0x1E28):

| Mode | Meaning | Set by |
| --- | --- | --- |
| 0 | Nothing loading | `modelViewerModelLoad` |
| 1 | The model pack is loading into the 0x190000 buffer | `modelViewerModelLoad` |
| 2 | The face motion is loading into the 0x7800 buffer | `modelViewerOnModelLoaded`, when the model has a face key |
| 3 | The motion is loading into the 0x214000 buffer | `modelViewerOnModelLoaded` or `modelViewerOnFaceLoaded`, when the model has a motion key |
| 4 | Everything is in memory | Any of the callbacks, `modelViewerLoadCheckDone` when the read queue is down to one entry, or at once when a load cannot start |

The three loads are queued one after the other in the same call, and the
callbacks only report which one is still missing. A key of 0 or a negative
key loads nothing and leaves the screen empty. A key that is not in the
table moves straight to mode 4.

```mermaid
stateDiagram-v2
    [*] --> Mode1: modelViewerModelLoad<br/>model pack queued
    Mode1 --> Mode2: model loaded,<br/>face key set
    Mode1 --> Mode3: model loaded,<br/>motion key set
    Mode1 --> Mode4: model loaded,<br/>nothing else
    Mode2 --> Mode3: face loaded,<br/>motion key set
    Mode2 --> Mode4: face loaded
    Mode3 --> Mode4: read queue drained
    Mode4 --> Shown: modelViewerTryStart<br/>link, start
    Shown --> Mode1: L1 or R1<br/>another model
```

Every frame, `modelViewerRefresh()` draws the backdrop (`xglImageUploadHalves`
uploads `wall.jpg` in two halves and draws it as a sprite over the whole
screen) and then either shows the model or waits for mode 4. In mode 4,
`modelViewerTryStart()` runs `modelViewerResourcesLink()`, sets `started` and calls
`modelViewerStart()`.

`modelViewerResourcesLink()` connects the loaded files to the actor. The model pack
holds four parts, whose offsets are in its header: the model (`.pxy`), its
textures (`.txy`), its skeleton (`.xhr`) and its effect points (`.epf`). They
go into the resource links 0, 1, 2 and 11 of the actor (see
[Actors](../libraries/actors.md)). The face link 9 gets the loaded face file
or the default table. A motion pack holds a motion table and an effect file:
the table goes into link 4, and the effect file is registered and spawned on
the actor with `srsStartResourceLoad` and `sefSpawnEffectFromRequest`, so the
model shows its attached effects. A single `jpg\` motion file (key above
`0x09FFFFFF`) goes into link 4 as it is.

The link step also measures the model. It reads the bounding vector at offset
160 of the model file and takes the largest of its three values as the
model's height (`modelHeight`, +0x1790). The vertical value of the vector is
kept as well (`bounds`, +0x1780), and the camera uses it.

`modelViewerStart()` finishes the setup:

1. `modelViewerActorSetup()` picks the light set, copies the lights into the actor,
   places the actor at x = 0 and z = 0, with y = -height / 2 - baseY so that
   the middle of the model sits at the origin, sets motion 0
   (`XenoActorSetMode(actor, 0)`), turns off its shadow and sets draw flags
   0x80000008, and rebuilds its buffers and its physics bodies.
2. The actor runs one update, the frame rate becomes 2 (30 frames per
   second) and the camera is placed.

From then on, `modelViewerRefresh()` updates the camera, checks L1 and R1,
runs the effects (`sefFrameUpdate`), and updates and draws the actor with
`XenoActorDoit` and `XenoActorDisp`.

`modelViewerActorRefresh()` handles L1 and R1. When the model cursor has
moved, it releases the effects and the actor of the old model, allocates a new
actor, reads the new record, stores its number and name for the header strip
and starts the load chain again. `modelViewerActorRelease()` is the way out (CROSS
or TRIANGLE): it releases the effects and the actor, clears `started` and
`ready`, restores the saved camera and sets the frame rate back to 1.

### Lights

`modelViewerLightSetLoad(scene)` builds one of two light sets and loads it into the
model renderer with `pxyModelRenderStateLoadLight`. List 0 uses the second
set, lists 1 and 2 use the first. Each set has up to six directional lights,
given as colour and two angles (turned into a direction vector by
`cfeDirectionFromAngles`), two ambient colours and a view direction. The
point lights are all zero.

| | First set (lists 1 and 2) | Second set (list 0) |
| --- | --- | --- |
| Light 0 | Grey 0.93, angles 5.6636 and 0.643195 | Grey 0.71, angles 6.060427 and 0.194808 |
| Light 1 | Grey 0.32, angles 4.901373 and 0.258952 | Grey 0.5, angles 2.356194 and 1.303755 |
| Light 2 | Grey 0.3, angles 5.585046 and 4.037010 | Grey 0.37, angles 0.296266 and 3.786631 |
| Light 3 | Off | Grey 0.15, angles 0 and 5.683984 |
| Lights 4, 5 | Off | Off |
| Ambient | 0.16, lower 0.19 | 0.2, lower 0.22 |
| View direction | 1.5707964, 0 | 1.5707964, 0 |

All colours are grey (the same value for red, green and blue). The second
set has a fourth light and a stronger ambient light. List 0 also gets the
pitch limit of the camera (below), so list 0 is lit and framed differently
from the other two. Which list holds which models is a property of
`MVtext.bin`.

### The camera

`modelViewerCameraInit()` derives everything from the height of the model.
The scale is `height / 1.7`, so a model of 1.7 units (the height of a person)
has the scale 1. The camera starts on the z axis at the distance
`7 * scale * factor`, where the factor is word 3 of the key table row (1.0
when it is 0), and at the height `0.2 * scale`, looking at the origin. The
field of view is 0.34906587 radians (20 degrees). The zoom step is
`0.001 * scale`.

`modelViewerCameraUpdate()` runs every frame. Its input is the menu pad
snapshot (`menuPadGet()`).

| Input | Effect |
| --- | --- |
| Left stick, horizontal | Turns the camera around the model (yaw), 0.001 radians per frame per unit of the stick value |
| Left stick, vertical | Tilts the camera (pitch) at the same rate |
| Right stick, vertical | Moves the camera nearer or farther, by the stick value times the zoom step |
| D-pad UP and DOWN pressure | While the right stick is centred, moves the camera height, by the pressure value times the zoom step |
| SELECT | Puts the camera back to its start position |

Both angles wrap around between 0 and 2π. For list 0, the pitch may not
enter the band between 0.69813174 and 2.443461 radians (40 to 140 degrees):
a stick push that would enter it puts the angle back on the edge. The height
offset is kept between minus and plus half the vertical size of the model.

The height input is the halfword at `0x4B34AE`, which the source calls
`gPad0VerticalPressure`. It is the vertical pressure value of the pad record
of controller 0 (offset +0x3E, DOWN pressure minus UP pressure, see
[The graphics library](../libraries/xgl.md#the-pad-record)). It moves the
camera only on a controller with pressure-sensitive buttons in analog mode.

Each frame the camera position is computed as a rotation of the vector
(0, 0, distance) by the yaw and the pitch, plus the height offset. The camera
then must stay outside a sphere around the model, of radius
`(height + 0.7 * scale) / 2`. When the camera comes closer than that, the
code casts a ray from the camera position along the line through the centre
of the sphere with `raySphereHit`, puts the camera on the hit point
nearest to it, pushes it out by a factor of 1.005 and takes the new distance
as the zoom value. The
camera and its target are finally raised by half the vertical size of the
model. At the same time the actor is put at the height `-baseY`. The setup
placed it half a model lower instead, so after the first camera update the
camera, not the model, is moved up to look at the middle of the model.

`raySphereHit(hit, origin, direction, centre, radius)` is the usual ray
and sphere test. It normalises the direction, takes the vector from the
centre to the origin (a subtraction done on the vector unit), and solves
`t² + 2bt + c = 0` with `b` the dot product of that vector and the
direction and `c` its squared length minus the squared radius. A negative
discriminant means no hit. Otherwise it takes the root nearer to zero and
returns the point `origin + t * direction`.

```mermaid
flowchart TD
    A["modelViewerCameraUpdate"] --> B{"SELECT pressed?"}
    B -- yes --> C["reset angles,<br/>distance, height"]
    B -- no --> D
    C --> D["yaw += left stick X * 0.001<br/>pitch += left stick Y * 0.001<br/>wrap 0 to 2π"]
    D --> E{"list 0?"}
    E -- yes --> F["keep pitch out of<br/>40 to 140 degrees"]
    E -- no --> G
    F --> G["distance += right stick Y * step"]
    G --> H["position = rotate(0, 0, distance)"]
    H --> I{"right stick Y = 0?"}
    I -- yes --> J["height -= pressure * step<br/>clamp to half the model"]
    I -- no --> K
    J --> K["position.y += height"]
    K --> L{"closer than the<br/>model sphere?"}
    L -- yes --> M["raySphereHit<br/>push out by 1.005"]
    L -- no --> N
    M --> N["raise camera and target<br/>by half the model"]
```

### Panels

`modelViewerUpdate()` draws the panels over the model. `modelViewerCountersDraw()` draws
the header strip across the top: a dark box of 417 by 47 pixels at (13, 47)
with the caption `14 + list` of `MVtext.bin` in its top line and the model
name at (22, 69), and a second box of 74 by 47 pixels at (426, 47) with the
model number, written as text 2 followed by the number in `"%d"`. Both boxes
have the tint (27, 28, 32) and the same look as the header of the Database
entry viewer.

When the help is shown, `modelViewerTitlesDraw()` draws four plane hosts in the
left column, from (13, 94) and 60 pixels apart. Each has a title (texts 6 to
9) and a text (texts 10 to 13), and its height follows the number of lines
of its text (`njStringCountLines`).

### Unused parts of the viewer

The file holds two functions for playing motions that nothing calls.
`modelViewerMotionStep()` steps a motion number from 0 to 11 with UP and
DOWN, wrapping at both ends. `modelViewerMotionApply()` copies it to the
requested motion when CIRCLE is pressed, falls back to motion 0 when the
current motion has ended, and starts a changed motion with
`XenoActorSetMode`. The refresh copies the requested motion into the current
one every frame, so the fields are kept up to date even without a caller.
Together they describe a motion selector for the viewer that the game does
not offer. `modelViewerActorDrawOnFlag()` (draws the actor when `started` is set)
and `modelViewerNoop()` (empty) have no callers either.

## The Database entry list

The Database is the in-game encyclopedia of the main menu. Its screen, its
data file, its categories and the flags that unlock its entries are described
on [The Database and the Segment File](database-and-segment-file.md#the-database-screen).
That screen has four states, and the last two are in the files of this page:
the list of the entries of one category in `src/main/dbEntryList.c`, and the
viewer of one entry in `src/main/dbEntryViewer.c`. Both files belong
to the Database screens.

### The context seen from the list

Both screens work on the Database context `gDatabaseContextBlock` (`0x5F0730`,
described on
[The Database and the Segment File](database-and-segment-file.md#the-context-block)).
`databaseEntryListEnter()` in `src/main/databaseScreen.c` opens the entry list:
it stores the address of the context in `gDbEntryListContext` (the first word
of `gDbEntryListState`, `0x607100`) with `dbEntryListContextSet`, builds the list
with `dbEntryListInit()`, `dbEntryListRefresh()` and `dbEntryListUpdate()`,
and installs `databaseEntryListUpdate` and `databaseEntryListDraw` as the update and
draw functions of the screen. The update calls `dbEntryListUpdate()`, and the
draw calls `dbEntryListDraw()`.

`src/main/dbEntryList.c` declares the context as a `DbContextListView` whose
`frames` table starts at +0x08 with a stride of 0x24 bytes. The bank records
of the context start at +0x14, so `frames[b]` and `frames[b + 1]` both overlap
bank record `b`. The fields line up as follows.

| `DbContextListView` field | Context offset | Meaning |
| --- | --- | --- |
| `unmodeled_0000[0]` | +0x000 | Total percentage over all banks |
| `frames[b].unlockedBefore` | +0x018 + 0x24b | Unlocked entries in the banks before bank `b` |
| `frames[b].entryRow`, `entryPosition`, `windowStart` | +0x01C to +0x024 + 0x24b | The saved cursor of bank `b`: cursor row, position, window start |
| `frames[b + 1].entryCount` | +0x02C + 0x24b | Unlocked entries of bank `b` |
| `frames[b + 1].percent` | +0x030 + 0x24b | Percentage of bank `b` |
| `currentBank` | +0x44C | The bank under the category cursor |
| `entryPositionCopy` | +0x450 | Position of the entry cursor inside the bank |
| `categoryRow` | +0x458 | Cursor row of the category list |
| `categoryPosition` | +0x45C | Position in the category list |
| `categoryWindowStart` | +0x460 | Window start of the category list |
| `entryRow`, `entryPosition`, `windowStart` | +0x464 to +0x46C | The entry cursor: row, position, window start |
| `helpText` | +0x494 | The help text of the screen |
| `entryName` | +0x498 | The name of the entry under the cursor |
| `listedBanks[30]` | +0x4A0 | The listed banks in order (`listedSlots`) |
| `recordPlacements[1024]` | +0x518 | Bank and record index per entry number (`recordPlacements`), followed by `flagPlacements` |
| `placedRecords[1024]` | +0x1518 | Entry numbers of the unlocked entries, bank after bank (`placedRecords`) |

### Building the list

`dbEntryListInit()` builds three framed windows from
`gDbEntryListLayout`, 42 floats at the end of the file.

| Window | Position | Contents |
| --- | --- | --- |
| Entry list | (13, 47) | Title text 1 of the Database text table, level 290, fifteen rows at (27, 64) and then every 22 pixels, zoom 15 |
| Text window | (327, 47) | Title text 0, level 172, the short text of the entry at (336, 64) in light grey (196, 196, 196), zoom 13, seven lines, 170 pixels wide |
| Summary window | (327, 333) | Two rows, level 172, for the percentages |
| Scroll bar | (303, 47) | 16 by 362 pixels, for fifteen visible rows |

It then sets up two list cursors in `gDbEntryListCursorSet`. The first one,
`gTimingWindowCounter`, is the category cursor. It uses L1 and R1 (button
pair 2), wrap mode 2, and a window of at most ten categories over the listed
banks. The second one, `gTimingRowCounter`, is the entry cursor: UP and DOWN,
fifteen rows, wrap mode 2, and page jumps from LEFT and RIGHT or the right
stick (source 3). The shared sine waves are reset to phase 96, so the
highlight bar starts at a known brightness.

The category cursor is the same as the one of the category list, which keeps
its row and window start in the context. Its position therefore starts on
the category the player opened, and L1 and R1 move to the previous or the
next listed category without leaving the screen.

### One frame of the list

`dbEntryListUpdate()` runs every frame.

1. The category cursor steps. Its window start and row are stored in the
   context, and their sum selects the bank through `listedSlots`.
2. The entry cursor of that bank is read from its bank record. When the bank
   is not the one shown in the frame before (`gDbEntryListShownBank`), the entry
   cursor is set up again with the bank's entry count and saved cursor, and
   the fifteen row strings are cleared.
3. The entry cursor steps and its row, position and window start are written
   back into the context and into the bank record. Every category therefore
   remembers its own cursor for as long as the context lives.
4. The visible rows are filled. Row `i` shows the entry at position
   `windowStart + i` of the bank: its entry number is
   `placedRecords[placedBefore + windowStart + i]`, its record index comes from
   `recordPlacements`, and `databaseRecordLoad` copies the record into
   `entryRecords[i]`. The row string gets the name of the entry, in the
   highlight colour 0x80767B5D for the cursor row and in grey 0x80626262 for
   the others.
5. Each row also gets a tier number from the flag byte of its entry
   (`gDatabaseEntryFlags`): 3 when bit 0x08 is set, 2 for bit 0x04, 1 for
   bit 0x02, else 0.
6. The text window shows the short text of the highest unlocked tier of the
   entry under the cursor. The record holds one short text per tier at
   +0x24, +0x28 and +0x2C of the copied record.
7. The help text (`helpText`) becomes the text at +0x00 of the bank record,
   the title text of the category, and `entryName` the name of the entry
   under the cursor.

`dbEntryListRefresh()` does the same as steps 2, 4, 5 and 6 without moving the
cursors. It runs only once, when the list opens.

`dbEntryListDraw()` draws the screen.

1. The frame of the entry list.
2. When the bank has entries, the highlight bar of the cursor row: two
   gradient rectangles in 0xE3FF5F, the first 80 pixels wide and the second
   up to 290 pixels, with an alpha that pulses with `sineWaveMidGet() / 2 + 42`.
3. The fifteen row strings, the text window and the summary window.
4. In the summary window, Database texts 3 and 4 right-aligned in dark brown
   (0x80562E2D), and after them in grey the percentage of the bank and the
   total percentage, each followed by a "%" string. The percentages are those
   of the bank scan, so they count unlocked entries.
5. The scroll bar of the entry list.
6. A label beside each visible row from `scaleRecordDrawLabel`, which marks
   new and updated entries with a fading text (see
   [Entry flag bytes](database-and-segment-file.md#entry-flag-bytes)).

```mermaid
flowchart TD
    A["dbEntryListUpdate"] --> B["category cursor step<br/>L1 / R1"]
    B --> C["bank = listedSlots<br/>[start + row]"]
    C --> D{"bank changed?"}
    D -- yes --> E["entry cursor from the<br/>bank's saved cursor"]
    D -- no --> F
    E --> F["entry cursor step<br/>UP / DOWN, pages"]
    F --> G["save cursor into<br/>the bank record"]
    G --> H["load up to 15 records<br/>placedRecords, recordPlacements"]
    H --> I["tier per row<br/>flag bits 8, 4, 2"]
    I --> J["short text of the<br/>cursor entry's tier"]
```

The buttons CIRCLE (open the entry), CROSS (back to the category list) and
TRIANGLE (leave the Database) are handled by `databaseEntryListUpdate` and the
screen around it, described on
[The Database and the Segment File](database-and-segment-file.md#four-states).

## The Database entry viewer

`databaseEntryViewerEnter()` in `src/main/databaseScreen.c` opens the viewer of
the entry under the cursor. It stores the context in the first word of the
viewer block with `panelStateWordSet`, resets the viewer with
`panelStateReset()`, loads the entry with `dbEntryViewerRefresh()`, runs one
`dbEntryViewerUpdate()`, and installs `databaseEntryViewerUpdate` and
`databaseEntryViewerDraw` as the update and draw functions. The draw function
calls `panelDrawKeepFontColor()`, which draws the viewer and puts the font
colour back.

### What an entry shows

The viewer shows one entry of the Database. It has four parts.

| Part | Position | Contents |
| --- | --- | --- |
| Header | (16, 47), a box 413 pixels wide and a second box at (429, 47) | The name of the entry at (25, 69), the label of its type above it, and the entry number at (440, 60) |
| Text box | (16, 94), 471 by 194 pixels | The long text of the highest unlocked tier, seven lines at (24, 103) |
| Link window | (13, 301) | Up to five links to other entries, rows at (20, 315) and then every 18 pixels |
| Picture | (289, 288), 211 by 134 pixels | A picture of the entry |

All positions come from `gPanelLayoutValues`, sixteen floats:
{16, 47, 13, 301, 20, 315, 20, 333, 20, 351, 20, 369, 20, 387, 289, 288}.

The tier of the entry decides which text and which picture are shown. It is
read from the flag byte of the entry: tier 0 when bit 0x02 is set, 1 when
bit 0x04 is set, 2 when bit 0x08 is set, the highest bit winning. The same
entry therefore grows as the story goes on: its text and its picture are
replaced by longer versions, and its links change.

### The viewer block

The viewer keeps its state in `gPanelStateWord`, a static block from
`0x6044D0` to `0x6052A0`. Its first part holds a copy of the record of the
entry, made by `databaseRecordLoad` (the copied record is described on
[Banks and DBF records](database-and-segment-file.md#banks-and-dbf-records)).

| Offset | Size | Meaning |
| --- | --- | --- |
| +0x000 | 4 | Address of the Database context |
| +0x004 | 0xC8 | The copied record of the entry |
| +0x008 | 4 | Record +0x04: the entry number |
| +0x00C | 4 | Record +0x08: the type of the entry in the first list |
| +0x010 | 4 | Record +0x0C: the help text of the entry |
| +0x018 | 4 | Record +0x14: the name of the entry |
| +0x01C to +0x024 | 12 | Record +0x18 to +0x20: the picture number of each tier |
| +0x034 to +0x03C | 12 | Record +0x30 to +0x38: the long text of each tier |
| +0x04C to +0x0C0 | 0x78 | Record +0x48 to +0xBC: the links, three words per link, one per tier |
| +0x0C4 | 4 | Record +0xC0: the type of the entry in the second list |
| +0x0C8 | 4 | Record +0xC4: the suffix of the name of a type 9 entry |
| +0x0D0 | | The header and the text box (planes and strings), from the origin (16, 47) |
| +0x6C0 | | The link window (`gPanelData` + 0x5F0): its frame and five row strings |
| +0xCF4 | 44 | `slots[11]`: the entry numbers of the listed links, -1 for none |
| +0xD20 | 40 | The link cursor: UP and DOWN, five rows, wrap mode 2 |
| +0xD48 | 40 | The entry cursor: L1 and R1, fifteen rows, wrap mode 2 |
| +0xD70 | 4 | The entry shown in the frame before |
| +0xD74 | 4 | 1 when the current entry was reached through a link |
| +0xD78 | 4 | 1 while the picture is loading or loaded |
| +0xD7C | 1 | The focus: 0 for the text, 1 for the links |
| +0xD7D | 1 | 1 for an entry of type 8, which has neither links nor picture |

The type word decides which header label is shown: Database text `5 + type`.
In the first list (mode 0 of the context) the type is the record word at
+0x08, in the second list (mode 1) the word at +0xC0. A second list entry
with a negative type gets no label.

An entry of type 9 gets a longer name. `databaseLabelBuild(buffer, name, suffix)`
copies the name and appends one of the Database texts 53 to 57, chosen by the
suffix word at +0xC4. The number box shows "No." followed by the entry number
(`gPanelNoLabel` and the format `"%d"`).

### Opening an entry

`panelStateReset()` prepares the viewer when it opens. It fills the key
guide pairs `gPanelChannelTable` with these buttons and Database texts:

| Button | Mask | Text | Shown |
| --- | --- | --- | --- |
| TRIANGLE | 0x10 | 29 | Always |
| CROSS | 0x40 | 28 | Always |
| CIRCLE | 0x20 | 31 | Only while the links have the focus |
| SQUARE | 0x80 | 30 | Except for type 8 entries |
| R1 | 0x08 | 34 | Always |
| L1 | 0x04 | none | Always, next to R1 |

It also sets up the link cursor and the entry cursor, clears the status
words and empties the history of followed links.

`dbEntryViewerRefresh()` and `dbEntryViewerUpdate()` find the record to show. The
entry cursor holds the bank (`currentBank` of the context) and the position
in the bank. Through `placedRecords` and `recordPlacements` this gives the
record, which is copied into the block. The entry cursor uses L1 and R1 with
the same window of fifteen as the entry list, and it writes its position back
into the context and into the bank record, so the entry list follows: when
the player returns with CROSS, the cursor of the list sits on the entry that
was shown last.

Whenever the entry number differs from the one shown before,
`dbEntryViewerUpdate()` starts the entry afresh.

1. The text scroll goes back to the top and the focus to the text.
2. Unless the entry was reached through a link, the history of followed links
   is emptied.
3. The link list is rebuilt (below) and the link cursor is set to the top.
4. The picture path is built and its loading is started.
5. The key guide is built (with or without SQUARE).
6. The "new" bit 0x01 of the entry's flag byte is cleared, so the entry list
   stops marking the entry as new.

### The text and the focus

The focus byte at +0xD7C decides what UP and DOWN do. With the focus on the
text, `dbEntryViewerScrollText()` scrolls the long text. UP and DOWN scroll by one
line, LEFT and RIGHT by a page: 11 lines when the word at +0xC4 of the block
is 8, else 7 lines. The scroll stops at the top and at the last line. With
the focus on the links, the link cursor moves instead.

SQUARE switches the focus between the text and the links with system sound 6
and rebuilds the key guide. The CIRCLE entry is shown only with the focus on
the links, since CIRCLE follows the link under the cursor. A type 8 entry
locks the focus: in the first list when its type word at +0x08 is 8, in the
second list when its word at +0xC0 is 8. Such an entry has no picture and no
links. Its text box is 315 pixels high instead of 194 and shows eleven lines
instead of seven.

```mermaid
stateDiagram-v2
    [*] --> Text: new entry
    Text --> Links: SQUARE<br/>sound 6
    Links --> Text: SQUARE<br/>sound 6
    Text --> Text: UP / DOWN 1 line<br/>LEFT / RIGHT 7 or 11
    Links --> Links: UP / DOWN<br/>link cursor
    Links --> [*]: CIRCLE on an<br/>unlocked link
    Text --> [*]: L1 / R1<br/>other entry
    Links --> [*]: L1 / R1<br/>other entry
```

### Links and history

Each entry has up to ten links per tier. The links are entry numbers, stored
in the record from +0x48 on, three words per link (one per tier), -1 for none
and as the end of the list. `dbEntryViewerUpdate()` copies the links of the
current tier into `slots`, at most ten, up to the first -1.

The viewer remembers the entries the player came from. The history is kept in
the context: a depth at +0x1D90 and ten entry numbers at +0x1D94. When the
history is not empty, slot 0 of the link list becomes a "back" link to the
last entry of the history, shown with Database text 0x33, and the links of
the entry follow in slots 1 to 10.

`panelSlotStringsRefresh()` fills the five visible rows of the link window.
A link to an entry with any tier unlocked (bits 0x0E of its flag byte) shows
the name of that entry. A link to a locked entry shows "???"
(`gPanelUnknownLabel`). The colours are:

| Row | Unlocked target | Locked target |
| --- | --- | --- |
| Under the cursor, links focused | (0xBA, 0xF7, 0xEC) | (0x32, 0x32, 0x32) |
| Other rows | (0x65, 0x65, 0x65) | (0x32, 0x32, 0x32) |

The window gets a pulsing highlight bar in 0xE3FF5F under the cursor row
while the links have the focus (64 pixels and then up to 253 pixels wide),
and a scroll bar beside the five rows.

CIRCLE with the focus on the links calls `dbEntryViewerFollowLink()` through
`databaseEntryViewerUpdate` in `src/main/databaseScreen.c`. The function returns 0,
and the caller plays system sound 3, when the slot under the cursor is empty
or points to a locked entry. Otherwise it moves the viewer to the target and
returns 1 (system sound 2).

1. The bank and the position of the target are read from `flagPlacements`,
   and the entry cursor is placed on it, with the window positioned so that
   the target is visible.
2. On the back link (slot 0 with a history), the last history entry is
   removed.
3. On any other link, the current entry is pushed onto the history. With a
   full history of ten, the oldest entry is dropped.
4. The block is marked as "reached through a link", so the next update keeps
   the history.
5. The category list of the Database is moved to the bank of the target, so
   CROSS and then CROSS again lead to the category of the entry now shown.

```mermaid
flowchart TD
    A["CIRCLE on a link"] --> B{"slot empty or<br/>target locked?"}
    B -- yes --> C["return 0<br/>sound 3"]
    B -- no --> D["bank, position from<br/>flagPlacements"]
    D --> E["entry cursor on<br/>the target"]
    E --> F{"slot 0 and<br/>history not empty?"}
    F -- "yes, back" --> G["depth - 1<br/>drop last entry"]
    F -- no --> H{"history full<br/>(10)?"}
    H -- yes --> I["shift out the oldest,<br/>push current"]
    H -- no --> J["push current,<br/>depth + 1"]
    G --> K["mark reached by link"]
    I --> K
    J --> K
    K --> L["move the category<br/>list to the bank"]
    L --> M["return 1<br/>sound 2"]
```

### The picture

`dbEntryViewerPicturePath()` builds the file name of the picture from `"jpg\"`, the
language code of the game (`xglGetLanguageCode`), `"\dtimg_"`, the picture
number of the current tier in four digits (`"%04d"`) and `".jpg"`. For the
picture number 12 the path is `jpg\<language>\dtimg_0012.jpg`. Unlike the
Memory Code pictures, the Database pictures are language-specific.
`jpegLoadAsync()` starts the read and the decode, and the flag at +0xD78
records whether the load could start.

`panelCellLabelDraw()` draws the picture area at (289, 288), 211 by 134
pixels.

- While the load runs, it draws a dark box (0x73312A29).
- Once `jpegDecodeIsDone()` reports the picture as decoded, it resets the
  decoder state and draws the picture with `panelBoxSubmitGs()`.
- When the load could not start, it draws the box and Database text 0xF in
  its middle, in dark brown.

`panelBoxSubmitGs()` writes the drawing commands of the picture straight into
the GS command queue (`xglDirectQueueBuffer`). The picture is drawn as a
textured strip with the alpha of its top 20 and bottom 20 rows rising and
falling, so the picture fades into the dark box at its upper and lower
edges.

```text
picture area at (289, 288), 211 x 134 pixels
+----------------------------------------+
| alpha 0 -> full     top 20 rows        |
|                                        |
|        full alpha  middle rows         |
|                                        |
| alpha full -> 0     bottom 20 rows     |
+----------------------------------------+
```

### Drawing the viewer

`dbEntryViewerDrawFrame()` draws the whole viewer.

1. The two header boxes with a blend of 0x73201C1B, and a gradient bar along
   the top of the name box (0x5A402C2C to 0x402C2C).
2. `panelSlotDraw()`: the type label in dark brown, the text box, the name,
   the number, the long text and the scroll bar of the text (for 7 or 11
   visible lines). While the links have the focus, a black plane of 487 by
   241 pixels at level 64 is laid over the header and the text box, which
   dims them so that the link window stands out.
3. Unless the entry has type 8, `panelBlockDraw()` draws the link window with
   its highlight bar, its five rows and its scroll bar, and
   `panelCellLabelDraw()` draws the picture.

`panelFramePlace()` places the parts each frame relative to the origin of the
viewer, and chooses the height of the text box (194 or 315 pixels) and its
line count (7 or 11) from the type 8 flag. `stateNoopEnter()` and
`stateNoopLeave()` are empty functions. The float `gPanelZoomDefault` (1.7)
is not read by any code.

## Memory used by these screens

The Data mode, the model viewer and the two Database screens keep their state
in static blocks. The Data mode never runs at the same time as the Database
screens, but both live in the main executable and keep their own blocks.

| Address | Label | Size | Contents |
| --- | --- | --- | --- |
| `0x3E46A8` | `gReplayRequest` | 3 halfwords | The swimsuit flag, the start id and the end id of a replay. The third halfword is also labelled `gPreviousPlaceNumbers` (`0x3E46AC`) |
| `0x402A58` | `gDataModeLayoutTable` | 20 words | Positions of the Memory Code screen |
| `0x402B38` | `gModelViewerSeenFlags` | 256 bytes | The seen flags of the model viewer, part of the save |
| `0x404060` | `gPanelLayoutValues` | 16 floats | Positions of the Database entry viewer |
| `0x4040A0` | `gModelViewerKeyTable` | 719 rows of 5 words | Model, motion and face keys of the model viewer |
| `0x4078D0` | `gModelViewerFaceModels` | 47 words | Models with their own face motion |
| `0x407990` | `modelViewerLayout` | 20 floats | Positions of the model viewer |
| `0x4079E0` | `gDbEntryListLayout` | 42 floats | Positions of the Database entry list |
| `0x407A88` | `gLayoutPointTable` | 32 words | A table of points that no code reads |
| `0x4B3470` | `PadData` | | The pad record of controller 0. The model viewer reads its d-pad pressure at +0x3E |
| `0x5F2500` | `stateKeyTableRoot` | | `njDataText.bin`, the data file of the Data mode |
| `0x5FA500` | `gDataModeScreen` | 0x420 bytes | The state block of the Data mode |
| `0x5FA920` | `gDataMenuBlock` | | Rows and cursor of the Data menu |
| `0x5FAD50` | `gDataModeNoticeBox` | | The notice box of the Data menu |
| `0x5FB010` | `gMemoryCodeEventBlockSet` | 0x2000 bytes | The chapter list, the event and scene lists and their cursors |
| `0x5FD010` | `gModelListMenuState` | | The model list menu |
| `0x6044D0` | `gPanelStateWord` | 0xDD0 bytes | The state of the Database entry viewer |
| `0x6052A0` | `gModelViewerStateBlock` | 0x1E60 bytes | The state of the model viewer |
| `0x6069CC` | `gModelViewerListCounts` | 6 words | The model counts per list, inside the model viewer block |
| `0x607100` | `gDbEntryListState` | | The state of the Database entry list |

The Memory Code also takes two pool blocks for its pictures (0x9800 and
0x25000 bytes), and the model viewer takes four (0xC800 for `MVtext.bin`,
0x190000 for a model, 0x214000 for a motion pack, 0x7800 for a face motion)
plus 0xE0000 bytes for the backdrop picture. All of them come from the pool
that the Data menu sets up with `poolInit` before opening each part (see
[Memory](../architecture/memory.md)).

## Functions without callers

Several functions of these files are never called. They are listed here with
what they would do.

| File | Function | What it does |
| --- | --- | --- |
| `src/main/dataMode.c` | `masterFlagIsSet` | Returns 1 when the cleared-game flag is set |
| `src/main/dataMode.c` | `cdFileReadWait` | Reads a file from the disc into a buffer and waits for the read |
| `src/main/modelViewer.c` | `modelViewerMotionStep` | Steps a motion number 0 to 11 with UP and DOWN |
| `src/main/modelViewer.c` | `modelViewerMotionApply` | Starts the selected motion on CIRCLE |
| `src/main/modelViewer.c` | `modelViewerActorDrawOnFlag` | Draws the model actor when it has started |
| `src/main/modelViewer.c` | `modelViewerNoop` | Nothing |
| `src/main/listCursor.c` | `softResetButtonsHeld` | Tests the soft reset buttons L1, R1, SELECT and START |
| `src/main/listCursor.c` | `listCursorSetPosition` | Stores the absolute position of a list cursor |
| `src/main/dbEntryList.c` | `dbEntryListActiveRowsCount` | Counts active rows in a window of ten |
| `src/main/dbEntryList.c` | `dbEntryListCursorsSync` | Recomputes three cursor words of the context from each other |
| `src/main/dbEntryViewer.c` | `stateNoopEnter`, `stateNoopLeave` | Nothing |

The unreachable case of the Data menu (row 4, the third episode) and the key
guide sets 6 and 10 belong to the same group of leftovers.

## Summary of numbers

| Item | Value |
| --- | --- |
| Data menu rows | 4 (Memory Code, model viewer, Episode I, Episode II) |
| Chapters of the Memory Code | 10, rows 0 to 6 on disc 1 and 7 to 9 on disc 2 |
| Scene record | 8 words, magic `EVE` |
| Events per chapter | At most 19 (20 words in `slots` with the end marker) |
| Visible events, scenes | 5, 14 (13 scenes and the header row) |
| Memory Code picture | `jpg\mcimg_NNNN.jpg`, 205 by 179 pixels |
| Replay parameters | 3 halfwords at `0x3E46A8` |
| Cleared-game progress value | 393 (0x189) |
| Model lists | 3, at most 100 models each |
| Model record | 12 words, magic `MVD` |
| Model key table | 718 rows, 47 models with their own face motion |
| Model threshold for an item | 512 |
| Camera field of view | 0.34906587 rad (20 degrees) |
| Camera start distance | 7 times the model scale |
| Pitch band kept free on list 0 | 40 to 140 degrees |
| Backdrop picture | `wall.jpg`, 512 by 448 pixels |
| Database entry list rows | 15, at most 10 categories in the L1 and R1 cycle window |
| Entry viewer links | 10 per tier, 5 visible, history of 10 |
| Database picture | `jpg\<language>\dtimg_NNNN.jpg`, 211 by 134 pixels (two of the 680 files are 211 by 140, and the files hold 364 different pictures) |
| Text lines in the entry viewer | 7, or 11 for type 8 entries |
