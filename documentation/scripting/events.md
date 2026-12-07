# Events, places and field messages

Xenosaga Episode III divides its world into places. A place is a four-digit number, and every place has two files on the disc: a short text file that names the map model, the characters, the enemies, the effects and the event script of the place, and a bytecode script that runs while the player is there. This page follows a place from the moment its number is requested to the moment it is left again. It covers the chain of steps that loads a place, the scene kinds that decide how the memory is laid out, the start of the place script, the events the field sends to that script, the flags a script reads and writes, the different ways to change place, the battle round trip, the intermission screen between chapters and the disc change.

The second half of the page is the field message system. Scripts talk to the player through two native modules, `talk` and `extalk`. `extalk` shows small balloons over the heads of people in the field. `talk` opens the large talk window, the thought and system windows, the selection box, the two event message windows with a face picture and a voice, and the full-screen event pictures. Seven source files carry these subjects.

The bytecode machine itself, its threads and its other native modules are explained on [The SB virtual machine](sb-vm.md) and [Script natives](natives.md). Cutscenes played by the event viewer are on [Cutscenes](cutscenes.md). The field around the player is on [The field](../game/field.md).

[← Back to the overview](../README.md)

## Source files

| File | Contents |
| --- | --- |
| `src/main/gameScene.c` | The scene state machine: the steps that load a place, set up its memory, register the script natives, start the place script, run the frame of play, start and end battles, leave a place and reset the game. Also the ways into the game (new game, loaded game, replay, debug stage menu) and the flag tables that go into a save. |
| `src/main/messageRuntime.c` | The field message system: the `talk` and `extalk` native modules and their natives, the 24 balloon slots, the talk window, the thought and system windows, the event message windows with face pictures and voices, the event picture, the item notices, the message-mode toggle and the face picture cache. Also the boot mode word `gGameBootMode`. |
| `src/main/selectBox.c` | The selection box opened by the native `Sel`: its size and place, the cursor, the scroll, the fade in and out and the drawing of its rows. |
| `src/main/messageControl.c` | Start and stop of the message system, its per-frame hook, the draw list of text windows sorted by depth, a small queue of deferred draw callbacks, and the two entry points used for item notices. |
| `src/main/talkPartner.c` | The current talk partner: the index of the event entry the player faces, and the test that the action button was pressed on a named partner. |
| `src/main/faceEntry.c` | Three small setters for the face entries of the event message windows. |
| `src/main/interactTargets.c` | The list of things the player can interact with: every frame it tests people and objects for range, height, sector, view and line of sight, and keeps the twenty nearest in a sorted list. It also holds the command names of the place resource file. |

Several files owned by other pages are needed to follow the subject, and the page explains as much of them as it needs. They are `src/main/gameLoop.c` (the game loop and the place-change request), `src/main/stageState.c` (loading the place resource file and the memory banks), `src/main/sceneResourceList.c` (the parser of the place resource file), `src/main/gameRoutineStack.c` (the step stack), `src/main/sbNativeOwners.c` (loading the place script and posting events), `src/main/sbRuntimeNatives.c` and `src/main/scriptCommandNatives.c` (the `runtime` natives), `src/main/gameLoopRuntime.c` (flags and the inventory), `src/main/game_movie.c` (the intermission and disc change screens) and `src/main/xgl_cd.c` (disc identification).

## Overview

When the game is in the field, everything on this page hangs on one word: the current place number, stored at offset 0x8 of the game loop block `gGameLoopRuntimeStorage` (address 0x003E46B0, 0x200 bytes, declared as `GameLoopBlock` in `include/main/gameLoop.h`). The number selects a resource file and a script. The resource file names a map and a scene kind. The scene kind decides which memory banks are free, whether battle data is loaded and whether the music fades. The script registers handlers for events, starts its own threads and calls natives that open windows, set flags and change place.

The game itself is a stack of steps. Each step is a C function that runs once per frame and replaces itself with the next step, or pushes a new step on top of itself and lets that one run until it pops. Loading a place is about ten steps in a row. Playing in a place is one step that repeats every frame. A battle is pushed on top of that step and popped when it ends.

The picture below shows the main parts and the order in which a place passes through them.

```mermaid
flowchart TD
    A["Place number<br/>GameLoopBlock +0x8"] --> B["Place resource file<br/>cf\xx\NNNN.t"]
    B --> C["Parsed lists<br/>map, characters, enemies,<br/>models, motions, effects"]
    C --> D["Scene kind 0..6<br/>memory banks, music"]
    A --> E["Place script<br/>cf\xx\NNNN.sb"]
    D --> F["Map and data loaded"]
    F --> G["Natives registered"]
    E --> H["Script image started"]
    G --> H
    H --> I["Frame of play<br/>gameMainPlayStep"]
    I -->|"events 0..6"| H
    H -->|"talk and extalk natives"| J["Message windows"]
    H -->|"mapJump, jumpToNext"| K["Place change"]
    I -->|"start menu skip"| K
    K --> A
```

## The step stack

The scene code in `src/main/gameScene.c` never loops on its own. It is written as a set of steps driven by a small stack in `src/main/gameRoutineStack.c`. The file holds the state machine of the whole game. The stack holds up to eight step routines in `gGameRoutines` and nine 16-byte frames in `gGameRoutineFrameTable`.

Four functions use it. `gameRoutineReplace(routine, repeat)` replaces the routine at the top of the stack. `gameRoutineStackPush(routine, repeat)` puts a new routine on top, copying the current frame up a level, and refuses when the stack already has seven entries. `gameRoutineStackPop` removes the top routine and returns to the one below it. `gameRoutineStackRun` calls the top routine, and calls it again in the same frame as long as the step was installed with the repeat flag set. A routine that installs its successor with the repeat flag therefore lets several steps run in one frame, while one that installs it without the flag makes the next step wait for the next frame.

The function `Game` in `src/main/gameLoop.c` owns the stack. It first shows the synopsis screen (`synopsisShow`, see [The disc change](#the-disc-change)), returns at once when the abort flag 0x04000000 is set, then clears the stack, installs `gameRuntimeFullReset` as the first step and loops with `while (xglSleep(), gameRoutineStackRun())`. Each pass waits for the vertical blank and runs the step at the top. When loop flag 0x100000 is set, the loop also updates the sound driver and the sound cues. When flag 0x100 (scene enabled) is set, it also runs the start menu, the scene update and the scene display. The loop ends when the stack becomes empty, which happens when the last step pops itself during a reset.

```mermaid
flowchart LR
    G["Game loop<br/>xglSleep each frame"] --> R["gameRoutineStackRun"]
    R --> T["Top step"]
    T -->|"Set: replace"| T2["Next step<br/>same level"]
    T -->|"Push"| U["New step<br/>one level up"]
    U -->|"Pop"| T
    T2 -->|"repeat flag set"| R
```

## The game loop block

Every step reads and writes the game loop block. It is the single place where the field keeps its current state, and it is the reason why so many unrelated systems test the same flag word. The fields used on this page are listed below. The block is 0x200 bytes long and is cleared when the game is reset.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x000 | `u32` | `loopFlags` | The loop flags (table below). |
| 0x004 | `u32` | `subFlags` | A second flag word. Its low half is cleared on every place change. Bit 0x04000000 makes the `act` command of the place file swap characters without the item check. |
| 0x008 | `s16` | `placeNumber` | The current place number. |
| 0x00A | `u16` | `entryMarker` | The entry key: which marker of the new place the player appears at, or 0xFFFF when an explicit position is used. |
| 0x00C | `s16` | `previousPlaceNumber` | The place the player came from. |
| 0x00E | `s16` | `previousEntryMarker` | The entry key used to reach the previous place. |
| 0x010 | `s16` | `nextPlaceNumber` | The stored next place, written by the native `setNextMap`. |
| 0x012 | `s16` | `nextEntryMarker` | The entry key of the stored next place. |
| 0x014 | `u8` × 3 | `colorRed`, `colorGreen`, `colorBlue` | A colour sent to the renderer when the place has been loaded. |
| 0x018 | `f32` × 4 | `entryPosition` | A position used instead of a marker when loop flag 0x800000 is set. |
| 0x028 | pointer, matrices | `camera`, `viewMatrix` and others | The active camera and three matrices copied from it every frame. |
| 0x104 | `s16` × 4 | `rosterCount`, `rosterIds` | A cache of up to three party entry ids. |
| 0x10C | `s16` | `cursorEntryId` | The roster entry under the party cursor. |
| 0x110 | `u16` | `queueCount` | Length of a four-entry queue rebuilt for every place. |
| 0x124 | `s32` | `effectHandle` | Handle cleared when a place is set up. |
| 0x128 | `s32` | `activeHandle` | A second map key loaded into slot 1 after the place starts. |
| 0x12C | `s32` | `pendingHandle` | A key loaded as script image 1 after the place starts. |
| 0x15C | `s16` | `effectMode` | The mode of a battle requested by a script (0 to 3). |
| 0x160 | `s32` × 3 | `param160`, `param164`, `param168` | The numbers of a battle requested by a script. `param160` is passed back to the script when the battle ends. |
| 0x16C | `f32` | `scale16C` | 5.0 when character flag 0x800 is set, otherwise 1.0. |
| 0x172 | `s16` | `pendingMovie` | The number of the intermission picture to show at the next place load, also reached as `gPendingIntermission` (0x003E4822). |
| 0x174 | `s32` × 5 | `scriptParamSlots` | Five words cleared for every place. |
| 0x1B0 | `s32` | `musicKey` | The music number of the place, passed to `musicQueuePlay`. |
| 0x1B8 | `s32` | `frameCountdown` | Frames before the start menu may open. |
| 0x1C0 | `s32` | `waitFrames` | A frame counter used after menus and battles. |
| 0x1C4 | `s32` | `unk_1C4` | The debug map mode (0 NORMAL, 1 TEST, 2 CHECK) chosen in the debug stage menu. |
| 0x1C8 | `s32` × n | profile fields | Times measured for the debug display, one of them labelled "Talk". |
| 0x1F0 | `u32` | `displayFlags` | Display flags. |

The loop flags are the most used word of the block. Every bit below is set or tested in the code named next to it.

| Bit | Set by | Meaning |
| --- | --- | --- |
| 0x00000010 | `gameStartSbImage` | The place script runs (`sbRunThreads` is called each frame). |
| 0x00000020 | scene kind 1, `setSysParam(0, 1)` | A plane hook (`njPlaneSetHook`) is installed. Also gates the choice of a talk partner. |
| 0x00000080 | `encount` with option 0 | A lost battle does not end the game. |
| 0x00000100 | `gameSendSceneColor` | The scene is live: start menu, scene update and scene display run. |
| 0x00000200 | `placeChangeRequest` | A place change is pending. A second request is ignored until it is done. |
| 0x00000800 | message system | Changes which balloons are drawn. |
| 0x00004000 | start menu | The pause menu is open. Window and cursor updates stop. |
| 0x00010000 | `encount` natives | A battle is requested. |
| 0x00020000 | `encountBoss` | The battle request carries its own enemy numbers instead of naming an enemy in the field. |
| 0x00040000 | `setSysParam(1, n)` | Copied as flag 4 into the battle request. |
| 0x00080000 | `setSysParam(2, n)` | Copied as flag 0x10 into the battle request. |
| 0x00100000 | `Game` | The sound driver and cues are updated every frame. |
| 0x00200000 | `sceneEnterWithReturn` | A temporary place runs and the way back is stored in the save image. Read back by `getSysParam(3)`. |
| 0x00400000 | `mapPreload` | A place resource file is being read in the background. |
| 0x00800000 | `placeChangeToPosition`, loaded game | Use `entryPosition` instead of an entry marker. |
| 0x01000000 | replay start | Lets `itemHeldOrWornTest` pick a replacement value, and makes the `act` command of the place file look its characters up in a replacement table. |
| 0x02000000 | replay start | Bit 0x2 of the replay request. `nameMapLookup` then gives the people of the game the motion set `C3_hakase`. Nothing in the retail game sets the request bit. |
| 0x04000000 | `abort`, soft reset | Abort: the current place is shut down and the game resets. |
| 0x08000000 | flag 0xC7 | Set on load when bitmap flag 199, the flag of a cleared game, is set. `storyProgressOrClearGet` then returns 393. |
| 0x10000000 | `gameSceneEndEnvironment` | The next place is in the 6000 range. |
| 0x20000000 | `gameWaitSceneLoad` | The music fades between scene kinds. |
| 0x40000000 | party switch | Set while the party member is being changed. |
| 0x80000000 | `gameSceneEndEnvironment` | A place change is in progress. The start menu cannot open. |

Bit 0x02000000 comes from bit 0x2 of the request word `gReplayRequest[0]`, which `gameStartRequestedMap` reads when a replay starts. Its only reader is `nameMapLookup` in `src/main/nameMap.c`. That function tests the first two flag words as one 64-bit word against 0x0800000002000000, so it reacts to this bit and to bit 0x08000000 of `subFlags`, the debug flag HAKASE (see [Debug tools](../game/debug-tools.md#3-the-debug-menu)). While either bit is set, every name in the first 264 rows of the name table `gNameMapTable`, the people of the game from `C3shion00` to `C3egirl00`, gets the motion set of key 0x0300001B, which is `pac\cf\C3_hakase.sme` (hakase is Japanese for professor). The Memory Code writes only 0 or 1 into the request word (`memoryCodeStartReplay` in `src/main/dataMode.c`), so in the retail game the bit stays clear. Bit 0x08000000 of the loop flags is the cleared-game state described in [Flags](#flags). At a full reset, `gameRuntimeFullReset` sets 0x100000 in the loop flags and 0x10010000 in the second flag word before it chooses the first place.

## Places

A place is identified by a number from 0 to 9999. The number is printed with `"%04d"` whenever a file name is built from it, so place 7000 reads its files as `7000.t` and `7000.sb`. The number 0 means "no place": `gameIdFileLoad` accepts it without reading anything and clears the loaded number.

The code gives a few numbers a meaning of their own. These are the only place numbers that appear as constants in the C source.

| Number | Where | What happens |
| --- | --- | --- |
| 7000 | `gameStartDefaultMap` | The first place of a new game. The party is set to the roster entries 1, 8 and 7, and the entry key is -1. |
| 7600 | `gameStartSavedPlacement` | A game saved in place 7600 is loaded in place 1440 instead, at position (8.2, 1.2, 4.31), and the scene flag is set to 366 (0x16E). |
| 1440 | `gameStartSavedPlacement` | The replacement place for a save made in 7600. |
| 6000 to 6999 | `gameSceneEndEnvironment` | Places whose number divided by 1000 gives 6 get loop flag 0x10000000. The screen is not cleared to a colour between the two places, only the depth buffer is cleared, and the script of the new place starts without waiting for all fixed slots. |
| 3500 | `gameStartPlaceMusic` | When place 3500 is entered from place 3510, the analog axes and held buttons of the pad are cleared at the start, so a button held during the change has no effect. |
| 0 to 9999 | `debugStageMenuStep` | The range of the "No." line of the debug stage menu. |

The party roster itself is described on [Battle](../game/battle.md). The character list of the debug stage menu, described in [Debug access](#debug-access), numbers SHION 1, JR 7 and MIYUKI 8. If the roster uses the same numbers, which the code does not prove, a new game starts with Shion, Miyuki and Jr. in the party.

Every place has two files. The place resource file lists what the place needs and is read first. The place script is the bytecode program that runs in the place. Both are found through the key tables of `src/main/xc_decode.c`, which turn a key number and a name into a path. The key tables and the archive that holds the files are explained on [Files and resources](../architecture/files-and-resources.md).

| File | Key | Path built | Loaded by | Buffer |
| --- | --- | --- | --- | --- |
| Place resource file | 0x01020000, then 0x01030000 | `cf\xx\NNNN.t`, then `cf\NNNN.t` | `gameIdFileLoad` in `src/main/stageState.c` | `gGameIdFileBuffer`, 0x0055DDC0, 2048 bytes |
| Place script | 0x06000000 | `cf\xx\NNNN.sb` | `sbPlaceScriptLoad` in `src/main/sbNativeOwners.c` | `gSbPlaceScriptBuffer`, 0x005815C0, 0x14000 bytes |
| Second script image | a key from the place | the key's path | `sbBattleScriptLoad` | `gSbBattleScriptArea`, 0x005955C0, 0x10000 bytes |

The part `xx` of the path is a two-letter directory chosen by the language of the game. The resource file is looked for first in the language directory and then in the plain `cf\` directory, so a place only needs a translated resource file when its contents differ by language. The script is only looked for in the language directory. A place script can be up to 80 KB (0x14000 bytes). The place number of the loaded script is kept in `gSbLoadedFiles[0]`, and a script is only started when that number is not zero.

## The place resource file

The place resource file is a short text file. It is parsed by `sceneListParse` in `src/main/sceneResourceList.c`. It reads the place resource file and fills a `SceneResourceList` record of 0x304 bytes with the keys of everything the place needs. The command names it recognises are kept as strings in `src/main/interactTargets.c` (`gEffectCommandNameMapText` and its neighbours) and in the command table `gSceneCommandTable`.

The parser works on lines. A line ends at a carriage return, a line feed or a zero byte. Empty lines and lines that start with `#` are skipped, so `#` starts a comment. A line that starts with `$` ends the file. The first word of each other line is read with `sscanf` and compared with the command names. A line with an unknown command is ignored.

| Command | Arguments | Handler | What it adds |
| --- | --- | --- | --- |
| `map` | mode character, map name | `sceneListMapLine` | The scene kind and the key of the map model. |
| `act` | character name | `sceneListActLine` | A character model and its motion set. Up to 32. |
| `ene` | three names | `sceneListEneLine` | An enemy group of three keys. Up to 4. |
| `mdl` | model name | `sceneListMdlLine` | An object model. Up to 32. |
| `mot` | motion name | `sceneListMotLine` | A motion set. Up to 32. |
| `effect` | effect file name | `srsParseEffectFileName` | An effect file. Up to 32. |
| `event` | event name | `sceneListEventLine` | The name of an event for the event viewer, up to 15 characters. |
| `mapse` | kind character, name | `sceneListMapseLine` | A map sound record of kind `C` or `L`. |

The `map` line decides the scene kind. Its second word is one character. A digit from `0` to `6` gives the kind directly. Otherwise the character is looked up in the string `"TDBERMG"` (`gSceneModeChars`), whose position gives the kind, so `T` is 0, `D` is 1, `B` is 2, `E` is 3, `R` is 4, `M` is 5 and `G` is 6. An unknown character gives kind 0. The third word is the name of the map, looked up in key table 1 (the map models, under `mdl\map\cf\`). The key found becomes the map key of the place.

The `act` line looks its name up in the nine character key tables 2/0 to 2/8 in order, and the first table that knows the name wins. When loop flag 0x01000000 or the second-word flag 0x04000000 is set, the key is then passed through `resourceKeyReplace` in `src/main/gameLoopRuntime.c`. That function walks the table `gResourceKeyReplacements`, 28 triples of {key, replacement, condition}. A key that is found is replaced when the second-word flag is set, or when the condition passes: condition 10 needs item 0x31 of category 8, and conditions 1 to 9 need item 0x40 + condition of category 2, either owned or worn (`itemHeldOrWornTest`, `equipItemIsWorn`). Many keys share one replacement, for example the ten keys 0x02000001 to 0x0200000E of condition 1 all become 0x02000007. The replacements are the swimsuit models of the party. In the name table `gXcMdlChrPcNames` the key 0x02000007 is `mdl\chr\pc\C3shion06.chr`, and the other replacement keys name `C3kosmos07`, `C3momo01`, `C3jr02`, `C3jin02`, `C3chaos01`, `C3ziggy01` and `C3allen03`. The second-word flag 0x04000000, which swaps without a condition, is the debug flag named MIZUGI (Japanese for swimsuit) in `gDebugLoopFlagNames` of `src/main/debugMenus.c`, item 0x31 of category 8 is Allen's Swimsuit, and loop flag 0x01000000 is set by the swimsuit mode of the Memory Code ([Cutscenes: Costume swap](cutscenes.md#costume-swap)). After the character key, the parser looks for a motion set of the same name (through `nameMapLookup`) in the motion tables 3/0 and 3/1 and stores it as the second key of the pair.

The `ene` line takes up to three names, each looked up in key table 2/5 and then in the motion tables. The name `NULL` leaves a key empty. Enemy groups are only loaded when the scene kind is 1 or 2.

When the file has been parsed, the record waits in `GameStateBlock.pendingRecord`. It does not replace the current place's record until the place is actually loaded (`stateBlockCommit`). This split lets the game read the resource file of a nearby place while the current one is still running.

```mermaid
flowchart TD
    A["gameIdFileLoad(id, isPositive)"] --> B{"id == 0?"}
    B -->|yes| C["clear loaded id"]
    B -->|no| D{"id already pending?"}
    D -->|yes| E["nothing to do"]
    D -->|no| F["try cf\xx\NNNN.t"]
    F -->|"not found"| G["try cf\NNNN.t"]
    G -->|"not found"| H["clear the pending record<br/>return 0"]
    F -->|"queued"| I["read into gGameIdFileBuffer"]
    G -->|"queued"| I
    I --> J["stateBlockCdReadDone"]
    J --> K["sceneListParse<br/>fills pendingRecord"]
    K --> L{"positive id?"}
    L -->|yes| M["start reading the map<br/>into slot 0"]
    L -->|no| N["wait for the place load"]
```

### Reading a place in advance

`gameIdFileLoad(id, isPositive)` takes the place number and a flag. With the flag clear it only reads and parses the resource file. With the flag set, the completion callback `stateBlockCdReadDone` also starts reading the map model into scene slot 0 as soon as the resource file is parsed. The sign of the number is passed through the read request to the callback, which is how the callback knows which kind of read it serves. When the callback finds that the pending number changed while the file was being read, it throws the result away.

Three callers use the advance read. The native `mapPreload(id)` sets loop flag 0x400000 and reads place `id` with the flag set, or clears the flag when `id` is negative. Its handler is `scriptMapPreload` in `src/main/scriptCommandNatives.c`. The field code reads the place of the nearest jump point in advance (`jumpPointPreload`, see [Jump points](#jump-points)). And `gameSceneEndEnvironment` reads the place being entered with the flag set, so the map read starts while the old place is being shut down.

## Scene kinds

The scene kind is the mode of the place's `map` line, a number from 0 to 6. It is kept in the scene record of the state block (`stateBlockGet()`, field `sceneKind` of `sceneRecord`). The state block is described on [Maps and collision](../game/maps-and-collision.md). The value is set by the resource file and never changes while the place runs.

The kind decides four things. It selects which memory banks are released and taken for the place, it decides whether enemies are loaded, it decides how the music behaves when the place is entered, and it selects some special behaviour of the place. The memory banks are groups of pool blocks tagged 0xCFxxxxxx. `memoryBanksReset(mask)` releases the blocks of each bank in the mask and `memoryBanksReserve(mask)` takes them again, both in `src/main/stageState.c`. The memory pool itself is described on [Memory](../architecture/memory.md).

| Bank bit | Tag | Blocks taken |
| --- | --- | --- |
| 1 | 0xCF80xxxx | 0x100000 and 0x39800 bytes |
| 2 | 0xCF01xxxx | the map block of 0x200000 bytes, one of 0x120080, three of 0x70880 (the code asks for four, but the fourth request repeats the first, see [Memory management](../architecture/memory.md#the-banks)), six of 0x10080 and one of 0x4E080 bytes |
| 4 | 0xCF02xxxx | three blocks of 0xA3880 bytes |
| 8 | 0xCF04xxxx | four of 0x64080, four of 0x85080 and four of 0x1C080 bytes |
| 0x10 | 0xCF08xxxx | released only |
| 0x20 | 0xCF10xxxx | released only |

For every place, `gameSetupSceneMemory` first releases the pool blocks that do not carry a 0xCF tag, releases banks 0x10 and 0x20 (mask 240), and takes bank 1. Then it works by kind.

| Kind | Letter | Released | Taken | Enemies | Extra work |
| --- | --- | --- | --- | --- | --- |
| 0 | `T` | 4, 8 | 2 | no | Loop flag 1 is cleared. |
| 1 | `D` | none | 2, 4, 8 | yes | Loop flag 1 is cleared and loop flag 0x20 is set, which installs the plane hook. |
| 2 | `B` | 8 | 2, 4 | yes | The sound counters are cleared. The music number is reset when the place is entered. |
| 3 | `E` | 4, 8 | 2 | no | SELECT switches the message mode (see [The message mode](#the-message-mode)). |
| 4 | `R` | 4, 8 | 2 | no | Scene slot 1 is cleared, the sound cues are saved, and the event viewer runs the place's `event` record before the script starts. The data lists of the resource file are not loaded. |
| 5 | `M` | 8 | 2, 4 | no | Scene slot 1 is cleared and the sound cues are saved. |
| 6 | `G` | 4, 8 | 2 | no | Scene slot 1 is cleared and the sound cues are saved. The script starts at once and the scene colour is cleared. |

The music rules sit in `gameWaitSceneLoad`, which compares the kind of the place being left with the kind of the place being entered. When the old kind is 0, 1 or 3 and the new kind is 4, 5 or 6, loop flag 0x20000000 is set and the music fades out over 8 steps (`musicQueueFadeStop(8)`). The scene setup then waits for the sound to finish before it registers the natives, and the music of the new place starts with a fade. When the old kind is 4 or 5, the sound counters are cleared and the music number `musicKey` is set to 0. When the new kind is 2, `musicKey` is set to 0 as well. The music itself is described on [Audio](../architecture/audio.md).

The letters are not explained anywhere in the code. Kinds 1 and 2 are the only ones that load enemy groups and take bank 8, and kind 4 runs the event viewer, so 4, 5 and 6 are kinds of event scene and 1 and 2 are kinds where battles can happen. Readings such as "town" for `T` or "dungeon" for `D` fit those facts but are not confirmed by any string.

The picture below shows how the kinds group by what they load.

```mermaid
flowchart LR
    subgraph Field["Field kinds"]
        K0["0 T<br/>bank 2"]
        K1["1 D<br/>banks 2, 4, 8<br/>enemies, plane hook"]
        K2["2 B<br/>banks 2, 4<br/>enemies"]
        K3["3 E<br/>bank 2<br/>message mode toggle"]
    end
    subgraph Event["Event kinds"]
        K4["4 R<br/>bank 2<br/>event viewer"]
        K5["5 M<br/>banks 2, 4"]
        K6["6 G<br/>bank 2<br/>colour cleared"]
    end
    Field -->|"music fades out"| Event
```

## Loading a place

A place is loaded by a chain of steps in `src/main/gameScene.c`. Each step does its part and installs the next one. Some steps wait for the disc and simply return until the data has arrived, which makes the step run again in the next frame. The chain is the same for a new game, a loaded game, a place change and a replay. Only the step before `gameLoadMapStep` differs.

1. `gameLoadMapStep` installs `gameWaitSceneLoad` as the next step first. Then it samples the clock (`xglClockSampleDayTime`), shows the intermission screen if one is pending (`intermissionScreenRun`, see [The intermission screen](#the-intermission-screen)), sets `frameCountdown` and `waitFrames` to 15, stops the vibration, clears the effect resource table and calls `gameIdFileLoad` for the new place number. When no resource file exists for the number, it replaces the next step with `debugPrintValue`, which prints `"NO MAP [%4d]"` with the number on the debug font until START or CIRCLE is pressed and then pops the step.
2. `gameWaitSceneLoad` returns while reads are queued on disc channel 2. Then it applies the music rules of [Scene kinds](#scene-kinds) and commits the parsed record of the new place with `stateBlockCommit`, so the new kind and lists become current.
3. `gameSetupSceneMemory` resets the loop flags to the high bits 0x3FF00000 plus 1 and 2, releases and takes the memory banks of the kind, and starts the read of the map model into scene slot 0 when the place has a map key. A place with a map clears loop flag 2. It also passes the debug map mode (`unk_1C4`) to `stateBlockSetHead`. Then it starts the read of the place script with `sbPlaceScriptLoad`.
4. `gameInitSceneSubsystems` resets the cameras, the culling map, the actor pool, the collision handle, the scene subsystems and the map flag table, sets the effect scene mode to 1, lays out 20 slots of slot memory, refreshes the party cache and rebuilds the four-entry queue of the game loop block. It clears the stored next place (`nextPlaceNumber` 0, `nextEntryMarker` -1), the three handles and the five script parameter words. `scale16C` becomes 5.0 when the character under the party cursor has flag 0x800 and 1.0 otherwise. Except in kind 4, the party is written to the registers of the battle roster.
5. `sceneRecordUpdate` waits until scene slot 0 has loaded. Then it resets the state block, decodes the map and builds the stage (unless loop flag 2 says there is no map), loads the streams of the place, submits the keys of all lists of the resource file to the loader (except in kind 4), waits until the disc queue is drained, resets the sound cues, polls the streams and waits for the synopsis crossfade. When the abort flag 0x04000000 was set in the meantime, it goes to `gameAbortSceneShutdown`. Otherwise it shifts the clock start time, clears the frame (except for a 6000 place) and goes on.
6. `gameSetupSceneNatives` registers the script natives and places the player. This step is described in [Starting the place script](#starting-the-place-script).
7. `gameStartSbImage` waits until the fixed slots have loaded (`slotTransitionFramesLeft() == 0`), or does not wait for a 6000 place. Then it releases the fixed slots, and when a script was loaded it sets loop flag 0x10, links the script's imports and starts it. In kind 6, `gameStartSbImageClearColor` takes the place of both this step and the next one.
8. `gameSendSceneColor` sends the colour of the game loop block to the renderer with a scratchpad command, unless the place is a 6000 place, then clears the colour. It sets loop flag 0x100, which turns on the start menu and the per-frame scene update, and clears flags 0x400000 and 0x800000.
9. `gameStartPlaceMusic` starts the music of the place (`musicQueuePlay(musicKey, -1, fade, 0x20)` with a fade of 8 when the music had faded out and 0 otherwise), loads the second script image (`pendingHandle`) and the second map key (`activeHandle`) when the script set them, applies the pad rule of place 3500, and installs the frame of play.
10. `gameMainPlayStep` runs every frame until the place is left.

The pad test of `gameStartPlaceMusic` is a special case for one pair of places. The 64-bit word it compares is the current and the previous place number read together.

```mermaid
flowchart TD
    S0["gameStartDefaultMap<br/>gameStartSavedPlacement<br/>gameStartRequestedMap<br/>gameStartSelectedMap<br/>gameResetFlagsAndAdvance"] --> S1["gameLoadMapStep<br/>intermission, read .t"]
    S1 -->|"no file"| SE["debugPrintValue<br/>NO MAP"]
    S1 --> S2["gameWaitSceneLoad<br/>music rules, commit"]
    S2 --> S3["gameSetupSceneMemory<br/>banks, map read, .sb read"]
    S3 --> S4["gameInitSceneSubsystems<br/>camera, actors, party"]
    S4 --> S5["sceneRecordUpdate<br/>map decode, lists, streams"]
    S5 -->|"abort flag"| SA["gameAbortSceneShutdown"]
    S5 --> S6["gameSetupSceneNatives<br/>natives, player"]
    S6 -->|"kind 6"| S7b["gameStartSbImageClearColor"]
    S6 --> S7["gameStartSbImage<br/>start script"]
    S7 --> S8["gameSendSceneColor<br/>scene enabled"]
    S8 --> S9["gameStartPlaceMusic<br/>music, second image"]
    S9 --> S10["gameMainPlayStep<br/>every frame"]
    S7b --> S10
```

The place script is read in step 3 into its fixed buffer while the map is being read into the pool, so both reads share the wait of step 5. The natives are registered after all data has been decoded, and the script starts last, after the map, the characters and the player exist.

## Starting the place script

`gameSetupSceneNatives` prepares everything the script will call. When loop flag 0x20000000 is set, it first waits until the sound counter is zero and the music volume has reached zero. In kind 4 it then sets the drive status, resets the event viewer with the event name of the place (the `event` line of the resource file) and polls it. The event viewer and the cutscenes it plays are explained on [Cutscenes](cutscenes.md).

Then the native modules are registered in a fixed order. The order decides the module numbers seen by the script linker, as explained on [The SB virtual machine](sb-vm.md).

1. `sbNativeOwnersInit` clears the seven event slots (see [Events sent to scripts](#events-sent-to-scripts)) and the VM tables, then registers the modules `deb`, `runtime`, `objx`, `cfmap`, `math` and `sound`.
2. `cameraInitModule` and `cameraInit` register the camera natives.
3. `messageSystemInit` starts the message system and registers `extalk` and `talk` (see [Talking to the player](#talking-to-the-player)).
4. `sbRegisterIdNatives`, `enepcRegisterNatives`, `addDefaultNativeOwner`, `scriptRegisterNatives` and `sbNativeOwnersRegister` register the remaining modules.
5. Two functions of the battle overlay `OV02` run last, called by their fixed addresses. `func_A8E148` is `batNativesRegister` of `src/ov02/formation_records.c`, which registers the module `bat` and clears the battle music index. `func_AB3218` is `sbRegisterNativeOwner` of `src/ov02/robo_think.c`, which registers the module `robo`. A place script and the battle scripts of the place therefore link against the same modules.

The list of all modules and their natives is on [Script natives](natives.md).

Next, the player is created with `playerSlotCreate`. When loop flag 0x800000 is set, the player is put at `entryPosition` and turned by its fourth word, which is the yaw. Otherwise the position comes from the map marker whose number is the entry key (`markerPositionGet(position, entryMarker)`). The marker function returns a raw angle, and the code multiplies it by 0.0015339807, which is 2π / 4096, so marker angles are stored in 4096 steps per turn. The player slot is stored at +0x100 of the game loop block, the camera is attached to the player with `cameraSetCurrent`, and the two words at +0x1E8 and +0x1EC, which the actor code passes to `XenoActorSetShadowPlanes`, are set to 2 and -2, or to 10 and -10 when the player slot has flag 0x100. The source calls these two words a zoom pair. Their only reader is the shadow code, so they are the limits of the shadow planes. Flag 0x100 of the player slot is the E.S. flag: `playerSlotCreate` sets it when the leader is an E.S. (see [The E.S. and the scale](../game/field.md#the-es-and-the-scale)).

The script is started in `gameStartSbImage`. `sbImageLinkImports` resolves the natives the script imports by name against the modules just registered, and `sbStartImage` starts its main thread. From that frame on, loop flag 0x10 makes the scene update call `sbRunThreads` every frame. The VM page explains what happens inside.

```mermaid
sequenceDiagram
    participant S as gameSetupSceneNatives
    participant O as sbNativeOwners
    participant M as message system
    participant P as player slot
    participant V as SB VM
    S->>O: sbNativeOwnersInit()
    O->>O: clear event slots<br/>register deb, runtime, objx,<br/>cfmap, math, sound
    S->>M: messageSystemInit()
    M->>O: register extalk, talk
    S->>O: register the other modules
    S->>P: playerSlotCreate()
    P-->>S: slot
    S->>P: position from marker or saved position
    Note over S: next step gameStartSbImage
    S->>V: sbImageLinkImports(script)
    S->>V: sbStartImage(script)
```

## The frame of play

`gameMainPlayStep` is the step that runs while the player walks around. It is short, because the field itself runs in the scene update of the game loop, which is described on [The field](../game/field.md). The step only looks for reasons to leave the frame of play. It does these things in order.

1. When START and the soft reset combination are held together, it sets the abort flag 0x04000000.
2. It advances the random number generator once.
3. When loop flag 0x20 is set and the player slot has flag 0x400000, it installs the plane hook with a range taken from the count of item 0x38 of category 0. Otherwise the hook is removed.
4. It updates the scene effects.
5. When the abort flag is set, it goes to `gameAbortSceneShutdown`.
6. When loop flag 0x10000 is set (a battle was requested by a script), it sets the busy flag 0x80000000 and pushes `gameRequestScriptedBattle`. See [Battles started from the field](#battles-started-from-the-field).
7. When loop flag 1 is set, or there is no player, it stops here.
8. When neither the start menu nor flag 0x800 is set, the player slot has flag 0x400000 and its field at +0x158 is zero, the player has control. TRIANGLE then opens the main menu (`mainMenuRun`, see [The main menu](../game/main-menu.md)) with the camera captured and the sound in menu mode, and sets `waitFrames` to 5 when the menu closes. While `waitFrames` counts down nothing else happens. After that, when the player slot has flag 0x10000000 and `battleCurrentRosterCursorAdvance` moves the party cursor, the leader of the party is changed. The step sets loop flag 8, pushes `gamePartySwitchStart`, which keeps the player's vector at +0x50, runs one frame update under loop flag 0x40000000 and then waits in `gamePartySwitchWait` until the new model has loaded. Loop flag 8 also blocks the talk partner test while the change runs.
9. It checks the jump points with `jumpPointPreload` (see [Jump points](#jump-points)).
10. It advances a counter of the player (`playerExitTriangleCheck`).
11. When the player is in contact with an enemy (`playerEnemyContact`), it sets the busy flag and pushes `gameRequestContactBattle`, which starts a battle.

```mermaid
flowchart TD
    A["gameMainPlayStep"] --> B{"abort flag?"}
    B -->|yes| X["gameAbortSceneShutdown"]
    B -->|no| C{"battle requested<br/>by a script?"}
    C -->|yes| D["push gameRequestScriptedBattle"]
    C -->|no| E{"player has control?"}
    E -->|"TRIANGLE"| F["main menu<br/>mainMenuRun"]
    E -->|"party switch"| G["push gamePartySwitchStart"]
    E --> H["jump points<br/>jumpPointPreload"]
    H --> I{"enemy contact?"}
    I -->|yes| J["push gameRequestContactBattle"]
    I -->|no| K["next frame"]
```

The start menu runs outside this step, in `gameLoopStartMenuUpdate` of `src/main/gameLoop.c`, which the game loop calls every frame while flag 0x100 is set. It waits for `frameCountdown` to reach zero, so the menu cannot open in the first 15 frames of a place. START opens the pause when the busy flag 0x80000000 is clear and SELECT is not held. It sets flag 0x4000, which stops the window and cursor updates of the message system, enables all slots, puts the sound in menu mode and plays sound effect 0x1A. A second START closes it after at least 16 frames. While it is open, the soft reset combination closes it and sets the abort flag. When it opens, it calls `xglFontSelectFinalCallback` with 1 when a next place is stored and 0 otherwise. The choice decides the text of the pause screen. Message 343 of `mnu\us\menutext.txd` is only `PAUSE`. Message 344 adds the two lines `<△> button: skip and proceed` and `START button: cancel pause`. The pause screen therefore offers the skip only when there is a place to skip to ([Field: The pause screen](../game/field.md#the-pause-screen)). The skip is explained in [The skip from the pause menu](#the-skip-from-the-pause-menu).

## Events sent to scripts

The field tells the place script about things that happen through seven event slots. The slots are seven words at `gSbEventHandlers` (0x005A55C8), one per event kind from 0 to 6. A slot holds the program address of a script function, or zero when the script does not handle that kind. The slots are cleared by `sbEventHandlersClear` every time the natives are registered, so each place script starts with no handlers and installs its own.

A script installs a handler with the `runtime` native `message(kind, entry)`. Its handler `scriptEventHandlerSet` in `src/main/scriptCommandNatives.c` takes exactly two arguments and stores the second one in slot `kind` through `sbEventHandlerSet`. The native `message` does not show a message: it registers an event handler.

The field posts an event with `sbEventMessagePost(kind, first, second)` in `src/main/sbNativeOwners.c`. When the slot of the kind is empty, the function returns 0 and nothing happens. Otherwise it builds a message record {kind, first, second} and calls `sbThreadEnqueue(gSbPlaceScriptBuffer, entry, &message, 0)`, which queues the handler as a new thread of the place script with the message as its argument. The handler runs at the next `sbRunThreads`, beside the threads already running. How queued threads start and read their message is explained on [The SB virtual machine](sb-vm.md).

The code has these senders.

| Kind | Sender | When | First word | Second word |
| --- | --- | --- | --- | --- |
| 0 | `breakablePartUpdate` (`src/main/breakablePart.c`), `breakableObjectUpdate` (`src/main/playerSpawner.c`) | The countdown that the SQUARE action set on a breakable map part or a breakable object reaches zero, and the object does not have flag 0x800. | the key of the object | 0 |
| 1 | `locatorUpdate` (`src/main/breakablePart.c`) | A character model (display kind 7, the player only while it has control) touches the probe of a trigger object. Not while loop flag 0x800 is set. | the key of the character model | the key of the trigger object |
| 2 | `pickupCollect` (`src/main/pickupHandlers.c`) | An item object of the field is collected: its count is added to the inventory, its pickup flag is set and a notice is shown. | the key of the item object | the number of its pickup flag |
| 2 | `treasureBoxOpen` (`src/main/treasureBoxHandlers.c`) | An object that holds another one opens with effect 0x10064023 and sound effect 0x18, and puts the held object at its place. | the scan index of the held object | 0 |
| 3 | `gameResetSlotAndResume` (`src/main/gameScene.c`) | A battle has ended. | the result of the battle | the number given to `encount`, or a word of the enemy |
| 5 | `trapStageStun` (`src/main/trap.c`) | In its last stage, an object of `src/main/trap.c` comes within its trigger radius of an object of display kind 6 that has flag 0x20 and not flag 0x2000. | the key of the object hit | 0 |
| 6 | `doorPadEventPost` (`src/main/doorSpawner.c`) | The player presses CIRCLE (or the object has flag 4) within reach of an object of a pair and facing it within 60 degrees (1.0472 radians). | the smaller request number of the pair | 0 |

No sender of kind 4 exists in the C source. The slot exists and a script can fill it, but nothing in the executable posts it.

The kinds show what a place script reacts to. Kind 0 is the result of the SQUARE action on a breakable object, described in [The interaction target list](#the-interaction-target-list). Kind 1 is an area trigger. Kind 2 is a pickup. Kind 3 brings the result of a battle back to the script that started it. Kind 5 is a character stunned by a trap. The objects of `src/main/trap.c` are the traps of the field ([Field: Traps](../game/field.md#traps)). `trapStageStun` is the last stage of a trap, after its explosion, and the native `clearTrap` marks every object that has this handler. Each character of display kind 6 (people and cast characters) within the blast radius is stunned for 300 frames, and its key goes to the script. Kind 6 is a door. `doorPadEventPost` runs only in `doorUpdate`, the update of the door units of kind 0x100 that `doorLeafCreate` makes from a part of the map model, one unit per leaf. The two leaves of a door form the pair. The natives `openDoor` and `closeDoor` act on the same pairs. The objects themselves are described on [Map units](../game/map-units.md).

```mermaid
sequenceDiagram
    participant F as field object
    participant P as sbEventMessagePost
    participant W as event slots
    participant V as place script
    V->>W: message(kind, handler)
    Note over F: something happens
    F->>P: post(kind, first, second)
    P->>W: read slot of kind
    alt slot empty
        P-->>F: 0
    else handler set
        P->>V: sbThreadEnqueue(handler, {kind, first, second})
        P-->>F: 1
        Note over V: handler runs as a new thread
    end
```

## The interaction target list

The player chooses what to act on through a list of targets that is rebuilt every frame: the people of the talk group and the objects that the SQUARE action can strike. The list is kept by `src/main/interactTargets.c`. Its function names speak of distance models and events, but the file holds the targeting of the player's action button.

`interactTargetsRebuild` rebuilds the list. It remembers last frame's count, empties the list and returns when the player model does not have flag 0x400000 (no control). Then it walks two groups of display models.

The first group are the models found with the display kind mask 0x10052, which combines the kinds 2, 0x10, 0x40 and 0x10000. `interactTargetTest` tests each of them against the player, and a model that passes gets flag 0x01000000 and is added to the list. The tests are these, in order.

1. The model must have flag 0x200000, which marks it as a target.
2. The target point is the model's position, raised by half the height of its pose (+0x14 of the pose) when it has one. Its distance to the player must not exceed the model's range at +0x134.
3. The height difference between the player and the model must be within the height band at +0x138, in either direction.
4. `mapUnitSectorClassify` tells in which sector around the model the player stands. The sector number selects bit `1 << (sector × 4)` of the mask at +0x13C, and that bit must be set. A model can therefore be made reachable from one side only.
5. The model must be in view. The code takes the direction from the camera eye to the target point and its dot product with the camera's view direction (+0x30 of the game loop block), adds the camera's field of view times 0.15915495 (1 / 2π), and requires a result of at least 1.
6. Unless the model has flag 0x400, the line of sight must be clear. `interactTargetOcclusionClear` first asks the path grid (`walkMeshSegmentClear`) whether the straight segment between both is free. Then every other model of kind 0xD0 that is not hidden (flags 0x0C), has a pose and is not an inactive kind-16 model blocks the line when it stands near the segment in the horizontal plane (`isPointNearSegmentXZ` with its width at +0x1C of its pose) and overlaps the target's height band, which runs from its feet to 95 percent of its height.

The second group are models of kind 2 with flag 0x04000000. They are added without tests, at the distance from the player to their point at +0xB0, and their entry is marked with bit 0x20000000. These targets cannot be talked to with the action button. The talk partner chosen by the message system (see [Balloons over people](#balloons-over-people)) comes only from them.

Each entry of the list is eight bytes, {key, distance × 1000}, in `gDispModelEventSlots` (0x005A62C0, 20 entries). The key is the word at +0x28 of the model, which is the model's key, plus the 0x20000000 bit for kind-2 targets. `interactCandidatePush` refuses entries beyond 20. `interactCandidatesSort` then sorts the entries by distance into the pointer array `gDispModelEventSorted` (0x005A6360). It marks every entry with bit 0x40000000, repeatedly takes the nearest marked entry and clears its mark. When the list was empty last frame and is not empty now, and its nearest entry is not a kind-2 target, sound effect 13 is played, the cue that a target has come into reach.

`interactTargetFind(key, mode)` searches the sorted list. Key 0 and mode 3 return the nearest entry. Mode 0 returns the entry with that key or nothing. Modes 1 and 2 return the entry before or after the one with that key, wrapping around at both ends, and the nearest entry when the key is not in the list.

The player keeps the chosen target at +0x210 of the player model (`lookupKey` in the source). `interactTargetFrameDriver` fills it with the nearest entry when it is empty, clears it when the target left the list, and each frame calls `eventKeyApplyToRecord`, which marks the target model with flag 0x08000000 when it is a kind-2 target and 0x02000000 otherwise. Flag 0x02000000 makes the effects pass of `src/main/rg_dispmodel.c` float the marker effect 0x1006401E over the target ([Map units: Markers, blinking and freeing](../game/map-units.md#markers-blinking-and-freeing)). That pass reads only the bits 0x03000000. A kind-2 target, which gets 0x08000000 instead, therefore shows no marker, and no code of the source tests 0x08000000 in the flags of a display model. The native `chgTarget` writes the same word, so a script can choose the target itself.

`playerTargetActionUpdate` in `src/main/playerController.c` reads the pad for the target. It does nothing while the player has no control, while R2 is held or when CIRCLE was pressed. L1 and R1 move the choice to the previous and next entry of the list and play sound effect 14. The button with bit 0x80 (SQUARE in the bit layout of `include/main/xgl_pad.h`) acts on the target when the target is not a kind-2 entry. The player turns toward the target and the target is given a countdown. A target of primary kind 3 gets 10 frames (15 when the player has flag 0x100) and cue 0. Any other target gets 50 frames and cue 1. Only breakable map parts, breakable objects and traps keep this countdown (see [The field](../game/field.md) and [Map units](../game/map-units.md)), so the action is the strike that breaks an object or sets off a trap. When the countdown of a breakable runs out, its update posts event 0 with its key, and the place script reacts to the broken object. Kind 4 targets also switch two linked models to modes 6 and 5.

```mermaid
flowchart TD
    A["interactTargetsRebuild<br/>every frame"] --> B["models of kind 0x10052"]
    A --> C["models of kind 2<br/>with flag 0x04000000"]
    B --> T1{"range, height,<br/>sector, view,<br/>line of sight"}
    T1 -->|pass| L["gDispModelEventSlots<br/>key, distance x 1000"]
    C -->|"key plus flag 0x20000000"| L
    L --> S["interactCandidatesSort<br/>nearest first"]
    S --> D["interactTargetFrameDriver<br/>keeps player +0x210"]
    S --> Q["playerTargetActionUpdate<br/>L1 / R1 cycle"]
    Q -->|"button 0x80"| R["turn, countdown on target"]
    R --> E["event 0 to the script"]
    S --> M["talk partner<br/>for KeyWait"]
```

The function `gameEnter` at the end of the file only calls `Game`. No caller of it appears in the C source. The same file also holds the five command names `map`, `act`, `ene`, `mdl` and `mot` of the place resource file.

## Talking to the player

All text that a place script shows in the field goes through the message system in `src/main/messageRuntime.c`, `src/main/selectBox.c`, `src/main/messageControl.c`, `src/main/talkPartner.c` and `src/main/faceEntry.c`. The message system plays no movie. It registers the script modules `talk` and `extalk`, keeps the windows they open and draws them. The real movie player lives elsewhere and is described on [Cutscenes](cutscenes.md).

The text windows themselves are text steps (`TextStep`, 0xB0 bytes) of `src/main/textStep.c`, which handle typing, fading, the window box and the text tags. That machinery belongs to [UI windows](../libraries/ui-windows.md), and the font and the text tags such as `$col509030;` to [Fonts and text](../libraries/fonts-and-text.md). This page describes what the message system asks of them.

### The two native modules

`messageNativesRegister` registers two tables with `sbNativeOwnerAdd`. The table rows hold two natives each, and every native has a name, a handler and a minimum argument count. The VM compares the count with the number of arguments of the call and raises script error 2 when there are fewer (`sbOpCallNative` in `src/main/sb_vm.c`). The module `extalk` comes from the string `gOwnerNameExtalk`. The name `talk` is the first word of `gTalkOwnerBlock`, a 56-byte block. The rest of the block, from byte 8, is the style prefix of the label of the message mode (see [The message mode](#the-message-mode)). It holds the font control codes RESET, STYLE 2 (wide ASCII), EFFECT_MODE 2 (shadow), COLOR 0x38, 0x38, 0x70 (a dark blue) and BLEND 0x44, 1, 255, followed by the text tags `"$shadow+0,+2,000000;$prop1;"` ([Fonts and text: Control codes](../libraries/fonts-and-text.md#control-codes)). Every frame in which the label shows, `messageModeLabelDraw` writes the label timer into the last operand of BLEND, the alpha of the text, so the label fades out with the timer.

| Module | Native | Minimum | Handler | What it does |
| --- | --- | --- | --- | --- |
| `extalk` | `Msg(owner, text[, param])` | 0 | `sbNativeBalloonOpen` | Opens a balloon over a person. |
| `extalk` | `Exit(owner)` | 1 | `sbNativeStopOwnedEntries` | Closes the balloons of a person. |
| `extalk` | `MsgWait(owner)` | 1 | `sbNativeQueryOwnedEntry` | Waits while the person's balloon is open. |
| `extalk` | `KeyWait(name)` | 1 | `sbNativeKeyWait` | Waits until the player talks to the named person. |
| `extalk` | `NpclenGet(actor)` | 1 | `sbNativeNpcDistance` | Returns the distance to a person, times 100. |
| `extalk` | `HearReserve(range)` | 1 | `sbNativeHearReserve` | Sets the hearing range of the next balloon. |
| `extalk` | `ScaleReserve(scale)` | 1 | `sbNativeScaleReserve` | Sets the size of the next balloon. |
| `talk` | `Msg(text[, mode, flags])` | 0 | `sbNativeTalkWindowOpen` | Opens the talk window and waits until it is done. |
| `talk` | `Think(text[, mode])` | 0 | `sbNativeThoughtWindowOpen` | Opens the thought window and waits. |
| `talk` | `Sys(text[, mode])` | 0 | `sbNativeSystemWindowOpen` | Opens the system window and waits. |
| `talk` | `Sel(text)` | 1 | `sbNativeSelectBoxOpen` | Opens the selection box. |
| `talk` | `SelResult()` | 0 | `sbNativeSelectResult` | Waits for the choice and returns its number. |
| `talk` | `PosReserve(x, y)` | 2 | `vmArgSetFloatPair` | Sets the position of the next talk window. |
| `talk` | `EvtMsg(channel, face, voice, text[, auto, hold])` | 0 | `sbNativeEvtMsgPlay` | Shows an event message with a face and a voice, and waits. |
| `talk` | `EvtScr(file)` | 1 | `sbNativeEventPictureShow` | Fades in a full-screen event picture. |
| `talk` | `EvtEnd()` | 0 | `sbNativeEventEnd` | Closes the event messages and the picture, and waits. |
| `talk` | `DebSlot([value])` | 0 | `sbNativeDebugValueEdit` | A four-digit number editor for testing. |
| `talk` | `Slot(text)` | 1 | `sbNativeSlotSelect` | A digit selector over a list for testing. |

A native that must wait sets its status word to 1. The VM then leaves the thread on the same instruction and calls the native again in the next frame, so a waiting native is simply called once per frame until it lets the thread go on. Text arguments are indices into the string table of the script image. `vmStringGet` in `src/main/sb_natives.c` turns them into the address of the string inside the script.

### The message block

The message system keeps nearly all of its state in one block that starts at `gNpcBalloonRecords` (0x0055B2F0) and is 0x17B0 bytes long, followed by the small block `gNextWindowSetup`. `messageBlockClear` clears the whole block when the system starts. The source gives several of its parts their own names, which are listed next to their offsets.

```
gNpcBalloonRecords  0x0055B2F0
+0x0000  balloon slots          24 x 0xD0 bytes (EffectSlot, text step at +0x10)
+0x1380  slotParam[24]          one byte per balloon
+0x1398  playFlag               0 talk, 1 thought, 2 system (gMessageWindowKindData)
+0x1399  playChannel            0 or 1
+0x139A  fadeStep               0..10, darkening of the frame
+0x13A0  talk window            text step, 0xB0 bytes (gTalkWindowStepBlock)
+0x1450  selection box          0xB0 bytes (gSelectBoxStep)
+0x14B0  debug selector         text step
+0x1560  state flags            bit 0 talk window open, bits 2 and 4 event voices,
                                 bit 8 debug selector
+0x1561  voice state            0, 1, 2
+0x1562  mode label timer       s16, 255 down to 0
+0x1570  event window 0         text step, 0xB0 bytes (gEventTopWindowStepArea)
+0x1620  event window 1         text step, 0xB0 bytes (gEventBottomWindowStepArea)
+0x16D0  face entry 0           0x14 bytes
+0x16E4  face entry 1           0x14 bytes
+0x16F8  event picture fade     {s16 enabled, s16 level, pointer} (gEventPictureFadePair)
+0x1700  notice window          text step (gNoticeWindowStepBlock)
+0x17B0  next-window settings   0x14 bytes (gNextWindowSetup)
0x0055CAB8  notice text buffer  264 bytes (gNoticeTextBufferArea)
0x0055B250  voice path buffer   (gEventVoicePath)
```

The next-window settings at +0x17B0 hold values set by the reserve natives. They are used and cleared by the next window that opens.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `u8` | `enabledA` | `valueA` is set. |
| 0x01 | `u8` | `enabledB` | `valueB` is set. |
| 0x02 | `u8` | `enabledC` | `valueC` and `valueD` are set. |
| 0x04 | `f32` | `valueA` | The hearing range of the next balloon, from `HearReserve`. |
| 0x08 | `f32` | `valueB` | The size of the next balloon, from `ScaleReserve`. |
| 0x0C | `f32` | `valueC` | The X position of the next talk window, from `PosReserve`. |
| 0x10 | `f32` | `valueD` | The Y position of the next talk window. |

`HearReserve` and `ScaleReserve` multiply their argument by 0.01, so scripts give these values in hundredths. `PosReserve` passes its two arguments as screen coordinates.

### Balloons over people

A balloon is a short text that floats over a person's head in the field. The 24 balloon slots are `EffectSlot` records of 0xD0 bytes, handled by `src/main/npcBalloon.c`. Each holds an active word, a text step at +0x10, the owner at +0xC0, a level (the hearing range) at +0xC4, an alpha (the size) at +0xC8 and an angle at +0xCC.

`extalk.Msg(owner, text[, param])` takes two or three arguments. The owner is the number of a person (an actor id). When the owner has no open balloon, `balloonStart` takes the first free slot, starts it for the owner with the default range 5.0, size 1.0 and the angle 1000.0, which means "not chosen yet", and sets the text. The next-window settings A and B, when set, replace the range and the size. `param` is stored in `slotParam`. When the owner already has a balloon, the old one is closed first (`balloonsCloseForOwner(owner, 1)`) and the new one opens with a different blend mode, so one text replaces the other. With 24 slots in use a new balloon is not shown.

Every frame, `npcBalloonUpdate` places each balloon. On the first frame it projects the person's head point to the screen and picks an angle that points the balloon away from the screen centre, using `xglAtan2(-y × 0.5, 320 - x)`. The head point is the person's position raised by 0.95 of its height. The balloon is then placed 0.25 units from the head in that direction, in the camera plane. Its size follows the size value divided by 60 and shrinks when the text would be too wide. Its visibility comes from `speakerHearingFalloff`, which returns the person's strength at the player's position: full within the range less 1.5 units, fading linearly over the last 1.5 units, and zero beyond the range. A larger hearing range therefore lets the player read the balloon from further away.

`balloonNearestSelect` marks the balloon nearest to the player each frame. It looks only at open balloons that are not closing (tag flag 4). Each balloon gets render flag 4 while loop flag 0x800 is clear, or render flag 8 while it is set (and 0x18 when its `slotParam` is set). The nearest balloon additionally gets flag 8, flag 0x10 when its `slotParam` is set, and loses flag 4 when it is closer than 2.5 units. The meaning of these render flags is decided by the text step code. The likely result is that far balloons are drawn reduced and the nearest one in full.

`Exit(owner)` closes the owner's balloons. `MsgWait(owner)` keeps the script waiting while the owner has an open balloon that is not closing (`balloonOwnerState` returns 1). `NpclenGet(actor)` returns the distance between the player and a person times 100, or 0 when the person does not exist.

`KeyWait(name)` is the way a script waits for the player to talk to a person. Its argument is a name. When no follow slot with that name is active (`keywordLabelAnyActive`), the native returns at once. Otherwise it waits while scene bit 1 is set, and while `talkPartnerAcceptByName` fails. `talkPartnerAcceptByName` fails while loop flag 8 is set (a party change runs) or the player model has flag 2. Otherwise it asks `talkPartnerTakeByName` in `src/main/talkPartner.c`. That function succeeds when the player pressed the button with bit 0x80 this frame, there is a current talk partner, and the name of the partner's follow slot equals the wanted name. Then the partner's balloons are closed with blend mode 2, sound effect 0x17 plays, the pad vibrates strongly (`Vibration_Set_Strong(0x90, 0, 8)`), and the script goes on with the conversation.

The current talk partner is `gTalkPartner` (0x005513F0), refreshed every frame by `talkPartnerRefresh` while the message system is not in the minigame mode described below. It is -1 while scene bit 1 is set. Otherwise it comes from `rgDispModelTalkPartnerKey` in `src/main/rgDispModelRecord.c`, which returns -1 when loop flag 0x20 is set and `gPad0HeldButtons` has the bit 2, or when the player's chosen target is not a kind-2 entry of [the interaction target list](#the-interaction-target-list). Otherwise it returns the low 24 bits of the target's key. The follow slots that carry the names are explained on [UI windows](../libraries/ui-windows.md).

```mermaid
sequenceDiagram
    participant S as place script
    participant X as extalk natives
    participant B as balloon slots
    participant T as target list
    participant P as player
    S->>X: Msg(owner, "text")
    X->>B: balloonStart(owner)
    loop every frame
        B->>B: place over head, fade by distance
    end
    S->>X: KeyWait("name")
    loop every frame
        X->>T: current partner?
        P-->>X: button 0x80
    end
    X->>B: close owner's balloons
    X-->>S: continue
    S->>S: start the conversation
```

### The talk window

`talk.Msg(text[, mode, flags])` opens the large talk window. It takes one to three arguments. `talkWindowStart` sets `playFlag` to 0, stores bit 0 of `flags` as `playChannel` and passes a text mode of 0x10 when `mode` is not zero. `messageWindowStart` then starts the window once: when state bit 0 is clear, it sets up the text step at +0x13A0 (or restarts it when it is still open) and sets state bit 0. When bit 1 of `flags` is set, the window gets the colour words 0x6E2F2F2F and 0x78744D4F instead of the defaults 0x6E2F2F2F and 0x786C6448 set by `textStepInitDefaults`. The native keeps the script waiting until the window reports status bit 0x800, which the text step sets when the player has read the text and closed it. Then state bit 0 is cleared.

The two colour words are written to +0x3C and +0x40 of the text step. The box drawing code (`windowBoxDraw` in `src/main/windowFrame.c`) reads them as the font colour state and the box colour. Read as red, green, blue and alpha bytes, the default box is a grey-blue (0x48, 0x64, 0x6C) at alpha 0x78, and bit 1 of `flags` makes it a dark violet (0x4F, 0x4D, 0x74).

`messageWindowTextSetup` prepares the window. It initialises the text step, adds the text flags `0x108 | mode`, sets the text and reads the size of the laid-out text. The position comes from the next-window settings C and D when `PosReserve` was called. Otherwise, when `playFlag` is not zero, `messageWindowOriginCentre` centres the window: with `playFlag` 1 it centres the window horizontally (X = 256 - width / 2) and puts its top at Y 50, and with `playFlag` 2 it centres it on both axes (Y = 224 - height / 2). The screen is 512 by 448 in these coordinates. With `playFlag` 0 and no reserved position, the window keeps the default box of `textStepInitDefaults` in `src/main/textStep.c`, which runs from (11, 340) to (499, 433), across the bottom of the screen.

`Think(text[, mode])` and `Sys(text[, mode])` open the same window with `playFlag` 1 or 2 and channel 1. Think uses text mode 64, or 80 when `mode` is set. Sys uses 128, or 144. The two are therefore the talk window placed at the top centre and at the screen centre with other text modes. The names come from the native table. The likely use is a character's thoughts for `Think` and game messages for `Sys`.

While the talk window is open on channel 0, the rest of the frame darkens. `messageFrameDimUpdate` raises `fadeStep` by one per frame up to 10 while `playChannel` is 0 and bit 0 of the window's fade flags is set, and lowers it otherwise. The frame alpha passed to `messageFrameDimSet` is `fadeStep / 10`, and the draw list paints the dark frame once, behind the first window that needs it (`dimFrameDraw`, `fadeLayerAppend` with alpha × 70). `Think`, `Sys` and a `Msg` with bit 0 of `flags` set use channel 1 and do not darken the frame.

### The selection box

`Sel(text)` opens a list of choices. Its text holds one choice per line. `selectBoxOpen` sets up the box at +0x1450 with `selectBoxSetup` in `src/main/selectBox.c`, which works like this.

1. The box is cleared and marked as draw kind 2.
2. The number of rows is the number of newlines plus one. At most five rows are visible at once.
3. The width is the measured width of the widest line plus 32 pixels (`selectBoxMeasure`). The height is `rows × 27 + 8` pixels.
4. The box is centred on (256, 224).
5. It gets the default colour words 0x6E2F2F2F and 0x786C6448, a scale of 1.0 and a scroll position of -9999, which means "not placed yet".
6. When the talk window is open, the box is moved up by the amount by which its bottom edge would come closer than 20 pixels to the top of the talk window. A question and its answers can therefore be shown together.

`selectBoxCursorStep` moves the cursor once per frame while the box is neither fading in (flag 2) nor out (flag 4). DOWN (0x4000) and UP (0x1000) move the cursor with key repeat. A fresh press wraps around at the ends, while a held key stops there. The first visible row follows the cursor, so the list scrolls when it has more than five rows. CROSS (0x40) jumps to the last row, which is the usual place of a cancel choice. A change of row plays sound effect 1. The fade in and out runs in steps of 0.1 per frame (`selectBoxFadeInStep`, `selectBoxFadeOutStep`). Outside the minigame mode the cursor reads the direction state of the pad, which merges the directional buttons and the stick, and in that mode it reads the plain buttons.

`selectBoxRender` draws the box with `windowBoxDraw` while it is still, or with `windowBoxAnimatedDraw` while it fades. The cursor bar eases toward the cursor row, halving the remaining distance every frame, and is drawn as a box from `posX + 2` to `posZ - 4`, 29 pixels high. The visible rows are copied with the cursor row marked (`textCopyMarked`) and printed in white at `posX + 16`, `posY + 4`.

`SelResult()` is called in a loop by the script. While the box or the talk window is open, it returns 0 and keeps waiting. When CIRCLE (0x20) is pressed, the box is not fading in and the cursor bar has settled within one pixel, it closes the talk window if it is open, plays sound effect 2 and starts the box's fade out. Once both are closed, it returns the chosen row plus one, so the first choice is 1. Its helper `selectBoxChoicePoll` reads the choice of the selection box.

```mermaid
stateDiagram-v2
    [*] --> FadingIn: Sel(text)
    FadingIn --> Open: fade reaches 1.0
    Open --> Open: UP / DOWN / CROSS<br/>sound effect 1
    Open --> FadingOut: CIRCLE<br/>sound effect 2
    FadingOut --> Closed: fade reaches 0.0
    Closed --> [*]: SelResult returns row + 1
```

### Event messages

The event messages are the dialogue of scripted scenes in the field. There are two event windows, one at the top and one at the bottom of the screen, and each can show a face picture beside the text and play a voice. `EvtMsg(channel, face, voice, text[, auto, hold])` takes four to six arguments and calls `eventMessageStart`.

The channel is 0 to 3. Channels 0 and 1 use window 0 at +0x1570 and channels 2 and 3 use window 1 at +0x1620 (window = channel >> 1). The channel also selects the text position from `gEventWindowOrigins` and the side of the face picture.

| Channel | Window | Text origin |
| --- | --- | --- |
| 0 | 0 (top) | (180, 32) |
| 1 | 0 (top) | (20, 32) |
| 2 | 1 (bottom) | (180, 345) |
| 3 | 1 (bottom) | (20, 345) |

The text of channels 0 and 2 starts at X 180, which leaves room for a face at the left. The text of channels 1 and 3 starts at X 20, and their face is drawn at the right. The face of a window is drawn by `facePictureDraw` in `src/main/facePicture.c`, which takes the channel as its side and reads the place from `gFaceCornerTable`: (20, 10) for channel 0, (332, 10) for channel 1, (20, 278) for channel 2 and (332, 278) for channel 3. The picture is 160 by 160 pixels. For the odd channels `facePictureBatchEmit` swaps the left and right edges of the quad, so the face at the right is drawn mirrored. While a face fades in or out it is shifted outward by up to 15 pixels (`facePictureSlideOffset`).

When the window's voice bit (4 for window 0, 2 for window 1) is clear, the call starts the message.

1. The face number, when positive, is looked up in the face cache (`faceCacheGet`, see below), which returns the face picture.
2. The window's text step is set up (restarted when it is open) with text mode 16 when `auto` is set and 0 otherwise. A nonzero `hold` is passed to `textStepSetHoldFrames`, which keeps the text on screen for that many frames.
3. The text origin is taken from the channel table.
4. The face entry of the window gets the channel and the picture (`facePictureSet`) and is enabled when the window was closed. When the window was already open and the face changed, the face's scale is reset to 1.0.
5. The face cache's use counters advance, and the counters of the four faces now on screen are reset, so these faces are the last to be replaced.
6. The window gets the colour words 0x735F5A5A and 0x73463232 and its face type 0. When the other window is open and neither fading in nor waiting, it is dimmed: its first colour word becomes 0x73231E1E, it gets flag 0x800 at +0x44 and its face type becomes 1. The speaking window is therefore bright and the other one dark.
7. The voice state is reset, the voice bit is set, sound slot 1 is stopped and its volume set to 127.

Then, on every call, the voice is handled. When a voice name was given, and either no face was given or the face picture has finished loading, the voice is started once: `eventVoicePathBuild` writes `"mev\"` followed by the name into `gEventVoicePath`, and `soundSlotStartNumbered(1, path)` starts it on sound slot 1 (voice state 1). In state 1, when the window's flag 2 is clear and the slot reports status 0, the slot is paused and the state becomes 2. The exact meaning of these sound slot states belongs to [Audio](../architecture/audio.md).

When the message mode `gMessageMode` (0x004B3787, the save image byte `messageSkip` at +0x47 that the Message Skip option toggles) is not zero, and there is no voice or the voice has finished (status 5), the call sets bit 4 at +0x44 of the window. This is text flag 0x4, "advance by itself": with it `textStepUpdateWaitState` and `textStepCompletionCheck` in `src/main/textStepState.c` turn the page and finish the message without a CIRCLE press ([UI windows: Text flags](../libraries/ui-windows.md#text-flags)). In that mode a message therefore closes when its voice ends. When the window reports status bit 0x800 (the message is done), the voice bit is cleared, bit 0x100 at +0x44 is cleared, the voice is faded out over 16 steps, and the native returns 0, which lets the script go on. Until then it keeps the script waiting.

`EvtEnd()` ends an event conversation. `eventMessagesEnd` closes both event windows (when they are open and not already closing) and disables their faces, and turns the event picture off. It keeps the script waiting while either window is still open. Then it empties the face cache and clears `gEventPictureTextureSet`.

### Face pictures

The face pictures are kept in a cache of nine rows, `gFaceCacheSlots` at 0x003E4230. Each row has a face key, a value word that receives the loaded picture and a use count. `faceCacheGet(key)` returns the row of a key that is already loaded. Otherwise it takes a free row (key 0) or the most used row (`faceCacheFindMostUsed`), and starts `xcLoadFile` with the key, mode 2, the destination `0x00980000 + row × 0x19800` and the callback `faceCacheSetPicture`, which stores the result in the row. Each row therefore owns 0x19800 bytes (104,448 bytes), and the nine rows use 0x00980000 to 0x00A65800.

The face key is a key of key table 0x020A0000 in `src/main/xc_decode.c`, whose path pattern is `kao\NAME.xtx` (kao is Japanese for face). The table has 351 entries with names such as `shion01_nol`. The picture is drawn by `facePictureDraw` of `src/main/facePicture.c` while its window is open. `src/main/faceEntry.c` holds the three setters of a face entry: the type byte at +2 (0 bright, 1 dimmed), the enable byte at +3, which also sets the float at +0x10 to 1.0 or clears it, and the scale at +0xC, reset to 1.0 by `faceEntryResetScale`.

| Offset | Type | Meaning |
| --- | --- | --- |
| 0x00 | `u8` | Blend mode (the channel). |
| 0x02 | `u8` | Type: 0 for the speaking window, 1 for the dimmed one. |
| 0x03 | `u8` | Enabled. |
| 0x04 | pointer | The face picture now shown. |
| 0x08 | pointer | The previous face picture. |
| 0x0C | `f32` | Scale, reset to 1.0 when the face changes. |
| 0x10 | `f32` | 1.0 while enabled. |

```mermaid
flowchart TD
    A["EvtMsg(channel, face, voice, text)"] --> B{"window voice bit set?"}
    B -->|no| C["face cache lookup<br/>load kao picture if missing"]
    C --> D["set up text step<br/>origin from channel"]
    D --> E["bright colours,<br/>dim the other window"]
    E --> F["voice bit set"]
    B -->|yes| G
    F --> G{"voice given and face loaded?"}
    G -->|yes| H["start mev voice on slot 1"]
    G -->|no| I
    H --> I{"message mode and voice done?"}
    I -->|yes| J["window advances by itself"]
    I -->|no| K
    J --> K{"window done 0x800?"}
    K -->|no| L["script waits"]
    K -->|yes| M["clear voice bit<br/>fade voice, continue"]
```

### Event pictures

`EvtScr(file)` shows a full-screen picture behind the windows. `eventPictureSet` calls `eventPictureRequest`, which reads the named file to 0x009FF800 on disc channel 1 and clears `gEventPictureTextureSet` (0x005513FC). The read callback `eventPictureLoaded` stores word +8 of the loaded file in `gEventPictureTextureSet`. `eventPictureFadeEnable` then enables the picture fade at +0x16F8 with a pointer to `gEventPictureTextureSet`.

`eventPictureFadeStep` runs every frame. It waits until `gEventPictureTextureSet` is not zero, which means the file has arrived. Then it raises the level by 8 per frame up to 128 while the picture is enabled, and lowers it by 8 down to 0 when it is disabled. `eventPictureFadeDraw` uploads the picture's texture set and draws a full-screen sprite in grey 0x808080 with the level as alpha. The picture stays until `EvtEnd` disables it or a new `EvtScr` replaces it.

### The message mode

In places of scene kind 3, the SELECT button switches the message mode. `messageModeToggle` flips `gMessageMode` between 0 and 1 and starts a label timer at 255, which falls by 7 per frame. While the timer runs, `messageModeLabelDraw` prints a label at (375, 405) with the message text `25 + mode` of the game's message table (`messageTextGet`, see [Fonts and text](../libraries/fonts-and-text.md)). In mode 1, event messages with a finished voice, or without a voice, advance by themselves, as described above. Message 25 of `mnu\us\menutext.txd` is "Normal Mode" and message 26 is "Auto Mode", both moved 32 pixels left by the command `$rx-32;`. The label is printed after the style prefix kept in `gTalkOwnerBlock` (see [The two native modules](#the-two-native-modules)), whose text alpha follows the timer, so the label fades out in 37 frames.

### Item notices

When the inventory changes through the `runtime` native `setItem(group, entry, amount[, show])` or when the player collects an item in the field, a notice appears in the top-left corner. `noticeWindowShow` shows it in the notice window at +0x1700, at (20, 20), for 90 frames. `itemNotice` and `moneyNotice` in `src/main/messageControl.c` build such notices and show them.

For money (group 10), `moneyNotice` calls `moneyNoticeBuild`, which builds the text
`"<s0>" + "$col509030;" + label + ":\n" + text 23 + "$col404080;" + amount + "G" + text 24`, where the label comes from the item tables, texts 23 and 24 come from the message table and `G` is the currency sign. For other items, `itemNotice` calls `itemNoticeBuild(label, item name, amount & 0xFF)`. With an amount below 2 it uses message texts 20 and 21 around the item name. With an amount of 2 or more it uses message text 22 as a template, in which `%D` stands for the amount and `%S` for the coloured item name. Only the low byte of the amount reaches the notice. `setItem` plays sound effect 12 with the notice and does not show one when its fourth argument is 0.

The function `talkWindowPrintf(format, value)` in `src/main/messageControl.c` formats a text with `sprintf` into `gTalkPrintfBuffer` and opens it in the talk window through `talkWindowStart`. It plays no MPEG movie. Its only caller is a native in `src/main/databaseNatives.c`, which picks message text 340, 341 or 342 by its second argument, formats it with the first argument, shows it and stores the choice in a byte table.

### Drawing and the frame hook

`messageSystemInit` starts the message system for every place. It clears the balloon slots and the next-window settings, the follow slots and the current partner, initialises the text tags, clears the face cache and the picture, registers the two modules, clears the draw list `gMessageDrawList` (40 entries at 0x003E3D78), clears the frame alpha and the minigame flag `gMessageMinigameFlag`, and installs `messageFrameDraw` as `gFrameUpdateHooks[0]`, a frame hook of the render state block. `messageSystemBegin` does the same and then sets `gMessageMinigameFlag`. It is called from the minigame overlay `OV04`, which uses the message system with plain button input. `messageSystemShutdown` removes the hook, clears the slots and empties the face cache.

Two functions run every frame. `messageSystemStep` is called from the scene display of the game loop and measured as "Talk" in the profile fields of the game loop block. The save screen (`src/main/saveScreen.c`), the shop screen (`src/main/shopScreen.c`) and the minigame overlay call it as well, so they can show the same windows. It runs `messageUpdateAll` (the mode toggle, the event window and picture fades, the nearest balloon, the frame fade, then every balloon and every open window), and, unless the pause menu is open, advances the follow slots and the text step counter. The windows add themselves to the draw list while they are open (`drawListInsert`).

The frame hook `messageFrameDraw` draws. It draws the event picture first, then sorts the draw list by a depth key, largest first (`drawListSortByKey`, a selection sort over the 40 entries), and renders it: kind 1 entries are text steps drawn by `textStepDrawIfVisible`, and kind 2 entries are selection boxes drawn by `selectBoxDrawEntry` (which draws the box through `selectBoxRender`). The darkened frame is drawn once, before the first entry that is not a text step with bit 0 set at +0x44, or after the last entry when there is none. Then the face pictures and the mode label are drawn, and outside the minigame mode the current talk partner is refreshed. A small queue of seven deferred callbacks (`scratchBatchQueueCallback`, `scratchBatchRunCallbacks`) lets the box drawing add extra drawing commands to the same batch.

```mermaid
flowchart LR
    subgraph Update["messageSystemStep"]
        U1["messageModeToggle"] --> U2["eventWindowsUpdate<br/>faces, picture fade"]
        U2 --> U3["balloonNearestSelect"]
        U3 --> U4["messageFrameDimUpdate"]
        U4 --> U5["messageWindowsUpdate<br/>balloons and windows"]
        U5 --> U6["keywordLabelsUpdate"]
    end
    subgraph Draw["messageFrameDraw hook"]
        D1["eventPictureDraw<br/>event picture"] --> D2["drawListSortByKey"]
        D2 --> D3["drawListRender<br/>dark frame, windows, boxes"]
        D3 --> D4["messageModeLabelDraw<br/>faces, mode label"]
        D4 --> D5["talkPartnerRefresh"]
    end
    U5 -->|"drawListInsert"| D2
```

### Debug natives

Two natives of the `talk` module are test tools. `DebSlot([value])` shows a four-digit number at (230, 200) on the debug font, with cursor marks above and below the chosen digit. LEFT and RIGHT move between digits, UP and DOWN add or subtract the digit's step, and the value wraps between 0 and 9999. CIRCLE ends the editor and returns the number to the script. `Slot(text)` shows a list built from `text` with `';'` between entries in the text step at +0x14B0. LEFT and RIGHT move a cursor through the characters of the last entry, and UP and DOWN change the digit under it. When the step is done, the native returns a value read from the chosen entry.

## Flags

Scripts keep the state of the story in a few tables. All of them are part of the save image (`StateSaveImage` in `include/main/gameLoopRuntime.h`, 0xA40 bytes), which `stateSave` and `stateRestore` copy as a whole. The save itself is described on [Save data](../architecture/save-data.md). The tables are defined at the end of `src/main/gameScene.c`, except the progress word and the money.

| Table | Address | Size | Save image offset | Reached through |
| --- | --- | --- | --- | --- |
| `gSaveBitmapA` | 0x003E48B0 | 0x80 bytes, 1024 flags | 0x018 | `getFlag` / `setFlag` with numbers below 0x1000, `bitmapTestBit`, `bitmapSetBit` |
| `gSaveFlagBytes` | 0x003E4930 | 32 bytes | 0x098 | `getFlag` / `setFlag` with numbers that have bit 0x1000 set |
| `gSaveWordTable` | 0x003E4950 | 0x200 bytes, two halves of 2048 flags | 0x0B8 | `saveWordTestBit`, `saveWordSetBit` |
| `gSaveBitmapB` | 0x003E4B50 | 0x80 bytes, 1024 flags | 0x2B8 | `bitmapSecondTestBit`, `bitmapSecondSetBit` |
| `gInventoryTable` | 0x003E4BD0 | 1728 bytes | 0x338 | `getItem` / `setItem`, `itemCountGet`, `itemCountSet` |
| `gInventoryMoney` | 0x00550964 | 4 bytes | 0x9F8 | category 10 of the inventory |
| `gStoryProgress` | 0x00550960 | 4 bytes | 0x014 | `getSceneFlag` / `setSceneFlag` |

The game flags are the main tool of a script. `getFlag(n)` (handler `scriptFlagGet`) and `setFlag(n, value)` (handler `scriptFlagSet`) in `src/main/scriptCommandNatives.c` use the flag bitmap when bit 0x1000 of `n` is clear. Then `n` selects one of 1024 bits, and `setFlag` stores the low bit of `value`. When bit 0x1000 is set, they use the flag bytes instead: the low five bits of `n` select one of 32 bytes, and `setFlag` stores a whole byte. Flag numbers 0x1000 to 0x101F are therefore small counters that a script can use for values up to 255.

Bitmap flag 199 (0xC7) has a special role. When a saved game is loaded and the flag is set, loop flag 0x08000000 is set as well. While either of the two is set, `storyProgressOrClearGet` in `src/main/itemNameLookup.c` returns the constant 0x189 (393) instead of the story progress word. Its callers are the sound code (`src/main/databaseScreen.c`, `src/main/sineWaves.c`, `src/main/databaseData.c`) and `src/main/dataMode.c`. Flag 199 is the flag of a cleared game. The Memory Code of the title screen offers its swimsuit mode only for a save in which `gameClearedTest` answers yes ([Database viewer: The swimsuit mode](../game/database-viewer.md#the-swimsuit-mode)). A cleared game therefore makes these systems behave as at progress 393.

The story progress word `gStoryProgress` is read and written by the natives `getSceneFlag()` and `setSceneFlag(value)`. Its source names (save state index, scene flag) hide what it is: a single number that grows as the story advances. Other systems compare it with fixed values. Value 0xF0 (240) marks the change to the second disc (see [The disc change](#the-disc-change)). A save made in place 7600 is loaded at value 366 (0x16E). The scene list of `src/main/sceneList.c` compares it with 199 and with the entries of a track table, the battle code of `OV02` tests the range 0xDA to 0xE5, and the options screen of `OV04` reads it too.

The second bitmap `gSaveBitmapB` holds the pickup flags. When an item object of the field is collected, `pickupCollect` sets its bit (the object's `itemKey`) so that the object stays gone, and posts event 2 with the same number. The save word table holds the defeated-encounter flags described in [Battles started from the field](#battles-started-from-the-field). Its second half belongs to temporary places: `sceneEnterWithReturn` clears it (`clearSaveWordTable`) whenever such a place is entered.

The inventory holds item counts as signed bytes, 0xC0 items per category, so the 1728 bytes cover nine categories (0 to 8). `itemCountSet` clamps a count to 0 to 99. Category 10 is the money, a separate word clamped to 0 to 99,999,999. When a count rises, `itemCountSet` also records the item with `xglMcAgedEntriesPush`. The meaning of the categories belongs to [The Database and the Segment File](../game/database-and-segment-file.md#item-names-by-category) and [The main menu](../game/main-menu.md).

Two native calls give scripts access to loop flags. `getSysParam(n)` returns the saved place number (0), two counters `gSysParamWordA` and `gSysParamWordB` (1 and 2), whether a temporary place runs (3, loop flag 0x200000) or whether the game runs as a replay (4, boot mode 2). `setSysParam(kind, on)` sets or clears loop flag 0x20 together with flag 0x100000 of the player (kind 0), loop flag 0x40000 (kind 1) or loop flag 0x80000 (kind 2). Kinds 1 and 2 end up as flags 4 and 0x10 of the next battle request.

```mermaid
flowchart LR
    S["place script"] -->|"getFlag / setFlag<br/>n < 0x1000"| A["gSaveBitmapA<br/>1024 flags"]
    S -->|"getFlag / setFlag<br/>n & 0x1000"| B["gSaveFlagBytes<br/>32 bytes"]
    S -->|"getSceneFlag / setSceneFlag"| P["gStoryProgress<br/>story progress"]
    S -->|"getItem / setItem"| I["gInventoryTable<br/>gInventoryMoney"]
    F["item pickup"] --> C["gSaveBitmapB<br/>pickup flags"]
    W["battle won"] --> D["gSaveWordTable<br/>encounter flags"]
    A & B & P & I & C & D --> SV["StateSaveImage<br/>0xA40 bytes"]
```

## Changing place

All place changes go through two functions in `src/main/gameLoop.c`. `placeChangeRequest(place, entry)` does nothing while a change is already pending (loop flag 0x200). Otherwise it moves the current place and entry to the "previous" fields, stores the new ones, sets flag 0x200 and clears the music fade flag 0x20000000. When the place being left is a 6000 place, it clears flag 0x10000000 and clears the frame. In boot mode 2, when the place being left is the end place of the replay (`gPreviousPlaceNumbers[0]`, 0x003E46AC), it installs `gameSceneEndShutdown` and the replay ends. In every other case it installs `gameSceneEndEnvironment` with the repeat flag. `placeChangeToPosition(place, position)` does the same with an explicit position. It sets flags 0x800200 and entry 0xFFFF, so the new place puts the player at the stored position instead of a marker.

`gameSceneEndEnvironment` starts leaving the old place. It sets the busy flag 0x80000000, which keeps the start menu closed, and starts reading the new place's resource file and map at once (`gameIdFileLoad(place, 1)`). For a 6000 place it sets flag 0x10000000 and only clears the depth buffer, so the old picture stays on screen. Otherwise it sends the scratchpad command 0x0A with a transition block, clears the frame and copies the colour of the game loop block to the environment colour. Except in scene kind 4, it stops sound slot 1. It queues the default request of the scene code and, unless the place has no map (loop flag 2), resets the camera falloff and shuts the message system down. Then `gameResetFlagsAndAdvance` clears loop flags 0x10, 0x100, 0x200 and 0x800 and the low half of the second flag word, resets the scene effects, removes the plane hook, resets the sound cues and goes back to `gameLoadMapStep`.

```mermaid
flowchart TD
    A["mapJump / jumpToNext / pause skip /<br/>jump point / temporary place"] --> B["placeChangeRequest<br/>or placeChangeToPosition"]
    B -->|"change pending"| Z["ignored"]
    B -->|"replay end place"| R["gameSceneEndShutdown"]
    B --> C["gameSceneEndEnvironment<br/>read new .t and map"]
    C --> D["gameResetFlagsAndAdvance"]
    D --> E["gameLoadMapStep"]
    R --> W["gameResetFlagsAndWait"]
    W --> X["gameWaitSceneDone"]
    X --> Y["gameResetRuntimeState<br/>pop"]
```

### Script requests

`mapJump(place[, entry])` (handler `scriptMapJump`) takes one to three arguments, uses -1 when the entry is missing and requests the change when the place number is positive. A third argument is accepted and ignored. It returns 1 when it requested a change.

`setNextMap(place[, entry])` (handler `scriptNextMapSet`) only stores a place and entry in `nextPlaceNumber` and `nextEntryMarker` of the game loop block, with -1 for a missing entry. `jumpToNext()` (handler `scriptNextMapJump`) requests a change to the stored place when it is positive. The stored place is cleared to 0 for every new place, so a script that wants it has to set it again.

### The skip from the pause menu

The stored next place has a second use. While the pause menu of `gameLoopStartMenuUpdate` is open and a next place is stored, TRIANGLE (0x10) leaves the place at once. The menu closes, loop flags 0x4000 and 0x10 are cleared so the place script stops, the slots are disabled, slot 1 is released, the clock is shifted, the sound returns from menu mode, sound effect 2 plays, and `placeChangeRequest(nextPlaceNumber, nextEntryMarker)` starts the change. A script that stores the place that follows its scene with `setNextMap` makes that scene skippable from the pause menu. This is most likely the event skip of the game.

### Jump points

Jump points are exits that the field code checks. A script adds them with `jumpPos(id, place, entry[, x, y, z])` (handler `scriptJumpPos`). `jumpPointAdd` in `src/main/stageState.c` stores them in `gJumpPoints`, 16 records of 0x20 bytes. A record holds a position (16 bytes), the point number at +0x10, the place at +0x12 and the entry at +0x14. A new point takes the first free record and copies the position given by the script, scaled by 0.01, or the position of the map marker with the same number. An existing point only gets a new place and entry. When the table is full, the call fails.

Every frame, `jumpPointPreload` looks for the jump point nearest the player within 14 units times `scale16C`. Points that lead to the place already held in scene slot 0 get a bonus of 3 units, so the choice does not flip between two points at the same distance. Unless a `mapPreload` is active, the resource file and map of that point's place are read in advance with `gameIdFileLoad(place, 1)`. Leaving through a jump point is therefore fast.

The jump itself is triggered by the player model. When the high bits of its counter at the actor's `valueCount` field equal 0x100, `playerExitTriangleCheck` takes the low byte plus one as a point number, finds the point and requests the change to its place and entry. When no such point exists, it sets bit 0x10 of the second flag word. Which code sets the counter is explained on [Maps and collision](../game/maps-and-collision.md).

### Temporary places

`sceneEnterWithReturn(place, entry, secondRoster)` in `src/main/optionsSceneReturn.c` enters a place with a way back. It does nothing when a temporary place already runs. Otherwise it saves the first party roster when the save header asks for it, stores the player's position, the current place and the current roster in `sceneReturn` of the save image (+0x1310), selects roster 1 when asked, sets loop flag 0x200000, clears the second half of the encounter flags and requests the change. `sceneReturnRestore` undoes it: it restores the party, clears the flag, selects the saved roster, returns to the saved place and position with `placeChangeToPosition` and resets the scene effects. The main menu (`src/main/mainMenu.c`) also tests the flag.

### Shutting a place down for good

Two step chains end the scene loop instead of loading another place. The normal one runs when a replay reaches its end place. `gameSceneEndShutdown` sets the busy flag, sends a shutdown block to the scratchpad, clears the environment colour, resets the camera falloff and shuts the message system down (unless loop flag 2), clears flag 0x10 and drops the reads of disc channel 3. `gameResetFlagsAndWait` then clears loop flags with the mask 0xFCFFF4EF, resets the effect world and removes the plane hook. `gameWaitSceneDone` waits until the disc queue of channel 3 is drained and the fixed slots are free, and `gameResetRuntimeState` shuts down every per-place system (battle win state, fixed slots, plane hook, camera falloff, message system, sound cue snapshot, sound state, effect resources, actor pool, vibration) and pops the step.

The abort chain runs when loop flag 0x04000000 is set, by the soft reset combination (START with L1, R1 and SELECT held) or by the native `abort`. `gameAbortSceneShutdown` does the same work as the normal shutdown without setting the busy flag, `gameResetFlagsAndFinish` clears with the mask 0xF8FFF4EF, which also drops the abort flag, and `gameFinishSceneReset` resets the map collision before the final `gameResetRuntimeState`. The handler of `abort` is `scriptAbort`.

When `gameResetRuntimeState` pops the last step, the stack is empty and `Game` returns to its caller, the title. When the game was started from the debug stage menu, the step below is the debug menu, which takes over again.

## Battles started from the field

A battle starts in one of two ways, and both end in the same chain of steps. The battle itself runs in the `OV02` overlay and is described on [Battle](../game/battle.md). This section follows the field side.

A script starts a battle with `encount(enemy[, option])` or `encountBoss(group, second, third[, option])`. Both call `battleRequestSet` in `src/main/gameLoop.c`, which sets loop flag 0x10000, stores a mode in `effectMode` and up to three numbers in `param160` to `param168`. `encount` passes mode 0 and the key of an enemy model of the field as `param160`. `encountBoss` passes a mode of 1, 2 or 3, counting how many of its first three arguments are given and not zero, and the three numbers. A positive mode sets loop flag 0x20000, so the request carries its own enemy numbers. An option of 0 (the default is 1) sets loop flag 0x80, which keeps a lost battle from ending the game.

The other way is contact. When `playerEnemyContact` reports that the player touched an enemy, `gameMainPlayStep` pushes `gameRequestContactBattle`. That step takes the record the player touched (`RgDispModelFindByActor` on the player's contact key) and goes on only when the record's table type is 4.

Both steps fill the battle request block `gBattleRequest` (0x004CABA8, declared in `include/main/battle_shared.h`), the request that the battle overlay reads.

| Field | Contact battle | Script battle (mode 0) | Script battle (mode 1 to 3) |
| --- | --- | --- | --- |
| +0x00 | word +4 of the enemy's first entry | word +0x154 of the named enemy | `param160` |
| +0x04 | `queueCount` of the game loop block | `queueCount` | the mode |
| +0x08 | the four-word queue | the four-word queue | `param160`, `param164`, `param168` |
| `battleMode` | 0, 2 or 3 from the signs of two values of the contact record, 0 when the table has flag 0x40000000 | 0 | 0 |
| `enemyRecord` | the touched record | the named enemy | none |

The flags of the request collect conditions of the field: 1 when the player slot has flag 0x100, 2 when the enemy (or the request) has flag 0x20000000 or the request is a mode 1 to 3 battle, 4 and 0x10 from loop flags 0x40000 and 0x80000 (set by `setSysParam`), and 8 when the enemy has flag 0x2000. The mode 0, 2 or 3 of a contact battle most likely tells who struck first, but the battle page decides that.

The chain then runs.

1. `gameSuspendPlaceScript` remembers the enemy's thread slot, suspends all threads of the place script (`sbThreadsSuspend`), stops the music, saves the sound cues, plays sound effect 0x1F and resets the scene callbacks.
2. `gameActorSetupStep` stops the player's sound, releases the scene effects, sets an attribute of the actors, buffers the owned effects, sets the effect scene mode to 0, stops the vibration and clears loop flag 0x100, which stops the field update.
3. `gameRunBattle` waits for disc channel 3. Then it calls `battleRequestRun` in `src/main/sb_vm.c`, which runs the whole battle and returns when it is over. Afterwards it handles an abort, or selects song 0, updates the frame, reloads the streams of the place, restores the sound cues and starts the place's music again.
4. `gameResetSlotAndResume` clears the player's motion state and mode, resumes the script threads and posts event 3 with the battle result (`resumeAction`) and `param160` for a script battle or a word of the enemy record for a contact battle.
5. `gameApplyResumeAction` acts on the result. Result 1 (a victory) sets the enemy's defeated flag in the save word table, in the half chosen by loop flag 0x200000, and marks the enemy model with `mapUnitRelease`. Result 2 (a defeat) ends the game unless loop flag 0x80 is set: it clears flag 0x100, clears the frame and installs `gameStopTasks`, which pops two steps and shows `gameOverScreen`. Results 0, 3 and 4 do nothing special. Then the effect scene mode is restored, buffered effects are replayed, the fog of the state block is applied again, and the player gets mode 90.
6. `gameStartWaitFrames` sets `waitFrames` to 30, sets flag 0x100 again, clears flags 0x10000 and 0x20000 and pops back to the frame of play.

```mermaid
sequenceDiagram
    participant S as place script
    participant M as gameMainPlayStep
    participant C as battle chain
    participant B as battle overlay
    S->>M: encount(enemy) sets 0x10000
    M->>C: push gameRequestScriptedBattle
    Note over M,C: or contact pushes gameRequestContactBattle
    C->>C: fill gBattleRequest
    C->>S: suspend script threads
    C->>B: battleRequestRun()
    B-->>C: result
    C->>S: resume threads
    C->>S: event 3 (result, number)
    alt result 1
        C->>C: set defeated flag
    else result 2 without flag 0x80
        C->>C: game over screen
    end
    C->>M: wait 30 frames, pop
```

## The intermission screen

Between chapters the game shows an intermission picture. A script queues one with `setIntermis(n[, now])` (handler `scriptIntermisSet`), which stores `n` in `pendingMovie` at +0x172 of the game loop block, and shows it at once when `now` is not zero. Otherwise it is shown by `gameLoadMapStep` at the next place change. `intermissionScreenRun` in `src/main/game_movie.c` runs it.

1. It returns at once when the abort flag is set, when no number is queued or in a replay (boot mode 2). Otherwise it clears the queued number.
2. It resets the sound channels, turns sound slots 0 and 1 down and waits until the disc is idle.
3. It allocates 0x140000 bytes and reads `mnu\intm\NN.jpg`, where `NN` is the number in two digits, at offset 0x100000 of that buffer. When the file is missing, the screen is skipped.
4. It decodes the JPEG picture into the start of the buffer and loads a table of texts over the file area (`screenTextTableLoad`).
5. The picture fades in from black in 64 frames (fade from 0x80 down by 2) and holds for 6 frames.
6. It plays `sys\system08` on sound slot 1 and, every frame, prints entry 10 of the text table followed by entry 11.
7. CIRCLE plays sound effect 2 and opens the save screen with `saveScreenRun(4)`. When that returns nonzero, the screen ends. Otherwise the music starts again.
8. CROSS plays sound effect 8, starts the playlist `sys\system09` then `sys\system10` and prints entries 10 and 12 until CIRCLE or CROSS. CIRCLE then plays sound effect 2 and ends the screen, and CROSS plays sound effect 8 and goes back.
9. The soft reset combination sets the abort flag and ends the screen.

After the screen, when it was not aborted and the story progress word is 0xF0 (240), the disc change screen asks for disc 2. The texts of the intermission screen are entries 10 to 12 of `mnu\us\discchg.txd`, the text file of the disc change screen, which `screenTextTableLoad` reads with the language code of the game in place of `xx` (`gDiscChangeTxdPath`). Entry 10 is the style prefix. Entry 11 is "Save the game?" with "Yes" on the first button and "No" on the second. Entry 12 is "Proceeding without saving the game. Are you sure?" with the same two answers. CIRCLE therefore offers a save, and CROSS asks for a confirmation before the game goes on without one. [Cutscenes](cutscenes.md) lists the intermission screen with the other screens of the movie player.

## The disc change

Xenosaga Episode III comes on two DVDs. The game tells them apart by their archives. `xglCdDiskCheck` in `src/main/xgl_cd.c` identifies a disc once after it was inserted. The disc must be a PS2 DVD. Flag 1 is set when the file `x3.10` exists and is not larger than the archive header reserve, flag 2 when `x3.20` exists. A disc with neither flag is refused, and so is a disc whose `system.cnf` names an executable whose third letter is not `U` (as in `SLUS`). The function returns the flags, 0 when there is no disc, or a negative status for an open tray, a drive that is not ready or an unsupported disc. The disc change screen calls the status -2 a retry. Later calls only check that the tray has not been opened.

`discChangeScreenRun(mode)` in `src/main/game_movie.c` asks for a disc. The low four bits of `mode` are the disc wanted, 1 or 2, and any other value returns -1. With `mode` above 0x10 its work area is the fixed buffer at 0x00E00000, otherwise it is allocated.

1. When the wanted disc is already in the drive, the screen is skipped.
2. Otherwise it loads the texts of the screen, the file `mnu\diskchg.bin` (a table of sound files and a JPEG background, whose offsets are turned into addresses after loading) and decodes the background.
3. Every frame it draws the background, checks the drive and prints text 0 as a header and a status text below it. The status is text 1 until the drive has reported a retry once. From then on it is text 4 when the wanted disc is in or has just been removed, text 2 when another disc is in, and the drive status plus 3 for the other states of zero or below.
4. Each status text has a byte in `gDiscChangeSoundIndexTable` per disc. The low nibble names a sound of the table, played when the status changes. The high nibble names a second sound, played once after the first one has ended.
5. When the wanted disc has been seen twice in a row, the archive is reset and the screen ends.
6. The soft reset combination ends the screen with the abort flag set, except while text 4 is shown, and the function then returns 1.

The screen is called in two places. After the intermission screen at story progress 240, it asks for disc 2. And `synopsisShow`, which `Game` calls before the scene loop starts, does the same in boot modes 0 and 1: when the saved state in memory has a progress of 0 or more, it asks for disc 1 when the progress is below 0xF0 and for disc 2 otherwise, using the fixed work buffer. For a loaded game (boot mode 1) it then shows the synopsis of the story so far, which `sceneRecordUpdate` keeps on screen during loading until CIRCLE or CROSS (`GameSynopsisCrossfadeWait`). The synopsis is described on [Cutscenes](cutscenes.md).

```mermaid
flowchart TD
    A["discChangeScreenRun(mode)"] --> B{"disc 1 or 2?"}
    B -->|no| C["return -1"]
    B -->|yes| D{"wanted disc in?"}
    D -->|yes| E["skip"]
    D -->|no| F["load diskchg.bin,<br/>background, texts"]
    F --> G["draw, check drive,<br/>status text and sound"]
    G -->|"right disc twice"| H["reset archive, return 0"]
    G -->|"soft reset"| I["abort flag, return 1"]
    G --> G
```

## Ways into the game

The boot mode `gGameBootMode` (a 16-bit word at 0x0055095C, defined in `src/main/messageRuntime.c`) decides how `gameRuntimeFullReset` starts the scene loop. The title screen of `src/ov01/title.c` sets it (see [Title and boot](../game/title-and-boot.md)). The full reset first sets up the memory pool (`poolInit(0xE00000, 0x1200000)`), clears the game loop block, the save tables, the native owners and many other systems, and then picks the first step.

| Boot mode | Set by | First step | What it does |
| --- | --- | --- | --- |
| 0 | New game on the title | `gameStartDefaultMap` | Place 7000, entry -1, a party of roster entries 1, 8 and 7, the script tables of the sound effects cleared. |
| 1 | Load on the title | `gameStartSavedPlacement` | The place and position of the save, loop flag 0x800000, the save image restored, bitmap flag 199 copied to loop flag 0x08000000, the 7600 rule. |
| 2 | A replay from `src/main/dataMode.c` | `gameStartRequestedMap` | The start place of the replay, the save image restored, a party of roster entry 1, loop flags 0x01000000 and 0x02000000 from bits 0 and 1 of the replay option. |
| -1, -2 | Debug choices on the title | `gameEnterPadRepeatState` | The debug stage menu. |

The replay request lives in `gReplayRequest` (0x003E46A8). `memoryCodeStartReplay` in `src/main/dataMode.c` writes the option to word 0, the start place to word 1 and the end place to word 2, and sets the boot mode to 2. The screen that does this is the Memory Code of the Data mode, see [The Memory Code](../game/database-viewer.md#the-memory-code). During a replay the intermission screen is skipped, `getSysParam(4)` returns 1 so scripts can behave differently, and leaving the end place ends the replay. Bit 0 of the option sets loop flag 0x01000000, which makes the `act` lines of the place files use the replacement characters of `gResourceKeyReplacements` when their items are owned.

```mermaid
flowchart LR
    T["title screen"] -->|"0 new game"| N["gameStartDefaultMap<br/>place 7000"]
    T -->|"1 load"| L["gameStartSavedPlacement"]
    DB["decode screen"] -->|"2 replay"| R["gameStartRequestedMap"]
    T -->|"-1, -2 debug"| D["debug stage menu"]
    D -->|"CIRCLE on No."| S["gameStartSelectedMap"]
    N & L & R & S --> M["gameLoadMapStep"]
```

## Debug access

The debug stage menu is a step of its own, `debugStageMenuStep`, entered through `gameEnterPadRepeatState`, which sets the pad repeat and clears the frame. It prints on the debug font.

```
Compiled on Jul 12 2006 13:22:53
Map :NORMAL
No. :7000
MDL :SHION
MCLOAD
```

The menu has four rows, chosen with UP and DOWN.

| Row | Text | Keys | Effect |
| --- | --- | --- | --- |
| 0 | `Map :` | LEFT, RIGHT | The debug map mode NORMAL, TEST or CHECK, stored at +0x1C4 of the game loop block and passed to `stateBlockSetHead` when a place is set up. |
| 1 | `No. :` | LEFT, RIGHT ±1, L1, R1 ±100, CIRCLE | The place number, 0 to 9999 with wrap-around. CIRCLE starts the place when the number is not 0. |
| 2 | `MDL :` | LEFT, RIGHT | The leading character: SHION, JIN, MOMO, ZIGGY, KOSMOS, CHAOS, JR, MIYUKI, CANNAN, ALLEN, ASHER, ZEBULUN, DINAN, REUBEN or NO CHANGE. |
| 3 | `MCLOAD` | CIRCLE | Opens the save screen with `saveScreenRun(1)`. A loaded save is restored and its place number copied to row 1. |

The character list `gDebugMenuEntries` has 15 entries with the numbers 1 to 10 for SHION to ALLEN, 13 to 16 for ASHER to REUBEN, and -1 for NO CHANGE. `gameStartSelectedMap` puts the chosen character first in the roster, adds the numbers 1 to 10 and 13 to 16 that were not chosen, and selects roster 1 when the chosen number is 13 or more, roster 0 otherwise. SELECT with START leaves the menu through `gameResetRuntimeState`.

When a place started from the menu is left for good, the step stack returns to `gameEnterPadRepeatState`, so the menu comes back. When a place number has no resource file, the message `NO MAP [nnnn]` appears until START or CIRCLE is pressed, and the menu returns.

The word array `gDebugFlagWords` (0x003E48A0, four words) holds debug switches. The value 8 in the first word is tested by `mapUnitFollowGround` in `src/main/mapUnitHelpers.c`. Two native calls are debug tools as well, `DebSlot` and `Slot` of the `talk` module (see [Debug natives](#debug-natives)). In places of scene kind 3, `messageModeLabelDraw` prints the message mode label described in [The message mode](#the-message-mode).
