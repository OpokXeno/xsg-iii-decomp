# Maps and field data

A place of Xenosaga Episode III is described by two files. The place list
`cf\NNNN.t` is a short text file that names the map of the place, the
characters, enemies, objects, motions and effects it needs, and the sound
banks of its area. The map file `mdl\map\cf\<name>.map` is one packed
container that holds the scenery model (`pxy`), its textures (`txy`) and a
collision and layout section (`id`). The `id` section carries the floors
the characters walk on, the areas that pick a camera, a footstep sound or a
floor light, the spline paths of the field camera, the walls that scripts
switch on and off, the markers where a place puts the player, and a grid
index that speeds up the search for the triangle under a point. Battles use a
second family of the same container, `mdl\map\bat\<name>.map`, whose fourth
section is the sound bank of the stage.

Every byte layout on this page was checked with a parser on every file of its
kind: all 474 `.map` containers (404 field maps and 70 battle maps), the 260
non-empty `id` sections, the 67 sound bank sections of the battle maps and
all 647 place lists. These files sit in archive group 00, which holds the same
bytes on both discs, so every count holds for both. The parsers are the
reference for the counts: when a table says "260 files", every one of the 260
was read and the stated rule held in all of them unless the text names the
exceptions. The `pxy` and `txy` sections themselves are described on
[Models and textures](models-and-textures.md). How the game uses the data at
run time is explained in
[Maps and collision](../game/maps-and-collision.md),
[Map units](../game/map-units.md), [Field enemies](../game/field-enemies.md)
and [The field game](../game/field.md).

[← Back to the overview](../README.md) · [Files and resources](../architecture/files-and-resources.md)

## Contents

- [The formats at a glance](#the-formats-at-a-glance)
- [The map directories](#the-map-directories)
- [The map container (.map)](#the-map-container-map)
- [Place lists (cf\NNNN.t)](#place-lists-cfnnnnt)
- [How a place is loaded](#how-a-place-is-loaded)
- [The id section](#the-id-section)
- [Battle maps (mdl\map\bat)](#battle-maps-mdlmapbat)
- [Event scenery (mdl\map\ev)](#event-scenery-mdlmapev)
- [Place data that is not a file](#place-data-that-is-not-a-file)
- [Files nothing loads](#files-nothing-loads)
- [Source files](#source-files)

## The formats at a glance

The sizes are byte counts of the files as stored on the disc. "Payload" is
the size after unpacking, without the 64-byte container header. The field
maps are packed with the two-bit LZ method of the `Xc` container (version
0x0401), the battle maps are stored (version 0x0001). The packing itself is
described in [Files and resources](../architecture/files-and-resources.md).

| Files | Directory | Count | Stored size range | Stored total | Payload total | Reader |
| --- | --- | --- | --- | --- | --- | --- |
| `<map>.map`, field | `mdl\map\cf\` | 404 | 76 to 1,926,857 | 297,695,709 | 648,337,344 | `sceneSlotLoadRequest`, `slotZeroLoadDecode`, `stageSetup` |
| `id` section of a field map | inside the above | 260 non-empty | 412 to 439,296 | | 11,035,588 | `mapCollisionInit`, `mapRecordGroupFind` |
| `<map>.map`, battle | `mdl\map\bat\` | 70 | 108,096 to 1,396,736 | 56,736,832 | 56,732,352 | `battleMapModelLoad`, `battleMapModelBind` (OV02) |
| `dat` section of a battle map | inside the above | 67 non-empty | 18,432 to 114,688 | | 3,444,736 | `soundSlotLoadEvent` (OV02) |
| `NNNN.t` | `cf\` | 647 | 19 to 467 | 87,053 | | `gameIdFileLoad`, `sceneListParse` |
| `NNNN.sb` | `cf\us\` | 647 | 11,800 to 50,560 | 10,850,780 | | the script engine, see [The script VM](../scripting/sb-vm.md) |
| `*.pxy`, `*.txy` | `mdl\map\ev\` | 21 + 21 | 2,096 to 1,659,856 | 25,337,520 | | none. The event scenes read their copies in the `.xep` packs |
| `*.dap` | `snd\dat\` | 606 | 2,112 to 395,328 | 69,099,392 | | `gameLoopLoadStreams`, `gameLoopLoadSoundStream` |

The place scripts `cf\us\NNNN.sb` and the sound banks `snd\dat\*.dap` are
listed because the place list names them. Their formats are described on the
scripting and sound pages. This page covers what the place list says about
them.

## The map directories

`mdl\map\` has three subdirectories.

| Directory | Contents | Name table of the executable |
| --- | --- | --- |
| `cf\` | 404 field maps, `.map` | key 0x01000000, `gXcMdlMapCfNames`, 283 names |
| `bat\` | 70 battle maps, `.map` | key 0x01010000, `gXcMdlMapBatNames`, 69 names |
| `ev\` | 21 pairs of `.pxy` and `.txy` | none |

A file is addressed by a key: the high half selects a name table of the
executable, the low half is the 1-based index of the name in that table (see
[Files and resources](../architecture/files-and-resources.md)). Entry 0 of each
table is the directory, so the field table has 284 entries for 283 names and
the battle table 70 entries for 69 names. The tables 0x01100000
(`mdl\map\cf\tst\`) and 0x01110000 (`mdl\map\cf\chk\`) hold only their
directory in the executable file. `xcLoadTablesReset` copies
the 283 field names into both at run time. Neither directory exists on the
disc.

### Naming

The field maps are named `E3_` plus a three-letter area code and a two-digit
number, for example `E3_UMD01` or `E3_ELS05`. Variants of a map add
`_EVnn` (`E3_HAK01_EV01`) or `_nn` (`E3_MIK06_01`). The `E3_EVEnn` maps,
some with an `L` or `S` suffix, are scenery for event scenes. The test and
helper maps have other names: `O_TST`, `bg01` to `bg06`, `bgTt`, the 21
`brok_*` maps, `cursor`, `cursor01`, `cursor02`, `gimic01` to `gimic04`, `goal01` to `goal05`,
`nulblock`, `square`, `start01` to `start05`, `sym01` to `sym05`,
`triangle` and `yajirusi` ("arrow"). The battle maps are named after the
area with `_Bnn`, for example `HAK_B01`, and one generic stage
`batle_bg`.

The scenery section starts with a 16-byte name at `+0x10`. In 371 of the
385 field maps with scenery this name equals the file name. The 14 others
carry the name of the map they were copied from or a work name:
`E3_EVE41` holds `E3_EVE40`, `bgTt` holds `bg02`, `brok_Fs01` holds
`brok_Ts01`, `E3_EVE36` and `E3_EVE37` hold `test2`, and nine maps hold
`test` (`E3_DYU01_EV02`, `E3_EVE21`, `E3_EVE27` to `E3_EVE29`, `E3_EVE49`
and `E3_HAK01_EV01` to `E3_HAK01_EV03`). All 70 battle maps carry their own
name.

### Which maps the tables name

The table of key 0x01000000 has 283 names. 281 of them exist as files.
`E3_MIK24` and `E3_MIK25` are named but absent. 123 field maps on the disc
are not in the table. They are variants of other maps (`E3_MIK06_01`,
`E3_UMD07_01`), event scenery (`E3_EVEnn`, `*_EVnn`) and test and helper
maps.

| Group | Maps | In the table | Named by a place list |
| --- | --- | --- | --- |
| Full maps with an `id` section | 258 | yes | yes, all 258 |
| `E3_DYU13`, full map | 1 | yes | no |
| `O_TST`, full map | 1 | no | no |
| Scenery without an `id` section | 3 (`E3_MIK19`, `E3_ZCF07`, `E3_ZCF08`) | yes | no |
| Scenery without an `id` section | 122 | no | no |
| Empty shells, every section of size 0 | 19 | yes | no |

The 258 maps that the place lists name are exactly the maps of the table that
have an `id` section. A place never uses a map without collision data, and
every map with collision data except `E3_DYU13` and `O_TST` is used by at
least one place.

The 19 empty shells are `E3_CIT11`, `E3_DOU10` to `E3_DOU12`, `E3_ELS10`,
`E3_MOR10` to `E3_MOR13`, `E3_MUJ02`, `E3_MUJ03`, `E3_SYU13`, `E3_UMD09`,
`E3_UMD10`, `E3_ZCF01`, `E3_ZCF02` and `E3_ZCF09` to `E3_ZCF11`. Each is a
76-byte file: the 64-byte header and the packed form of a 64-byte payload
whose section table lists three sections of size 0. They still hold their
place in the name table.

The battle table has 69 names for 70 files. `SUI_B02` is on the disc but not
in the table. The 69 names pair one to one, by index, with the battle scripts
of key 0x06010000 (`bat\us\<name>.sb`), with one exception: index 69 is
`BSP_B01.map` in the map table and `batdat.bin` in the script table.

## The map container (.map)

Both map families use the `Xc` container of the archive (see
[Files and resources](../architecture/files-and-resources.md) and
[Scripts and archives](scripts-and-archives.md)). A 64-byte header names the
sections, and the payload starts with a table of (offset, size) pairs that
locates them. The game unpacks the whole payload into one memory block and
then reads the sections through that table.

### The header

The header was checked on all 474 maps.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 2 | char[2] | magic | `Xc` in all 474 |
| `+0x02` | 2 | u16 | version | 0x0401 (two-bit LZ) in the 404 field maps, 0x0001 (stored) in the 70 battle maps |
| `+0x04` | 4 | u32 | unpackedSize | Payload size after unpacking. A multiple of 64 in all 474 |
| `+0x08` | 4 | u32 | storedSize | Bytes after the header. The file size is 64 + storedSize in all 474 |
| `+0x0C` | 2 | s16 | sectionCount | 3 in the field maps, 4 in 68 battle maps, 3 in 2 battle maps |
| `+0x0E` | 2 | char[2] | `Xp` | Marks the section names as present. Set in all 474 |
| `+0x10` | 48 | char[] | names | The section names, each with its NUL, packed one after the other: `pxy\0txy\0id\0` or `pxy\0txy\0id\0dat\0`. The rest is zero |

### The section table

The payload starts with `sectionCount` pairs of 32-bit words. Offsets count
from the first byte of the payload. The table is padded with zeros to 0x40,
which was true in all 474 files.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 4 | u32 | pxyOffset | Scenery model, 0x40 whenever the section is present |
| `+0x04` | 4 | u32 | pxySize | 0 for an absent section |
| `+0x08` | 4 | u32 | txyOffset | Textures |
| `+0x0C` | 4 | u32 | txySize | |
| `+0x10` | 4 | u32 | idOffset | Collision and layout |
| `+0x14` | 4 | u32 | idSize | 0 in 144 field maps and in all 70 battle maps |
| `+0x18` | 4 | u32 | datOffset | Battle maps only |
| `+0x1C` | 4 | u32 | datSize | Battle maps only. 0 in `batle_bg` |
| up to `+0x3F` | | | | zero |

In all 455 maps with at least one section, the first section starts at 0x40,
each section starts on a 64-byte boundary and the sections follow in table
order without overlap. The payload ends 0 to 48 bytes after the last section,
so that its size is a multiple of 64. The `pxy` section begins with the magic
`pxy\0` and the `txy` section with `txy\0` in all 455.

The code reads this table through the structure `XcPayloadLinks` of
`include/main/xc_decode.h`, whose fields are named `firstOffset`,
`firstPresent`, `secondOffset`, `secondPresent` and so on. The
"Present" words are the section sizes. The code uses them as presence flags
(a size of 0 means an absent section), and the name comes from that use.

The following diagram shows the unpacked payload of a field map.

```mermaid
flowchart TB
    subgraph payload["unpacked payload of E3_UMD01.map (2,691,072 bytes)"]
        T["+0x000000 section table<br/>(0x40, 1654512) (0x193F40, 1027536) (0x28ED40, 8848)"]
        P["+0x000040 pxy<br/>scenery model, 1,654,512 bytes"]
        X["+0x193F40 txy<br/>textures, 1,027,536 bytes"]
        I["+0x28ED40 id<br/>collision and layout, 8,848 bytes"]
        Z["+0x2915D0 48 bytes of padding"]
        T --> P --> X --> I --> Z
    end
```

### Example: E3_UMD01.map

`E3_UMD01` is the first map of the game. Its file is 1,186,894 bytes. The
header reads as follows.

```
000000  58 63 01 04 00 10 29 00 0e 1c 12 00 03 00 58 70   Xc, 0x0401, unpacked 0x291000, stored 0x121C0E, 3 sections, Xp
000010  70 78 79 00 74 78 79 00 69 64 00 00 00 00 00 00   "pxy" "txy" "id"
000020  00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
000030  00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
```

The unpacked size 0x291000 is 2,691,072 bytes, the stored size 0x121C0E is
1,186,830 bytes, and 64 + 1,186,830 is the file size. After unpacking, the
payload starts with the section table.

```
000000  40 00 00 00 f0 3e 19 00 40 3f 19 00 d0 ad 0f 00   pxy at 0x40, 0x193EF0 bytes, txy at 0x193F40, 0x0FADD0 bytes
000010  40 ed 28 00 90 22 00 00 00 00 00 00 00 00 00 00   id at 0x28ED40, 0x2290 bytes
000020  00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
000030  00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
```

Over all 404 field maps the packed files hold 297.7 million bytes for 648.3
million bytes of payload, 46 percent.

## Place lists (cf\NNNN.t)

Every place of the game has a number, and `cf\NNNN.t` is the resource list
of place `NNNN`. The game reads the list before it enters the place and
learns from it which map to load, which character and object models and which
motion packs to keep ready, which enemies may appear, which effects to
preload and which sound banks to send to the sound processor. The script of
the place is a separate file, `cf\us\NNNN.sb`, with the same number. Every
one of the 647 lists has its script, and every script has its list.

### Text form

A list is plain ASCII text with CR LF line ends. This holds for 646 of the
647 files. `8345.t` contains four bytes 0x82 0x50, the Shift-JIS full-width
digit "１", inside four effect names (`ee１00_003` to `ee１00_006`). The
lists are 19 to 467 bytes long, 135 bytes in the median. Each line is one
command: a word, a separator, then the arguments. 3,354 of the lines use a
tab after the command word, the others a space. Blank lines between groups
of commands are common. A line that starts with `#` is a comment, and a line
that starts with `$` ends the list. All 647 files end with a `$` line and
none has text after it. 643 files start with a blank line, two (`8075.t`,
`8135.t`) start directly with `map`, and two (`8120.t`, `8705.t`) with
two blank lines. Twelve comment lines appear, all of them commands that were
switched off, such as `#map 3 E3_MEV16` or `#act C3jin00`.

The parser is `sceneListParse` in `src/main/sceneResourceList.c`. It clears
the record, then cuts the text into lines at every CR, LF or NUL. Empty lines
and lines starting with `#` are skipped. A line starting with `$` stops the
parse. For any other line it reads the first word with `sscanf("%s")` and
looks it up in `gSceneCommandTable`, which pairs eight command names with a
handler. The handler gets the whole line. An unknown word is ignored. All
5,314 command lines of the 647 files use one of the eight known words.

### Commands

| Command | Arguments | Handler | What it does | Lines | Files |
| --- | --- | --- | --- | --- | --- |
| `map` | mode, map name | `sceneListMapLine` | Sets the mode of the place and the key of its map | 647 | 647 |
| `act` | model name | `sceneListActLine` | Adds a character model and its motion pack (at most 32) | 1,559 | 340 |
| `ene` | model name or `NULL` | `sceneListEneLine` | Adds an enemy model with its field and battle motion packs (at most 4) | 774 | 216 |
| `mdl` | model name | `sceneListMdlLine` | Adds an object model (at most 32) | 325 | 196 |
| `mot` | pack name | `sceneListMotLine` | Adds a motion pack (at most 32) | 308 | 261 |
| `effect` | effect file name | `sceneListEffectLine` | Adds an effect to preload (at most 32) | 686 | 263 |
| `event` | event name | `sceneListEventLine` | Stores the name of an event scene | 67 | 67 |
| `mapse` | `C` zone or `L` name | `sceneListMapseLine` | Stores the names of the area sound banks | 948 | 505 |

The parser was rebuilt in Python and run on all 647 files. No file exceeds a
capacity: the largest counts are 13 `act`, 4 `ene`, 7 `mdl`, 3 `mot` and
21 `effect` lines. Every file has exactly one `map` line.

### The map line

`sceneListMapLine` reads the line with `sscanf("%s %c %s")`: the command
word, one character, and the map name. The character is the mode. A digit
from 0 to 6 is taken as its value, and the letters of the string
`gSceneModeChars` = "TDBERMG" stand for 0 to 6 in that order. Any other
character gives mode 0. The map name is looked up in the name table of key
0x01000000 with `xcKeyFindByName`, which compares names exactly and returns
0 for `NULL`. The mode goes to `+0x04` of the record and the map key to
`+0x08`.

All 647 map lines carry a mode character. Both spellings occur, often for the
same mode.

| Mode | Letter | Files | Spelled as letter | Spelled as digit | Place numbers | Map | Other content |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | T | 59 | 25 | 34 | 1110 to 3350 | yes | characters, effects, both sound banks, no enemies |
| 1 | D | 192 | 152 | 40 | 185 from 1010 to 4999, 7 from 8000 to 9240 | yes | enemy lines in 182, effects, both sound banks |
| 2 | B | 34 | 31 | 3 | 6000 to 6520 | `NULL` | only enemy lines |
| 3 | E | 255 | 23 | 232 | 8000 to 9248 | yes | characters in 251, motion packs in 197, sound banks |
| 4 | R | 67 | 67 | 0 | 7000 to 7650 | `NULL` | one `event` line |
| 5 | M | 36 | 36 | 0 | 7005 to 7710 | `NULL` | nothing |
| 6 | G | 4 | 4 | 0 | 5010 to 5040 | `NULL` | nothing |

The table shows what the files of each mode hold. Mode 0 and 1 are the field
places, mode 1 being the places where enemies roam. Mode 2 places are battles
without a map of their own: their `ene` lines name the enemies of the
fight. Mode 3 places are event rooms that reuse a field map, with motion
packs of event scenes (`me_021100` and similar) and an event sound bank.
Mode 4 places name an event scene file with `event`. Mode 5 and mode 6
places are empty apart from their `map` line, so what they show is decided
by their script.

The 506 map names of modes 0, 1 and 3 all resolve to a file. Together they
name 258 different maps. `E3_ELS01` is the map of 16 places, `E3_DYU08` of
12, `E3_ELS03` and `E3_DYU01` of 9 each.

### The other commands

Each list command stores keys found by name in the name tables of the
executable (see [Files and resources](../architecture/files-and-resources.md)).

| Command | Tables searched, in order | Result on the disc |
| --- | --- | --- |
| `act` | 0x0200 `mdl\chr\pc\`, 0x0201 `mdl\chr\npc\`, 0x0202 `mdl\chr\cfn\`, 0x0203 `mdl\chr\cit\`, 0x0204 `mdl\obj\`, 0x0205 `mdl\ene\`, 0x0206 `mdl\rob\pcr\`, 0x0207 `mdl\rob\npr\`, 0x0208 `mdl\etc\` | all 1,559 found: 698 in 0x0200, 316 in 0x0201, 221 in 0x0202, 143 in 0x0206, 126 in 0x0203, 39 in 0x0205, 15 in 0x0204, 1 in 0x0207 |
| `ene` | 0x0205 `mdl\ene\` | 407 found, 367 `NULL` |
| `mdl` | 0x0204 `mdl\obj\`, 0x0208 `mdl\etc\`, 0x020B `mdl\pac\` | all 325 found |
| `mot` | 0x0300 `pac\cf\`, 0x0301 `pac\bat\` | 307 found. `1990.t` names `ex016`, which no table has |
| `effect` | the file `ef\esd\<first three letters>00\<name>.esd` | 681 exist. `4420.t` names `ce018_021`, which is absent, and the four Shift-JIS names of `8345.t` cannot exist |
| `mapse C` | `snd\dat\<zone>.dap` | 442 of 444 exist. The zone `MEV` of `8880.t` and `8885.t` has no bank |
| `mapse L` | `snd\dat\<name>.dap` | 499 of 504 exist. `REN05` (`2150.t`), `DOU06` (`2760.t`, `2790.t`), `me_080060` (`8785.t`) and `me_024300` (`8957.t`) are absent |

An `act` line stores two keys, the model and its motion pack.
`sceneListActLine` takes the model name, finds the name of its motion pack
through the rename table `gNameMapTable` of `src/main/nameMap.c` (433 pairs
of names), and looks that up in tables 0x0300 and 0x0301. A second table,
`gResourceKeyReplacements`, replaces some motion packs by a random choice
(`resourceKeyReplace`). An `ene` line stores three keys: the enemy model
and its motion packs for the field (table 0x0300) and for battle (0x0301).
The name is compared with `NULL` without regard to case. An enemy name that
no table holds is dropped, while a `NULL` line keeps its slot with key 0. 180
of the 192 mode 1 lists hold exactly four `ene` lines, many of them `NULL`.
`sceneListSubmitKeys` sends every key of the record to the resource
pool. The enemy keys go only when the mode is 1 or 2, through
`sceneListQueueReplaceRead` under the tags 0xCF040000 + i (model), 0xCF040200 + i
(field motion pack) and 0xCF040100 + i (battle motion pack), so that the slot
`i` of a new place replaces the enemy of the old one.

An `effect` name goes through `srsParseEffectFileName` (`src/main/srs.c`),
which turns a name such as `ce001_005` into an effect number. The prefix
picks the kind: `pe` 0, `ce` 1, `ee` 2, `ef` 3. On this disc 673 effect
lines use `ce` and 13 use `ee`. `srsBuildAssetName` then builds the path
`ef\esd\ce000\ce001_005` from the first three letters. The effect files are
described in [Effects](effects.md).

The `event` name goes to the first of three 16-byte name records at
`+0x2D4`. The 67 event names are scene numbers from `s000100` to
`s094010`, and every one of them has an event pack `evt\<name>.xep` and an event file
`evt\<name>.xev` in the story groups. When a mode 4 place starts,
`gameSetupSceneNatives` in `src/main/gameScene.c` passes this record to
`eventViewerResetStart`, which resets the event viewer and opens the event
file of that name (`xenoActorEventOpenFile`). `stateBlockCommit` copies the
lists of the entered place to +0x310 of the game state block, so the record
is the block's +0x5E4. See
[Events](../scripting/events.md).

`mapse` is read with the same `sscanf("%s %c %s")` as `map`. `mapse C <zone>` stores the
zone name in the second name record, `mapse L <name>` the bank name in the
third. `gameLoopLoadStreams` (`src/main/gameLoopRuntime.c`) reads the
second record, sends `snd\dat\<zone>.dap` (key 0x05010000) to the sound
processor, and also loads the footstep bank `snd\dat\fs_<leader>_<zone>.dap`,
whose name it builds with the format `fs_%s_%s` from the table
`gFootstepNameFormatTable` and the three-letter name of the party leader (`shi`, `jin`, `mom`,
`zig`, `kos`, `cha`, `jrr`, `miy`, `can`, `all`, `ash`, `zeb`, `din`,
`reu`). Of the 444 zone lines, 270 name a zone with seven footstep banks on
the disc and 172 a zone with eleven. `gameLoopLoadSoundStream` reads the
third record and loads `snd\dat\<name>.dap` to 0x9D8000 as the stream bank.
The banks themselves are described in [Sound](sound.md).

### The record in memory

`sceneListParse` fills an `SceneResourceList` record of 0x304 bytes
(`include/main/sceneResourceList.h`). The game state block holds two of them,
`pendingRecord` at `+0x008` and `committedRecord` at `+0x310` (see
[Maps and collision](../game/maps-and-collision.md#the-game-state-block)).

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x000` | 4 | s32 | effectKey | The place number the list was read for |
| `+0x004` | 4 | u32 | mode | Mode 0 to 6 of the `map` line |
| `+0x008` | 4 | s32 | modeRecordKey | Key of the map, 0 for `NULL` |
| `+0x00C` | 4 | s32 | pairCount | Number of `act` lines |
| `+0x010` | 128 | s32[32] | pairKeysA | Model keys of `act` |
| `+0x090` | 128 | s32[32] | pairKeysB | Motion pack keys of `act` |
| `+0x110` | 4 | s32 | tripleCount | Number of `ene` lines |
| `+0x114` | 16 | s32[4] | tripleKeysA | Enemy model keys |
| `+0x124` | 16 | s32[4] | tripleKeysB | Field motion pack keys |
| `+0x134` | 16 | s32[4] | tripleKeysC | Battle motion pack keys |
| `+0x144` | 4 | s32 | listCountA | Number of `mdl` lines |
| `+0x148` | 128 | s32[32] | listKeysA | Object model keys |
| `+0x1C8` | 4 | s32 | matchIdCount | Number of `mot` lines |
| `+0x1CC` | 128 | s32[32] | matchIds | Motion pack keys of `mot` |
| `+0x24C` | 4 | s32 | effectIndexCount | Number of `effect` lines |
| `+0x250` | 128 | s32[32] | effectIndexes | Effect numbers |
| `+0x2D0` | 4 | s32 | effectRecordCount | |
| `+0x2D4` | 48 | char[3][16] | effectRecords | `event` name, `mapse C` zone, `mapse L` bank |

The names of most fields come from their first known use and are labels.
`mode` and `mapKey` are read by the scene code as `sceneState`
and `sceneHandle` (`SceneStateRecord` in `src/main/gameScene.c`).

### Examples

`1040.t`, a field place with enemies:

```
map	D E3_UMD04

ene	mac016
ene	mac017
ene	NULL
ene	NULL

mdl	Save_P

effect	ce001_005

mapse	C UMD
mapse	L UMD04

$
```

The place uses map `E3_UMD04` in mode D (1). Two enemy types may appear,
`mac016` and `mac017`, and the save point model `Save_P` is kept ready. The
zone bank is `snd\dat\UMD.dap` with the footstep banks `fs_*_UMD.dap`, and
the area bank `snd\dat\UMD04.dap`.

`8120.t`, an event room (its first two lines are blank):

```
map	3 E3_ZCF03

act	C3shion00
act	C3allen00

act	C3zoharm00
act	C3zoharf00
act	C3zoharf01
act	C3realf00
act	C3engm00
act	C3engm01
act	C3gfgsol00
act	rob011

mdl E3obj081
mdl E3obj176

mot ex_001
mot ex_002
mot me_021100

mapse C ZDA
mapse L me_021100

$
```

Mode 3 uses map `E3_ZCF03` with ten characters, among them a robot model
(`rob011`, table 0x0206), two objects and three motion packs. The area bank
is the event bank `me_021100`, which has the same name as the event motion
pack. 247 of the 606 banks of `snd\dat\` are such `me_*` event banks and
139 are `fs_*` footstep banks.

`6020.t`, a battle place, and `7000.t`, an event place:

```
map	2 NULL                      map	R NULL

ene	top003                      event	s000100
ene	sol001
ene	sol002                      $

$
```

### Place numbers

The place numbers run from 1010 to 9248, and the thousands digit follows the
mode. The following diagram shows how the 647 lists are spread.

```mermaid
flowchart LR
    A["1000 to 4999<br/>244 places<br/>modes 0 and 1<br/>field maps"] --- B["5010 to 5040<br/>4 places<br/>mode 6"]
    B --- C["6000 to 6999<br/>34 places<br/>mode 2<br/>battles"]
    C --- D["7000 to 7999<br/>103 places<br/>modes 4 and 5<br/>event scenes"]
    D --- E["8000 to 9999<br/>262 places<br/>mode 3, 7 in mode 1<br/>event rooms on field maps"]
```

Below 5000 the hundreds follow the area of the map: `10xx` are the `E3_UMD`
maps, `11xx` the `E3_MUJ` maps, `14xx` `E3_ELS`, `21xx` and `22xx` `E3_REN`, up
to `43xx` to `45xx` for `E3_MIK`. Only `13xx` mixes two areas (`E3_SYU` and
one `E3_MEV` map). The event rooms from 8000 up mix all areas. Places
that share a map differ in their characters, enemies or banks. For example
`1110`, `1111` and `1112` all use `E3_MUJ01`.

## How a place is loaded

The full sequence of a place change is described in
[Files and resources](../architecture/files-and-resources.md#loading-a-place)
and [Maps and collision](../game/maps-and-collision.md#loading-the-map-of-a-place).
This section follows only the two files of this page.

1. `gameIdFileLoad(place, isPositive)` (`src/main/stageState.c`) builds the
   name `%04d` of the place and asks for it first under key 0x01020000
   (`cf\us\NNNN.t`) and then under key 0x01030000 (`cf\NNNN.t`). The
   directory `cf\us\` holds only the 647 `.sb` scripts, so the first try
   fails for every place and the list always comes from `cf\`. The file is
   read into the 2,048-byte buffer `gGameIdFileBuffer`.
2. The read callback `stateBlockCdReadDone` writes the word 0x00240000 at
   byte 0x7FC of the buffer. In memory that is NUL, NUL, `$`, NUL, so the
   parser meets an end line even if a list fills the whole buffer. The
   longest list on the disc is 467 bytes. The callback then runs
   `sceneListParse` into `pendingRecord`.
3. When the place number was passed positive, the callback at once asks for
   the map: `sceneSlotLoadRequest(mapKey, 0, 0)` reads the packed
   `.map` into the pool bank of map slot 0. A negative number reads only the
   list.
4. `gameWaitSceneLoad` (`src/main/gameScene.c`) waits for the reads and
   compares the old and the new mode. Leaving a mode 0, 1 or 3 place for a
   mode 4, 5 or 6 place sets loop flag 0x20000000 and fades the music out
   (`musicQueueFadeStop(8)`). Leaving a mode 4 or 5 place clears the sound
   counters. Entering a mode 2 place clears the combo state. Then
   `stateBlockCommit` copies `pendingRecord` to `committedRecord`.
5. `gameSetupSceneMemory` lays out the memory banks by mode, as the table
   below shows. When the map key is not 0 it clears loop flag 2 (the flag
   that says the place has no map) and starts the map read if step 3 did not.
6. When slot 0 holds the map, `slotZeroLoadDecode` unpacks it into the pool
   block with the role 0xCF080000, and `stageSetup` reads the section table:
   entry 0 becomes the scene data, entry 1 the texture data, entry 2 the
   collision block. `mapCollisionInit` fixes up the `id` section in place.

| Mode | `memoryBanksReset` | `memoryBanksReserve` | Also |
| --- | --- | --- | --- |
| 0 | 12 | 2 | clears loop flag 1 |
| 1 | none | 14 | clears loop flag 1, sets loop flag 0x20 |
| 2 | 8 | 6 | clears the sound counters |
| 3 | 12 | 2 | |
| 4 | 12 | 2 | forgets map slot 1, saves the sound cue state |
| 5 | 8 | 6 | forgets map slot 1, saves the sound cue state |
| 6 | 12 | 2 | forgets map slot 1, saves the sound cue state |

Modes 2 and 5 get the same memory layout, and so do modes 0, 3, 4 and 6.
Mode 1, the field with enemies, has a layout of its own. The banks are
described in
[Files and resources](../architecture/files-and-resources.md#the-memory-banks-of-a-scene).

The following diagram shows the path from the place number to the fixed-up
collision block.

```mermaid
sequenceDiagram
    participant G as gameIdFileLoad
    participant CD as CD reader
    participant P as sceneListParse
    participant S as scene steps
    participant M as stageSetup
    participant U as mapCollisionInit
    G->>CD: cf\us\NNNN.t (always absent)
    G->>CD: cf\NNNN.t into gGameIdFileBuffer
    CD->>P: stateBlockCdReadDone
    P->>P: pendingRecord: mode, map key, keys, names
    P->>CD: sceneSlotLoadRequest(map key, slot 0)
    S->>S: gameWaitSceneLoad, stateBlockCommit
    S->>S: gameSetupSceneMemory (banks by mode)
    S->>M: slotZeroLoadDecode, unpack into 0xCF080000
    M->>M: section table: pxy, txy, id
    M->>U: id section
    U->>U: relocate offsets, record grid and filter groups
```

## The id section

The `id` section is the collision and layout block of a field map. It holds
triangle meshes of several kinds, a marker table, the spline paths of the
field camera and a grid index. All offsets inside it count from the first
byte of the section, which the code calls the block. The parser that checked
the layouts below read all 260 non-empty `id` sections. The 144 field maps
with an empty `id` section (the empty shells, event scenery and test maps)
and the 70 battle maps have none.

The code that reads the block is `src/main/undulate.c`. Its probes are
described in [Maps and collision](../game/maps-and-collision.md), and the
camera users in [Cameras](../game/cameras.md). The section is 412 to 439,296
bytes long, 23,328 bytes in the median. `E3_MEV06`, `E3_MEV11` and
`E3_MEV12` have the smallest, `E3_HAK14` the largest.

### The overall layout

A short header lists the groups. Each group starts with a type and lists the
offsets of its entries, and each entry is one mesh, the marker table or the
camera path table. The grid index is a group without entries: its index
header follows the group type directly. In all 260 files the groups appear
in ascending order of type, the group records lie in the file in the same
order, the entries of a group lie between its record and the next group,
and the grid index comes last.

```mermaid
flowchart TB
    H["header<br/>flags, groupCount, word, group offsets"] --> G1["group 0x100<br/>ground"]
    H --> G2["group 0x200<br/>camera guide meshes"]
    H --> G3["group 0x300<br/>marker table"]
    H --> G4["groups 0x400 to 0xB00<br/>area and blocker meshes"]
    H --> G5["group 0xC00<br/>camera paths"]
    H --> G6["group 0xF00<br/>grid index"]
    G1 --> E1["mesh entry<br/>triangles, vertices, planes, kind table"]
    G4 --> E4["mesh entries"]
    G2 --> E2["mesh entries"]
    G3 --> M["marker rows"]
    G5 --> P["path list, paths, segment tables"]
    G6 --> R["grid records, cells, triangle lists"]
    R -.->|"triangle indices"| E1
```

### The header

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 1 | u8 | flags | 3 in all 260. The code treats 3 as a valid block (`MAP_BLOCK_VALID`) and sets bit 0x80 once it has fixed up the offsets, so a fixed-up block reads 0x83 |
| `+0x01` | 1 | u8 | groupCount | 4 to 11. 8 in 121 files, 7 in 54, 9 in 32, 6 in 26, 5 in 11, 4 in 10, 10 in 5, 11 in 1 |
| `+0x02` | 2 | u16 | word2 | 2 to 24, 20 in 93 files. The fix-up copies it to `sMapFixupBlockHeaderWord`, which nothing reads afterwards, so the value has no effect in the game |
| `+0x04` | 4 × groupCount | u32[] | groupOffsets | Block offsets of the group records. The first group starts right after this array in all 260 |

The halfword at `+0x02` was compared with the counts the parser derives:
the number of cameras and the highest camera number plus one, the markers,
the sound area codes, the guide meshes, the ground kind codes, the fullest
grid cell, a word of the scenery header, the group count, the total number of
entries, the triangle, vertex, plane and kind table counts of each group type,
the words of the grid index header and the block size. None of them matches it
in all files.

### Group records

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 2 | u16 | groupType | The kind of the group, see the table below |
| `+0x02` | 1 | u8 | entryCount | Number of entries |
| `+0x03` | 1 | u8 | relocation | How the fix-up treats the entries |
| `+0x04` | 4 × entryCount | u32[] | entryOffsets | Block offsets of the entries. In group 0xF00 the grid index header starts here instead |

Eleven group types occur. The counts are over the 260 files.

| Type | Files | Entries | Relocation byte | Contents | Reader |
| --- | --- | --- | --- | --- | --- |
| 0x0100 | 260 | 272 | 0 | Ground meshes | `mapSetupCollisionObject` and every walking probe |
| 0x0200 | 137 | 239 | 0 | Guide meshes of camera objects | `src/main/mapProbe.c` |
| 0x0300 | 233 | 233 | 1 | Marker table | `stageSetup`, `markerPositionGet` |
| 0x0400 | 25 | 41 | 5 | Camera area overrides | `mapSetKindFromCameraAreas` |
| 0x0500 | 11 | 17 | 6 | Moving floor meshes | `mapMovingFloorProbe` |
| 0x0600 | 236 | 240 | 0 | Camera area meshes | `cameraMeshSelect` (`src/main/game_camera.c`) |
| 0x0700 | 259 | 266 | 0 | Sound area meshes | `mapSoundAreaInit`, `soundCueReset` |
| 0x0A00 | 212 | 212 | 0 | Floor light meshes | `mapFloorLightInit`, `mapFloorLightSelect` |
| 0x0B00 | 53 | 141 | 2 | Keep-off blocks | `mapSweepBlockList` |
| 0x0C00 | 260 | 260 | 3 | Camera path table | `cameraPathBlocksSelect` (`src/main/cameraModule.c`) |
| 0x0F00 | 260 | | 4 | Grid index | `mapCheckGridCells` |

Only the ground, the path table and the grid index are in every file. 27
files lack a marker table and 24 a camera area mesh, most of them the
`E3_MEVnn` maps. Only the test map `O_TST` lacks a sound area mesh.

The relocation byte is the same for every group of one type. The fix-up
`mapFixupBlockRelocate` reads it only for the types it does not test by
value, and only the values 0, 1 and 3 change what it does.

### Offsets and relocation

The block is loaded at any address, so every pointer in it is stored as a
block offset. `mapFixupBlockRelocate` runs once per block, before the first
probe, and adds the block address to every such word. The following table
lists what it rewrites.

| Group | Rule | What is relocated |
| --- | --- | --- |
| every group | always | the group offset in the header, then each entry offset |
| 0x0F00 | by type | the two arrays of the grid index and their elements. It also replaces both cell sizes of every grid record by their inverse |
| 0x0Bxx | by type | the vertex offset (`+0x04`) of each entry. The words at `+0x08` and `+0x0C` are floats and stay |
| 0x05xx | by type | the vertex, plane and kind table offsets of each entry |
| 0x04xx | by type | the vertex, plane and kind table offsets of each entry |
| others | relocation byte 0 | the vertex, plane and kind table offsets of each entry |
| others | relocation byte 1 | nothing more (the marker table has no inner pointer) |
| others | relocation byte 3 | the word at `+0x04` of each entry (the path list of group 0x0C00) |

While it walks the groups, the fix-up also notes the first group of 0x0F00
(`mapGridIndex`), of 0x0Bxx (`mapSweepBlockEntries`,
`mapSweepBlockCount`), of 0x05xx (`mapMovingFloorTable`) and of 0x04xx
(`mapCameraAreaTable`). The other groups are found later by
`mapRecordGroupFind(type, keepId)`, which returns the first entry of the
type whose keep id matches, or the first entry of the type for a keep id of
-1. Offsets of the grid records, cells and lists stay relative and are
resolved on each use.

### Mesh entries

All mesh groups except 0x0500 and 0x0B00 share one entry layout. It was
checked on 1,270 entries of the types 0x100, 0x200, 0x400, 0x600, 0x700 and
0xA00 in the 260 files.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 2 | u16 | triangleCount | Number of triangles |
| `+0x02` | 2 | u16 | keepId | Number by which scripts and `mapRecordGroupFind` select the entry |
| `+0x04` | 4 | u32 | vertexOffset | Block offset of the vertex array |
| `+0x08` | 4 | u32 | planeOffset | Block offset of the plane array (in 0x400, of the box corners) |
| `+0x0C` | 4 | u32 | kindTableOffset | Block offset of the kind table |
| `+0x10` | 16 × triangleCount | | triangles | The triangle array |

In every entry the arrays follow each other in the order triangles,
vertices, planes, kind table, without gaps. The kind table runs up to the
next entry or group. Each array starts on a 16-byte boundary. So the counts
of vertices, planes and kind rows are not stored: they follow from the
distances between the offsets.

### Triangles

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 2 | u16 | kind | Row of the kind table that holds the kind code |
| `+0x02` | 6 | s16[3] | neighbour | Triangle across edge `k`, which runs from vertex `k` to vertex `k` + 1. -1 for an open edge |
| `+0x08` | 6 | u16[3] | vertex | Indices into the vertex array |
| `+0x0E` | 2 | u16 | planeIndex | Index into the plane array |

The parser checked every triangle of the 1,287 mesh entries (with the 17
moving floors) and the 141 keep-off entries. Every vertex index is in range, and the highest index used
is the last vertex, so no array has unused vertices except where the text
below says so. Every kind index is inside the kind table. Every neighbour
link points to a triangle that shares the two vertices of the edge, and most
links are mutual.

| Type | Triangles | Linked edges | Linked back | Open edges |
| --- | --- | --- | --- | --- |
| 0x100 | 118,259 | 297,228 | 296,807 | 57,549 |
| 0x200 | 866 | 1,266 | 1,266 | 1,332 |
| 0x400 | 265 | 530 | 530 | 265 |
| 0x500 | 86 | 140 | 140 | 118 |
| 0x600 | 40,405 | 106,332 | 106,045 | 14,883 |
| 0x700 | 14,322 | 35,368 | 35,368 | 7,598 |
| 0xA00 | 50,658 | 129,071 | 129,030 | 22,903 |
| 0xB00 | 512 | 700 | 700 | 836 |

In the ground meshes 421 links are one-way. The vertex order is consistent:
for 118,117 of the 118,259 ground triangles the cross product
(B - A) × (C - A) in the X-Z plane is negative, for 64 it is positive and 78
triangles are degenerate.

### Vertices and planes

A vertex is 16 bytes: three floats `x`, `y`, `z` and a 32-bit word that is a
colour. Only the floor light meshes use the colour
(`mapUnpackVertexColour` turns the four bytes into four channels, the top
byte first). In the other meshes the word is mostly 0x000000FF or another
word whose low byte is 0xFF, or 0.

| Type | Vertices | Low byte 0xFF | Word 0 | Other |
| --- | --- | --- | --- | --- |
| 0x100 | 87,757 | 77,228 | 9,268 | 1,261 |
| 0x200 | 1,338 | 1,338 | 0 | 0 |
| 0x400 | 346 | 330 | 16 | 0 |
| 0x500 | 120 | 102 | 18 | 0 |
| 0x600 | 27,844 | 25,532 | 2,227 | 85 |
| 0x700 | 11,166 | 10,200 | 637 | 329 |
| 0xA00 | 38,265 | 37,411 | 854 | 0 |
| 0xB00 | 894 used of 991 | 894 | 0 | 0 |

A plane is 16 bytes: `(gx, ny, gz, 0)`. `mapPlaneDistance(origin, point,
plane)` computes the height of the plane under `origin` from a vertex
`point` of the triangle:

```
height = point.y + (point.x - origin.x) * gx + (point.z - origin.z) * gz
```

So `gx` and `gz` are the height gradients along X and Z with the sign
reversed, and the plane needs no stored distance. The parser applied the
formula to the second and third vertex of every triangle, starting from the
first. It holds within 0.02 for all but 45 of 449,192 checks: 8 in ground
meshes, 29 in camera area meshes, 7 in sound area meshes and 1 in a floor
light mesh. The second word `ny` is the
Y component of the unit normal, `1 / sqrt(1 + gx² + gz²)`. That relation
holds in 100,103 of the 100,214 planes of the 0x100, 0x200, 0x600, 0x700 and
0xA00 meshes. Among the 111 exceptions are planes with a negative `ny`, faces
that point down, and 14 nearly vertical faces whose gradients exceed 10⁶. The fourth word is 0 in all
planes. The code reads `ny` only for the slow ground and the slopes (see
[Slopes](../game/maps-and-collision.md#slopes)).

Every plane is used by at least one triangle in the 0x100, 0x200, 0x600,
0x700 and 0xA00 meshes, and triangles can share a plane: the 118,259 ground
triangles have 64,121 planes.

### The kind table

The kind table is a list of 8-byte rows: a 32-bit kind code and a 32-bit
word that is 0 in every row of the 1,287 tables. A triangle names a row, and
the code reads the code with `kindTable[triangle.kind].kindCode`. Each table
has an even number of rows.

| Type | Rows per table | Most common |
| --- | --- | --- |
| 0x100 | 2 to 16 | 4 in 112 entries, 6 in 70, 2 in 52 |
| 0x200 | 2 | all 239 |
| 0x400 | 2 | all 41 |
| 0x500 | 2 | all 17 |
| 0x600 | 2 to 34 | 4 in 84, 2 in 55, 6 in 42 |
| 0x700 | 2 to 8 | 2 in 194 |
| 0xA00 | 2 to 6 | 2 in 137 |

What the codes mean depends on the mesh, and the next sections list them.

### Ground (0x0100)

Every map has one ground mesh, and 12 maps have a second one with keep id 2
(`E3_DOU02`, `E3_DOU03`, `E3_HAK08`, `E3_HOS03`, `E3_HOS14`, `E3_HOS15`,
`E3_KYO03`, `E3_MER01`, `E3_MOR05`, `E3_MOR15`, `E3_UMD03`, `E3_ZDA20`). The
first mesh has keep id 1 in 259 maps and 0 in `E3_HOS16`. The first mesh is
the floor of the map. An actor can be bound to another mesh by its keep id.

The 118,259 ground triangles use 32 different kind codes. The meanings come
from the tests in the code, which are listed in
[Kind codes](../game/maps-and-collision.md#kind-codes) and
[Jump points](../game/maps-and-collision.md#jump-points).

| Kind code | Triangles | Meaning |
| --- | --- | --- |
| 0x0 | 102,027 | Plain floor |
| 0x3 | 1,709 | Wall for every actor |
| 0x13 | 185 | Wall only for actors of class 1 |
| 0x23 | 44 | Wall only for actors of class 2 |
| 0x4 | 1,030 | No floor |
| 0x100 to 0x10C | 2,629 | Exit `n`: standing on it takes jump point `n` + 1. 0x100 (1,258), 0x101 (913), 0x102 (191), 0x103 (106), 0x104 (53), 0x105 to 0x10C (2 to 29 each, 108 in all) |
| 0x200 to 0x205 | 936 | Floor of elevator `n` (0x200: 741, 0x201: 110, 0x202: 52, 0x203: 22, 0x204: 6, 0x205: 5) |
| 0x10000 | 504 | Slow ground |
| 0x10004 | 8,961 | Slope with slope record 0 |
| 0x10014 to 0x10064 | 234 | Slopes with records 1 to 6 (111, 59, 50, 2, 4 and 8 triangles) |

Most maps use only a few of these: 112 ground meshes have a kind table of
four rows, and only three have the maximum of 16. Several patterns that the
code tests never occur on the disc. No triangle has a moving walkway code
(0x10000 + d × 0x100 + w with d from 1), no slow ground other than 0x10000
(0x10001 to 0x10003), no slope other than 0x10004 + s × 0x10 (low nibble 5
to 15), and no wall with a class above 2.

```mermaid
pie title Ground triangles by kind (118,259 in 260 maps)
    "plain floor 0x0" : 102027
    "slope 0x10004 + s x 0x10" : 9195
    "exits 0x100 + n" : 2629
    "walls 0x3, 0x13, 0x23" : 1938
    "no floor 0x4" : 1030
    "elevator floors 0x200 + n" : 936
    "slow ground 0x10000" : 504
```

### Camera guide meshes (0x0200)

137 maps have guide meshes, 239 in all, with keep ids 1 to 19. They are small:
866 triangles and 1,338 vertices over all maps. A camera object that follows
a target asks `mapProbeSpanHit` for a point on the guide mesh whose keep id
is its `recordId` (see
[Guide meshes of camera objects](../game/maps-and-collision.md#guide-meshes-of-camera-objects-0x200)).
860 triangles have kind code 0 and 6 have 0x300.

### Markers (0x0300)

The marker table is the only entry of group 0x300. 233 maps have one, and
the layout was checked on all 233.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 2 | u16 | count | Number of rows, 1 to 23 |
| `+0x02` | 14 | | | Zero in all 233 |
| `+0x10` | 16 × count | | rows | The markers |

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 12 | float[3] | x, y, z | Position |
| `+0x0C` | 2 | s16 | direction | Facing in 1/4096 of a turn. 2047 (426 rows), 0 (199), -1023 (104), 1023 (94) and 49 other values |
| `+0x0E` | 2 | u16 | id | Marker number |

The 233 tables hold 975 markers. 73 tables have three rows, 45 four, 42
two. No table repeats an id, and the table ends right before the next entry
in all files. The ids are 0 to 22 (0 in 231 tables, 1 in 223, 2 in 161) and
99 to 115 (100 in 75 tables). How the field reads a marker, and why a
missing id falls back to the first row, is explained in
[Markers](../game/maps-and-collision.md#markers).

### Camera areas (0x0600) and their overrides (0x0400)

The camera area mesh covers the map with triangles whose kind code names a
camera. 236 maps have one, four of them a second
one with keep id 2 (240 meshes, 40,405 triangles). The codes are 0x300 to
0x319, and the low byte is the camera number. 0x300 covers 18,221 triangles,
0x302 6,131, 0x301 5,257, and the numbers go up to 0x19. 14 triangles have
code 0.

`cameraMeshSelect(id)` in `src/main/game_camera.c` binds the mesh with
`mapRecordGroupFind(0x600, id)` and stores it in `gCameraProbeMeshSelector`,
the mesh field (`+0x1C`) of the camera probe object `gCameraProbe` (bits
0x4C00). `cameraInit` calls it with -1, the first mesh. The script native
`Chgid` (`scriptCameraSelectMesh`, `src/main/cameraScriptNatives.c`)
switches to another keep id. `cameraEntryProbe` probes the camera point
against the mesh and returns the low byte of the kind, which becomes the
pending camera index of the 40 camera entries (`cameraGetEntry`, see
[Cameras](../game/cameras.md)).

Group 0x400 refines the result. Its 41 meshes in 25 maps are small (2 to 120
triangles, 29 of them have 2) and each carries its own box. In these entries the plane offset
leads to two vectors: the first is the upper corner of the box (largest X, Y
and Z), the second the lower corner. The order was checked on all 41. The
code `mapSetKindFromCameraAreas` reads the first vector as `upperCorner`
and the second as `lowerCorner`. After a probe with bit 0x400, each
override mesh whose bit `keepId - 1` is set in `gCameraAreaMask` and whose
box holds the point replaces the kind with the code of its triangle under
the point. Their codes are 0x300 to 0x311, so an override switches to
another camera. The script native `camxid(n, value)` sets or clears bit
`n - 1`. Keep ids run from 1 to 18 (21 meshes have keep id 1).

The triangles of these meshes do not use planes. In 30 of the 41 entries one
vertex is unused, and four triangles name a plane that does not exist:
plane 2 in `E3_CIT01` and `E3_HAK05`, planes 43 and 93 in `E3_REN03`,
where the array holds two vectors. The code never reads the plane index of
these triangles, so the bad values have no effect.

```mermaid
flowchart LR
    P["camera point"] --> A["mesh 0x600<br/>(keep id from Chgid)"]
    A -->|"kind 0x300 + c"| C["camera c"]
    P --> B{"0x400 meshes:<br/>mask bit set<br/>and point in box?"}
    B -->|"yes: kind 0x300 + c'"| D["camera c' replaces c"]
    B -->|no| C
    C --> E["cameraGetEntry(c)<br/>one of 40 entries"]
    D --> E
```

### Moving floors (0x0500)

Eleven maps have moving floor meshes, 17 in all: `E3_ELS05`, `E3_HOS01`,
`E3_HOS13`, `E3_MIK07` (five meshes), `E3_RAV01`, `E3_RAV03`, `E3_RAV11`,
`E3_ZCF12` (two), `E3_ZDA07`, `E3_ZDA10` and `E3_ZDA12` (two). Their entries
have a longer header, `MapMovingFloorGroup` in the code. The meshes belong
to the elevators.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 2 | u16 | triangleCount | 2 to 16 |
| `+0x02` | 2 | u16 | keepId | Elevator number + 1, 1 to 6 |
| `+0x04` | 12 | u32[3] | offsets | Vertices, planes, kind table |
| `+0x10` | 16 | Vector4 | maxBounds | Upper corner in X and Z, relative to the base position. Y is 0 in 16 of 17 |
| `+0x20` | 16 | Vector4 | minBounds | Lower corner, relative to the base position |
| `+0x30` | 16 | Vector4 | basePosition | Position of the mesh in the map |
| `+0x40` | 16 | | | Zero in all 17 |
| `+0x50` | 16 | Vector4 | movedPosition | Equal to `basePosition` in all 17. `mapMovingFloorSetOrigin` rewrites it when an elevator is bound |
| `+0x60` | 16 × triangleCount | | triangles | As in every mesh |

The kind code of every triangle is 0x200 + keepId - 1 in all 17 meshes, the
elevator floor code of the elevator the mesh belongs to. The vertices are
stored around the base position: `E3_MIK07` has five identical platforms of
two triangles, 15 units wide, at X = -68.9, -34.5, 0.0, 34.5 and 68.9.

### Sound areas (0x0700)

259 maps have a sound area mesh, seven of them a second one with keep id 2
(266 meshes, 14,322 triangles). The kind code is 0x400 + `n`, and the
probe returns the **sound area number** `n` + 1. On the disc `n` runs from 0
to 0x5C (areas 1 to 93).

| Code | Area | Triangles |
| --- | --- | --- |
| 0x400 | 1 | 3,252 |
| 0x428 | 41 | 3,104 |
| 0x401 | 2 | 2,122 |
| 0x42B | 44 | 1,875 |
| 0x402 | 3 | 832 |
| 0x406 | 7 | 519 |
| 0x449 | 74 | 393 |
| 0x405 | 6 | 360 |
| 28 other codes | | 1,865 |

The area number does two things. The footstep code takes the word of the
[foot effect table](../game/maps-and-collision.md#the-foot-effect-table) for
it, whose default words fill areas 41 to 58 and 71 to 76 in groups of three.
The codes 0x428 to 0x437, 0x446 and 0x449 found in the files fall in those
groups. `soundCueReset` (`src/main/soundCue.c`) reads the codes of the
first sound area mesh when a map is entered: it collects the distinct codes,
looks each low byte up in `gSoundBankTagTable`, keeps the tag bits 0xF8,
and sorts the distinct tags into the four bank group slots of the sound cue
state. The script native `seid(n)` binds the mesh with keep id `n` for the
footstep probe (see
[The sound area mesh](../game/maps-and-collision.md#the-sound-area-mesh-0x700)).

### Floor light (0x0A00)

212 maps have a floor light mesh, two of them a second one with keep id 2
(50,658 triangles). Its vertex colours are mixed under a map object to
light it from the floor. 440 different colour words occur: 0x000000FF in
15,881 vertices, 0xFFFFFFFF in 9,456, 0xFF0000FF in 859, 0 in 854,
0xD80000FF in 550 and 0x7F7F7FFF in 520. The kind codes are 0x500 (34,026
triangles), 0x501 (12,046), 0x502 (3,094), 0x503 (701), 0x504 (80) and 0
(711). The probe returns the low four bits plus one, the number of one of
the 16 floor light ratio slots that the script fills with
`setFloorLightRatio2`. So code 0x500 and code 0 both select slot 1. The
mixing is described in
[The floor light mesh](../game/maps-and-collision.md#the-floor-light-mesh-0xa00).
The script native `setFloorLightID(n)` binds the mesh with keep id `n`.

### Keep-off blocks (0x0B00)

53 maps have keep-off blocks, 141 in all with keep ids 1 to 16. The layout
below was checked on all 141. A block is a
small flat mesh whose open edges act as a wall that a script switches off
with `keepoff(n, 0)`. The entry (`MapRecordBlock`) carries a box instead of
the plane and kind offsets.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 2 | u16 | triangleCount | 2 to 19, 2 in 97 blocks |
| `+0x02` | 2 | u16 | keepId | Flag number + 1 |
| `+0x04` | 4 | u32 | vertexOffset | Block offset of the vertices |
| `+0x08` | 4 | float | yMax | Top of the wall |
| `+0x0C` | 4 | float | yMin | Bottom of the wall, equal to the lowest Y of the vertices in all 141 |
| `+0x10` | 4 | float | xMax | |
| `+0x14` | 4 | float | xMin | |
| `+0x18` | 4 | float | zMax | |
| `+0x1C` | 4 | float | zMin | |
| `+0x20` | 16 × triangleCount | | triangles | Kind 0 in all 512 triangles |

The vertices follow the triangles and run up to the next entry. There is no
plane array and no kind table. The plane field of the triangles is 0 in 101
blocks and holds leftover numbers in the other 40. In 140 of the 141 blocks the X and Z ranges
equal the extent of the vertices that the triangles use. All vertices of a
block lie at one height in 138 blocks. `yMax` lies above them, for example
20.0 over a floor at -0.5 in `E3_REN13`. In 97 blocks the vertex array
ends with one vertex that no triangle uses.

Example: the first block of `E3_REN13` has keep id 1 and two triangles over
the square X 10 to 12, Z -2.5 to -1.5 at height -0.5. Its box reads
`yMax` 20.0, `yMin` -0.5, `xMax` 12.0, `xMin` 10.0, `zMax` -1.5, `zMin` -2.5.

### Camera paths (0x0C00)

Group 0x0C00 holds the spline paths along which the field camera moves. Every
one of the 260 files has the group with one entry. The camera module asks
for it with `mapRecordGroupFind(0xC00, -1)` in `cameraPathBlocksSelect`
(`src/main/cameraModule.c`) and keeps the path list as
`gCameraPathBlocks`, without allocating anything.

The data has four levels: the entry, the path list, the paths and the
segment tables. The entry is 16 bytes.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 4 | u32 | dataSize | Bytes from the path list to the grid index group. Exact in all 260 |
| `+0x04` | 4 | u32 | listOffset | Block offset of the path list, always the entry + 0x10. Relocated (relocation byte 3) |
| `+0x08` | 8 | | | Zero in all 260 |

The path list:

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 4 | u32 | pathCount | 31 in 193 files, 0 in 67 |
| `+0x04` | 4 × pathCount | u32[] | pathOffsets | Offsets of the paths, counted from the list. The first path is at list + 0x80 in all 193 |

A path is a 16-byte header followed by its segment tables.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 4 | u32 | partCount | 0 for an unused slot, else 2 or 3 |
| `+0x04` | 4 | u32 | trackOffset | Offset of the first segment table, counted from the path |
| `+0x08` | 4 | u32 | positionOffset | Offset of the second segment table |
| `+0x0C` | 4 | u32 | lookOffset | Offset of the third segment table, 0 when `partCount` is 2 |

Of the 5,983 path slots of the 193 lists, 5,508 are unused, and each of
those is 16 zero bytes. 475 paths are used: 254 with two parts and 221 with
three. A map has 0 to 12 used paths, 1 in 76 maps, 2 in 56, none in 67.
All parts of one path have the same number of points in 474 of the 475.

A segment table is a 32-byte header followed by its points.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 4 | s32 | pointCount | 2 to 43. 4 in 183 tables, 5 in 182, 6 in 141 |
| `+0x04` | 4 | s32 | state | 3 in all 1,171. The sampler rebuilds the table when it reads 2 |
| `+0x08` | 4 | f32 | lowKey | Key of the first point |
| `+0x0C` | 4 | f32 | highKey | Key of the last point |
| `+0x10` | 4 | s32 | rowStep | 1 in all 1,171 |
| `+0x14` | 1 | s8 | shape | 1 open (1,139 tables), 2 closed (29), 0 decided at run time (3) |
| `+0x15` | 11 | | | Zero in all 1,171 |
| `+0x20` | 16 × pointCount | Vector4[] | points | x, y, z and the key in w |

The keys of a table increase from point to point in all 1,171 tables, and in
1,117 of them they are exactly 0, 1, 2 and so on. `lowKey` and `highKey`
equal the first and the last key in all tables. Shape 2 marks exactly the 29
tables whose first and last points are equal, so the curve closes on
itself. `segmentSplineSample` (`src/main/segmentSpline.c`) evaluates a
Hermite curve through the points with tangents averaged from the neighbours.
For shape 0, `segmentTableSelect` compares the first and the last point at
run time. A state of 2 makes the sampler rebuild the rows. In all 1,171 tables the
state is 3, so no rebuild runs.

The three parts have fixed roles in `objectAdvanceAlongPath`
(`src/main/cameraModule.c`). A camera object follows the path whose index is
its `recordId` (9999 for none).

1. The **track** is the curve onto which the tracked point (the player) is
   projected with `segmentFindKeyOfPoint`. The key of the nearest spot
   becomes the parameter. `cameraKeyEase` eases it between `lowKey` and
   `highKey`, wrapping around when the track is closed (shape 2). When no
   key is found the debug text `gCameraPathMissingText` is printed.
2. The **position** curve, sampled at that key, gives the camera position.
3. The **look** curve, when present, gives the point the camera looks at.
   With bit 0 of the object flags set, the track itself is sampled for that
   point instead. Without a look curve, the look point moves by the
   object's velocity.

```mermaid
flowchart LR
    T["target point<br/>(the player)"] -->|"nearest key"| A["part 1: track<br/>keys 0..n-1"]
    A -->|"key k"| B["part 2: position curve"]
    A -->|"key k"| C["part 3: look curve<br/>(221 of 475 paths)"]
    B --> E["camera eye"]
    C --> F["camera target"]
```

The camera system is described in [Cameras](../game/cameras.md).

### The grid index (0x0F00)

The grid index is the last group of every file. It divides the X-Z extent of
up to six meshes into coarse grids whose cells list the triangles that touch
them. `mapCheckGridCells` uses it to find the triangle under a point without
testing every triangle. The group record carries no entry offsets: its count
byte is 1 and its relocation byte 4, and the index header follows at
`+0x04`. The code reaches the header through `mapGridIndex`, which
the fix-up points at it.

Index header, at group + 4:

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 4 | u32 | meshCount | 0 to 6. 3 in 92 files, 4 in 71, 2 in 49, 1 in 32, 0 in 7, 5 in 7, 6 in 2 |
| `+0x04` | 4 | u32 | meshTable | Block offset of `meshCount` block offsets, each the triangle array (entry + 0x10) of an indexed mesh. Relocated |
| `+0x08` | 4 | u32 | gridTable | Block offset of `meshCount` block offsets of the top grid records. Relocated |
| `+0x0C` | 4 | u32 | recordsOffset | Start of the grid records, counted from the index header |
| `+0x10` | 4 | u32 | listsOffset | Start of the triangle lists, counted from the index header |
| `+0x14` | 4 | u32 | dataOffset | Start of the cell data, counted from the index header. Also the end of the grid records |

In the 253 non-empty indexes the parts follow each other in the order header,
mesh table, grid table, grid records, cell data, triangle lists. The seven
empty indexes (`meshCount` 0) have all six words 0. The last three offsets
count from the index header, not from the block. The code adds them to the
header address that it keeps in `mapGridIndex`.

A grid record is 0x30 bytes. The records area holds exactly the top grids
and the sub-grids that the cells reach, in all 253 indexes.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 4 | u32 | cellsOffset | Offset of the cell bytes, from the cell data |
| `+0x04` | 4 | u32 | entriesOffset | Offset of the cell words, from the cell data |
| `+0x08` | 4 | f32 | minX | Lower X of the grid |
| `+0x0C` | 4 | f32 | minZ | Lower Z |
| `+0x10` | 4 | f32 | maxX | Upper X. `minX` + width × cellSizeX |
| `+0x14` | 4 | f32 | maxZ | Upper Z |
| `+0x18` | 4 | f32 | cellSizeX | Cell size in X. The fix-up replaces it by its inverse |
| `+0x1C` | 4 | f32 | cellSizeZ | Cell size in Z, inverted the same way |
| `+0x20` | 2 | u16 | width | Cells in X |
| `+0x22` | 2 | u16 | depth | Cells in Z |
| `+0x24` | 12 | | | Zero in all 5,220 records |

Each cell has one byte and one 32-bit word, both in row order. A byte of 0xFF
means the cell is divided further, and its word is the offset of a sub-grid
record, counted from the start of the grid records. Any other byte is the
number of triangles in the cell, and the word is the offset of a list of that
many s16 triangle indices, counted from the start of the triangle lists.

The 253 indexes hold 737 top grids (6 × 6 in 604, 4 × 4 in 114, 2 × 2 in 19)
and 4,483 sub-grids (6 × 6 in 2,806, 4 × 4 in 1,677). 4,411 sub-grids hang
from a top grid and 72 from another sub-grid, so the tree is at most three
levels deep. The leaves are 147,009 cells with 840,935 triangle references.
37,460 cells are empty, and the fullest hold 64 or more triangles (240
cells). Every reference is a valid index into its mesh. The indexed meshes
are the ground in 258 files, the camera area mesh in 187, the floor light
mesh in 188, the sound area mesh in 90 and a guide mesh in 14.

```mermaid
flowchart TB
    H["index header<br/>(group + 4)"] --> MT["mesh table<br/>triangle arrays"]
    H --> GT["grid table"]
    GT --> G0["top grid 6x6<br/>minX, minZ, cell size"]
    G0 --> C1["cell byte n < 0xFF<br/>word: list offset"]
    G0 --> C2["cell byte 0xFF<br/>word: sub-grid offset"]
    C2 --> S1["sub-grid 6x6 or 4x4"]
    S1 --> C3["cells with lists"]
    C1 --> L["s16 triangle indices"]
    C3 --> L
```

### Example: the id section of E3_UMD01

The `id` section of `E3_UMD01` is 8,848 bytes. Its header and group table:

```
000000  03 0a 07 00 2c 00 00 00 c0 09 00 00 60 0a 00 00   flags 3, 10 groups, word 7, groups at 0x2C, 0x9C0, 0xA60
000010  b0 0a 00 00 20 0c 00 00 20 0e 00 00 50 0f 00 00   0xAB0, 0xC20, 0xE20, 0xF50
000020  a0 11 00 00 70 13 00 00 d0 18 00 00 00 01 01 00   0x11A0, 0x1370, 0x18D0, then group 0x100: 1 entry, relocation 0
000030  40 00 00 00                                       entry at 0x40
```

| Group at | Type | Entries | Contents |
| --- | --- | --- | --- |
| 0x002C | 0x100 | 1 | ground, 74 triangles |
| 0x09C0 | 0x200 | 1 | guide mesh |
| 0x0A60 | 0x300 | 1 | 3 markers |
| 0x0AB0 | 0x400 | 2 | camera overrides |
| 0x0C20 | 0x600 | 1 | camera areas |
| 0x0E20 | 0x700 | 1 | sound areas |
| 0x0F50 | 0xA00 | 1 | floor light |
| 0x11A0 | 0xB00 | 2 | keep-off blocks |
| 0x1370 | 0xC00 | 1 | 31 path slots, 1 used |
| 0x18D0 | 0xF00 | | grid index of 3 meshes |

The ground entry at 0x40 reads 74 triangles, keep id 1, vertices at 0x4F0,
planes at 0x930 and the kind table at 0x9A0. The distances give 68 vertices,
7 planes and 4 kind rows with the codes 0, 3, 0x100 and 0: plain floor, wall
and exit 0.

```
000040  4a 00 01 00 f0 04 00 00 30 09 00 00 a0 09 00 00   74 triangles, keep 1, vertices, planes, kinds
000050  00 00 1a 00 01 00 ff ff 03 00 04 00 2a 00 00 00   triangle 0: kind row 0, neighbours 26, 1, -1, vertices 3, 4, 42, plane 0
0004f0  00 00 0c c1 00 00 60 34 ff ff b7 41 ff 00 00 00   vertex 0: (-8.75, 0.0000002, 23.0), colour 0x000000FF
000930  00 00 00 00 00 00 80 3f 00 00 00 80 00 00 00 00   plane 0: (0, 1, -0, 0), a level floor
0009a0  00 00 00 00 00 00 00 00 03 00 00 00 00 00 00 00   kind rows 0 and 3
0009b0  00 01 00 00 00 00 00 00 00 00 00 00 00 00 00 00   kind rows 0x100 and 0
```

The marker table at 0xA70 has three rows: id 0 at (0, 0, 0) and id 1 at
(0, 0, 23), both facing 2047 (half a turn), and id 2 at (0, 5, -58.1) facing
0.

```
000a70  03 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00   3 rows
000a80  00 00 00 00 00 00 00 00 00 00 00 00 ff 07 00 00   (0, 0, 0), 2047, id 0
000a90  00 00 00 00 00 00 00 00 00 00 b8 41 ff 07 01 00   (0, 0, 23), 2047, id 1
000aa0  00 00 00 00 00 00 a0 40 44 94 68 c2 00 00 02 00   (0, 5, -58.14), 0, id 2
```

The path entry at 0x1380 gives 1,344 bytes of path data and the list at
0x1390. Of its 31 slots only slot 1 is used: a path at 0x1420 with three
parts of 13 points each, keys 0 to 12.

```
001390  1f 00 00 00 80 00 00 00 90 00 00 00 70 03 00 00   31 paths, at list + 0x80, + 0x90, + 0x370 ...
001430  0d 00 00 00 03 00 00 00 00 00 00 00 00 00 40 41   13 points, state 3, keys 0.0 to 12.0
001440  01 00 00 00 01 00 00 00 00 00 00 00 00 00 00 00   row step 1, shape 1 (open)
```

The grid index at 0x18D0 covers three meshes: the ground (triangles at
0x50), the camera area mesh (0xC40) and the floor light mesh (0xF70). The top
grid of the ground spans X -8.75 to 8.75 and Z -88 to 26 in 6 × 6 cells of
2.92 by 19.0 units.

```
0018d0  00 0f 01 04 03 00 00 00 ec 18 00 00 f8 18 00 00   group 0xF00, 3 meshes, mesh table, grid table
0018e0  3c 00 00 00 6c 04 00 00 5c 01 00 00 50 00 00 00   records +0x3C, lists +0x46C, data +0x15C, first mesh 0x50
001910  00 00 00 00 24 00 00 00 00 00 0c c1 00 00 b0 c2   cells at data + 0, words at data + 36, minX -8.75, minZ -88
001920  00 00 0c 41 01 00 d0 41 ab aa 3a 40 00 00 98 41   maxX 8.75, maxZ 26.0, cell 2.917 x 19.0
001930  06 00 06 00 00 00 00 00 00 00 00 00 00 00 00 00   6 x 6 cells
```

### Statistics

The totals over the 260 non-empty `id` sections:

| Type | Files | Entries | Triangles | Vertices | Planes | Kind codes |
| --- | --- | --- | --- | --- | --- | --- |
| 0x100 | 260 | 272 | 118,259 | 87,757 | 64,121 | 32 |
| 0x200 | 137 | 239 | 866 | 1,338 | 437 | 2 |
| 0x400 | 25 | 41 | 265 | 346 | 82 (box corners) | 13 |
| 0x500 | 11 | 17 | 86 | 120 | 18 | 6 |
| 0x600 | 236 | 240 | 40,405 | 27,844 | 27,609 | 27 |
| 0x700 | 259 | 266 | 14,322 | 11,166 | 4,356 | 36 |
| 0xA00 | 212 | 212 | 50,658 | 38,265 | 3,691 | 6 |
| 0xB00 | 53 | 141 | 512 | 991 | none | none |
| 0x300 | 233 | 233 | 975 markers | | | |
| 0xC00 | 260 | 260 | 475 paths, 1,171 segment tables, 9,357 points | | | |
| 0xF00 | 260 | | 737 grids, 4,483 sub-grids, 147,009 leaf cells | | | |

## Battle maps (mdl\map\bat)

A battle stage is a stored `Xc` container (version 0x0001, no packing) with
the sections `pxy`, `txy`, `id` and `dat`. The layouts below were checked on
all 70 files.

| Section | Present in | Size range | Contents |
| --- | --- | --- | --- |
| `pxy` | 70 | 18,928 to 926,512 | Scenery model, see [Models and textures](models-and-textures.md) |
| `txy` | 70 | 9,776 to 798,960 | Textures |
| `id` | 70 listed, size 0 in all 70 | 0 | Nothing. A battle has no collision mesh |
| `dat` | 68 listed, 67 non-empty | 18,432 to 114,688 | A sound bank |

`BSP_B01` and `SUI_B02` list only three sections, and `batle_bg`, the
generic stage, lists a `dat` section of size 0. The payload ends 0 bytes
after the last section in 67 files and 16 bytes after it in 3.

### The sound bank section

Every non-empty `dat` section is a single bank of the sound driver. It
starts with the eight bytes `ps2_DTPK`, the magic that `seBankInstall`
(`src/main/sound_driver.c`) recognises as a single bank (the word
0x5F327370). None of the 67 banks is a copy of a file in `snd\dat\`.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | 8 | char[8] | magic | `ps2_DTPK` in all 67 |
| `+0x08` | 4 | u32 | | 0x4C02 in all 67 |
| `+0x0C` | 4 | u32 | size | The size of the section in all 67 |
| `+0x10` | 4 | u32 | table size | 0x3A0 to 0xE00. The end of the last table of the bank |
| `+0x14` | 4 | u32 | | 0 in all 67 |
| `+0x18` | 4 | u32 | sample area size | The size of the sample area. In all 67 banks the area starts at `+0x1C` with the magic `ps2_VAGD`, its own size word at +0x0C repeats this value, and the bank size is the table area plus this size rounded up to 0x800 |
| `+0x1C` | 4 | u32 | table area | 0x800 in 60, 0x1000 in 7. The next multiple of 0x800 above the table size, where the sample area starts |

The rest of the bank format is the subject of [Sound](sound.md).

### Loading a battle stage

A script chooses the stage with the native `setBattleMap(key)`
(`scriptBattleMapSet` in `src/main/slotObjectNatives.c`). It stores the key,
0x01010000 + n, as the active handle of the game loop, and 0x06010000 + n as
the pending handle, the key of the battle script `bat\us\<same name>.sb`.
The battle overlay then loads and binds the stage in
`src/ov02/battle_model_load.c`.

1. `battleMapModelLoad(n)` finds the pool block of the stage and reads the
   file with key `mapModelKeyMake(n)` = 0x01010000 + n into it, unless a
   block with that key is already there.
2. `battleMapModelBind(record)` locates the section table
   (`xcLocatePayload`), sets `rsrc[0]` of the stage actor to the `pxy`
   section and `rsrc[1]` to the `txy` section, and when the fourth size is
   above 0 hands the `dat` section to `soundSlotLoadEvent`, which installs
   the bank in the event sound slot (`src/ov02/battle_sound_slots.c`). The
   `id` section is never read.
3. `battleStepBuildFormation` (`src/ov02/scene_load.c`) calls the bind and
   then builds the formation. The formation code
   (`src/ov02/formation_records.c`) subtracts 0x01010000 from the active
   handle and admits only formations whose stage field is 0 or that number.

### Example: HAK_B01.map

`HAK_B01.map` is 739,840 bytes: the 64-byte header and 739,776 bytes of
payload. The section table gives `pxy` 342,576 bytes at 0x40, `txy` 352,048
bytes, `id` 0 bytes and `dat` 45,056 bytes. The bank begins with
`ps2_DTPK`, the word 0x4C02 and its size 0xB000.

## Event scenery (mdl\map\ev)

`mdl\map\ev\` holds 21 pairs of loose `.pxy` and `.txy` files without a
container: `E3_DUMMY`, `E3_DYU01_EV01`, `E3_DYU01_EV02`, `E3_ELS01_EV01`,
`E3_EVE01`, `E3_EVE05S`, `E3_EVE14`, `E3_EVE15L`, `E3_EVE22`, `E3_EVE23S`,
`E3_EVE24`, `E3_EVE27`, `E3_EVE28`, `E3_EVE29`, `E3_EVE34`,
`E3_HAK01_EV01` to `E3_HAK01_EV03`, `E3_HOS17_EV01`, `E3_KYO05_EV01` and
`E3_ZCF05_EV01`. All but `E3_DUMMY` also exist as `.map` files without an
`id` section in `mdl\map\cf\`. The `.pxy` files are 2,096 to 1,650,960
bytes, the `.txy` files 8,752 to 1,659,856. No name table of the executable
names this directory, and no string of the code builds a path into it.

An event scene does not read these files. The element list of its `.xev`
names its sets as `mdl/map/ev/<name>` (or `mdl/map/cf/<name>` for a field
map), and the event pack `evt\<scene>.xep` carries the `pxy` and `txy` of
each set in a kind 1 record, which `xevResourceStreamLoad` in
`src/main/XenoActorEvent_ReadItem.c` unpacks (see
[Event resource packs](skeletons-and-motion.md#event-resource-packs-xep)).
The packs of both discs name 25 sets of `mdl/map/ev/`. Compared with the
loose files:

| Loose pair | Sets |
| --- | --- |
| Byte-identical to the copy in every pack that uses it | 7: `E3_DYU01_EV02`, `E3_EVE01`, `E3_EVE23S`, `E3_EVE27`, `E3_EVE29`, `E3_HAK01_EV01`, `E3_HAK01_EV02` |
| Different from the copy in every pack that uses it | 8: `E3_DYU01_EV01`, `E3_ELS01_EV01`, `E3_EVE15L`, `E3_EVE22`, `E3_EVE24`, `E3_EVE34`, `E3_HOS17_EV01`, `E3_ZCF05_EV01` |
| Used by no pack | 6: `E3_DUMMY`, `E3_EVE05S`, `E3_EVE14`, `E3_EVE28`, `E3_HAK01_EV03`, `E3_KYO05_EV01` |

Ten sets exist only inside the packs: `E3_EVE02L`, `E3_EVE04L`, `E3_EVE04S`,
`E3_EVE07`, `E3_EVE20`, `E3_EVE25L`, `E3_EVE39`, `E3_EVE40`, `E3_EVE42` and
`E3_ZCF05_EV02`. The event formats are described in
[Scripts and archives](scripts-and-archives.md) and
[Skeletons and motion](skeletons-and-motion.md).

## Place data that is not a file

Apart from the list, the map and the script, a place loads no table file.
The table below shows where each kind of place data is found.

| Data | Where it is | Described in |
| --- | --- | --- |
| Which character, enemy and object models a place needs | the place list (`act`, `ene`, `mdl`) | [Place lists](#place-lists-cfnnnnt) |
| Where the player enters | the marker table of the map (group 0x300) and the jump points that the script adds with `jumpPos` | [Markers](#markers-0x0300), [Jump points](../game/maps-and-collision.md#jump-points) |
| Where characters, enemies, doors, treasure boxes, pickups and save points stand | the place script `cf\us\NNNN.sb`, through the natives that create map units | [Map units](../game/map-units.md), [Field enemies](../game/field-enemies.md) |
| What a treasure box or a pickup holds | `gActorScanTable` in the executable (`src/main/mapUnitTables.c`), 8-byte rows found by key with `pickupEntryFind` | [Map units](../game/map-units.md) |
| Behaviour of field enemies and characters | the script, through the `enepc` natives | [Field enemies](../game/field-enemies.md) |
| Battle formations of a stage | the battle overlay's formation tables, filtered by the stage number | [Battle](../game/battle.md) |
| Camera set-up | the camera area meshes and paths of the map, the camera entries set by the script | [Cameras](../game/cameras.md) |

The scenery section of a map also carries two record tables that
`stageSetup` keeps as `sceneRecords` and `subSceneRecords` (scene data
`+0x34`, `+0x6C` and `+0xD0`). They are part of the model format and are
described in [Models and textures](models-and-textures.md).

The following diagram shows which file supplies which part of a place.

```mermaid
flowchart LR
    T["cf\NNNN.t<br/>place list"] -->|"map key"| M["mdl\map\cf\name.map"]
    T -->|"model and pack keys"| R["mdl\chr, mdl\ene, mdl\obj, pac\cf, pac\bat"]
    T -->|"effect names"| E["ef\esd\..."]
    T -->|"mapse C, mapse L"| S["snd\dat\zone.dap, fs_*.dap, name.dap"]
    M --> P["pxy: scenery"]
    M --> X["txy: textures"]
    M --> I["id: floors, areas, markers, camera paths, grid"]
    SB["cf\us\NNNN.sb<br/>place script"] -->|"natives"| U["map units, enemies, jump points, cameras"]
    I --> U
```

## Files nothing loads

The following files are on the disc but no name table or code path of the
game reaches them in the parts read for this page.

| Files | Count | Note |
| --- | --- | --- |
| Field maps without an `id` section that the name table omits | 122 | `bg01` to `bg06`, `bgTt`, the `brok_*`, `cursor*`, `gimic*`, `goal*`, `start*` and `sym*` maps, `nulblock`, `square`, `triangle`, `yajirusi`, the `E3_EVEnn` and `*_EVnn` scenery, `E3_MG01`, `E3_MG02`, `E3_SUY04`, `E3_MIK06_01`, `E3_MIK06_02`, `E3_UMD07_01`. The helper names match the minigame models of `mg1\com\ModelExt\` |
| `O_TST.map` | 1 | A complete test map with an `id` section, not in the name table |
| `E3_DYU13`, `E3_MIK19`, `E3_ZCF07`, `E3_ZCF08` | 4 | In the name table but named by no place list |
| The 19 empty shells | 19 | In the name table, named by no place list, no content |
| `SUI_B02.map` | 1 | A battle stage that the battle name table omits |
| `mdl\map\ev\` | 42 | No name table, see [Event scenery](#event-scenery-mdlmapev) |

Two names of the field table have no file: `E3_MIK24` and `E3_MIK25`. No
place list names them.

The event scenes take their sets from their own `.xep` packs, never from
`mdl\map\ev\` or from the `.map` files of the scenery (see
[Event scenery](#event-scenery-mdlmapev)).

## Source files

| File | Contents |
| --- | --- |
| `src/main/stageState.c` | `gameIdFileLoad` (reads `cf\NNNN.t`), `stateBlockCdReadDone`, `sceneSlotLoadRequest`, `slotZeroLoadDecode`, `stageSetup` (reads the section table) |
| `src/main/sceneResourceList.c`, `include/main/sceneResourceList.h` | The place list parser `sceneListParse`, the command table `gSceneCommandTable`, the mode letters `gSceneModeChars`, the record `SceneResourceList` and `sceneListSubmitKeys` |
| `src/main/nameMap.c` | `gNameMapTable`, the model to motion pack renames used by `act` and `ene` |
| `src/main/srs.c` | `srsParseEffectFileName` and `srsBuildAssetName` for `effect` lines |
| `src/main/gameLoopRuntime.c` | `gameLoopLoadStreams` and `gameLoopLoadSoundStream` for `mapse` lines, `gameLoopRebuildQueue` |
| `src/main/gameScene.c` | `gameWaitSceneLoad` and `gameSetupSceneMemory`, which act on the mode |
| `src/main/xc_decode.c`, `include/main/xc_decode.h` | The `Xc` container, `XcPayloadLinks`, `xcKeyFindByName` |
| `src/main/undulate.c`, `include/main/undulate.h` | The `id` block: `mapFixupBlockRelocate`, `mapRecordGroupFind`, the mesh, keep-off, moving floor and grid structures, `mapPlaneDistance`, `mapCheckGridCells` |
| `src/main/game_camera.c` | `cameraMeshSelect` (group 0x600), `cameraEntryProbe` |
| `src/main/cameraModule.c`, `src/main/segmentSpline.c` | Group 0xC00: `cameraPathBlocksSelect`, `objectAdvanceAlongPath`, `segmentTableSelect`, `segmentSplineSample` |
| `src/main/cameraScriptNatives.c` | The native `Chgid` |
| `src/main/soundCue.c` | `soundCueReset`, which reads the sound area codes (group 0x700) |
| `src/main/mapProbe.c` | The guide mesh probes (group 0x200) |
| `src/main/mapUnitTables.c` | `gActorScanTable`, `pickupEntryFind` |
| `src/main/slotObjectNatives.c` | `scriptBattleMapSet`, the native `setBattleMap` |
| `src/ov02/battle_model_load.c` | `battleMapModelLoad`, `battleMapModelBind`, `mapModelKeyMake` (battle stages) |
| `src/ov02/battle_sound_slots.c` | `soundSlotLoadEvent` (the `dat` section) |
| `src/ov02/scene_load.c`, `src/ov02/formation_records.c` | `battleStepBuildFormation` and the stage filter of the formations |
| `src/main/sound_driver.c` | `seBankInstall` and the `ps2_` magic |
