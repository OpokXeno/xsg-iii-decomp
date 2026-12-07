# Text and fonts

[← Back to the overview](../README.md) · [Files and resources](../architecture/files-and-resources.md)

This page describes how Xenosaga Episode III stores its text and the pictures of its letters. It covers the two font files, the character encoding that every text of the disc uses, the control codes, commands and tags written inside strings, the four `.txd` string tables, the narration scripts of the episode summaries with their `.mes` message files, and the places where other files keep text blocks. The record layouts of the battle, menu and minigame tables that hold some of these strings are on [Game tables](game-tables.md), and the script images that hold the dialogue are on [Scripts and archives](scripts-and-archives.md). The code that draws the text is described on [Fonts and text](../libraries/fonts-and-text.md).

Every number on this page was measured on the files of the US release. Group 00 of the archive is shared by both discs, so a file of group 00 is counted once. The tables say on how many files each statement was checked.

## Contents

- [Files at a glance](#files-at-a-glance)
- [Where text lives](#where-text-lives)
- [Character encoding](#character-encoding)
  - [Bytes below 0x80](#bytes-below-0x80)
  - [Two-byte pairs the font accepts](#two-byte-pairs-the-font-accepts)
  - [Single bytes from 0x80](#single-bytes-from-0x80)
  - [Pairs found in the data](#pairs-found-in-the-data)
  - [Japanese text on the disc](#japanese-text-on-the-disc)
- [Font files](#font-files)
  - [Purpose and loading](#purpose-and-loading)
  - [File layout](#file-layout)
  - [Pixel format](#pixel-format)
  - [Plane 0, the Latin sheet](#plane-0-the-latin-sheet)
  - [Planes 1 to 3, the kanji sheets](#planes-1-to-3-the-kanji-sheets)
  - [The proportional copy](#the-proportional-copy)
  - [The span table](#the-span-table)
  - [The mark sheet](#the-mark-sheet)
  - [The block at 0x1A0](#the-block-at-0x1a0)
  - [font0 against font1](#font0-against-font1)
- [Control codes in the data](#control-codes-in-the-data)
- [Inline commands in the data](#inline-commands-in-the-data)
- [Backslash escapes](#backslash-escapes)
- [Dialogue text in the scene scripts](#dialogue-text-in-the-scene-scripts)
  - [Tags](#tags)
  - [Speaker names](#speaker-names)
  - [Lines and pages](#lines-and-pages)
  - [Broken tags](#broken-tags)
  - [The window header](#the-window-header)
- [Text of the menu containers](#text-of-the-menu-containers)
- [Text in the battle scripts](#text-in-the-battle-scripts)
- [Text of the minigame](#text-of-the-minigame)
- [The .txd files](#the-txd-files)
  - [Counted table](#counted-table)
  - [Self-sized table](#self-sized-table)
  - [menutext.txd](#menutexttxd)
  - [synopsis.txd](#synopsistxd)
  - [devchk.txd](#devchktxd)
  - [discchg.txd](#discchgtxd)
- [Narration scripts and message files](#narration-scripts-and-message-files)
  - [The files](#the-files)
  - [Script syntax](#script-syntax)
  - [Message files](#message-files)
  - [How a narration line is drawn](#how-a-narration-line-is-drawn)
  - [Missing pictures and test files](#missing-pictures-and-test-files)
- [Movie and event captions](#movie-and-event-captions)
- [Unused text and leftovers](#unused-text-and-leftovers)
- [Open points](#open-points)
- [Source files](#source-files)

## Files at a glance

| File | Count | Size | Contents | Section |
| --- | --- | --- | --- | --- |
| `mnu\us\font0.bin`, `mnu\us\font1.bin` | 2 | 494,592 bytes each | Glyph images in four 2-bit planes, a span table and a 1-bit mark sheet | [Font files](#font-files) |
| `mnu\us\menutext.txd` | 1 | 15,388 | 907 strings of the main menus, counted table | [menutext.txd](#menutexttxd) |
| `mnu\us\synopsis.txd` | 1 | 46,700 | 166 strings of the story synopsis, self-sized table | [synopsis.txd](#synopsistxd) |
| `mnu\us\devchk.txd` | 1 | 1,182 | 20 strings of the start-up checks | [devchk.txd](#devchktxd) |
| `mnu\us\discchg.txd` | 1 | 559 | 13 strings of the disc change screen | [discchg.txd](#discchgtxd) |
| `mnu\pse\*.txt` | 6 | 1,327 to 9,889 | Narration scripts of the episode summaries | [Narration scripts](#narration-scripts-and-message-files) |
| `mnu\pse\us\*.mes` | 6 | 444 to 11,366 | Narration text, one block per cut | [Message files](#message-files) |
| `cf\us\*.sb` | 647 | see the script page | Scene scripts, 89,644 strings in their string tables | [Dialogue text](#dialogue-text-in-the-scene-scripts) |
| `bat\us\*.sb` | 68 | see the script page | Battle scripts, 936 strings | [Battle scripts](#text-in-the-battle-scripts) |
| `mnu\us\njBtlText.bin` and six other containers | 7 | 530 to 511,239 | Menu, Database and Segment File text | [Menu containers](#text-of-the-menu-containers) |
| `mg1\us\Message.Dat` | 1 | 44,133 | 933 strings of the minigame | [Minigame](#text-of-the-minigame) |
| `evt\us\*.txt`, `mov\us\*.txt`, `mov\us\bat\*.txt` | 179 | a few hundred bytes each | Captions of event and movie scenes | [Captions](#movie-and-event-captions) |

The font files and the `.txd` tables have one copy each, in group 00. The narration files are in group 00 as well. The captions are split over the groups: 96 battle captions in group 00, 36 event and 14 movie captions in group 10 (disc 1) and 18 event and 15 movie captions in group 20 (disc 2).

## Where text lives

The game draws all of its text with one font module, but the strings come from many kinds of files, and each kind has its own markup. Four drawing paths exist:

1. The dialogue window reads the strings of the scene scripts. It understands angle-bracket tags such as `<w15>` and `<f>` and the speaker name in square brackets.
2. The nj string layer draws the menu, Database and Segment File texts. It understands its own angle-bracket tags such as `<colBBGGRR>`, `<x24>` and `<ATR0>`, and turns any other bracketed word into a highlighted keyword.
3. The movie and narration screens rewrite backslash escapes such as `\n` and `\b` before they print.
4. The font module itself reads every string in the end. It understands control bytes below 0x20 and the dollar commands such as `$col404080;`. Every other path passes its dollar commands through unchanged.

| Carrier | Files checked | Strings | Encoding of the shown text | Markup |
| --- | --- | --- | --- | --- |
| String tables of the scene scripts | 647 | 89,644 | ASCII, Windows-1252 single bytes, a few EUC symbol pairs. Debug labels are Shift-JIS or EUC-JP | Dialogue tags, `\n`, a few dollar commands |
| String tables of the battle scripts | 68 | 936 | ASCII, EUC symbol pairs. Labels in Shift-JIS | nj colour tags, `\n` |
| `menutext.txd` | 1 | 907 | ASCII, Windows-1252, EUC symbol pairs | printf fields, `%button`, CR LF, dollar commands |
| `synopsis.txd`, `devchk.txd`, `discchg.txd` | 3 | 199 | ASCII, Windows-1252 | Backslash escapes, dollar commands |
| Menu containers | 7 | 3,874 | ASCII, Windows-1252, EUC symbol pairs | nj tags, `\n` |
| `Message.Dat` of the minigame | 1 | 933 | ASCII, EUC symbol pairs | `<s0>`, button tags, `\n` |
| Narration `.mes` | 6 | 106 messages | ASCII in two files, EUC-JP Japanese in four | CR LF, ruby commands |
| Captions | 179 | 5,388 lines | ASCII and one Windows-1252 byte | Dollar commands, `\n` |
| `cf\*.t` scene lists | 647 | | ASCII, one file with one high byte | Not text for the screen |

The diagram shows which path reads which carrier.

```mermaid
flowchart LR
    SB["Scene scripts cf/us/*.sb"] --> DW["Dialogue window"]
    BS["Battle scripts bat/us/*.sb"] --> NJ["nj string layer"]
    MC["Menu containers njDataText, DBC ..."] --> NJ
    MT["menutext.txd"] --> FM["Font module"]
    TX["synopsis, devchk, discchg .txd"] --> ESC["Backslash rewriters"]
    MES["Narration .mes"] --> NR["Narration screen"]
    CAP["Captions .txt"] --> MOV["Movie text layer"]
    DW --> FM
    NJ --> FM
    ESC --> FM
    NR --> FM
    MOV --> FM
    FM --> GS["Glyphs from font0.bin or font1.bin"]
```

## Character encoding

The font module reads text as bytes. A byte below 0x20 is a control code, a byte from 0x20 to 0x7F is ASCII, and a byte from 0x80 is either the first byte of a two-byte EUC-JP pair or a single character. The decision depends on a short list of pairs the font accepts.

### Bytes below 0x80

ASCII from 0x20 to 0x7E is drawn in one of two ways. The normal way draws the character from the mark sheet, an 8 by 8 picture, and advances the pen by 16 pixels. With the wide ASCII style (bit 1 of the `STYLE` control code, or the command `$han1;`) the character is first converted to its full-width EUC pair through a table in the executable, and that pair is drawn from the glyph images like any other. The window header of the dialogue, the start-up checks, the disc change screen and the narration screen all switch the wide ASCII style on, so their letters come from the glyph images.

Bytes 0x01 to 0x1B are control codes. The ones that occur in data files are listed in [Control codes in the data](#control-codes-in-the-data). A NUL ends a string everywhere.

### Two-byte pairs the font accepts

A byte from 0x80 starts a pair only when the pair is on the accept list of the font. The list is short. It holds every pair of rows 0xA4 and 0xA6 and a handful of symbols.

| First byte | Second bytes accepted | Characters |
| --- | --- | --- |
| 0xA1 | 0xBD, 0xDA, 0xDB, 0xDF, 0xEE, 0xF9, 0xFA, 0xFB, 0xFC | ― 【 】 × ℃ ☆ ★ ○ ● |
| 0xA2 | 0xA2 to 0xA6, 0xAA to 0xAD, 0xF6 | □ ■ △ ▲ ▽, → ← ↑ ↓, ♪ |
| 0xA3 | 0xB0 to 0xB9 | Full-width digits 0 to 9 |
| 0xA4 | any second byte other than 0 | Hiragana row |
| 0xA6 | any second byte other than 0 | Greek |
| 0xAD | 0xB5 to 0xB7 | Roman numerals Ⅰ Ⅱ Ⅲ |

Any other byte from 0x80 is a single character. The font turns it into the pair 0xA9 plus the byte, which selects glyph `byte + 128`. So a byte 0xE9 draws glyph 361, the letter é, and the byte after it is read as a new character. The bullseye ◎ (0xA1 0xFD) is not on the list, so it would draw as the two Latin characters ¡ and ý. A kanji pair such as 0xB0 0xA1 fails the list as well and draws as two Latin letters.

The flow below is the test the font runs on every byte. It is the same in the drawing loop, in the width functions and in the function that splits text into units for wrapping, so measured and drawn text always agree.

```mermaid
flowchart TD
    B["Next byte b"] --> Z{"b = 0?"}
    Z -- yes --> END["End of string"]
    Z -- no --> C{"b below 0x20?"}
    C -- yes --> CC["Control code and its operands"]
    C -- no --> D{"b is $ and a known command follows?"}
    D -- yes --> CMD["Inline command up to ;"]
    D -- no --> A{"b below 0x80?"}
    A -- yes --> ASC["ASCII: mark sheet, or full-width glyph with wide ASCII"]
    A -- no --> P{"b and next byte on the accept list?"}
    P -- yes --> PAIR["Pair: glyph index of the pair"]
    P -- no --> SGL["Single byte: glyph b + 128"]
```

The glyph index of an accepted pair comes from a fixed formula per row, which [Fonts and text](../libraries/fonts-and-text.md#glyph-indexes) lists. The low ten bits of the index select one of 1,024 images in the font file, and bits 10 and 11 select one of four 2-bit planes. Bit 12, which the formula adds to a few symbols, has no effect on the picture.

| Pair | Character | Glyph index | Image | Plane |
| --- | --- | --- | --- | --- |
| A1 BD | ― | 28 | 28 | 0 |
| A1 DA, A1 DB | 【 】 | 57, 58 | 57, 58 | 0 |
| A1 DF | × | 62 | 62 | 0 |
| A1 EE | ℃ | 77 | 77 | 0 |
| A1 F9 to A1 FC | ☆ ★ ○ ● | 0x1058 to 0x105B | 88 to 91 | 0 |
| A2 A2 to A2 A6 | □ ■ △ ▲ ▽ | 0x105F to 0x1063 | 95 to 99 | 0 |
| A2 AA to A2 AD | → ← ↑ ↓ | 0x1067 to 0x106A | 103 to 106 | 0 |
| A2 F6 | ♪ | 123 | 123 | 0 |
| A3 B0 to A3 B9 | ０ to ９ | 128 to 137 | 128 to 137 | 0 |
| A4 A1 to A4 A5 | hiragana ぁ to ぅ | 192 to 196 | 192 to 196 | 0 |
| A6 A1 to A6 D8 | Greek | 384 to 431 | 384 to 431 | 0 |
| AD B5 to AD B7 | Ⅰ Ⅱ Ⅲ | 564 to 566 | 564 to 566 | 0 |

Every pair the accept list lets through lands in plane 0. The kanji rows, which would land in planes 1 to 3, never pass the list.

### Single bytes from 0x80

Images 256 to 383 of plane 0 hold the 128 characters of the Windows-1252 code page from 0x80 to 0xFF, in code order. Image 256 is the euro sign, image 302 (byte 0xAE) the registered sign ®, image 361 (0xE9) é. The text files use this block for the accented letters of names, such as the ä of "Dämmerung", the ö of "Möbius Hotel", the â of "Rennes-le-Château" and the é and à of "déjà vu", and for the ® of "PlayStation®2". The table counts every single byte from 0x80 in the English strings of the disc.

| Byte | Character | Scene scripts | Menu containers | `.txd` files | Narration `.mes` | Captions |
| --- | --- | --- | --- | --- | --- | --- |
| 0xAE | ® | | 2 | 24 | | |
| 0xB0 | ° | 1 | | | | |
| 0xDC | Ü | | 2 | | | |
| 0xDF | ß | 1 | 4 | | | |
| 0xE0 | à | 1 | | 1 | | |
| 0xE2 | â | 8 | 17 | 7 | | |
| 0xE4 | ä | 5 | 20 | | 3 | 1 |
| 0xE9 | é | 11 | 36 | 2 | | |
| 0xEA | ê | | 6 | | | |
| 0xF6 | ö | 7 | | 6 | | |
| 0xFC | ü | | 1 | | | |

No string of the English text contains a byte from 0x80 to 0x9F as a single character, so the euro sign, the curly quotes and the other characters of that range are never used.

### Pairs found in the data

The English strings use EUC pairs only for symbols. The table counts the pairs of every carrier. The dialogue window and the nj layer also read four of these pairs inside angle brackets as button tags, see [Tags](#tags).

| Pair | Character | Scene scripts | Battle scripts | Menu containers | `.txd` files | Minigame | Use |
| --- | --- | --- | --- | --- | --- | --- | --- |
| A1 DF | × | 4 | | 2 | | 19 | Cross button |
| A1 FA | ★ | | | | 1 | | Menu mark |
| A1 FB | ○ | 26 | 1 | 6 | | 18 | Circle button |
| A2 A2 | □ | 3 | 1 | 8 | 1 | 16 | Square button |
| A2 A3 | ■ | | 56 | | | | Last character of every battle help page |
| A2 A4 | △ | 1 | 1 | 4 | 1 | 18 | Triangle button |
| A2 A5 | ▲ | | | | 1 | | Menu mark |
| A2 AA to A2 AD | → ← ↑ ↓ | 2 | | | | 12 | Directions |
| A2 F6 | ♪ | 1 | | | | | |
| A3 B1 | １ | | | | 1 | | A full-width digit 1 in `devchk.txd` |
| A6 B2 | Σ | 25 | 14 | 12 | | | "Erde Kaiser Σ" |
| A6 B8 | Ω | | | 10 | | | |
| A6 C1, A6 C2 | α β | | | 4 | | | |
| AD B5, AD B6 | Ⅰ Ⅱ | | | 20 | | | Roman numerals in names |

The full-width digit in `devchk.txd` sits after the closing bracket of "(DUALSHOCK®2)" in string 15, where it draws a stray "１".

### Japanese text on the disc

The disc holds a lot of Japanese text, in two encodings, but the US font cannot draw it. Kanji pairs fail the accept list, the hiragana images of plane 0 are empty, and the katakana indexes fall on accented Latin letters (see [Plane 0, the Latin sheet](#plane-0-the-latin-sheet)). Japanese text therefore appears only where the game never shows it, or in files that the US game never plays.

| Where | Files | Encoding | Shown in the game |
| --- | --- | --- | --- |
| Debug labels in the string tables of the scene scripts | every one of the 647 | Shift-JIS in some files, EUC-JP in others | No, they go to the debug print |
| Labels in the string tables of the battle scripts | 24 of 68 | Shift-JIS | No |
| `//` comments of the narration scripts | 6 of 6 | Shift-JIS | No |
| Narration messages `AC.mes`, `opening.mes`, `PP.mes`, `test.mes` | 4 of 6 | EUC-JP | No. `test.mes` belongs to episode 3, whose Data menu case is never enabled, see [Missing pictures and test files](#missing-pictures-and-test-files) |
| Strings 587 and 589 of `Message.Dat` | 1 | EUC-JP hiragana with the long vowel mark ー (0xA1 0xBC) | As the characters of the minigame passwords, see [Text of the minigame](#text-of-the-minigame) |

The encodings of the debug labels are described on [Scripts and archives](scripts-and-archives.md#string-table). A string counts as Shift-JIS when it holds a lead byte from 0x81 to 0x9F and decodes as Shift-JIS to kana or kanji. 46,723 strings of the scene scripts and 156 of the battle scripts are Shift-JIS by that test, and 21,416 strings of the scene scripts are EUC-JP. No battle script holds an EUC-JP label. The EUC bytes of `MUJ_B01.sb` and the other battle scripts are symbol pairs in English text: the Σ of "Erde Kaiser Σ", the ■ that ends each help page and four button symbols.

## Font files

### Purpose and loading

`mnu\us\font0.bin` and `mnu\us\font1.bin` hold the pictures of every character the game can draw from its glyph images, together with the widths of the proportional characters and a small sheet of 8 by 8 marks. Only one of the two is in memory at a time. The game reads `font1.bin` during start-up. The event viewer, the narration screen and the movie player read `font0.bin` when they start and `font1.bin` again when they end. The path is built from the template `mnu\xx\font0.bin`, with the language code written over `xx` and the digit of the font over the `0`.

| Property | font0.bin | font1.bin |
| --- | --- | --- |
| Size | 494,592 bytes (0x78C00) | 494,592 bytes (0x78C00) |
| SHA-1, first 12 digits | dc02239459e8 | a6bbfe12186b |
| Loaded by | event viewer, narration screen, movie player | start-up, and again when those screens end |
| Plane 0, span table, mark sheet | identical in both files | identical in both files |
| Kanji planes 1 to 3 | light strokes | bold strokes |

### File layout

The file has no header. It is three blocks at fixed offsets, and the code addresses each block by its offset. Both files were checked against this layout.

| Offset | Size | Contents |
| --- | --- | --- |
| 0x00000 | 1,024 × 0x1E0 bytes | Glyph images. Each image is 20 by 24 bytes, one byte per texel, rows top to bottom |
| 0x78000 | 512 × 2 bytes | The span table, the first and last ink column of each of the glyphs 0 to 511 |
| 0x78400 | 0x800 bytes | The mark sheet, 256 marks of 8 by 8 pixels at one bit per pixel |
| 0x78C00 | | End of file |

The diagram shows the three blocks in file order.

```mermaid
flowchart LR
    A["0x00000 glyph images<br/>1,024 images of 20 x 24 bytes<br/>four 2-bit planes per byte"] --> B["0x78000 span table<br/>512 pairs first, last column"]
    B --> C["0x78400 mark sheet<br/>512 x 32 pixels, 1 bit each"]
    C --> D["0x78C00 end"]
```

### Pixel format

Every byte of an image holds four independent pictures. Bits 0 and 1 belong to plane 0, bits 2 and 3 to plane 1, bits 4 and 5 to plane 2 and bits 6 and 7 to plane 3. Each 2-bit value is an ink level from 0 (empty) to 3 (full), so a plane is an anti-aliased picture with four levels. One image slot therefore stores four characters, and the file holds 4,096 glyph pictures in 1,024 slots.

| Bits | Plane | Glyph indexes | What the plane holds |
| --- | --- | --- | --- |
| 0 to 1 | 0 | 0 to 1,023 | Symbols, digits, Latin letters, Windows-1252, Greek, Cyrillic, box drawing, NEC symbols, the proportional copy |
| 2 to 3 | 1 | 1,024 to 2,047 | Kanji |
| 4 to 5 | 2 | 2,048 to 3,071 | Kanji |
| 6 to 7 | 3 | 3,072 to 4,095 | Kanji and the extra pairs of the pair tables |

The font module uploads one image to the graphics chip as an 8-bit indexed texture and draws it with one of four palettes. Bits 10 and 11 of the glyph index pick the palette, at 0x3FC0, 0x3FC4, 0x3FC8 or 0x3FCC in the chip's memory. A palette shows the two bits of its own plane and ignores the other six. The four palettes are not part of the font file. `xglFontBuildPacket` (`src/main/xgl_font.c`) sends them with the font state: the packet `gXglFontStatePacket` (`src/main/actorGroundShadow.c`) sets BITBLTBUF to address 0x3FC0 in 32-bit texels and a 32 by 32 rectangle, and the 4,096 bytes that follow it in the executable (0x4B1E90, the label `fontColorPatternA`) are the texels. The four 16 by 16 quarters of that block are the four palettes. All four give the same colours to the ink level of their plane: white with alpha 0 for level 0, 0x2A for 1, 0x55 for 2 and 0x80 for 3. The palettes therefore only make the coverage, and the colour of the text comes from the vertex colour of the sprite.

The worked example below is image 1, the comma 、 (EUC 0xA1 0xA2, glyph 1), as stored in `font1.bin`. The left column draws the plane 0 values with `.` for 0 and digits for 1 to 3. The right columns are the raw bytes of columns 0, 4, 8, 12 and 16 of the row. They hold non-zero bits for planes 1 to 3, the kanji that share the slot, while plane 0 shows the comma.

```
row  plane 0               bytes at x = 0, 4, 8, 12, 16
  4  ....................  00 20 08 28 08
  5  ....................  00 B4 A8 BC A8
 14  ....................  00 5C 94 18 24
 15  ...22...............  00 06 F0 F4 00
 16  ..1332..............  00 43 10 54 40
 17  ...1332.............  00 F3 04 08 F4
 18  ....232.............  00 62 0C 0C AC
 19  .....1..............  00 00 00 00 00
```

The value counts below cover all 491,520 image bytes of each file. Plane 0 is the same in both files. Planes 1 to 3 of `font1.bin` hold about 18 percent more ink than those of `font0.bin`.

| Plane | Ink sum, font0 | Ink sum, font1 | Texels at level 3, font0 | Texels at level 3, font1 |
| --- | --- | --- | --- | --- |
| 0 | 93,882 | 93,882 | 17,555 | 17,555 |
| 1 | 295,714 | 349,707 | 55,653 | 67,945 |
| 2 | 296,166 | 349,590 | 55,448 | 67,457 |
| 3 | 297,627 | 348,095 | 55,602 | 67,354 |

### Plane 0, the Latin sheet

Plane 0 holds 876 non-empty images, in the runs 1 to 16, 18 to 126, 128 to 189, 192 to 196, 256 to 497, 512 to 574, 577 to 592, 594 to 702, 704 to 765 and 768 to 959. The table gives the contents of each run, read from rendered sheets of both files. The image number equals the glyph index for plane 0.

| Images | EUC row | Contents |
| --- | --- | --- |
| 0 | A1 A1 | Blank, the picture of the full-width space |
| 1 to 93 | A1 | Punctuation and symbols in JIS order, 、 。 ， ． ・ ： ； ？ ！ and onward to ◇ at 93 |
| 94 to 127 | A2 | Symbols of row A2: ◆ □ ■ △ ▲ ▽ ▼ ※ 〒 → ← ↑ ↓ at 94 to 107, then signs of the columns 0xE0 to 0xFF, ♪ at 123 |
| 128 to 137 | A3 | Full-width digits ０ to ９ |
| 138 to 163 | A3 | Full-width capitals Ａ to Ｚ |
| 164 to 189 | A3 | Full-width small letters ａ to ｚ |
| 190, 191 | | Blank |
| 192 to 196 | A4 A1 to A4 A5 | ä, é, ê, Ä and ® in the first five hiragana slots |
| 197 to 255 | A4 | Empty, where the rest of the hiragana would be |
| 256 to 383 | A9 | Windows-1252 0x80 to 0xFF, the euro sign at 256 |
| 384 to 431 | A6 | Greek, capitals then small letters |
| 432 to 497 | A7 | Cyrillic |
| 512 to 543 | A8 | Box drawing |
| 544 to 563 | AD | Circled numbers ① to ⑳ |
| 564 to 573 | AD | Roman numerals Ⅰ to Ⅹ |
| 574 | AD | One more NEC symbol, the pair AD BF |
| 576 to 959 | | The proportional copy of glyphs 0 to 383, see below |

The katakana images (glyph indexes 288 and up for row A5) would overlap the Windows-1252 block at 256 to 383. In this font those slots show the Windows-1252 characters, so a katakana pair would draw an accented Latin letter. Row A5 is not on the accept list, so no text reaches it.

The full-width letters at 138 to 189 are the glyphs that ASCII letters use when the wide ASCII style is on. The table in the executable maps ASCII 0x41 to the pair 0xA3 0xC1, which is glyph 138, the A of this sheet. The full-width letters of this font are drawn as ordinary Latin letters, not as wide Japanese ones, so the text looks like normal English.

### Planes 1 to 3, the kanji sheets

Planes 1, 2 and 3 hold kanji in JIS order, starting at 亜, 唖, 娃, 阿 in image 0 of plane 1. Planes 1 and 2 use all 1,024 images and plane 3 images 0 to 1,003. The glyph index of a level 1 kanji is `0x400 + (row - 0xB0) × 94 + (column - 0xA1)`, so the 2,965 kanji of level 1 take the indexes 1,024 to 3,988, which ends at image 916 of plane 3. The pair tables of the font module, for rows 0xD0 and above, continue from index 3,989. Images 917 to 1,003 of plane 3 therefore hold the first 87 pairs of those tables.

The kanji are never drawn by the US game. Every row from 0xB0 fails the accept list of the font, so a kanji pair is split into two single bytes and draws as two Latin letters. The three kanji planes, three quarters of the file, are present but unreachable.

### The proportional copy

Proportional spacing draws a glyph from a second picture, 0x240 (576) images after the first. Images 576 to 959 of plane 0 hold that copy for glyphs 0 to 383. The copy matches the fixed pictures for the symbols, digits and letters. Its slots for glyphs 197 to 255, which are empty in the fixed half, hold a small centred dot. Glyphs from 384 up have no proportional copy and always advance by the fixed 19 pixels.

A fixed glyph is drawn from its own image, 19 of its 20 columns wide. A proportional glyph is drawn from image `n + 576`, from its left bound for the width the span table gives. Compact glyphs, which ruby annotations use, are drawn from the top 12 rows of the proportional image.

### The span table

The span table holds two bytes per glyph: the first and the last column that has ink in the proportional image. The font module widens the span by one column on each side.

| Field | Value |
| --- | --- |
| Entry | glyph `g`, at file offset `0x78000 + 2 × g` |
| Byte 0 | first ink column `lo` |
| Byte 1 | last ink column `hi` |
| Left bound | `lo - 1`, or 0 when `lo` is 0 |
| Drawn width | `(hi + 1) - left + 1` |

The table was checked against the pictures of both files. For 379 of the glyphs 0 to 383 the entry equals the ink columns of image `g + 576`. The other five entries, for glyphs 0, 17, 127, 190 and 191, belong to blank images and hold (0, 19). Entries 384 to 447 hold (0, 19) and entries 448 to 511 hold (0, 0). The drawn widths of glyphs 1 to 383 range from 4 to 21 pixels. The width of the blank glyph 0 does not come from the table but from the font state.

The worked example is the first 16 bytes of the table in `font1.bin`.

```
00078000: 0013 0206 0308 0406 0405 0b0c 0a0b 090b
```

| Glyph | Character | lo | hi | Left bound | Drawn width |
| --- | --- | --- | --- | --- | --- |
| 0 | full-width space | 0 | 19 | from the font state | from the font state |
| 1 | 、 | 2 | 6 | 1 | 7 |
| 2 | 。 | 3 | 8 | 2 | 8 |
| 3 | ， | 4 | 6 | 3 | 5 |
| 4 | ． | 4 | 5 | 3 | 4 |
| 5 | ・ | 11 | 12 | 10 | 4 |
| 6 | ： | 10 | 11 | 9 | 4 |
| 7 | ； | 9 | 11 | 8 | 5 |

The flow below is the width computation for one glyph.

```mermaid
flowchart TD
    G["glyph n"] --> F{"fixed cell width set?"}
    F -- yes --> FC["cell of that width, centred on column 11"]
    F -- no --> Z{"n = 0?"}
    Z -- yes --> BL["blank width from the font state"]
    Z -- no --> L{"n below 384?"}
    L -- no --> FX["fixed advance of 19 pixels"]
    L -- yes --> SP["read lo, hi at 0x78000 + 2n"]
    SP --> W["left = lo - 1 or 0<br/>width = hi + 2 - left"]
```

### The mark sheet

The last block is a 1-bit picture of 512 by 32 pixels, four rows of 64 marks. Each mark is 8 by 8 pixels and each byte holds one row of one mark, with the leftmost pixel in bit 7. The font module expands the sheet into a texture when it loads the file.

| Field | Value |
| --- | --- |
| Mark `c` | column `c & 63`, sheet row `c >> 6` |
| Byte of pixel row `y` of mark `c` | `0x78400 + ((c >> 6) × 8 + y) × 64 + (c & 63)` |
| Pixel order | bit 7 is the leftmost pixel |

The sheet is byte-identical in both font files. 253 of the 256 marks hold a picture. Marks 0x20, 0x80 and 0xC0 are empty. The table lists what the sheet shows, read from a rendering of the sheet.

| Marks | Contents |
| --- | --- |
| 0x00 to 0x0F | Hexadecimal digits 0 to 9 and A to F |
| 0x10 to 0x13 | Minus, point, a percent-like sign, colon |
| 0x14 to 0x17 | Four identical boxes with a diagonal |
| 0x18 to 0x1F | A flower, ×, △, □, ▶, ◀, ▲, ▼ |
| 0x20 to 0x7F | ASCII, with 0x5C drawn as the yen sign ¥ |
| 0x81 to 0xBF | Half-width katakana in JIS X 0201 order |
| 0xC1 to 0xFF | Hiragana in the same layout |

The marks 0x00 to 0x0F are the digits that the `HEX_DIGITS` and `NUMBER` control codes draw. The ASCII marks are what plain ASCII shows when the wide ASCII style is off. Marks are also drawn by the `GLYPH` control code and the `$markH;` command.

The worked example is the rows of four marks of `font1.bin`.

```
mark 0x00 '0'  70 88 88 88 70 00 00 00   .###.... #...#... #...#... #...#... .###....
mark 0x41 'A'  7C 82 82 82 BE 82 82 00   .#####.. #.....#. #.....#. #.....#. #.#####. #.....#. #.....#.
mark 0x5C '¥'  44 28 10 7C 10 7C 10 00   .#...#.. ..#.#... ...#.... .#####.. ...#.... .#####.. ...#....
mark 0x1C '▶'  80 E0 F8 FE F8 E0 80 00   #....... ###..... #####... #######. #####... ###..... #.......
```

### The block at 0x1A0

When the font module builds its set-up packet it sends 128 bytes from offset 0x1A0 of the font buffer eight times in a row, as a 16 by 16 texture of 32-bit texels, to the area of the graphics chip where single glyph images are uploaded. The 128 bytes are zero in both files. They are the last 64 bytes of image 0, the blank glyph, and the first 64 bytes (rows 0 to 3) of image 1, whose ink starts lower. The upload therefore clears the glyph upload area with zeros.

### font0 against font1

The two files differ only in planes 1 to 3. Every one of the 3,052 kanji images differs between the files, and no image has the same ink box in both. The kanji of `font0.bin` are drawn with thin strokes and those of `font1.bin` with thick strokes. Plane 0, the span table and the mark sheet are byte-identical.

| Block | Bytes | Equal in both files |
| --- | --- | --- |
| Plane 0 of the images | 1,024 images | yes |
| Planes 1 to 3 of the images | 3,052 non-empty images | no, every image differs |
| Span table | 0x400 | yes |
| Mark sheet | 0x800 | yes |

Since the kanji cannot be drawn, switching between the two files changes nothing that the US game shows. The switch has one more effect inside the font module: the font index decides which of the two pair tables for rows from 0xD0 is used. Those rows fail the accept list as well, so this has no visible effect either.

## Control codes in the data

Control codes are bytes below 0x20 followed by a fixed number of operand bytes. The full list is on [Fonts and text](../libraries/fonts-and-text.md#control-codes). Very few of them occur in data files, because most texts are written by hand and use the readable dollar commands instead. The table lists every control byte found in the text files of the disc.

| Bytes | Code | Where | Count | Effect |
| --- | --- | --- | --- | --- |
| 0x0D 0x0A | `EFFECT_MODE` with operand 10 | `menutext.txd` | 57 | Line break |
| 0x0D 0x0A | `EFFECT_MODE` with operand 10 | the six narration `.mes` files | every line | Line break, see [How a narration line is drawn](#how-a-narration-line-is-drawn) |
| `\31\3` written as text | `STYLE` 3 | `devchk.txd` | 20 | Proportional spacing and wide ASCII, after the octal escape is rewritten |

No string of the scene scripts, the battle scripts, the menu containers, the minigame or the captions contains a raw byte below 0x20.

The CR LF pair works as a line break by an accident of the code table. CR is 0x0D, the `EFFECT_MODE` code, which takes one operand byte. LF is 0x0A, and the operand value 10 is defined as a line break. A Windows line end inside a string therefore moves to the next line, the same as a single LF would, and the measuring functions treat it the same way. `menutext.txd` relies on this in its 57 multi-line help texts.

```mermaid
flowchart LR
    CR["0x0D, code EFFECT_MODE"] --> OP["operand byte 0x0A"]
    OP --> NL{"operand = 10?"}
    NL -- yes --> BR["line break: x back to the line origin, y down one line"]
    NL -- no --> FX["select effect 1 to 4"]
```

## Inline commands in the data

Inline commands start with `$` and end with `;`. The font module knows 18 of them, listed on [Fonts and text](../libraries/fonts-and-text.md#inline-commands). The table counts every command found in a data file. A colour is written as blue, green, red, so `$col404080;` is a red and `$col509030;` a green. The value 0x80 is the neutral level of a channel, so `$colc0c0c0;` is a light grey that is brighter than the plain text colour.

| Command | Scene scripts | `menutext.txd` | `synopsis.txd` | `discchg.txd` | Captions | Narration `.mes` |
| --- | --- | --- | --- | --- | --- | --- |
| `$axN;` | | | 6 | 3 | | |
| `$ayN;` | | | 5 | 3 | 177 | |
| `$az1;` | | | | 2 | | |
| `$rxN;` | | 2 (`$rx-32;`) | | | | |
| `$ryN;` | | | 2 (`$ry+3;`, `$ry0;`) | | | |
| `$init;` | | | | 2 | | |
| `$colBBGGRR;` | 29 | | 5 | | 81 (`$col707070;`) | |
| `$bgN;` | | | 4 (`$bg2;` ×3, `$bg3;`) | 2 (`$bg3;`) | | |
| `$zoomX;` and `$zoomX,Y;` | 4 | | 6 | | | |
| `$xxN,V;` | | | 3 (`$xx0,20;`) | | 177 (`$xx0,22;` or `$xx0,24;`) | |
| `$rubyb;`, `$rubys;`, `$rubye;` | | | | | | 5 sets in `opening.mes` |
| `$rubyyN;` | | | | | 177 (`$rubyy-4;`) | |
| `$prop1;` | | 5 | | 2 | | |
| `$han1;` | | 5 | | 2 | | |
| `$shadow`, `$alpha`, `$save;`, `$load;`, `$mark` | | | | | | |

The last row is empty: those five commands appear only in strings of the executable. The executable writes `$shadow+2,+3,000000;` into the header of every dialogue window, `$alpha0,1,0,1,0,0x80;` into the disc change screen and `$alpha0,1,0,1,0,%d;` into the crossfade of the synopsis.

The scene scripts use dollar commands in exactly 33 places. 29 are colour changes in seven messages, the game clear bonus and six messages that announce a learned skill. This is the skill message of `cf\us\4400.sb`:

```
Acquired Margulis's Sword.\nJin learned the $col509030;special attack$colc0c0c0;: $col404080;Lightning Waltz$colc0c0c0;.
```

The green `$col509030;` marks the kind of skill, the red `$col404080;` its name, and `$colc0c0c0;` returns to the grey of the text. The game clear bonus of `cf\us\1440.sb` adds `$col00FFFD;`, a yellow, for "CONGRATULATIONS!". The other four commands are two pairs of `$zoom15,16;` and `$zoom16;` in `cf\us\8140.sb` and `cf\us\8510.sb`, which narrow the letters of one long line so that it fits the window.

## Backslash escapes

A backslash in a data file is not read by the font module. Some readers rewrite backslash escapes into control codes before the text reaches the font, and the dialogue window and the nj layer read `\n` themselves. The table lists the escapes and the readers that understand them.

| Escape | Becomes | Readers | Found in | Count |
| --- | --- | --- | --- | --- |
| `\n` | line break (0x0A) | all of them | scene scripts, battle scripts, menu containers, minigame, `.txd` files, captions | 9,644, 145, 18,770, 470, 789, 362 |
| `\b` plus six characters | `CALLBACK` control code with the last of the six characters as the argument | movie text reader, start-up check reader | `synopsis.txd`, `devchk.txd`, `discchg.txd` | 4, 6, 4 |
| `\m` | the two digits "95" | start-up check reader | `devchk.txd` | 2 |
| a backslash and octal digits | the byte of that value | movie text reader, start-up check reader | `devchk.txd` | 40 (`\31` and `\3`) |
| a backslash and any other character | that character, without the backslash | start-up check reader | `devchk.txd` (`\K`) | 1 |

The six characters after `\b` are always `utton0` or `utton1`, so the escape reads `\button0` in the file. The rewriter takes the last digit as the argument of the callback. In the start-up checks the callback draws a button picture from the title screen, in the movie and synopsis screens it draws a button icon of the movie font. In both, button 0 is the confirm button and button 1 the cancel button.

The octal escape is computed with 16-bit arithmetic: the result is the value plus 0x100. The byte written is the low eight bits, but the loop that copies the string tests the 16-bit value against zero. An octal `\0` therefore writes a zero byte without ending the copy. No file uses it.

The worked example is string 0 of `devchk.txd`, with the bytes the start-up check reader writes for it.

| Text in the file | Bytes after the rewrite | Meaning |
| --- | --- | --- |
| `\31\3` | 0x19 0x03 | `STYLE` 3, proportional and wide ASCII |
| `\n\n` | 0x0A 0x0A | two line breaks |
| `Xenosaga III requires ` | the same text | |
| `\n` | 0x0A | line break |
| `\m` | `95` | the free space needed, in kilobytes |
| `\K` | `K` | the backslash is dropped |
| `B of free space to save data.` | the same text | |

The screen shows "Xenosaga III requires" and "95KB of free space to save data." on two lines.

## Dialogue text in the scene scripts

The 647 scene scripts `cf\us\*.sb` hold their strings in the string table of the script image, whose layout is on [Scripts and archives](scripts-and-archives.md#string-table). 7,552 strings in 398 of the 647 files are lines of dialogue. They start with the name of the speaker in square brackets and carry angle-bracket tags that the dialogue window reads. The other strings are the debug labels, names of events and files, and a few texts without a speaker such as tutorial lines, notes and the item messages.

### Tags

The dialogue window reads a tag when the text reaches it and skips everything up to the closing `>`. It treats the tags by their first letter. The four EUC symbol pairs and the shoulder button names are read as button pictures. A tag the window does not know is skipped without trace.

| Tag | Count | Meaning |
| --- | --- | --- |
| `<f>` | 6,366 | Stop. The window waits for the player to press a button. Always the last tag of the string |
| `<wN>` | 3,502 | Pause of `N × 20` time units before the text continues. Mostly `<w15>` (1,424) and `<w45>` (1,936). At the end of a string it is the pause before the window moves on by itself |
| `<lN>` | 2,104 | Number of rows of the window. In 2,101 of the 2,105 strings that have it, N equals the number of lines of the text |
| `<k...>` | 569 | Keyword. The text between `k` and `>` is shown and also handed to the window as a keyword entry |
| `<sN>` | 3 | Text speed. `<s4>`, `<s6>` and `<s9>` |
| `<○>` (0xA1 0xFB) | 26 | Picture of the circle button |
| `<×>` (0xA1 0xDF) | 4 | Picture of the cross button |
| `<□>` (0xA2 0xA2) | 3 | Picture of the square button |
| `<△>` (0xA2 0xA4) | 1 | Picture of the triangle button |
| `<L1>`, `<R1>`, `<R2>` | 1 each | Pictures of the shoulder buttons. `<L2>` is understood but not used |

The diagram shows how the window treats one tag.

```mermaid
flowchart TD
    T["text at a tag"] --> W{"letter after the bracket"}
    W -- "w" --> P["pause N x 20"]
    W -- "s" --> S["text speed N"]
    W -- "f" --> F["stop, wait for a button"]
    W -- "k" --> K["keyword: show the word, record it"]
    W -- "l" --> L["rows of the window"]
    W -- "other" --> B{"button pair or L1, L2, R1, R2?"}
    B -- yes --> BP["button picture"]
    B -- no --> X["nothing"]
    P --> N["skip to the closing bracket"]
    S --> N
    F --> N
    K --> N
    L --> N
    BP --> N
    X --> N
```

### Speaker names

A dialogue string starts with the speaker in square brackets, `[Shion]`. The window draws the name in its own name field and the rest of the string in the text area. 426 different names occur. The most frequent are listed below.

| Speaker | Strings | Speaker | Strings |
| --- | --- | --- | --- |
| Shion | 1,112 | Ziggy | 156 |
| Jr. | 504 | Margulis | 140 |
| Allen | 395 | Kevin | 136 |
| Jin | 263 | Canaan | 122 |
| chaos | 219 | Sellers | 119 |
| Juli | 178 | Miyuki | 111 |
| MOMO | 169 | Virgil | 111 |
| Wilhelm | 162 | Suou | 108 |

The names are written as the speaker is known at that point of the story, so the same person may appear under several names, such as "Professor" (105 strings) and "Dark Professor". A few names carry a trailing space, such as `[Cobretty ]` in `cf\us\1720.sb`. The window draws the space, so it has no visible effect.

### Lines and pages

A line break inside a dialogue string is written as the two characters `\n`. The longest line of any English string of the scene scripts has 70 characters. The table counts the lines of the 7,552 dialogue strings.

| Lines | Strings | Lines | Strings |
| --- | --- | --- | --- |
| 1 | 2,442 | 5 | 106 |
| 2 | 2,721 | 6 | 22 |
| 3 | 1,748 | 7 to 10 | 24 |
| 4 | 463 | 11 to 37 | 26 |

Most of the 50 strings with seven lines or more are documents and consoles read in the field, such as the sector notes of `cf\us\1300.sb` and the Federal Reports of `cf\us\1490.sb`. In them the square brackets hold the title of the document instead of a speaker, as in `[Federal Report 1]T.C. 4753\nThe Federation's first descent operation...`.

The scene scripts use two styles of dialogue string. Event scenes write the line plainly and end it with `<f>`, so the player advances each line by hand. 4,940 dialogue strings end that way. The people met in towns use `<lN>` at the start, `<w15>` between sentences and `<w45>` at the end, so their talk runs on its own. 2,012 dialogue strings end with a `<w>` tag.

```
[Shion]How about the café near the\nMöbius Hotel?<f>
[Iowa]<l4>You must be Ms. Shion Uzuki.<w15>\nWe've been expecting you.\nMr. Allen Ridgeley is waiting\nfor you at the <kMöbius Hotel>.<w45>
```

The second line is from `cf\us\1220.sb`. Its `<l4>` matches its four lines, the `<k...>` tag records "Möbius Hotel" as a Database term, and the é and ö are the single bytes 0xE9 and 0xF6.

### Broken tags

Some tags in the scene scripts are malformed. The dialogue window skips every tag it does not know, so each of them changes what the player sees.

| Tag | Count | Example file | Effect |
| --- | --- | --- | --- |
| `<45>` | 22 | `cf\us\1220.sb`, `1230.sb`, `1240.sb`, `1410.sb`, `2920.sb`, `2940.sb`, `3110.sb` | The `w` is missing, so the pause of 45 is lost and the window moves on at once |
| `<15>` | 12 | ten files from `cf\us\1112.sb` to `cf\us\3850.sb` | The pause of 15 is lost |
| `<3>` | 1 | `cf\us\3240.sb` | Skipped. It stands where `<l3>` or `<w3>` was meant |
| `<W45>` | 2 | `cf\us\2920.sb` | Capital W is not the pause tag, the pause is lost |
| `<wk15>` | 1 | `cf\us\2930.sb` | Starts with `w`, so it is read as a pause, but its number begins with the letter k |
| `<him>` | 1 | `cf\us\2940.sb` | The word "him" is not drawn |

The last one removes a word from the dialogue. The string reads:

```
[Matteo]<l3>Yeah.<w15> And even if they did\nget lucky and grab one, they'd find\n<him> waiting for them, right?<w45>
```

The window shows "they'd find" and then " waiting for them, right?" with the word missing.

### The window header

The dialogue window does not draw a string as it is stored. It first writes a header of control codes and commands from the executable, then copies the string with the tags removed, the buttons replaced by picture commands and `\n` replaced by a real line break. The header is the same for every dialogue window.

| Bytes | Code | Meaning |
| --- | --- | --- |
| 0x0B | `RESET` | Default state |
| 0x19 0x02 | `STYLE` 2 | Wide ASCII |
| 0x0D 0x02 | `EFFECT_MODE` 2 | Shadow |
| 0x12 0x10 0x10 | `SCALE` 16 by 16 | Natural size |
| 0x15 0x02 0x01 0x1B | `CONFIG`, sub-command 1 | Line height 27 |
| 0x0F 0x44 0x01 0x80 | `BLEND` | Normal alpha blending, text alpha 0x80 |
| `$shadow+2,+3,000000;` | command | Black shadow, 2 right and 3 down |
| `$rubyy-4;` | command | Ruby raised by -4 |
| `$prop1;` | command | Proportional spacing |
| `$xx3,0;` | command | No fixed cell, true proportional widths |

During movies the window uses a second header that differs in two places: the scale is 18 by 18 and the ruby rise `$rubyy-5;`.

```mermaid
flowchart LR
    H["header from the executable"] --> N["name field from the square brackets"]
    N --> B["body: tags removed, buttons as pictures, backslash n as 0x0A"]
    B --> E["trailer from the executable"]
    E --> Q["font queue"]
```

## Text of the menu containers

The seven containers `njBtlText.bin`, `njDBcommon.bin`, `DBC.bin`, `DBC2.bin`, `SegmentFileData.bin`, `njDataText.bin` and `MVtext.bin` in `mnu\us` hold the texts of the menus, the Database, the Segment File and the movie viewer. Their blocks and record layouts are on [Game tables](game-tables.md). All of their 3,874 strings, read from the 58 blocks of the seven files, are English ASCII with a few Windows-1252 letters and EUC symbol pairs. Many of them occur twice, because `DBC.bin` and `DBC2.bin` hold nearly the same text.

The strings are drawn by the nj string layer, which has its own set of angle-bracket tags. Unlike the dialogue window it does not skip an unknown tag. It reads any other bracketed text as a keyword and draws it in the red highlight colour f24040 up to the closing `>`.

| Tag | Count | Meaning |
| --- | --- | --- |
| `\n` | 18,770 | Line break |
| `<colBBGGRR>` | 440 | Text colour, written as `$colBBGGRR;` for the font |
| `<cole>` | 450 | Back to the text colour, the grey `c0c0c0` |
| `<xN>` | 170 | Moves the pen to N pixels right of the string's left edge |
| `<sizeNN>`, `<sizee>` | 0 | Zoom on both axes and back. Understood but not used in the containers |
| `<rubyb>`, `<rubys>`, `<rubye>` | 0 | Ruby annotations. Understood but not used |
| `<○>`, `<×>`, `<□>`, `<△>` | 4, 0, 8, 2 | Button pictures, 20 pixels wide |
| `<L1>`, `<L2>`, `<R1>`, `<R2>` | 2, 0, 6, 4 | Button pictures, 24 pixels wide |
| `<ATR0>` to `<ATR4>` | 2 each | Element attribute icons |
| any other `<word>` | 3,566 | Highlighted keyword, 410 different words |

The keywords are the Database terms. "Shion" is highlighted 90 times, "KOS-MOS" and "Gnosis" 88 times each, "U.M.N." 84 times. 66 of the 410 keywords contain a line break, such as `<Lost\nJerusalem>`, and the highlight runs on across the line. The tag and the text it marks are one and the same, so the brackets are never drawn.

```
Traps are items that can be placed by pressing the <R2> and\n<□> buttons simultaneously.
```

This help string draws the R2 button and the square button as pictures inside the sentence.

The flow below is how the nj layer reads an angle bracket.

```mermaid
flowchart TD
    A["bracket opens"] --> C{"cole?"}
    C -- yes --> G["grey c0c0c0"]
    C -- no --> D{"col followed by six digits?"}
    D -- yes --> CO["colour command"]
    D -- no --> X{"x followed by a number?"}
    X -- yes --> PX["pen to string x + N"]
    X -- no --> R{"ruby or size tag?"}
    R -- yes --> RS["ruby or zoom command"]
    R -- no --> BT{"button pair, L1 to R2 or ATR?"}
    BT -- yes --> IC["icon with a blank gap"]
    BT -- no --> HL["highlight colour until the closing bracket"]
```

## Text in the battle scripts

The 68 battle scripts `bat\us\*.sb` hold 936 strings. 711 are plain ASCII, 69 are English with EUC symbols, and 156 are Shift-JIS labels. The English strings are the battle help pages and messages such as the name of a boss attack. Their tags have the form of the nj string layer, not of the dialogue window: colours and `<cole>`, `<x150>` and button pairs. The help pages are shown by the battle message box of `src/main/battleHudWidgets.c`, which the battle natives `msgOpen`, `msgWait` and `msgClose` (`src/ov02/formation_records.c`) open, poll and close, and which draws its text with the nj line API. `battleMessageLayoutPage` ends a page at the marks ● (0xA1 0xFC), ■ (0xA2 0xA3) and ▲ (0xA2 0xA5) and replaces the mark with a page marker, and `battleMessageAdvance` goes on after the mark or closes the box at the end of the text.

| Tag or byte | Count | Use |
| --- | --- | --- |
| `<col848952>` | 37 | Teal titles of the help pages |
| `<colC16060>` | 33 | Blue for terms such as "Break" |
| `<colFFFFFF>` | 28 | White, after a highlighted term |
| `<col284680>`, `<col208080>` | 8 each | Orange and yellow highlights |
| `<cole>` | 5 | Back to the grey |
| `<x150>` | 4 | Column of a table in a help page |
| `<R1>`, `<R2>`, `<□>`, `<△>`, `<○>` | 2, 1, 1, 1, 1 | Buttons |
| `\n` | 145 | Line break |
| ■ (0xA2 0xA3) | 56 | Last character of every help page |
| Σ (0xA6 0xB2) | 14 | "Erde Kaiser Σ" |

The help text of `bat\us\UMD_B04.sb` shows the form:

```
When a character is hit by attacks, Break damage\naccumulates. When the gauge hits 100%,\nthat character enters the <colC16060>Break<colFFFFFF> state\nand is unable to act for two turns.■
```

Two strings hold a backslash that is not an escape: `bat_voice\CHRV_EVE1008` and `bat_voice\CHRV_EVE1009` are the names of voice files.

## Text of the minigame

`mg1\us\Message.Dat` holds the 933 strings of the minigame. Its layout, a table of 1,024 offsets and a text area at 0x2800, is on [Game tables](game-tables.md). 882 strings are plain ASCII, 49 carry EUC symbol pairs, and 2 are Japanese.

| Tag or pair | Count | Use |
| --- | --- | --- |
| `\n` | 470 | Line break |
| `<s0>` | 57 | Reveal speed 0, so the whole page appears at once. Always at the start of the string |
| `<○>`, `<×>`, `<□>`, `<△>` | 16, 17, 14, 16 | Button pictures |
| `<L1>`, `<L2>`, `<R1>`, `<R2>` | 5, 5, 7, 7 | Shoulder buttons |
| ○ × □ △ outside brackets | 2, 2, 2, 2 | The same symbols drawn as characters |
| ↑ → ↓ ← | 9, 1, 1, 1 | Directions |
| `[TIME RANK]`, `[NUMS RANK]` | 1 each | Headings in square brackets |

The rule book pages start with `<s0>` and a title indented by spaces:

```
<s0>                Game [Part 2 - Basic Controls]\n\n<○><×><△><□> -- Gimmick controls
```

The minigame reads the file with `loadingScreenRun` (`src/ov04/minigame_main.c`) and shows its strings in message windows, which are text steps of the main program ([HaKox](../game/minigames/hakox.md#the-text-table)). The `<s0>` that opens a rule book page is the reveal speed tag of the window markup, read by `textScanTags` (`src/main/textPacketWrite.c`, see [UI windows](../libraries/ui-windows.md#the-text-markup-of-a-message)).

Strings 587 and 589 are tables of hiragana separated by underscores, `あ__い__う__え__お__か…` and `ーっゃゅょぁぃぅぇぉ`. String 587 (0x24B) is the glyph table of the board passwords, which `boardPasswordToText` and the reader of `src/ov04/password.c` use to turn bytes into characters and back. String 589 (0x24D) is the list of characters that may not start a password line, read by `textIsNoLineStartChar` (`src/ov04/text_util.c`). The font files of the disc have no hiragana pictures.

## The .txd files

The four `.txd` files in `mnu\us` are string tables. They come in two layouts. `menutext.txd` starts with a count. The other three start directly with the offset table, whose first entry also gives the size of the table. In all four files the offsets ascend, every string starts right after the terminator of the one before, and nothing follows the last string.

| File | Layout | Strings | Table bytes | Empty strings | Reader |
| --- | --- | --- | --- | --- | --- |
| `menutext.txd` | counted | 907 | 3,632 | 347 | `messageTextGet`, no escape processing |
| `synopsis.txd` | self-sized | 166 | 664 | 0 | movie text reader, no disc digit |
| `devchk.txd` | self-sized | 20 | 80 | 0 | start-up check reader |
| `discchg.txd` | self-sized | 13 | 52 | 4 | movie text reader, with the disc digit |

### Counted table

One file, `menutext.txd`, uses this layout.

| Offset | Size | Type | Field |
| --- | --- | --- | --- |
| 0x00 | 4 | u32 | Number of strings, `n` |
| 0x04 | 4 × n | u32[n] | Offset of each string from the start of the file |
| 4 + 4n | rest | | The strings, each ended by a NUL |

The reader takes word 0 as the count and word `index + 1` as the offset of string `index`. It returns the address without looking at the text, so the font module receives the bytes exactly as stored. The file is loaded into the buffer arena under the key 0x09000004 by `src/main/optionsSceneReturn.c`, by the logo code of OV01 and by `src/ov02/test.c`.

The worked example is the start of `menutext.txd`.

```
00000000: 8b03 0000 300e 0000 360e 0000 3c0e 0000  ....0...6...<...
00000010: 470e 0000 4d0e 0000 540e 0000 5e0e 0000  G...M...T...^...
...
00000e30: 4974 656d 7300 4574 6865 7200 536b 696c  Items.Ether.Skil
00000e40: 6c20 4c69 6e65 0045 7175 6970 0053 7461  l Line.Equip.Sta
```

| Bytes | Value | Meaning |
| --- | --- | --- |
| `8b03 0000` | 907 | Number of strings |
| `300e 0000` | 0xE30 | String 0, "Items", right after the table (4 + 907 × 4 = 3,632) |
| `360e 0000` | 0xE36 | String 1, "Ether" |
| `3c0e 0000` | 0xE3C | String 2, "Skill Line" |

```mermaid
flowchart LR
    C["word 0: count 907"] --> T["words 1 to 907: offsets from file start"]
    T --> S["string area at 0xE30, NUL-terminated strings back to back"]
    R["messageTextGet(i)"] --> W["word i + 1"]
    W --> S
```

### Self-sized table

Three files use this layout: `synopsis.txd`, `devchk.txd` and `discchg.txd`.

| Offset | Size | Type | Field |
| --- | --- | --- | --- |
| 0x00 | 4 × n | u32[n] | Offset of each string from the start of the file. The first offset is also the size of the table, so `n = word0 / 4` |
| word 0 | rest | | The strings, each ended by a NUL |

Both readers turn every offset into an address in place and stop at the first string, which marks the end of the table. They stop at 0x400 words at the latest. Then they rewrite the backslash escapes of every string in place, as described in [Backslash escapes](#backslash-escapes). The movie text reader has one more rule. It is given a disc number, and when that number is above 0 it replaces every digit 0 to 7 outside a dollar command with the digit of that disc. `discchg.txd` is read with the number of the disc the game asks for, so "Please insert DISC 2" names the disc that is needed. `synopsis.txd` is read with 0, so its digits stay as they are.

```mermaid
flowchart TD
    L["file in memory"] --> R["offset to address, for each word until the first string"]
    R --> E["each string: rewrite escapes in place"]
    E --> B{"backslash?"}
    B -- "n" --> NL["0x0A"]
    B -- "b" --> CB["CALLBACK code, button digit as argument"]
    B -- "octal" --> OC["byte of that value"]
    E --> H{"byte from 0x80?"}
    H -- yes --> PR["copy it and the next byte unchanged"]
    E --> D{"digit 0 to 7 and a disc number above 0?"}
    D -- yes --> DG["replace with the disc digit"]
```

### menutext.txd

`menutext.txd` holds the labels and help texts of the main menus: the menu names "Items", "Ether", "Skill Line", "Equip", "Status", "Formation", "Segment File", "Database", "Options" and "U.M.N." as strings 0 to 9, the item and equipment screens, the options, the skill board and the save screens. 347 of its 907 strings are empty, slots kept for texts that the US release does not use.

Because the reader does no processing, the file carries the markup of the font module and of the C print functions directly.

| Markup | Count | Example |
| --- | --- | --- |
| CR LF line break | 57 | string 212, "All disks will be unequipped" CR LF "when the CPU is removed." |
| `%s` | 10 | names filled in by the menu code |
| `%d` | 19 | numbers filled in by the menu code |
| `%button5`, `%button7` | 3, 1 | string 426, "Press %button5 to return to default settings." |
| `%%%` | 1 | string 241, "%%% already set." |
| `$han1;$prop1;` | 5 | strings 320 to 324 of the screen adjustment |
| `$rx-32;` | 2 | strings 25 and 26, "Normal Mode" and "Auto Mode", moved 32 pixels left |
| ® (0xAE) | 17 | "PlayStation®2" |
| ö (0xF6) | 2 | "Möbius" |
| ▲ (0xA2 0xA5) | 1 | string 324, the brightness test icon |
| △ (0xA2 0xA4) | 1 | string 344, in brackets |
| ★ (0xA1 0xFA) | 1 | string 641, the whole string |

The `%buttonN` tags are rewritten by the font module into a callback that leaves a gap and draws the button picture after the text. String 241, "%%% already set.", does not go through printf. The status windows of `src/main/menuStatusWindows.c` pass it to `fontFormatPlaceholderNumber(text, count, '%')` of `src/main/menuBackground.c` with the number of active slots of the character (`recordActiveSlotCount`). That function replaces each `%` with the next digit of the number, from the most significant, and a `%` left over after the last digit with the code 7, which the font module skips (see [Fonts and text](../libraries/fonts-and-text.md#control-codes)). A count of 2 prints "2 already set.". Strings 850, 852, 854, 856 and 858 are headings in square brackets, such as `[Learning Skills]`, followed by the help text in the next string.

String 344 is the pause screen:

```
CR LF CR LF PAUSE CR LF CR LF <△> button: skip and proceed CR LF START button: cancel pause
```

The string is drawn by `njPlaneDrawMessageZTest` in `src/main/njPlane.c` through the line API of the nj string layer, not by the font module directly. `njStringLayoutLine` (`src/main/njString.c`) reads `<△>`, the pair 0xA2 0xA4 in angle brackets, as the tag of the triangle button picture, so the pause screen shows the button picture without brackets.

### synopsis.txd

`synopsis.txd` holds the "story so far" screen of the load menu. It has 166 strings: eight for the screen and 79 pairs of a story text and the current objective.

| Strings | Contents |
| --- | --- |
| 0 | `$ax320;$ay400;$bg2;$zoom24,16;$colff6060;Loading...` |
| 1 | `$ax368;$ay400;$bg2;$zoom24,16;$colff6060;\button0\button1:Start` |
| 2 | `$ax400;$ay400;$bg2;$zoom12;$colff6060;\button0\button1$ry+3;Back` |
| 3 | Style prefix of the story text, `$ax24;$ay48;$zoom14;$xx0,20;$col0000ff;` |
| 4 | Style prefix of the objective, `$ax24;$ay304;$zoom14;$xx0,20;$colffff00;` |
| 5 | "The story so far..." |
| 6 | "Current objective:" |
| 7 | Prefix of each line, `$ax48;$ry0;$zoom14;$xx0,20;$bg3;\n` |
| 8, 10, ..., 164 | Story text of row 1 to 79 |
| 9, 11, ..., 165 | Objective of row 1 to 79. A single "-" stands for no objective |

The story texts have 7 to 16 lines of up to 65 characters. The last pair, strings 164 and 165, is the game clear bonus: its text starts with "-" and the reader treats such a text in a special way. Its text names the square button with the pair 0xA2 0xA2 ("Press the □ button when selecting the scene to switch to "Swimsuit Mode"").

### devchk.txd

`devchk.txd` holds the messages of the memory card, display and controller checks that run before the title screen. Every one of its 20 strings starts with `\31\3`, the `STYLE` code 3 written as octal escapes.

| String | Text after the style prefix |
| --- | --- |
| 0 | "Xenosaga III requires" / "\m\KB of free space to save data." |
| 1 to 4 | No memory card, or not enough space, in slot 1, slot 2 or both |
| 5 | "Start the game?" with `\button0` Yes and `\button1` No |
| 6 | Insert a memory card with `\m`KB of free space |
| 7 to 9, 12 to 14, 16 to 19 | Only the style prefix |
| 10 | "Switch to Progressive Display?" with Yes and No |
| 11 | "Switched to Progressive Display." with a countdown "(Display will switch back in 99 seconds.)" |
| 15 | "Analog controller (DUALSHOCK®2) is not inserted." |

Two strings contain errors in the data. String 10 reads `button0 button: Yes / \button1 button: No`. The first button lacks its backslash, so the screen shows the word "button0" where the picture of the confirm button belongs. String 15 has the pair 0xA3 0xB1, the full-width digit one, after "(DUALSHOCK®2)", so the screen shows a stray "１" before the line break.

### discchg.txd

`discchg.txd` holds the disc change screen and the save prompt that comes before it.

| String | Text |
| --- | --- |
| 0 | `$init;$ax32;$ay64;$az1;$bg3;$prop1;$han1;`, the style of the screen |
| 1 | "Please switch to DISC 2" / "of Xenosaga Episode III." |
| 2 | "This is the wrong disc." and a request for DISC 2 |
| 3 | "There is no disc." and a request for DISC 2 |
| 4 | "Checking disc..." |
| 5 | `$ax64;$ay296; Press START button to start anyway.` |
| 6 to 9 | Empty |
| 10 | `$init;$ax32;$ay32;$az1;$bg3;$prop1;$han1;`, the style of the save prompt |
| 11 | "Save the game?" with `\button0` Yes and `\button1` No |
| 12 | "Proceeding without saving the game. Are you sure?" with Yes and No |

The screen prints string 0, then `$alpha0,1,0,1,0,0x80;` from the executable, then the selected message. The "2" of "DISC 2" is replaced by the disc digit when the file is read.

## Narration scripts and message files

The episode summaries of the Data menu of the title screen are narrated slide shows: pictures fade in and out, a voice track plays and text lines appear one after another. The screen itself is described on [Cutscenes, movies and narrated events](../scripting/cutscenes.md#narrated-events). Each show is a script in `mnu\pse` and a message file in `mnu\pse\us`.

### The files

The narration screen knows five scripts by episode number. The disc has six, two of which the screen never asks for.

| Episode | Script | Size | Cuts | Message file | Pictures | Logo | Started by |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | `episode1.txt` | 8,266 | 29 | `EP1.mes` | 71 reads from `EP1`, all present | `logo_ep1.tm2` | Data menu |
| 1 | `episode2.txt` | 9,889 | 40 | `EP2.mes` | 76 reads of 74 files from `EP2` | `logo_ep2.tm2` | Data menu |
| 2 | `ep_action.txt` | 4,588 | 16 | `AC.mes` | `pxysnap0000.tm2` 16 times, missing | `logo_act.tm2`, missing | nothing |
| 3 | `ep_pp.txt` | 1,334 | 3 | `test.mes` | `haikei.tm2` | `logo_pp.tm2` | A fifth case of the Data menu that the cursor cannot reach (the menu has four rows) |
| 4 | `test.txt`, missing | | | | | `logo_test.tm2`, missing | nothing |
| | `opening.txt` | 1,730 | 15 | `opening.mes` | none | | nothing |
| | `episode11.txt` | 1,327 | 3 | `test.mes` | `test.tm2` to `test5.tm2`, missing | | nothing |

All six scripts were parsed. In each the cuts are numbered 0 to n - 1 in order and `#MAXCUT` equals the number of cuts. The voice tracks are `arasuji/ep1_NN` for episode 0, `arasuji/ac_NN` for `ep_action.txt` and `arasuji/s020000_*` for `opening.txt`. `ep_pp.txt` reuses `arasuji/ep1_01` to `ep1_03`.

### Script syntax

A script is text with CR LF line ends. A line that starts with `#` is a directive, a line that starts with `//` is a comment, and other lines are ignored. The comments are Shift-JIS and explain the directives to the writer. The reader matches a directive name up to the first space or tab and reads its numbers with `sscanf`.

| Directive | Arguments | Meaning |
| --- | --- | --- |
| `#MAXCUT n` | count | Number of cuts. The reader allocates one 0x290-byte record per cut |
| `#MESFILE name` | file name | Message file, read from `mnu\pse\us` |
| `#CUT n` | cut number | Starts the cut. The lines up to the next `#CUT` belong to it |
| `#ADX name` | path without extension | Voice track of the cut |
| `#IMG_READ layer file` | layer 0 to 3, path | Picture of a layer, read from `mnu\pse` plus the path |
| `#IMG_FRAME layer t x y scale` | layer, start, position, percent | When and where the layer shows. The start is a frame count from the start of the cut (one frame is 1/60 second). The picture covers `x` to `x + 512 × scale / 100` and `y` to `y + 448 × scale / 100` |
| `#IMG_ANIM layer n` | layer, frames | Fade of the layer over `n` frames, a step of `128 / n` per frame |
| `#MESSAGE n` | message number | Used in the `.mes` file to start the text of cut `n` |

A layer number of 4 or more makes the reader stop with an error. None of the scripts has one.

`episode1.txt` uses the scales 100 and 70 and moves layers to (200, 200). Its `#IMG_ANIM` values are 60 except one 180. One `#IMG_FRAME` line, `#IMG_FRAME 0 240` in cut 1, has only two numbers. The reader still stores all five, so the position and scale of layer 0 are taken over from the `#IMG_FRAME` line before it, (0, 0) at 70 percent. `episode2.txt` puts every layer at (0, 0) with scale 100.

The worked example is the start of cut 0 of `episode1.txt`, with the comments left out.

```
#MAXCUT 29
#MESFILE EP1.mes
#CUT 0
#ADX arasuji/ep1_01
#IMG_READ 0 EP1/001_000001.jpg
#IMG_ANIM 0 180
#IMG_READ 1 EP1/001_000002_01.jpg
#IMG_FRAME 1 480 0 0 70
```

Layer 0 shows `EP1/001_000001.jpg` and fades in over 180 frames. Layer 1 shows the next picture from time 480 at (0, 0), scaled to 70 percent, which makes it 358 by 313 pixels.

```mermaid
flowchart LR
    S["episode1.txt"] -->|"MESFILE"| M["us/EP1.mes"]
    S -->|"IMG_READ"| P["EP1/*.jpg"]
    S -->|"ADX"| V["arasuji/ep1_NN voice"]
    M -->|"MESSAGE n"| C["text of cut n"]
    S -->|"CUT n"| C
```

### Message files

A `.mes` file holds one block of text per cut. A block starts with the line `#MESSAGE n` and runs to the next `#` or the end of the file. The lines are separated by CR LF. `EP1.mes`, `EP2.mes` and `opening.mes` start with an empty line.

| File | Size | Messages | Encoding | Used by |
| --- | --- | --- | --- | --- |
| `EP1.mes` | 7,266 | 29 | ASCII | `episode1.txt` |
| `EP2.mes` | 11,366 | 40 | ASCII, three ä (0xE4) in "Dämmerung" | `episode2.txt` |
| `AC.mes` | 5,004 | 16 | EUC-JP Japanese | `ep_action.txt` |
| `opening.mes` | 2,361 | 15 | EUC-JP Japanese, five ruby annotations | `opening.txt` |
| `PP.mes` | 444 | 3 | EUC-JP Japanese | nothing |
| `test.mes` | 512 | 3 | EUC-JP Japanese | `ep_pp.txt`, `episode11.txt` |

All six were checked: the messages are numbered 0 to n - 1 in order. For the five files that a script names, the number of messages equals the number of cuts of that script.

```
#MESSAGE 0
20XX A.D.
A mysterious plate-like object was found
at an archaeological dig around Lake Turkana,
located in northern Kenya.
```

The reader copies each block up to the next `#`, and skips the text `FRAME:n$` where it occurs, printing the frame number to the debug output. None of the six files contains it.

### How a narration line is drawn

The narration screen does not pass a message to the font as it is. For each line it writes a small header and then the line.

| Bytes | Code | Meaning |
| --- | --- | --- |
| 0x01, 255 - width / 2 | `POS_X` | Sets x and the line origin so that the line is centred on x = 256 |
| 0x0D 0x0A | `EFFECT_MODE` 10 | Line break, down to the next line at that origin |
| the line | | The text, up to its CR LF |

The width is the width of the line measured with the narration style `$bg0;$prop1;$han1;$xx0,24;$xx1,8;$xx2,0;$xx6,1;`, capped at 500 pixels. The header sets x itself, so every line is centred whatever position the screen gives the block. One line more appears every 60 frames. The circle button (pad bit 0x20) shows all lines of the cut at once, the cross button (pad bit 0x40) ends the show, and the next cut starts when the voice track has finished and every line is shown.

```mermaid
sequenceDiagram
    participant S as Script
    participant M as Message file
    participant N as Narration screen
    participant F as Font module
    S->>N: CUT n, ADX, IMG lines
    N->>M: block of MESSAGE n
    loop each CR LF line
        N->>N: measure the line, width capped at 500
        N->>F: POS_X 255 - width / 2, CR LF, line
    end
    F-->>N: lines drawn centred on 256
```

### Missing pictures and test files

The narration files show traces of work in progress.

- `ep_action.txt` reads `pxysnap0000.tm2` for all 16 cuts, and the file is not on the disc. Its message file `AC.mes` is Japanese and its logo `logo_act.tm2` is missing. No menu plays episode 2.
- `ep_pp.txt` names `test.mes` instead of `PP.mes`. Both files are test material in Japanese. Message 0 of `PP.mes` is a job advertisement ("■業務内容 ゲームの企画立案及びそのデータ作成", job description: planning games and making their data, followed by what to send and the terms). Message 1 is "あいうえお" and rows of "あ" with the word "ピクセルシェーダ" (pixel shader). Message 2 is a Japanese version of the opening text of `EP1.mes`. `test.mes` has the same three messages, except that message 0 starts with two lines of story about Jin and KOS-MOS before the job advertisement.
- Episode 3 is started by a fifth case of the Data menu (bit 0x10 of the menu mask), which the cursor of the four-row menu cannot reach. The bit is never set either: `dataMenuInit` (`src/main/dataMode.c`) builds the mask from the four rows only, one bit per row from 0x1 to 0x8, set when the story value `storyProgressOrClearGet` has reached the threshold of the row. Bit 0x4 plays episode 0 and bit 0x8 episode 1. If episode 3 ran, the screen would draw the Japanese of `test.mes` as pairs of Latin letters, because the font has no kanji or hiragana pictures that the text can reach.
- `opening.txt` and `opening.mes` are a Japanese narration of the opening, with five ruby annotations (`$rubyb;`, `$rubys;`, `$rubye;`). The movie caption `mov\us\s020000.txt` of disc 1 holds the English text of the same opening.
- `episode11.txt` is a three-cut test that reads `test.tm2` to `test5.tm2`, none of which exists, with `test.mes`.
- The picture `mnu\pse\test.jpg` (130,179 bytes) is read by no script. The folder also holds `haikei.tm2`, the background of `ep_pp.txt`, and three `.pxy` and `.txy` pairs `E3_EVE51` to `E3_EVE53`, which are not narration files.

## Movie and event captions

The captions of the event scenes and movies are text files next to the scene data. Their timing format belongs to [Movies, images and icons](movies-images-and-icons.md). This section covers their encoding only. All 179 files were read.

| Directory | Group | Files | First line |
| --- | --- | --- | --- |
| `mov\us\bat` | 00 | 96 | `00:00:00` TAB `$ay390;$xx0,22;$rubyy-4;` |
| `evt\us` | 10 | 36 | `00:00:00` TAB `$ay375;$xx0,24;$rubyy-4;$col707070;`, except the empty `s060600.txt` |
| `mov\us` | 10 | 14 | the same as `evt\us`, except `s020000.txt` |
| `evt\us` | 20 | 18 | the same |
| `mov\us` | 20 | 15 | the same |

Each line is a time of the form `00:01:00`, a TAB and a text. The first line carries only dollar commands that set the position, the line height, the ruby rise and, for the event and movie captions, a grey text colour. Lines with a time and no text stand between the captions, and every file that is not empty ends with the word `end`. A caption of two lines writes `\n` between them, which 362 lines do.

```
00:00:00	$ay375;$xx0,24;$rubyy-4;$col707070;
00:01:00	T.C. 4747 Planet Michtam
00:05:00
end
```

This is `evt\us\s000100.txt` of disc 1, complete. Its second line ends with LF instead of CR LF.

The 5,388 caption lines are ASCII except one: `mov\us\s100120.txt` of disc 2 has "It's the Dämmerung!" with the single byte 0xE4. No caption uses an EUC pair, a ruby annotation or an angle-bracket tag.

Two files differ from the form. `evt\us\s060600.txt` of disc 1 is empty, 0 bytes. `mov\us\s020000.txt` of disc 1 starts with the word `mono` and uses a positioned form, a time, then `x,y` and four optional fields, then the text, which draws the opening crawl line by line:

```
mono

00:05:00	30,30,30,00:10:00,60,One year has now passed since
00:05:00	30,50,,,,the battle in Old Miltian space.
```

## Unused text and leftovers

| Item | Where | What |
| --- | --- | --- |
| Kanji planes | both font files | 3,052 images of kanji in light and bold strokes that no text can reach |
| Hiragana slots 192 to 196 | plane 0 of both fonts | ä é ê Ä ® in the slots of ぁ to ぅ, with the rest of the hiragana empty |
| Proportional dots | images 773 to 831 of plane 0 | a small centred dot for each glyph from 197 to 255 |
| 347 empty strings | `menutext.txd` | slots for texts of other versions |
| Empty strings 6 to 9 | `discchg.txd` | unused messages |
| `<him>` and other broken tags | scene scripts | see [Broken tags](#broken-tags) |
| Missing backslash | `devchk.txd` string 10 | the word "button0" on screen |
| Stray "１" | `devchk.txd` string 15 | the pair 0xA3 0xB1 after "(DUALSHOCK®2)" |
| Japanese narrations | `AC.mes`, `opening.mes` | narration texts the US release never plays |
| Job advertisement | `PP.mes`, `test.mes` | test text in the narration folder |
| Missing narration files | `test.txt`, `pxysnap0000.tm2`, `logo_act.tm2`, `logo_test.tm2`, `test.tm2` to `test5.tm2` | named by the code or the scripts, absent from the disc |
| Hiragana tables | `Message.Dat` strings 587 and 589 | password glyph table and line-start list of the minigame, never readable with the US font |
| Empty caption | `evt\us\s060600.txt` of disc 1 | 0 bytes |

## Open points

The points that were open on this page are settled in the sections above.

## Source files

| File | What it holds for this page |
| --- | --- |
| `src/main/xgl_font.c` | Accept list, glyph index, control codes, inline commands, ASCII to EUC table, font loading |
| `src/main/fontWidth.c` | Width functions |
| `src/main/textPacketWrite.c` | Dialogue window: tag scan, header and trailer packets, speaker name |
| `src/main/njString.c` | nj string layer: colour, position, size, ruby, button, attribute and keyword tags |
| `src/main/systemMessageTable.c` | `messageTextGet`, the reader of `menutext.txd` |
| `src/main/game_movie.c` | Movie text reader for `synopsis.txd`, `discchg.txd` and the captions, synopsis and disc change screens |
| `src/ov01/logo.c` | Start-up check reader for `devchk.txd` |
| `src/main/NarrEv.c` | Narration screen: script directives, message blocks, line header |
| `src/main/dataMode.c` | Data menu of the title screen, which starts the narrations |
| `src/main/optionsSceneReturn.c`, `src/ov02/test.c` | Loaders of `menutext.txd` |
| `src/main/actorGroundShadow.c` | Font state packet with the palette upload |
