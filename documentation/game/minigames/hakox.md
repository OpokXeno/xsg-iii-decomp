# HaKox, the OV04 minigame: start-up, screens, menus and loading

HaKox is the puzzle minigame of *Xenosaga Episode III*. Its full title in the released game is "HaKox!? Surrealistic Puzzle Action" and its Japanese name is "GeMix!?" (read like "gimmicks"). Up to four characters walk by themselves over a small three-dimensional board made of blocks, slopes and lifts. The player cannot steer them. The player presses the four face buttons to move the lifts of the board so that the walking characters reach the goal cells, and each stage asks for a number of arrivals. Characters that fall off the board are lost. One or two players can share the controller ports, and each of the four lifts can be given to either port. The game is reached from an arcade terminal. Its code and data live in their own overlay, `OV04.OVL`, which has nothing to do with the field or the battle engine.

This page describes the shell of the minigame: how the overlay starts and ends, the main loop, the screens (title, menus, character select, options, results, board editor menus), the message and text system that the screens use, the best records, the passwords of edited boards, the heads-up display, the background, the sound and voice calls and the loading screen. The board itself, its cell kinds, the rules of the walking characters, the stage scripts, the camera and the lifts are described on [HaKox board engine](hakox-engine.md).

[← Back to the overview](../../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/ov04/minigame_main.c` | Entry points, the main loop, the loading screen, the sound bank loader, one frame of play (`boardPlayUpdate`), the message table (text windows placed on actors or screen positions), the message log, the resource and sound file path tables, the spawn rate tables |
| `src/ov04/screen_modes.c` | Title delay, exit sequence, countdown, the title screen with its button display and cheat codes, the main menu, character select, the help menu |
| `src/ov04/menus.c` | The menu cursor, stage group and stage menus, the result, stage start, pause, test play pause, stage ready, options and board editor menus, title input, help pages, the password and notice screens, the button history, milestone checks |
| `src/ov04/options.c` | The saved option block: defaults, save and load, character and stage bitmaps, unlock groups |
| `src/ov04/password.c` | Board passwords: packing a board into bits, the glyph text with check characters, the reverse conversion, text wrapping helpers |
| `src/ov04/best_records.c` | Best times and best scores per stage and their text formatting |
| `src/ov04/hud.c` | The functions of the placed records (2D sprites), words written as sprites, the counter line, the timer, the combo digits and texts, the background net and its line drawing, the grid colour |
| `src/ov04/text_util.c` | Music start, line-break rules and small string helpers for two-byte text |
| `src/ov04/helpers.c` | The fade from black and the fade to black (sent through the scratchpad parameter block), colour scaling, the font resource getter |
| `src/ov04/cd_read.c` | The four CD read slots |
| `src/ov04/voice.c` | Sound starts with their per-frame limits, the voice lines of the four selected characters, the reward of a cleared world |
| `src/ov04/backgroundModel.c` | The change of the background model with its fade, sound and lights, the default lights |

The headers used by these files are `include/ov04/minigame_main.h`, `screen_modes.h`, `menus.h`, `options.h`, `option_state.h`, `password.h`, `best_records.h`, `hud.h`, `placed_record.h`, `text_util.h`, `helpers.h`, `cd_read.h`, `voice.h`, `backgroundModel.h`, `work_area.h`, `screen_mode_control.h`, `board.h`, `effect_record.h` and `main_calls.h`, all in `include/ov04/`.

## Names in the game and names in the code

| In the released game | In the code | Notes |
| --- | --- | --- |
| HaKox, "HaKox!? Surrealistic Puzzle Action", Japanese "GeMix!?" | `mg1` (directory prefix of every file), OV04, "HaKox" in a header comment | The directory `mg1` holds all minigame files on the disc |
| World (Beginner, Medium, Advanced, Expert, Extreme, Master) | stage group, `stageGroup`, `STAGE_GROUP_COUNT` | The code only knows groups of ten stages numbered from 0. Their names come from a data file |
| Stage | stage, board | The board of a stage is a `BoardImage` in `gBoardTable` |
| Gimmick (the movable blocks of the board) | lift, "gimmick" in two English log messages | Four lanes of lifts, one per face button |
| Characters that walk | moving actors, `MovingActorSlot`, "remaining characters" | Four at a time |
| Number of characters that must arrive | quota, `quota` | Shown as the last number of the counter line |
| Characters that can still appear | `characterStock` | A stock that falls by one per character and rises with combos, the first number of the counter line |
| Game menu, view mode | pause menu, stage ready screen | The stage ready screen lets the camera move freely while everything stands still |

The names in the right column are the identifiers of the source. The wiki names were taken from the Xeno Series Wiki page of HaKox.

## 1. How the overlay is entered and left

`OV04.OVL` is one of the three overlays that share the slot at `0x00A80000` ([Title and boot](../title-and-boot.md#2-the-overlays-and-the-title-loop)). A scene script that starts the minigame runs the native `minigame` of the runtime table, which calls `minigameRun()` in `src/main/gameLoop.c`. That function loads overlay 4, calls the function at `0x00AA0C30` and loads overlay 2 again when the call returns. The function at `0x00AA0C30` is `minigameMainLoop` of `src/ov04/minigame_main.c`. The function `minigameStart` at `0x00AA0C00`, the first function of `src/ov04/minigame_main.c`, sets up a memory pool and then calls the same loop. No call to it appears in the main program. It is described here because it shows the intended start-up.

`minigameStart` does these things:

1. `poolInit(0x00E00000, 0x01200000)` creates a memory pool of `0x01200000` bytes from `0x00E00000`.
2. `xglCdReadQueueClear()` empties the CD read queue.
3. `xcLoadTablesReset()` resets the tables of the packed file loader.
4. `minigameMainLoop()` runs until the player leaves.

The main program frees what it needs after the overlay returns. At the end of `minigameMainLoop` the overlay releases its own buffers, restores the packet buffers of the main program with `xglPacketInitDoubleBuffer(0xB00000, 0x180000, 50.0f)`, resets the fade, shuts the message system down with `messageSystemShutdown()` and stops the vibration state. When the player left with the soft reset chord (see [The main loop](#2-the-main-loop)), it also calls `gameAbortRequest()`, which sets bit 26 of the loop flags of the game loop runtime. The range of the pool reaches `0x02000000`, so it includes the area where the loop puts its own packet buffers (`0x01B00000`, see below). The files of this page do not show how the allocator keeps them apart.

### Memory used by the minigame

The minigame owns a fixed work area in main memory starting at `0x00980000`. The overlay does not allocate it. The pointers `gTransformPool`, `gPlacedRecordTable`, `gBoardTable` and the password buffers are initialized to fixed addresses inside it (`include/ov04/work_area.h`, the initialized data at the top of `src/ov04/minigame_main.c`).

```
0x00980000 +-----------------------------------------+
           | spareBoard           0x4000  gSpareBoard
0x00984000 +-----------------------------------------+
           | movingActorSlots     0xA80   the 4 walking characters
0x00984A80 +-----------------------------------------+
           | actorFiles           0x140
0x00984BC0 +-----------------------------------------+
           | transformPool        0xCFC0  gTransformPool (277 slots of 0xC0)
0x00991B80 +-----------------------------------------+
           | placedRecords        0x3F10  gPlacedRecordTable (126 records of 0x80)
0x00995A90 +-----------------------------------------+
           | boardTable           0x97CE0 gBoardTable (102 boards of 0x17D0)
0x00A2D770 +-----------------------------------------+
           | passwordData         0x120
0x00A2D890 +-----------------------------------------+
           | two password text buffers   2 x 0x230
0x00A2DCF0 | passwordText 0x230 | passwordTextCopy (0x00A2DF20)
           | wrappedPasswordText  (0x00A2E150)
           +-----------------------------------------+
```

The offsets in `work_area.h` are relative to `0x00980000`. The addresses above add that base to them. The size of the board table is `BOARD_COUNT` (102) boards of `0x17D0` bytes each.

Static data of the overlay follows the code. `gScreenModeControlStorage` (the `ScreenModeControl` block, `0x42F0` bytes) is at `0x00AA9320`, followed by the pointer `gWorldTable`, the option block `gOptionWords` (`0x00AAD620`, `0xF620` bytes), the four CD read slots `xglCdReadFileTable`, the text table pointers and the `gLoadedResources` array of 107 pointers.

```mermaid
flowchart TD
    A["Scene script native 'minigame'"] --> B["minigameRun()<br/>src/main/gameLoop.c"]
    B --> C["xglCdLoadOverlay(4)<br/>OV04 into 0x00A80000"]
    C --> D["minigameMainLoop()<br/>0x00AA0C30"]
    D --> E["loading screen,<br/>title, menus, play"]
    E -->|"screen mode 38"| F["free buffers,<br/>restore packet buffers,<br/>messageSystemShutdown"]
    F --> G["xglCdLoadOverlay(2)<br/>back to the battle overlay"]
    S["minigameStart 0x00AA0C00<br/>poolInit, queue clear, load tables reset"] -.-> D
```

## 2. The main loop

`minigameMainLoop` has two parts: preparation and the frame loop. The outer `do { } while` is left in the same pass as the inner one, because both end on screen mode 38 (`SCREEN_END`). The structure therefore runs once per visit of the overlay.

### Preparation

Before the first frame the loop does the following in this order.

1. It clears `gCheatCodesEnabled`. The cheat codes become usable again when a master code bit is stored in the option flags (`optionUnlocksUpdate`).
2. `xglPadSetRepeat(-1, 0xF00F, 5, 1)` gives both controller ports key repeat for the four direction buttons and L2, R2, L1, R1 (mask `0xF00F`) with a delay of 5 and an interval of 1 frame. The menus read the repeated bits through `PadData[0].repeated`.
3. `xglPacketInitDoubleBuffer(0x01B00000, 0x200000, 50.0f)` places the packet buffers of the minigame at `0x01B00000` with halves of `0x200000` bytes.
4. It resets the actor pool, the collision handle, the render lock, the culling map and the render input/output, clears the CD file table and the board with `boardClear(-1)`, and clears the 100 stage cache flags.
5. `optionStateLoad()` copies the saved option block from the save data (see [Option block and save image](#9-the-option-block-and-the-save-image)).
6. `messageSystemBegin()` starts the message system of the main program (the minigame uses its text windows, [Events](../../scripting/events.md)), `gsLetterboxFadeClear()` and `gsMenuDimFadeClear()` clear the two fade blocks, `soundLayoutModeSelect(3)` selects a song set and `soundEffectReturnSet(0x8000)` sets the master volume.
7. It empties the message log and the placed record table, loads sound bank 4 from file 0 (`soundBankLoad(4, 0, 0)`) and plays track 0 of sound bank 4 (`soundPlay(-1, 4, 0)`).
8. `loadingScreenRun()` reads all resources and the four selected characters ([The loading screen](#4-the-loading-screen)).
9. The dead zone of the four axes of both controller records (`PadData[0]` and `PadData[1]`) is set to 24.

Then comes the per-round set-up, which sets the draw state and four studios (cameras 0 and 1 of each studio are initialised, camera 0 ends in state 4), clears the screen state fields and sets the default camera. These default values are visible in the code. The board origin is (0, 0, 0). The camera focus is (9.5, 0, 9.5), its target is (9.5, 3.5, 9.5), the camera distance is 30 and the target pitch is -0.5 radians. The pitch is -0.7853982 (minus a quarter of pi) with a target of -0.5, the yaw is 0 with a target of 0.28, and the lift travel is 7. After that the round calls `messageLogInit`, `messageTableClear`, `actorTableReset`, `transformPoolInit`, `initPlacedRecordTable`, `Vibration_Stop`, `backgroundNetColorReset`, `boardLoadStageFile(0, 99)`, `boardModelsCreate(0)`, `backgroundNetReset`, `savedMenuCursorsClear`, `edgeBuffersReset`, `screenFadeFromBlack(60)` (a fade from black over 60 frames, see [Fades and overlays](#fades-and-overlays)), `soundWorkSource(0, 0xA2E392, soundWorkBufferSize(2))`, `poolBlockWalkReport()` and `screenModeClear()`. Board 99 is the board shown while the exit screen waits and also the first one drawn here. `screenModeClear` sets screen mode 0 and the countdown to 0, so the first screen is the title delay.

### One frame

The frame loop checks the controller chords, calls the function of the current screen mode, steps the shared systems and ends with `xglSleep()` (the frame wait of the main program). The order is the following.

1. Debug return to the title: with master code 1 active, SELECT held and START pressed on port 0 while L2 and R2 are held, the message slots are reset and the placed records 0 to 125 are faded out and a countdown of 10 frames starts.
2. Soft reset: when L1, R1 and SELECT are held and START is pressed (`PAD_SOFT_RESET`), the same reset and fade-out happen, the screen mode becomes 38 and the soft reset bit `0x100000` of the mode bits is set.
3. Photo mode: with master code 1 active, SELECT on port 1 toggles bit `0x100` of the option flags and shows "PHOTO MODE!" or "NORMAL MODE!". In photo mode the message table and the message log are not drawn.
4. Master code toggle: with L2 and R2 held, CROSS pressed and cheat codes enabled, master code 1 (debug) and master code 0 (retail) alternate. Switching to debug unlocks everything (`optionUnlocksUpdate(1)`) and shows "DEBUG MODE!", switching back shows "RETAIL MODE!". Both set the master code bit `0x8000` of the option flags, so the codes stay enabled at the next start.
5. In both master code states the loop clears bit 1 of the font flags and calls `stateExchangeOn()`.
6. `xglRenderLockClear`, `pxyEnableFlag8` and `voiceStartCountsReset` prepare the frame. The last one clears the counters that limit how often a voice starts (see [Voices and sounds](#11-voices-and-sounds)).
7. The screen function runs (table in [Screen modes](#3-screen-modes)).
8. Bit `0x20` of the mode bits is the camera lock indicator. When it turns on, placed record 106 shows an icon at (470, 32) with alpha 127. When it turns off, the record fades out. At frame 60 of the elapsed counter the records 26 to 41 (the stage title text) fade out.
9. The background wave grid appears over 60 frames. `backgroundEnabled` is -1 (counting down) or 1 (counting up), and the grid line delays use `backgroundFrame`.
10. The grid colour moves a twelfth of the way to its target every frame.
11. `boardLoadUpdate`, `lightSetApproachTarget`, `backgroundFadeUpdate` and `boardCameraUpdate` follow. In master code mode `debugDrawReset` runs too.
12. Drawing: `backgroundNetDraw`, `transformPoolUpdateDraw` (all board models), `actorTableUpdate`, `XenoActorDoit` and `XenoActorDisp` (the model system of [Actors](../../libraries/actors.md)), then `messageSystemStep`. The placed records are registered as the final packet callback `FINAL_PACKET_CALLBACK_PLACED_RECORDS` of the render state block, so they are drawn last on top of the scene.
13. `cdReadSlotsUpdate`, `messageLogUpdate`, `messageTableUpdate` and `cameraSyncMove` finish the frame. The mode bits are copied to `previousModeBits` and `frameParity` flips.

```mermaid
flowchart TD
    P["frame start"] --> C1["controller chords<br/>debug return, soft reset,<br/>photo mode, master code"]
    C1 --> V["voiceStartCountsReset"]
    V --> S{"screenMode"}
    S -->|"0..37"| F["screen function<br/>(table of screen modes)"]
    F --> B["background grid colour,<br/>boardLoadUpdate, lights,<br/>background fade, camera"]
    B --> D["draw: grid, board models,<br/>actors, XenoActor, movie step"]
    D --> U["cdReadSlotsUpdate,<br/>message log, message table"]
    U --> W["xglSleep"]
    W -->|"screenMode != 38"| P
    W -->|"screenMode == 38"| X["optionStateSave,<br/>sound slots reset,<br/>free buffers, leave"]
```

When the loop ends, `optionStateSave()` copies the option block back into the save data and `soundSlotsReset()` and `soundChannelsReset()` silence the sound slots. Then the outer loop condition fails and the buffers are freed: five model buffers and five motion buffers of the character select, and the 107 loaded resources.

## 3. Screen modes

Every screen of the minigame is a value of `ScreenModeControl.screenMode` (offset `0x16`). The main loop calls one function per frame for the current value. A screen is opened by an `...Open` function that shows its texts and sets the mode, and it is run by an `...Update` function that reads the controller and opens the next screen. The group menus and stage menus exist six times each, once for every screen they can be opened from, because the cancel button must return to that screen.

| Mode | Constant | Function run each frame | Meaning |
| ---: | --- | --- | --- |
| 0 | `SCREEN_TITLE_DELAY` | `screenTitleDelayTick` | Waits 60 ticks, then opens the title screen |
| 1 | `SCREEN_EXITING` | `screenExitUpdate` | The exit sequence: scales a random record each frame, loads board 99 at tick 90, fades records 0 to 125 at tick 135 and ends at tick 180 |
| 2 | `SCREEN_COUNTDOWN` | `screenCountdownTick` | A countdown of a given number of frames, then the title screen opens |
| 3 | `SCREEN_TITLE` | `titleScreenUpdate` | The title with a demo board behind it, the button display, the unlock announcements, the sound test and the cheat codes |
| 4 | `SCREEN_MAIN_MENU` | `mainMenuUpdate` | The main menu with seven entries |
| 5 | `SCREEN_HELP_MENU` | `helpMenuUpdate` | A menu of nine help topics |
| 6, 11, 15, 19, 28, 30 | `SCREEN_GROUP_MENU_FROM_MAIN`, `_FROM_PAUSE`, `_FROM_STAGE_START`, `_FROM_RESULT`, `_EDITOR_LOAD`, `_EDITOR_SAVE` | `stageGroupMenuUpdate` | The list of stage groups (worlds), opened from the main menu, the pause menu, the stage start menu, the result menu or the editor menu |
| 7, 12, 16, 20, 29, 31 | `SCREEN_STAGE_MENU_FROM_MAIN` and the same five suffixes | `stageMenuUpdate` | The ten stages of one group with their best records |
| 8 | none | none | A board change is running (`boardLoadStart` sets it, `boardLoadUpdate` finishes it) |
| 9 | `SCREEN_PLAY` | `boardPlayUpdate` | A stage is being played |
| 10 | `SCREEN_PAUSE_MENU` | `pauseMenuUpdate` | The pause menu |
| 13 | `SCREEN_STAGE_READY` | `stageReadyUpdate` | The ready screen shown before play and when START is pressed during play |
| 14 | `SCREEN_STAGE_START_MENU` | `stageStartMenuUpdate` | The menu shown after a stage is chosen or lost |
| 17 | `SCREEN_GAME_OVER` | `boardPlayUpdate` | No character is left |
| 18 | `SCREEN_RESULT_MENU` | `resultMenuUpdate` | The result menu |
| 21 | `SCREEN_STAGE_CLEAR` | `boardPlayUpdate` | The quota is met and the stage is cleared |
| 22 | `SCREEN_CHARACTER_SELECT` | `characterSelectUpdate` | Choice of the four characters |
| 23 | `SCREEN_OPTIONS` | `optionMenuUpdate` | The options screen |
| 25 | `SCREEN_EDITOR` | `boardEditorUpdate` | The board editor ([HaKox board engine](hakox-engine.md)) |
| 26 | `SCREEN_EDITOR_MENU` | `editorMenuUpdate` | The editor menu |
| 27 | `SCREEN_EDITOR_TOOLS_MENU` | `editorToolsMenuUpdate` | The editor tools menu |
| 32 | `SCREEN_PASSWORD` | `boardPasswordUpdate` | Shows the password of the edited board |
| 33 | `SCREEN_EDITOR_NOTICE` | `editorNoticeUpdate` | A notice text of the editor |
| 34 | `SCREEN_BOARD_TITLE_INPUT` | `boardTitleInputUpdate` | Entering the title of a board |
| 35 | `SCREEN_EDITOR_HELP` | `editorHelpUpdate` | The editor help pages |
| 36 | `SCREEN_HELP_PAGES` | `helpPagesUpdate` | The help pages opened from the pause menu |
| 37 | `SCREEN_MILESTONE` | `screenContinueOnButton` | A milestone text, continues on a button |
| 38 | `SCREEN_END` | none | The loop ends and the overlay returns |

The values 8 and 24 have no function in the switch. Mode 8 is the transition mode of a board change. Mode 24 is not used by any file of this page.

```mermaid
stateDiagram-v2
    [*] --> TitleDelay_0
    TitleDelay_0 --> Title_3: 60 ticks
    Title_3 --> MainMenu_4: START
    MainMenu_4 --> GroupMenu_6: Stage groups
    MainMenu_4 --> CharacterSelect_22
    MainMenu_4 --> Editor_25
    MainMenu_4 --> Options_23
    MainMenu_4 --> HelpMenu_5
    MainMenu_4 --> Title_3: Title or cancel
    MainMenu_4 --> Exiting_1: last entry
    GroupMenu_6 --> StageMenu_7
    StageMenu_7 --> Loading_8: stage chosen
    Loading_8 --> Ready_13: board grown
    Ready_13 --> Play_9: START
    Play_9 --> Ready_13: START
    Play_9 --> Pause_10: SELECT
    Pause_10 --> Play_9: continue
    Play_9 --> StageClear_21: quota met
    Play_9 --> GameOver_17: no character left
    GameOver_17 --> StageStart_14
    StageStart_14 --> Loading_8: play
    StageClear_21 --> Result_18: START
    Result_18 --> Loading_8: next stage
    Result_18 --> Milestone_37: milestone
    Milestone_37 --> Countdown_2: button
    Countdown_2 --> Title_3
    Exiting_1 --> End_38
    End_38 --> [*]
```

### The screen state block

All screens share one block, `ScreenModeControl`, at `0x00AA9320` (`include/ov04/screen_mode_control.h`, `0x42F0` bytes). The board engine uses it as well. The fields that the files of this page read or write are listed here.

| Offset | Type | Name | Meaning |
| ---: | --- | --- | --- |
| `0x0000` | int | `modeBits` | Bit flags of the current state (table below) |
| `0x0004` | int | `previousModeBits` | The bits of the last frame |
| `0x0008` | int | `elapsedFrames` | Frame counter, also the play timer |
| `0x000C` | int | `waveStep` | Step 0 to 31 of the wave of the title records |
| `0x0010` | int | `frameParity` | 0 and 1 in turn each frame |
| `0x0016` | s16 | `screenMode` | The current screen |
| `0x0018` | s16 | `returnScreenMode` | The screen a menu was opened from |
| `0x001A` | s16 | `countdownTicks` | Tick counter of the screen, -1 when a countdown has ended |
| `0x001C` | s16 | `inputDelayTicks` | Menu input waits while this is positive |
| `0x001E` | s16[2] | `resultRows` | Row of the new best time and best score on the result screen, -1 when none |
| `0x0026` | s16 | `unlockedStages` | Number of stage groups that are open |
| `0x0028` | s16 | `liftTravel` | Travel setting of lifts, 7 or 6 |
| `0x002A` | s16[11] | `menuTexts` | Message handles of the entries of the open menu, -1 after the last |
| `0x0042` | s16[10] | `optionValueTexts` | Message handles of the option values |
| `0x005C` | int[10] | `menuTextColors` | The colour each menu entry was shown with |
| `0x008E` | s16 | `selectedStageGroup` | Group chosen in a group menu |
| `0x0090` | s16 | `stageMenuCount` | Number of stages of that group |
| `0x0092` | s16 | `colorPulseFrame` | Phase 0 to 254 of the pulse of the selected entry |
| `0x0094` | s16 | `unlockStep` | Next announcement, 26 when all are done |
| `0x0098` | s16 | `menuColumn` | Column of the menu cursor |
| `0x009E` | s16 | `menuCursor` | Row of the menu cursor |
| `0x00A4` | s16 | `cancelButtons` | The pad bit that cancels (the opposite of the confirm button) |
| `0x00A6` | s16[11] | `savedMenuCursors` | The cursor each menu returns to |
| `0x00BC` | s16[32] | `buttonHistory` | The last 32 pressed buttons of the title screen, newest first |
| `0x00FC` | s16 | `soundTestHandle` | Voice of the playing sound test track |
| `0x00FE` | s16 | `boardLoadState` | 0 idle, 1 old board leaves, 2 swap, 3 new board grows, 4 done |
| `0x0102` | s16 | `loadStage` | The stage being loaded |
| `0x0104` | s16 | `loadMode` | 1 when the board is loaded to be played |
| `0x0120` | s16 | `fadeFrame` | Frame of the background fade, -1 when none |
| `0x0122` | s16 | `nextKind` | The next background model |
| `0x0124` | int | `soundHandle` | The sound tied to the background |
| `0x012A` | s16 | `music` | The playing music, -1 for none |
| `0x0138` | s16 | `messageLogNext` | The log line written next |
| `0x0190` | struct[8] | `messageLog` | The eight line records of the message log (`0x130` bytes each) |
| `0x0B30` | vector | `cameraFocus` | Camera focus, with `cameraFocusTarget` at `0x0B40` |
| `0x0B50` | f32 | `cameraDistance` | Camera distance, with pitch at `0x0B58` and yaw at `0x0B60` |
| `0x0B76` | s16 | `stageNumber` | The stage being played, 0 to 99 |
| `0x0B80` | vector | `boardOrigin` | World position of cell (0, 0, 0) |
| `0x2252` | s16 | `speedLevel` | 0 to 2, index of the speed tables |
| `0x2254` | s16[4] | `liftState` | State of each lift lane |
| `0x226C` | s16[4] | `liftPad` | Controller port of each lift lane |
| `0x2274` | s16 | `spawnDelayTicks` | Frames until the next character appears |
| `0x2276` | s16 | `comboCount` | Characters that reached the goal together |
| `0x2278` | s16 | `comboTimer` | Frames until the combo message, -1 when none |
| `0x227A` | s16 | `quota` | Final number of the counter line |
| `0x227C` | s16 | `progressCount` | Characters that arrived, capped at 9999 |
| `0x227E` | s16 | `characterStock` | The stock of characters, the first number of the counter line, 0 to 99 |
| `0x2280` | s16 | `spawnedCount` | Characters that have appeared |
| `0x2286` | s16[2] | `score` | Score of each lane group, capped at 10000 |
| `0x228A` | u16 | `demoButtons` | Buttons replayed or recorded by the stage script |
| `0x2290` | struct | `messageTable` | 32 text windows |
| `0x3B70` | f32[32] x4 | `textX`, `textY`, `textWidth`, `textHeight` | Rectangle of each message |
| `0x4250` | vector | `fadeColor` | Colour factor of the background fade |
| `0x4260` | ptr[5] | `modelBuffers` | Character model buffers |
| `0x4274` | ptr[5] | `motionBuffers` | Character motion buffers |
| `0x4288` | s8[100] | `stageCacheLoaded` | One flag per stage, 1 when its board is already in memory |

The bits of `modeBits`:

| Bit | Name or role |
| ---: | --- |
| `0x1` | `SCREEN_MODE_PAUSED`: the characters, lifts and transforms stand still |
| `0x2` | Set by `mainMenuUpdate` when the first main menu entry opens the group menu. No function of the overlay tests it or clears it, and only the reset of the whole word at the start of `minigameMainLoop` removes it, so the bit has no effect |
| `0x4` | `SCREEN_MODE_TEST_PLAY`: an edited board is being played from the editor |
| `0x8` | `SCREEN_MODE_SCRIPT_RUNNING`: a stage script is running, characters do not appear on their own |
| `0x10` | `SCREEN_MODE_DEMO_INPUT`: the pads are replaced by `demoButtons` |
| `0x20` | `SCREEN_MODE_CAMERA_INPUT_OFF`: the sticks do not move the camera |
| `0x40` | Set while the stage ready screen is open for a fresh stage, cleared when a stick moves or START is pressed |
| `0x100` | A demo board is shown (title and character select) |
| `0x200` | `SCREEN_MODE_TITLE_DEMO`: the title demo, voices of banks 0 and 1 are silent |
| `0x400` | `SCREEN_MODE_RECORDING`: the lane buttons are recorded into `demoButtons` |
| `0x1000` to `0x8000` | The four characters have played their appearance voice |
| `0x10000` | A stage was restarted, the camera moves to the board camera instead of jumping |
| `0x100000` | `SCREEN_MODE_SOFT_RESET`: the player left with the reset chord |
| `0x200000` | `SCREEN_MODE_LANES_SPLIT`: the lifts are split between two ports, the two scores count |
| `0x400000` | `SCREEN_MODE_FIRST_CLEAR`: this stage was cleared for the first time |
| `0x800000` | The exit sequence is running |
| `0x1000000` | `SCREEN_MODE_PLACING`: the editor is placing a lift target |
| `0x2000000` | `SCREEN_MODE_LOCKED`: set by the editor menus |
| `0x8000000` | `SCREEN_MODE_CAMERA_SNAPPING`: a direction press snaps the camera home |
| `0x10000000` | `SCREEN_MODE_SOUND_TEST`: the sound test of the title screen is active |

## 4. The loading screen

`loadingScreenRun` runs once before the first frame of the loop. It reads every file of the minigame from the disc, shows a loading text with a few moving sprites and plays small voice cues while the player waits. It uses the CD read queue of the main program and waits with `xglSleep` between checks, so the frame hooks of the render system keep running.

First it reads two files by themselves. The first is `mg1\xx\Message.Dat`. The characters `xx` are replaced by the language code of the console (`xglGetLanguageCode`), so every language has its own text file. The second is `mg1\xx\Picture.xtx`, the font texture of the minigame (`fontResourceGet` returns it). After the text file is in memory the four text table pointers are set and `stageTextTemplatesInit()` builds the stage title strings. Then the loop reads the rest in three sections.

| Section | Constant | What is read | Step per file |
| ---: | --- | --- | --- |
| 0 | `LOAD_SECTION_RESOURCES` | The 105 remaining entries of `gResourcePaths` (indices 2 to 106) | One file per pass, wait until the queue is empty |
| 1 | `LOAD_SECTION_CHARACTERS` | The four selected characters: model, motion and voice file | Three read slots at once |
| 2 | `LOAD_SECTION_STAGES` | The 100 stage files, only when the option flag `OPTION_STAGE_ONMEMORY` is set | One file per pass |

The table `gResourcePaths` has `RESOURCE_COUNT` (107) entries:

| Index | Path under `mg1\` | Use |
| ---: | --- | --- |
| 0 | `xx\Message.Dat` | The text table |
| 1 | `xx\Picture.xtx` | The font texture of the placed records |
| 2 | `com\Stage\World.Dat` | The world table, `WorldTable` (see below) |
| 3 to 106 | `com\ModelExt\<name>.pxy` and `<name>.txy` in pairs | 52 models with their textures, `RESOURCE_MODEL(kind)` is `3 + 2 * kind` and `RESOURCE_TEXTURE(kind)` is `4 + 2 * kind` |

The 52 model kinds are:

| Kind | Models |
| ---: | --- |
| 0 | `nulblock` |
| 1 to 7 | `brok_Ts01`, `brok_As01`, `brok_Bs01`, `brok_Cs01`, `brok_Ds01`, `brok_Es01`, `brok_Fs01` |
| 8 to 14 | The same seven letters with `s02` |
| 15 to 21 | The same seven letters with `t01` |
| 22 to 25 | `gimic02`, `gimic03`, `gimic01`, `gimic04` |
| 26 to 30 | `start01` to `start05` |
| 31 to 35 | `goal01` to `goal05` |
| 36 to 38 | `cursor`, `cursor01`, `cursor02` |
| 39 to 43 | `sym01` to `sym05` |
| 44 | `yajirusi` (Japanese for arrow, the marker shown at the camera focus on the ready screen) |
| 45 | `bgTt` |
| 46 to 51 | `bg01` to `bg06` |

The seven letters `T`, `A` to `F` are seven sets of cell models and `bgTt`, `bg01` to `bg06` are seven backgrounds. The board loader picks set `group + 1` and background `group + 1` for the stage groups 0 to 5 and the base set 0 for groups 7 and above (`boardLoadUpdate`, `boardSetCellModelVariant`). The background model kinds are 45 to 51 (`BACKGROUND_MODEL_BASE` is 45).

`World.Dat` is a small table of type `WorldTable` (`include/ov04/effect_record.h`). It holds the number of stages of each of the ten groups (`groupCounts` at offset `0x10`, ten s16 values) and the names of the groups (`groupTexts`, ten strings of `0x20` bytes at `0x38`, including the extra ninth entry used for the edited boards). The group menu shows these names. Another table of ten pairs of bytes at `0x24` is read by `board_play.c`: they are two-letter codes of the groups (TU, PZ, AT, TM, MZ, PN, QS, RC, ED, EX). Ten descriptions of 0x80 bytes follow at `0x178` (the byte layout is on [Game tables](../../formats/game-tables.md)).

### Characters

Every selected character needs three reads. `CHARACTER_FILES(index)` (`include/ov04/board.h`) gives a model file number and a motion file number for each of the 21 characters, and the third read is the voice file of the character, taken from `gSoundFilePaths[index + 1]`. The model goes into one of the five model buffers (`0x82000` bytes each), the motion into one of the five motion buffers (`0x10000` bytes each). Four buffers are in use and the fifth is spare, so that a new character can be loaded while the old model is still shown.

When the three reads of character `i` are done, `actorFilesLoad(i, -1, -1, 1)` registers its model and motion for the board engine and `soundBankLoad(10 + i, -1, 1)` installs the voice file as sound bank `10 + i` (see [Voices and sounds](#11-voices-and-sounds)). The bit of `modeBits` `0x1000` shifted by `i` (the appear voice bit) is cleared, so the character plays its appearance voice again.

The file `gSoundFilePaths` has 22 entries. Entry 0 is `mg1\com\Sound\system\MINI_SYS.dap` (system sounds) and entries 1 to 21 are voice files named `MINI_xxx.dat`, where `xxx` is a three letter abbreviation: `shi`, `jr`, `mom`, `zig`, `jin`, `cha`, `kos`, `kos` (listed twice, the second is the eighth character), `all`, `mat`, `ton`, `ham`, `hak`, `sco`, `miy`, `alb`, `hya`, `gai`, `can`, `mar`, `she`. The abbreviations match the characters of the series in the order Shion, Jr., MOMO, Ziggy, Jin, chaos, KOS-MOS, KOS-MOS (second version), Allen, Matthews, Tony, Hammer, the Professor ("hakase"), Scott, Miyuki, Albedo, the 100-Series, Gaignun, Canaan, Mary and Shelley. This reading comes from the file names and from the unlock groups of `optionUnlocksUpdate`. The text table holds the real names of the characters from entry `0x340`.

### The stage section

When the stage files are loaded, the path is built in a template `mg1\com\Stage\Stage_0000.BMP`. The digits at index 20, 21 and 23 are the hundreds, tens and units of the stage number and the digit at index 22 stays `0`. The file of stage 12 is therefore `Stage_0102.BMP` and the file of stage 99 is `Stage_0909.BMP`. The file is a bitmap picture: `STAGE_FILE_HEADER_SIZE` (`0x36`) bytes of header and `STAGE_FILE_PIXELS_SIZE` (`0x1B00`) bytes of pixels, which is a 48 by 48 picture at 3 bytes per pixel. The `BoardImage` of the stage follows at `STAGE_FILE_BOARD_OFFSET` (`0x1B36`). The loader reads the file into `gSpareBoard`, moves the board to the start of the buffer, copies it into `gBoardTable[stage + 2]` and sets `stageCacheLoaded[stage]`. Stages that are already cached are skipped, and so are stages whose file does not exist (`xglCdGetFileSize` is not positive). The ten boards of the editor group are copied into the table by `optionStateLoad` before this, so they count as cached. A voice line plays at the stage indices that are multiples of 45 (0, 45 and 90): `characterVoicePlay` with a character slot taken from a shuffled list of the four slots and a random line from 1 to 10 (see [Character voices](#character-voices)).

When the flag `OPTION_STAGE_ONMEMORY` is clear, section 2 is skipped. The boards are then read from the disc when a stage starts (`boardLoadStageFile`, which uses the same cache).

### What the screen shows

While it loads, the screen logs text entry `0x1BB` and shows the glyph record text `0x37B` ([Text and messages](#5-text-messages-and-placed-records)). Every frame a random placed record from 16 to 28 is rescaled (`Get_Rnd(0, 0)` always gives 0, so the test is always true). After 16 resources have been read, or in later sections, an announcement check runs every 30 frames. It walks `unlockStep` upward and shows the next text of the series that starts at entry `0x1BF`, but only when its condition holds: step 0 when the unlock-all flag `0x80` is clear, steps 1 and 2 when it is set, steps 3 and 4 when one group is open, then one step each for 2, 3, 4, 5 and 6 open groups, then the steps 10 to 14 again for 1 to 5 open groups, and every other step unconditionally. The loading screen walks the steps 0 to 24. Each announcement also plays a sound of bank 1, the gimmick sounds, with the track `20 - |20 - unlockStep|` held between 0 and 20, so the announcements run up the twenty gimmick sounds and back down. The loop ends when the last section is done, and `gWorldTable` is set to resource 2.

### The CD read slots

`src/ov04/cd_read.c` keeps four read slots in `xglCdReadFileTable`, each a `CdFileReadSlot`:

| Field | Meaning |
| --- | --- |
| `state` | 0 free, 1 requested, 2 in progress, 3 done |
| `result` | The buffer that holds the data after the read |
| `load` | An `XcLoadCommand` (channel, key, buffer, callback) for the packed file loader |
| `fileReadRecord` | A `CdFileRequest` with a path, used by slot 2 |

`cdReadSlotStart(slot, fileNumber, buffer)` fills a slot and sets the state to 1. Slots 0, 1 and 3 load by key through the packed file loader with `xcLoadFile` into the given buffer. The code also has a branch to `xcLoadToPool` for a missing buffer, but it tests the address of the buffer field instead of its value, so that branch is never taken. Slot 2 loads by path: its path is `gSoundFilePaths[fileNumber]` and the data goes to a pool block allocated by `xglCdReadRecordAllocate`. `cdReadSlotsUpdate` is called every frame. It starts a requested slot only when no slot is in progress, so the reads run one after another, and it marks a reading slot done when `xglCdReadQueuedCount(0)` is zero. The character select and the loading screen are the only users. `xglCdReadFileTableClear` empties the four slots.

```mermaid
stateDiagram-v2
    [*] --> Free
    Free --> Requested: cdReadSlotStart
    Requested --> InProgress: no other slot reading
    InProgress --> Done: queue empty
    Done --> Requested: cdReadSlotStart
```

```mermaid
flowchart TD
    L0["Message.Dat, Picture.xtx"] --> T["set text table pointers,<br/>stageTextTemplatesInit"]
    T --> S0["section 0<br/>resources 2 to 106"]
    S0 --> S1["section 1<br/>4 characters:<br/>model, motion, voice file"]
    S1 --> Q{"OPTION_STAGE_ONMEMORY"}
    Q -->|"set"| S2["section 2<br/>Stage_0000.BMP files<br/>into gBoardTable"]
    Q -->|"clear"| E["done"]
    S2 --> E
    E --> G["gWorldTable = World.Dat"]
```

## 5. Text, messages and placed records

The minigame draws text in two ways. A *message* is a text window of the message system of the main program (a `TextStep`, see [UI windows](../../libraries/ui-windows.md)) that can follow an actor, a board transform or a world position and that uses the fonts and text commands of [Fonts and text](../../libraries/fonts-and-text.md). A *placed record* is a sprite of a small texture atlas that moves, scales and fades by itself. Large decorated words such as the title and the counters are written as one placed record per letter.

### The text table

`Message.Dat` is loaded as the resource with index 0 and `loadingScreenRun` splits it into four arrays that all have 1024 entries.

| Offset in the file | Pointer | Type | Contents |
| ---: | --- | --- | --- |
| `0x0000` | `gTextOffsets` | int[1024] | Byte offset of each string inside the text area |
| `0x1000` | `gTextAlignments` | s16[1024] | Alignment of the message: 1 ends at x, 2 ends at x and at y, 3 ends at y |
| `0x1800` | `gTextDefaultX` | s16[1024] | Default x of the entry |
| `0x2000` | `gTextDefaultY` | s16[1024] | Default y of the entry |
| `0x2800` | `gTextData` | bytes | The strings |

The string of entry `n` is `TEXT_ENTRY(n)`, the address `gTextData + gTextOffsets[n]`. The code uses entries up to `0x3A4`. A default x or y below -1022 means that the entry has no default. A default x of -2048 centres the message on the 512 pixel wide screen, a case that no entry of `Message.Dat` uses. The strings are two-byte text with the text commands of the font system. The result texts in `src/ov04/menus.c` show the form: they start with `<s0>$prop1;$xx3,12;$xx7,1;$han1;$zoom16,16;` and contain `\n` for line breaks.

The entries whose roles are visible in the code are these.

| Entries | Use |
| --- | --- |
| `99` + stage number | Title of a stage (`stageMenuOpen`, the log line when a stage starts) |
| `0xC7` + stage number | Description of a stage, the popup of the first column of the stage menu |
| `0x12B` + stage number | A second text per stage. The start menu shows an extra entry for it unless it starts with `N`. The default of a board without a hint is `NoHint!`, so the text is the hint of the stage |
| `0x18F` to `0x1A2` | Popups of the group menu |
| `0x1A3` to `0x1B1` | Pages of the help screens |
| `0x1BB` | Log line of the loading screen |
| `0x1BF` and following | Unlock announcements |
| `0x1D9` plus 0 to 28 | A random line, added to the log when SELECT is pressed on the title screen or the ready screen |
| `0x219` to `0x232` | Board editor messages (board engine) |
| `0x233` to `0x238` | Log lines of the cheat codes |
| `0x23E` to `0x24A` | Progress milestone texts (100, 200, ..., 1000, 3000, 5000, 9999) |
| `0x24B` | The glyph table of the password text (256 entries of 4 bytes) |
| `0x24C` | The text of the editor notice screen |
| `0x24D` | The list of characters that may not start a line |
| `0x25A` to `0x260` | Main menu entries |
| `0x261` to `0x267` | Main menu popups |
| `0x268` to `0x26D` | Character select texts |
| `0x26E` | Title of the group menu |
| `0x270` to `0x279` | Help menu title and nine entries, popups from `0x27A` |
| `0x283` to `0x28C` | Result menu |
| `0x28D` to `0x294` | Stage start menu and popups |
| `0x295` to `0x2AE` | Pause menu and test play pause menu, with popups |
| `0x2AF` to `0x2D3` | Options screen: title, ten entries, popups, values |
| `0x2D4` to `0x2F7` | Editor menu, editor tools menu and their popups |
| `0x2F8` to `0x300` | Title input, editor help, password and notice screens |
| `0x30A` and `0x303` to `0x309` | Milestone texts |
| `0x30B` plus 0 to 52 | Names of the 53 sound test tracks |
| `0x340` plus character | Names of the 21 characters |
| `0x36A` to `0x375` | The two texts passed to the movie routine for the reward of each world |
| `0x37A` to `0x3A4` | Words written with placed records: title, counters, combo messages, milestone banners |

### Messages

The message table is the `MessageTable` of the screen state block (offset `0x2290`):

| Offset | Type | Name | Meaning |
| ---: | --- | --- | --- |
| `0x2290` | `MessageStep`[32] | `messages` | The text window of each slot, `0xB0` bytes each |
| `0x3890` | s8[32] | `messageActive` | 1 while the slot is in use |
| `0x38B0` | s16[32] | `messageKind` | The group of the message |
| `0x38F0` | s16[32] | `messageActor` | The walking character it follows, -1 for none |
| `0x3930` | s16[32] | `messageTransform` | The board transform it follows, -1 for none |
| `0x3970` | vector[32] | `messagePosition` | A world position (w = 1) or a screen position (w = 2) |

`messageShow(text, kind, x, y, actor, transform, world, screen, scale, flags, color)` takes the first free slot (32 in all, -1 is returned when all are in use). It creates a text step with default values, sets the base scale and, when the colour is not -1, the first colour tag. The default colour for -1 is `0x6C2F4F5F`. The flag bits are: 1 gives the text step the flags `0x300`, 2 selects the blend mode 1 and 4 centres the message horizontally. When no actor, transform or position is given, the step gets flag 2 (a fixed screen message). A given screen position adds the step flag `0x400`. The size of the message is measured and stored in `textWidth` and `textHeight`.

`messageShowEntry(entry, ...)` shows `TEXT_ENTRY(entry)` with the default position of the entry replacing x and y, and with the alignment of the entry applied after the measure: alignment 1 moves it left by its width, alignment 2 moves it left and up by its size, alignment 3 moves it up by its height. A default x of -2048 centres it instead.

`messageTableUpdate` runs once per frame and skips everything in photo mode. For each slot it picks the position in this order. A message that follows a walking character sits above its model (the actor position plus the half height `extent.y`). A message with a transform follows the position of that transform in the pool. A world position or a screen position is used as given. Then the rectangle `textX`, `textY` plus the width and height is set and the text step is updated.

`messageCloseKind(kind)` closes all active messages of a kind and `messageFindKind(kind)` returns the first one. Both scan 33 entries, which is one past the table. `messageSlotsReset(slot)` closes one slot, or all 32 for -1. The kinds used by the files of this page are the following.

| Kind | Screen |
| ---: | --- |
| 1 | Main menu |
| 2 | Pause menu |
| 3 | Options screen values |
| 4 | Result menu |
| 5 | Stage start menu |
| 6 | Editor menu |
| 7 | Editor tools menu |
| 8 | Stage group menu |
| 9 | Stage menu |
| 10 | Password screen |
| 11 | Editor notice and title input |
| 12 | Popup texts beside the cursor |
| 13 | Options popup and character select label |
| 14, 15, 16 | Help menu entries, title and popups |
| 17, 18, 21 | Texts shown by the board files, closed when a menu replaces the play screen |
| 19 | Character select |
| 22, 23, 24 | Editor help |
| 25, 26 | Help pages |
| 29 | Texts of the stage scripts (`MESSAGE_KIND_SCRIPT` of `src/ov04/board_script.c`), closed when the stage is left |
| 30 | The lift pad legend of the ready screen |
| 33 | Milestone texts |

### The message log

The message log keeps up to eight short lines and shows the newest four at the lower left of the screen: the name of the stage, hints, unlock announcements, progress milestones and the replies to cheat codes. Each line has a `MessageLogLine` (`0x130` bytes) in the array `messageLog`.

`messageLogAdd(text)` ignores empty text. It stores the text, cuts it at the first backslash (so only the first line of a text with `\n` is shown), and builds a text step with base scale 4 and the colour tag `0x6C3F3F5F`. The new line enters at row 3 and the older lines move up by one row each. Moving takes `MESSAGE_LOG_ROW_FRAMES` (8) frames and the line scales in over `MESSAGE_LOG_SCALE_FRAMES` (30) frames with a parabolic curve (`Get_ParaboraValue`). The next free line is `messageLogNext`, advanced modulo 8. Then `messageLogDefaultsSet` sets the timer to `MESSAGE_LOG_TIMER_FRAMES` (300 frames) and the target position to (8, 408).

`messageLogUpdate` moves the position, the scale (`messageLogScale`, 3 at start and 1 at rest) and the rows by approach steps (an eighth of the distance for the position, a quarter for the scale). When the timer runs out the target y becomes 512, which moves the log off the screen. A line whose row has scrolled out of the visible rows is freed. The remaining lines are laid out from the newest line upward at 30 pixels per row times the scale. Lines that touch the top fade through a secondary scale.

The log is drawn only when bit `0x200` of the option flags is set. Bit `0x400` dims it (`0x363F3F5F` instead of `0x6C3F3F5F`). These two bits are the three settings of the sixth option ([The options screen](#the-options-screen)).

### Placed records

`gPlacedRecordTable` has `PLACED_RECORD_COUNT` (126) records of `0x80` bytes. A record is a sprite of one kind (its image is an entry of `gRecordImages`: u, v, width, height and palette in the font texture) that approaches a target position, scale, alpha and colour by a speed for each value.

| Offset | Type | Name | Meaning |
| ---: | --- | --- | --- |
| `0x00` | s16 | `kind` | Sprite kind, -1 for an empty record |
| `0x04` | f32 | `currentX` | Position |
| `0x08` | f32 | `currentY` | |
| `0x10` | f32 | `targetX` | Target position |
| `0x14` | f32 | `targetY` | |
| `0x18` | f32 | `speedX` | Approach speed |
| `0x1C` | f32 | `speedY` | |
| `0x20` | s16 | `alpha` | Current alpha, approaches `targetAlpha` (or 0 while fading out) |
| `0x24` | f32 | `targetAlpha` | |
| `0x28` | f32 | `alphaSpeed` | |
| `0x2C` | f32 | `pulseScale` | Current scale |
| `0x30` | f32 | `targetPulseScale` | Target scale |
| `0x34` | f32 | `pulseScaleSpeed` | |
| `0x40` | vector | `color` | Current colour |
| `0x50` | vector | `targetColor` | Target colour |
| `0x60` | vector | `colorSpeed` | Colour speed |
| `0x70` | s16 | `fadeFrames` | Frames of the fade-out, -1 when it is not fading |
| `0x72` | s16 | `lifetime` | Frames before the record disappears, -1 for no limit |
| `0x74` | int | `depth` | Depth of the sprite |

The functions of `src/ov04/hud.c` that set the fields are:

| Function | Effect |
| --- | --- |
| `initPlacedRecordTable` | Empties all 126 records (kind -1, position 0, fade -1) |
| `placedRecordSetup(record, kind, x, y, scale, alpha, lifetime)` | Creates a sprite: position and target at (x, y), speeds 2, colour 128, no fade |
| `placedRecordSetTarget(record, x, y, speedX, speedY)` | Moves toward a target position |
| `placedRecordSetScale(record, scale, speed)` | Scales toward a target |
| `placedRecordSetAlpha(record, alpha, speed)` | Fades toward a target alpha |
| `placedRecordSetColor(record, r, g, b, a, speed)` | Sets the target colour. With speed 0 the current colour jumps to it |
| `placedRecordClearRange(first, last)` | Empties a range at once |
| `placedRecordFadeOutRange(first, last)` | Starts the fade-out of 8 frames (`PLACED_RECORD_FADE_FRAMES`) on every used record of the range |

The records are a shared pool, and each screen uses a range of it. The ranges that these files show:

| Records | Use |
| --- | --- |
| 0 to 14 | The fifteen title records. The stage menu uses 0 to 9 as the markers of its rows and the title input uses record 0 as its cursor and 1 to 8 for the typed characters |
| 16 to 25 | Sprites that drift behind the main menu and the loading screen (16 to 28) |
| 16 to 57 | The 14 by 3 character grid of the title input |
| 26 to 41 | The stage number text shown when a stage starts |
| 42 to 73 | Large words: title text, "READY" style texts, cheat messages, the markers of the group menu (42 to 51) |
| 74 to 82 | Sprites that drift on the ready screen, faded when play starts |
| 84 to 101 | The replies to the cheat codes on the title (from 84), the combo digits (86 to 93) and the combo message (from 91) |
| 102 to 104 | The text "+NN" of a combo |
| 106 | The camera lock icon |
| 107 to 116 | The counter line |
| 117 to 125 | The timer line |

### Words made of records

`recordTextShow(text, firstRecord, x, y, glyphWidth, scale, glyphSet, lifetime)` writes a string with one record per glyph, from `firstRecord` upward. Each glyph starts at a random position (x from 0 to 512, y from 0 to 488), flies to its place with speed 8 and fades in. The kind of the glyph is a fixed function of the character:

| Character | Glyph kind |
| --- | --- |
| `A` to `Z` | The ASCII code minus 55, so 10 to 35 |
| `0` to `9` | 36 to 45 in glyph set 0, 55 to 64 in any other set |
| `-`, `/`, `.`, `!`, `?`, `(`, `)`, `>` | 46, 47, 49, 50, 51, 52, 53, 54 |
| `:` | 48 in set 0, 65 otherwise |
| `+`, `*` | 66, 72 |
| space | No record, x advances |

Any other character makes the function call `exit(1)`. `recordTextShowEntry` does the same for a text table entry, using its default position or centring it (x is then `(512 - width * (length - 1)) / 2`). The two digit sets are two fonts in the atlas: the big digits of the counter and the small digits of the timer.

## 6. The title screen

The title screen is the hub of the minigame. The player returns to it after the loading screen, after a milestone, after the exit of a menu and after the debug return chord. It shows a logo built from fifteen sprites, a demo board on which one character walks and pushes gimmicks by itself, a row of sprites that light up when buttons are pressed, and the message log. Behind this simple surface the same screen also hosts the sound test and reads the cheat codes.

The whole screen is run by one function, `titleScreenUpdate` in `src/ov04/screen_modes.c`. It is the complete per-frame update of the title (mode 3). Its opening counterpart is `titleScreenOpen`.

### Opening the title

The first screen after loading is the title delay. `screenModeClear` leaves the mode at 0, and `screenTitleDelayTick` counts 60 ticks and then calls `titleScreenOpen`. Every other path back to the title calls `titleScreenOpen` directly: the main menu (entry 5 or cancel), the pause menu, the result menu, the stage start menu and the countdown of mode 2.

`titleScreenOpen` runs these steps in order:

1. It closes the messages of kinds 18, 21 and 29 (texts of the board files and of the stage scripts).
2. It fades out the placed records 74 to 83, 42 to 73 and 107 to 125, which removes the HUD and any big words still on screen.
3. It clears the button history, switches the black bands of fade block A off (`gsLetterboxFadeSet(0)`) and resets the music slot (`soundDefaultSlotReset`), so the stage music fades away.
4. It places the fifteen logo records. Records 0 to 6 use sprite kind 9, records 7 to 14 use the kinds 0, 1, 2, 3, 5, 6, 7 and 8. Every record starts at scale 4 at a random place (x from -256 to 768, y from -128 to 640), shrinks to scale 1 with speed 8 and fades to alpha 128 with a random speed from 4 to 32. The result is a logo whose pieces fly in from outside the screen at different speeds.
5. It writes the record text `0x37A` at record 42, at (40, 320) with a glyph width of 24 and scale 0.75.
6. It empties the message log (`messageLogInit`), plays sound 3 of bank 2, sets the mode to 3 and clears the sound test bit, `countdownTicks`, `unlockStep` and `waveStep`.

The fifteen logo targets are fixed numbers:

| Record | Target | Record | Target | Record | Target |
| ---: | --- | ---: | --- | ---: | --- |
| 0 | (165, 150) | 5 | (390, 213) | 10 | (298, 174) |
| 1 | (120, 171) | 6 | (345, 234) | 11 | (375, 172) |
| 2 | (210, 171) | 7 | (54, 172) | 12 | (422, 172) |
| 3 | (255, 192) | 8 | (139, 172) | 13 | (472, 172) |
| 4 | (300, 213) | 9 | (219, 172) | 14 | (370, 203) |

The images come from the font texture `Picture.xtx` (see [2D sprites](hakox-engine.md#2d-sprites) for the image table `gRecordImages`). Kind 9 is a grey cube of 95 by 96 pixels drawn with white edges. Records 0 to 6 place seven of these cubes 45 pixels apart across and 21 pixels apart down, so they join into a row of blocks seen from above at an angle. Kinds 0, 1, 2, 3, 5, 6 and 7 are the letters H, a, K, o, x, ! and ? drawn as grids of small squares, and records 7 to 13 set them on one line at y 172 to 174 from x 54 to 472, so the line reads "HaKox!?" in front of the blocks. Record 14 uses kind 8, a bar of 256 by 10 pixels with the words "SURREALISTIC PUZZLE ACTION", and sits under the right half of the name. The records are drawn in their order, so the letters and the bar cover the cubes.

### The first sixty ticks

While `countdownTicks` is not negative, the title counts it up and waits for the logo to settle. Two things happen in this phase:

- At tick 10, one of the four selected characters says a line: `characterVoicePlay(Get_Rnd(0, 3), 1)` plays voice 1 of a random character slot (see [Voices and sounds](#11-voices-and-sounds)).
- At tick 60, the demo board loads with `boardLoadStart(intMaxCapped(unlockedStages, 1, 6) + 92, 1)`. The value is the number of open worlds held between 1 and 6, so stage 93 is shown with one open world and stage 98 with six. The mode bits `0x300` are set (demo board and title demo), `countdownTicks` becomes -1 and the colours of the logo are chosen.

The colours come from a random one of the eight triples of `gWaveColorPatterns`:

| Pattern | Red | Green | Blue |
| ---: | ---: | ---: | ---: |
| 0 | 128 | 64 | 64 |
| 1 | 64 | 128 | 64 |
| 2 | 64 | 64 | 128 |
| 3 | 128 | 128 | 64 |
| 4 | 128 | 64 | 128 |
| 5 | 64 | 128 | 128 |
| 6 | 128 | 96 | 64 |
| 7 | 96 | 128 | 64 |

The colour target of record `i` is `160 - (160 - pattern) * i / 15` for each channel, so record 0 stays almost white (160) and the later records come closer to the pattern colour. The logo thus shades from white into one tint, and the tint changes every time the title opens.

### Every frame after that

Once the countdown is -1, each frame of mode 3 does the following:

- **The wave.** `waveStep` counts 0 to 31 and wraps. Record 10 follows the arc `Get_ParaboraValue(174, 174, waveStep, 32, -64)` in y. The function of `src/ov04/get.c` returns a straight line from the first value to the second plus a parabola of the given height that is 0 at both ends and full at the middle, so record 10 rises 64 pixels above its place and falls back once every 32 frames. Its scale moves between 0.9 and 1.0 in the same rhythm. Two random records of 42 to 58 are scaled at random every frame, which makes the title text tremble.
- **The demo board.** `boardLiftsUpdate` runs the gimmick lanes of the demo board (see [Lanes](hakox-engine.md#lanes)). The character on the board walks, and the recorded or scripted lane buttons move the gimmicks, so the board plays by itself.
- **The announcements.** Every 120 frames the next unlock announcement could be shown with the rules of the loading screen ([What the screen shows](#what-the-screen-shows)), over 26 steps, with steps 0 to 9 conditional and the later ones unconditional. The block runs only while the sound test bit is set, and the code that sets that bit also sets `unlockStep` to 26, the end of the series. The announcements of the title screen therefore never appear in play, and only the loading screen shows them.
- **A remark.** SELECT on port 0 adds a random remark (text `0x1D9` plus 0 to 28) to the log and sets `unlockStep` to 26.
- **The button display.** Every button pressed on a pad makes a logo record pulse in scale. Triangle, cross, square, circle, up, down, left, right, L1, L2, R1, R2 and SELECT of port 0 pulse the records 0 to 12 in that order, and the same buttons of port 1 pulse the records 2 to 14. Two players pressing buttons at the same time thus make the whole logo jump.
- **The button history.** Ten buttons of port 0 are pushed into the history of the cheat codes: triangle, cross, square, circle, up, down, L1, R1, R2 and SELECT. Left, right and L2 are not recorded.
- **The sound test**, while it is active (below).
- **START.** START opens the main menu (`mainMenuOpen`) and fades out the logo records 0 to 14 and the texts 42 to 73.

The sequence of the screen is shown in the following diagram.

```mermaid
sequenceDiagram
    participant O as titleScreenOpen
    participant T as title frame (mode 3)
    participant B as board engine
    participant S as sound
    O->>T: 15 logo records fly in,<br/>text 0x37A, sound bank 2 track 3
    T->>S: tick 10: voice 1 of a random character
    T->>B: tick 60: boardLoadStart(92 + worlds, 1)
    T->>T: colour pattern chosen,<br/>countdown -1
    loop every frame
        T->>T: wave on record 10,<br/>random scale of 42..58
        T->>B: boardLiftsUpdate
        T->>T: button records pulse,<br/>history push, code check
    end
    T->>O: START: mainMenuOpen
```

### The button history and the cheat codes

`buttonHistoryPush` (`src/ov04/menus.c`) shifts the 32 entries of `buttonHistory` by one and puts the new button first. `buttonHistoryMatches(code)` compares the code string, read from its last character backwards, with the history, read from the newest entry. A code is thus typed in the order in which it is written. The characters of a code stand for buttons:

| Character | Button |
| --- | --- |
| `L` | L1 |
| `R` | R1 |
| `U` | up |
| `D` | down |
| `Z` | R2 |
| `S` | SELECT |
| `8` | triangle |
| `2` | cross |
| `4` | square |
| `6` | circle |
| any other character | one entry that matches any button |

The digits follow a numeric keypad laid over the face buttons: 8 is the top button, 2 the bottom one, 4 the left one and 6 the right one. The codes are checked only on a frame in which a button was pressed and only while `gCheatCodesEnabled` is 1. The main loop clears that flag at every start, and `optionUnlocksUpdate` sets it again when the master code bit `0x8000` is stored in the option flags. On a fresh save no code works, and neither does the L2 + R2 + CROSS chord of [the main loop](#one-frame), which tests the same flag. The bit is first set by a pattern of gimmicks drawn in the board editor (see [The master code](hakox-engine.md#the-master-code)). `optionUnlocksUpdate` runs once per visit, inside `optionStateLoad`, so the codes become usable at the next visit after the pattern was drawn.

Each code answers with a record text at record 84, a voice line of one of the selected characters and, for most codes, a line in the message log:

| Code | Record text | Voice | Log | Effect |
| --- | --- | --- | --- | --- |
| `LRLRLR88224466Z` | "FREE ALL STAGE!" | slot 0, line 3 | `0x236` | `unlockedStages` becomes 6 for this visit |
| `UDLR8246Z` | "NOW SOUND TEST!" | slot 0, line 4 | `0x233`, then the first track name `0x30B` | Sets the sound test bit `0x10000000` and `unlockStep` 26 |
| `4646LRLR4646LRLRZ` | "EDIT UNLIMITED!" or "EDIT LIMITED!" | slot 1, line 1 or 2 | `0x237` or `0x238` | Toggles option flag `0x4000` |
| `UUDDLRLR62` | "SECRET STAGE!" | slot 1, line 7 | none | `unlockedStages` becomes `intMaxCapped(unlockedStages, 0, 8)` |
| `2648LLLLRRRRZ` | "STAGE ONMEMORY!" or "STAGE RAPIDLOAD!" | slot 0, line 5 or slot 1, line 6 | `0x235` or `0x234` | Toggles option flag `0x2000` |
| `882264U8U4U2U6D8D4D2D6LRZLRZ` | "MASTER CODE ON!" | slot 0, line 5 | none | Master code 1, master code bit, everything unlocked |

The editor flag `0x4000` lets the editor accept a placement after it has shown a warning (see [The board editor](hakox-engine.md#the-board-editor)). The stage flag `0x2000` decides whether the loading screen reads all 100 stage files at start-up (ONMEMORY) or whether a stage is read when it is chosen (RAPIDLOAD).

The SECRET STAGE code can only lower the number of open worlds. `intMaxCapped(a, b, c)` returns the larger of `a` and `b`, capped at `c`, so the result is never above the current value. It matters only when everything is unlocked (`unlockedStages` 10): the code then brings the value to 8, and 8 is the only value with which the group menu lists eight worlds, the six normal ones and the two extra groups 6 and 7 (see [The stage group menu](#the-stage-group-menu)).

```mermaid
flowchart TD
    P["button pressed on port 0"] --> H["buttonHistoryPush<br/>newest entry first"]
    H --> E{"gCheatCodesEnabled == 1?"}
    E -->|no| X["no code check"]
    E -->|yes| M["buttonHistoryMatches<br/>for each of the six codes"]
    M -->|"FREE ALL"| A["unlockedStages = 6"]
    M -->|"SOUND TEST"| ST["sound test bit,<br/>unlockStep = 26"]
    M -->|"EDIT"| ED["toggle 0x4000"]
    M -->|"SECRET"| SE["unlockedStages capped at 8"]
    M -->|"STAGE"| SG["toggle 0x2000"]
    M -->|"MASTER"| MC["master code 1,<br/>0x8000, unlock all"]
```

### The sound test

The sound test adds control of the voices to the title and leaves the rest of the screen as it is. While the bit `0x10000000` is set, up and down move `menuCursor` through 53 entries (wrapping at both ends) and add the name of the entry (text `0x30B` plus the cursor) to the log.

The 53 entries come from one table of 54 pairs that the source splits into two arrays, `gSoundTestTracks` (22 pairs) and `gVoiceTrackPairs` (32 pairs) which follows it in memory. A pair is a bank and a track for `voicePlay`:

| Entries | Bank | Tracks | What they are |
| --- | --- | --- | --- |
| 0 to 5 | 0 | 1 to 6 | Board sounds |
| 6 | 3 | 5 | A character dropping through the background net |
| 7 to 12 | 0 | 7 to 12 | Board sounds (goals and combos) |
| 13 to 32 | 1 | 1 to 20 | Gimmick sounds |
| 33 to 38 | 2 | 1 to 6 | Jingles |
| 39 to 42 | 3 | 1 to 4 | Title input sounds |
| 43 to 52 | -1 | 1 to 10 | Character voice lines |
| (53) | 0 | 0 | End of the table, never reached |

For the entries 0 to 42, circle or cross starts the pair and stores the handle in `soundTestHandle`, and triangle or square stops it. For the entries 43 to 52 the four face buttons choose the character slot instead: circle, cross, triangle and square play line `cursor - 42` of slot 0, 1, 2 and 3 with `characterVoicePlay`. The sound test thus plays every sound of the minigame and every voice line of the four characters selected at the time.

## 7. Main menu, character select and help

### The main menu

`mainMenuOpen` (mode 4) first closes the messages of kinds 19 and 13 (left over from the character select) and fades the records 107 to 125. It writes the record text `0x37C` at record 16, at (32, 64), and shows seven entries, text `0x25A` to `0x260`, at x 48 and y 100 plus 40 per entry. The first entry is drawn in `0x80272F5F`, the middle five in `0x802F4F5F` and the last in `0x808F5F00`, so the first and last entries stand out from the rest. The second fade block is switched on (`gsMenuDimFadeSet(1)`), which dims the scene behind the menu (see [Fades and overlays](#fades-and-overlays)).

Each frame `mainMenuUpdate` hides the transform slots 0, 1 and 3 of the 3D pool (the editor cursor, its preview and the axis model), clears mode bit `0x20` so the camera follows the sticks again, and calls `menuCursorUpdate(…, 1, 7, 1)`: one column, seven rows, cancel allowed. When the cursor moves, the popup text `0x261` plus the row appears to the right of the entry, at the screen position (text x + width - 20, row × 40 + 120).

| Entry | Effect |
| ---: | --- |
| 0 | `stageGroupMenuOpen(6)`: the stage group menu. Mode bit `0x2` is set |
| 1 | `characterSelectOpen` |
| 2 | `boardEditorOpen(1)`: the board editor with the message log restarted |
| 3 | `optionMenuOpen` |
| 4 | `helpMenuOpen` |
| 5 and cancel | `titleScreenOpen` |
| 6 | `exitSequenceStart`: the exit sequence (mode 1) |

Every choice at or above -1 closes the texts of kinds 0, 1 and 12 and fades the records 16 to 25, the drifting sprites behind the menu.

### Leaving the minigame

`exitSequenceStart` starts the exit sequence. It resets all messages, sets the log scale target to 0 (the log shrinks away), writes the record text `0x380` at record 42, at (32, 320), sets mode 1 and sets mode bit `0x800000`. That bit keeps the board change from installing a world background (see [Starting a stage](#starting-a-stage)).

`screenExitUpdate` then counts ticks:

| Tick | What happens |
| ---: | --- |
| every | A random record of 42 to 54 is scaled to a random size from 0.5 to 2.0 |
| 90 | `boardLoadStart(99, 0)` loads the empty board 99 without play, all characters are removed, `backgroundModelSet(-1)` removes the background model and the grid colour target becomes black |
| 135 | `screenFadeToBlack(22)` fades the whole screen to black in 22 frames and every placed record from 0 to 125 fades out |
| 180 | The mode becomes 38 and the main loop ends |

The last fade is the reason why the screen is black when the main program takes over again.

### The menu cursor

All menus share `menuCursorUpdate(x, y, columns, rows, allowCancel)` in `src/ov04/menus.c`. The arguments x and y are not read. The function works on `menuColumn` and `menuCursor` of the state block and reads the repeated direction bits of port 0, so a held direction moves the cursor again every frame after a delay of 5 frames.

1. Left and right move the column and stop at the ends.
2. Up and down move the row. On a fresh press the row wraps from the last row to the first and back. On a repeated press it stops at the ends, so holding a direction does not spin round the list.
3. When the position changed, sound 1 of bank 5 plays, the old row gets back its stored colour, the cursor is saved for the screen and the function returns -3.
4. Otherwise, a press of the confirm button (`gOptionWords.confirmButton`, circle or cross) plays sound 2 of bank 5 and returns `column + columns × row`. A press of the cancel button (`cancelButtons`, the other one) plays sound 8 of bank 5 and returns -1, but only when `allowCancel` is 1.
5. With no input it returns -2.

The entry under the cursor pulses. `colorPulseFrame` advances by 8 modulo 255 each frame, and each colour channel of the entry is mixed toward 191 with the weight `|127 - frame| / 128`, so the entry brightens and darkens about four times a second.

| Return | Meaning |
| ---: | --- |
| 0 and up | The confirmed entry, `column + columns × row` |
| -1 | Cancel |
| -2 | Nothing happened |
| -3 | The cursor moved. Menus show the popup of the entry |

`menuCursorInit(restoreSaved)` prepares a menu that has just opened. It sets the column and the row to -1, then puts the row on the saved one (`restoreSaved` 1) or on 0. The group menus start on the current stage group and the stage menus on the current stage within its group (`stageNumber % 10`). It plays sound 4 of bank 5. On the main menu (mode 4), the pause menu (10), the editor menu (26) and the editor tools menu (27) it first makes every entry as wide as the widest. Then it darkens each entry colour by its row with the factor `(rows × 1.5 - i) / (rows × 1.5)`, so the lower entries are darker (`colorScaleChannels` of `src/ov04/helpers.c` scales the three colour bytes and keeps the top byte). Because the column starts at -1, the first call of `menuCursorUpdate` sees a change and returns -3, which makes the popup of the first entry appear at once.

`savedMenuCursors` keeps one row per kind of screen: 0 main menu, 1 help menu, 2 character select, 3 group menus, 4 stage menus, 5 result, 6 stage start, 7 pause, 8 options, 9 editor menu and 10 editor tools. `savedMenuCursorsClear` empties them at every start.

```mermaid
stateDiagram-v2
    [*] --> Opened: menuCursorInit<br/>column = -1
    Opened --> Moved: first update<br/>returns -3, popup
    Moved --> Idle: no input, -2
    Idle --> Moved: direction<br/>bank 5 sound 1
    Idle --> Confirmed: confirm button<br/>bank 5 sound 2
    Idle --> Cancelled: cancel button<br/>bank 5 sound 8
    Confirmed --> [*]: entry number
    Cancelled --> [*]: -1
```

### Character select

The character select (mode 22) chooses the four characters that walk on the boards. They are loaded while the screen is open, and the player sees each new character arrive on a demo board.

`characterSelectOpen` builds the screen:

1. The heading `0x268` is centred at (16, 16).
2. Four slot labels, `0x269` to `0x26C`, sit at (48, 60 + 80 × slot).
3. Below each label the name of the character of the slot (text `0x340` plus the character number) sits at (64, 100 + 80 × slot), in the colour of the slot from `gCharacterSelectColors`: red for slot 0, blue for slot 1, green for slot 2 and magenta for slot 3 (`0x803F3F7F`, `0x807F3F3F`, `0x803F7F3F` and `0x807F3F7F`, with red in the low byte). These are the colours of the start and goal cells of the slots on the board.
4. A label `0x26D` of kind 13 sits at (200, 368).
5. All characters are removed and one of the boards 90 to 92 is loaded at random. The mode bits get `0x100` (demo board) and `0x20` (camera locked) and lose `0x200` and `0x40`. `menuColumn` starts at 1.

`characterSelectUpdate` works in two phases. First it waits until four characters stand on the demo board, hurrying a spawn every 10 frames (`actorTableHurryLongestSpawn`). Then it reads the cursor, a menu of three columns and four rows. Left and right on a slot row change the character of that slot. Input is read only while read slot 1 of [the CD read slots](#the-cd-read-slots) is free, so a new character cannot be chosen before the files of the last one are in.

A change of character runs these steps:

1. The character number of the slot moves by one in the chosen direction over the 21 characters (`CHARACTER_COUNT`), wrapping, and skips characters that are not unlocked (`optionCharacterBitTest`) or already used by another slot.
2. The name text of the slot is replaced.
3. The character standing on the board for that slot starts its swap animation (`actorTableStartCharacterSwap`, see [Changing a character during a demo](hakox-engine.md#changing-a-character-during-a-demo)).
4. Three reads start: the model into a free model buffer (slot 0), the motion into a free motion buffer (slot 1) and the voice file by path (slot 2). A buffer is free when no entry of `gActorFiles` uses it. The fifth buffer of each kind exists for this moment, when the old model is still on screen while the new one is read.
5. The choice is stored in `gOptionWords.characterIndex` and therefore kept in the save.

Any confirmed entry or cancel returns to the main menu.

```mermaid
sequenceDiagram
    participant P as player
    participant C as characterSelectUpdate
    participant R as CD read slots
    participant A as board engine
    P->>C: left or right on slot n
    C->>C: next unlocked, unused character
    C->>A: actorTableStartCharacterSwap(n)
    C->>R: slot 0 model, slot 1 motion,<br/>slot 2 voice file
    R-->>C: slot 1 busy: input ignored
    R-->>A: reads done:<br/>actorFilesLoad, soundBankLoad(10 + n)
```

### The help menu

`helpMenuOpen` (mode 5) shows the title `0x270` (kind 15) at (80, 24) and nine topics, `0x271` to `0x279`, at (32, 88 + 36 × row). The popup of a topic is `0x27A` plus the row. Choosing a topic opens a long text window of kind 26 at (16, 64) with the flags 5, holding one of the pages `0x1A3` to `0x1A6` (the four play pages) or `0x1AC` to `0x1B0` (the first five editor pages). The topic number is kept in `countdownTicks` while the page is open. Circle or cross closes the page and returns to the topics, and cancel returns to the main menu.

## 8. Stages, play and results

### Stage numbers and groups

A *stage group* is a block of ten stages, and the tens digit of a stage number is its group. Groups 0 to 5 are the six worlds of the game. Groups 6 and 7 are two extra worlds that the group menu lists only with the master code or after the SECRET STAGE code. Group 8 holds the ten boards that the player saves from the editor (stages 80 to 89), and group 9 holds the boards behind the menus and the demos. The same number indexes the stage files on the disc and the cache boards of `gBoardTable` at `stage + 2`. The board engine page describes the groups from the side of the board ([Stage numbers](hakox-engine.md#stage-numbers)).

Three text entries belong to every stage. Entry `99 + stage` is the title shown in the stage menu and logged when the stage starts. Entry `0xC7 + stage` (199 + stage) is the description shown beside the title in the stage menu. Entry `0x12B + stage` (299 + stage) is the hint of the stage, offered by the stage start menu. The constant `STAGE_HINT_TEXT_FIRST` points at this third block. Saved boards carry their own title and hint inside the board image (`title` and `hint`).

### The stage group menu

The group menu exists in six screen modes, one per screen it can be opened from: 6 (main menu), 11 (pause menu), 15 (stage start menu), 19 (result menu), 28 (editor, load) and 30 (editor, save). No code opens mode 30. The save entry of the editor menu goes straight to the stage menu of mode 31, whose cancel returns to the editor menu. All six run `stageGroupMenuUpdate`, which needs the mode only to know where cancel leads and which stage menu to open.

`stageGroupMenuOpen(screenMode)` builds the list:

1. The title `0x26E` appears at (96, 32).
2. The number of rows and their spacing depend on the state. With master code 1 all ten groups are listed with a spacing of 32 pixels. Otherwise six groups are listed with a spacing of 40, or eight with a spacing of 34 when `unlockedStages` is exactly 8.
3. Each group row shows the group name from `World.Dat` (`groupTexts` of `WorldTable`) at (row × 8 + 32, row × spacing + 100), so the list leans to the right as it goes down. The list stops early at an empty name.
4. A group at or above `unlockedStages` is locked. Its text shrinks to 0.75 and takes the dim colour `0x60272F5F`, and a marker record of kind 74 flies in from a random place to (row × 8 + 20, row × spacing + 116), just left of the text. The markers use records 42 + row.
5. A group whose ten stages are all cleared (`optionStageBitRangeAllSet`) takes the colour `0x70275F5F`, the scale 0.875 and a marker of kind 73 instead.
6. Without the master code one more row follows: the name of group 8 (the saved boards), from `groupTexts[8]`.
7. The row count is written into `gWorldTable->pairCount`, a field of the loaded `World.Dat` image that is used here as a scratch value. The current mode is saved in `returnScreenMode`, the new mode is set, and the second fade block dims the scene.

`stageGroupMenuUpdate` rescales one of the markers 42 to 51 now and then and reads the cursor (one column, seven or nine rows without the master code, ten with it):

| Input | Effect |
| --- | --- |
| Cursor moved | The popup appears: `0x197` on the saved boards row, `0x199` plus the row on a locked group, `0x18F` plus the row on an open group |
| Confirm on a locked group | Sound 3 of bank 5, nothing else |
| Confirm on the saved boards row | The stage menu of group 8 |
| Confirm on an open group | The stage menu of that group, in the matching mode (group menu mode + 1). The cursor starts on the current stage when it lies in that group, otherwise on row 0 |
| Cancel | Back to the screen of origin: the main menu (6), the pause menu (11), the stage start menu (15), the result menu (19) or the editor menu (28 and 30) |

### The stage menu

`stageMenuOpen(screenMode, group)` shows the ten stages of a group. A group of -1 means the group of the current stage. It builds ten row strings in `gStageMenuTexts` (ten strings of 32 bytes in `src/ov04/transform_pool.c`):

1. Each row starts with its number, " 1." to " 9." and "10.".
2. A row beyond the stage count of the group (`groupCounts` of `World.Dat`) gets the EUC character "×" (bytes `A1 DF`) as an empty mark.
3. Group 8 shows the title stored in the saved board, read from the cache board `gBoardTable[80 + row + 2]`. Every other group shows the title text `99 + stage`.

The group name appears at (28, 52) and the rows at (row × 8 + 40, row × 32 + 100). Stages 0 to 4 and 10 to 14 are drawn in `0x80273F5F`, all other stages in `0x80272F5F`. The code gives no reason for the difference. A cleared stage shrinks to 0.75 and gets a marker record of kind 73 in record `row`, so the records 0 to 9 of the logo are reused here. A group number of 10 or more is replaced by 0, and `stageMenuCount` takes the stage count of the group.

The menu has three columns and ten rows (`menuCursorUpdate(…, 3, 10, 1)`). The column changes only the popup:

| Column | Popup |
| ---: | --- |
| 0 | The description of the stage, text `0xC7 + stage` |
| 1 | The five best times of the stage, written into `gBestTimesText` by `bestTimesFormat` |
| 2 | The five best scores, written into `gBestScoresText` by `bestScoresFormat` |

A confirmed choice `c` is the stage `group × 10 + c / 3`, the same stage in all three columns. What follows depends on the mode:

| Mode | Opened from | Choice | Cancel |
| ---: | --- | --- | --- |
| 7 | main menu | `boardLoadStageFile(-1, stage)` tests that the stage exists. Then `boardLoadStart(stage, 1)` loads it for play. A missing stage logs "That stage file doesn't exist." | group menu 6 |
| 12 | pause menu | the same | group menu 11 |
| 16 | stage start menu | the same | group menu 15 |
| 20 | result menu | the same | group menu 19 |
| 29 | editor, load | The board is loaded without play (`boardLoadStart(stage, 0)`) and the editor menu opens | group menu 28 |
| 31 | editor, save | `boardSaveStageFile(0, stage)` saves the edited board, then the editor menu opens | the editor menu |

Every choice and cancel closes the texts of kinds 9 and 12 and fades the markers 0 to 9.

The save of mode 31 writes a stage file through the development host and also copies the board into the cache board of the stage ([Writing a stage](hakox-engine.md#writing-a-stage)). On a retail console only the copy succeeds. The ten cache boards of group 8 are the ones that `optionStateSave` puts into the save data, so the player's own stages are kept that way.

```mermaid
stateDiagram-v2
    MainMenu --> Group6: entry 0
    Group6 --> Stage7: open group
    Stage7 --> Group6: cancel
    Group6 --> MainMenu: cancel
    Pause --> Stage12: entry 2
    Stage12 --> Group11: cancel
    Group11 --> Pause: cancel
    StageStart --> Stage16: entry 1
    Stage16 --> Group15: cancel
    Group15 --> StageStart: cancel
    Result --> Stage20: entry 1
    Stage20 --> Group19: cancel
    Group19 --> Result: cancel
    EditorMenu --> Stage29: entry 1
    Stage29 --> Group28: cancel
    Group28 --> EditorMenu: cancel
    EditorMenu --> Stage31: entry 2
    Stage31 --> EditorMenu: cancel or save
```

The pause menu, the stage start menu and the result menu open the stage menu directly, on the group of the current stage. The group menu of those modes is reached only by cancelling out of the stage menu.

### Starting a stage

`boardLoadStart` and `boardLoadUpdate` live in `src/ov04/board_play.c` ([HaKox board engine](hakox-engine.md#starting-play)). The screens of this page use them in this way.

`boardLoadStart(stage, loadMode)` clears the pause, demo, title demo, slow turn and restart bits, sets mode 8, sets `boardLoadState` to 1, reads the stage into board 1, fades the HUD records 107 to 125, empties every cell of board 0 and removes all characters. The board change then runs in mode 8, which has no screen function. `boardLoadUpdate` runs from the main loop in every mode:

| State | Frames | What happens |
| ---: | ---: | --- |
| 1 | 30 | The old board leaves: its models shrink with the scale `1 - t² / 900` and fall |
| 2 | 1 | The swap: the new stage number is stored, the cell model variant and the background are chosen and the models of the new board are created |
| 3 | 30 | The new board grows with the scale `t² / 900` |
| 4 | | Done. With `loadMode` 1 the board is started for play (`boardPlayStart`). A board without a start cell logs text `0x21A` and opens the editor instead |

The world look is chosen at the swap. Groups 0 to 6 use the model variant `group + 1` (capped at 6) and the background model `45 + variant`. Groups 7 and above use variant 0 and background 45. Mode bit `0x800000` (the exit sequence) skips the background.

`boardPlayStart` prepares the round ([Starting play](hakox-engine.md#starting-play) lists every step). For the screens it matters that a real stage:

1. resets the messages, sets mode bit `0x40` (the slow camera turn of a fresh stage), opens the ready screen and plays sound 1 of bank 2,
2. draws the HUD counters (`hudDrawCounters`, see [The HUD](#13-the-hud)),
3. logs the stage title (text `99 + stage`, or the board title for group 8) and shows a stage text at record 26, at (96, 256), or at (64, 256) for a saved board,
4. selects the background colour preset of the group, clears the first-clear bit `0x400000` and bit `0x8000000`, and starts the music unless the group is 9 (music 0 for an even group, music 1 for an odd one),
5. sets the gimmick stroke to 6 frames and logs the two English lines about the gimmick speed for stages 60 to 79, or sets it to 7 frames for every other stage.

A demo board (mode bit `0x100`) skips the ready screen. It sets the demo input bit instead and spawns its characters at once: one for the title demo (bit `0x200`, which also sets `0x440`) and four for the character select.

### The stage ready screen

The ready screen (mode 13) appears before every stage and whenever START is pressed during play. It is the "view mode" of the game. The characters and gimmicks stand still because the pause bit is set, while the camera stays free, so the player can look at the board. It is also the place where the lanes are given to the controllers.

`stageReadyOpen` sets mode 13, writes three record texts (`0x389` at record 42, position (336, 352), `0x38A` at record 47, position (336, 384) and `0x38B` at record 52, position (304, 418)) and plays sound 26 of bank 5. The three texts are the words "PRESS", "START" and "BUTTON" of `Message.Dat`, so the screen reads PRESS START BUTTON in three lines at its lower right. The same three texts appear on the game over screen and as the lines under the cheat messages of play.

`stageReadyUpdate` does this every frame:

1. Two random records of 42 to 58 are scaled to 0.5 to 1.5, and one record of 74 to 82 to 0.25 to 0.75.
2. Any movement of a stick of port 0 clears mode bit `0x40`, which stops the slow automatic camera turn.
3. Circle, cross, triangle and square of either port give lanes 0 to 3 to that port. The port is written into `liftPad` of the state block, into the legend text `gLiftPadText` (the digit at offset `16 + lane × 8`) and straight into `gOptionWords.liftPad`, so the choice is saved at once.
4. After a change the lanes are counted. When all four belong to one port (the sum of the ports is 0 or 4), the split bit `0x200000` is cleared and the background colour goes to the preset of the group. Otherwise the bit is set, both scores are zeroed and the background turns grey (127, 127, 127). The grey grid is the sign that two players share the board.
5. The legend appears only after the first lane press (`countdownTicks` goes from 0 to 1, then to 2). It is a message of kind 30 at (16, 48), centred, that reads "○ 1P × 1P △ 1P □ 1P" with the current ports. The loop that refreshes the legend digits also writes the leftover loop counter into all four `liftPad` entries, so the lanes of the state block hold the port number 2 until START restores them from the options.
6. While R1 and R2 are held on port 0, the arrow model (kind 44, `yajirusi`) appears at scale 0.5 at the camera focus in transform slot 4, which shows where the camera is looking.
7. SELECT on either port adds a random remark to the log.
8. START on either port starts play: the pause bit and bit `0x40` are cleared, the mode becomes 9, the legend closes, the records 42 to 58 fade, the lanes are copied back from `gOptionWords.liftPad`, sound 26 of bank 5 plays, the arrow is hidden and an input delay of 20 frames begins.

```mermaid
flowchart TD
    B["lane button pressed<br/>port p, lane l"] --> W["liftPad[l] = p<br/>gOptionWords.liftPad[l] = p<br/>legend digit"]
    W --> S{"sum of the four ports"}
    S -->|"0 or 4"| ONE["one player:<br/>split bit cleared,<br/>colour preset of the group"]
    S -->|"1 to 3"| TWO["two players:<br/>split bit 0x200000 set,<br/>scores zeroed, grey grid"]
    ONE --> L{"first press?"}
    TWO --> L
    L -->|yes| LEG["legend message, kind 30"]
    L -->|no| E["wait for START"]
    LEG --> E
```

### Play

`boardPlayUpdate` in `src/ov04/minigame_main.c` is the screen function of three modes: 9 (play), 17 (game over) and 21 (stage clear). It runs one frame of the round in this order:

1. `hudUpdateTimer` writes the timer digits and `boardScriptUpdate` runs the stage script of the board ([Stage scripts](hakox-engine.md#stage-scripts)).
2. A positive input delay counts down. While the game is paused or the delay is positive, the function stops here.
3. With master code 1, up on port 1 spawns one more character.
4. The spawn timer runs when the mode is neither 17 nor 18 and no stage script holds the board (mode bit `0x8` clear). The stage clear screen (21) therefore keeps spawning characters. When `--spawnDelayTicks` reaches 0, or when no character is on the board at all, `actorTableSpawn(-1, 1)` releases one character and a new delay is drawn.
5. Outside the stage clear screen `stageCheckGameOver` tests whether the stage is lost ([Game over](hakox-engine.md#game-over)).
6. `speedLevel` is set: one step for each held L1 or L2 on either port (skipped while the demo input bit is set), two more when the demo buttons hold L2, capped at `SPEED_LEVEL_MAX` (2). The level indexes the speed tables of the walking characters, so holding the shoulder buttons makes them walk faster.
7. R1 or R2 pressed on either port, or any direction when option flag `0x1000` is set, calls `actorTableHurryLongestSpawn`: the character that has waited longest on its start cell appears at once.
8. `comboTimer` counts down. At 0, `hudShowComboMessage` shows the message of the combo that just ended.
9. With master code 1, while L1 and L2 are held, R1 + R2 with triangle clears the stage ("CHEAT CLEAR", mode 21, sound 2 of bank 2), R1 + R2 with square loses it ("CHEAT OVER", sound 3 of bank 2, the stock set to 0, all characters removed and `stageCheckGameOver` called at once) and R1 + R2 with circle adds 1 to the progress. The first two write their words as a record text at record 42, at (96, 320) or (111, 320), and the three lines `0x389` to `0x38B` at half size at the records 58, 63 and 68, at the lower right of the screen.
10. The screen inputs follow, by mode.

The delay between two characters is drawn as `Get_Rnd(minimum, maximum)` of a rate level. The level comes from `gSpawnRateLevels`, indexed by the number of characters spawned so far (capped at 31):

| Level | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Minimum delay (frames) | 250 | 230 | 215 | 200 | 190 | 150 | 100 | 75 | 50 | 25 | 0 | 0 |
| Maximum delay (frames) | 300 | 290 | 280 | 250 | 200 | 200 | 120 | 100 | 60 | 30 | 0 | 0 |

The 32 levels of `gSpawnRateLevels` are, in four rows of eight:

| Characters spawned | Levels |
| --- | --- |
| 0 to 7 | 0 1 2 3 5 6 7 9 |
| 8 to 15 | 2 3 4 5 6 7 8 9 |
| 16 to 23 | 5 5 6 6 7 7 8 9 |
| 24 to 31 and more | 0 1 2 4 6 7 8 9 |

Each row of eight speeds up from a slow level to level 9 (25 to 30 frames, about one second). The next row starts again at a slower level, so the characters come in waves of eight that get faster within the wave. The second and third waves start faster than the first. The fourth wave starts as slowly as the first, and from the 32nd character on the last level, 9, is used for every character. Levels 10 and 11 of the delay tables are never selected.

The screen inputs of step 10 are:

| Mode | Input | Effect |
| ---: | --- | --- |
| 9 | START on either port | Log line `0x1BD`, pause, ready screen |
| 9 | SELECT on port 0 | Pause, pause menu |
| 17 | START on port 0, or 120 ticks | The editor after a test play, otherwise the stage start menu |
| 21 | START on port 0 | The editor after a test play. Otherwise `bestTimeInsert(stage, elapsedFrames)`, `bestScoreInsert(stage, characterStock + progressCount)`, the texts of kind 29 close and the result menu opens |

In modes 17 and 21 two random records of 58 to 74 are rescaled each frame, and the clock stops. In every other mode `elapsedFrames` grows by one, and the timer of the HUD shows it.

The best score of a stage is the number of characters still in stock plus the number that escaped. Because a combo adds characters to the stock ([Goals, combos and the end of a stage](hakox-engine.md#goals-combos-and-the-end-of-a-stage)), combos raise the score, and a stage cleared quickly with long combos scores highest.

```mermaid
flowchart TD
    SM["stage menu, retry or next stage"] --> BL["boardLoadStart<br/>mode 8: leave, swap, grow"]
    BL --> RD["boardPlayStart<br/>ready screen, mode 13"]
    RD -->|"START"| PL["play, mode 9"]
    PL -->|"START"| RD
    PL -->|"SELECT"| PA["pause menu, mode 10"]
    PA -->|"continue"| PL
    PL -->|"quota met"| CL["stage clear, mode 21"]
    PL -->|"stock 0 and board empty"| GO["game over, mode 17"]
    GO -->|"START or 120 ticks"| ST["stage start menu, mode 14"]
    CL -->|"START: best time and score"| RS["result menu, mode 18"]
    RS -->|"next stage"| BL
    RS -->|"milestone"| MI["milestone, mode 37"]
    ST -->|"start"| BL
```

### The pause menu

`pauseMenuOpen` first copies the saved lane ports (`gOptionWords.liftPad`) into the state block. During a test play of an edited board (mode bit `0x4`) it opens the test play version instead. Otherwise it shows the title `0x295` at (128, 48) and the entries `0x296` onward at (48, 100 + 40 × row), six entries, or seven with master code 1. It sets mode 10, plays sound 26 of bank 5 and dims the scene. The popup of an entry is `0x29D` plus the row.

| Entry | Effect |
| ---: | --- |
| 0 and cancel | Back to play, with an input delay of 20 frames so that the confirm press does not reach the game |
| 1 | Retry: the same stage is loaded again with the restart bit `0x10000`, which makes the camera glide to the board view instead of jumping |
| 2 | `stageMenuOpen(12, -1)`: the stage menu of the current group |
| 3 | The options screen |
| 4 | `helpPagesOpen`: the help pages (mode 36) |
| 5 | The title screen |
| 6 | The board editor (master code only) |

The test play pause menu has the title `0x2A4`, the entries `0x2A5` to `0x2A9` and the popups `0x2AA` plus the row:

| Entry | Effect |
| ---: | --- |
| 0 and cancel | Back to the test play |
| 1 | Restart the test: when the board has a start cell (`boardLacksKindC` is not 1), the characters are removed, `boardPlayStart` runs again and the test bit stays set |
| 2 | The options screen |
| 3 | The help pages |
| 4 | Back to the editor |

### The help pages

`helpPagesOpen` (mode 36) shows the header `0x2FC` (kind 25) and the first page `0x1A3` (kind 26) at (16, 64). The confirm button turns the pages in this order: `0x1A3`, `0x1A4`, `0x1A5`, `0x1A6`, then a picture page, then back to the pause menu. The picture page explains the play screen with five labelled callouts at fixed positions: `0x1A9` at (160, 24), `0x1A8` at (40, 24), `0x1AA` at (352, 32), `0x1A7` at (248, 24) and `0x1AB` at (96, 432). The five texts label the parts of the HUD (see [The HUD](#13-the-hud)): `0x1A8` "Remainder -- How many characters are left.", `0x1A9` "Escaped -- How many characters have already escaped..", `0x1A7` "Quota -- Get at least this many out." and `0x1AA` "Time -- Play time for time attack." sit along the top edge over the counter line and the timer, and `0x1AB` "Tips Window -- Shows various hints. You can turn it off if it's annoying." sits at the bottom, next to the message log. Cancel returns to the pause menu from any page.

### The stage start menu

`stageStartMenuOpen` (mode 14) opens after a game over and when the player cancels out of group menu 15. It fades the records 42 to 73, shows the title `0x28D` at (96, 132) and three entries `0x28E` to `0x290` at (48, 200 + 40 × row). A fourth entry, `0x291` in the colour `0x80272F5F`, appears when the hint of the stage (text `0x12B + stage`) does not start with the letter N. The text is the hint of the stage in `Message.Dat`, not its name (the constant `STAGE_HINT_TEXT_FIRST` names the entry `0x12B`). 79 of the 100 texts are "No Hint...", and the other 21 start with "Hint:", for example stage 5 with "Hint: if you go forward on two paths, you can combo.". The fourth entry, labelled "Hint", therefore appears on the stages 5, 6, 7, 9, 17, 20, 24, 27, 32, 33, 35 to 39, 49, 63, 69, 72, 73 and 75. The default hint of a saved board, "NoHint!", is stored in the board and is not this text. The menu has no cancel.

| Entry | Effect |
| ---: | --- |
| 0 | Start the stage again, with the restart bit `0x10000` |
| 1 | `stageMenuOpen(16, -1)` |
| 2 | The title screen |
| 3 | A random remark goes to the log and the menu stays open |

The popup of the entries 0 to 2 is `0x292` plus the row. The popup of the fourth entry is the hint itself, so moving the cursor onto it shows the hint of the stage.

### The result menu

`resultMenuOpen` (mode 18) opens when START is pressed on the stage clear screen. It runs these steps:

1. It fades the records 42 to 73 and closes the texts of kinds 18, 21 and 17.
2. It shows the title `0x283` at (96, 16), the five best times at (96, 72) and the five best scores at (304, 72). The two texts come from the templates `gResultTimesText` and `gResultScoresText`, which read "[TIME RANK]" and "[NUMS RANK]" followed by the lines "1st" to "5th".
3. When the stage bit was not yet set, it sets the first-clear bit `0x400000`. Then it sets the stage bit in the option block and calls `stageGroupClearReward` (below).
4. It asks `stageMilestoneCheck(1)` whether a milestone follows. Without one, it shows three entries `0x284` to `0x286` at (48, 280 + 40 × row) and sets `countdownTicks` to 0. With one, it shows the single entry `0x28A` and sets `countdownTicks` to 1.
5. For a new best time (`resultRows[0]` is 0 to 4) it shows the marker `0x28C` at (112, row × 32 + 120), beside the time, in `0x6C000F3F`, and plays sound 5 of bank 2 for a first place or sound 6 for the others. A new best score gets the same marker at (312, row × 32 + 120).

`resultMenuUpdate` has no cancel. Besides the usual pulse of the entry under the cursor, it makes the two new-record markers (the menu texts that follow the entries) pulse in the same rhythm from their own colour toward 191. The popup is `0x287` plus the row, or `0x28B` for the single milestone entry.

| Entry | Effect |
| ---: | --- |
| 0 | `stageMilestoneCheck(0)`. When it returns 0, the next stage (`stage + 1`) is loaded for play. Otherwise the milestone screen has opened |
| 1 | `stageMenuOpen(20, -1)` |
| 2 | The title screen |

A choice closes the texts of kinds 4 and 12 and fades the records 107 to 125.

### Rewards and milestones

`stageGroupClearReward(stage)` in `src/ov04/voice.c` gives the reward of a world. It does nothing unless the first-clear bit is set and the group is 0 to 5. When all ten stages of the group are now cleared, it calls `itemNotice(TEXT_ENTRY(0x370 + group), TEXT_ENTRY(0x36A + group), 1)` and gives items with `itemCountSet`:

| World | Item (category, number) | Change |
| ---: | --- | --- |
| 1 (group 0) | (0, `0x25`) and (8, 6) | +1, and set to 1 |
| 2 (group 1) | (0, `0x26`) | +1 |
| 3 (group 2) | (0, `0x27`) | +1 |
| 4 (group 3) | (2, `0x44`) | +1 |
| 5 (group 4) | (1, `0x5F`) | +1 |
| 6 (group 5) | (3, `0x72`) | +1 |

`itemNotice` of `src/main/messageControl.c` has a misleading name: it shows no item notice. It passes its two text arguments and the low byte of the third to `itemNoticeBuild`, the routine that starts a movie by name with its subtitle setting (see [Cutscenes](../../scripting/cutscenes.md)). Clearing a world thus plays a movie whose name is text `0x370 + group`. The Xeno Series Wiki lists the rewards of the six worlds as Decoder 2 with Skill Upgrade A, Skill Upgrade B, Skill Upgrade C, Ziggy's swimsuit, Vaquero and Brave Heart: two items for the first world and one for each other world, which agrees with the table. The inventory is described on [Party and growth](../party-and-growth.md).

`stageMilestoneCheck(queryOnly)` in `src/ov04/menus.c` decides whether the clear just made deserves a special screen. It returns 1 for a milestone. With `queryOnly` 0 it also shows the milestone: a big record text at record 26 (scale 1.0), a smaller one at record 42 (scale 0.6) and a message window of kind 33 at (40, 280) or (80, 280) in the colour `0x741F343F`. The checks run in this order, and the first that applies wins:

| Order | Condition | Record texts | Message |
| ---: | --- | --- | --- |
| 1 | The stage is 89 (`STAGE_MILESTONE_SPECIAL`) | `0x38F`, `0x390` | `0x30A` |
| 2 | First clear, stages 0 to 59 all cleared | `0x391`, `0x392` | `0x303` |
| 3 | First clear, stages 0 to 49 all cleared and the stage is below 50 | `0x393`, `0x394` (also opens the sixth world: `unlockedStages` = 6) | `0x304` |
| 4 | First clear, the group is not complete | `0x395`, `0x396`, only when the stage is the tenth of its group | `0x309` |
| 5 | First clear, some stage of the open worlds is not cleared | `0x397`, `0x398` | `0x305` |
| 6 | First clear, the last open world ends in this group | `0x399`, `0x39A` | `0x306` |
| 7 | First clear, the group is complete | `0x39B`, `0x39C` | `0x305` |
| 8 | A later clear of a tenth stage, the group is not complete | `0x39D`, `0x39E` | `0x307` |
| 9 | The same, some stage of the open worlds is not cleared | `0x39F`, `0x3A0` | `0x305` |
| 10 | The same, at or past the last stage of the open worlds | `0x3A1`, `0x3A2` | `0x308` |
| 11 | The same, otherwise | `0x3A3`, `0x3A4` | `0x308` |

A first clear of one of the first nine stages of a group that is not yet complete stops at row 4 without a text, and a later clear of a stage that is not the tenth of its group matches no row. Neither is a milestone.

Stage 89 is the tenth saved board, so the comment that calls it the final stage reads too much into the number. The effect in the code is that clearing stage 89 always ends at the milestone screen, which keeps the "next stage" entry from loading stage 90, a menu board.

With `queryOnly` 0 the function always sets mode 37 and `countdownTicks` 0, milestone or not. For a milestone it also plays sound 4 of bank 2, resets the music slot, dims the scene, fades the records 74 to 82 and lets a random character say its line 5. When there is no milestone, the result menu loads the next stage right after the call, and the board change sets mode 8 over the 37.

Mode 37 runs `screenContinueOnButton`. START or circle (fixed buttons, not the confirm option) closes the message of kind 33, fades the records 26 to 41 and 42 to 73, plays sound 2 of bank 5 and starts a countdown of 120 frames in mode 2. The countdown ends at the title screen and sends a fade-in from black of 20 frames (`screenFadeFromBlack(20)`).

```mermaid
flowchart TD
    C["START on the clear screen"] --> R["resultMenuOpen<br/>stage bit, first-clear bit,<br/>stageGroupClearReward"]
    R --> Q{"stageMilestoneCheck(1)"}
    Q -->|0| M3["three entries:<br/>next, stage menu, title"]
    Q -->|1| M1["one entry 0x28A"]
    M3 -->|"entry 0"| N{"stageMilestoneCheck(0)"}
    M1 -->|"entry 0"| N
    N -->|"0"| L["boardLoadStart(stage + 1, 1)"]
    N -->|"1"| MS["milestone texts,<br/>mode 37"]
    MS -->|"START or circle"| CD["countdown 120, mode 2"]
    CD --> T["title screen"]
```

## 9. The option block and the save image

### Layout

`OptionState` (`include/ov04/option_state.h`) is everything of the minigame that survives a visit: the unlocked characters, the cleared stages, the best records, the options and the ten boards of the player. `gOptionWords` is the working copy in the overlay. At the start of a visit `optionStateLoad` copies it from `gOptionSaveImage`, which lives in the save data of the main program (`0x004B714C`) and is written to the memory card with the rest of the game ([Save data](../../architecture/save-data.md)). At the end of the visit `optionStateSave` copies the ten saved boards of `gBoardTable` (boards 82 to 91, the cache of stages 80 to 89) into the block and copies the whole block back to `gOptionSaveImage`. The block is `0xF620` bytes long, and the header comment that gives this size is right.

| Offset | Type | Name | Meaning |
| ---: | --- | --- | --- |
| `0x000` | int[5] | `bitmapWords` | Word 0: one bit per unlocked character. Words 1 to 4: one bit per cleared stage (100 used) |
| `0x014` | s16[100][5] | `bestTimeFrames` | The five best times of each stage in frames, ascending, -1 for none |
| `0x3FC` | s16[100][5] | `bestScores` | The five best scores of each stage, descending, -1 for none |
| `0x7E4` | s16 | `reverseCameraX` | 1 reverses the horizontal camera input |
| `0x7E6` | s16 | `reverseCameraY` | 1 reverses the vertical camera input |
| `0x7E8` | s16 | `cameraSpeed` | 0 to 2, the camera input is scaled by this plus 1 |
| `0x7EA` | s16 | `confirmButton` | `PAD_CIRCLE` (`0x20`) or `PAD_CROSS` (`0x40`) |
| `0x7EC` | s16[4] | `characterIndex` | The four selected characters, 0 to 20 |
| `0x7F4` | int | `flags` | Flag bits (table below) |
| `0x7F8` | s8[4] | `liftPad` | The controller port (0 or 1) of each gimmick lane |
| `0x800` | BoardImage[10] | `savedStages` | The ten saved boards, `0x17D0` bytes each |
| `0xF620` | | | End of the block |

```
OptionState, 0xF620 bytes
0x0000 +--------------------------------------+
       | bitmapWords[5]   characters, stages  |
0x0014 +--------------------------------------+
       | bestTimeFrames[100][5]   0x3E8       |
0x03FC +--------------------------------------+
       | bestScores[100][5]       0x3E8       |
0x07E4 +--------------------------------------+
       | camera X/Y, speed, confirm button,   |
       | characterIndex[4], flags, liftPad[4] |
0x0800 +--------------------------------------+
       | savedStages[10]  10 x 0x17D0         |
       |   = stages 80..89, boards 82..91     |
0xF620 +--------------------------------------+
```

The flag bits:

| Bit | Name | Meaning |
| ---: | --- | --- |
| `0x1` | `OPTION_FLAG_INITIALIZED` | The defaults have been set |
| `0x2` to `0x20` | `OPTION_UNLOCK_GROUP_1` to `5` | The five unlock groups (see [Unlocks](#unlocks)) |
| `0x40` | | Stages 0 to 49 are all cleared, the sixth world is open |
| `0x80` | `OPTION_UNLOCK_ALL` | Everything is unlocked |
| `0x100` | `OPTION_PHOTO_MODE` | Photo mode: no messages and no log are drawn |
| `0x200` | `OPTION_FLAG_SETTING_SET` | The message log is drawn |
| `0x400` | `OPTION_FLAG_SETTING_SECOND` | The message log is dimmed |
| `0x800` | | The editor help has been shown once |
| `0x1000` | | The direction buttons hurry a waiting character |
| `0x2000` | `OPTION_STAGE_ONMEMORY` | All stage files are read at start-up |
| `0x4000` | `OPTION_EDIT_UNLIMITED` | The editor accepts a placement after its warning |
| `0x8000` | `OPTION_MASTER_CODE` | The cheat codes are enabled at each visit |

The loading screen sets bit `0x200` at every visit, so the log is always visible when the minigame starts, whatever the option says. The option of the log setting therefore lasts only until the player leaves. Bit `0x800` is set by `boardEditorOpen` the first time the editor opens, together with the automatic opening of the editor help, and is never cleared again.

### Defaults

`optionStateInitDefaults` runs inside `optionStateLoad` and does nothing when the initialized bit is set. On a fresh block it sets:

- the flags to `0x3201`: initialized, log visible, direction buttons hurry and all stages read at start-up,
- camera speed 1, confirm on circle (cancel on cross) and no reversal,
- every gimmick lane on port 0,
- the characters 0 to 3 selected and unlocked,
- all stage bits clear and all best records -1,
- the ten saved boards empty.

An empty saved board has all cells 0, no gimmicks (travel -1, direction 0), both counters 1, the title "EMPTY!", the hint "NoHint!" and a default camera: focus (8.5, 1.5, 11.5), pitch -0.6285035, yaw 0.3247778 and distance 26.75998. The cell model table of the board is reset to -1 at the same time.

After the defaults, `optionStateLoad` calls `optionUnlocksUpdate(0)`, sets the cancel button to the button that is not the confirm button, copies the ten saved boards into the cache boards 82 to 91 and marks the stages 80 to 89 as cached (`stageCacheLoaded`). The loading screen therefore never reads stages 80 to 89 from the disc.

### Unlocks

`optionUnlocksUpdate(unlockAll)` derives the unlock flags from the progress of the main game. It reads the save state index of the main program (`storyProgressGet` of `src/main/gameLoopRuntime.c`), a counter that grows as the story advances, and sets one flag for each threshold it has reached. With `unlockAll` the value is forced to 284 and the flags `0x8080` are set.

| Progress at least | Flag | Characters unlocked | Worlds open after |
| ---: | --- | --- | ---: |
| 28 | `0x2` | 0 to 5 | 1 |
| 102 | `0x4` | 6 and 8 to 11 | 2 |
| 164 | `0x8` | 12 to 14 | 3 |
| 256 | `0x10` | 7, 15 and 16 | 4 |
| 284 | `0x20` | 17 to 20 | 5 |

The number of open worlds (`unlockedStages`) is at least 1. It becomes 6 when flag `0x40` is set (stages 0 to 49 all cleared) and 10 with flag `0x80`. The same function turns `gCheatCodesEnabled` on when the master code bit is stored. The characters follow the order of the voice files (see [Characters](#characters)): the first unlock group brings Shion, Jr., MOMO, Ziggy, Jin and chaos, and the second KOS-MOS (character 7) comes only with the fourth group.

```mermaid
flowchart TD
    L["optionStateLoad"] --> D["optionStateInitDefaults<br/>(fresh block only)"]
    D --> U["optionUnlocksUpdate(0)"]
    U --> P["progress = storyProgressGet()"]
    P --> F["flags 0x2..0x20 by threshold<br/>characters unlocked"]
    F --> W["unlockedStages = 1..5"]
    W --> S{"flag 0x40?"}
    S -->|yes| W6["6 worlds"]
    S -->|no| A{"flag 0x80?"}
    W6 --> A
    A -->|yes| W10["10 groups"]
    A -->|no| M{"flag 0x8000?"}
    W10 --> M
    M -->|yes| C["gCheatCodesEnabled = 1"]
```

### The options screen

`optionMenuOpen(screenMode)` (mode 23) opens from the main menu, the pause menu and the editor menu. It shows the title `0x2AF` at (128, 8), ten entries `0x2B1` to `0x2BA` at (16, 48 + 32 × row), the label `0x2B0` (kind 13) at (288, 248) and the current value of each entry at x 224 on the same row. The popup of an entry is `0x2BB` plus the row.

| Entry | Option | Values (text entries) | Default |
| ---: | --- | --- | --- |
| 0 | Reverse camera X | off `0x2C5`, on `0x2C6` | off |
| 1 | Reverse camera Y | off `0x2C5`, on `0x2C6` | off |
| 2 | Camera speed | `0x2C7`, `0x2C8`, `0x2C9` for 0, 1, 2 | 1 |
| 3 | Confirm button | circle `0x2CA`, cross `0x2CB` | circle |
| 4 | Direction buttons hurry a character (flag `0x1000`) | off `0x2CC`, on `0x2CD` | on |
| 5 | Message log | shown `0x2CE`, dimmed `0x2CF`, hidden `0x2D0` | shown |
| 6 to 9 | Port of the circle, cross, triangle and square lanes | 1P `0x2D1`, 2P `0x2D2` | 1P |

Confirm toggles a two-value option or steps a three-value option to its next value. The log setting maps to the flags as shown (`0x200`), dimmed (`0x200` and `0x400`) and hidden (neither bit), and each change of it also adds the line `0x2D3` to the log, so the player sees the new look at once. Triangle puts the entry back to its default and plays sound 2 of bank 5. Cancel returns to the screen in `returnScreenMode`: the main menu, the pause menu or the editor menu. The new confirm button takes effect at once, and the cancel button becomes the other one.

### Bitmaps

`src/ov04/options.c` keeps one bit per index in `bitmapWords`, 32 bits to a word. `optionCharacterBitSet` and `optionCharacterBitTest` use word 0. `optionStageBitSet`, `optionStageBitClear` and `optionStageBitTest` use words 1 to 4 for the 100 stages. `optionStageBitRangeAllSet(first, last)` returns 1 when every bit of the range is set (-1 stands for the whole range 0 to 99). `optionStageBitRangeSet` sets a range and has no caller. `optionStageBitClear` is called by `boardSaveStageFile` when a stage is overwritten, so a saved board counts as not cleared until it is played again.

`boardSetDefaultCamera(board)` also lives in `src/ov04/options.c`. It gives a board the camera focus (0, 4, 0), pitch 16, yaw 0 and distance 1024, and its only caller is `boardPasswordEnter` (see [Passwords](#12-passwords)).

### Best records

`src/ov04/best_records.c` keeps five best times and five best scores for each of the 100 stages inside the option block.

| Function | Effect |
| --- | --- |
| `bestTimeInsert(stage, time)` | Finds the first row whose time is larger or empty (-1), moves the rows below down by one and stores the time. Returns the row, or -1 when the time is not among the five best |
| `bestScoreInsert(stage, score)` | The same with a larger score |
| `bestTimesFormat(stage, text, length)` | Writes the five times into a text template |
| `bestScoresFormat(stage, text, length)` | Writes the five scores into a text template |
| `bestRecordsClear` | Sets every entry to -1 |

The two insert results are kept in `resultRows` and give the rows of the new-record markers of the result menu.

Times are counted in frames at 30 per second. A time is written as minutes, seconds and hundredths: `time / 1800`, `time / 30 % 60` and `(time % 30) / 30 × 100`, two digits each. The hundredths only take the values 00, 03, 06 and so on up to 96, in steps of 1/30 of a second. A score is written as four digits. An empty row is written as dashes. The templates are the stage menu popups `gBestTimesText` and `gBestScoresText` (built from the text entries `0x376` and `0x377`) and the result menu texts `gResultTimesText` and `gResultScoresText` (fixed strings in `src/ov04/menus.c` that read "[TIME RANK] 1st --:--:--" and "[NUMS RANK] 1st ---- pts"). The places of the digits are found when the templates are built: `stageTextTemplatesInit` in `src/ov04/transform_pool.c` searches the strings "h1", "m1", "s1" to "h5", "m5", "s5" and "num1" to "num5" with `textFindString` and stores the offsets in `gBestTimesDigitOffsets` and `gBestScoresDigitOffsets` ([Text templates](hakox-engine.md#text-templates)).

The time stored by the stage clear screen is the play timer, capped at 27000 frames (`TIMER_FRAMES_MAX`, fifteen minutes). The score is the stock of characters plus the number that escaped.

## 10. The editor menus

The board editor (mode 25, `boardEditorUpdate`) belongs to the [board engine](hakox-engine.md#the-board-editor): the cursor, the placement rules, the gimmick paths and the master code pattern are described there. Around the editor sit eight screens of `src/ov04/menus.c`: the editor menu, the tools menu, the title input, the editor help, the password screen, the notice screen and the load and save stage menus of [section 8](#the-stage-menu). All of them return to the editor or to one another, so the player can build, name, test, save and share a board without leaving this group of screens.

The main menu opens the editor with `boardEditorOpen(1)`. It sets the stage number to 80 (`STAGE_NUMBER_EDIT`), shows the record text `0x37D` at record 74, puts the cursor model in transform slot 0 and the axis model in slot 3, fades the records 107 to 125, sets mode 25 and switches both fade blocks off. When no background is set, it chooses background 45 and colour preset 0. The first time the editor opens, option bit `0x800` is set and the editor help opens by itself. Each later time the log shows text `0x1F6`. Two inputs of the editor lead into the menus of this section: the editor menu (mode 26) and the tools menu (mode 27, opened from `src/ov04/board_play.c`).

### The editor menu

`editorMenuOpen` (mode 26) closes the texts of kinds 18 and 21, shows the title `0x2D4` at (96, 24) and the entries `0x2D5` onward at (24, 80 + 36 × row): six entries, or eight with master code 1. It sets mode bit `0x2000000` (`SCREEN_MODE_LOCKED`) and dims the scene. The popup of an entry is `0x2DD` plus the row.

| Entry | Effect |
| ---: | --- |
| 0 | Test play. When the board has a start cell, the restart bit `0x10000` is set, the characters 0 to 3 are removed, `boardPlayStart` starts the board and the test bit `0x4` is set. Without a start cell the editor reopens |
| 1 | Load: `stageMenuOpen(29, group)`, directly into the stage menu. The group is 8 (the saved boards), or with master code 1 the group of the current stage |
| 2 | Save: `stageMenuOpen(31, group)` with the same group rule |
| 3 | The options screen |
| 4 | `editorHelpOpen`: the editor help (mode 35) |
| 5 | `mainMenuOpen`: the main menu |
| 6 | `boardPasswordOpen`: the password of the board (mode 32), master code only |
| 7 | `editorNoticeOpen`: the notice screen (mode 33), master code only |
| cancel | Back to the editor (mode 25). `boardEditorShowKindName` shows the name of the selected cell value again |

`boardEditorShowKindName` in `src/ov04/board_play.c` closes the texts of kind 21 and shows the name of the cell value the editor has selected (text `0x200` plus the cached cell entry) at (124, 36).

Loading and saving go straight to the stage menu. Without the master code the menu shows the ten saved boards, so a player loads and saves only in group 8. Cancel in the load menu leads to the group menu of mode 28, where every open world can be chosen. A player can therefore load any stage of an open world into the editor and change it, but the save menu (mode 31) cancels straight back to the editor menu and always writes into the group it was opened on. With the master code the designer saves into the group of the current stage, which is how the stages of the game itself were placed on the development host.

During a test play, the pause menu has the shorter test play version ([The pause menu](#the-pause-menu)), and the game over and stage clear screens return to the editor (`boardEditorOpen(1)`) instead of the menus.

### The editor tools menu

`editorToolsMenuOpen` (mode 27) shows the title `0x2E5` and nine entries `0x2E6` to `0x2EE` in four colour groups: entries 0 to 2 in `0x802F4F5F`, the shifts along the groups (3 and 4) in `0x8027274F`, the shifts along the columns (5 and 6) in `0x804F2727` and the shifts along the rows (7 and 8) in `0x80274F27`. With red in the low byte these are red for the X axis, blue for the Z axis and green for the height, the usual colours of the three axes. The popup of an entry is `0x2EF` plus the row.

| Entry | Effect |
| ---: | --- |
| 0 | The title input (mode 34) |
| 1 | `boardClear(0)`: the whole board is emptied, back to the editor |
| 2 | The characters 0 to 3 are removed, back to the editor |
| 3 | `boardShift(3)`: one cell toward lower groups (-X) |
| 4 | `boardShift(1)`: one cell toward higher groups (+X) |
| 5 | `boardShift(0)`: one cell toward lower columns (-Z) |
| 6 | `boardShift(2)`: one cell toward higher columns (+Z) |
| 7 | `boardShift(5)`: one row up |
| 8 | `boardShift(4)`: one row down |
| cancel | Back to the editor |

The direction numbers are those of the board engine ([Board coordinates](hakox-engine.md#board-coordinates)). The shift entries leave the menu open, so the player can press confirm several times to move the board several cells, and see the board move behind the menu. A shift that would push a filled cell out of the board is refused with a log line ([Shifting the board](hakox-engine.md#shifting-the-board)).

### The title input

The title input (mode 34, `boardTitleInputOpen` and `boardTitleInputUpdate`) names the board being edited. The name appears in the stage menu of the saved boards and in the message log when the board is played.

The screen shows two headings, `0x2F8` at (96, 24) and `0x2F9` at (256, 320), and a grid of characters written with placed records. The grid is three record texts of 14 glyphs each with a glyph width of 28: text `0x38C` from record 16 at (60, 128), `0x38D` from record 30 at (60, 164) and `0x38E` from record 44 at (60, 200). The characters of the grid are the letters, digits and signs that the record glyphs can show (see [Words made of records](#words-made-of-records)). The cursor is record 0, a sprite of kind 70 at scale 2, which glides to (column × 28 + 60, row × 36 + 128).

| Input | Effect | Sound |
| --- | --- | --- |
| Directions | The cursor moves over the 14 × 3 grid and wraps at the edges | bank 3, sound 1 |
| Circle | The character under the cursor is added. A copy of its glyph is made in the next record of 1 to 8 and flies to (128 + 32 × n, 256), where n is its place in the title. More than eight characters are refused | bank 3, sound 2 (refused: sound 4) |
| Triangle | The last character is removed and its record fades | bank 3, sound 3 (nothing to remove: sound 4) |
| Cross | Cancel. The title stays as it was | bank 5, sound 8 |
| START | The title is stored: for each typed character the byte at its index in text `0x2FA` goes into `gBoardTable[0].title` | bank 5, sound 2 |

The indices of the typed characters are kept in `gTitleInputCharacters` (eight entries). The three grid rows are "ABCDEFGHIJKLMN", "OPQRSTUVWXYZ()" and "0123456789.-!?", and text `0x2FA` is the same 42 characters as one string, "ABCDEFGHIJKLMNOPQRSTUVWXYZ()0123456789.-!?". The index of a grid cell is therefore the index of its character in `0x2FA`. Both START and cross return to the tools menu.

```mermaid
stateDiagram-v2
    [*] --> Grid: boardTitleInputOpen
    Grid --> Grid: direction<br/>cursor moves
    Grid --> Grid: circle<br/>add (max 8)
    Grid --> Grid: triangle<br/>remove last
    Grid --> Tools: START<br/>title stored
    Grid --> Tools: cross<br/>cancel
    Tools --> [*]
```

### The editor help

`editorHelpOpen` (mode 35) shows the header `0x2FB` (kind 22) and six pages, one after the other on each confirm: `0x1AC`, `0x1AD`, `0x1AE`, `0x1AF`, `0x1B0` and `0x1B1`. The sixth page is a picture page. Beside the text `0x1B1` it shows the live status line of the editor (`gBoardStatusText` at (4, 4)), the cursor line (`gBoardCursorText` at (4, 36)) and the title of the board right-aligned at y 392 (kind 24), and it restores the cell name with `boardEditorShowKindName`. The page labels the information lines of the editor screen (described in [The board editor](hakox-engine.md#the-board-editor)). After the sixth page the editor menu opens again. The first five pages are the same texts that the help menu of the main menu offers as its last five topics.

### The password screen and the notice screen

`boardPasswordOpen` (mode 32) builds the password of board 0 with `boardPasswordTextBuild(0, gPasswordTextBuffer)` ([Passwords](#12-passwords)) and shows it:

- When the board does not fit into a password, the buffer stays empty. The screen then shows the header `0x2FD` at (112, 8) and the message `0x2FF` at (16, 348).
- Otherwise `textFormatWrapped` breaks the password into lines in `gWrappedPasswordText`, a copy goes to `gPasswordTextCopy`, and the screen shows the header `0x2FD`, the wrapped password at (16, 56) with the flags 5 and the footer `0x300` at (32, 348).

START or circle returns to the editor. The screen only shows the password. Typing one in is described in [Reading a password](#reading-a-password).

`editorNoticeOpen` (mode 33) shows the header `0x2FE` "---- Password Entry ----" at (64, 16) and the text `0x24C` "Sorry! The password function was abolished." at (8, 64), and START or circle returns to the editor. The password screen of mode 32 shows the header `0x2FD` "---- Password ----", the footer `0x300` "Please write it down or take a screen capture." or, for a board that does not fit, the message `0x2FF` "The stage is too complicated! A password can't be generated!". Both screens are reachable only with master code 1, from the last two entries of the editor menu.

```mermaid
flowchart TD
    MM["main menu"] -->|"entry 2"| ED["editor, mode 25"]
    ED --> EM["editor menu, mode 26"]
    ED --> TM["tools menu, mode 27"]
    EM -->|"0"| TP["test play, mode 13 then 9"]
    TP -->|"pause entry 4,<br/>game over, clear"| ED
    EM -->|"1"| L29["stage menu 29 (load)"]
    L29 -->|"cancel"| G28["group menu 28"]
    G28 --> L29
    G28 -->|"cancel"| EM
    L29 -->|"stage"| EM
    EM -->|"2"| S31["stage menu 31 (save)"]
    S31 --> EM
    EM -->|"3"| OP["options, mode 23"]
    OP --> EM
    EM -->|"4"| EH["editor help, mode 35"]
    EH --> EM
    EM -->|"6, master code"| PW["password, mode 32"]
    EM -->|"7, master code"| NT["notice, mode 33"]
    PW --> ED
    NT --> ED
    EM -->|"cancel"| ED
    TM -->|"0"| TI["title input, mode 34"]
    TI --> TM
    TM -->|"1, 2, cancel"| ED
```

## 11. Voices and sounds

The minigame has three kinds of sound: short sound effects (gimmicks, goals, menus, jingles), voice lines of the four selected characters, and background music. The first two go through the sound effect side of the sound driver ([Audio](../../architecture/audio.md)), where a sound is started by its *voice number* with `seVoiceStartDriver(voice)`, a call of `soundCueStart(voice, 0x7F, 0xFFFF)` in `src/main/sound_driver.c`. The music is an ADX stream on a sound slot. The wrappers of the overlay are in `src/ov04/voice.c` and `src/ov04/text_util.c`.

### The files

The sounds come from 22 files, the paths of `gSoundFilePaths` in `src/ov04/minigame_main.c`:

| Entry | Path | Installed as |
| ---: | --- | --- |
| 0 | `mg1\com\Sound\system\MINI_SYS.dap` | sound bank 4 (`soundBankLoad(4, 0, 0)` in the main loop) |
| 1 to 21 | `mg1\com\Sound\voice\MINI_xxx.dat`, one per character | sound bank `10 + slot` for the four selected characters |

`soundBankLoad(bank, fileNumber, loaded)` either reads the file by its path or, when `loaded` is 1, takes the buffer that read slot 2 has just filled (`xglCdReadFileTable[2].result`). It installs the data as bank `bank + 0x100` (`SE_BANK_ID_BASE`) with `seBankInstall`, waits until `seBankBusy` reports that the driver has taken it, and frees the buffer. The loading screen and the character select install the four voice files this way as banks 10 to 13, so the voice file of slot `i` is always bank `10 + i` and a character change replaces exactly one bank.

The main loop installs `MINI_SYS.dap` as bank 4 right before the loading screen and plays sound 0 of bank 4 (`soundPlay(-1, 4, 0)`), the first sound heard in the minigame. The voice numbers of the banks below show which file plays them. In layout mode 3, the sound layout of the minigame, the bank slots 4 to 8 start at the numbers `0x40`, `0x4C`, `0x60`, `0x66` and `0x70` ([Audio](../../architecture/audio.md)), and `MINI_SYS.dap` is a list of five banks with 12, 20, 6, 10 and 8 items that fills exactly these five slots ([Sound formats](../../formats/sound.md#battle-and-minigame-rows)). The banks 0 to 4 of `voicePlay` are therefore the five banks of `MINI_SYS.dap`, in order. Bank 5 uses the numbers 1 to 26, which belong to the slots 0 to 3. Those slots hold `snd\dat\Master.dap`, the system sounds that the game installs at start-up and that no layout change releases, so the menu sounds of the minigame are the menu sounds of the whole game.

### Sound banks of voicePlay

`voicePlay(actor, bank, track)` turns a bank and a track into a voice number. These "banks" are ranges of voice numbers and have nothing to do with the bank numbers of `soundBankLoad`.

| Bank | Voice number | Tracks used | Use |
| ---: | --- | --- | --- |
| 0 | `0x3F + track` (`0x40` to `0x4B`) | 1 to 12 | Sounds of the characters and the board: 3 a character crushed, 4 a character lifted by a gimmick, 5 a character pushed by a gimmick, 7 a goal, 8 a lane going back, 9 a character appearing, 10 to 12 combos of 2, 3 and 4 or more ([Goals, combos and the end of a stage](hakox-engine.md#goals-combos-and-the-end-of-a-stage)) |
| 1 | `0x4B + track` (`0x4C` to `0x5F`) | 1 to 20 | Gimmick sounds: `lift + 1` when gimmick `lift` moves out, `lift + 11` when it moves out at speed ([Lanes](hakox-engine.md#lanes)). The loading screen plays them as a scale |
| 2 | `0x5F + track` (`0x60` to `0x65`) | 1 to 6 | Jingles: 1 stage start, 2 stage clear, 3 title and game over, 4 milestone, 5 first-place record, 6 other record |
| 3 | `0x65 + track` (`0x66` to `0x6A`) | 1 to 5 | 1 to 4 for the title input (cursor, add, remove, refused), where 1 is also the cursor of the editor and 4 its warning, 5 when a falling character drops through the background net ([The background net](#the-background-net)) |
| 4 | `0x70 + track` (`0x70` to `0x77`) | 0 to 7 | 0 at start-up, 1 to 7 the sound of the background models 45 to 51 |
| 5 | `track` | 1, 2, 3, 4, 8, 26 | Menu sounds: 1 cursor, 2 confirm, 3 locked entry, 4 menu opened, 8 cancel, 26 pause and ready |

The first four banks are rationed. `gVoiceStartCounts` holds one counter for each voice number from `0x40` to `0x6F` (48 entries), and a voice of banks 0 to 3 that has already started twice in the current frame is refused. `voiceStartCountsReset` clears the counters at the start of every frame of the main loop. When four characters reach their goals in the same frame, only two goal sounds play, which keeps a crowd of identical sounds from stacking up.

Bank 0 also ties the sound to a character. Each character record keeps two sound handles. The channel of a track comes from `gVoiceChannels[track - 1]`, a view of `gVoiceChannelTable` two entries in, and is 1 for the tracks 1 and 6 and 0 for all others. On channel 1 the sound that the character still plays on that channel is stopped first (`soundIdVoicesReset`), so these two sounds never overlap on one character. The new handle is stored, and `actorSoundReleaseChannel` clears the same handle from the other characters.

`soundPlay(actor, bank, track)` is the call used almost everywhere. It does nothing for banks 0 and 1 while mode bit `0x200` is set, so the title demo board plays its gimmicks and characters in silence while the jingles and menu sounds stay audible.

### Character voices

Each of the four selected characters has a voice file with its own lines, installed as bank 10 to 13. Two functions play them:

- `actorVoicePlay(actor, sound)` plays line `sound` of the character standing in a board record. The voice number is `0xBF + 16 × slot + sound`, where `slot` is the character slot of the record (0 to 3), so the lines of slot 0 are `0xC0` onward, slot 1 `0xD0` onward, slot 2 `0xE0` onward and slot 3 `0xF0` onward. A line starts at most twice per frame (`gActorSoundStartCounts[4][11]`), the previous voice of the character is stopped, and nothing plays while bit `0x200` is set. The board engine uses line 1 when a character first appears, lines 2 to 5 at a goal by the length of the combo, 6 or 8 when a gimmick lifts the character, 8 or 9 when a gimmick pushes it, 7 when it falls below the board and 10 when it is crushed ([Goals, combos and the end of a stage](hakox-engine.md#goals-combos-and-the-end-of-a-stage)).
- `characterVoicePlay(slot, line)` plays the same voice number `0xBF + 16 × slot + line` without a character record and without a limit. Its first argument is a character slot and the sound is a voice line of that character. The screens use it to let a character speak: at tick 10 of the title (line 1), after each cheat code (lines 1 to 7), for every 45th stage file of the loading screen (lines 1 to 10), at a milestone (line 5) and in the sound test.

Because the voice files belong to the selected characters, the same call says different lines with a different party. The title greeting is always line 1 of a random slot, and the speaker is whoever was chosen for that slot.

### Music

`musicPlay(music)` in `src/ov04/text_util.c` starts one of two pieces on sound slot 0 (`SOUND_SLOT_MUSIC`) at full volume, unless the same piece already plays. Music 0 is the stream "M55" and music 1 is "M09", both started with `soundSlotStartNumbered`, which builds the stream key from "adx", the name and ".adx". The names are those of the music tracks of the main game. A stage of an even group plays M55 and a stage of an odd group plays M09, and the menu boards of group 9 play nothing new. Its only caller is `boardPlayStart` in `src/ov04/board_play.c`.

`soundDefaultSlotReset` forgets the music (`music` = -1) and fades slot 0 out with a ramp step of `0x1E`. The title screen, the milestone screen and the game over test of `src/ov04/actor.c` call it, so the stage music fades on a game over, at a milestone and when the player returns to the title. On the way out of the minigame the main loop silences everything with `soundSlotsReset` and `soundChannelsReset`.

```mermaid
flowchart LR
    SP["soundPlay(actor, bank, track)"] --> T{"bank 0 or 1<br/>and title demo?"}
    T -->|yes| Q["silent"]
    T -->|no| VP["voicePlay"]
    VP --> N["voice = base[bank] + track"]
    N --> LIM{"bank 0..3:<br/>started twice<br/>this frame?"}
    LIM -->|yes| Q
    LIM -->|no| S["seVoiceStartDriver(voice)"]
    S --> H["bank 0: handle kept<br/>in the character record"]
    AV["actorVoicePlay(actor, line)"] --> AN["voice = 0xBF + 16 x slot + line"]
    CK["characterVoicePlay(slot, line)"] --> AN
    AN --> S
    MP["musicPlay(0 or 1)"] --> AD["soundSlotStartNumbered<br/>slot 0, M55 or M09"]
```

## 12. Passwords

`src/ov04/password.c` turns a board into a text that a person can write down and type in again, and back. The password screen of the editor shows it ([The password screen and the notice screen](#the-password-screen-and-the-notice-screen)). The way back, from a text to a board, is complete in the code, but no function of the overlay calls it (see [Reading a password](#reading-a-password)).

The conversion has two layers. `boardPasswordEncode` packs the board into a stream of bits, at most `PASSWORD_BYTES` (`0x118`, 280) bytes long. `boardPasswordToText` then writes each byte as one glyph of a table of 256 glyphs and appends one check glyph per line and a final count glyph. `boardPasswordTextBuild` runs both and leaves the text empty when the board does not fit.

### The bit stream

`bitStreamWrite(value, count, bytes, &offset)` appends the lowest `count` bits of `value` at bit `offset`, least significant bit first. Bit `n` of the stream is bit `n % 8` of byte `n / 8`, so the first field of a byte fills its low bits. `bitStreamRead` reads in the same order. The encoder writes four sections:

| Section | Fields | Bits |
| --- | --- | --- |
| Cells | A list of 4-bit codes over all 2888 cells | 4 per code |
| Gimmicks | A count, then for each gimmick its home cell (group, row, column), its colour, direction and travel | 4, then 5 + 3 + 5 + 2 + 3 + 3 = 21 each |
| Start cells | A count, then for each start cell its cell index and its slot | 2, then 12 + 2 = 14 each |
| Counters | `counterA` (the quota) and `counterB` (the stock of characters) | 7 + 7 |

After each code, each gimmick, each start cell and the counters the encoder checks the length, and returns -1 as soon as the stream reaches 280 bytes. The result is the length in bytes, rounded up.

### The cell codes

The cells are walked in the order of the board array: cell group 0 to 18, within it row 0 to 7, within it column 0 to 18. The walk index is `group × 152 + row × 19 + column`, the cell index of the board ([Board coordinates](hakox-engine.md#board-coordinates)). Each cell becomes a code:

| Cell value | Meaning | Code |
| --- | --- | ---: |
| 0 | empty | 0 |
| 1 | block | 3 |
| 2 to 5 | slopes | 4 to 7 |
| 19 to 23 | goals of slot 0 to 3 and of any character | 8 to 12 |
| 6 to 13 | gimmick and far ends | 0 |
| 14 to 18 | start cells | 0 |
| 24 | route of a gimmick | 0 |

Gimmicks, their routes and start cells are written as empty cells, because their own sections rebuild them. Codes 13 to 15 are never written.

Then the empty cells are packed into runs. The encoder looks at each empty cell and counts the empty cells from there, up to 255:

| Run length | Written as |
| --- | --- |
| 1 | code 0 |
| 2 to 15 | code 1, then the length as one 4-bit field |
| 16 to 255 | code 2, then the length as two 4-bit fields, high nibble first |

A longer run is cut into pieces of 255 and the rest. All codes are 4 bits, so two codes fill one byte, the first in the low nibble. The cells of an empty board take 11 runs of 255 and one of 83, 36 codes or 18 bytes.

### Gimmicks, start cells and counters

The gimmick section counts the gimmick records whose travel is not -1 (up to ten) and writes the count in 4 bits. For each such gimmick it writes the cell group (5 bits), the row (3), the column (5), the colour (the cell value minus 6, 2 bits), the direction (3 bits, 0 to 5) and the travel (3 bits, up to 7). The route and the far end are not written.

The start cell section writes the number of start cells in 2 bits, then for each start cell its walk index (12 bits, 0 to 2887) and its slot (the cell value minus 14, 2 bits). Two bits hold only the values 0 to 3, and both fields suffer from it. A board with four start cells, which the editor allows ([Starting play](hakox-engine.md#starting-play)), writes the count as 0 but still writes the four entries, and a reader takes the first entry as the two counters, so such a password gives a wrong board. The start cell of a random character (value 18, slot 4) is written as slot 0 and comes back as the start cell of slot 0.

The two counters follow in 7 bits each, so a password keeps a quota and a stock of 0 to 127.

### From bytes to text

`boardPasswordToText` uses text entry `0x24B` of `Message.Dat` as its glyph table: 256 entries of 4 bytes. An entry holds one two-byte character followed by "`__`", or two two-byte characters. Byte `b` of the stream becomes entry `b`: its first character always, its second character when it is not padding. The contents of the table are in the language file and not in the code.

The text is then cut into lines for the checks. The function walks the characters two bytes at a time and adds up, for each character, its position in the glyph table string as a character index (`textFindChar` of `src/ov04/text_util.c`). For a glyph that is a single character at entry `n` that position is `2n`, because each entry takes two character places. A line ends after 20 characters, except when the next character is on the list of characters that may not start a line (text entry `0x24D`, `textIsNoLineStartChar`), and the last line ends with the text. At the end of each line the check glyph is entry `sum % 256` of the table.

All check glyphs are appended after the text, followed by one last glyph: the entry whose number is the count of two-byte characters in the check part. With one-character glyphs that is the number of lines.

The reader assumes that the second character of a two-character glyph is one that may not start a line. That is how it tells a two-character glyph from two separate glyphs, and it is the reason why a line never starts with such a character.

```mermaid
flowchart TD
    B["board 0<br/>2888 cells, 10 gimmicks"] --> C["cell codes 0..12<br/>start cells collected"]
    C --> R["empty runs packed<br/>codes 0, 1 n, 2 h l"]
    R --> W["bitStreamWrite, LSB first<br/>codes, gimmicks, starts, counters"]
    W --> L{"280 bytes reached?"}
    L -->|yes| F["-1: message 0x2FF"]
    L -->|no| G["one glyph per byte<br/>from entry 0x24B"]
    G --> K["lines of 20 characters<br/>check glyph = sum % 256"]
    K --> T["text + check glyphs<br/>+ count glyph"]
    T --> S["textFormatWrapped<br/>password screen"]
```

### A worked example

Take an empty board and place four cells on it:

| Cell (group, row, column) | Value | Walk index |
| --- | --- | ---: |
| (9, 0, 9) | 1, a block | 1377 |
| (9, 0, 10) | 1, a block | 1378 |
| (9, 1, 9) | 14, the start cell of slot 0, on the first block | 1396 |
| (9, 1, 10) | 23, the goal of every character, on the second block | 1397 |

The board has no gimmick, a quota (`counterA`) of 1 and a stock (`counterB`) of 3. One character appears on the start cell, walks one cell onto the goal and the stage is cleared.

**The cell codes.** Cells 0 to 1376 are empty, a run of 1377. Cells 1377 and 1378 are blocks, code 3 each. Cells 1379 to 1396 are a run of 18 empty cells, because the start cell 1396 counts as empty. Cell 1397 is the goal of every character, code 12. Cells 1398 to 2887 are a run of 1490.

| Piece | Codes (hexadecimal) |
| --- | --- |
| run of 1377 = 5 × 255 + 102 | `2 F F` five times, then `2 6 6` (102 = `0x66`) |
| two blocks | `3 3` |
| run of 18 | `2 1 2` (18 = `0x12`) |
| goal | `C` |
| run of 1490 = 5 × 255 + 215 | `2 F F` five times, then `2 D 7` (215 = `0xD7`) |

That is 18 + 2 + 3 + 1 + 18 = 42 codes, 168 bits, which fill the bytes 0 to 20 exactly. Each byte holds two codes, the first in the low nibble, so the codes `2 F` give the byte `0xF2` and the codes `F 2` the byte `0x2F`:

```
code pair   2F F2 FF 2F F2 FF 2F F2 66 33 21 2C 2F F2 FF 2F F2 FF 2F F2 D7
byte        F2 2F FF F2 2F FF F2 2F 66 33 12 C2 F2 2F FF F2 2F FF F2 2F 7D
index        0  1  2  3  4  5  6  7  8  9 10 11 12 13 14 15 16 17 18 19 20
```

The first line lists each pair of codes in stream order, the second the byte they make. Byte 8 holds the length `6 6` that ends the first run, byte 9 the two blocks, byte 10 the code 2 and the high nibble 1 of the run of 18, and byte 11 its low nibble 2 together with the goal code `C`. The last byte, 20, holds the end `D 7` of the final run as `0x7D`.

**The other sections**, from bit 168 on, written least significant bit first:

| Field | Value | Bits (in stream order) |
| --- | --- | --- |
| gimmick count | 0 | `0000` |
| start cell count | 1 | `10` |
| start cell index | 1396 = `0x574` | `001011101010` |
| start cell slot | 0 | `00` |
| `counterA` | 1 | `1000000` |
| `counterB` | 3 | `1100000` |

These 34 bits end at bit 202, and the stream is 26 bytes long. Cut into bytes:

| Byte | Bits 0..7 | Value |
| ---: | --- | --- |
| 21 | `0000 10 00` | `0x10` |
| 22 | `10111010` | `0x5D` |
| 23 | `10 00 1000` | `0x11` |
| 24 | `000 11000` | `0x18` |
| 25 | `00` and six padding bits | `0x00` |

The packed board is:

```
F2 2F FF F2 2F FF F2 2F 66 33 12 C2 F2 2F FF F2 2F FF F2 2F
7D 10 5D 11 18 00
```

**The text.** Write `G[n]` for the glyph of entry `n` of table `0x24B`, and assume that every glyph is one character that is allowed at the start of a line. The text is then 26 characters: `G[0xF2] G[0x2F] G[0xFF] …` up to `G[0x00]`.

The first line is the first 20 characters. Their bytes add up to 3119, and since a single glyph `n` counts as `2n`, the line sum is 6238. The check glyph is `G[6238 % 256]` = `G[94]`. The second line holds the last six characters, bytes `7D 10 5D 11 18 00`, which add up to 275. The line sum is 550 and the check glyph is `G[550 % 256]` = `G[38]`. The check part has two characters, so the count glyph is `G[2]`.

The finished password is 29 characters:

```
G[F2] G[2F] G[FF] G[F2] G[2F] G[FF] G[F2] G[2F] G[66] G[33]
G[12] G[C2] G[F2] G[2F] G[FF] G[F2] G[2F] G[FF] G[F2] G[2F]
G[7D] G[10] G[5D] G[11] G[18] G[00] G[5E] G[26] G[02]
```

With single-character glyphs every line sum is even, so only the 128 even entries of the table can appear as check glyphs.

### The wrapped display

`textFormatWrapped(password, wrapped)` prepares the text for the screen. It starts with the 11-character prefix "`<s0>$prop0;`" (a font size and proportional spacing command of the [text system](../../libraries/fonts-and-text.md)), copies the password and inserts the line break `\n` after every 40 bytes (20 two-byte characters) at a place where a line may start. When a previous check found a wrong part (`gPasswordWrongText` or `gPasswordWrongCheck` not empty), it finds that part in the wrapped text with `textFindSkippingAscii`, which skips the ASCII commands, and puts the colour command `$col6060c0;` before it and `$colc0c0c0;` after it, so the wrong part shows in a different colour from the grey rest. In that function the variable `matchStart` receives the start of the match and `matchEnd` its end.

### Reading a password

`boardPasswordEnter(board, text)` is the reader. It first compares the text with ten fixed names, the text entries 591 to 600: "Mokyo", "A", "Mukya", "Uki", "Hoge", "Fugya", "Naha", "Mupo", "Kukeke" and "Pupupu". A match clears board 0, loads stage `60 + i` into it and builds its models, whatever board the caller asked for, so these ten names open the stages 60 to 69 of the first extra world. Any other text goes to `boardPasswordFromText`:

1. The text is copied to `gPasswordText` and read two bytes at a time. When the character after the current one may not start a line, the two are looked up as one two-character glyph, otherwise the current one is looked up as a single glyph. The glyph number becomes the next byte.
2. The last byte is the count of check characters. When it is not smaller than the text length minus 1 the text is refused.
3. The check part is cut off the end of the text. Its line-start characters are counted to find the number of lines, and the check values are taken from the bytes before the count.
4. The text is walked again with the line rules of the writer. For each line the sum is compared with its check. A wrong line is copied to `gPasswordWrongText`, the check part to `gPasswordWrongCheck`, and the function returns -1.
5. Otherwise it returns the byte count.

`boardPasswordDecode(bytes, board)` then rebuilds the board. It reads codes until the walk has passed the last cell. Code 0 writes an empty cell, codes 1 and 2 skip the cells of a run, codes 3 to 12 write the cell values back. The cells of a run are skipped, not cleared, so the reader expects a cleared board. Each gimmick is written as its home cell (value 6 plus the colour), a route of value 24 on the cells 1 to travel - 1 along its direction (the step tables `gDirectionCellStepX`, `Y` and `Z` of the engine), and the far end (value 10 plus the colour) at the last cell. The start cells are placed from their indices, and the two counters are read last. Finally `boardSetDefaultCamera` gives the board the camera of [Bitmaps](#bitmaps).

No function of the overlay calls `boardPasswordEnter`, and with it `boardPasswordFromText` and `boardPasswordDecode` are unused. The password screen only writes passwords. The three helpers `textOffsetOfPosition`, `textPositionOfOffset` and `textHasPosition` of `src/ov04/password.c`, which convert between a byte offset and a (column, row) position in a text wrapped at 20 characters, have no caller either. They belong to the input side of the passwords, which the game no longer offers: the notice screen of the editor menu carries the header "---- Password Entry ----" and the text "Sorry! The password function was abolished." ([The password screen and the notice screen](#the-password-screen-and-the-notice-screen)).

```mermaid
flowchart TD
    T["typed text"] --> N{"one of the ten<br/>names 591..600?"}
    N -->|yes| S["boardLoadStageFile(0, 60 + i)"]
    N -->|no| F["boardPasswordFromText<br/>glyphs to bytes"]
    F --> C{"count and line<br/>checks right?"}
    C -->|no| W["gPasswordWrongText,<br/>gPasswordWrongCheck"]
    C -->|yes| D["boardPasswordDecode<br/>cells, gimmicks with routes,<br/>starts, counters"]
    D --> K["boardSetDefaultCamera"]
```

## 13. The HUD

The play screen has no window frames. Its heads-up display is made of placed records: the counter line at the top left, the timer at the top right, the combo digits and texts that fly across the screen, the camera lock icon and the message log. All the functions that write them are in `src/ov04/hud.c`. The numbers they show live in the state block (`characterStock`, `progressCount`, `quota`, `elapsedFrames`, `comboCount`).

### Layout

The screen of the minigame is 512 pixels wide and 448 high, and placed record positions are the centres of the sprites in those pixels. The following sketch places the elements at their target positions:

```
x:  0        100       200       300       400       512
y 0 +----------------------------------------------------+
    |  R R > p p P P / Q Q      * MM:SS:HH        [lock] |  y 20..32
 50 | +NN                                         combo  |
    |                                             digits |
    |                                             fly to |
    |                                             x 480  |
200 |                  combo message                     |
    |              (x 160..384, y count*38+38)           |
256 |    stage text (record 26, x 96)                    |
    |                                                    |
400 | message log, 4 rows (from x 8, y 408 up)           |
448 +----------------------------------------------------+
  R R      remaining stock, records 107-108, x 28 and 59
  >        record 109, x 90
  p p      progress thousands and hundreds, half size, records 110-111, x 112 and 128, y 20
  P P      progress tens and ones, records 112-113, x 152 and 183
  /        record 114, x 214
  Q Q      quota, records 115-116, x 245 and 276
  *        record 117, x 320, y 30
  MM:SS:HH small digits, records 118-125, x 342 to 433
  [lock]   camera lock icon, record 106, (470, 32)
```

### The counter line

`hudDrawCounters` is called by `boardPlayStart` when a real stage starts. It writes the string "`00>0000/00`" as a record text from record 107 at (28, 28), with a glyph width of 31 and the big digit set 0, and the string "`* 00:00:00`" from record 117 at (316, 30), with a glyph width of 13 and the small digit set 1 ([Words made of records](#words-made-of-records)). A space takes no record, so the timer digits are the records 118, 119, 121, 122, 124 and 125, with the colons in 120 and 123. Record 117, the star, is moved 4 pixels to the right. Then the counter line is rearranged: the progress thousands and hundreds (records 110 and 111) shrink to half size and move up to (112, 20) and (128, 20), and the records 112 to 116 move to x 152, 183, 214, 245 and 276 at y 28. The line then reads as two big digits of stock, an arrow, a four-digit progress with its two leading digits small, a slash and the quota.

The string of `hudDrawCounters` writes the tens and ones of the progress into both the first and the second pair of progress digits, which would show 12 as "1212". The progress is always 0 when the function runs, so all four digits are 0 and the slip is never visible. Later changes write each digit correctly.

The three values change through two functions:

| Function | Value | Range | Flash |
| --- | --- | --- | --- |
| `hudChangeCharacterStock(change)` | `characterStock`, the stock | 0 to 99 | red (192, 32, 32) on a loss, green (32, 192, 32) on a gain, then back to grey 128 at speed 4 |
| `hudAddProgress(change)` | `progressCount`, the escaped characters | 0 to 9999 | blue (32, 32, 192) on records 110 to 113, then back to grey |

The new digit kinds are written straight into the `kind` of the records, so the number changes at once while the colour fades back.

The stock is the count of characters that can still appear. It drops by 1 each time a character appears (`actorTableSpawn`) and rises by `comboCount - 1` for each character that enters a goal during a combo. When it is 0 and no character is on the board the stage is lost ([Game over](hakox-engine.md#game-over)). The stock is therefore closer to a number of lives than to the number of characters still to come, and a stage can last longer than its starting stock when the player makes combos.

`hudAddProgress` counts only in modes 9 and 21 and only positive changes. When the progress reaches one of the milestones 100, 200, 300, 400, 500, 600, 700, 800, 900, 1000, 3000, 5000 and 9999, it adds one of the texts `0x23E` to `0x24A` to the message log.

### The timer

`hudUpdateTimer` runs at the start of every frame of `boardPlayUpdate`. It caps `elapsedFrames` at 27000 (`TIMER_FRAMES_MAX`, fifteen minutes at 30 frames per second) and writes minutes, seconds and hundredths into the six small digit records: `elapsedFrames / 1800`, `elapsedFrames / 30 % 60` and `(elapsedFrames % 30) / 30 × 100`. The clock stops at 15:00:00, and a stage that takes longer is recorded with that time.

### Scores of two players

`scoreAdd(player, points)` adds to `score[0]` or `score[1]` only while the lanes are split between the two ports (mode bit `0x200000`), capped at 10000 (`SCORE_MAX`). The gimmick code calls `scoreAdd(liftPad[lane], 1)` each time a lane moves out, so each player scores one point per press of a lane that belongs to them. Nothing in the overlay reads the two scores back: they are zeroed at the start of play and when the lanes are split, never shown and never saved.

### Combos

A combo is a series of characters that enter goals with less than 30 frames between them ([Goals, combos and the end of a stage](hakox-engine.md#goals-combos-and-the-end-of-a-stage)). The HUD shows it twice.

`hudShowComboCount(count, position, showScore)` runs for every goal from the second character of a combo on (count 2 or more). The slot is the count capped at 9. The digit of the slot (big digit set) appears in record `84 + slot` at the screen position of the character, at scale 4 and alpha 0, and flies to (480, slot × 38) at the right edge while it shrinks to 1 and fades in. Its lifetime is `slot × 15 + 60` frames, so longer combos stay longer. A combo of five thus leaves the digits 2, 3, 4 and 5 stacked down the right edge at y 76, 114, 152 and 190. In play (`showScore` set) the function also writes "+NN" as a record text from record 102 at (32, 56) with small digits and a lifetime of 90 frames. NN comes from `gComboLifeBonus`: 0, 0, 1, 3, 6, 10, 15, 21, 28, 36 for the counts 0 to 9. The value for a count `n` is `n(n - 1)/2`, the sum of the stock gained by the whole combo so far, so the "+NN" text tells the player how many characters the combo has added to the stock. The name of the table fits that reading: its values count lives.

`hudShowComboMessage` runs when the combo timer of `boardPlayUpdate` runs out. For counts 2 to 8 it writes one of the texts `0x382` to `0x388` as a record text from record 91 at y `count × 38 + 38` with a lifetime of 120 frames. The texts are the words "YES!", "GOOD!", "NICE!", "GREAT!", "AMAZING!", "AWESOME!" and "FANTASTIC!" for the counts 2 to 8. They start further left for longer combos (x 384, 352, 352, 320, 256, 192 and 160), because the words get longer. Then it sets `comboTimer` to -1 and `comboCount` to 0. The message shares the records 91 to 93 with the digits of combos of 7 to 9, and replaces them when both are on screen.

```mermaid
flowchart TD
    G["character enters a goal"] --> C["comboCount + 1,<br/>comboTimer = 30"]
    C --> S["stock + (comboCount - 1)<br/>hudChangeCharacterStock, green"]
    S --> D{"comboCount >= 2?"}
    D -->|yes| H["hudShowComboCount<br/>digit flies to x 480,<br/>+NN at (32, 56)"]
    D -->|no| W
    H --> W["60 frames later:<br/>hudAddProgress(1), blue"]
    T["comboTimer reaches 0"] --> M["hudShowComboMessage<br/>text 0x382..0x388,<br/>combo reset"]
```

### Other elements

- The camera lock icon is record 106, sprite kind 77 at (470, 32) with alpha 127. The main loop shows it while mode bit `0x20` is set and fades it when the bit clears.
- The stage text at record 26 is written by `boardPlayStart` and fades at frame 60 of the stage together with the records 26 to 41.
- The message log ([The message log](#the-message-log)) sits at the lower left and shows the stage name at the start, the progress milestones, the replies to cheat codes and the remarks of SELECT.

## 14. The background

The space around the board has four layers: a background model, a net of lines that moves like a liquid surface, a set of lights that changes with the world, and two screen overlays that darken the picture. `src/ov04/backgroundModel.c` owns the first and the lights. It draws nothing itself, and the net is in `src/ov04/hud.c`.

### The background model

The background is a model of the pool, kind 45 (`bgTt`) or 46 to 51 (`bg01` to `bg06`), placed in transform slot 5 at (9.5, 0, 9.5), the middle of the board. The board change picks it at the swap (`45 + variant` for the worlds, 45 for the other groups) and the editor uses 45 when none is set.

`backgroundModelSet(kind)` starts a change of background:

1. When slot 5 already shows that kind, nothing happens.
2. The sound of the old background is stopped (`soundIdVoicesReset(soundHandle)`).
3. `nextKind` is set and `fadeFrame` is set to 0.
4. For a real kind, `backgroundLightsLoad(kind - 45)` copies the three line segments of entry `kind - 45` of `gBackgroundLightTable` into the light set 2 of the state block, the lights of the characters ([Lights](hakox-engine.md#lights)). Each background thus comes with its own lighting.

`backgroundFadeUpdate` runs every frame from the main loop and plays the change over 60 frames:

| Frames | Effect |
| ---: | --- |
| 0 to 30 | `fadeColor` (all four channels) falls from 1 to 0 |
| 30 | The new model is put into slot 5, and its sound starts: `soundPlay(-1, 4, kind - 44)`, sound 1 to 7 of bank 4 for the models 45 to 51. The handle is kept in `soundHandle` |
| 31 to 59 | `fadeColor` rises from 0 back to 1 |
| 60 | `fadeFrame` becomes -1 and the fade ends |

`fadeColor` is the colour scale that the 3D pool sets with `pxySetColorScale` when it draws, so the old background darkens to black and the new one brightens from black. A kind of -1, used by the exit sequence, fades the model out and puts nothing in its place.

```mermaid
stateDiagram-v2
    [*] --> Idle: fadeFrame = -1
    Idle --> Darken: backgroundModelSet(kind)<br/>old sound stopped,<br/>lights of kind loaded
    Darken --> Swap: frame 30
    Swap --> Brighten: model in slot 5,<br/>bank 4 sound kind - 44
    Brighten --> Idle: frame 60
```

### The default lights

`edgeBuffersReset` sets the three light sets (`edgeBuffers` of the state block) to plain defaults once per round: the clear bits of the six directions and the view direction are 0, every `w` is 1, the six colours are white (1, 1, 1, 1), the ambient colour is 0.8 and the lower ambient colour is 1. The light directions are left as they were. The lights themselves are described on the engine page ([Lights](hakox-engine.md#lights)).

### The background net

The net is a grid of 22 × 22 points (`BACKGROUND_GRID_SIZE`) whose heights move like the surface of water. `backgroundNetReset` sets all heights of both planes to 1.5, all speeds to 0 and gives each point a random delay of 1 to 59 frames, and sets `backgroundEnabled` to 1 and `backgroundFrame` to 0.

**The wave.** `backgroundNetUpdate` runs once per frame, from `placedRecordsDraw` in `src/ov04/transform_pool.c`. For every inner point (rows and columns 1 to 20, while the outer ring stays at rest) it computes the pull of the eight neighbours:

```
pull  = (h[r+1][c] + h[r-1][c] + h[r][c+1] + h[r][c-1] - 4 h[r][c])
      + 0.70710677 x (h[r+1][c+1] + h[r-1][c+1] + h[r+1][c-1] + h[r-1][c-1] - 4 h[r][c])
v[r][c] = (v[r][c] + pull / (6.8284273 x 4.0)) x 0.96
h'[r][c] = h[r][c] + v[r][c]
```

The diagonal neighbours count `1/√2` (0.70710677), and 6.8284273 is the sum of the weights, `4 + 4/√2`. The factor 4.0 is `gBackgroundWaveInertia` and the damping 0.96 is `gBackgroundWaveDamping`. The new heights go into the second of two planes, and the planes swap at the end of the pass, so every point reads its neighbours from the same moment. A push spreads out as a ring and dies away within a few seconds.

**The pushes.** `backgroundNetImpulse(row, column, strength)` adds `strength` times a 5 × 5 kernel to the speeds around a point:

```
0.08  0.11  0.25  0.11  0.08
0.11  0.35  0.50  0.35  0.11
0.25  0.50  1.00  0.50  0.25
0.11  0.35  0.50  0.35  0.11
0.08  0.11  0.25  0.11  0.08
```

The grid point of a board cell is (cell group + 1, column + 1), so the net reaches one cell beyond the board on every side. Three places push it:

| Caller | Strength | When |
| --- | ---: | --- |
| `src/ov04/actor.c` | 1.0 | A falling character goes below height 1.5, the rest height of the net. Sound 5 of bank 3 plays at the same moment |
| `src/ov04/board_play.c` | 0.5 | The editor cursor moves while it is in row 0 or 1, near the net |
| `src/ov04/board_play.c` | 0.25 | A gimmick moves |

**The drawing.** `backgroundNetDraw` runs every frame from the main loop. For each point it draws a line to the next row and a line to the next column, at x `origin.x + row - 1`, z `origin.z + column - 1` and the current heights as y, in the grid colour. A line appears only once `backgroundFrame` has reached the delay of the point it leads to, so when the net is switched on it appears line by line over about two seconds. The main loop counts `backgroundFrame` up while `backgroundEnabled` is 1 and down while it is -1, which makes the net disappear in the same scattered way.

`worldLineDraw(start, end, colour)` draws one line. It refuses ends that are not 16-byte aligned and a start outside `0x100000` to `0x1FB0000`, a check that the vectors lie in main memory. It projects both ends with the active camera of studio 0 and refuses lines with a clipped end. The GS packet in the direct queue sets `TEST_1` to the depth test GEQUAL, the colour in `RGBAQ`, `PRIM` to a line strip and two `XYZF2` vertices, and `xglDirectQueueDefer(0, 4)` queues it. `worldLineDrawGradient`, the same with a colour per end (Gouraud shading), has no caller.

**The colour.** The grid colour is `gBackgroundNetColor`. It moves a twelfth of the way to `gBackgroundNetColorTarget` each frame in the main loop, so colour changes take about half a second. `backgroundNetColorReset` sets both to black with an alpha of 128. `backgroundNetColorTargetSet` sets the target directly, and `backgroundNetColorPresetSet(index)` takes it from `gBackgroundColorPresets` in `src/ov04/transform_pool.c`:

| Preset | Red | Green | Blue | Used for |
| ---: | ---: | ---: | ---: | --- |
| 0 | 0 | 0 | 128 | world 1, and the editor |
| 1 | 48 | 128 | 48 | world 2 |
| 2 | 128 | 32 | 32 | world 3 |
| 3 | 128 | 128 | 128 | world 4 |
| 4 | 0 | 128 | 128 | world 5 |
| 5 | 0 | 128 | 0 | world 6 |
| 6 | 128 | 64 | 128 | group 6 |
| 7 | 0 | 128 | 128 | group 7 |
| 8 | 0 | 64 | 128 | the saved boards |
| 9 | 96 | 96 | 96 | the menu boards, and the editor when it opens during a board change |

`boardPlayStart` and the ready screen select the preset of the stage group. The ready screen switches to grey (127, 127, 127) while the lanes are split between two players, and the exit sequence fades the net to black.

```mermaid
flowchart LR
    A["actor.c: character below 1.5"] -->|"1.0"| I["backgroundNetImpulse<br/>5 x 5 kernel"]
    E["board_play.c: editor cursor"] --> I
    L["board_play.c: gimmick moves"] -->|"0.25"| I
    I --> V["speeds"]
    U["backgroundNetUpdate<br/>(from placedRecordsDraw)"] --> V
    V --> H["heights, two planes"]
    H --> D["backgroundNetDraw<br/>worldLineDraw per line"]
    C["colour target<br/>(preset, grey, black)"] --> K["grid colour,<br/>1/12 per frame"]
    K --> D
```

### Fades and overlays

Three fades of the main program darken the whole picture. The overlay only switches them on and off.

- **The black bands** (fade block A, `gsLetterboxFadeDraw` of `src/main/gs_packet_setup.c`). `gsLetterboxFadeSet(1)` makes two black bands slide 30 pixels in from the top and bottom edges, the look of a film. The stage scripts of `src/ov04/board_script.c` switch them on and off, and the title screen, the start of play and the editor switch them off.
- **The dimming** (fade block B, `gsMenuDimFadeDraw`). `gsMenuDimFadeSet(1)` fades in a full-screen packet whose alpha rises to 70 (`fadeLayerAppend`). The packet is the template `gFadeLayerTemplate` of `src/main/windowFrame.c`: a sprite over the whole screen in black (red, green and blue 0) with alpha blending of the source over the picture, so at alpha 70 of 128 it darkens the scene behind the text to a little less than half of its brightness. Almost every menu of this page switches it on when it opens and off when it gives back the play screen.
- **The global fade** (filter 35, GLOBAL FADE, of the [screen effects](../../libraries/screen-effects.md#global-fade-35-prev-fade-39-and-post-fade-40)). `screenFadeFromBlack(n)` and `screenFadeToBlack(n)` in `src/ov04/helpers.c` store `n` as the length in frames of the payload `gScratchpadSendValue` (length, colour 0, 0, 0, alpha 128) and send it with `filterGlobalFadeAwayStart` or `filterGlobalFadeInStart`. Mode 0 fades from black to the picture and mode 1 from the picture to black. The minigame uses mode 0 for 60 frames at the start of a round and for 20 frames after the countdown of mode 2, and mode 1 for 22 frames at tick 135 of the exit sequence.

Both fade blocks step by 0.1 per frame, so they take 10 frames to appear or disappear. They are drawn by `placedRecordsDraw` before the sprites, so the HUD and the titles stay bright above them.

## 15. Text helpers and small functions

`src/ov04/text_util.c` holds the music functions of [Music](#music) and the helpers for two-byte text that the password code uses. All texts of the minigame are EUC two-byte text mixed with one-byte ASCII commands of the font system.

| Function | Effect | Used by |
| --- | --- | --- |
| `textIsNoLineStartChar(char)` | 1 when the two-byte character is in the list of text entry `0x24D`, the characters that may not start a line | password writer, reader and wrapper |
| `textIsFullWidthSpace(char)` | 1 for the full-width space (`A1 A1`) | no caller |
| `textFindChar(text, char)` | The character index (byte offset / 2) of the first occurrence of a two-byte character, or -1 | the line sums of the passwords |
| `textCopyRange(dest, src, first, last)` | Copies the bytes `first` to `last` and ends the copy with a zero | the password reader |
| `textInsert(text, insert, position, count)` | Inserts `count` bytes (-1 for all) at `position` and moves the rest back | the colour marks of `textFormatWrapped` |
| `textFindString(text, word)` | The offset of a string in a text | `stageTextTemplatesInit`, for the digit places of the templates |
| `textFindSkippingAscii(text, word, &end)` | Finds a two-byte string in a text whose ASCII bytes (the commands) are skipped, and returns where the match starts and ends | the colour marks of `textFormatWrapped` |
| `textDeleteRange` | Removes a range of bytes | no caller |

`src/ov04/password.c` adds `textCountLineStartChars` (the number of characters that may start a line, used to count the check lines) and the three unused position helpers of [Reading a password](#reading-a-password).

`src/ov04/helpers.c` holds four small functions:

| Function | Effect |
| --- | --- |
| `screenFadeFromBlack(frames)` | The fade from black of [Fades and overlays](#fades-and-overlays). Callers: `screenCountdownTick` (20) and the round set-up of the main loop (60) |
| `screenFadeToBlack(frames)` | The fade to black. Caller: `screenExitUpdate` (22) |
| `colorScaleChannels(colour, scale)` | Scales the red, green and blue bytes of a packed colour and keeps the top byte. Used by `menuCursorInit` to darken the lower menu entries |
| `fontResourceGet` | Returns resource 1, the font texture `Picture.xtx`. No caller |

The names of the two scratchpad functions describe the transport, the parameter block in the EE scratchpad that `filterGlobalFadeAwayStart` and `Mode1` of `src/main/filter.c` fill, and not the effect. "End" and "Start" match the fade from black and the fade to black, the end and the start of a dark screen.

## 16. Numbers

| Item | Value |
| --- | --- |
| Overlay | `OV04.OVL`, `0x3F6A4` bytes at `0x00A80000` |
| Main loop | `minigameMainLoop` at `0x00AA0C30` |
| Work area | from `0x00980000`, board table at `0x00995A90` |
| State block | `gScreenModeControlStorage` at `0x00AA9320`, `0x42F0` bytes |
| Option block | `0xF620` bytes, saved at `0x004B714C` |
| Resources | 107 (text, font, world table, 52 models with textures) |
| Sound files | 22 (`MINI_SYS.dap` and 21 voice files) |
| Stage files | 100, `Stage_0000.BMP` to `Stage_0909.BMP` |
| Characters | 21, four selected |
| Screen modes | 39 values (0 to 38), 36 with a screen function |
| Placed records | 126 |
| Message slots | 32 |
| Message log | 8 line records, 4 rows shown |
| Best records | 5 times and 5 scores per stage |
| Spawn delays | 250 to 300 frames at first, 25 to 30 at the fastest |
| Password | at most 280 bytes, 20 glyphs per line, 256 glyphs |
| Background net | 22 × 22 points |
