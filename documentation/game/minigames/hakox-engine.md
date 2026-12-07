# The HaKox board engine

*HaKox* ("HaKox!? Surrealistic Puzzle Action", *GeMix* in Japan) is the puzzle
minigame of Xenosaga Episode III. It is played on a terminal of the Merkabah
showroom in Fifth Jerusalem and later in the bar of the Elsa. Up to four small
characters appear on start cells of a three-dimensional board of blocks and
walk on their own. The player cannot steer them. The player holds the face
buttons instead, and each button pushes out the *gimmick blocks* of its colour
along their paths. A gimmick can carry a character, push it into a new
direction, launch it across a gap or crush it against a wall. A character that
reaches a goal cell leaves the board, and a stage is cleared when enough
characters have escaped.

The whole minigame lives in the overlay `OV04.OVL`, which is loaded at
`0x00A80000`. This page describes the engine of that overlay: the board and its
cells, the cell kinds and the rules they impose, the gimmicks, the characters
and their states, the conditions that win or lose a stage, the stage scripts of
the tutorial stages, the board editor, the camera, the lights, the 3D pool of
models and particles, the 2D sprites and the geometry helpers. The main loop,
the screens and menus, the options, the passwords, the best records, the HUD
counters, the voices and the file loading belong to the
[HaKox page](hakox.md).

The source uses its own words for the pieces. A cell is addressed by a *cell
group*, a *row* and a *column*. Gimmick blocks are called *lifts*, start cells
*kind C* and goal cells *kind D*. The characters are *moving actors* and the
models of the board are *transforms*. A table of Japanese debug labels left in
the overlay gives the original words: キャスト (cast) for the characters,
ギミック (gimmick) for the lifts, チップ (chip) for the cell models and
スプライト (sprite) for the 3D model pool (see
[Leftovers of a debug viewer](#leftovers-of-a-debug-viewer)).

[← Back to the overview](../../README.md)

## Files

Every file has a header of the same name in `include/ov04/`. The shared
types are in `include/ov04/board.h` and `include/ov04/screen_mode_control.h`.

| File | Contents |
| --- | --- |
| `src/ov04/board_setup.c` | Clearing boards (`boardClear`), building the models of a board (`boardModelsCreate`), the master code pattern, shifting the whole board (`boardShift`), an unused random block filler, the cell kind table `gBoardCellKindTable` and the rank and board text prefixes |
| `src/ov04/board_play.c` | The editor rules (`boardPlaceCell`, `boardRemoveCell` and the four placement checks), lifts in the editor (`boardPlaceLift`, `boardSetLiftPath`, `boardRemoveLift`), the start of play (`boardPlayStart`), the board change animation (`boardLoadStart`, `boardLoadUpdate`), the editor frame (`boardEditorOpen`, `boardEditorUpdate`), the gimmicks in play (`boardLiftsUpdate`), cell models (`boardCellTransformSetup`), the per-frame update of the characters (`actorTableUpdate`) and of the 3D pool (`transformPoolUpdateDraw`), stage files (`boardSaveStageFile`, `boardLoadStageFile`), and the collision probes of the characters |
| `src/ov04/board_script.c` | The stage script interpreter (`boardScriptUpdate`, `boardScriptFindSection` and the twenty command handlers) and its data: the operand count table `gBoardScriptOperandCounts` and the script `gBoardScript`. The file also defines the pointers `gMovingActorSlots` and `gActorFiles` |
| `src/ov04/actor.c` | The characters: reset, file loading, creation and removal, the board camera (`boardCameraUpdate`), the state handlers (spawn, appear, walk, slope, fall, crush, goal, swap, fade), spawning, combos, the game over check, push-out, floor and ceiling heights, the walk test (`actorTableCanWalk`), lift heights, screen projection, the direction tables, the walk speed tables, `gCharacterFiles` and a block of debug texts |
| `src/ov04/transform_pool.c` | The 3D pool reset (`transformPoolInit`), slot set-up (`transformSlotSetup`), particles (`transformParticleSpawn`), the motion helpers of the characters, the text templates of best times and the editor status (`stageTextTemplatesInit`), the 2D sprite drawer (`placedRecordsDraw`), and the tables `gBackgroundColorPresets`, `gBackgroundLightTable` and `gRecordImages` |
| `src/ov04/lights.c` | The three light sets: easing the current set toward its target (`lightSetApproachTarget`), setting a target direction or colour, and loading a three-light preset into the light set of the characters (`backgroundLightsLoad`) |
| `src/ov04/get.c` | Geometry and random helpers: distances, headings, angle wrapping and easing, points on circles and arcs, interpolation, line crossing tests, `Get_Rnd` |
| `include/ov04/board.h` | `BoardImage`, `CellKindEntry` (one cell kind), `TransformSlot`, `MovingActorSlot`, the slot map of the 3D pool, the actor states and the cell kind ranges |
| `include/ov04/screen_mode_control.h` | `ScreenModeControl`, the state block of the whole minigame, its mode bits and the screen numbers |
| `include/ov04/work_area.h` | `MinigameWorkArea`, the fixed buffers at `0x00980000` |
| `include/ov04/edge_buffer.h` | `HakoxLightSet`, one light set of 0x180 bytes |
| `include/ov04/placed_record.h` | `PlacedRecord` (one 2D sprite) and `RecordImage` |
| `include/ov04/actor.h`, `include/ov04/board_play.h`, `include/ov04/board_setup.h`, `include/ov04/board_script.h`, `include/ov04/get.h`, `include/ov04/lights.h`, `include/ov04/transform_pool.h` | The prototypes of the seven files, `ActorFileSet`, the stage file constants and the text template buffers |

## Where the engine sits

The overlay is entered by `minigameMainLoop` in `src/ov04/minigame_main.c`,
which the [HaKox page](hakox.md) follows from start to end. Before the first
frame the loop sets up the state block `gScreenModeControlStorage`. It puts the
board origin at (0, 0, 0), the camera focus at (9.5, 0, 9.5) with a target of
(9.5, 3.5, 9.5), a distance of 30 and a pitch of -45 degrees, and sets the
gimmick step count to 7. Then it calls the engine's reset functions in this
order:

1. `actorTableReset`: the four character records are emptied.
2. `transformPoolInit`: all 277 entries of the 3D pool are hidden.
3. `boardLoadStageFile(0, 99)` and `boardModelsCreate(0)`: stage 99 is read
   into board 0 and its models are created. Stage 99 is the board shown
   behind the first screens.
4. `edgeBuffersReset` (`src/ov04/backgroundModel.c`): the three light sets get
   their defaults.

The loop then runs one lap per frame until the screen number becomes 38
(`SCREEN_END`). The screen handler of the lap is chosen by
`gScreenModeControlStorage.screenMode`. Three of the screens belong to this
engine. Screens 9 (a stage being played), 17 (game over) and 21 (stage clear)
run `boardPlayUpdate`, which steps the spawn timer, the speed buttons and
the stage script. Screen 25 runs the board editor, `boardEditorUpdate`. Every
other screen is a menu or a title screen drawn over the live board.

After the screen handler, every lap runs the same fixed sequence. That
sequence is what keeps the board alive behind every menu:

1. `boardLoadUpdate` steps a board change if one is running.
2. `lightSetApproachTarget` eases the board lights toward their target.
3. `backgroundFadeUpdate` fades between background models.
4. `boardCameraUpdate` reads the sticks and moves the camera.
5. `backgroundNetDraw` draws the line grid under the board.
6. `transformPoolUpdateDraw` moves and draws every model of the 3D pool.
7. `actorTableUpdate` steps the characters and the gimmicks and copies the
   characters into their [XenoActor](../../libraries/actors.md) records.
8. `XenoActorDoit` and `XenoActorDisp` animate and draw the characters.
9. `placedRecordsDraw` is stored as a final packet callback of the renderer,
   so the 2D sprites are drawn over the finished frame.
10. The message log and the message table are stepped, the camera is
    synchronised and `xglSleep` ends the frame.

```mermaid
sequenceDiagram
    participant L as minigameMainLoop
    participant S as screen handler
    participant B as board engine
    participant A as XenoActor
    participant R as renderer
    L->>S: boardPlayUpdate, boardEditorUpdate or a menu
    Note over S: spawn timer, speed buttons,<br/>stage script, editor input
    L->>B: boardLoadUpdate, lightSetApproachTarget
    L->>B: boardCameraUpdate
    L->>B: transformPoolUpdateDraw
    Note over B: blocks, gimmicks, markers,<br/>particles, background
    L->>B: actorTableUpdate
    Note over B: character states, boardLiftsUpdate,<br/>push-out, copy to models
    L->>A: XenoActorDoit, XenoActorDisp
    L->>R: final packet callback = placedRecordsDraw
    L->>R: xglSleep ends the frame
    R->>B: placedRecordsDraw draws the 2D sprites
```

The gimmicks move only inside `actorTableUpdate`, and only while the screen is
9, 17 or 21. A second caller exists: the pad display screen
(`titleScreenUpdate` in `src/ov04/screen_modes.c`) calls
`boardLiftsUpdate` directly, so the buttons already move the gimmicks of the
demo board behind the title.

## The fixed work area

The overlay allocates none of its large tables. They sit at fixed places in
the 1 MiB [fixed window](../../architecture/memory.md#the-fixed-window) of main
memory that starts at `0x00980000`. `include/ov04/work_area.h` describes the
layout as `MinigameWorkArea`, and the pointers of the overlay are initialised to
these addresses in its data.

| Offset | Address | Size | Pointer | Holds |
| --- | --- | --- | --- | --- |
| `0x00000` | `0x00980000` | `0x4000` | `gSpareBoard` | A scratch board: stage files are read here, and board swaps and shifts copy through it |
| `0x04000` | `0x00984000` | `0xA80` | `gMovingActorSlots.slots` | The four character records, 0x2A0 bytes each |
| `0x04A80` | `0x00984A80` | `0x140` | `gActorFiles` | The file records of the four character slots, 0x50 bytes each |
| `0x04BC0` | `0x00984BC0` | `0xCFC0` | `gTransformPool` | The 3D pool, 277 entries of 0xC0 bytes |
| `0x11B80` | `0x00991B80` | `0x3F10` | `gPlacedRecordTable` | The 2D sprites, 126 entries of 0x80 bytes |
| `0x15A90` | `0x00995A90` | `0x97CE0` | `gBoardTable` | 102 boards of 0x17D0 bytes |
| `0xAD770` | `0x00A2D770` | `0x120` | `gPasswordData` | Password work (see the [HaKox page](hakox.md)) |
| `0xAD890` | `0x00A2D890` | `0xAF0` | password texts | Five text buffers of 0x230 bytes |

The scratch board at `gSpareBoard` is 0x4000 bytes, larger than a board,
because a stage file (up to 0x3306 bytes) is read into it whole before its board
part is moved to the front.

```
0x00980000 ┌──────────────────────────────┐
           │ gSpareBoard   (0x4000)       │  stage file buffer, swap space
0x00984000 ├──────────────────────────────┤
           │ 4 character records (0xA80)  │  MovingActorSlot x 4
0x00984A80 ├──────────────────────────────┤
           │ 4 file records (0x140)       │  ActorFileSet x 4
0x00984BC0 ├──────────────────────────────┤
           │ 3D pool (0xCFC0)             │  TransformSlot x 277
0x00991B80 ├──────────────────────────────┤
           │ 2D sprites (0x3F10)          │  PlacedRecord x 126
0x00995A90 ├──────────────────────────────┤
           │ boards (0x97CE0)             │  BoardImage x 102
0x00A2D770 ├──────────────────────────────┤
           │ password data and texts      │
0x00A2E380 └──────────────────────────────┘
```

The state block `gScreenModeControlStorage` (0x42F0 bytes at `0x00AA9320`) and
the saved options `gOptionWords` (at `0x00AAD620`) are in the overlay's own
data. Both belong to the [HaKox page](hakox.md). The engine uses many of
their fields, and this page names each field where it matters.

## Board coordinates

A board is a box of 19 × 8 × 19 cells. The three indices of a cell are kept in
an `EntryCoord`: `cellGroupIndex` runs along the world X axis (0 to 18),
`rowIndex` is the height (0 to 7) and `columnIndex` runs along the world Z axis
(0 to 18). The board origin, `gScreenModeControlStorage.boardOrigin`, is set to
(0, 0, 0) and never moves, so cell (g, r, c) fills the unit cube from (g, r, c)
to (g + 1, r + 1, c + 1). `boardCellCenter` returns the centre of a cell,
origin plus (g + 0.5, r + 0.5, c + 0.5). `boardCellAtPosition` goes the other
way: it truncates the offset of a world position from the origin to whole
cells. Positions below the board or outside it give indices outside the ranges
above, and every caller tests them as unsigned numbers before reading a cell.

The cells are stored as 16-bit cell values in one flat array. The index of
cell (g, r, c) is `r * 19 + g * 152 + c` (the macro `BOARD_CELL_INDEX`), so the
array is ordered by cell group, then by row, then by column. Moving one row up
adds 19 to the index, a fact that the code uses to read the cells above and
below a cell with `[19]` and `[-19]` from a cell pointer.

```mermaid
flowchart LR
    subgraph IDX["cells[] index of (g, r, c)"]
        G["cell group g<br/>x 152"] --> S(("+"))
        Rw["row r<br/>x 19"] --> S
        C["column c<br/>x 1"] --> S
    end
    S --> CELL["s16 cell value<br/>0..24"]
    subgraph W["world position of the centre"]
        X["x = g + 0.5"]
        Y["y = r + 0.5"]
        Z["z = c + 0.5"]
    end
    CELL -.-> W
```

Six directions are numbered the same way everywhere in the engine: in the
walk direction of a character, in the axis of a gimmick and in the board shift
of the editor. Three tables in `src/ov04/actor.c` give the cell step of each
direction, and a fourth gives the heading a character faces when it walks in
one of the four flat directions. A heading is `atan2(x, z)`, so a heading of 0
faces +Z.

| Direction | Constant | Cell step (g, r, c) | Facing (`gDirectionFacingYaw`) |
| --- | --- | --- | --- |
| 0 | `LIFT_DIRECTION_COLUMN_DOWN` | (0, 0, -1) | π, toward -Z |
| 1 | `LIFT_DIRECTION_GROUP_UP` | (+1, 0, 0) | π/2, toward +X |
| 2 | `LIFT_DIRECTION_COLUMN_UP` | (0, 0, +1) | 0, toward +Z |
| 3 | `LIFT_DIRECTION_GROUP_DOWN` | (-1, 0, 0) | -π/2, toward -X |
| 4 | `LIFT_DIRECTION_ROW_DOWN` | (0, -1, 0) | none |
| 5 | `LIFT_DIRECTION_ROW_UP` | (0, +1, 0) | none |
| -1 | `LIFT_DIRECTION_NONE` | no step | a gimmick that does not move, or a character with no direction |

The four flat directions go round in order. Direction `d + 1` is a quarter
turn from `d`, `d + 3` is the quarter turn the other way and `d + 2` is the
reverse. A fifth table, `gDirectionOppositeTable`, lists the reverse of each of
the six directions (2, 3, 0, 1, 5, 4), but no code reads it.

## The board image

One board is a `BoardImage` of 0x17D0 bytes. It holds the cells, the gimmicks,
two counters that set the rules of the stage, the camera that the stage starts
with and the stage title.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| `0x0000` | `s16[2888]` | `cells` | The cell values, 19 × 8 × 19, in the order above |
| `0x1690` | `EntryCoord[10]` | `liftCoords` | The cell of each of the ten gimmicks |
| `0x16CC` | `s16[10]` | `liftTravel` | How many cells each gimmick travels. -1 means the gimmick does not exist, 0 a gimmick whose path is not set yet |
| `0x16E0` | `s16[10]` | `liftDirection` | The direction (0 to 5) each gimmick moves in, -1 for none |
| `0x16F4` | `s16` | `counterA` | The quota: how many characters must escape to clear the stage. 1 to 99, 1 on a cleared board |
| `0x16F6` | `s16` | `counterB` | How many characters the stage gives. 1 to 99, 1 on a cleared board |
| `0x16F8` | `u8[8]` | | Not used. No function of the overlay reads or writes these bytes other than by copying the whole board, and they are 0 in all 100 stage files of the disc |
| `0x1700` | `TransformPosition` | `cameraFocus` | The camera focus point the stage starts with |
| `0x1710` | `f32` | `cameraPitch` | The camera pitch the stage starts with |
| `0x1714` | `f32` | `cameraYaw` | The camera heading the stage starts with |
| `0x1718` | `f32` | `cameraDistance` | The camera distance the stage starts with |
| `0x171C` | `u8[4]` | | Not used, in the same way as `0x16F8`. 0 in all 100 stage files |
| `0x1720` | `char[0x20]` | `title` | The title of an edited stage, shown in the editor and in the stage menu |
| `0x1740` | `char[0x90]` | `hint` | A second text. The engine files do not read it |

The camera fields are written by `boardSaveStageFile` from the live camera, and
`boardPlayStart` copies them back. The pitch and the yaw are radians and the
distance is in cells: the stage files of the disc hold pitches from -0.12 to
-1.41 and distances from 10 to 30, and the free camera keeps the pitch between
-1.414 and 0.094. An empty saved stage gets the camera of
`optionStateInitDefaults` in `src/ov04/options.c`: focus (8.5, 1.5, 11.5),
pitch -0.6285, yaw 0.3248 and distance 26.76. A second set of defaults,
`boardSetDefaultCamera` in the same file, writes a focus of (0, 4, 0), a pitch
of 16.0, a yaw of 0 and a distance of 1024.0. Its only caller is the password
reader `boardPasswordDecode`, which itself is never called (see
[Passwords](hakox.md#12-passwords)), so these values never reach a board.

### The board table

`gBoardTable` is an array of 102 boards. Each index has a fixed job:

| Board | Use |
| --- | --- |
| 0 | The board on screen, the one being played or edited |
| 1 | The incoming board during a board change |
| 2 to 101 | A cache of stages 0 to 99: board `stage + 2` keeps the last copy of stage `stage`, so a stage is read from the disc at most once |
| 82 to 91 | Inside the cache: the edited stages 80 to 89. `src/ov04/options.c` copies these ten boards into the saved options and back |

`stageCacheLoaded[100]` in the state block marks which cache boards are filled.
`boardSwapFirstTwo` exchanges boards 0 and 1 through `gSpareBoard`, the scratch
board of the work area.

`boardClear(index)` empties one board, or all 102 when the index is -1. It
zeroes every cell, marks every cell as having no model
(`cellTransforms[] = -1`), removes all ten gimmicks (travel -1, direction 0)
and sets both counters to 1. It also puts the editor cursor at cell
(9, 4, 9), copies it to the gimmick target, forgets the last editor message,
clears the pause bit and the placement counters, and hides the 3D pool entries
6 to 240.

## Cell values

A cell holds a value from 0 to 24. The value is an index into
`gBoardCellKindTable` (`src/ov04/board_setup.c`), whose 25 entries of 0x1C
bytes (`CellKindEntry`) give the model of the cell, its turn, whether a
character can stand on it, whether the editor offers it, and a colour. The
colour is only used for the preview picture of a saved stage file.

| Value | Kind | Model | Turn | Stand | Editor | Preview colour |
| --- | --- | --- | --- | --- | --- | --- |
| 0 | empty | none | | no | no | |
| 1 | block | 1 (by world) | 0 | yes | yes | white |
| 2 | slope, goes down toward direction 0 | 15 (by world) | 90 | yes | yes | white |
| 3 | slope, goes down toward direction 1 | 15 (by world) | 0 | yes | yes | white |
| 4 | slope, goes down toward direction 2 | 15 (by world) | 270 | yes | yes | white |
| 5 | slope, goes down toward direction 3 | 15 (by world) | 180 | yes | yes | white |
| 6 | gimmick of the circle button | 22 | 0 | no | yes | red |
| 7 | gimmick of the cross button | 23 | 0 | no | yes | blue |
| 8 | gimmick of the triangle button | 24 | 0 | no | yes | green |
| 9 | gimmick of the square button | 25 | 0 | no | yes | pink (255, 127, 127) |
| 10 to 13 | far end of a circle, cross, triangle or square gimmick (never stored in a board) | 22 to 25 | 0 | no | no | the colours above at half strength |
| 14 | start of character slot 0 | 26 | 0 | yes | yes | red |
| 15 | start of character slot 1 | 27 | 0 | yes | yes | blue |
| 16 | start of character slot 2 | 28 | 0 | yes | yes | green |
| 17 | start of character slot 3 | 29 | 0 | yes | yes | magenta |
| 18 | start of a random character | 30 | 0 | yes | yes | yellow |
| 19 | goal of character slot 0 | 31 | 0 | yes | yes | red |
| 20 | goal of character slot 1 | 32 | 0 | yes | yes | blue |
| 21 | goal of character slot 2 | 33 | 0 | yes | yes | green |
| 22 | goal of character slot 3 | 34 | 0 | yes | yes | magenta |
| 23 | goal of every character | 35 | 0 | yes | yes | yellow |
| 24 | route of a gimmick | 0 | 0 | no | no | |

The turn is in degrees around the vertical axis. The slope model is one model
turned four ways. The colours of the start and goal cells match per character
slot, red for slot 0, blue for slot 1, green for slot 2, magenta for slot 3
and yellow for "any". The four gimmick colours follow the colours of the
PlayStation buttons: a red circle, a blue cross, a green triangle and a pink
square.

The source groups the values in ranges with letters. Values 1 to 5 are "kind
A" and values 19 to 23 "kind D", and both count against one limit
(`placedKindAD`). Values 14 to 18 are "kind C" (the starts) and 19 to 23 are
also counted alone as `placedKindD` (the goals). Values 6 to 13 are the
gimmick range and value 24 is the "locked" value of the editor, because the
cursor may not touch a route cell.

```mermaid
flowchart TD
    V["cell value"] --> E{"0?"}
    E -->|yes| EMPTY["empty air"]
    E -->|no| B{"1..5?"}
    B -->|1| BLOCK["block<br/>stand, walk on top"]
    B -->|2..5| SLOPE["slope<br/>walk down only"]
    B -->|no| L{"6..13?"}
    L -->|6..9| LIFT["gimmick block<br/>one per lift record"]
    L -->|10..13| END["far end entries<br/>never stored in a cell"]
    L -->|no| ST{"14..18?"}
    ST -->|yes| START["start cell<br/>slot 0..3 or random"]
    ST -->|no| GO{"19..23?"}
    GO -->|yes| GOAL["goal cell<br/>slot 0..3 or any"]
    GO -->|24| ROUTE["route of a gimmick<br/>no floor, no wall"]
```

### What each value means to a character

The cell values have three different meanings for a walking character.

- **Floor.** `actorTableCanWalk` accepts a step onto a cell whose value is 1
  (block), 14 to 23 (starts and goals) or a slope that goes down in the walk
  direction. A gimmick can also be a floor (see
  [Gimmicks in play](#gimmicks-in-play)).
- **Wall.** `boardSolidSlotAtPoint` decides whether a point is inside solid
  matter. A slope is solid only below its sloped surface. Any other value is
  solid when its `standable` field is 1, which is true for blocks, slopes,
  starts and goals. Gimmick cells (6 to 13) and route cells (24) are not solid
  as cells. A gimmick is solid through its moving model instead.
- **Air.** Values 0, 24 and 6 to 13 are skipped when the engine looks for the
  floor below a character or the ceiling above it. A character therefore falls
  through the route of a gimmick and through the cell a gimmick has left.

### Slopes

A slope cell rises from one side to the other. The height of the surface at a
point inside the cell depends on the fractional part of the point's X or Z
coordinate. With `fx` and `fz` those fractions and `r` the row:

| Value | Surface height | Goes down toward |
| --- | --- | --- |
| 2 | `r + fz` | direction 0 (-Z) |
| 3 | `r + 1 - fx` | direction 1 (+X) |
| 4 | `r + 1 - fz` | direction 2 (+Z) |
| 5 | `r + fx` | direction 3 (-X) |

A character may step onto a slope only when its walk direction is the
direction the slope goes down (value minus 2). The high edge of a slope in row
`r` is at height `r + 1`, level with the top of a block in the same row, so a
character walks from the block onto the slope and down to height `r`. Once a
character stands on a slope, `actorTableStepSlope` takes over: it sets the walk
direction to the direction of the slope, tilts the character forward by
0.47123894 radians (27 degrees) and steers it straight to the next cell
downhill, without the walk test. A slope seen from its low side is a wall,
because the cell of the slope is solid below its surface and the walk test
refuses a slope that goes down the other way.

### The models of the cells

The model kind in the table is an index into the model files loaded by the
[HaKox page](hakox.md): model kind `k` is resource `3 + 2k` and its texture
is resource `4 + 2k` of `gLoadedResources`. Blocks and slopes change their
look with the world. When a stage loads, `boardSetCellModelVariant` sets the
model of value 1 to `variant + 1` and the model of values 2 to 5 to
`variant + 15`. The variant is the stage group plus 1, capped at 6, for groups
0 to 6, and 0 for groups 7 and above.

A block that has another block directly above it uses a second model, the
plain model plus 7 (`BOARD_MODEL_STACKED_OFFSET`). `boardCellTransformSetup`
picks it when it creates the model, and also switches the block below a new
cell to it. `boardRemoveCell` switches every covered block whose upper
neighbour became empty back to the plain model. Blocks of world `v` thus use
model `v + 1` on top of a column and `v + 8` inside it, so model kinds 1 to
14 are block models and 15 to 21 slope models.

## Stage numbers

Every board that the engine loads is a *stage* with a number from 0 to 99.
The number is kept in `gScreenModeControlStorage.stageNumber`. The tens digit is
the *stage group*, and the engine treats the ten groups differently:

| Group | Stages | Use | Title shown at the start | Music |
| --- | --- | --- | --- | --- |
| 0 to 5 | 0 to 59 | The six worlds of the game, ten stages each | `WORLD g-s` with g = group + 1 and s = 1 to 10 | music 0 for even groups, music 1 for odd groups |
| 6 and 7 | 60 to 79 | Two further worlds of ten stages, with the gimmick speed of the Japanese edition | `WORLD g-s` | as above |
| 8 | 80 to 89 | The ten edited stages of the player | `EDIT STAGE nn` and the board title | music 0 |
| 9 | 90 to 99 | Boards of the menus and the demos | none | none |

The worlds 7 and 8 are the two hidden worlds. The group table `World.Dat`
names group 6 "X: Mysteries: Hidden World 1" and group 7 "Z: Give Up: Hidden
World 2" (see [Game tables](../../formats/game-tables.md#worlddat)). In the
code, stages 60 to 79 move their gimmicks in 6 frames instead of 7, and each of
them adds two lines to the message log when it starts:

```
This Stage's GimmickSpeed is the same as -
the Japanese edition. With a thing!
```

The four-digit number in a stage file name reflects the grouping. The digits
are the hundreds and the tens of the stage number, a literal 0, then the units,
so stage 23 is `Stage_0203.BMP`, world 02, stage 03. Group 9 holds the boards of
the menus. Stage 99 is the board loaded at start-up, the empty board that the
editor starts from and the board shown when the minigame is left. The screens
of the [HaKox page](hakox.md) load one of stages 90 to 92 at random behind the
character select, and one of stages 93 to 98 behind the title screen: stage 92
plus the number of unlocked worlds (1 to 6).

## Stage files

A stage file is a Windows bitmap with a board appended to it. The engine reads
it from the disc as `mg1\com\Stage\Stage_0000.BMP` with the four digits
replaced as above. The file has three parts:

| Offset | Size | Contents |
| --- | --- | --- |
| `0x0000` | `0x36` | A `BITMAPFILEHEADER` and a `BITMAPINFOHEADER` (`BoardBitmapHeader`). The file size in the header is `0x1B36`, so a picture viewer stops at the end of the picture |
| `0x0036` | `0x1B00` | A 48 × 48 picture with 24 bits per pixel, stored bottom-up as usual for the format |
| `0x1B36` | `0x17D0` | The `BoardImage` |

The picture is a small preview of the board, drawn by `boardSaveStageFile`. It
draws every non-empty cell as a block of 2 × 2 pixels in the preview colour of
its cell value. The pixel offset of cell (g, r, c) is
`0x1A70 - r * 141 + g * 6 - c * 288`: each cell group moves the dot two pixels
along a line, each column moves it two lines, and each row moves it by one line
and one pixel, so the result is an oblique view of the box. The rows are drawn
from the bottom up, so higher cells cover the cells below them.

```mermaid
flowchart LR
    subgraph FILE["Stage_0203.BMP, up to 0x3306 bytes"]
        H["bitmap headers<br/>0x36 bytes"] --> P["preview picture<br/>48 x 48, 24 bit"]
        P --> B["BoardImage<br/>0x17D0 bytes"]
    end
    B -->|"boardLoadStageFile<br/>read into gSpareBoard"| SP["gSpareBoard<br/>board moved to the front"]
    SP --> D["gBoardTable[dest]"]
    SP --> C["gBoardTable[stage + 2]<br/>the cache"]
```

### Reading a stage

`boardLoadStageFile(destination, stage)` returns 1 when the stage exists and 0
when it does not. It works in four steps:

1. If `stageCacheLoaded[stage]` is 1, the board is copied from the cache board
   `stage + 2` and nothing is read.
2. Otherwise the file size is asked with `xglCdGetFileSize`. A size of 0 or
   less means the stage does not exist and the function returns 0.
3. A destination of -1 stops here. Callers use it to test whether a stage
   exists without loading it.
4. The whole file is read into `gSpareBoard` with `xglCdReadFile`, the board
   part at `0x1B36` is moved to the start of that buffer, and the board is
   copied into the destination and into the cache. The cache flag is set.

A full stage file is 0x3306 bytes. Only 3 of the 100 stage files of the disc
have that size. The other 97 are 0x32FE bytes, 8 bytes short, and the bytes
they lack are the end of the hint text of the board. For those the last 8 bytes
of the board keep what `gSpareBoard` held before the read (see
[Game tables](../../formats/game-tables.md)).

The read goes through `xglCdReadFile` of the file library (see the
[file page](../../architecture/files-and-resources.md)) with the options
`CD_READ_NO_EXTRACT` and `CD_NOTIFY_DUMMY`. Because of the cache, a stage is
read from the disc only the first time it is used during a visit to the
minigame.

### Writing a stage

`boardSaveStageFile(board, stage)` writes a stage file through the
development host file system. Its path is
`host0:/home/xeno/vcd-f/x3u/mg1/com/Stage/Stage_0000.BMP` with the same digits.
It removes the old file, opens it with mode `0x602` (write, create, truncate),
writes the headers field by field, the preview and finally the board. Before
the board is written, the live camera (focus, pitch, yaw and distance) is
stored into the board, so a saved stage starts with the view the designer had.
The board then goes into the cache, and `optionStageBitClear` clears the bit of
the stage in the second bitmap of the saved options (`src/ov04/options.c`).

The `host0:` device exists only on a development console connected to a host
computer. On a retail console the open fails and nothing is written. The
function is the tool with which the stages of the game were built: the path
names the directory tree of the minigame (`x3u` for the North American build,
`mg1` for the minigame) on the developers' machine. In the shipped game the
player's own stages are kept in the saved options instead (see the
[HaKox page](hakox.md)).

## Changing the board

A board change is an animation of about 60 frames. `boardLoadStart(stage,
mode)` starts it. It clears mode bits 1, `0x40`, `0x100`, `0x200` and
`0x10000`, sets the screen to 8, reads the stage into board 1, fades out the
2D sprites 107 to 125, empties every cell of board 0 and removes all four
characters. `boardLoadUpdate` then runs the four states of
`boardLoadState`, one step per frame:

| State | Constant | What happens |
| --- | --- | --- |
| 0 | `BOARD_LOAD_STATE_IDLE` | Nothing |
| 1 | `BOARD_LOAD_STATE_LEAVING` | For 30 frames the models of the old board (pool entries 7 to 240) shrink to `1 - t²/900`, turn a little on X and Z (each by its slot number × 0.001 per frame) and sink by `t/200` per frame |
| 2 | `BOARD_LOAD_STATE_SWAP` | The stage number becomes the loaded one. Board 0 is cleared, the block models of the new world are chosen, the background model is set, boards 0 and 1 are swapped, the models of the new board are created and `transformPoolStartGrow` sets every model from slot 7 on to scale 0 and moves to state 3 |
| 3 | `BOARD_LOAD_STATE_GROWING` | For 30 frames the new models grow to `t²/900`. At the end slot 240 gets scale 1 and, when the load mode is 1, play starts (`boardPlayStart`). A board with no start cell opens the editor instead with log text `0x21A`. With mode bit `0x800000` the screen becomes 1 |
| 4 | `BOARD_LOAD_STATE_DONE` | Back to 0 |

The block models are chosen from the stage group. Groups 0 to 6 use variant
`group + 1`, capped at 6, and groups 7 and above use variant 0. Background
model `45 + variant` is set with `backgroundModelSet`
(`src/ov04/backgroundModel.c`), which also loads the light preset of that background (see
[Lights](#lights)). When mode bit `0x800000` (the minigame is being left) is
set, neither is changed.

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Leaving: boardLoadStart<br/>stage read into board 1
    Leaving --> Swap: 30 frames
    Swap --> Growing: boardSwapFirstTwo<br/>boardModelsCreate(0)<br/>transformPoolStartGrow
    Growing --> Done: 30 frames
    Growing --> Editor: load mode 1<br/>and no start cell
    Done --> Idle
    Editor --> Idle
```

The models of a board are created by `boardModelsCreate(index)`
(`src/ov04/board_setup.c`). It walks every cell and creates a model for each
value that has one, except the gimmick values 6 to 13. While it walks, it
counts the placed values for the editor limits. Then it builds each gimmick:
the route cells along its path are written into the board as value 24 with a
route model each, the cell under the gimmick gets a route model too, the
gimmick model goes to slot `157 + lift` and a copy of it at half opacity goes
to slot `167 + lift` at the far end of the path. Last, it checks the master
code pattern described in [The board editor](#the-board-editor).

## Starting play

`boardPlayStart` turns the board in `gBoardTable[0]` into a running stage. The
same function starts the demo boards behind the menus. It runs these steps:

1. The far-end copies of the gimmicks (slots 167 to 176) are hidden. They are
   only shown in the editor.
2. The board is scanned for start cells (values 14 to 18). Up to four are kept
   in `spawnPoints`, each with its character slot (value minus 14) in
   `spawnCharacters`. A board with more than four start cells cannot be built
   in the editor.
3. The play mode bits are cleared: demo input, recording, the four appear voice
   bits and bit 4 (test play).
4. The quota is taken from `counterA` and the remaining characters from
   `counterB`. Progress, the spawn count, the spawn rate, the elapsed frames,
   both scores and the demo buttons are set to 0, and the first spawn is due in
   30 frames.
5. The four button lanes are reset (state 0, height 0, timer -1) and each lane
   takes the controller port chosen for it in the options
   (`gOptionWords.liftPad`).
6. `boardScriptFindSection` looks for a script section of this stage (see
   [Stage scripts](#stage-scripts)).
7. The camera takes its focus, pitch, yaw and distance from the board. Without
   mode bit `0x10000` the camera jumps there. With the bit it only gets them as
   targets and glides there.
8. The editor cursor, the preview and the axis model are hidden.
9. In a real stage (mode bit `0x100` clear) the messages are cleared, mode bit
   `0x40` (the slow camera turn) is set, the pause bit is cleared, the "ready"
   screen opens and a sound plays. In a demo board the demo input bit is set
   instead.
10. All characters are removed. A demo board then spawns its characters at
    once: one character with bit `0x200` (the title demo, which also sets
    `0x440`), four otherwise. A real stage draws the HUD counters, starts the
    message log with the stage name (text entry `stage + 99`, or the board
    title for an edited stage) and shows the stage title.
11. The background colour preset of the stage group is selected, the stage
    music starts (no music for group 9), and the gimmick step count is set to 6
    for stages 60 to 79 and to 7 for all others.

### Spawning characters

A real stage releases its characters one by one. `boardPlayUpdate`
(`src/ov04/minigame_main.c`) counts `spawnDelayTicks` down every frame of
play. When it reaches 0, or when no character is on the board at all, it
calls `actorTableSpawn(-1, 1)` and draws the next delay. The delay is a random
number between a minimum and a maximum that depend on how many characters have
been spawned so far:

| Rate level | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Minimum frames | 250 | 230 | 215 | 200 | 190 | 150 | 100 | 75 | 50 | 25 |
| Maximum frames | 300 | 290 | 280 | 250 | 200 | 200 | 120 | 100 | 60 | 30 |

The level of the n-th spawn is `gSpawnRateLevels[n]`, a table of 32 levels
(n is capped at 31). The first eight spawns use levels 0, 1, 2, 3, 5, 6, 7 and
9, so the stream of characters gets faster quickly. No timed spawn happens on
the game over and result screens or while a stage script runs (mode bit 8).

`actorTableSpawn(character, sound)` creates one character:

1. With no remaining characters it returns 0.
2. It takes the first free record of the four.
3. It moves `spawnCursor` round the four spawn points until it finds a valid
   one (and, when a character slot is given, one of that slot).
4. A start cell of value 18 gives a random character slot from 0 to 3
   (`Get_Rnd(0, 3)`).
5. `actorTableCreateEntry` builds the record and its XenoActor.
6. The record starts in state SPAWNING with the model hidden, at the centre of
   the start cell plus 0.5 in height.
7. In a real stage `spawnedCount` goes up and the remaining count goes down by
   1 (`hudChangeCharacterStock(-1)`).
8. Sound 9 of bank 0 plays when asked for.

The player can hurry a spawn. R1 or R2 (and, with option bit `0x1000`, any
direction button) calls `actorTableHurryLongestSpawn`. It takes the spawning
character that has waited longest and, once it has waited 15 frames or more,
switches it to state SPAWN_HURRIED, which ends the spawn within 10 frames.

```mermaid
flowchart TD
    T["boardPlayUpdate<br/>every frame of play"] --> D{"spawnDelayTicks<br/>reached 0, or<br/>no character on board?"}
    D -->|no| H
    D -->|yes| S["actorTableSpawn(-1, 1)"]
    S --> N["next delay = Get_Rnd(min, max)<br/>of gSpawnRateLevels[spawned]"]
    N --> H{"R1 or R2 pressed?"}
    H -->|yes| L["actorTableHurryLongestSpawn<br/>timer 15 or more:<br/>SPAWN_HURRIED"]
    H -->|no| E["end"]
    L --> E
```

## The characters

The moving characters of a stage are called *cast* (キャスト) in the debug
texts of the overlay and *moving actors* in the source. At most four are on the
board at the same time. Each one has a record in `gMovingActorSlots.slots`, a
`MovingActorSlot` of 0x2A0 bytes, and its own [XenoActor](../../libraries/actors.md)
that animates and draws the model. A fifth object belongs to each record: entry
`241 + record` of the 3D pool, a small spinning marker that floats 1.95 above
the character's feet. The debug texts call it 頭上シンボル (overhead symbol).

### The four character slots

The player picks four of 21 characters on the character select screen of the
[HaKox page](hakox.md). The choice is kept in `gOptionWords.characterIndex[4]`.
The engine never deals with the 21 characters directly. It works with the four
*character slots* 0 to 3, and `MovingActorSlot.id` holds the slot of the
character in the record. The slot decides:

- which start cells release the character (value `14 + slot`, or 18 for any),
- which goal cells take it in (value `19 + slot`, or 23 for any),
- which model and motion files it uses (`gActorFiles[slot]`),
- which marker and particle model it has (model kind `39 + slot`),
- which voice bank speaks for it (sound bank `10 + slot`),
- which bit of `modeBits` remembers its first appearance (`0x1000 << slot`).

The record number and the slot are different things. A character of slot 2
may sit in record 0 when that record was free first.

`gCharacterFiles` in `src/ov04/actor.c` lists the files of the 21 characters,
three words per character: a model file number, a motion file number and a
third value from 1 to 15 that no function of the overlay reads. The model files
are the character models of the main game, for example `mdl\chr\pc\C3shion08.chr`
for Shion and `mdl\chr\npc\C3mathews00.chr` for Matthews. The order of
the 21 records matches the order of the voice files in
`src/ov04/minigame_main.c` (`MINI_shi`, `MINI_jr`, `MINI_mom`, `MINI_zig`,
`MINI_jin`, `MINI_cha`, `MINI_kos` twice, `MINI_all`, `MINI_mat`, `MINI_ton`,
`MINI_ham`, `MINI_hak`, `MINI_sco`, `MINI_miy`, `MINI_alb`, `MINI_hya`,
`MINI_gai`, `MINI_can`, `MINI_mar`, `MINI_she`). Records 6 and 7, the two
KOS-MOS entries, share the motion file `0x10010007`, and record 16
(`hya`, the 100-Series Realian) shares the motion file `0x10010003` of MOMO in
record 2. The table holds 64 words: the 63 of the records and a closing 0.

### Files of a character

`actorFilesLoad(slot, fileA, fileB, preloaded)` fills `gActorFiles[slot]`, an
`ActorFileSet` of 0x50 bytes:

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| `0x00` | `int` | `fileNumberA` | File number of the model file |
| `0x04` | `int` | `fileNumberB` | File number of the motion file |
| `0x08` | `void *` | `dataA` | The loaded model file |
| `0x0C` | `void *` | `dataB` | The loaded motion file |
| `0x10` | `ActorFileHeaderA *` | `headerA` | The payload of the model file |
| `0x14` | `ActorFileHeaderA` | `headerACopy` | A copy of its first 0x20 bytes: four pairs of (offset, present) |
| `0x34` | `ActorFileHeaderB *` | `headerB` | The payload of the motion file |
| `0x38` | `ActorFileHeaderB` | `headerBCopy` | A copy of its first bytes: one pair of (offset, present) |

Without `preloaded` the function loads both files with `xcLoadFile` into
`modelBuffers[slot]` and `motionBuffers[slot]` of the state block and waits
for each read with `xglSleep`. With `preloaded` the files have been read in
the background into the CD read slots 0 and 1 of the minigame, and the function
takes their results and file numbers from there. Either way
`xcLocatePayload` finds the payload behind the container header of each file.

`actorTableCreateEntry(record, slot)` turns the files into a XenoActor. The
four (offset, present) pairs of the model file give `rsrc[0]`, `rsrc[1]`,
`rsrc[2]` and `rsrc[11]` of the actor, and the pair of the motion file gives
`rsrc[4]`, the motion table. `rsrc[9]`, the face table, is set to
`gCharacterFaceTable` of `src/main/playerSpawner.c` for every character. The
[actors page](../../libraries/actors.md) explains what each resource index means.
The function then rebuilds the matrix buffers, starts motion 0 at speed 0,
sets draw flags `0x80020008` and clears bit 1, and puts no shadow under the
model. The record starts with a box of half size 0.2 × 1.2 × 0.2 (the
`extent`, with the full height 1.2 above the feet), at height 10, direction 0,
state IDLE, and its marker is created in pool entry `241 + record` with model
kind `39 + slot` and the spinning flag.

### Changing a character during a demo

The character select screen shows the four slots walking on a demo board.
When the player changes the character of a slot, `characterSelectUpdate`
(`src/ov04/screen_modes.c`) calls `actorTableStartCharacterSwap` for the record
of that slot, and the record enters state SWAPPING:

1. For 15 frames the old character rises (its vertical speed grows by 0.05
   per frame) and fades out.
2. It then waits until the CD read slots 0, 1 and 2 have finished reading the
   new files.
3. The record is removed, the pool blocks of the old model and motion files
   are freed, `actorFilesLoad(slot, -1, -1, 1)` takes the new files from the
   read slots and the voice bank `10 + slot` is reloaded.
4. The appear voice bit of the slot is cleared and the slot is spawned again,
   so the new character introduces itself with its voice.

`actorTableStartCharacterSwap` also copies two words of `gCharacterFiles` into
`characterWords`. It indexes the table with `characterIndex * 2`, although a
record is three words long, so the words it copies belong to other records
for most characters. Nothing reads `characterWords` afterwards.

### The record

The fields of `MovingActorSlot` that the engine uses:

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| `0x000` | `int` | `id` | The character slot 0 to 3, -1 for a free record |
| `0x004` | `XenoActor *` | `model` | The XenoActor of the character |
| `0x008` | `int` | `eventFlags` | `0x2` the model is shown, `0x80` the fall voice has played, `0x100` the character has sunk below the board, `0x400` set at creation and never tested. The reset gives every record the value 10, which also sets `0x8`, a bit that nothing tests either |
| `0x010` | `TransformPosition` | `position` | The point between the feet |
| `0x020` | `TransformPosition` | `previousPosition` | The position at the start of the frame |
| `0x030` | `Vector4` | `velocity` | Speed in cells per frame |
| `0x040` | `TransformPosition` | `rotation` | Pitch, heading and roll in radians |
| `0x050` | `TransformPosition` | `scale` | Scale of the model |
| `0x060` | `f32` | `fadeAlpha` | Opacity, 1 for opaque |
| `0x070` to `0x0D4` | | `positionFrom` to `alphaTo` | Start and end values of four timed interpolations |
| `0x0E0` to `0x1EC` | | `startA` to `followC` | Light blend values. They are reset and never used |
| `0x1F0` | `ScreenVector4` | `screenPosition` | Screen position of the head, for messages and combo digits |
| `0x200` | `f32[3]` | `targetPitch`, `targetHeading`, `targetRoll` | The angles the rotation eases toward |
| `0x20C` to `0x21A` | `s16[8]` | `positionStep` to `alphaDuration` | Step and length of the four interpolations, -1 when idle |
| `0x240` | `s16` | `fallFrames` | Frames spent falling |
| `0x242` | `s16` | `stillFrames` | Frames without movement while off a gimmick |
| `0x244` | `int` | `lightArea` | Cleared and never used |
| `0x250` | `TransformPosition` | `extent` | Half width (x, z) and full height (y) of the box |
| `0x260` | `s16` | `motionState` | The state, see below |
| `0x262` | `s16` | `timer` | Frame counter of the current state |
| `0x270` | `TransformPosition` | `walkTarget` | The cell centre the character walks to |
| `0x280` | `s16` | `direction` | Walk direction 0 to 3, or -1 for "go to the centre of the cell first" |
| `0x284` | `int` | `frameCount` | Frames since creation |
| `0x288` | `s16` | `liftIndex` | The gimmick the character stands on, -1 for none |
| `0x28C` | `int` | `voiceHandle` | Handle of the playing voice |
| `0x290` | `int[2]` | `soundHandles` | Handles of two playing sounds |
| `0x298` | `int[2]` | `characterWords` | See above |

The light blend fields come from a larger record used elsewhere in the game.
`actorTableReset` clears four entries of each of the three-entry arrays
`startA`, `followA`, `startB`, `followB`, `cursorA`, `countA`, `cursorB` and
`countB`, so every loop writes one entry into the following array. All
these fields are zero afterwards anyway.

### States

`motionState` holds one of eleven states. `actorTableStepMotion` runs once per
frame for each used record and hands the special states to their own
functions. IDLE and WALKING share the general code described in the next
sections.

| Value | Constant | Handler | What happens |
| --- | --- | --- | --- |
| 0 | `ACTOR_STATE_IDLE` | `actorTableStepMotion` | Standing, falling or sliding. Each frame it chooses the next cell |
| 1 | `ACTOR_STATE_WALKING` | `actorTableStepMotion` | Walking to `walkTarget` |
| 2 | `ACTOR_STATE_SLOPE` | `actorTableStepSlope` | Walking down a slope |
| 3 | `ACTOR_STATE_SPAWNING` | `actorTableStepSpawn` | Only the marker is seen. It spirals down to the start cell for 240 frames |
| 4 | `ACTOR_STATE_SPAWN_HURRIED` | `actorTableStepSpawnHurried` | The marker flies straight to the start cell and the character appears after 10 frames |
| 5 | `ACTOR_STATE_APPEARING` | `actorTableStepAppear` | The character grows out of the cell over 30 frames |
| 6 | `ACTOR_STATE_ENTERING_GOAL` | `actorTableStepEnterGoal` | The character spins and shrinks into the goal for 60 frames |
| 7 | `ACTOR_STATE_SWAPPING` | `actorTableStepCharacterSwap` | The character rises and fades, then comes back as another character |
| 8 | `ACTOR_STATE_FELL_OFF` | `actorTableStepFellOff` | The character fell below the board. It fades out over 15 frames |
| 9 | `ACTOR_STATE_CRUSHED` | `actorTableStepCrushed` | The character was squeezed. Its marker shrinks for 60 frames |
| 10 | `ACTOR_STATE_FADING_OUT` | `actorTableStepFadingOut` | The crushed character fades over 30 frames and is removed at frame 60 |

The spawn spiral is computed from the timer `t`. The marker circles the start
cell at a radius of `(240 - t) × 1.5 / 240` and a height of
`(240 - t) × 2.3 / 240 + 0.3` above the cell, making ten turns in all
(`sin(t × 20π / 240)`). It grows to scale 0.2 in the first 48 frames and
shrinks back in the last 48. The appearing character grows in height from 0
to 1 over 30 frames while its marker spirals up to its place above the head.

Each appearance plays the first voice of the character (voice 1) only once per
stage, guarded by the appear voice bits `0x1000` to `0x8000` of `modeBits`.
`actorTableStartAppear` then picks a random direction among the walkable
ones, faces it, plays sound 2 of bank 0, starts motion 0 and throws three
particles of the character's marker.

```mermaid
stateDiagram-v2
    [*] --> Spawning: actorTableSpawn
    Spawning --> Hurried: R1 or R2,<br/>timer 15 or more
    Spawning --> Appearing: 240 frames
    Hurried --> Appearing: 10 frames
    Appearing --> Idle: 30 frames
    Idle --> Walking: next cell open
    Walking --> Idle: cell reached
    Idle --> Slope: standing on a slope
    Walking --> Slope: standing on a slope
    Slope --> Walking: slope left
    Idle --> EnteringGoal: on a goal cell
    Walking --> EnteringGoal: on a goal cell
    Idle --> FellOff: height -5 or less
    Idle --> Crushed: no room<br/>or squeezed by a gimmick
    Crushed --> FadingOut: 60 frames
    EnteringGoal --> [*]: 60 frames, counted
    FellOff --> [*]: 15 frames
    FadingOut --> [*]: 60 frames
    Idle --> Swapping: character select
    Swapping --> Spawning: new files read
```

### Falling and landing

The general part of `actorTableStepMotion` starts with gravity. The rotation
eases toward its targets first (pitch and roll by 1/8 per frame, the heading by
1/3 along the short way round), and the marker is placed 1.95 above the feet.
Then:

1. When the character drops to height 1.5 or below for the first time, the
   background grid under it gets an impulse of strength 1, sound 5 of bank 3
   plays, flag `0x100` is set and the character turns head down (target pitch
   π). It is now below the board, which is lifted one unit above the grid.
2. At height 0 or below voice 7 plays once (flag `0x80`).
3. At height -5 or below the state becomes FELL_OFF.
4. `actorTableFloorHeight` and `actorTableCeilingHeight` give the floor under
   the character and the ceiling over it. When both exist and the ceiling is
   lower than the floor plus the height of the character, there is no room:
   the character is CRUSHED, flattened to height 0 and plays voice 10.
5. Above the floor the vertical speed drops by 0.02 per frame down to -0.5,
   and `fallFrames` counts the frames of falling. On the eighth frame sound 6
   plays and entry 10 of the second animation channel starts.
6. On the floor (or when this frame's move crossed it) the character is put
   on it and its vertical speed is cleared. A landing after 8 or more frames
   of falling plays sound 1 and throws three particles. Every landing starts entry 0
   of the second channel.
7. A ceiling stops a rising character.
8. While the character is in the air above the board the pitch shows the
   direction of the vertical motion: -0.19634955 radians (11.25 degrees)
   while falling, -0.3926991 (22.5 degrees) while rising, and 0 at rest.
9. `actorTableMoveEntry` applies the horizontal speed, then the speed is
   damped: × 0.75 per frame on the ground and × 0.95 in the air. A component
   of 0.01 or less becomes 0. A character that still slides stays IDLE.

The character stands on a gimmick when its height equals the top of the
gimmick at its position (`liftTopAtPoint`), and `liftIndex` is set to that
gimmick. In recording mode (`0x400`, used by the title demo) the button of that
gimmick's lane is written into `demoButtons`. The demo board thus presses the
button of whatever gimmick a character stands on, which keeps the demo moving
without a player.

### Floor and ceiling

`actorTableFloorHeight(record, &floorCell)` scans down from each of the four
corners of the character's footprint. For each corner it walks down the cells
under the corner until it finds a cell that is neither empty, nor a gimmick
value, nor a route. A slope gives the height of its surface at the corner (the
line of its edge is tested with `Check_CrossingOver`, so a corner on the far
side of the slope's diagonal is handled), any other value gives the top of its
cell. The tops of the gimmicks under the corners count too. The highest
result wins. `floorCell` returns the cell that gave it, or (-1, -1, lift) when
a gimmick gave it. The function returns -1000 when there is no floor at all.

`actorTableCeilingHeight` looks up instead. It returns the bottom of the
lowest solid cell above the character, less 0.5, or the bottom of the lowest
gimmick above it (`liftBottomAtPoint`), or -1000 for none.

### Choosing the next cell

A character on the ground and not sliding chooses where to walk. It keeps its
direction when it can. Otherwise it tries a quarter turn to one side, a
quarter turn to the other side, and last the way back:

```mermaid
flowchart TD
    A["character IDLE on the ground,<br/>no sliding"] --> B{"actorTableCanWalk(d)?"}
    B -->|yes| W["walk on in d"]
    B -->|no| C{"actorTableCanWalk(d + 1)?"}
    C -->|yes| W1["turn to d + 1"]
    C -->|no| D{"actorTableCanWalk(d + 3)?"}
    D -->|yes| W3["turn to d + 3"]
    D -->|no| E{"actorTableCanWalk(d + 2)?"}
    E -->|yes| W2["turn back to d + 2"]
    E -->|no| S{"stillFrames > 0?"}
    S -->|yes| CTR["walk to the centre of<br/>the floor cell, direction -1"]
    S -->|no| STAY["stay"]
    W --> T["walkTarget = centre of the<br/>next cell, state WALKING"]
    W1 --> T
    W3 --> T
    W2 --> T
```

The directions are taken modulo 4, so `d + 1` is a quarter turn one way and
`d + 3` a quarter turn the other way. Players describe the same order for the
characters at a crossing: straight on, then right, then left, then back.

`actorTableCanWalk(record, direction)` decides whether the next cell is open.
It looks at the cell under the feet (the cell at the character's position, 0.1
below it) and at the floor cell:

1. When either of them is a slope going down in `direction`, the answer is yes.
2. The target is the cell next to the cell under the feet in `direction`, in
   the same row.
3. The two cells above the target (rows `r + 1` and `r + 2`) must be empty, a
   gimmick value or a route. A block, a slope, a start or a goal there is a
   wall.
4. No gimmick may be in those two cells at the moment, measured from the
   gimmick models.
5. The target itself must be a floor: a block (1), a start or a goal (14 to
   23), or a slope that goes down in `direction`.
6. Failing that, a gimmick whose top is within 0.1 of the character's feet at
   the target point is a floor too.

A character therefore never steps off an edge on its own and never climbs a
step. It turns at every edge and every wall. Characters only fall when a
gimmick moves away from under them, when a gimmick throws or pushes them, or
when a slope carries them past its end.

When a character has been standing still for at least one frame and finds no
open direction, it walks back to the centre of its floor cell with direction
-1. On arrival it takes the direction closest to the heading it arrived with
(each of the four headings covers ±45 degrees). This recentres characters that
a gimmick pushed off the middle of a cell.

### Walking

In state WALKING the character turns toward `walkTarget` and moves toward it
at the walk speed of the current speed level. When it arrives within one
step, it becomes IDLE and chooses again. When it has left its cell and the
cell ahead closed in the meantime (a gimmick moved into the way), it stops at
once.

| Speed level | Walk speed (cells per frame) | Motion channel | Channel speed |
| --- | --- | --- | --- |
| 0 | 0.04 | 1 | 1.0 |
| 1 | 0.08 | 1 | 2.0 |
| 2 | 0.105 | 2 | 1.0 |

The tables `gWalkSpeedByLevel`, `gWalkChannelByLevel` and
`gWalkChannelValueByLevel` have six entries. Levels 3 and 4 (0.15 and 0.2) and
a closing 0 are never used, because `boardPlayUpdate` caps the level at 2. The
level is 0 normally and goes up by 1 for each of L1 and L2 held on either
controller, so L1 or L2 doubles the speed and both together give the fastest
walk. A demo with L2 in its demo buttons adds 2.

The source calls the motion choices "channels". Two helpers in
`src/ov04/transform_pool.c` drive the two animation channels of the XenoActor
described on the [actors page](../../libraries/actors.md):

- `actorTableStartBodyMotion(record, mode, speed)` sets a blend length of 5
  for the body channel, starts body motion `mode` (with `XenoActorCheckMode`,
  so a running motion does not restart) and sets the play speed of the body
  channel to `speed`.
- `actorTableStartFaceEntry(record, entry)` sets a blend length of 5 for
  the second channel and selects its entry `entry` (`XenoActorSetFaceMode`).
  The second channel reads its entries from `rsrc[9]`, which every character
  of the minigame points at `gCharacterFaceTable`.

A third helper, `actorTableResetBodyMotion`, returns to body motion 0 at speed 1
and has no caller. The engine uses these values:

| Channel | Value | Used when |
| --- | --- | --- |
| body | motion 1 at speed 1 | Creation of the record |
| body | motion 0 at speed 1 | Appearing, entering a goal |
| body | motion 1 or 2 at the speed of the level | Walking (table above) |
| body | motion 2 at speed 0.25 | In the air, falling or rising |
| body | motion 2 at speed 2 | Leaving during a swap |
| second | entry 0 | Landing, appearing |
| second | entry 4 | Pushed by a gimmick |
| second | entry 7 | Thrown up by a gimmick, entering a goal |
| second | entry 8 | Leaving during a swap |
| second | entry 10 | Falling for 8 frames or more |

### Collisions with the board

Movement is always tested against the board. `actorTableMoveEntry` moves the
character along X, then Y, then Z, and after each axis calls
`actorTableFindCollision`. That function tests twelve points of the
character's box with `boardSolidSlotAtPoint`: the four corners of the
footprint at the feet, at half height and at full height. When a point is
inside something solid, the move along that axis is taken back and the speed
on that axis is multiplied by 0.75.

`boardSolidSlotAtPoint` first tests the ten gimmick models as boxes of one
cell. It then looks at the cell that contains the point. A slope is solid
below its surface, any other value is solid when its `standable` field is 1.
It returns the pool entry of what it hit, or -1.

After the gimmicks have moved, `actorTablePushOutAll` runs
`actorTablePushOut` for every character. A character that overlaps something
is moved out along the axis on which it moved most since the start of the frame,
to 0.01 beyond the face of the obstacle it hit (the vertical speed is cleared
when the axis is Y). If it is still inside something, its position is left as
it was before the push.

### Copying to the model

At the end of `actorTableUpdate` every record that is not spawning is copied
into its XenoActor:

1. Draw flag `0x8000` is cleared and `0x8000000` set. Flag `4` hides the
   model when event flag `0x2` is clear.
2. `actorStepInterpolation` advances the four timed interpolations (position,
   rotation, scale and opacity) of the record. The engine itself never starts
   one.
3. Position, rotation and scale are copied. An opacity below 1 sets draw flag
   `0x10000` and the actor's alpha.
4. The actor uses the third light set of the engine,
   `edgeBuffers[2].actorLight` (see [Lights](#lights)).
5. The point at the top of the box is projected to the screen
   (`boardProjectToScreen`) into `screenPosition`, where messages and the
   combo digits of the character appear.

While the game is paused, or during the short input delay after a menu, no
record moves and the animation speed of every model is set to 0.

## Gimmicks in play

The gimmick blocks (ギミック in the debug texts) are what the player controls.
The source calls them *lifts*. A board has room for ten of them, and each one
is described by three arrays of the board: its home cell in `liftCoords`, the
number of cells it travels in `liftTravel` and its direction of travel in
`liftDirection`. The cell value at its home cell says which button drives it:

| Cell value | Lane | Button | Colour |
| --- | --- | --- | --- |
| 6 | 0 | circle | red |
| 7 | 1 | cross | blue |
| 8 | 2 | triangle | green |
| 9 | 3 | square | pink |

All gimmicks of one lane move together. A gimmick can travel in any of the six
directions, sideways along a row or a column, up or down, and its path is a
straight line of up to five cells. The cells of the path hold value 24
(route), which makes them air for the characters and keeps the editor cursor
off them. Each gimmick has a model in pool entry `157 + lift` and up to six
route models in entries `181 + 6 × lift` to `186 + 6 × lift`. The first of
these marks the home cell and the others the cells of the path. In the editor
a copy of the gimmick at half opacity in entry `167 + lift` shows where the path
ends.

### Lanes

The state of the four lanes is in the state block: `liftState[4]`,
`liftHeight[4]`, `liftTimer[4]` and `liftPad[4]`. `liftPad` is the controller
port that drives the lane, taken from the options at the start of play, so in
the two-player mode each player can own some of the colours. The global
`liftTravel` of the state block (not the per-gimmick one of the board) is the
number of frames a full stroke takes: 7 normally, 6 on stages 60 to 79.

`boardLiftsUpdate` runs each lane through six states:

| Value | Constant | What happens |
| --- | --- | --- |
| 0 | `LIFT_STATE_IDLE` | At home. When the button is held, the lane starts rising at height 1. Each gimmick of the lane plays its own sound (bank 1, sound `lift + 1`, or `lift + 11` when a speed button is held) and the player of the lane scores one point |
| 1 | `LIFT_STATE_RISING` | The height goes up by 1 per frame. At the full stroke the lane becomes RAISED |
| 2 | `LIFT_STATE_LOWERING` | The height goes down by 1 per frame. At 0 the lane becomes LOWERED |
| 3 | `LIFT_STATE_LOWERED` | Waits 5 frames (`LIFT_TIMER_FRAMES`), then IDLE |
| 4 | `LIFT_STATE_RAISED` | Waits 5 frames, then HELD |
| 5 | `LIFT_STATE_HELD` | At the end of the path. When the button is released, the lane starts LOWERING and every gimmick of the lane plays sound 8 of bank 0 |

A tap of the button therefore always runs a whole stroke: out in 7 frames, a
pause of 5, back in 7, and another pause of 5 before the lane takes the button
again. Holding the button keeps the gimmicks at the end of their paths.

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Rising: button held<br/>sound, score + 1
    Rising --> Raised: height = stroke
    Raised --> Held: 5 frames
    Held --> Lowering: button released<br/>sound 8
    Lowering --> Lowered: height = 0
    Lowered --> Idle: 5 frames
```

During the title demo and the scripted tutorials the buttons come from
`demoButtons` instead of the controllers (mode bit `0x10`).

### Moving a gimmick

Each frame every existing gimmick is placed from the height of its lane. With
`T` the stroke length and `h` the height, the position is

```
position = end + (home - end) × (T - h)² / T²
```

where `home` is the centre of the home cell and `end` the centre of the cell
`liftTravel` steps away in the gimmick's direction. At height 0 the gimmick is
at home and at height `T` at the end. The curve is quadratic in `T - h`, so a
gimmick leaves home fast and slows down as it reaches the end, and on the way
back it starts slowly and arrives fast. Gimmicks with a longer path cover
more distance in the same seven frames, so they move faster.

When a gimmick has moved in this frame, it acts on the characters:

1. A gimmick at height 2 or below gives the background grid under it a small
   impulse (strength 0.25).
2. Every character that stands on it (`liftIndex` equal to the gimmick) is
   carried by the same distance. Its walk target is moved along when the
   gimmick moves sideways, and its vertical speed takes 0.35 of the gimmick's
   vertical step. A rider on a slope state goes back to walking.
3. A gimmick that moves up throws its riders off. They lose their stand on the
   gimmick and get a horizontal speed in their facing direction of 0.2, 0.3 or
   0.4 depending on the speed level.
4. The direction of the move is worked out from the change of position (X,
   then Y, then Z, the last non-zero one wins).
5. Every other character whose box overlaps the gimmick's cube is pushed:

| Move | The character |
| --- | --- |
| Sideways (directions 0 to 3) | Is put against the leading face of the gimmick, takes the gimmick's step as speed, turns to face the push direction and takes it as its walk direction |
| Down (direction 4) | Is put under the gimmick and takes half of its step as vertical speed |
| Up (direction 5) | Is put on top of the gimmick, takes half of its step as vertical speed and is launched forward at the knock-back speed of the level. Sound 4, voice 6 or 8 at random, second channel entry 7 |

Every push except an upward one also plays sound 5, a random voice 8 or 9,
second channel entry 4 and throws three particles of the character's marker
along the push direction. A walking character becomes IDLE, so it chooses its
next cell again after the push.

After the push the character is tested against the board. If it collides,
`actorTablePushOut` tries to free it. If it still collides, it is caught
between the gimmick and something solid and is CRUSHED: sound 3, voice 10,
width set to 0, the animation stopped, and its scale on the push axis set to 0,
so the model is shown flattened in the direction it was squeezed. It is then
placed against the gimmick on that axis.

```mermaid
flowchart TD
    M["gimmick moved this frame"] --> R["carry the riders"]
    R --> U{"moving up?"}
    U -->|yes| K["riders thrown off<br/>at knock-back speed"]
    U -->|no| D
    K --> D["direction of the move"]
    D --> O{"character overlaps<br/>the gimmick?"}
    O -->|no| N["next character"]
    O -->|yes| P["push: put against the face,<br/>turn, sound, voice, particles"]
    P --> C{"collides with the board?"}
    C -->|no| N
    C -->|yes| Q["actorTablePushOut"]
    Q --> C2{"still collides?"}
    C2 -->|no| N
    C2 -->|yes| X["CRUSHED<br/>flattened on the push axis"]
```

### Gimmicks as floor and wall

A gimmick is a solid cube of one cell wherever its model is. Characters stand
on its top (`liftTopAtPoint` accepts a foot within 0.1 below the top) and
bump into its sides (`boardSolidSlotAtPoint` tests the ten gimmick cubes before
the cells). The walk test refuses a step into a cell where a gimmick is at that
moment, and accepts a step onto a gimmick whose top is level with the feet.
A row of gimmicks that are out can therefore serve as a bridge, and the same
gimmicks at home leave a gap that the characters turn away from.

## Goals, combos and the end of a stage

A character reaches a goal when it stands on a goal cell that accepts it:
value 23 for anyone or `19 + slot` for its own slot. The test is made every
frame in which the character is on the ground, on the cell 0.1 below its feet.
On the demo boards (mode bit `0x100`) goals are ignored and the characters
walk on.

`actorTableEnterGoal` then runs these steps:

1. The state becomes ENTERING_GOAL with a target at the centre of the goal
   cell. Body motion 0 and second channel entry 7 start.
2. `comboCount` goes up by 1 and `comboTimer` is set to 30 frames. Outside the
   play and clear screens the combo count is reset to 0.
3. In play the remaining count rises by `comboCount - 1`: the first character
   of a combo gives nothing, the second gives one more character, the third
   two more and so on.
4. From the second character of a combo on, the combo number followed by text
   entry `0x1BE` goes to the message log.
5. `hudShowComboCount` (`src/ov04/hud.c`) shows the combo digit at the head of
   the character, flying to the right edge, and in play the total bonus of the
   combo as "+NN". The totals come from `gComboLifeBonus`: 1 for a combo of 2,
   3 for 3, 6 for 4, 10 for 5, up to 36 for 9.
6. Voice and sound follow the combo count:

| Combo | Voice | Sound (bank 0) |
| --- | --- | --- |
| 1 | 2 | 7 |
| 2 | 3 | 10 |
| 3 | 4 | 11 |
| 4 or more | 5 | 12 |

`boardPlayUpdate` counts `comboTimer` down. When it runs out, the combo ends:
`hudShowComboMessage` shows the message of a combo of 2 to 8 (texts `0x382` to
`0x388`) and sets the count back to 0. Two characters that enter goals within
30 frames of each other therefore form a combo, and each further one within 30
frames of the last extends it.

For 60 frames the character spins faster and faster (the heading grows by
`t/32` per frame), shrinks in height and opacity and slides to the centre of
the cell. Its marker shrinks with it. At frame 60 the escape is counted:

1. `hudAddProgress(1)` adds one escaped character to `progressCount`.
2. The record is removed.
3. On the play screen, when `quota ≤ progressCount`, the stage is cleared.
   The screen becomes 21 (`SCREEN_STAGE_CLEAR`), sound 2 of bank 2 plays, the
   HUD sprites 42 to 73 and 74 to 83 fade out, and a title appears:

| Stage | Title |
| --- | --- |
| A world stage other than the tenth | `STAGE w-s CLEAR!` |
| The tenth stage of a world | `WORLD w CLEAR!!!` |
| An edited stage other than the tenth | ` STAGE s CLEAR! ` |
| The tenth edited stage | `EDIT WORLD CLEAR` |

Below the title three smaller lines show text entries 905, 906 and 907.

The stage clear screen waits for START. `boardPlayUpdate` then stores the
elapsed frames as a best time and the sum of remaining and escaped
characters as a best score (`bestTimeInsert`, `bestScoreInsert` of the
[HaKox page](hakox.md)) and opens the result menu. A stage that was started
from the editor (mode bit 4, test play) returns to the editor instead.

### Game over

`stageCheckGameOver` runs every frame of play except on the clear screen. The
game is over when no character is left to spawn (`characterStock ≤ 0`)
and none is on the board. It then:

1. plays sound 3 of bank 2 and shows text entry `0x37F` as a title, with three
   smaller lines of text entries `0x389` to `0x38B` under it,
2. writes a line to the message log: text `0x23A` when nobody escaped and the
   quota was 1, text `0x23B` when nobody escaped and the quota was larger, or
   text `0x23C`, the number of missing characters and text `0x23D` otherwise,
3. switches to screen 17 (`SCREEN_GAME_OVER`) and resets the sound slots.

The game over screen moves on after START or 120 frames, to the stage start
menu (or the editor after a test play).

The quota can be met while characters are still on the board. The stage ends
at the moment the last needed character finishes its goal animation. The
characters that are still walking keep walking on the clear screen, and their
goals still count as combos (the combo count is kept on the clear screen), but
they no longer change the remaining count.

```mermaid
flowchart TD
    G["character on its goal cell"] --> E["actorTableEnterGoal<br/>combo + 1, timer 30"]
    E --> B["remaining += combo - 1"]
    B --> A["60 frames: spin and shrink"]
    A --> P["hudAddProgress(1)"]
    P --> Q{"quota ≤ progress<br/>on the play screen?"}
    Q -->|yes| CL["SCREEN_STAGE_CLEAR<br/>STAGE w-s CLEAR!"]
    Q -->|no| GO{"remaining ≤ 0 and<br/>nobody on the board?"}
    GO -->|yes| OV["SCREEN_GAME_OVER<br/>text 0x37F"]
    GO -->|no| PL["play goes on"]
```

### Scores and debug keys

`scoreAdd(port, points)` adds to `score[0]` or `score[1]` only while mode bit
`0x200000` (the lanes split between two players) is set, capped at 10000.
The engine scores one point per gimmick moved out. The score belongs to the
two-player mode of the [HaKox page](hakox.md).

With the debug mode of the master code active (`gMasterCodeActive` equal to
`MASTER_CODE_DEBUG`), `boardPlayUpdate` accepts four extra inputs: up on the
second controller spawns a character, and L1 + L2 + R1 + R2 with triangle,
square or circle on the first controller clears the stage ("CHEAT CLEAR"),
ends it ("CHEAT OVER") or adds one escaped character.

## The board editor

The game lets the player build stages. The editor runs on screen 25
(`SCREEN_EDITOR`) and is opened by `boardEditorOpen(resetText)`. The menus
around it (the editor menu on START, the tools menu on SELECT, test play,
saving to one of the ten edit slots) belong to the [HaKox page](hakox.md).
This section covers the editing itself.

### Opening the editor

`boardEditorOpen` first settles a running board change. A change that is
still leaving or swapping is restarted with stage 99 (the empty board), and a
change that is already growing is redirected to stage 80 without play. It
then:

1. fades out the HUD sprites and shows record text `0x37D` for 120 frames,
2. clears the demo, title demo, recording, pause, slow-turn and camera-lock
   mode bits,
3. sets the stage number to 80 (`STAGE_NUMBER_EDIT`),
4. puts the cursor model (kind `0x24`) in pool entry 0 and model 44 at scale 3
   at (19, 2, 19) in entry 3, a corner of the board. Model 44 is
   `ModelExt\yajirusi.pxy` (矢印, arrow), and the debug texts name pool entry 3
   座標軸 (coordinate axes), so the model is the axis arrows of the board,
5. clears the messages, switches to screen 25 and, when `nextKind` of the
   state block is -1, sets background 45 and colour preset 0,
6. opens the editor help the first time (option bit `0x800` remembers it), or
   shows the name of the selected cell value,
7. starts the message log (when asked) and adds text `0x1F6`.

### Controls

`boardEditorUpdate` reads the first controller once per frame.

| Input | Action |
| --- | --- |
| Direction buttons | Move the cursor one cell along a horizontal axis, relative to the camera |
| L1 / L2 | Move the cursor one row up or down |
| Circle (held) | Place the selected value at the cursor (`boardPlaceCell`) |
| Triangle (held) | Take the value under the cursor as the selected value (`boardEditorPickCell`) |
| Cross (held) | Erase the cell under the cursor (`boardRemoveCell`) |
| R1 / R2 | Select the previous or next value that the editor offers |
| R3 + R1 / R2 | Raise or lower the quota (`counterA`) between 1 and 99 |
| R3 + L1 / L2 | Raise or lower the number of characters (`counterB`) between 1 and 99 |
| Square (held) on a gimmick | Set the path of the gimmick (see below) |
| START | Editor menu |
| SELECT | Tools menu |

The direction buttons follow the camera. The camera heading in degrees picks
one of four quadrants (45 to 135, 135 to 225, 225 to 315, and the rest), and
`gCursorDirectionKeys` holds, for each quadrant, which of up, right, down and
left moves the cursor toward -Z, +X, +Z and -X. The buttons thus keep their
meaning on the screen while the camera turns. Each move points the camera focus at
the cursor and plays sound 1 of bank 3. A cursor in rows 0 or 1 makes the
background grid under it ripple.

The cursor stays inside the interior of the board: cell groups and columns 1
to 17 and rows 1 to 7. The outer ring of cells and row 0 are never edited. A
cursor that would leave the interior is held back with message `0x223`.

The cursor model sits in pool entry 0 and pulses between scale 1.01 and 1.21
once every 32 frames while it glides to its cell (1/2 of the distance per
frame). Entry 1 shows the selected value at half size inside the cursor,
turned like the real cell. With the master code active and option bit
`0x100` (the photo mode of the options) the cursor is hidden.

### Placing a cell

`boardPlaceCell(coord, value)` refuses to do anything when the cell already
holds the value. Otherwise it runs four placement checks, then the limits, and
only then replaces the cell:

| Check | Refuses when | Message |
| --- | --- | --- |
| `boardCheckSpaceAbove` | A start or goal (14 to 23) is placed with a cell taken one or two rows above it | `0x21C` |
| `boardCheckHeadroomBelow` | Any cell is placed one or two rows above a start or goal | `0x21B` |
| `boardCheckNeighbourFacing` | Any cell is placed next to a slope (in the same row or the row below) whose low side faces this cell | `0x21D` |
| `boardCheckSlopeExit` | A slope is placed with its low-side neighbour cell, or the cell above that, taken | `0x21E` |
| free gimmick | A gimmick is placed and all ten are used | `0x222` |
| blocks and goals | Values 1 to 5 and 19 to 23 together would exceed 150 | `0x21F` |
| starts | Values 14 to 18 would exceed 4 | `0x220` |
| goals | Values 19 to 23 would exceed 20 | `0x221` |

The four checks keep a stage playable. A start or goal needs two free cells
above it for the 1.2-cell-tall character, and a slope needs a free exit at its
low side so that a character walking down it does not walk into a wall. With
option bit `0x4000` (`OPTION_EDIT_UNLIMITED`) each check still shows its
message but lets the placement through. The limits have no such exception.

Every refusal goes through `boardEditorShowMessage`, which plays sound 4 of
bank 3, resets the key repeat of the controller and adds the message to the
log unless it is the one shown last.

When the checks pass, the old cell is removed, the value is written and its
model is created (`boardCellModelCreate`). Blocks, slopes and goals take the
first free pool entry from 7 to 156, and starts take one of the entries 177 to
180. A gimmick value is placed through `boardPlaceLift` instead, which takes a
free gimmick, records its cell with a travel of 0 and no direction, and creates
its model. Last, any character on the board that overlaps the new cell is
removed. Sound 2 of bank 3 confirms the placement.

`boardRemoveCell(coord)` clears a cell: it lowers the counters, removes a
gimmick together with its path, hides the model, and turns every stacked
block model whose upper neighbour became empty back into a plain block
model. Sound 3 of bank 3 confirms the removal.

The status lines at the top of the editor screen are filled in every frame:
the number of characters and the quota of the board, how many blocks and goals
are still allowed (`150 - placedKindAD`), how many goals (`20 - placedKindD`),
how many starts (`4 - placedKindC`), how many gimmicks are free, and the
cursor coordinates. The board title is shown at the bottom right.

### Setting the path of a gimmick

A gimmick needs a path before it moves. The player holds square with the
cursor on a gimmick cell (values 6 to 9). The editor enters placing mode (mode
bit `0x1000000`): the old route of that gimmick is removed, log text `0x1FF`
explains the mode, and a target marker (model `0x25` in pool entry 2) appears
at the gimmick. While square stays held, the direction buttons and L1/L2 move
the target instead of the cursor:

1. The first move fixes the axis. Once the target has left the gimmick, it can
   only move along that axis (message `0x229` otherwise). Moving it back onto
   the gimmick frees the axis again.
2. The target may not enter an occupied cell (`0x226`).
3. It may not end one or two rows above a start (`0x227`) or a goal (`0x228`).
4. Its Manhattan distance from the gimmick may not exceed 5 (`0x225`).
5. It stays inside the interior of the board (`0x224`).

When square is released, `boardSetLiftPath(cursor, target)` records the
direction from the first axis on which the target differs, the travel as the
distance between the two cells, and writes value 24 into each cell of the
path with a route model. The half-transparent copy of the gimmick is put at
the end of the path.

```mermaid
sequenceDiagram
    participant P as player
    participant E as boardEditorUpdate
    participant B as board 0
    P->>E: hold square on a gimmick
    E->>B: remove the old route
    E-->>P: target marker, text 0x1FF
    P->>E: direction buttons, L1, L2
    E->>E: axis lock, occupied,<br/>start/goal, distance 5 checks
    P->>E: release square
    E->>B: boardSetLiftPath:<br/>direction, travel, route cells 24
    E-->>P: half-transparent copy at the end
```

### Shifting the board

The tools menu offers to move the whole board one cell in any of the six
directions (`boardShift(direction)`). The shift is refused with message
`0x22E` when any filled cell would leave the interior. Otherwise every
interior cell moves by one with wrap-around (modulo 17 for groups and columns,
modulo 7 for rows), the gimmick home cells move the same way, and all models
are rebuilt with `boardModelsCreate(0)`.

### The master code

`boardModelsCreate` checks every board it builds for a pattern of gimmick
cells, but only when the game loop of the main executable has bit `0x8000000`
in `GAME_LOOP_BLOCK->loopFlags`:

| Cell (g, r, c) | Value |
| --- | --- |
| (4, 3, 1) | 6, a circle gimmick |
| (9, 4, 1) | 7, a cross gimmick |
| (9, 3, 5) | 8, a triangle gimmick |
| (5, 3, 6) | 9, a square gimmick |
| (4, 2, 10) | the same value as (4, 3, 1) |
| (4, 3, 14) | the same value as (9, 4, 1) |
| (6, 4, 17) | the same value as (9, 3, 5) |

When all seven cells match, `OPTION_MASTER_CODE` is set in the saved option
flags. The player draws the code in the editor with gimmicks, and the
consequences of the flag are described on the [HaKox page](hakox.md).

### Unused editor code

`boardPlaceRandomBlocks` in `src/ov04/board_setup.c` places 16 blocks of value
1 at random cells, and no code calls it. `effectPairFind` and
`copyEffectRecordPair` in `src/ov04/board_play.c` search and copy two-byte
records of a table at `gWorldTable`, and they have no caller either.

## Stage scripts

The first stages of the game teach the rules with guided steps: the camera
moves to a place, a message points at a gimmick or a character, and play waits
for the player to press a button or for a character to reach a cell. These
steps come from a small script language in `src/ov04/board_script.c`. The
whole script is one array of 16-bit words, `gBoardScript` (3072 words), with
one section per scripted stage.

### Layout

A section starts with command 18 followed by the stage number and ends with
command 19. Command 20 ends the whole script. Each command is one word followed
by a fixed number of operand words, given by `gBoardScriptOperandCounts`:

```
command:  0  1  2  3  4  5  6  7  8  9 10 11 12 13 14 15 16 17 18 19
operands: 6  1  1  1  2  4  1  0  8  8  1  1  4  5  5  7  6  0  1  0
```

`boardScriptFindSection`, called by `boardPlayStart`, walks the script command
by command with these counts. It stops at command 20 or after `0xC00` words.
When it finds `18, stage` for the current stage, it searches on for the 19
that ends the section. A section without an end makes the function call
`exit(1)`. A section that is found shows record text `0x37E` in sprite 74,
sets the cursor to the first command after the marker and sets mode bit 8
(`SCREEN_MODE_SCRIPT_RUNNING`).

The script of the game holds ten sections and ends at word 2236. They belong
to stages 0, 3, 10, 1, 4, 12, 11, 2, 14 and 13, in this order in the array,
which are the first five stages of world 1 and of world 2.

### Running

`boardScriptUpdate` is called at the start of every frame of
`boardPlayUpdate`, before the pause test, so a script keeps running while it
holds the game paused. While mode bit 8 is set it executes commands until one
of them sets a wait state, then checks the wait:

| Wait state | Set by | Ends when |
| --- | --- | --- |
| 0 | | The script runs on |
| 1 | command 3 | The frame count has run down |
| 2 | command 4 | The button is pressed (mode 10, sound 2 of bank 5) or released (any other mode) on the first controller |
| 3 | command 5 | The character in the given record stands in the given cell |
| 4 | command 19 | Never. The script is over and mode bit 8 is cleared |

Each frame the update also rescales one random sprite of the sprites 74 to 82
to a random size between 0.25 and 0.75 (its test `Get_Rnd(0, 0) == 0` is
always true), which keeps the title of the scripted stage wobbling.

```mermaid
flowchart TD
    U["boardScriptUpdate"] --> R{"mode bit 8?"}
    R -->|no| X["return"]
    R -->|yes| W{"wait state 0?"}
    W -->|yes| C["run the command at the cursor<br/>cursor += 1 + operands"]
    C --> W
    W -->|no| K{"wait satisfied?"}
    K -->|yes| Z["wait state = 0<br/>(next frame runs on)"]
    K -->|no| X
```

### Commands

| Command | Handler | Operands | Action |
| --- | --- | --- | --- |
| 0 | `boardScriptSetCamera` | group, row, column, pitch, yaw, distance | Puts the camera focus at the centre of the cell (at once) and sets pitch and yaw in degrees and the distance in hundredths as the camera's home values |
| 1 | `boardScriptLockCamera` | switch | Mode bit `0x20` (camera controls off) on, or off when the operand is 12 |
| 2 | `boardScriptSetPaused` | switch | Pauses the board with 1, resumes it with any other value |
| 3 | `boardScriptWaitFrames` | frames | Waits |
| 4 | `boardScriptWaitButton` | button, mode | Waits for a button of the first controller: 2 circle, 3 cross, 4 triangle, 5 square, 6 L1, 7 R1, 8 L2, 9 R2. Mode 10 waits for a press, any other value for the release |
| 5 | `boardScriptWaitActorAtCell` | record, group, row, column | Waits until the character of the record stands in the cell |
| 6 | `boardScriptSpawnCharacter` | slot | Spawns a character of the slot (-1 for any) |
| 7 | `boardScriptHurrySpawn` | | Hurries the longest-waiting spawn |
| 8 | `boardScriptSetDemoButtonsAndFlag` | eight switches | As command 9, then `gsLetterboxFadeSet(1)`, which slides black bands in at the top and bottom of the screen |
| 9 | `boardScriptSetDemoButtons` | eight switches | Turns demo input on and presses circle, cross, triangle, square, L1, L2, R1 and R2 for each operand that is 10 |
| 10 | `boardScriptSetDemoInput` | switch | Demo input and the black bands off with 12, on otherwise |
| 11 | `boardScriptAddLogEntry` | text | Adds text entry `text` to the message log |
| 12 | `boardScriptShowMessage` | text, x, y, style | Opens a message of text entry `text` at (x, y) |
| 13 | `boardScriptShowActorMessage` | text, x, y, style, record | The same, attached to the character of the record (or to its marker while it spawns) |
| 14 | `boardScriptShowLiftMessage` | text, x, y, style, gimmick | The same, attached to a gimmick model |
| 15 | `boardScriptShowCellMessage` | text, x, y, style, group, row, column | The same, attached to the centre of a cell |
| 16 | `boardScriptShowScreenMessage` | text, x, y, style, sx, sy | The same, attached to a screen point |
| 17 | `boardScriptCloseMessage` | | Closes the newest script message (sound 5 of bank 5) |
| 18 | `boardScriptNoop` | stage | The section marker. Its handler does nothing and does not move the cursor, so the script must never reach it |
| 19 | `boardScriptStop` | | Ends the script |

The message commands 12 to 16 all play sound 4 of bank 5 and open a message of
kind `0x1D` with `messageShowEntry` (`src/ov04/minigame_main.c`, see the
[HaKox page](hakox.md)) at scale 2.5 and colour `0x802F4F5F`. A style operand of
15 passes message flag 1, any other value 0. The messages attached to an
object follow it on the screen, which is how a balloon points at a moving
character.

The names of commands 1, 7 and 11 describe their mechanics. Command 1 locks
the camera controls, command 7 hurries a spawn rather than ending anything,
and command 11 only adds a log line.

### An example

The section of stage 0 (WORLD 1-1) begins like this, decoded with the operand
counts:

```
   0  stage              0
   2  logEntry           0
   4  camera             7, 4, 13, -33, 50, 1342
  11  waitFrames         60
  13  cellMessage        6, 128, 64, 15, 7, 4, 17
  21  pause              1
  23  waitButton         2, 10
  26  waitButton         2, 11
  29  closeMessage
  30  pause              0
  32  spawn              -1
  34  actorMessage       1, 128, 64, 14, 0
  40  demoInput          13
  42  waitFrames         120
  44  closeMessage
  45  actorMessage       2, 192, 64, 15, 0
  51  pause              1
  53  waitButton         2, 10
  56  waitButton         2, 11
  59  closeMessage
  60  pause              0
```

The camera looks at cell (7, 4, 13) from 13.42 units away. A message points at
cell (7, 4, 17), the board stops and the script waits until circle is pressed
and released. Then the first character is spawned and the script talks about it
while the board runs, with demo input on so that the player's buttons do not
move the gimmicks yet. Black bands slide in at the top and
bottom of the screen while the demo input is on. The rest of the section follows the same pattern of
message, pause, button and close, and ends with command 19.

```mermaid
sequenceDiagram
    participant S as gBoardScript
    participant U as boardScriptUpdate
    participant G as game
    participant P as player
    S->>U: camera 7, 4, 13
    U->>G: camera home values
    S->>U: cellMessage 6 at (7, 4, 17)
    S->>U: pause 1
    U->>G: SCREEN_MODE_PAUSED
    S->>U: waitButton circle press
    P->>U: circle
    S->>U: waitButton circle release
    P->>U: release
    S->>U: closeMessage, pause 0
    U->>G: board runs again
    S->>U: spawn -1
    U->>G: actorTableSpawn(-1, 1)
```

## The camera

`boardCameraUpdate` in `src/ov04/actor.c` runs every frame on every screen of
the minigame. It orbits the camera around a focus point. The state lives in
the state block: the focus and its smoothed copy, pitch, yaw and distance, a
target value of each (the stage's start view, kept for the L3 reset) and a
home value of each (where the camera is gliding to). A home distance of 0 or
more means a glide is running.

### Free control

When the camera controls are not locked (mode bit `0x20`) and no glide runs:

| Input | Action |
| --- | --- |
| Left stick | Moves the focus over the board, relative to the camera heading. The stick direction is rounded to one of 256 directions and the speed is the stick deflection × 0.001 cells per frame |
| L1 / L2 on screen 13 | Raise or lower the focus by 0.075 per frame. Screen 13 is the view mode that START opens during play |
| L3 | Back to the stage's start view: focus, pitch, yaw and distance targets |
| Right stick | Tilts (vertical) and turns (horizontal) the camera by deflection × 0.0001 × (camera speed + 1) radians per frame. The options can reverse each axis |
| R3 held + right stick | Zoom: the distance changes by deflection × 0.001, between 3.5 and 30.3. Pressing R3 adds text `0x1BC` to the log |

The focus stays within -0.5 to 19.5 on X and Z and 0 to 16 in height. The pitch
stays between -1.4137167 (81 degrees down) and 0.09424778 (5.4 degrees up).
With mode bit `0x40` and no glide, the horizontal axis of the right stick is
replaced by a constant 32, so the camera turns slowly round the board on its
own. `boardPlayStart` sets the bit for a new stage, and the menus clear it as
soon as either stick is touched.

### Snapping to a view

On the play screen the direction buttons jump to fixed views, unless option
bit `0x1000` gives them to the spawn hurry instead:

| Button | Changes | Views |
| --- | --- | --- |
| Right | Heading | 65° → 155° → 245° → 335° → 65° |
| Left | Heading | the same views in the other order |
| Up | Pitch | -37.8°, then -81° (the steepest pitch allowed) |
| Down | Pitch | -37.8°, then +5.4° (the flattest pitch allowed) |

The four headings are 1.134464, 2.7052603, 4.2760568 and 5.8468533 radians,
diagonal views 25 degrees off the axes of the board. Each press plays sound 3
of bank 3, sets mode bit `0x8000000` and starts a glide. A glide moves the
distance, pitch and yaw 1/16 of the way to their home values per frame (1/16
× (camera speed + 1) while snapping) and ends when all three are within 0.15.

### Placing the camera

At the end of the update the orbit point is computed with
`Get_Point_By_Rotation(smoothed focus, pitch, yaw, distance)`. The camera
position and the smoothed focus both move toward their goals by `1 / (11.5 /
(camera speed + 1))` of the distance per frame, so the camera speed option
makes every motion snappier. Then:

1. `cameraSetPosition` and `cameraComputeAngles` set the view of the renderer.
2. `lightSetTargetDirection(0, ...)` turns the first board light toward the
   camera (see [Lights](#lights)), so the board is always lit from the
   viewer's side.
3. `cameraMoveHeading` is set to the heading from the camera to the focus
   minus π. The left stick uses it in the next frame, so the stick directions
   follow the view.

```mermaid
flowchart LR
    LS["left stick"] --> F["cameraFocus"]
    L3["L3"] --> F
    SC["script command 0"] --> F
    F --> SF["cameraSmoothedFocus<br/>eased"]
    RS["right stick, R3"] --> PYD["pitch, yaw, distance"]
    DP["direction buttons"] --> H["home values<br/>glide"]
    H --> PYD
    SF --> O["Get_Point_By_Rotation"]
    PYD --> O
    O --> CP["cameraPosition<br/>eased"]
    CP --> V["cameraSetPosition<br/>cameraComputeAngles"]
    CP --> LT["light 0 of the board<br/>points from the camera"]
```

## Lights

The engine keeps three light sets in the state block, `edgeBuffers[3]`. Each
one is 0x180 bytes in the layout of an `XglLightSet` of the main executable: six
light directions, the view direction, six light colours, an ambient colour and
further fields (see the [rendering page](../../architecture/rendering.md)). The
source names them `HakoxLightSet` and calls their entries vertices and
segments. The code that uses them treats them only as light sets:

| Set | Constant | Use |
| --- | --- | --- |
| 0 | `EDGE_BUFFER_CURRENT` | The lights of the board models. `transformPoolUpdateDraw` passes it to the model renderer (`nmlModelSetLight`) before every model |
| 1 | `EDGE_BUFFER_TARGET` | The values that set 0 is moving toward |
| 2 | `EDGE_BUFFER_ACTOR` | The lights of the characters, copied into every character's XenoActor as its `light` |

`edgeBuffersReset` (`src/ov04/backgroundModel.c`) gives all three white colours and
an ambient level of 0.8 at the start of the minigame. After that, three
functions of `src/ov04/lights.c` change them:

- `lightSetApproachTarget` runs once per frame from the main loop. It moves the
  seven direction vectors and the first three colours of set 0 by a quarter of
  the remaining distance toward set 1. Light changes therefore fade in over a
  few frames.
- `lightSetTargetDirection(index, x, y, z)` normalises a vector and stores it as
  direction `index` of set 1. `boardCameraUpdate` calls it every frame for
  direction 0 with the vector from the focus to the camera (Z negated), so the
  key light of the board always comes from the viewer.
- `lightSetTargetColor(index, r, g, b)` stores a colour in set 1. Nothing calls
  it.

The character lights come from a table. `backgroundLightsLoad(k)` copies
entry `k` of `gBackgroundLightTable` (`src/ov04/transform_pool.c`) into set 2.
Each entry holds three records of six floats that the source calls line
segments with a start and an end point. The function writes the starts into
vectors 0 to 2 and the ends into vectors 7 to 9 of the set. In the light set
layout vectors 0 to 2 are the first three light directions and vectors 7 to 9
(offset `0x70`) the first three light colours. Each "segment" is therefore one
directional light: a direction and its colour.

`backgroundModelSet(model)` calls `backgroundLightsLoad(model - 45)` when the
background changes, so each of the seven backgrounds (models 45 to 51) has its
own lighting for the characters:

| Entry | Light 0: direction, colour | Light 1: direction, colour | Light 2: direction, colour |
| --- | --- | --- | --- |
| 0 | (0, 0.2, 0), white | (0, -0.5, 1), cyan | (1, -0.5, 0), blue (0.25, 0.25, 1) |
| 1 | (1, 1, 1), white | (0, 0, 0), white | (0, -1, 0), grey 0.5 |
| 2 | (0.5, 1, 0.5), white | (0, 0, 0), grey 0.75 | (0, -0.5, 0), grey 0.5 |
| 3 | (0, 0, 0), white | (0, -1, 0), red | (0, -1, 0), red |
| 4 | (1, 5, 1), light blue (0.6, 0.6, 1) | (-1, 5, -1), light green (0.6, 1, 0.6) | (0, 0, 0), grey 0.5 |
| 5 | (0, -1, 0), white | (-1, -0.5, 1), blue (0.2, 0.2, 1) | (1, -0.5, -1), white |
| 6 | (0, 0, 0), white | (1, 0.4, 1), green (0.5, 1, 0.5) | (-1, -0.2, -1), green (0.5, 1, 0.5) |

A zero direction gives a light that adds nothing directional. Entry 3, used
for the background of variant 3, lights the characters red from below.

```mermaid
flowchart LR
    BG["backgroundModelSet(45 + k)"] --> SEG["backgroundLightsLoad(k)"]
    SEG -->|"directions 0..2<br/>colours 0..2"| S2["edgeBuffers[2]<br/>character lights"]
    S2 --> XA["XenoActor.light<br/>of each character"]
    CAM["boardCameraUpdate"] -->|"direction 0"| S1["edgeBuffers[1]<br/>target"]
    S1 -->|"lightSetApproachTarget<br/>1/4 per frame"| S0["edgeBuffers[0]<br/>board lights"]
    S0 --> TP["transformPoolUpdateDraw<br/>every board model"]
```

## The 3D pool

Every model of the board that is not a character is an entry of
`gTransformPool`, 277 `TransformSlot` records of 0xC0 bytes. The debug texts call
the pool スプライト (sprites). Each entry is one model with its own transform:

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| `0x00` | `s16` | `kind` | Model kind, -1 for an unused entry |
| `0x02` | `s16` | `lifetime` | Frames left for a particle, -1 otherwise |
| `0x04` | `s16` | `phase` | Animation time of the model. It starts at a random 0 to 59 and goes up by one per frame, wrapping at `0x8000` |
| `0x06` | `EntryCoord` | `coord` | The board cell of a cell model |
| `0x0C` | `u8[4]` | | Not used. No function of the overlay reads or writes these bytes, all access to the pool goes through the named fields |
| `0x10` | `TransformPosition` | `position` | Position |
| `0x20` | `TransformPosition` | `destination` | Where the editor cursor glides to |
| `0x30` | `TransformPosition` | `rotation` | Rotation in radians |
| `0x40` | `TransformPosition` | `scale` | Scale |
| `0x50` | `Vector4` | `velocity` | Speed per frame |
| `0x60` | `f32` | `opacity` | 1 for opaque |
| `0x64` | `u8[0xC]` | | Not used, like `0x0C` |
| `0x70` | `Matrix4` | `matrix` | The model matrix of the last draw |
| `0xB0` | `int` | `flags` | `0x2` falling, `0x4` spinning, `0x8` shrinking |
| `0xB4` | `u8[0xC]` | | Not used, like `0x0C` |

The entries are split into fixed ranges:

| Entries | Use |
| --- | --- |
| 0 | The editor cursor (model `0x24`) |
| 1 | The selected cell value inside the cursor, half size |
| 2 | The target marker of a gimmick path (model `0x25`) |
| 3 | The axis arrows of the editor: model 44 (`yajirusi.pxy`, an arrow model) at scale 3 in a corner of the board. 座標軸 (coordinate axes) in the debug texts |
| 4 | The camera axes (座標軸：カメラ in the debug texts): the same arrow model at half size on the focus point of the camera. `stageReadyUpdate` shows it while R1 and R2 are held on the stage ready screen and hides it when they are released or play resumes. The title screen hides it too |
| 5 | The background model |
| 6 | Unused. No function gives it a model. `boardClear` and `boardShift` start their clearing loops at entry 6, so it is cleared with the board models |
| 7 to 156 | The models of blocks, slopes and goals, 150 entries for the limit of 150 |
| 157 to 166 | The ten gimmicks |
| 167 to 176 | The half-transparent copies at the ends of the gimmick paths |
| 177 to 180 | The models of the four start cells |
| 181 to 240 | The route models, six per gimmick |
| 241 to 244 | The markers over the four characters |
| 245 to 276 | Particles |

```
entry   0   1   2   3   4   5   6   7 .......... 156 157 .. 166 167 .. 176 177..180 181 ...... 240 241..244 245 ..... 276
       cur sel tgt axs  ?  bg   ?  | cell models  |  gimmicks  | path ends | starts | route models | markers | particles |
```

`transformPoolInit` hides all entries and gives them unit scale, opacity 1 and
a unit matrix. `transformSlotSetup(entry, kind, position, scale)` prepares one
entry for a model. `boardCellTransformSetup(entry, cell, value)` builds a cell
model: it records the cell, puts the model at the cell centre, takes the model
kind and the turn from the cell kind table and picks the stacked block model
where a block has a block above it. `transformPoolFindAt(cell)` returns the
entry of the model at a cell.

### Drawing

`transformPoolUpdateDraw` runs once per frame. It first sets the colour scale
of the model renderer to `fadeColor` of the state block (the fade of the
minigame), then handles every entry in use:

1. Unless the game is paused, the entry moves by its speed. A falling entry
   loses 0.02 of vertical speed per frame and keeps 0.95 of its horizontal
   speed. A spinning entry turns by 0.2 radians per frame around Y. A
   shrinking entry shrinks by 1/8 of its scale per frame and disappears when
   its lifetime runs out.
2. The model matrix is built on the matrix stack: translation, then rotations
   about Z, Y and X, then the scale. It is saved in the entry.
3. Light set 0 is given to the renderer.
4. The distance to the camera decides the fade near the eye. A model closer
   than 1 unit is skipped. A model closer than 3 units is drawn
   transparent with an opacity of `(distance - 1) × 0.5` (times its own
   opacity), with stencil and depth writing on, so blocks between the camera
   and the board fade away. A model with an opacity below 1 is always drawn
   that way. The background in entry 5 is exempt from the near fade.
5. The texture `gLoadedResources[4 + 2 × kind]` is bound, the animation time is
   set from `phase`, and the model `gLoadedResources[3 + 2 × kind]` is drawn
   with `pxySubmitModel` (see the [PXY page](../../libraries/pxy.md)).

```mermaid
flowchart TD
    E["entry in use"] --> P{"paused?"}
    P -->|no| M["move by velocity<br/>falling, spinning, shrinking"]
    P -->|yes| MX
    M --> MX["matrix: trans, rotZ, rotY, rotX, scale"]
    MX --> D{"distance to camera"}
    D -->|"under 1"| SKIP["not drawn"]
    D -->|"1 to 3, or opacity under 1"| T["transparent<br/>stencil, zwrite"]
    D -->|"3 or more"| O["opaque"]
    T --> DR["texture 4 + 2 kind<br/>model 3 + 2 kind<br/>pxySubmitModel"]
    O --> DR
```

### Particles

`transformParticleSpawn(kind, position, vx, vy, vz, scale)` takes the first free
entry from 245 to 276 and fills it with a model that falls and shrinks for 30
frames (`TRANSFORM_PARTICLE_LIFETIME`). When all 32 entries are in use, the
particle is dropped. The engine always uses the marker model of a character
(`39 + slot`) as particle, so every burst is a spray of small copies of the
character's marker:

| Event | Particles | Speed |
| --- | --- | --- |
| Landing after a long fall | 3 | random ±0.25 sideways, 0.25 up, scale 0.3 |
| Appearing | 3 | random ±0.1 sideways, 0.4 up, scale 0.5 |
| Pushed by a gimmick | 3 | along the push direction, 0.25 up, scale 0.5 |
| Removed from the board (`actorTableRemoveEntry`) | 3 from the marker | random ±0.25 sideways, 0.25 up, scale 0.3 |
| Removed by `actorTableRemoveRange` | 6 more | random ±0.25 sideways, 0.25 up, scale 0.3 |

## 2D sprites

The HUD of the minigame, the big titles and the digits are not text messages.
They are 2D sprites cut from the font texture, kept in `gPlacedRecordTable`: 126
`PlacedRecord` entries of 0x80 bytes (２Ｄスプライト in the debug texts). The
functions that set them up (`placedRecordSetup`, `placedRecordSetTarget`,
`placedRecordSetScale`, `placedRecordSetAlpha`, `placedRecordSetColor` and the
fade and clear functions) are in `src/ov04/hud.c` and belong to the
[HaKox page](hakox.md). The engine owns the drawing.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| `0x00` | `s16` | `kind` | The image, an index of `gRecordImages`, -1 for an unused entry |
| `0x04` | `f32` | `currentX`, `currentY` | The screen position of the centre |
| `0x10` | `f32` | `targetX`, `targetY` | Where it moves to |
| `0x18` | `f32` | `speedX`, `speedY` | The divisors of that motion |
| `0x20` | `s16` | `alpha` | Opacity, 0 to 128 |
| `0x24` | `f32` | `targetAlpha`, `alphaSpeed` | Where the opacity moves and how fast |
| `0x2C` | `f32` | `pulseScale`, `targetPulseScale`, `pulseScaleSpeed` | The size and its motion |
| `0x40` | `TransformPosition` | `color` | Colour (R, G, B, A) |
| `0x50` | `TransformPosition` | `targetColor` | Where the colour moves |
| `0x60` | `TransformPosition` | `colorSpeed` | The divisors of that motion |
| `0x70` | `s16` | `fadeFrames` | -1, or the frames left of the final fade |
| `0x72` | `s16` | `lifetime` | -1, or the frames before the final fade starts |
| `0x74` | `int` | `depth` | The Z value of the sprite |

`gRecordImages[79]` gives each image its place in the font texture: U, V,
width, height and the CLUT line. The images include the large title pieces
(for example entry 78, 256 × 187 pixels), a 256 × 10 bar, 45 images of 32 × 32
(the glyph set used for the big counters and titles), twelve images of 14 × 16
(small digits), seven of 26 × 26 and a few odd sizes.

`placedRecordsDraw` is installed as a final packet callback of the renderer,
so it runs after the 3D scene of the frame. It begins with work that has to
come at that point of the frame: the two screen overlays of
`src/main/gs_packet_setup.c` (`gsLetterboxFadeDraw`, black bands that slide in from
the top and bottom edges, and `gsMenuDimFadeDraw`), `xglRenderClearFrame` and
the update of the background grid. Then it binds the
font texture (`gLoadedResources[1]`) and steps and draws every sprite in use:

1. Position, size, colour and opacity move toward their targets, each by its
   own divisor per frame.
2. A positive lifetime counts down. At 0 the final fade starts with 8 frames.
   During the final fade the opacity moves to 0 by 1/4 per frame.
3. The sprite is built as a GS packet in the direct queue: `TEX0` with an 8-bit
   palette texture and the CLUT of the image, `PRIM` (textured sprite),
   `CLAMP` to the image rectangle, and two `UV`/`XYZ2` pairs for the corners.
   The screen position is centred on the image, scaled by the size, and moved
   into the GS coordinate space (X × 16 + `0x7000`, Y × 16 + `0x7200`, less 8).
4. At the end of the final fade the entry is freed.

### Text templates

`stageTextTemplatesInit` builds four text templates from the text table of the
minigame and remembers where their digits go:

| Template | Text entry | Prefix and suffix | Digit fields |
| --- | --- | --- | --- |
| `gBestTimesText` | `0x376` | `gRankTextPrefix`, `gRankTextSuffix` | `h1`, `m1`, `s1` to `h5`, `m5`, `s5` |
| `gBestScoresText` | `0x377` | the same | `num1` to `num5` |
| `gBoardStatusText` | `0x378` | `gBoardTextPrefix`, `gBoardTextSuffix` | `#l`, `#n`, `#bl`, `#g`, `$`, `#m` |
| `gBoardCursorText` | `0x379` | the same | `xx`, `yy`, `zz` |

The prefixes are control strings of the text renderer
(`<s0>$prop1;$xx3,12;$xx7,1;$han1;$zoom16,16;` for the rank texts), described
on the [fonts and text page](../../libraries/fonts-and-text.md). The digit
offsets are found with `textFindString` and stored in
`gBestTimesDigitOffsets`, `gBestScoresDigitOffsets`, `gBoardStatusDigitOffsets`
and `gBoardCursorDigitOffsets`. The editor writes the digits of the status and
cursor lines into these places every frame, as described in
[The board editor](#the-board-editor). All offsets are then moved past the
prefix, so they index the finished template.

`src/ov04/transform_pool.c` also holds three tables of the menus:
`gBackgroundColorPresets[10][3]` (one RGB colour per stage group, used by
`backgroundNetColorPresetSet`), `gStageMenuTexts[10][32]` and
`gTitleInputCharacters[8]`.

## Geometry helpers

`src/ov04/get.c` is a toolbox of small functions for headings, distances,
easing and line tests. All angles are radians and all headings are `atan2(x, z)`, measured in
the XZ plane with 0 facing +Z.

| Function | What it computes | Used by |
| --- | --- | --- |
| `Get_Distance(a, b)` | Distance in the XZ plane, height ignored | walking (`actorTableStepMotion`) |
| `Get_Distance3D(a, b)` | Distance in 3D | the near fade of `transformPoolUpdateDraw` |
| `Get_Angle(a, b)` | Heading from a to b | walking, slopes, the camera |
| `Get_Angle_Difference(a, b, base)` | Heading from a to b minus `base`, wrapped once into [-π, π] | nothing |
| `Get_Decimal_Surplus_for_Radius(angle)` | The angle wrapped into [-π, π) | the camera |
| `Get_Point_By_Rotation(base, out, pitch, yaw, distance)` | The point `distance` along Z from `base` after rotating by pitch then yaw (built on the matrix stack) | the camera orbit |
| `Get_Point_By_AngleLength` | A point at a heading and a length from a start point | nothing |
| `Get_Point_On_Orbit(centre, point, out, arc)` | The point an arc length further round the circle through `point` | nothing |
| `floatApproach(from, to, divisor)` | `from + (to - from) / divisor`, the easing used everywhere | most files |
| `angleApproach(from, to, divisor)` | The same along the shorter way round, wrapped | the character heading, the camera |
| `angleApproachTurn` | The same, also returning the turn direction | nothing |
| `intMaxCapped(a, b, limit)` | The larger of a and b, at most `limit` | board load, HUD, menus |
| `OuterProduct(a, b, out)` | Cross product. The w of the result is never set | nothing |
| `Get_Rnd(min, max)` | A random integer from min to max inclusive, from `xglSRand` | almost every file |
| `Get_RndFloatRange` | A random value from `xglFRand`, returned as an integer | nothing |
| `actorPositionSeededRange(low, high)` | A value between the bounds taken from the fraction of the position sum of character record 0 | nothing |
| `Get_MiddlePoint(a, b, i, n, out)` | Step `i` of `n` from a to b | the timed interpolations of a character |
| `Get_MiddlePoint_Parabora` | The same with a parabolic lift added to y | nothing |
| `Get_ParaboraValue(start, end, i, n, height)` | One value of such an arc | the menus of the [HaKox page](hakox.md) |
| `Get_One_Step` | One step of a given length from a point toward another | nothing |
| `Check_Angle(angle, from, to)` | Whether an angle lies in a sector | nothing |
| `vectorCopyPoint`, `poseMatrixEulerAngles` | Copy a point, read Euler angles from a pose matrix | nothing |
| `actorsOverlapVertically`, `Check_RangeOverlap` | Overlap of two height ranges or two closed ranges | nothing |
| `quadEdgesVisible` | Whether a point sees the middle of every edge of a quad | nothing |
| `CheckPointLine(start, end, p)` | The side of a directed XZ line that p is on (1 left, 2 right, 0 on it) | `Check_CrossingOver` |
| `Check_CrossingOver(a, b, c, d)` | Whether segments ab and cd cross in the XZ plane | the floor height on slopes |
| `CalcVerticalVector`, `CalcLength`, `CalcCrossPoint` | A vector in a triangle's plane perpendicular to an edge, a signed distance to an edge, and a line-plane crossing | nothing outside these three |
| `CheckCrossCircle(start, end, centre, radius)` | Whether a circle touches a segment in the XZ plane | nothing |

More than half of the file has no caller in the minigame. The unused part
reads like a general helper library carried along whole: arcs, orbits, sector
tests, visibility tests and line-plane crossings that no part of HaKox needs.
The projection helper `boardProjectToScreen` sits in `src/ov04/actor.c`. It
projects a world point with the current camera and
returns screen pixels (the GS coordinate divided by 16, less 0x700 or 0x720,
halved), or `0x1000` for a point that is clipped.

## Leftovers of a debug viewer

The overlay still contains the texts and the call sites of a debug display
that is not in the shipped game.

`gActorDebugTextBlock` in `src/ov04/actor.c` is a block of 1792 bytes of
EUC-JP format strings. Nothing reads it. Decoded, it holds six pages of a
viewer, each with a header `= Page %1d[...] = name`:

| Page | Name | Contents |
| --- | --- | --- |
| 1 | キャスト (cast) | One character: 現在地 position, 移動先 destination, 加速度 velocity, 冷凍 freeze, 回転角 rotation, 拡縮率 scale, the step counters of the movement, scale, rotation and transparency interpolations, ゆか floor height, 判定 test |
| 2 | ギミック (gimmick) | One line per gimmick: 座標 cell, 距離 distance, 方向 direction, 角度 angle |
| 3 | スプライト (sprite) | The ranges of the 3D pool: カーソル cursor, ギミックカーソル gimmick cursor, 座標軸 axes, 座標軸：カメラ camera axes, ＢＧ background, チップ：ブロック block chips, チップ：ギミック gimmick chips, チップ：スタート start chips, チップ：ルート route chips, 頭上シンボル overhead symbols, パーティクル particles. Then one entry: 元座 origin cell, 座標 position, 角度 angle, 倍率 scale, 移動 velocity, 透明 transparency |
| 4 | ２Ｄスプライト (2D sprite) | The ranges of the 2D sprites: 見出し heading, タイトルロゴ title logo, ステージ数 stage number, メッセージ message, コメント comment, コンボ表示 combo display (count and increase), 禁止：操作 and 禁止：カメラ (control and camera locked), 残り人数 remaining people, →, 脱出人数 escaped people, ／, ノルマ quota, 時計マーク clock mark and the time digits. Then one sprite: position, scale, α, colour, 消滅 vanish and 寿命 lifetime, each as current → target (speed) |
| 5 | WINDOW | A message window: 座標 position, サイズ size, 尻尾：キャスト and 尻尾：スプライト (the balloon tail pointing at a character or at a sprite) |
| 6 | キャスト（番号） | Cast by number |

The page names are the original words of the developers. The board cells are
*chips* (チップ), the moving blocks are *gimmicks*, the characters are the
*cast*, the 3D pool holds *sprites*, and the counters of the HUD read
"remaining → escaped / quota" with a clock. The order of the sprite ranges on
page 3 follows the order of the pool entries described in
[The 3D pool](#the-3d-pool): 座標軸 is entry 3, the axis arrows of the editor,
and 座標軸：カメラ is entry 4, the same arrows at the focus point of the camera
on the stage ready screen.

The drawing side of the viewer is gone. Seven functions of `src/ov04/actor.c`
are empty but still called:

| Function | Called from | Arguments it receives |
| --- | --- | --- |
| `debugDrawReset` | the main loop, once per frame | none |
| `debugDrawLine` | `actorTableStepMotion`, `actorTableFloorHeight`, `actorTableFindCollision` | two points and a number: the walk line, the slope edge lines, the vertical probe lines |
| `debugDrawPoints` | `actorTableFindCollision` | the twelve probe points |
| `debugDrawMarker` | `actorTableFindCollision` | the probe point that hit, a kind 5 and a size 0.2 |
| `debugDrawFrame16`, `debugDrawFrame64`, `debugDrawFrame96` | nothing | none |

The arguments show what they once drew: the line from a character to its walk
target, the slope edges tested for the floor height, the box probes of the
collision test and a marker at the point of a hit.

Other data with no reader: `gDirectionOppositeTable` (the reverse of each
direction), `gActorStepPairs` (eight words of pairs of +1, 0 and -1, a step
table of some kind), `gActorSpareWord`, and the functions
`actorFindStandingLift` and `actorTableResetBodyMotion`.

## Numbers at a glance

| Quantity | Value | Where it is set |
| --- | --- | --- |
| Board size | 19 × 8 × 19 cells | `BOARD_CELL_GROUPS`, `BOARD_ROWS`, `BOARD_COLUMNS` |
| Editable interior | groups and columns 1 to 17, rows 1 to 7 | `boardEditorUpdate`, `boardShift` |
| Cell values | 25 | `gBoardCellKindTable` |
| Boards in memory | 102 | `BOARD_COUNT` |
| Gimmicks per board | 10, on 4 lanes | `LIFT_COUNT`, `LIFT_LANE_COUNT` |
| Longest gimmick path | 5 cells | `boardEditorUpdate` |
| Gimmick stroke | 7 frames, 6 on stages 60 to 79, plus 5-frame pauses | `boardPlayStart`, `LIFT_TIMER_FRAMES` |
| Characters on the board | 4 | `MOVING_ACTOR_COUNT` |
| Start cells | at most 4 | `PLACED_LIMIT_KIND_C` |
| Goal cells | at most 20 | `PLACED_LIMIT_KIND_D` |
| Blocks, slopes and goals | at most 150 | `PLACED_LIMIT_KIND_AD` |
| Quota and character count | two digits, at most 99 | `BOARD_COUNTER_LIMIT` |
| Walk speed | 0.04, 0.08, 0.105 cells per frame on the three speed levels | `gWalkSpeedByLevel` |
| Gravity | 0.02 per frame, at most 0.5 | `actorTableStepMotion` |
| Character extent | 0.2 sideways, 1.2 in height | `actorTableCreateEntry` |
| Spawn | 240 frames, or 10 when hurried | `ACTOR_SPAWN_FRAMES`, `ACTOR_HURRY_APPEAR_FRAMES` |
| Goal animation | 60 frames | `ACTOR_GOAL_FRAMES` |
| Combo window | 30 frames | `actorTableEnterGoal` |
| 3D pool | 277 entries, 32 of them particles | `TRANSFORM_POOL_COUNT` |
| 2D sprites | 126 | `PLACED_RECORD_COUNT` |
| Stage script | 3072 words, 10 sections | `gBoardScript` |

