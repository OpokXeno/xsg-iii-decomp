# The nj 2D layer: planes, strings, gauges and number readouts

The newer screens of Xenosaga Episode III draw their flat 2D parts through a small library whose two core files are called `njPlane.euc.c` and `njString.euc.c` in the assert strings left in the game. A plane (`NjPlane`) is one rectangle on the screen: it has a position, a size, an RGB tint, a transparency level and a depth, and it is drawn either as a plain filled rectangle or as a picture cut from the font texture. A string (`NjString`) is a piece of markup text with colour, size, button icon and ruby tags. The library converts the markup into the command codes of the game font and draws it line by line, or as a window of a few lines that can scroll through a longer text. Both kinds of object write their primitives straight into the direct queue of the graphics synthesizer (GS), so they are drawn on top of the 3D scene.

On top of these two primitives sit the widgets of the battle screen. The floating damage and heal numbers over the fighters, the EN gauge of the E.S. battles with the costs of the queued commands, the panels of the reserve party members with their HP, EN and break gauges, the banner that names the chosen action, the hit count and total damage readout and the selection panels are all built from planes and strings. The database screens and the sound and voice screens use the same planes and strings for their framed lists, titles and scrolling texts. A third set of small helpers ("plane hosts" and "sub hosts") bundles a plane and a string into one record that a screen can keep and refill every frame.

The prefix "nj" also appears in the names of three data files in the menu folder of the disc: `njBtlText.bin`, `njDBcommon.bin` and `njDataText.bin`. The texts these screens show come from those files and from the message table of the game, and the code of this page draws them.

[← Back to the overview](../README.md)

## Contents

- [Source files](#source-files)
- [The layer at a glance](#the-layer-at-a-glance)
- [Planes](#planes)
  - [The plane record](#the-plane-record)
  - [Mode bits](#mode-bits)
  - [Screen coordinates, depth and transparency](#screen-coordinates-depth-and-transparency)
  - [The glyph cell tables](#the-glyph-cell-tables)
  - [Plane draw calls](#plane-draw-calls)
  - [Digit rows and number records](#digit-rows-and-number-records)
  - [Text records](#text-records)
  - [The range indicator](#the-range-indicator)
  - [The darkened message overlay](#the-darkened-message-overlay)
- [Tint helpers and the axis step](#tint-helpers-and-the-axis-step)
- [Strings](#strings)
  - [The string record](#the-string-record)
  - [Style flags](#style-flags)
  - [The markup language](#the-markup-language)
  - [What the layout produces](#what-the-layout-produces)
  - [The line API](#the-line-api)
  - [The window API](#the-window-api)
  - [Button and attribute icons](#button-and-attribute-icons)
- [Plane hosts and sub hosts](#plane-hosts-and-sub-hosts)
- [Damage and heal numbers](#damage-and-heal-numbers)
- [The E.S. EN gauge and the HUD layer flags](#the-es-en-gauge-and-the-hud-layer-flags)
- [Gauge bars and reserve member panels](#gauge-bars-and-reserve-member-panels)
- [The action banner](#the-action-banner)
- [Select panels](#select-panels)
- [The hit and damage readout](#the-hit-and-damage-readout)
- [Static storage of the HUD scene](#static-storage-of-the-hud-scene)
- [Functions without callers](#functions-without-callers)
- [Related pages](#related-pages)

## Source files

| File | Contents |
| --- | --- |
| `src/main/njPlane.c` | The plane record, its setters and every plane draw call: glyph sprites, plain rectangles, four-corner quads, JPEG quads, digit rows, small text records, the ten-slot range indicator of the field and the darkened message overlay. Also holds the glyph cell tables of the font texture |
| `src/main/njPlaneTint.c` | Two clamped tint setters for a three-float colour vector, an unused writer of GIF register pairs and `axisStepToLimit`, the slide helper of the Segment File screen and the HUD scene |
| `src/main/njPlaneStorage.c` | Static storage of the battle HUD scene: the pending pack flags, the slot levels and the first slices of the HUD registry. See [Static storage of the HUD scene](#static-storage-of-the-hud-scene) |
| `src/main/njString.c` | The string record, its markup parser, the layout into font codes, the line API, the window API with scrolling and the placement of button icons |
| `src/main/planeHost.c` | Setters of the "lined panel" record that the Data mode, Database and Segment File screens draw, the placed-string helpers of the HUD pack planes and three integer wrappers of plane setters |
| `src/main/subHost.c` | A record that holds one plane and one string (the "sub host"), with an init and forwarders to the string. Used by the HUD scene slots |
| `src/main/damageNumbers.c` | The floating damage and heal numbers: 5 groups of 32 slots, position from a joint of the target, projection to the screen, rise, shrink and fade. Also two masked font draw wrappers |
| `src/main/esEnGauge.c` | The EN gauge of the E.S. battle with the queued command costs, the layer flags of the E.S. battle HUD and many one-line forwarders to the other HUD systems |
| `src/main/hudBarsAndBanner.c` | The framed gauge bar, the panels of the reserve party members and the action name banner |
| `src/main/selectPanel.c` | Two framed table panels, the choice panel of the first two E.S. with its pulsing selectors, and the storage of the registry tail, the effect pool and the banner |
| `src/main/digitReadout.c` | The readout of the attack in progress: the total damage row, a count row and a number pair row of the E.S. battle |
| `src/main/mrPackPlaneState.c` | Static plane storage of the mode A and mode B pack lists of the HUD scene |
| `src/main/mrPackWork.c` | Static storage: the list entries and the sheet box of the HUD registry, and the position of the E.S. choice panel |

The battle HUD that arranges these widgets into a screen is described on [Battle HUD](../game/battle-hud.md). The font that draws the glyphs and the text codes is described on [Fonts and text](fonts-and-text.md). The direct queue and the GS registers are described on [Rendering](../architecture/rendering.md).

## The layer at a glance

Every object of this layer is drawn the same way. A caller fills a record (a plane, a string, or a bigger widget record that contains planes and strings), then calls a draw function every frame. The draw function turns the record into GS register writes in the direct queue and submits them at once. Nothing is kept between frames on the GS side, so a widget that must stay on the screen is drawn again in each frame.

The users fall into four groups:

1. The battle HUD. `src/main/hudPanels.c`, `src/main/hudScene.c`, `src/main/hudSequence.c`, `src/main/sceneStateLayout.c` and `src/main/submitWrappers.c` own the HUD scene of the battles and call the widgets of this page: the damage numbers, the EP gauge, the reserve member panels, the action banner, the hit readout and the select panel. The battle code of the `OV02` overlay (`src/ov02/actionSession.c`, `src/ov02/battle_action_state.c`, `src/ov02/battle_menu.c` and `src/ov02/robo_menu.c`) feeds them with values through small forwarders. This scene is described on [Battle HUD](../game/battle-hud.md).
2. The Data mode of the title screen and the Database viewers. `src/main/dataMode.c`, `src/main/modelViewer.c`, `src/main/dbEntryViewer.c` and `src/main/dbEntryList.c` use plane hosts for their framed lists and the window API of the strings for their scrolling texts. `src/main/dataMode.c` also draws a full JPEG picture through a plane. These screens are described on [The Data mode and the Database viewers](../game/database-viewer.md).
3. The Database and Segment File screens of the main menu and the battle message window. `src/main/segmentFile.c`, `src/main/databaseScreen.c`, `src/main/battleHudWidgets.c`, `src/main/listFrame.c` and `src/main/categoryList.c` use the same plane hosts and windowed strings, the large pictures of the second and third glyph groups and the small text records. They are described on [The Database and the Segment File](../game/database-and-segment-file.md).
4. Two overlays drawn at the end of the frame. The field scene installs the ten-slot range indicator, and the pause of the movie player and of the event viewer installs the darkened message overlay. Both hang in the table of final packet callbacks of the renderer, `gRenderStateBlock.finalPacketCallbacks`. That table holds functions that the renderer calls after the 3D scene of the frame has been queued, which puts the overlays on top of everything else. The table belongs to [Rendering](../architecture/rendering.md).

Below the planes and strings sits the game font, `xgl_font` and its queue helpers (`src/main/fontQueue.c`, `src/main/portraitCell.c`, `src/main/fontSprite.c`). A plane borrows three things from the font: the font texture with its palettes for its pictures, the global alpha scale for its transparency, and the font rectangle helpers for its framed boxes. A string is converted entirely into font text codes and drawn by `xglFontPrint`. The codes are listed on [Fonts and text](fonts-and-text.md).

The flowchart shows who draws through whom. Arrows point from the caller to the code it calls.

```mermaid
flowchart TD
    OV2["OV02 battle code<br/>mons_session, battle_menu,<br/>robo_menu, battle_action_state"] --> FWD["forwarders<br/>submitWrappers.c, esEnGauge.c"]
    HUD["Battle HUD scene<br/>sceneSlots, sceneSystem,<br/>mainSequence, sceneStateLayout"] --> W
    FWD --> W
    subgraph W["Widgets"]
        PS["damageNumbers.c<br/>damage numbers"]
        PR["esEnGauge.c<br/>E.S. EN gauge"]
        DO["hudBarsAndBanner.c<br/>gauge bars, reserve panels,<br/>action banner"]
        DR["digitReadout.c<br/>hits and total"]
        SP["selectPanel.c<br/>select panels"]
        HO["planeHost.c, subHost.c<br/>plane and string bundles"]
    end
    DB["Database screens<br/>dataMode, modelViewer,<br/>dbEntryViewer, dbEntryList"] --> HO
    SE["Segment File screens<br/>segmentFile, battleHudWidgets,<br/>listFrame, categoryList"] --> HO
    FIELD["gameScene.c, pause of<br/>game_movie and EventViewer"] --> CB["final packet callbacks<br/>slots 10 and 19"]
    W --> NP["njPlane.c<br/>planes"]
    W --> NS["njString.c<br/>strings"]
    HO --> NP
    HO --> NS
    DB --> NS
    SE --> NP
    CB --> NP
    NP --> FONT["font queue<br/>fontQueue.c, alpha scale, palettes"]
    NP --> DQ["direct queue<br/>16-byte A+D records"]
    NS --> FONT
    FONT --> DQ
    DQ --> GS["GS"]
```

## Planes

A plane is the smallest drawable thing of the layer: one axis-aligned rectangle of the 512 by 448 screen, or, for one draw call, a quad with four free corners. The same record is used for a filled box, a framed box, a picture cut out of the font texture, a digit of a number or a letter of a small label. The draw call that is chosen decides how the fields are read.

### The plane record

`NjPlane` is declared twice. `include/main/njPlane.h` gives the 0x38 bytes that the setters touch and leaves the rest as `unk_38`. `src/main/njPlane.c` declares the full 0x80-byte record with the four corner points at +0x40. Every function that keeps a plane on the stack reserves 0xC0 bytes for it (the `NjPlaneBuffer` type of `njPlane.c`), because `njPlaneInit` also writes a 4 by 4 unit matrix into the 0x40 bytes that follow the record. No draw call reads that second matrix.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `float` | `offset_x` | Left edge in screen pixels |
| +0x04 | `float` | `offset_y` | Top edge in screen pixels |
| +0x08 | `float[3]` | `tint` | Red, green and blue, 0 to 255. 128 shows a picture in its own colours |
| +0x14 | `float` | `level` | Opacity, 0 to 127 |
| +0x18 | `float` | `width` | Width in pixels. Every draw call adds it to `offset_x` to find the right edge |
| +0x1C | `float` | `height` | Height in pixels |
| +0x20 | `int` | `depth` | Depth value written into the GS Z buffer. Default 0xFFFF00 |
| +0x24 | `int` | `modeBits` (`mode` in the header) | Mode bits, see below |
| +0x28 | `int[4]` | `bounds` | Trim rectangle inside a glyph cell: x, y, width, height |
| +0x38 | `u8[8]` | `unk_38` | Never read or written by this layer |
| +0x40 | 4 × `float[4]` | `matrix` | Four corner points for the quad draw calls. Only x and y of each row are used |

Every draw call puts `depth` into bits 32 and up of the GS vertex register, which is the Z value of the vertex, and `njPlaneDrawDefault` hands it to the font as its "colour index", which the font also uses as Z.

`njPlaneInit(plane)` gives a plane its defaults: offset (0, 0), depth 0xFFFF00, size (0, 0), tint 128, 128, 128, level 128 (which the setter stores as 127) and mode 0. A plane with size 0 draws nothing visible, so every caller sets at least a size or uses mode bit 0x2.

The setters all start with the same check. When the plane pointer is null they stop the game with an assert that names the file `"njPlane.euc.c"`, a line number and a Japanese message of the form `">> SetPos 板ポリデータがありません"`, "no plate polygon data". The word in front names the operation, and these words are probably the original method names:

| Function | Assert word | Line | What it stores |
| --- | --- | --- | --- |
| `njPlaneInit` | `Init` | 0x22D | All defaults |
| `njPlaneSetOffset(plane, x, y)` | `SetPos` | 0x242 | `offset_x`, `offset_y` |
| `njPlaneSetColor(plane, depth)` | `SetPos` | 0x252 | `color`, the depth |
| `njPlaneSetSize(plane, w, h)` | `SetSize` | 0x261 | `origin_x`, `origin_y` |
| `njPlaneSetMatrix(plane, corners)` | `SetVec` | 625 | The four corner rows at +0x40 |
| `njPlaneSetTint(plane, r, g, b)` | `SetColor` | 0x282 | `tint`, each channel clamped to 0..255 |
| `njPlaneSetTintWord(plane, rgba)` | `SetColor` | 656 | `tint` from a packed word (red in the low byte). The alpha byte is limited to 128 and passed to the RGBA tint setter |
| `njPlaneSetLevel(plane, level)` | `SetAlpha` | 0x2A5 | `level`, clamped to 0..127 |
| `njPlaneSetMode(plane, bits)` | `SetFlag` | 0x2B8 | `modeBits` |
| `njPlaneSetBounds(plane, x, y, w, h)` | `SetTexTrim` | 0x2C7 | `bounds` |

The draw calls have their own assert words: `Disp_2D_Tex` for the glyph sprite (line 735), `Disp_3D` for the two quad calls (826 and 867), `Disp_Frame` for the framed box and the two-colour rectangle (964 and 1045) and `Disp_JPG` for the JPEG quad (0x485). `njPlaneSetColor` reuses the `SetPos` message, and it has no callers in the game.

### Mode bits

The mode is a small set of bits. Only the glyph and quad calls read bits 0x2 to 0x10. Bit 0x20 is read by every call that sets a blend.

| Bit | Name in `njPlane.c` | Effect |
| --- | --- | --- |
| 0x02 | `NJ_PLANE_MODE_CELL_SIZE` | Before drawing a glyph, copy the width and height of the glyph cell into `origin_x` and `origin_y`. The picture is then drawn at its natural size |
| 0x04 | `NJ_PLANE_MODE_FLIP_X` | Swap the left and right texture coordinates, which mirrors the picture |
| 0x08 | `NJ_PLANE_MODE_FLIP_Y` | Swap the top and bottom texture coordinates |
| 0x10 | `NJ_PLANE_MODE_BOUNDS` | Cut the picture to `bounds`: the texture rectangle becomes (cell x + bounds x, cell y + bounds y) with the size of the bounds. This is how a gauge picture is shown partly filled |
| 0x20 | `NJ_PLANE_MODE_ALT_BLEND` | Additive blend instead of the normal one |

Callers combine them freely. The banner of the actions uses mode 4 for the right half of its frame (the left half mirrored) and modes 32 and 36 for its glowing parts. The EN gauge of the E.S. battle uses mode 2 for its row markers and mode 34 (cell size plus additive) for the gauge picture.

### Screen coordinates, depth and transparency

All plane coordinates are screen pixels from the top left corner of a 512 by 448 picture. The GS works in a larger coordinate space with 4 bits of fraction, and the game puts the visible screen at x 1792 and y 1824 in that space. A plane edge is therefore written as `(offset + 1792) × 16` and `(offset + 1824) × 16` (the constants `NJ_GS_ORIGIN_X` and `NJ_GS_ORIGIN_Y`). Every primitive also sets the scissor to 0..511 by 0..447, so nothing leaks outside the screen.

The font helpers take a different rectangle type, the `FontRect`, whose edges are already in GS units. The plane code converts with `x × 16 + 0x6FF8` and `y × 16 + 0x71F8`. Those two constants are `16 × (1792 − 0.5)` and `16 × (1824 − 0.5)`, so a framed box sits half a pixel up and left of a sprite with the same numbers.

The depth goes into the Z of every vertex. The planes set the GS depth test to "always pass" with Z writing on, so the depth does not hide one plane behind another. Order on the screen is the order of the draw calls. The widgets still choose their depths with care: the default 0xFFFF00, 0xFFFF01 for the boxes of the damage numbers and the range indicator, 0xFFFFFF for the pause overlay and 0x00FFFFF0 for the strings.

The opacity is the plane `level`, 0 to 127. Before it reaches the GS it passes through `xglFontScaleAlpha` (`src/main/fontQueue.c`), which multiplies it by the global font alpha scale and divides by 128, with a ceiling of 255. With the default scale of 0x80 the level goes through unchanged. A screen that fades out as a whole lowers that one scale and every plane and every line of text fades with it.

Two blend equations are used, chosen by mode bit 0x20. In both, the fixed alpha is 0x80.

| Mode bit 0x20 | GS ALPHA value | Result colour |
| --- | --- | --- |
| clear | 0x44 | (source − destination) × source alpha / 128 + destination, the ordinary see-through blend |
| set | 0x48 | source × source alpha / 128 + destination, an additive glow |

The pause overlay uses a third equation, destination × 0x40 / 128, which halves the brightness of everything already on the screen.

### The glyph cell tables

The pictures of the planes come from the font texture. Their positions are kept in three tables of 20-byte cells (`NjFontCell`): x, y, width and height of the picture in texels, and the offset of its palette. `gNjFontCellGroups` (0x004039F8) holds the addresses of the three tables, and the third argument of `njPlaneDrawGlyph` selects one.

| Group | Table | Address | Size | Cells |
| --- | --- | --- | --- | --- |
| 0 | `gNjPlaneSpriteRecordTable` | 0x00402C38 | 700 words | 140 cells of all sizes: digits, letters, frames, brackets, markers |
| 1 | `gNjPlaneLargeRectTable` | 0x00403728 | 90 words | 18 cells of 124 by 140 |
| 2 | `gNjPlaneSmallRectTable` | 0x00403890 | 90 words | 18 cells of 75 by 65 |

The cells of group 0 that the code uses by number:

| Cells | Picture |
| --- | --- |
| 18 | An 87 by 17 frame |
| 40, 41 | Left and right brackets, 9 by 8 |
| 43 to 52 | Digits 0 to 9 in 24 by 24 cells |
| 53 to 62 | Digits 0 to 9 in 18 by 18 cells |
| 63 to 88 | Capital letters A to Z |
| 89 to 114 | Small letters a to z |
| 115, 116, 117 | The colon, the full stop and the exclamation mark, 18 by 18 |
| 120 | The dash, 16 by 15 |
| 131, 119 | A marker light (18 by 17) and its smaller dark backing (16 by 15), used by the range indicator |
| 123, 126 | The row marker and the "next row" marker of the E.S. EN gauge |
| 0x84 to 0x86 | Pieces of the action banner frame |
| 0x87, 0x88 | A two-part 12 by 12 marker drawn by `njPlaneSpawnPair` |
| 0x8A | The separator between two numbers of the hit readout |

The text record code reaches the four punctuation cells in an unusual way. It looks the character up and then uses the character codes of the letters 's', 't', 'u' and 'x' as cell numbers (115, 116, 117 and 120), so these cells sit right after the small letters.

The groups 1 and 2 hold 18 large pictures each, laid out in a grid on the texture. In both tables the last three entries repeat entry 14, so each group has 15 different pictures. Only the Segment File screen (`src/main/segmentFile.c`) draws them, with `njPlaneDrawGlyph(plane, cursorRow − 1, 2)` for a 75 by 65 picture of the row under the cursor and `njPlaneDrawGlyph(plane, cursorDoor, 1)` for a 124 by 140 picture of the chosen record. The screen is described on [Database and Segment File](../game/database-and-segment-file.md), and the 15 different pictures of each group are its 15 Segment Address doors: group 2 holds the small door icons of the list (texture key 0x09010007) and group 1 the large door pictures (texture key 0x09010006).

### Plane draw calls

`src/main/njPlane.c` has eleven ways to put a plane on the screen. They differ in the primitive they send to the GS and in the fields they read. All of them flush the font queue state they change, and all of them write their records at the end of the direct queue (`xglDirectQueueBuffer`, counted by `xglDirectQueueCount`) after `nmlPacketGsInit` and submit them with `xglDirectQueueSubmitRef`.

| Function | GS primitive | Reads | Used by |
| --- | --- | --- | --- |
| `njPlaneDrawGlyph(plane, cell, group)` | Textured sprite (PRIM 0x156) | Offset, size, tint, level, depth, mode, bounds, a glyph cell | Nearly every widget |
| `njPlaneSubmitGsRecords(plane)` | Untextured sprite (PRIM 0x146) | Offset, size, tint, level, depth, mode bit 0x20 | Dark plates and solid bars of the HUD, the database and the sound screens |
| `njPlaneQueueTexturedRect(plane)` | Triangle strip (PRIM 0x144) | Offset, size, tint, level, depth | Bars of the HUD scene in `src/main/hudPanels.c` |
| `njPlaneDrawFontCellQuad(plane, cell, group)` | Textured, shaded triangle strip (PRIM 0x15C) | The four corner points, tint, level, a glyph cell | The ring of the voice bank in `src/main/battleHudWidgets.c` |
| `njPlaneQueueMatrixRows(plane)` | Shaded triangle strip without texture (PRIM 0x4C) | The four corner points, tint, level | No caller |
| `njPlaneDrawJpgQuad(plane, width, height)` | Textured sprite (PRIM 0x156) on a 24-bit texture | Offset, size, tint, level, depth | The picture of `src/main/dataMode.c` |
| `njPlaneDrawBoxBlend(plane, inset, colour, blend)` | Font framed box | Offset, size, tint, level | Panel backgrounds of the database, sound and select screens |
| `njPlaneDrawDefault(plane, level)` | Font framed rectangle, colour 0xA8B234 | Offset, size, tint, level, depth | The pack planes of the HUD (through `subHostDrawFrame`) and `src/main/categoryList.c` |
| `njPlaneDrawRectTwoColors(plane)` | Two font gradient rectangles | Offset, size, tint, level | The row bar of the select panel |
| `njPlaneDrawNumberCentred`, `njPlaneDrawNumberFrom`, `njPlaneDrawDigitsReversed`, `njPlaneDrawDigitsLeft` | Glyph sprites, one per digit | Offset, tint, level | Damage numbers, readouts, slot menus |
| `njPlaneDrawTextRecord` and its two aligned forms | Glyph sprites, one per letter | A separate text record | Labels of the HUD and the sound screens |

The glyph sprite is the main primitive, and its packet shows how all the others are built. `njPlaneDrawGlyph` takes the cell from the chosen group, applies the mode bits to the texture rectangle and then writes these records:

1. The texture. For group 0 the font texture is already in place and only the palette changes: a TEX2 record points the palette at `(gFontClutBase[0] << 5) + cell.clutOffset`. For groups 1 and 2 a full TEX0 record sets the texture and the palette.
2. SCISSOR 0..511 by 0..447.
3. TEST with the alpha test always passing and the depth test on with "always".
4. COLCLAMP 1, so colours above 255 are clamped instead of wrapping.
5. ALPHA 0x44 or 0x48, as chosen by mode bit 0x20.
6. PRIM 0x156: a sprite with texture, blending and texel coordinates.
7. CLAMP 5, which clamps the texture coordinates at the edges of the cell.
8. RGBAQ from the tint and the scaled level.
9. The top-left texel coordinate and the top-left corner `(offset + origin of the GS) × 16` with the depth in Z.
10. The bottom-right texel coordinate and the bottom-right corner `offset + size`, which closes the sprite.

The cell gives the texel rectangle and the plane gives the screen rectangle, so the picture is stretched to the plane size. Mode bit 0x2 makes the two sizes equal. With bit 0x10 the texel rectangle comes from the bounds, which shows only part of the picture. The flip bits swap the texel coordinates, which mirrors the picture inside the same screen rectangle.

The steps of a glyph draw, as a flowchart:

```mermaid
flowchart TD
    A["njPlaneDrawGlyph(plane, cell, group)"] --> B{"plane is null?"}
    B -- yes --> X["assert Disp_2D_Tex, line 735"]
    B -- no --> C{"mode bit 0x10?"}
    C -- yes --> D["texels = cell x, y + bounds"]
    C -- no --> E["texels = whole cell"]
    D --> F{"bits 0x4, 0x8"}
    E --> F
    F --> G["swap left/right and top/bottom texels"]
    G --> H{"mode bit 0x2?"}
    H -- yes --> I["size = cell width and height"]
    H -- no --> J
    I --> J{"group 0?"}
    J -- yes --> K["TEX2: palette of the cell"]
    J -- no --> L["TEX0: texture and palette"]
    K --> M["SCISSOR, TEST, COLCLAMP,<br/>ALPHA 0x44 or 0x48, PRIM 0x156, CLAMP"]
    L --> M
    M --> N["RGBAQ = tint, scaled level"]
    N --> O["UV + XYZ top-left (Z = depth)"]
    O --> P["UV + XYZ bottom-right"]
    P --> Q["xglDirectQueueSubmitRef"]
```

The other primitives in more detail:

- `njPlaneSubmitGsRecords` writes ALPHA, SCISSOR, CLAMP, TEST (depth on, "always"), PRIM 0x146 and RGBAQ, then two corners. It draws a solid rectangle in the tint colour. A level of 128 and a tint of 0, 0, 0 make the dark plates behind the readouts.
- `njPlaneQueueTexturedRect` writes a triangle strip of five vertices across the rectangle. Its middle column is placed at `offset_x + origin_y`, the height, not at half the width. For a bar that is wider than tall this gives an end cap as wide as the bar is tall. It resets the blend to 0x44 at the end.
- `njPlaneDrawFontCellQuad` maps a glyph cell onto the four free corners set by `njPlaneSetMatrix`. The voice bank of `src/main/battleHudWidgets.c` sets eight such quads around a ring and draws cell 0x26 into each.
- `njPlaneDrawJpgQuad` draws a sprite from a 24-bit texture at a fixed texture address. Its second and third arguments are named `cellCount` and `cellIndex` in the source, but the code uses them as the width and the height of the picture in texels: they become the bottom-right texel coordinate, and the width also sets the buffer width of the texture. `src/main/dataMode.c` passes two entries of its position table.
- `njPlaneDrawBoxBlend` converts the plane into a `FontRect`, sets the font colour state from the tint and level, and calls `xglFontDrawBoxBlend` with an inset and a frame colour. The inset packs the horizontal inset in its high bits and the vertical inset in its low nibble. The callers use 0x11 and 0x22 with the colour 0x73312A29 (dark blue grey with alpha 0x73) or 34 with 0x73201C1B and 0x734F4240.
- `njPlaneDrawDefault` draws the plane as a framed rectangle through `xglFontDrawDefault` (colour 0xA8B234) and puts the font colour index and alpha scale back as it found them.
- `njPlaneDrawRectTwoColors` splits the plane into a left and a right half. Each half is a gradient rectangle that runs between the tint with no alpha and the tint at the plane level, the second half mirrored, so the bar is symmetric around its centre.

### Digit rows and number records

Four functions draw numbers with the digit cells of group 0. They draw one glyph sprite per digit, build a fresh plane for each digit and copy the tint and the scaled level of the caller's plane.

| Function | Digit cells | Step | Placement | Zero |
| --- | --- | --- | --- | --- |
| `njPlaneDrawDigitsReversed(plane, n, count, mode)` | 43 + d (mode 0) or 53 + d (mode 1) | 16 or 18 px | Units at `offset_x`, higher digits further right | Drawn as one 0 |
| `njPlaneDrawDigitsLeft(plane, n, count, mode)` | 43 + d or 53 + d | 16 or 18 px | Right-aligned: units at `offset_x − 24` (or − 18), higher digits further left | Drawn as one 0 |
| `njPlaneDrawNumberCentred(plane, n, scale)` | 43 + d, stretched to scale × scale | scale × 2 / 3 | Centred on `offset_x` | Drawn as one 0 |
| `njPlaneDrawNumberFrom(plane, n, scale)` | 43 + d, stretched to scale × scale | scale × 2 / 3 | Starts about a third of a digit left of `offset_x` and grows to the right | Nothing is drawn |

The two "digits" functions draw at most `count` digits and stop as soon as the remaining value is zero, so they never draw leading zeros. Both use mode bit 0x2 so the digit keeps its cell size. `njPlaneDrawDigitsReversed` puts the units digit first and the tens to its right, which would print a number of two or more digits backwards. Its only callers, in `src/main/boostGauge.c`, draw one digit. `njPlaneDrawDigitsLeft` is the correct right-aligned form. `src/main/sceneEntryLayout.c` uses it for a two-digit value.

The "number" functions draw the large 24 by 24 digits at any size. The digits overlap by a third because the step is two thirds of the size, which gives the tight look of the damage numbers. The number of `njPlaneDrawNumberFrom` starts at the plane offset and ends to the right of it. The hit readout uses it for numbers that follow a label.

### Text records

Small Latin labels such as the words beside the HUD numbers are drawn letter by letter with the letter cells, not with the font. A text record (`NjTextRecord`, defined in `src/main/njPlane.c`) holds everything a label needs:

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `int` | `x` | Pen x |
| +0x04 | `int` | `y` | Pen y |
| +0x08 | `int` | `planeMode` | Mode bits for each letter plane |
| +0x0C | `int` | `fontSize` | Size of each letter in pixels (the letter is drawn fontSize by fontSize) |
| +0x10 | `const char *` | `text` | ASCII text |
| +0x14 | `float[3]` | `tint` | Colour |
| +0x20 | `float` | `level` | Opacity |

`njPlaneDrawTextChar` draws one character. Capital letters use cells 63 to 88, small letters 89 to 114, and the colon, full stop, exclamation mark and dash use cells 115, 116, 117 and 120. Other characters have no cell, so the labels are written only with letters, those four marks and spaces. Small letters and the marks are drawn 2 pixels lower than capitals, and cell 75 (the capital M) 1 pixel lower, which lines the letters up on a common base line.

`njPlaneDrawTextRecord` flushes the font buffer and walks the text with a hand-made proportional spacing. The base advance is `fontSize × 14 / 18`. A space moves half of that and draws nothing. The other letters change it:

| Letter | Advance | Note |
| --- | --- | --- |
| `S` | base | The pen moves 1 pixel left before the letter |
| `i` | base − 6 | |
| `f`, `j`, `l` | base − 4 | |
| `t` | base − 2 | |
| `m` | base + 2 | |
| others | base | |

`njPlaneDrawTextRecordCentred` and `njPlaneDrawTextRecordRight` measure the text first with the same table and move the pen left by half or all of the width. The measure of the right-aligned form counts `i` as base − 4 instead of base − 6, so a right-aligned word with an `i` ends 2 pixels short of the anchor per `i`. The labels of `hudLabelDraw` in `src/main/battleHudWidgets.c` use the centred form, the label table lookups of `src/main/hudBanner.c` use the right-aligned form and the hit readout uses the plain form.

### The range indicator

The field screen shows a row of ten small lights in the bottom right corner while a certain mode is on. `src/main/gameScene.c` decides every frame in `gameMainPlayStep` whether the row is shown: bit 0x20 of the loop flags must be set, and the player model (the model found with key 0) must have flag 0x400000. While both hold, it calls `njPlaneSetRange(itemCountGet(0, 0x38), gGameLoopRuntime.unk_170 == 0)` and `njPlaneSetHook(1)`. Otherwise it calls `njPlaneSetHook(0)`, and so do the reset paths of the game loop.

`njPlaneSetHook` puts `njPlaneDrawRangeIndicator` into slot 10 of the final packet callbacks, or clears that slot. `njPlaneSetRange` stores the count in `gNjPlaneRequestedRange` (0x005514CC) and the second argument in `gNjPlaneRangeExtent`. The count is the number held of item 0x38 of inventory 0. `src/main/playerSpawner.c` spends one of that item each time the player model aims at a point and spawns a flat slot of kind 10 there. Item 0x38 (56) is the Trap of the item table in the battle data, with the help text "Immobilize the enemy in the area for a moment." and a price of 200.

`njPlaneDrawRangeIndicator` reads its layout from `njRangeIndicatorLayout` (0x00403A08), twelve words `{399, 397, 32, 1, 2, 17, 0, 17, 80, 20, 81, 21}`. It draws, in this order:

1. A black plate at (300, 412), 212 by 5, and a grey line (165, 165, 165) at (302, 414), 208 by 1.
2. A gradient box from x 300 to 514 and y 414 to 448, from transparent to a dark alpha of 0x40, at depth 0xFFFF01.
3. Message 27 of the message table (`messageTextGet(27)`) as a text record of size 16, right-aligned at x 480 and y 398.
4. Ten markers from right to left, 20 pixels apart, starting at x 480 and y 418. Each marker is cell 131 with a dark backing of cell 119 two pixels right and one pixel up, tinted red (128, 0, 0).

A marker whose index is below the count is lit in blue (96, 64, 255) at level 128. The others are grey at level 32. The second argument changes the look: when `unk_170` of the game loop is non-zero the lit markers are dimmer (level 80) and the red backings become visible. `unk_170` is the number of traps on the map (`gTrapCount` at the same address): `trapCreate` in `src/main/trap.c` adds one and the last stage of a trap removes one, and `playerTrapAimUpdate` in `src/main/playerController.c` refuses to aim another trap while it is not zero ([Field](../game/field.md)).

`njPlaneDrawRangeGauge` is an older or alternative form of the same display with planes at y 402 to 407 and a spacing taken from the width of cell 131 (word 657 of the sprite table). `njPlaneSetClampedRange` also limits the count to a maximum. Neither has a caller.

```mermaid
sequenceDiagram
    participant GS as gameScene.c gameMainPlayStep
    participant NP as njPlane.c
    participant RB as gRenderStateBlock
    participant R as renderer, end of frame
    GS->>GS: loop flag 0x20 and player flag 0x400000?
    alt shown
        GS->>NP: njPlaneSetRange(count of item 0x38, unk_170 == 0)
        GS->>NP: njPlaneSetHook(1)
        NP->>RB: finalPacketCallbacks[10] = njPlaneDrawRangeIndicator
    else hidden
        GS->>NP: njPlaneSetHook(0)
        NP->>RB: finalPacketCallbacks[10] = 0
    end
    R->>NP: njPlaneDrawRangeIndicator()
    NP->>NP: plates, gradient box, message 27, ten markers
```

### The darkened message overlay

Two more functions of `src/main/njPlane.c` are made for the final packet callbacks. `njPlaneDrawMessage343` and `njPlaneDrawMessageZTest` both draw one full-screen rectangle from (0, 0) to (512, 448) with the blend `ALPHA(1, 2, 2, 2, 0x40)`, destination × 0x40 / 128, which halves the brightness of the whole picture. Then they draw one line of text centred at (256, 224) through a string record set up on the stack with style flags 0x10C, tint 0x80808080 and depth 0x00FFFFFF. The first shows message 343 of the message table and the second shows message 344 and adds a TEST record that turns the depth test on with "always".

`xglFontSelectFinalCallback(mode)` in `src/main/databaseNatives.c` installs one of them in slot 19 of the final packet callbacks: the depth-test form for mode 1, the other one for any other mode. The pause of the movie player and the pause of the event viewer call it with mode 1 when Start is pressed, so message 344 is the text of the pause screen in those two places. The text itself lives in the message data, not in the code. The movie player and the event viewer are described on [Cutscenes](../scripting/cutscenes.md).

### Small plane helpers

`njPlaneSpawnPair(x, y, layer)` draws cells 0x87 and 0x88 at (x, y), both 12 by 12. When `layer` is below 0x10 the first one is drawn 4 pixels higher. `src/main/battleHudWidgets.c` uses it to draw a marker beside a row of its voice list, with the row priority as `layer`.

## Tint helpers and the axis step

`src/main/njPlaneTint.c` holds three small helpers that the plane code and two screens use.

- `njPlaneTintVectorSet(tint, r, g, b)` stores three channels in a float vector, each clamped to 0..255. It is the body of `njPlaneSetTint`.
- `njPlaneTintVectorSetRgba(tint, r, g, b, a)` does the same and stores a fourth channel clamped to 0..128. `njPlaneSetTintWord` calls it. The fourth float lands on `level` (+0x14), so a packed RGBA tint also sets the opacity.
- `axisStepToLimit(axis)` advances a small axis record (position at +0x00, velocity at +0x10, limit at +0x20) by its velocity. When the position passes within 0.001 of the limit in the direction of travel, it snaps to the limit, the velocity becomes 0 and the function returns 1. An axis with no velocity counts as arrived at once. The Segment File screen of `src/main/segmentFile.c` slides its three plane objects in and out with it, and `src/main/hudPanels.c` fades in the HUD groups 4 to 15 with it.
- `gifPairsWriteStaged(out, a, b, c)` copies three 64-bit register values into the value words of three 16-byte queue records. Nothing calls it.

## Strings

A string (`NjString`) is the text object of the layer. Its assert strings call the module `"string"` and the file `"njString.euc.c"`, and the two draw entry points report `">> StrPrint 文字データがありません"` (line 1409) and `">> StrPrintNum 文字データがありません"` (line 1510), "no character data", when they get a null record. `StrPrint` and `StrPrintNum` are probably the original names of `njStringDrawLine` and `njStringDrawNumber`.

A string never draws glyphs itself. It translates its markup text into the byte codes and dollar commands of the game font and passes the result to `xglFontPrint`, so everything the font can do (proportional spacing, zoom, colour, ruby, button images) is available to it. The font and its codes are described on [Fonts and text](fonts-and-text.md).

The file has two separate interfaces that share the record:

- The line API draws a short text of one or more lines at a point, every line laid out again in every frame. Its text pointer is the field `layoutLimit` (set by `njStringSetLineText`) and its line step is `word20`. The HUD widgets, the plane hosts, the overlay messages and most labels of the database and sound screens use it.
- The window API lays out a long text once, then draws a window of a few lines that can scroll through it. Its text pointer is the field `text` (set by `njStringSetText`). It is used by `src/main/dbEntryList.c`, `src/main/modelViewer.c`, `src/main/dbEntryViewer.c` and `src/main/segmentFile.c`.

### The string record

`include/main/njString.h` declares the record. Its size is 0x108 bytes, and every user embeds it in a bigger record or keeps a 0x100-byte or larger buffer for it on the stack.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `float` | `x` | Pen x in screen pixels |
| +0x04 | `float` | `y` | Pen y |
| +0x08 | `float` | `red` | Text colour, 0 to 255 |
| +0x0C | `float` | `green` | |
| +0x10 | `float` | `blue` | |
| +0x14 | `float` | `alpha` | Opacity, 0 to 127 |
| +0x18 | `int` | `styleFlags` | Style bits, see below |
| +0x1C | `unsigned char *` | `text` | In the window API the markup text. In the line API the depth of the text (default 0x00FFFFF0), see below |
| +0x20 | `int` | `word20` | Line API: pixels between two lines, default 24 |
| +0x24 | `int` | `layoutCount` | Width in pixels of the widest line of the last line layout |
| +0x28 | `int` | `layoutLimit` | Line API: the markup text |
| +0x2C | `unsigned char *` | `nextText` | Line API: the text after the line just laid out |
| +0x30 | `float` | `originX` | Pen x of the last draw, after alignment |
| +0x34 | `float` | `originY` | Pen y of the last draw |
| +0x38 | `NjStringIcon[16]` | `icons` | Button icons found by the layout: x, button code, line (12 bytes each) |
| +0xF8 | `signed char` | `iconCount` | Number of icons, at most 16 |
| +0xF9 | `u8` | `zoomX` | Default zoom, 16 is 1.0 |
| +0xFA | `u8` | `zoomY` | |
| +0xFB | `u8` | `lineCount` | Line API: lines in the text |
| +0xFC | `int` | `wordFC` | Set by `njStringSetWordFC` and cleared by `njStringResetWindow`, never read by `njString.c` |
| +0x100 | `short` | `visibleLineSpan` | Window API: lines in the window |
| +0x102 | `short` | `currentLine` | Window API: line counter of the layout, then the number of line breaks in the text |
| +0x104 | `short` | `firstVisibleLine` | Window API: first line shown |
| +0x106 | `short` | `layoutFirstVisibleLine` | Window API: the first line the current layout was made for. 255 means no layout yet |

Several names in this record describe something else than what the field holds. `layoutLimit` is the text pointer of the line API, and `njStringSetLineText`, which sets it, is the "set text" call of that API. `text` is a text pointer only in the window API. The line API stores a number there, the default 0x00FFFFF0 from `njStringReset`, and `njStringDrawLine` passes it to `xglFontPrint` as the third argument, which is the depth of the text. `njStringDrawIcons` makes the same use of it when it sets the font colour index (also the depth) before drawing an icon. `njStringSetDepth` is therefore the "set depth" call of the line API. The overlay messages use it to set 0x00FFFFFF.

Two reset functions prepare the record for each API:

| Function | x, y | Zoom | Style | Colour | Other |
| --- | --- | --- | --- | --- | --- |
| `njStringReset` | unchanged | 16, 16 | 1 | 127, 127, 127, alpha 127 | `layoutLimit` 0, `word20` 24, depth 0x00FFFFF0, no icons |
| `njStringResetWindow` | 0, 0 | 16, 16 | 1 | 127, 127, 127, alpha 127 | No text, one visible line, first line 0, `layoutFirstVisibleLine` 255, no icons |

The setters are plain. `njStringSetColor` clamps each channel to 0..255, `njStringSetAlpha` clamps to 0..127 and `njStringSetTint` unpacks a word with red in the low byte and limits its alpha to 128. `njStringSetPositionB`, `njStringSetZoomB`, `njStringSetColorB`, `njStringSetAlphaB`, `njStringSetTintB` and `njStringSetFlagsB` are second copies with the same bodies, placed among the window functions. The four window screens use the "B" forms for most of their window settings.

### Style flags

`styleFlags` decides which font codes are put in front of the text and how lines are aligned.

| Bit | Name in the source | Effect |
| --- | --- | --- |
| 0x0001 | | Effect mode 0 (font code 0x0D with no effect). Set by both resets |
| 0x0002 | `NJ_STRING_STYLE_EFFECT_MODE_1` | Font effect mode 1 |
| 0x0004 | `NJ_STRING_STYLE_EFFECT_MODE_2` | Font effect mode 2 in the line API, mode 3 in the window API |
| 0x0008 | `NJ_STRING_STYLE_PROPORTIONAL` | Line API: proportional spacing (style code 0x19 03). Without it the fixed style (0x19 02) is used |
| 0x0010 | `NJ_STRING_STYLE_FIXED_COLOR` | Line API: the built-in colour 0x484848 instead of the record colour |
| 0x0020 | `NJ_STRING_STYLE_LAYOUT_ON_SET` | Window API: `njStringSetText` lays the text out at once, which counts its lines and finds its icons |
| 0x0040 | `NJ_STRING_STYLE_COMPACT_LINES` | Window API: line height 22 instead of 27 |
| 0x0080 | `NJ_STRING_STYLE_CENTER_X` | Line API: each line centred on x |
| 0x0100 | `NJ_STRING_STYLE_CENTER` | Line API: each line centred on x and the whole block centred on y |
| 0x0200 | `NJ_STRING_STYLE_ALIGN_RIGHT` | Line API: each line ends at x |
| 0x0400 | | Adds the command `$xx7,-1;`, and in the window API also `$prop1;` |
| 0x0800 | `NJ_STRING_STYLE_PROPORTIONAL_ONLY` | Line layout: two-byte text keeps the proportional style |
| 0x1000 | `NJ_STRING_STYLE_NO_ZOOM` | Line layout: `<sizeNN>` tags are ignored |
| 0x4000 | | Blend code 0x48 (additive) with fixed alpha 0x80 instead of the record alpha |
| 0x8000 | | Blend code 0x42 (subtractive) with fixed alpha 0x80 |

The callers combine them into a few recurring values. 0x10C (proportional, effect mode 2, centred block) is the overlay message. 12 (proportional, effect mode 2) is the plain HUD text. 0x80C adds the proportional-only bit, and 0x88C also centres each line. 524 (0x20C) is the title of the EP gauge with right alignment. 2060 (0x80C) is the command name of the gauge rows.

### The markup language

The texts come from the message data of the game and from the database files, and they are written in EUC-JP with ASCII mixed in. The layout reads them one character at a time with `xglFontCopyTextUnit`, which returns one byte for ASCII and two for a Japanese character. Each time the text switches between one-byte and two-byte characters the layout inserts a style code: proportional for ASCII, fixed for Japanese. This keeps Japanese characters on a fixed grid and lets Latin text run proportionally.

| Markup | Meaning | Output |
| --- | --- | --- |
| `\n` (backslash, n), CR LF, LF | End of line. Open colour and size spans are opened again on the next line | A new line and the pen back at the left edge |
| `<colBBGGRR>` | Start a colour span. The colour is six hex digits, blue first | `$colBBGGRR;` |
| `<cole>` | End a colour span | `$colc0c0c0;`, the light grey text colour |
| `<sizeNN>` | Start a zoom span with zoom NN on both axes (two decimal digits, 16 is 1.0) | `$zoomNN,NN;` |
| `<sizee>` | End a zoom span | `$zoom` with the default zoom of the string |
| `<xN>`, `<x+N>`, `<x-N>` | Move the pen to x N, or by N, in pixels | `$axN;`, `$ax+N;`, `$ax-N;` |
| `<rubyb>`, `<rubys>`, `<rubye>` | Ruby (small reading aid above Japanese characters): start of the base, start of the reading, end | `$rubyb;`, `$rubys;`, `$rubye;` |
| `<○>`, `<×>`, `<□>`, `<△>` | A face button icon, 20 pixels wide | A blank of that width and an icon entry |
| `<L1>`, `<L2>`, `<R1>`, `<R2>` | A shoulder button icon, 24 pixels wide | A blank and an icon entry |
| `<ATR0>` to `<ATR4>` | An attribute icon, 2 pixels right of the pen | A 16-pixel blank and an icon entry |
| `──` (EUC-JP A8A1 A8A1) | One long dash | One dash drawn at zoom 26,15 across two cells |
| `<` followed by anything else | Start a highlighted span. The characters up to the closing `>` are drawn in red (242, 64, 64), and the brackets are not drawn | `$col4040f2;` |
| `>` outside a tag | End of a highlighted span | Back to the text colour |

The highlight colour is kept in `gNjStringHighlightRgb` as the string `"f24040"` in red-green-blue order, and the layout reverses the pairs to build the blue-first colour command. Any word written between angle brackets that is not one of the known tags is therefore shown in red without its brackets.

The face button symbols are matched as EUC-JP characters: ○ is A1FB, × is A1DF, □ is A2A2 and △ is A2A4.

### What the layout produces

The output of a layout is a byte string for `xglFontPrint`. Besides the copied characters and the dollar commands of the table above, the layout writes these fixed codes. Their bytes are kept as constants in `src/main/njString.c`:

| Constant | Bytes | Font code |
| --- | --- | --- |
| `gNjStringProportionalStyle` | 19 03 | Style: proportional and wide ASCII |
| `gNjStringFixedStyle` | 19 02 | Style: wide ASCII only, fixed pitch |
| `gNjStringMeasureScale` | 12 10 10 | Scale 16, 16. The zoom of the record replaces the two values |
| `gNjStringDefaultScale` | 12 0F 0F | Scale 15, 15, used at the start of each measured line |
| `gNjStringRgbColorCode` | 0C C0 C0 C0 | Colour. The record colour replaces the three bytes |
| `gNjStringFixedColorCode` | 0C 48 48 48 | Colour 0x484848 |
| `gNjStringAlphaBlendCode` | 0F 44 00 80 | Normal blend. The scaled alpha of the record replaces the last byte |
| `gNjStringBlendCodeA` | 0F 48 00 80 | Additive blend |
| `gNjStringBlendCodeB` | 0F 42 00 80 | Subtractive blend |
| `gNjStringLineHeightTwentyFourCode` | 15 02 01 18 | Config: line height 24 |
| `gNjStringLineHeightTwentyTwoCode` | 15 02 01 16 | Config: line height 22 |
| `gNjStringLineHeightTwentySevenCode` | 15 02 01 1B | Config: line height 27 |
| `gNjStringWidthCode` | 15 02 02 04 | Config: default width, used around the blanks of icons and the long dash |
| `gNjStringFontResetOp` | 0B | Font reset |
| `gNjStringResetCode` | `$init;` | Reset of the dollar state |
| `gNjStringRubyResetCode` | `$rubyy-5;` | Ruby placed 5 pixels up |

The flowchart shows how one character of the markup becomes output:

```mermaid
flowchart TD
    A["next text unit<br/>xglFontCopyTextUnit"] --> B{"two bytes?"}
    B -- yes --> C{"was proportional?"}
    C -- yes --> D["emit fixed style 19 02"]
    C -- no --> E
    D --> E{"A8A1 A8A1?"}
    E -- yes --> F["long dash at zoom 26,15"]
    E -- no --> G["copy the two bytes"]
    B -- no --> H{"was fixed?"}
    H -- yes --> I["emit proportional style 19 03"]
    H -- no --> J
    I --> J{"which byte?"}
    J -- "backslash n, CR LF, LF" --> K["new line, reopen colour and size spans"]
    J -- "col or cole tag" --> L["$col command"]
    J -- "size or sizee tag" --> M["$zoom command"]
    J -- "x tag" --> N["$ax command"]
    J -- "ruby tag" --> O["$ruby command"]
    J -- "button tag" --> P["blank of 20 or 24 px<br/>icon entry"]
    J -- "ATRn tag" --> Q["16 px blank<br/>attribute icon entry"]
    J -- "other opening bracket" --> R["highlight colour 4040f2"]
    J -- "closing bracket" --> S["back to the text colour"]
    J -- other --> T["copy the byte"]
```

Every line is also copied into a second buffer, `lineText`, that starts with the style and scale codes. When the layout meets an icon tag it ends that buffer and measures it with `xglFontGetStringWidth`. The width plus the pen offset from any `<x>` tag is the x of the icon. The icon entry stores this x, the button code and the line number, and the layout writes a blank of the icon width into the text so the next characters leave room for it.

### The line API

The line API is made for short labels that are rebuilt every frame. A caller sets the text with `njStringSetLineText(string, text)` and draws with `njStringDraw(string)`:

1. `njStringDraw` returns at once when there is no text. Otherwise it counts the lines with `njStringCountLines`, which treats backslash-n, CR LF and LF each as one line break.
2. With style bit 0x100 the start y moves up by half of `word20 × lineCount`, which centres the block on y.
3. For each line it calls `njStringDrawLine(string, line, x, y)` and then adds `word20` to y. The line layout leaves the start of the next line in `nextText`.
4. `njStringDrawLine` lays the line out with `njStringLayoutLine` into a 2048-byte buffer, prints the style codes with `njStringDrawStyle` and, for the alignment bits, measures the line with `xglFontGetStringWidth` and moves x left by half or all of the width.
5. It calls `xglFontPrint(x, y, depth, line)`, stores the final pen position in `originX` and `originY` and draws the icons of the line with `njStringDrawIcons`.

`njStringDrawStyle` prints, in order: the font reset, `$init;`, the effect mode codes for bits 0x1, 0x2 and 0x4, the proportional or fixed style, the scale from the record zoom, the record colour or the fixed colour, one of the three blends, `$xx7,-1;` for bit 0x400 and the line height 24. The font line height is fixed at 24 in this path. Only `word20` decides the real step between the lines, because each line is printed separately.

`njStringLayoutLine` knows the same tags as the window layout, with two differences in the code: `<sizeNN>` tags are skipped when style bit 0x1000 is set, and the blank left for an attribute icon is 24 pixels instead of 16. It returns the width of the line and keeps the widest width in `layoutCount`. A `<x>` tag restarts the measure.

Three helpers use the line layout only to measure:

- `njStringLayoutAll(string)` lays out every line of the text into a scratch buffer and returns `layoutCount`, the width of the widest line. The HUD, the database and the sound screens use it to size a frame or to centre a block around a text before drawing it.
- `njStringLayoutCount(text, x, y)` does the same on a scratch record at zoom 15, 15 with style 8. `src/main/battleHudWidgets.c` uses it to size its label boxes.
- `njStringTextTooWide(text, maxWidth, scale)` compares the width of a text with a limit. It has no callers.

`njStringDrawNumber(string, value)` converts a value into decimal digits in a local buffer, makes it the text of the line API and draws it. Negative values produce no digits. Only `src/main/segmentFile.c` uses it.

### The window API

The window API serves the long texts of the database and sound screens. The text is laid out once into a fixed buffer, `gNjStringWindowBuffer` (0x00601B40, 0x800 bytes), and only the visible lines are kept there.

1. `njStringResetWindow(string)` clears the record.
2. `njStringSetText(string, text)` stores the text and sets `currentLine` to 1. With style bit 0x20 it also lays the text out at once into a stack buffer, which counts the lines and records the icons.
3. `njStringSetVisibleLineSpan(string, n)` sets the window height in lines. `njStringSetFirstVisibleLine(string, n)` would set the first line, but it has no callers: the screens write `firstVisibleLine` directly when the player scrolls.
4. `njStringDrawWindow(string)` draws the window. When `firstVisibleLine` differs from `layoutFirstVisibleLine` it lays the text out again into `gNjStringWindowBuffer`. `njStringLayoutText` only copies the lines from `firstVisibleLine` to `firstVisibleLine + visibleLineSpan` into the output, but it reads the whole text, so the line count and all icons are always complete.
5. The first visible line is then clamped: when the text has no more lines than the window it becomes 0, and it never goes past the line count minus the window height.
6. The draw walks to the first visible line in the buffer, then finds the end of the last visible line and cuts the text there for the time of the print. An LF is replaced by a zero byte, and a backslash-n by backslash-0. After the print the cut is undone.
7. It prints its own style codes: reset, `$init;`, effect modes (bit 0x4 gives mode 3 here), the zoom, the record colour, the blend, the line height 22 or 27, the proportional style, `$prop1;` and `$xx7,-1;` for bit 0x400, and `$rubyy-5;`.
8. `xglFontPrint(x, y, 0x00FFFFF0, window)` draws the lines. The window draw always uses the depth 0x00FFFFF0.
9. `njStringDrawWindowIcons` draws the icons whose line is inside the window, 27 pixels per line below the pen. `layoutFirstVisibleLine` is set to the line just drawn, which keeps the layout until the player scrolls again.

The icons are always placed 27 pixels apart, even when bit 0x40 sets the line height to 22. A screen that uses compact lines and button icons in the same text would show the icons lower than their blanks. No use of that combination is visible in the callers.

```mermaid
stateDiagram-v2
    [*] --> Empty: njStringResetWindow
    Empty --> HasText: njStringSetText
    HasText --> LaidOut: style bit 0x20, layout at once
    HasText --> Drawn: njStringDrawWindow, first layout
    LaidOut --> Drawn: njStringDrawWindow
    Drawn --> Drawn: next frame, same first line
    Drawn --> Relayout: caller changes firstVisibleLine
    Relayout --> Drawn: layout into gNjStringWindowBuffer
    Drawn --> HasText: njStringSetText, new text
```

### Button and attribute icons

The icons are drawn after the text, over the blanks the layout left. Each icon entry holds the x of the blank relative to the pen, the button code and the line.

| Code | Button | Width of the blank |
| --- | --- | --- |
| 0x01 | L2 | 24 |
| 0x02 | R2 | 24 |
| 0x04 | L1 | 24 |
| 0x08 | R1 | 24 |
| 0x10 | Triangle | 20 |
| 0x20 | Circle | 20 |
| 0x40 | Cross | 20 |
| 0x80 | Square | 20 |
| 0x10000 + n | Attribute icon n, 0 to 4 | 16 (24 in the line layout) |

The button codes are the bits of the Sony pad data shifted down by 8, so the same numbers name the buttons in the pad state of the game. `njStringDrawIcons` and `njStringDrawWindowIcons` draw a button with `xglFontQueueFlaggedRow(x, y, code)` at the pen origin plus the icon x, 3 pixels below the line top, with the coordinates rounded down to whole pixels on an 8-unit grid. An attribute icon is drawn with `fontDrawAtlasCell(x, y, n)` from the atlas of the font sprites. The attribute icons appear only in the window API. They are the five element icons: the target panel of the battle HUD (`src/main/hudPanels.c`) draws the same atlas cells 0 to 4 with `fontDrawAtlasCell`, one per entry of `stats->resist[0..4]`, the resistance table that `calcElementResist` (`src/ov02/calc_hit.c`) indexes by element bit, under the battle words "Attribute", "Null", "Weak", "Strong" and "Absorb" of `njBtlText.bin` ([Battle HUD](../game/battle-hud.md)). The code does not name the five elements.

## Plane hosts and sub hosts

Two small record types bundle a plane with other data so a screen can keep one object per panel. Their functions are spread over `src/main/planeHost.c` and `src/main/subHost.c`, and `planeHost.c` mixes functions for both types under one struct, `PlaneHost`, whose field names fit neither type well.

### The lined panel

The first type is a framed panel with ruled rows and an optional title, as seen in the lists of the database and the sound screens. Its fields are set by the `planeHost` setters, and it is drawn by `listFrameDraw` in `src/main/listFrame.c`, whose `ListFrame` struct describes the same 0x100 bytes with better names.

| Offset | Setter | Name in `planeHost.c` | Meaning |
| --- | --- | --- | --- |
| +0x00 | `linedPanelSetOffset(host, x, y)` | `offset_x` | Left edge |
| +0x04 | | `offset_y` | Top edge |
| +0x10 | `linedPanelSetWidth(host, w)` | `level` | Width of the panel in pixels, for example 290 |
| +0x14 | computed | `unk_14` | Height of the panel. `linedPanelGetHeight` returns it |
| +0x20 | | `plane` | The plane of the frame |
| +0xE0 | `linedPanelSetRowSpacing(host, n)` | `unk_E0` | Distance between two rows, for example 22 |
| +0xE4 | `linedPanelSetMargin(host, n)` | `unk_E4` | Margin above the first row and below the last, for example 16 |
| +0xF0 | `listFrameSetPosition` | | Title x, relative to the panel |
| +0xF4 | | | Title y |
| +0xF8 | `linedPanelSetTitle(host, text)` | `channelHandle` | The title text. A null pointer keeps the old title |
| +0xFC | `linedPanelSetLastRow(host, n)` | `unk_FC` | Index of the last row |

`linedPanelInit` clears the offset, the width, the height, the row distance, the margin and the last row, and initialises the plane at +0x20. `listFrameSetPlane` then computes the height as `row distance × last row + 2 × margin`, sizes and places the plane and gives it the tint word 0x73221E1D. `listFrameDraw` draws:

1. The frame with `njPlaneDrawBoxBlend(plane, 0x22, 0x73312A29, 1)`.
2. One horizontal line for each row index from 0 to the last row, from 3 pixels inside the left edge to 3 pixels inside the right edge, at `top + margin + distance × row`, in the colour (0x32, 0x37, 0x42).
3. The title at the title position with `xglFontDrawStringScaled` at scale 0xD in the colour 0x80562E2D, when a title is set.

The panel users are `src/main/dbEntryList.c`, `src/main/modelViewer.c`, `src/main/dataMode.c`, `src/main/battleHudWidgets.c`, `src/main/categoryList.c` and `src/main/dbEntryViewer.c`. `battleHudWidgets.c` reads the height back to keep its panel inside the 448-pixel screen.

### The sub host

The second type is a plane with a string on it, used for the boxed texts of the battle HUD. `src/main/subHost.c` declares it as `SubHost`:

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `u8[0xC0]` | `plane` | A plane with room for its matrix. Its offset and size are the box |
| +0xC0 | `float` | `pointX` | Text offset inside the box |
| +0xC4 | `float` | `pointY` | |
| +0xD0 | `u8[0x100]` | `subString` | The string (line API) |
| +0x1D0 | `u8` | `frameLevel` | The level of the frame drawn by `subHostDrawFrame` |

`subHostInit(host, styleFlags)` initialises the plane and the string, gives the string its style and clears the point and the last byte. The HUD scene calls it for its entry planes with style 14. The forwarders all add 0xD0 to the record address and pass the other arguments on unchanged:

| Function | Forwards to | Effect |
| --- | --- | --- |
| `subHostSetText(host, text)` | `njStringSetLineText` | Sets the text of the string |
| `subHostSetTextOffset(host, sx, sy, px, py)` | `njStringSetPosition` | Stores the text offset and moves the string |
| `subHostSetColor(host, r, g, b)` | `njStringSetColor` | No callers |
| `subHostSetTint(host, rgba)` | `njStringSetTint` | Sets the colour from a packed word |
| `subHostSetAlpha(host, a)` | `njStringSetAlpha` | |
| `subHostSetStyleFlags(host, flags)` | `njStringSetFlags` | No callers |

Three functions of `src/main/planeHost.c` belong to this record and not to the lined panel. The HUD scene uses them on the three visible entries of its two pack lists (the entry planes of the mode A pack and the three entries of `gMrPackModeBPlanes`), which are sub hosts placed 0x1E0 bytes apart:

- `subHostSetFrameLevel(host, level)` stores the byte at +0x1D0. `commandListModeALayout` in `src/main/hudPanels.c` sets it to `sineWaveFastGet() + 42` for the entry under the cursor, which makes its frame pulse, and to 0 for the others.
- `subHostDrawFrame(host)` draws the box with `njPlaneDrawDefault(plane, level)`, using that byte.
- `subHostPlaceString(host)` places the string inside the box according to the string's own style flags and draws it. Seen through the `PlaneHost` struct, the fields it reads are called `stringWidth`, `stringHeight`, `anchorX`, `anchorY`, `flags` and `stringZoom`. In the sub host they are the plane width and height, the text offset, the string style flags (+0xE8 is +0x18 of the string) and the vertical zoom of the string (+0x1CA is +0xFA of the string).

| String style | Pen x | Pen y |
| --- | --- | --- |
| 0x200, right | box left + box width − text offset x | box top + (box height − zoom) / 2 − 2 + text offset y |
| 0x80, centre | box left + box width / 2 | the same |
| other | box left + text offset x | box top + text offset y |

Three integer wrappers of plane setters sit in the same file. `njPlaneSetTintInt(plane, r, g, b)` and `njPlaneSetLevelInt(plane, level)` convert integers to floats and call `njPlaneSetTint` and `njPlaneSetLevel` on the same plane. `njPlaneSetPlacement` is declared with a plane and two integers, and sets the size of the plane from them. It also calls `njPlaneSetOffset` without naming any coordinates, which passes on the two float arguments of its own caller unchanged. `commandListModeALayout` calls it as `njPlaneSetPlacement(plane, 144, 25, x, y)` with float x and y, so the call sets both the position and the size of an entry box.

The relation between the two records and the plane:

```
Lined panel (0x100)                    Sub host (0x1E0 in gMrPackModeBPlanes)
+0x00  x, y                            +0x000  NjPlane (box: offset, size, tint, level)
+0x10  width, height                   +0x080  unit matrix written by njPlaneInit
+0x20  NjPlane (frame)                 +0x0C0  text offset x, y
+0xA0  unit matrix of the plane        +0x0D0  NjString (line API)
+0xE0  row distance, margin              +0x0E8  = style flags of the string
+0xF0  title x, y                        +0x1CA  = vertical zoom of the string
+0xF8  title text                      +0x1D0  frame level for njPlaneDrawDefault
+0xFC  last row index
```

## Damage and heal numbers

The numbers that rise over a fighter when it takes damage or is healed are plane slots, kept in `src/main/damageNumbers.c`. `gDamageNumberTable` (0x005C5980) holds 5 groups of 32 slots, 0x110 bytes each, 0xAA00 bytes in all. A group belongs to one fighter at a time, so up to five fighters can show numbers at once, each with up to 32 numbers alive.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `void *` | `actor` | The fighter the number belongs to. 0 when free |
| +0x10 | `NjPlane` | `plane` | The plane that carries the tint, level and position of the digits |
| +0xD0 | `Vector4` | `worldPosition` | The 3D point the number floats at |
| +0xE0 | `float[2]` | `screenPos` | Projected screen position, already risen |
| +0xE8 | `float` | `level` | Opacity, 0 to 128 |
| +0xEC | `float[3]` | `markLevel` | Opacity of the three word marks, 128 at the start |
| +0xF8 | `int` | `onScreen` | 1 when the projection succeeded |
| +0xFC | `int` | `amount` | The number shown |
| +0x100 | `int` | `lifeFrames` | Frames left, 30 at the start |
| +0x104 | `s8[3]` | `markFrames` | Frame counters of the three marks |
| +0x107 | `s8` | `markMask` | Which marks are shown: bit 4 the first, bit 2 the second, bit 1 the third |
| +0x108 | `s8` | `style` | Colour style 0 to 5 |
| +0x109 | `s8` | `liveState` | 0 free, 1 shown, 2 shown as the newest of its group |
| +0x10A | `s8` | `animFrame` | Size of the digits in pixels, 34 at the start |

### Submitting a number

`damageNumberSubmit(actor, amount, style, marks)` starts a number. Negative amounts become 0.

1. It looks for the group that already belongs to `actor` by checking the first slot of each group, and otherwise takes the first group whose first slot is free.
2. In that group it takes the first slot whose `liveState` is 0 and fills it: amount, actor, style, marks, life 30, level 128, size 34.
3. The 3D point is a joint point of the fighter, read with `xenoActorJointPointTransform(actor, point, 1)`.
4. A random offset is added for style 0. Its size is two thirds of the distance between the actor points 2 and 3 (`XenoActorMulVector`), and its three axes are the sine, cosine and sine of three random angles. Style 3 moves the point 0.2 down, styles 1 and 4 move it 0.2 up, and styles 2 and 5 leave it.
5. For each set mark bit, the opacity of that mark starts at 128.
6. The group remembers the actor in `gDamageNumberGroupActorPointers` (0x005D0650) and the offset that was added in `gDamageNumberGroupPositionsValue` (0x005D0600, the new point minus the joint point, computed with one vector subtraction). `damageNumberGroupPositionGet(actor)` returns that offset. It has no caller.

The battle code never calls `damageNumberSubmit` directly. It goes through two wrappers in `src/main/submitWrappers.c` whose argument names hide the meaning:

- `damageNumberShow(actor, amount, marks)` submits with style 0.
- `damageNumberShowLevel(actor, amount, marks, style)` submits with the given style, and a style of 0 or less becomes 2.

The styles and their colours:

| Style | Tint | Used for, in `src/ov02/actionSession.c` and `src/ov02/battle_action_state.c` |
| --- | --- | --- |
| 0 | Grey 196 for the newest number of the group, grey 101 for older ones | Damage of result kinds 1, 3 and 9, and the damage part of kinds 7 and 8 |
| 1 | Green (68, 203, 68) | A negative result of kinds 1, 3 and 9 (healing), result kind 2, reaction level 1 |
| 2 | Teal (68, 203, 183) | Result kind 4, the second value of kinds 2, 4 and 10, reaction level 2 |
| 3 | Pink (169, 108, 120) | Result kind 10, skipped when the target is broken, reaction level 3 |
| 4 | Orange (248, 122, 0) | Kind 7: a second value shown on the attacker |
| 5 | Purple (148, 117, 167) | Kind 8: a second value shown on the attacker |

The kinds are the low byte of the `kindWord` of a combat target, named by the `COMBAT_KIND_*` constants of `src/ov02/calc_hit.c`: 1 HP damage, 2 HP healing, 3 EP damage, 4 EP healing, 7 HP drain, 8 EP drain, 9 break gauge gain and 10 break gauge loss. Kind 10 is skipped while the unit is broken. Kinds 7 and 8 show the damage on the target and the drained amount on the attacker. The result kinds are described on [Battle engine](../game/battle-engine.md).

The three mark bits come from the high byte of the target's `kindWord`: its bit 0x02 sets mark bit 4, its bit 0x01 sets mark bit 2 and its bit 0x10 sets mark bit 1. The marks are drawn as word labels, see below.

### Each frame

`damageNumbersStep(drawFrame)` runs over all 160 slots:

1. A slot without an actor becomes free. A free slot is cleared to zero.
2. The life goes down by 1. While the life is 21 or more the digit size shrinks by 1 per frame, from 34 to 25, and from then on it stays at 24. This gives a short "pop" when the number appears.
3. Below 20 frames of life the level becomes `life × 6`, which fades the number out over its last 20 frames.
4. The marks are animated one after another, from the third to the first. A mark counts its own frames, and after 4 frames its opacity drops by 8 per frame. The next mark starts only when the current one has run 8 frames, so the words appear in a short cascade.
5. The fighter's position and the number's 3D point are projected with the active camera (`xglStudioGetActiveCamera` and the VU0 helpers `_CurMatrixSet`, `_CurSetViewScaleTrans` and `_CurRotTransPersClipScreen`). When either is clipped, the slot is marked off screen, and with `drawFrame` 0 its step ends there.
6. The screen x is limited to 60..452. For style 0 the screen y is limited to 130..318, which keeps damage numbers away from the HUD at the top and bottom of the screen.
7. The final y is `projected y − 16 − (30 − life)`, so the number rises by 1 pixel per frame.
8. When the life is below 0 the slot is marked free.

After the step of a group, `damageNumberGroupSortByLife` sorts its 32 slots by life with a selection sort, smallest first. The slot at the end, the one with the most life, gets `liveState` 2 and the others 1. For style 0 this makes the newest number bright and the older ones dim.

`damageNumbersDraw` draws the five groups. `damageNumberGroupDraw` sets the tint of each shown slot from its style, places the plane at the screen position and calls `njPlaneDrawNumberCentred(plane, amount, size)`, which centres the digits on the position at the current size. Then it draws each mark whose bit is set and whose frame counter has started with `hudLabelDraw`, at the same x and `y − 2 × frames − 16`, with the mark opacity. The first mark uses label kind 5, the second kind 2 and the third kind 1. `hudLabelDraw` (`src/main/battleHudWidgets.c`) draws a short word from the battle label table centred at a point, in one of four colours. The label table is the word table of `mnu\us\njBtlText.bin` (key 0x09000005, read through `hudTextLookup`), and the three marks are the words GUARD (kind 5, entry 21), CRITICAL (kind 2, entry 18) and BREAK (kind 1, entry 17). `src/ov02/actionSession.c` sets them from the style bits of the result: bit 0x02 for GUARD, bit 0x01 for CRITICAL and bit 0x10 for BREAK.

`damageNumbersReset` clears all slots and initialises their planes. `damageNumbersDebugPrint` prints `"[%d][%02d]"` (group and slot) for each slot in use, in a grid at the top left of the screen. It has no caller.

```mermaid
stateDiagram-v2
    [*] --> Free
    Free --> Shown: damageNumberSubmit, life 30, size 34
    Shown --> Shown: each frame, life - 1
    state Shown {
        [*] --> Pop
        Pop --> Steady: life 20, size 24
        Steady --> Fading: life below 20, level = life x 6
    }
    Shown --> Free: life below 0
    Shown --> Free: actor cleared
    Free --> [*]: damageNumbersReset
```

### Two masked draw wrappers

`src/main/damageNumbers.c` also holds two functions that have nothing to do with the numbers. `hudSheetFrameDraw` draws the sheet frame 0x19F with `helpLineDrawRow`, and `hudKeyGuideDraw(n)` draws the key guide `n` with `keyGuideDrawAt`. Both set the font depth to 0xFFFF01 and the colour state to 0x80808080 before the draw and restore both after it. Both battle HUD scenes call them, `src/main/hudScene.c` for the ordinary battle and `src/main/hudSequence.c` for the E.S. battle, with key guide 0xB, to draw their key guide and sheet frame layers.

## The E.S. EN gauge and the HUD layer flags

`src/main/esEnGauge.c` draws the EN gauge of the E.S. battles and holds the switches of the HUD of that battle. The commands of an E.S. are paid for with EN. While the player chooses commands for an E.S., the gauge shows the EN left, the commands already queued with their names and costs, and the cost of the command under the cursor. The E.S. battle is described on [E.S. battle](../game/es-battle.md) and its command menu on [E.S. battle commands](../game/es-battle-commands.md).

### The layout block

The gauge keeps its state in a block at the head of `gMainGlobals` (0x00609040). `esEnGauge.c` describes it as `struct EsGaugeBlock`, and `src/main/hudSequence.c` describes the same block with its own fields.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x0000 | `gaugeX`, `gaugeY` | Top left corner of the gauge, from `gLayoutPointTable` |
| +0x0010 | `unusedTitle` | String with colour 186, 247, 236, zoom 13 by 14 and style 524. Initialised, but no function draws it |
| +0x0110 | `unusedSubtitle` | String with the same colour and zoom and style 12. Also never drawn |
| +0x0210 | `costEndPlane` | Plane of the marker at the end of the cost span, mode 34 |
| +0x02D0 | `rowPlanes[20]` | One marker plane per queued command, mode 2 |
| +0x11D0 | `rowNames[20]` | One name string per queued command (zoom 15, 15, style 2060) |
| +0x25D0 | `gaugeMode` | 0: EN only, 1: EN and the command queue |
| +0x25D4 | `esCommandCount` | The command count of the E.S. from the request. The gauge does not read it |
| +0x25D8 | `rowTickY[20]` | Screen y of the tick of each queued command |
| +0x2628 | `spanCurrentY` | Screen y of the current EN |
| +0x262C | `spanQueuedY` | Screen y of the EN left after the queued commands |
| +0x2630 | `spanCursorY` | Screen y of the EN left after the command under the cursor |
| +0x2634 | `queuedCostTotal` | Running total of the queued costs |
| +0x2638 | `cursorFadeFrames` | Frames since the command under the cursor changed, up to 30 |
| +0x263C | `gaugeOpacity` | Opacity of the whole gauge |
| +0x2640 | `currentEn` | Current EN |
| +0x2644 | `maxEn` | Maximum EN |
| +0x2648 | `cursorCost` | Cost of the command under the cursor |
| +0x264C | `cursorName` | Name of the command under the cursor |
| +0x2650 | `queuePosition` | Queue position of the command being chosen, which is also the number of rows drawn |
| +0x2654 | `rowCost[20]` | Cost of each queued command |
| +0x26A4 | `rowName[20]` | Name of each queued command |
| +0x5048 | `hudLayerFlags` | The layer flags of the E.S. battle HUD |

### Feeding the gauge

`esEnGaugeSetup(request)` copies a request into the block. The request holds the current and maximum EN, the mode, the number of queued commands, the slot count and 22 pairs of (name, cost): one per queued command and, in pair 20, the command under the cursor. Two functions of `src/ov02/robo_menu.c` build the request:

- `battleEntryInfoFromOwner` sends only the EN and the maximum EN of the E.S., with mode 0.
- `battleEntryInfoFromActor` sends the EN, mode 1, the queue position, the slot count, the name and cost of every command in the queue (from `queueGetCommandInfo`) and the name and cost of the command being considered.

When the number of queued commands goes from 0 to more than 0, the setup rebuilds the key guide with two entries (`gSceneLinkCache[0..1]` and `[2..3]`). When it drops back to 0, the key guide gets only the second entry. The key guide hints therefore change as soon as the first command is queued. The event viewer test of `src/main/battleHudBench.c` also calls the setup with its own sample values.

### Spans and rows

`esEnGaugeUpdateSpans`, called every frame from `src/main/hudSequence.c`, turns the EN values into screen positions. The gauge is 166 pixels tall and its bottom is at `gaugeY + 198`, so a value v sits at `gaugeY + 198 − 166 × v / maxEn`.

1. Mode 0 stores the y of the current EN in `spanQueuedY` and stops.
2. Mode 1 does the same and then places one row per queued command. The running total of the costs gives the tick y of each row, `EN y + 166 × total / maxEn`. The row marker plane goes to `(gaugeX + 37, tick − 10)` and the name string to `(gaugeX + 57, tick − 10)` with the tint 0x80AC5B5A.
3. Then the three span values are set: `spanCurrentY` is the y of the current EN, `spanQueuedY` the y of the EN left after the queue, and `spanCursorY` the y after the command under the cursor too.
4. When the command under the cursor has a cost, its row fades in. `cursorFadeFrames` counts up to 30 and goes back to 0 whenever a new command appears or the number of queued commands changes. The name of the new row slides in from 20 pixels to the right over 4 frames (5 pixels per frame), its marker level is `32 × cursorFadeFrames` and its name alpha `16 × cursorFadeFrames`, both capped at 128. The end marker plane fades the other way, from 192 − 32 × cursorFadeFrames down, capped at 128.

### Drawing the gauge

`esEnGaugeDraw` draws the whole gauge when layer bit 0x2 is set:

1. `esEnGaugeSubmitFrame` draws the frame: a dark green body (14, 38, 34) of triangle strips around a 28-pixel wide column, at most opacity 77, and a light outline (89, 232, 209) as a line strip, at most opacity 115.
2. In mode 0, `esEnGaugeSubmitSpanSprite` fills the column from x + 17 to x + 23 between the EN level and the bottom, in light green (89, 232, 209).
3. In mode 1, `esEnGaugeSubmitRows` fills the part of the column that the queued commands use in a darker green (59, 124, 113) and the rest down to the bottom in light green. It draws a tick line from x + 13 to x + 35 at each row and at the end of the cost of the command under the cursor, then the row markers (cell 123, and cell 126 for the row under the cursor) and the name strings. After that `esEnGaugeDrawGlow` adds a pulsing glow: eight planes, 6 pixels wide and as tall as the span of the command under the cursor, offset by 1 or 2 pixels around it, in additive mode with the tint (89, 232, 209). Their level is `(sin(gEsEnGaugePhase) + 1.5) × 8`, between 4 and 20.
4. Two bracket cells, 40 at the top (y + 18) and 41 at the bottom (y + 205), close the column.
5. Below the gauge the label of entry 3 of the battle label table (`hudTextLookup(3)`) is drawn in the colour (0x2D, 0x2E, 0x56), then the EN left after the queue with `xglFontDrawDigits` and the maximum EN with `xglFontDrawUnsignedNumber`, in grey 196, and a cursor sprite between them.

The gauge, sketched with offsets from its origin:

```
x+0      x+13 x+17 x+23    x+35  x+37  x+57
|         |    |    |        |     |     |
   [ ]  bracket (cell 40), y+18
  +----------+          y+0    frame (28 px wide, dark green body, light outline)
  |   |    | |
  |   |    | |          y+32   top of the 166-pixel column
  |   |####| |  <-- EN level (spanCurrentY)
  |   |::::| |  ----  tick + row marker (cell 123) + command name
  |   |::::| |  ----  tick + marker of the command under the cursor (cell 126), glow
  |   |####| |        light fill: EN left after the queue and the cursor command
  |   |####| |
  +----------+          y+198  bottom of the column
   [ ]  bracket (cell 41), y+205
  label 3   EN left / max EN       y+219 .. y+223
```

```mermaid
flowchart TD
    RM["robo_menu.c<br/>battleEntryInfoFromOwner / FromActor"] --> SU["esEnGaugeSetup<br/>EN, max EN, queue, cursor command"]
    SU --> KG{"queue went from<br/>empty to not empty?"}
    KG -- yes --> KG2["key guide: two entries"]
    KG -- "back to empty" --> KG1["key guide: one entry"]
    MS["hudSequence.c, every frame"] --> US["esEnGaugeUpdateSpans<br/>EN to screen y, rows, fade"]
    MS --> DC{"layer bit 0x2?"}
    DC -- yes --> D["esEnGaugeDraw"]
    D --> F["esEnGaugeSubmitFrame"]
    D --> M{"gaugeMode"}
    M -- 0 --> S0["esEnGaugeSubmitSpanSprite"]
    M -- 1 --> S1["esEnGaugeSubmitRows + esEnGaugeDrawGlow glow"]
    D --> B["brackets, label 3, EN digits, cursor"]
```

`esEnGaugeInit` clears 9984 bytes of the block, sets both EN values to 999, reads the origin and initialises the two titles, the end marker plane and the 20 row planes and strings. `esEnGaugeResetStrings` does the same without clearing the block. `esEnGaugeSetOrigin` moves the gauge. All three are called from `src/main/hudSequence.c`.

### The layer flags

The E.S. battle HUD in `src/main/hudSequence.c` draws its layers in a fixed order every frame, and each layer has one bit in `hudLayerFlags` (+0x5048 of `gMainGlobals`). The bits only count while the block's enable word is set. `esEnGauge.c` holds the functions that set and clear them, and `src/ov02/robo_menu.c` calls them as the E.S. battle moves from phase to phase.

| Bit | Setter | Layer, in drawing order |
| --- | --- | --- |
| 0x0200, 0x0400, 0x0800, 0x1000 | `esHudSetUnitPanelLayer(1..3, 5, on)` | The four unit panels, through `slotSetWordA(0..3)`. Group 4 sets 0x0E00, the first three panels at once |
| 0x0020 | `esHudSetSceneGroupsLayer` | `sceneDispatchGroupUpdate`, the HUD scene groups |
| 0x0008 | `esHudSetCounterBoxLayer` | `layoutDrawCounterBox`, a box with a count. `publishedCountSet` sets the count, for example 13 in the event viewer test |
| 0x0010 | `esHudSetEffectPoolLayer` | `effectPoolPlanePass`, the effect pool planes. Without the bit the pool heads are cleared, and clearing the bit calls `reticleAssignActor` |
| 0x0002 | `esHudSetGaugeLayer` | The EN gauge |
| 0x0001 | `esHudSetCommandListLayer` | The ticks of the mode B pack, the command list |
| 0x0040 | `esHudSetKeyGuideLayer` | The key guide 0xB, through `hudKeyGuideDraw` at the alpha scale of the block |
| 0x0080 | `esHudSetSheetFrameLayer` | The sheet frame, through `hudSheetFrameDraw` |
| 0x0100 | `esHudSetDamageNumbersLayer` | The damage numbers (`damageNumbersDraw`) and the marker texts. Clearing the bit calls `damageNumbersReset` |
| 0x2000 | `planeRingSetFlag2000` (0x002E69B8, its body is not available in the source) | `layoutDrawCaptionBox`, the caption box |

Between these layers the frame always draws the unit slot panels, the fallback slot, the gauge menu of the action banner and the hit readout. The ordinary battle has its own scene in `src/main/hudScene.c` with its own flag word, `gSceneState.sceneFlags`. It uses the same widgets: the plane slots under bit 0x100, the key guide under bit 0x10, the sheet frame under bit 0x80 and the gauge menu under bit 0x4000. Both scenes are described on [Battle HUD](../game/battle-hud.md).

### Forwarders

The rest of `esEnGauge.c` is a row of one-line functions that let `src/ov02/robo_menu.c` and `src/main/battleHudBench.c` reach HUD systems in other files. Several pass their arguments on without naming them.

| Function | Does |
| --- | --- |
| `publishMaskSet(on)` | Sets the publish mask word to 0xFFFF or 0 |
| `slotMarkUsed(slot)`, `slotUsedFlagsClearAll` | Set the used flag of one of the 12 slots, or clear all 12 |
| `publishedCountSet(n)` | Sets the count of the counter box |
| `recordWordSet(value)` | Sets the record word read by `counterBoxFrameUpdate` |
| `esReticlePoint(owner, level)` | Sets the tail level of the effect pool, then its mode |
| `hudResetSceneGroupsAndDamageNumbers` | Resets the scene groups and the damage numbers |
| `effectPoolResetCounters` | Sets the counter limit to 8 and clears the reset counter |
| `valueTableStorePrefix(levels)` | Copies the leading non-zero values of 12 slot levels and clears the rest |
| `pendingValueCommit(value)` | Stores a pending counter value and calls `counterSet` with it |
| `slotEntryClear`, `recordListFlush`, `ownerModeRequest` | Forward to `valueTableSet`, `sceneRecordsFill` and `damageMarkerARegisterActor` |
| `hitReadoutShowTotal` | Starts a new hit readout (`hitReadoutStart`) |
| `damageNumberSubmitPlain(actor, value, marks)` | A damage number in style 0 |
| `damageNumberSubmitTeal(actor, value, marks)` | A damage number in style 2, teal. `battleActorDamageNumberSubmit` uses it for negative values |
| `hitReadoutSetPair(a, b)` | Feeds the third row of the hit readout (`hitReadoutPairDigitsSet`) |
| `hitReadoutSetTotal(total, hits, negative)` | Updates the hit readout in its E.S. layout (`hitReadoutTotalDigitsSet` with layout 1) |
| `hitReadoutHide` | Clears the tail of the hit readout (`hitReadoutReset`) |


## Gauge bars and reserve member panels

### The gauge bar

`hudGaugeBarDraw` in `src/main/hudBarsAndBanner.c` draws the small horizontal bars of the battle HUD: the HP, EP and break bars of the party panels and of the reserve member panels. A bar is described by a 0x1C-byte `DrawEntry`.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | s32 | `x` | Left edge in screen pixels |
| +0x04 | s32 | `y` | Top edge in screen pixels |
| +0x08 | s32 | `length` | Length of the bar in pixels |
| +0x0C | f32 | `fill` | Filled length in pixels |
| +0x10 | f32 | `innerLength` | Inner length, always the length minus 2. The fill never goes past it |
| +0x14 | f32 | `alpha` | Opacity of the bar, 0 to 128 |
| +0x18 | s8 | `palette` | Palette: 1, 2 or 3 |

Six small setters fill a record: `drawEntryReset` clears it, `drawEntrySetPosition` stores x and y, `drawEntrySetLength` stores the length and sets the inner length to length minus 2, `drawEntrySetAlpha`, `drawEntrySetScale` and `drawEntrySetFlag` store the opacity, the filled length and the palette.

Each palette has three colours: a fill colour, a lighter top line and a darker bottom line. The frame opacity of the empty part is the bar opacity capped at 48 for palettes 1 and 2 and at 56 for palette 3, so the empty part of a bar shows a dim version of its colour.

| Palette | Fill | Top line | Bottom line | Used for |
| --- | --- | --- | --- | --- |
| 1 | 69, 129, 117 | 109, 167, 155 | 34, 64, 58 | HP, a green teal |
| 2 | 80, 82, 150 | 126, 128, 194 | 40, 41, 75 | EP, a blue |
| 3 | 115, 71, 80 | 149, 88, 100 | 72, 50, 55 | Break, a dull red |

The bar is drawn straight into the direct GS queue (see [Rendering](../architecture/rendering.md)). The function first sets the scissor to the screen, clamping, the depth test, the depth buffer and the normal blend (ALPHA 0x44 in the terms of the [blend section](#screen-coordinates-depth-and-transparency)). Then it queues these primitives, all 8 pixels tall:

1. A black sprite from (x, y) to (x + length, y + 8) at the bar opacity. This is the outer frame.
2. A sprite in the fill colour from (x + 1, y + 1) to (x + length − 1, y + 7) at the capped frame opacity. This is the empty track.
3. A line in the top colour along y + 1 and a line in the bottom colour along y + 7, both at the capped opacity.
4. When the filled length is above 0, a sprite in the fill colour from x + 1 to x + 1 + filled length at full bar opacity, a top-colour line along y + 2 and a bottom-colour line along y + 6 over the same span.

Before drawing, the filled length is clamped to the inner length and raised to at least 1. A bar is never shown completely empty, which keeps a one-pixel sliver visible even at 0 HP.

```
 x                                         x + length
 +-------------------------------------------+  y       black frame, bar opacity
 |===========================................|  y + 1   top line (lighter)
 |###########################                |  y + 2   fill highlight line
 |###########################   empty track  |  y + 3..5
 |###########################                |  y + 6   fill shade line
 |===========================................|  y + 7   bottom line (darker)
 +-------------------------------------------+  y + 8
   <------ filled length ---->
```

The bar is shared. Besides the reserve member panels below, `src/main/hudPanels.c` draws three bars per party unit slot panel and two for the fallback slot, and `src/main/partyRoster.c` places and draws single bars through a small helper. Those panels are described on [Battle HUD](../game/battle-hud.md).

### The reserve member panel

The `DrawObject` record (0x190 bytes) is one line of a panel that lists the reserve party members during a battle. Each line shows a name, a break bar, an HP bar with its value and an EP bar with its value. The proof is the data path. `src/main/hudScene.c` receives scene slot records for slots 6 to 9 and passes them to four setters, one call per slot index 0 to 3. The battle menu in `src/ov02/battle_menu.c` fills those slots from `BATTLE_PANEL_SCENE_SLOT_BASE` 6 with a `VPadStatSnapshot` of name, HP, maximum HP, EP, maximum EP, break amount and maximum break. The order of the setters matches that record.

| Offset | Type | Name in the source | Meaning |
| --- | --- | --- | --- |
| +0x000 | f32 | `posX` | Left edge of the line |
| +0x004 | f32 | `posY` | Top edge of the line |
| +0x010 | 0x100 bytes | `stringHeader` | String record of the name (flags 0x80C, zoom 14 by 14) |
| +0x110 | s32 | `nameText` | The name text. It is set into the string each time the line is drawn |
| +0x114 | DrawEntry | `leftEntry` | Break bar: length 54, palette 3, at x + 139 |
| +0x130 | DrawEntry | `middleEntry` | HP bar: length 65, palette 1, at x + 199 |
| +0x14C | DrawEntry | `rightEntry` | EP bar: length 54, palette 2, at x + 270 |
| +0x168 | s32 | `hp` | Current HP |
| +0x16C | s32 | `maxHp` | Maximum HP |
| +0x170 | s32 | `ep` | Current EP |
| +0x174 | s32 | `maxEp` | Maximum EP |
| +0x178 | s32 | `breakValue` | Current break amount |
| +0x17C | s32 | `maxBreak` | Maximum break amount |
| +0x180 | s32 | `unmodeled_180` | Cleared on reset, otherwise unused |

The four lines live in the HUD registry described under [Static storage of the HUD scene](#static-storage-of-the-hud-scene), at offset 0x11020 (address 0x005E1F00), followed by four active flags at 0x11660. The setters reach them through three odd views. `gReservePanelHpView` (0x005E2060) and `gReservePanelEpView` (0x005E2070) are arrays of 0x190-byte records that start 0x160 and 0x170 bytes into the first line. The "pair B" of a `gReservePanelHpView` record is therefore the HP pair of a line, the "pair A" of a `gReservePanelEpView` record is its EP pair, and the "pair B" of a `gReservePanelEpView` record is its break pair.

| Function | Call from `hudScene.c` | Effect |
| --- | --- | --- |
| `reservePanelSetName(i, name)` | record word 0 | Stores the name and marks line i active. A zero name marks it inactive |
| `reservePanelSetHp(i, hp, maxHp)` | record words 1 and 2 | Stores the HP pair |
| `reservePanelSetEp(i, ep, maxEp)` | record words 3 and 4 | Stores the EP pair |
| `reservePanelSetBreak(i, brk, maxBrk)` | record words 5 and 6 | Stores the break pair |

The panel itself belongs to `src/main/hudPanels.c`. Layout mode 5 of that file resets the lines with `reservePanelReset` and places them with `drawObjectSetPosition` at x 85 and y 172, 194, 216 and 238, one row of 22 pixels each. `drawObjectSetPosition` puts the name at (x + 9, y) and the three bars on the row y + 13. Every frame `reservePanelUpdate` sends each active line to the pack list through `commandListModeBAppendEntry` and recomputes its fill lengths with `drawObjectUpdateScales`. A fill is value / maximum × bar length, at least 1, and is only updated while the maximum is above 0.

Drawing happens in the draw switch of `src/main/hudPanels.c`. Layout mode 5 draws the frame with `reservePanelFrameDraw(85, 156)` (see [Select panels](#select-panels)), a pulsing cursor bar, then the name tint of each line (93, 123, 118 for the selected line, grey 101 for the others) and finally `drawObjectRefresh` for each active line. `drawObjectRefresh` sets the three bars to full opacity and draws them, then prints three labels from the battle label table and the two numbers:

| Item | Position | Colour | Source |
| --- | --- | --- | --- |
| Label 2 | x + 139, y + 3 | 85, 41, 50 | Over the break bar |
| Label 0 | x + 199, y + 3 | 52, 89, 84 | Over the HP bar |
| Label 1 | x + 270, y + 3 | 45, 46, 86 | Over the EP bar |
| HP value | x + 262, y + 1 | white | `xglFontDrawDigits`, size 15 |
| EP value | x + 322, y + 1 | white | `xglFontDrawDigits`, size 15 |
| Name | x + 9, y | line tint | the name string |

The labels come from `hudTextLookup`, the label table of the battle HUD. Labels 0, 1 and 2 are the entries 0, 1 and 2 of the word table in `mnu\us\njBtlText.bin`: "HP", "EP" and "BL" (break), whose colours match the bar palettes.

The flow from the battle menu to the screen is shown below.

```mermaid
flowchart LR
    BM["battle_menu.c<br/>vpadReservePanelsUpdate"] -->|"scene slots 6..9<br/>VPadStatSnapshot"| SS["hudScene.c<br/>sceneSlotParamApply"]
    SS --> SM["reservePanelSetName<br/>name, active flag"]
    SS --> HP["reservePanelSetHp<br/>HP, max HP"]
    SS --> EP["reservePanelSetEp<br/>EP, max EP"]
    SS --> BR["reservePanelSetBreak<br/>break, max break"]
    SM --> REG[("4 DrawObject lines<br/>registry +0x11020")]
    HP --> REG
    EP --> REG
    BR --> REG
    REG --> UPD["reservePanelUpdate<br/>fill lengths, pack list"]
    REG --> DRW["hudPanels.c layout mode 5<br/>drawObjectRefresh per line"]
    DRW --> BAR["hudGaugeBarDraw x3"]
```

## The action banner

### What it shows

The second half of `src/main/hudBarsAndBanner.c` draws a banner across the top area of the battle screen. It holds one text, framed left and right by tapering pieces, fades in, flashes once and disappears after one second. The battle menu of `src/ov02/battle_menu.c` shows the name of the action or battle slot just chosen in it, so the banner announces each action. The script side uses it too: `sceneLayoutTextShow` in `src/ov02/scene_layout_text.c` shows a string-table text there for `batMsgOn` and `scene_load`. `src/main/sceneEntryLayout.c` (`entryCaptionShow`) and the test screen in `src/main/battleHudBench.c` also call it.

The banner is one static block, `gActionBannerPlanes` at 0x005E9790. The file describes it with four different struct views (`DrawPlaneBlock`, `ActionBannerLayout`, `ActionBannerFade` and `ActionBanner`/`ActionBannerView`). Put together they give this layout.

| Offset | Name in the views | Meaning |
| --- | --- | --- |
| +0x000 | `posX`, `posY` | Centre x and baseline y of the banner |
| +0x008 | `frameWidth` | Width of the frame: text width rounded down to even, plus 64 |
| +0x00C | `pieceHeight` | Height of the frame pieces: 24 per text line |
| +0x010 | `planes[0..8]`, `framePieces[0..8]` | Nine frame pieces, 0xC0 bytes each |
| +0x6D0 | `planes[9..17]`, `glowPieces[0..8]` | Nine glow pieces at the same places, 0xC0 bytes each |
| +0xD90 | `planeSlots[18]`, `stringBlock`, `header` | The string record of the text (flags 0x88C) |
| +0xE8B | `lineCount` | The `lineCount` byte of that string record |
| +0xE90 | `level0`..`level3`, `fade[4]` | Four opacity values of the fade-in |
| +0xEA0 | `frame`, `stage` | Frames since the text was set |
| +0xEA4 | `kind`, `gActionBannerColour` (0x005EA634) | Colour of the banner |
| +0xEA5 | `mode`, `gActionBannerIconBytes` (0x005EA635) | Icon shown on the left of the banner |

`gActionBannerColour` and `gActionBannerIconBytes` are the last two bytes of the block, written by `actionBannerSetColour` and `actionBannerSetIcon`.

### Setting it up

`captionShow(text, flagB, flagA)` in `src/main/sceneStateLayout.c` is the usual entry point. It calls `actionBannerInit`, the two flag setters and `actionBannerSetText(text)`. `captionHide` calls `actionBannerInit` and passes no text, which leaves the string empty and hides the banner.

`actionBannerInit` prepares the 19 slots. Frame pieces 0 to 8 get the neutral tint 0x80808080, and pieces 5 to 8 get mode 4 so that the right side is the left side mirrored. Glow pieces 9 to 17 get tints of 153, 204 and 255 from the outside in and mode 32 (additive) on the left or 36 (additive and mirrored) on the right. Slot 18 is reset as a string with flags 0x88C, and the extent is set to 256 by 112.

`actionBannerSetText(text)` does nothing for a null text. Otherwise it sets the text with `njStringSetLineText` (the "set text" call of the line API), measures it with `njStringLayoutAll`, and computes the frame width w = even text width + 64 and the piece height 24 × line count. Then it places all pieces on the row y − 12, using half the frame width h = w / 2:

| Pieces | x | Width |
| --- | --- | --- |
| 0 and 9 | posX − h − 27 | 16 |
| 1 and 10 | posX − h − 21 | 16 |
| 2 and 11 | posX − h − 15 | 16 |
| 3 and 12 | posX − h − 10 | 13 |
| 4 and 13 | posX − h + 3 | w − 7 |
| 5 and 14 | posX + h − 4 | 13 |
| 6 and 15 | posX + h − 2 | 16 |
| 7 and 16 | posX + h + 4 | 16 |
| 8 and 17 | posX + h + 10 | 16 |

The text itself sits at (posX, posY − 12), centred on x by bit 0x80 of its flags. The function also resets the tints, clears the four fade values and sets the frame counter to 0. The outer pieces overlap each other by 10 pixels, so the frame ends in three stacked tabs on each side.

```
 0 1 2 3 |<----------------------- 4 (w - 7) ----------------------->| 5 6 7 8
 ) ) ) ] |                        ACTION NAME                         | [ ( ( (
 glyph   glyph                    glyph 0x84                           glyph
 0x86    0x85                                                          0x85 0x86
```

### Fading in and flashing

`actionBannerFadeUpdate` runs every frame in both battle scenes. While the string holds a text and fewer than 60 frames have passed, it raises the four fade values:

- `level0` grows by 128 / 3 per frame up to 128. It feeds the centre piece, the caps and the text.
- `level1` is (frame − 2) × 64, clamped to 0..128. It feeds pieces 2 and 6.
- `level2` is (frame − 4) × 64. It feeds pieces 1 and 7.
- `level3` is (frame − 6) × 64. It feeds the outermost pieces 0 and 8.

The banner therefore opens from the centre outward, one pair of tabs every two frames. At frame 60 all four values drop to 0 and the banner vanishes, although its text stays set until the next call.

`actionBannerDraw`, called from the draw pass of both scenes, applies those values. For each pair of frame pieces it takes the opacity, caps it (61 for the outer pair, 81 for the next, 102 for the inner pairs and the centre) and writes it with the banner colour into the tint word. The colour comes from `gActionBannerColour`:

| `gActionBannerColour` | Colour word | RGB | Set by |
| --- | --- | --- | --- |
| 1 | 0x453050 | 80, 48, 69, a dark red violet | `battle_menu.c` for an enemy unit |
| 2 | 0x544C2C | 44, 76, 84, a dark blue green | `battle_menu.c` for a party unit (`lookupKey` below `BATTLE_UNIT_COUNT`) |
| 0 or other | 0x2B3A54 | 84, 58, 43, a dark amber | `sceneLayoutTextShow` and the test screen |

Then it draws pieces 0, 8, 1, 7, 2 and 6 with glyph 0x86, the caps 3 and 5 with glyph 0x85 and the centre 4 with glyph 0x84 (cells of the [glyph cell tables](#the-glyph-cell-tables)). It sets the string opacity to `level0`, draws the text, then calls `actionBannerDrawGlow` for the glow.

`actionBannerDrawGlow` makes one flash run outward. For each pair it computes a step s = frame − d, clamped to 0..6, with d = 3 for the centre and caps, 5 for pieces 2 and 6, 7 for pieces 1 and 7 and 9 for the outer pair. The glow opacity is sin(s × π / 6) × 128, scaled by 0.8 for pieces 1 and 7 and by 0.6 for the outer pair. A sine over 0..π rises and falls, so each pair glows for six frames, two frames after the pair inside it. The glow pieces use the same colour as the frame and the additive blend, so they brighten the frame.

At the end `actionBannerDraw` may draw an icon on the left. `gActionBannerIconBytes` 1, 2 or 3 draws icon 7, 8 or 9 (18 pixels) with `hudLabelDraw` at y = posY − 24. Its x starts 150 pixels left of posX and slides 30 pixels per frame until it reaches posX after five frames. The battle menu derives the flag from the phase of the current battle record: phase 1 gives icon 9, phase 2 icon 8, phase 3 icon 7, any other phase no icon. `hudLabelDraw` is a general icon drawer.

The whole life of a banner is shown below.

```mermaid
sequenceDiagram
    participant BM as battle_menu.c
    participant SL as captionShow
    participant DO as hudBarsAndBanner.c
    participant SC as battle scene, per frame
    BM->>SL: action name, flagB from the phase, flagA 1 or 2
    SL->>DO: actionBannerInit
    SL->>DO: actionBannerSetColour, actionBannerSetIcon
    SL->>DO: actionBannerSetText
    Note over DO: measure text, place 18 pieces,<br/>frame = 0
    loop frames 0 to 59
        SC->>DO: actionBannerFadeUpdate
        Note over DO: centre first, tabs every 2 frames
        SC->>DO: actionBannerDraw
        DO->>DO: actionBannerDrawGlow, flash outward
    end
    SC->>DO: actionBannerFadeUpdate at frame 60
    Note over DO: all fades 0, banner hidden
```

## Select panels

`src/main/selectPanel.c` draws three framed panels of the battle HUD and binds the record behind the third one. All three use the same look: plane boxes tinted 29, 30, 34 at level 115, drawn with `njPlaneDrawBoxBlend(plane, 0x11, 0x73312A29, 1)`, thin row lines in 50, 55, 66 drawn with `xglDirectQueueLineScaled`, and captions from the battle label table in the colour 45, 46, 86. The positions and the moment of drawing are decided by the layout mode switch of `src/main/hudPanels.c`, described on [Battle HUD](../game/battle-hud.md).

### The two-panel frame

`reservePanelFrameDraw(x, y)` draws two boxes side by side, 131 and 201 pixels wide and both 120 pixels tall, the second starting at x + 131. Five row lines are drawn across each box, from x + 2 to x + 129 and from x + 133 to x + 331, starting at y + 15 and 22 pixels apart. Label 12 is printed at (x + 8, y + 2) at size 13. Layout mode 5 of `hudPanels.c` draws it at (85, 156) as the frame of the [reserve member panel](#the-reserve-member-panel), whose four lines start at y 172 and fall into its rows.

### The three-column frame

`drawThreeColumnPanel(x, y)` draws three boxes 184 pixels tall: 280 pixels at x, 60 at x + 280 and 60 at x + 340. Six row lines cross the three columns at y + 37 + 22 × row, leaving two pixels of margin at each column edge. Three captions sit on the top line: label 11 at x + 8, label 4 at x + 300 and label 7 at x + 346, all at y + 2. Layout mode 6 of `hudPanels.c` draws it at (48, 101) and then fills it with a scrolling list of 7 rows. Each row shows a name and two numbers at x + 314 and x + 376, tinted 93, 123, 118 when selected, grey 101 when available and dark grey 50 when not, with a scroll bar and the pulsing row bar. What the list holds is decided by its caller, and the label texts are in the battle label data.

### The choice panel of the E.S.

The third panel lets the player choose one of four settings for each of the first two E.S. of the battle. Its data is an `EsChoiceEntry` record that the E.S. battle builds in `battleStrategyMenuBuild` (`src/ov02/robo_menu.c`):

| Index | Field | Value filled by `battleStrategyMenuBuild` |
| --- | --- | --- |
| 0 | `firstName` | Name text (`messageParam`) of the first E.S. Zero hides its row |
| 1 | `secondName` | Name text of the second E.S., or 0 when there is none |
| 2..5 | `choiceTexts[4]` | Texts 0x2B to 0x2E of the string table, the four choices |
| 6..9 | `choiceHelpTexts[4]` | Texts 0x2F to 0x32, a second text for each choice |
| 10..13 | `candidateValues[4]` | The values 0, 1, 2 and 3 |
| 14 | `firstSelector` | Index of the current choice of the first E.S. |
| 15 | `secondSelector` | Index of the current choice of the second E.S. |
| 16, 17 | `firstSelectedValue`, `secondSelectedValue` | Filled by `esChoicePanelBind` |

The current choice is found by comparing the stat word at +0x8E of each E.S. with the four values. The four choices are the E.S. strategies. Texts 0x2B to 0x2E of the battle string table are "Guard", "Attack", "Defense" and "Order", and texts 0x2F to 0x32 their help lines ("Flexible: switch between attack and recovery depending on the situation.", "Attack: focus on attack. Do not recover.", "Defense: priority on recovery. Do not use Anima." and "Player controlled."). `battleStrategyPadStep` stores the chosen value in the stat word of both owners. The assert that names `animaLv` in the same function checks the mode of the acting unit, which is a separate value.

`battleStrategyMenuBuild` hands the record to `mainSelectEntry` in `src/main/hudSequence.c`, which calls `esChoicePanelBind`, and then arms pack mode 7 with `packSetModeAndArm(7)`. `esChoicePanelBind` stores the record pointer and both selectors in the HUD registry (+0x11678 to +0x11680) and copies the two chosen values into the record. The test screen of `src/main/battleHudBench.c` calls it as well.

`esChoicePanelLayout` lays the panel out from the bound record. It is called by layout mode 10 of `hudPanels.c` after `njPlaneSetCurrentOffset` has stored the panel position (`gEsChoicePanelPosition`, 0x30 and 0xA5, which is x 48 and y 165).

1. It counts the active rows (0, 1 or 2) into the registry word +0x11690.
2. The background box gets the position and a size of 416 by 118.
3. The row bar (plane slot 4) gets the size 410 by 22 and moves to (x + 3, row y of the selected row). The row y values are 202 for the first row (`gEsChoiceRowY`, 0xCA) and 246 for the second (the next word, `gEsChoiceSecondRowY`, 0xF6). The table is declared with one entry and read with an index of 0 or 1, so the second row reads the word that follows it.
4. The two name strings go to (x + 16, row y − 22), grey 101, with the E.S. names as text.
5. The two choice strings go to (x + 208, row y), centred (flags 0x88C), grey 101, with the text of the current choice. The second text of the choice (`picks`) is stored in the registry entries 0 and 1.

`esChoicePanelDraw` draws it every frame:

1. The box, and three row lines at y + 15 + 22 × n for n = 1 to 3, inset by 3 pixels.
2. The row bar with `njPlaneDrawRectTwoColors`, its level set to `sineWaveFastGet() + 42`. `sineWaveFastGet` (`src/main/sineWaves.c`) is a sine of period 32 frames between 0 and 32, so the bar pulses between 42 and 74.
3. Label 16 at (x + 8, y + 3).
4. For each active row, the arrows, in the colour 72, 72, 128 with the same pulse as opacity. A left arrow at x + 100 appears when the selector is above 0, and a right arrow at x + width − 116 when it is below 3. The arrows are a 16-pixel font sprite drawn by `fontDrawRotatedSpriteU143` with two different corner rotations.
5. The name and choice strings of each active row.

The data path is shown below.

```mermaid
flowchart TD
    RB["robo_menu.c<br/>battleStrategyMenuBuild"] -->|"EsChoiceEntry<br/>names, 4 choices, selectors"| MS["hudSequence.c<br/>mainSelectEntry"]
    MS --> BIND["esChoicePanelBind<br/>registry +0x11678..+0x11680"]
    RB --> ARM["packSetModeAndArm(7)"]
    ARM --> L10["hudPanels.c layout mode 10"]
    L10 --> OFF["njPlaneSetCurrentOffset(48, 165)"]
    L10 --> REF["esChoicePanelLayout<br/>box, row bar, 4 strings"]
    BIND --> REF
    REF --> DRAW["esChoicePanelDraw every frame<br/>pulse, arrows, strings"]
```

### Small functions of the file

| Function | What it does | Callers |
| --- | --- | --- |
| `njPlaneSetCurrentOffset(x, y)` | Stores the panel position in the registry (+0x11670) | `hudPanels.c` |
| `njStateNoOp` | Does nothing | `hudPanels.c` |
| `esChoicePanelUnbind` | Clears 0x20 bytes from registry +0x11670: the panel position, the bound record, both selectors and the following words. Its static array `sEsChoicePanelState` is declared 12 bytes long, but the clear covers 32 | none |
| `esChoiceGetWord(i)` | Returns word i from registry +0x1167C, which starts at the first selector | none |
| `esChoiceIsRowTwo` | Returns 1 when the registry word +0x11694 (the selected row) is 2 | none |

The file also defines the data that follows the registry: `mrPackModeBActive[3]` (0x005E2584), the effect pool `gEffectPool[8]` (0x005E2590, 0xE40 bytes per record), the banner block `gActionBannerPlanes`, `gActionBannerIconBytes`, `gActionBannerColour` and the two row y words. Except for the banner, those belong to `src/main/hudPanels.c`.

## The hit and damage readout

### What it shows

`src/main/digitReadout.c` draws a readout at the left edge of the battle screen that sums up the attack in progress. It has up to three rows, each on a dark band of 196 by 19 pixels with a caption from the battle label table:

| Row | Shown while | Caption | Content |
| --- | --- | --- | --- |
| Count row | a count of 2 or more is set, E.S. layout only | label 14, colour 70, 71, 133 | One number in 24-pixel digits, tinted 197, 126, 126 |
| Pair row | `hitReadoutPairDigitsSet` received two non-negative numbers | label 50, colour 70, 71, 133 | Two numbers in 24-pixel digits with the separator glyph 0x8A between them, tinted 160, 197, 160 |
| Total row | a total was submitted | label 15, colour 72, 119, 114 | Up to six large digits (cells 43 to 52) |

The ordinary battle feeds it from `src/ov02/actionSession.c`: after each hit of an attack the session adds the result to a running total and counts the hits, then calls `comboTotalSet(|total|, hits, negative)` in `src/main/submitWrappers.c`. The total row then shows the damage done so far by the attack. The E.S. battle feeds it from `src/ov02/robo_menu.c` through the forwarders `hitReadoutShowTotal`, `hitReadoutSetPair` and `hitReadoutSetTotal` of `src/main/esEnGauge.c` (see [Forwarders](#forwarders)). `battleActorDamageNumberSubmit` there calls `hitReadoutSetPair(rate − limit, limit)`, so the pair row shows the part of a value above a limit and the limit itself. The caller `roboAttackSeqDamageHit` (`src/ov02/robo_attackseq_state.c`) passes the result of the target and its chain bonus. `calcDmg` (`src/ov02/calc_hit.c`) computes the bonus as the damage times (5 × chain − 5) percent, with the chain clamped to 20, and adds it to the damage. The chain is the hit counter at +0x240 of the attacking E.S., which `roboAttackSeqApplyHit` raises by one per hit and restarts at 1 for a hit with flag 0x200. The pair row therefore shows the damage without the bonus and the chain bonus under the caption DAMAGE (entry 50 of `njBtlText.bin`), the count row the chain under HITS (entry 14) and the total row the sum under TOTAL (entry 15).

The total colour comes from the last argument of the submit:

| Value | Digit tint | Set by |
| --- | --- | --- |
| 1 | 68, 203, 68, green | `actionSession.c` when the running total is negative, which is healing |
| 2 | 68, 203, 183, teal | no caller passes it |
| other | 196, 196, 196, light grey | damage, and every E.S. submit |

### The state block

The readout state is `gHitReadoutState` at 0x005EA640, 0x550 bytes. The struct is `HitReadoutState`.

| Offset | Field | Meaning |
| --- | --- | --- |
| +0x000 | `countX`, `countY` | Position of the count row (x slides in) |
| +0x010 | `pairX`, `pairY` | Position of the pair row |
| +0x020 | `totalX`, `totalY` | Position of the total row |
| +0x030 | `digitPositions[6][2]` | Position of each total digit |
| +0x060 | `planes[6]` | The six digit planes, 0xC0 bytes each |
| +0x4E0 | `digitOpacity[6]` | Opacity of each digit |
| +0x4F8 | `totalOpacity` | Opacity of the total row |
| +0x4FC | `totalFrames` | Frame counter of the total row |
| +0x500 | `colourKind` | Colour kind of the total |
| +0x504 | `totalVisible` | Total row visible |
| +0x508 | `countOpacity` | Opacity of the count row |
| +0x50C | `countFrames` | Frame counter of the count row |
| +0x510 | `countVisible` | Count row visible |
| +0x514 | `pairOpacity` | Opacity of the pair row |
| +0x518 | `pairFrames` | Frame counter of the pair row |
| +0x51C | `pairVisible` | Pair row visible |
| +0x520 | `digitFrames` | Frame counter of the digits |
| +0x524 | `pairFirst` | First number of the pair row |
| +0x528 | `pairFirstDigits` | Digit count of the first number, 1 to 6 |
| +0x52C | `pairSecond` | Second number of the pair row |
| +0x530 | `count` | The count shown in the count row |
| +0x534 | `digitCount` | Number of total digits |
| +0x538 | `shown` | The readout is shown |
| +0x53C | `digits[6]` | The total digits, most significant first |
| +0x542 | `layout` | Layout: 0 for the ordinary battle, 1 for the E.S. battle |

The positions come from `gHitReadoutLayout` (0x00402680), 14 words: {0, 282, 0, 312, 0, 342, 95, 278, 89, 308, 89, 334, 24, 24}. In the E.S. layout the count row is at y 282, the pair row at 312 and the total row at 342. In the ordinary layout only the total row is used, at y 342. The count number is anchored at (119, 280), the pair numbers at (109, 310), and the total digits at x 89 + 20 × i and y 336. The last two words of the table are not read.

### The functions

- `hitReadoutInit(layout)` clears the state, stores the layout, loads the row positions and prepares the six digit planes in mode 2. `src/main/hudScene.c` calls it with 0 and `src/main/hudSequence.c` with 1.
- `hitReadoutStart` (through `hitReadoutShowTotal`) shows the total row and restarts its counter.
- `hitReadoutTotalDigitsSet(total, count, layout, colour)` splits the total into six decimal digits, drops the leading zeros (a total of 0 keeps one digit), restarts the digit counter and stores the count and colour. In the ordinary layout it also shows the total row if it was hidden. The count row is shown only when the count is 2 or more and the layout argument is not 0, so the ordinary battle never shows it.
- `hitReadoutPairDigitsSet(first, second)` (through `hitReadoutSetPair`) stores the pair. A negative number hides the pair row, otherwise the row is shown and the digits of the first number are counted to place the separator.
- `hitReadoutReset` (through `hitReadoutHide`) hides the readout and clears the digits.
- `hitReadoutUpdate` runs every frame. It is described next.
- `hitReadoutDraw` draws the rows in the order count, pair, total and restores the font state mask at the end.

### Animation

While the readout is shown, `hitReadoutUpdate` advances the frame counter of every visible row and the digit counter by one per frame, each capped at 100. From those counters it derives:

- The opacity of each row: counter × 64, capped at 128, so a row appears in two frames. Its dark band uses the same value capped at 96.
- The x of each row: its base x + (counter − 2) × 10, capped at the base x. A row slides in from 20 pixels to the left.
- For digit i, with age = digit counter − i: the opacity (age − 2) × 128, clamped to 0..128, and the size 36 + max(0, 48 − 12 × age), centred on its place. Each digit appears one frame after the one before it, at 84 pixels, and shrinks by 12 pixels per frame to its final size of 36.

A new total restarts the digit counter, so the digits pop again on every hit while the rows stay where they are.

```mermaid
stateDiagram-v2
    [*] --> Hidden
    Hidden --> Total: total submitted<br/>or hitReadoutShowTotal
    Total --> Total: new total,<br/>digits pop again
    Total --> TotalAndCount: count of 2 or more<br/>E.S. layout
    Total --> WithPair: hitReadoutSetPair<br/>both numbers 0 or more
    TotalAndCount --> WithPair: hitReadoutSetPair
    WithPair --> Total: negative number
    Total --> Hidden: hitReadoutHide
    TotalAndCount --> Hidden: hitReadoutHide
    WithPair --> Hidden: hitReadoutHide
```

## Static storage of the HUD scene

Three files of this layer hold no code at all. `src/main/njPlaneStorage.c`, `src/main/mrPackPlaneState.c` and `src/main/mrPackWork.c` only define static data, and every piece of it is used by the HUD scene code in `src/main/hudPanels.c` (and, for a few offsets, by `hudBarsAndBanner.c` and `selectPanel.c` above). The pieces are separate symbols, but they lie end to end and the scene code addresses most of them as two large blocks.

The first block runs from 0x005D06A0 to 0x005D0EE0 and holds the pack planes of the scene:

| Address | Symbol | File | Size | Use |
| --- | --- | --- | --- | --- |
| 0x005D06A0 | `gMrPackStateAPlanes` | `mrPackPlaneState.c` | 88 words | Planes of the pack list in mode A |
| 0x005D0800 | `gMrPackTailWords` | `mrPackPlaneState.c` | 8 words | Words after them |
| 0x005D0820 | `gMrPackModeBPlanes` | `mrPackPlaneState.c` | 360 words | Three [sub hosts](#the-sub-host) of 0x1E0 bytes for the pack list in mode B |
| 0x005D0DC0 | `gMrPackStateAResetBlock` | `mrPackPlaneState.c` | 60 words | Reset values of mode A |
| 0x005D0EB0 | `gMrPackPendingRequests` | `njPlaneStorage.c` | 5 words | Pending pack requests |
| 0x005D0EC4 | `gStateSlotLevels` | `njPlaneStorage.c` | 7 words | Slot levels |

The second block is the HUD registry. It starts at `gNjPlaneRegistryStorage` (0x005D0EE0) and is 0x116B0 bytes long. `hudPanels.c` reads it through the views `gCommandListBRegistry`, `gCommandListBRegistryView`, `gCommandListBRegistryAlt` and `gCommandListBRegistryLocal`, and `selectPanel.c` through `NjPlaneRegistryView`. The storage symbols cut it into these slices:

```
 0x005D0EE0  +0x00000  gNjPlaneRegistryStorage  12 words    header x/y, box origin
 0x005D0F10  +0x00030  gNjPlaneBlockStorage    192 words    start of the 5 plane slots (0xC0 each)
 0x005D1210  +0x00330  gNjPlaneSpriteStorage   62960 bytes  rest of the slots, then 2 x 128 strings (0x100 each)
 0x005E0800  +0x0F920  gNjPlaneScratchStorage   2768 bytes  end of the strings
 0x005E12D0  +0x103F0  gNjPlaneWorkBuffer       3072 bytes  128 list entries of 0x18 bytes
 0x005E1ED0  +0x10FF0  gMrPackSheet               12 words  sheet box of the list
 0x005E1F00  +0x11020  gReservePanelLines  (hudBarsAndBanner.c)  4 reserve member lines, 0x190 each
 0x005E2060  +0x11180  gReservePanelHpView             (view into the lines, see above)
 0x005E2540  +0x11660  gReservePanelActiveSlots    (hudBarsAndBanner.c)  4 active flags of the lines
 0x005E2550  +0x11670  sEsChoicePanelState           (selectPanel.c) panel x/y, bound EsChoiceEntry
 0x005E255C  +0x1167C  sEsChoiceSelectors        (selectPanel.c) first and second selector ...
 0x005E2574  +0x11694  gEsChoiceSelectedRows           (selectPanel.c) selected row ...
 0x005E2584  +0x116A4  mrPackModeBActive       (selectPanel.c) 3 words
 0x005E2590  +0x116B0  gEffectPool             (selectPanel.c) next block: 8 effect records
```

`src/main/mrPackWork.c` also holds one initialised pair, `gEsChoicePanelPosition` = {0x30, 0xA5} at 0x004026D0, the position of the [choice panel of the E.S.](#the-choice-panel-of-the-es). The scene that owns all this storage is described on [Battle HUD](../game/battle-hud.md).

## Functions without callers

These functions of the layer are present in the executable, but no code in the main executable or the overlays calls them.

| File | Functions |
| --- | --- |
| `src/main/njPlane.c` | `njPlaneSetColor`, `njPlaneQueueMatrixRows`, `njPlaneSetClampedRange`, `njPlaneDrawRangeGauge` |
| `src/main/njPlaneTint.c` | `gifPairsWriteStaged` |
| `src/main/njString.c` | `njStringTextTooWide`, `njStringSetAlphaB`, `njStringSetTintB`, `njStringSetFirstVisibleLine` |
| `src/main/planeHost.c` | `linedPanelGetWidth`, `njPlaneSetTintInt` |
| `src/main/subHost.c` | `subHostSetColor`, `subHostSetStyleFlags` |
| `src/main/damageNumbers.c` | `damageNumbersDebugPrint`, `damageNumberGroupPositionGet` |
| `src/main/selectPanel.c` | `esChoiceGetWord`, `esChoiceIsRowTwo`, `esChoicePanelUnbind` |

## Related pages

- [Battle HUD](../game/battle-hud.md) owns the scenes that place and drive every widget of this page.
- [Fonts and text](fonts-and-text.md) owns the font queue, the font texture and the print calls that the strings and the framed boxes use.
- [UI windows](ui-windows.md) owns the windows that use the window API of the strings.
- [Rendering](../architecture/rendering.md) owns the direct GS queue and the frame loop.
- [Battle](../game/battle.md), [Battle engine](../game/battle-engine.md), [E.S. battle](../game/es-battle.md) and [E.S. battle commands](../game/es-battle-commands.md) own the values that the damage numbers, the readout, the EP gauge and the choice panel show.
- [The Data mode and the Database viewers](../game/database-viewer.md), [The Database and the Segment File](../game/database-and-segment-file.md), [Field](../game/field.md), [Cutscenes](../scripting/cutscenes.md) and [Debug tools](../game/debug-tools.md) own the other screens that draw planes and strings.
- [Math](math.md) owns `xglSin` and the vector helpers.
