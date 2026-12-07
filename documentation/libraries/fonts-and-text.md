# Fonts and text drawing

Every letter on the screen of Xenosaga Episode III is put there by one of two drawing systems. The first is the **font module** `xglFont` of the xgl system library. It keeps a queue of text records, reads control codes and `$` commands inside the strings, and turns every character into a textured sprite taken from a font texture file. Dialogue, window text, menu labels, help lines and the developer overlays all go through it.

The second system is a set of 2D drawers that work directly on the **direct queue**, the list of GS register writes of the current frame. They cut small pictures from one 8-bit menu atlas texture and draw digits, capital letters, gauges, bars, window frames, button pictures, character portraits and the cells of the skill board. Their file names begin with `xglFont` or `font`, which is the reason they belong to this page, but most of them draw pictures and not text.

Above both systems sit the layers that produce the strings: the message windows of [ui-windows.md](ui-windows.md), the 2D string layer of [nj.md](nj.md) and the menu screens. They write their own tags into a string and hand the result to `xglFontPrint`. This page follows a string from its bytes to the GS packet and then describes the picture drawers.

[← Back to the overview](../README.md)

## Contents

- [Files](#files)
- [The layers of text drawing](#the-layers-of-text-drawing)
- [Character encoding](#character-encoding)
- [The font texture](#the-font-texture)
- [The font state](#the-font-state)
- [The print queue](#the-print-queue)
- [Control codes](#control-codes)
- [Inline commands](#inline-commands)
- [Drawing one glyph](#drawing-one-glyph)
- [The marks and the number codes](#the-marks-and-the-number-codes)
- [The flush](#the-flush)
- [Wrapping and measuring text](#wrapping-and-measuring-text)
- [Escape helpers and the colour scales](#escape-helpers-and-the-colour-scales)
- [Button tags](#button-tags)
- [The direct queue primitives](#the-direct-queue-primitives)
- [The menu atlas](#the-menu-atlas)
- [Letters and digits](#letters-and-digits)
- [Gauges and bars](#gauges-and-bars)
- [Cell and icon drawers](#cell-and-icon-drawers)
- [Portrait cells](#portrait-cells)
- [The skill board](#the-skill-board)
- [Measuring text for text steps](#measuring-text-for-text-steps)
- [The nj string layer](#the-nj-string-layer)
- [Users of the drawers](#users-of-the-drawers)
- [All escapes at a glance](#all-escapes-at-a-glance)

## Files

| File | Contents |
| --- | --- |
| `src/main/xgl_font.c` | The font module: font state, print queue, `xglFontPrint` family, printf expansion, control codes, `$` inline commands, ruby text, glyph lookup, proportional widths, glyph and mark sprites, the flush, font file loading, the tables of the module |
| `include/main/xgl_font.h`, `include/main/xgl_font_codes.h` | Public functions of the font module, the draw cursor `FontDrawCursor` with its glyph and mark packets, and the opcode, config and style constants |
| `src/main/xglFontEscape.c` | Colour scaling helpers and the functions that print one escape sequence (colour, scale, shadow, outline, blend, title) at the origin |
| `include/main/xglFontEscape.h` | Prototypes of the escape helpers |
| `src/main/xglFontQueue.c` | Atlas pictures drawn through the direct queue: the cursor sprite, the level gauge, the frame caps, the red and blue bars, the shade sprite and the highlight panel |
| `include/main/xglFontQueue.h` | Prototypes of those drawers |
| `src/main/xglFontDraw.c` | Texture binding of the menu atlas, glyph rectangles, the row of button pictures, the capital-letter and digit drawers with their right-aligned and unsigned variants |
| `include/main/xglFontDraw.h` | Prototypes of those drawers and the `GlyphRect` record |
| `src/main/fontQueue.c` | The 2D primitive layer of the direct queue: colour state, depth test, scissor, lines, sprites, gradient rectangles, frames, the colour and alpha scales, the depth index, button escape expansion, the titled text printer |
| `include/main/fontQueue.h` | Prototypes, `FontRect`, `ScreenPoint` and the `CELL_GS_X` family of coordinate macros |
| `src/main/fontSprite.c` | Fixed pictures of the atlas: cells of 16 and 30 texels, 16 and 17 pixel sprites, the panel frame, the rotated quads and the rotated squares |
| `include/main/fontSprite.h` | Prototypes of those drawers |
| `src/main/portraitCell.c` | Portrait cells of the atlas, with the tables that map a character code to a cell, a palette and a crop |
| `include/main/portraitCell.h` | Prototypes of the portrait drawers |
| `src/main/skillBoardDraw.c` | The skill board: the cell texture pass, the perspective quads of the cells, the lines between them and the spring that moves the camera |
| `src/main/fontWidth.c` | Width of a formatted string, the number of lines of a text and the widest line of a multi-line text |
| `include/main/fontWidth.h` | Prototypes of the width helpers |
| `src/main/textStepMeasure.c` | Measuring a text that has literal `\n` breaks, and a helper that marks a text step record for redraw |
| `include/main/textStepMeasure.h` | The small `TextStepRecord` view used by the second helper |

The file `src/main/njString.c` is described in [nj.md](nj.md). Its relation to the font module is covered in [The nj string layer](#the-nj-string-layer).

## The layers of text drawing

A string passes through up to three stages before it becomes pixels. A caller layer first prepares it. It cuts the string into lines or pages, replaces its own tags, and decides how much of it is visible in this frame. The prepared string is handed to `xglFontPrint` together with a screen position and a depth value. The function copies the string into the print queue and returns at once. Nothing is drawn at this point. At the end of the frame `xglFontFlush` is called from `xglFontUpdateState` in `src/main/xgl_render.c`. It walks the queue, interprets every byte and adds one textured sprite per glyph to the current VIF1 packet. Several screens also call `xglFontFlush` themselves, for example when a window has to appear below something that is drawn later.

The 2D drawers of the second system do not use the queue. They append GS register writes to the direct queue at the moment they are called. A window therefore draws its frame, then queues its text, and the text appears on top when the queue is flushed because it carries a larger depth value.

```mermaid
flowchart TB
    subgraph CALLERS["Caller layers"]
        MSG["Message windows<br/>textPacketWrite.c, textStep.c"]
        NJ["nj strings<br/>njString.c"]
        MENU["Menu screens<br/>menuStatusWindows.c, helpLine.c"]
        DBG["Developer overlays<br/>xglFontDebugPrintf"]
    end
    subgraph FONT["Font module, xgl_font.c"]
        Q["Print queue<br/>0x244C bytes"]
        FL["xglFontFlush<br/>xglFontFlushCore"]
        SUB["xglFontFlushSub<br/>one sprite per glyph"]
    end
    subgraph TWOD["2D drawers"]
        DQ["Direct queue<br/>fontQueue.c"]
        ATLAS["Atlas pictures<br/>xglFontDraw.c, xglFontQueue.c,<br/>fontSprite.c, portraitCell.c"]
        BOARD["Skill board<br/>skillBoardDraw.c"]
    end
    PK["Current VIF1 packet"]
    MSG --> Q
    NJ --> Q
    MENU --> Q
    DBG --> Q
    MENU --> ATLAS
    MENU --> DQ
    ATLAS --> DQ
    BOARD --> DQ
    Q --> FL --> SUB --> PK
    DQ --> PK
```

The message windows are described in [ui-windows.md](ui-windows.md). The packet and GS side is covered by [rendering.md](../architecture/rendering.md) and the rest of the xgl library by [xgl.md](xgl.md). The menus that use the picture drawers are described in [main-menu.md](../game/main-menu.md) and [party-and-growth.md](../game/party-and-growth.md).

## Character encoding

### EUC-JP

The strings of the game are in **EUC-JP**. The file names that survive in assertion strings end in `.euc.c`, for example `TiMtnBlend.euc.c` and `TiDynamicsColl.euc.c`, and the font code is organised around the EUC rows. A byte below 0x80 is plain ASCII. A character of the Japanese set JIS X 0208 takes two bytes, both from 0xA1 to 0xFE. The first byte selects a row and the second a column of the 94 by 94 grid. The strings of the North American release are mostly ASCII, and a few symbols are written as EUC pairs. The button symbols used in message tags are the pairs `A1 FB` (circle), `A1 DF` (cross), `A2 A2` (square) and `A2 A4` (triangle). The message packet writer and the nj string layer both test for these four pairs after a `<` character, see [ui-windows.md](ui-windows.md).

The font module does not treat every high byte as the first byte of a pair. The function `xglFontIsTextureGlyphCode(row, column)` decides. It answers yes only for the pairs of the table below, and only when the second byte is not zero.

| First byte | Second byte | Characters |
| --- | --- | --- |
| 0xA4 | any | the hiragana row |
| 0xA6 | any | the Greek row |
| 0xA1 | 0xBD, 0xDA, 0xDB, 0xDF, 0xEE, 0xF9, 0xFA, 0xFB, 0xFC | nine symbols of the first symbol row |
| 0xA2 | 0xA2 to 0xA6, 0xAA to 0xAD, 0xF6 | ten symbols of the second symbol row |
| 0xA3 | 0xB0 to 0xB9 | the full-width digits |
| 0xAD | 0xB5 to 0xB7 | three special characters of the NEC row |

Every other byte of 0x80 and above is a **single-byte character**. The font gives it the code 0xA9xx with `xx = byte + 0x80` (the sum wraps to 0x00 to 0x7F). The glyph lookup turns the row 0xA9 into the glyph index `256 + xx`. Single bytes from 0x80 to 0xFF therefore select the glyphs 256 to 383 directly.

The same test is used by every function that steps over a string: the drawing code, the width functions and `xglFontCopyTextUnit`. Wrapping, measuring and drawing therefore agree on where a character ends.

```mermaid
flowchart TD
    B["Next byte b"] --> C0{"b is '$' ?"}
    C0 -->|"yes, command parses"| INL["Inline command<br/>xglFontInlineCommand"]
    C0 -->|"no, or the command failed"| C1{"b below 0x20 ?"}
    C1 -->|yes| CTL["Control code<br/>with operand bytes"]
    C1 -->|no| C2{"b below 0x80 ?"}
    C2 -->|yes| C3{"wide ASCII style set ?"}
    C3 -->|yes| A2E["asciiEucTable lookup<br/>gives an EUC code"]
    C3 -->|no| SMALL["8x8 mark of the code<br/>drawn 16 pixels wide"]
    C2 -->|no| C4{"xglFontIsTextureGlyphCode<br/>(b, next byte) ?"}
    C4 -->|yes| TWO["Two-byte code<br/>b, next byte"]
    C4 -->|no| ONE["Single-byte code<br/>0xA9, b + 0x80"]
    A2E --> IDX["xglFontGetGlyphIndex"]
    TWO --> IDX
    ONE --> IDX
    IDX --> SPR["Glyph sprite<br/>20x24 image"]
```

### The ASCII to EUC table

An ASCII byte is drawn in one of two ways. Without the **wide ASCII** style the byte is drawn as a small 8 by 8 mark, enlarged to 16 pixels. This is the look of the developer overlays. With the style set, `xglFontCharToEuc` converts the byte through `asciiEucTable` (128 entries of 16 bits) to a full-width EUC code, and the character is drawn from the large glyph images like any other character. Message text sets the style with the control code 25 or with `$han1;`. A byte below 0x20 converts to the full-width space `A1A1` (the function checks for it itself, the first 32 entries of the table hold other values and are never used).

| ASCII | EUC code | ASCII | EUC code | ASCII | EUC code |
| --- | --- | --- | --- | --- | --- |
| space | `A1A1` | `0` to `9` | `A3B0` to `A3B9` | `A` to `Z` | `A3C1` to `A3DA` |
| `a` to `z` | `A3E1` to `A3FA` | `!` | `A1AA` | `"` | `A1C9` |
| `#` | `A1F4` | `$` | `A1F0` | `%` | `A1F3` |
| `&` | `A1F5` | `'` | `A1C7` | `(` | `A1CA` |
| `)` | `A1CB` | `*` | `A1F6` | `+` | `A1DC` |
| `,` | `A1A4` | `-` | `A1DD` | `.` | `A1A5` |
| `/` | `A1BF` | `:` | `A1A7` | `;` | `A1A8` |
| `<` | `A1E3` | `=` | `A1E1` | `>` | `A1E4` |
| `?` | `A1A9` | `@` | `A1F7` | `[` | `A1CE` |
| `\` | `A1EF` | `]` | `A1CF` | `^` | `A1B0` |
| `_` | `A1B2` | `` ` `` | `A1C6` | `{` | `A1D0` |
| `\|` | `A1C3` | `}` | `A1D1` | `~` | `A1C1` |
| 0x7F | `A1A1` | | | | |

The strings of the game are measured and drawn byte by byte, so one ASCII byte always gives one character.

## The font texture

### Font files and loading

The font module has two font files per language, `font0.bin` and `font1.bin`. Only one of them is in memory at a time. The path is the template `mnu\xx\font0.bin` held in `xglFontTexturePath`. `xglFontLoad(fontIndex, notify)` writes the language code of the running game into the two characters `xx` at offset 4 (through `xglGetLanguageCode`) and the digit of the requested font at offset 0xB. It then reads the file into the font buffer with `xglCdReadFile`, expands the 1-bit plane of the file (see [The marks and the number codes](#the-marks-and-the-number-codes)) and returns the font that was selected before. A negative index only reports the current selection. With the callback `CD_NOTIFY_CURRENT` (0) the read is made in blocking mode with the dummy callback, any other callback is passed through with the asynchronous read mode. Every caller in the game passes 0, so every font load blocks until the file is in memory.

`xglFontInitial` runs once from `src/main/control_entry.c` during start-up. It sets the buffer pointer, loads font 1 in blocking mode, empties the queue and sets the defaults: line height 24, default glyph width 4, depth test on, no spacing, no proportional mode, no slant, no wrap, compact scale 16 by 16 and a ruby offset of 2. The flags word starts with only the scale bit (0x10) set.

Other callers select a font by index. The event viewers (`src/main/EventViewer.c`, `src/main/NarrEv.c`) and the movie player (`src/main/game_movie.c`) select font 0 when they start and font 1 when they leave. The clock screen, the title overlay (`src/ov01/title.c`) and the debug test menu select font 1. The two files hold the same drawable glyphs. They differ only in their kanji images (thin strokes in `font0.bin`, thick strokes in `font1.bin`), and no kanji can be reached by the text of this release, so the choice of the font changes nothing on screen (see [Text and fonts](../formats/text-and-fonts.md)).

### Layout of a font file

The offsets below are the ones the code reads from the buffer that `texture_buffer` points to.

| Offset | Size | Contents |
| --- | --- | --- |
| 0x00000 | 1024 images of 0x1E0 bytes | Glyph images. Each image is 20 by 24 texels at 8 bits and is sent to the GS as 30 quadwords |
| 0x78000 | 2 bytes per glyph | The glyph span table: first and last used column of every glyph |
| 0x78400 | 0x800 bytes | The 1-bit plane of the 8 by 8 marks |

The drawing code addresses a glyph image as `buffer + (code & 0x3FF) * 0x1E0`. The two bits 10 and 11 of the glyph code select one of four colour tables. The GS palette address is `0x3FC0 + ((code & 0xC00) >> 8)`, which gives the four values 0x3FC0, 0x3FC4, 0x3FC8 and 0x3FCC. Glyph codes that agree in their low ten bits therefore share an image and differ in the palette. A data block at offset 0x1A0 of the file is sent eight times in a row when the font packet is built (see [The flush](#the-flush)). In both font files these 128 bytes are zero, so the eight copies clear the area that the glyphs are uploaded to.

The buffer is `fontTextureBuffer` at 0x007EA380, directly after the font state. `xglFontInitial` stores its address in `texture_buffer`. The code addresses it as one block of 0x78C00 bytes, the whole font file, so the memory after the label up to that size belongs to the font as well.

### Glyph indexes

`xglFontGetGlyphIndex(row, column)` turns an EUC pair into a glyph index. The numbers below are the results of the function.

| Row | Glyph index | Contents |
| --- | --- | --- |
| 0xA1 | column - 0xA1 (0 to 93) | Symbols. The bit 0x1000 is added for the columns 0xB9, 0xBC and every column from 0xF9 |
| 0xA2 | 93 + 0x1000 + (column & 0xF) for columns 0xA0 to 0xAF, 108 + (column & 0xF) for 0xE0 to 0xEF, 117 + (column & 0xF) for 0xF0 to 0xFF | More symbols. Other columns give 0x7F |
| 0xA3 | 128 + (column & 0xF) for 0xA0 to 0xBF, 137 + (column & 0x1F) for 0xC0 to 0xDF, 163 + (column & 0x1F) for 0xE0 to 0xFF | Full-width digits and letters |
| 0xA4 | column + 31 | Hiragana in the Japanese layout, from 192. In the font files of this release the images 192 to 196 hold ä, é, ê, Ä and ®, and the rest of the row is empty |
| 0xA5 | column + 127 | Katakana in the Japanese layout, from 288. These indexes fall into the single-byte block here, so they show accented letters |
| 0xA6 | 383 + (column & 0x1F) below 0xC0, 407 + (column & 0x1F) from 0xC0 | Greek |
| 0xA7 | column + 271 below 0xD0, column + 256 from 0xD0 | Cyrillic |
| 0xA8 | column + 351 | Box drawing |
| 0xA9 | column + 256 | The single-byte block, indexes 256 to 383 for the codes 0x80 to 0xFF |
| 0xAD | column + 383 | NEC special characters |
| 0xB0 to 0xCF | 0x400 + (row - 0xB0) * 94 + (column - 0xA1) | Level 1 kanji. No pair of these rows passes `xglFontIsTextureGlyphCode`, so text never reaches the kanji images |
| 0xD0 and above | the position in a pair table plus 3989 | A short list of pairs, see below |

Every other row gives the index 0x7F (`FONT_GLYPH_NONE`). For rows from 0xD0 the function searches a table of byte pairs that ends with a zero first byte. `xglFontPairTablePlain` holds 24 pairs and `xglFontPairTableFlagged` holds 100. The byte `xglFontPairTableSelect[0]` picks the table, zero selects the plain one. That byte is the `font_selection` field of the font state (offset 0x06), so the table follows the loaded font. Font 0 uses the plain table of 24 pairs. Font 1, and the value 0xFF before the first load, use the flagged table of 100 pairs. The result is the position of the pair in the table plus 3989. The bit 0x1000 of an index is removed by every function that uses the index as a position (the image index is masked to ten bits and the proportional lookup masks 0xFFF), so it has no effect on the picture.

### Proportional widths

The glyphs below index 0x180 (384) have proportional bounds. All others advance by the fixed `FONT_GLYPH_ADVANCE` of 19 pixels. `xglFontGetGlyphWidth(glyph, &leftBound)` returns the drawn width and the left bound in 1/16 texel units.

1. When `proportional_mode` is set, the glyph is a fixed cell. With `half = proportional_mode / 2` (5 when that is 0) the cell spans the columns `11 - half` to `10 + half`. The width is `2 * half`.
2. Glyph 0, the blank, has the width `glyph_default_width + 1` and the left bound 0.
3. Any other glyph reads its span from the table at offset 0x78000. The low byte is the first column and the high byte the last column. The function takes one off the first column when it is not 0 and adds one to the last column, so every glyph keeps a margin of one texel on each side. The width is `last - first + 1`.

The images for proportional drawing sit 0x240 images further on. A proportional glyph of index `n` is drawn from image `n + 0x240`, from the left bound for the width of the span, over the full 24 rows (`0x180` in 1/16 units). Fixed glyphs are drawn from the image `n` itself, for 0x130 (19 pixels) of its 20 columns.

### Compact glyphs

The compact mode is used by the ruby annotations. It maps the glyph through `xglFontGetProportionalSize` to a glyph between 192 and 383 and draws the top 12 rows (`0xC0`) of image `n + 0x240`. The mapping returns the glyph itself for indexes 192 to 383. It gives 0 for 0, 382 for 5, 381 for 27 and 60, `n + 147` for 128 to 140 (the full-width digits and the first letters, which land on 275 to 287) and 383 for everything else.

## The font state

All state of the module is one structure at address `0x007E7E00` of the executable, 0x2580 bytes long. The queue sits at its end. A second declaration of the same memory, `fontStateFromWindow` (type `FontStateFromWindow`), starts 0x0C bytes into it at 0x007E7E0C and is used by some of the print functions. Its field `stored_value` lies at offset 0x10 of that view, which is `debug_prefix` at offset 0x1C of the state. The table gives the fields of `FontStateQueue`.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x00 | pointer | `texture_buffer` | The font file buffer |
| 0x04 | u16 | `fontFlags` | Bit 0x02 debug print on, bit 0x10 scaled glyphs may use the bilinear filter, bit 0x80 the mark plane must be sent again |
| 0x06 | u8 | `font_selection` | Index of the loaded font, 0xFF before the first load |
| 0x08 | u16 | `glyph_upload_count` | Glyph images sent in the current flush |
| 0x0C | u8 | `default_width` | Line height in pixels, used by the line break. 24 by default |
| 0x0D | s8 | `character_spacing` | Added to every glyph advance |
| 0x0E | u16 | `wrap_width` | Width at which a space starts a new line, 0 for no wrap |
| 0x10 | u8 | `glyph_default_width` | Width of the blank glyph, 4 by default |
| 0x11 | u8 | `text_mode` | Style bits used by the width functions: 1 proportional, 2 wide ASCII |
| 0x12 | u8 | `proportional_mode` | Fixed cell width, 0 for real proportional widths |
| 0x13 | u8 | `horizontal_shift` | Slant of the glyphs in pixels |
| 0x14 | u8 | `depth_test` | Nonzero tests the depth buffer |
| 0x1C | u32 | `debug_prefix` | Address of a text that starts every debug line, 0 for none |
| 0x20 | pointer | `ruby_base` | Start of the base text of the current ruby annotation |
| 0x24 | u16 | `ruby_advance` | Distance from the end of the annotation to the end of its base text |
| 0x26 | u16 | `ruby_offset_y` | Extra rise of an annotation, 2 by default |
| 0x28 | s8, s8 | `compact_width`, `compact_height` | Compact glyph scale, also read as one halfword `default_scale` |
| 0x30 | 256 bytes | `word_buffer` | Scratch copy of one word for the width functions |
| 0x130 | pointer | `queue_cursor` | Write position in the queue |
| 0x134 | 0x244C bytes | `queue` | The queued text, records separated by zero bytes |

The state and the font file buffer sit next to each other in memory.

```text
0x007E7E00  +------------------------------------------+
            | FontStateQueue header (0x00 to 0x2F)     |  texture_buffer, fontFlags, line height ...
0x007E7E0C  |   fontStateFromWindow view starts here   |
0x007E7E30  | word_buffer, 256 bytes                   |
0x007E7F30  | queue_cursor                             |
0x007E7F34  | queue, 0x244C bytes                      |
0x007EA380  +------------------------------------------+
            | fontTextureBuffer, the font file         |  0x78C00 bytes are addressed
            +------------------------------------------+
```

The module also keeps the flags of `FontDrawCursor` for the duration of one flush. This structure lives in the scratchpad at `0x70000000` and holds the pen position, depth, colour, effect, scale and the packet that glyphs are built in. Its fields are described where they are used below.

## The print queue

### Records

The queue is a byte buffer of text records. Each record starts with a position command, followed by the text bytes and a zero byte. After the last record the buffer ends with another zero, which the flush reads as an empty record. `xglFontBufferReset` puts the write cursor back to the start, clears `text_mode` and clears `debug_prefix`. The flush calls it at its end, so a debug prefix holds for one frame only and the code that wants it sets it again every frame (the debug test menu does so at the top of its loop). The code does not check the capacity of 0x244C bytes.

The functions that add records are these.

| Function | Effect |
| --- | --- |
| `xglFontPrint(x, y, depth, text)` | Appends a position command and a copy of `text` |
| `xglFontPrintf(x, y, depth, args)` | Appends a position command and the expansion of a printf-style argument list |
| `xglFontPrintDirect(text)` | Appends a copy of `text` with no position, so it continues the previous record |
| `xglFontPrintExtFunc(ot, function, argument)` | Appends a callback command, see [Control codes](#control-codes) |
| `xglFontDebugPrintf(x, y, format, ...)` | Debug print with a variable argument list |
| `xglFontDebugPrefixSet(text)` | Sets `debug_prefix`, the text that `xglFontDebugPrintf` puts in front of every debug line |

The position command is 9 bytes long. The third parameter of `xglFontPrint`, called the colour in the prototypes, is really the depth of the text. It is written into the depth field of the command.

| Byte | Content |
| --- | --- |
| 0 | `FONT_OP_POSITION` (8) |
| 1 | Flags 0x07, which means x, y and depth follow |
| 2 to 3 | x, high byte first |
| 4 to 5 | y, high byte first |
| 6 to 8 | Depth, high byte first |

Control codes inside the copied text are copied together with their operand bytes. The size of each code comes from `spcode_0` and `xglFontGetSPcodeSize`. Every other byte is copied as it is.

```mermaid
sequenceDiagram
    participant C as Caller
    participant P as xglFontPrint
    participant Q as Print queue
    participant F as xglFontFlush
    participant G as Current VIF1 packet
    C->>P: x, y, depth, text
    P->>Q: position command 8 (9 bytes)
    P->>Q: text bytes with control codes
    P->>Q: zero byte
    C->>P: more calls during the frame
    P->>Q: more records
    Note over C,Q: Nothing is drawn yet
    F->>Q: read records one by one
    F->>G: state packets, glyph images, sprites
    F->>Q: reset the write cursor
```

### Formatted printing

`xglFontPrintSub` expands a printf-style record. The argument list is an array of 64-bit words, the first one is the format pointer. Each `%` sequence consumes one word.

| Conversion | Result in the queue |
| --- | --- |
| `%d`, `%x`, `%b` | A 7-byte `FONT_OP_NUMBER` record. The radix is 10, 16 or 2. A decimal field width gives the number of digits, 1 when it is absent |
| `%f` | A `FONT_OP_NUMBER` record with the radix byte 0xFF, holding the 32-bit float converted from the double argument |
| `%s` | The bytes of the string argument, copied without conversion |
| `%c` | The character as one byte |
| `%$`, `%%` | A literal `$` or `%` |

The `NUMBER` record is the opcode, the radix, the digit count minus one and the four bytes of the value, high byte first. Other conversion letters are dropped. The drawing of these records is described in [The marks and the number codes](#the-marks-and-the-number-codes).

### Debug printing

`xglFontDebugPrintf` does nothing unless bit 0x02 of `fontFlags` is set. Fifty-nine calls in 14 source files use it for developer overlays, among them the channel table of `src/main/channelTableDebug.c`, the pad menu of `src/main/debugPadMenu.c`, the debug labels of the map units in `src/main/rg_dispmodel.c`, the read queue of `src/main/xglCdReadQueue.c` and the debug menus of `src/main/debugMenus.c`. When the bit is set, the function sets bit 0x80 (which makes the next flush send the mark plane again), copies the format and the next 31 argument words into a local list, and appends a position command at `(2x, 2y)` with the depth 0xFFFFFF, so that debug text is drawn in front of everything. It then writes either an include command for the debug prefix or a reset code, and expands the format.

No function of the game sets bit 0x02. `xglFontSetFlags` clears it on every call. Its only caller, the frame loop of `src/ov04/minigame_main.c`, also masks it off itself (`xglFontGetFlags() & 0xFFFD`) every frame while one of the two master codes of the minigame is active. The main menu (`src/main/mainMenu.c`) opens one gated entry of its main page when a record is loaded and either this flag or bit 0x2 of the roster unlock flags is set. The flag can only be set from outside the code, for example by a debug tool that writes the flags word.

The debug menus use the prefix to give every line one look. `xglFontDebugPrefixReset` in `src/main/debugPadMenu.c` sets the text `$shadow+1,+1,000000;$bg3;$colc0c0c0;` followed by the codes 25 3 (proportional and wide ASCII style) and 18 16 16 (scale 1), which gives grey text with a black shadow. The same file switches the prefix to `$colc0c0c0;` or `$col00c000;` to show a line in grey or green, and the debug test menu of `src/main/debugTestMenu.c` sets its own prefix at the top of every frame.

```mermaid
flowchart TD
    A["xglFontDebugPrintf(x, y, format, ...)"] --> B{"fontFlags bit 0x02?"}
    B -->|clear| C["Return, nothing queued"]
    B -->|set| D["Set bit 0x80<br/>mark plane sent again"]
    D --> E["Copy format and 31 argument words"]
    E --> F["Position command<br/>(2x, 2y), depth 0xFFFFFF"]
    F --> G{"debug_prefix set?"}
    G -->|yes| H["INCLUDE code 22<br/>with the prefix address"]
    G -->|no| I["RESET code 11"]
    H --> J["xglFontPrintSub expands the format"]
    I --> J
```

## Control codes

Every byte below 0x20 starts a control code. The number of operand bytes comes from the table `spcode_0`. The value 0xFF in the table means that the size depends on the data. The drawing code reads the codes in `xglFontFlushCore`.

| Code | Name | Operands | Effect |
| --- | --- | --- | --- |
| 1 to 3 | `POS_X` | 1 byte | Sets x and the line origin to `byte + code * 256 - 256` |
| 4, 5 | `POS_Y` | 1 byte | Sets y to `byte + code * 256 - 1024` |
| 6 | `DEPTH` | 3 bytes | Sets the depth, high byte first |
| 7 | `NOP` | none | Does nothing |
| 8 | `POSITION` | flags, then the parameters the flags select | See below |
| 9 | `TAB` | none | Moves x to the next multiple of 64 |
| 10 | `NEWLINE` | none | x back to the line origin, y down by the line height |
| 11 | `RESET` | none | Default effect, grey colour 0x80, no alpha mode, scale 16, alpha 0x80, clears the compact, proportional and wide ASCII styles, sends a GS packet that writes TEX1_1 = 0, TEST_1 = 0x50000 and ALPHA_1 = 0 |
| 12 | `COLOR` | 3 bytes | Red, green, blue. 0x80 is the neutral value |
| 13 | `EFFECT_MODE` | 1 byte | The value 10 is a line break. Any other value selects the effect (1 plain, 2 shadow, 3 outline, 4 bold) and sends the depth and alpha test packet |
| 14 | `EFFECT_PARAMS` | 5 bytes | Effect offset x and y, then the red, green and blue of the effect colour |
| 15 | `BLEND` | 3 bytes | The ALPHA_1 selectors, the fixed alpha value and the alpha of the text, written to the GS at once |
| 16 | `HEX_DIGITS` | 5 bytes | A digit index and a 32-bit value. Draws the index plus one lowest hexadecimal digits as marks |
| 17 | `NUMBER` | 6 bytes | Radix, digit count minus one and a 32-bit value, see below |
| 18 | `SCALE` | 2 bytes | Horizontal and vertical glyph scale in 1/16 units, then picks the texture filter |
| 19 | `EFFECT_PACKET` | 2 bytes | Writes CLAMP_1 with a horizontal and a vertical repeat region. The first byte is the horizontal mask, the second turns the vertical repeat on. The vertical mask is taken from the first byte as well, so both axes repeat with the same mask |
| 21 | `CONFIG` | length byte, then `length` bytes | A sub-command, see below |
| 22 | `INCLUDE` | 4 bytes | Address of another text, drawn at this point by a recursive call |
| 23 | `CALLBACK` | 7 bytes | A 24-bit function address and a 32-bit argument, high byte first. The function is called with the draw cursor and the argument |
| 24 | `COMPACT` | 1 byte | 1 starts compact glyphs, 0 ends them |
| 25 | `STYLE` | 1 byte | Bit 0 proportional spacing, bit 1 wide ASCII |
| 27 | `GLYPH` | 1 byte | Draws the mark with that index |

The codes 20, 26 and 28 to 31 have no operands in `spcode_0`, and the print functions copy them as single bytes. The flush has no case for them that moves past the byte: it leaves the text pointer where it is, so it reads the same code again and never ends. A string must not contain them. Code 0 ends the record.

The `POSITION` command carries a flag byte. The parameters follow in a fixed order, and each flag adds the listed number of bytes to the size of the command.

| Flag | Bytes | Parameter |
| --- | --- | --- |
| 0x01 | 2 | x, sets the line origin too |
| 0x02 | 2 | y |
| 0x04 | 3 | depth |
| 0x08 | 2 | x is added to the current x, sets the line origin too |
| 0x10 | 2 | y is added to the current y |
| 0x80 | 0 | The line origin keeps its value when x is set or added |

The `CONFIG` code is followed by the number of bytes that follow, then the sub-command number and its value.

| Sub-command | Length | Field | Meaning |
| --- | --- | --- | --- |
| 1 | 2 | `default_width` | Line height in pixels |
| 2 | 2 | `glyph_default_width` | Width of the blank glyph |
| 3 | 3 | `wrap_width` | Wrap width in pixels, two bytes, high byte first |
| 4 | 2 | `proportional_mode` | Fixed cell width |
| 5 | 2 | `horizontal_shift` | Slant in pixels |

The `CALLBACK` command is how a window draws its backdrop in the middle of its text. `xglFontPrintExtFunc` appends the command with a function address and an argument. The function receives the draw cursor, whose first member is the pointer to the current packet, and the argument. Four callers use the command. The follow slots (`src/main/keywordLabel.c`) and the scratch windows (`src/main/balloonCompositor.c`) append a function that sends a backdrop packet before their text. The movie text layer (`src/main/selectBox.c`) appends a function that sends a box with a rectangle as its argument. The title menu (`src/ov01/title.c`) appends a function that closes the open direct block, sends the background picture and opens the block again. The depth of the text, set by the position command, decides what is in front.

### Wrapping

When `wrap_width` is above 0 and the next character is a space, the flush measures the text after the space up to the next space. If the pen would then end more than `wrap_width` pixels from the line origin, the space becomes a line break and nothing is drawn for it. The wrap works on the word that follows, so it needs spaces in the text.

## Inline commands

Besides the control codes, a string can contain commands that start with `$` and end with `;`. They are text, which makes them easy to put into strings that are written by hand or built with `sprintf`. The flush tries every `$` as a command. When the command is unknown or its arguments do not parse, the function prints `[*error*:xxxx]` with the first four characters of the command and the `$` is then drawn as an ordinary character.

The command name is compared as a prefix of the text after the `$`. The table `fontInlineCommands` holds 18 commands, searched in the order below. Numbers are decimal with an optional sign, or `0x` followed by hexadecimal digits. A number ends at `;` or `,`.

| Command | Arguments | Effect |
| --- | --- | --- |
| `$axN;`, `$ayN;`, `$azN;` | one number | Sets x (and the line origin), y or the depth |
| `$rxN;`, `$ryN;` | one number | Adds the number to x or y |
| `$init;`, `$save;`, `$load;` | none | All three do the same: colour 0x80 grey, plain effect, effect offset 1 by 1, black effect colour, effect alpha 0, scale 16, alpha 0x80, ALPHA_1 selectors and fixed value 0, empty style (the low three draw flags cleared), the packet `xglFontResetPacket` (TEX1_1 = 0, TEST_1 = 0x50000, ALPHA_1 = 0), and the state defaults of `xglFontInitial` (line height 24, default width 4, no spacing, no wrap, no proportional cell, no slant, compact scale 16 by 16, depth test on, ruby offset 2). Nothing is saved or loaded |
| `$colBBGGRR;` | hexadecimal | Text colour, blue in bits 16 to 23, green in bits 8 to 15, red in bits 0 to 7 |
| `$bgN;` | one digit 0 to 3 | Selects the effect mode and sends the test packet |
| `$shadowX,Y,AABBGGRR;` | two numbers, one hexadecimal | Effect offset and effect colour with its alpha byte |
| `$alphaA,B,C,D,F,V;` | six numbers | The four selectors, the fixed value and the alpha, written to ALPHA_1 |
| `$zoomX;`, `$zoomX,Y;` | one or two numbers | Glyph scale in 1/16 units, 16 is natural size. One number sets both axes |
| `$xxN,V;` | two numbers | Writes a value into one byte or halfword of the font state, see below |
| `$rubyb;`, `$rubys;`, `$rubye;`, `$rubyzW,H;`, `$rubyyN;` | see below | Ruby annotations |
| `$prop0;`, `$prop1;` | one digit | Proportional spacing off or on |
| `$han0;`, `$han1;`, `$han2;` | one digit | Wide ASCII off, on, and a second mode |
| `$markH;` | hexadecimal | Draws the mark with that index |

The `$xx` command takes a target number and a value and writes the value straight into a field of the font state. It is the text form of the `CONFIG` code and reaches a few more fields. Target 5 is special and takes one or two numbers. It builds a CLAMP_1 packet with a repeat region for each axis (one number gives both axes the same region), with the same mask defect on the vertical axis as code 19.

| Target | Field | Offset | Meaning |
| --- | --- | --- | --- |
| 0 | `default_width` | 0x0C | Line height in pixels |
| 1 | `glyph_default_width` | 0x10 | Width of the blank glyph |
| 2 | `wrap_width` | 0x0E | Wrap width in pixels, a halfword |
| 3 | `proportional_mode` | 0x12 | Fixed cell width, 0 for real proportional widths |
| 4 | `horizontal_shift` | 0x13 | Slant in pixels |
| 5 | none | | CLAMP_1 packet with repeat regions |
| 6 | `depth_test` | 0x14 | Depth test on (nonzero) or off |
| 7 | `character_spacing` | 0x0D | Signed spacing added to every advance |

The width functions read the same fields, so a `$xx` command changes the measured width as much as the drawn one. The game uses it in a few fixed strings. The narration screen (`src/main/NarrEv.c`) and the captions of the battle face cut-ins (`src/ov02/kaogura.c`) write `$xx0,24;$xx1,8;$xx2,0;$xx6,1;`, which sets the line height 24, a blank of 8 pixels, no wrap and the depth test. The minigame overlay (`src/ov04/board_setup.c`, `src/ov04/menus.c`) writes `$xx3,12;` for a fixed cell of 12 pixels with `$xx7,1;` or `$xx7,-2;` as spacing, and `$xx3,0;$xx7,0;` at the end of the string to undo both. The nj string layer writes `$xx7,-1;` to pull the characters one pixel closer.

The `$han2;` variant sets a bit in the draw flags that no drawing code reads. For the width function `$han` sets the wide ASCII bit when the digit is odd.

### Ruby annotations

Ruby text is a small annotation drawn above a run of base text. The sequence in a string is `$rubyb;`, the base text, `$rubys;`, the annotation, `$rubye;`.

1. `$rubyb;` stores the address of the base text and sets the ruby flag.
2. The base text is drawn like any other text.
3. `$rubys;` measures the base text and the annotation with `xglFontGetStringWidth2`. It raises the pen by `ruby_offset_y + (compact_height * 12) / 16` and moves it back by half of the base width and half of the annotation width, so that the annotation is centred above the base. It stores the distance from the end of the annotation to the end of the base text in `ruby_advance` and switches to compact glyphs.
4. The annotation is drawn in compact glyphs.
5. `$rubye;` lowers the pen again, moves it by `ruby_advance` to the end of the base text and switches the compact style off.

`$rubyzW,H;` sets the compact size and `$rubyyN;` sets the extra rise. When the flush is measuring a string the annotation does not add to the width. The text of the nj layer writes the same sequence from its `<rubyb>`, `<rubys>` and `<rubye>` tags.

```mermaid
flowchart LR
    A["$rubyb;<br/>store base start"] --> B["Base text<br/>drawn normally"]
    B --> C["$rubys;<br/>measure both widths,<br/>raise and centre the pen"]
    C --> D["Annotation<br/>compact glyphs"]
    D --> E["$rubye;<br/>lower the pen,<br/>advance to end of base"]
```

## Drawing one glyph

The sprite of a glyph is built by `xglFontFlushSub(code, textureU, size, height)`. The pen lives in `FontDrawCursor`, the structure at `0x70000000` in the scratchpad. Its fields are given below. The packets are built in its effect area, which starts at offset 0x30. The glyph packet sits at offset 0x100 of the structure.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x00 | pointer | `packet` | The VIF1 packet that is being filled |
| 0x04 | s16 | `origin_x` | x of the start of the line |
| 0x08 | u16 | `x` | Pen x in pixels |
| 0x0A | u16 | `y` | Pen y in pixels |
| 0x0C | int | `depth` | Depth value of the sprites |
| 0x10 | u16 | `offset_x` | Screen origin x, 0x700 |
| 0x12 | u16 | `offset_y` | Screen origin y, 0x720 |
| 0x14 | u8 × 3 | `red`, `green`, `blue` | Text colour. 0x80 is neutral |
| 0x18 | u8 | `drawFlags` | 1 compact, 2 proportional, 4 wide ASCII, 8 second wide mode, 0x10 ruby base marked |
| 0x19 | u8 | `effect` | 0 and 1 plain, 2 shadow, 3 outline, 4 bold |
| 0x20, 0x21 | s8 | `effect_x`, `effect_y` | Offset unit of the effect copies |
| 0x24 to 0x27 | u8 × 4 | `effect_red` and the other channels | Colour and alpha of the effect copies |
| 0x28, 0x29 | u8 | `alpha_abcd`, `alpha_fix` | The ALPHA_1 selectors and the fixed value |
| 0x2A | u8 | `alpha` | Alpha of the text |
| 0x2C, 0x2E | u16 | `scale_x`, `scale_y` | Glyph scale in 1/16 units |
| 0x30 | union | `effectArea` | Work area for the GS packets |

The offsets 0x700 and 0x720 are 2048 minus half of the 512 by 448 screen. They put the screen in the middle of the 4096 by 4096 GS drawing space, and the sprite corners are calculated as `((offset + position) << 4) - 8` for x and `- 9` for y, in the 12.4 fixed-point format of the GS.

The steps for one glyph are these.

1. If the VIF packet has an open direct-mode block, close it. An empty block is taken back.
2. Calculate the drawn width `size * scale_x / 16` and height `height * scale_y / 16`. The source span `size` is limited to 0x140.
3. Advance the pen by `(drawWidth + character_spacing * scale_x) / 16` pixels.
4. When the left or top corner is above `0xF000` the glyph lies outside the drawing area and the function returns. The pen has already moved.
5. Count the glyph in `glyph_upload_count`, then send the setup packet `fontGlyphUploadSetup` (7 quadwords, a transfer of 20 by 24 texels at 8 bits to GS address 0x3FE0) and the 30 quadwords of the glyph image.
6. Open a direct-mode block and write a GIF tag with 7 registers: a TEXFLUSH write, TEX0, RGBAQ, and two pairs of UV and XYZ2. The primitive is a textured sprite with alpha blending (PRIM 0x156). TEX0 describes the 8-bit image at 0x3FE0 with the colour table at `0x3FC0 + ((code & 0xC00) >> 8)`.
7. When `horizontal_shift` is not 0, the sprite becomes a strip of four vertices (PRIM 0x154) in which the top corners are moved right by the shift. The function sends the strip and returns, so slanted text has no effect copies.
8. Otherwise send the sprite, 8 quadwords. For the effects 2 to 4 more copies follow.

The effect copies reuse the sprite with the TEXFLUSH write replaced by a no-op and with the depth one step lower, so they lie behind the glyph. The offsets come from three lists of byte pairs ended by 0, 0. Each pair is multiplied by `effect_x * scale_x` and `effect_y * scale_y`.

| Effect | Colour | Offsets in pixels at scale 16 |
| --- | --- | --- |
| 2 shadow | effect colour | (1, 1) |
| 3 outline | effect colour | (0, -1), (-1, 0), (1, 0), (0, 1) |
| 4 bold | colour of the glyph | (1, 0) twice |

When `effect_alpha` is 1, the shadow and outline copies use PRIM 0x116, which is the sprite without alpha blending. The test packet that `xglFontQueueEffectTest` writes after an effect change sets ZBUF_1 (24-bit Z at address 0) and TEST_1. With `depth_test` set, the text tests GEQUAL against the Z buffer and writes Z. Without it the test always passes and Z writes are masked. The alpha test, which drops texels with alpha 0, is on for the effects 0, 2, 3 and 4 and off for effect 1.

The scale of the glyphs also selects a texture filter. `xglFontSetTextureFilter` sends one of two packets that write TEX1_1, with 0 (nearest) or 0x60 (linear magnification and minification). It chooses the filter packet for scaled glyphs only when bit 0x10 of `fontFlags` is set. Otherwise it always sends the nearest filter.

```mermaid
flowchart TD
    A["xglFontFlushCore<br/>reads a glyph code"] --> B["xglFontGetGlyphIndex"]
    B --> C{"draw flags"}
    C -->|compact| D["Map through xglFontGetProportionalSize<br/>image n + 0x240, 12 rows"]
    C -->|"proportional and index below 0x180"| E["xglFontGetGlyphWidth<br/>image n + 0x240, 24 rows"]
    C -->|otherwise| F["Image n, 19 columns, 24 rows"]
    D --> G["xglFontFlushSub"]
    E --> G
    F --> G
    G --> H["Upload 20x24 image<br/>to GS 0x3FE0"]
    H --> I["Sprite or slanted strip"]
    I --> J{"effect 2 to 4<br/>and no slant ?"}
    J -->|yes| K["Copies at the effect offsets,<br/>one depth step behind"]
    J -->|no| L["Next code"]
    K --> L
```

## The marks and the number codes

Besides the glyph images the font file carries a 1-bit plane of small 8 by 8 pixel glyphs called marks. `xglFontUploadPlane` expands each byte of the 0x800 plane bytes into two 32-bit words through `fontNibbleMasks`. Every set bit becomes a 0xFF byte. The result has 16384 bytes. It is sent to the GS through the setup packet `fontPlaneUploadSetup` and 0x400 quadwords. The setup describes a transfer of 512 by 32 texels in the 8H pixel format to GS address 0, which stores the plane in the upper 8 bits of the pixels of a buffer that starts at address 0 and is 512 texels wide. The depth buffer of the frame starts at the same address 0 in the 24-bit format PSMZ24 and is 512 pixels wide (`GS_SET_ZBUF(0, GS_PSMZ24, ...)` in `src/main/xgl_font.c`, and [Rendering](../architecture/rendering.md)). PSMZ24 leaves the upper 8 bits of each pixel unused, so the mark plane lives in those bits of the first 32 rows of the depth buffer.

A mark is drawn by `xglFontDrawMark(code, width)`. The plane holds 64 marks per row and four rows, 256 marks in all. The column is `code & 0x3F` and the row `(code & 0xC0) / 64`. One mark is a textured sprite (PRIM 0x116, one UV and one XYZ2 pair per corner). Its width in the plane is `width / 16` texels and its height 8 texels. On the screen it is `width * scale_x / 128` pixels wide and `scale_y` pixels high, so at scale 16 a mark of 8 by 8 texels is drawn 16 pixels high. It always has the alpha 0x80 and the colour of the pen. The pen advances by `width * scale_x / 128` pixels, which is 16 pixels for `width` 128 at scale 16 and 12 pixels for 96.

| Use | Width | Source |
| --- | --- | --- |
| ASCII bytes drawn without the wide ASCII style | 128 | The byte value is the mark index |
| Control code 27 and `$mark` | 128 | The operand is the mark index |
| Digits of `NUMBER` and `HEX_DIGITS` | 96 | Digit value 0 to 15, minus sign 0x10, point 0x11, blank 0x20 |

The `NUMBER` code (17) prints a number. Its record holds the radix, the digit count minus one and the value. Decimal numbers are printed with leading zeros replaced by blank marks. The last digit is always drawn, so the value 0 shows one zero. If the value of a decimal record is negative, its absolute value is printed and the minus mark takes the place of the last leading zero, directly in front of the first digit that is not zero. When the digits fill the whole field there is no leading zero left and the minus sign is not drawn at all, so a negative number needs one digit more in its field than its value has. Binary and hexadecimal numbers are always printed with all digits. A record with the radix 0xFF holds a 32-bit float. The float is printed with a sign (minus or a blank), the integer digits without leading zeros, a point and the fraction digits, cut so that at most nine characters follow the sign. The width functions do not count the number codes, since they skip the operand bytes without measuring them.

## The flush

`xglFontFlush` draws the whole queue. It runs once per frame from `xglFontUpdateState`, after the 3D effects and before the global fade, and the screens that need an earlier output call it directly.

1. The queue gets its final zero byte.
2. The draw cursor is set up: depth `-1` (the front-most value), colour 127 on all channels (one step below the neutral 0x80), screen origin (0x700, 0x720), no flags, plain effect with offset 1, scale 16 by 16, `alpha_abcd` 0x44 (the usual source-over blend), alpha 0x80.
3. `xglFontBuildPacket` writes the font state into the packet. It closes an open direct block, sends the state packet `gXglFontStatePacket` by reference with the count 0x107 (the block itself is 112 bytes, seven quadwords, defined in `src/main/actorGroundShadow.c`), the state block `gFontBuildStatePacket` of 8 quadwords (TEXFLUSH, ALPHA_1 = 0, TEX1_1 = 0, CLAMP_1 = 5 which clamps both axes, PABE = 0 and FBA_1 = 0), the sampler setup `gFontBuildSamplerPacket` of 7 quadwords and eight copies of 8 quadwords from offset 0x1A0 of the font file (the setup describes a transfer of 16 by 16 texels at 32 bits to GS address 0x3FE0, which these 64 quadwords fill). When bit 0x80 of `fontFlags` is set, the mark plane is sent again. A new direct block is opened and the alpha and depth test packet is written.
4. The queue is walked record by record. `xglFontFlushCore` runs each record until its zero byte. A record ends the call, the pointer moves one byte on, and an empty record ends the queue.
5. The tail packet (a TEXFLUSH write) is added, the direct block is closed and the queue is reset to empty.

The core is a loop over the bytes of the record. A `$` is first tried as an inline command. Every other byte goes to the control-code switch. The default branch handles characters. It converts an ASCII byte through `asciiEucTable` when the wide ASCII style is set, draws it as a mark otherwise, tests two-byte pairs with `xglFontIsTextureGlyphCode`, applies the wrap rule at spaces, and chooses the compact, proportional or fixed draw path.

```mermaid
sequenceDiagram
    participant R as xgl_render.c
    participant F as xglFontFlush
    participant B as xglFontBuildPacket
    participant C as xglFontFlushCore
    participant S as xglFontFlushSub
    participant P as VIF1 packet
    R->>F: xglFontUpdateState
    F->>F: set up the draw cursor at 0x70000000
    F->>B: build the state packets
    B->>P: font state, sampler, colour data
    loop every record of the queue
        F->>C: run the record
        C->>S: glyph code, span, height
        S->>P: image, sprite, effect copies
    end
    F->>P: tail packet, close direct block
    F->>F: reset the queue
```

## Wrapping and measuring text

### Text units

`xglFontCopyTextUnit(buffer, text, &length)` copies the next unit of a string. A unit is any run of control codes with their operands and `$...;` commands, followed by one character of one or two bytes. A `$rubys;` block is taken together with its annotation up to the `$rubye` command. The function returns the address after the unit. The message packet writer (`src/main/textPacketWrite.c`), the nj string layer and `src/main/battleHudWidgets.c` use it to cut a string without cutting a command or a character in half. `xglFontFitWords` adds whole units while their total width stays inside a limit. No code of the game calls it.

### Width of a string

`xglFontGetStringWidth` returns the pixel width of a string, as the drawing code would produce it. It calls `xglFontGetStringWidth2(text, delimiter)`, which can also stop at the next space after the first character. The function reads the same commands as the flush and keeps its own style state in `text_mode`. The widths are these.

| Character | Width |
| --- | --- |
| ASCII byte without the wide ASCII style | `16 * scale / 16` |
| A glyph in compact mode | The proportional width of the compact glyph |
| A glyph below index 0x180 with the proportional style | The width from `xglFontGetGlyphWidth` |
| Any other glyph | 19 |

The spacing `character_spacing` is added to every glyph width before the scale is applied. The control codes `SCALE`, `COMPACT`, `STYLE` and the `CONFIG` sub-commands 2 and 4 change the state of the measurement, as do the commands `$prop`, `$han`, `$xx` and `$zoom`. A ruby annotation adds nothing. The measurement writes into the shared state while it runs. A width call changes `text_mode`, `glyph_default_width`, `proportional_mode` and `character_spacing`. The flush resets `text_mode` at its end, and the other three keep their values until a drawn `$init;` or `xglFontInitial` resets them.

### Helpers in fontWidth.c

| Function | Result |
| --- | --- |
| `xglFontGetFormattedWidth(text)` | Width of `text` with the codes `25 3` in front (proportional and wide ASCII style) |
| `xglFontCountLines(text)` | The number of line feed bytes. A byte with the high bit set hides the byte after it |
| `xglFontGetMultilineWidth(text)` | The widest line, where lines end at a carriage return and line feed pair, multiplied by 15/16 |

The multi-line function copies each line into a scratch string that begins with the style code, measures it and keeps the maximum. A literal backslash and `n` in the text becomes a space followed by the code 7 and does not end a line. The factor suggests text that is drawn at the scale 15.

`xglFontGetFormattedWidth` is called by the loading screen, the battle roster, the budget display, the key guide, the paged tables, the status windows and the save screen, mostly to centre or right-align text. `xglFontCountLines` is used by the status windows and the sheet window.

### Strings with literal line breaks

Strings in message tables often contain a backslash followed by the letter `n` instead of a control byte. Two helpers in `src/main/fontQueue.c` expand them. Both copy the string into the number buffer `gFontNumberBuffer`, copy control codes with their operands unchanged, and replace the two characters by two bytes.

| Function | Replacement |
| --- | --- |
| `xglFontCopyWithLineBreaks` | A line feed (code 10) and the code 7 |
| `xglFontCopyWithSpaceBreaks` | A space and the code 7 |

The first keeps the line break and is used by the titled-text printer `xglFontPrintTitledText` in the same file (see [Button tags](#button-tags)). The second turns the break into a space so that the wrap width of the font state places the line breaks. It is called by the sheet window.

## Escape helpers and the colour scales

Several screens build their text out of escape codes written into a buffer. `src/main/xglFontEscape.c` holds the helpers. Each one fills the buffer `gFontEscapeBuffer` with a short code sequence and prints it with `xglFontPrint` at the screen origin (0, 0) and at the current depth index. Since a printed record starts with a position command, the pen is also moved to the origin. The codes then act on all text printed afterwards in the same flush.

| Function | Code sequence |
| --- | --- |
| `xglFontSetColor(r, g, b)` | `COLOR` with the three channels multiplied by the colour scale |
| `xglFontPrintScaleEscape(v)` | Code 18 (`SCALE`) with the byte in both operands |
| `xglFontPrintShadowEffect(r, g, b)` | `EFFECT_MODE 2` (shadow) and `EFFECT_PARAMS` with the offset 2, 2 and the scaled colour |
| `xglFontPrintOutlineEffect(r, g, b, v)` | `EFFECT_MODE 3` (outline) and `EFFECT_PARAMS` with the offset `v`, `v` and the scaled colour |
| `xglFontPrintEffectOff` | `EFFECT_MODE 0` |
| `xglFontPrintAlphaCommand(mode, index, alpha)` | `BLEND` with the alpha multiplied by the alpha scale |
| `xglFontPrintTitle` | The bytes in `gFontTitleText`, then `BLEND 0x44, 0, 0x80` |

The title bytes are a reset, effect mode 0, the style `3` (proportional and wide ASCII), the colour 0x62 on all three channels and a line height of 24. The sequence puts the font into one fixed state before the menu text follows. `xglFontPrintLabel` and `xglFontPrintUnsignedRight` format a number with a short code prefix and print it, but no other file calls them.

Colours and alpha values pass through two global scales. `gFontColorScale` multiplies the red, green and blue values and `gFontAlphaScale` the alpha. Both are in 1/128 units, so 0x80 leaves a value unchanged, and the products saturate at 255.

| Function | Effect |
| --- | --- |
| `xglFontSetColorScale`, `xglFontGetColorScale` | Set and read the colour scale |
| `xglFontSetAlphaScale`, `xglFontGetAlphaScale` | Set and read the alpha scale |
| `xglFontScaleAlpha(alpha)` | The low byte of `alpha` multiplied by the alpha scale |
| `xglFontScaleColorAlpha(color)` | The same for the top byte of a packed colour |
| `xglFontScaleColorChannel(v)` | The colour scale applied to one channel |
| `fontColorModulateRgb` | A packed colour with red, green and blue multiplied by the colour scale. The alpha byte is kept as it is |
| `fontColorModulateRgba` | The same, and the alpha byte multiplied by the alpha scale. Every 2D primitive passes its colours through this function |
| `colorBlendAverage` | Average of two packed colours |
| `colorBlendAverageAlpha(a, b, alpha)` | Average of the red, green and blue of two colours, with the alpha byte set to `alpha`. With `b` = 0 it gives the colour at half brightness |
| `colorAddSaturated(a, b, alpha)` | Channel sum of two colours, saturated to 255, with the alpha byte set to `alpha` |
| `colorModulateByte` | Product of two bytes divided by 128, saturated |

The screens use the alpha scale as a fade. The main menu sets it from the opening animation before it draws a page, and it sets it back to 0x80 at the end of the frame (`src/main/mainMenu.c`).

## Button tags

A message can show the picture of a controller button inline. The text writes it as `%button<digit>` with a digit from 0 to 7. `xglFontExpandButtonEscapes` rewrites each such tag in place, which takes the same eight bytes, into a callback command: code 23, the three address bytes of `xglFontQueueButtonGlyph`, four argument bytes with the value 0, 0, 0 and the digit.

When the flush reaches the command it calls `xglFontQueueButtonGlyph(cursor, kind)`. The function remembers the pen position, with y plus 4, and the colour alpha in a set of globals (the pending glyph), and moves the pen right by 20 pixels for the kinds 0 to 3 and by 15 pixels for the kinds 4 to 7. The text therefore leaves a gap. It does not draw the button. A text queue cannot draw a picture from the second system in the middle of a flush.

The picture is drawn after the flush. `xglFontPrintTitledText(x, y, text, labelValue)` is the printer that does it. Its steps are these.

1. It rewrites the button tags of `text` in place (`xglFontExpandButtonEscapes`).
2. It prints the title sequence (`xglFontPrintTitle`), the scale 14 (`xglFontPrintScaleEscape(14)`) and a black shadow with the offset 2 (`xglFontPrintShadowEffect(0, 0, 0)`).
3. It sets the text colour to the red, green and blue of the colour state `gFontStateMask`, with the colour scale set to 0x80 for that one call so the colour is used as it is. The blend `BLEND 0x44, 0` follows with the old colour scale as the alpha of the text, so a menu that fades through the colour scale fades its text with it.
4. It prints `xglFontTitleString`, which is the `CONFIG` line height 22.
5. It copies the text with `xglFontCopyWithLineBreaks` and prints the copy at (x, y). Both prints go through `xglFontPrintIndexed`, which uses the depth index plus 2 as the depth of the text.
6. It calls `xglFontResetState` (`src/main/xglFontDraw.c`). That function flushes the queue, binds the menu atlas again, switches the depth test of the 2D queue off and adds 2 to the depth index.
7. When a button is pending, it sets the colour state to grey with the saved alpha and draws the button with `xglFontQueueFlaggedRow` at the saved position, then clears the request.

The parameter `labelValue` is reduced by 10 and stored into a local copy of a label prefix that is never printed, so it has no effect. The callers are the menu windows of `src/main/menuStatusWindows.c`. Only one pending button is stored, so a text can show one button picture.

The picture of a button comes from a row of eight pictures in the menu atlas (see [The menu atlas](#the-menu-atlas)). `gFontRowFlagTable` lists the bit flag of each entry in strip order: 32, 64, 16, 128, 4, 1, 8, 2. The function takes the first entry whose flag is set in the mask `1 << kind`. Entries 0 to 3 are 17 pixels wide and belong to the kinds 5, 6, 4 and 7. Entries 4 to 7 are 22 pixels wide and belong to the kinds 2, 0, 3 and 1. Every picture is 17 pixels high. The table shows that the kinds 4 to 7, which advance by 15 pixels, use the narrow pictures and the kinds 0 to 3 the wide ones.

`xglFontQueueFlaggedRow` is also used directly by the key guide, the slot menu, the loading screen, the sheet window (`src/main/helpLine.c`), the main menu (`src/main/mainMenu.c`) and the nj string layer to draw button pictures at a position.

```mermaid
sequenceDiagram
    participant T as Text with %button2
    participant E as xglFontExpandButtonEscapes
    participant Q as Print queue
    participant F as Flush
    participant G as xglFontQueueButtonGlyph
    participant D as xglFontQueueFlaggedRow
    T->>E: rewrite the 8 bytes
    E-->>T: code 23, function address, argument 2
    T->>Q: xglFontPrintTitledText
    Q->>F: flush (xglFontResetState)
    F->>G: callback at the position of the tag
    G-->>F: gap, pending button stored
    Note over F,D: after the flush
    D->>D: draw the stored button picture
```

## The direct queue primitives

The second drawing system does not use the text queue. Its functions append GS register writes to the direct queue, a buffer of 16-byte entries that each hold a 64-bit register value and a 64-bit register address. `nmlPacketGsInit` starts a fresh block in the packet, the drawers add entries, and `xglDirectQueueSubmitRef` sends the block. The primitives are in `src/main/fontQueue.c`. Every 2D picture of the menus is built from them, so the file serves the whole user interface and not only text.

### Coordinates

The GS works in 12.4 fixed point with the screen centred in a 4096 by 4096 space. The macros of `src/main/fontQueue.c` convert a cell position (one unit is one pixel) into the GS space.

| Macro | Value |
| --- | --- |
| `CELL_GS_X(c)` | `(c << 4) + 0x6FF8` |
| `CELL_GS_Y(c)` | `(c << 4) + 0x71F8` |
| The snapped variants | The same value with the low three bits cleared (mask 0xFFF8) |

The origin 0x6FF8 is 0x700 pixels minus half a texel and 0x71F8 is 0x720 pixels minus half a texel. The snapped variants put the corner on a half-pixel grid, which the sprite drawers use for sharp edges.

### Depth index and colour state

Every 2D primitive writes its depth from one global, the depth index `gFontDepthIndex`, which is the Z of the primitive. `xglFontDepthIndexAdd`, `xglFontDepthIndexInc`, `xglFontDepthIndexDec`, `xglFontSetDepthIndex` and `xglFontGetDepthIndex` change and read it. A screen draws its background at a low index and each layer on top at a higher one. The text queue draws at the depth that its position command gives, so a text and a picture are ordered by comparing the two numbers.

The colour state is the global `gFontStateMask`, a packed RGBA colour. `fontQueueColorState(value)` stores it and queues ALPHA_1 (selectors 0, 1, 0, 1 and the fixed value 0x80) and an RGBAQ write that carries the colour, passed through `fontColorModulateRgba`, with the Q value 0. The variant `fontQueueColorStateRaw` queues the mask without the modulation by the colour and alpha scales. `xglFontGetStateMask` returns the mask so that a caller can restore it after drawing with another colour.

### State primitives

| Function | GS writes |
| --- | --- |
| `fontQueueDepthTest(on)` | ZBUF_1 and TEST_1. When on, Z writes are enabled and the test is GREATER, so a primitive must lie strictly in front of what is there. When off, the test always passes and Z writes are masked |
| `fontQueueAlphaBlend(mode)` | ALPHA_1. Any nonzero mode gives additive blending (A is Cs, B is zero, D is Cd) and mode 0 gives the normal blend |
| `fontQueueFrameBuffer`, `fontQueueDisplayFrameBuffer` | FRAME_1 with a base address and a buffer width of 8 (512 pixels) |
| `fontQueueScissor(x0, y0, x1, y1)` | SCISSOR_1, limited to the screen (511 by 447) |
| `fontQueueFullScissor` | SCISSOR_1 for the whole screen |
| `fontQueueSpriteReset` | A black sprite with alpha 0x80 and Z 0 over the whole screen, from (0x6FF8, 0x71F8) to (0x8FF8, 0x8DF8), with the depth test passing always and Z writes on. Then the depth test off and the depth index 1 |
| `fontQueueSpriteBlack` | The same whole-screen sprite with the colour 0, under an alpha test that always fails and keeps the Z write only, then the depth test off |

`fontQueueSpriteReset` clears the screen and the Z buffer at the start of a full-screen menu and starts the depth index again at 1. `fontQueueSpriteBlack` sets the Z buffer of the whole screen to 0 and leaves the colours untouched, so later layers draw over what is visible without the test dropping them.

### Shape primitives

| Function | Draws |
| --- | --- |
| `fontQueueLine` | A line between two points in the current colour |
| `fontQueuePoints` | A line strip (PRIM 0x42, blended) through a list of points in the current colour |
| `fontQueueColoredPoints` | A Gouraud-shaded line strip (PRIM 0x4A) through a list of points. Each point takes its colour from a table through one 4-bit index of a nibble word |
| `fontQueueSprite` | A flat sprite between two corners |
| `fontQueueRectFourColors` | A rectangle with one colour per corner, drawn as a Gouraud strip of two triangles (PRIM 0x4C). A nibble word picks the table entry of each corner: bits 12 to 15 top left, 8 to 11 top right, 4 to 7 bottom left, 0 to 3 bottom right |
| `fontQueueRectTwoColors` | The same strip with two colours. One bit per corner (bits 12, 8, 4 and 0 in the same order) picks the first or the second colour, so 0x1100 gives a vertical gradient and 0x1010 a horizontal one |
| `fontQueueFanPoints` | A Gouraud triangle fan (PRIM 0x4D) from a list of points, with the colours chosen as in `fontQueueColoredPoints` |
| `fontQueueOutline(start, end)` | A soft line. Four copies of the line, shifted one pixel right, down, left and up, are drawn as separate lines with a quarter of the alpha, then the line itself at the depth index plus 1 |
| `fontQueueBevelFrame`, `fontQueueBevelFrameReversed` | A ring between a rectangle and the rectangle shrunk by the inset, in two colours. The plain form puts the first colour on the top and right edges and the second on the left and bottom edges. The reversed form puts the first colour on the top and left edges and the second on the right and bottom edges |
| `fontDrawFramedRect`, `xglFontDrawBoxBlend` | A bevelled box, see below |
| `xglFontDrawFramedRect` | The window panel with a cut corner, see below |
| `xglFontDrawDefault` | The default window panel with the colour 0xA8B234 |

All the functions of the table are in `src/main/fontQueue.c`, whatever their prefix. The picture drawers of `src/main/xglFontDraw.c`, `src/main/xglFontQueue.c` and `src/main/fontSprite.c` share the same direct queue and depth index, so a caller can mix them in one block.

`fontDrawFramedRect(rect, inset, colour, blend)` and `xglFontDrawBoxBlend(rect, inset, colour, blend)` draw the same bevelled box and differ only in the bevel form, the plain one for the first and the reversed one for the second. The inset packs the horizontal inset in pixels in its high bits and the vertical inset in its low nibble. A value below 0x10 is used for both axes. The light colour of the bevel is the colour state plus 0x202020, saturated. The dark colour is `colour` at half brightness when `blend` is set and the colour state at half brightness otherwise. Both keep the alpha of their source. Inside the bevel, a set `blend` draws a vertical gradient from the colour state at the top to `colour` at the bottom (`fontQueueRectTwoColors` with 0x1100), and a clear `blend` draws a flat sprite in the colour state. The blend of the GS stays the normal one, the name notwithstanding. The dialogue band of the windows, the sheet frames and the plane boxes of the nj layer use the second form, see [Windows, balloons and menu widgets](ui-windows.md) and [the nj 2D layer](nj.md).

`xglFontDrawFramedRect(rect, level, overlayColour)` draws the framed panel of the menus with the depth test on.

1. A strip in 0x73443C3A forms the top and left edges, 2 pixels wide.
2. A strip in 0x73181514 forms the right and bottom edges, with an 8-pixel diagonal cut at the bottom right corner.
3. A triangle with colour and alpha 0 covers that corner at the depth index plus 1. It draws nothing visible but writes the depth, so the fill that follows at the lower depth fails the test there and the corner stays open.
4. The fill is a vertical gradient from 0x73221E1D at the top to 0x73312A29 at the bottom.
5. When `level` is not 0, an overlay is drawn at the depth index plus 1, a horizontal gradient of `overlayColour` from the alpha `level` at the left edge to alpha 0 at the right edge.
6. The depth test is switched off again.

`xglFontDrawDefault(rect, level)` is this panel with the overlay colour 0xA8B234.

```mermaid
flowchart LR
    A["Menu code"] --> B["nmlPacketGsInit<br/>open direct block"]
    B --> C["fontQueueColorState<br/>fontQueueDepthTest<br/>fontQueueAlphaBlend"]
    C --> D["Shape or picture drawer<br/>appends A+D entries"]
    D --> E["xglDirectQueueSubmitRef<br/>send the block"]
    D --> F["xglFontDepthIndexAdd<br/>next layer"]
    F --> D
```

## The menu atlas

### Loading and binding

The menu pictures are cut from one 8-bit texture of 1024 by 256 texels, the menu atlas. It is stored in `gMenuAtlasBuffer`, a 266240-byte array that `src/main/playerSpawner.c` defines. The game loads one of three files into it with `xcLoadFile` on channel 2, with the keys 0x09000001, 0x09000002 and 0x09000003. `menuAtlasLoadForStoryProgress` in `src/main/gameLoopRuntime.c` chooses the key from the story position of the save state. Positions below 0x74 use the first file, positions below 0x15B the second, positions below 0x178 the third and every other value the second again. The file of key 0x09000001 is `mnu\us\window0.xtx` (see [Files and resources](../architecture/files-and-resources.md)), and the menu directory holds `window0.xtx` to `window2.xtx`. The three files are three versions of the same atlas for the three parts of the story. Each is 262,224 bytes, a 0x50-byte header and 262,144 bytes of texels, and they differ in only 3,888 to 4,580 bytes, all inside two small areas of the texture data. `menuAtlasLoadForStoryProgress` remembers the last key in the game loop block and queues a read only when the key changes. With its force flag set it forgets the last key and loads key 0x09000001. The disc clock screen (`src/main/optionsSceneReturn.c`) and the logo screen (`src/ov01/logo.c`) load the file of key 0x09000001 with their other resident files.

`xglFontQueueTextureBind` makes the atlas the current texture. It sends the buffer with `xglPacketTextureTrans`, opens a direct block and queues a TEXFLUSH, TEX0_1 for an 8-bit texture of 1024 by 256 (buffer width 1024) whose texels and colour table both start at the block `gFontClutBase << 5` in GS memory, and TEX1_1 with 96 (linear filter). `gFontClutBase` is the colour table block that was assigned to the menu.

### Palettes

The picture drawers do not keep one palette. Each one writes TEX2_1 before it draws and changes only the palette offset, so the same texels take different colours. The offset is `(gFontClutBase[0] << 5) + N`, where N identifies the picture group.

| N | Used by |
| --- | --- |
| 776 | Capital letters (`xglFontDrawCharScaled`) |
| 968 | Lowercase letters |
| 780 | Digits of the first row, the cursor sprite, the rotated sprites at U143 and U160 |
| 804 | Digits of the second row (the `Lower` variants) |
| 808 | The level gauge |
| 792 | The two caps of the red and blue bars |
| 812 | The shade sprite |
| 796 | The rectangle cells of `fontDrawRectCell` |
| 816 | The sprite at U232, the 16 by 16 sprite and the panel frame |
| 820 | The button rows |
| 824 | The atlas cells of `fontDrawAtlasCell` |
| 828 | The highlight panel |
| 904 | The rotated squares |
| 908 | The 17 by 17 sprite |
| 0x320 + pair offset | The portrait cells (see [Portrait cells](#portrait-cells)) |

The cells are cut out with the region clamp mode (CLAMP_1 with mode 2), so a sprite never samples texels outside its own picture. The coordinates are texel positions of the atlas, written in 1/16 units in the packets. Three drawers of `src/main/fontSprite.c` (`fontDrawSprite16`, `fontDrawSprite17` and `fontDrawPanelFrame`) compute their palette from `gRenderDepthBase[5]`, which is the same halfword as `gFontClutBase` (address 0x004C83A2), so they use the same colour table block as the others. The table maps every picture whose place the code gives.

| Picture | Atlas position in texels | Size in texels | Palette |
| --- | --- | --- | --- |
| Capital letters and symbols | u (i & 15) × 16, v (i >> 4) × 16 for the cell index i, the `!` cell 4 texels further right | 16 high, the width from `gFontGlyphWidthTable` | 776 |
| Lowercase letters | the same cells 768 texels further right | as above | 968 |
| Digit cells, first row | u 13 × column, v 32 to 48, the columns in the order 1, 2, ... 9, 0 | 13 by 17 | 780 |
| Cursor sprite | u 130 to 142, v 32 to 48, directly after the ten digits | 13 by 17 | 780 |
| Rotated sprite U143 | u 143 to 159, v 32 to 48 | 17 by 17 | 780 |
| Rotated sprite U160 | u 160 to 172, v 32 to 48 | 13 by 17 | 780 |
| Gauge caps | u 173 to 255, v 32 to 42 (upper cap) and v 43 to 53 (lower cap) | 83 by 11 | 792 |
| Level gauge | background u 180 to 225, v 54 to 64, fill v 65 to 75 or 76 to 86 | 46 by 11 | 808 |
| Shade sprite | u 226 to 255, v 54 to 85 | 30 by 32 | 812 |
| Rectangle cells (`fontDrawRectCell`) | six per row of 30 texels from u 0, v 54 + 32 × row | 30 by 32, the cells 12 to 16 are 21 high and cell 16 is 16 wide | 796 |
| Atlas cells (`fontDrawAtlasCell`) | three per row from u 180, v 87 | 16 by 16 | 824 |
| Highlight bar | u 228 to 230 or 231 to 233, v 87 to 108 | 3 by 22 | 828 |
| Panel frame corner | u 180 to 195, v 119 to 134 | 16 by 16 | 816 |
| Rotated sprite U232 | u 232 to 255, v 119 to 137 | 24 by 19 | 816 |
| `fontDrawSprite16` | u 212 to 227, v 135 to 150 | 16 by 16 | 816 |
| Button pictures | u 18 × i + 1 for the picture i, plus 5 × (i - 4) from i = 4, v 151 to 167 | 17 by 17 for i below 4, 22 by 17 otherwise | 820 |
| Digit cells, second row | the same columns, v 169 to 186 | 13 by 18 | 804 |
| Rotated squares | u 644 + 40 × column, v 113 to 152 | 40 by 40 | 904 |
| `fontDrawSprite17` | u 727 to 743, v 154 to 170 | 17 by 17 | 908 |
| Portrait cells | u 256 + 32 × (n & 7), v 64 × (n >> 3) | 32 wide, up to 64 high | 0x320 + pair offset |

## Letters and digits

### Letters

The menus write short labels with the atlas rather than the text queue. `xglFontGlyphIndex(character)` maps an ASCII character to a cell index. The capital letters A to Z map to 0 to 25 except that W maps to 0x1E. The lowercase letters map to 0x20 to 0x39. The comment in the source says the lowercase letters map to 0 to 25, which the code does not do. The symbols are `*` (0x16), `/` (0x1A), `-` (0x1B), `:` (0x1C), `.` (0x1D) and `!` (0x1F). Every other character, the digits included, gives 0x40, which draws nothing.

`gFontGlyphWidthTable` holds one width for each of the 72 cells. `xglFontDrawCharScaled(x, y, character, scale)` draws one character and returns its advance in pixels, which is the width of its cell minus one at scale 16. A capital is cut from the cell `(i & 15, i >> 4)` of the 16 by 16 grid with the palette 776. A lowercase letter is cut from the same grid 768 texels further right with the palette 968. The cell is 16 texels high and is drawn `scale` units high, and its width is the table width. A digit character is handed to `xglFontDrawDigitScaled` and drawn one pixel higher than a letter, and it returns the digit step.

| Function | Result |
| --- | --- |
| `xglFontDrawStringScaled(x, y, text, scale)` | Draws a string from x to the right and returns its width |
| `xglFontDrawRightAligned16(x, y, text, scale)` | Moves x left by the whole width of the string, so the string ends at x |
| `xglFontDrawRightAlignedHalfCell(x, y, text, scale)` | Moves x left by half the width of the string, so the string is centred on x. The skill board uses it for the captions of its last row |
| `xglFontTextWidth(text, scale)` | The sum of the advances, the width the three functions above use |

Both "right-aligned" functions draw strings, not numbers. `xglFontTextWidth` takes the width of a digit from the cell 0x40 of the table, which is 8, and counts it as 7 pixels at scale 16. The digits are drawn with the 10-pixel step of `gFontDigitStep`, so a label with digits is measured narrower than it is drawn.

### Digits

A digit cell is 13 by 17 pixels at scale 16. The columns of the first digit row hold the digits 1, 2, 3 and so on up to 9, followed by 0, so the cell of digit d starts at column `(d + 9) % 10`. The advance between digits is `gFontDigitStep` at scale 16, 10 pixels by default. `xglFontSetDigitStep` changes it.

| Function | Result |
| --- | --- |
| `xglFontDrawDigitScaled(x, y, digit, scale)` | One digit cell of the first row with the palette 780. Returns the step `gFontDigitStep * scale / 16` |
| `xglFontDrawDigits(x, y, number, scale)` | All digits of `number`, at least one, from the last digit leftwards, so the number ends at x and is right-aligned. Returns the width |
| `xglFontDrawDigitsMinTwo(x, y, number, scale)` | The same with at least two digits, so a value below 10 gets a leading zero |
| `xglFontDrawUnsignedNumber(x, y, number, scale)` | Counts the digits first and draws the number so that it starts at x, left-aligned. The header comment says right-aligned |
| `xglFontDrawDigitsLower`, `xglFontDrawUnsignedNumberLower` | The same from the second row of digit cells (`xglFontDrawSecondDigitScaled`), with the palette 804 |

The fourth parameter of every digit drawer is the scale in 1/16 units, not a digit count. The digit drawers are the most used functions of this group. The status windows, the shop, the battle displays, the result screen and the save screen print money, levels, times and point values with them.

### Binding and the other atlas helpers

| Function | Result |
| --- | --- |
| `xglFontQueueTextureBind(buffer)` | Makes the atlas the current texture, see [Loading and binding](#loading-and-binding) |
| `xglFontBindAtlas()` | Calls `xglFontQueueTextureBind(gMenuAtlasBuffer)` when the buffer pointer is set |
| `xglFontResetState()` | Flushes the text queue, binds the atlas again, switches the depth test off and adds 2 to the depth index. Screens call it between their text and the pictures drawn over it |
| `xglFontQueueGlyphRect(rect)` | One sprite from any place of the atlas, with the palette offset, texel rectangle and screen corner given in a `GlyphRect` |
| `xglFontQueueFlaggedRow(x, y, mask)` | One button picture, see [Button tags](#button-tags) |
| `xglFontQueueTextureFlush()` | A TEXFLUSH write |

## Gauges and bars

`src/main/xglFontQueue.c` draws the small control pictures of the menus. All of them read their pictures from the atlas and draw at the depth index.

| Function | Draws |
| --- | --- |
| `xglFontQueueCursorSprite(x, y, scale)` | The 13 by 17 selection cursor, 2 pixels right of x at scale 16, scaled like a digit |
| `xglFontQueueLevelGauge(x, y, level, row)` | A level gauge, see below |
| `xglFontQueueFrameCapUpper(x, y)`, `xglFontQueueFrameCapLower(x, y)` | An 83 by 11 strip of the atlas turned a quarter turn, drawn as an upright picture 11 pixels wide and 83 pixels high |
| `xglFontQueueBarRed(x, y, rows)`, `xglFontQueueBarBlue(x, y, rows)` | A vertical bar with its cap, see below |
| `xglFontQueueShadeSprite(x, y, width, height)` | The 30 by 32 shade picture stretched over the given size with additive blending, then the normal blend again |
| `xglFontQueueHighlightPanel(x, y, highlighted, alpha)` | A row highlight, see below |

The level gauge clamps `level` to 0 to 40. It first draws its background, the 46 by 11 picture at u 180 to 225 and v 54 to 64. Then it draws the fill at the depth index plus 1, `level + 3` pixels wide from the left edge of the background, cut from the row v 65 to 75 when `row` is 0 and from the row v 76 to 86 when `row` is 1. The gauge has no caps of its own.

The two bars have the same layout and differ in colour and cap. `xglFontQueueBarRed` uses 0x804A4AE1 and the upper cap, `xglFontQueueBarBlue` uses 0x80C36866 and the lower cap.

1. The bar is a line 4 pixels wide, from x + 7 to x + 11, and `rows` pixels high from y.
2. When the bar is longer than 106 pixels, the part beyond 53 pixels from each end is solid: two flat sprites of `rows / 2 - 53` pixels at the top and at the bottom.
3. The rest is two gradient rectangles that meet in the middle. Each goes from the full colour at its outer end to alpha 0 at the middle, so the bar fades out toward its centre.
4. The colour state is set back to 0x80808080 and the cap is drawn at x, centred on the bar at `y + (rows - 83) / 2`.

The battle result screen (`src/main/battleResultScreen.c`) draws a red bar of 48 pixels per row beside the cards of the active party members and a blue bar beside the cards of the others. The roster columns of `src/main/menuStatusWindows.c` draw the same pair of bars beside their two groups of cards.

`xglFontQueueHighlightPanel` marks a row. It draws a shade of 16 by 41 pixels at (x - 7, y - 11) in the colour 0xEA0A83 when `highlighted` is set and 0x6E7E51 otherwise, with the alpha `alpha / 8 + alpha / 16`. Then it draws a bar of 3 by 22 pixels at (x, y), one depth step higher, in grey with the alpha `alpha`, from u 231 when highlighted and u 228 otherwise. The sheet frames use it as their row marker.

```mermaid
flowchart TD
    A["xglFontQueueBarRed or BarBlue<br/>(x, y, rows)"] --> B{"rows / 2 above 53?"}
    B -->|yes| C["Solid ends<br/>rows / 2 - 53 pixels each"]
    B -->|no| D["No solid part"]
    C --> E["Two gradients<br/>full colour at the ends,<br/>alpha 0 in the middle"]
    D --> E
    E --> F["Colour state 0x80808080"]
    F --> G["Cap at y + (rows - 83) / 2<br/>upper cap for red,<br/>lower cap for blue"]
```

## Cell and icon drawers

`src/main/fontSprite.c` holds the pictures that are cut from fixed places of the atlas.

| Function | Draws |
| --- | --- |
| `fontDrawAtlasCell(x, y, cell)` | A 16 by 16 cell, three per row from (180, 87), palette 824. The nj string layer uses it for the attribute icons |
| `fontDrawRectCell(rect, cell)` | A cell of the rectangle strip, six per row, palette 796, stretched over the rectangle `rect` |
| `fontDrawRectOfCell(x, y, cell)` | The same cell at its natural size (30 by 32, 30 by 21 or 16 by 21 pixels) with its top left corner at (x, y) |
| `fontDrawSprite16(x, y)`, `fontDrawSprite17(x, y)` | A 16 by 16 sprite with palette 816 and a 17 by 17 sprite with palette 908 |
| `fontDrawPanelFrame(pos, w, h)` | A frame around a rectangle, built from one corner picture, see below |
| `fontDrawRotatedSpriteU143`, `U160`, `U232` | A textured quad of an atlas cell over a rectangle, with the corner order turned by quarter turns through the index parameter |
| `drawRotatedSquare(origin, size, column, angle)` | A square tile turned by an angle about its corner, see below |
| `fontDrawQuarterTurnSquares(x, y, size)` | Four layers of the tile of column 0, one for each quarter turn |
| `fontDrawSpinningSquares(x, y, size)` | The four fixed layers and six more that spin |

`fontDrawPanelFrame` uses one picture of 16 by 16 texels at u 180 to 195 and v 119 to 134. It draws it four times as the corners, with the UV order swapped so that the picture is mirrored into each corner, and between the corners it stretches a strip one texel wide from the edge of the same picture along the four sides. The frame lies 7 pixels left of and 9 pixels above `pos`, and the size parameters give its extent.

`drawRotatedSquare` takes a tile of 40 by 40 texels at u 644 + 40 × column and v 113 to 152 with the palette 904. It builds a square of `size` units with one corner at `origin` and turns it by `angle` radians about that corner. A column of 3 or more draws the tile of column 2 with the corners mirrored. Because every layer turns about the same corner point, four layers at the quarter turns form a shape of twice the size centred on the point.

`fontDrawSpinningSquares` advances the angle `gSquareSpinAngle` by 0.024543693 radians (pi / 128, one 256th of a turn) on each call and wraps it at 2 pi. It draws the four fixed layers of column 0, then the tile of column 1 at the angle and the angle plus pi, the mirrored tile at minus the angle and minus the angle plus pi, and the tile of column 2 at minus the angle plus a quarter and three quarter turns. Three tile pictures turn in two directions, which gives the look of a turning flare.

The two point-layer drawers have one caller, the skill board cell of `src/main/menuStatusWindows.c`. A cell draws the spinning layers when bit 0 of its flags is set and the fixed layers otherwise, with a tile size of 40 pixels, so the marked cell of the board shows the spinning flare.

```mermaid
flowchart LR
    A["fontDrawSpinningSquares"] --> B["gSquareSpinAngle += pi / 128"]
    B --> C["fontDrawQuarterTurnSquares<br/>column 0 at 0, 90, 180, 270 degrees"]
    C --> D["column 1 at +angle<br/>and +angle + pi"]
    D --> E["mirrored column 2 at -angle<br/>and -(angle + pi)"]
    E --> F["column 2 at -(angle + pi/2)<br/>and -(angle + 3pi/2)"]
```

## Portrait cells

The functions of `src/main/portraitCell.c` draw character portraits. Each portrait cell is 32 pixels wide. For the cell index `n` the texture position is `u = (n & 7) * 32 + 256` and `v = (n >> 3) * 64 + rowBase`. The palette offset is `(gFontClutBase * 32) + gPortraitPaletteOffsetTable[n >> 1] + 0x320` with the pair offsets 40, 44, 56, 60, 72, 76, 88, 92, 84 and 80. Each pair of cells shares one palette.

The table `gPortraitCellIndexTable` maps the character numbers of the game to cells. `portraitCellIndexGet` accepts the numbers 0 to 21 and returns -1 for any larger one. The values are -1, 0, 6, 3, 4, 1, 5, 2, 8, 9, 7, -1, -1, 10, 11, 12, 13, -1 and then 0 for the numbers 18 to 21. The table has two more zero entries that are never read. The value -1 means that the character has no portrait.

`portraitDrawCell(origin, cell, rowBase, height)` draws one cell. With a cell index of 0 or more it draws the picture, 32 pixels wide and `height` pixels high. With -1 it draws a black rectangle of the same size instead. On every cell it then draws six black lines: two along the top edge one pixel apart, the left and the right edge, and two along the bottom edge one pixel apart. Every portrait therefore has a dark frame.

| Function | Height | Row base | Use |
| --- | --- | --- | --- |
| `portraitDrawFull` | 64 | 0 | The full portrait chosen by character number |
| `portraitDrawCrop48` | 48 | 8 for the cells 0 to 17, 0 above | A 48-row crop that starts 8 rows below the top of the picture |
| `portraitDrawCrop43` | 43 | 10 for the cells 0 to 3, 8 for the cells 4 to 17 | A 43-row crop |
| `portraitDrawPairHalf` | 32 | 0 for an odd number, 32 for an even one | The top or bottom half of a cell, for the pair number n from 1. The cell is `((n - 1) >> 1) + 14`. The number 0 draws nothing |

The status windows (`src/main/menuStatusWindows.c`) call all four drawers for the faces on the character cards, the roster panels and the pair slots. The shop (`src/main/shopScreen.c`) calls `portraitDrawFull` for the faces of its equipment page.

## The skill board

The file `src/main/skillBoardDraw.c` draws the skill board of the main menu, a board of skill cells that floats in perspective. `skillBoardDrawPasses` is called from `src/main/mainMenu.c` with the board record.

The board hangs in front of studio camera 1, which drifts toward a target. `skillBoardAnchorUpdate` sets the target of the record. When the field at +0x4C is set the anchor is the fixed point (14, -16, 31) and the rotation target has x = 0.5, a view of the whole board from further away. The record is the `CameraActor` of `include/main/cameraActor.h`, which names the field `nodeListHidden`. The □ button flips it on the board steps 8 and 9 of `src/main/mainMenu.c`, and the button text passed to `sceneKeyGuideSetup` is message 0x26 "All" while it is off and message 0x2D "Expand" while it is on. While it is on in step 8 the list of the page stays hidden. Otherwise the anchor is `skillBoardCellPosition` of the two record fields at +0x44 and +0x48 (a page and a row), with y lowered by 1 and z set to 16, and the rotation target is zero. `skillBoardSpringStep(point, previous, anchor, 0.03)` then moves the camera travel position and the camera rotation.

1. The point moves by 0.03 times its distance to the anchor. When the distance is 0.002 or less, a fixed default offset is used instead.
2. The point moves on by 0.998 times its motion since the previous step (`point - previous`).
3. The point becomes the new previous point.

The motion term keeps almost all of the last step, so the camera glides toward the cell and settles slowly.

The board has four pages of cells. `skillBoardCellPosition(position, page, row)` places them in the camera space. Its parameters are named row and slot in the source, but they are the page and the row. The x coordinate is `row * 4`. The y coordinate is taken from the list 2, -2, 6, -6 by `page & 3`. For page 2 the value `gSkillBoardRowOffset[row]` (0, 1.5, 0.5, 0, 0, 0.5, 1.5, 0) is subtracted from y and for page 3 it is added, which bends the two outer pages. Row 0 has 2 subtracted from y. The pages 0 and 1 therefore run left to right just above and below the centre, and the pages 2 and 3 run further out. `slotKindFromMode` gives the number of rows of a page: 8 for the pages 0 and 1 and 7 for the pages 2 and 3.

The draw runs in two passes, the first for pages 0 and 1, the second for pages 2 and 3.

1. `skillBoardCellsRender(record, pass)` renders the cells of the two pages into the offscreen page `gRenderStateBlock.texturePage`. It sets FRAME_1 to that page, clears it with `fontQueueSpriteReset`, sets the alpha scale to 0x80 and binds the menu atlas. The cells are 128 by 80 pixels, 4 per row, starting at (64, 40). Each cell is drawn by `skillBoardCellDraw` in `src/main/menuStatusWindows.c`, with bit 0 of its flags set for the cell that the record fields at +0x44 and +0x48 name and bit 1 copied from the record field at +0x50. In the second pass the cell of row 0 of each page is skipped. The quad step below draws row 0 only for page 0. At the end FRAME_1 is set back to the screen with `fontQueueDisplayFrameBuffer`.
2. The caller restores the alpha scale.
3. `skillBoardGridDraw(record, pass)` loads the camera matrix and sends the GS state: depth test always, the depth buffer with Z writes masked, the offscreen page as texture with linear filtering, and an additive blend (source colour times source alpha added to the screen). Only in the first pass it draws the lines that connect the cells. Then it switches to an additive blend with the alpha scale as the fixed alpha and draws each cell as a perspective quad with `skillBoardCellQuadDraw`.

`skillBoardGridSegmentDraw` draws one connecting line between two cells with `skillBoardLineSegmentDraw`. The colour is 0x5D317F on page 0, 0x7F285D on the other pages and 0x73665C toward row 7. The alpha is 160 when the row is available to the character and 32 otherwise, multiplied by the alpha of the row and by the alpha scale. A line inside one page is drawn from the cell to the middle point of the step. `skillBoardLineSegmentDraw` moves the line ends by 0.8 units toward each other on the sides that the direction mask names, projects them with `_CurRotTransPersClipScreen` and returns when an end is clipped. It draws the line, then for a horizontal line seven copies above and below, and for a vertical line seven copies to the left and right, 8 units (half a pixel) apart, with the alpha halved for each copy. A slanted line gets no copies. The copies give the lines a soft glow.

`skillBoardCellQuadDraw(position, u, v, level)` builds the four corners at plus and minus 1.6 in x and plus and minus 1.0 in y around the cell position, projects them and drops the whole quad when any corner is clipped. It draws a textured Gouraud triangle fan (PRIM 0x5D) that maps the 128 by 80 texels at (u, v) of the offscreen page, with perspective texture coordinates (ST divided by 512 and multiplied by the Q of each corner). The colour is the grey `level` with alpha 0x80, scaled by the alpha scale. The cell number `i` gives `u = (i & 3) * 128` and `v = (i >> 2) * 80`, the place where step 1 rendered it. The grey level is 0x80 for every cell except those of row 7. A cell of row 7 gets 0x14, which leaves it faint, unless `skillBoardLastRowNodeTest` passes for its page. Then it is 0x80 on the other pages. On the page that the record field at +0x44 names, the record halfword at +0x58 decides: below 0x400 the level stays 0x14, from 0x400 it jumps to 0x100 and falls back to 0x80 as the halfword grows to 0xC00, and above that it is 0x80. The halfword is the level of the second stepped value of the `CameraActor` (`steppedValues[1]`). It stays at 0x1000 until the player learns the node of row 7: step 12 of `src/main/mainMenu.c` sets it to 0 with the target 0x1000, and `stepValueTowardTarget` raises it by 16 per frame (16 times `gVsyncsPerFrame`). At 0x400 the cursor moves to row 7 and sound 0x1E plays, and at 0x1000 the step waits for the player. The cell of row 7 therefore stays faint for 64 frames, lights up twice as bright as the other cells and fades to the normal grey over the next 128 frames. The connecting lines toward row 7 follow the same rule with 0x20 as the faint value. A cell is drawn only when `skillBoardRowVisible` reports it.

After the two passes `fontQueueSpriteBlack` sets the Z buffer of the whole screen back to 0, so the menu layers drawn later are not hidden behind the board.

```mermaid
flowchart TD
    A["mainMenu.c<br/>skillBoardDrawPasses"] --> B["skillBoardAnchorUpdate<br/>spring step on studio camera 1"]
    B --> C["skillBoardCellsRender pass 0<br/>pages 0, 1 into the offscreen page"]
    C --> D["skillBoardGridDraw pass 0<br/>connecting lines with 7 fading copies,<br/>then perspective quads"]
    D --> E["skillBoardCellsRender pass 1<br/>pages 2, 3, row 0 skipped"]
    E --> F["skillBoardGridDraw pass 1<br/>perspective quads only"]
    F --> G["fontQueueSpriteBlack<br/>Z buffer back to 0"]
```

The subject of the board belongs to the page of the main menu, see [Main menu](../game/main-menu.md) and [Party and growth](../game/party-and-growth.md).

## Measuring text for text steps

The functions of `src/main/textStepMeasure.c` measure text for the text steps and the movie layers. `textMeasureLines(maxWidth, height, text)` splits a text at the two characters of a literal `\n`, which `textIsNewlineEscape` (`src/main/textPacketWrite.c`) recognises. `packetSlotAfterHeader` returns the address two bytes on and so steps over the pair. Each line is measured with `textLineWidth`, which skips newline escapes with `textSkipNewlines`, writes the line into the scratchpad at `0x70000000` with `textDrawPacket` and measures it with `xglFontGetStringWidth`. The function stores the widest line in `*maxWidth`, the line count in `*height` and returns the line count. `src/main/textStep.c` passes the `offsetX` and `offsetY` fields of a text step as the two outputs, so they receive the widest line and the line count. `src/main/selectBox.c` declares `textMeasureLines` with a different parameter list, `(f32 *pos, s32 placeMode, s32 id)`, than the definition.

`textStepBeginOpening(record)` sets the count at offset 0x38 of a record to 0 and sets the bit 0x2 of the flags word at offset 0 of the record. It works on text step and movie layer records (`src/main/textStep.c`, `src/main/messageRuntime.c`). See [Windows, balloons and menu widgets](ui-windows.md) for those records.

## The nj string layer

The nj string layer (`src/main/njString.c`) is the layout code of long messages. It does not draw text itself. It lays out lines, then writes the font codes of this page into a buffer and prints the buffer through the text queue. It includes `xgl_font_codes.h` for the opcode names. The layer has its own markup in angle brackets, which it translates.

| nj tag | Font command |
| --- | --- |
| `<colBBGGRR>` | `$colBBGGRR;` |
| `<cole>` | `$col` with the grey 0xC0C0C0 |
| `<sizeNN>`, `<sizee>` | `$zoomNN,NN;` and the return to the default scale |
| `<rubyb>`, `<rubys>`, `<rubye>` | `$rubyb;`, `$rubys;`, `$rubye;` |
| `<xN>`, `<x+N>`, `<x-N>` | `$axN;` with the pen x of the string plus N, the start of the measured line |

The button and attribute icons of the nj layer, such as the circle, cross, square and triangle buttons, L1, L2, R1, R2 and the attribute icons 0 to 4, are not drawn by the text queue. `njStringDrawIcons` and `njStringDrawWindowIcons` leave a gap in the text and draw the icons afterwards at the positions that they stored. They call `xglFontQueueFlaggedRow` for buttons and `fontDrawAtlasCell` for attribute icons. The text writes the codes `FONT_OP_STYLE`, `FONT_OP_SCALE`, `FONT_OP_CONFIG` with the default width and `FONT_OP_POS_X_0` or `FONT_OP_POS_X_1`, and calls `xglFontPrint` or `xglFontPrintDirect` and `xglFontGetStringWidth`. Its style prefix also uses the inline commands `$init;`, `$prop1;` and `$xx7,-1;`. See [the nj 2D layer](nj.md).

The message packet writer `src/main/textPacketWrite.c` belongs to the page [UI windows](ui-windows.md). Its packets carry their own tags, such as `<k>`, and it passes the text on to the queue.

## Users of the drawers

| Group | Files |
| --- | --- |
| Status, party and equipment windows | `src/main/menuStatusWindows.c` and the sheet files `src/main/sheetFrame.c` and `src/main/helpLine.c` |
| Battle result screen | `src/main/battleResultScreen.c` |
| Shop and scene list | `src/main/shopScreen.c`, `src/main/sceneList.c` |
| Database and Segment File screens | `src/main/battleHudWidgets.c` and the other `src/main/seVoice*.c` files, `src/main/segmentFile.c` |
| Save screen | `src/main/saveScreen.c` |
| Main menu | `src/main/mainMenu.c` |
| Loading, key guide and decode screens | `src/main/controllerScreen.c`, `src/main/keyGuide.c`, `src/main/dataMode.c` |
| Scene slots | `src/main/hudPanels.c` |

## All escapes at a glance

| Source | Form | Meaning |
| --- | --- | --- |
| Control code | `0x01` to `0x1B` plus operands | Table in [Control codes](#control-codes) |
| Inline command | `$name...;` | Table in [Inline commands](#inline-commands) |
| Format | `%d`, `%x`, `%b`, `%f`, `%s`, `%c`, `%$`, `%%` | Expanded by `xglFontPrintSub` |
| Button | `%button0` to `%button7` | Callback code, see [Button tags](#button-tags) |
| Literal break | `\n` | Line feed and code 7 or space and code 7 |
| nj tag | `<...>` | Translated by the nj layer |
