# Debug tools and test programs

The release executable of *Xenosaga Episode III* still carries most of the code the programmers used while they built the game. It holds a launcher of sixteen developer test scenes, a debug menu with nine pages that edits the save state, a battle test bench in overlay 2 with twelve option menus, a best-fit heap with a window viewer, an event viewer with a file lister and a debug HUD, a narrated synopsis test with two JPEG cat pictures, and a motion viewer family that loads models from a development PC. The code is compiled and complete. What is missing is the way in. The debug text is switched off, the file functions that the test scenes need are stubs that stop the machine, and nothing in the executable calls the launcher or the debug menu.

Two parts of this code are live in the shipped game. The screen position setup (`monitorSetupRun`) is used by the save and load menu, the save screen and the movie player. The event viewer player (`eventViewerRunEvent`) is the routine that plays every cut-scene event of the game. They sit in the same files as the test code and are described here so the live code can be told apart from the leftovers.

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/main/debugTestMenu.c` | The developer launcher `debugTestMenuMain` with its sixteen labels and actions, plus the GIF effect mode selector `gifStateSetMode` and the live `gifStateClearModeHook` |
| `src/main/debugMenus.c` | The debug menu `debugMenuLoop` with nine pages, the hex dump and vector printers, the sound effect testers |
| `src/main/debugPadMenu.c` | Menu helpers over pad records, entry tables and drawable items, and the debug text prefix functions |
| `src/main/debugMessagePrint.c` | Three coloured "CF3:" message printers |
| `src/main/test.c` | `testLoadFile`, the bump allocator of the tests and the Shift-JIS to EUC converter |
| `src/main/BlendTest.c` | The BLEND test scene and two empty hooks |
| `src/main/CullingTest.c` | The CULLING test scene |
| `src/main/XstAnimTest.c` | The XST ANIM test scene |
| `src/main/ScisTest.c` | The SCIS test scene, which draws one line strip of four points through the GS registers, and the labels of the WATER panel |
| `src/main/Gtest.c` | Three scenes with Gundam and Zaku models (AMURO, AMURO 2 and GUNDAM), the test actor state machine and two light sets |
| `src/main/MotionViewer.c` | The file loading and message line helpers of the motion viewer, and the empty `motionViewerNoOp` |
| `src/main/motionViewerMenu.c` | `motionViewerMenuRun`, the MOTION VIEWER menu with its host file request |
| `src/main/CFLLightTest.c` | `cflLightTestMainLoop`, the CF LIGHT menu, a second copy of the motion viewer with its own loaders |
| `src/main/movieList.c` | `movieListScreen`, the MOVIE VIEWER list read from `mov/sfd.lst` |
| `src/main/screenMonitor.c` | `monitorSetupRun`, the screen position setup that the release still uses, its drawing routine `monitorSetupDraw`, and three small helpers without callers |
| `src/main/battleHudBench.c` | The NAKAJIMA_TEST battle HUD bench and its step menu |
| `src/ov02/test.c` | The battle test bench of overlay 2: `battleBenchInit`, `battleBenchMainLoop`, `battleBenchExit` and the twelve option menus |
| `src/ov02/debug_camera.c` | `debugCameraUpdate`, the pad override of the battle debug camera, and the camera entry name table |

Other files take part and are described by their own pages. `src/main/EventViewer.c` holds the live event player, the event file lister and the debug HUD. `src/main/NarrEv.c` holds the synopsis player and the cat picture test. `src/main/heap_test.c` holds the checked heap and its windows. `src/main/effectTestPages.c` and `src/main/channelTableDebug.c` are described in [Test menu](test-menu.md).

## 1. The debug print gate

Almost every debug screen writes its text with `xglFontDebugPrintf`. The function lives in `src/main/xgl_font.c` and it returns at once unless bit 0x2 of the font flags halfword is set. That bit is `FONT_STATE_DEBUG_PRINT`. When the bit is set the function sets bit 0x80, copies the format and the next 31 argument doublewords into a local argument list and queues the text on a half resolution grid, so every coordinate is doubled on the screen. Before the text it queues an include command for the current debug prefix (see below), or a font reset command when no prefix is stored.

The font start-up routine `xglFontInitial` stores only `FONT_STATE_SCALE` (0x10) in the flags. The only other writer is `xglFontSetFlags`, and it removes the debug bit from whatever it is given:

```c
void xglFontSetFlags(int fontFlags)
{
    xglFontStateFlags[0] = fontFlags & (0xFFFF & ~FONT_STATE_DEBUG_PRINT);
}
```

No call in the source sets bit 2 by another route. Every debug print therefore stops at its first test, and the debug menu, the profile overlay, the heap windows and the event HUD stay invisible. The line printers `xglFontPrint` and `xglFontPrintDirect` do not use the gate. The developer launcher and the movie list use them, so those two screens would draw if they were ever called.

One reader of the bit still exists in the live game. The save and load menu checks `xglFontGetFlags() & FONT_STATE_DEBUG_PRINT` and the roster unlock bit 0x2 together. When a record is loaded and either one is set, the main list entry that was kept disabled is enabled (`gatedMainEntry` of the menu storage). The unlock bit 0x2 is set by `mainMenuInit` when the start option for autoplay is given, so the entry can be opened without the font bit. The menu is described in [Save data](../architecture/save-data.md).

```mermaid
flowchart TD
    A["xglFontDebugPrintf(x, y, format, ...)"] --> B{"fontFlags bit 2<br/>(FONT_STATE_DEBUG_PRINT)"}
    B -- "clear" --> R["return"]
    B -- "set" --> C["set bit 0x80<br/>copy format and 31 argument words"]
    C --> D["queue the text<br/>half resolution grid, x and y doubled"]
    E["xglFontInitial<br/>fontFlags = FONT_STATE_SCALE"] -. "never sets bit 2" .-> B
    F["xglFontSetFlags(flags)<br/>stores flags with bit 2 removed"] -. "cannot set bit 2" .-> B
```

### Debug text prefixes

Many debug lines begin with the three control bytes `"\022\010\020"` (the macro `DEBUG_FONT_PREFIX` of `src/main/debugMenus.c`, the cursor string `gDebugCursorString` and the profile lines of `src/main/gameLoop.c`). Byte 0x12 is the font command `FONT_OP_SCALE` of `include/main/xgl_font_codes.h`, and the two bytes after it are the horizontal and vertical glyph scale. The font counts 16 as a scale of one (`FONT_SCALE_ONE`), so 0x08 and 0x10 draw the glyphs at half width and full height. This is the narrow text of the debug screens.

The other way to style debug text is the debug prefix. `xglFontDebugPrefixSet` stores the address of a text in the font state (`debug_prefix`), and `xglFontDebugPrintf` includes that text at the start of every line it queues. `xglFontDebugPrefixReset` in `src/main/debugPadMenu.c` stores the default prefix `"$shadow+1,+1,000000;$bg3;$colc0c0c0;\031\003\022\020\020"`. The dollar commands give a black shadow one pixel right and down, background mode 3 and the grey colour c0c0c0. The bytes after them are `FONT_OP_STYLE` with the value 3 (proportional spacing and ASCII drawn with the wide glyphs) and `FONT_OP_SCALE` with 0x10 in both directions, a scale of one. The same file has two short prefixes, `debugFontPrefixGrey` (`"$colc0c0c0;"`) and `debugFontPrefixGreen` (`"$col00c000;"`), and the menu helpers described below switch between them. Nothing in the source calls `xglFontDebugPrefixReset`.

`xglFontDebugPrintfCell(column, row, format, ...)` formats into a 256-byte buffer with `vsprintf` and prints at the column times 4 and the row times 10, which matches the doubled grid of the gate. The file also holds a rule line `debugRuleLine` (fourteen dashes) and the text `gDebugBackToPreviousScreenText`, "== 前の画面に戻る ==" ("back to the previous screen"). No code of the source reads these two strings.

The three printers of `src/main/debugMessagePrint.c` write to the console, not to the screen. Each takes a text and builds a line from it with `sprintf` in the static 256-byte buffer `gDebugLineText`: the "CF3:" tag in a terminal colour escape, then the text and a line feed. It then calls `vprintf` with that line as the format and its own variadic arguments, so the text may hold conversions. `debugInfoPrintf` colours the tag bold cyan (`"\033[1;36m"`), `debugWarnPrintf` colours the tag bold yellow (`"\033[1;33m"`), and `debugNotePrintf` colours the whole line bold magenta (`"\033[1;35m"`). Nothing in the source calls them.

### Menu line controls

Lines of the developer launcher, the movie list, the motion viewer and the event lister use the font command string `"$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col60c000;"` for the selected line and the same string with `$col707070;` for the others. The colour code is a hexadecimal RGB value, so the selected line is green (60c000) and the other lines are grey (707070). The same two strings appear in four files, which shows that the scenes were written by programmers who shared one set of habits. Because these screens print through `xglFontPrint` they do not depend on the debug bit.

### The pad menu helpers

`src/main/debugPadMenu.c` holds a small toolkit for debug menus that print through the gate. None of its functions has a caller in the source. The two update functions take a pad record, an array of entries, the entry count and a pointer to the selected index, and return 1 when the menu should close. They read the buttons with three helpers. `padHeldAll` and `padPressedAll` of `src/main/pad.c` test that every bit of a mask is held or pressed, and `padDirectionRepeatedAll` of `src/main/padAnalog.c` tests the halfword at +0x34, the auto-repeat of the direction buttons.

| Function | Input | Effect |
| --- | --- | --- |
| `debugPadMenuUpdate` | SELECT held | Ignores all other input this frame and returns 0 |
| | UP or DOWN on repeat | Moves the selection, wrapping at both ends |
| | CROSS pressed | Returns 1 |
| | CIRCLE pressed | Calls the `onSelect` function of the entry, or returns 1 when the entry has none |
| | SELECT and START held, one of them pressed | Returns 1 |
| `debugPadItemMenuUpdate` | SELECT held, UP, DOWN, CROSS, SELECT and START | As above |
| | LEFT or RIGHT on repeat | Calls `onInput(item, 0 or 1, L1 held)` |
| | TRIANGLE or CIRCLE pressed | Calls `onInput(item, 2 or 3, 0)` |
| | CIRCLE on an item without `onInput` | Returns 1 |

The two draw functions print one entry per row from a start row. `debugTextMenuDraw` prints the format string of each entry with `xglFontDebugPrintfCell` two columns right of the given column. `debugDrawableMenuDraw` calls the `draw` function of each item and skips the items that have none. Both draw the unselected rows with the grey prefix first, then switch to the green prefix and draw the selected row last, so the selection is the only green line.

```mermaid
flowchart TD
    A["debugPadMenuUpdate(pad, entries, count, &selected)"] --> B{"SELECT held?"}
    B -- "yes" --> Z["return 0"]
    B -- "no" --> C["UP or DOWN on repeat<br/>move and wrap the selection"]
    C --> D{"CROSS pressed?"}
    D -- "yes" --> X["return 1"]
    D -- "no" --> E{"CIRCLE pressed?"}
    E -- "yes, no onSelect" --> X
    E -- "yes" --> F["entry.onSelect()"]
    E -- "no" --> G{"SELECT and START held<br/>and one of them pressed?"}
    F --> G
    G -- "yes" --> X
    G -- "no" --> Z
```

## 2. What can be reached

The boot function `gameBootAndScreenLoop` in `src/main/control_entry.c` ends in an endless loop over the title screen. It loads overlay 1 and calls `Title()`. A result of 0, a result that names `Title` itself, or a result with 1 in the top byte makes the loop run the title again. Any other result is a word whose top byte is an overlay number and whose low 24 bits are a function address. The loop loads that overlay and calls the function. The loop itself contains no test of a pad button and no reference to the launcher.

`Title` is in `src/ov01/title.c` and builds the word with the macro `TITLE_ENTRY(overlay, entry)`. Its results are 0 (back to the title, also from `titleZeroResult`), `TITLE_ENTRY(1, logoShowSlides)` (top byte 1, so the loop runs the title again), `TITLE_ENTRY(2, Game)` for a new game, a loaded game and one more group, `TITLE_ENTRY(2, dataModeRun)` for slot 2 of a group, and -1 for slot 4. None of these words names a debug entry point. The title is described in [Title and boot](title-and-boot.md).

The table below lists every debug entry point and what the source says about its callers.

| Entry point | File | Callers in the source | Reachable |
| --- | --- | --- | --- |
| `debugTestMenuMain` | `src/main/debugTestMenu.c` | none | No, its address sits only in an `OV01` table that no code reads |
| `debugMenuLoop` | `src/main/debugMenus.c` | `gameLoopDebugPadUpdate` | No, its only caller has no caller |
| `gameLoopDebugPadUpdate` | `src/main/gameLoop.c` | none | No, no word of the four files holds its address |
| `battleBenchMainLoop` of overlay 2 | `src/ov02/test.c` | `debugPrintTestBanner` in `src/main/idModule.c`, which prints "KomatsuTest" and jumps to `0x00AB7538` | No, the address of `debugPrintTestBanner` sits only in the unread `OV01` table |
| `sceneBattleHudBenchRun` | `src/main/hudScene.c` | none | No, its address sits only in the unread `OV01` table |
| `debugCameraUpdate` | `src/ov02/debug_camera.c` | `battleCameraShotDebugPoll` | Only when the armed trigger request is set, and no function of the source sets it |
| `eventViewerFileMenu` | `src/main/EventViewer.c` | the launcher only | No |
| `eventViewerRunEvent` | `src/main/EventViewer.c` | the script native `event` (`scriptEventPlay`) and the file lister `eventViewerFileMenu` | Yes, live |
| `monitorSetupRun` | `src/main/screenMonitor.c` | save and load menu, save screen, movie player | Yes, live |
| `gifStateSetMode` | `src/main/debugTestMenu.c` | the Gtest scenes only | No |
| `gifStateClearModeHook` | `src/main/debugTestMenu.c` | `src/main/sdv.c` and the AMURO scenes of `src/main/Gtest.c` | Yes, live through `sdv.c` |
| `narrEvPlayEpisode` | `src/main/NarrEv.c` | `src/main/dataMode.c` | Yes, live |

No word, jump or `%hi`/`%lo` address pair in the four files names `gameLoopDebugPadUpdate`, `gameLoopDrawProfile` or `eventViewerDebugHud`. `debugTestMenuMain`, `debugPrintTestBanner` and `sceneBattleHudBenchRun` appear in one place only: a table of 16 words at `0x00A82A20` in `OV01`, inside the byte array `gTitleVifPiece` of `src/ov01/title.c`. Twelve of its words are overlay entry words in the `TITLE_ENTRY` form. They name `matuzawaTestEntry`, `minigameStart` of `OV04`, `blendNoopStart`, `resetWaitForPad`, `matuzawaTestReportNoDebug`, `debugTestMenuMain`, `balloonEmptyHook`, `cycleStepNoop`, `debugPrintTestBanner`, `sceneBattleHudBenchRun`, `effectTestMenuRun` and `gameEnter`. The only code that uses `gTitleVifPiece` is the logo code, which sends the first 0x70 bytes of the array to VIF1 with `sceVif1PkAddDataN` and stops before the table. No other instruction of `OV01` points into the array, so the table is a leftover list of entry points that nothing reads.

```mermaid
flowchart TD
    B["gameBootAndScreenLoop<br/>control_entry.c"] --> T["Title()"]
    T -- "0, Title, or overlay 1" --> T
    T -- "overlay number and address" --> O["xglCdLoadOverlay(n)<br/>call the address"]
    O --> G["the game screens"]
    G --> E["eventViewerRunEvent<br/>live cut-scene player"]
    G --> M["monitorSetupRun<br/>live screen position setup"]
    X["debugTestMenuMain"] -. "unread OV01 table only" .-> L["16 test scenes"]
    Y["gameLoopDebugPadUpdate"] -. "no caller" .-> D["debugMenuLoop<br/>9 pages"]
    Z["battleBenchMainLoop<br/>overlay 2"] -. "only from debugPrintTestBanner" .-> BB["battle test bench"]
```

### The pad combinations

The pad data of port 0 (`PadData`, 0x80 bytes per port) has several views of the buttons. `held` (+0x28) and `pressed` (+0x2A) are halfwords. `repeated` (+0x2C) is the auto-repeat halfword and `directionRepeated` (+0x34) holds the repeat of the four direction buttons. `heldAndPressed` reads the button halfwords from +0x28 as one doubleword, so its low 16 bits are the held buttons and the next 16 bits are the buttons pressed this frame. The button bits are these.

| Bit | Button | Bit | Button |
| --- | --- | --- | --- |
| 0x0001 | L2 | 0x0100 | SELECT |
| 0x0002 | R2 | 0x0200 | L3 |
| 0x0004 | L1 | 0x0400 | R3 |
| 0x0008 | R1 | 0x0800 | START |
| 0x0010 | TRIANGLE | 0x1000 | UP |
| 0x0020 | CIRCLE | 0x2000 | RIGHT |
| 0x0040 | CROSS | 0x4000 | DOWN |
| 0x0080 | SQUARE | 0x8000 | LEFT |

The exit chord of nearly every test scene is the constant 0x08000100 in `heldAndPressed`. The low half 0x0100 is SELECT held and the high half 0x0800 is START pressed in the same frame, so the scene ends when START is pressed while SELECT is held. The soft reset constant `PAD_SOFT_RESET` is L1, R1 and SELECT held with START pressed. It is live in the game loop and in the movie player and in the screen position setup, which uses the same chord to restore the saved values.

`gameLoopDebugPadUpdate` reads the held and pressed halfwords of port 0 and reacts to four combinations.

| Held | Pressed | Action |
| --- | --- | --- |
| SELECT | L2 | `poolBlockWalkReport` walks the pool blocks and prints them |
| L1 | R3 | Toggles bit 1 of `subFlags` in the game loop block |
| L2 | L3 | Opens `debugMenuLoop` |
| L2 | R3 | Calls `battleAlwaysEnabled` of `OV02` (`src/ov02/battle_noop_callbacks.c`) at its fixed address `0x00A83D00`, since `OV02` is loaded in the field. It returns 1 and does nothing else |

While bit 1 of `subFlags` is set the function runs `cycleStepIdle` every frame, a function of `src/main/cycleStep.c` with an empty body.

Bit 0x80000 of `subFlags` (`LOOP_SUBFLAG_SHOW_PROFILE`) makes `gameLoopDrawProfile` print seven timing lines with `xglFontDebugPrintf`. No function of the source calls `gameLoopDrawProfile`. The labels are actor, disp, camera, AI, effect, talk and obj and each value is printed with one decimal. The profile overlay is gated by the debug bit like every other debug print. `gameRuntimeFullReset`, the first step of every session, sets `subFlags |= 0x10010000`, which does not include the profile bit.

## 3. The debug menu

`debugMenuLoop` in `src/main/debugMenus.c` is a menu of nine pages. It runs its own loop. Each pass calls `xglSleep`, reads the held and pressed halfwords of port 0 and leaves when L2 is held and L3 is pressed. L1 pressed steps to the previous page and R1 pressed to the next page, both wrapping. The page title is printed with `xglFontDebugPrintf` at (0x10, 8) and then the handler of the page runs once. The page number is kept in `gDebugTopMenuPage`, so the menu opens on the page where it was left.

```mermaid
stateDiagram-v2
    [*] --> Page
    Page --> Page: L1 pressed, previous page
    Page --> Page: R1 pressed, next page
    Page --> Page: handler of the page runs
    Page --> [*]: L2 held and L3 pressed
```

All editors read `PadData[0].repeated | PadData[0].groupRepeated`, so a held direction repeats. They print every line with the three-byte narrow-text prefix and mark the selected row with `gDebugCursorString`, the same prefix followed by a `>` character.

| Page | Title shown | Handler | What it edits |
| --- | --- | --- | --- |
| 0 | CF Debug Flags | `debugLoopFlagMenu` | The thirteen loop flags in bits 16 to 28 of `subFlags` |
| 1 | Scenario | `debugStateIndexEditor` | The save state index, as eight hexadecimal digits |
| 2 | 1bit | `debugBitmapEditor` | One bit at a time of the first save bitmap |
| 3 | 8bit | `debugSaveByteEditor` | The 32 save flag bytes |
| 4 | Enemy | `debugSaveWordEditor` | The bits of the save word table, in two halves |
| 5 | Tresure | `debugBitmapSecondEditor` | One bit at a time of the second save bitmap |
| 6 | Item | `debugInventoryEditor` | The inventory count of one item in each of nine categories, and the money |
| 7 | SE | `debugSeTester` | Plays sound effects by bank and index |
| 8 | FootSE | `debugFootSeTester` | Plays foot sound effects by bank and number |

The titles are the strings of the page table `gDebugMenuPageNames`. The save structures that pages 1 to 6 change are described in [Save data](../architecture/save-data.md).

### Page 0, the loop flags

Each of the thirteen flags is one bit of `subFlags`, starting at 0x10000. The bit of flag number n is 0x10000 shifted left by n. UP and DOWN move the cursor and TRIANGLE or CROSS flips the selected bit. After the list is printed the page sends bit 28 to `xglPacketSetSendMode`, so the last flag changes the way packets are sent.

| Flag | Bit | Mask | Use that the source shows |
| --- | --- | --- | --- |
| DISPUID | 16 | 0x00010000 | `RgDispModelDrawDebugLabels` (`src/main/rg_dispmodel.c`) prints the key of each map unit as "%03d" over the unit. The function has no caller, see [Map units](map-units.md#debug-labels) |
| DISPFLAG | 17 | 0x00020000 | The same function prints the state bits of each map unit as "%08X" one line lower |
| NOPRELOAD | 18 | 0x00040000 | No code reads the bit |
| DISPPERF | 19 | 0x00080000 | `LOOP_SUBFLAG_SHOW_PROFILE`, the seven timing lines of `gameLoopDrawProfile` |
| FASTMOVE | 20 | 0x00100000 | No code reads the bit |
| 60FPS | 21 | 0x00200000 | No code reads the bit |
| DEBUGPAUSE | 22 | 0x00400000 | No code reads the bit |
| NOEFPACK | 23 | 0x00800000 | No code reads the bit |
| NOLCHANGE | 24 | 0x01000000 | No code reads the bit |
| NOENCOUNT | 25 | 0x02000000 | No code reads the bit |
| MIZUGI | 26 | 0x04000000 | `LOOP_SUBFLAG_ROLL_BYPASS`, so `resourceKeyReplace` returns the table value without a random roll. With this bit or the loop flag 0x01000000 set, `personCreate` (`src/main/playerSpawner.c`) and `sceneListActLine` (`src/main/sceneResourceList.c`) pass their key through `resourceKeyReplace` |
| HAKASE | 27 | 0x08000000 | With this bit or the loop flag 0x02000000 set, `nameMapLookup` (`src/main/nameMap.c`) returns the name `C3_hakase` for each of the first 264 character rows, `C3shion00` to `C3saru00`, so all of them use the entry of row 102, `C3hakase00` |
| PKTOVER | 28 | 0x10000000 | The packet send mode |

`gameRuntimeFullReset` sets `subFlags |= 0x10010000` once at the start of every session, which turns on the bits of DISPUID and PKTOVER. Scene changes inside a session do not set them again. The roll bypass reads its bit directly in `resourceKeyReplace`, so it would work without the menu if the bit were set. The profile function and the label function read their bits too, but neither has a caller, so the DISPUID bit that the reset turns on shows nothing. Apart from the page and the start value above, nothing in the source writes the flags. The loop flags 0x01000000 and 0x02000000 that the two tests also accept are set by `gameStartRequestedMap` in `src/main/gameScene.c` from bits 1 and 2 of a map request. The seven bits marked "No code reads the bit" have no test anywhere in the four files, so turning them on changes nothing.

### Pages 1 to 6, save state editors

| Page | Controls |
| --- | --- |
| 1 Scenario | LEFT and RIGHT move the digit cursor over the eight digits, counted from the lowest and wrapping. TRIANGLE adds 1 to the selected digit and CROSS subtracts 1, each within the digit. The index is stored back with `storyProgressSet` |
| 2 1bit | LEFT and RIGHT move the bit index, in steps of ten while SQUARE is held. TRIANGLE and CROSS toggle the bit. The index is masked with 0x3FF and the bit lives in `gSaveBitmapA` |
| 3 8bit | LEFT and RIGHT move the byte index from 0 to 0x1F. CROSS and TRIANGLE step the value by -1 and +1, SQUARE and CIRCLE by -10 and +10. The value is stored every frame with `saveFlagByteSet` |
| 4 Enemy | UP and DOWN pick the row. Row 0 is a MODE flag and row 1 the bit index. On row 0, LEFT, RIGHT, TRIANGLE and CROSS all toggle the MODE flag. On row 1, LEFT and RIGHT move the bit index by 1, or by 10 while SQUARE is held, and TRIANGLE and CROSS toggle the bit. The two MODE names are NORMAL and UMN, and they select the lower or the upper 0x100-byte half of the save word table. The index is masked with 0x7FF |
| 5 Tresure | The same editor as page 2 over `gSaveBitmapB` |
| 6 Item | UP and DOWN pick one of ten rows, the nine inventory categories ITEM, WEAPON, ARMOR, ACC, FRAME, ENERGY, CPU, DISK and EVENT, then GOLD. LEFT and RIGHT step the item index of the row and wrap at 192. TRIANGLE, CROSS, SQUARE and CIRCLE change the count of that item by +1, -1, -10 and +10 through `itemCountGet` and `itemCountSet`, wrapping within 0 to 99. On the GOLD row TRIANGLE and CROSS step the money by +1 and -1, SQUARE and CIRCLE by -1000 and +1000, wrapping within 0 to 99999999. Each row shows the category name, the item index as `#%03d` and the count |

The state index is a single word kept by `gameLoopRuntime.c`. `clearSaveTables` clears the index, the two bitmaps of 0x80 bytes, the 0x20 flag bytes, the word table of 0x200 bytes, the inventory of 0x6C0 bytes and the money. The inventory holds 0xC0 counts per category, which gives the 192 item wrap of page 6. Category 10 (`INVENTORY_KIND_MONEY`) is the money, clamped to 99999999 by the add and set functions. The page wraps the counts with its own limits, 100 for an item count (`DEBUG_INVENTORY_COUNT_LIMIT`) and 100000000 for the gold (`DEBUG_GOLD_LIMIT`). The page (`debugInventoryEditor`, `gDebugInventoryKindNames`, `gDebugInventoryRow`) only reads and writes inventory counts. The bitmap tests are `bitmapTestBit` and `bitmapSecondTestBit` and their set functions, and `saveWordTestBit` takes a half selector.

### Pages 7 and 8, sound effect testers

Page 7 has two rows, the bank and the index. UP and DOWN switch between the rows. LEFT and RIGHT step the value of the selected row: the bank wraps within 0 to 9 and the index within 0 to 99. CIRCLE plays sound `gDebugSeBankBaseIds[bank] + index` with `seVoiceStartDefault`, and CROSS calls `soundChannelsReset`. The bank bases are 1, 64, 90, 96, 128, 160, 175, 185, 201 and 236, and the ten bank names are SYSTEM, FOOT, BREAK, MAP_M, MAP_BG, MAP00_M, MAP00_BG, MAP00_FOOT, MAP00 and MAP00b.

Page 8 has the rows BANK and NUM. The bank runs from 0 to 4 and the number from 0 to 3, both wrapping. CIRCLE calls `footstepCommand` with the bank, the number, 0 and the origin vector (0, 0, 0, 1). Sound effects and cues are described in [Audio](../architecture/audio.md).

### Dump helpers

`debugHexDump` and the vector and matrix printers of the same file write to the host console with `printf`, not to the screen. `debugHexDump` prints an optional title, then one line per 16 bytes with the address, the hexadecimal bytes with an extra gap after the eighth and the sixteenth, and the same bytes as characters, where non-printable bytes show as dots. A line count of zero or less dumps 16 lines. A null address prints `[NULL]`. `debugPrintVector` prints the address and four components with two decimals and `debugPrintMatrix` prints the address and four rows. None of the three has a caller in the source.

## 4. The developer launcher

`debugTestMenuMain` in `src/main/debugTestMenu.c` shows sixteen entries and runs the one under the cursor. It calls the empty function `gifStateNoOp`, loads font 1, then loops. Each pass calls `xglFontDebugPrefixSet` and ends the loop when SELECT is held and START is pressed (0x08000100). UP and DOWN on the repeat halfword move the cursor with wrapping, and CIRCLE pressed runs the action of the selected row when it is not null. The action is followed by another call to `gifStateNoOp`. The loop then draws the sixteen lines at x 20 and y row times 20 plus 20, green for the cursor line and grey for the rest.

The labels are Japanese strings in full-width letters, each starting with a middle dot. The table pairs a label with an action by position.

| Row | Label | Action | Scene |
| --- | --- | --- | --- |
| 0 | EVENT VIEWER | `eventViewerFileMenu` | Event file lister and player, section 8 |
| 1 | MOVIE VIEWER | `movieListScreen` | Movie list, section 7 |
| 2 | MOTION VIEWER | `motionViewerMenuRun` | Motion viewer menu, section 7 |
| 3 | GLOW | `glowRunScene` | Glow scene, section 6 |
| 4 | WATER | `tiWaterSceneLoop` | Water scene, section 6 |
| 5 | BLEND | `blendTestMain` | Blend scene, section 6 |
| 6 | CULLING | `cullingTestMain` | Culling scene, section 6 |
| 7 | BRAVE STORY | `blendNoopStop` | An empty function, nothing runs |
| 8 | XST ANIM | `XstAnimTestMain` | Xst animation scene, section 6 |
| 9 | SCIS | `scisTestRun` | Line strip scene, section 6 |
| 10 | NARR | `narrEvCatPictureTest` | Cat picture test, section 9 |
| 11 | AMURO | `gtestAmuroScene` | Gtest scene, section 6 |
| 12 | AMURO 2 | `gtestAmuroTwoScene` | Gtest scene with Amuro and four Zaku, section 6 |
| 13 | GUNDAM | `gtestGundamScene` | Gtest scene with a Gundam and two Zaku, section 6 |
| 14 | MODEL VIEWER | `motionViewerNoOp` | An empty function, nothing runs |
| 15 | CF LIGHT | `cflLightTestMainLoop` | CF light menu, section 7 |

The labels were not renamed when scenes were rewritten. The rows 7 and 14 have empty actions, so BRAVE STORY and MODEL VIEWER start nothing. The three Gtest rows share the asset folder `_prog\zaku\cf` and section 6 lists what each one loads.

```mermaid
flowchart TD
    S["debugTestMenuMain<br/>load font 1, cursor = 0"] --> L{"SELECT held and<br/>START pressed"}
    L -- "yes" --> X["return"]
    L -- "no" --> U["UP and DOWN repeat:<br/>move cursor, wrap 0 to 15"]
    U --> C{"CIRCLE pressed and<br/>action not null"}
    C -- "yes" --> A["run menuActions[cursor]<br/>then gifStateNoOp"]
    C -- "no" --> D["draw 16 lines<br/>green cursor, grey others"]
    A --> D
    D --> Z["xglSleep"]
    Z --> L
```

The same file holds a part that does not belong to the launcher. `gifStateSetMode` selects one of six effect draws from the table `gifStateEffectDraws` (radial blur, ring, camera quad, jitter grid, fade quad and none), stores the mode in `gifStatus` and sets the ratio to 1.0. Modes of 6 or more are ignored. `gifStateClearModeHook` clears the mode hook so no effect draw runs. `src/main/sdv.c` calls it on reset, which is the live use, and the AMURO scenes of `src/main/Gtest.c` call it too. The AMURO and AMURO 2 scenes call `gifStateSetMode(2)`, which turns on the camera quad draw. GUNDAM does not use the mode selector. The table `gifStateEffectDraws` has room for 16 entries and the first six are filled. [Screen effects](../libraries/screen-effects.md) describes the six draws.

## 5. The test scene skeleton and the file loader

### The file loader

The scenes that load from the development PC call `testLoadFile(&cursor, path)` in `src/main/test.c`. The function asks `xglDebFileSize` for the size of the named file. When the size is above 0 it takes the load address from the cursor, moves the cursor up to the next multiple of 16 after the file, asserts that the address is not 0 with the text `pData`, reads the file with `xglDebFileRead` and returns the address. An empty or missing file returns 0, and the scenes assert on every 0 result.

In this executable the two file functions are stubs. `src/main/xglDebugFile.c` defines `xglDebFileSize`, `xglDebFileRead` and `xglDebFileWrite` so that each prints one line to the console and executes the trap macro `DEBUG_BREAK`, then returns -1. The messages are "Don't use xglDebFileSize()", "Don't use xglDebFileRead()" and "Don't use xglDebFileWrite()". `testLoadFile` therefore stops at its first call, and so does every scene that starts with it (GLOW, WATER, BLEND, CULLING, XST ANIM and SCIS), the motion viewer loader and the effect loader for host files. The host paths are still present as strings.

```mermaid
flowchart TD
    A["testLoadFile(cursor, path)"] --> B["xglDebFileSize(path)"]
    B --> C["printf: Don't use xglDebFileSize()"]
    C --> D["DEBUG_BREAK"]
    D --> E["return -1"]
    E --> F["size not above 0:<br/>return 0 for the caller"]
    F --> G["scene asserts on the 0 result"]
```

The two other helpers of `src/main/test.c` are `testHeapSetCursor` and `testHeapAlloc`. The first stores a cursor and the second returns the next address aligned to 16 and moves the cursor past the requested bytes. No other function of the source calls them. `sjisToEuc` converts one two-byte character from Shift-JIS to EUC in place. It doubles the lead byte (keeping the low eight bits) and then picks one of two branches by the trail byte.

| Trail byte | Lead byte, doubled lead below 0x3F (lead 0x81 to 0x9F) | Lead byte, otherwise (lead 0xE0 and above) | Trail byte |
| --- | --- | --- | --- |
| below 0x9F | + 0x9F | + 0x1F | + 0x60 when the trail is 0x7F or more, else + 0x61 |
| 0x9F or more | + 0xA0 | + 0x20 | + 2 |

The test on the doubled lead byte tells the two lead byte ranges of Shift-JIS apart. Shift-JIS lead 0x81 with trail 0x40 becomes EUC 0xA1 0xA1, for example. The converter has no caller in the source.

The same file holds the table `gTestSourceFileName`, a block of 328 bytes of strings that starts with `test.euc.c` (the source name of the `pData` assert, line 159) and continues with the host paths `nep.pxy`, `nep.txy`, `nep.xhr`, `kosmos01.xap`, `shionH00.pxy`, `shionH00.txy` and `shionH00.xhr`. The BLEND scene reads its actor paths from offsets of this block.

### What the host paths mean

All host paths begin with `host0:/home/xeno/work/`. The prefix `host0:` is the device of the development kit that maps a folder of the development PC. The folder `iwase` holds the test assets of one programmer, and the file name of the source in assert messages ends in `.euc.c`, which shows that the sources were kept in EUC encoding. The Gtest scenes use another route. They read from the disc folder `_prog\zaku\cf` with `xglCdReadFileAtCursor`, which waits for the disc service, so they use the normal disc reader and would not hit the stubs.

### The skeleton

The scenes of the launcher follow one skeleton. The steps below are the common part.

1. `XenoActorPoolInitDefault` empties the actor pool. The scene allocates actors with `XenoActorAlloc` and stores resource pointers in `rsrc[]`: the model (`.pxy`), the texture (`.txy`), the skeleton header (`.xhr`) and the motion pack (`.xap`, or `.xst` in the XST ANIM scene).
2. `xglStudioReset`, `setCurrentStudio(0)` and `xglStudioMainCameraInit` give studio 0 a main camera. The camera state is set to 2 and the camera takes its pad from port 0 (`xglCameraSetPadPort(camera, 0)`). The Gtest scenes use state 1 and port 1 instead.
3. The loaders fill a bump cursor that starts at 0xE00000. Every allocation and every load asserts that its result is not 0, with the expression text and the source name. In `BlendTest.euc.c` line 62 is the check of the map actor allocation (`pMap`) and line 65 the check of the first load.
4. Each frame calls `studioCameraAt`, `pxySetFieldMode(1)`, the actor update `XenoActorDoit` and the draw `XenoActorDisp`, then `xglSleep`.
5. The scene ends when `heldAndPressed` equals 0x08000100. It calls `XenoActorReleaseAll` and `xglRenderClearFrame` before it returns to the launcher.

The hold mode shared by the scenes works like this. A variable starts at 0. UP pressed toggles it between 0 and 1. DOWN on repeat sets it to 2. While it is not 1 the scene calls `XenoActorDoit`. When it is 1 the scene calls `XenoActorSetHoldFlag` and otherwise `XenoActorClearHoldFlag`. A value of 2 is turned into 1 after the frame, so DOWN runs one more update and freezes again. UP therefore pauses and continues the animation, and DOWN steps it frame by frame.

```mermaid
stateDiagram-v2
    [*] --> Running: holdMode 0
    Running --> Frozen: UP pressed
    Frozen --> Running: UP pressed
    Running --> Step: DOWN repeat
    Frozen --> Step: DOWN repeat
    Step --> Frozen: one XenoActorDoit, then holdMode = 1
```

The actor system is described in [Actors](../libraries/actors.md) and the studio and camera functions in [xgl](../libraries/xgl.md).

## 6. The test scenes

### BLEND, CULLING and SCIS

The three scenes share the same two-actor loop. TRIANGLE on repeat starts a random motion on the first actor. It sets the channel value to 10.0, enables the channel and sets the mode to a random number below the motion count of the `.xap` pack (`xglSRand() % count`). CROSS on repeat does the same for the second actor with the channel value 20.0. The hold mode controls of section 5 apply.

| Scene | Function | Map | First actor | Second actor | Extra |
| --- | --- | --- | --- | --- | --- |
| BLEND | `blendTestMain` | `E2_MOM04_EVA` | `nep` with the motion `kosmos01.xap` | `shionH00` with the same motion | LEFT held widens the camera window from the letterbox (0, 28, 512, 348) to the full screen (0, 0, 512, 448) |
| CULLING | `cullingTestMain` | `anim_test` | `boy400` with `kosmos01.xap` | `kosmos01` with `kosmos01.xap` | `xglCullingMapClear` and `xglCullingMapLoad` load the map model into the culling map |
| SCIS | `scisTestRun` | `E2_MOM04_EVA` | `EP3/C3jr00` with `C3jr00.xap` | `EP3/C3ziggy00` with the same `C3jr00.xap` motion | `scisTestDrawLineStrip` draws a line strip each frame. Exit is SELECT held and START pressed, spelled as 0x0100 and 0x0800 shifted by 16 |

All files sit in `host0:/home/xeno/work/iwase/`. The two actors of BLEND and SCIS start at x offsets of 0 and 1, and the SCIS actors are also moved back by 1.0 on z. BLEND, SCIS and XST ANIM all load the map `E2_MOM04_EVA`. Its `E2_` prefix is the map prefix of Episode II: every map of this game is named with `E3_`, the Episode II maps use `E2_`, and the disc of this game holds no `E2_` file, so the three scenes cannot find their map.

`scisTestDrawLineStrip` builds four start points at height 1 from the start vector `scisTestStartA`: (0, 1, 0), (0.5, 1, 0), (0, 1, 0.5) and (0.5, 1, 0.5). It transforms each through the view matrix of the active camera, divides by w, scales x and y by the screen scale and keeps the points in front of the screen (z at least 0). It then queues three kinds of GS register writes into the direct queue, which holds register and value pairs and is sent with the next packet. The first is `TEST_1` with the depth test on and the test mode 2 (greater or equal). The second is `PRIM` with the primitive type 2, a line strip. The last are one `RGBAQ` and one `XYZF2` per kept point. The colour of point i has red and green i times 30 and blue and alpha 0x80, so the strip goes from blue to a lighter grey-blue. Each point is turned into GS coordinates by the inline function `gsVertexFixed`, a short VU0 block: `lqc2` loads the vector, `vftoi4` converts x and y to 12.4 fixed point, `vftoi0` converts z to an integer, and `sqc2` stores the result. The function sets no scissor register. The result is a zig-zag line over the four points.

```mermaid
flowchart TD
    A["four start points<br/>(0,1,0) (0.5,1,0) (0,1,0.5) (0.5,1,0.5)"] --> B["view matrix of the active camera<br/>divide by w, screen scale"]
    B --> C{"z at least 0?"}
    C -- "no" --> D["point dropped"]
    C -- "yes" --> E["kept point"]
    E --> F["queue TEST_1 depth test<br/>PRIM 2 line strip"]
    F --> G["per point: RGBAQ (i*30, i*30, 0x80)<br/>gsVertexFixed, XYZF2"]
    G --> H["queueCommit"]
```

### XST ANIM

`XstAnimTestMain` loads the `E2_MOM04_EVA` map and two actors from the `xst_test` folder, `gaignunH01` and `jrH01`, each with a model, a texture, a header and a `.xst` file. The `.xst` file goes into resource slot 14 of each actor (`XAct_Rsrc_XST`, a slot past the ordinary resource list), not into the slot that the other scenes use for the `.xap` motion pack. A frame counter replaces the motion player. SQUARE held lowers the counter by one per frame and TRIANGLE held raises it. The counter is written into the `frame` field of both actors as a float. The hold mode of section 5 applies. The Xst format belongs to the animation library and is described in [Animation](../libraries/animation.md).

### GLOW and WATER

Both scenes sit in their own files and are summarised here. `glowRunScene` in `src/main/glow.c` loads `nep` as a landscape and `shionH00` as Chaos. `glowUpdateFromPad` moves Chaos with the left stick on x and z and with UP and DOWN on y, and turns it toward the stick direction with an arctangent. The scene ends with the exit chord and clears the mode hook.

`tiWaterSceneLoop` in `src/main/TiWater.c` loads `E2_MOM04_EVA` as the landscape and `nep` with the `kosmos00.xap` motion as the source actor. It copies the effect values from the globals, sets them in the GIF state (centre, alpha, decrease, frame buffer page, blur) and runs a loop. L2 pressed switches the debug panel between mode 0 and 1. In mode 1 `tiWaterDebugUpdate` draws a panel with a title line "MENU n / m", up to the selected row and the following ones with a marker character. UP and DOWN select the parameter and TRIANGLE adds and CROSS subtracts the step of the selected value. The buttons are read from the repeat halfword, or from the held halfword while SELECT is held. The parameters are EffectNum, cx, cy, AlphaType, Alpha, FBP, Blur, Decrease and four IntVal values that go to the model sub windows. The left stick moves the source actor and stirs the water tables at its position. The landscape frame wraps at 120 frames. [Screen effects](../libraries/screen-effects.md) describes the water tables.

### The Gtest scenes

`src/main/Gtest.c` holds the three scenes AMURO, AMURO 2 and GUNDAM. They share a test actor record with its own transform, a state machine for the Zaku actors and two light sets. All their files come from `_prog\zaku\cf` on the disc and are read with `xglCdReadFileAtCursor`. That function reads one file into the buffer at the cursor, waits until the disc service is idle, moves the cursor by the bytes read and returns the address (0 when the read failed).

| Row | Function | Map files | Actors |
| --- | --- | --- | --- |
| AMURO | `gtestAmuroScene` | `E3_SYU08` with `.pxy`, `.txy` and the collision file `.id` | `amuro` with the motion `wataru.xap` |
| AMURO 2 | `gtestAmuroTwoScene` | `E2_KML02` with the same three files | `amuro` and four `ms06` actors (`ms06_a` once and `ms06_b` three times) each carrying a child `ms06_mg`, attached to a joint |
| GUNDAM | `gtestGundamScene` | `E2_SUI02` with the same three files | A scene actor `rx78` with four children on joints 1 to 4 (`rx78_rifle`, `rx78_serbel` with the motion `rx78_serbel_l.xap`, `rx78_serbel` again and `rx78_shield`), then two `ms06` actors with one child each |

The map collision is loaded with `mapCollisionInit` and each scene asserts that the collision file loaded (`undu_data`). The ms06 files are the model of a Zaku and the rx78 files are the model of the Gundam, in the folders `ms06` and `rx78`. The AMURO scene sets the grey light set `gtestLightSetGrey`, AMURO 2 uses the grey set and GUNDAM uses `gtestLightSetDefault`. Each set has colours, an ambient value, six direction angles and no point lights and is loaded into the renderer with one call.

All three scenes drive their main actor with `GtestTransformUpdateFromPad`. The right stick changes the camera yaw (`vector90.x`) and pitch (`vector90.y`) by 0.001 per stick unit. The left stick, turned by the yaw, sets the step of the destination, and the actor faces the direction of the stick. The step goes through the map collision with `UnduCheck`, which also gives the ground height, unless R1 is held, in which case the actor moves freely without collision. A tail word holds the motion state. In states 0 and 1 the actor plays motion 1 while the stick is moved and motion 0 when it is still. CIRCLE pressed switches to state 2 and motion 2, but only when the mode word of the record is 1, which only `GtestTransformInit` sets, so only GUNDAM has this action. State 2 stands still until the motion is done (back to state 0), and after frame 20 a stick push above 0.1 returns to state 1.

In the AMURO scenes L2 pressed sets up a post effect: it rotates the multiply colour with the yaw, calls `gifStateSetBlurDirection`, sets the effect alpha to 0 and 64, the decrease to 0.05, the depth to 0x00FFFFFF, the frame buffer page to 0, the blur to 15 and the mode to 2, the camera quad. `GtestStudioUpdate` clamps the camera pitch to the range -0.26 to 1.22 radians (-15 to 70 degrees), builds the camera offset from the two scalars of the record (distance and height), sets the field of view to 1.0472 radians (60 degrees) and moves the studio camera with `xglStudioMove`. The camera state is 1 here, so the scene drives the camera itself.

`gtestZakuStep` is the per-frame update of one Zaku record. It moves the actor by its step through the map collision (`UnduCheck`) and runs a random walk state machine.

| Mode | Behaviour |
| --- | --- |
| 0, standing | A chance of 1 in 160 per frame to start walking: mode 1, motion 1 and a new random direction with a step of 0.2. The ground height is written to the actor |
| 1, walking | When the collision reports the actor blocked (bits 0x3 of word 26), a coin toss either picks a new random direction or stops the actor (mode 0, motion 0, step cleared). Otherwise a chance of 1 in 120 per frame to stop. The ground height is written to the actor |
| 2 | Like mode 0, but without the ground height |

The actor blends its heading toward the aim angle with `AngleStateBlendShortestWay`, which moves an angle by a fraction along the shorter way and wraps at 2 pi. When the GUNDAM transform is passed and its tail state is 2 (the CIRCLE action), the Zaku and the Gundam turn toward each other with `gtestZakuAimAtGundam` and `gtestGundamAimAtZaku`. If the frame of the Gundam's motion (the float at +0x4F0 of the actor) is between 25 and 30 and the Zaku is closer than 15 units (distance squared below 225), the hit counts. The function clears the depth buffer, installs `gifFadeFrameCallback` as a frame callback, sets `gGtestEffectFrames` to 150 and returns 1, and GUNDAM restarts the scene from the beginning. `gtestZakuAimAtGundam` turns an actor toward a target when the target is within 15 units on both axes. `GtestRandomYawVector` draws a random yaw and rotates a vector of the given length by it.

```mermaid
stateDiagram-v2
    [*] --> Standing: mode 0
    Standing --> Walking: 1 in 160 per frame, random direction
    Walking --> Walking: blocked, coin toss, new direction
    Walking --> Standing: blocked and coin toss, or 1 in 120 per frame
    Standing --> Hit: Gundam tail 2, frame 25 to 30, closer than 15 units
    Walking --> Hit: same test
    Hit --> [*]: returns 1, GUNDAM restarts
```

`GtestTransformInit`, `GtestActorBlockInitFirst` and `GtestActorBlockInitSecond` fill the transform record, and each scene uses one of them. `GtestActorBlockInitFirst` (AMURO) sets zero vectors, w = 1, mode 0 and the scalars 6.0 (camera distance), 1.7 (camera height) and 0.0015 (stick to step factor). `GtestActorBlockInitSecond` (AMURO 2) sets 4.0, 2.0 and 0.0015. `GtestTransformInit` (GUNDAM) places the destination at (14, 27, -39), sets mode 1 and the scalars 15.0, 7.0 and 0.002.

GUNDAM differs from the two AMURO scenes in more than the actors. It loads overlay 2 before anything else, places the Gundam at z 10 with shadow kind 9 and restarts at the label `restart` when `gtestZakuStep` reports a hit. Every frame it sets the default light set, the shadow upload flag, the fog with `nmlModelSetFogFarDist(16, 150, 0.1, 0.25)` and the colour `gtestFogColorDefault` and `gifFadeFrameCallback` in the render state block (slot 24). L2 pressed sets `gGtestEffectFrames` to 160 for that fade effect. It never calls `gifStateSetMode`. AMURO 2 places its four Zaku at scale 1.8. `gtestActorPairSetMode` enables the channel of the primary actor of a pair and sets one mode on both. `gtestActorGroupSetMode` does the same for a group, including the four entries after the first that are not zero. The Gtest scenes also use the quadword copy `lq` and `sq` for one 16-byte copy.

Four menu texts remain in `Gtest.c` as read-only data. They are Japanese for "Blend start", "Motion", "Actor" and "Map" followed by the host prefix `host0:/home/xeno/work/`. They are the labels of the menu in `motionViewerMenu.c`, which is covered in section 7.

## 7. Motion viewer, movie viewer and the CF light menu

### The movie list screen

`movieListScreen` in `src/main/movieList.c` is the MOVIE VIEWER row. It sleeps one frame, initialises the pool at 0xE00000, takes the largest free block, and loads the text file `mov/sfd.lst` into it with `movieListLoadLines`. When the file has at least one line the block is freed again, a sound work buffer of the size `soundWorkBufferSize(8)` is allocated for sound slot 0, `gSubtitlesOption[0]` is set to 1 and the screen loops until the exit chord. A failed read returns -1 and the screen draws nothing.

`movieListLoadLines` clears 0x100000 bytes at 0x00980000 and builds a table of 256 line pointers there. The text of line n is stored in 128-byte rows that start at 0x00980400. The file is split on the pair CR LF, a lone LF is dropped, and a full stop ends the visible text of its line, so the extension after the stop is not shown. The result is the number of lines.

Every frame `movieListMenuFrame` handles the pad and draws the list.

| Input | Action |
| --- | --- |
| UP on direction repeat | Previous line, wrapping inside the page (15 lines per page) |
| DOWN on direction repeat | Next line, wrapping inside the page |
| LEFT on direction repeat | Previous page, or the last line when already on the first page |
| RIGHT on direction repeat | Next page, or line 0 after the last page |
| SQUARE pressed | Flips byte 41 of `gSaveImage`, shown as the Dolby Digital ON or OFF row |
| L1 on repeat | Volume minus one |
| R1 on repeat | Volume plus one |
| CIRCLE pressed (in `movieListScreen`) | Plays the selected line with `moviePlayWithCaptions` |

The volume `movieVolume` starts at 127 and is held between 0 and 127. The page label "%2d / %2d" is printed at (10, 5). Each line is printed at x 10 and y 30 plus 20 times its row, green for the selected line and grey for the others. At the bottom the screen prints two rows at y 360. The first, at x 10, is `gMovieDolbyStatusFormat`, "□：Dolby Digital .%s" with ON or OFF, where □ stands for the SQUARE button that flips it. The second, at x 300, reads "LR：VOL .n", where LR stands for the L1 and R1 buttons that change it. The labels are full-width characters and the values are plain ASCII. Byte 41 of `gSaveImage` is the Dolby entry of the saved option block. No other function of the source reads it. The movie player and the format of movie files are described in [Movies, images and icons](../formats/movies-images-and-icons.md).

```mermaid
flowchart TD
    A["movieListScreen"] --> B["poolInit 0xE00000<br/>allocate the largest free block"]
    B --> C["movieListLoadLines(mov/sfd.lst)"]
    C --> D{"line count above 0"}
    D -- "no" --> Z["clear frame and return"]
    D -- "yes" --> E["free the block<br/>allocate sound work buffer"]
    E --> F{"SELECT held and<br/>START pressed"}
    F -- "yes" --> Z
    F -- "no" --> G{"CIRCLE pressed"}
    G -- "yes" --> H["moviePlayWithCaptions(selected line)"]
    G -- "no" --> I["movieListMenuFrame<br/>draw list, volume, Dolby"]
    H --> I
    I --> J["xglSleep"]
    J --> F
```

### The MOTION VIEWER menu

`motionViewerMenuRun` in `src/main/motionViewerMenu.c` is the MOTION VIEWER row. It sets up three heaps with `InitRgHeap` (heap 0 at 0xE00000 with 0x2EE000 bytes, heap 1 at 0x10EE000 with 0x7D0000 bytes and heap 2 at 0x18BE000 with 0x2EE000 bytes), empties the actor pool, resets the studio, gives the camera state 2 and pad port 0, clears the eight slot records (0x160 bytes) and calls `sdvStoreValue(1)`. It ends with `sdvStoreValue(0)` and the usual release.

A slot record has 0x2C bytes. It holds a file name of 0x20 bytes, the actor pointer at +0x20, an id at +0x24 and a play mode at +0x28. The viewer opens one file set per slot.

The menu has four rows and opens or closes with TRIANGLE. When it is open the camera state is 1 and the pad moves the actor of the selected slot. When it is closed the camera state is 2 and the pad moves the camera. UP and DOWN on repeat change the row. The row handlers are called by button, and the labels are the Japanese words for Map, Actor, Motion and Blend start.

| Row | CIRCLE | SQUARE | Update each frame | Draw |
| --- | --- | --- | --- | --- |
| Map | `motionViewerMapLoad` loads the model and texture of a map into a fixed target | none | none | none |
| Actor | `motionViewerActorLoad` loads the four files of an actor into the selected slot | none | `motionViewerSlotStep` moves the selected slot with RIGHT (next, wraps to 0) and LEFT (previous, wraps to 7) | `motionViewerSlotDrawName` prints the slot name or Empty and the current frame |
| Motion | `motionViewerMotionLoad` replaces the `.xap` motion of the selected slot | none | none | none |
| Blend start | `motionViewerSlotPlay` starts the slot actor: channel value 12.0, channel enabled, play mode applied, and the play mode stored as the id | `motionViewerSlotPlaySwapId` does the same and then swaps id and play mode | `motionViewerSlotAdvanceFrame` steps the frame index with RIGHT or LEFT inside the cycle | `motionViewerSlotDrawInfo` prints the ID, the play mode and the last frame |

START pressed toggles the hold flag of the actors and SELECT on repeat advances one frame, the same logic as the other scenes with other buttons. `motionViewerActorPadMove` moves the selected actor from the sticks. The right stick changes `offsetX` by 0.0003 times the stick value times the speed 5.0. The left stick is rotated by the camera yaw and changes `posX` and `posZ` by 0.0002 times the value times the speed. L1 held raises `posY` and L2 held lowers it by 0.002 times the speed.

The first three rows do not choose a file from a list. Each one calls `motionViewerRequestWindowInit` and then `motionViewerFileRequest` with the path in `gMotionViewerFilePath`. The text window block `gMotionViewerRequestRecord` holds a message area of 0x100 bytes at +0x10 and the function pointer of `xglFontDebugPrintf` at +0x118. `motionViewerFileRequest` copies the path into the file name block at +0x11C and sets the pending word at +0x0C to 1. It also clears the two halfwords at +0x21E and +0x220 of the block. It then runs `xglRenderIoBegin`, `xglSleep`, `xglRenderIoEnd` and `xglSleep`, so the system gives other code two frames to answer. The function returns -1 in every case. The callers continue only when the result is 1, so in this executable the three load rows never open a file. The shape of the block suggests that a tool on the development PC watched the pending word and wrote the chosen file name into the name block, and the executable has no such tool. If a name came back, the viewer formats `host0:/home/xeno/work/` plus the name and calls `motionViewerOpenSet`, `motionViewerOpenPxyTxy` or `motionViewerLoadMotion`.

```mermaid
sequenceDiagram
    participant M as motionViewerMenuRun
    participant R as motionViewerFileRequest
    participant B as request block
    participant H as host tool
    participant V as motionViewer loaders
    M->>R: path in gMotionViewerFilePath
    R->>B: copy path to +0x11C, set pending word to 1
    R->>R: IO begin, sleep, IO end, sleep
    R-->>M: returns -1
    Note over M: continues only when the result is 1
    H-->>B: would write the chosen name
    M->>V: motionViewerOpenSet and the others
```

### The motion viewer loaders

`src/main/MotionViewer.c` holds the loaders of the MOTION VIEWER menu. The CF LIGHT menu does not use them and has its own copies (next section). A view is an actor from `XenoActorAlloc` with four data pointers: the model at +0x504, the texture at +0x508, the skeleton header at +0x50C and the motion pack at +0x514. `motionViewerLoadFile(heapId, fileId)` asks `xglDebFileSize` for the size of the file, allocates the size plus 0x10 bytes from the heap with `RgHeapAllocById` (an allocation failure asserts) and reads the file with `xglDebFileRead`. An empty file returns 0. The model, texture and skeleton header go to heap 1 and the motion pack to heap 2. Both file functions are the stubs of section 5, so the loaders trap at the first file.

| Function | Job |
| --- | --- |
| `motionViewerOpenPxyTxy` | Opens the `.pxy` model and `.txy` texture of a name into a view slot. A missing extension or a failed load shows a message, and a failed load also releases the slot |
| `motionViewerOpenSet` | Opens `.pxy`, `.txy`, `.xhr` and `.xap`, copies the part of the name after the last slash into a base name and calls `XenoActorRebuildBuffers` |
| `motionViewerLoadMotion` | Replaces the `.xap` of the open view and sets its mode to 0 |
| `motionViewerFreeBuffers` | Frees the four blocks of a view and clears the fields |
| `motionViewerSetMessage` | Sets a message of up to 60 frames (0x3C) in a buffer |
| `motionViewerDrawMessage` | Counts the message down and draws it at (10, 400) in the colour 1060f0 while frames remain |
| `motionViewerNoOp` | The empty action of the launcher row MODEL VIEWER |

### The CF LIGHT menu

`cflLightTestMainLoop` in `src/main/CFLLightTest.c` is the CF LIGHT row. It is a second copy of the motion viewer with the same four rows, the same heaps, the same slot records and the same pad handling, but with its own copy of every helper. The loaders are `cflLightTestLoadFile`, `cflLightTestFreeBuffers`, `cflLightTestViewLoadPxyTxy`, `cflLightTestViewLoadAll` and `cflLightTestViewReloadXap`, the message line is `cflLightTestSetMessage` and `cflLightTestDrawMessage`, and the row handlers are `cflLightTestRequestWindowInit`, `cflLightTestFileRequest`, `cflLightTestMapLoad`, `cflLightTestMotionLoad`, `cflLightTestActorLoad`, `cflLightTestSlotStep`, `cflLightTestSlotPlay`, `cflLightTestSlotPlaySwapId`, `cflLightTestSlotAdvanceFrame`, `cflLightTestSlotDrawInfo`, `cflLightTestSlotDrawName` and `cflLightTestActorPadMove`. The copies keep their own Japanese messages ("PXYを選択してください", "please select a PXY file", and "PXYがありません", "there is no PXY file", for example).

Like the MOTION VIEWER it starts with the menu closed (`gCflLightTestMenuOpen` 0), uses the message window default `host0:/home/xeno/work/` and prints the info line "ID %3d -> NEXT %3d / %3d". The real differences are these.

| Point | MOTION VIEWER (`motionViewerMenu.c`) | CF LIGHT (`CFLLightTest.c`) |
| --- | --- | --- |
| Start | Heaps, pool, studio, no flag table | Fills the 256 bytes of `gCflLightTestPartFlags` with 1, calls `XenoActorReleaseAll` before the pool, calls `gifStateSetTimings(5, 0x80, 15)` |
| Each frame | No call of `pxyEnableFlag8` | Calls `pxyEnableFlag8` |
| Fixed slot | Drawn as loaded | Sets bit 0x40000000 in its state flags and applies the 256 object flags to its parts with `XenoActorSetPartFlags` |
| Full load | `motionViewerOpenSet` | `cflLightTestViewLoadAll`, which also sets bit 0x08000000 in the word at +0x90 of the new actor |
| Model and texture load | `motionViewerOpenPxyTxy`, no buffer rebuild | `cflLightTestViewLoadPxyTxy`, which calls `XenoActorRebuildBuffers` |
| Actor row load | `motionViewerActorLoad` | `cflLightTestActorLoad`, which also sets bit 0x1000 in the state flags of the actor after a load into slot 1 |

The three bits are drawing flags of the actor word at +0x90, described in [Actors](../libraries/actors.md). 0x40000000 fades parts by distance (`partAlpha`), 0x08000000 fades the model near the camera, and 0x1000 sets packet flag 0x8, which puts the model in the glow pass ([PXY](../libraries/pxy.md)). The 256 object flags are all 1, and `XenoActorSetPartFlags` copies them to the parts of the fixed slot. What a flag value of 1 does to a part is not shown by the menu code. The file request has the same -1 result, so this menu cannot load a file either.

## 8. The event viewer

The event viewer is the player of the real-time cut scenes. Its functions are in `src/main/EventViewer.c` and its content is described in [Cut scenes](../scripting/cutscenes.md). Two parts of the file are developer tools and are covered here. The first is the file lister `eventViewerFileMenu`, the EVENT VIEWER row. The second is the debug HUD `eventViewerDebugHud`.

### The file lister

`eventViewerFileMenu` reads the list file `evt\.flist` through `eventViewerLoadLineFile`. That function clears 0x19000 bytes at 0x1F97000, puts a table of 256 line pointers there and stores the lines in 128-byte rows from 0x1F97400. The pair CR LF ends a line and a lone LF is dropped. It returns the line count, or -1 when the read fails. The lister sets `gSubtitlesOption[0]` to 1 and runs a loop until the exit chord. Every pass ends with camera state 1, a cleared frame and the letterbox camera window (0, 28, 512, 348). The list shows 15 lines per page and a page label "%2d / %2d" at (10, 5), with the same four direction rules as the movie list.

CIRCLE or SQUARE pressed (the mask 0xA0) starts the selected event. The lister formats the path `evt\%s` from the line into a local buffer, but nothing reads that buffer afterwards. It sets the text buffer to 0xE00000 and the event heap to the region from 0xE00000 with the size 0x011B0000 (top 0x01FB0000), and initialises the pool for it. It reserves a sound work buffer for slot 1 and reduces the heap size by that amount. It then selects the disc drive mode with `xevSetMode`.

| Button state | Drive status |
| --- | --- |
| SQUARE pressed | 0x32 |
| L2 held (and SQUARE not pressed) | 0x13 |
| Otherwise | 0x12 |

Each value is a set of bits of the drive status word `gXevMode`. Bit 0x01 makes the items come from the packed item block (`xevResourceIndexResolve`) and shows "READ VCD" in the HUD. Bit 0x02 is tested by `eventViewerIsFinished` and bit 0x08 by `eventViewerCdPoll`. With bit 0x10 clear the run loop calls `exit(1)` when the event name differs. Bit 0x20 makes `xenoActorEventLoadEffectCd` and `xevResourceFileLoad` read effects and items from the disc instead of the files under `host0:/home/xeno/work/EV_EP3/VCD/`. So 0x32 (0x20, 0x10 and 0x02) plays from the disc, 0x13 (0x10, 0x02 and 0x01) uses the packed items, and 0x12 (0x10 and 0x02) reads everything from the host. The game itself sets the status to 1 for its event scenes (`src/main/gameScene.c`). The lister then draws a caption three times, with `xglSleep` between the draws. The caption shows the line text at (10, 30) and "NOW LOADING..." at (300, 350). It calls `eventViewerResetStart`, `eventViewerCdPoll` and `eventViewerRunEvent`, and the event plays. When it ends the lister returns to its list.

```mermaid
flowchart TD
    A["eventViewerFileMenu"] --> B["load evt\.flist<br/>split into 128-byte lines"]
    B --> C{"line count 0 or more"}
    C -- "no" --> Z["return"]
    C -- "yes" --> D["draw page of 15 lines<br/>move cursor with the direction repeat"]
    D --> E{"CIRCLE or SQUARE pressed"}
    E -- "no" --> F{"SELECT held and START pressed"}
    F -- "no" --> D
    F -- "yes" --> Y["release actors, restore camera window"]
    E -- "yes" --> G["set heap and sound buffer<br/>select drive status 0x32, 0x13 or 0x12"]
    G --> H["caption x3, eventViewerResetStart"]
    H --> I["eventViewerRunEvent(name)"]
    I --> D
```

### The live player

`eventViewerRunEvent` is called by two places. The lister calls it, and the script native behind the `event` command (`scriptEventPlay` in `src/main/scriptCommandNatives.c`) calls it with the text of the keyed entry after `xevAddModeBits(1)`. `src/main/gameScene.c` does not call the player itself. When the scene state is 4, `gameSetupSceneNatives` sets the drive status to 1 and calls `eventViewerResetStart` with the event state of the scene block and then `eventViewerCdPoll`, which prepares the event that a script then plays through the `event` native. So the player is the code path of the cut scenes of the game.

Before the loop the player checks the event name. Unless bit 0x10 of the drive status is set, the name passed in must equal buffer C of the event descriptor (`xenoActorEventGetBufferC`), the name stored by the last `eventViewerResetStart`. When the two differ it calls `exit(1)`. The three drive status values of the lister (0x12, 0x13 and 0x32) all have bit 0x10 set, so its events skip the check. Otherwise the player calls `eventViewerInit` (frame callback, effect reset, scene mode 2, sound slot 1 volume) and `eventViewerBoot`. Its frame loop calls `eventViewerRender`, an empty hook, `eventViewerPauseToggle`, `eventViewerFrameStep`, `XenoActorDoit`, `XenoActorDisp`, the effect frame update and `xglSleep`. START pressed flips the pause with the sound pause. The loop ends when `eventViewerIsFinished` reports that the disc is no longer reading, when SELECT, L1 and R1 are held and START is pressed (0x0800010C) or when the pause is on and TRIANGLE is pressed. The soft reset chord sets a flag with `gameAbortRequest` before it leaves. `eventViewerStop` waits for the disc, releases the actors and restores the lock, hold and exchange overrides. The event runtime is described in [Events](../scripting/events.md).

### The debug HUD

`eventViewerDebugHud` draws the numbers that the programmers of the cut scenes needed. It uses `debugDrawStringShadow` and so is not gated by the font debug bit. No function of the source calls the HUD, so it is not drawn. The lines are listed below.

| Position (x, y) | Text | Content |
| --- | --- | --- |
| (10, 2) | the name of the current event | Scale 1.7 and colour 0xFFF06060 |
| (10, 20) | CUT n | The current cut index from the event table, shown when it is 0 or more |
| (100, 2) | FRAME %4d / %4d | The current frame and the length of the current range |
| (100, 15) | DISP %3d / 30 | 30 minus an event status value |
| (250, 15) | TIME %2x/%2x/%2x | Frame divided by 1800, then (frame divided by 30) modulo 60, then frame modulo 30, each in BCD, so the clock runs at 30 frames per second |
| (330, 380) | LIGHT EVENT or LIGHT CF | Only while the exchange state is 2, chosen by a drive ready bit |
| (330, 395) | READ VCD or READ EV_EP3 | Which source the event reads, chosen by a drive status bit |
| (330, 410) | STREAM %6d Byte | The base of the current stream data |

The lower left block is drawn inside the same exchange state 2 branch and depends on a drive ready bit. With the bit set the HUD prints ALL, MAT and XEP lines in megabytes at (150, 380), (150, 395) and (150, 410). Without the bit it prints counts of objects, maps and effects at x 20 (ALL, OBJ, MAP and EFF at y 380 to 425) and memory lines MEM at x 150. The limit of the memory figures is 17.6875 MB. A line is drawn in red (0xFF0000FF) when the limit is less than the used amount plus 2 MB, in yellow (0xFF00FFFF) when it is less than the used amount plus 5 MB, and in white otherwise. At the top, at (100, 30), the HUD prints "WARNING BREAK CF MAP MEM" in red or "WARNING BREAK CF MEM" in yellow under the same two rules. CF names the map side of the data: the map models sit under `mdl\map\cf\` on the disc. What the two letters stand for is not known.

```mermaid
flowchart TD
    A["eventViewerDebugHud"] --> B["frame, CUT, TIME, DISP lines"]
    B --> C{"exchange state 2"}
    C -- "yes" --> D["LIGHT, READ, STREAM lines"]
    D --> E{"drive status low bit"}
    E -- "set" --> F["ALL, MAT, XEP in MB"]
    E -- "clear" --> G["ALL, OBJ, MAP, EFF counts<br/>MEM lines"]
    C -- "no" --> H["limit check"]
    F --> H
    G --> H
    H --> I{"17.6875 MB limit"}
    I -- "limit < used + 2" --> J["WARNING BREAK CF MAP MEM, red"]
    I -- "limit < used + 5" --> K["WARNING BREAK CF MEM, yellow"]
```

The event files are also loaded from the host folder in the item loader. `xevResourceListLoad` in `src/main/XenoActorEvent_ReadItem.c` reads the files of an event item list. It skips the files whose names start with `CM_` or `PS2`. When bit 0x10 of the drive status (`xevModeLooseFiles`) is clear, the disc is not the source and it prefixes each file name with `host0:/home/xeno/work/EV_EP3/VCD/`. The effect files that belong to events use `host0:/home/xeno/work/_particle/` the same way, and `xenoActorEventLoadEffectFile` then calls `testLoadFile`, the stubbed loader of section 5. The disc path is the one that works.

## 9. The narrated synopsis test

`narrEvCatPictureTest` in `src/main/NarrEv.c` is the NARR row of the launcher. The live part of the file plays the narrated synopses of the previous episodes. `narrEvPlayEpisode` is called from `src/main/dataMode.c` with the episode numbers 0, 1 and 3. The player works from text files under `mnu/pse/` such as `episode1.txt` and `episode2.txt` and draws the text onto the screen. The test is a small version of that machinery with two JPEG pictures of a cat and two Japanese sample texts.

The routine clears the screen with one GIF packet. It sets the frame register to the display buffer, sets a sprite primitive over the area of the picture and sends the packet. The sprite corners are given in the 12.4 fixed point of the GS: the first is the origin times 16 minus 8 in x and minus 9 in y, the second the origin times 16 plus 0x1FF8 in x and plus 0x1BF7 in y, which covers 512 by 448 pixels. It then clears the depth, resets the disc read job and reads `_prog/iwase/cat.jpg` with `narrEvReadFileBlocking`.

Each frame the test does four things.

1. A counter runs from 0 to 120. At 0 the first picture is read again and at 60 the second picture `_prog/iwase/cat2.jpg` is read, so the pictures alternate every 60 frames.
2. TRIANGLE pressed reads `cat.jpg` at once and CROSS pressed reads `cat2.jpg`.
3. `narrEvReadJobDecodeNext` decodes the next part of the picture that is being read, and `narrEvPushJobPicture` flushes the status.
4. The test types text. The counter `gNarrEvTypeCount` is the number of characters shown. The loop copies that many characters from the default text or the alternate text into a 256-byte buffer, a newline as one byte and every other character as two bytes of EUC. The buffer is drawn at (20, 30) with the style string `$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;`. The count rises by one per frame, and at 64 it resets to 0 and the other text is chosen. The two texts are an advertisement of the Calorie Mate food bar. The default text reads "最強の戦士に、/ 最強のサバイバルフード。" ("for the strongest warrior, the strongest survival food"). The alternate text reads "カロリーメイト / 生き抜きたいなら、食べることだ。/ ナレのテストです。" ("Calorie Mate. If you want to live through it, eat. This is a narration test.").

The exit chord is 0x08000100. The pictures are named in the folder `_prog/iwase`, which carries the same developer name as the host paths of section 5. The picture upload of the live player is `narrEvUploadPicture` and is not used by the test.

## 10. The heap viewer

The checked heap allocator `RgHeap` and its window viewer are in `src/main/heap_test.c`. The allocator is live. The actor system in `src/main/xenoActor.c` allocates its matrix sets and the local matrices of an actor from heap 5 with `RgHeapAllocById(5, size, file, line)` and frees them with `RgHeapFree`, and the motion viewer menus initialise heaps 0 to 2 for their loads. The window viewer and the dumps are leftovers.

### Heaps and blocks

`InstanceOfRgHeapById` returns the head of one of six heaps. The head records are 0x20 bytes apart and each heap starts with a static arena of 0x800 bytes that is set up on the first call, tracked by one flag word per id. `InitRgHeap(heap, memory, size)` can replace the arena. It clears the memory, turns it into a single free block that covers the whole size, clears the allocated chain and stores 0x100 as the map stride. The size must be a multiple of 16.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x00 | void * | top | Start of the arena |
| 0x04 | u32 | arenaSize | Bytes in the arena |
| 0x08 | RgHeapBlock * | freeHead | Head of the circular chain of free blocks |
| 0x0C | RgHeapBlock * | allocHead | Head of the circular chain of allocated blocks, 0 when none |
| 0x10 | int | mapStride | Row length and cell size of the heap map, 0x100 by default |

Every block starts with a header of 0x40 bytes that sits right before the payload.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x00 | RgHeapBlock * | chainPrev | Previous block of the chain that owns the block |
| 0x04 | RgHeapBlock * | chainNext | Next block of that chain |
| 0x08 | u32 | blockLength | Size of the block including the header |
| 0x0C | u16 | mark | Set while the block is allocated |
| 0x0E | u16 | line | Source line of the allocating call |
| 0x10 | char[32] | module | Byte 0 is the owning heap id, bytes 1 to 30 hold the source file name, byte 31 is 0 |
| 0x30 | u8[16] | magic | A 15-byte stamp and a terminator, checked on every free |

```text
 arena (top)                                                         top + arenaSize
 +------------+----------------+------------+----------------+-----------------------+
 | header 0x40| payload (n*64) | header 0x40| payload        | free block ...        |
 +------------+----------------+------------+----------------+-----------------------+
   block A (allocated chain)      block B (allocated chain)     free chain
   payload address = block + 0x40, always a multiple of 16
```

The magic stamp is the first 15 characters of the text `gAMe sHoW 2001.10.15`, which the code reads from a string constant. The stamp lets `RgHeapFree` tell a destroyed block from one that was never allocated.

### Allocation and free

`RgHeapAllocById` rounds the request up to a multiple of 64 and adds the header size to get the block size. It walks the circular free chain once and remembers the smallest block that is large enough, which is a best fit. When the leftover of the chosen block is at least 65 bytes it splits the block and inserts the remainder in the free chain. Otherwise the block is used whole. The block is taken out of the free chain, marked, stamped with the file name (from byte 1 on), the line and the stamp, tagged with the heap id in byte 0 and linked into the allocated chain. The payload address is checked to be aligned to 16. A request for 0 bytes prints a message and a full heap prints "there is no heap for allocation". When no free block fits, the function dumps the heap and prints "too big size (n) of allocation".

`RgHeapFree` finds the heap from the id in the header. It prints a message for a null payload, for a block that is already free and for a block with a wrong stamp. It unlinks the block from the allocated chain and puts it back in the free chain in address order. It then folds every block that ends where the next one starts into one block, in a single pass over the chain.

```mermaid
flowchart TD
    A["RgHeapAllocById(id, bytes, file, line)"] --> B["size = round up to 64 + 0x40"]
    B --> C["walk the free chain once:<br/>keep the smallest block that fits"]
    C --> D{"a block fits"}
    D -- "no" --> E["dump heap, print too big size, return 0"]
    D -- "yes" --> F{"leftover at least 65 bytes"}
    F -- "yes" --> G["split: remainder joins the free chain"]
    F -- "no" --> H["use the whole block"]
    G --> I["unlink from the free chain<br/>mark, stamp, file, line, heap id"]
    H --> I
    I --> J["link into the allocated chain"]
    J --> K["return block + 0x40"]
```

The error routine `_Error` prints "-------- Heap Assert %s ---------" (with no argument for the `%s`), the failed expression with its file and line, the heap head and a dump labelled "heap-dump", or "heap = NIL" when there is no heap, and then spins forever in an empty loop. Its callers pass the file name `test.euc.c` with line numbers such as 149, 227 and 309, so the heap was once part of the same source file as the test loader. The dump functions use `printf`. `RgHeapDump_sub` prints "HEAD DUMP", the free chain (address, size in hexadecimal and decimal, next pointer) and the allocated chain with the file and line of every block. `RgHeapDumpBlock` prints the links, size, mark and site of one payload, `RgHeapDumpById` formats "heapId n" and dumps one heap, and `RgHeapIsInSelf` tests whether an address lies in the arena.

### The windows

The viewer builds windows with a window system whose functions (`testWindowCreate`, `testWindowAddRow`, `testWindowFindByName`, `testWindowDrawLine`, `testWindowGetInfo`, `testWindowSetColumnTable` and others) have no source. The symbol list places them at overlay addresses (`testWindowCreate` at 0x00A89400, `testWindowSetColumnTable` at 0x00A890F8), and the source only calls them. A window is created from a parameter block with a position, a size and a 32-byte name, and gets rows copied from 0xA0-byte templates that hold two callbacks, a name pointer, a line pointer and a window callback. Three windows exist.

| Window | Function | Content |
| --- | --- | --- |
| Memory (overview) | `heapOverviewWindowOpen` | One row for each of the six heaps. The rows are named Memory 0 to Memory 3, System and Matrix layout status |
| One heap | `heapWindowCreate` | A map of the heap in a window at (100, 80) of 256 by 300. The heap id comes from the user data of the parent window and must be below 6, else `assertFailed` reports "nId>=0 && nId < HEAP_MAX". The pad doubles the map stride with TRIANGLE (0x10) and halves it with SQUARE (0x80) through `heapWindowMapZoom`, kept between 1 and 0x10000 |
| Memory allocation position | `heapWindowOpen` | One row per allocated block of heap 0, with the file name and the line. `heapWindowAddAllocRows` fills the rows and `heapWindowRefresh` rebuilds them |

The window titles are Japanese strings. `heapWindowPaintMap` paints the map. The arena is drawn first in colour 0x80000080 as rows of `mapStride` cells, each cell standing for `mapStride` bytes, and each row is scaled to 256 pixels. Every block of the allocated chain is then drawn over it in colour 0x80008080, split into one run per map row. The allocation window at (10, 120) with the size 480 by 200 is rebuilt by a refresh callback that clears its rows and adds one row per allocated block of heap 0. The callbacks of these windows are installed by row templates. `heapOverviewMenuColumnTable` opens the overview, `heapOverviewWindowColumnTable` opens the allocation window, `heapOverviewRowTemplate` opens one heap window per row and `heapWindowRowTemplate` carries the pad and paint callbacks of the map. `heapOverviewMenuAttach` in `src/main/screenMonitor.c` attaches the first one to a window with `testWindowSetColumnTable`, and nothing in the source calls `heapOverviewMenuAttach`. After it builds the overview, `heapOverviewWindowOpen` also calls a function at the overlay address 0x00AB46E8 with the text "window close not %d".

```mermaid
flowchart TD
    A["heapOverviewMenuAttach(window)<br/>no caller"] --> B["heapOverviewMenuColumnTable<br/>row: Memory"]
    B --> C["heapOverviewWindowOpen<br/>window at (100, 100), 200 x 140"]
    C --> D["six rows: Memory 0 to 3,<br/>System, Matrix"]
    C --> E["column: Memory allocation position"]
    D --> F["heapWindowCreate<br/>map of one heap"]
    F --> G["heapWindowMapZoom<br/>TRIANGLE doubles, SQUARE halves"]
    F --> H["heapWindowPaintMap"]
    E --> I["heapWindowOpen<br/>one row per block of heap 0"]
    I --> J["heapWindowRefresh"]
```

## 11. The screen position setup

`monitorSetupRun` in `src/main/screenMonitor.c` is part of the shipped game. It is the screen adjustment that the main menu and the save screen offer. It keeps an offset in x and y and a level in three fields of `gSaveImage` (`screenOffsetX`, `screenOffsetY` and `screenLevel`).

The argument selects the mode.

| Argument | Mode |
| --- | --- |
| 0 (`MONITOR_APPLY_SAVED`) | Applies the saved offsets and level and returns. The movie player (`src/main/game_movie.c`) and the save screen (`src/main/saveScreen.c`) call it this way |
| 1 (`MONITOR_RESET`) | Applies the default display and zeroes the three values. The save and load menu calls it from the reset entry of its option page |
| A buffer | Loads `mnu\monitor.bin` into the buffer and runs the adjust loop with that picture. The main menu (`src/main/mainMenu.c`, entry 4 of its list) and the save screen (`src/main/saveScreen.c`, entry 4 of its file table) call it this way |

Both callers take the buffer of 0x2800 bytes from `memPoolAlloc` and free it with `memPoolFree` afterwards. The setup builds the default display environment with `sceGsSetDefDispEnv` for 640 by 448 at 16 bits. With progressive mode on it adds 0x10 to the DY field. The DISPLAY register of the environment holds DX in bits 0 to 11 and DY in bits 12 to 22. One step in x moves DX by 5 units and one step in y moves DY by one unit. The steps are limited to -20 to 20, and the level to -64 to 63.

The loop reads the pad each frame.

| Input | Effect |
| --- | --- |
| LEFT and RIGHT | From 0 the first press moves to -1 or +1, then the direction repeat moves one step at a time |
| UP and DOWN | The same rule for y |
| SQUARE pressed | Sets x, y and level to 0 and plays the decide sound |
| CROSS pressed | Restores the saved values, plays the cancel sound and leaves |
| CIRCLE pressed | Plays the decide sound and leaves with the new values |
| SELECT, L1 and R1 held and START pressed | Restores the saved values, sets the SEF flag bit 26 and leaves |

A move sound plays when a value changes while a direction, L1 or R1 is held. The loop contains no input that changes the level apart from SQUARE and CROSS, although L1 and R1 count in the move sound test. Each frame the new offsets are written into the DISPLAY register of `xglRenderDispEnvBlock` and `monitorBrightnessStore` writes the level into the fade byte of the render state block (twice the level minus 0x80 for a level of 0 or more, the level minus 0x80 below 0). `monitorSetupDraw` draws the screen of the loop. It sends the packet data that sits in the loaded picture buffer and prints five messages from the message table (ids 0x140, 0x1E, 0x142, 0x143 and 0x144).
The file holds three more small functions, and none of them has a caller in the source. `monitorApplyOffset(dxStep, dyStep)` rebuilds the DISPLAY register from the default environment with DX moved by 5 times `dxStep` and DY by `dyStep`, the same arithmetic as the loop without the level. `heapOverviewMenuAttach` attaches the heap overview row table of section 10 to a window. `testOverlayEntryCall(menuIndex)` calls `testOverlayMenuOpen(menuIndex, 0, 0, 0, 0)`, a function at the overlay address 0x00A810F8 that has no source. The display functions are described in [Rendering](../architecture/rendering.md).

```mermaid
stateDiagram-v2
    [*] --> Setup: monitorSetupRun(buffer)
    Setup --> Adjust: load mnu\monitor.bin
    Adjust --> Adjust: direction press or repeat, SQUARE
    Adjust --> Done: CIRCLE (keep new values)
    Adjust --> Done: CROSS (restore saved values)
    Adjust --> Done: SELECT+L1+R1+START (restore, set SEF bit 26)
    Done --> [*]
```

## 12. NAKAJIMA_TEST, the battle HUD bench

`src/main/battleHudBench.c` holds a test bench for the battle screen layer that is named after its banner, `*** NAKAJIMA_TEST ***`. It drives the scene layer that draws the battle HUD ([Battle HUD](battle-hud.md) describes that layer) with hand made values. `sceneBattleHudBenchRun` in `src/main/hudScene.c` is the entry. It installs `battleHudBenchOpen` as the render callback, then loops calling the callback, `databaseReturnFalse` and `databaseNoop`, and `xglSleep` until the callback returns a non-zero value. No function of the source calls `sceneBattleHudBenchRun`.

### The step menu

`battleHudBenchOpen` clears the frame, sets the background colour to 64, 64 and 64, installs `battleHudBenchStepMenu` and zeroes the cursor and the status. The step menu lists three labels, EventViewer Test, Battle test Robo and Exit. UP and DOWN on repeat move the cursor with wrapping. CIRCLE pressed sets the status to 1 and CROSS pressed sets it to 2. Once a status is set the callback becomes `battleHudBenchStepSelect`. With status 2 (CROSS) it returns 1 at once and the test ends. With status 1 (CIRCLE) it installs the handler of the selected step from `gBattleHudBenchStepTable` as the render callback, and a step with no handler ends the test. The labels are drawn from `gBattleHudBenchStepNames` in 36-byte rows, so row i of the labels and record i of the table go together.

| Row | Label | Handler |
| --- | --- | --- |
| 0 | EventViewer Test | `dataModeRunFromDebugMenu` of `src/main/dataMode.c`, which runs one step of `dataModeStateMachine` and returns to `battleHudBenchOpen` when that step reports a non-zero result |
| 1 | Battle test Robo | `battleHudBenchSetup`, the HUD bench below |
| 2 | Exit | none, the test ends |

The screen shows the banner at the top and the hint "×ボタンでもExit" ("Exit also works with the cross button") at (400, 420), which matches the status 2 path.

```mermaid
flowchart TD
    A["battleHudBenchStepMenu<br/>UP and DOWN move the cursor"] --> B{"button"}
    B -- "CROSS, status 2" --> X["battleHudBenchStepSelect returns 1<br/>test ends"]
    B -- "CIRCLE, status 1" --> C{"row"}
    C -- "0 EventViewer Test" --> D["dataModeRunFromDebugMenu<br/>one dataModeStateMachine step"]
    C -- "1 Battle test Robo" --> E["battleHudBenchSetup"]
    C -- "2 Exit" --> X
    D -- "non-zero result" --> F["battleHudBenchOpen"]
```

### The bench setup

`battleHudBenchSetup` prepares the battle HUD. It sets a grey background (80, 80, 80) and fills four E.S. slots (`gEsSlots`) with fixed values.

| Slot | Name text | Max HP | HP | Max EP | EP | Attack | Defence |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | E.S.Reuben | 99999 | 99999 | 999 | 999 | 50 | 100 |
| 1 | E.S.Asher | 9999 | 99999 | 99 | 999 | 170 | 200 |
| 2 | E.S.Zebulun | 999 | 99999 | 9 | 999 | 270 | 300 |
| 3 | E.S.Reuben | 99999 | 99999 | 999 | 999 | 30 | 100 |

The slot names come from a table of six pointers (Reuben, Asher, Zebulun, Reuben, Crescens and a null end), so the fourth slot repeats the first name. The file also holds the text of the name Crescens, which no slot uses. The HP of slots 1 and 2 is larger than their maximum, a value that the bench does not correct. Slot 2 also has a flag set. The setup then enters the scene (`sceneEnter`), appends seven calls of mode A to the pack, stores the value prefix, applies the four slot records to the scene slots 1, 2, 3 and 5, sets eight flags of the plane ring, sets the published count to 13, selects slot 1, builds a ring record (count 10, mode 2, position 29144 and 30776, size 1600 by 800) and copies an entry template of 72 bytes. It calls `hudResetSceneGroupsAndDamageNumbers`, `counterBoxReset` and `mainSequenceStart` and installs `battleHudBenchFrame` as the render callback.

Each frame `battleHudBenchFrame` runs the input step, reads the current pack field, rebuilds the plane ring, appends the mode A calls, applies the slot records again, marks slot `gBattleHudBenchSlotIndex` as used, runs `mainFrameUpdate`, sets the voice origin to (100, 200) and switches to `battleHudBenchExit` when the state word is not 0. The exit step clears the game loop hooks, resets the frame and the colours and then either reopens the step menu (state 1) or ends the test (state 2).

### Input

| Input | Action |
| --- | --- |
| UP and DOWN on repeat | Move the menu row 0 to 3 without wrapping, with a pack update for each |
| LEFT and RIGHT on repeat | Move the slot index 0 to 10 without wrapping |
| CIRCLE pressed alone | Runs the action of the current pack field (cases 1 to 7), or advances the voice text while a voice is enabled |
| CROSS pressed alone | `mainActorPrepare` and clears a reset word |
| TRIANGLE pressed alone | Starts the voice text, initialises the plane block, sets the layout text and flushes entry code 2 |
| SQUARE pressed alone | Initialises the plane block and commits the entry step |
| START pressed alone | Sets the state to 1, which reopens the step menu |
| R2 pressed | Clears the entry of the selected slot |
| L2 pressed | Stores the value prefix again and resets the systems |
| L1 pressed | Flushes a record list with one record of type 132 and id 13 |
| SQUARE or CIRCLE on group repeat | `commandListFlushCurrent` and `commandListFinishCurrent` |
| L1, L2, R1, R2, SELECT and START held | Sets the state to 2, which ends the test |

The bench carries the labels of the battle menu with their Japanese descriptions as text data. The commands are Leave (leaves the battle), Tactics (changes the tactics), Weapon change, Charge (opens the energy cost window), Item (opens the item window), Anima awakening (opens the special move window), Attack (a normal attack), Back, Special, Shoot and Melee. A series of numbered labels Back 30, Special 29, Shoot 28, Melee 27 and so on down to Melee 0 fills the test rows. The entry template also holds the command names Order, Defend, Annihilate and Alert, the name REUBEN and a test message record for ASHER. [Battle HUD](battle-hud.md) describes how the live battle menu uses the same kinds of strings.

```mermaid
flowchart TD
    A["sceneBattleHudBenchRun"] --> B["battleHudBenchOpen"]
    B --> C["battleHudBenchStepMenu<br/>3 labels"]
    C -- "CIRCLE" --> D["battleHudBenchStepSelect<br/>install the handler of the step"]
    C -- "CROSS" --> I
    D --> E["battleHudBenchSetup<br/>4 E.S. slots, plane ring, pack"]
    E --> F["battleHudBenchFrame<br/>input, slots, mainFrameUpdate"]
    F --> G{"state word"}
    G -- "0" --> F
    G -- "1 or 2" --> H["battleHudBenchExit"]
    H -- "state 1" --> B
    H -- "state 2" --> I["return 1, test ends"]
```

## 13. The battle test bench of overlay 2

`src/ov02/test.c` holds the main loop of a bench that starts the real battle code with chosen options. It has 26 functions: `battleBenchInit`, `battleBenchMainLoop`, `battleBenchExit` and 23 helpers. Its only caller is `debugPrintTestBanner` in `src/main/idModule.c`, which prints "KomatsuTest" and jumps to it, and nothing calls `debugPrintTestBanner` ([section 2](#2-what-can-be-reached)). The strings `DebugInit()`, `DebugExit::XenoActorDestroy()` and `Loop:%d(W:%d L:%d)` are logged with `debugLogSourcePosition` and show the names of the original routines. The battle engine is described in [Battle engine](battle-engine.md) and the E.S. battles in [E.S. battles](es-battle.md).

### Start-up and shutdown

`battleBenchInit` initialises the pool at 0x00E00000 with 0x01200000 bytes, clears the disc queue and calls `battleStudiosCamerasReset`. That helper resets four studios with their cameras (camera state 2 on pad port 0 for the main and the second camera of each studio). It then sets camera 0 to state 4 at y 2.0 and z 6.0 with a field of view of 0.8726647 radians (50 degrees). That last call comes after the loop has selected studio 3, so whether the camera belongs to studio 0 or to studio 3 depends on how `xglStudioGetCamera2` picks the studio. It enables culling, resets the effect system, sets the monster value 38, initialises the battle and the script image blocks, the natives, the camera module and the background music, and sets up sound work memory. The default formation is fixed. The party entries are 13, 16 and 15 and the enemy entries are 134, 137 and 131. The thread flags are set to 1, the thread mode to 0 and the first roster index to 1.

`battleBenchExit` logs the exit, converts a frame count (`roboBattleFrameCountGet`) into hours, minutes and seconds at 30 frames per second without using the result, clears the thread flags and the hold block, releases the actors, disables culling, stops sound slot 0 and frees the sound work block.

### The twelve option menus

The loop uses text blocks with a title, a list of rows (a text and an id), the selected row and two callbacks. All blocks use `ringCursorMove` as the exit callback. Each pass copies the id of the selected row of eleven blocks: nine go into the startup block (seven stage words and two armed trigger words), and Cursor memory and Subtitles go into bytes 70 and 63 of the saved option block `gSaveImage`. The twelfth block (Control) is read inside `battleBenchOptionsApply`. The PC +1 block starts with row 1 (OFF) selected.

| Menu | Rows (id) | Stored in |
| --- | --- | --- |
| Hit | Normal (0), Forced guard (2), Forced evasion (3) | stage 2 |
| Main loop | Result screen off (0), Aging, fully automatic with no result screen (1), Result screen on (2) | stage 0 |
| Link occurrence rate | Normal (0), Link always occurs (1) | stage 1 |
| MVS selection | Normal (0), First of each category (1), Last of each category (2) | stage 6 |
| Full HP at start | ON (1), OFF (0) | armed trigger word 1 |
| PC +1 | ON except aging, only with 3 deployed (1), OFF (0) | armed trigger word 2 |
| Encounter | Normal (0), PC took the first strike (1), PC took the rear position (2), EN took the rear position (3) | stage 3 |
| Anima awakening | Normal (0), Anima festival, always max and unlimited special attacks (1) | stage 4 |
| Enemy add | None (0), 1 (1), 2 (2), 3 (3), 4 (4) | stage 5 |
| Cursor memory | ON (0), OFF (1) | byte 70 of the aged entry block |
| Subtitles | ON (1), OFF (0) | byte 63 of the aged entry block |
| Control | Normal (0), Control allies (1), All controlled (2), All on alert (3) | read by `battleBenchOptionsApply` |

The startup block is laid out as a word for the sound work memory, a word, three hold words at +0x08, eight startup stage words at +0x14 and five armed trigger words at +0x34. The armed trigger words start as {0, 1, 0, 0, 0}. The three hold words count the battles: hold 0 counts every pass, hold 1 the passes that ended with the resume action 1 (a win) and hold 2 those that ended with 2 (a loss). They are the three numbers of the log line `Loop:%d(W:%d L:%d)`. The hold block `gBattleBenchState` starts at +0x08, so the hold index n is the word at +0x08 plus 4 times n. This is why the code reads the same words under two names. The Encounter stage is hold word 6, the Hit stage hold word 5, the Anima stage hold word 7, the Main loop stage hold word 3, the Full HP word hold word 12 and the PC +1 word hold word 13.

```mermaid
flowchart TD
    A["battleBenchMainLoop"] --> B["battleBenchInit<br/>pool, studios, default formation"]
    B --> C["colour and log line<br/>Loop:n (W:n L:n)"]
    C --> D["bgm, se and battle state reset"]
    D --> E{"hold word 3 differs from 1<br/>and battleAlwaysTrue is 0"}
    E -- "yes" --> X["battleShutdown, battleBenchExit"]
    E -- "no" --> F["copy the selected id of each menu<br/>into stage, armed and aged entry words"]
    F --> G["poolBlockWalkReport<br/>battleStartupRosterUpdate"]
    G --> H["roboBattleStartup<br/>battleBenchOptionsApply"]
    H --> I["roboBattleMainLoop"]
    I --> J["battleShutdown, xglSleep<br/>roboRunStartupRequests"]
    J --> K["entryQueueFlushSelected(1)<br/>soundSlotStop(0)<br/>battleBenchResidentReload"]
    K --> L["count the outcome<br/>hold 1 for W, hold 2 for L, hold 0 always"]
    L --> C
```

### What the options do

`battleStartupRosterUpdate` reads the Encounter stage. Stage 1 sets the thread flags to 9, stage 2 sets the thread mode to 2 and stage 3 sets it to 3. Unless the Main loop word is 1 or the PC +1 word is 0, and when the roster has exactly three entries, it adds each missing id from 13 to 16, so the roster grows to the four player characters.

`battleBenchOptionsApply` runs once after the battle starts. It prints the Hit menu title and the selected row when the Hit stage is set. Over the 13 battle units that have a handle it applies the following.

| Condition | Effect on every unit |
| --- | --- |
| Full HP word is not 0 | HP and EP are set to their maximum and the current points are cleared |
| Anima stage is 1 | A flag (0x40000) is set and the current points are set to the cost of the current mode |
| Main loop word is 1 | The control word at +0x8E of the stats is cleared and flag 0x100000 is set, then the function returns. This is the fully automatic aging mode |
| Control row 0 | The first unit found gets the control word 3 and the others get 0 |
| Control row 1 | The first four units get 3 |
| Control row 2 | Every unit gets 3 |
| Control row 3 | Every unit gets 0 and flag 0x100000 is set |

The helpers `battleBenchUnitsHpToOne` (sets every unit with at least 2 HP to 1 HP and publishes the entry records) and `roboUnitsRefreshActors` (posts the reset events and status effects and calls `battleAlwaysReady`) are small tests that nothing in the source calls. `roboCurrentUnitDisplacementClear` and `roboCurrentUnitDisplacementSetFixed` clear or set to 30 the three offsets of the primary slot of the current unit. `battleBenchCameraHoldToggle` toggles the camera hold and sets the camera state to 4 on release, `studioToggleSceneHold` toggles the scene hold, `battleBenchSoundStop` stops sound slot 0 and `studioTimerSampleAverage` averages eight timing samples, each step halving the running sum. It increments a timer count and stores the average in the startup block when bit 3 of the old count is set. None of these six functions has a caller, and neither have `battleUnitsCheckAndSendTiming`, `battleBenchRoundStart`, `fixedListAddUnique`, `battleHookNoop`, `battleBenchSlotNoop` and the empty `studio` hooks. `roboRunStartupRequests` runs when the startup stage word is 2. It loads the three robo startup files with the keys 0x09010001, 0x09010002 and 0x09000004 into the pool, waits for the reads, runs state block 1 once and frees the blocks. It frees the handle of the first file twice and never frees the second one. `battleBenchResidentReload` reloads the scene mode file and the base block and waits for the reads, and the menu text for it reads "reload resident resources". `fixedListAppend` and `fixedListAddUnique` keep a list of at most 16 entries and assert when it is full.

## 14. The battle debug camera

`debugCameraUpdate` in `src/ov02/debug_camera.c` lets the pad steer the battle camera. It copies the pad record of port 0, sets the camera state to 2 and handles two buttons itself. TRIANGLE pressed wraps the yaw into the range 0 to 2 pi and snaps it to the nearest multiple of 30 degrees (pi over 6), using a tolerance of 15 degrees. SQUARE pressed sets the pitch to 0. The function sets the focus distance to 12.0, removes the buttons R2, R1, TRIANGLE, CIRCLE, CROSS and SQUARE from the held, pressed and repeated halfwords, gives the camera pad port 1 and passes the rest, with both sticks, to `sdvSetCameraPadOverride`. The sticks and the remaining buttons then move the camera as for any camera on that port.

The only caller is `battleCameraShotDebugPoll` in `src/ov02/battle_camera_shot.c`. When `gBattleCameraShotDebugRequest` is not 0 it calls the debug camera and marks the trigger active, and `battleCameraShotUpdate` then skips one update step. The request word is the first of the five armed trigger words of the startup block. `battleCameraShotReset` clears it, and `battleBenchMainLoop` writes only the second and the third word, so the request is never set by the source.

The file holds two more helpers. `cameraYawOpposite` returns the yaw of camera 0 plus pi, and the battle code in `robo_battle.c` uses it, so it is live. `cameraModeNameGet` returns the name of the camera entry at `gCameraModeIndex` from a table of 28 names, and `cameraModeIndexGet` returns the index. No file of the source defines or writes `gCameraModeIndex`. The names are NOCTRL, MENU, FAR_MOVE, NEAR_MOVE, STEPIN, NEXTTARGET_SHOT, NEXTTARGET_BLOW, SHOT_START, UP_SHOT_START, BLOW_START, DIRECT_SHOT_START, ALL_START, COMBINATION_BLOW_START, COMBINATION_SHOT_START, ANIMA, SPECIAL, ITEM_SELECT, ITEM_TARGET_SELECT, ITEM_ANALYZE_SELECT, ITEM_USE, ITEM_USE_TARGET, ITEM_USE_TARGET_ALL, CHARGE, PC_DEAD, START, WIN, LOSE and ESCAPE. They are most likely the camera modes of the battle commands. No function of the source calls the two entry functions. [Cameras](cameras.md) describes the camera system.

## 15. What remains reachable

The code of this page falls into three groups.

| Group | Content | Status in this executable |
| --- | --- | --- |
| Live | `monitorSetupRun`, the event player `eventViewerRunEvent` and its helpers, the synopsis player, `RgHeapAllocById` and `RgHeapFree`, `gifStateClearModeHook`, `cameraYawOpposite` | Used by the game |
| Not reachable | `debugTestMenuMain` and every scene of the launcher, `debugMenuLoop` through `gameLoopDebugPadUpdate`, `battleBenchMainLoop` through `debugPrintTestBanner`, `sceneBattleHudBenchRun`, `gameLoopDrawProfile`, `eventViewerDebugHud` | No code calls them. Three of them have their address in the unread `OV01` table described in [section 2](#2-what-can-be-reached), the rest nowhere |
| Stopped by a stub | Every scene that calls `testLoadFile`, and the loaders of the MOTION VIEWER and CF LIGHT menus, which call `xglDebFileSize` | They print a message and execute `DEBUG_BREAK` on the first file |

Output is a second barrier. All debug prints that go through `xglFontDebugPrintf` need font flag bit 0x2, which `xglFontSetFlags` cannot set. The launcher, the movie list, the event lister and the monitor setup use the line printer and would draw. The hex dump, the heap dumps, the vector printers and the "CF3:" printers write to the host console only.

The names in the host paths show where the test data lived. The folder `iwase` holds the models and motions of the Blend, Culling, Scis, Xst, Glow and Water scenes. The folder `xst_test` holds the Xst files of `gaignunH01` and `jrH01`. The folder `EP3` holds `C3jr00` and `C3ziggy00`. The map `E2_MOM04_EVA` and the names `E2_KML02`, `E2_SUI02` and `E3_SYU08` carry the prefixes of the maps of the earlier episodes. The folder `_prog/zaku/cf` holds the Zaku, Gundam and Amuro models of the Gtest scenes, and `_prog/iwase` the cat pictures. The paths `host0:/home/xeno/work/EV_EP3/VCD/` and `host0:/home/xeno/work/_particle/` appear in the event item loader. Assert messages name the original source files with the ending `.euc.c`, for example `BlendTest.euc.c`, `CullingTest.euc.c`, `XstAnimTest.euc.c`, `ScisTest.euc.c`, `Gtest.euc.c`, `glow.euc.c`, `TiWater.euc.c` and `test.euc.c`. These names show that the test programs were separate small files of the development team, each with an assert text that matches its asset loads.

The channel test program and its cue channels are described in [Test menu](test-menu.md). The sound effect testers of section 3 are described together with the sound driver in [Audio](../architecture/audio.md).
