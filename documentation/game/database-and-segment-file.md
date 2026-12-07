# The Database and the Segment File

The files of this page hold two screens of the main menu and a handful of
battle screen helpers. The first screen is the **Database**: a two-level list
of categories and entries whose texts unlock as the story advances. Each entry
has up to three tiers of text, and every tier carries a story progress value
at which it becomes readable. The screen counts how many entries of each
category are unlocked and shows the result as a percentage. The second screen
is the **Segment File**: the list of the fifteen Segment Addresses, the red
doors scattered over the game world that open with a decoder and hold a prize.
The screen shows for every door whether it was found, whether its decoder is
in the party's hands and whether its prize was taken, with a picture and a
description for each door that is complete.

Scripts talk to both screens through three native modules that one function
of this page registers: `seg` for the Segment Addresses, `database` for the
Database flags and `modelviewer` for the seen flags of the model viewer
records. The flags they set are three byte tables that travel in the save
image. The last part of the page covers `src/main/battleHudWidgets.c`, a file of the
battle screen: the small message window that battle scripts open, the
rotating pointer ring, the markers over units, the coloured labels of the
battle HUD and the information panel of a target.

[← Back to the overview](../README.md)

## Contents

- [Source files](#source-files)
- [Two menu screens and a battle toolkit](#two-menu-screens-and-a-battle-toolkit)
- [The script modules seg, database and modelviewer](#the-script-modules-seg-database-and-modelviewer)
- [The flag tables in the save](#the-flag-tables-in-the-save)
- [Story progress and the cleared game](#story-progress-and-the-cleared-game)
- [Item names by category](#item-names-by-category)
- [Offset tables](#offset-tables)
- [The Database data](#the-database-data)
- [Unlocking entries: the bank scan](#unlocking-entries-the-bank-scan)
- [The Database screen](#the-database-screen)
- [The category list](#the-category-list)
- [List window frames](#list-window-frames)
- [The menu pad snapshot](#the-menu-pad-snapshot)
- [The Segment File screen](#the-segment-file-screen)
- [Battle message window and markers](#battle-message-window-and-markers)
- [Other helpers in these files](#other-helpers-in-these-files)
- [Life cycle summary](#life-cycle-summary)

## Source files

All files are in `src/main/` and belong to the main executable. Headers that
exist are in `include/main/` (`segmentFile.h`, `databaseScreen.h`, `battleHudWidgets.h`,
`listFrame.h`, `menuPad.h`). The other files declare their
structures inside the `.c` file.

| File | Contents |
| --- | --- |
| `src/main/segmentFile.c` | The Segment File screen: its state record `gSegmentFile`, the door table loaded from the disc, the two picture loads, navigation, drawing of the door frames and the detail view, the door state bytes `gSegmentDoorStates`, the completion test. Also `scriptRegisterNatives`, which registers the `seg`, `database` and `modelviewer` native modules, and their three method tables |
| `src/main/databaseScreen.c` | The Database screen controller: start-up, the four screen states and their callback pairs, the key guide texts, the per-frame entry, shutdown. Also the centred notice box (`NoticeBox`), the stage setter `databaseEntrySetStage` behind the `database.setFlag` native and a threshold refresh of the entry flags |
| `src/main/categoryList.c` | The category list of the Database: the two-entry choice at the top, the ten category rows with their percentages, the plain category panel with its scroll bar and the counters that hold the list position |
| `src/main/databaseData.c` | The Database data: the text table, the two data files, the `DBF` entry records, the bank scan that unlocks entries and computes the percentages, the clear of the three flag tables, and the two generic offset table readers `tableGetWord` and `tableResolveEntry` used across the menus |
| `src/main/listFrame.c` | The framed list window used by every list of the Database and its viewers: a dark box, one rule per row and a title |
| `src/main/menuPad.c` | The menu pad snapshot `gMenuPad` read by the Database and Segment File screens, a picture loader that decodes a JPEG record from the disc, and a slide helper of the battle HUD |
| `src/main/battleHudWidgets.c` | Battle screen helpers: the battle message window, the rotating pointer ring, the five unit markers, the coloured HUD labels, the target information panel with its icon row, a shaded bar helper |
| `src/main/itemNameLookup.c` | The item name lookup by category (`itemNameByCategory`), the cleared-game test (`gameClearedTest`) and the story progress value used by every unlock test (`storyProgressOrClearGet`) |

Several pieces that these files use are described on other pages. The entry
list and the entry viewer of the Database, the model viewer and the counters
are on [The Data mode and the Database viewers](database-viewer.md). The main menu that opens both
screens is on [The main menu](main-menu.md). The planes, strings and plane
hosts that draw everything are on [The nj 2D layer](../libraries/nj.md). The
key guide, the help bar and the sheet text are on [Windows and
widgets](../libraries/ui-windows.md). The font queue calls are on [Fonts and
text](../libraries/fonts-and-text.md). The battle HUD that runs the helpers of
`src/main/battleHudWidgets.c` is on [The battle HUD](battle-hud.md).

## Two menu screens and a battle toolkit

The main menu has a page table. Page 7 (`MAIN_MENU_PAGE_SEGMENT_FILE` in
`src/main/mainMenu.c`) is the Segment File and page 8
(`MAIN_MENU_PAGE_DATABASE`) is the Database. When the menu switches to one
of them, `mainMenuSetPage` calls the screen's start function
(`segmentFileInit` or `databaseScreenInit`), installs a page update function and
sets `MAIN_MENU_CONTROL_NO_EXIT` so that the menu does not leave the page by
itself. From then on the menu calls one update and one draw function per
frame.

| Screen | Start | Per-frame update | Per-frame draw | Done test | Release |
| --- | --- | --- | --- | --- | --- |
| Segment File | `segmentFileInit()` | `segmentFileStep()` from `segmentFilePageUpdate` | `segmentFileDraw()` from `segmentFilePageDraw` | `segmentFileDone()` | `segmentFileRelease()` |
| Database | `databaseScreenInit()` | `databaseScreenFrame()` from `databasePageUpdate` | `databaseScreenDraw()` from `databasePageDraw`, only at full alpha | `databaseExitRequested()` | `databaseScreenShutdown()` |

Both page updates end the same way once the done test is true. They clear
`MAIN_MENU_CONTROL_NO_EXIT`, release the screen, and then look at the
triangle button. If triangle is pressed in that frame, the whole menu closes
(`startPending = 1`) with system sound 7. Otherwise the menu goes back to
page 0, the top of the main menu.

The battle helpers of `src/main/battleHudWidgets.c` have no screen of their own. The
battle HUD resets them in its start-up (`src/main/hudSequence.c` and
`src/main/hudScene.c`), steps them in its update and draws them in its
draw pass. Battle scripts and battle code of the OV02 overlay drive them
through natives and direct calls.

The diagram shows who calls what.

```mermaid
flowchart TB
    subgraph MENU["Main menu (src/main/mainMenu.c)"]
        P7["page 7<br/>segmentFilePageUpdate<br/>segmentFilePageDraw"]
        P8["page 8<br/>databasePageUpdate<br/>databasePageDraw"]
    end
    subgraph SEG["Segment File"]
        SD["gSegmentFile<br/>segmentFile.c"]
        SB["gSegmentDoorStates<br/>15 door states"]
    end
    subgraph DB["Database"]
        SS["state machine<br/>databaseScreen.c"]
        ENV["category list<br/>categoryList.c"]
        SCAN["bank scan<br/>databaseData.c"]
        VIEW["entry list and viewer<br/>dbEntryList.c, dbEntryViewer.c"]
    end
    FLAGS["gDatabaseEntryFlags<br/>512 entry flag bytes"]
    MV["gModelViewerSeenFlags<br/>256 viewer flags"]
    NAT["natives seg, database,<br/>modelviewer"]
    SCR["field scripts"]
    BHUD["battle HUD<br/>hudSequence.c, hudScene.c"]
    SEV["battle helpers<br/>battleHudWidgets.c"]
    OV2["OV02 battle natives<br/>and battle code"]
    P7 --> SD
    P8 --> SS
    SS --> ENV
    SS --> SCAN
    SS --> VIEW
    SD --> SB
    SCAN --> FLAGS
    SD --> FLAGS
    SCR --> NAT
    NAT --> SB
    NAT --> FLAGS
    NAT --> MV
    BHUD --> SEV
    OV2 --> SEV
```

## The script modules seg, database and modelviewer

Field scripts reach the Database and the Segment File through native modules.
A module is a name plus a table of methods, and the script VM looks a method
up by module name and method name (see [Script natives](../scripting/natives.md)
for the lookup and [The SB virtual machine](../scripting/sb-vm.md) for calls).
`scriptRegisterNatives()` in `src/main/segmentFile.c` adds three modules with
`sbNativeOwnerAdd`. It runs every time a scene starts, from
`gameSetupSceneNatives` in `src/main/gameScene.c`, after the id, enemy and
default modules and before `sbNativeOwnersRegister`.

```c
void scriptRegisterNatives(void)
{
    sbNativeOwnerAdd("seg", segmentFileNativeTable);
    sbNativeOwnerAdd("database", databaseNativeTable);
    sbNativeOwnerAdd("modelviewer", modelViewerNativeTable);
}
```

The three tables are named `segmentFileNativeTable`, `databaseNativeTable` and
`modelViewerNativeTable` in the source. The module names passed to
`sbNativeOwnerAdd` are `seg`, `database` and `modelviewer`. The method name strings sit in the read-only data of
`src/main/njPlane.c` (`gAddrOnMethodName` and its neighbours), which is why
they appear as externs here. The method bodies are in
`src/main/databaseNatives.c`.

| Module | Method | Arguments | Native | What it does |
| --- | --- | --- | --- | --- |
| `seg` | `addrOn` | 2 | `sbNativeSegAddrOn` | Sets the state of a Segment Address and shows its message, see below |
| `seg` | `getAddrOn` | 1 | `sbNativeSegGetAddrOn` | Reads the state byte of door (argument 1) - 1 and drops it. The method returns nothing useful to the script |
| `seg` | `getComplete` | 0 | `sbNativeSegGetComplete` | Returns 1 when bit 0x10 of `gDatabaseEntryFlags[0]` is set, the latch that says all fifteen doors are complete |
| `database` | `setFlag` | 2 | `sbNativeDatabaseSetFlag` | Argument 1 is an entry number, argument 2 a stage. For a positive entry number it returns `databaseEntrySetStage(entry, stage)`, otherwise 0 |
| `database` | `getComplete` | 0 | `sbNativeDatabaseGetComplete` | Returns 2 when bit 0x04 of `gDatabaseEntryFlags[0]` is set, 1 when bit 0x02 is set, else 0 |
| `modelviewer` | `setFlag` | 2 | `sbNativeModelViewerSetFlag` | Reads argument 1 as a record number. When `gDatabaseEntryFlags[number]` is zero, sets bit 0x02 of `gModelViewerSeenFlags[number]`. Argument 2 is read and ignored |

### seg.addrOn

`addrOn(door, kind)` is the call a field script makes when the player reaches
a Segment Address door. The door number counts from 1 to 15. The kind is 1, 2
or 3. Before anything else the native reads the old state byte of the door
with `doorStateGet(door - 1)`. A kind below 4 is then written as the new
state with `doorStateSet`. Each kind then shows one message. The native
takes message text 340, 341 or 342 of the game's message table
(`messageTextGet`, the file `mnu\us\menutext.txd`) and passes it to
`talkWindowPrintf(text, door)` in `src/main/messageControl.c`. `talkWindowPrintf`
formats the text with `sprintf`, the door
number filling the `%d`, and opens the result as a message window through
`talkWindowStart` (see [Events](../scripting/events.md)).

| Kind | Message | Text on the disc | Sound when the state changes | Value stored in the result word |
| --- | --- | --- | --- | --- |
| 1 | 340 | "You found Segment Address %d." | system sound 12 | 1 (the kind) |
| 2 | 341 | "Segment Address %d." | none | 1 |
| 3 | 342 | "Decoded Segment Address %d." | system sound 39 | 1 |

Kind 1 therefore reports a door found and kind 3 a door decoded, while the
message of kind 2 only names the door. The sound plays only when
the old state differs from the kind, so a door that is visited again shows its
message silently. The result word is written whenever `talkWindowPrintf` returns a
nonzero value. `messageWindowStart` returns 1 while the message is on screen
and 0 on the first call after the window has closed (bit 0x800 of its text
step), so the word is written while the message is shown. The Segment File
counts any nonzero state as "found" (see [Door state](#door-state)).

The sequence of one door visit, from the script's point of view:

```mermaid
sequenceDiagram
    participant S as Field script
    participant N as sbNativeSegAddrOn
    participant T as gSegmentDoorStates
    participant M as talkWindowPrintf (message window)
    participant A as system sound
    S->>N: seg.addrOn(door, kind)
    N->>T: old = byte[door - 1]
    N->>T: byte[door - 1] = kind
    N->>M: message 340 + kind - 1, door
    M-->>N: message on screen
    alt old != kind and kind is 1 or 3
        N->>A: sound 12 or 39
    end
    N-->>S: result word = 1, returns 1
```

### database.setFlag

`databaseEntrySetStage(entry, stage)` in `src/main/databaseScreen.c` moves the
flag byte of one Database entry forward by one tier. It is the only way a
script unlocks a tier whose threshold is the special value 0x200 (see
[Unlocking entries](#unlocking-entries-the-bank-scan)). Each step sets its
tier bit and the "new" bit 0x01, and returns 1 when it was taken.

| Stage | Condition | Bits set | Result |
| --- | --- | --- | --- |
| 0 | always | the whole byte becomes 0 | 1 |
| 1 | the byte is 0 | 0x02, and 0x01 when it was clear | 1, or 0 when the byte was not 0 |
| 2 | bit 0x02 set and bit 0x08 clear | 0x04, and 0x01 | 1, or 0 |
| 3 | bit 0x04 set | 0x08, and 0x01 | 1, or 0 |

Stage 1 only works on an entry that has never been touched. Stage 2 refuses an
entry that already shows its third tier. A stage outside 0 to 3 changes
nothing and returns 0.

### modelviewer.setFlag

The model viewer of the Database screens shows records of its own (the "MVD"
records of [The Data mode and the Database viewers](database-viewer.md#the-model-viewer)) and remembers which ones were
seen in `gModelViewerSeenFlags`, bit 0x02. `modelViewerBuildLists` in
`src/main/modelViewer.c` sets the same bit when it lists a record. The
native lets a script set it ahead of time. The test of the native looks at the
Database flag byte with the same number and only marks the record when that
byte is zero, so a record whose number is also a Database entry with any
flag bit set is left unmarked. Whether the developers meant to test the
Database table here is a question of intent that the code does not answer.

## The flag tables in the save

Three byte tables hold everything the two screens and the natives remember.
All three are copied into the save image by `xglMcImagePack` and back by
`xglMcImageUnpack` in `src/main/mcSaveImage.c` (see
[Save data](../architecture/save-data.md)), and all three are cleared by
`databaseFlagsClear()` in `src/main/databaseData.c`, which
`gameStartDefaultMap` in `src/main/gameScene.c` calls when a new game starts
on map 7000.

| Table | Address | Size | Defined in | Contents |
| --- | --- | --- | --- | --- |
| `gDatabaseEntryFlags` | 0x402858 | 0x200 bytes | `src/main/jpegLoad.c` | Byte 0: global notice and completion bits. Bytes 1 to 511: one flag byte per Database entry |
| `gSegmentDoorStates` | 0x403AF0 | 16 bytes, 15 used | `src/main/segmentFile.c` | One state byte per Segment Address door, 0 when the door was never reached |
| `gModelViewerSeenFlags` | 0x402B38 | 0x100 bytes | `src/main/dataMode.c` | One byte per model viewer record, bit 0x02 = seen |

### Entry flag bytes

Bytes 1 to 511 of `gDatabaseEntryFlags` follow the entry numbers of the
Database data. The low bits say which tiers of text are unlocked, and bit 0x01
says that something changed since the player last opened the entry.

| Bit | Meaning | Set by | Cleared by |
| --- | --- | --- | --- |
| 0x01 | New or updated, not read yet | the bank scan, `databaseEntrySetStage`, `databaseEntryFlagsRefresh` whenever a tier bit is added | the entry viewer (`src/main/dbEntryViewer.c`) when the entry is opened |
| 0x02 | Tier 1 unlocked | progress reached threshold 1, or `database.setFlag` stage 1 | stage 0 |
| 0x04 | Tier 2 unlocked | progress reached threshold 2, or stage 2 | stage 0 |
| 0x08 | Tier 3 unlocked | progress reached threshold 3, or stage 3 | stage 0 |
| 0x10 | The entry has an unused tier slot and at least one tier unlocked | the bank scan | stage 0 |

The entry list draws the label beside an entry from these bits. The helper
`scaleRecordDrawLabel` in `src/main/sineWaves.c` picks Database text 0x23
for an entry whose highest bit is 0x02, text 0x24 for 0x04 or 0x08, and text
0x34 for an entry whose highest unlocked tier has the script-only
threshold 0x200. All three labels fade in and out with the shared sine wave
of `src/main/sineWaves.c`, each with its own colour.

### Byte 0

The first byte belongs to no entry. Its bits are notices and completion
latches of both screens.

| Bit | Meaning | Set by | Read or cleared by |
| --- | --- | --- | --- |
| 0x01 | A Database notice is waiting | the bank scan, when the total reaches 100% for the first time | `databaseScreenDraw` draws the notice, `databaseCategoryListUpdate` clears the bit on circle. `categoryListUpdate` keeps the list position while it is set |
| 0x02 | The Database reached 100% | the bank scan | `database.getComplete` returns 1 |
| 0x04 | 100% and every entry carries bit 0x10 | the bank scan | `database.getComplete` returns 2 |
| 0x08 | A Segment File notice is waiting | `doorFlagsRefresh` when all 15 doors are complete | `segmentFileDraw` draws the notice, `segmentFileInputUpdate` clears the bit on circle |
| 0x10 | All 15 doors complete (latch) | `doorFlagsRefresh` together with 0x08 | `seg.getComplete` returns 1. The latch stops the notice from coming back |

`databaseEntryFlagsClear()` in `src/main/databaseScreen.c` clears the whole table
too. It has no caller in the source.

How one entry byte evolves over a play-through:

```mermaid
stateDiagram-v2
    [*] --> Locked: new game (byte 0)
    Locked --> Tier1New: progress >= threshold 1<br/>or setFlag stage 1
    Tier1New --> Tier1: entry opened (bit 0x01 cleared)
    Tier1 --> Tier2New: progress >= threshold 2<br/>or setFlag stage 2
    Tier1New --> Tier2New: progress >= threshold 2
    Tier2New --> Tier2: entry opened
    Tier2 --> Tier3New: progress >= threshold 3<br/>or setFlag stage 3
    Tier3New --> Tier3: entry opened
    Tier1 --> Locked: setFlag stage 0
    Tier2 --> Locked: setFlag stage 0
    Tier3 --> Locked: setFlag stage 0
```

## Story progress and the cleared game

Every unlock test of this page compares a threshold with one number, the
value of `storyProgressOrClearGet()` in `src/main/itemNameLookup.c`. Normally it is
the save state index `gStoryProgress` returned by `storyProgressGet()` in
`src/main/gameLoopRuntime.c`, the story progress counter that the event
scripts raise (see [Events](../scripting/events.md)). When the game counts as
cleared, the function returns the constant 0x189 (393) instead, so every tier
with a threshold up to 393 is open.

`gameClearedTest()` decides the cleared state. It returns 1 when bit
0x08000000 of the first word of `gGameLoopRuntimeStorage` is set or when
`bitmapTestBit(0xC7)` is true. The same bit 0x08000000 is the one that
`xglMcImagePack` copies into the save image as the cleared-game flag, so a
save made after the ending opens the full Database. Flag 0xC7 is a second
way to the same result. It is a script flag of the first bitmap. No code of
the executable sets it with a constant: bitmap flags are written by the
`runtime` native `setFlag` (`scriptFlagSet` in
`src/main/scriptCommandNatives.c`, see [Script natives](../scripting/natives.md))
and by the flag page of the debug menu (`src/main/debugMenus.c`), so a script
sets it. When a saved game is loaded, `gameStartSavedPlacement` in
`src/main/gameScene.c` tests the flag and sets the runtime bit 0x08000000 as
well, so the two ways meet after the next load.

```mermaid
flowchart LR
    A["storyProgressOrClearGet()"] --> B{"gameClearedTest()"}
    B -->|"runtime bit 0x08000000"| C["393 (0x189)"]
    B -->|"bitmap flag 0xC7"| C
    B -->|"neither"| D["storyProgressGet()<br/>gStoryProgress"]
```

The Database viewers of [The Data mode and the Database viewers](database-viewer.md) call
`gameClearedTest` as well, through `dataModeSwimsuitAllowed` and
`masterFlagIsSet` in `src/main/dataMode.c`.

## Item names by category

`itemNameByCategory(category, id)` in `src/main/itemNameLookup.c` returns the
name text of an item. The item tables of the game are split into nine
categories, and each category has its own getter, which takes the id and a
second argument fixed at 0. A category outside 0 to 8 returns 0.

| Category | Getter |
| --- | --- |
| 0 | `battleItemRecordTextGet` |
| 1 | `battleWeaponEntryTextGet` |
| 2 | `battleArmorEntryTextGet` |
| 3 | `battleAccessoryEntryTextGet` |
| 4 | `battleEsFrameEntryTextGet` |
| 5 | `battleEsGeneratorEntryTextGet` |
| 6 | `battleEsCpuEntryTextGet` |
| 7 | `battleEsDiskEntryTextGet` |
| 8 | `battleKeyItemTextGet` |

The same (category,
id) pairs are what `partyOwnsItem` in `src/main/listCursor.c` tests: it
returns 1 when the inventory holds that item (`itemCountGet`) or when one of
the characters 1 to 7 or 13 to 16 wears it (`equipItemIsWorn`). So a pair is
a full item reference, and `partyOwnsItem` means "the party owns this item
somewhere". The categories themselves are explained on
[Party and growth](party-and-growth.md). The Segment File uses
`itemNameByCategory` for the name of a door's prize, and the battle
information panel uses it for the three item rows of a target.

## Offset tables

The Database text table, the Database data files, the Segment File table and
several tables of the viewer screens share one layout: a block of 32-bit
words where some words are byte offsets measured from the start of the block.
Two readers in `src/main/databaseData.c` serve them all.

- `tableGetWord(words, n)` returns word `n`.
- `tableResolveEntry(block, n)` reads word `n` as an offset and returns
  `block + offset`, or 0 when the offset is 0.

A typical two-level lookup reads a sub-table offset from a header word and
then resolves an entry inside the sub-table. `databaseTextGet(n)` is
exactly that on the Database text table, and `doorTextGet(n)` is the
same on the Segment File table.

```text
block (loaded from the disc)
+0x00  word 0          count or header word
+0x04  word 1          offset of sub-table A (from block start)
+0x08  word 2          ...
+0x0C  word 3          offset of sub-table B
...
block + word 1:
+0x00  word 0          offset of entry 0 (from sub-table start), 0 = empty
+0x04  word 1          offset of entry 1
...
sub-table + word n:    entry n (a zero-terminated text or a record)
```

## The Database data

The Database reads three files through the packed-block loader `xcLoadFile`
(see [Files and resources](../architecture/files-and-resources.md) for keys
and the read queue). All three loads wait for the read queue to drain with
`xglCdWaitQueueDrain(0, 0, 0)` before they return, so the screen freezes for
the length of a read.

| Key | Buffer | Size | Loaded by | Contents |
| --- | --- | --- | --- | --- |
| 0x09000006 | `gDatabaseTextTable` (static, 0x5EFEC0) | the loader clears 0x800 bytes | `databaseTextLoad()` | The Database text table: titles, key guide texts, labels, notice texts |
| 0x09000007 | `gDatabaseDataBlock` (pool block) | 0x80000 bytes | `databaseDataLoad()` when the mode is 0 | The data of the first Database list, the one with percentages |
| 0x09000008 | the same block | 0x80000 bytes | `databaseDataLoad()` for any other mode | The data of the second Database list |

The pool block is taken by `databaseDataAlloc()` with
`memPoolAlloc(0x80000)` when the screen starts and given back by
`databaseDataFree()` when it closes. `databaseDataGet()`
returns its address. The text table sits in static memory and is never
freed. The mode word that picks the data file is the last word of the
Database context, `workAreaSelector` at +0x1DBC (see [The context
block](#the-context-block)), and the top choice of the screen writes it.

### The text table

`databaseTextGet(n)` returns text `n` of the text table. It reads word 1
of the buffer as the offset of the text sub-table and resolves entry `n`
there. Every caller passes the result to a string or font call. These are the texts the files of this page and its
neighbours ask for.

| Text | Used for |
| --- | --- |
| 0, 1, 3, 4 | Texts of the entry list and its detail frame (`src/main/dbEntryList.c`). Text 1 is also the title of the plain category panel, text 4 the caption of the total percentage |
| 2, 0x0F, 0x33 | Labels of the entry viewer (`src/main/dbEntryViewer.c`) |
| 5 + n | Names picked by a value of the entry viewer |
| 0x10 (16) | Help bar text of the top choice and of the category list |
| 0x1B to 0x22 | Key guide texts (see [The key guide](#the-key-guide)) |
| 0x23, 0x24, 0x34 | The entry labels drawn by `scaleRecordDrawLabel` |
| 28 to 31, 34 | Key guide texts of the entry viewer |
| 0x31, 0x32 | Title and body of the completion notice |
| 47, 48 | The two lines of the top choice, "By Category" and "Alphabetical" |
| 53 to 57 | Suffixes added by `databaseLabelBuild` |

### Banks and DBF records

A data file starts with a bank count in word 0. The byte offset of bank `i`
is in word `2i + 1`, so the offsets sit on the odd words. The even words
between them hold the size of each bank and are not read by this code (the
file layout is on [Game tables](../formats/game-tables.md)). A bank is a category of the Database.
The context has room for 30 banks.

Inside a bank the entries follow one another with a stride of 52 words (208
bytes): 50 words of record and 8 fill bytes. Each record starts with the three bytes `DBF`, and a bank ends at
the first record that does not. Offsets inside a record are measured from the
start of the bank, not from the start of the record.

```text
data file (0x80000-byte block)
+0x00   word 0         bank count
+0x04   word 1         offset of bank 0
+0x0C   word 3         offset of bank 1
+0x14   word 5         offset of bank 2  ...
        even words     size of each bank (not read)

bank (a category)
+0x000  record 0       "DBF" ... 52 words, word 3 = category title offset
+0x0D0  record 1       "DBF" ...
+0x1A0  record 2       "DBF" ...
...     first record without "DBF" ends the bank

record r (words counted from the bank start: w = 52 * r + k)
k = 0          "DBF" magic and one byte
k = 1          entry number (index into gDatabaseEntryFlags)
k = 3          an offset (the title, read only from record 0 by the scan)
k = 15, 16, 17 thresholds of tiers 1, 2 and 3
```

`databaseRecordLoad(out, bank, record)` copies one record into a 0xC8-byte
`DatabaseRecord` structure for the entry list and the entry viewer. It
tests the `DBF` magic at the start of the bank, not at the record itself,
and returns 0 when it is missing. Words that are offsets are resolved into
addresses on the way.

| Offset | Record word | Kind | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 0 | bytes | `magic` | `DBF` and one more byte |
| +0x04 | 1 | word | `unk_04` | The entry number |
| +0x08 | 2 | word | `unk_08` | The category of the entry, 0 to 9 in the order of the `DBC.bin` banks. The entry viewer shows Database text `5 + category` as its type label in the first list |
| +0x0C | 3 | text | `unk_0C` | The title of the bank (the category name, or the letter in `DBC2.bin`), the same in every record of a bank |
| +0x10 | 4 | word | `unk_10` | A second copy of the entry number, equal to word 1 in all 906 records of the two files. No reader uses the copied value |
| +0x14 | 5 | text | `unk_14` | The name of the entry, the row text of the entry list |
| +0x18 to +0x20 | 6 to 8 | words | `unk_18` to `unk_20` | The picture number of tiers 1, 2 and 3, -1 for none. The entry viewer loads `jpg\<language>\dtimg_NNNN.jpg` with it |
| +0x24, +0x30, +0x28, +0x34, +0x2C, +0x38 | 9 to 14 | texts | | Six texts, stored in this crossed order: the file holds a short and a long text for tier 1, then for tier 2, then for tier 3. The copy puts the three short texts at +0x24, +0x28 and +0x2C (the text window of the entry list) and the three long texts at +0x30, +0x34 and +0x38 (the text box of the entry viewer). A tier that does not exist names the string "-1" |
| +0x3C | 15 | word | `thresholdBase` | Progress value that unlocks tier 1, negative when the tier does not exist, 0x200 when only a script unlocks it |
| +0x40 | 16 | word | `thresholdMid` | The same for tier 2 |
| +0x44 | 17 | word | `thresholdHigh` | The same for tier 3 |
| +0x48 to +0xBC | 18 to 47 | words | | The links of the entry to other entries, as entry numbers, -1 for none and as the end of a list. The file holds ten links of tier 1 (words 18 to 27), then ten of tier 2 and ten of tier 3. The copy interleaves them, three words per link with one word per tier, which is the order the entry viewer reads |
| +0xC0 | 48 | word | `unk_C0` | The category of the entry for the second list (mode 1). The entry viewer uses it in place of word 2 |
| +0xC4 | 49 | word | `unk_C4` | 0 to 9. The entry viewer adds a suffix to the name of a type 9 entry with it |

`databaseSubTableLookup(n)` resolves entry `n` of a sub-table at word
0x3D of the data file and drops the result. It has no caller.

## Unlocking entries: the bank scan

The Database never stores which entries are unlocked in a separate list. It
rebuilds that list from the thresholds and the flag bytes every time the data
file is loaded. `databaseDataRefresh()` in `src/main/databaseScreen.c` does both
steps: `databaseDataLoad` loads the file for the current mode and
`databaseBanksRescan` scans it.

### The context block

The scan writes into the Database context `gDatabaseContextBlock` (0x5F0730),
0x1DC4 bytes that `databaseContextClear` clears when the screen starts. The
source declares the block three times under different names
(`DatabaseScanContext` and `DatabaseContext` in `src/main/databaseData.c`,
`DatabaseContext` in `src/main/categoryList.c`), each with the
fields its file needs. Put together:

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x000 | `s32` | `percent` | Total percentage over all banks (`totalPercent` in `src/main/categoryList.c`) |
| +0x004 | `s32` | `bankCount` | Number of banks in the data file |
| +0x008 | `s32` | `listedSlotCount` | Number of banks with at least one unlocked entry (`listedBankCount`) |
| +0x00C | `s32` | `scriptRecordTotal` | Number of entries over all banks |
| +0x010 | `s32` | `placedTotal` | Number of unlocked entries over all banks |
| +0x014 | `DatabaseBank[30]` | `bankSlots` | One 0x24-byte record per bank, below |
| +0x44C | `s32` | `cursorBank` | The bank under the list cursor |
| +0x458 | `s32` | `windowEnd` | Cursor row inside the visible window, kept between visits |
| +0x45C | `s32` | `cursorIndex` | Window start plus cursor row |
| +0x460 | `s32` | `windowStart` | First visible row |
| +0x44C to +0x493 | `DatabaseSavedRecord[6]` | `savedRecords` | The same cursor words seen as six 12-byte records. `databaseSavedRecordsSave` copies records 0 to 2 into 3 to 5 and `databaseSavedRecordsRestore` copies them back. Neither has a caller |
| +0x494 | `s32` | | Help bar text of the entry list and the viewer, copied to the screen state every frame |
| +0x49C | `s32` | `enabled` | 1 while the top choice is shown (seen from the screen state at +0x50C) |
| +0x4A0 | `s32[30]` | `listedSlots` | Bank numbers of the banks with unlocked entries, in order (`listedBanks`) |
| +0x518 | `{s16 bank, s16 record}[512]` | `recordPlacements` | For every entry number: its bank and its record index in the bank |
| +0xD18 | `{s16 bank, s16 index}[512]` | `flagPlacements` | For every unlocked entry: its bank and its position among the bank's unlocked entries |
| +0x1518 | `s32[512]` | `placedRecords` | Entry numbers of all unlocked entries, bank after bank |
| +0x1DBC | `s32` | `workAreaSelector` | The mode: 0 for the list with percentages, other values for the second list (`listMode`) |

| Offset in a bank record | Name | Meaning |
| --- | --- | --- |
| +0x00 | `keyWord` | Address of the category title (word 3 of record 0) |
| +0x04 | `placedBefore` | Unlocked entries in all earlier banks, the start of this bank in `placedRecords` |
| +0x08 to +0x10 | | Three words the scan clears |
| +0x14 | `scriptRecordCount` | Records in the bank |
| +0x18 | `placedCount` | Unlocked records in the bank |
| +0x1C | `percent` | `100 * placedCount / scriptRecordCount`, integer division |
| +0x20 | `enabled` | 1 when an unlocked entry of the bank still has its "new" bit |

### The scan of one bank

`databaseBankScan(block, offset, unused, bank)` walks the records of one bank.
For every record it:

1. Stops when the record does not start with `DBF`.
2. Reads the entry number from word 1 and stores the bank and the record index
   in `recordPlacements`. For record 0 it also takes the category title from
   word 3.
3. Looks at the three thresholds in turn.
   - A threshold of 0 or more that the progress value has reached sets the
     tier bit (0x02, 0x04 or 0x08) when it was clear, and then the "new" bit
     0x01. The first tier that counts lists the entry: it gets its place in
     `flagPlacements` and its number in `placedRecords`, and the bank's
     unlocked count grows by one. When the entry's "new" bit is set, the bank
     is marked `enabled`.
   - A threshold of exactly 0x200 that the progress value has not reached
     lists the entry only when some tier bit is already set, which only
     `database.setFlag` can do. Such a tier never sets bits by itself.
   - A negative threshold means the tier does not exist. For any record but
     the first one, an entry with at least one tier bit then gets bit 0x10.
4. Moves on by 52 words.

At the end the bank record gets its title, its record count and its unlocked
count.

`databaseBanksRescan` runs the scan for every bank, keeps the running totals,
computes the bank percentages and the list of banks with unlocked entries, and
then the total percentage. When the total is exactly 100, it sets bits 0x01
and 0x02 of `gDatabaseEntryFlags[0]` the first time (the notice and the
completion latch). It then walks the entry flags from 1 up to the entry total
and sets bit 0x04 of byte 0 when every one of them carries bit 0x10.

```mermaid
flowchart TD
    A["databaseBanksRescan"] --> B["read bank count and offsets"]
    B --> C{"next bank?"}
    C -->|"yes"| D["databaseBankScan"]
    D --> E{"record starts with DBF?"}
    E -->|"no"| F["store counts, title"]
    E -->|"yes"| G["entry number, placement"]
    G --> H["tier 1..3: compare threshold<br/>with storyProgressOrClearGet()"]
    H --> I["set tier bit and new bit,<br/>list the entry once"]
    I --> E
    F --> J["bank percent,<br/>listed banks"]
    J --> C
    C -->|"no"| K["total percent"]
    K --> L{"100%?"}
    L -->|"yes"| M["byte 0: 0x01, 0x02<br/>0x04 if all entries have 0x10"]
    L -->|"no"| N["done"]
    M --> N
```

### A second refresh that nothing calls

`databaseEntryFlagsRefresh()` in `src/main/databaseScreen.c` is another pass over the
same thresholds. It reads the entry total from the context (+0x0C) and, for
each entry number, looks up the entry's bank and record in
`recordPlacements` and loads its thresholds with `databaseRecordLoad`.
It sets only the highest tier bit the progress value reaches (0x08, then
0x04, then 0x02), adds the "new" bit, and clears the byte of an entry whose
record cannot be loaded. The function has no caller in the source.

## The Database screen

### Start and shutdown

`databaseScreenInit()` prepares the screen in this order:

1. `xglPadSetRepeat(0, 0xF00C, 10, 3)`: the direction keys and L1, R1 of pad
   0 repeat after 10 frames, then every 3 frames.
2. `menuPadReset()` clears the menu pad snapshot.
3. `jpegBuffersAlloc()` takes the picture buffers of the entry viewer.
4. `databaseTextLoad()` loads the text table.
5. `databaseDataAlloc()` takes the 0x80000-byte data block.
6. `databaseContextClear(gDatabaseContextBlock)` clears the context.
7. `sineWavesReset()` restarts the shared pulse waves.
8. The four screen state words and the three cursor words are set to 0.
9. `databaseKeyGuideInit()` fills the key guide table.
10. `databaseTopChoiceEnter()` opens the top choice.

`databaseScreenShutdown()` frees the picture buffers and the data block and
clears the help bar text.

### The screen state

The screen keeps its state in a block that starts at `gDatabaseScreenStateBlock`
(0x5F06C0). The context described above is embedded at +0x70. Several
symbols of the source point into this block: `gDatabaseR2Latch` is +0x04,
`gDatabaseL2Latch` +0x08, `gDatabaseHelpText` +0x0C, `gDatabaseDrawCallback`
+0x6C, `gDatabaseContextBlock` +0x70 and `gDatabaseScreenEnabled` +0x50C.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `s32` | `unk_00` | Exit request. Set by triangle in any state and by cross on the top choice. `databaseExitRequested()` returns it |
| +0x04 | `s32` | `unk_04` | Latched when R2 is pressed. `databaseR2Latched()` returns it and has no caller |
| +0x08 | `s32` | `unk_08` | Latched when L2 is pressed. `databaseL2Latched()` returns it and has no caller |
| +0x0C | `const char *` | `helpBarText` | Text for the help bar, sent with `helpBarTextSet` every frame |
| +0x10 | `KeyGuidePair[11]` | `pairs` | The key guide table, 8 bytes per entry (`KeyGuideTable`) |
| +0x68 | function | `update` | Update function of the current state |
| +0x6C | function | `draw` | Draw function of the current state |
| +0x70 | 0x1DC4 bytes | `databaseContext` | The context block |

### The key guide

`databaseKeyGuideInit()` fills eleven entries of a button mask and a text. The
masks are pad bits (`PAD_TRIANGLE` 0x10, `PAD_CROSS` 0x40, `PAD_CIRCLE`
0x20, `PAD_R1` 0x08, `PAD_L1` 0x04, `PAD_SQUARE` 0x80, `PAD_R2` 0x02,
`PAD_L2` 0x01, see [xgl](../libraries/xgl.md)). Three helpers copy a subset
into the key guide (see [Windows and widgets](../libraries/ui-windows.md)).
`keyGuideAddEntry` replaces the text of an entry whose button is already
listed.

| Entry | Button | Text | Shown in |
| --- | --- | --- | --- |
| 0 | triangle | Database text 0x1D | all states |
| 1 | cross | Database text 0x1C | all states |
| 2 | circle | Database text 0x1B | all states |
| 3 | R1 | Database text 0x21 | entry list |
| 4 | L1 | none | entry list |
| 5 | R1 | Database text 0x22 | not used by these files |
| 6 | L1 | none | not used by these files |
| 7 | circle | Database text 0x1F | not used by these files |
| 8 | square | Database text 0x1E | not used by these files |
| 9 | R2 | message text 0x23 of the game's message table | top choice |
| 10 | L2 | none | top choice |

| Helper | Entries | Used when |
| --- | --- | --- |
| `databaseKeyGuideTopChoice` | 0, 1, 2, 9, 10 | the top choice opens |
| `databaseKeyGuideCategoryList` | 0, 1, 2 | the category list opens |
| `databaseKeyGuideEntryList` | 0, 1, 2, 3, 4 | the entry list opens |

### Four states

The screen has four states. Each one is a pair of functions stored in
`update` and `draw`, plus a setup function that builds the state
and installs the pair. Circle goes one level deeper with system sound 2,
cross goes one level back with system sound 8.

| State | Setup | Update (`update`) | Draw (`draw`) | Shown |
| --- | --- | --- | --- | --- |
| Top choice | `databaseTopChoiceEnter` | `databaseTopChoiceUpdate` | `databaseTopChoiceDraw` → `topChoiceDraw` | Two lines, texts 47 and 48 |
| Category list | `databaseCategoryListEnter` | `databaseCategoryListUpdate` | `databaseCategoryListDraw` → `categoryListDraw` | The categories of the chosen list |
| Entry list | `databaseEntryListEnter` | `databaseEntryListUpdate` | `databaseEntryListDraw` → `dbEntryListDraw` | The unlocked entries of one category |
| Entry viewer | `databaseEntryViewerEnter` | `databaseEntryViewerUpdate` | `databaseEntryViewerDraw` → `panelDrawKeepFontColor` | One entry with its tiers |

The work of each update function:

- **Top choice.** `topChoiceCursorUpdate` moves the two-line cursor, and the
  help text is Database text 16. Circle stores the cursor row as the mode
  (+0x1DBC of the context), opens the category list, clears the window of the
  list cursor and clears `enabled`. Cross sets the exit request and clears
  `enabled`.
- **Category list.** `categoryListUpdate` moves the list cursor, and the
  help text is again Database text 16 (0x10). While a notice waits (bit 0x01 of
  `gDatabaseEntryFlags[0]`), circle only clears that bit. Otherwise circle
  opens the entry list when the category under the cursor has unlocked
  entries (`categoryListHasEntries`), and cross goes back to the top choice.
- **Entry list.** `dbEntryListUpdate` runs the list, and the help text comes
  from the context. Circle opens the viewer. Cross goes back to the category
  list through `databaseCategoryListEnter`, which loads the data file and runs the
  bank scan again, so leaving a category refreshes all flags.
- **Entry viewer.** `dbEntryViewerUpdate` runs the viewer. Circle turns the
  page when the viewer reports status 1 and either the mode is not 0 or the
  category under the cursor is not 8: `dbEntryViewerFollowLink` decides, and a
  refused page plays system sound 3. Cross goes back to the entry list.

The entry list and the viewer are described on [The Data mode and
the Database viewers](database-viewer.md#the-database-entry-list).

```mermaid
stateDiagram-v2
    [*] --> TopChoice: databaseScreenInit
    TopChoice --> CategoryList: circle<br/>mode = row, load data, scan
    TopChoice --> Exit: cross
    CategoryList --> TopChoice: cross
    CategoryList --> EntryList: circle on a category<br/>with entries
    EntryList --> CategoryList: cross<br/>reload and rescan
    EntryList --> EntryViewer: circle
    EntryViewer --> EntryList: cross
    EntryViewer --> EntryViewer: circle, next page
    TopChoice --> Exit: triangle
    CategoryList --> Exit: triangle
    EntryList --> Exit: triangle
    EntryViewer --> Exit: triangle
    Exit --> [*]: databaseScreenShutdown
```

### One frame

`databaseScreenFrame()` runs from the menu's page update:

1. `menuPadUpdate()` copies pad 0 into the snapshot.
2. `sineWavesAdvance()` steps the pulse waves.
3. The state's `update` runs.
4. Triangle sets the exit request, R2 and L2 set their latches.
5. `helpBarTextSet(helpBarText)` shows the help text.

The menu then mirrors `databaseTopChoiceShown()` into its `MAIN_MENU_CONTROL_MAIN_KEYS`
bit, so the main menu's own keys only act while the top choice is shown. When
`databaseExitRequested()` reports the exit request, the menu shuts the screen down.

The draw runs from the menu's draw slot 8 only when the page is fully faded in
(alpha 0x80). `databaseScreenDraw()` calls `draw` and then, when
bit 0x01 of `gDatabaseEntryFlags[0]` is set, draws the completion notice.

```mermaid
sequenceDiagram
    participant M as saveLoadMenu
    participant F as databaseScreenFrame
    participant S as state update
    participant D as databaseScreenDraw
    M->>F: databasePageUpdate
    F->>F: pad snapshot, sine waves
    F->>S: update()
    S-->>F: may install another state
    F->>F: latch triangle, R2, L2
    F->>M: helpBarTextSet
    M->>M: databaseTopChoiceShown, databaseExitRequested
    M->>D: databasePageDraw (alpha 0x80)
    D->>D: draw()
    D->>D: notice box if byte 0 bit 0x01
```

### The notice box

The notice is a `NoticeBox`, a 0x2B0-byte record built on the stack and
drawn in the same frame by `databaseNoticeDraw()`. The Segment File
uses the same record for its own notice, and `src/main/dataMode.c` uses
it for several boxes of the viewer screens.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x000 | `s32` | `boxX` | Left edge |
| +0x004 | `s32` | `boxY` | Top edge |
| +0x008 | `s32` | `boxWidth` | Width |
| +0x00C | `s32` | `boxHeight` | Height |
| +0x010 | `s32` | `unk_010` | Set to 0x00FFFF00 by the init, not read by these files |
| +0x014 | `s32` | `lineCount` | Lines of the body text |
| +0x020 | `NjPlane` | `plane0` | The box, tint 0x734F4240 |
| +0x0E0 | `NjPlane` | `plane1` | The title bar, tint 0x73AA8D87 |
| +0x1A0 | `NjString` (0x100) | `textRecord` | The body text, style flags 12, zoom 15 x 15 |
| +0x2A0 | `const char *` | `title` | The title text. A zero title keeps the old one |

`noticeBoxLayout(object, body)` sizes the box to the text:

1. The body goes into the string and `njStringCountLines` gives the line
   count.
2. The width is the widest line (`njStringLayoutAll`) plus 32.
3. The height is `22 * lines + 26`.
4. The box is centred on the 512 x 448 screen.
5. The title bar sits 4 pixels inside the box, `width - 7` wide and 18 high.
   The body starts at (`x + 17`, `y + 24`).

The table `gNoticeBoxDefaults` (two rows of x, y, width and height: 65, 195,
385, 56 for one line and 65, 185, 385, 77 for more) is copied into the record
first and then overwritten by the computed values, so it has no visible
effect.

`noticeBoxDraw` draws the box with a blended frame (`njPlaneDrawBoxBlend`,
inset 34), the title bar, one rule per line 22 pixels apart in colour
0x8078635F, the title centred on x = 256 at `y + 7` in colour 0x80562E2D, and
the body text.

## The category list

`src/main/categoryList.c` draws the top choice and the category list. The rows
are categories with their percentages, each one a row widget.

### The work area

The file owns one static block, `gCategoryListState` (0x1F60 bytes at
0x602570). The source reaches its parts through labels that point inside it.

| Offset | Label | Size | Contents |
| --- | --- | --- | --- |
| +0x0000 | | 4 | Pointer to the Database context, set by `categoryListBindContext` |
| +0x0010 | `gTopChoiceStrings` | 2 x 0x100 | The two strings of the top choice |
| +0x0210 | `gCategoryRows` | 10 x 0x1A0 | The ten category rows of mode 0 |
| +0x1250 | `gCategoryTotalRow` | 0x1A0 | The total percentage row |
| +0x13F0 | | 4 | A copy of the mode, set when the rows are refreshed |
| +0x13F4 | `gTopChoiceCursor` | 0x28 | The cursor of the top choice |
| +0x141C | `gCategoryListCursor` | 0x28 | The cursor of the category list |
| +0x1444 | | 4 | Width of the mode 1 panel |
| +0x1450 | | 0x100 | The frame of the mode 1 panel (a plane host, see [List window frames](#list-window-frames)) |
| +0x1550 | | 10 x 0x100 | The ten row strings of mode 1 |
| +0x1F50 | `gCategoryListHasEntries` | 4 | 1 when the category under the cursor has unlocked entries |

The two cursors are counters of `src/main/listCursor.c` (see [The list
cursor](database-viewer.md#the-list-cursor)). A counter holds a window start, a cursor row
inside the window and the number of rows, and `listCursorUpdate` moves
it with the pad. `categoryListHasEntries()` returns the word at +0x1F50.

### The top choice

`topChoiceOpen()` builds the two lines from Database texts 47 and
48 at layout point 10 of `gCategoryListLayout` (16, 47), 28 pixels in, the
second line 25 pixels below the first. Its counter has two rows and starts on
the current mode, so the cursor comes back to the list that was open last.

`topChoiceDraw()` draws one bar per line, 190 x 25 pixels, and the
string over it. The line under the cursor gets a framed bar whose level
follows `menuPulseFastGet()`, the other one an empty frame. Text 47 of
`mnu\us\njDBcommon.bin` is "By Category" and text 48 "Alphabetical". The
first line is mode 0, which loads `DBC.bin` with its banks by category, and
the second line mode 1, which loads `DBC2.bin` with its banks by first letter
(see [Game data tables](../formats/game-tables.md#dbcbin-and-dbc2bin)).

### Mode 0: rows with percentages

`categoryListSetup()` builds the rows of the current mode and sets up the
list counter: no wrap, as many rows as the context has listed banks, and a
window of at most `CATEGORY_WINDOW_ROWS` (10) rows. For mode 0 it calls
`categoryRowsInit()`, which places the ten row widgets at layout
points 0 to 9 (x = 32, y = 47 + 25 per row) and sets the panel width to
`gCategoryPanelDefaults[0]` (223).

A row widget is a `CategoryRow`.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x000 | `float` | `offset_x` | Left edge of the row |
| +0x004 | `float` | `offset_y` | Top edge |
| +0x010 | `NjPlane` (0xC0) | `plane_10` | Name box, 152 x 25 |
| +0x0D0 | `NjPlane` (0xC0) | `plane_D0` | Percentage box, 71 x 25, at `x + 152` |
| +0x190 | `const char *` | `title` | The category title. A zero value keeps the old one |
| +0x194 | `s32` | `percentage` | The percentage |
| +0x198 | `s8` | `flag_198` | Row state, below |
| +0x199 | `s8` | `flag_199` | When set, the percentage box, the `%` sign and the digits are hidden |

`categoryRowsUpdate()` refreshes the ten rows from the bank records
of the window: the title, the percentage and the state. A bank with 0% is
dimmed. The row of the bank under the cursor is highlighted, and when it has
unlocked entries `gCategoryListHasEntries` is set.

The rows of mode 0 show every bank in data order, but the list counter counts
only the listed banks, and the bank under the cursor is looked up in
`listedSlots`. The cursor therefore jumps over the dimmed rows of categories
that have no unlocked entry yet.

| `flag_198` | Row | Text colour | Highlight |
| --- | --- | --- | --- |
| 0 | Normal | 0x80656565 | none |
| 1 | Under the cursor, with entries | 0x80767B5D | A rectangle over the name box in 0xE3FF5F whose alpha follows the sine wave |
| 2 | No unlocked entry | 0x80323232 | none |
| 3 | Under the cursor, no entry | 0x80323232 | the same rectangle |

`categoryRowsDraw()` draws the ten rows. A row whose bank has a new
entry gets the pulsing marker of `planeSineFadeDraw` at its left edge. The
total row `gCategoryTotalRow` comes last: `categoryTotalRowDraw` puts it
at layout point 11 (113, 346) with two dark planes, Database text 4 as its
caption, a `%` sign and the total percentage from word 0 of the context.

### Mode 1: the plain panel

For any other mode `categoryPanelInit()` builds a single framed
panel. The frame is a plane host at (32, 47) with Database text 1 as its
title, ten rows of 22 pixels and a first rule 16 pixels below the top. The
panel is 223 pixels wide, or 207 when there are 11 or more listed categories,
to leave room for a scroll bar. The ten row strings sit 14 pixels in.

The rows of this mode show only the banks that have unlocked entries
(`listedSlots`), in their order. `categoryPanelRowsRefresh()` sets each
string to the bank title, grey (0x80626262) for a bank with entries, dark
(0x80323232) for one with none, and 0x80767B5D for the row under the cursor.
Rows past the end get no text.

`categoryPanelDraw()` draws the frame, the row strings, the new-entry
markers, a cursor bar over the current row and the scroll bar. The cursor bar
is two rectangles in 0xE3FF5F: from the left edge to one fifth of the width
it fades from solid to a pulsing alpha, and from there to the right edge it
fades back. The scroll bar (`scrollBarDraw`) is 16 pixels wide at the right
of the panel and only appears with 11 or more categories. The total
percentage row is drawn here too.

### The refresh

`categoryListUpdate()` runs every frame of the category list and once
after each state change.

1. It clears `gCategoryListHasEntries` and the window start of the context.
2. Unless a notice waits, `listCursorUpdate` moves the list cursor.
3. The cursor row and the window start go into the context, and
   `cursorIndex` becomes their sum. The bank under the cursor is read
   from `listedSlots` at that index.
4. Mode 0 refreshes the row widgets, mode 1 the row strings.
5. The total row takes word 0 of the context as its percentage.

`categoryListWindowRestore()` copies the window kept in the context back into
the counter when the category list opens, so the cursor returns to the row it
left. `categoryListWindowReset()` resets the window to the top when a list
is chosen at the top choice. `categoryListCountListed()` counts the rows
of the window whose bank has a nonzero percentage and stores the count as the
counter's row count, and `categoryListCountRead()` reads the list
counter's count. Neither has a caller.

```mermaid
flowchart LR
    A["databaseCategoryListEnter"] --> B["databaseDataRefresh<br/>load + scan"]
    B --> C["categoryListSetup<br/>rows or panel"]
    C --> D["categoryListWindowRestore<br/>restore window"]
    D --> E["categoryListUpdate"]
    E --> F{"mode"}
    F -->|"0"| G["categoryRowsUpdate"]
    F -->|"other"| H["categoryPanelRowsRefresh"]
    G --> I["categoryRowsDraw"]
    H --> J["categoryPanelDraw"]
```

## List window frames

`src/main/listFrame.c` draws the framed list window that every list of
the Database and its viewers uses: the category panel of mode 1, the entry
list and its detail frame (`src/main/dbEntryList.c`), the viewer panels
(`src/main/dbEntryViewer.c`, `src/main/modelViewer.c`,
`src/main/dataMode.c`). The frame is the head of a plane host record
(see [The nj 2D layer](../libraries/nj.md)), and the setters of the plane
host fill the fields that the file reads.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `float` | `offsetX` | Left edge |
| +0x04 | `float` | `offsetY` | Top edge |
| +0x10 | `float` | `originX` | Width |
| +0x14 | `float` | `originY` | Height, computed |
| +0x20 | `NjPlane` | `plane` | The box |
| +0xE0 | `s32` | `slotStride` | Row height |
| +0xE4 | `s32` | `slotBase` | Distance from the top edge to the first rule |
| +0xF0 | `float` | `x` | Title position inside the frame |
| +0xF4 | `float` | `y` | |
| +0xF8 | `const char *` | `text` | Title, none when 0 |
| +0xFC | `s32` | `slotLast` | Number of rows |

- `listFrameSetPosition(frame, x, y)` sets the title position.
- `listFrameSetPlane(frame)` computes the height as
  `slotStride * slotLast + 2 * slotBase`, places the box and tints it
  0x73221E1D.
- `listFrameDraw(frame)` draws the box with a blended frame (inset 0x22,
  colour 0x73312A29), then `slotLast + 1` horizontal rules 3 pixels inside
  the left and right edges, the first one `slotBase` below the top and the
  next ones `slotStride` apart, in colour (50, 55, 66, 128). The title comes
  last in colour 0x80562E2D, size 13.

```text
offsetX, offsetY
+-------------------------------------------+
|  title (x, y)                             |
|-------------------------------------------|  slotBase
|  row 0                                    |
|-------------------------------------------|  + slotStride
|  row 1                                    |
|-------------------------------------------|
|  ...                                      |
|-------------------------------------------|  slotLast + 1 rules
|                                           |  slotBase
+-------------------------------------------+
height = slotStride * slotLast + 2 * slotBase
```

## The menu pad snapshot

The Database, the Segment File and the viewer screens read the pad through a
copy of their own, `gMenuPad` in `src/main/menuPad.c`
(0x5EFE50). It is pad 0, masked and
frozen once per frame, so that every function of the frame sees the same
buttons. The array has three 16-byte records, and only record 0 is used.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `u16` | `directionHeld` | Buttons held |
| +0x02 | `u16` | `directionPressed` | Buttons pressed in this frame |
| +0x04 | `u16` | `repeated` | Buttons pressed or repeating (the pad's repeat word) |
| +0x06 | `u16` | `previousDirectionPressed` | The pressed word of the previous frame |
| +0x08 | `u16` | `groupPressed` | A second pressed word of the pad record |
| +0x0A | `u16` | `groupRepeated` | A second repeat word of the pad record |
| +0x0C | `s8` | `rightStickX` | Right stick |
| +0x0D | `s8` | `rightStickY` | |
| +0x0E | `s8` | `leftStickX` | Left stick |
| +0x0F | `s8` | `leftStickY` | |

- `menuPadUpdate()` copies `PadData[0]` (see
  [xgl](../libraries/xgl.md)). All five button words are masked with
  `sMenuPadMask`, a 16-bit mask that `menuPadReset` sets to -1
  (all bits pass) and that nothing else changes.
- `menuPadReset()` clears the record and the mask.
- `menuPadGet()` returns the record.
- `menuPadHeldTest(mask)`, `menuPadPressedTest(mask)` and
  `menuPadRepeatedTest(mask)` test the held, pressed and repeat words.
- `padCirclePressedAlone(mask)` reads `PadData[0]` directly and returns 1
  when a button of `mask` is pressed while no direction key and no shoulder
  button (0xF00F) is held. The event viewer test screen uses it.

The screens move cursors on the repeat word, so a held direction keeps moving
after the delay that `xglPadSetRepeat` sets. Wrapping from the last row to
the first is tested on the pressed word, so a held key stops at the end of a
list and a new press is needed to wrap.

## The Segment File screen

`src/main/segmentFile.c` is the Segment File. The screen lists the fifteen Segment
Addresses in three frames that scroll through a ring of fifteen, and opens a
detail view with a picture and a text for every door whose three conditions
are met.

### Data on the disc

`doorTableLoad()` loads the door table with key 0x09000009 into the
static buffer `gSegmentDoorTable` (10240 bytes at 0x5FD380) and waits for the
read. The table uses the offset layout of [Offset tables](#offset-tables).

- Word 1 is the offset of the door records, 12 words per door.
  `doorRecordRead(words, door)` copies the words of door `door`
  (counted from 0) into a local array.
- Word 3 is the offset of the text sub-table. `doorTextGet(n)`
  returns text `n`.

| Record word | Kind | Use on screen |
| --- | --- | --- |
| 1 | text | Door name, drawn at the top of the door frame |
| 2 | text | The text of the first line of the frame, shown once the door was found |
| 3 | word | Prize item category |
| 4 | word | Prize item id. Words 3 and 4 form the (category, id) pair of [Item names by category](#item-names-by-category) |
| 5 | text | Sheet text while the door is under the cursor in the list |
| 6 | text | The long text of the detail view |
| 7 | text | Sheet text in the detail view |
| 8 | text | Read but not used |

| Text | String in the file | Use |
| --- | --- | --- |
| 0 | "Segment File" | Help bar text, set every frame |
| 1, 2, 3, 4 | "Switch", "Details", "Back", "Close" | Key guide texts of R1, circle, cross and triangle |
| 5, 6 | "LOCATION", "TREASURE" | Captions of the two lines of a frame |
| 7, 8, 6 | "ADDRESS", "DECODER", "TREASURE" | Captions of the three condition lines |
| 9 | "NO DATA" | Shown in place of a door, a name or a prize that the player has not found yet |
| 10 | "IN PROGRESS" | Status of a door with some conditions met |
| 11 | "COMPLETE" | Status of a complete door |
| 12 | "DETAILS" | Title of the detail text panel |
| 13 | "PAGE" | Title of the counter panel |
| 14 | "15" | The total after the slash of the counter |
| 15, 16 | "CONGRATULATIONS!", "You've completed the Segment File." | Title and body of the completion notice |

Three strings of the file are single characters stored as words in its small
data: `gDoorMarkText` is `"*"` (the word 42), `gDoorColonText`
is `":"` (58) and `gDoorSlashText` is `"/"` (47).

Two picture sets are loaded in the background. `segmentFileInit` takes two
pool blocks, 0x20000 bytes for the small door icons and 0x54000 bytes for the
large door pictures. `doorIconsLoadStart()` starts the icon load (key
0x09010007), and its completion callback `pictureLoadCallback` starts the
picture load (key 0x09010006). The callback receives the load command, whose
parameter word points at `loadState`.

```mermaid
stateDiagram-v2
    [*] --> S0: segmentFileRelease or never started
    S0 --> S1: doorIconsLoadStart<br/>key 0x09010007
    S1 --> S2: callback (icons ready)
    S2 --> S3: doorPicturesLoadStart<br/>key 0x09010006
    S3 --> S4: callback
    S4 --> S5: same callback
    S5 --> S0: segmentFileRelease
    note right of S2: icons drawn from loadState >= 2
    note right of S5: large picture drawn at loadState 5
```

### The state record

`gSegmentFile` (0x1FC0 bytes at 0x5FFB80) holds the whole screen. The labels
`gDoorFrames`, `gSegmentFileSlidePhase`, `gSegmentFilePhase` and
`gSegmentDoorDecoderFlags` used in some functions are addresses inside it.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x0000 | `s32[14]` | `unk_00` to `unk_34` | Seven key guide pairs of button and text: triangle and text 4, cross and text 3, circle and text 2, R1 and text 1, L1 without text, R2 and message text 0x23, L2 without text |
| +0x0040 | `PlaneObject[3]` | `planeObjects` | The three door frames, 0x810 bytes each (`gDoorFrames`) |
| +0x1870 | `SegmentDoor[15]` | `doors` | The fifteen doors, 0x10 bytes each |
| +0x1960 | `float[2]` | `detailPanelOrigin` | Origin of the detail text panel (41, 176) |
| +0x1970 | `float[2]` | `detailTitlePos` | Position of its title (56, 179) |
| +0x1980 | `NjString` | `textLayoutString` | The long text of the detail view |
| +0x1A90 | `NjPlane` | `textLayoutPlaneA` | Black backing of the large picture, 124 x 140 |
| +0x1B50 | `NjPlane` | `textLayoutPlaneB` | The large picture, 122 x 136 |
| +0x1C10 | `float[2]` | `layoutX`, `layoutY` | Origin of the counter panel (178, 322) |
| +0x1C20 | `float[2]` | `layoutMarginA`, `layoutMarginB` | Position of its title (233, 324) |
| +0x1C30 | `NjString[3]` | `layoutStrings` | The counter: number, slash, total |
| +0x1F30 | `s32` | `slidePhase` | Slide phase, below (`gSegmentFileSlidePhase`) |
| +0x1F34 | `s32` | `pollStatus` | Screen phase, below (`gSegmentFilePhase`) |
| +0x1F38 | `s32[3]` | `frameDoor` | Door shown in each frame |
| +0x1F44 | `s32[15]` | `completeDoors` | Doors that are complete, in order |
| +0x1F80 | `s32` | `largePoolBuffer` | Block of the large pictures |
| +0x1F84 | `s32` | `smallPoolBuffer` | Block of the icons |
| +0x1F88 | `s32` | `loadState` | Picture load progress, 0 to 5 |
| +0x1F8C | `s32` | `lastSelectedRecord` | Door under the cursor in the previous frame |
| +0x1F90 | `const char *` | `sheetText` | Sheet text, sent to `helpLineSetText` every frame |
| +0x1F94 | `s8` | `cursorFrame` | Frame under the cursor, 0 to 2 |
| +0x1F95 | `s8` | `firstDoor` | Door shown in frame 0 |
| +0x1F96 | `s8` | `cursorDoor` | Door under the cursor |
| +0x1F97 | `s8` | `completeSlot` | Position of that door in `completeDoors` |
| +0x1F98 | `s8` | `completeCount` | Number of complete doors |

A door frame is a `PlaneObject`. Its first fields double as an axis of
`axisStepToLimit` in `src/main/njPlaneTint.c`: position at +0x00, speed at
+0x10 and target at +0x20.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x000 | `float` | `positionX` | Left edge, also the moving axis |
| +0x004 | `float` | `positionY` | Top edge |
| +0x010 | `float` | `unk_10` | Speed of the slide, -49.9 or 49.9 pixels per frame |
| +0x014 | `float` | `unk_14` | Set to 0, not read |
| +0x020 | `float` | `unk_20` | Target X of the slide |
| +0x024 | `float` | `unk_24` | Target Y, stored but not used by the slide |
| +0x030 | `s8` | `cursorRow` | Door number shown, 1 to 15 |
| +0x100 | `PlaneSlot[5]` | `planeSlots` | Planes of 0xC0 bytes: 0 to 2 are the three condition marks (26 x 10), 3 the icon frame (75 x 65, black), 4 the icon (71 x 61) |
| +0x4C0 | `NjString[3]` | `strings` | First line, second line and door name. Zoom 15, 15 and 14 |
| +0x800 | `s32` | `isLeftShifted` | 1 for the frame under the cursor |
| +0x804 | `s8` | `flags` | The three condition bits of the door shown |

A door is a `SegmentDoor`.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `u8` | `doorNumber` | Door number, 1 to 15 |
| +0x04 | `s32` | `stringLimitA` | Copied into the first line string when the frame is loaded. Nothing sets it, so it stays 0 |
| +0x08 | `s32` | `stringLimitB` | The same for the second line |
| +0x0C | `s8` | `hasDecoder` | 1 when the party owns the decoder of the door |
| +0x0D | `s8` | `hasPrize` | 1 when the party owns the prize of the door |

### Door state

A door has three conditions, kept as bits of the frame's `flags` by
`doorFrameLoadDoor`.

| Bit | Condition | Source |
| --- | --- | --- |
| 0x01 | The door was reached | its byte in `gSegmentDoorStates` is not 0, written by `seg.addrOn` |
| 0x02 | The decoder is owned | `hasDecoder`: `partyOwnsItem(8, door + 5)`, the item of category 8 with id 5 to 19 |
| 0x04 | The prize is owned | `hasPrize`: `partyOwnsItem(word 3, word 4)` of the door record |

`doorFlagsRefresh()` computes `hasDecoder` and `hasPrize` for all fifteen doors
once, when the screen starts. The Xeno Series Wiki describes the Segment File
as the record of the addresses found and the decoders obtained, and every door
as opening with its own decoder and holding a prize, which matches these three
bits. A door with all three bits (`flags == 7`) is complete.
`completeDoorsBuild()` puts every complete door into `completeDoors`, counts
them in `completeCount` and returns 1 when all fifteen are complete. In
that case, and when bit 0x10 of `gDatabaseEntryFlags[0]` is still clear, the
refresh sets bits 0x08 and 0x10 of that byte: the Segment File shows its
completion notice once and `seg.getComplete` starts returning 1. The wiki
names the reward for opening all fifteen doors as KOS-MOS's swimsuit, which a
script would give after testing `seg.getComplete`.

The file also keeps a fixed table of fifteen (category, id) pairs,
`gSegmentDoorPrizePairs`. `doorsPrizeOwnedCount()` counts the doors that
are reached, have their decoder and whose pair of this table is owned. It has
no caller in the source. The pairs line up with the prizes the Xeno Series
Wiki lists for each door (names from the wiki, not from the code): the four
category 8 pairs belong to the four doors whose prizes are Erde Kaiser
devices.

| Door | Pair | Prize according to the wiki |
| --- | --- | --- |
| 1 | (3, 10) | Witch's Eye |
| 2 | (5, 16) | G-Ignis III |
| 3 | (8, 4) | EK Σ Device |
| 4 | (1, 56) | KWP-XI |
| 5 | (8, 2) | EK Fury Device |
| 6 | (8, 3) | EK Dark Device |
| 7 | (3, 32) | Ring of Coercion |
| 8 | (3, 109) | Tears River |
| 9 | (8, 1) | EK Device |
| 10 | (2, 6) | KAP-NAR |
| 11 | (3, 119) | Sweet Pain |
| 12 | (1, 7) | Guardian |
| 13 | (3, 108) | Dragon's Eye |
| 14 | (3, 120) | Iron Maiden |
| 15 | (1, 18) | Hinoka Kagura |

The rest of the door state helpers have no caller in the source:
`doorStatesClear` and `doorStatesReset` clear the fifteen state bytes,
`doorDecoderFlagsClear`, `doorDecoderFlagSet`, `doorDecoderFlagGet` and their `D`
counterparts access the two flags of every door, and `doorFlagsClearAll`
runs the three clears. `doorStateGet` and `doorStateSet` are the
accessors of the `seg` natives.

### Start

`segmentFileInit()` sets up the screen:

1. The slide phase becomes 4, the three frame indices 0, 1, 2, the cursor and
   the first door 0.
2. Two pool blocks are taken for the pictures.
3. The door table is loaded and waited for.
4. The key guide pairs are filled.
5. The icon load starts.
6. The door flags are cleared and refreshed, and the complete list is built.
7. The pulse waves restart, the pad repeats like on the Database screen
   (`xglPadSetRepeat(0, 0xF00C, 10, 3)`) and the pad snapshot is cleared.
8. `pollStatus` and the three result flags become 0.

### Screen phases

The screen runs in four phases of `pollStatus` and a slide phase
`slidePhase`. `segmentFileStep()` runs the phase, and `segmentFileDraw()`
draws the list in phase 1 and the detail view in phase 3.

| `pollStatus` | Work in `segmentFileStep` |
| --- | --- |
| 0 | Key guide of the list (triangle, cross, circle, R2, L2), the three frames are built at x = 520, off the right edge, and the slide in starts. Moves to 1 |
| 1 | The list: frame contents, slide, cursor position |
| 2 | Key guide of the detail view (triangle, cross, R1, L1, R2, L2) and `segmentFileDetailSetup`, which builds the detail view. Moves to 3 |
| 3 | The detail view: the door under the cursor is loaded into frame 0 every frame |

| `slidePhase` | Meaning |
| --- | --- |
| 1 | The frames slide in from x = 520 at 49.9 pixels per frame. The frame under the cursor stops at x = 21, the others at x = 41 |
| 2 | The list is idle and takes input. Every frame the frame under the cursor is placed at x = 21 and the others at x = 41 |
| 3 | The frames slide out to x = 520 |
| 4 | The slide out ended (`pollStatus` becomes 2), or the detail view is open |

The frames sit at y = 63, 166 and 269 (`gDoorFrameBasePositions`), 103 pixels
apart, and the frame under the cursor stands 20 pixels further left than the
others. All three slides end together because `segmentFileSlideStep`
only moves to the next phase when all three axes have arrived.

```mermaid
stateDiagram-v2
    [*] --> Setup: segmentFileInit (pollStatus 0)
    Setup --> SlideIn: segmentFileSetupFrames<br/>segmentFileSlideInStart
    SlideIn --> List: all frames arrived (slidePhase 2)
    List --> SlideOut: circle on a complete door
    List --> List: circle on another door, sound 3
    SlideOut --> DetailSetup: all frames gone (pollStatus 2)
    DetailSetup --> Detail: segmentFileDetailSetup (pollStatus 3)
    Detail --> Setup: cross
    Detail --> Detail: R1 or L1, next or previous complete door
    List --> Done: cross or triangle
    Detail --> Done: triangle
    Done --> [*]: segmentFileRelease
```

### Input

`segmentFileInputUpdate()` reads the pad snapshot once per frame and sets three
result flags. `segmentFileDone()` is the done test of the menu page.
`segmentFileR2Pressed()` and `segmentFileL2Pressed()` have no caller, so R2 and L2
do nothing although the key guide lists them.

| Button | Phase | Effect |
| --- | --- | --- |
| up, down (repeat word) | list, idle | Moves the cursor between the three frames. Past the top or bottom frame the ring of doors scrolls by one, wrapping between door 15 and door 1. When the cursor frame shows door 1 (up) or door 15 (down), the wrap needs a fresh press. System sound 1 |
| circle | list, idle | On a complete door: system sound 2, slide out, the door's place in the complete list is looked up. On any other door: system sound 3 |
| cross | list | System sound 6, flag A (leave the screen) |
| cross | detail | System sound 6, back to phase 0 with the current door in frame 0 |
| R1, L1 (repeat word) | detail | Next or previous complete door, with system sound 1. Wrapping from the last to the first needs a fresh press |
| triangle | any | Flag A. The menu page then sees triangle pressed and closes the whole menu |
| R2, L2 | any | Flags B and C, which nothing reads |
| circle | notice shown | Clears bit 0x08 of `gDatabaseEntryFlags[0]`. No other input is read while the notice is shown |

While the frames slide (setup steps 1 and 3) circle and cross are ignored.
When the door under the cursor changes, `sineWavesReset()` restarts the
pulse so the highlight starts from the same phase for every door.

### Drawing the list

`segmentFileListDraw()` draws phase 1.

1. Each frame is drawn by `doorFrameDraw`.
2. The two frames that are not under the cursor get a dark veil of 431 x 103
   pixels (`doorFrameVeilDraw`, tint word 0x40000000).
3. Two rotated sprites, scale 256, at (248, 45) and (248, 373) mark the top
   and bottom of the list. Their alpha follows the pulse.
4. The frame under the cursor gets a glowing border of 431 x 103 pixels
   (`doorFrameBorderDraw`) whose alpha is the pulse plus 64.

A door frame, with its corner at (x, y):

| Element | Position | Contents |
| --- | --- | --- |
| Box | (x, y + 32) to (x + 431, y + 135) | Blended dark box, colour 0x73221E1D |
| Title bar | (x + 4, y + 36) to (x + 428, y + 54) | Solid 0x803A2823 on the left half, fading out on the right half |
| Mark | (x + 12, y + 38) | The string `"*"` |
| Door name | (x + 28, y + 3) | Record word 1 |
| Rules | x + 107 to x + 284 at y + 30, 62 and 94 | Colour (50, 55, 66, 128) |
| First line | (x + 109, y + 42) | Record word 2 once the door was reached, else text 9 |
| Second line | (x + 109, y + 74) | Prize name once the prize is owned, else text 9 |
| Captions | (x + 107, y + 64) and (x + 107, y + 96) | Texts 5 and 6 |
| Condition captions | x + 300, at y + 76, 94 and 112, with `":"` at x + 380 | Texts 7, 8 and 6 |
| Status | right edge at x + 419, y + 37 | Text 11 (complete, colour 0x80865CFF), text 9 (nothing, 0x80AC5B5A) or text 10 (partial, 0x80A8B369) |
| Condition marks | (x + 395, y + 47), (x + 395, y + 65), (x + 395, y + 83) | One mark per condition bit |
| Icon | frame at (x + 13, y + 29), icon at (x + 15, y + 31) | Icon `door - 1` of the icon set once the door was reached and the icons are loaded, else text 9 at (x + 17, y + 87) |

`doorConditionMarkDraw(x, y, selected)` draws a condition mark: glyph 0x1D for
a met condition of a complete door and 0x1E otherwise, plus a glow glyph 0x1F
whose tint is (95, 255, 227) or (128, 137, 249) and whose level falls with
the pulse. A complete door draws all three marks as met. A partial door draws
a mark only for each condition it has.

### The detail view

`segmentFileDetailSetup()` builds the detail view for the door under the cursor:
frame 0 at (41, 63) under the cursor, the long text and its pictures
(`detailTextPanelInit`) and the counter (`doorCounterInit`).
`segmentFileDetailDraw()` draws it every frame.

- **The door frame** is drawn as in the list.
- **The text panel** (`detailTextPanelDraw`) is a box of 294 x 137 pixels at
  (41, 176) with six rules 22 pixels apart, the title text 12 at (56, 179)
  and the long text (record word 6) as a text window of five visible lines at
  (55, 194). Beside the box, at (348, 176), the large picture of the door is
  drawn from the picture set once its load reached state 5.
- **The counter panel** (`doorCounterDraw`) is a box of 156 x 50 pixels at
  (178, 322) with two rules, title text 13, and the counter: the door number,
  a slash and text 14.
- **Two side sprites**, scale 272, at (15, 181) and (480, 181), show that L1
  and R1 page through the complete doors. Their alpha runs opposite to the
  pulse.

### The completion notice

When bit 0x08 of `gDatabaseEntryFlags[0]` is set, `segmentFileDraw` also
calls `segmentFileNoticeDraw()`, which builds and draws a notice box (see [The
notice box](#the-notice-box)) with text 15 as title and text 16 as body. The
notice appears over both phases until circle clears the bit.

### Leaving

When flag A is set, the menu page clears `MAIN_MENU_CONTROL_NO_EXIT` and
calls `segmentFileRelease()`, which sets `loadState` to 0, frees both
picture blocks and clears the help bar text. The empty hooks
`segmentFileDoorLoadBegin`, `segmentFileDoorLoadEnd`, `detailDoorLoadBegin` and
`detailDoorLoadEnd` are called around the frame reload of the detail view and
do nothing.

## Battle message window and markers

`src/main/battleHudWidgets.c` belongs to the battle screen. The battle HUD resets its
parts when it starts, steps them in its update and draws them in its draw
pass, in both of its main loops (`src/main/hudSequence.c` and
`src/main/hudScene.c`, see [The battle HUD](battle-hud.md)). Nothing in it plays sound except the
two system sounds of the message window.

| Part | State | Reset | Step | Draw | Driven by |
| --- | --- | --- | --- | --- | --- |
| Message window | `gBattleMessageBytes` (0xA40 bytes, 0x5EF3E0) | `battleMessageReset` | `battleMessageStep` | `battleMessageDraw` | battle script natives, E.S. battle natives, the battle input routine |
| Pointer ring | `gPointerRingBlock` (0x9A0 bytes, 0x5EEA40) | `pointerRingInit` | `pointerRingStep` | `pointerRingDraw` | battle script natives |
| Unit markers | `gUnitMarkers[5]` (0x40 bytes each, 0x5EE490) | `unitMarkersClear` | `unitMarkersStep` | `unitMarkersDraw` | the OV02 enemy session and the E.S. menu |
| Target panel | `gAnalysisPanelBlock` (0x470 bytes, 0x5EE5D0) | `analysisPanelReset` | `analysisPanelStep` | `analysisPanelDraw` | two battle commands, the E.S. attack sequence |
| HUD labels | none | | | `hudLabelDraw` | the HUD's slot and marker code |

```mermaid
flowchart LR
    subgraph START["HUD start"]
        A1["unitMarkersClear"] --> A2["analysisPanelReset"] --> A3["battleMessageReset"] --> A4["pointerRingInit"]
    end
    subgraph UPD["HUD update"]
        B1["unitMarkersStep"] --> B2["analysisPanelStep"] --> B3["battleMessageStep"] --> B4["pointerRingStep"]
    end
    subgraph DRW["HUD draw"]
        C1["unitMarkersDraw"] --> C2["analysisPanelDraw"] --> C3["battleMessageDraw"] --> C4["pointerRingDraw"]
    end
    START --> UPD --> DRW
```

### The message window

The message window is a framed text box that battle scripts open for
tutorial and story messages. Its text can be split into pages by three
marks.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x000 | `float` | `x` | Left edge, -1 until a text starts |
| +0x004 | `float` | `y` | Top edge |
| +0x010 | 0x100 bytes | `frame` | The frame, a plane host with rows of 24 pixels and a first rule 2 pixels below the top |
| +0x110 | `NjString` | `textString` | The text string, zoom 15, style flags 12 |
| +0x210 | `const char *` | `unk_210` | The text as it was started |
| +0x214 | `const char *` | `textSource` | The current page |
| +0x218 | `const char *` | `textNext` | The text after the last page mark |
| +0x21C | `const char *` | `unk_21C` | The page laid out last |
| +0x220 | `s32` | `requestedX` | The x asked for. A negative value centres the box |
| +0x224 | `s32` | `markLineWidth` | Width of the line that ends with a page mark |
| +0x228 | `s32` | `boxWidth` | Width of the box |
| +0x22C | `s32` | `lineCount` | Number of lines on the page |
| +0x230 | `s32` | `flags[0]` | 1 while the window is open |
| +0x234 | `s32` | `flags[1]` | Kind of the page mark that ended the page, 0 for none |
| +0x238 | `u8[0x800]` | `stringBuffer` | The page as it is drawn |
| +0xA38 | `s8` | `cursorFrame` | Frame counter, 0 to 31 |

The text is EUC-JP. `battleMessageLayoutPage` copies it into the page buffer one
character at a time (`xglFontCopyTextUnit` gives the length of each), and
measures every line on a scratch line with `njStringLayoutCount`. The
scratch line starts with the font control bytes 0x12 0x0F 0x0F and 0x19 0x03
(`gBattleMessageHeaderBytes`, `gBattleMessagePrefixBytes`), so lines are measured at the
size they are drawn with (see [Fonts and text](../libraries/fonts-and-text.md)
for the control codes).

| Sequence | Meaning | Effect |
| --- | --- | --- |
| backslash and `n` (0x5C 0x6E) | Line break | Kept in the page. The line count grows and the widest line is kept |
| 0xA1 0xFC | Page mark, kind 1 | The page ends here |
| 0xA2 0xA3 | Page mark, kind 2 | The page ends here |
| 0xA2 0xA5 | Page mark, kind 3 | The page ends here |

In JIS X 0208 the three marks are the full-width shapes ●, ■ and ▲. When the
layout meets one, it stores the width of the line so far, replaces the mark
by the 10-byte control sequence 0x15 0x02 0x02 0x14 0x20 0x15 0x02 0x02 0x04
0x00 in both the page and the scratch line, skips one line feed byte (0x0A)
right after the mark, records the kind and remembers where the next page
starts. The three kinds are handled the same way by every function of this
file.

- `battleMessageStart(x, y, text)` stores the place and the text and sets up
  the string. A negative x is kept as the request and the box starts at 0.
- `battleMessageOpen()` plays system sound 4 and opens the window.
  `battleMessageClose()` plays system sound 5 and closes it.
- `battleMessageStep()` runs every frame. It lays out the current page,
  makes the box 32 pixels wider than the widest line, centres it on x = 256
  when the requested x was negative, keeps it inside the 512-pixel width and,
  with the height of the frame, inside the 448-pixel height. When the
  string's style flag 0x80 is set, the text is placed at x = 256.
- `battleMessageDraw()` draws the open window: the frame (`listFrameDraw`
  of [List window frames](#list-window-frames)) and the page. When the page
  ended on a mark, it also draws the page cursor with `njPlaneSpawnPair`:
  glyphs 0x87 and 0x88 just after the last line, the first one 4 pixels
  higher during the first 16 frames of every 32, so the cursor bobs.
- `battleMessageAdvance()` turns the page. With no mark pending it does
  nothing. With nothing after the mark it closes the window and resets the
  state. Otherwise the next page becomes current.
- `battleMessageIsOpen()` tells whether the window is open.

| Caller | File | What it does |
| --- | --- | --- |
| `batMsgOpen` | `src/ov02/batNativesMsgOpen.c` | Battle script native: opens the window at (argument 1, argument 2) with the script text named by argument 3 |
| `batMsgWait` | `src/ov02/batNativesMsgWindow.c` | Wait native: keeps the script waiting while the window is open and circle is not pressed |
| `batMsgClose` | `src/ov02/batNativesMsgWindow.c` | Closes the window |
| `roboVmMessageWindowStart`, `roboWaitMessageWindowEnabled`, `roboVmMessageWindowStop` | `src/ov02/robo_script.c` | The same three for E.S. battle scripts. The start reads a fourth argument and ignores it |
| `battleMessageUpdateFlags` | `src/ov02/robo_menu.c` | Battle input: Start, circle or cross turn the page while the window is open |
| event viewer test | `src/main/battleHudBench.c` | Triangle opens a test text centred at y = 150, circle turns the page |

```mermaid
sequenceDiagram
    participant S as Battle script
    participant W as Message window
    participant H as HUD loop
    participant P as Battle input
    S->>W: battleMessageStart(x, y, text)
    S->>W: battleMessageOpen (sound 4)
    loop every frame
        H->>W: battleMessageStep
        H->>W: battleMessageDraw (frame, page, cursor)
    end
    S->>W: wait native while open
    P->>W: circle, cross or Start: battleMessageAdvance
    W-->>W: next page, or close when no text is left
    S->>W: battleMessageClose (sound 5)
```

### The pointer ring

`gPointerRingBlock` is a ring of twelve 40 x 40 pieces that turns around a screen
point. Battle scripts place it with `batShowCursor(x, y)` in
`src/ov02/batNativesMsgWindow.c` (and its E.S. twin in
`src/ov02/robo_unit_natives.c`), which sets the origin with
`pointerRingSetOrigin` and turns the ring on with `pointerRingSetActive(1)`.
`batHideCursor()` turns it off. In the battle native table
(`src/ov02/formation_records.c`) the two natives are named `showCursor` and
`hideCursor`. Only four battle scripts import them: `bat\us\UMD_B01.sb`,
`UMD_B03.sb`, `UMD_B04.sb` and `SPC_B01.sb`. These are the battles that
show the "Battle Tutorial" messages (turn order, enemy icons, Boost, back
attacks, E.S. attacks, Anima Awakening), so the ring points at the part of
the screen that a tutorial message explains.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x000 | `float[2]` | `origin` | Centre of the ring |
| +0x010 | 12 x 0xC0 bytes | `planeRecords` | The twelve pieces |
| +0x910 | `float[2][16]` | `matrix` | Two rotation matrices |
| +0x990 | `float` | `angle` | Current angle |
| +0x994 | `s32` | `active` | 1 while the ring is shown |

`pointerRingInit()` gives every piece a 40 x 40 origin, an orange tint
(128, 54, 0) and level 128, and sets the plane modes 4, 8 and 12 on the
second, third and fourth piece of each group of four. The four pieces of a
group are the four quarters of a square around the centre. The modes are the
flip bits of the plane (see [nj: Mode bits](../libraries/nj.md#mode-bits)):
4 mirrors the glyph left to right, 8 top to bottom and 12 both ways, so one
quarter glyph drawn four times makes the whole square.

`pointerRingStep()` advances the angle by 0.05235988 radians (3
degrees) per frame and wraps it at a full turn. The first group of four keeps
its square axis-aligned and is placed by its corner. The second group is
rotated by the angle and the third by the angle plus a quarter turn, both
through `xglVectorMulMat` on their corner quads, and both are moved to the
origin. `pointerRingDraw()` draws the first group with glyph 0x25 and
the two rotating groups with glyph 0x26 as free quads, but only while the
ring is active.

### Unit markers

Five marker slots show a short text burst over a unit. `unitMarkerBind(actor)`
takes the first free slot unless the actor already has one, and
`unitMarkerSetActor` gets the point to follow from the actor with
`XenoActorMulVector(actor, 2, point, 1)` (see [Actors](../libraries/actors.md)).
The OV02 enemy session reaches the bind through `labelSlotBind` in
`src/main/sceneStateLayout.c`, and the E.S. menu through a wrapper in
`src/main/sceneEntryLayout.c`. `unitMarkersReset` and
`unitMarkersClear` clear all five.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `XenoActor *` | `actor` | The unit. A zero actor ends the marker |
| +0x10 | 8 bytes | `point` | The point that is projected |
| +0x18 | `float` | `baseLevel` | Tested against 0, not changed by these files |
| +0x1C | `float` | `offsetLevel` | Grows with the spread, not read |
| +0x20 | `float` | `fadeLevel` | Alpha of the centre text |
| +0x24 | `float` | `spreadLevel` | Alpha of the glow, at most 128 |
| +0x28 | `float` | `phase` | Frame counter of the marker |
| +0x2C | `s32` | `screenX` | Screen position |
| +0x30 | `s32` | `screenY` | |
| +0x34 | `s32` | `linked` | 1 while the marker runs |

`unitMarkerStep` runs one frame of a marker:

1. The phase grows by one.
2. The centre alpha is 128 up to phase 16. After phase 60 it falls by
   5.818182 per frame (128 over 22 frames), and the marker ends at 0.
3. Between phase 7 and 14 the glow alpha grows by 4 per frame, after that it
   falls by 4.
4. The point is projected with the active camera of the studio. The screen
   position is clamped to x 60 to 452 and y 130 to 318. A point that does
   not project puts the marker at (60, 224).

`unitMarkerDraw` draws nine labels at the marker. The centre label is
white (kind 10). Up to phase 6 it is larger and shrinks to its normal height
of 18 pixels. Eight yellow labels (kind 11) at small offsets of 1 to 5
pixels around it form a glow whose alpha is the spread level.

```mermaid
flowchart LR
    A["unitMarkerBind(actor)"] --> B["phase 0..6<br/>centre text shrinks"]
    B --> C["phase 7..14<br/>glow grows +4"]
    C --> D["phase 15..60<br/>glow fades -4"]
    D --> E["phase 61..82<br/>centre fades -5.8"]
    E --> F["fade 0: slot free"]
```

### HUD labels

`hudLabelDraw(label)` takes a 0x28-byte record by value: position, size,
text, colour and alpha, then a kind at +0x24. The text comes from the HUD
text table through `hudTextLookup` (see [The battle
HUD](battle-hud.md)). The HUD's slot code (`src/main/hudPanels.c`,
`src/main/damageNumbers.c`, `src/main/hudBarsAndBanner.c`) calls it for the marker
texts of its slots.

| Kind | Colour (r, g, b) | Text | Drawing |
| --- | --- | --- | --- |
| 0 | | | nothing |
| 1, 8 | 174, 67, 80 | HUD text 0x11, 0x18 | one centred line |
| 2, 7 | 196, 178, 89 | HUD text 0x12, 0x17 | one centred line |
| 3, 5 | 90, 91, 172 | HUD text 0x13, 0x15 | one centred line |
| 4, 6 | 148, 117, 167 | HUD text 0x14, 0x16 | one centred line |
| 9 | 52, 89, 84 | HUD text 0x19 | one centred line |
| 10 | 255, 255, 255 | HUD texts 0x1A and 0x1B | two lines, the second 8 pixels right and 16 down |
| 11 | 255, 255, 100 | HUD texts 0x1A and 0x1B | the same in yellow |
| 12 to 15 | grey, alpha from the record | HUD text 0x1C to 0x1F | a string with style flags 0x88C |

### The target panel

`gAnalysisPanelBlock` is a panel of facts about one unit, drawn over the battle
screen. It fades in when `analysisPanelSetEnable(1)` is called and fades
out after `analysisPanelSetEnable(0)`, 16 alpha steps per frame up to 128.
Two places turn it on. `battleSpecialActionArm` in
`src/ov02/battle_special_action.c` does it for command kind 2 with command 0x40
and kind 3 with command 0x1A, and the command waits until circle or cross is
pressed. The E.S. attack sequence in `src/ov02/robo_attackseq_state.c` does
it when an effect flag of the attacker is raised and waits for circle or
cross in the same way. The two commands are named in the battle data file
`bat\us\batdat.bin`: ether 0x40 is "Analyze" and item 0x1A (26) is "Analyze
Ball". The E.S. side reaches the panel through its analysis state
`as_state_analyze` for the same item 26 (see
[E.S. battle commands](es-battle-commands.md#items-and-analysis)). The panel
is therefore the result screen of the analysis.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x000 | `float[2]` | `x`, `y` | Corner of the panel, (0, 101) after the reset |
| +0x080 | `TargetIconRow` | `iconRow` | The icon row |
| +0x460 | `s32` | `pageTimer` | Frames on the current page name |
| +0x464 | `s32` | `page` | Current page name |
| +0x468 | `s32` | `alpha` | 0 to 128 |
| +0x46C | `s32` | `cursorEnabled` | Fade target |

The data comes from `gTargetPanel` in `src/main/hudPanels.c`, the
HUD's record for the unit that has no party slot, which is the target. The
panel reads these fields of it:

| Offset | Meaning |
| --- | --- |
| +0x008 | The unit's name text |
| +0x124 | The unit id used for the lookups below |
| +0x128, +0x12C | First gauge, value and maximum |
| +0x130, +0x134 | Second gauge |
| +0x138, +0x13C | Third gauge |
| +0xCC8 | A mask of fifteen bits (1 to 15). -2 means a single default name |
| +0xCE2 | Five icon codes for the icon row |

Three lookups by unit id add more: `battleDropRecordGet` (a 32-bit
number, two 16-bit numbers and three items as 1-based item index plus
variant), `battleEnemyFlagsGet` (a kind word) and `batUnitRecordGet`
(a flag word).

`analysisPanelDraw(compact)` draws, in this order:

1. Two black gradient halves of 256 x 239 pixels, alpha at most 96.
2. The unit's name.
3. A kind name from bits 0xF0 of the kind word: message entries 0x46 (0),
   0x47 (0x10), 0x48 (0x20), 0x49 (0x30) or 0x6B (0x40).
4. A row of captions from the HUD text table (0, 1, 2, 0x20 to 0x27, 0x2B to
   0x30), each followed by `":"`.
5. The page name: when the mask is -2 message entry 0x67, otherwise the names
   `battlePairEntryTextGet(0, n, 0)` of the set bits. The panel shows one at a
   time and moves to the next every 31 frames.
6. Up to three item names through `itemNameByCategory`, `"-"` for an empty
   item.
7. The three gauges as value, a slash sprite and maximum.
8. A mode name from the two low bits of the flag word (message entries 0x42,
   0x44 or 0x43 for 0, 1 or 2) and message entry 0x66 when bit 0x10 is set.
9. The three numbers of the stats lookup.
10. Four symbols (glyphs 0x79, 0x78, 0x76, 0x77) beside four captions.
11. The icon row.

The panel is `compact` when `src/main/hudSequence.c` draws it. The compact
form drops the second and third gauge with their captions and the third item
with its caption, and pulls the lower rows up by 24 pixels. `src/main/hudScene.c` draws the
full form. All positions are points of `gAnalysisPanelLayout`, 36 (x, y)
pairs relative to the corner of the panel.

The icon row is a `TargetIconRow` (0x3E0 bytes): a position, five planes, a
16-bit level, five icon codes and a step of 24 pixels.
`analysisPanelStep` places it at point 30 of the panel (335, 133 from the
corner) and gives it the panel alpha as level. `targetIconRowDraw` draws five
boxes (glyph 0x7A) with the level capped at 64. In each box,
`targetIconDraw` shows the symbol of the code: codes 1 to 4 are glyphs
0x76 to 0x79, the same four symbols as in step 10, and 0 draws nothing. The
atlas cells 0 to 4 are drawn under the boxes. The five codes are the element
reactions of the target. `vpadStatSnapshotFill` in `src/ov02/data_vpad.c`
copies them from `stats->resist[0..4]` of the unit (the first one becomes 2
when the unit has stat bit 0x1000 of row 1), and `slotSetStyleBytes` in
`src/main/hudPanels.c` stores them at +0xCE2 in the order 0, 1, 3, 2, 4.
The battle code reads a reaction as 1 halves the damage, 2 cancels it, 3
turns it into healing and 4 adds half (see
[Battle](battle.md)), so the four glyphs mark these four reactions. `targetIconRowInit`, `targetIconRowSetIcons`,
`targetIconRowSetLevel`, `targetIconRowSetStep` and `hudPointCopy` are
the setters of this record.

### The shaded rule

`hudShadowRuleDraw(x, y, width, level)` draws a 5-pixel black band at
(x, y - 2) and a 1-pixel grey (165) line 2 pixels in at (x + 2, y), both at
the same level. The HUD uses it as a separator in `src/main/boostGauge.c`,
`src/main/sceneEntryLayout.c` and `src/main/hudPanels.c`.

## Other helpers in these files

| Function | File | What it does | Callers |
| --- | --- | --- | --- |
| `xglJpegLoadRecord(destination, record)` | `src/main/menuPad.c` | Takes a 0x6E72-byte pool block, reads a disc record into it, waits, and decodes it as a JPEG into `destination` with `xglJpegDecode`. Returns the read result or 0 | none in the source |
| `planeGroupSlideToLabelY(group)` | `src/main/menuPad.c` | Moves a plane group's y toward its target by its speed and snaps it there, returns 1 on arrival | `src/main/hudPanels.c` |
| `databaseLabelBuild(buffer, text, n)` | `src/main/databaseScreen.c` | Copies a text and, for n of 0 or more, appends Database text `53 + n` with n capped at 4 | `src/main/dbEntryViewer.c` |
| `databaseReturnFalse()`, `databaseNoop()` | `src/main/databaseScreen.c` | Return 0, do nothing | a retry loop in `src/main/hudScene.c`, the menu loop of `src/main/mainMenu.c` |
| `databaseIdleNoop()` | `src/main/databaseData.c` | Does nothing | none |
| `categoryListNoop()` | `src/main/categoryList.c` | Does nothing | `src/main/battleHudBench.c` |
| `gBannerStateArea`, `gBannerIcon`, `gBannerPhaseBytes` | `src/main/battleHudWidgets.c` | Data of the HUD's scene link layer, placed in this file's data | `src/main/hudBanner.c` |

## Life cycle summary

| When | What happens | Function |
| --- | --- | --- |
| New game on map 7000 | The three flag tables are cleared | `databaseFlagsClear` |
| Every scene start | The `seg`, `database` and `modelviewer` modules are registered | `scriptRegisterNatives` |
| A door is reached | Its state byte is set and its message is shown | `seg.addrOn` |
| A script unlocks a Database tier | The entry byte moves one tier | `database.setFlag` |
| A model viewer record is offered | Its seen bit is set | `modelviewer.setFlag` |
| Saving and loading | The three tables travel in the save image | `xglMcImagePack`, `xglMcImageUnpack` |
| Main menu page 7 | The Segment File runs | `segmentFileInit` to `segmentFileRelease` |
| Main menu page 8 | The Database runs, and every visit to the category list rescans the data | `databaseScreenInit` to `databaseScreenShutdown` |
| The game is cleared | The progress value becomes 393 for every unlock test | `storyProgressOrClearGet` |
| Battle HUD start, update, draw | The message window, the ring, the markers and the target panel run | `src/main/battleHudWidgets.c` |
