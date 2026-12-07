# The field

The field is the part of Xenosaga Episode III where the player walks through places, talks to people, examines objects, opens the main menu, meets enemies and changes place. In the code it is one long function call: the title screen hands control to `Game()` in `src/main/gameLoop.c`, and `Game()` runs the whole play session until the player quits to the title, the game is over or a soft reset is made. Every battle, every cutscene, every menu and every minigame of a session runs inside that call and returns to it.

`Game()` itself is small. It drives a stack of steps (the step stack of [Events](../scripting/events.md#the-step-stack)), and once per frame, while a place is active, it runs the frame of the field: the pause menu, the script threads, the map objects, the actors, the camera, the effects and the drawing. The steps load places one after the other, start battles and come back from them. Most of the per-frame work happens in the update functions of the map units, and one of them is the player: a display model of kind 1 with key 0, whose update function reads the pad, moves the leading character over the collision mesh, chooses targets, throws traps and plays the engine sound of an E.S.

This page follows that path from the top. It describes the session and its boot modes, the game loop block that all field code shares, the frame of the field, the pause menu, the player unit and its controller, and the two exits of a place: a battle and a place change. The loading of a place, its scripts and its events are described in depth on [Events](../scripting/events.md), the map units on [Map units](map-units.md) and the collision mesh on [Maps and collision](maps-and-collision.md).

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/main/gameLoop.c` | The play session `Game()`, the frame of the field (`gameLoopSceneUpdate`, `gameLoopSceneDisplay`), the pause menu (`gameLoopStartMenuUpdate`), the full reset of a session with its boot modes (`gameRuntimeFullReset`), the place change requests (`placeChangeRequest`, `placeChangeToPosition`), the battle request of scripts (`battleRequestSet`), the abort flag, the jump point preload, the enemy contact test, the warning effect, the sound work buffers of the field, the overlay switch of the minigame, an unused profile display and an unused debug pad handler |
| `include/main/gameLoop.h` | The game loop block `GameLoopBlock` (0x200 bytes at 0x003E46B0) and the names of its flag bits (`LOOP_FLAG_*`, `LOOP_SUBFLAG_*`) |
| `src/main/playerController.c` | The controller of the player unit: the update function `playerFrameUpdate`, movement from the pad, walking and running, turning, the idle motion, the choice of a target and the field action on it, the aim and throw of traps (item 56), the party leader latch, the head focus on nearby people, the engine sound and step thumps of an E.S., the creation of the save point units and a debug overlay of the position. The file has no header of its own |

Other files that this page leans on:

| File | What it gives the field |
| --- | --- |
| `src/main/gameScene.c` | The steps of a place: loading, the frame of play `gameMainPlayStep`, the battle chain, the shutdown chains and the debug stage menu ([Events](../scripting/events.md)) |
| `src/main/gameRoutineStack.c` | The step stack: `gameRoutineReplace`, `Push`, `Pop`, `Run` and `Reset` |
| `src/main/gameLoopRuntime.c` | The party cache, the scale objects and the sound banks of a place (`partyResourcesUpdate`, `gameLoopLoadStreams`) |
| `src/main/playerSpawner.c` | The creation and the reset of the player unit (`playerSlotCreate`, `playerRebuild`) |
| `src/main/stageState.c` | The reading of place files (`gameIdFileLoad`) and the jump points (`jumpPointNearest`, `jumpPointFind`) |
| `src/main/interactTargets.c` | The list of talk and examine targets ([Events](../scripting/events.md#the-interaction-target-list)) |
| `src/main/terminalObject.c` | The update of the save point and its three sibling objects ([Shop](shop.md#the-field-object)) |
| `src/main/sb_vm.c`, `src/main/battleResultScreen.c` | The battle runner that the field calls ([SB virtual machine](../scripting/sb-vm.md#a-battle-from-a-place)) |

## Overview

The field is built from four layers that call each other in a fixed order.

1. The boot loop of `src/main/control_entry.c` calls the title screen. When the player starts or loads a game, the title returns the entry word of `Game` with overlay 2, so the battle overlay `OV02` is in memory for the whole session ([Title and boot](title-and-boot.md#7-starting-a-session)).
2. `Game()` owns the session. It sets up the step stack and runs it once per frame, after `xglSleep()` has ended the previous frame.
3. The top step of the stack decides what the session does now: load a place, run the frame of play, run a battle, wait, or shut down. The steps live in `src/main/gameScene.c`.
4. While a place is active (loop flag `LOOP_FLAG_SCENE_ENABLED`), `Game()` also runs the frame of the field after the step: the pause test, the scene update and the scene display of `src/main/gameLoop.c`. The scene update calls the update function of every map unit, among them `playerFrameUpdate`.

The step and the frame are separate on purpose. A step such as the battle chain or a menu runs a loop of its own and does not return until it is done, so the frame of the field simply does not run in that time. A step that only waits for the disc returns at once, and the frame keeps running behind it, which is how a place can keep moving while the next place is read.

```mermaid
flowchart TD
    BOOT["gameBootAndScreenLoop<br/>control_entry.c"] --> TITLE["Title() in OV01"]
    TITLE -->|"TITLE_ENTRY(2, Game)"| GAME["Game()<br/>gameLoop.c"]
    GAME --> SLEEP["xglSleep()<br/>end of the previous frame"]
    SLEEP --> RUN["gameRoutineStackRun()<br/>top step of the stack"]
    RUN -->|"stack empty"| END["soundWaitAndInitSlots()<br/>return to the title"]
    RUN --> FE{"FRAME_ENABLED?"}
    FE -->|yes| SND["musicQueueUpdate<br/>soundCueUpdate"]
    SND --> SE{"SCENE_ENABLED?"}
    SE -->|yes| PAUSE["gameLoopStartMenuUpdate<br/>pause menu"]
    PAUSE --> UPD["gameLoopSceneUpdate<br/>scripts, units, actors, camera, effects"]
    UPD --> DISP["gameLoopSceneDisplay<br/>drawing"]
    DISP --> SLEEP
    SE -->|no| SLEEP
    FE -->|no| SLEEP
    UPD -.-> PLAYER["playerFrameUpdate<br/>playerController.c"]
```

## The play session

### `Game()`

`Game()` (0x001BAFB8) has no arguments and returns nothing. It runs these steps.

1. `xglSleep()` ends the current frame. This one call renders the frame, runs the disc control thread and updates the studios ([xgl](../libraries/xgl.md#the-frame-step)).
2. The loop flags of the game loop block are cleared and `gVsyncsPerFrame` is set to 2, so the field runs at 30 frames per second on a 60 Hz display.
3. `synopsisShow()` asks for the right disc and, for a loaded game, puts the synopsis picture on screen ([Title and boot](title-and-boot.md#the-synopsis)).
4. When `LOOP_FLAG_ABORT` (0x04000000) is set at this point, the player made a soft reset in the disc change screen, and `Game()` returns at once.
5. `gameRoutineStackReset()` empties the step stack and `gameRoutineReplace(gameRuntimeFullReset, 0)` installs the full reset as the first step.
6. The loop then runs as long as `gameRoutineStackRun()` returns a non-zero value, which it does while the stack holds a step. Each pass first calls `xglSleep()`, then the step. After the step, when `LOOP_FLAG_FRAME_ENABLED` (0x100000) is set, it updates the sound driver and the sound cues. When `LOOP_FLAG_SCENE_ENABLED` (0x100) is set too, it clears the profile entries of the model library (`pxyProfileClearEntries`), runs the pause menu, the scene update and the scene display.
7. When the last step pops itself, the loop ends. `soundWaitAndInitSlots()` stops the sound slots, waits until slots 0 and 1 report a status of 0 and takes the four sound work buffers back. Then `Game()` returns to the boot loop, which shows the title again.

The order inside a pass matters. The step runs first and can change the flags, so a step that turns the scene off (the battle chain clears flag 0x100) takes effect in the same pass. The pause menu runs before the scene update, so a START press freezes the scene in the same frame.

```mermaid
sequenceDiagram
    participant G as Game()
    participant X as xglSleep
    participant S as step stack
    participant A as sound
    participant F as field frame
    G->>X: end frame
    G->>G: loopFlags = 0, gVsyncsPerFrame = 2
    G->>G: synopsisShow()
    G->>S: Reset, Set(gameRuntimeFullReset)
    loop while a step exists
        G->>X: xglSleep()
        G->>S: gameRoutineStackRun()
        alt FRAME_ENABLED
            G->>A: musicQueueUpdate, soundCueUpdate
            alt SCENE_ENABLED
                G->>F: pause, scene update, scene display
            end
        end
    end
    G->>A: soundWaitAndInitSlots()
```

### The step stack

The steps are kept by the five functions of `src/main/gameRoutineStack.c`. Together they form a small stack of routines with a repeat flag. The stack holds up to 8 routines and 9 frames of 16 bytes, one frame per routine with an argument block. `gameRoutineReplace(routine, repeat)` replaces the top routine, `Push` adds a routine above it, `Pop` removes the top routine, `Reset` empties the stack, and `Run` calls the top routine. While the repeat flag of the top routine is set, `Run` calls the new top routine again in the same frame, so a chain of quick steps can run without waiting a frame between them. The details are on [Events](../scripting/events.md#the-step-stack) and [SB virtual machine](../scripting/sb-vm.md#the-routine-stack-of-the-main-loop).

The field uses the stack in three ways.

| Use | How | Example |
| --- | --- | --- |
| A chain | Each step installs the next one with `Set` | Loading a place: `gameLoadMapStep` to `gameMainPlayStep` |
| A detour | The frame of play pushes a step with `Push`, and the last step of the detour pops back | The battle chain, the party leader change |
| The end | A step pops the last routine | `gameResetRuntimeState` at the end of a replay or an abort |

### The full reset

`gameRuntimeFullReset()` (0x001BBF20) is the first step of every session. It sets up memory and clears every system that the field uses, then picks the first place by the boot mode.

1. `poolInit(0xE00000, 0x1200000)` makes the memory pool of the session: 0x1200000 bytes (18 MiB) from 0x00E00000 ([Memory](../architecture/memory.md)).
2. The disc read queue and the load tables are cleared (`xglCdReadQueueClear`, `xcLoadTablesReset`).
3. `memoryBanksReserve(1)` checks the memory banks of the place data ([Maps and collision](maps-and-collision.md)).
4. `soundWorkSourcesInit()` gives the streamed voices their work buffers (see [Sound work buffers](#sound-work-buffers)).
5. `residentFileRequest()` loads the resident item model pack `mdl\pac\items.chp` (key 0x020B0001) into the bank block 0xCF801000 with `poolBlockLoadKey`. The spawners of traps and field objects take their models from parts of this pack ([Memory: The banks](../architecture/memory.md#the-banks)).
6. The game loop block is cleared (0x200 bytes). The three colour bytes and `musicKey` are set to 0 and `unk_017` to 0x80.
7. The save tables (`clearSaveTables`), the unit table (`mapUnitTableClear`), the state block, the native owners of the script VM, the IOP sound blocks (`gameLoopResetRpcState`), the sound state, a subsystem block and the pad defaults are reset.
8. Song 0 is selected, the depth buffer and the render lock are cleared, the packet send mode is set to 0, the vibration is stopped and the effect system is reset.
9. `partyCostumesReset()` copies a record of the game over module. Then two functions of the battle overlay run at their fixed addresses: `func_A859A0` is `battleInit` of `src/ov02/scene_load.c`, which resets the battle tables, loads the battle data sections and the unit entries, and `func_A9FF28` is `battleSendCommandAndWait` of `src/ov02/battle_state.c`, which loads a file through the XC loader and waits for the disc. The session therefore prepares the battle data once, at its start.
10. `menuAtlasLoadForStoryProgress(1)` and `systemMessageTableEnable()` reset the font command queue and a set of buffer pointers.
11. `displayFlags` is cleared, `LOOP_FLAG_FRAME_ENABLED` is set and `subFlags` gets the bits 0x10010000. `poolBlockWalkReport()` prints the pool on the debug output.
12. The boot mode chooses the next step.

### Boot modes

The boot mode is the 16-bit word `gGameBootMode` (0x0055095C). The title screen in `src/ov01/title.c` and the replay screen of `src/main/dataMode.c` set it before `Game()` runs.

| Mode | Set by | First step | Start |
| --- | --- | --- | --- |
| 0 (and any value not listed) | New Game on the title, after the save screen `saveScreenRun(2)` | `gameStartDefaultMap` | Place 7000, entry -1, party of roster entries 1, 8 and 7 |
| 1 | Load Game on the title, after the save screen `saveScreenRun(1)` | `gameStartSavedPlacement` | The place and the position of the save, with loop flag 0x800000. A save in place 7600 restarts in place 1440 at (8.2, 1.2, 4.31) with the story progress 0x16E |
| 2 | The replay of the decode screen | `gameStartRequestedMap` | The start place of the replay. Leaving its end place ends the session |
| -1, -2 | Debug arms of the title | `clearRenderThenSlotSet`, then `gameEnterPadRepeatState` | The debug stage menu |

Roster entry 1 is Shion and roster entries 7 and 8 are Jr. and Miyuki (see [Party and growth](party-and-growth.md#the-cast-and-its-ids)). All four first steps continue in `gameLoadMapStep`, the start of the chain that loads a place. The details of each mode are on [Events](../scripting/events.md#ways-into-the-game) and [Title and boot](title-and-boot.md#7-starting-a-session).

The debug stage menu prints "Compiled on Jul 12 2006 13:22:53" and lets a developer pick a place number, a map mode (NORMAL, TEST or CHECK) and a leading character from 15 entries: SHION 1, JIN 2, MOMO 3, ZIGGY 4, KOSMOS 5, CHAOS 6, JR 7, MIYUKI 8, CANNAN 9, ALLEN 10, ASHER 13, ZEBULUN 14, DINAN 15, REUBEN 16 and NO CHANGE. It is described on [Events](../scripting/events.md#debug-access).

```mermaid
flowchart LR
    R["gameRuntimeFullReset"] --> M{"gGameBootMode"}
    M -->|"0"| N["gameStartDefaultMap<br/>place 7000"]
    M -->|"1"| L["gameStartSavedPlacement<br/>saved place and position"]
    M -->|"2"| Q["gameStartRequestedMap<br/>replay"]
    M -->|"-1, -2"| D["debug stage menu"]
    N --> LM["gameLoadMapStep"]
    L --> LM
    Q --> LM
    D -->|"place chosen"| LM
```

## The game loop block

All field code shares one block of 0x200 bytes at 0x003E46B0, `gGameLoopRuntimeStorage`. The header `include/main/gameLoop.h` describes it as `GameLoopBlock` and gives the macro `GAME_LOOP_BLOCK` for it. Many files read it under other names and through their own partial views (`gGameLoopRuntime`, `gGameLoopRuntimeView`, `gGameLoopPlacement`, `gBcfState`, `gGameLoopView`), so the same field can appear under several names in the source. The block is cleared by the full reset at the start of each session and partly cleared again for each place by `gameInitSceneSubsystems`.

Three globals that `src/main/playerController.c` defines in its own data are in fact parts of this block: `gTrapCount` (0x003E4820) is the halfword at +0x170, `gPendingIntermission` (0x003E4822) starts at +0x172 (`pendingMovie`) and `gFirstStreamName` (0x003E4848) starts at +0x198 (`firstStreamName`). All three are labels inside the block.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x000 | `int` | `loopFlags` | The main flag word (see [Loop flags](#loop-flags)) |
| +0x004 | `int` | `subFlags` | The second flag word (see [The second flag word](#the-second-flag-word)) |
| +0x008 | `u16` | `placeNumber` | The current place number |
| +0x00A | `u16` | `entryMarker` | The entry of the current place: the number of the map marker where the player appears, or 0xFFFF for a stored position |
| +0x00C | `s16` | `previousPlaceNumber` | The place that was left last |
| +0x00E | `s16` | `previousEntryMarker` | Its entry. The four halfwords from +0x008 are also read as one 64-bit word (`placeWord`) by `gameStartPlaceMusic` |
| +0x010 | `s16` | `nextPlaceNumber` | The next place stored by the native `setNextMap`. The pause menu skip and `jumpToNext` go there |
| +0x012 | `s16` | `nextEntryMarker` | Its entry |
| +0x014 | `u8` × 3 | `colorRed`, `colorGreen`, `colorBlue` | A colour sent to the renderer when a place starts (`gameSendSceneColor`), then cleared. The native `setFadeColor` writes it (`scriptFadeColorSet` in `src/main/slotObjectNatives.c`) |
| +0x017 | `u8` | `unk_017` | Set to 0x80 by the full reset. No code reads it. It follows the three colour bytes, and 0x80 is the neutral value of a GS colour channel, so it is an unused fourth byte of that colour |
| +0x018 | `float` × 4 | `entryPosition` | A stored player position and yaw, used instead of a marker when loop flag 0x800000 is set |
| +0x028 | `XglCamera *` | `camera` | The active studio camera, taken every frame |
| +0x030 | `Vector4` | `viewDirection` | The unit direction in which the camera looks, computed every frame |
| +0x040 | `Matrix4` | `viewMatrix` | A copy of the view matrix of the camera |
| +0x080 | `Matrix4` | `rotationMatrix` | A rotation about Y by the yaw of the camera |
| +0x0C0 | `Matrix4` | `inverseViewMatrix` | The inverse of the view matrix, which maps camera space back to the world |
| +0x100 | `int *` | `scaleObject` | The player unit. Its flag 0x100 (E.S.) decides the scale of the place |
| +0x104 | `s16` | `rosterCount` | The number of party entries in the cache |
| +0x106 | `s16` × 3 | `rosterIds` | The cached ids of the party on foot |
| +0x10C | `s16` | `cursorEntryId` | The id of the leading character, the one under the party cursor |
| +0x10E | `s16` | `rosterSlot` | The index of the leader in `rosterIds`. It also selects the model payload of the player |
| +0x110 | `u16` | `queueCount` | The number of words in `queue` |
| +0x114 | `int` × 4 | `queue` | A queue of four words rebuilt for each place and copied into a battle request |
| +0x124 | `int` | `effectHandle` | The handle of the warning effect (see [The warning effect](#the-warning-effect)) |
| +0x128 | `int` | `activeHandle` | A second map key set by the native `setBattleMap` |
| +0x12C | `int` | `pendingHandle` | A second script image to load when the place starts |
| +0x15C | `s16` | `effectMode` | The mode of a battle requested by a script (0 to 3) |
| +0x160 | `int` × 3 | `param160`, `param164`, `param168` | The numbers of the requested battle |
| +0x16C | `float` | `scale16C` | The scale of the place: 5.0 when the leader is an E.S., 1.0 otherwise |
| +0x170 | `s16` | `unk_170` (`gTrapCount`) | The number of traps on the map: `trapCreate` in `src/main/trap.c` adds one and the last stage of a trap removes one. While a trap exists, the player cannot aim and throw another one. The trap light display receives the test of this word for zero |
| +0x172 | `s16` | `pendingMovie` | The intermission picture to show at the next place change (native `setIntermis`) |
| +0x174 | `int` × 5 | `scriptParamSlots` | Five words of the native `setColorFilter`, passed to a fixed slot before drawing |
| +0x188 | `int` | `firstStreamAddress` | IOP address of the copy of the map sound bank list |
| +0x18C | `int` | `streamAddress` | IOP address of the copy of the footstep bank |
| +0x190 | `int` | `firstStreamSize` | Size of the map sound bank list |
| +0x194 | `int` | `streamSize` | Size of the footstep bank |
| +0x198 | `char` × 8 | `firstStreamName` | Name of the loaded map sound bank list |
| +0x1A0 | `char` × 8 | `secondStreamName` | Name of the loaded footstep bank |
| +0x1B0 | `int` | `musicKey` | The music of the place, passed to `musicQueuePlay` |
| +0x1B4 | `int` | `lastCommandId` | The last command id sent by `resourceKeyReplace` |
| +0x1B8 | `int` | `frameCountdown` | Frames before the pause menu accepts START. Set to 15 for each place |
| +0x1BC | `int` | `stepCount` | Frames since the pause menu opened |
| +0x1C0 | `int` | `waitFrames` | A frame wait of the frame of play (15 for a new place, 5 after the main menu, 30 after a battle) |
| +0x1C4 | `int` | `unk_1C4` | The map mode of the debug stage menu, passed to `stateBlockSetHead` |
| +0x1C8 | `float` × 8 | `actorMs` ... `pxyFlushMs` | The milliseconds of the parts of the frame (see [The profile](#the-profile)) |
| +0x1E8 | `float` | `shadowPlaneTop` | Upper limit passed to `XenoActorSetShadowPlanes`: 2.0 on foot, 10.0 in an E.S. |
| +0x1EC | `float` | `shadowPlaneBottom` | Lower limit: -2.0 on foot, -10.0 in an E.S. |
| +0x1F0 | `int` | `displayFlags` | Bit 1 turns on the GIF timing display of the frame |

The ranges +0x02C, +0x112, +0x130 to +0x15B, +0x15E and +0x1A8 to +0x1AF are not named in the header. Some of them are read through the private views of other files.

### Loop flags

`loopFlags` is the most used word of the field. The header names fifteen of its bits. The others are used by number. The table lists every bit that the code of this page or of the steps of `src/main/gameScene.c` tests.

| Bit | Name in the header | Set by | Meaning |
| --- | --- | --- | --- |
| 0x1 | | `gameSetupSceneMemory` | Set while a place is being set up. Scene kinds 0 and 1 clear it at once. While it is set, the frame of play stops after its abort and battle tests, so there is no main menu, no leader change, no exit and no enemy contact |
| 0x2 | | `gameSetupSceneMemory` | The place has no map. Cleared when the place has a map key |
| 0x4 | `LOOP_FLAG_WARNING_EFFECT` | `warningEffectUpdate` | The warning effect is on |
| 0x8 | | the party leader change | A change of the leader is running |
| 0x10 | `LOOP_FLAG_RUN_SCRIPTS` | `gameStartSbImage` | The place script runs. The scene update calls `sbRunThreads` |
| 0x20 | | scene kind 1, native `setSysParam(0, 1)` | The trap lights are drawn and the player may throw traps. The native also sets flag 0x100000 of the player unit |
| 0x40 | `LOOP_FLAG_SLOT_SETUP` | | A fixed slot is set up from `scriptParamSlots` before drawing |
| 0x80 | `LOOP_FLAG_BATTLE_NO_GAME_OVER` | `battleRequestSet` | The requested battle cannot end the game: a defeat does not show the game over screen |
| 0x100 | `LOOP_FLAG_SCENE_ENABLED` | `gameSendSceneColor` | The frame of the field runs: pause, scene update and display |
| 0x200 | `LOOP_FLAG_SLOT_CHANGE_PENDING` | `placeChangeRequest` | A place change is under way. Further requests are ignored |
| 0x800 | | native `talkStart` | A talk with a field character runs. The player does not read the pad, faces the partner and cannot open the main menu |
| 0x1000 | `LOOP_FLAG_STREAM_LOADED` | `gameLoopLoadStreams` | The map sound bank list of the place is already in IOP memory |
| 0x2000 | `LOOP_FLAG_DROP_TEX_MAPS` | native `setMapAlphaInvert` | `pxySetTranslucentFirstAll` is called before drawing |
| 0x4000 | `LOOP_FLAG_START_MENU_OPEN` | the pause menu | The pause menu is open. The scene update stops |
| 0x8000 | `LOOP_FLAG_STEP_FRAME` | not found | Lets one scene update run while the pause menu is open. Cleared every frame |
| 0x10000 | | `battleRequestSet` | A script requested a battle |
| 0x20000 | `LOOP_FLAG_BATTLE_GROUP` | `battleRequestSet` | The requested battle has a mode from 1 to 3 and names its own enemies |
| 0x40000, 0x80000 | | native `setSysParam(1)`, `setSysParam(2)` | Two conditions copied into the flags of a battle request |
| 0x100000 | `LOOP_FLAG_FRAME_ENABLED` | `gameRuntimeFullReset` | The sound driver and the cue list are updated every frame |
| 0x200000 | `LOOP_FLAG_SCENE_RETURN` | `sceneEnterWithReturn` | A temporary place runs and the way back is stored |
| 0x400000 | | native `mapPreload` | A script chose the next place to preload. The jump point preload is off |
| 0x800000 | | `placeChangeToPosition`, a loaded game | The player appears at `entryPosition` instead of a marker |
| 0x01000000 | `LOOP_FLAG_RANDOM_ROLL` | a replay | The `act` lines of place files may use replacement characters |
| 0x04000000 | `LOOP_FLAG_ABORT` | `gameAbortRequest` | Abort: a soft reset or the native `abort`. The place shuts down and the session ends |
| 0x08000000 | | a loaded game | A copy of save bitmap flag 199 |
| 0x10000000 | | `gameSceneEndEnvironment` | The place that is being left is in the 6000 range. Its picture stays on screen |
| 0x20000000 | | | The music fades out between two places |
| 0x40000000 | | `gamePartySwitchStart` | Set around the frame update of a party leader change |
| 0x80000000 | | the frame of play, `gameSceneEndEnvironment` | Busy: a battle or a place change has started. The pause menu cannot open |

```mermaid
stateDiagram-v2
    [*] --> Reset: gameRuntimeFullReset<br/>FRAME_ENABLED
    Reset --> Loading: gameLoadMapStep
    Loading --> Setup: gameSetupSceneMemory<br/>flags 1 and 2
    Setup --> Playing: gameSendSceneColor<br/>SCENE_ENABLED
    Playing --> Paused: START<br/>START_MENU_OPEN
    Paused --> Playing: START after 16 frames
    Playing --> Battle: 0x10000 or contact<br/>busy 0x80000000
    Battle --> Playing: gameStartWaitFrames
    Playing --> Leaving: placeChangeRequest<br/>SLOT_CHANGE_PENDING, busy
    Leaving --> Loading: gameResetFlagsAndAdvance
    Playing --> Abort: BIT26
    Paused --> Abort: soft reset
    Abort --> [*]: gameResetRuntimeState
```

### The second flag word

`subFlags` at +0x004 is used much less. The header names two bits, and five more are tested by number. The bits 0x10000 to 0x10000000 are the thirteen loop flags of page 0 of the debug menu, whose names come from `gDebugLoopFlagNames` in `src/main/debugMenus.c` ([Debug tools](debug-tools.md#3-the-debug-menu)).

| Bit | Name in the header | Meaning |
| --- | --- | --- |
| 0x2 | | Toggled by the unused debug pad handler. While it is set, `cycleStepIdle` runs every frame |
| 0x10 | | Set by `playerExitTriangleCheck` when the player stands on an exit whose jump point does not exist |
| 0x10000 | | The debug flag DISPUID. With it `RgDispModelDrawDebugLabels` prints the key of each map unit over the unit ([Map units: Debug labels](map-units.md#debug-labels)). The full reset sets it (part of 0x10010000), but the label function has no caller, so nothing is shown |
| 0x80000 | `LOOP_SUBFLAG_SHOW_PROFILE` | `gameLoopDrawProfile` prints the timings |
| 0x04000000 | `LOOP_SUBFLAG_ROLL_BYPASS` | `resourceKeyReplace` takes the table value without a random roll |
| 0x08000000 | | The debug flag HAKASE. `nameMapLookup` then gives every person the motion set `C3_hakase` ([Events: The game loop block](../scripting/events.md#the-game-loop-block)) |
| 0x10000000 | | The debug flag PKTOVER. Its only reader is page 0 of the debug menu, which passes it to `xglPacketSetSendMode`. The full reset sets it but also sets the send mode to 0, so the bit has an effect only while that page runs |

The low half of the word is cleared by `gameResetFlagsAndAdvance` every time a place is left.

## The frame of the field

Each frame of a place runs in three parts after the step of the stack: the pause menu, the scene update and the scene display. The step of the stack during play is `gameMainPlayStep`, which only looks for the exits of the place (see [The frame of play](#the-frame-of-play)). The world itself moves in the scene update.

### The scene update

`gameLoopSceneUpdate()` (0x001BB0B8) moves everything in the place by one frame.

1. `VibrationEngine()` advances the pad vibration ([xgl](../libraries/xgl.md#vibration)). It runs even while the game is paused, so a vibration that was started ends on time.
2. When the pause menu is open (`LOOP_FLAG_START_MENU_OPEN`) and `LOOP_FLAG_STEP_FRAME` is clear, the function returns here. The whole place stands still.
3. The active camera of the current studio is stored in `camera`. From its yaw and pitch the function builds the point one unit in front of the camera: the camera position plus (-sin yaw · cos pitch, sin pitch, -cos yaw · cos pitch). `MMathCalcDirVector` turns the step from the camera to that point into the unit vector `viewDirection`. The talk target test uses it to check that a target is in view.
4. The view matrix of the camera is copied to `viewMatrix`, a rotation about Y by the yaw of the camera is built in `rotationMatrix`, and the inverse of the view matrix is stored in `inverseViewMatrix`.
5. The header scan of the model library is turned on. When bit 1 of `displayFlags` is set, the GIF timing display is turned on (`gifStateSetTimings(1, 0x80, 1)`), otherwise it is reset.
6. `RgDispModelLatchPrevious()` keeps the previous state of every map unit, so that the units can see what changed in this frame.
7. When `LOOP_FLAG_RUN_SCRIPTS` is set, `sbRunThreads()` runs every thread of the place script ([SB virtual machine](../scripting/sb-vm.md#once-per-frame)).
8. `elevatorStepAll()` moves the elevators of the map and the units that stand on them ([Maps and collision](maps-and-collision.md#map-flags-elevators-and-moving-floors)).
9. `slotRunCallbacks()` runs the callbacks of the field characters and enemies, timed as "AI" ([Field enemies](field-enemies.md#the-frame)).
10. `mapUnitUpdateAll()` runs the update function of every map unit, timed as "Obj". The player's `playerFrameUpdate` runs here ([Map units](map-units.md)).
11. `XenoActorDoit()` advances the motion of every actor, timed as "ActorDoit" ([Actors](../libraries/actors.md#the-update-each-frame)).
12. `cameraUpdateFrame()` moves the camera, timed as "Camera" ([Cameras](cameras.md#the-field-frame)).
13. `interactTargetFrameDriver()` rebuilds the list of talk and examine targets and keeps the chosen one ([Events](../scripting/events.md#the-interaction-target-list)).
14. `mapUnitEffectsPass()` updates the effects that are bound to map units.
15. `sefFrameUpdate()` advances the visual effects, timed as "Effect" ([sef](../libraries/sef.md)).
16. The time of the last model flush (`pxyProfileGetMsUnchecked("pxyFlush")`) is stored in `pxyFlushMs`.

The order puts the scripts first, so that what a script orders in a frame (a move, a motion, a camera change) is seen by the units, the actors and the camera in the same frame. The units run before the actors, because the units choose motions and the actors play them. The camera runs after the actors, so it follows the player at its new position. The target list is rebuilt after the camera, because the view test needs the camera of this frame.

```mermaid
flowchart TD
    V["VibrationEngine"] --> P{"pause open and<br/>no STEP_FRAME?"}
    P -->|yes| STOP["return"]
    P -->|no| CAM["camera, view direction,<br/>view, rotation, inverse"]
    CAM --> LATCH["RgDispModelLatchPrevious"]
    LATCH --> SCR{"RUN_SCRIPTS?"}
    SCR -->|yes| SB["sbRunThreads"]
    SCR -->|no| MF
    SB --> MF["elevatorStepAll<br/>elevators"]
    MF --> AI["slotRunCallbacks<br/>AI"]
    AI --> OBJ["mapUnitUpdateAll<br/>Obj: unit updates"]
    OBJ --> ACT["XenoActorDoit<br/>ActorDoit"]
    ACT --> CM["cameraUpdateFrame<br/>Camera"]
    CM --> TGT["interactTargetFrameDriver<br/>targets"]
    TGT --> UE["mapUnitEffectsPass"]
    UE --> EF["sefFrameUpdate<br/>Effect"]
```

### The scene display

`gameLoopSceneDisplay()` (0x001BB348) prepares the drawing of the frame. The packets are built here and sent by `xglSleep()` at the start of the next pass.

1. When `LOOP_FLAG_SLOT_SETUP` is set, `slotSetupMode0(0xA0, 0x22, scriptParamSlots)` sets up slot 0xA0 in mode 0x22 with the five words that the native `setColorFilter` stored. The same slot numbers from 0xA0 are used by the event player of `src/main/XenoActorEvent.c`. Given the native that fills the words, the slot most likely draws the colour filter of the place ([Screen effects](../libraries/screen-effects.md)).
2. When `LOOP_FLAG_DROP_TEX_MAPS` is set, `pxySetTranslucentFirstAll()` is called ([pxy](../libraries/pxy.md)).
3. `XenoActorSetShadowPlanes(shadowPlaneTop, shadowPlaneBottom)` gives the shadow code its two height limits: 2 and -2 on foot, 10 and -10 in an E.S.
4. The header scan is turned on, the sync mode of the model library is set to 2, the colour scale of the models is taken from `vector850` of the state block (the map colour of the native `setMapColor`) and `pxyEnableFlag8()` is called.
5. `messageSystemStep()` steps the message system, and `cameraActorFalloffUpdate()` in `src/main/cameraModule.c` stores a falloff value in every actor of display class 0x8006 with draw flag 0x20000, computed from its distance to the camera. The player actor only gives the reference distance (see [The cameras](cameras.md)). Both are timed together as "Talk".
6. `XenoActorDisp()` draws every actor, timed as "ActorDisp".

### The profile

Seven parts of the frame are timed with the profile of the model library (`pxyProfileBegin` and `pxyProfileEndMs`), and the milliseconds are kept in the game loop block. The labels are strings reached through seven pointers, `gProfileAiLabel` to `gProfileObjLabel` (0x0055096C to 0x0055098C). Five of them point into `gFootstepNameFormatTable`, a table that starts with the format `"fs_%s_%s"` of the footstep banks and continues with "Camera", "ActorDoit", "ActorDisp", "Effect" and "Talk" (for example `gProfileCameraLabel` is the table plus 0x10). "AI" and "Obj" are separate strings.

| Offset | Field | Label | What is timed |
| --- | --- | --- | --- |
| +0x1C8 | `actorMs` | ActorDoit | `XenoActorDoit` |
| +0x1CC | `actorDispMs` | ActorDisp | `XenoActorDisp` |
| +0x1D0 | `aiMs` | AI | `slotRunCallbacks` |
| +0x1D4 | `effectMs` | Effect | `sefFrameUpdate` |
| +0x1D8 | `cameraMs` | Camera | `cameraUpdateFrame` |
| +0x1DC | `talkMs` | Talk | `messageSystemStep` and `cameraActorFalloffUpdate` |
| +0x1E0 | `objMs` | Obj | `mapUnitUpdateAll` |
| +0x1E4 | `pxyFlushMs` | pxyFlush | the last flush of the model library |

`gameLoopDrawProfile()` (0x001BB418) prints these values with the debug font when `LOOP_SUBFLAG_SHOW_PROFILE` is set. It prints seven lines at x 8 and y 0x1E to 0x5A, 10 pixels apart, each with the format `"%4.1f"`: actor, disp (the actor drawing plus the flush), camera, AI, effect, talk and obj. No function of the source calls `gameLoopDrawProfile`, and the profile bit is not part of the bits that the full reset sets. The debug print gate that the debug font obeys is described on [Debug tools](debug-tools.md#1-the-debug-print-gate).

### The unused debug pad handler

`gameLoopDebugPadUpdate()` (0x001BB7F0) is another function without a caller. It reads pad 0 and reacts to four button pairs.

| Held | Pressed | Action |
| --- | --- | --- |
| SELECT | L2 | `poolBlockWalkReport()` prints the blocks of the memory pool |
| L1 | R3 | Toggles bit 0x2 of `subFlags` |
| L2 | L3 | `debugMenuLoop()` opens the debug menu |
| L2 | R3 | `battleAlwaysEnabled()` of `src/ov02/battle_noop_callbacks.c`, called at its fixed address 0x00A83D00, since the battle overlay is loaded during a session. It only returns 1. The combination does nothing |

While bit 0x2 of `subFlags` is set, the function calls `cycleStepIdle()` every frame. The debug menu and the other debug entry points are described on [Debug tools](debug-tools.md#the-pad-combinations).

## The frame of play

`gameMainPlayStep` in `src/main/gameScene.c` is the top step of the stack while the player walks around. It runs once per frame before the pause and the scene update, and it decides when the place is left. The step is described in full on [Events](../scripting/events.md#the-frame-of-play). This section shows the parts that belong to the field and the functions of `src/main/gameLoop.c` that it calls.

1. When START is pressed with L1, R1 and SELECT held (`padStartAndSoftResetHeld`), the abort flag is set with `gameAbortRequest`.
2. The random generator is advanced once (`MMathRandomNext`), so random numbers depend on the number of frames played.
3. When loop flag 0x20 is set and the player has control (flag 0x400000 of the player unit), `njPlaneSetRange(itemCountGet(0, 0x38), unk_170 == 0)` sets up a plane hook of the 2D layer, and `njPlaneSetHook` turns it on. Otherwise the hook is turned off. The hook draws the count of item 56 (0x38), the traps, as lights, and its second argument tells whether a trap is out (see [Traps](#traps)).
4. `warningEffectUpdate()` starts or stops the warning effect.
5. When the abort flag is set, `gameAbortSceneShutdown` replaces the step.
6. When loop flag 0x10000 is set, a script asked for a battle: the busy flag 0x80000000 is set and `gameRequestScriptedBattle` is pushed.
7. When loop flag 1 is set or there is no player, the step ends here.
8. When neither 0x4000 (pause) nor 0x800 (talk) is set, the player has control and the field at +0x158 of the player unit is 0, TRIANGLE opens the main menu (`mainMenuRun`, [Main menu](main-menu.md#opening-the-menu)). The argument tells the menu whether the leader is an E.S. (bit 0x100 of the player flags). After the menu, `waitFrames` is set to 5 and three movement edge bits of the player are cleared. Then `waitFrames` counts down. When it is 0 and the player has the leader change latch (flag 0x10000000, see [The leader change](#the-leader-change)), the party cursor moves on.
9. `jumpPointPreload()` preloads the place behind the nearest exit (see [Jump points](#jump-points)).
10. `playerExitTriangleCheck()` leaves the place when the player stands on an exit.
11. `playerEnemyContact()` reports a contact with an enemy. The busy flag is set and `gameRequestContactBattle` is pushed.

```mermaid
flowchart TD
    A["gameMainPlayStep"] --> SR{"soft reset keys?"}
    SR -->|yes| AB["gameAbortRequest"]
    SR --> RN["MMathRandomNext"]
    AB --> RN
    RN --> PH["plane hook: item 56 lights"]
    PH --> WE["warningEffectUpdate"]
    WE --> F1{"abort flag?"}
    F1 -->|yes| SH["gameAbortSceneShutdown"]
    F1 -->|no| F2{"loop flag 0x10000?"}
    F2 -->|yes| BT["push gameRequestScriptedBattle"]
    F2 -->|no| F3{"flag 1 or no player?"}
    F3 -->|yes| END["return"]
    F3 -->|no| MN{"TRIANGLE with control?"}
    MN -->|yes| MM["mainMenuRun"]
    MN --> LC{"leader latch and<br/>waitFrames = 0?"}
    MM --> LC
    LC -->|"cursor moved"| PS["push gamePartySwitchStart"]
    LC --> JP["jumpPointPreload<br/>preload exit"]
    JP --> EX["playerExitTriangleCheck<br/>leave by an exit"]
    EX --> CT{"playerEnemyContact?"}
    CT -->|yes| FB["push gameRequestContactBattle"]
```

## The pause menu

`gameLoopStartMenuUpdate()` (0x001BB5B0) runs every frame while the scene is enabled, before the scene update. It implements the pause of the field. The pause screen itself is a single centred line of text, drawn by a final packet callback of the renderer (see [The pause screen](#the-pause-screen)). All other work of the pause is done by stopping the scene update and the sound.

1. `LOOP_FLAG_STEP_FRAME` is cleared.
2. While `frameCountdown` is above 0, it is decremented and the function returns. Each new place sets it to 15, so the pause cannot open in the first 15 frames.
3. When START is pressed, the busy flag 0x80000000 is clear and SELECT is not held, START toggles the pause.
   - When the pause is closed, it opens: `LOOP_FLAG_START_MENU_OPEN` is set, `stepCount` becomes 0, the text callback is chosen with `xglFontSelectFinalCallback(nextPlaceNumber > 0)`, `slotSetAllPaused(1)` sets bit 4 of the control flags of the 32 pool records and the 5 fixed slots of the 2D layer, `xglClockSampleDayTime` samples the clock, `musicQueuePause` and `soundDriverSetOutputMode(1)` pause the sound driver, `soundSlotSetLevelIfStill(1, 1)` lowers sound slot 1, and sound effect 0x1A plays.
   - When the pause is open and has been open for at least 16 frames, it closes: the flag is cleared, `gameClearRuntimeFlag` clears a word of the runtime flag table, the slots are released from their pause bit, `xglClockShiftStartTime` moves the start time of the play clock forward by the time spent in the pause, `musicQueueResume(16)` and `soundDriverSetOutputMode(0)` resume the sound, sound slot 1 returns to its level, and sound effect 0x1A plays again. A START within the first 16 frames is ignored.
4. When START is not pressed and the pause is open, `stepCount` is incremented.
5. When the soft reset combination is pressed during the pause, the pause closes like above, the fixed slots are released, the music stops with `musicQueueFadeStop(0)` and the abort flag is set. The frame of play then shuts the place down.
6. When TRIANGLE is pressed during the pause and a next place is stored (`nextPlaceNumber` above 0), the place is skipped: the pause closes, `LOOP_FLAG_RUN_SCRIPTS` is cleared so the place script stops, slot 1 of the 2D layer is released, the clock is shifted, `musicQueueResume(32)` and `soundDriverSetOutputMode(0)` are sent, sound effect 2 plays and `placeChangeRequest(nextPlaceNumber, nextEntryMarker)` starts the change to the stored place.

A script makes its scene skippable by storing the place that follows with the native `setNextMap`. This is the event skip of the game: the pause screen shows a different text when a skip is possible, and TRIANGLE takes it ([Events](../scripting/events.md#the-skip-from-the-pause-menu)).

The play time of the save is kept as a start time in the save header. Because `xglClockShiftStartTime` adds the length of the pause to that start time, a pause does not count as play time. The same function is called when a place has finished loading, after the screens of `src/main/game_movie.c` and in the event viewer of `src/main/EventViewer.c`.

```mermaid
stateDiagram-v2
    [*] --> Closed
    Closed --> Closed: frameCountdown > 0
    Closed --> Open: START, not busy, no SELECT<br/>sound paused, effect 0x1A
    Open --> Open: stepCount++
    Open --> Closed: START and stepCount >= 16<br/>clock shifted, effect 0x1A
    Open --> Abort: L1+R1+SELECT, START<br/>BIT26
    Open --> Skip: TRIANGLE, nextPlaceNumber > 0<br/>effect 2
    Skip --> [*]: placeChangeRequest
    Abort --> [*]: gameAbortSceneShutdown
```

### The pause screen

`xglFontSelectFinalCallback(mode)` in `src/main/databaseNatives.c` stores one of two drawing functions in slot 19 of the final packet callbacks of the render state block. With mode 1 (a next place is stored) it is `njPlaneDrawMessageZTest`, which draws message 344. Otherwise it is `njPlaneDrawMessage343`, which draws message 343. Both functions of `src/main/njPlane.c` draw a sprite with a GS alpha setting of 0x40, which darkens the picture behind it, and print their message centred at (256, 224). Both messages come from `mnu\us\menutext.txd` ([Text and fonts](../formats/text-and-fonts.md#menutexttxd)). Message 343 is only `PAUSE`. Message 344 is `PAUSE` after two empty lines, followed by the lines `<△> button: skip and proceed` and `START button: cancel pause`. The font module has no rule for the angle brackets, so they are drawn around the triangle. The string drawing is described on [nj](../libraries/nj.md).

### The soft reset

The soft reset is START pressed while L1, R1 and SELECT are held (`PAD_SOFT_RESET_HELD` in `include/main/xgl_pad.h` is the held part). `padStartAndSoftResetHeld()` (0x001BBB80) returns 1 for it. The frame of play tests it every frame and the pause menu tests it while open. Both set `LOOP_FLAG_ABORT` through `gameAbortRequest()` (0x001BBEA8). The script native `abort` calls the same function.

With the flag set, the frame of play replaces itself with `gameAbortSceneShutdown`, which shuts down the place and pops the last step. `Game()` then returns and the title appears ([Title and boot](title-and-boot.md#12-the-soft-reset)). The loaders of the intermission, the synopsis wait, the disc change screen and the place loader test the same flag and leave early.

## The player unit

The player is a map unit like any other: a slot of the unit table (`RgDispModel`, 0x230 bytes per slot) with an update function and an actor. It has key 0, so every part of the field finds it with `RgDispModelFindByKey(0)`, and it has kind 1. The unit table and the common fields of a slot are described on [Map units](map-units.md#the-slot-record). This section covers what is special about the player.

### Creation

`playerSlotCreate()` in `src/main/playerSpawner.c` (0x001C4778) creates the player. `gameSetupSceneNatives` calls it once for every place, after the natives of the place have been registered.

1. A slot with key 0 is taken from the unit table. Its flags get 0x410000: 0x400000 gives the player control and 0x10000 is a level bit of the unit.
2. When the leading character (`cursorEntryId` of the game loop block) has flag 0x800 in its character information (`characterInfoHasFlag800`), the slot gets flag 0x100. This is the E.S. flag: the party walks in an E.S.
3. When loop flag 0x20 is set, the slot gets flag 0x100000, which allows the trap throw.
4. The kind is set to 1, the update function to `playerFrameUpdate` and the release function to `playerRelease`.
5. An actor is allocated with `XenoActorAlloc`. Its extents are 0.64 wide and 1.5 high on foot, 4.5 wide and 8.0 high in an E.S. Position and rotation are zero and the scale is 1.
6. When loop flag 1 is still set (the place is being set up without a character), the slot gets flag 8 and loses flags 0x400000 and 0x10000, and the function returns.
7. Otherwise the model of the character is loaded from two pool blocks: the payload with the tag `0xCF010100` plus the roster slot of the leader, and the shared payload `0xCF010300`. The motion channel is set to the value 12, mode 0, the second channel to 12 and on, and the selector to 0.
8. The collision object of the actor is set up for start mode 1 (`playerBindGround`).
9. The character id goes to the state block at +0x150, the move speed at +0x168 becomes `scale16C` × 0.16666667, and a word from the character's entry of the game over slot table (`characterResourceGet`) is stored in the state block too.
10. `playerHeldModelsAttach` attaches the child actors of the character (see below), and `trapAimMarkerCreate` makes a third actor, bound to effect 0x16, that serves as the aim marker.

After the call, `gameSetupSceneNatives` puts the unit at the stored position or at the marker of the entry, makes the player the current camera target with `cameraSetCurrent` and sets the two shadow limits of the game loop block. The steps that follow are on [Events](../scripting/events.md#starting-the-place-script).

The child actors come from the battle entry of the character, which `func_A982F0` returns. At that address the battle overlay has `battleEntrySlot` ([Calls into the battle overlay](#calls-into-the-battle-overlay)). For a character id below 13 two children are attached: the first to joint 0 and the second to joint 1 of the character's skeleton. KOS-MOS (id 5) gets only the second one, on joint 3. The children are hidden (draw flag 4) when they are made. They appear only during the field action of kind 4 (see [The field action](#the-field-action)), and for Ziggy (4) and chaos (6) they get no motion of their own. The two files are the ones that `partyResourcesRequest` queues for each party member into the blocks 0xCF0102m0 and 0xCF0102m1 (the record of `battleEntrySlot` gives them at +0x40 and +0x42). The battle overlay binds the same blocks to the battle unit as its child models (`unitChildModelBind` in `src/ov02/battle_model_load.c`, role `POOL_TAG_UNIT_WEAPON`). The children are therefore the weapons of the characters, which the field shows only while the character strikes a breakable object. The E.S. ids 13 to 16 get no children.

### The record

The fields of the player slot that this page uses are listed below. The first part is the common head of every slot. From +0x150 on the slot holds a state block whose layout depends on the kind. For the player it is the controller state `PlayerControlState` in `src/main/playerController.c`.

| Offset | Type | Name in the source | Meaning |
| --- | --- | --- | --- |
| +0x000 | `s32` | `activeFlags` | The flags of the unit (see [Player flags](#player-flags)) |
| +0x004 | `s32` | `previousFlags` | The flags of the previous frame, kept by `RgDispModelLatchPrevious` |
| +0x008 | `s32` | `moveEdgeFlags` | Bit 0x40000 when the movement started this frame, 0x80000 when it stopped. Bit 2 is cleared every frame |
| +0x010 | `s32` | `kind` | 1 |
| +0x01C | function | `update` | `playerFrameUpdate` |
| +0x024 | `XenoActor *` | `model` | The actor of the character |
| +0x02C | `s32` | `slotId` | Passed to a thrown trap as its owner |
| +0x040 | `Vector4` | `position` | The position of the unit |
| +0x050 | `Vector4` | | Kept and restored around a change of the leader (`gamePartySwitchStart`) |
| +0x150 | `s32` | `characterId` | The character id (1 to 7, 13 to 16) |
| +0x158 | `s32` | `mode` | The controller mode (see [The update function](#the-update-function)). The frame of play reads it as the field at +0x158 and opens the main menu only when it is 0 |
| +0x15C | `u16` | `countdown` | Frames until an action ends |
| +0x15E | `s16` | `thumpTimer` | Frames until the next step thump of an E.S. |
| +0x160 | pointer | `effectObject` | The engine sound effect of an E.S. |
| +0x164 | `f32` | `fadeLevel` | The level of that effect |
| +0x168 | `f32` | `moveSpeed` | The top speed in units per frame. The native `setPcSpeed` writes it |
| +0x16C | `f32` | `inputMagnitude` | The stick deflection, 0 to 1 |
| +0x170 | `f32` | `previousMagnitude` | The deflection of the previous frame |
| +0x180 | `Vector4` | `moveVector` | The movement of this frame |
| +0x190 | `f32` | `cameraYaw` | The camera yaw that the movement follows |
| +0x194 | `f32` | `previousCameraYaw` | Its value in the previous frame |
| +0x1A0 | matrix | `cameraMatrix` | A rotation about Y by `cameraYaw` |
| +0x1E0 | `s16` | `requestedMode` | The motion the character should play |
| +0x1E2 | `s16` | `appliedMode` | The motion given to the actor last |
| +0x1E4 | `XenoActor *` | `linkedA` | The first child actor |
| +0x1E8 | `XenoActor *` | `linkedB` | The second child actor |
| +0x1EC | `XenoActor *` | `linkedNode` | The aim marker |
| +0x1F0 | `Vector4` | `targetPoint` | The point where a trap would land |
| +0x200 | 16 bytes | `probeBlock` | Work block of the slide movement |
| +0x210 | `s32` | `targetKey` | The key of the chosen target of the target list |
| +0x214 | `s32` | `waitFrames` | Frames without input, for the idle motion |
| +0x220 | `Vector4` | | The aim point of the script trap natives (`trapSetStart`) |

The source has a second, partial view of the same slot under the name `PlayerUnitFlagsView` for one function.

### Player flags

| Bit | Meaning |
| --- | --- |
| 0x8 | The place has no character. The player is a placeholder |
| 0x100 | The leader is an E.S. |
| 0x200 | The unit blinks (`mapUnitModeSet`). While it is set, enemy contact is not tested. After a battle the player gets 90 frames of it |
| 0x8000 | The character runs |
| 0x10000 | A level bit of the unit ([Map units](map-units.md#small-helpers)) |
| 0x40000 | Forced run: the motion is always 2 and the character does not turn. The native `setAttr` can set it |
| 0x80000 | No movement: the slide movement is skipped. The enepc native `action` with key 0 clears it |
| 0x100000 | The player may throw traps (copied from loop flag 0x20) |
| 0x400000 | The player has control. Without it the pad is not read and nothing below runs |
| 0x10000000 | The leader change latch: SELECT was pressed this frame |
| 0x80000000 | The trap would land on an elevator floor and cannot be thrown there |

### The E.S. and the scale

An E.S. is about five times as large as a person, and the field scales several values with the leader. The scale is `scale16C` of the game loop block: 5.0 when the leader has character flag 0x800, 1.0 otherwise. `gameInitSceneSubsystems` sets it for each place and `playerRebuild` sets it again when the leader changes.

| Value | On foot | In an E.S. | Source |
| --- | --- | --- | --- |
| Scale | 1.0 | 5.0 | `scale16C` |
| Extents (width, height) | 0.64, 1.5 | 4.5, 8.0 | `playerSlotCreate`, `playerRebuild` |
| Top speed per frame | 0.16666667 | 0.83333333 | scale × 0.16666667 |
| Top speed per second at 30 frames | 5 units | 25 units | |
| Shadow limits | 2, -2 | 10, -10 | `gameSetupSceneNatives` |
| Reach of a trap throw | 3 | 15 | scale × 3 |
| Head focus | on | off | `playerFocusTargetUpdate` |
| Engine sound and step thumps | off | on | `esEngineSoundUpdate` |
| Footsteps of the leader | on | through the native `roboFoot` | [Effects (sef): Footsteps](../libraries/sef.md#footsteps), [Audio](../architecture/audio.md#11-footsteps-and-area-reverb) |

When the scale changes, `partyResourcesUpdate` also rescales the reach of every breakable unit (mask 0x50) by the ratio of the new to the old scale.

### The leader change

The player can change the leading character on the field. Three functions share the work.

1. `playerButtonLatchUpdate` (0x001C60C8) clears the latch bit 0x10000000 every frame. It sets it again when the player has control, does not move, loop flags 0x4000 (pause) and 0x8 (a change is running) are clear, neither L1 nor R1 is held, CIRCLE was not pressed and SELECT was pressed.
2. The frame of play sees the latch when `waitFrames` is 0. `battleCurrentRosterCursorAdvance()` in `src/main/partyRoster.c` moves the cursor of the current roster to the next entry that can lead, wrapping over the first three entries. When the cursor did not move, nothing happens. When it moved, scratchpad command 0x0A is sent with the transition block `gMainPlayTriangleParams`, loop flag 8 is set, the player loses flags 0x400000 and 0x10000000, and `gamePartySwitchStart` is pushed.
3. `gamePartySwitchStart` keeps the vector at +0x50 of the player, runs `partyResourcesUpdate` under loop flag 0x40000000, sends scratchpad command 0x27 and installs `gamePartySwitchWait`. `partyResourcesUpdate` refreshes the roster cache, releases the effect records of the old character's payload, waits for the disc and calls `playerRebuild` on the player, then loads the footstep bank of the new leader.
4. `playerRebuild` releases the child actors and the engine effect, sets or clears flag 0x100 for the new character, stores its id, clears the mode and the motion, sets the scale and the extents again when the E.S. flag changed, loads the model of the new character, attaches its children and sets the pending count to 3.
5. `gamePartySwitchWait` waits until the fixed slots have loaded (`slotTransitionFramesLeft() == 0`). Then it clears loop flag 8, gives the player flag 0x400000 back, restores the vector at +0x50 and pops back to the frame of play.

The party itself and the rules of the cursor are described on [Party and growth](party-and-growth.md#the-two-rosters).

```mermaid
sequenceDiagram
    participant Pad as SELECT
    participant L as playerButtonLatchUpdate
    participant F as gameMainPlayStep
    participant R as battleRoster
    participant S as gamePartySwitchStart
    participant U as partyResourcesUpdate
    participant W as gamePartySwitchWait
    Pad->>L: pressed while idle
    L->>L: flag 0x10000000
    F->>R: battleCurrentRosterCursorAdvance()
    R-->>F: moved
    F->>F: loop flag 8, no control
    F->>S: push
    S->>U: rebuild player, load banks
    U->>U: playerRebuild(player)
    S->>W: set
    W->>W: wait for the fixed slots
    W->>F: control back, pop
```

## The update function

`playerFrameUpdate()` (0x001C58C8) is the update function of the player unit. `mapUnitUpdateAll` calls it once per frame from the scene update, so it does not run while the pause is open. It reads the pad, runs the part of the controller that the current mode allows, and gives the actor its motion.

1. Bit 2 of `moveEdgeFlags` is cleared.
2. `playerPadMoveVectorUpdate` turns the pad into a movement vector (see [Movement from the pad](#movement-from-the-pad)).
3. The mode at +0x158 selects the work of the frame.
4. `playerMoveEdgeFlagsUpdate` sets the edge bits of the movement.
5. `scGroundEffectUpdate` in `src/main/sc_get.c` probes the ground under the contact points of the character, spawns the dust and splash effects of the surface and plays the footsteps of the area ([Effects (sef): Footsteps](../libraries/sef.md#footsteps), [Audio](../architecture/audio.md#who-calls-it)).
6. `esEngineSoundUpdate` runs the engine sound and the step thumps of an E.S. (see [The sounds of an E.S.](#the-sounds-of-an-es)).
7. `playerMotionApply` gives a changed motion to the actor.
8. When the attribute of the ground under the character has the form 0x2xx (the floor of an elevator, [Maps and collision](maps-and-collision.md#kind-codes)), `XenoActorWrapRotation` keeps the rotation of the actor within one turn.

### Modes

| Mode | Set by | Work of the frame | Ends |
| --- | --- | --- | --- |
| 0 | the default | Free play. When loop flag 0x800 (a talk) is set, only the motion is reset to 0. Otherwise the idle wait, the target choice, the walk, the trap aim, the leader latch and the head focus run, in this order | |
| 1 | the field action on a target of motion 3 | `playerModeOneUpdate`: a zero step still goes through the slide movement and the height probe, so the character stays on the ground, and the countdown runs | When the motion is done, or when the stick or SQUARE is used after the countdown passed 0 |
| 2 | the field action on a target of another motion | `playerModeTwoUpdate`: the countdown runs, the character stands | The same. The child actors are hidden again |
| 3 | the trap throw of the player | Input is ignored | When the motion is done |
| 4 | the native `setTrap` | Input is ignored | When the motion is done |
| 5 | the native `shootTrap` | Input is ignored | When the motion is done |
| 6 | no function of `src/main/playerController.c` | The mode, the input and the previous input are cleared | At once |

In modes 3 to 5, `playerModeEndWhenDone` sets the mode and the motion back to 0 when `XenoActorIsDone` reports that the motion of the actor has finished. A mode that ends always returns to 0 with motion 0.

```mermaid
stateDiagram-v2
    [*] --> Free
    Free --> ActionShort: SQUARE on a target<br/>motion 3
    Free --> ActionLong: SQUARE on a target<br/>other motion
    Free --> Throw: R2 held, SQUARE<br/>motion 7
    Free --> ScriptThrow: native setTrap<br/>motion 7
    Free --> ScriptShot: native shootTrap<br/>motion 3
    ActionShort --> Free: motion done or<br/>input after countdown
    ActionLong --> Free: motion done or<br/>input after countdown
    Throw --> Free: motion done
    ScriptThrow --> Free: motion done
    ScriptShot --> Free: motion done
```

### The motion of the character

The controller never plays a motion itself. It writes the number of a motion into `requestedMode` (+0x1E0), and at the end of the frame `playerMotionApply` compares it with `appliedMode`. When they differ, it stores the new value, sets the blend value of the motion channel to 12 (`XenoActorSetBlendFrames(model, 12.0)`), enables the channel and calls `XenoActorCheckMode(model, motion)`, which starts the motion on the actor ([Actors](../libraries/actors.md)). A motion that is requested every frame is therefore started once.

| Motion | Requested by | Meaning |
| --- | --- | --- |
| 0 | the walk with no input, the end of every action | Standing |
| 1 | the walk, deflection below 0.5 | Walking |
| 2 | the walk, deflection 0.5 or more, or forced run | Running |
| 3 | the field action on most targets, the native `shootTrap` | The short field action. With it come a random voice and the primary effect of the character |
| 4 and other values | the field action on a breakable whose first value names the motion | A longer field action. Motion 4 shows the child actors |
| 7 | the trap throw, the native `setTrap` | Throwing a trap |
| 0xC | the idle wait | The idle motion after 300 frames without input |

### Movement from the pad

`playerPadMoveVectorUpdate()` (0x001C5A18) computes the movement of the frame from the pad of port 0 and the camera. It always starts by moving the deflection of the last frame to `previousMagnitude`, clearing `inputMagnitude` and zeroing `moveVector`. It stops there when the player has no control (flag 0x400000 clear) or a talk runs (loop flag 0x800).

1. The yaw of the active camera (+0xA4 of the camera record of the game loop block) becomes `cameraYaw`. While the character was moving in the last frame, the yaw does not jump: it moves 10 % of the way from the last yaw toward the camera yaw, along the shorter way round (`MMathCalcRotNear`). When the camera turns while the player holds the stick, the direction of the walk follows smoothly.
2. `cameraMatrix` is set to a rotation about Y by `cameraYaw`.
3. When the left stick is off centre (`leftX | leftY` not zero), the stick values (`stickX` and `stickY`, signed bytes) times 1/128 become the x and z of the vector, which is rotated by `cameraMatrix`. The length of the vector in the XZ plane is the deflection. A deflection above 1 is clamped to 1. While L2 is held the deflection is clamped to 0.2842, so L2 makes the character walk.
4. When the stick gave no deflection, the d-pad is read: LEFT gives x -0.2842, RIGHT +0.2842, UP z -0.2842 and DOWN +0.2842. The vector is rotated by the camera, and its length is clamped to 0.2842. The d-pad therefore always walks, also diagonally.
5. The vector is normalised in the XZ plane and scaled by `moveSpeed` × deflection.

The result is the step that the character wants to make this frame, in world units, relative to the camera: pushing the stick up moves the character away from the camera. The value 0.2842 lies below the run threshold 0.5 of the walk, so walking speed is 0.2842 of the top speed: about 1.4 units per second on foot.

```mermaid
flowchart TD
    A["playerPadMoveVectorUpdate"] --> B{"control and<br/>no talk?"}
    B -->|no| Z["vector 0"]
    B -->|yes| C["camera yaw, eased 10 %<br/>while moving"]
    C --> D["cameraMatrix = rotY(yaw)"]
    D --> E{"left stick off centre?"}
    E -->|yes| F["(stickX, 0, stickY) / 128<br/>rotate, length = deflection<br/>clamp 1, L2 clamps 0.2842"]
    E -->|no| G
    F --> G{"deflection > 0?"}
    G -->|no| H["d-pad: ±0.2842 per axis<br/>rotate, clamp 0.2842"]
    G -->|yes| I
    H --> I["normalise XZ<br/>scale by moveSpeed × deflection"]
```

### Walking, running and turning

`playerWalkModeUpdate()` (0x001C6158) moves the character by the vector of the frame.

1. In modes 1 and 2 the deflection and the vector are set to zero and the function returns.
2. Unless the player has flag 0x80000, the vector is moved over the collision mesh. Its fourth component is set to `moveSpeed`, and `floorKindMoveAlways` prepares it against the collision object of the actor. `actorSlideMove` in `src/main/slotBehaviours.c` slides the step along walls and other units with the work block at +0x200 ([Field movement](field-movement.md)). `UnduCheck` moves the actor over the mesh and returns the height of the ground ([Maps and collision](maps-and-collision.md#the-probe-unducheck)), and `mapUnitFollowGround` brings the unit to that height ([Map units](map-units.md#following-the-ground)).
3. The run flag 0x8000 is cleared.
4. With no deflection, the motion becomes 0, unless it is the idle motion 0xC.
5. With a deflection below 0.5 the motion becomes 1 (walk). With 0.5 or more it becomes 2 (run) and the run flag is set.
6. Unless the player has flag 0x40000, the character turns toward the direction of the vector (`srsAtan2(x, z)`). The turn of one frame is the shorter difference of the angles, clamped to ±0.261799395 radians, which is 15 degrees per frame or 450 degrees per second.
7. `footstepCommand(0, -1, 0, 0)` is sent on every moving frame. It runs the countdown of the leader's follow-up step sound ([Audio](../architecture/audio.md#the-step-of-the-leader)).
8. With flag 0x40000 the motion is always 2.

### The idle motion

`playerIdleMotionUpdate()` (0x001C5CC0) counts the frames in which the player has control and does not move, in `waitFrames` at +0x214. Any deflection resets the count to 0. When the count reaches 300 (0x12C, ten seconds), the motion becomes 0xC, the idle motion of the character. Beyond 300 the count waits until the motion is done, then returns to 0 together with the motion. The character stands still again and the next idle motion comes after another ten seconds.

The native `talkStart` sets the same word to 300 through `rgDispModelSetTurnToward` when it turns the player toward a partner. The count then passes 300 without starting the idle motion, so the player does not start the idle motion right after a talk.

### The movement edges

`playerMoveEdgeFlagsUpdate()` (0x001C57E0) gives the other parts of the field two edge bits in `moveEdgeFlags`: 0x40000 in the frame where the movement starts and 0x80000 in the frame where it stops. With control, it clears the bits 0x10000, 0x40000 and 0x80000 and sets the edge that applies. Without control, it calls `mapUnitStateEdgeUpdate` and sets the stop edge when the player lost control while moving. The frame of play clears the same bits after the main menu, so the menu does not leave a false edge. Who reads the edges is described on [Map units](map-units.md#small-helpers).

## Targets and the field action

The field keeps a sorted list of the units near the player that can be acted on: breakable parts of the map, breakable objects, traps and some units shown by a model key. `interactTargetsRebuild` in `src/main/interactTargets.c` rebuilds it every frame with tests of range, height, side, view and line of sight, and `interactTargetFrameDriver` keeps the chosen entry in `cue` at +0x210 of the player. The list, its tests and its sorting are described on [Events](../scripting/events.md#the-interaction-target-list). The player's side of it is `playerTargetActionUpdate`.

### Choosing a target

`playerTargetActionUpdate()` (0x001C5D50) reads the held and pressed buttons of pad 0.

1. Without control, with R2 held (the trap aim) or with CIRCLE pressed, it does nothing.
2. L1 or R1 moves the choice to the previous or next entry of the sorted list (`interactTargetFind(cue, 1)` or `interactTargetFind(cue, 2)`, wrapping at the ends). When an entry was found, sound effect 14 plays and the function ends.
3. SQUARE acts on the chosen target, when there is one and it is not an entry of the talk group (bit 0x20000000 of the key). The entry must still be in the list (`interactTargetFind(cue, 0)`), and its unit is found with `RgDispModelFindByKey(key & 0xFFFFFF)`.

### The field action

The action on the target is a motion of the character, an effect between the character and the target, a voice and a countdown given to the target. The motion comes from the target: `breakableShakeClassGet` returns the first value of the state of a breakable part (kind 0x10) or a breakable object (kind 0x40), and 3 for every other kind. That number becomes the motion of the player.

1. The mode becomes 1 when the motion is 3 and 2 otherwise.
2. The character turns at once toward the target (`MMathCalcDir` gives the yaw).
3. For motion 3 the countdown is 10 frames (15 in an E.S.) and voice cue 0 plays. For any other motion the countdown is 50 frames and voice cue 1 plays.
4. `breakableCountdownStart(target, countdown)` stores the countdown in the state of the target and sets its flag 0x20. Only breakable parts, breakable objects and traps take the value. For any other kind the call does nothing. The target counts the value down and reacts when it reaches 0 ([Map units](map-units.md#kinds-of-unit)).
5. `playerActionEffectStart` starts the effect of the character.
6. For motion 4, the two child actors are shown. Unless the character is Ziggy (4) or chaos (6), the first child gets motion 6 and the second motion 5.

So the countdown is the time between the start of the action and the moment it hits: a short motion 3 hits after a third of a second, a longer action after 50 frames. Mode 2 hides the child actors again when it ends.

```mermaid
sequenceDiagram
    participant Pad as pad
    participant C as playerTargetActionUpdate
    participant L as target list
    participant T as target unit
    participant E as sef
    Pad->>C: L1 / R1
    C->>L: interactTargetFind(cue, 1 or 2)
    L-->>C: next key, sound 14
    Pad->>C: SQUARE
    C->>T: breakableShakeClassGet()
    T-->>C: motion (3 or the target's value)
    C->>C: mode 1 or 2, face target
    C->>C: playerVoicePlay(0 or 1)
    C->>T: breakableCountdownStart(countdown)
    C->>E: playerActionEffectStart()
    Note over T: counts down, then reacts
```

### The effects of the characters

`playerActionEffectStart(actor, target)` (0x001C5700) looks the character id up with `trapShotTableFind(id, motion)` in `src/main/rgDispModelRecord.c`. Motion 3 selects the table `gKeyedWordTablePrimary`, any other motion `gKeyedWordTableSecondary`. Both tables have 11 entries and an end mark. The effect is started with `sefSpawnEffectFromRequest` with the player's actor as owner, the target's actor as the other model, and the two child actors. It starts a visual effect from the effect files of the character ([sef](../libraries/sef.md)).

| Id | Character | Motion 3 | Other motions |
| --- | --- | --- | --- |
| 1 | Shion | 0x10140001 | 0x10140002 |
| 2 | Jin | 0x10145001 | 0x10145002 |
| 3 | MOMO | 0x10144001 | 0x10144002 |
| 4 | Ziggy | 0x10141001 | 0x10141002 |
| 5 | KOS-MOS | 0x10142001 | 0x10142002 |
| 6 | chaos | 0x10146001 | 0x10146002 |
| 7 | Jr. | 0x10143001 | 0x10143002 |
| 13 | E.S. Asher | 0x1014D001 | 0x1014D002 |
| 14 | E.S. Zebulun | 0x1014B001 | 0x1014B002 |
| 15 | E.S. Dinah | 0x1014A001 | 0x1014A002 |
| 16 | E.S. Reuben | 0x1014C001 | 0x1014C002 |

The effect numbers have the form 0x1014`c`00`n`: `c` is one effect group per character (0 to 6 for the characters on foot, A to D for the E.S.), and `n` is the effect within the group. Effect 3 of the E.S. groups is the engine sound (see [The sounds of an E.S.](#the-sounds-of-an-es)). The characters 8 to 10 have no entry and play no effect.

### The voices

`playerVoicePlay(kind)` (0x001C5780) plays two menu sounds through `seVoiceStartDefault`. Kind 0 plays one of 0x5A, 0x5B and 0x5C, chosen with `MMathMakeRandomInt() % 3`, and then 0x5E. Kind 1 plays 0x5D and then 0x5F. The second sound of each pair always follows the first. Sound numbers and the cue list are explained on [Audio](../architecture/audio.md#9-playing-a-sound).

## The head focus

On foot, the character looks at people nearby. `playerFocusTargetUpdate()` (0x001C65B0) runs in mode 0 when the player has control and is not in an E.S.

1. `playerFindNearestTarget()` (0x001C53C0) walks the units of kind 2 and 4 (mask 6), which are the people and the cast characters. A unit counts when it has flag 0x80, lies within 5.0 units and lies within 1.3962634 radians (80 degrees) of the facing of the player (`actorFacingError`). The nearest such unit wins.
2. When the unit has an actor, the function takes the translation of one of its joint matrices. For an actor whose skeleton has 30 joints, the full human skeleton (`xrgObjectHasHumanSkeleton`, see [Actors](../libraries/actors.md)), it is matrix 29. For any other actor it is matrix 1, with the height multiplied by 1.7. The point is moved by the position of the unit.
3. `XenoActorSetFocusTarget(model, point)` makes the head and the eyes of the character turn toward that point ([Actors](../libraries/actors.md#eye-focus)).

Matrix 1 is the hip, the first body joint of every skeleton. In the character skeleton described on [Skeletons and motion](../formats/skeletons-and-motion.md) the hip stands 1.06 units above the root, so 1.7 times its height, about 1.8 units, is near the head of a person. Matrix 29 is the head of the 30-joint skeleton: the face joints of that skeleton hang on node 29. When no unit qualifies, the function does not call the actor library, and the focus is left to it.

## Traps

The field has traps: an item the player throws in front of the character and then sets off, which stuns field enemies around it. The trap item is item 56 (0x38) of category 0 of the inventory ([Party and growth](party-and-growth.md#the-inventory)). The battle data file `bat\us\batdat.bin` names it "Trap", with the help text "Immobilize the enemy in the area for a moment." and the price 200. The script natives that drive traps carry the original names `setTrap`, `shootTrap` and `clearTrap`.

### Aiming and throwing

`playerTrapAimUpdate()` (0x001C5F80) runs in mode 0.

1. The aim marker (`linkedNode`) is hidden at the start of every frame.
2. The aim works only when the player has control, has flag 0x100000 (copied from loop flag 0x20), no trap is on the map (`unk_170` of the game loop block is 0), at least one trap item is owned and R2 is held.
3. `playerProbeForwardPoint` finds the landing point, and the marker is shown there.
4. When SQUARE is pressed and the point lies on the floor of an elevator (player flag bit 31), sound effect 3 plays and nothing is thrown.
5. Otherwise the mode becomes 3 and the motion 7, a request with the landing point, the value 10 and the slot id of the player goes to `trapCreate`, and the count of item 56 drops by one with `itemCountSet(0, 56, count - 1)`.

R2 also blocks the target choice (see [Choosing a target](#choosing-a-target)), so with R2 held SQUARE throws instead of acting on a target.

### The landing point

`playerProbeForwardPoint()` (0x001C5498) measures how far a trap can fly straight ahead.

1. The reach starts at `scale16C` × 3: 3 units on foot, 15 in an E.S. The three words of the collision state of the actor (the two first words and the attribute) are saved, and bit 31 of the player flags is cleared.
2. The facing direction is the unit Z vector rotated by the yaw of the actor.
3. Every unit of kinds 0x10, 0x40, 0x80, 0x100 and 0x2000 (mask 0x21D0: breakables, invisible blockers, doors and moving map parts) that is not hidden (flags 0xC) and has an actor is tested. Units whose height differs from the player by more than `scale16C` × 0.4 are skipped. For the others the dot product of the facing with the unit direction toward the unit (in the XZ plane) is computed. When the unit is in front (dot above 0), its clearance is the XZ distance minus its width (extent w) times 1.5 times the dot. A clearance shorter than the reach becomes the reach.
4. The landing point starts at the position of the character and the step is the facing direction times the reach. `UnduCheck` moves the point along the step over the collision mesh and gives it the height of the ground.
5. When the attribute of the ground at the end has the form 0x2xx (an elevator floor), bit 31 of the player flags is set.
6. The collision state of the actor is restored, because the probe used the actor's own collision object.

The factor 1.5 times the dot makes a unit straight ahead shorten the reach by one and a half widths, and a unit to the side by less. A trap therefore never lands inside or behind a door, a crate or a moving platform.

```mermaid
flowchart TD
    A["R2 held, control,<br/>flag 0x100000,<br/>no trap out, item 56 > 0"] --> B["playerProbeForwardPoint"]
    B --> C["reach = scale × 3"]
    C --> D["units of mask 0x21D0<br/>in front, same height"]
    D --> E["reach = min(reach,<br/>distance - width × 1.5 × dot)"]
    E --> F["UnduCheck along facing × reach"]
    F --> G["show marker at the point"]
    G --> H{"SQUARE?"}
    H -->|"elevator floor"| I["sound 3, refused"]
    H -->|ok| J["mode 3, motion 7<br/>trapCreate, item 56 - 1"]
```

### The life of a trap

A trap is a unit of kind 0x10000 in `src/main/trap.c`. Its life is described on [Map units](map-units.md), and the parts that the player sees are these.

1. `trapCreate` creates it at the landing point with a new key from `mapUnitNextKey`, a range of `scale16C` × 3.2, a flat model of the effect payload 0x16 and a start delay of 10 frames (the value 10 of the request). It increments the trap count at +0x170 of the game loop block.
2. After the delay, `trapStageStart` plays sound 0x12 and the effects 0x10064027 and 0x1006402C, and the trap waits in `trapStageFuse`, which keeps it on the ground.
3. The trap is set off by the field action: when the player chooses the trap as a target and presses SQUARE, the countdown of the action is stored in the trap and the trap counts it down. At 0, it plays effect 0x10064028 and sound 0x13, makes the pad vibrate and enters `trapStageStun` for 300 frames.
4. During those 300 frames every person or cast character (kinds 2 and 4) with flag 0x20 and without flag 0x2000 inside the radius gets a one-time effect, and message 5 with its key is posted to the place script (`sbEventMessagePost`). The script decides what the stun does.
5. At the end the trap count drops by one and the unit is released.

The three script natives do the same work for scripted scenes. `setTrap(x, y, z)` (`trapSetStart` in `src/main/playerSpawner.c`) puts the player in mode 4 with motion 7, turns it toward the point, spawns a trap there and takes one item 56. `shootTrap()` (`trapShootAim`) puts the player in mode 5 with motion 3, turns it toward the first trap, gives the trap the countdown 10 (15 in an E.S.) and starts the motion 3 effect. `clearTrap()` (`trapClearAll`) marks every trap in its final stage with flag 0x100000, which shortens its effect to the last 30 frames and stops the stun. The natives are listed on [Natives](../scripting/natives.md#input-vibration-and-traps).

### The trap lights

The count of trap items is shown on screen while traps can be used. The frame of play calls `njPlaneSetRange(itemCountGet(0, 0x38), unk_170 == 0)` and turns on the plane hook of the 2D layer when loop flag 0x20 is set and the player has control ([nj](../libraries/nj.md)). The first argument is the number of trap items and the second tells whether no trap is out. The hook is `njPlaneDrawRangeIndicator` of `src/main/njPlane.c`, which `njPlaneSetHook` puts into slot 10 of the final packet callbacks. It draws a dark plate from x 300 to 512 at y 412 with a light line on it, prints message 27 of `mnu\us\menutext.txd`, `TRAPS`, right-aligned at x 480 and y 398, and draws ten marker slots at y 418, from x 480 leftward in steps of 20 pixels. A slot below the number of trap items is lit in blue (tint 96, 64, 256), at full level while no trap is out and at level 80 while one is. The other slots stay grey at level 32. While a trap is out every slot also shows a second glyph in red. The display therefore counts at most ten traps. `njPlaneDrawRangeGauge` in the same file is a similar bar at y 402 with one marker per trap item, but nothing calls it.

## The sounds of an E.S.

When the party walks in an E.S., the player unit makes two more sounds: a continuous engine sound whose level follows the stick, and a thump every 30 frames while it moves. Both are visual effects of the effect system with sound in them, started with `sefSpawnEffectFromRequest`. The functions only run when the player has flag 0x100.

`esEngineSoundStart()` (0x001C5180) starts the engine sound. It looks the character id up in `gEsEngineEffectTable` (0x00531560), a table of four pairs.

| Id | E.S. | Effect |
| --- | --- | --- |
| 13 | Asher | 0x1014D003 |
| 14 | Zebulun | 0x1014B003 |
| 15 | Dinah | 0x1014A003 |
| 16 | Reuben | 0x1014C003 |

The effect is started with the actor of the player as owner, and its level is set to 0 at once (`sefHandleSetAlpha(effect, 0.0)`). The handle is kept in `effectObject`. The keys are the ids of the four E.S. and the effect is the third effect of each E.S. group (see [The effects of the characters](#the-effects-of-the-characters)).

`esEngineSoundUpdate()` (0x001C5250) runs every frame.

1. With no deflection, the step timer `thumpTimer` is set to 0.
2. While the stick is deflected, the engine sound is started when it does not exist yet, the step timer counts down, and at 0 it is set to 30 and effect 0x10064033 is started at the player. That is one thump per second at 30 frames per second, and the first one comes in the first moving frame.
3. The level `fadeLevel` moves 0.05 per frame toward the deflection. It reaches full level from silence in 20 frames.
4. When the level reaches 0, the engine effect is released and forgotten. Otherwise the level is passed to the effect.

`playerEngineSoundStop()` (0x001C5388) releases the engine effect at once. The battle chain calls it on the player before a battle starts. The footsteps of an E.S. as a sound of the ground come from the native `roboFoot` of the place script ([Audio](../architecture/audio.md#who-calls-it)).

```mermaid
stateDiagram-v2
    [*] --> Silent
    Silent --> Rising: stick deflected<br/>esEngineSoundStart
    Rising --> Rising: level + 0.05 per frame<br/>thump every 30 frames
    Rising --> Falling: stick released
    Falling --> Rising: stick deflected
    Falling --> Silent: level 0<br/>effect released
```

## Save points and service points

`src/main/playerController.c` also holds the creation function of the save point. `servicePointCreate(request)` (0x001C6830) is reached through the native `setNumber` with the selector 0x8000 ([Natives](../scripting/natives.md#creating-slots)). It creates a unit of kind 0x8000, the family of the save point.

1. The index of the request must be 0 to 3. It selects a model id from `gSavePointModelIds` (0x005315F0): 0x02040189 (`Save_P`), 0x0204018A (`Evs_P`), 0x0204018B (`Ret_P`) or 0x0204018C (`Shop_P`).
2. A slot with the key of the request is taken. When the player is in an E.S., the slot gets flag 0x100.
3. The range (`halfScale`) is half of `scale16C`, the kind is 0x8000 and the update function is `terminalUpdate` of `src/main/terminalObject.c`.
4. The state gets the index, the argument of the request, the model id, a wait of 75 frames, the scale and a spin rate of 0.10471975 (6 degrees per frame).
5. An actor is made with draw flags 0x24000, extents and scale from `scale16C`, and the model of the id. When the actor cannot be made, the slot is released.

`terminalUpdate` runs the point every frame: it spins faster when the player comes into range, plays sound 0x19, spawns effect 0x10064025 every 30 frames, and on CIRCLE opens the save screen (index 0), the scene list (index 1) or a shop (index 3). The details are on [Shop](shop.md#the-field-object) and [Save data](../architecture/save-data.md).

When the player enters the range of a save point (index 0), `terminalUpdate` also calls `battleEntriesResetToMax` of `src/ov02/calc_hit.c` at its fixed address 0x00A83760. That address lies in the overlay area, where the battle overlay `OV02` is loaded during a session. The function sets the HP and EP of every party unit to their maximum. The save point therefore heals the party when the player walks up to it.

## The position overlay

`pointObjectOverlayDraw(object)` (0x001C66B0) prints four debug lines with the debug font at x 8, y 0x80 to 0x98.

| Line | Contents |
| --- | --- |
| `X:%.2f Y:%.2f Z:%.2f` | The position of the actor of the unit |
| `R:%.2f(%d)` | Its yaw in radians and in whole degrees from 0 to 359 |
| `ATTR:%08X` | The attribute of the ground under it (the kind code of the collision mesh) |
| `MV:%.2f SEID:%2d` | A rate of the unit state and the sound area under it (`mapSoundAreaProbe`) |

No function of the source calls it. The lines are a tool for checking the ground codes and sound areas of a map.

## Battles started from the field

A battle starts from the field in two ways. A script can ask for one, and the player can touch an enemy. Both go through the same chain of steps of `src/main/gameScene.c`, which is described on [Events](../scripting/events.md#battles-started-from-the-field) and [Battle](battle.md#how-a-battle-starts). This section covers the two triggers that `src/main/gameLoop.c` provides.

### A battle requested by a script

`battleRequestSet(mode, first, second, third, option)` (0x001BBE48) is called by the natives `encount` and `encountBoss` of `src/main/scriptCommandNatives.c`. It stores a battle request in the game loop block.

1. Loop flag 0x10000 is set, and the flags 0x20000 and 0x80 are cleared.
2. A mode above 0 sets 0x20000 (`LOOP_FLAG_BATTLE_GROUP`): the request names its own enemy numbers.
3. An option of 0 sets 0x80 (`LOOP_FLAG_BATTLE_NO_GAME_OVER`): a defeat in this battle does not end the game.
4. The mode goes to `effectMode` and the three numbers to `param160`, `param164` and `param168`.

The frame of play sees flag 0x10000 in its next run, sets the busy flag and pushes `gameRequestScriptedBattle`, which fills the battle request block `gBattleRequest`.

### Contact with an enemy

`playerEnemyContact()` (0x001BBB28) is the contact test. It returns 1 when the player exists, does not blink (flag 0x200 clear) and the record found with `RgDispModelFindByActor` from the player's contact field has the state 4. The contact field and the states of the enemy records are described on [Field enemies](field-enemies.md). The frame of play then sets the busy flag and pushes `gameRequestContactBattle`.

Because the flag 0x200 is the blink of a unit, and the player blinks for 90 frames after a battle (`mapUnitModeSet(player, 90)` in `gameApplyResumeAction`), the player cannot touch the next enemy in the first three seconds after a battle.

### The chain

1. `gameSuspendPlaceScript` suspends the threads of the place script, stops the music, saves the sound cues and plays sound 0x1F. It also starts the transition that breaks the picture of the field into shards (see [sef](../libraries/sef.md#the-screen-shatter-transition)).
2. `gameActorSetupStep` calls `playerEngineSoundStop` on the player, releases the scene effects, stops the vibration and clears `LOOP_FLAG_SCENE_ENABLED`. From here on `Game()` does not run the frame of the field.
3. `gameRunBattle` calls `battleRequestRun` in `src/main/sb_vm.c`, which runs the whole battle in the overlay and returns when it is over ([SB virtual machine](../scripting/sb-vm.md#a-battle-from-a-place)). Nothing is reset. Afterwards the sound banks and the music of the place are restored.
4. `gameResetSlotAndResume` clears the motion and the mode of the player, resumes the script threads and posts message 3 with the result to the place script.
5. `gameApplyResumeAction` applies the result. A victory (1) marks the enemy as defeated. A defeat (2) shows the game over screen unless the request had option 0. The player blinks for 90 frames.
6. `gameStartWaitFrames` sets `waitFrames` to 30, sets `LOOP_FLAG_SCENE_ENABLED` again, clears the flags 0x10000 and 0x20000 and pops back to the frame of play.

```mermaid
sequenceDiagram
    participant S as place script
    participant L as gameLoop.c
    participant P as gameMainPlayStep
    participant C as battle chain
    participant B as OV02 battle
    alt script battle
        S->>L: encount / encountBoss
        L->>L: battleRequestSet: flag 0x10000
        P->>C: push gameRequestScriptedBattle
    else contact
        P->>L: playerEnemyContact()
        L-->>P: 1
        P->>C: push gameRequestContactBattle
    end
    C->>C: suspend threads, playerEngineSoundStop
    C->>B: battleRequestRun()
    B-->>C: result
    C->>S: resume, message 3
    C->>C: victory flag or game over
    C->>P: 30 frames, pop
```

## Changing place

A place is left in one of five ways: the script native `mapJump` or `jumpToNext`, the skip of the pause menu, an exit on the ground, the return from a temporary place, and the end of a replay. All of them call one of the two request functions of `src/main/gameLoop.c`. The loading of the next place is described on [Events](../scripting/events.md#changing-place).

### The requests

`placeChangeRequest(place, entry)` (0x001BBCB8) does the following.

1. When `LOOP_FLAG_SLOT_CHANGE_PENDING` (0x200) is set, a change is already running and the request is ignored.
2. The current place and entry become the previous ones, the new place and entry become current, flag 0x200 is set and the music fade flag 0x20000000 is cleared.
3. When flag 0x10000000 is set (the place being left is in the 6000 range and its picture stayed on screen), the flag is cleared and the frame is cleared with `xglRenderClearFrame`.
4. In boot mode 2, when the place being left is the end place of the replay (`gPreviousPlaceNumbers[0]` at 0x003E46AC), `gameSceneEndShutdown` replaces the step and the session ends.
5. Otherwise `gameSceneEndEnvironment` replaces the step with the repeat flag, so it runs in the same frame.

`placeChangeToPosition(place, position)` (0x001BBDA0) does the same without the 6000 rule and the replay test. It sets the flags 0x800200 and the entry 0xFFFF and copies the position (with the yaw in its fourth word) to `entryPosition`. The next place then puts the player at that position instead of a marker. `sceneReturnRestore` in `src/main/optionsSceneReturn.c` uses it to return from a temporary place to the stored spot.

```mermaid
flowchart TD
    MJ["mapJump, jumpToNext"] --> R["placeChangeRequest"]
    PS["pause skip (TRIANGLE)"] --> R
    EX["exit triangle<br/>playerExitTriangleCheck"] --> R
    SR["sceneReturnRestore"] --> RP["placeChangeToPosition"]
    R --> PD{"0x200 set?"}
    RP --> PD
    PD -->|yes| IG["ignored"]
    PD -->|no| ST["store previous and new place<br/>set 0x200"]
    ST --> RE{"replay end place?"}
    RE -->|yes| SD["gameSceneEndShutdown<br/>session ends"]
    RE -->|no| EE["gameSceneEndEnvironment<br/>load next place"]
```

### Jump points

The exits of a place are its jump points: up to 16 records added by the native `jumpPos`, each with a number, a target place and an entry ([Maps and collision](maps-and-collision.md#jump-points)). The field uses them twice.

`jumpPointPreload()` (0x001BBA08) runs every frame of play. Unless loop flag 0x400000 is set (a script chose the preload itself with `mapPreload`), it asks `jumpPointNearest` for the jump point nearest to the player within 14 × `scale16C` units, and starts the read of the resource file of its target place with `gameIdFileLoad(place, 1)` ([Events](../scripting/events.md#the-place-resource-file)). `gameIdFileLoad` in `src/main/stageState.c` returns at once when that place is already the pending one, so the call costs little after the first frame. When the player then takes that exit, the resource file of the next place is already read.

`playerExitTriangleCheck()` (0x001BBA68) takes the exit. It reads the word at +0x6C4 of the player's actor, which the source names `groundAttribute`. That word is the attribute of the ground under the actor, the same word that `playerFrameUpdate` tests for the elevator floors and that `slotBehaviours.c` names `mapFlags`. When its high bits equal 0x100, the player stands on a triangle of kind code 0x100 + n, and the function looks for jump point n + 1.

1. When the point exists, bit 0x10 of `subFlags` is cleared and `placeChangeRequest` leaves for the place and entry of the point.
2. When it does not, bit 0x10 of `subFlags` is set.
3. When the player is not on an exit triangle, bit 0x10 is cleared.

The collision mesh of a map therefore marks its exits with kind codes 0x100 to 0x1FF, and the script connects exit n to a place with `jumpPos(n + 1, place, entry)`. This kind code range is not listed among the kind codes of [Maps and collision](maps-and-collision.md#kind-codes).

```mermaid
flowchart LR
    G["ground under the player<br/>actor +0x6C4"] --> K{"attribute & ~0xFF<br/>= 0x100?"}
    K -->|no| C0["subFlags 0x10 cleared"]
    K -->|yes| F["jumpPointFind(n + 1)"]
    F -->|found| CH["placeChangeRequest<br/>(place, entry)"]
    F -->|missing| C1["subFlags 0x10 set"]
```

### Temporary places

A temporary place is a place entered with a way back, such as the scene list of the `Evs_P` point. `sceneEnterWithReturn` in `src/main/optionsSceneReturn.c` stores the position, the place and the party, sets `LOOP_FLAG_SCENE_RETURN` and requests the change. `sceneReturnRestore` restores them and returns with `placeChangeToPosition`. The details are on [Events](../scripting/events.md#temporary-places).

## The warning effect

The field enemies can raise a warning: an enemy that has seen the player sets bit 8 of the flag word `flags34` of the enemy control block `gFieldAiWork` (also labelled `gFieldAiFlags`, 0x005A81B4). How the warning is raised and counted is described on [Field enemies](field-enemies.md#the-warning). The field side is in `src/main/gameLoop.c`.

`warningEffectUpdate()` (0x001BBBB8) runs in every frame of play. It copies the bit (`fieldAiWarningOn`) into `LOOP_FLAG_WARNING_EFFECT` (0x4). While the flag is set and no effect runs, it starts effect 0x10064024 with a default request and keeps the handle in `effectHandle` at +0x124 of the game loop block. When the flag is clear and an effect runs, it releases the effect and clears the handle. The effect is the visible and audible sign that enemies are alert.

`warningEffectRelease()` (0x001BBC68) clears the flag and releases the effect at once. It is called by the script native `warningOff` (handler `scriptWarningOff`), which then sets the warning counter to its argument when the argument is positive (`warningOffFramesSet`), and by `playerRebuild` when the leader changes.

```mermaid
flowchart LR
    E["enemy sees the player<br/>flags34 bit 8"] --> U["warningEffectUpdate"]
    U -->|"bit set, no handle"| S["start 0x10064024<br/>handle at +0x124"]
    U -->|"bit clear, handle"| R["release effect"]
    W["native warningOff"] --> X["warningEffectRelease"]
    X --> R
```

## Sound work buffers

The streamed voices of the sound library need work buffers in EE memory. `soundWorkSource(n, buffer, size)` assigns buffer `n` of four. The field sets them up in `soundWorkSourcesInit()` (0x001BB8C8), which the full reset and the return from the minigame call.

1. All four sources are cleared with `soundWorkSource(n, 0, 0)`.
2. The pool block with the tag 0xCF800000 is looked up. When it does not exist, a block of 0x100000 bytes (1 MiB) is allocated and tagged. When the allocation fails, the function returns 0.
3. Source 0 gets the start of the block with the size of `soundWorkBufferSize(7)`, and source 1 gets the rest from there with the size of `soundWorkBufferSize(8)`.

The tag keeps the block alive between places, because the pool release at the start of each place (`poolReleaseNonMatching(1, 0xCF000000, 0xFF000000)` in `gameSetupSceneMemory`) keeps the blocks whose tag starts with 0xCF. The sizes of the two buffers are given on [Memory](../architecture/memory.md#sound-work-buffers).

`soundWaitAndInitSlots()` (0x001BB988) runs at the end of the session. It resets the sound slots, waits with `xglSleep` until slot 0 and then slot 1 report the status 0, and clears the four sources.
## The minigame

`minigameRun()` (0x001BBEC8) runs the minigame of overlay 4 from the middle of a place. The script native `minigame` (`vmMinigame`) calls it. The function swaps overlays.

1. `xglCdLoadOverlay(4)` loads `OV04` at 0x00A80000, over the battle overlay.
2. `func_AA0C30` is called. At that address `OV04` has `minigameMainLoop` of `src/ov04/minigame_main.c`, which runs the whole minigame and returns when it ends ([The minigame](minigames/hakox.md)).
3. `xglCdLoadOverlay(2)` loads `OV02` again.
4. The frame is cleared, song 0 is selected and `soundWorkSourcesInit` sets up the sound buffers again.
5. `streamInstallPoll(1)` and `gameLoopLoadFirstStream(1)` reinstall the footstep bank and the map sound bank list of the place from IOP memory ([Audio](../architecture/audio.md#10-field-banks-and-the-scene-resource-list)).
6. `func_A85A20` is called. At that address `OV02` has `sceneSetupPair` of `src/ov02/scene_load.c`, which resets the scene script of the battle and its sound slot table.

The place itself stays in memory: its map, its units and its script are kept, and the script thread that called `minigame` continues after the native returns.

```mermaid
sequenceDiagram
    participant S as place script
    participant G as minigameRun
    participant CD as xglCdLoadOverlay
    participant M as OV04 minigameMainLoop
    participant B as OV02
    S->>G: native minigame
    G->>CD: load OV04 at 0xA80000
    G->>M: run
    M-->>G: done
    G->>CD: load OV02 at 0xA80000
    G->>G: clear frame, song 0, sound buffers
    G->>G: streamInstallPoll(1), gameLoopLoadFirstStream(1)
    G->>B: sceneSetupPair()
    G-->>S: return
```

## Calls into the battle overlay

The field code calls a few functions of `OV02` by their fixed addresses, because the battle overlay is always loaded during a session. The source keeps them as `func_` names with the address, and the address shows which function of `OV02` runs.

| Caller | Address | Function of `OV02` | Effect |
| --- | --- | --- | --- |
| `gameRuntimeFullReset` | 0x00A859A0 | `battleInit` | Resets the battle tables and loads the battle data and the unit entries |
| `gameRuntimeFullReset` | 0x00A9FF28 | `battleSendCommandAndWait` | Loads a file through the XC loader and waits for the disc |
| `minigameRun` | 0x00A85A20 | `sceneSetupPair` | Resets the battle scene script and the sound slot table |
| `terminalUpdate` (save point) | 0x00A83760 | `battleEntriesResetToMax` | Sets HP and EP of every party unit to the maximum |
| `playerHeldModelsAttach` | 0x00A982F0 | `battleEntrySlot` | Returns the battle entry of the character, which holds the resource keys of its child actors |
| `gameSetupSceneNatives` | 0x00A8E148 | `batNativesRegister` | Registers the script module `bat` and clears the battle music index |
| `gameSetupSceneNatives` | 0x00AB3218 | `sbRegisterNativeOwner` | Registers the script module `robo` |
| `gameLoopDebugPadUpdate` | 0x00A83D00 | `battleAlwaysEnabled` | Returns 1 and does nothing else |

`minigameRun` also calls 0x00AA0C30 while `OV04` is loaded, which is `minigameMainLoop`. The same address in `OV02` is a different function, so these calls are only correct while the right overlay is loaded.

## Data of the two files

| Name | Address | Size | Contents |
| --- | --- | --- | --- |
| `gGameLoopRuntimeStorage` | 0x003E46B0 | 8 bytes defined, 0x200 used | The game loop block. The definition in `src/main/gameLoop.c` covers its first 8 bytes, and the rest of the 0x200 bytes are other labels of the same memory |
| `gPreviousPlaceNumbers` | 0x003E46AC | 2 halfwords | The end place of a replay. It is halfword 2 of `gReplayRequest` (0x003E46A8), which the replay screen fills |
| `gProfileAiLabel` ... `gProfileObjLabel` | 0x0055096C to 0x0055098C | 7 pointers | The profile labels |
| `gTrapCount` | 0x003E4820 | halfword | +0x170 of the game loop block |
| `gPendingIntermission` | 0x003E4822 | 38 bytes | +0x172 of the game loop block |
| `gFirstStreamName` | 0x003E4848 | 24 bytes | +0x198 of the game loop block |
| `gEsEngineEffectTable` | 0x00531560 | 4 pairs | The engine sounds of the E.S. |
| `gSavePointModelIds` | 0x005315F0 | 4 words | The model ids of the save point family |
