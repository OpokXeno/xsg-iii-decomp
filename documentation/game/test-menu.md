# The channel test program

The executable of *Xenosaga Episode III* contains a developer test program for the screen effects. Its menu is titled TEST MENU (in full-width Japanese letters) and has one entry, "1. Screen effect test". Behind that entry sits a settings page with 35 rows. Twenty-eight of them switch on one full-screen filter or one laboratory test filter, each with its own page of parameters. The other rows choose a character model and a map to look at, open the options page (clear colour, scissoring, camera speeds), start the screen-break transition of the encounter, and leave the program.

The two source files carry names that point elsewhere. `src/main/effectTestPages.c` is not about movies or sound cues, and `src/main/channelTableDebug.c` holds both the TEST MENU loop and the generic menu engine that draws the pages. In the terms of the code, a "channel" is one row of a menu page, and the functions named "cue" are small handlers that move a row's value up or down inside a range. The program that results is a test bench. A tester picks a filter, turns it on, changes its numbers with the pad while the filter runs over a live 3D scene, and walks a free camera around the scene with the analogue sticks.

Nothing in the game starts the program. No function in `src/` calls `effectTestMenuRun`, and no data table stores its address. The text it draws goes through a debug print function that is switched off in the shipped build, and the two host file functions it needs to load its models are stubs that print a message and stop the machine (see [debug-tools.md](debug-tools.md)). The page describes the code in full, because it shows how the filters of [screen-effects.md](../libraries/screen-effects.md) are parameterised and which values their authors considered normal.

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/main/channelTableDebug.c` | `effectTestMenuRun` (the TEST MENU loop) with its row table, the generic channel table engine (`channelTableBegin`, `channelTableMenuUpdate`, `channelTableEnterChild`, `channelTableResetRecords`), three debug print wrappers and the enable flag of the engine |
| `src/main/effectTestPages.c` | The data and callbacks of the screen effect test: 32 page tables with all rows, labels and ranges, 21 seed functions and 5 reset functions that give the defaults, 22 stepper functions for small enumerations, 11 text formatting functions, 29 empty callbacks, the set-up of the test scene (`effectTestInit`, `effectTestUpdate`, `effectTestReleaseActors`), the free camera (`effectTestCameraMove`) and the per-frame filter request loop (`effectTestRequestFilters`) |

The page also names code of other files that the test program calls. The numeric steppers `cycleStepARange255` and its 21 numeric relatives (22 in all) are in `src/main/cycleStep.c`, the wrapping arithmetic is `cyclicValueStepUp` and `cyclicValueStepDown` in `src/main/cyclicValue.c`, the file loader `testLoadFile` is in `src/main/test.c`, the host file stubs `xglDebFileSize` and `xglDebFileRead` are in `src/main/xglDebugFile.c`, and the filters are in `src/main/filter.c`.

## 1. What the program is

The program has three layers. The top layer is `effectTestMenuRun`, a loop that lists the test entries (there is one) and runs the chosen entry in three calls: a start function, an update function that runs every frame until it returns 0, and a finish function. The entry of the screen effect test uses `effectTestInit`, `effectTestUpdate` and `effectTestReleaseActors`.

The middle layer is the channel table engine in `src/main/channelTableDebug.c`. It owns a stack of up to ten menu pages, reads the pad, moves a cursor, calls the handler functions stored in the rows and prints every row as one line of debug text. It knows nothing about filters. A page is only a table of rows in memory.

The bottom layer is the content in `src/main/effectTestPages.c`. Every filter has a page. Every frame `effectTestRequestFilters` looks at the 28 on and off switches of the settings page. For each switch that is on it copies the numbers of the filter's page into an argument block and asks the filter system for the filter. For each switch that is off it calls the release function of the filter system with the filter number (section 8 explains why this does not touch the test's own request). The filters therefore run exactly as they do when a cutscene or a camera requests them through the same directory table, and the test only supplies the numbers.

```mermaid
flowchart TD
    A["effectTestMenuRun<br/>TEST MENU, 1 entry"] -->|"Circle: start"| B["effectTestInit<br/>load models, build pages"]
    B --> C["effectTestUpdate<br/>every frame"]
    C --> D["effectTestRequestFilters<br/>28 switches, one filter each"]
    C --> E["channelTableMenuUpdate<br/>pad input and page drawing"]
    C --> F["effectTestCameraMove<br/>free camera, sticks"]
    C --> G["XenoActorDrawMotion<br/>chosen character and map"]
    D -->|"slotSetupMode0"| H["filter system<br/>src/main/filter.c"]
    E --> I["pages in effectTestPages.c<br/>rows, labels, ranges"]
    C -->|"EXIT row sets the flag"| J["effectTestReleaseActors<br/>finish function"]
    J --> A
```

The diagram shows who calls whom. The filters are drawn by the normal frame loop after the test scene, because requesting a filter only fills a slot record (see [screen-effects.md](../libraries/screen-effects.md)).

## 2. How the program is reached

### Callers

The function `effectTestMenuRun` has no caller in the source. No function of the main executable or of the three overlays calls it, and no table in `src/` contains a pointer to it. The developer test menu of the game, `debugTestMenuMain` in `src/main/debugTestMenu.c`, is the obvious place for a launcher. It lists sixteen other scenes (event viewer, movie viewer, motion viewer, glow, water, blend, culling and others) and the screen effect test is not among them. The menu that this page describes is therefore a separate and smaller launcher with its own title.

The three functions that set the text switch of the engine have no callers either. `channelTableEnable`, `channelTableDisable` and `channelTableEnabledSet` only exist as definitions. The flag `gChannelTableEnabled` starts at 1, so the engine always prints, and `effectTestMenuRun` writes 1 back into it when a test ends.

### The debug print gate

Every line of the TEST MENU and of the pages is written with `xglFontDebugPrintf` from `src/main/xgl_font.c`. That function returns at once unless bit 0x02 of the font flags is set (`FONT_STATE_DEBUG_PRINT` in `include/main/xgl_font.h`). `xglFontSetFlags` clears bit 0x02 from whatever it receives, the start-up code stores 0x10 (the scale bit) alone, and no code of the game sets bit 0x02 (see [fonts-and-text.md](../libraries/fonts-and-text.md)). In the shipped build none of this text can reach the screen. If the bit were set from outside, the text would appear on a grid of half the screen resolution, because `xglFontDebugPrintf` doubles both coordinates.

```mermaid
flowchart LR
    A["effectTestMenuRun<br/>or channelTableMenuUpdate"] --> B["channelTableDebugPrintf<br/>or channelTableDebugPrintfPrefixed"]
    A --> U["channelTableDebugPrintfUnconditional<br/>TEST MENU header, cursor, hint, loading"]
    B --> C{"gChannelTableEnabled<br/>not 0?"}
    C -->|"no"| Z1["nothing printed"]
    C -->|"yes"| D["xglFontDebugPrintf<br/>x and y doubled"]
    U --> D
    D --> E{"font flags<br/>bit 0x02 set?"}
    E -->|"no (always, in the release)"| Z2["return"]
    E -->|"yes"| F["text queued<br/>and drawn"]
```

The wrapper `channelTableDebugPrintfUnconditional` skips the first test and is used for the header, the cursor mark, the hint line and the loading message of the TEST MENU. The two other wrappers, `channelTableDebugPrintf` and `channelTableDebugPrintfPrefixed`, test `gChannelTableEnabled` first. All three put a font control prefix in front of the text. The prefix for the page rows is 13 bytes long (`channelTableDebugPrefix`, copied into a 256-byte line buffer) and the formatted text starts at byte 13 of that buffer. The prefixed form copies a prefix of a given length, which `channelTableMenuUpdate` sets to 17 bytes (`channelTableMenuPrefix`) for the title stack and the cursor mark. The bytes are font control codes. Their individual meaning is not shown by this code.

### What remains in the release

| Item | State |
| --- | --- |
| `effectTestMenuRun` | In the executable, no caller |
| Row table `gEffectTestMenuRows` | In the executable, read only by `effectTestMenuRun` |
| Pages of the screen effect test (32 tables) | In the executable as initialised data |
| Debug text of the engine | Switched off by the font flag mask |
| Host files (`host0:/home/xeno/work/tetsuya/...`) | Named in the data. `testLoadFile` reads them through `xglDebFileSize` and `xglDebFileRead`, which in this build are stubs in `src/main/xglDebugFile.c` that print "Don't use ..." and execute a debug trap, so `effectTestInit` stops at its first file |
| Filters 42 to 48 (TEST to TEST7), requested by the laboratory rows | Present in `src/main/filter.c` as handlers |

## 3. The TEST MENU

`effectTestMenuRun` in `src/main/channelTableDebug.c` is a loop of its own. It never returns control to a caller until the tester presses Cross on the menu page. It starts by clearing the frame (`xglRenderClearFrame`), setting the clear colour of `gEnvFlags` to red 0, green 64, blue 128, alpha 0, a dark blue, and calling `xglRenderIoBegin`. Then it loops and ends each pass with `xglSleep` (`src/main/control_entry.c`), which renders the frame, services the disc and updates the studios, so one pass of the loop is one frame.

### The row table

The rows are four words each in `gEffectTestMenuRows`: a title text pointer, a start function, an update function and a finish function. The table has eight words, so it holds two rows. The second row has a zero update function, and a zero update function ends the list. The second row's title points at `gEffectTestMenuEndTitle`, a word holding 0, so the list is a single entry.

| Row | Title | Start | Update | Finish |
| --- | --- | --- | --- | --- |
| 0 | " 1. Screen effect test" (Japanese `画面エフェクトテスト`) | `effectTestInit` | `effectTestUpdate` | `effectTestReleaseActors` |
| 1 | end marker | 0 | 0 | 0 |

### Pad use and screen layout

On the menu page the loop reads port 0 through `PadData.repeated` (held buttons with key repeat) and `PadData.pressed` (new presses).

| Button | Bit | Effect |
| --- | --- | --- |
| Up | 0x1000 (repeated) | Selection one row up, stops at row 0 |
| Down | 0x4000 (repeated) | Selection one row down, only if the next row has an update function |
| Circle | 0x20 (pressed) | Prints "now loading..." at (170, 210), waits two frames, runs the start function of the selected row, switches to the running state |
| Cross | 0x40 (pressed) | Leaves `effectTestMenuRun` |

The three fixed lines are drawn without the enable test. The header "TEST MENU" is at (15, 15), the cursor mark (a full-width ">") at (20, selected * 8 + 38) and the hint "(X): EXIT" at (5, 215). The row titles use the tested wrapper at (30, i * 8 + 38). All coordinates are in the doubled debug grid.

### Running state

When a row is running, the loop calls its update function once per frame in place of the menu code. A non-zero result keeps the test running. A result of 0 ends it. At the end the loop calls the finish function if the row has one, sets `gChannelTableEnabled` to 1, restores the clear colour (0, 64, 128, 0) and returns to the menu state.

```mermaid
stateDiagram-v2
    [*] --> Menu: clear frame, dark blue clear colour
    Menu --> Menu: Up or Down moves the selection
    Menu --> Running: Circle, start function runs
    Running --> Running: update function returns non-zero
    Running --> Menu: update returns 0, finish function runs
    Menu --> [*]: Cross
```

The start function runs in the menu state before the state changes, so the loading message stays on screen while `effectTestInit` loads files. The update function is `effectTestUpdate` and returns 0 when the EXIT row of the settings page has been used (section 12).

## 4. The channel table engine

### Data model

The engine works on three kinds of memory objects. A record is one row of a page, 0xA0 bytes long. A table root is a four-word header that names a page and points at its array of records. The table set is the runtime state: a stack of ten table pointers and the selected level.

#### The record

| Offset | Type | Name in the source | Meaning |
| --- | --- | --- | --- |
| +0x00 | char * | `name` | The label of the row. A record whose name is 0 ends the array |
| +0x04 | s32 | `typedValue` (`channelSetting` in the content file) | The value of the row. A float row would store the bits of a float here |
| +0x08 | 0x7C bytes | unmodeled | Not read or written by any code of these files, always 0 in the tables |
| +0x84 | s32 | `displayType` | How the row is printed (table below) |
| +0x88 | s32 | `visible` | 0 for rows that the cursor skips |
| +0x8C | void (*)(void) | `fn8C` | Text function: fills the text buffer of the table set for this row |
| +0x90 | void (*)(void) | `fn90` | Circle handler (pad bit 0x20) |
| +0x94 | void (*)(void) | `fn94` | Left handler (pad bit 0x8000) |
| +0x98 | void (*)(void) | `fn98` | Right handler (pad bit 0x2000) |
| +0x9C | table root * | `childTable` | The page that opens below this row, or 0 |

The six display types (0 to 5) are chosen by `displayType` in `channelTableMenuUpdate`. The format strings are `channelTableFormatInt` and its relatives.

| Type | Format | Printed |
| --- | --- | --- |
| 0 | `%s%d` | The label and the value as a decimal number |
| 1 | `%s0x%x` | The label and the value in hexadecimal |
| 2 | `%s%f` | The label and the value read as a float |
| 3 | `%s%s` | The label and the full-width word ON when the value is not 0, otherwise OFF |
| 4 | `%s%s` | The label and the bytes of the value word read as a text |
| 5 | `%s` | The label alone |

When `fn8C` is not 0 it takes the place of the type. The engine stores the record being drawn, calls `fn8C` and prints the label followed by the text that `fn8C` wrote into the text buffer of the table set. All rows of the screen effect test that show a name instead of a number (the blend mode, the character, the map) and all rows that show the Z depth in hex use this path. Types 2 and 4 occur in the code of the engine but no row in the content file uses type 2, and type 4 appears on two rows that also have a text function (the Type rows of the Noise 2 and Soft focus pages), so the text function is what they show.

#### The table root

A page is described by a table root. The content file declares each root as an array of eight words, so a second root of zeros follows the real one. The engine stops reading roots when it reaches one whose name is 0.

| Offset | Name in the source | Meaning |
| --- | --- | --- |
| +0x00 | `active` | Title text of the page. In the engine it is printed in the title stack at the top of the screen |
| +0x04 | `levelRecords` | The record array |
| +0x08 | `cursorIndex` | The row under the cursor |
| +0x0C | `levelRecordCount` | The number of rows, counted by `channelTableResetRecords` |

The source of `channelTableDebug.c` also declares a second view of the same four words, `ChannelTable`, with the names `recordBase` at +4 and `cursorIndex` at +8. The helpers that use this view, `channelTableSelectedRecordGet` and the descent in `channelTableEnterChild`, compute base plus cursor times 0xA0, which is the address of the row under the cursor. The result is the selected record, and the steppers add 4 to it to reach the value word.

#### The table set

The runtime state is 0x134 bytes: the 304 (0x130) bytes of `gChannelTableSetStorage` and the word that follows them. `channelTableBegin` clears all 0x134 bytes.

```text
+0x000  void *channelTables[10]   stack of page roots, entry 0 is the top page
+0x028  s32   selected            index of the page that is shown and receives input
+0x02C  s32   ready               1 after channelTableBegin
+0x030  char  textBuffer[0x100]   output of the fn8C text functions
+0x130  ChannelRecord *drawnRecord   the record that is being drawn
```

The content file reaches the text buffer through `gEffectTestTableSetView`, a pointer to the same storage with the buffer at +0x30, and the drawn record through `channelTableDrawnRecordGet`, which returns the word at +0x130 (declared as `gChannelTableDrawnRecord` in `channelTableDebug.c`, the word that follows the 304 bytes of the storage). The text functions read the value of the row that is being drawn through that pointer.

### Functions of the engine

| Function | Role |
| --- | --- |
| `channelTableBegin(root)` | Clears the table set, stores `root` as page 0, selects it, sets `ready` to 1 and resets the records of the root |
| `channelTableResetRecords(root)` | Walks the roots until the one with name 0. For each root with records it counts the rows up to the record with name 0, stores the count and sets the cursor to 0. A row with a child page resets that page first |
| `channelTableEnterChild()` | Circle handler of rows that open a page. Takes the child pointer of the selected row, requires that the child has records, pushes it on the stack and selects it |
| `channelTableMenuUpdate()` | One frame of the page: input, handlers, drawing (below) |
| `channelTableToggleTerminator()` | Toggles the value of the selected row between 0 and 1 (left and right handler of the ON and OFF rows) |
| `channelTableSelectedRootGet()` | The root of the selected page |
| `channelTableSelectedRecordGet()` | The selected record (see above) |
| `channelTableDrawnRecordGet()` | The record being drawn |
| `channelTableEnable`, `channelTableDisable`, `channelTableEnabledSet` | Write `gChannelTableEnabled` |
| `channelTableDebugPrintf`, `...Prefixed`, `...Unconditional` | Format a line and print it through `xglFontDebugPrintf` |

### Input and drawing in one frame

`channelTableMenuUpdate` is called every frame by `effectTestUpdate`. The steps are:

1. For every level from 0 to the selected level, print the title of the page at (level * 8 + 5, level * 6 + 5) with the 17-byte prefix. The result is a stack of titles, one per open page, each indented a little more.
2. Take the root of the selected page. When Cross is repeated (0x40) and the level is not 0, drop the page from the stack and select the one below.
3. When the page has no records, stop. When the table set is ready and the page has rows, handle Up (0x1000) and Down (0x4000) by moving the cursor with wrap-around and skipping rows whose `visible` is 0.
4. Run the handlers of the selected row. Circle (0x20) calls `fn90`, Right (0x2000) calls `fn98` and Left (0x8000) calls `fn94`, each only when not 0. All three test the repeated bit, so holding the button repeats the step.
5. Draw every row at x = level * 8 + 13, y = (level + row) * 6 + 11 according to its text function or display type.
6. Draw the cursor mark at x = level * 8 + 5 and the same y as the selected row. The mark is a circle (`○`, `gChannelTableCircleMarkText`) when the row has a child page with records, or when it has no child page but has a Circle handler. Otherwise it is a full-width plus sign (`＋`, `gChannelTableNoHandlerMarkText`). A row whose child page has no records therefore gets the plus sign even when it has a Circle handler.

```mermaid
flowchart TD
    A["channelTableMenuUpdate"] --> B["print title stack<br/>one line per open page"]
    B --> C{"Cross repeated<br/>and level > 0?"}
    C -->|yes| D["pop page"]
    C -->|no| E{"page has rows?"}
    D --> E
    E -->|no| Z["return"]
    E -->|yes| F["Up or Down:<br/>move cursor, skip hidden rows"]
    F --> G["Circle: fn90<br/>Left: fn94<br/>Right: fn98"]
    G --> H["for each row:<br/>store drawn record, draw text"]
    H --> I["draw cursor mark<br/>circle or plus sign"]
```

The row that is drawn with a text function goes through this small sequence.

```mermaid
sequenceDiagram
    participant U as channelTableMenuUpdate
    participant T as text function (fn8C)
    participant S as table set
    participant P as xglFontDebugPrintf
    U->>S: drawnRecord = row
    U->>T: call
    T->>S: channelTableDrawnRecordGet gives the row, read its value
    T->>S: sprintf into textBuffer
    U->>P: label and textBuffer as two strings
```

Cross works only when a page is open below the top page. The top page, the settings page, has no way back. The EXIT row of that page is the only way out of the test.

## 5. The settings page

The top page of the program is the settings page. Its root is `gEffectTestChannelTable` with the title "Settings" (Japanese `設定`), and its records are `gEffectTestChannelEnable`, 35 rows followed by an end record. `effectTestInit` passes the root to `channelTableBegin`, so this page is always the bottom of the page stack.

Rows 0 to 27 are switches. Left and Right toggle the value between 0 and 1 (`channelTableToggleTerminator` on both sides), the value shows as ON or OFF, and Circle opens the page of the filter (`channelTableEnterChild`). The value of a switch is what `effectTestRequestFilters` reads each frame to decide whether the filter runs. The child page of row n is the page of the n-th filter in the table below. The order of the child pointers in the data and the order of the filter requests in `effectTestRequestFilters` agree for every row.

| Row | Label | Kind | Page opened by Circle | Filter requested |
| --- | --- | --- | --- | --- |
| 0 | Blur | ON or OFF | Blur | number 4 BLUR |
| 1 | Wave blur | ON or OFF | Wave blur | number 12 WAVY BLUR |
| 2 | Wave blur 2 | ON or OFF | Wave blur 2 | number 38 WAVY BLUR2 |
| 3 | Distortion | ON or OFF | Distortion | number 19 DISTORT |
| 4 | Undulation | ON or OFF | Undulation | number 20 SWELL |
| 5 | Undulation 2 | ON or OFF | Undulation 2 | number 11 SWELL2 |
| 6 | Ripple | ON or OFF | Ripple (set by the SCR script) | number 17 RIPPLE |
| 7 | Ripple 2 | ON or OFF | Ripple 2 (set by the SCR script) | number 18 RIPPLE2 |
| 8 | Depth of field | ON or OFF | Depth of field | number 21 DOF |
| 9 | Depth of field 2 | ON or OFF | Depth of field 2 | number 37 DOF2 |
| 10 | Specular | ON or OFF | Specular | number 24 SPECULER |
| 11 | Noise | ON or OFF | Noise (set by the SCR script) | number 22 NOISE |
| 12 | Noise 2 | ON or OFF | Noise 2 | number 23 NOISE2 |
| 13 | Torus | ON or OFF | Torus (set by the SCR script) | number 13 TORUS |
| 14 | Bend | ON or OFF | Bend | number 26 REFRACT |
| 15 | Heat haze | ON or OFF | Heat haze (set by the SCR script) | number 25 SHIMMER |
| 16 | Mosaic | ON or OFF | Mosaic | number 5 MOSAIC |
| 17 | Negative/positive | ON or OFF | Negative/positive | number 6 NEGAPOSI |
| 18 | Monochrome | ON or OFF | Monochrome | number 9 MONOTONE |
| 19 | Image correction | ON or OFF | Image correction | number 29 CORRECT |
| 20 | Soft | ON or OFF | Soft focus | number 30 SOFTFOCUS |
| 21 | Laboratory | ON or OFF | Laboratory 1 | slot word of the page (see section 9) |
| 22 | Laboratory 2 | ON or OFF | Laboratory 2 | slot word of the page (see section 9) |
| 23 | Laboratory 3 | ON or OFF | Laboratory 3 | slot word of the page (see section 9) |
| 24 | Laboratory 4 | ON or OFF | Laboratory 4 | slot word of the page (see section 9) |
| 25 | Laboratory 5 | ON or OFF | Laboratory 5 | slot word of the page (see section 9) |
| 26 | Laboratory 6 | ON or OFF | Laboratory 6 | slot word of the page (see section 9) |
| 27 | Laboratory 7 | ON or OFF | Laboratory 7 | slot word of the page (see section 9) |

The label of a switch row on the settings page has a colon and padding in the Japanese text ("Blur:" followed by the state). The title of the opened page has no colon. Five of the page titles carry the note "(set by the SCR script)" in Japanese (Ripple, Ripple 2, Noise, Torus, Heat haze). The note probably tells the tester that in the real game these effects are driven by values that scripts send, and that the page is only a way to try numbers. `SCR` is the script of the game (see [sb-vm.md](../scripting/sb-vm.md) and [cutscenes.md](../scripting/cutscenes.md)).

Rows 28 to 34 are not filters.

| Row | Label | Value and handlers | Meaning |
| --- | --- | --- | --- |
| 28 | blank | hidden (visible 0), type 5 | Separator line, skipped by the cursor |
| 29 | Character | Left and Right step 0 to 5 (`effectTestCharacterStepDown`, `effectTestCharacterStepUp`), text from `effectTestCharacterText` | Chooses the character model shown in the scene (section 10) |
| 30 | Map | Left and Right step 0 to 2 (`effectTestMapStepDown`, `effectTestMapStepUp`), text from `effectTestMapText` | Chooses the map model shown behind the character |
| 31 | Options | Circle opens `gEffectTestChannelSetSetupEntry` | The options page (section 7) |
| 32 | SP enumeration | Circle calls `slotHookNoop` | An empty function in `src/main/filter.c`. The label "SP enumeration" has no behaviour in this build |
| 33 | Encounter | Circle calls `shatterTransitionStart` | Starts the screen-break transition (below) |
| 34 | EXIT | Circle calls `effectTestRecordSetOn`, which stores 1 in the row | Ends the test. `effectTestUpdate` reads this value |

`shatterTransitionStart` in `src/main/sefLinkedObject.c` sets the scene load state to 0, releases the five fixed filter slots and installs `sceneShatterTransitionUpdate` as the frame callback. The result is the shatter transition that breaks the screen into hexagonal shards (described in [sef.md](../libraries/sef.md)). The scene change code calls the same function in `gameSuspendPlaceScript` in `src/main/gameScene.c`, so the row lets the tester watch the transition without starting a scene change.

The values at the start of the test come from `effectTestChannelsInit`. It sets rows 0 to 34 to 0, then sets row 29 (Character) and row 30 (Map) to 1, which selects the first real entry of each list. All switches are therefore OFF, the character is KOS-MOS and the map is the first map file.

```mermaid
stateDiagram-v2
    [*] --> Settings
    Settings --> EffectPage: Circle on rows 0 to 27
    EffectPage --> Settings: Cross
    Settings --> Options: Circle on Options
    Options --> ClearColour: Circle on Clear colour
    Options --> Scissoring: Circle on Scissoring
    ClearColour --> Options: Cross
    Scissoring --> Options: Cross
    Options --> Settings: Cross
    Settings --> Settings: Left or Right on a switch, Character or Map
    Settings --> [*]: Circle on EXIT, the test ends
```

## 6. Values, steppers and text functions

### The wrapping rule

All numeric rows change through `cyclicValueStepUp` and `cyclicValueStepDown` in `src/main/cyclicValue.c`. Both take the address of the value, a step, a minimum and a maximum. A step that leaves the range stops at the limit on the first try. If the value already sits on the limit the step wraps to the opposite limit. The effect is that holding a button runs to the end of the range, stops there for one repeat, then jumps to the other end.

| Call | Result when the new value passes the limit |
| --- | --- |
| `cyclicValueStepUp(v, step, min, max)` | value plus step above max: max, or min when the value was max. Below min: min, or max when the value was min |
| `cyclicValueStepDown(v, step, min, max)` | The same rule with the value minus step |

### Numeric steppers

The numeric rows use a pair of functions in `src/main/cycleStep.c`. The pair named `cycleStepA...` is the Left handler and steps down. The pair named `cycleStepB...` is the Right handler and steps up. Both read `gPad0HeldButtons`, which is the address of `PadData[0].held` (0x004B3498, 0x28 bytes into `PadData` at 0x004B3470, the held-button word of pad 0). While Square (0x80) is held the step is larger.

| Pair | Range | Step, Square held |
| --- | --- | --- |
| `Range100` | 0 to 100 | 10 |
| `Range128` | 0 to 128 | 10 |
| `Range255` | 0 to 255 | 10 |
| `Range360` | 0 to 360 | 10 |
| `Range448` | 0 to 448 | 10 |
| `Range512` | 0 to 512 | 10 |
| `Range65535` | 0 to 65535 | 32 |
| `SymRange128` | -128 to 127 | 10 |
| `SymRange256` | -256 to 256 | 10 |
| `SymRange512` | -512 to 512 | 10 |
| `SymRange4095` | -4095 to 4095 | 16 |

The step without Square is always 1. The ranges name the units of the filters: 255 for colour and alpha, 360 for an angle in degrees, 512 and 448 for the width and height of the frame, 65535 for the 16-bit depth.

### Steppers for small lists

`effectTestPages.c` adds eleven pairs for rows that choose from a list. The functions that call them are named `effectTestStepDown...` (Left, step down) and `effectTestStepUp...` (Right, step up). They step by 1.

| Pair | Range | Used by |
| --- | --- | --- |
| `...01` | 0 to 1 | Type of the Noise 2 page |
| `...02` and `...02Twin` | 0 to 2 | The Blend row of every filter page, and the Type of the Noise page |
| `...03` | 0 to 3 | Type of the Soft focus page |
| `...08` | 0 to 8 | Size of the Mosaic page |
| `...09` | 0 to 9 | Rotation speed of the options page |
| `...0C` | 0 to 12 | Movement speed of the options page |
| `...Auto03` | 3 to 512 | Split count of the Wave blur 2 page |
| `...Auto04` | 4 to 512 | Interval of the Wave blur page |
| `...05Latch` | 0 to 5 | Character row, copies the actor into `gEffectTestCharacterActor` |
| `...02Latch` | 0 to 2 | Map row, copies the actor into `gEffectTestMapActor` |

The two `Auto` pairs step by 10 while Square is held, like the numeric steppers. `effectTestStepDownMaxTwoSecond` and `effectTestStepUpMaxTwoSecond` have the same bodies as the plain 02 pair. Two more steppers, `effectTestDimAllColourA` and `effectTestDimAllColourB`, belong to the "Dimming colour, all" row of the Specular page. They run the 0 to 255 stepper and then copy the new value into the three colour rows (red, green and blue) so that one row moves all three.

### Text functions

A row with a text function prints a label and a string. The function writes the string into the text buffer of the table set. Three of them (`effectTestTextFromArgTable`, `effectTestTextRecordValueHex` and `effectTestTextBlank`) read the row that is being drawn through `channelTableDrawnRecordGet`, so one function serves every row of its kind. The eight others read a fixed address, the value word of the one row they serve (section 13).

| Function | Text | Rows |
| --- | --- | --- |
| `effectTestTextFromArgTable` | One of MOD, ADD, SUB from `gEffectTestBlendOpLabels` indexed by the value | Blend rows of the filter pages |
| `effectTestTextRecordValueHex` | The value as `0%04xh`, for example `0ffffh` | Z rows (depth) |
| `effectTestBankOneText` | Whole, Square or Circle (Japanese `全体`, `四角`, `円`) | Type of the Noise page |
| `effectTestBankTwoText` | Horizontal shift or Vertical shift (`横ずれ`, `縦ずれ`) | Type of the Noise 2 page |
| `effectTestMosaicMaskText` | The values 1, 3, 7, 15, 31, 63, 127, 255, 511 printed with `%d` | Size of the Mosaic page |
| `effectTestBankFourText` | Normal, Cross, line, Column | Type of the Soft focus page |
| `effectTestCharacterText` | OFF, KOS-MOS, Robo, Zohar, Nephilim, ZIGGY (Robo, Zohar and Nephilim in Japanese, `ロボ`, `ゾハル`, `ネピリム`, the three others in ASCII) | Character row |
| `effectTestMapText` | OFF, MOM14, MOM24, MOM28, OMG19 | Map row |
| `effectTestFloatBankAText` | A float from `gEffectTestFloatBankAValues` as `%.3f` | Movement speed |
| `effectTestFloatBankBText` | A float from `gEffectTestFloatBankBValues` as `%.3f` | Rotation speed |
| `effectTestTextBlank` | A single space | EXIT row |

The Map row can only step over 0 to 2, so the texts MOM28 and OMG19 are never shown, although they are in the table that `effectTestMapText` reads. The Mosaic size is a bit mask (2 to the power n+1, minus 1, for the row value n), and the filter receives the mask itself: `effectTestRequestFilters` passes `gEffectTestMosaicMasks[value]` as the argument.

The speed floats are in two tables. `gEffectTestFloatBankAValues` has 14 entries: 0.001, 0.002, 0.005, 0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1, 2, 5, 10 and 0. `gEffectTestFloatBankBValues` has 12 entries: 0.001, 0.002, 0.005, 0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1, 0 and 0. The Movement speed row reaches index 12 (10.0) and the Rotation speed row reaches index 9 (1.0).

## 7. The options page

The Options row of the settings page opens `gEffectTestChannelSetSetupEntry`, titled "Options" (`オプション`), with the records `gEffectTestSetupChannels`.

| Row | Label | Type and range | Default | Effect |
| --- | --- | --- | --- | --- |
| 0 | Glow drawing | ON or OFF | 1 | When non-zero `effectTestUpdate` calls `pxyEnableFlag8` every frame. The function belongs to the model library, which has no C source. The field frame code in `src/main/gameLoop.c` calls it every frame, and the cutscene player in `src/main/XenoActorEvent.c` calls it while bit 0x10 of a disc status word is clear |
| 1 | Movement speed | 0 to 12, text from float bank A | 6 (0.100) | Speed of the free camera and of its height change (section 11) |
| 2 | Rotation speed | 0 to 9, text from float bank B | 4 (0.020) | Turn speed of the free camera |
| 3 | Grid | ON or OFF | 0 | No code in `src/` reads this row |
| 4 | Clear colour | Circle opens `gEnvChannelTable` | | Page of the background colour |
| 5 | Scissoring | Circle opens `gEnvCameraChannelTable` | | Page of the camera window |
| 6 | blank | hidden | | Separator |
| 7 | Reset | Circle calls `effectTestSetupChannels` | | Writes the defaults of rows 0 to 3, then resets colour and window |

The defaults are the values that `effectTestSetupChannels` stores: 1, 6, 4 and 0. `effectTestChannelsInit` calls it once, so the options start in this state.

### Clear colour

The page "Clear colour" (`クリアカラー`, root `gEnvChannelTable`) has three rows, R, G and B, with the records `gEnvParams`. Each row is a 0 to 255 stepper through `envFlagsRefreshA` (Left) and `envFlagsRefreshB` (Right). Both step the value with the 0 to 255 stepper and then call `envFlagsCopyFromParams`, which copies the three values into `gEnvFlags.color.red`, `green` and `blue`. `gEnvFlags` is the clear packet of the renderer, so the change shows in the next frame as a new background colour. The default is 48, 48, 48 (0x30 each), written by `envParamsResetAndCopy`.

### Scissoring

The page "Scissoring" (`シザリング`, root `gEnvCameraChannelTable`) has four rows, X0, Y0, X1 and Y1, with the records `gEnvCameraParams`. Each is a 0 to 512 stepper through `envCameraRefreshA` and `envCameraRefreshB`, which call `envApplyActiveCameraParams` after the step. That function reads the four values and calls `xglCameraSetWindow` on the active camera of studio 0. The window function (`src/main/xgl_camera.c`) swaps the corners when they are in the wrong order and clamps them to the width and height of the frame, so a value beyond the frame edge has the effect of the edge. `envCameraSetFullWindow` sets the four values to 0, 0, 512 and 448 and applies them. The Reset row of the options page calls it.

The camera window is the rectangle that several filters copy and redraw (the BLUR filter, for one, redraws the camera window over itself, see [screen-effects.md](../libraries/screen-effects.md)), so a smaller window changes what the filters work on.

## 8. Requesting the filters

### The per-frame loop

`effectTestUpdate` calls `effectTestRequestFilters` first in every frame. The function owns a block of 15 words, clears it once at the start and then handles the 28 switches of the settings page in table order. For one switch the code is:

1. Read the value of the switch row in `gEffectTestChannelEnable`.
2. When it is not 0, copy values from the records of the page into the argument block (the conventions are below) and call `slotSetupMode0(key, kind, args)`. The key is 200 plus the filter number and the kind is the filter number.
3. When it is 0, call `slotReleaseChecked(filter number, 0)`.

The block is not cleared between switches. An argument that a later switch does not write keeps the value an earlier switch left in it.

```mermaid
flowchart TD
    A["effectTestRequestFilters<br/>clear 15 words"] --> B["switch n, n = 0 to 27"]
    B --> C{"gEffectTestChannelEnable[n]<br/>not 0?"}
    C -->|yes| D["copy rows of the page<br/>into the argument block"]
    D --> E["slotSetupMode0<br/>key 200 + number, kind = number"]
    E --> F{"Laboratory 2 to 7<br/>and START pressed?"}
    F -->|yes| G["call the stub of the page"]
    F -->|no| H["next switch"]
    G --> H
    C -->|no| I["slotReleaseChecked<br/>number, 0"]
    I --> H
```

The filter system treats the request as a record in its directory table, found by its key. According to [screen-effects.md](../libraries/screen-effects.md) the directory runs a record only in the frame in which it was requested. The test therefore stops a filter by no longer requesting it. The release call does not remove the test's record. It looks for a directory record whose key is the filter number (4, 12 and so on), while the test's records have the keys 204, 212 and so on, so it would only release a record that another caller had made under that key. The test's own records stay in the directory, idle, until `effectTestReleaseActors` clears the whole directory when the test ends.

### Conventions of the argument block

| Convention | Rows | Rule |
| --- | --- | --- |
| Depth | Z row (row 0 of most pages) | Shifted left by 8 bits into argument 0 |
| Position | X position and Y position rows (not on the Noise and Heat haze pages, which pass them unchanged) | Value plus 256 and value plus 224, so that 0 is the centre of the 512 by 448 frame |
| Switch | Blur, Front, Expansion rows | 0 or 1 |
| Blend | Blend rows | 0, 1 or 2, displayed as MOD, ADD or SUB |
| Lists | Type rows | The index of the entry. The Mosaic size passes a mask |
| Everything else | Colour, alpha, size, speed rows | The row value |

### Defaults and the Reset row

The Reset row of a page is a type 5 row with a Circle handler. Circle calls the page's seed or reset function (21 `effectTestSeedPage...` functions and 5 `effectTestResetPage...` functions in `src/main/effectTestPages.c`). The function stores the default of every row of the page. `effectTestChannelsInit` calls all of them once, so every page has its defaults when the test starts. The defaults are in the tables of section 9. The Reset row of the options page works the same way. The Clear colour and Scissoring pages have no Reset row. Their defaults come from `envParamsResetAndCopy` and `envCameraSetFullWindow`, which the Reset row of the options page runs through `effectTestSetupChannels`.

Each filter page except Depth of field 2 also has an Output row (Japanese `出力`) with a Circle handler. The handlers are 20 functions `effectTestNoOp01` to `effectTestNoOp20` and all are empty. The Output row was probably meant to write the numbers of a page to the console so that a tester could copy them into a script, and the body was removed or never written. The Load rows of the laboratories use the stubs 22 and 24 to 29 in the same way.

```mermaid
sequenceDiagram
    participant Pad as pad 0
    participant Eng as channelTableMenuUpdate
    participant Rec as record value
    participant Req as effectTestRequestFilters
    participant Flt as filter system
    Pad->>Eng: Right pressed on a row
    Eng->>Rec: fn98 steps the value
    Note over Eng: row is drawn with the new value
    Req->>Rec: next frame, read the row
    Req->>Flt: slotSetupMode0(key, kind, args)
    Flt-->>Pad: the picture changes
```

## 9. The filter pages

Each of the 21 filter pages below has the layout of the previous section. The tables list the rows that have a label. Blank, Reset and Output rows are left out. The default is the value that the Reset function writes at the row's index. The ranges are those of the steppers (section 6).

### 1. Blur

The page requests filter 4 (BLUR), which redraws the camera window over itself with an offset and insets. The request key is 204. The root is `gEffectTestChannelTable00`, the records are `gEffectTestChannelParams00` and the Reset row calls `effectTestSeedPage00`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Alpha | 0 to 255 |  | 64 |
| 1 | Blend | 0 to 2 | MOD, ADD or SUB | 0 |
| 2 | Zoom rate left | 0 to 255 |  | 0 |
| 3 | Zoom rate right | 0 to 255 |  | 0 |
| 4 | Zoom rate up | 0 to 255 |  | 0 |
| 5 | Zoom rate down | 0 to 255 |  | 0 |
| 6 | X direction | -256 to 256 |  | 0 |
| 7 | Y direction | -256 to 256 |  | 0 |

Arguments 0 to 7 are rows 0 to 7.

### 2. Wave blur

The page requests filter 12 (WAVY BLUR), which is a radial zoom blur from a point. The request key is 212. The root is `gEffectTestChannelTable01`, the records are `gEffectTestChannelParams01` and the Reset row calls `effectTestSeedPage01`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Z | 0 to 65535 | hex word | 65535 |
| 1 | X position | -512 to 512 |  | 0 |
| 2 | Y position | -512 to 512 |  | 0 |
| 3 | Interval | 4 to 512 |  | 4 |
| 4 | Alpha | 0 to 255 |  | 64 |
| 5 | Blend | 0 to 2 | MOD, ADD or SUB | 0 |
| 6 | Blur | ON or OFF |  | 1 |

Argument 0 is the value of row 0 shifted left by 8 bits, which turns the 16-bit depth into a 24-bit one. Arguments 1 and 2 are rows 1 and 2 plus 256 and 224, which turns the offsets from the screen centre into frame coordinates. All other arguments are the rows of the same number.

### 3. Wave blur 2

The page requests filter 38 (WAVY BLUR2), which is a radial blur burst with a coloured centre. The request key is 238. The root is `gEffectTestChannelTable02`, the records are `gEffectTestChannelParams02` and the Reset row calls `effectTestSeedPage02`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Z | 0 to 65535 | hex word | 65535 |
| 1 | X position | -512 to 512 |  | 0 |
| 2 | Y position | -512 to 512 |  | 0 |
| 3 | Size | 0 to 512 |  | 512 |
| 4 | Split count | 3 to 512 |  | 512 |
| 5 | Shift width | -256 to 256 |  | 42 |
| 6 | R | 0 to 255 |  | 128 |
| 7 | G | 0 to 255 |  | 128 |
| 8 | B | 0 to 255 |  | 128 |
| 9 | Alpha | 0 to 255 |  | 64 |
| 10 | Blend | 0 to 2 | MOD, ADD or SUB | 0 |
| 11 | Blur | ON or OFF |  | 1 |

Argument 0 is the value of row 0 shifted left by 8 bits, which turns the 16-bit depth into a 24-bit one. Arguments 1 and 2 are rows 1 and 2 plus 256 and 224, which turns the offsets from the screen centre into frame coordinates. All other arguments are the rows of the same number.

### 4. Distortion

The page requests filter 19 (DISTORT), which is a scrolling sine distortion of the whole picture. The request key is 219. The root is `gEffectTestChannelTable03`, the records are `gEffectTestChannelParams03` and the Reset row calls `effectTestSeedPage03`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Z | 0 to 65535 | hex word | 65535 |
| 1 | Wavelength | 0 to 512 |  | 7 |
| 2 | X speed | -512 to 512 |  | 8 |
| 3 | Y speed | -512 to 512 |  | 8 |
| 4 | Alpha | 0 to 255 |  | 64 |
| 5 | Blend | 0 to 2 | MOD, ADD or SUB | 0 |
| 6 | Blur | ON or OFF |  | 0 |

Argument 0 is the value of row 0 shifted left by 8 bits, which turns the 16-bit depth into a 24-bit one. All other arguments are the rows of the same number.

### 5. Undulation

The page requests filter 20 (SWELL), which is the same distortion with a global scroll and a cross pattern. The request key is 220. The root is `gEffectTestChannelTable04`, the records are `gEffectTestChannelParams04` and the Reset row calls `effectTestSeedPage04`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Z | 0 to 65535 | hex word | 65535 |
| 1 | Wavelength | 0 to 512 |  | 64 |
| 2 | Amplitude | 0 to 512 |  | 16 |
| 3 | X speed | -512 to 512 |  | 32 |
| 4 | Y speed | -512 to 512 |  | 32 |
| 5 | Alpha | 0 to 255 |  | 128 |
| 6 | Blend | 0 to 2 | MOD, ADD or SUB | 0 |
| 7 | Blur | ON or OFF |  | 0 |

Argument 0 is the value of row 0 shifted left by 8 bits, which turns the 16-bit depth into a 24-bit one. All other arguments are the rows of the same number.

### 6. Undulation 2

The page requests filter 11 (SWELL2), which moves the texture corners of a grid of sprites on sine waves. The request key is 211. The root is `gEffectTestChannelTable05`, the records are `gEffectTestChannelParams05` and the Reset row calls `effectTestSeedPage05`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Z | 0 to 65535 | hex word | 65535 |
| 1 | X amplitude | 0 to 512 |  | 32 |
| 2 | X wavelength | -4095 to 4095 |  | 192 |
| 3 | X speed | -512 to 512 |  | 32 |
| 4 | Y amplitude | 0 to 512 |  | 32 |
| 5 | Y wavelength | -4095 to 4095 |  | 192 |
| 6 | Y speed | -512 to 512 |  | 32 |
| 7 | Alpha | 0 to 255 |  | 128 |
| 8 | Blend | 0 to 2 | MOD, ADD or SUB | 0 |

Argument 0 is the value of row 0 shifted left by 8 bits, which turns the 16-bit depth into a 24-bit one. All other arguments are the rows of the same number.

### 7. Ripple

The page requests filter 17 (RIPPLE), which draws rings that push the picture along the radius. The request key is 217. The root is `gEffectTestChannelTable06`, the records are `gEffectTestChannelParams06` and the Reset row calls `effectTestSeedPage06`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Z | 0 to 65535 | hex word | 65535 |
| 1 | X position | -256 to 256 |  | 0 |
| 2 | Y position | -256 to 256 |  | 0 |
| 3 | Wavelength | 0 to 512 |  | 64 |
| 4 | Amplitude | 0 to 512 |  | 32 |
| 5 | X size | -512 to 512 |  | 128 |
| 6 | Y size | -512 to 512 |  | 128 |
| 7 | Speed | -512 to 512 |  | 32 |
| 8 | Alpha | 0 to 255 |  | 128 |
| 9 | Blend | 0 to 2 | MOD, ADD or SUB | 0 |
| 10 | Blur | ON or OFF |  | 0 |

Argument 0 is the value of row 0 shifted left by 8 bits, which turns the 16-bit depth into a 24-bit one. Arguments 1 and 2 are rows 1 and 2 plus 256 and 224, which turns the offsets from the screen centre into frame coordinates. All other arguments are the rows of the same number.

### 8. Ripple 2

The page requests filter 18 (RIPPLE2), which draws rings that push the picture along both axes. The request key is 218. The root is `gEffectTestChannelTable07`, the records are `gEffectTestChannelParams07` and the Reset row calls `effectTestSeedPage07`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Z | 0 to 65535 | hex word | 65535 |
| 1 | X position | -256 to 256 |  | 0 |
| 2 | Y position | -256 to 256 |  | 0 |
| 3 | Wavelength | 0 to 512 |  | 64 |
| 4 | Amplitude | 0 to 512 |  | 16 |
| 5 | X size | -512 to 512 |  | 128 |
| 6 | Y size | -512 to 512 |  | 128 |
| 7 | Speed | -512 to 512 |  | 32 |
| 8 | Alpha | 0 to 255 |  | 128 |
| 9 | Blend | 0 to 2 | MOD, ADD or SUB | 0 |
| 10 | Blur | ON or OFF |  | 0 |

Argument 0 is the value of row 0 shifted left by 8 bits, which turns the 16-bit depth into a 24-bit one. Arguments 1 and 2 are rows 1 and 2 plus 256 and 224, which turns the offsets from the screen centre into frame coordinates. All other arguments are the rows of the same number.

### 9. Depth of field

The page requests filter 21 (DOF), which blurs what lies beyond a depth. The request key is 221. The root is `gEffectTestChannelResetATable`, the records are `gEffectTestChannelsResetA` and the Reset row calls `effectTestResetPageA`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Z | 0 to 65535 | hex word | 224 |
| 1 | Count | 0 to 255 |  | 3 |
| 2 | Alpha | 0 to 255 |  | 192 |
| 3 | Front | ON or OFF |  | 0 |

Argument 0 is the value of row 0 shifted left by 8 bits, which turns the 16-bit depth into a 24-bit one. Arguments 1 to 3 are rows 1 to 3.

### 10. Depth of field 2

The page requests filter 37 (DOF2), which is a softer depth of field. The request key is 237. The root is `gEffectTestChannelResetBTable`, the records are `gEffectTestChannelsResetB` and the Reset row calls `effectTestResetPageB`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Z | 0 to 65535 | hex word | 224 |
| 1 | Alpha | 0 to 255 |  | 255 |
| 2 | Front | ON or OFF |  | 0 |

Argument 0 is the value of row 0 shifted left by 8 bits, which turns the 16-bit depth into a 24-bit one. Arguments 1 and 2 are rows 1 and 2.

### 11. Specular

The page requests filter 24 (SPECULER), a colour pass with repeated blits whose blend comes from the request ([Screen effects](../libraries/screen-effects.md) reads it as a highlight or bloom). The request key is 224. The root is `gEffectTestChannelTable10`, the records are `gEffectTestChannelParams10` and the Reset row calls `effectTestSeedPage10`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Z | 0 to 65535 | hex word | 65535 |
| 1 | Count | 0 to 255 |  | 1 |
| 2 | Front | ON or OFF |  | 0 |
| 3 | Dimming colour R | 0 to 255 |  | 128 |
| 4 | Dimming colour G | 0 to 255 |  | 128 |
| 5 | Dimming colour B | 0 to 255 |  | 128 |
| 6 | Dimming colour, all | 0 to 255, sets R, G and B |  | 128 |
| 7 | Alpha | 0 to 255 |  | 128 |
| 8 | Blend | 0 to 2 | MOD, ADD or SUB | 1 |
| 9 | Blur | ON or OFF |  | 0 |

Argument 0 is row 0 shifted left by 8 bits. Arguments 1 to 5 are rows 1 to 5. Row 6 ("Dimming colour, all") is only a control that sets rows 3 to 5, so it is skipped and arguments 6 to 8 are rows 7 to 9.

### 12. Noise

The page requests filter 22 (NOISE), which scatters random dots over the picture, over the whole screen, in a rectangle or in an ellipse. The request key is 222. The root is `gEffectTestChannelTable11`, the records are `gEffectTestChannelParams11` and the Reset row calls `effectTestSeedPage11`.

The source lists the rows of this page in the order Z, X position, Y position, Type, X size, Y size, Quantity, R, G, B, Alpha, Blend. Their steppers are 0 to 65535 for Z, 0 to 512 and 0 to 448 for the positions and sizes, 0 to 2 for Type (text Whole, Square or Circle), 0 to 65535 for Quantity, 0 to 255 for the colour and alpha rows and 0 to 2 for Blend.

The filter and the Reset function use a different order. The filter reads its arguments as the structure `NoiseFilter` in `src/main/filter.c` describes them, and `effectTestSeedPage11` writes its defaults in that order too:

| Argument | Field of the filter | Reset value |
| --- | --- | --- |
| 0 | Depth (Z shifted left by 8 bits) | 65535 |
| 1 | Number of points | 1024 |
| 2 | Red | 255 |
| 3 | Green | 255 |
| 4 | Blue | 255 |
| 5 | Fixed alpha | 128 |
| 6 | Blend mode | 0 |
| 7 | Shape: 0 whole screen, 1 rectangle, 2 ellipse | 0 |
| 8 | Centre X | 256 |
| 9 | Centre Y | 224 |
| 10 | Radius X | 128 |
| 11 | Radius Y | 128 |

The argument block is filled with row n in argument n, and every record of `gEffectTestChannelParams11` carries its own label, stepper and value. In the game the labels and steppers of rows 1 to 11 therefore sit on arguments of another meaning:

| Row | Label and stepper | Argument it feeds |
| --- | --- | --- |
| 1 | X position, 0 to 512 | Number of points |
| 2 | Y position, 0 to 448 | Red |
| 3 | Type, 0 to 2 | Green |
| 4 | X size, 0 to 512 | Blue |
| 5 | Y size, 0 to 448 | Fixed alpha |
| 6 | Quantity, 0 to 65535 | Blend mode |
| 7 | R, 0 to 255 | Shape |
| 8 | G, 0 to 255 | Centre X |
| 9 | B, 0 to 255 | Centre Y |
| 10 | Alpha, 0 to 255 | Radius X |
| 11 | Blend, 0 to 2 | Radius Y |

The text function of the Type row reads the value at row 7, so its text Whole, Square or Circle shows the shape while its stepper changes the green value. A tester sets the number of points with the X position row and the shape with the R row.

### 13. Noise 2

The page requests filter 23 (NOISE2), which jitters random horizontal or vertical lines of the picture. The request key is 223. The root is `gEffectTestChannelResetCTable`, the records are `gEffectTestChannelsResetC` and the Reset row calls `effectTestResetPageC`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Z | 0 to 65535 | hex word | 65535 |
| 1 | Type | 0 to 1 | Horizontal or Vertical shift | 0 |
| 2 | Width | 0 to 512 |  | 20 |
| 3 | Occurrence rate (%) | 0 to 100 |  | 5 |
| 4 | Alpha | 0 to 255 |  | 128 |
| 5 | Blend | 0 to 2 | MOD, ADD or SUB | 0 |
| 6 | Blur | ON or OFF |  | 0 |

Argument 0 is the value of row 0 shifted left by 8 bits, which turns the 16-bit depth into a 24-bit one. All other arguments are the rows of the same number.

### 14. Torus

The page requests filter 13 (TORUS), which draws a twisted, blurred ring. The request key is 213. The root is `gEffectTestChannelTable13`, the records are `gEffectTestChannelParams13` and the Reset row calls `effectTestSeedPage13`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Z | 0 to 65535 | hex word | 65535 |
| 1 | X position | -512 to 512 |  | 0 |
| 2 | Y position | -512 to 512 |  | 0 |
| 3 | X size | 0 to 512 |  | 192 |
| 4 | Y size | 0 to 448 |  | 192 |
| 5 | Width | 0 to 512 |  | 128 |
| 6 | Distortion rate | -256 to 256 |  | 0 |
| 7 | Shift rate | 0 to 255 |  | 0 |
| 8 | R | 0 to 255 |  | 128 |
| 9 | G | 0 to 255 |  | 128 |
| 10 | B | 0 to 255 |  | 128 |
| 11 | Alpha | 0 to 255 |  | 128 |
| 12 | Blend | 0 to 2 | MOD, ADD or SUB | 0 |
| 13 | Blur | ON or OFF |  | 0 |

Argument 0 is the value of row 0 shifted left by 8 bits, which turns the 16-bit depth into a 24-bit one. Arguments 1 and 2 are rows 1 and 2 plus 256 and 224, which turns the offsets from the screen centre into frame coordinates. All other arguments are the rows of the same number.

### 15. Bend

The page requests filter 26 (REFRACT), which is a lens bulge at a point. The request key is 226. The root is `gEffectTestChannelTable14`, the records are `gEffectTestChannelParams14` and the Reset row calls `effectTestSeedPage14`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Z | 0 to 65535 | hex word | 65535 |
| 1 | X position | -256 to 256 |  | 0 |
| 2 | Y position | -256 to 256 |  | 0 |
| 3 | X size | 0 to 512 |  | 128 |
| 4 | Y size | 0 to 448 |  | 128 |
| 5 | Bend rate | 0 to 255 |  | 192 |
| 6 | Alpha | 0 to 255 |  | 128 |
| 7 | Blend | 0 to 2 | MOD, ADD or SUB | 0 |
| 8 | Blur | ON or OFF |  | 0 |
| 9 | Expansion | ON or OFF |  | not written (0 at start) |

Argument 0 is the value of row 0 shifted left by 8 bits, which turns the 16-bit depth into a 24-bit one. Arguments 1 and 2 are rows 1 and 2 plus 256 and 224, which turns the offsets from the screen centre into frame coordinates. All other arguments are the rows of the same number.

### 16. Heat haze

The page requests filter 25 (SHIMMER), which emits particles that refract the picture like heat haze. The request key is 225. The root is `gEffectTestChannelTable15`, the records are `gEffectTestChannelParams15` and the Reset row calls `effectTestSeedPage15`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | X position | -256 to 256 |  | 0 |
| 1 | Y position | -256 to 256 |  | 224 |
| 2 | Z | 0 to 65535 | hex word | 65535 |
| 3 | Y direction | -256 to 256 |  | -46 |
| 4 | Speed range | 0 to 512 |  | 16 |
| 5 | Size | 0 to 512 |  | 48 |
| 6 | Count | 0 to 128 |  | 128 |
| 7 | Range | 0 to 512 |  | 256 |
| 8 | Distortion rate | 0 to 255 |  | 16 |
| 9 | Lifetime | 0 to 128 |  | 100 |
| 10 | R | 0 to 255 |  | 128 |
| 11 | G | 0 to 255 |  | 128 |
| 12 | B | 0 to 255 |  | 128 |
| 13 | Alpha | 0 to 255 |  | 128 |
| 14 | Blend | 0 to 2 | MOD, ADD or SUB | 0 |

The argument order differs from the row order. Arguments 0 and 1 are rows 0 and 1, argument 2 is row 2 (Z) shifted left by 8 bits, arguments 3 to 9 are rows 3 to 9, argument 10 packs the colour rows as row 10 plus row 11 times 256 plus row 12 times 65536 plus row 13 times 16777216 (red, green, blue and alpha bytes), argument 11 is the constant 8 and argument 14 is row 14 (Blend). Arguments 12 and 13 are not written, so they keep what an earlier switch of the same frame left in the block, or 0.

### 17. Mosaic

The page requests filter 5 (MOSAIC), which snaps the picture to square blocks through a region-repeat clamp. The request key is 205. The root is `gEffectTestChannelTable16`, the records are `gEffectTestChannelParams16` and the Reset row calls `effectTestSeedPage16`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Z | 0 to 65535 | hex word | 65535 |
| 1 | X position | -256 to 256 |  | 0 |
| 2 | Y position | -256 to 256 |  | 0 |
| 3 | X size | 0 to 512 |  | 256 |
| 4 | Y size | 0 to 448 |  | 224 |
| 5 | Size | 0 to 8 | mask 1 to 511 | 2 |
| 6 | R | 0 to 255 |  | 128 |
| 7 | G | 0 to 255 |  | 128 |
| 8 | B | 0 to 255 |  | 128 |
| 9 | Alpha | 0 to 255 |  | 128 |
| 10 | Blend | 0 to 2 | MOD, ADD or SUB | 0 |

Argument 0 is the value of row 0 shifted left by 8 bits, which turns the 16-bit depth into a 24-bit one. Arguments 1 and 2 are rows 1 and 2 plus 256 and 224, which turns the offsets from the screen centre into frame coordinates. Argument 5 is the mask `gEffectTestMosaicMasks[row 5]` and arguments 6 to 10 are rows 6 to 10.

### 18. Negative/positive

The page requests filter 6 (NEGAPOSI), which shows the negative of the picture. The request key is 206. The root is `gEffectTestChannelTable17`, the records are `gEffectTestChannelParams17` and the Reset row calls `effectTestSeedPage17`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Z | 0 to 65535 | hex word | 65535 |
| 1 | X position | -256 to 256 |  | 0 |
| 2 | Y position | -256 to 256 |  | 0 |
| 3 | Width | 0 to 512 |  | 512 |
| 4 | Height | 0 to 448 |  | 448 |
| 5 | R | 0 to 255 |  | 255 |
| 6 | G | 0 to 255 |  | 255 |
| 7 | B | 0 to 255 |  | 255 |

Argument 0 is the value of row 0 shifted left by 8 bits, which turns the 16-bit depth into a 24-bit one. Arguments 1 and 2 are rows 1 and 2 plus 256 and 224, which turns the offsets from the screen centre into frame coordinates. Arguments 3 to 7 are rows 3 to 7.

### 19. Monochrome

The page requests filter 9 (MONOTONE), which turns the picture grey through a colour lookup table and tints it. The request key is 209. The root is `gEffectTestChannelResetDTable`, the records are `gEffectTestChannelsResetD` and the Reset row calls `effectTestResetPageD`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | H | 0 to 360 |  | 0 |
| 1 | S | 0 to 255 |  | 0 |
| 2 | V | 0 to 255 |  | 128 |
| 3 | Alpha | 0 to 255 |  | 0 |
| 4 | Blend | 0 to 2 | MOD, ADD or SUB | 0 |

Arguments 0 to 4 are rows 0 to 4. This page has no Z row.

### 20. Image correction

The page requests filter 29 (CORRECT), which changes brightness, contrast and tint. The request key is 229. The root is `gEffectTestChannelTable19`, the records are `gEffectTestChannelParams19` and the Reset row calls `effectTestSeedPage19`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Brightness | -128 to 127 |  | 0 |
| 1 | Contrast | -128 to 127 |  | 64 |
| 2 | H | 0 to 360 |  | 0 |
| 3 | S | 0 to 255 |  | 0 |
| 4 | V | -128 to 127 |  | 0 |

Arguments 0 to 4 are rows 0 to 4, argument 5 is the constant 0 and argument 6 is the value of the blank row 5, which is 0.

### 21. Soft focus

The page requests filter 30 (SOFTFOCUS), which adds a soft glow blur of the camera window. The request key is 230. The root is `gEffectTestChannelResetETable`, the records are `gEffectTestChannelsResetE` and the Reset row calls `effectTestResetPageE`.

| Row | Label | Range | Text | Default |
| --- | --- | --- | --- | --- |
| 0 | Alpha | 0 to 255 |  | 0 |
| 1 | Type | 0 to 3 | Normal, Cross, line or Column | 0 |
| 2 | Blur value | 0 to 255 |  | 0 |

Arguments 0 to 2 are rows 0 to 2.

### 22. Laboratories 1 to 7

The last seven switches request the developer test filters 42 to 48 (TEST to TEST7, see [screen-effects.md](../libraries/screen-effects.md)). Their pages have the same shape. The titles are "Laboratory 1" to "Laboratory 7" (Japanese `第１実験室` to `第７実験室`). Each page has 14 numbered rows (labels "0:" to "13:"), a blank row, 15 rows labelled EX0 to EX14, a blank row, a Load row and a Reset row. The steppers are -4095 to 4095 on all rows except rows 0 to 2 of Laboratory 1, which run 0 to 255. With Square held the step is 16 (10 on the three 0 to 255 rows of Laboratory 1).

| Page | Records | Request key | Slot word at row 30 | Reset row | Load row | Start hook |
| --- | --- | --- | --- | --- | --- | --- |
| Laboratory 1 | `gEffectTestChannelParamsA` | 242 | 0 | `effectTestNoOp21` | `effectTestNoOp22` | none |
| Laboratory 2 | `gEffectTestChannelParamsB` | 243 | 0 | `effectTestNoOp23` | `effectTestNoOp24` | `effectTestNoOp24` |
| Laboratory 3 | `gEffectTestChannelParams23` | 244 | 44 | `effectTestSeedPage23` | `effectTestNoOp25` | `effectTestNoOp25` |
| Laboratory 4 | `gEffectTestChannelParams24` | 245 | 45 | `effectTestSeedPage24` | `effectTestNoOp26` | `effectTestNoOp26` |
| Laboratory 5 | `gEffectTestChannelParams25` | 246 | 46 | `effectTestSeedPage25` | `effectTestNoOp27` | `effectTestNoOp27` |
| Laboratory 6 | `gEffectTestChannelParams26` | 247 | 47 | `effectTestSeedPage26` | `effectTestNoOp28` | `effectTestNoOp28` |
| Laboratory 7 | `gEffectTestChannelParams27` | 248 | 48 | `effectTestSeedPage27` | `effectTestNoOp29` | `effectTestNoOp29` |

The filter number of a laboratory request is not a constant. It is the value of the blank row 30 of the page (the row between EX14 and Load). The seed functions of Laboratories 3 to 7 write 44 to 48 into that row, so those pages request TEST3 to TEST7. Laboratories 1 and 2 have no seed function, their row 30 stays 0, and their requests name filter number 0. `slotSetupRecord` in `src/main/filter.c` returns at once for the number 0, so no record is made and nothing is drawn. The release call of the laboratories names filters 42 to 48 in order, which is where Laboratories 1 and 2 were meant to point (TEST and TEST2, both empty filters).

The argument block of a laboratory is rows 0 to 13 in arguments 0 to 13, and the value of the blank row 14 in argument 14. The seeds of Laboratories 3 to 7 store in that row the address of a table of 16 words (`gEffectTestChannelExtra23` to `gEffectTestChannelExtra27`). Every frame the request code copies the fifteen EX rows (rows 15 to 29) into that table, so the filter receives 14 direct values and a pointer to 15 more. Laboratories 1 and 2 copy the EX rows into `gEffectTestChannelExtraA` and `gEffectTestChannelExtraB` but have no pointer to them.

While the switch of Laboratory 2 to 7 is ON, a new press of START on pad 0 makes the request code call the stub of that laboratory, whichever page is on the screen. The stub does nothing. The Reset rows of Laboratories 3 to 7 zero rows 0 to 13 and 15 to 29, set row 14 to the extra table and row 30 to the filter number. The Load rows do nothing, so the numbers of a laboratory cannot be loaded.


## 10. The models and maps of the scene

The test scene shows one character model and one map model, and the Character and Map rows of the settings page choose which. `effectTestInit` loads every candidate once at the start, so a change of row only changes which actor is drawn.

### Loading

The loader is `testLoadFile(cursor, path)` in `src/main/test.c`. It asks `xglDebFileSize` for the size of a file on the development host, takes the current value of the cursor as the destination, advances the cursor by the size rounded up to 16 bytes and reads the file with `xglDebFileRead`. It returns the address of the data, or 0 when the file is empty. The cursor of the test starts at 0x00E00000. The 17 files therefore follow each other in memory from 14 MiB upwards, in the order of the two tables below, characters first. In this executable the two host file functions are stubs in `src/main/xglDebugFile.c`. Each prints "Don't use xglDebFileSize()" or "Don't use xglDebFileRead()" to the console, executes the debug trap `DEBUG_BREAK` and returns -1. The test therefore stops at its first file. Past the trap, the size -1 is not positive, every load returns 0 and the actors get no model data. The paths are all on the host volume of the development kit, `host0:/home/xeno/work/tetsuya/`. A file whose size query does not return a positive size is not read and the loader returns 0 for it.

An actor is a record of the model library (`XenoActor`, see [actors.md](../libraries/actors.md)). `XenoActorPoolInitDefault` resets the pool and `XenoActorAlloc` is called seven times, five times for the characters and twice for the maps. The loaded addresses go into resource slots of the actor: slot 0 (+0x504) takes the model file (.pxy), slot 1 (+0x508) the texture file (.txy), slot 2 (+0x50C) the skeleton file (.xhr), slot 4 (+0x514) the motion file (.xap) and slot 11 (+0x530) the file with the extension .epf.

### Characters

The pointer table is `gEffectTestCharacterActors`. Entry 0 is 0 (the OFF choice). The Character row of the settings page indexes the table, and `gEffectTestCharacterActor` holds the chosen actor.

| Row value | Menu text | Files under `host0:/home/xeno/work/tetsuya/chara/` | Scale |
| --- | --- | --- | --- |
| 0 | OFF | none | |
| 1 | KOS-MOS | `C3kosmos01.pxy`, `C3kosmos01.txy` | unchanged |
| 2 | Robo (`ロボ`) | `pcr02a.pxy`, `pcr02a.txy` | 0.3 on x, y and z |
| 3 | Zohar (`ゾハル`) | `mobj163.pxy`, `mobj163.txy` | 0.3 on x, y and z |
| 4 | Nephilim (`ネピリム`) | `nephilim01.pxy`, `nephilim01.txy` | unchanged |
| 5 | ZIGGY | `fe_test/ziggy/ziggy.pxy`, `.txy`, `.xap`, `.xhr`, `.epf` | unchanged |

The scale is the `scale` vector at +0x80 of the actor (`XenoActor` in `include/main/xenoActor.h`), which `effectTestInit` sets to 0.3 for entries 2 and 3. The link between a file and a menu text follows the load order, since the code only pairs the n-th loaded model with the n-th text. The files `C3kosmos01`, `nephilim01` and `ziggy` carry the names of KOS-MOS, Nephilim and Ziggy. No file named `pcr02a` or `mobj163` is on the disc of this game. On the disc `pcr` is the folder of the player E.S. models (`mdl\rob\pcr\`, holding `M3dinah01`, `M3asher01`, `M3zebulun01` and `M3reuben01`), which fits the menu text Robo for `pcr02a`. That `mobj163` is the Zohar rests on the menu text and the reduced scale alone. Only the Ziggy entry has skeleton, motion and epf files loaded, the other four have a model and a texture only.

### Maps

The pointer table is `gEffectTestMapActors` and the chosen actor is `gEffectTestMapActor`.

| Row value | Menu text | Files under `host0:/home/xeno/work/tetsuya/map/` |
| --- | --- | --- |
| 0 | OFF | none |
| 1 | MOM14 | `E2_MOM14.pxy`, `E2_MOM14.txy` |
| 2 | MOM24 | `E2_MOM24.pxy`, `E2_MOM24.txy` |

The text table that `effectTestMapText` reads has two more names, MOM28 and OMG19, which the row cannot reach. The prefix `E2_` is also on the map files of the test programs of another developer (for example `E2_MOM04_EVA` in `src/main/BlendTest.c`).

### Drawing

Every frame `effectTestUpdate` calls `XenoActorDrawMotion` with the character actor and then with the map actor, each only when non-zero. The function is in `src/main/xenoActor.c` and draws one actor: its alpha and distance fades, its joint matrices, its model pack and its children (see [actors.md](../libraries/actors.md)). The start values are entry 1 of each table, so KOS-MOS stands in the first map when the page opens.

```mermaid
flowchart LR
    R1["Character row<br/>0 to 5"] --> L1["gEffectTestCharacterActors[row]"]
    L1 --> V1["gEffectTestCharacterActor"]
    R2["Map row<br/>0 to 2"] --> L2["gEffectTestMapActors[row]"]
    L2 --> V2["gEffectTestMapActor"]
    V1 --> D1["XenoActorDrawMotion<br/>if not 0"]
    V2 --> D2["XenoActorDrawMotion<br/>if not 0"]
    I["effectTestInit<br/>loads 17 files"] --> L1
    I --> L2
```

## 11. The free camera

`effectTestCameraMove` moves the camera of the test with the sticks of pad 0. The camera is the active camera of studio 0, which `effectTestInit` keeps in `gEffectTestCamera`. The function reads the raw bytes of the pad packet, where a stick at rest reads 127, and ignores any stick that is within 30 of the rest value.

| Input | Packet byte | Effect |
| --- | --- | --- |
| Right stick, horizontal | 4 | Turns the camera yaw: the rotation Y of the camera changes by minus the turn rate times the stick value |
| Right stick, vertical | 5 | Turns the pitch: the rotation X changes in the same way |
| Left stick, vertical | 7 | Walks along the viewing direction in the ground plane |
| Left stick, horizontal | 6 | Walks sideways |
| R1 | 17 (pressure of R1) | Adds the height rate times the pressure to the Y position of the camera |
| R2 | 19 (pressure of R2) | Subtracts the height rate times the pressure from the Y position |

The rates come from the options page. The turn rate is the Rotation speed float (float bank B at the row value) divided by 127. The move rate is the Movement speed float (float bank A at the row value) divided by 127. The height rate is the Movement speed float times 0.00390625, that is divided by 256. At the defaults the turn rate is 0.02 / 127 and the move rate 0.1 / 127.

The walk uses the sine and cosine of the camera yaw. The forward stick adds its value times sin(yaw) to the X velocity and times cos(yaw) to the Z velocity. The side stick adds its value times cos(yaw) to X and subtracts its value times sin(yaw) from Z. The length of the resulting vector divided by 127 is a scale that is capped at 1, and the position changes by the move rate times the velocity times that scale. A half-way push of a stick therefore moves the camera by about a quarter of the distance of a full push.

```mermaid
flowchart TD
    A["effectTestCameraMove"] --> B["turn rate = bank B / 127<br/>move rate = bank A / 127<br/>height rate = bank A / 256"]
    B --> C{"right stick X<br/>beyond 30?"}
    C -->|yes| D["yaw -= turn rate * stick"]
    C -->|no| E{"right stick Y<br/>beyond 30?"}
    D --> E
    E -->|yes| F["pitch -= turn rate * stick"]
    E -->|no| G["left stick: velocity X and Z<br/>from sin and cos of the yaw"]
    F --> G
    G --> H["speed = |v| / 127, capped at 1"]
    H --> I["position X, Z += move rate * v * speed"]
    I --> J["R1 pressure: Y up<br/>R2 pressure: Y down"]
```

## 12. Start, frame and exit

### Start

The start function `effectTestInit` runs these steps.

1. `sefResetEffectSystem` and `slotSystemInit` reset the effect system and the filter slots.
2. `xglSetPacketBudgetMargin(30.0)` sets the safety margin of the packet budget to 30 (see [screen-effects.md](../libraries/screen-effects.md)).
3. `channelTableBegin(gEffectTestChannelTable)` makes the settings page the base of the page stack.
4. `effectTestChannelsInit` clears the switches, selects the first character and map, runs `effectTestSetupChannels` (options defaults, grey clear colour, full camera window) and all seed and reset functions.
5. The pool is reset, seven actors are allocated and 17 files are loaded (section 10). In this build the first load already stops at the debug trap of the host file stub.
6. `xglStudioReset`, `setCurrentStudio(0)` and `xglStudioMainCameraInit` set up the studio, `gEffectTestCamera` takes the active camera, `xglRenderIoBegin` is called and the camera state word is set to 2.

```mermaid
flowchart TD
    A["effectTestInit"] --> B["sefResetEffectSystem<br/>slotSystemInit"]
    B --> C["xglSetPacketBudgetMargin 30"]
    C --> D["channelTableBegin<br/>settings page"]
    D --> E["effectTestChannelsInit<br/>switches, defaults"]
    E --> F["pool reset, 7 actors"]
    F --> G["17 files from host0"]
    G --> H["scale 0.3 on entries 2 and 3"]
    H --> I["studio and camera set up"]
    I --> J["return 1"]
```

### One frame

`effectTestUpdate` is the update function. It runs once per frame while the test is open.

```mermaid
sequenceDiagram
    participant L as effectTestMenuRun
    participant U as effectTestUpdate
    participant S as effectTestRequestFilters
    participant M as channelTableMenuUpdate
    participant C as effectTestCameraMove
    participant A as XenoActorDrawMotion
    L->>U: call
    U->>S: request or release the 28 filters
    U->>U: Glow drawing ON: pxyEnableFlag8
    U->>U: xglRenderClearFrame
    U->>M: pad input, draw the pages
    U->>C: sticks move the camera
    U->>A: character actor, map actor
    U-->>L: 1 to go on, 0 when the EXIT row is set
```

When the EXIT value (row 34 of the settings page, `gEffectTestResetFlags`, the same word) is not 0 the function calls `shatterTransitionStart`, which starts the screen-break transition, and returns 0.

### Exit

When `effectTestUpdate` returns 0, `effectTestMenuRun` calls `effectTestReleaseActors`. That function calls `XenoActorReleaseAll` and `slotReleaseAllPools`, which release all actors and clear the directory and the pool of filter slots (unless a pinned CUT IN record is present, in which case the slot release stops early), and returns 1. The loop then restores the debug text switch (1) and the dark blue clear colour and shows the TEST MENU again. The shatter transition that the exit started keeps running from the frame hook of the render state after the menu is back, until its last state clears the hook (see [sef.md](../libraries/sef.md)).

## 13. Data layout

The data of `src/main/effectTestPages.c` is almost all of the file. The numbers below are read from the tables.

| Object | Count | Notes |
| --- | --- | --- |
| Page record arrays (`ChannelParams` tables) | 32 | 28 filter pages, the options page, the settings page, the clear colour page and the scissoring page |
| Page roots (8 words each) | 32 | One per page. The last four words of each are zero and act as the end root |
| Records, with end records | 555 | The settings page has 36, the laboratory pages 34 each |
| Label and text strings | 216 | Japanese texts in EUC encoding, 17 host paths and a few ASCII words |
| Float tables | 2 | `gEffectTestFloatBankAValues` (14), `gEffectTestFloatBankBValues` (12) |
| Extra argument tables | 7 | 16 words each: `gEffectTestChannelExtraA`, `gEffectTestChannelExtraB`, `gEffectTestChannelExtra23` to `gEffectTestChannelExtra27` |
| Latch tables | 2 | `gEffectTestCharacterActors` (6 words), `gEffectTestMapActors` (6 words) |

The pages of the data are laid out one behind the other: the record array of a page, then its root, then the next page. The record is 0xA0 bytes, so the position of the n-th record of a page is the address of the array plus n times 0xA0, and the value word is at +4. The text functions use fixed addresses (`gEffectTestCharacterSelector` and its relatives) that are the value words of the rows they read. For the Noise page the address of `gEffectTestBankOneSelector` is the value word of record 7, which agrees with the argument order of the filter and not with the order of the labels.

| Text function | Fixed address | Page and record |
| --- | --- | --- |
| `effectTestBankOneText` | `gEffectTestBankOneSelector`, 0x003F22A4 | Noise (`gEffectTestChannelParams11` at 0x003F1E40), record 7 |
| `effectTestBankTwoText` | `gEffectTestBankTwoSelector`, 0x003F2914 | Noise 2 (`gEffectTestChannelsResetC` at 0x003F2870), record 1 |
| `effectTestMosaicMaskText` | `gEffectTestMosaicMaskSelector`, 0x003F52DC | Mosaic (`gEffectTestChannelParams16` at 0x003F4FB8), record 5 |
| `effectTestBankFourText` | `gEffectTestBankFourSelector`, 0x003F6D24 | Soft focus (`gEffectTestChannelsResetE` at 0x003F6C80), record 1 |
| `effectTestFloatBankAText` | `gEffectTestFloatBankASelector`, 0x00400914 | Options (`gEffectTestSetupChannels` at 0x00400870), record 1 |
| `effectTestFloatBankBText` | `gEffectTestFloatBankBSelector`, 0x004009B4 | Options, record 2 |
| `effectTestCharacterText` | `gEffectTestCharacterSelector`, 0x004020BC | Settings (`gEffectTestChannelEnable` at 0x00400E98), record 29 |
| `effectTestMapText` | `gEffectTestMapSelector`, 0x0040215C | Settings, record 30 |

The EXIT test of `effectTestUpdate` works the same way: `gEffectTestResetFlags` (0x004023DC) is the value word of record 34 of the settings page. The child pointers of the settings and options rows are stored as plain addresses in the same way (0x003ED140 is `gEffectTestChannelTable00`, 0x00400E10 is `gEffectTestChannelSetSetupEntry`, 0x003EC660 and 0x003EC9A0 are the Clear colour and Scissoring roots).

The table `gEffectTestMapNames` that `effectTestMapText` reads is 20 words long. Only words 0 to 4 are map names. Words 5 to 19 hold zeros, the two addresses 0x0053D358 and 0x0053D368 and three pointers to the empty functions `debugMenuNoopHead` and `debugMenuNoopTail`. The Map row never reaches them, and no code of these two files reads them.

```text
page "Wave blur"                      address

record 0   Z                          0x003ED160   (gEffectTestChannelParams01)
record 1   X position                 0x003ED200
...        (0xA0 bytes each)
record 10  end (name 0)
root       "Wave blur", &record 0     0x003ED840   (gEffectTestChannelTable01)
           cursor, count, 4 zero words
```

The block at the end of the file `gHudOffsetLimits` (eight words) is not part of the test. The HUD code in `src/main/hudPanels.c` reads it.

## 14. Traces of the development

The file paths show who wrote the test. The folder `tetsuya` on the host volume of the programmers' PCs holds the models of this test, while the other test programs of the executable load from the folder `iwase` (49 path strings in `src/`, 39 of them different), and three effect paths name the folder `_particle`. The folders are probably the working folders of the developers who wrote each tool (see [debug-tools.md](debug-tools.md) for the other test programs). The path part `xeno` is common to all of them.

The code also shows what the tool did not get finished:

- The Output rows, the Load rows and the START hooks of the laboratories call empty functions (29 stubs in the file).
- Laboratories 1 and 2 have no seed function and request filter 0.
- The Noise page lists its rows in another order than its data.
- The SP enumeration row calls an empty function.
- The Grid row of the options page has no reader.
- The Map text table has two names that the row cannot reach.

The texts of the TEST MENU, "now loading..." and a few words (MOD, ADD, SUB, OFF, Normal, Cross, line, Column) are English. All the other labels are Japanese, most of them in full-width letters with padding so that the values line up. The note "(set by the SCR script)" on five pages is `SCR指定` in Japanese, "specified by SCR". It probably tells that in the game these filters get their values from the script (see [screen-effects.md](../libraries/screen-effects.md)), and that the test only offers numbers to try.
