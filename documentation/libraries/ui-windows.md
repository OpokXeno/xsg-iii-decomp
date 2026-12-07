# Windows, balloons and menu widgets

Xenosaga Episode III shows its text in a small family of windows that all share one record, the **text step** (`TextStep`, 0xB0 bytes). The dialogue band across the bottom of the field screen, the speech balloons that float over people, the two event windows of scripted conversations with their face pictures, the thought and system boxes, the item notice in the corner and the balloons of the `OV04` minigame are all text steps. A text step lays out its text, reveals it a few characters at a time with a short fade on every new character, waits for the player at the end of each page, opens and closes with an animation and draws its own frame. Words marked as keywords get a highlighted label of their own, and button names in the text are replaced by button pictures.

The menu screens use a second, simpler set of widgets that draw through the font queue. A **paged table** holds the entries of a menu list, its cursor and its scroll position, and turns pad input into cursor moves, sounds and a confirm or cancel result. A **frame sheet** draws the grid of boxes and lines a list sits in. The **help line** shows a one-line explanation at the bottom of the screen, the **key guide** lists the buttons that do something, and a **Yes/No prompt** asks a question. The main menu, the save screen, the shop and the other full-screen menus are built from these pieces.

The script side of the message windows (the `talk` and `extalk` natives, the message block and the selection box) is described on [Events, places and field messages](../scripting/events.md#talking-to-the-player). Letters, fonts and the `$` control strings inside the texts belong to [Fonts and text](fonts-and-text.md). This page covers the windows themselves and the menu widgets.

[← Back to the overview](../README.md)

## Contents

- [Source files](#source-files)
- [Two families of widgets](#two-families-of-widgets)
- [The text step record](#the-text-step-record)
- [Kinds of message window](#kinds-of-message-window)
- [One frame of the message windows](#one-frame-of-the-message-windows)
- [The state machine of a text step](#the-state-machine-of-a-text-step)
- [Setting up and laying out a window](#setting-up-and-laying-out-a-window)
- [The text markup of a message](#the-text-markup-of-a-message)
- [The reveal](#the-reveal)
- [Pages, input and the end of a message](#pages-input-and-the-end-of-a-message)
- [Changing the number of rows](#changing-the-number-of-rows)
- [Building the text packets](#building-the-text-packets)
- [Drawing a screen window](#drawing-a-screen-window)
- [The deferred call queue](#the-deferred-call-queue)
- [Drawing a balloon through the work page](#drawing-a-balloon-through-the-work-page)
- [The balloon frame and its tail](#the-balloon-frame-and-its-tail)
- [Button pictures in the text](#button-pictures-in-the-text)
- [Keywords and follow slots](#keywords-and-follow-slots)
- [Balloons over people](#balloons-over-people)
- [Face pictures](#face-pictures)
- [Paged tables](#paged-tables)
- [Frame sheets](#frame-sheets)
- [The help line](#the-help-line)
- [The key guide](#the-key-guide)
- [The Yes/No prompt](#the-yesno-prompt)
- [The save file list scroll bar](#the-save-file-list-scroll-bar)
- [Party rosters and the new game reset](#party-rosters-and-the-new-game-reset)
- [Resets and start-up](#resets-and-start-up)

## Source files

All files are in `src/main/`, and the table says what each file holds. Headers of the same name exist in `include/main/` for `textStep`, `textStepState`, `buttonPicture`, `textPacketList`, `textStepRows`, `balloonCompositor`, `keywordLabel`, `facePicture`, `windowFrame`, `keyGuide`, `pagedTable`, `sheetFrame`, `helpLine` and `partyRoster`.

| File | Contents |
| --- | --- |
| `src/main/textStep.c` | The text step record: defaults, setup, layout, the per-frame update entry, the visibility test, the choice between the screen path and the balloon path when drawing, the page cursor, the label and the advance of the reveal |
| `src/main/textStepState.c` | The per-frame state machine of a text step (`textStepStateUpdate`): the open and close timer, the row change animation, the hold countdown, page ends, pad input, skipping and the end of a message. Its `TextTag` struct is a second view of the text step |
| `src/main/buttonPicture.c` | The table of 20 **button pictures** placed in the text (`gButtonPictureTable`), their drawing, and a helper that places a point at a distance and two angles from another point |
| `src/main/textPacketList.c` | Turns the list of keywords and button names met by the reveal into follow slot activations and button pictures |
| `src/main/textStepRows.c` | Measures the last line of a text range, starts the row change of a text step (`textStepSetRows`) and computes a rectangle centre |
| `src/main/textPacketWrite.c` | The markup reader: builds the font packet of a text range, the label packet and the marked lines of a selection box, runs the reveal (`packetSpanAdvance`, `textScanTags`) with its speed table, and holds small text scanning helpers |
| `src/main/balloonCompositor.c` | Draws a speech balloon: the balloon is first drawn into a work page of video memory and then pasted onto the screen at its place and size, with its opening animations and its flash |
| `src/main/keywordLabel.c` | The 8 **follow slots** that show the keywords of a text (`<k...>` tags) as highlighted labels and pass their position to the talk partner |
| `src/main/facePicture.c` | The **face pictures** of the event windows: fade, slide and cross-fade between two faces. Also the start-closing helper of a text step and a clamped ratio helper |
| `src/main/windowFrame.c` | The GS packets of the windows: the band of the dialogue window and its animations, the plain box, the box that fades, the nine-piece balloon frame, the balloon tail, the name plate, the page cursor, the button pictures, the glow behind keywords, the darkening fade and an upload helper for texture sets |
| `src/main/balloonTail.c` | The geometry of the balloon tail: where a line from the speaker leaves the balloon box, and the three pairs of points the tail is drawn from |
| `src/main/npcBalloon.c` | The **balloon slots** that keep a text step over a person in the field: placement, size and the fade with the player's distance |
| `src/main/keyGuide.c` | The **key guide** of the menu screens: up to 8 button and text pairs, right-aligned, scrolling when too wide, with a cross-fade when they change |
| `src/main/pagedTable.c` | The **paged table**, the list record of every menu: entries, cursor, pages and scrolling, pad navigation, sounds, highlight pulse, and the memory pool the tables live in |
| `src/main/sheetFrame.c` | **Frame sheets**, the grids of boxes and lines that menu lists are drawn in, with their texts, numbers, highlights and scroll bar, and a horizontal row of picture cells |
| `src/main/helpLine.c` | The **help line** at the bottom of the menu screens, which slides in, uncovers its text and scrolls when too long |
| `src/main/partyRoster.c` | The **Yes/No prompt** of the menu screens, the scroll bar of the save file list, two small sheet helpers, the **party rosters** and the **new game reset** |

These files call into files of other pages. The `talk` and `extalk` natives, the message block, the selection box, the event picture and the draw list live in `src/main/messageRuntime.c`, `src/main/messageControl.c`, `src/main/selectBox.c`, `src/main/talkPartner.c` and `src/main/faceEntry.c` ([Events](../scripting/events.md)). The font queue, text measuring and the font texture are in the files of [Fonts and text](fonts-and-text.md). The minigame of `OV04` opens text steps from `src/ov04/minigame_main.c` ([The minigame](../game/minigames/hakox.md)). The mapping between screen positions and the work page used by balloons is in `src/main/cameraWave.c` ([Cameras](../game/cameras.md)). The menus that use the widgets are described on [The main menu](../game/main-menu.md), [Save data](../architecture/save-data.md) and the pages of the other menu screens.

## Two families of widgets

The message windows are **retained** objects. A native opens a text step, and from then on the step runs by itself. Every frame it advances its timers and its reveal, reads the pad when it waits for the player and puts itself in the draw list. A script only polls status bit 0x800 to learn that the player has read the message, and the step closes itself when the player confirms the last page.

The menu widgets are **immediate**. A menu screen keeps a paged table, a frame sheet or a prompt in its own state record and calls their update and draw functions from its own frame function. The widgets have no list of their own and draw nothing unless asked. Only the key guide and the help line keep static state, because there is one of each on the screen.

| Family | Records | Per-frame entry | Drawn through | Used by |
| --- | --- | --- | --- | --- |
| Message windows | `TextStep` inside the message block (`gNpcBalloonRecords`) and inside the minigame message table, plus `gKeywordLabels[8]` and `gButtonPictureTable[20]` | `messageSystemStep()`, then the frame hook `messageFrameDraw()` | GS packets of the scratch batch, the font queue, and a work page of video memory for balloons | field scripts through `talk` and `extalk`, item notices, `OV04` |
| Menu widgets | `PagedTable`, `TiFrameSheet`, `ChoicePrompt`, `McFileList` in the state of each screen, plus the static state of the key guide and the help line | the screen's own update, plus `keyGuideUpdate()` and `helpLineUpdate()` | the font queue (boxes, lines, sprites, text) | main menu, save screen, shop, database screens, sound and voice screens |

The diagram shows who opens which window and how each reaches the screen.

```mermaid
flowchart TB
    subgraph SCR["Scripts and game code"]
        TALK["talk natives<br/>Msg, Think, Sys, EvtMsg"]
        EXT["extalk natives<br/>Msg, Exit, KeyWait"]
        ITEM["item notices<br/>noticeWindowShow"]
        MG["OV04 minigame<br/>messageShow"]
    end
    subgraph TS["Text steps (TextStep, 0xB0 bytes)"]
        DLG["dialogue window"]
        EVW["two event windows"]
        BAL["24 balloon slots"]
        NOT["notice window"]
    end
    subgraph HELP["Helpers of a text step"]
        FS["follow slots<br/>keywords"]
        TT["text tag table<br/>button pictures"]
        FACE["face pictures<br/>blend tweens"]
    end
    DL["draw list<br/>40 entries"]
    HOOK["frame hook<br/>messageFrameDraw"]
    GS["GS packets<br/>font queue, work page"]
    TALK --> DLG
    TALK --> EVW
    EXT --> BAL
    ITEM --> NOT
    MG --> TS
    EVW --> FACE
    TS --> FS
    TS --> TT
    TS --> DL
    DL --> HOOK
    HOOK --> GS
    subgraph MENU["Menu widgets"]
        PT["paged tables"]
        SH["frame sheets"]
        KG["key guide"]
        HL["help line"]
        YN["Yes/No prompt"]
    end
    SCREENS["menu screens<br/>main menu, save, shop"] --> MENU
    MENU --> FQ["font queue"]
```

## The text step record

Every message window is one `TextStep` of 0xB0 bytes. `textStepInitDefaults` clears all 176 bytes and gives the step the defaults of the dialogue window. The record holds the window rectangle, the colour words, the text pointers of the current page, the state of the reveal and a few counters. The struct in `src/main/textStep.c` names the first 0xAA bytes. A second view of the same bytes in `src/main/textStepState.c` (`TextTag`) and a third in `src/main/textStepRows.c` (`TextStepView`) give some fields other names, and the table lists the meaning that the code shows.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `s32` | `statusBits` | The state bits of the window, see the next table. `textStepInitDefaults` sets bit 0x1 |
| 0x04 | `s32` | `unk_04` | The draw kind read by the draw list: 1 for a text step. Set to 1 by the defaults and cleared when the step is released |
| 0x08 | | | 8 bytes that no function reads or writes. `textStepInitDefaults` clears them with the rest of the record |
| 0x10 | `f32` | `offsetX` | Width of the window in pixels. Default 488 |
| 0x14 | `f32` | `offsetY` | Height of the window in pixels. Default 93 |
| 0x18 | | | 8 bytes that no function reads or writes. `textStepInitDefaults` clears them with the rest of the record |
| 0x20 | `f32` | `rectLeft` | Left edge. Default 11 |
| 0x24 | `f32` | `rectTop` | Top edge. Default 340 |
| 0x28 | `f32` | `rectRight` | Right edge. Default 499 |
| 0x2C | `f32` | `rectBottom` | Bottom edge. Default 433 |
| 0x30 | `f32` | `sortKey` | The sort key of the draw list. Balloons store their distance from the camera here so that far balloons are drawn first |
| 0x34 | `f32` | `visibility` | Visibility from 0 to 1. A window at 0 is not drawn. Balloons over people fade through this value |
| 0x38 | `f32` | `openTimer` | The open and close timer, from 0 (closed) to 1 (open). The drawing multiplies the alpha by it |
| 0x3C | `s32` | `colourText` | First colour word of the window |
| 0x40 | `s32` | `colourBox` | Second colour word of the window |
| 0x44 | `s32` | `textFlags` | Kind and behaviour of the window, see the text flag table |
| 0x48 | `char *` | `nameText` | Pointer to the speaker name, just after the `[` that starts the text, or 0 when the text has no name |
| 0x4C | `char *` | `textStart` | The text after the name |
| 0x50 | `char *` | `windowStart` | First character of the page on screen |
| 0x54 | `char *` | `cursor` | How far the page is revealed |
| 0x58 | `char *` | `windowEnd` | End of the page on screen |
| 0x5C | `s32` | `auxValue` | A caller value. Balloons over people store the speaker here |
| 0x60 | `s16` | budget | The reveal budget, see [The reveal](#the-reveal) |
| 0x62 | `u8` | speed | The reveal speed. Default 4, from the byte `gTextDefaults` |
| 0x63 | `u8` | `stopped` | Set by a `<f>` tag. The reveal stops for good |
| 0x64 | `u8` | `requestedRows` | Row count asked by a `<l>` tag, cleared by every reveal step |
| 0x65 | `u8[7]` | fade bytes | The fade window of the last revealed characters |
| 0x70 | `Vector4` | anchor | The world point of a balloon over a person |
| 0x80 | `f32[2]` | plane offset | The offset of the balloon from that point, in the plane of the camera |
| 0x90 | `Vector4` | `position` | The point the balloon tail aims at, set by `textStepSetPosition` |
| 0xA0 | `f32` | `changeProgress` | Progress of a page or row change, from 0 to 1 |
| 0xA4 | `u8` | `rowsPerPage` | Number of text rows on one page |
| 0xA6 | `u8` | `holdFrames` | Frames left before a finished message may close |
| 0xA7 | `s8` | row delta | Height change in pixels of the last row change |
| 0xA8 | `s8` | `printOffsetX` | Left margin of the text. 16 |
| 0xA9 | `s8` | `printOffsetY` | Top margin of the text. 6 on a screen window, 8 on a balloon |
| 0xAA | `s8` | `frameCount` | Frame counter of the flash after a balloon opens |

The memory layout below shows the parts of the record at a glance.

```
TextStep (0xB0 bytes)
+0x00  statusBits   unk_04(kind)  ........  ........
+0x10  width        height        ........  ........
+0x20  left         top           right     bottom
+0x30  sortKey      visibility    openTimer colourA
+0x40  colourB      textFlags     label*    text*
+0x50  pageStart*   cursor*       pageEnd*  aux
+0x60  budget speed stop rows fade[7] ....
+0x70  anchor x     anchor y      anchor z  anchor w
+0x80  plane dx     plane dy      ........  ........
+0x90  tail x       tail y        tail z    tail w
+0xA0  rowProgress  rows . hold delta mx my flash .....
```

### Status bits

The status word at +0x00 is changed by the step itself every frame. `src/main/textStepState.c` calls it `tagFlags`.

| Bit | Meaning | Set by | Cleared by |
| --- | --- | --- | --- |
| 0x1 | Active. The step updates and enters the draw list | `textStepInitDefaults` | `stepStateResetToPending` |
| 0x2 | Opening. The timer at +0x38 rises | `textStepBeginOpening` through `blendStateSetModeFlag` | `textStepOpenTimerAdvance` at 1.0 |
| 0x4 | Closing. The timer falls | `textStepBeginClosing` | `textStepCloseTimerTick` at 0 |
| 0x8 | The reveal was stopped by `<f>` | `stepStateAdvanceText` | |
| 0x10 | A page or row change runs, progress at +0xA0 rises | `textStepStartPageChange` | `textStepChangeProgressAdvance` at 1.0 |
| 0x20 | Open with the first animation style | `blendStateSetModeFlag` with mode 1 | the end of the opening |
| 0x40 | Open with the second animation style, which is also faster | `blendStateSetModeFlag` with mode 2 | the end of the opening |
| 0x80 | The minimum display time counts down | `textStepSetHoldFrames` | `textStepHoldCountdown` |
| 0x100 | Waiting for the player at the end of a page or of the text. The page cursor is drawn | the wait and completion checks | every frame at the start of `textStepStateUpdate` |
| 0x200 | The 12-frame flash after a balloon opens | `textStepOpenTimerAdvance` | `textStepFlashFrameAdvance` |
| 0x400 | The player has finished the message | `textStepCompletionCheck` | |
| 0x800 | The message is done. Either the window has closed, or it stays open after a `<f>` text | `stepStateResetToPending`, `textStepTryResolveWait` | |

The native that opened a window waits for bit 0x800. `stepStateResetToPending` sets it together with clearing bit 0x1, so a closed window reads as done. A text that contains `<f` sets it while the window stays on screen, so the script goes on and the text remains visible until something else closes it.

`textStepBeginOpening` in `src/main/textStepMeasure.c` sets status bit 0x2 and clears the timer at +0x38, which is the start of the opening animation. `blendStateSetModeFlag` calls it and then adds bit 0x20 or 0x40. Every window therefore opens through this pair of calls.

### Text flags

The word at +0x44 is set by the code that opens the window and does not change while the window is open. Bit 0 divides the windows into two drawing paths: screen windows, drawn in screen pixels, and **balloons**, drawn through a work page and anchored in the 3D scene. The source calls bit 0 the "movie path", which says nothing about what it does.

| Bit | Meaning |
| --- | --- |
| 0x1 | Balloon. The rectangle is in GS coordinates with 16 subpixels per pixel and the origin at (0x7000, 0x7200). The text margins are 16 and 8. The size given to the balloon code is 0.8888 of the window size |
| 0x2 | Balloon fixed on the screen rather than at a point of the scene. `messageParamsSet` gets mode 1 instead of 0 |
| 0x4 | Advance by itself. A page that is fully shown turns without input, and the end of the text completes the message |
| 0x8 | Wait for CIRCLE. At the end of each page and of the text the window waits for a CIRCLE press. Holding CIRCLE reveals three times faster, pressing it ends a wait |
| 0x10 | CROSS skips. A CROSS press shows the whole text at once and finishes the message |
| 0x20 | The point at +0x90 is set, and a balloon draws its tail toward it |
| 0x40 | The window has no box. The text appears over a full-screen darkening, the name has no plate, and the window opens and closes six times more slowly |
| 0x80 | The plain box. The window is drawn as a simple blended box instead of the dialogue band |
| 0x100 | Page cursor. The window is 11 pixels wider and draws a small blinking marker after the last character while it waits |
| 0x200 | Draw the page cursor whenever the page is fully revealed, also when the window does not wait |
| 0x400 | Read by the balloon drawing for its frame, see [Drawing a balloon through the work page](#drawing-a-balloon-through-the-work-page) |
| 0x800 | Inactive speaker. The text and the name plate use greyed colours |

A screen window that has none of the bits 0x1, 0x40 and 0x80 always has three rows and sits on the line y = 433, so that it grows upward from the bottom of the screen.

## Kinds of message window

All message windows of the game are text steps with different text flags, colour words and places. The table collects them. The code that opens them is described on [Events](../scripting/events.md#talking-to-the-player) and, for the minigame, on [The minigame](../game/minigames/hakox.md).

| Window | Opened by | Text flags | Colour words | Place |
| --- | --- | --- | --- | --- |
| Dialogue window | `talk.Msg` (`talkWindowStart`, `messageWindowTextSetup`) | 0x108, plus 0x10 when the native's mode is set | 0x6E2F2F2F, 0x786C6448. With flag bit 1 of the native: 0x6E2F2F2F, 0x78744D4F | Bottom of the screen, three rows. `PosReserve` moves it |
| Thought window | `talk.Think` | 0x148, plus 0x10 | defaults | Centred horizontally, top at y 50 |
| System box | `talk.Sys` | 0x188, plus 0x10 | defaults | Centred on the screen |
| Event windows 0 and 1 | `talk.EvtMsg` (`eventMessageStart`) | 0x108, plus 0x10 when asked, plus 0x4 in the automatic message mode | 0x735F5A5A, 0x73463232. The other speaker's window: 0x73231E1E, 0x73463232 and bit 0x800 | Channel 0 at (180, 32), 1 at (20, 32), 2 at (180, 345), 3 at (20, 345) |
| Balloon over a person | `extalk.Msg` (`balloonStart`) | 0x5 | 0x6E3E3030 for both | Over the speaker's head, see [Balloons over people](#balloons-over-people) |
| Item notice | `noticeWindowShow` | 0x84 | defaults | At (20, 20), held 90 frames |
| Debug text selector | `debugTextSelect` | 0x88 | defaults | Centred on (256, 224) |
| Minigame balloons | `messageShow` in `src/ov04/minigame_main.c` | 0x1, plus 0x300 or 0x2 by the caller's flags | 0x6C2F4F5F unless the caller gives a colour | At a character, a transform, a world point or a screen point |

The colour words are read by the drawing code as two colours in the byte order alpha, blue, green, red. The default dialogue band is a grey blue (red 0x48, green 0x64, blue 0x6C) at alpha 0x78 under a dark grey (0x2F) at alpha 0x6E. The balloon colour 0x6E3E3030 is a dark slate. In the event windows, the window of the speaker who talks is lighter (0x5F5A5A) than the window of the other speaker (0x231E1E), which also gets text flag 0x800 and draws its text and name plate in grey.

## One frame of the message windows

The message windows run in two halves. The update half is `messageSystemStep` in `src/main/messageControl.c`, called from the game loop, from the save screen, from the shop screen and from the minigame loop. It runs `messageUpdateAll`, which updates every open window of the message block. Each open window calls `textStepUpdateFrame`, and `textStepUpdateFrame` calls `textStepStateUpdate` and then puts the step in the draw list with `drawListInsert`. While the pause menu is open (game loop flag 0x4000) the windows keep their state and are still drawn, but `textStepStateUpdate` does not run. After the windows, `messageSystemStep` advances the follow slots (`keywordLabelsUpdate`) and the frame counter `gTextStepCounter` (`textStepCounterAdvance`), which makes the page cursor blink.

The draw half is the frame hook `messageFrameDraw`. It sorts the draw list by the key at +0x30, largest first, and renders it. `drawListRender` flushes the font queue, clears the pending scratch batch, prepares the font texture (`fontTexturePrepare`), and calls `textStepDrawIfVisible` for each text step. After each window it flushes the scratch batch, so that every window becomes one batch of GS packets.

`textStepDrawIfVisible` selects the text draw mode for the window kind and gives up when the visibility at +0x34 is 0 or below, when the rectangle is empty, or when the rectangle lies outside the screen. For a screen window the screen is 512 by 448 pixels. For a balloon the same screen is tested in GS coordinates, from 0x7000 to 0x9000 across and from 0x7200 to 0x8E00 down. `stepStateDraw` then draws the frame and the text.

The sequence diagram follows one dialogue window through one frame.

```mermaid
sequenceDiagram
    participant GL as game loop
    participant MC as messageSystemStep
    participant TS as text step
    participant DL as draw list
    participant FH as messageFrameDraw
    participant GS as scratch batch / GS
    GL->>MC: once per frame
    MC->>TS: textStepUpdateFrame
    TS->>TS: textStepStateUpdate<br/>timers, reveal, pad
    TS->>DL: drawListInsert
    MC->>MC: keywordLabelsUpdate<br/>textStepCounterAdvance
    GL->>FH: frame hook
    FH->>DL: sort by key at +0x30
    DL->>TS: textStepDrawIfVisible
    TS->>GS: frame packets
    TS->>GS: text packet, label, page cursor
    TS->>GS: deferred calls
    DL->>GS: flush the batch
```

## The state machine of a text step

`textStepStateUpdate` in `src/main/textStepState.c` is the heart of a window. It runs once per frame and works through a fixed order of steps. Several steps return early, so a window that animates does not read input and does not reveal text.

1. Clear bit 0x100 and age the fade bytes of the reveal (`textAgeWindow`).
2. With bit 0x80, count the hold timer down (`textStepHoldCountdown`). The bit clears one frame after the counter reaches 0.
3. With bit 0x200, count the flash frames (`textStepFlashFrameAdvance`). The bit clears at 12 frames.
4. With bit 0x2, raise the open timer by the step rate (`textStepOpenTimerAdvance`). At 1.0 the timer stays at 1.0 and the bits 0x2, 0x20 and 0x40 clear. A balloon that opened without the bits 0x20 and 0x40 starts its 12-frame flash here.
5. With bit 0x4, lower the timer by the step rate (`textStepCloseTimerTick`). At 0 the timer stays at 0, the bits 0x4, 0x20 and 0x40 clear and `stepStateResetToPending` releases the window.
6. With bit 0x10, raise the page change progress at +0xA0 (`textStepChangeProgressAdvance`). At 1.0 the bit clears.
7. Return while any of 0x2, 0x4 and 0x10 is set.
8. Check the end of a page (`textStepUpdateWaitState`). Return while bit 0x10 is set, because a page change may have started.
9. Read the pad and reveal more text (`textStepPollPadInput`).
10. With text flag 0x10, let CROSS skip to the end (`textStepSkipAll`).
11. Check the end of the text (`textStepCompletionCheck`). Return while any of 0x2, 0x4, 0x10 and 0x80 is set.
12. With bit 0x400, end the message (`textStepTryResolveWait`).

The step rate comes from `textStepAdvanceRate`. It is 0.066 per frame while bit 0x40 is set (about 15 frames), 0.1 for a balloon and for an ordinary window (10 frames), and 0.0166 for a window with text flag 0x40 (60 frames). The same rate drives the opening, the closing and the page change.

The state diagram shows the life of a window from the point of view of these bits.

```mermaid
stateDiagram-v2
    [*] --> Opening: blendStateSetModeFlag<br/>bit 0x2
    Opening --> Flash: balloon, plain open<br/>bit 0x200, 12 frames
    Opening --> Revealing: timer reaches 1.0
    Flash --> Revealing
    Revealing --> PageWait: page end, flag 0x8<br/>bit 0x100
    PageWait --> PageChange: CIRCLE
    Revealing --> PageChange: page end, flag 0x4
    PageChange --> Revealing: progress reaches 1.0<br/>bit 0x10 clears
    Revealing --> TextWait: text end<br/>bit 0x100
    TextWait --> Finished: CIRCLE (0x8), CROSS (0x10)<br/>or at once (0x4)
    Finished --> Done: text has f tag<br/>bit 0x800, window stays
    Finished --> Closing: hold is 0<br/>textStepBeginClosing, bit 0x4
    Closing --> Released: timer reaches 0
    Released --> [*]: stepStateResetToPending<br/>bit 0x800, bit 0x1 cleared
```

`textStepBeginClosing` in `src/main/facePicture.c` is how a window starts to close: it sets the timer to 1.0 and adds bit 0x4. `textStepBeginClose` in `src/main/textStep.c` first releases the follow slot that the window owns (`keywordLabelRelease`) and removes its button pictures (`buttonPictureClearWindow`), then calls `textStepBeginClosing`, and can add bit 0x20 or 0x40 to pick the closing animation. `textStepCloseWhenHeld` calls it with mode 0 when the hold counter is 0.

## Setting up and laying out a window

A window is opened in three calls. `textStepInitDefaults` resets the record. The caller then adds its text flags, and `stepStateSetup` takes the text. Finally `blendStateSetModeFlag` starts the opening animation, and the caller may set a place (`stepStateSetOrigin`), a minimum display time (`textStepSetHoldFrames`), a sort key (`textStepSetSortKey`), colours (`textStepSetColourText`, `textStepSetColourBox`) or the point a balloon aims at (`textStepSetPosition`).

`stepStateSetup(step, text, rows)` does the following.

1. It selects the text draw mode (`textSetBalloonMode`): 1 for a balloon, 0 for a screen window. The mode decides which font header the text packets get.
2. It sets the default colour words of the window kind: 0x6E3E3030 twice for a balloon, 0x6E2F2F2F and 0x786C6448 for a screen window. A caller that wants other colours sets them after this call.
3. When the text starts with `[`, the part up to `]` is the speaker's name. `textSkipBracketGroup` gives the text after the name, which becomes `textStart`, and `textSkipOpenBracket` gives the start of the name, which is stored at +0x48.
4. When the caller gave no row count, `textStepPeekMode` runs one reveal step on a copy of the reveal state to see whether the text starts with an `<l>` tag. Its row count then becomes the row count of the window.
5. `textStepLayout` measures the text and sizes the window.
6. `textStepBindTags` finds every `<k` in the text with `stringFindSubstring` and binds a follow slot to it (`keywordLabelBind`), see [Keywords and follow slots](#keywords-and-follow-slots).
7. `textStepUpdateActiveRow` derives the number of rows per page from the height, and `stepStateResetWindow` points the page start and the cursor at the first character and finds the page end.

`textStepLayout` works in pixels. The text margins are 16 and 6 for a screen window and 16 and 8 for a balloon. `textMeasureLines` in `src/main/textStepMeasure.c` returns the width of the widest line and the number of lines. A balloon with a name measures the name with `textLineWidth` and grows to it when the name is wider than the text. The width then gains twice the left margin. The row count comes from the caller, or else from the window kind.

- A balloon outside the minigame shows at most two rows per page. The minigame sets the second byte of `gTextDefaults` through `messageSystemBegin`, and its balloons keep all their lines.
- A screen window without the text flags 0x40 and 0x80 always shows three rows. The dialogue window and the event windows are therefore always three rows high, and longer texts are split into pages.
- A window with the text flag 0x40 or 0x80 keeps the number of lines of its text.

The height is the row count times 27 plus twice the top margin. Text flag 0x100 adds 11 pixels of width for the page cursor. A balloon with a name adds 25 pixels of height for the name line. A screen window without any of the bits 0x1, 0x40 and 0x80 is then placed with its bottom at y 433. Finally the right and bottom edges follow from the left and top edges and the size.

The number of rows per page is computed back from the height by `textStepUpdateActiveRow`: (height − 2 × top margin + 0.1) / 27, with the 25 pixels of the name line taken off first on a balloon. `gTextRowScale` holds 1/27. `stepStateUpdateWindowEnd` then counts that many line breaks from the page start (`textSkipNewlines`) to find the page end. A page of a text is therefore a run of whole lines, and a long text shows as several pages of the same height.

For a dialogue window with the default margins, a three-row page is 3 × 27 + 12 = 93 pixels high, which is the default height 93 of `textStepInitDefaults`. The default rectangle from (11, 340) to (499, 433) is the dialogue window before any text is set.

## The text markup of a message

Message texts are byte strings in the encoding of the game's font (see [Fonts and text](fonts-and-text.md)). Next to the letters and the `$...;` font escapes of the font module, they contain a small markup that only the windows understand. A line break is written as the two characters `\n`, not as a newline byte. The window code reads the markup in three places: the layout, the reveal (`textScanTags`), and the building of the text packet (`textDrawPacket`).

| Markup | Meaning |
| --- | --- |
| `[Name]` at the start | The speaker's name. Drawn above the text on a name plate (screen windows) or as an extra line (balloons) |
| `\n` | Line break. A page is a run of lines |
| `<sN>` | Reveal speed N from then on, 0 for instant |
| `<wN>` | Pause the reveal for N frames |
| `<f>` | Stop the reveal here. A text that contains `<f` also keeps its window open when finished |
| `<lN>` | Change the window to N rows, with an animation |
| `<k...>` | A keyword. The text between `<k` and `>` is shown as a highlighted label in the line, see [Keywords and follow slots](#keywords-and-follow-slots) |
| `<○>`, `<×>`, `<△>`, `<□>` | Pictures of the CIRCLE, CROSS, TRIANGLE and SQUARE buttons. The byte pairs after `<` are 0xA1 0xFB, 0xA1 0xDF, 0xA2 0xA4 and 0xA2 0xA2 |
| `<L1>`, `<L2>`, `<R1>`, `<R2>` | Pictures of the shoulder buttons |
| `$...;` | A font escape, passed to the font module. The reveal steps over it as one unit |

Any other tag that starts with `<` is skipped up to its `>` without effect. The number after `s`, `w` and `l` is read by `packetSlotWord` from the third character of the tag.

## The reveal

The reveal shows a page a few characters at a time. It runs inside `stepStateAdvanceText`, which the state machine calls once per frame with an input level: 0 normally, 1 while CIRCLE is held and 2 on the frame CIRCLE is pressed. Windows without the text flag 0x8 always pass 0. The reveal state is the small buffer at +0x60 of the step.

| Offset | Size | Meaning |
| --- | --- | --- |
| 0x60 | `s16` | Budget. Positive while the reveal must wait |
| 0x62 | `u8` | Speed, set by `<sN>` |
| 0x63 | `u8` | Stop flag, set by `<f>` |
| 0x64 | `u8` | Row count asked by `<lN>`, cleared at every step |
| 0x65 | `u8[7]` | Fade bytes of the last revealed characters |

`packetSpanAdvance` in `src/main/textPacketWrite.c` works like a budget. Every frame it takes an amount from `gPacketSpanStepTable` {20, 60, 20} off the budget: 20 normally, 60 while CIRCLE is held and 20 on a press. A press also drops a remaining positive budget to 0, so that a wait ends at once. While the budget is above 0 nothing is revealed. Otherwise the reveal takes one character (one text unit, which may be a two-byte letter or a font escape), adds the cost of the speed to the budget, reads the tags that follow (`textScanTags`), and goes on until the budget is above 0 again, the page ends or a stop flag is set. Speed 0 reveals the whole page in one frame.

The cost of a character comes from `gPacketWindowStepTable` through `packetTableGet`. With 20 units per frame the table gives these speeds.

| Speed | Cost per character | Characters per frame, normal | Characters per frame, CIRCLE held |
| --- | --- | --- | --- |
| 0 | | whole page | whole page |
| 1 | 1 | 20 | 60 |
| 2 | 3 | about 7 | 20 |
| 3 | 6 | about 3 | 10 |
| 4 | 10 | 2 | 6 |
| 5 | 15 | about 1.3 | 4 |
| 6 | 20 | 1 | 3 |
| 7 | 30 | 2 every 3 frames | 2 |
| 8 | 45 | 4 every 9 frames | about 1.3 |

The table has ten entries, from index 0 (1) to index 9 (150). Speed s uses index s. `packetTableGet` maps a negative speed to index 1 and a speed of 9 or more to index 0x96 (150), which lies far past the end of the table, so the last entry is never read. The default speed is the byte `gTextDefaults` in `src/main/messageControl.c`, which is 4, so ordinary text appears at two characters per frame and at six while CIRCLE is held.

A `<wN>` tag sets the budget to N × 20, which is a pause of N frames at the normal rate. The tag is only read when the input level is 0. Holding or pressing CIRCLE skips over waits. A `<f>` tag sets the stop flag, and the reveal returns at once on every later frame. `stepStateAdvanceText` copies the stop flag into status bit 0x8. A `<k>` tag and the button tags add an entry to a small list in the scratchpad at 0x70003000, which `textPacketListProcess` in `src/main/textPacketList.c` reads after the step, see [Button pictures in the text](#button-pictures-in-the-text) and [Keywords and follow slots](#keywords-and-follow-slots).

New characters fade in. `packetSpanUpdate` keeps the seven fade bytes at +0x65 as a small window over the last revealed characters. When the reveal moved by some bytes, the window shifts by half that many entries (one entry per two-byte letter), and the new entries at the end are set to 3. `textAgeWindow` lowers every positive byte by one per frame. When the text packet is built, `textWindowTagWrite` looks up the fade byte for each of the last six characters before the cursor and puts a font alpha code in front of the character: value 3 gives alpha 0x30, 2 gives 0x48 and 1 gives 0x60. The trailer of the packet sets the alpha back to 0x80. A new character therefore goes from about a third to full strength over three frames. Speed 0 clears the window, so text shown at once does not fade.

The flowchart shows one reveal step.

```mermaid
flowchart TD
    A["stepStateAdvanceText(step, input)"] --> B{"stop flag set?"}
    B -- yes --> Z["return cursor"]
    B -- no --> C["budget -= 20 / 60 / 20"]
    C --> D{"input 2 and budget > 0?"}
    D -- yes --> E["budget = 0"]
    D -- no --> F
    E --> F{"speed > 0 and budget > 0?"}
    F -- yes --> Z
    F -- no --> G["copy one text unit<br/>budget += cost of speed"]
    G --> H["textScanTags<br/>s, w, f, k, l, buttons"]
    H --> I{"page end?"}
    I -- yes --> J["budget = 0, return page end"]
    I -- no --> K{"speed 0, or budget <= 0<br/>and not stopped?"}
    K -- yes --> G
    K -- no --> Z
```

## Pages, input and the end of a message

When the cursor reaches the end of a page that is not the end of the text, `textStepUpdateWaitState` decides what happens. With the text flag 0x4 the next page starts at once. With the text flag 0x8 the next page starts on a CIRCLE press, and until then status bit 0x100 is set, which makes the window draw its page cursor. A new page is started by `stepStateSyncWindow`, which releases the follow slot of the old page, removes its button pictures, moves the page start to the old page end and finds the new page end, and by `textStepStartPageChange`, which sets status bit 0x10 and clears the progress at +0xA0. The page change then runs for about ten frames, during which the reveal is paused and a balloon folds shut and opens again.

When the cursor reaches the end of the text, `textStepCompletionCheck` sets status bit 0x100 and, depending on the text flags, bit 0x400.

- Text flag 0x4 completes the message at once.
- Text flag 0x8 completes it on a CIRCLE press (pad bit 0x20).
- Text flag 0x10 completes it on a CROSS press (pad bit 0x40).

With text flag 0x10 a CROSS press during the reveal also skips. `textStepSkipAll` sets the speed to 0 and turns pages until the last page is reached, so the whole message is shown at once, and the completion check of the same frame finishes it. The dialogue window gets flag 0x10 when the native asked for it, so whether CROSS skips a conversation is decided by the script.

A completed message is resolved by `textStepTryResolveWait`. When the text contains `<f` the window sets bit 0x800 and stays open, so the script can continue while the text stays visible. Otherwise `textStepCloseWhenHeld` starts the closing animation, which ends with bit 0x800 and the release of the window. The hold time keeps a window on screen for at least that many frames. Its countdown runs from the moment it is set, and the step returns early while bit 0x80 is set, so the closing waits until the countdown is over. The item notice uses a hold of 90 frames together with text flag 0x4, so it shows its text and closes 90 frames after it opened.

The pad is read from `PadData[0]` and `gPadDataPressed` (see [XGL](xgl.md)). The windows use only CIRCLE (0x20) and CROSS (0x40). The flowchart shows the decisions of one frame once the text is fully revealed.

```mermaid
flowchart TD
    A["cursor at page end"] --> B{"more text after<br/>the page?"}
    B -- yes --> C{"text flags"}
    C -- "0x4" --> P["next page<br/>stepStateSyncWindow<br/>textStepStartPageChange"]
    C -- "0x8" --> D{"CIRCLE pressed?"}
    D -- yes --> P
    D -- no --> W["status 0x100<br/>page cursor"]
    B -- no --> E["status 0x100"]
    E --> F{"0x4, or 0x8 + CIRCLE,<br/>or 0x10 + CROSS"}
    F -- no --> W2["wait"]
    F -- yes --> G["status 0x400"]
    G --> H{"text contains f tag?"}
    H -- yes --> I["status 0x800<br/>window stays"]
    H -- no --> J{"hold over?"}
    J -- yes --> K["textStepBeginClose<br/>closing"]
    J -- no --> W2
```

## Changing the number of rows

An `<lN>` tag asks for N rows. `stepStateAdvanceText` sees the request after the reveal step and, when N differs from the current row count, calls `textStepStartPageChange(step, N)`. That function starts the change animation and calls `textStepSetRows` in `src/main/textStepRows.c`.

`textStepSetRows` computes the new height N × 27 + 2 × top margin, plus 25 on a balloon with a name, and compares it with the old height at +0x14. It stores the difference in pixels at +0xA7. A balloon keeps its bottom edge and scales its top edge by the ratio of the new to the old height, in GS coordinates (`stepStateSetRectFixed`). A screen window recomputes its rectangle from its top-left corner (`stepStateSetOrigin`). The new height is stored at +0x14, the row count at +0xA4, and `stepStateUpdateWindowEnd` finds the new page end.

During the change a balloon uses the stored difference to trim the folding animation, so the balloon shrinks or grows while it folds. The names `TextStepCursor`, `scale` and `stepDelta` in that file stand for the text step, its height and this difference.

## Building the text packets

The text of a page is not printed character by character. Each frame the window builds one font packet for the revealed part of the page and hands it to the font module. The packet is built in the scratchpad at 0x70000000 by `textDrawPacket(packetOut, textCursor, textEnd, window)`.

1. It starts with a 60-byte header of font control bytes and escapes. For screen windows the header is `textHeaderPacket` and for balloons `textHeaderPacketBalloon`. Both set a black shadow with the offsets (+2, +3), the ruby offset (−4 on the screen, −5 on balloons), proportional spacing with the real width of each glyph (target 3 of `$xx` with the value 0), through the escapes `$shadow+2,+3,000000;$rubyy-4;$prop1;$xx3,0;`. The control bytes before the escapes differ in two bytes, 0x10 in the screen header and 0x12 in the balloon header. The control bytes are explained on [Fonts and text](fonts-and-text.md).
2. A `\n` becomes a newline byte.
3. A `<k...>` keyword becomes a run of spacer codes. `textWriteKTag` measures the keyword with the same header and writes spacers whose widths add up to the keyword width plus 19 pixels, in parts of at most 255 pixels. The keyword itself is drawn by its follow slot over this gap.
4. A button tag becomes one spacer code, 16 pixels wide for a face button and 21 pixels for a shoulder button (`textWriteSymbolPacket`, `textWriteLRPacket`). The button picture is drawn over the gap.
5. Other tags are dropped.
6. Before each of the last six characters, the alpha code of its fade byte is inserted.
7. Every other text unit is copied as it is.
8. A 5-byte trailer sets the alpha back to 0x80.

When `gTextInactiveTint` is set, a colour code is added after the header, which tints the text (`textInactiveTintPacket`, 0x7050500C). `stepStateDrawText` sets it through `textSetInactiveTint` while it draws an inactive speaker's window (text flag 0x800), so the text of the speaker who does not talk is greyed together with the name plate.

The name of a speaker is written by `textDrawBracketTag` with a shorter template (`textTemplatePacket`: shadow (+2, +1), proportional spacing, spacing 3), or on balloons with a 5-byte colour template, followed by the name up to the `]`. `textCopyMarked` builds the packet of a selection box: the visible rows with a colour code (0xB060400C) before the cursor row and another (0xC0C0C00C) after its line break, so the chosen row is drawn in another colour. The selection box itself belongs to [Events](../scripting/events.md#the-selection-box).

The smaller helpers of the same file count line breaks (`textCountNewlines`), skip line breaks (`textSkipNewlines`), find a `]` or `>` (`textFindCloseBracket`, `textFindCloseAngle`), copy the body of a keyword tag (`textCopyKTag`) and append entries to the tag list of the reveal (`packetEntryAppend` for keywords, `packetAppendTagEntry` for buttons). `balloonTailEdgeIsRightOrBottom` is a test used by the balloon tail, described below.

## Drawing a screen window

A screen window is drawn by `stepStateDraw` in two parts: the frame and the text. `messageParamsSet(0, left, top)` first stores the window's top-left corner in `gWindowParams`, the origin that all later drawing of the window is relative to. `textStepDrawPath` then picks the frame by the text flags.

| Text flags | Frame | Function |
| --- | --- | --- |
| 0x40 | No frame. A black full-screen layer with alpha up to 105 (timer × visibility × 105) darkens the scene behind the text | `fadeLayerPacketWrite` through the deferred queue |
| 0x80, still | A plain box in the window's rectangle, drawn by the font queue with an inset of 3 pixels in the two colour words | `windowBoxDraw` |
| 0x80, opening or closing | The same box, drawn into a work page and pasted back with an animation | `windowBoxAnimatedDraw` |
| other | The dialogue band | `dialogueBandDraw` |

The **dialogue band** of `dialogueBandDraw` is a box blended by the font queue (`xglFontDrawBoxBlend`, inset 4) that spans the whole width of the screen, from 7.5 pixels left of the screen edge to 6.5 pixels past the right edge, at the height of the window. The first colour word goes to the font colour state and the second is the box colour. Their alpha bytes are multiplied by the visibility, and during an animation also by the timer. The band is drawn into the frame page `gRenderDisplayBufferBase` without a depth test. While the window opens or closes, its vertical extent moves by one of three animations.

| Status bit | Animation | Offset of the edges |
| --- | --- | --- |
| 0x40 | Slide | The band moves down from 35 pixels above its place, (1 − t) × −35, and appears only in the second half of the animation (alpha × (2t − 1)) |
| 0x20 | Swing open | The top and bottom close in on the middle by (1 − sin(t × 1.57)) × half the height |
| neither | Unfold | The top and bottom close in on the middle by (1 − t) × half the height |

Here t is the timer at +0x38. The same animations run backward when the window closes.

The **plain box** of the text flag 0x80 is the frame of the system box, the item notice and the debug selector. It is drawn at the window rectangle itself, in GS coordinates (16 subpixels per pixel, origin 0x7000 and 0x7200). While it opens or closes, `windowBoxAnimatedDraw` draws it at full alpha into the work page `gRenderWorkBufferBase` and queues one of two paste functions. With status bit 0x40, `windowBoxPasteInsetWrite` pastes it 20 pixels larger on every side with alpha (2t − 1) and nothing in the first half of the animation. Otherwise `windowBoxPastePulseWrite` pastes it twice: once squeezed vertically by (0.5 − |0.5 − t|) × height at the top and the bottom, with alpha × t, and once as a ghost that grows by up to 15 pixels on every side while it fades out. The ghost grows with t while the box opens and with 1 − t while it closes.

After the frame comes the text. `stepStateDrawText` draws it while the window neither opens nor closes.

1. With text flag 0x800 it sets the grey text colour (`textSetInactiveTint(1)`) and queues `nameplateSetInactive`, which switches the name plate to its grey colours.
2. When there is a name, it builds the name packet (`textDrawBracketTag`). Without text flag 0x40 it queues the name plate (`nameplateDraw`) at `gTextLabelBox`. Then it prints the name at (25, −16) from the window origin, so the name sits on the upper edge of the window.
3. It builds the text packet of the revealed part of the page and prints it in white at the left margin and the top margin plus 4.
4. With text flag 0x800 it switches the grey colours off again.

While no page change runs, `textFindLineBreak` then draws the page cursor and `stepStateQueueFlush` queues the button pictures of the window (`textFlushCallback`, which calls `buttonPictureAppendGifPackets`). Finally `scratchBatchRunCallbacks` runs the deferred queue, which sends the queued plate, cursor and pictures in one batch.

### The name plate

`gTextLabelBox` holds {25, −11, 0, 0, ...}. `stepStateDrawText` fills in the right edge, 25 plus the width of the name, and the bottom edge, −11 + 20 = 9. `nameplateDraw` draws a plate from these values, relative to the window origin. The plate is a gradient band. Its middle line has the colour 0xA0AA8C8C (alpha 0xA0) and its top and bottom edges have alpha 0, so the plate fades out upward and downward. On the left it ends in a point 20 pixels before the name, and on the right it runs out in a long point 137.5 pixels after the name, both 5.6 pixels high. While the speaker is inactive the colours are the grey pair 0xA0646464 and 0x00802828. The flag that selects the grey pair, `gNameplateInactive`, is cleared by `nameplateResetInactive` when the message system starts.

```
         20 px          name width              137.5 px
      <-------> <----------------------> <------------------->
                +----------------------+
               /|  alpha 0 (top edge)  |\
     point ---< |   [ N a m e ]        | >-------------------- point
               \|  alpha 0 (bottom)    |/
                +----------------------+
          middle line: 0xA0AA8C8C, or 0xA0646464 when inactive
```

### The page cursor

A window with text flag 0x100 draws a small marker after the last revealed character while it waits for the player or its reveal is stopped (status bits 0x100 and 0x8), and with text flag 0x200 whenever the page is fully revealed. `textFindLineBreak` backs up over line breaks at the end of the page, measures the last line with `textStepMeasureRect` into `gTextLineBuffer` and queues `textGsQueueTexReset`. That function resets the texture filter and calls `pageCursorDraw` with bit 3 of `gTextStepCounter`. The marker is two 11-pixel sprites from the font texture at 4 pixels right of and 13 pixels below the end of the line. The second sprite sits 1 pixel lower or 4 pixels higher than the first, switching every 8 frames, so the marker bobs with a period of 16 frames.

## The deferred call queue

Some parts of a window must be drawn as GS packets in the same batch as the text, after the font queue has drawn the letters: the name plate, the page cursor, the button pictures, the glows of keywords, the work page of a balloon. The window code does not write these packets at once. It queues a callback with one argument through `scratchBatchQueueCallback` in `src/main/messageControl.c`. The queue `gDeferredCallQueue` has seven entries, and a call queued when it is full is dropped. `scratchBatchRunCallbacks` opens one scratch packet, calls every queued function with the packet buffer, the record count and its argument, sends the packet and empties the queue. `stepStateDraw` runs the queue at the end of every window.

| Callback | Queued by | Draws |
| --- | --- | --- |
| `fadeLayerPacketWrite` | `textStepDrawPath` | The darkening layer of a text flag 0x40 window |
| `windowBoxPastePulseWrite`, `windowBoxPasteInsetWrite` | `windowBoxAnimatedDraw` | The paste of an animated plain box |
| `nameplateDraw` | `stepStateDrawText` | The name plate |
| `nameplateSetInactive`, `nameplateSetActive` | `stepStateDrawText` | The grey colour switch |
| `textGsQueueTexReset` | `textFindLineBreak` | The page cursor |
| `textFlushCallback` | `stepStateQueueFlush` | The button pictures |
| `balloonBatchAppendHeader` | `balloonQueueDraw` | A balloon |
| `balloonFontPagePacket`, `keywordGlowSend` | the follow slots | The glow behind a keyword |

## Drawing a balloon through the work page

A balloon cannot be drawn like a screen window, because it changes its size every frame. It grows when it opens, folds on a page change and shrinks with the distance of the speaker. The game draws it at its natural size into a work page of video memory and pastes that page onto the screen into the balloon's current rectangle. The code for this is `src/main/balloonCompositor.c`.

`stepStateDraw` handles a balloon like this.

1. `messageParamsSet` is called with mode 0, or mode 1 when text flag 0x2 is set, and the origin (0, 0). The mode selects the texture page and colour table of the frame pieces (`gWindowFramePages`, `gFontClutBase`).
2. `balloonQueueDraw` queues `balloonBatchAppendHeader` with the step.
3. While the balloon neither opens, closes nor changes its page, `stepStateLayoutText` builds the text and name packets in the scratchpad and calls `balloonPrintText` and `keywordLabelsDraw`. `textFindLineBreak` and `stepStateQueueFlush` queue the page cursor and the button pictures.
4. `scratchBatchRunCallbacks` runs the queue.

`balloonBatchAppendHeader` writes a scissor of 512 by 448 pixels and, when the previous balloon is still waiting in the work page, pastes that one first (`balloonPaste`). Then `balloonDrawToWorkPage` draws the new balloon into the work page and marks the batch as pending. After every entry of the draw list, `balloonBatchFlushIfPending` pastes a pending balloon. One work page therefore serves all balloons in turn, and each balloon is pasted before the next one is drawn.

`balloonDrawToWorkPage` first works out the rectangle on the screen for this frame. It writes it into the header block `sBalloonPasteHeader` (0x50 bytes) together with the paste alpha and the point of the tail.

| Balloon state | Shape function | Shape |
| --- | --- | --- |
| Page or row change (bit 0x10) | `balloonShapeFold` | The balloon folds vertically to its middle line in the first half and opens in the second, with the height scaled by sin(p × 3.14 − 1.57). The first half is trimmed by the row difference at +0xA7. The text is only pasted once p reaches 0.5 |
| Opening or closing with bit 0x40 | `balloonShapeExpand` | The balloon falls in from 40 pixels larger on every side, (1 − t)² × 640 in GS units, with alpha × t² |
| Opening or closing with bit 0x20 | `balloonShapeFoldNoTrim` | The same vertical fold as a page change, without trim |
| Opening or closing otherwise | `balloonShapeGrow` | The balloon grows out of the speaker's point (or out of its centre when there is no tail) by t, with alpha × t |
| Still | `balloonShapeGrow` with 1.0 | The full rectangle |

The paste alpha is the alpha byte of the first colour word times the visibility at +0x34, times the factor of the animation. When text flag 0x20 is set, the tail point at +0x90 is projected from the scene to the screen (`xglProjectPointToGsScreen` with the active camera). With text flag 0x400 it is taken as a screen position in pixels instead. A point that cannot be projected gives no tail. `balloonLoadRecord` then sets up the mapping between the work page and the screen with `scratchWindowMapSet` from the natural size of the balloon (+0x10), converts the tail point into the work page (`scratchWindowScreenToLocal`) and copies the text margins.

Then the drawing into the work page starts. The frame register is set to page 2 (`gsMakeFrame(2)`). An untextured sprite from (−5, −5) to the end of the screen clears it, and `balloonFrameDraw` draws the nine-piece frame and the tail, described in the next section. The text is printed into the same page by the font queue. `balloonPrintText` installs `balloonFontPagePacket` as the font's frame callback, so the letters go to `gRenderWorkBufferBase`, and prints the text at the margins, 25 pixels lower when there is a name, and the name on the first line.

The paste (`balloonPaste`) sets the frame back to page 0 and draws one textured sprite with page 2 as its texture, from the work page coordinates of the balloon to its rectangle on the screen. The blending is (source − destination) × FIX + destination, where FIX is the paste alpha, so the balloon is mixed into the scene by that amount. After the sprite, `balloonTailPasteDraw` draws the outer part of the tail on the screen. When the flash after the opening runs (status bit 0x200), `balloonPasteFlash` adds a second sprite of the work page: it grows by (1 − f²) × 15 pixels on every side, where f = 1 − frames / 12, has alpha f × 96 × visibility, and is tinted by fog. The fog colour is made from the three colour bytes of the first colour word, each eased (`cameraCurveSmoothStep`) and stretched to the range 64 to 255. The balloon therefore lights up briefly and throws off a glowing copy of itself when it has opened.

```mermaid
flowchart TD
    A["stepStateDraw<br/>balloon (text flag 0x1)"] --> B["queue balloonBatchAppendHeader"]
    A --> C["build text and name packets<br/>balloonPrintText"]
    B --> D{"previous balloon<br/>pending?"}
    D -- yes --> E["paste previous balloon<br/>balloonPaste"]
    D -- no --> F
    E --> F["shape for this frame<br/>sine fold, expand, grow, still"]
    F --> G["frame = page 2<br/>clear sprite"]
    G --> H["nine-piece frame and tail<br/>balloonFrameDraw"]
    C --> I["letters into the work page<br/>balloonFontPagePacket"]
    H --> J["pending = 1"]
    I --> J
    J --> K["after the draw list entry<br/>balloonBatchFlushIfPending"]
    K --> L["frame = page 0<br/>sprite from page 2, FIX alpha"]
    L --> M["outer tail<br/>balloonTailPasteDraw"]
    M --> N{"flash running?<br/>status 0x200"}
    N -- yes --> O["fogged glowing copy<br/>balloonPasteFlash"]
```

## The balloon frame and its tail

The frame of a balloon is drawn in nine pieces from a 48 by 48 pixel area of the font texture: four 16-pixel corners, four edges stretched to the size of the balloon, and a stretched middle. `balloonFrameDraw` in `src/main/windowFrame.c` fills a small 4 by 4 table (`gBalloonFrameTable`) with the texture coordinates 0, 16, 32 and 48, shifted by the origin of the frame area for the current mode, and the screen coordinates 0, 16, width − 16 and width, shifted by the balloon's position. It then writes nine sprites with the colour of the first colour word at full alpha and the colour table of the font (`gFontClutBase`) with the offset of the mode. `gWindowFramePages` gives the frame area and colour table offset for mode 0 and mode 1.

The tail is a wedge from the balloon to the speaker. Its geometry is computed by `src/main/balloonTail.c` and drawn by `balloonTailWedgeDraw` and `balloonTailPasteDraw`. `balloonTailBuild` calls `balloonTailStateBuild` with the balloon rectangle and the tail point in work page coordinates, which does the following.

1. `balloonBoxSet` stores the four corners of the balloon in `gBalloonBoxCorners` and its width and height in `gBalloonBoxSize`.
2. When the speaker point lies inside the balloon, there is no tail.
3. `balloonBoxEdgeHit` intersects the line from the speaker point to the centre of the balloon with the four edges and keeps the nearest hit inside the box. The edges are numbered 0 for the top, 1 for the right, 2 for the bottom and 3 for the left. Without a hit there is no tail.
4. Two more lines run from the speaker point to points 15 units to either side of the centre, across the direction to the speaker. Their hits give the two base corners of the wedge.
5. `balloonTailPairInset` turns each of the three hits into a pair of points across the edge, one point 1 unit outside and one 2 units inside, so that the tail overlaps the frame.
6. `balloonTailEndpointInset` keeps the inner points at least 8 units away from the corners of the balloon, so that the tail never starts in a rounded corner, and pushes them along the direction from the hit by 3 units for the middle line and 4 for the side lines.
7. `balloonTailEdgeIsRightOrBottom` returns 1 for the edges 1 and 2 and 0 for the edges 0 and 3. The result chooses between two texture columns of the tail (u 0x2750 or 0x2830), so that the shading of the tail matches the side it leaves from.

`balloonTailWedgeDraw` draws the wedge into the work page as a textured strip along the edge through the six points of the three pairs, then a fan of triangles from those points to the speaker point, clamped to the page, in the balloon colour. `balloonTailPasteDraw` draws the same wedge again on the screen during the paste, with its four points (the three hits and the speaker point) mapped back from the work page by `scratchWindowLocalToScreen`. That copy reaches outside the balloon rectangle, where the pasted sprite does not cover.

The diagram shows the three lines of a tail that leaves from the bottom edge.

```
            +--------------------------------------+
            |                                      |
            |                balloon               |
            |                   c                  |   c = centre of the box
            |               .   .   .              |   side lines aim 15 units
            +-------------x-----x-----x------------+   to either side of c
                           \    |    /                 x = edge hits (edge 2)
                            \   |   /
                             \  |  /
                              \ | /
                               \|/
                                S                      S = speaker point
```

The names of these files speak of singleton identifiers, gates and sources. The code holds the frame and the tail of the balloons, and `balloonBoxContains`, `balloonBoxEdgeHit` and `balloonBoxSet` are plain box geometry.

## Button pictures in the text

The button tags of a message become small pictures from the font texture drawn over the gap that the text packet leaves for them. When the reveal passes a button tag, `textScanTags` appends an entry with the tag position and the button number to the scratchpad list. `textPacketListProcess` measures where the tag sits in the window (`buttonPicturePositionGet`) and stores it with `buttonPictureAdd` in the **text tag table** `gButtonPictureTable` of `src/main/buttonPicture.c`.

| Button number | Tag | Width of the picture |
| --- | --- | --- |
| 0 | `<○>` CIRCLE | 19 pixels |
| 1 | `<×>` CROSS | 19 pixels |
| 2 | `<△>` TRIANGLE | 19 pixels |
| 3 | `<□>` SQUARE | 19 pixels |
| 4 | `<L1>` | 24 pixels |
| 5 | `<L2>` | 24 pixels |
| 6 | `<R1>` | 24 pixels |
| 7 | `<R2>` | 24 pixels |

The table has 20 entries of 0x20 bytes. `buttonPictureTableInit` clears it when the message system starts.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `s32` | `key` | The window the picture belongs to, 0 when the entry is free |
| 0x04 | `s8` | `buttonNumber` | The button number |
| 0x08 | `s32` | `textPosition` | The position of the tag in the text |
| 0x10 | `f32[2]` | `placementOffset` | The position of the picture as a fraction of the window width and height |
| 0x18 | | | 8 bytes that no function reads or writes (`unk_18` in `src/main/buttonPicture.c`). `buttonPictureTableInit` clears them with the table |

The position is stored as a fraction of the window size because a balloon changes its size. `buttonPicturePositionGet` takes the left end of the measured tag plus (1, 5) on a balloon or (0, 7) on a screen window and divides it by the window size. `buttonPictureAppendGifPackets` draws the pictures of one window. It skips entries of other windows and entries whose text position is not between the page start (+0x50) and the cursor (+0x54), so a picture appears when the reveal reaches it and disappears when the page turns. It multiplies the fractions by the current size, writes an alpha test and a blend mode for the first picture, and calls `buttonPictureDraw` for each.

`buttonPictureDraw` draws one sprite from the font texture. Pictures 0 to 3 are 19 by 19 pixels and lie side by side in an 18-pixel grid in the font texture. Pictures 4 to 7 are 24 by 19 pixels in a 23-pixel grid that starts at u = 72. Both rows are at v = 150.

`buttonPictureClearWindow` removes all pictures of a window. It runs when a page turns, when the window starts to close and when it is released. `buttonPictureCountFree` and `buttonPictureFindFree` count and find free entries. A full table drops new pictures.

The same file holds `pointPlaceAtAngles`, which rotates the point (0, 0, distance) by two angles with the matrix stack (`pointRotateAtAngles`) and adds the result to a base point with a vector addition. It places a point at a given distance and direction from another point and has no connection with the text tags.

## Keywords and follow slots

A `<k...>` tag marks a keyword in a balloon text. The keyword is drawn as a separate label that slides into the line and, for the person the player is facing, glows and pulses. It is also the name under which a place script waits for the player to talk to that person (`extalk.KeyWait(name)`, see [Events](../scripting/events.md#balloons-over-people)). The labels are kept in the eight **follow slots** of `src/main/keywordLabel.c`, `gKeywordLabels`, 8 entries of 0x40 bytes that `keywordLabelsClear` clears when the message system starts.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `u32` | `keywordText` | Pointer to the `<k` of the keyword in the text, 0 when the slot is free |
| 0x04 | `TextStep *` | `owner` | The window that holds the keyword |
| 0x08 | | | 8 bytes that no function reads or writes (`unk_08` in `src/main/keywordLabel.c`). `keywordLabelsClear` clears them with the slot |
| 0x10 | `f32[4]` | `source` | The rectangle of the keyword as fractions of the window size |
| 0x20 | `f32[2]` | `anchorOffset` | The centre of that rectangle, also as fractions |
| 0x28 | `s8` | `active` | Set when the reveal has reached the keyword |
| 0x2C | `f32` | `blend` | The animation value, see below |
| 0x30 | `f32[4]` | `screenPosition` | The point of the keyword in the scene |

The life of a slot follows the text.

1. `stepStateSetup` calls `textStepBindTags`, which calls `keywordLabelBind(window, text)` for each `<k` of the text. Each keyword takes the first free slot. With eight slots in use, further keywords get none.
2. When the reveal reaches the tag, `textScanTags` puts an entry of kind 1 into the scratchpad list. `textPacketListProcess` measures the tag (`textRectDivideBySize`, which measures the text from the page start to the tag and to its `>` and divides by the window size), takes the centre (`rectCentre`) and calls `keywordLabelActivate`, which stores the rectangle and the centre, marks the slot active and sets the blend to 1.0.
3. Every frame `keywordLabelsUpdate` lowers the blend of each active slot by 0.15 (`followBlendStep`). After the blend passes −3.5 it is raised by 3.5, so it runs in a cycle of about 23 frames once it is below 0. While the window is fully visible (+0x34 at 1.0), the slot computes the point of the keyword in the scene from the anchor of the balloon (+0x70) and its size on the camera plane (+0x80), and passes it to the display model of the speaker with `rgDispModelSetBalloonAnchor`. While the window is not fully visible, it clears that vector.
4. `keywordLabelRelease` frees the slots of a window whose keywords lie on the current page, and clears the vector of the display model. It runs when the page turns and when the window closes.

The source names the text pointer `keywordText` and the window range `startTime` and `endTime` (the page start at +0x50 and the page end at +0x58), as if they were times.

`keywordLabelsDraw(pageStart, cursor)` draws the keywords of the revealed part of the page. It is called by `stepStateLayoutText`, the text path of balloons, so keyword labels exist only in balloons. For each active slot it turns the fractions back into pixels with the current window size and builds a small font packet: a colour code (0x61447C0C), an alpha code, and the keyword text (`textCopyTagValue`). The label is printed 19 pixels right of the start of the gap that the text packet left for it.

- The alpha is (1 − b²) × 128 and the label starts b² × 30 pixels to the right, where b is the blend while it is above 0. A new keyword therefore slides in from 30 pixels to the right and fades in over about seven frames.
- When the window's speaker is the current talk partner (`talkPartnerGet` equals the speaker key at +0x5C), the font print gets `keywordGlowSend` as its callback, which draws an orange glow behind the label: an inner quad 3.75 pixels in from the label sides and 10 pixels in from its top and bottom, with colour 0x284080FF, and four bands that fade from that colour to transparent over 150 GS units (about 9.4 pixels) around it.
- For the current talk partner the label is printed a second time in another colour (0x6030A00C) with the alpha |sin(−b × 6.28 / 7)| × 128 while the blend is below 0, so it pulses once per cycle.
- `buttonPictureQueueAlphaTest` is queued with the position. It sets an alpha test and draws button picture 3 at the keyword, the SQUARE picture, which is the button that starts the conversation.

`keywordLabelAnyActive` tells whether any keyword is bound. `followSlotFindByKeyText` finds the slot whose keyword text equals a name, comparing from the character after `<k` (`xglStringCompareUntilEnd`). `followSlotFindByOwnerHandle` finds the slot of a speaker, `keywordLabelTextCopy` copies its keyword into a buffer, and `followSlotPositionGet` returns the two corners of the keyword in the scene (`followSlotCornerPositionsSet`). `talkPartnerTakeByName` in `src/main/talkPartner.c` uses these when a script waits in `KeyWait`: when SQUARE (pad bit 0x80) is pressed while the player faces a speaker whose keyword equals the wanted name, the speaker's balloons close, sound effect 0x17 plays and the pad vibrates.

The sequence diagram shows a keyword from the text to the conversation.

```mermaid
sequenceDiagram
    participant S as place script
    participant T as balloon text step
    participant F as follow slot
    participant D as display model
    participant P as player
    S->>T: extalk.Msg(owner, "... <kName> ...")
    T->>F: keywordLabelBind (text pointer)
    T->>F: reveal reaches the tag<br/>keywordLabelActivate
    loop every frame
        F->>F: blend -0.15, slide in, pulse
        F->>D: rgDispModelSetBalloonAnchor<br/>keyword point
    end
    P-->>F: faces the speaker<br/>glow, pulse, SQUARE picture
    S->>F: extalk.KeyWait("Name")
    P-->>S: SQUARE (0x80)
    S->>T: close the speaker's balloons
    T->>F: keywordLabelRelease
```

## Balloons over people

The balloons that float over people in the field are text steps kept in 24 **balloon slots** of 0xD0 bytes at the start of the message block, `gNpcBalloonRecords`. `extalk.Msg` starts one through `balloonStart` in `src/main/messageRuntime.c`, described on [Events](../scripting/events.md#balloons-over-people).

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `s32` | `active` | 1 while the slot is in use |
| 0x04 | | | 12 bytes that no function reads or writes (`unk_04` in `src/main/npcBalloon.c` and in the slot views of `src/main/messageRuntime.c`) |
| 0x10 | `TextStep` | `tagFlags` ... | The balloon's text step, 0xB0 bytes, with text flags 0x5 |
| 0xC0 | `s32` | `speaker` | The speaker, the actor number used with `rgDispModelGetActorId` |
| 0xC4 | `f32` | `hearRange` | The hearing range. Default 5.0, or the value of `HearReserve` |
| 0xC8 | `f32` | `scale` | The size factor. Default 1.0, or the value of `ScaleReserve` |
| 0xCC | `f32` | `sideAngle` | The side angle of the balloon. 1000.0 until it is chosen |

`npcBalloonStart` fills these fields. `npcBalloonSetHearRange` and `npcBalloonSetScale` change the range and the size. `npcBalloonRelease` releases the text step (`stepStateResetToPending`) and clears the slot.

`npcBalloonUpdate` runs once per frame for every active slot, called by `messageWindowsUpdate`. It places the balloon in the scene and then runs the text step like any other window.

1. It takes the player (actor 0) and the speaker with `rgDispModelGetActorId`. `speakerHeadPointGet` gives the head point of the speaker: the speaker's stored point moved by 0.95 of the height of its extent.
2. On the first frame, while the angle is still 1000.0, it projects the head point to the screen and stores `xglAtan2(−y × 0.5, 320 − x)`. A speaker left of the screen centre gets an angle near 0 and a speaker right of it an angle near π, so the balloon leans toward the middle of the screen. The angle stays fixed for the life of the balloon.
3. The point of the tail is the head point plus 0.25 units in the direction of the angle, in the plane of the camera (`xglStudioCameraPlaneOffset`). `textStepSetPosition` stores it and sets text flag 0x20.
4. The size of the balloon in the scene is the window size in pixels times the size factor / 60. The balloon's top-left corner is placed at the tail point, moved by half the width times (cos(angle) − 1) sideways and by the height plus 0.25 upward. A balloon of a speaker on the left therefore hangs to the right of the point, and one on the right hangs to the left. `balloonSetRectFromPoint` in `src/main/textStep.c` stores the corner and the size at +0x70 and +0x80 and projects both corners to the screen.
5. When the projected height is more than 1.25 times the natural height times the size factor (the speaker is close to the camera), the size is shrunk by that ratio and the rectangle is computed again. A balloon is therefore never drawn larger than 1.25 times its natural size.
6. The visibility (+0x34) becomes `speakerHearingFalloff(range, player, speaker)`: the strength value of the speaker (+0x98 of its record) within the range less 1.5 units, fading linearly to 0 over the last 1.5 units, and 0 beyond the range. A person's balloon is therefore only readable when the player stands close enough, and the hearing range of `HearReserve` sets how close.
7. The sort key (+0x30) becomes the distance between the speaker and the camera, so far balloons are drawn first and near ones over them.
8. `textStepUpdateFrame` runs the text step.

```mermaid
flowchart TD
    A["npcBalloonUpdate"] --> B["head point = stored point<br/>+ 0.95 x height"]
    B --> C{"angle == 1000.0?"}
    C -- yes --> D["project head point<br/>angle = atan2(-y/2, 320 - x)"]
    C -- no --> E
    D --> E["tail point = head point<br/>+ 0.25 toward angle"]
    E --> F["size = window size x scale / 60<br/>corner beside the tail point"]
    F --> G["project the two corners<br/>balloonSetRectFromPoint"]
    G --> H{"projected height<br/>> 1.25 x natural?"}
    H -- yes --> I["shrink and project again"]
    H -- no --> J
    I --> J["visibility = falloff of the speaker<br/>at the player, range, 1.5 fade"]
    J --> K["sort key = camera distance"]
    K --> L["textStepUpdateFrame"]
```

The balloon slots are also given render flags by `balloonNearestSelect`, which marks the balloon nearest to the player each frame. Those flags land in the text flags of the step, see [Events](../scripting/events.md#balloons-over-people).

`effectPulseCurve` and `effectPulseSinCurve` in the same file compute two curves of a phase (a clamped ramp 1.5 × phase − 0.25, mapped to 2 × (1 − r²) − 1 or to sin((1 − r²) × π) × 0.5). No C code calls them.

## Face pictures

The event windows of `talk.EvtMsg` show the face of the speaker beside the text. Each of the two event windows has one face entry of 0x14 bytes in the message block, which `src/main/facePicture.c` handles as a `FacePicture` and, in its first half, as a `FacePictureView`.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `u8` | `sideA` | The screen corner of the current face, 0 to 3 |
| 0x01 | `u8` | `sideB` | The corner of the previous face |
| 0x02 | `s8` | `colorMode` | 1 when the face is darkened |
| 0x03 | `s8` | `shown` | 1 while the face is shown. The face fades in while it is 1 and out while it is 0 |
| 0x04 | `TextureRef *` | `textureRefA` | The texture of the current face |
| 0x08 | `TextureRef *` | `textureRefB` | The texture of the previous face |
| 0x0C | `f32` | `tailLevel` | The cross-fade from the previous face, 1.0 down to 0 |
| 0x10 | `f32` | `fadeLevel` | The fade, 1.0 for hidden and 0 for shown |

`eventMessageStart` sets the face with `facePictureSet(entry, channel, picture)`, which keeps the old corner and texture as the previous ones and clears the darkening. When the window was closed it enables the entry (`faceEntrySetEnabled` sets +0x03 and a fade level of 1.0). When the window was open and the picture changed, `faceEntryResetScale` sets the cross-fade to 1.0. The other speaker's face gets `colorMode` 1. The channel number is the corner.

| Corner | Position of the picture | Mirrored |
| --- | --- | --- |
| 0 | (20, 10) | no |
| 1 | (332, 10) | yes |
| 2 | (20, 278) | no |
| 3 | (332, 278) | yes |

These come from `gFaceCornerTable`. With the text origins of the event windows, a face of corner 0 sits left of the text at (180, 32) and a face of corner 1 right of the text at (20, 32), and the same at the bottom.

`facePictureStep` runs every frame from `eventWindowsUpdate` for each open event window. It moves the fade level by 0.058 per frame toward 0 while the face is shown and toward 1.0 while it is not, and lowers the cross-fade by 0.05 per frame to 0. `facePictureDraw` draws the face from `messageModeLabelDraw`.

- Without a cross-fade the face is drawn with the strength r = `clampedRamp(1 − fade, 0.53, 0.47)`. A face therefore stays invisible for the first 9 frames of its fade and is fully there after about 17.
- During a cross-fade the new face gets `clampedRamp(1 − c, 0.6, 0.4)` and the old face `clampedRamp(c, 0.6, 0.4)`, where c is the cross-fade value. When both faces have the same corner, the old face gets 1 minus the new face's weight instead and both stand at the corner, so one face dissolves into the other. When the corners differ, the old face leaves in the first 8 of the 20 frames and the new face arrives in the last 8.
- `facePictureSlideOffset` moves a face that is not fully there by (1 − r)² × 15 pixels outward, to the left for the corners 0 and 2 and to the right for 1 and 3, so a face slides in from the edge of the screen while it fades in.

`clampedRamp(position, start, travel)` returns 0 before `start` and (position − start) / travel after it, clamped to 1.

`facePictureBatchEmit` draws one face. It uploads the texture (`xglPacketTextureTrans`), copies the 50-doubleword packet template `gFacePacketTemplate` into a scratch packet and patches it. The face is a 160 by 160 pixel picture drawn as three bands of a triangle strip: the top 15 pixels fade in from transparent, the middle is at the full strength r × 128, and the bottom 15 pixels fade out to transparent. The colour is grey 0x808080, or the dark 0x404040 for a darkened face. For the corners 1 and 3 the texture coordinates are swapped left to right, so the face looks toward the middle of the screen.

The names of this file speak of blend channels, blend modes and levels. The record is a face picture with a fade and a cross-fade. `textStepBeginClosing`, which sets +0x38 to 1.0 and adds bit 0x4 to the first word, is used on text steps, where it starts the closing animation. On a face entry it would mean nothing.

## Paged tables

The menu screens keep their lists in **paged tables**, the 0x3C-byte `PagedTable` of `src/main/pagedTable.c`. A table holds an array of entries, each a pointer (usually to a text) with a 16-bit key, a cursor, a page size and the first visible entry, and turns the pad into cursor moves, page turns and a confirm or cancel result. The main menu (`src/main/mainMenu.c`), the save screen (`src/main/saveScreen.c`), the shop and the picture stream player (`src/main/shopScreen.c` and `src/main/sceneList.c`, see [The shop](../game/shop.md)) set up tables with `pagedTableInit`, and the equipment code of [Party and growth](../game/party-and-growth.md) marks entries in them.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `u16` | `cursor` | The selected entry |
| 0x02 | `u16` | `filledEntryCount` | The number of entries |
| 0x04 | `u16` | `pageSize` | Entries per page, 0 for one page with all entries |
| 0x06 | `u16` | `altPageSize` | Navigation options, see the next table |
| 0x08 | `s32[4]` | `textBox` | Offset and size of the text block, set by `pagedTableSetTextBox` |
| 0x18 | `s32` | `headerSize` | The column width given to `pagedTableSetTextBox`, 0x40 after init |
| 0x1C | `s32` | `headerOffset` | The row height given to `pagedTableSetTextBox`, 0x18 after init |
| 0x20 | `s32` | `flags` | Behaviour flags, see below |
| 0x24 | `void **` | `entryPointers` | One pointer per entry |
| 0x28 | `u16 *` | `entryKeys` | One key per entry |
| 0x2C | `s8 *` | `entrySlotBytes` | One highlight level per visible row |
| 0x30 | `s8 *` | `entryFlags` | One brightness level per entry |
| 0x34 | `u16` | `capacity` | Room for entries. A table with capacity 0 has no arrays and only counts |
| 0x36 | `u16` | `pending` | The first visible entry |
| 0x38 | `f32` | `wavePhase` | Phase of the highlight pulse |

The arrays come from a pool of 0x4000 bytes that `pagedTablePoolInit` takes once from the memory pool (`memPoolAlloc`) and that a menu screen rewinds when it starts. `pagedTablePoolAlloc` hands out blocks from it with a bump pointer, rounded up to 4 bytes, and `pagedTablePoolShutdown` frees it. A table with capacity n takes 4n bytes of pointers, 2n of keys and n each of highlight and brightness levels.

The key of an entry holds its kind in the bits 0 to 2 (kind 1 means the pointer is a text, which `pagedTableSetTextBox` measures) and these flag bits.

| Bit | Meaning |
| --- | --- |
| 0x100 | Disabled. The entry is greyed and confirming it plays the error sound and gives no result |
| 0x200 | A gap follows the entry |
| 0x400 | Hidden |
| 0x800 | Drawn in the disabled colours |
| 0x8000 | The frame of the entry ignores the fade |

The field `altPageSize` is named like a second page size, but every caller uses it as a set of options for the navigation.

| Bit | Meaning |
| --- | --- |
| 0x1 | The cursor stops at the ends instead of wrapping |
| 0x4 | The cursor stays in the current page. A fresh press at an end jumps to the other end of the page |
| 0x8 | Horizontal list: LEFT and RIGHT move the cursor, UP and DOWN turn pages |
| 0x10 | The other direction turns pages: LEFT and RIGHT in a vertical list |
| 0x20 | The button pairs 0x90 and 0x60 of the pad's second word turn pages back and forward |
| 0x40 | No movement at all |
| 0x80 | CIRCLE gives no result |
| 0x100 | CROSS gives no result |

The table flags at +0x20 have these meanings.

| Bit | Meaning |
| --- | --- |
| 0x1 | The cursor row does not pulse |
| 0x2 | The highlight levels are kept per entry, not per visible row |
| 0x4 | Scroll mode: the visible window follows the cursor entry by entry instead of jumping a whole page |
| 0x8 | Play sounds |
| 0x10 | The pulse is held at phase 0 |
| 0x20 | Every row pulses, not only the cursor row |
| 0x40 | No confirm sound |

### Navigation

`pagedTableUpdate(table, &result)` is called once per frame by the menu. `pagedTableUpdateCursorFromStatus` reads the pad state of `src/main/padStatus.c`: the repeated buttons, which fire on a press and then again while a button is held, and the fresh presses.

1. With option 0x40 or an empty table, nothing moves.
2. The direction buttons are UP (0x1000) and DOWN (0x4000), or LEFT (0x8000) and RIGHT (0x2000) with option 0x8. A repeated press moves the cursor by one. At an end, a fresh press wraps to the other end unless option 0x1 is set, while a held button stops there. With option 0x4 the same happens inside the current page.
3. The page buttons, when the options allow them and the list is longer than one page, move the cursor by a page length back (to 0 at most) or forward (to the last entry at most).
4. CIRCLE alone (`menuPadConfirmPressed`) gives the result cursor + 1 unless option 0x80 is set. CROSS alone (`menuPadCancelPressed`) gives the result ~cursor, a negative number, unless option 0x100 is set. Otherwise the result is 0.

The function returns bits: 1 for a move, 2 for a page turn, 4 for a confirm and 8 for a cancel. When anything happened, `pagedTableUpdate` then updates the first visible entry. In scroll mode it moves the window by one entry, or by a page after a page turn, until the cursor is visible, and keeps the window inside the list. Otherwise the first visible entry is the start of the cursor's page. A confirm on a disabled entry is turned into result 0. With table flag 0x8 the table plays sound cues through `seVoiceStartDefault` (see [Audio](../architecture/audio.md)): 1 for a move, 2 for a confirm (unless flag 0x40), 8 for a cancel and 3 for a confirm on a disabled entry. Any of these restarts the pulse at phase 0.

```mermaid
flowchart TD
    A["pagedTableUpdate"] --> B{"option 0x40<br/>or empty?"}
    B -- yes --> R
    B -- no --> C["direction buttons<br/>UP/DOWN or LEFT/RIGHT"]
    C --> D{"at an end?"}
    D -- "no, repeated" --> E["cursor +- 1<br/>bit 1"]
    D -- "yes, fresh press" --> F{"option 0x1?"}
    F -- no --> G["wrap to the other end<br/>(page end with 0x4)"]
    F -- yes --> H["stay"]
    E --> P
    G --> P
    H --> P
    P["page buttons<br/>cursor +- page length, bit 2"] --> R
    R{"CIRCLE alone?"} -- "yes, no 0x80" --> S["result = cursor + 1<br/>bit 4"]
    R -- no --> T{"CROSS alone?"}
    T -- "yes, no 0x100" --> U["result = ~cursor<br/>bit 8"]
    T -- no --> V["result = 0"]
    S --> W{"entry disabled?"}
    W -- yes --> X["result = 0<br/>sound 3"]
    W -- no --> Y["sound 2"]
    U --> Z["sound 8"]
    E -.-> Q["sound 1"]
```

The other functions of the file are small. `pagedTableAppend` adds an entry at the end, `pagedTableSetEntry` replaces one, `pagedTableSetCount` and `pagedTableClampFilledCount` change the count and pull the cursor back into the list, `pagedTableSeek` and `pagedTableSetCursor` place the cursor, `pagedTableMoveCursor` moves it by any amount with wrapping, and `pagedTableStepCursorUnmasked` moves it until it reaches an entry whose key has none of the given bits, which skips disabled entries. `pagedTableGetPageLength`, `pagedTableGetPageIndex`, `pagedTableGetPageStart`, `pagedTableGetPageOffset` and `pagedTableGetPageCount` give the page arithmetic. `pagedTableGetStatus` returns bit 0 when entries are hidden above the visible window and bit 1 when entries follow below it, which the menus use for their scroll arrows.

`pagedTableSetTextBox(table, alignment, width, rowHeight)` lays out the text block. Its height is the page length times the row height, and its width is the given width or, with width 0, the widest text entry (`xglFontGetFormattedWidth`). The low two bits of the alignment centre (1) or right-align (2) the block horizontally and the high nibble does the same vertically. In a horizontal list the width is the page length times the column width.

### The highlight pulse

`pagedTableAnimateSlots` runs every frame. The phase advances by 0.0785 radians (one turn in 80 frames) and the target level is cos(phase) × 32 + 96, from 64 to 128. The highlight level of the cursor row, or of every row with flag 0x20, moves toward the target by at most 16 per frame. The level of all other rows falls by 16 per frame to 0. The brightness of each entry moves toward 48 for a disabled entry and toward 128 for the others, also by 16 per frame. `pagedTableGetSlotByte` and `pagedTableGetFlagByte` hand these levels to the drawing code of the menus, which uses them as alpha.

`sbNativePartyInit`, which also lives in `src/main/pagedTable.c`, is the script native `ptInit` of `src/main/partyNatives.c` and calls `newGameStateReset`, described below.

## Frame sheets

A **frame sheet** (`TiFrameSheet` in `src/main/sheetFrame.c`) is the grid of dark boxes and thin lines that a menu list is drawn in. Its coordinates are GS coordinates with 16 units per pixel.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `const char *` | `title` | The heading of the first cell |
| 0x04 | `const char *` | `messageText` | The heading of the second cell |
| 0x08 | `const char *` | `textB` | The heading of the third cell |
| 0x0C | `s8` | `columns` | Columns of the grid |
| 0x0D | `s8` | `rows` | Rows of the grid |
| 0x0E | `u8` | `valueColumn` | Offset of the first number column in steps of 5 pixels |
| 0x0F | `u8` | `valueColumnB` | Offset of the second number column |
| 0x10 | `u16` | `originX` | Left edge |
| 0x12 | `u16` | `originY` | Top edge |
| 0x14 | `u16` | `cellWidthA` | Width of the first cell of a column |
| 0x16 | `u16` | `cellWidthB` | Width of the second cell |
| 0x18 | `u16` | `cellWidthC` | Width of the third cell |
| 0x1A | `s16` | `entryCount` | The number of entries |
| 0x1C | `s16` | `scrollEntry` | The first visible entry |

Each column of the grid is up to three cells wide. `sheetFrameDrawGrid` draws each cell that has a width as a blended box (`xglFontDrawBoxBlend`, inset 2) with the colours 0x73221E1D and 0x73312A29, and one line per row in 0x73423732, inset 2 pixels from the cell sides. The rows are 22 pixels apart (0x160), the first line lies 15 pixels below the top, and the whole grid is rows × 22 + 31 pixels high. The three headings are printed in 0x80562E2D at a small size (scale 0xD), the title 9 pixels from the left edge and the other two centred in their cells.

`sheetFramePosition(position, sheet, entry)` converts an entry into a cell. The entry minus the first visible entry gives the cell number, which must lie inside columns × rows. The cell is at column number % columns and row number / columns, 2 pixels inside the column and on the row's line. The other functions draw in that cell.

- `sheetFrameDrawHighlight` draws a highlight 23 pixels high across the column, as two halves that fade from the given colour toward the middle and the ends (`fontQueueRectTwoColors` with the masks 0x1010 and 0x101). `sheetFrameSetCellAlpha` in `src/main/partyRoster.c` draws it in 0xE3FF5F with a given alpha.
- `sheetFrameDrawText` prints a text in a given colour 7 pixels into the cell.
- `sheetFrameDrawValue` and `sheetFrameDrawValueB` draw a number (`xglFontDrawDigitsLower`) in the first or second number column.
- `sheetFrameDrawMarker` draws a highlight panel 4 pixels left of the grid at the row (`xglFontQueueHighlightPanel`).
- `sheetFrameDrawLabelColumn` draws a narrow column with its own box and lines 16 to 5 pixels left of the grid and a black sprite over the 5 pixels between them.
- `sheetFrameDrawBox` hands a 16-pixel strip right of the grid to `scrollBarDraw` with the entry count, the row count and the first visible entry, which draws the scroll bar.

`tiSheetCopyFields` copies the entry count and the first visible entry of a paged table into a sheet, and `tiSheetCopyTrailingField` only the first visible entry. A menu keeps a table for the logic and a sheet for the picture, and these two functions keep them in step. The main menu, the shop and the scene slots (`src/main/hudPanels.c`, see [Battle HUD](../game/battle-hud.md)) draw sheets.

`pagedTableDrawCellRow(x, y, table)`, in the same file, draws the entries of a table as a row of picture cells centred on x. Each entry pointer is a cell of the font sprites (`fontDrawRectOfCell`), 30 pixels apart, brightened by its highlight level. Arrows point left and right beside the row (`fontDrawRotatedSpriteU143` in 0x80562E2D), and each cell gets a panel frame in 0x71802F with its highlight level as alpha. The shop uses it.

```
 originX - 16   originX                                         right of the grid
   +------+ ### +--------------+--------------+--------------+ +--+
   | lab  | ### |    title     |   heading    |   heading    | |  |
   |------| ### |--------------|--------------|--------------| |##| scroll bar
   |      | ### |  cell 0      |              |   123        | |  |
   |------| ### |--------------|--------------|--------------| |  |
   |      | ### |  cell 1      |              |   45         | |  |
   +------+ ### +--------------+--------------+--------------+ +--+
                  cellWidthA     cellWidthB     cellWidthC
          rows are 22 px apart, first line 15 px below the top
```

## The help line

The **help line** is the band at the bottom of a menu screen that explains the selected item. It is `src/main/helpLine.c`. Its text is a text pointer (`helpLineSetText`, `gHelpLineText`).

`helpLineSetText(text)` sets a new text when it differs from the current one. It expands the button escapes of the text in place (`xglFontExpandButtonEscapes`), so the text shows button pictures, measures its lines and width, and sets the target offset to 20 pixels per line. A text of 0x1E1 pixels or more is marked for scrolling. With no text the target offset is −24, which moves the band below the screen. `helpLineUpdate` runs every frame.

- The reveal counter `gHelpLineDrawLimit` grows by 16 per vertical blank (`gVsyncsPerFrame`) up to 0x320 while a text is set, or up to 0x100 without one.
- A scrolling text first waits until the counter has crept on from 0x320 to 0x349 by one per vertical blank, then moves left by one pixel per vertical blank and wraps around after its width plus 32 pixels.
- The offset moves toward its target by 4 pixels per frame, so the band rises and falls smoothly when the number of lines changes.

`helpLineDrawRow(y)` draws the band with its top at y minus the offset, or twice side by side while the text scrolls. The menus call it with y 415 (0x19F). `helpLineDraw` draws one copy.

1. With the background, a dark sprite in 0x80141414 from the top of the band to the bottom of the screen, and a thin strip 2 pixels below its top in 0x80AC5B5A from x 59 to 452, which fades to transparent between 12 and 59 and between 452 and 499.
2. The text in grey (0x70, 0x70, 0x70), 6 pixels below the top, with spaces as possible line breaks (`xglFontCopyWithSpaceBreaks`).
3. A 14 by 13 pixel marker from the font texture, 15 pixels left of the text and 10 pixels below the top. During the first 0x100 of the reveal it slides in from 128 pixels further right and fades in.
4. A scissor that opens from the left to x = 24 + (reveal − 0x100), so the text is uncovered from left to right during the next 0x200 of the reveal.
5. A button picture that `src/main/fontQueue.c` asked for through `gPendingGlyphRequest` and its position and shade, drawn once and then cleared.

`helpLineSnapOffset` moves the band to its target at once, `helpLineGetText` returns the text and `helpLineReset` clears everything. `helpLineGetOffset` in `src/main/partyRoster.c` returns the current offset. The menus draw the key guide at 398 (0x18E) minus this offset, so the key guide rides above the help line.

## The key guide

The **key guide** is the row of button pictures and short texts at the bottom right of a menu screen that says what each button does. It is `src/main/keyGuide.c` and holds up to 8 entries of a button mask and a text.

| Function | What it does |
| --- | --- |
| `keyGuideAddEntry(mask, text)` | Sets the text of the entry with that button, or adds an entry |
| `keyGuideRemoveEntry(mask, text)` | Removes an entry |
| `keyGuideClearEntries` | Empties the new list |
| `keyGuideCommit` | Starts the cross-fade and measures the list |
| `keyGuideUpdate` | Runs the fade and the scroll |
| `keyGuideDrawAt(y)` | Draws the guide |
| `keyGuideSetStandard(flags, text)` | Builds a standard guide from a set of flags |
| `keyGuideReset` | Clears the guide |

The width of an entry is its text width × 12 / 16 + 8, since the text is drawn at three quarters of its size, plus the button picture: 17 pixels for a face button (mask 0xF0) and 22 pixels for a shoulder button. The guide scrolls when its total width is 0x1ED (493) pixels or more.

`keyGuideCommit` sets the fade to 0x80. `keyGuideUpdate` lowers it by 16 per vertical blank, and when it reaches 0 the new list becomes the shown list. While the fade runs, `keyGuideDraw` draws the entries both lists share once at full strength, the rest of the new list with alpha 0x80 − fade and the rest of the old list with alpha fade, so the changed part of the guide cross-fades in about eight frames. The guide is right-aligned at x 502 (0x1F6), in the colour (0x5A, 0x5C, 0x78), each entry as its text followed by its button picture (`xglFontQueueFlaggedRow`). A scrolling guide moves left by one pixel per vertical blank, wraps at its total width and is drawn twice. A guide that stops scrolling slides back to its place.

`keyGuideSetStandard` builds the usual guides from the message table (`messageTextGet`, see [Fonts and text](fonts-and-text.md)).

| Flag | Entries |
| --- | --- |
| 0x1 | TRIANGLE (0x10) with message 0x20 |
| text given | SQUARE (0x80) with that text |
| 0x2 | CROSS (0x40) with message 0x1F |
| 0x4 | CIRCLE (0x20) with message 0x1E |
| 0x8 | R1 (0x8) with message 0x22, and L1 (0x4) without text |
| 0x10 | R2 (0x2) with message 0x23, and L2 (0x1) without text |
| 0x20 | R2 (0x2) with message 0x2C, and L2 (0x1) without text |

The pairs of shoulder buttons appear as two pictures with one text, the usual way to show "L1/R1: switch". The names `keyGuideSetStandard` and `keyGuideReset` suggest the memory card, but both only handle the key guide. The main menu, the save screen, the shop, the stream player, the database screens (`src/main/dataMode.c`), the budget display, the game's main sequence, the scene system and the sound screens all use the key guide.

## The Yes/No prompt

The **Yes/No prompt** asks a question with two answers in a box in the middle of the screen. The source calls its 0xC-byte record `ChoicePrompt` and keeps it in `src/main/partyRoster.c`. The main menu, the save screen, the shop and the scene list use it.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `const char *` | `text` | The question, drawn above the answers |
| 0x04 | `s32` | `width` | Width of the box, at least the text width + 48 |
| 0x08 | `u8` | `state` | The selected answer: 0 for message 0x74, 1 for message 0x75 |
| 0x09 | `u8` | `negative` | The highlight weight of the first answer, moving toward (1 − state) × 128 |
| 0x0A | `s8` | `fadeIn` | The fade in |
| 0x0B | `u8` | `flag` | The fade out. 0x80 while the prompt is open, falling to 0 once an answer is chosen |

`choicePromptInit(prompt, text, initial, width)` starts it with the first answer selected, or the second when `initial` is positive. `choicePromptInitNoText` does the same without a text. `choicePromptUpdate(prompt, active)` runs one frame.

- While active, CROSS alone selects the second answer and decides. CIRCLE alone decides on the selected answer. UP or DOWN (0x5000) switches the answer and plays sound 1. The function returns 1 on the frame of a decision.
- The fade in rises by 16 per vertical blank while the prompt is active. After a decision the fade out falls by the same amount, and the highlight weight moves toward the selected answer.

`choicePromptClose` starts the fade out from outside.

`choicePromptDraw(prompt, focused, y)` draws the prompt centred on x 256 with its top at y. The box is 83 pixels high, in 0x272120 with an inner panel in 0x554643 from 4 to 27 pixels below its top, both at alpha 0x73 times the fades. Three lines in 0x3C312F at 30, 52 and 74 pixels separate the question and the two answers. The question is printed in (0x2D, 0x2D, 0x56). With `focused` set, a highlight bar in 0xF98980 lies under the selected answer. Otherwise both answers get a bar in 0xE3FF5F, weighted by the highlight weight and pulsing with the menu's pulse value (`menuPulseFastGet`). The answers, messages 0x74 and 0x75 of the message table, are printed centred at 30 and 52 pixels, the selected one in (0x40, 0x44, 0x7C) when focused or (0x5D, 0x7B, 0x76) when not, the other in grey (0x62, 0x62, 0x62). The source shows that CROSS answers with the second message, so message 0x75 is the negative answer.

```mermaid
stateDiagram-v2
    [*] --> Open: choicePromptInit
    Open --> Open: UP / DOWN<br/>switch answer, sound 1
    Open --> Decided: CIRCLE<br/>selected answer
    Open --> Decided: CROSS<br/>second answer
    Decided --> FadingOut: flag falls by 16<br/>per vertical blank
    FadingOut --> [*]: flag reaches 0
```

## The save file list scroll bar

The save screen keeps the list of save files in an `McFileList` (see [Save data](../architecture/save-data.md)). Three functions of `src/main/partyRoster.c` handle its scroll bar, which starts with a draw entry of 0x1C bytes.

- `mcFileListScrollInit(list, position, limit)` resets the draw entry of the bar, sets its value, flag 1 and alpha 0x80, and sets the limit, the shown value 0 and the target 0.
- `mcFileListScrollAdd(list, delta)` moves the target by delta and keeps it between 0 and the limit.
- `mcFileListScrollStep(list, step)` moves the shown value toward the target by at most `step` and sets the scale of the bar to shown value × base / limit, so the bar grows smoothly with the position in the list.

`gaugeBarDrawAt` in the same file positions a draw entry and draws a gauge bar with it (`hudGaugeBarDraw`). The save screen calls it.

## Party rosters and the new game reset

The rest of `src/main/partyRoster.c` holds the party data that the menus show, and the reset of a new game. Its subject belongs to [Party and growth](../game/party-and-growth.md) and [Save data](../architecture/save-data.md), and it is summarised here because it lives in this file.

`gBattleRosterTable` (0x2B0 bytes) starts with two **rosters** of 0x10 bytes: a count, a cursor and up to 14 entry ids. Roster 0 holds the characters, ids below 0xD, at most 7 of them. Roster 1 holds the E.S., ids 0xD to 0x10, at most 4. The cursor of a roster can only stand on its first three entries, and in roster 0 only on a character id below 8 (`battleRosterCursorSet`). `battleRosterEntryIdAdd` adds an id to its roster and sets its bit in the entry mask at +0x20, `battleRosterEntryIdRemove` removes it and lets the cursor follow, `battleRosterEntrySwap` swaps two places, and `battleUpdateEntryKinds(a, b, c)` puts up to three ids into the first three places of their roster, adding them when needed. The script natives of `src/main/partyNatives.c` call these (see [Natives](../scripting/natives.md)). `battleRosterHeaderPairSet` stores the two guest ids of the native `ptSetGuest`.

`battleRosterLinkedEntryIdGet(es, n)` returns the n-th character linked to an E.S., from the table {7, 6}, {3, 4}, {5, 1}, {2, 0} for the E.S. 0xD to 0x10, counting only characters that are in roster 0. The status windows and the budget display use it to show who belongs to an E.S.

`newGameStateReset` starts a new game. It is called through the native `ptInit`.

1. It clears `gBattleRosterTable` (0x2B0 bytes) and the play header `gSaveGameHeader` (0x2C bytes).
2. It reads the clock and stores the start time of the game.
3. It writes a starting value into the first of two equipment slots of the character records 1 to 10 (1, 0xC, 0x1B, 0x25, 0x34, 0x41, 0x51, 0x61, 0x62, 0x63), and into both slots of the E.S. records 13 to 16 (0x6E and 0x6C, 0x7E and 0x80, 0x8E and 0x8F, 0x9E and 0).
4. It clears several regions of the save image and resets the aged entries (`xglMcAgedEntriesReset`).
5. When `gEpisodeTwoBonusFlag` is set, it gives one item of group 2, entry 0x4D (`itemCountSet`).
6. It sets the file index to −1 and the save counters to 0.

The file name `partyRoster.c` fits only this last part. The Yes/No prompt, the file list scroll bar and the sheet helpers are menu widgets.

## Resets and start-up

The message windows and the menu widgets are reset at different times.

| Function | File | Clears | Called by |
| --- | --- | --- | --- |
| `buttonPictureTableInit` | `src/main/buttonPicture.c` | The 20 button pictures | `messageSystemInit`, which `messageSystemBegin` also runs |
| `keywordLabelsClear` | `src/main/keywordLabel.c` | The 8 follow slots | `messageSystemInit` through `followSlotsClearAll` |
| `nameplateResetInactive` | `src/main/windowFrame.c` | The grey name plate switch | `messageSystemInit` |
| `balloonBatchPendingClear` | `src/main/balloonCompositor.c` | The pending balloon paste | `drawListRender` each frame |
| `textStepInitDefaults` | `src/main/textStep.c` | One text step | every window that opens |
| `keyGuideReset` | `src/main/keyGuide.c` | The key guide | the menu screens when they start |
| `helpLineReset` | `src/main/helpLine.c` | The help line | the menu screens when they start |
| `pagedTablePoolInit` | `src/main/pagedTable.c` | Rewinds the table pool | the menu screens when they start |
| `pagedTablePoolShutdown` | `src/main/pagedTable.c` | Frees the table pool | the menu screens when they end |
| `newGameStateReset` | `src/main/partyRoster.c` | The party rosters and the play header | the native `ptInit` |

The message system is started for every place by `messageSystemInit` and for the minigame by `messageSystemBegin` (both in `src/main/messageControl.c`), and it is stopped by `messageSystemShutdown`. The frame counter `gTextStepCounter` of the page cursor runs on through all of them.
