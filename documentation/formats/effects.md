# Effect files

Xenosaga Episode III draws its particles, flashes, trails, screen tints and camera shakes from effect files. An effect file is a chain of 64-byte chunks that carries the images, colour tables and small models an effect needs, together with one or more effect scripts. A script is a block of 16-bit words that says when lines of particles start, how their points move, grow and fade, which images they show, and which special effects, trails, flares and camera moves go with them. Characters and weapons carry a related table, the `epf` section, which lists the points on the skeleton where effects attach.

Every layout below was checked against all files of its kind on the disc, and each section names how many. The code that reads the files is described on [sef](../libraries/sef.md), [sef drawing](../libraries/sef-drawing.md), [sdv](../libraries/sdv.md) and [sv](../libraries/sv.md).

[← Back to the overview](../README.md) · [Files and resources](../architecture/files-and-resources.md)

## Contents

- [Files at a glance](#files-at-a-glance)
- [Effect keys and file names](#effect-keys-and-file-names)
- [The chunk container](#the-chunk-container)
- [Loose effect files (.esd)](#loose-effect-files-esd)
- [Effect packs (.esp)](#effect-packs-esp)
- [Map effect files](#map-effect-files)
- [The esp section of .sme packs](#the-esp-section-of-sme-packs)
- [Images and colour tables](#images-and-colour-tables)
- [Models](#models)
- [The effect script](#the-effect-script)
- [The record table](#the-record-table)
- [Slots and events](#slots-and-events)
- [Line scripts](#line-scripts)
- [Key tracks](#key-tracks)
- [Image lists](#image-lists)
- [Specials, alters, flares and camera tables](#specials-alters-flares-and-camera-tables)
- [Spec lists and emitters](#spec-lists-and-emitters)
- [A complete example](#a-complete-example)
- [Older script layouts](#older-script-layouts)
- [The epf section of .chr and .wpn containers](#the-epf-section-of-chr-and-wpn-containers)
- [How the game loads effects](#how-the-game-loads-effects)
- [Statistics](#statistics)
- [Unused data, copies and limits](#unused-data-copies-and-limits)

## Files at a glance

All effect files sit in archive group 00 under `ef\`. The loose files of single effects are `.esd` files, sorted into folders of one hundred effect numbers. Packs that hold several scripts are `.esp` files. The map folders use the `.esp` extension too, for the effects of one place. Two more homes for effect data are the `esp` section of the `.sme` motion packs and the `epf` section of the character and weapon containers.

| Directory | Extension | Files | Smallest | Median | Largest | Total bytes |
| --- | --- | --- | --- | --- | --- | --- |
| `ef\esd\ce000\` to `ef\esd\pe800\` (17 folders) | `.esd` | 2,058 | 0 (`ee105_028.esd`, `ee109_007.esd`) | 11,392 | 859,328 (`ee109_018.esd`) | 91,895,296 |
| `ef\esd\us\` | `.esd` | 25 | 11,776 | 11,776 | 11,776 | 294,400 |
| `ef\esp\` | `.esp` | 179 | 128 (`ce300.esp`) | 72,512 | 358,848 (`pe728.esp`) | 15,005,888 |
| `ef\esp\us\` | `.esp` | 2 | 172,288 (`default.esp`) | | 190,272 (`cfdef.esp`) | 362,560 |
| `ef\map\` | `.esp` | 705 | 128 | 128 | 1,267,776 (`ef2240.esp`) | 26,330,176 |
| `ef\map\us\` | `.esp` | 40 | 11,968 (`ef1220.esp`) | 38,336 | 700,288 (`ef2320.esp`) | 7,288,640 |
| `pac\cf\`, `pac\bat\` | `esp` section of `.sme` | 328 of 699 packs | | | | |
| `mdl\chr\`, `mdl\ene\`, `mdl\rob\`, `mdl\obj\`, `mdl\etc\` | `epf` section of `.chr` | 234 of 919 | 112 (`E3obj095.chr`) | | 1,360 (`top019.chr`) | 177,248 |
| `mdl\wpn\` | `epf` section of `.wpn` | 115 of 134 | 80 (`kosmos_lc01.wpn`) | | 560 (`kosmos_sp01a.wpn`) | 22,576 |

The seventeen `.esd` folders are `ce000`, `ce100`, `ce200`, `ce300`, `ce400`, `ce500`, `ce800`, `ee000`, `ee100`, `ee200`, `pe000`, `pe100`, `pe200`, `pe300`, `pe500`, `pe700` and `pe800`. A folder name is the prefix and the first digit of the effect number followed by two zeros, so `ce000` holds the effects `ce000` to `ce099`. The `us` folders hold the files whose text or images depend on the language. A smaller disc for another language would carry its own two-letter folder in the same places.

In numbers, the files parsed for this page were 2,083 `.esd` files (2,081 with data), 926 `.esp` files (181 packs in `ef\esp\` and 745 map files), 328 `esp` sections of `.sme` packs and 349 `epf` sections. Together they hold 4,356 effect scripts: 2,081 in loose files, 770 in packs, 843 in map files and 662 in `.sme` packs.

## Effect keys and file names

The game names every effect with a 32-bit key. Bits 28 and 29 select the kind, bits 12 to 21 hold the effect number and bits 0 to 9 the sub number. The kind gives the two-letter prefix of the file name.

| Kind (bits 28-29) | Prefix | Used for | File name |
| --- | --- | --- | --- |
| 0 | `pe` | Battle effects. Battle code builds the key from the sequence index of a unit and an event number | `pe%03d_%03d.esd`, for example `pe000_001.esd` |
| 1 | `ce` | Common effects outside the battle rules, such as those named in map and slot scripts | `ce%03d_%03d.esd`, for example `ce304_001.esd` |
| 2 | `ee` | Event effects. The cutscene player builds these keys as `(group << 12) \| part \| 0x20000000` | `ee%03d_%03d.esd` |
| 3 | `ef` | The effect file of a map. The low 28 bits are a four-digit number | `ef%04d.esp`, for example `ef1020.esp` |

A key of kinds 0 to 2 names one script inside a file. The file name of the script, with its sub number and the `.esd` extension, is also the name stored in the chunk that holds it, so the loader finds a script by comparing the start of that name with the stem built from the key.

Where a script lives depends on the class that `srsClassifyEffectKey` in `src/main/srs.c` gives the key. The class is decided by the kind and the effect number only.

| Class | Keys | Where the script comes from |
| --- | --- | --- |
| 0 | Every key not listed below, among them all `ee` keys | Its own `.esd` file under `ef\esd\` |
| 1 | `ce100`, and `pe300` to `pe399` | The package of the scene, `default.esp` (battle) or `cfdef.esp` (field) |
| 2 | `ce320` to `ce326`, `ce330` to `ce334`, `pe001` to `pe010`, `pe101` to `pe104` and `pe500` to `pe800` | A pack that is already in memory, usually the `esp` section of a `.sme` pack |
| 3 | All `ef` keys | A map effect file |

`srsBuildAssetName` turns a name into a disc path. A file of class 0 goes to `ef\esd\` and the folder made of the first three characters of the name plus `00`. A `ce` name whose sub number is `999` goes to the language folder instead. A map file is looked for in the language folder of `ef\map\` first and in `ef\map\` when that file does not exist. Any other name goes to `ef\esp\`.

The flowchart follows one key through these rules.

```mermaid
flowchart TD
    K["effect key"] --> C{"class from<br/>srsClassifyEffectKey"}
    C -->|"0"| S{"ce prefix and<br/>sub number 999?"}
    S -->|"yes"| L["ef\esd\us\ce003_999.esd"]
    S -->|"no"| F["ef\esd\pe000\pe000_001.esd"]
    C -->|"1"| P["package of the scene<br/>ef\esp\us\default.esp<br/>or ef\esp\us\cfdef.esp"]
    C -->|"2"| M["pack already in memory<br/>esp section of a .sme pack"]
    C -->|"3"| E{"ef\map\us\ef1010.esp<br/>exists?"}
    E -->|"yes"| U["read it"]
    E -->|"no"| N["ef\map\ef1020.esp"]
```

The rule for the language folder looks at the last three characters of the sub number and wants all three to be `9`. Eight of the 25 files in `ef\esd\us\` have other sub numbers (`ce003_993`, `ce003_994`, `ce007_998`, `ce011_998` and `ce018_996` to `ce018_998`), so this rule never sends a request to them. The game reads the copies of the same names in `ef\esd\ce000\` instead.

## The chunk container

Every effect file, pack and map file is a chain of chunks. Each chunk starts with a 64-byte header. The header is followed by the data of the chunk, and the next chunk starts `size` bytes after the start of the header. All fields are little-endian. This layout holds for all 2,081 non-empty `.esd` files, all 926 `.esp` files, all 328 `esp` sections of `.sme` packs and the 2,111 files nested inside them, 5,446 chains in all, and every one of them ends with a kind 0 chunk exactly at its end.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| 0x00 | 4 | u32 | size | Bytes from the start of this header to the next chunk. In the first chunk of a file, the size of the whole file |
| 0x04 | 4 | u32 | storage | Bytes of data the loader reserves. For images, the video memory the image takes (see below). For scripts and models, the bytes of data. 0 in kinds 0 and 1 |
| 0x08 | 2 | s16 | kind | What the chunk holds, see the next table |
| 0x0A | 2 | u16 | id | Low byte: the number by which scripts refer to the image, colour table or model. High byte: always 0 on the disc |
| 0x0C | 2 | u16 | width | Width of an image in pixels, 8 for a colour table |
| 0x0E | 2 | u16 | height | Height of an image in pixels, 2 or 8 for a colour table |
| 0x10 | 2 | s16 | depth | Bits per pixel, 4 or 8 |
| 0x12 | 2 | u16 | class | 0, 1 or 2, see below |
| 0x14 | 44 | char | name | File name of the part, ended by a zero byte |

| Kind | Data | Count on the disc | Read by |
| --- | --- | --- | --- |
| 0 | End of the chain. All header fields are 0 | 5,446 | |
| 1 | File header with no data. `size` is the length of the whole file and `name` the file name | 5,446 | Skipped (the next header follows at +0x40) |
| 2 | Header only, like kind 1 | 0 | Skipped |
| 3 | Colour table (CLUT) | 15,287 | `svAddClut` |
| 4 | Image, in an `.esd` file | 10,890 | `svAddImage` |
| 5 | Effect script | 4,356 | `svAddScript` |
| 6 | Model geometry (`.pxy`) | 5,712 | `svAddModel` |
| 7 | Image, in a pack | 4,408 | `svAddImage` |
| 8 | Ends the walk | 0 | |
| 9 | Model texture coordinates and materials (`.txy`) | 5,556 | `svAddModel` |
| 10 | A whole `.esd` file nested in a pack or map file | 2,111 | `svAddScript2` |

The counts include the chunks inside nested files. Kinds 2 and 8 never occur. Any kind above 10 would stop the walk, and none does.

The class field tells what kind of file the chunk came from. In kind 1 headers it is 0 for the loose and nested `.esd` files and for the two packages `default.esp` and `cfdef.esp` (4,358 headers), 1 for the other 343 packs and 2 for the 745 map files. Nested files (kind 10) carry 1 when they sit in a pack, 2 in a map file and 0 in the 25 that `cfdef.esp` holds. Images of kind 7 have class 1 in 4,319 of 4,408 chunks, and kind 4 images always have class 0. The loader never reads the class.

### A worked example

`ef\esd\pe000\pe000_001.esd` is 85,504 bytes long and has the most common chunk order of a battle effect: the script, four images, four colour tables and one model.

| Offset | size | storage | kind | id | width | height | depth | name |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 0x00000 | 0x14E00 | 0 | 1 | 0 | 0 | 0 | 0 | `pe000_001.esd` |
| 0x00040 | 0x00E40 | 0xE00 | 5 | 0 | 0 | 0 | 0 | `pe000_001.esd` |
| 0x00E80 | 0x00240 | 0x1000 | 4 | 1 | 32 | 32 | 4 | `flash.bmp` |
| 0x010C0 | 0x08040 | 0x10000 | 4 | 7 | 128 | 256 | 8 | `line03.bmp` |
| 0x09100 | 0x02040 | 0x4000 | 4 | 5 | 64 | 128 | 8 | `line02.bmp` |
| 0x0B140 | 0x04040 | 0x4000 | 4 | 9 | 128 | 128 | 8 | `tama01.bmp` |
| 0x0F180 | 0x00080 | 0x40 | 3 | 2 | 8 | 2 | 4 | `flash.clt` |
| 0x0F200 | 0x00440 | 0x400 | 3 | 8 | 8 | 8 | 8 | `line03.clt` |
| 0x0F640 | 0x00440 | 0x400 | 3 | 6 | 8 | 8 | 8 | `line02.clt` |
| 0x0FA80 | 0x00440 | 0x400 | 3 | 10 | 8 | 8 | 8 | `tama01.clt` |
| 0x0FEC0 | 0x00C80 | 0xC30 | 6 | 3 | 0 | 0 | 0 | `tex_wakka05.pxy` |
| 0x10B40 | 0x04280 | 0x4230 | 9 | 4 | 0 | 0 | 0 | `tex_wakka05.txy` |
| 0x14DC0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | |

The script is 3,584 bytes. The images and their colour tables are numbered in pairs (image 1 with table 2, image 7 with table 8, and so on), and the model takes the numbers 3 and 4. A script refers to these numbers, never to the names. The `flash.bmp` chunk is only 576 bytes long but reserves 4,096 bytes of video memory, and the `line03.bmp` chunk reserves 64 KB for 32 KB of pixels. The reason is given under [Images and colour tables](#images-and-colour-tables).

The diagram shows the same chain as boxes. Each arrow is a jump of `size` bytes.

```mermaid
flowchart LR
    H["kind 1<br/>pe000_001.esd<br/>size 0x14E00"] --> S["kind 5<br/>script<br/>0xE00 bytes"]
    S --> I1["kind 4<br/>flash.bmp id 1"]
    I1 --> I2["kind 4 ×3<br/>line03, line02, tama01"]
    I2 --> C["kind 3 ×4<br/>colour tables 2, 8, 6, 10"]
    C --> M1["kind 6<br/>tex_wakka05.pxy id 3"]
    M1 --> M2["kind 9<br/>tex_wakka05.txy id 4"]
    M2 --> E["kind 0<br/>end"]
```

The names are those of the source images and models. 15,278 of the 15,287 colour tables end in `.clt`, and all 4,408 images of kind 7 and 9,982 of the 10,890 images of kind 4 end in `.bmp`. A few hundred chunks carry a path from the authoring machine instead of a bare name, such as `x:\particle\sozai\ep2\ce102_999`. Behind the zero byte that ends a name, 6,411 colour table and 6,117 image headers still hold the rest of an older, longer name. The loader stops at the zero byte and never sees it.

## Loose effect files (.esd)

A loose `.esd` file holds one effect script and the images, colour tables and models of that script. It is one chunk chain: the kind 1 header, the kind 5 script, then the images, their colour tables and the models. 2,081 of the 2,083 files follow one of four orders (repeated kinds counted once). The two others, `ee105_028.esd` and `ee109_007.esd`, are empty files of 0 bytes.

| Chunk order | Files | Example |
| --- | --- | --- |
| header, script, end | 784 | `ef\esd\ce000\ce000_003.esd` |
| header, script, images, colour tables, end | 452 | `ef\esd\ce000\ce000_005.esd` |
| header, script, images, colour tables, models, end | 661 | `ef\esd\pe000\pe000_001.esd` |
| header, script, models, end | 184 | `ef\esd\ce000\ce000_032.esd` |

The script is always the second chunk. Its name is the name of the file, and the kind 1 header carries the same name. Across the 2,081 files there are 2,081 scripts, 5,758 images, 5,757 colour tables and 2,498 geometry and 2,437 texture model chunks (a model can have more than one geometry chunk for one texture chunk). The 784 files that are just a script take their pictures from the scene package (references with bit 0x100) or, like `ef\esd\ce300\ce304_001.esd`, from a pack that holds the same script.

Within one file every image, colour table and model has its own id, so an id names one chunk. This holds for all 2,590 chains that the loader turns into one list (loose files, packs and `.sme` sections) and for the 843 nested files of the map files. The order of the chunks does not follow the ids: `pe000_001.esd` pairs image 1 with table 2 and image 7 with table 8, while `ce304.esp` numbers its seven images 1 to 7 and their tables 8 to 14.

The loader treats a loose file as a single list. `svAnalyzeChunk` walks the chain and adds every image, colour table, model and script it meets as an entry of that list. A list has room for 140 entries. The largest loose file is `ee109_018.esd` (859,328 bytes) in the `ee100` folder.

## Effect packs (.esp)

A pack gathers the scripts of a group of effects that share images. Its chain holds images (kind 7), colour tables, models, and then one kind 10 chunk for each script. A kind 10 chunk wraps a complete `.esd` file: its data is a kind 1 header, the kind 5 script and a kind 0 end. The 181 packs in `ef\esp\` follow six orders.

| Chunk order | Packs | Example |
| --- | --- | --- |
| header, images, colour tables, models, nested files, end | 162 | `ef\esp\pe001.esp` |
| header, images, colour tables, nested files, end | 12 | `ef\esp\ce301.esp` |
| header, images, colour tables, models, end | 2 | `ef\esp\ce401.esp`, `ef\esp\ce403.esp` |
| header, nested files, end | 2 | `ef\esp\ce302.esp`, `ef\esp\ce402.esp` |
| header, end | 2 | `ef\esp\ce300.esp`, `ef\esp\pe588.esp` (128 bytes each) |
| header, models, nested files, end | 1 | `ef\esp\pe719.esp` |

The two packages `default.esp` and `cfdef.esp` in `ef\esp\us\` have the first and most common order. They hold the scripts of class 1 and the images these scripts share, and each is read whole into a buffer of 196,608 bytes. Two packs (`ce401.esp`, `ce403.esp`) hold images and models but no script, and two (`ce300.esp`, `pe588.esp`) hold nothing.

The nested file follows a fixed arrangement, checked on all 2,111 kind 10 chunks of the disc.

| Offset in the kind 10 chunk | Size | Content |
| --- | --- | --- |
| 0x00 | 0x40 | Kind 10 header. `storage` is `size - 0x40`, the name is the name of the script |
| 0x40 | 0x40 | Kind 1 header of the nested file. Its `size` is the outer `size - 0x40`, its name is the same script name |
| 0x80 | 0x40 | Kind 5 header of the script |
| 0xC0 | | Script data. `svAddScript2` points the list entry here |
| | 0x40 | Kind 0 end of the nested file, which is also the end of the kind 10 chunk |

Because the inner size equals the outer size minus 0x40, the walk of the outer chain can step over the kind 10 chunk either from its own header or from the nested header that follows it. The map loader uses the second way, see [Map effect files](#map-effect-files).

In a pack, the nested file is usually just header, script and end (1,255 of 1,268 nested files in packs). Thirteen nested files, in `ce301.esp`, `ce302.esp`, `ce306.esp`, `ce380.esp`, `pe004.esp`, `pe009.esp` and the `.sme` packs `C3canan00.sme` and `C3ziggy00.sme`, still carry their own images and models. When a pack is registered as one list, the loader adds only the chunks at the top level and the scripts of the nested files, so these inner images are never loaded and the scripts draw with the images of the pack.

The diagram shows a pack with one nested file.

```mermaid
flowchart TD
    A["kind 1 header<br/>pe001.esp"] --> B["kind 7 images<br/>kind 3 colour tables"]
    B --> C["kind 6 and 9<br/>models"]
    C --> D["kind 10<br/>pe001_001.esd"]
    D --> E["more kind 10 chunks"]
    E --> F["kind 0 end"]
    D -.-> D1["+0x40 kind 1<br/>pe001_001.esd"]
    D1 -.-> D2["+0x80 kind 5<br/>script header"]
    D2 -.-> D3["+0xC0 script data"]
    D3 -.-> D4["kind 0 end"]
```

Packs in `ef\esp\` come in two groups. `pe001` to `pe010`, `pe101` to `pe104`, `pe501` to `pe588`, `pe701` to `pe733` and `ce320` to `ce333` hold effects of class 2. 154 of them are byte for byte the `esp` section of a `.sme` pack of the same name (see [The esp section of .sme packs](#the-esp-section-of-sme-packs)). The packs `ce300` to `ce307`, `ce350` to `ce385` and `ce401` to `ce403` hold effects of class 0, and none of these 37 packs appears in a `.sme` pack. Their scripts also exist as loose files in `ef\esd\ce300\` and `ef\esd\ce400\`, but the loose files hold the script alone: `ef\esd\ce300\ce304_001.esd` is a header, the 5,056-byte script and the end chunk, while the images and models that the script names (ids 1 to 22) are in `ef\esp\ce304.esp`. Such a script draws its pictures only when the pack is in memory as a list, because the lookup of a script searches all lists for its name. Most of the packs whose scripts use the [older script layouts](#older-script-layouts) are among these 37.

## Map effect files

A map effect file holds the effects that play in the background of one place. Its name is `ef` and the four-digit map number. The chain holds only kind 1 and kind 10 chunks, and each nested file is a full `.esd` file with its own images, colour tables and models.

| Folder | Files | Without effects | With effects | Nested scripts |
| --- | --- | --- | --- | --- |
| `ef\map\` | 705 | 438 | 267 | |
| `ef\map\us\` | 40 | 0 | 40 | |
| Both | 745 | 438 | 307 | 843 |

The 438 files without effects are 128 bytes long: a kind 1 header with class 2 and the end chunk. `ef\map\ef1230.esp` is one of them.

| Offset | Bytes | Meaning |
| --- | --- | --- |
| 0x00 | `80 00 00 00` | size 128, the whole file |
| 0x04 | `00 00 00 00` | storage 0 |
| 0x08 | `01 00 00 00` | kind 1, id 0 |
| 0x0C | `00 00 00 00` | width and height 0 |
| 0x10 | `00 00 02 00` | depth 0, class 2 |
| 0x14 | `ef1230.esp` | name |
| 0x40 | 64 zero bytes | kind 0 end |

`ef\map\ef1020.esp` (46,464 bytes) has two effects. The kind 10 chunks at 0x40 and 0x59C0 hold `ce001_002.esd` (22,912 bytes) and `ce001_035.esd` (23,424 bytes), each with its own images. Each nested file numbers its chunks on its own, because each becomes its own list. The 40 files in `ef\map\us\` have no twin in `ef\map\`: a map with text in its effects exists only in the language folder.

The map loader registers each nested file as a list of its own. When `svRegisterResourceFile` sees a request whose size word has bits 28 and 29 set (a key of kind 3), it walks the outer chain and, for every kind 5 or kind 10 chunk, takes the first free list among lists 4 to 43, names it after the request and walks the nested chain into it. A map file with more nested files than there are free lists loses the rest.

```mermaid
flowchart LR
    R["svRegisterResourceFile<br/>key of kind 3"] --> W{"next chunk"}
    W -->|"kind 1 or 2"| W
    W -->|"kind 10"| L["first free list<br/>of lists 4 to 43"]
    L --> A["svAnalyzeChunk<br/>on the nested chain"]
    A --> W
    W -->|"kinds 3, 4, 6, 7, 9"| W
    W -->|"kind 0"| X["done"]
```

The largest map file, `ef\map\ef2240.esp`, is 1,267,776 bytes. Nested chains in map files carry up to fifteen images, fifteen colour tables, eleven geometry chunks and ten texture chunks.

## The esp section of .sme packs

The `.sme` motion packs of characters and E.S. (see [Files and resources](../architecture/files-and-resources.md)) are Xc containers with the sections `xap`, `esp`, `dat` and `dap`. The `esp` section carries the effects that go with the motions. In 328 of the 699 `.sme` packs it has data, in 188 it is empty, and the rest have no `esp` section. The section is either a loose `.esd` file or a pack, byte for byte like the files of `ef\`.

| Content of the section | Sections | Chunk order | Example |
| --- | --- | --- | --- |
| One `.esd` file | 15 | header, script, images, colour tables, end | |
| One `.esd` file | 149 | header, script, images, colour tables, models, end | |
| A pack | 155 | header, images, colour tables, models, nested files, end | `pac\cf\C3shion00.sme` with `ce320.esp` |
| A pack | 8 | header, images, colour tables, nested files, end | |
| A pack | 1 | header, models, nested files, end | `pe719.esp` |

The names in these sections cover `ce320` to `ce333`, `pe000_001` to `pe000_088`, `pe001` to `pe010`, `pe051` to `pe057`, `pe101` to `pe104`, `pe111` to `pe114`, `pe200` and `pe501` to `pe733`. 281 of the names sit in battle packs under `pac\bat\` and 12 in field packs under `pac\cf\`. Of the 162 sections that hold a named pack, 154 are identical to the `ef\esp\` file of that name and 8 differ. Among the eight are the `ce322` pack of `C3kosmos00.sme` and `C3_kosmos.sme`, `ce326` of `C3chaos00.sme`, `ce330` of `M3dinah00.sme` and `ce332` of `C3_reuben.sme`.

The motion loader hands the second section of a pack to the effect loader. `actorModelSectionELoad` in `src/main/actorChild.c` keeps the first section (the `xap` motion data) and, when asked to, passes the address of the second section (`esp`) to `srsStartResourceLoad`. That function reads the name at +0x14 of the kind 1 header, turns it into a key and registers the chain as one of the lists 4 to 43. A list whose key is already loaded at the same address is kept, and a list with the same key at another address is released first.

## Images and colour tables

Images are stored as raw indexed pixels, 4 or 8 bits each, in the order the Graphics Synthesizer expects for the formats PSMT4 and PSMT8. Each image has a colour table of 16 or 256 colours. The counts below cover all 15,298 images and 15,287 colour tables of the disc, nested files included.

| Chunk | Depth 4 | Depth 8 | Most common sizes |
| --- | --- | --- | --- |
| Kind 4 image (in loose and nested `.esd` files) | 4,706 | 6,184 | 64×64 (4,736), 32×32 (2,992), 128×128 (1,160) |
| Kind 7 image (in packs) | 2,915 | 1,493 | 64×64 (2,260), 32×32 (1,808) |

| Colour table | Tables | width × height × depth | Data bytes | Upload |
| --- | --- | --- | --- | --- |
| 16 colours | 7,612 | 8 × 2 × 4 | 64 (16 colours of 4 bytes) | 8 by 2 pixels |
| 256 colours | 7,675 | 8 × 8 × 8 | 1,024 (256 colours of 4 bytes) | 16 by 16 pixels |

A colour is four bytes, red, green, blue and alpha. For the colour tables, `storage` is always the data size and `size` always `storage + 0x40`.

The `storage` field of an image is the space the image takes in video memory. For 13,661 images it equals the size of the pixel data. For the other 1,637, mostly small or narrow images, `storage` is larger, because the Graphics Synthesizer stores textures in blocks and a small texture still takes a whole block area. The chunk then holds only the pixels (1,608 images) or the pixels followed by padding up to `storage` (29 images). Two examples from `pe000_001.esd`:

| Image | Size | Depth | Pixel bytes | `storage` | Chunk data |
| --- | --- | --- | --- | --- | --- |
| `flash.bmp` | 32 × 32 | 4 | 512 | 4,096 | 512 |
| `line03.bmp` | 128 × 256 | 8 | 32,768 | 65,536 | 32,768 |

`svAddImage` uses `storage` to advance the video memory cursor of the list, with one more adjustment for images that are not square: `storage` is multiplied by half the ratio of the long side to the short side. A 4-bit square image of 16 by 16 pixels or less takes a fixed size. A colour table moves the cursor by 1 KB (256 colours) or 512 bytes (16 colours).

Scripts refer to images and colour tables by id. An image reference is a 16-bit value whose low byte is the id. Bit 0x100 sends the lookup to list 0, the package of the scene, and the lookup ignores the other bits. Of the 27,489 image records of the disc, 274 carry bit 0x100, 11,028 carry bit 0x200 and 2,498 carry bits 0x2200. Bit 0x2000 is set when the id names a model: in `ce304.esp` the image list of `ce304_001` names `0x2211` and `0x2215`, which are the ids 17 and 21 of the chunks `wa_01.pxy` and `wa_01.txy`, so the points of that line are drawn as the model `wa_01`. `svGetImageListItem` returns the first entry of the list whose id byte matches, whatever its kind.

## Models

Kinds 6 and 9 hold the models that effects draw, in the formats described on [pxy](../libraries/pxy.md). Kind 6 data starts with the magic `pxy` and a zero byte (5,712 chunks), kind 9 with `txy` and a zero byte (5,556 chunks). Width, height and depth are always 0. The names end in `.pxy` and `.txy`, or carry a path.

| Kind | Chunks | `size - 0x40 - storage` |
| --- | --- | --- |
| 6 | 5,712 | 0 (1,418), 16 (1,468), 32 (1,319), 48 (1,507) |
| 9 | 5,556 | 16 (4,145), 48 (1,411) |

The data is padded to a multiple of 64 bytes after `storage` bytes. `svAddModel` adds both kinds as list entries of resource kind 6 and sets bit 0x2000 in their id word. A model takes no video memory of the effect lists.

## The effect script

An effect script is an array of 16-bit little-endian words. Every reference inside it is a word offset from the start of the script, so a script can be moved anywhere in memory. An offset of 0 or `0xFFFF` means "no table". Floats are stored as two words, the low half first.

All 4,356 scripts of the disc start with the same eight words. Word 8 is the kind of the script, and the words after it are operands whose meaning depends on the kind.

| Word | Value | Meaning |
| --- | --- | --- |
| 0 to 7 | `0003 0006 FFFF 0008 FFFF 0001 FFFF 0000` | Fixed prologue, not read by the effect code |
| 8 | kind | See the next table |
| 9 onwards | operands | See the next table |

| Kind | Operands | Meaning | `.esd` | packs | maps | `.sme` |
| --- | --- | --- | --- | --- | --- | --- |
| `0x3C` | w9 = T | One record table at word T | 1,839 | 660 | 757 | 492 |
| `0x3D` | w9 = T | Like `0x3C` | 28 | 1 | 2 | 1 |
| `0x3E` | w9 = owner group word, w10 = T0, w11 = T1 | Two record tables, chosen by the caller. The owner group word sets the group scale (low 14 bits, or the whole signed word when bit 0x4000 is set) | 143 | 85 | | 152 |
| `0x3F` | w9 = count, w10 onwards = one table per slot | Variants. The slot comes from the key: keys `pe300` to `pe340` use `(key - 1) & 0xF` | 2 | 2 | | |
| `0x40` | w9 = T (may be 0), w10 = spec list | A record table and a list of particle emitters | 61 | 15 | 84 | 8 |
| `0x41` | like `0x3E` | Like `0x3E`. The game plays it as one shared record and one record per target | 1 | 1 | | 1 |
| `0x42` | w9 = owner group word, w10 = T0, w11 = T1, w12 = spec list | `0x3E` with a spec list | 1 | 1 | | 1 |
| `0x49` | w9 onwards = spec list | Only emitters, no record table | 1 | | | |
| 4 | | Placeholder. The lookup returns no script | 5 | 5 | | 7 |

The counts are scripts. The `.esd` column counts loose files, the packs column the nested files of `ef\esp\`, and the `.sme` column both the loose files and the nested files of `esp` sections. The only `0x3F` scripts are `pe310_001` and `pe310_017`, each once in `default.esp` and once as a loose file, with 15 and 16 variants. The only `0x49` script is `ef\esd\ce200\ce200_900.esd`.

`scScriptLookup` in `src/main/sc_get.c` reads these operands. For kinds `0x3C` and `0x3D` it returns T. For `0x3E` and `0x41` it returns the table chosen by the caller (T0 or T1). For `0x40` and `0x42` it also returns the address of the spec list, which the effect then hands to the emitter code. A table offset of 0 makes the lookup fail, except for `0x40`, `0x42` and `0x49`.

After the operands the scripts of kinds `0x3C` to `0x3F` carry the words `0034 FFFF 0004`, those of kinds `0x40` and `0x42` the words `0037 0004 0000` or `0038 0004 0000` (in 13 scripts the last word is 1, once 2), and the effect code never reads them. The two words just before each record table, at T-2 and T-1, belong to the record table.

The diagram shows how the parts of a script hang together. Every arrow is a word offset.

```mermaid
flowchart TD
    H["header<br/>kind 0x3C, w9 = T"] --> RT["record table at T"]
    RT --> SW["T-1: sweep table"]
    RT --> CAM["T+1: camera table"]
    RT --> SP["T+2: special rows"]
    RT --> AL["T+3: alter rows"]
    RT --> FL["T+5: flare rows"]
    RT --> SL["T+6: slot entries"]
    SL --> EV["event list"]
    EV --> LS["line script"]
    LS --> T1["key table<br/>7 tracks"]
    LS --> T2["line table<br/>life, scale, angle, colour,<br/>alpha, part, spin, images, speed"]
    T2 --> IMG["image list"]
    H -.->|"kind 0x40"| SPEC["spec list"]
    SPEC --> EM["emitter table<br/>7 tracks"]
```

## The record table

A record table describes one effect as the game plays it: the slots that start lines of particles, and the extra sequences that run beside them. The table is a row of word offsets with two words before it. This layout was checked on all 4,603 record tables of the current form (4,356 scripts minus 153 scripts in [older layouts](#older-script-layouts), 17 placeholders and the one `0x49` script, plus the second table of `0x3E`, `0x41` and `0x42` scripts and the variants of `0x3F`).

| Word | Meaning |
| --- | --- |
| T-2 | Always 0 in this form (`FFFF` or 4 in the older forms) |
| T-1 | Sweep table, rows of 10 words. `FFFF` (absent) in every table of this form |
| T | Wind table, rows of 11 words after two header words. Present in 3 tables (`pe005` scripts of kind `0x41`) |
| T+1 | Camera table, five pairs of script offset and weight |
| T+2 | Special rows, 2 words each |
| T+3 | Alter rows, 32 words each |
| T+4 | Not read |
| T+5 | Flare rows, 2 words each |
| T+6 | First slot entry |

The extra sequences appear in these combinations, counted over the 4,603 tables.

| Sequences | Tables | Example |
| --- | --- | --- |
| none | 2,876 | `ce304_001` |
| special | 477 | `ce320_001` |
| alter | 424 | `ce304_003` |
| special and alter | 296 | `ce325_002` |
| camera and special | 261 | `pe003_003` |
| camera, special and alter | 180 | `pe001_004` |
| camera and alter | 43 | `pe002_005` |
| camera | 28 | `pe004_006` |
| flare | 12 | `ce012_012` |
| wind and camera | 3 | `pe005_004` |
| camera, special and flare | 2 | `ce070_021` |
| special and flare | 1 | `ee120_087` |

The camera sequence moves and shakes the camera with the effect. Each of its five entries is a word offset to a camera script and a weight. `sdvSelectCamera` draws a number from 0 to 99 and walks the first four entries, adding up their weights, until the sum passes the number. The fifth entry is an override that replaces the draw when the request asks for it. In 511 of the 517 camera tables the weights add up to 100. All 517 have a first entry, 169 a second, 20 a third, none a fourth and 42 the override.

The special, alter and flare rows and the camera scripts are described under [Specials, alters, flares and camera tables](#specials-alters-flares-and-camera-tables).

## Slots and events

From word T+6 on, the record table holds the slot entries. A slot is a group of lines that starts together. Each entry is six words (12 bytes), and the list ends with an entry whose first word is negative. The game reads at most 32 entries. These numbers cover the 12,761 slot entries of the 4,603 record tables.

| Offset | Size | Type | Meaning | On the disc |
| --- | --- | --- | --- | --- |
| 0x00 | 2 | s16 | Start frame of the slot, counted from the start of the effect. Negative ends the list | 0 in 5,951, 1 to 100 in 5,960, above 100 in 850 |
| 0x02 | 2 | u16 | Word offset of the event list, 0 or `FFFF` for none | Present in 10,290 |
| 0x04 | 4 | u32 | Slot flags, passed to the actors of the effect when the slot starts | 0 in 8,652 |
| 0x08 | 1 | s8 | Link | -1 in all 12,761 |
| 0x09 | 1 | u8 | Copied to the slot record | 255 in 12,749, also 10, 40, 60 and 100 (`pe007_007`, `pe057_004`) |
| 0x0A | 1 | u8 | Chance in percent. 100 or more always starts the slot, 0 never, any other value starts it at random | 100 in 12,758, a smaller value in 3 (`pe706_002`) |
| 0x0B | 1 | u8 | Not read | 0 in all |

The end entry is the same in all 4,603 tables: `FFFF FFFF 0000 0000 FFFF 0064`, a start frame of -1 with the chance byte still at 100.

| Slot flag bit | Entries | Meaning (see [sef drawing](../libraries/sef-drawing.md)) |
| --- | --- | --- |
| 0 (0x1) | 2,652 | Sent to the target. Marks the moment of the hit |
| 1 (0x2) | 1,351 | Sent to the target. Used by effects that one owner group plays on several targets |
| 2 (0x4) | 1 | Sent to the target |
| 3 (0x8) | 6 | Sent to the target |
| 4 (0x10) | 6 | Sent to the target |
| 5 (0x20) | 58 | Sent to the source |
| 6 (0x40) | 25 | Sent to the target |
| 7 (0x80) | 5 | Sent to the source |
| 8 (0x100) | 5 | Sent to the source |

A table has between 0 and 32 slots: 28 tables have none, 2,346 one, 581 two, 542 three, 280 four, 251 five and 575 six or more.

### Event lists

An event list is a run of seven-word events. Each event starts one line of particles. The list ends with an event whose start time is `0x1000`, and the end event is the same in all 9,394 lists: `FFFF 1000 1000 FFFF 0000 0001 0000`. Several slots can share one list (896 shared references). The counts cover the 50,145 events of the disc.

| Offset | Size | Type | Name | Meaning | On the disc |
| --- | --- | --- | --- | --- | --- |
| 0x00 | 2 | u16 | line | Word offset of the line script | |
| 0x02 | 2 | s16 | startTime | Frame after the start of the slot at which the line starts. `0x1000` ends the list | |
| 0x04 | 2 | s16 | frame | End frame of the line. 0 makes a line without end | 0 in 3,881 |
| 0x06 | 2 | s16 | link | Event number of the parent line in the same slot, -1 for none | A parent in 7,082 |
| 0x08 | 2 | s16 | tag | Value kept in the slot beside the line | 0 in 46,156, positive in 3,980, -1 in 9 |
| 0x0A | 1 | s8 | count | 0 for a line that makes no points | 1 in 50,018, 0 in 127 |
| 0x0B | 1 | s8 | flags | Added to the line flags | 0 in 40,959, 1 in 9,186 |
| 0x0C | 1 | s8 | linkFlag | Ties the line to the object of the effect | 1 in 13,097 |
| 0x0D | 1 | s8 | kind | Line kind. 12 makes a line whose points are emitted from the points of its parent | 0 in 48,476, 12 in 1,661, 1 in 8 |

| Events in a list | Lists |
| --- | --- |
| 0 | 6 |
| 1 | 1,575 |
| 2 | 1,755 |
| 3 | 874 |
| 4 | 1,069 |
| 5 | 610 |
| 6 | 700 |
| 7 | 463 |
| 8 or more | 2,342 |

The event number doubles as the place of the line in the slot, which is why `link` can name a parent by its event number. A slot holds at most 32 lines, and a line of kind 12 hangs under a parent line whose points emit its particles.

The diagram follows a slot entry to the data of one line.

```mermaid
flowchart LR
    S["slot entry<br/>start, events, flags,<br/>chance"] --> E["event list<br/>7 words per event"]
    E --> L["line script<br/>8 words"]
    L --> K["key table<br/>7 track offsets"]
    L --> T["line table<br/>13 words"]
    K --> V["vector tracks 0 to 4"]
    K --> C["scalar tracks 5 and 6"]
    T --> TR["scale, angle, colour, alpha,<br/>part, spin, speed tracks"]
    T --> I["image list"]
```

## Line scripts

A line script describes one line of particles. It is eight words, and two line scripts can share their tables. These layouts were checked on all 43,575 line scripts reached from the events of the disc (6,570 events share a line script with another event).

| Offset | Size | Type | Name | Meaning | On the disc |
| --- | --- | --- | --- | --- | --- |
| 0x00 | 2 | u16 | keyTable | Word offset of the key table | |
| 0x02 | 2 | u16 | lineTable | Word offset of the line table | |
| 0x04 | 4 | f32 | gravity | Pull on the points, used when the scene allows gravity | Not 0 in 9,777 |
| 0x08 | 4 | f32 | height | Height of the floor for collisions | Not 0 in 671 |
| 0x0C | 2 | s16 | collision | Bounce of the points, used when the scene allows collisions | Not 0 in 3,050 |
| 0x0E | 2 | s16 | noAttach | 1 keeps the line from following the object (line flag 0x100) | 1 in 1,756 |

### The key table

The key table holds seven word offsets, one per track. The vector tracks have 16-byte keys and the scalar tracks 8-byte keys (see [Key tracks](#key-tracks)). Each track is preceded by a header record, and the word at -2 halfwords from the first key is the tag of the track. 32,689 key tables were walked.

| Word | Track | Keys | Header and tag | Tracks |
| --- | --- | --- | --- | --- |
| 0 | Position of the emitter | Vector | The header record holds the spread in x, y and z (a random noise vector is multiplied by it) and the position kind in its time field. A tag that selects a pair of position kinds sets line flag 0x8000 | 20,548 |
| 1 | First emission volume vector | Vector | | 12,717 |
| 2 | Second position (velocity) | Vector | A tag that selects a pair of position kinds sets line flag 0x10000 | 17,691 |
| 3 | Second emission volume vector | Vector | | 11,106 |
| 4 | Direction | Vector | The tag is the direction mode of the points | 8,828 |
| 5 | Points per emission | Scalar | | 12,156 |
| 6 | Emission interval | Scalar | | 11,631 |

### The line table

The line table is thirteen words, and in all 37,899 tables of the disc a zero word follows it. Words 0 and 2 are numbers, the others are word offsets. 5,676 references point to a table that another line uses too.

| Word | Name | Meaning | On the disc |
| --- | --- | --- | --- |
| 0 | pointLife | Life of each point in frames. `0x2000` means no end and also marks the effect record to be kept | `0x2000` in 1,743 |
| 1 | | Not read | 0 in all |
| 2 | speedVariation | Random variation of the speed | |
| 3 | | Not read | 0 in 37,459, the high half of a float from 10.0 to 50.0 in 440 |
| 4 | scale | Vector track of the point scale | 28,962 tracks |
| 5 | angle | Vector track of the point angle. Two header records, the first one is the angle origin | 21,711 tracks |
| 6 | colour | Vector track of the colour | 25,262 tracks |
| 7 | alpha | Scalar track of the alpha | 26,850 tracks |
| 8 | part | Vector track of the part sample | 4,493 tracks |
| 9 | spin | Scalar track of the spin | 254 tracks |
| 10 | images | Image list | 23,026 lists |
| 11 | speed | Scalar track of the speed. The header float before it is the time scale of the line | 12,374 tracks |
| 12 | pointEvents | Point events, rows of 32 words, see [Point events](#point-events) | 633 tables |

In 440 tables word 3 holds a value such as `0x4120` or `0x4248`, the upper half of a float between 10.0 and 50.0, which the game never reads.

## Key tracks

A track is a run of keys that ends with a key whose time is `0x1000`. Times are in frames, so a track can describe up to 4,095 frames. A key can name another key of the same track as its successor, which makes the track loop.

The **vector key** is 16 bytes. The layout was checked on all 151,318 vector tracks reached from the scripts.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| 0x00 | 12 | f32[3] | x, y, z | Value of the key |
| 0x0C | 2 | s16 | time | Frame of the key, `0x1000` for the end key |
| 0x0E | 1 | s8 | next | Key to jump to after this one, -1 to go on |
| 0x0F | 1 | u8 | curve | Low nibble: segment shape, 0 straight or 1 Hermite. High nibble: ease mode |

The **scalar key** is 8 bytes, checked on all 63,265 scalar tracks.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| 0x00 | 2 | s16 | time | Frame of the key, `0x1000` for the end key |
| 0x02 | 2 | s16 | next | Key to jump to after this one, -1 to go on |
| 0x04 | 4 | f32 | value | Value of the key |

Most tracks are constant. A track with a single key before the end key holds one value for the whole life of the line, and the line code records such tracks as constants. The table counts keys before the end key.

| Track | 1 key | 2 keys | 3 keys | 4 keys | 5 keys | 6 or more | Loops |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Position (key table 0) | 19,835 | 535 | 58 | 43 | 21 | 56 | 60 |
| Emission volume 1 (key table 1) | 11,985 | 524 | 156 | 32 | 4 | 16 | 87 |
| Second position (key table 2) | 17,223 | 365 | 7 | 4 | 14 | 66 | 36 |
| Emission volume 2 (key table 3) | 10,932 | 135 | 33 | 2 | 4 | 0 | 15 |
| Direction (key table 4) | 8,042 | 263 | 305 | 97 | 17 | 104 | 22 |
| Points per emission (key table 5) | 11,770 | 198 | 71 | 35 | 26 | 56 | 37 |
| Interval (key table 6) | 11,284 | 126 | 100 | 41 | 29 | 51 | 28 |
| Scale | 10,832 | 8,106 | 7,879 | 1,510 | 294 | 341 | 284 |
| Angle | 14,110 | 6,609 | 481 | 216 | 51 | 244 | 574 |
| Colour | 8,065 | 4,877 | 9,196 | 2,435 | 405 | 284 | 314 |
| Alpha | 4,721 | 2,649 | 8,693 | 8,640 | 1,487 | 660 | 586 |
| Part | 2,522 | 1,273 | 345 | 112 | 47 | 194 | 71 |
| Speed | 8,117 | 3,150 | 829 | 201 | 47 | 30 | 10 |
| Spin | 244 | 4 | 6 | 0 | 0 | 0 | 0 |

The curve byte is 0 in most keys. In the scale track it is 1 (Hermite) in 1,330 keys and `0x31` (Hermite with ease mode 3) in 1,064. In the angle track 3,916 keys use 1. The colour keys carry `0xFF` in the curve byte in 59,348 of 59,662 keys, so colour tracks use only the time and successor fields and straight segments.

Scalar tracks have an eight-byte header record before the first key. In the speed track the float of this record is the time scale of the line. In the alpha track the record starts with a float, 128.0 in 22,061 of 26,850 tracks and 0.0 in 3,991, followed by a halfword of 0, 1 or 2 and a zero halfword. The code that samples the alpha does not read this record.

## Image lists

The image list of a line names the images its points show over their life. It is a run of seven-word records after a header of 20 bytes, and it ends with a record whose time is `0x1000`. The end record begins with `1000 00FE` in all 23,026 lists of the disc.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| -0x14 | 1 | u8 | Image mode. 0 in 23,016 lists, 1 in 10 |
| -0x13 | 3 | | 0 in all |
| -0x10 | 16 | f32[4] | Drift vector, added to the points every frame. Not zero in 917 lists |

| Offset | Size | Type | Name | Meaning | On the disc |
| --- | --- | --- | --- | --- | --- |
| 0x00 | 2 | s16 | time | Frame of the record. `0x1000` ends the list | |
| 0x02 | 1 | s8 | link | Record to continue with | -1 in 27,221, 0 in 264 |
| 0x03 | 1 | u8 | flags | Drawing flags of the image | 0 in 15,801 first records |
| 0x04 | 2 | u16 | image | Image reference: id in the low byte, bit 0x100 for the package | |
| 0x06 | 2 | u16 | palette | Colour table reference, same form | |
| 0x08 | 2 | u16 | image2 | Second image drawn with the first, 0 for none | Present in 1,702 records |
| 0x0A | 2 | u16 | palette2 | Colour table of the second image | |
| 0x0C | 2 | s16 | | Not named by the code | -1 in 27,332, 0 in 107, a small positive number in 50 |

22,107 lists have a single record, so the points show one image for their whole life. 537 lists have between 4 and 30 records and animate the image. Only the first 30 records become drawing packets, and only the first 8 can carry a second image. A record with flag 0x10 and an image or colour table of 0 gives an empty packet. In the first record of each list the flags byte takes values such as 0x10 (1,101 lists), 0x20 (1,563), 0x40 (1,105), 0x80 (1,076) and 0x02 (925).

### Point events

Word 12 of the line table points to a list of point events. A point event has the same 32-halfword layout as an alter row (see the next section), and the game starts one alter for every point of the line that reaches the frame in its first word. This is how a particle leaves a trail of its own. 496 different lists are used by 633 line tables. They hold 1 row (167 lists), 2 rows (193), 4 rows (58) or other counts, and 66 lists are empty. In 18 rows word 30 names a special key table.

## Specials, alters, flares and camera tables

The record table points to four kinds of timed sequences besides the slots. All of them are lists of rows whose first halfword is a frame, and `0x1000` ends every one of them. A frame with bit `0x4000` set waits for the hit signal of the attack, and the frame is then the low 14 bits. The code that plays them is described on [sdv](../libraries/sdv.md).

| Sequence | Record table word | Row size | Sequences on the disc | Rows per sequence |
| --- | --- | --- | --- | --- |
| Special | T+2 | 2 halfwords: frame and offset of a special key table | 1,217 | 1 in 857, 2 in 187, 3 in 72, more in 101 |
| Alter | T+3 | 32 halfwords | 943 | 1 in 320, 2 in 252, 3 to 5 in 214, 6 or more in 154, 0 in 3 |
| Flare | T+5 | 2 halfwords: frame and offset of a key run | 15 | 38 runs in all |
| Wind | T | 11 halfwords after a two-halfword header | 3 | |
| Camera | T+1 | five pairs of camera script offset and weight | 517 | |

### Special key tables

A special is a screen-space effect placed at a point of the scene. A special key table starts with six halfwords of header followed by 16-halfword keys. 1,814 tables were walked.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0x00 | 2 | u16 | Low byte: the opcode of the special. High byte: whether the part transform is used |
| 0x02 | 2 | s16 | Position kind. 8 means screen coordinates |
| 0x04 | 2 | s16 | Transform of the offset. `0x16` means no offset |
| 0x06 | 6 | s16[3] | Offset vector |
| 0x0C | 32 each | u16 + s16[15] | Keys: a frame and fifteen components. `0x1000` ends the table, `0x2000` marks a constant key |

| Opcode | Tables | Opcode | Tables | Opcode | Tables |
| --- | --- | --- | --- | --- | --- |
| 14 | 696 | 9 | 48 | 6 | 22 |
| 4 | 320 | 17 | 30 | 1 | 18 |
| 12 | 170 | 38 | 30 | 24 | 18 |
| 25 | 125 | 27 | 29 | 11 | 9 |
| 13 | 83 | 7 | 23 | 18 | 9 |
| 26 | 73 | 29 | 23 | 20 | 8 |
| 19 | 61 | 23 | 7 | 37 | 4 |

Opcodes 0, 15, 16 and 21 appear in two tables each. Most tables have 2 keys (754) or 3 keys (604), and 55 keys of the disc are constant keys with the frame `0x2000`.

`pe003_003.esd` in `ef\esp\pe003.esp` has one special row, `0018 0D2C`, then the end row `1000 FFFF`. At frame 24 it starts the table at word `0xD2C`, whose header is `000E 0100 0016 0000 0000 0000`: opcode 14, position kind `0x100`, no offset.

### Alter rows

An alter is a trail or ribbon that follows one or two points. Its row, checked on the 943 alter sequences of the disc, is 32 halfwords: frame, life (`0x2000` for no end), draw and follow mode, blend, colour and alpha, the two points to follow, the number of samples, the shrink rate, the frames per image, the texture length, two pairs of image and colour table, ring spacing and ribbon height as floats, spread and spin in degrees, and in halfword 30 the offset of a special key table. 103 alter rows name a special.

### Flare runs

A flare row points to a run of 0x30-byte keys with five halfwords of header in front: the offset of the parts table, the matrix kind and three flag words. The time of a key is at +0x20, and a time of `0x1000` or more ends the run. The parts table has 8-halfword parts, with the kind in halfword 2 and at most 16 parts. The disc has 38 flare runs in 15 record tables, among them `ce012_012`, `ce070_021` and `ee120_087`. 36 of the runs use a single part.

### Camera scripts

A camera script is four word offsets, one per track, and `FFFF` for a missing track. Track 0 moves the eye and track 1 the look-at point, both with rows of 8 halfwords. Track 2 holds two angles in rows of 4 halfwords, and track 3 holds up to three shake waves in rows of 16 halfwords. 585 camera scripts were walked. Tracks 0 to 2 are missing in 147 of them and track 3 in 266.

In `pe003_003.esd` the first record table has the camera table `0C38 0064 FFFF 0000 FFFF 0000 FFFF 0000 FFFF 0000`: one camera script at `0xC38` with a weight of 100. The script is `0C3C 0C65 0C8E FFFF`. Its eye track starts `0000 0000 0000 0000 FFEE 004D 0083 0100` (frame 0) and continues with rows at frames 20, 21, 37 and 65 before the end row.

## Spec lists and emitters

Scripts of kinds `0x40`, `0x42` and `0x49` carry a spec list, a list of particle emitters that run beside the lines of the record table. The spec list layout was checked on all 168 lists of the disc and their 891 entries. The word before the first entry is a header word, 0 in 140 lists and 1 in 27. When it is set and the group is linked to an object, the emitters are sorted only in draw mode 0.

| Offset | Size | Type | Meaning | On the disc |
| --- | --- | --- | --- | --- |
| 0x00 | 2 | s16 | First frame. `0x1000` or more ends the list | |
| 0x02 | 2 | s16 | Last frame, `0x2000` for no end | `0x2000` in 438 |
| 0x04 | 2 | s16 | Period of the emitter | |
| 0x06 | 2 | u16 | Word offset of the emitter table | |
| 0x08 | 1 | u8 | Emitter kind | 0 in 756, 2 in 87, 1 in 13 |
| 0x09 | 1 | u8 | Not read | 0 in 881 |

The end entry is `1000 0000 FFFF FFFF 0000` in 167 lists. At most 32 entries are read, and three lists use all 32, among them `ce100_012` of `cfdef.esp`. 14 kind `0x40` scripts carry no record table, such as `ce100_008` of `cfdef.esp`, and are pure emitters.

### The emitter table

An emitter table is seven word offsets. 764 emitter tables were walked.

| Word | Content | Key size | Header |
| --- | --- | --- | --- |
| 0 | Emission curve: where particles appear over time | 16 bytes, time in halfword 6 | Before the first key: the count per emission (word -1), the matrix source (word -2) and a float (words -4 and -3) |
| 1 | First shape: x, y, z floats and a shape kind at +12 | 16 bytes | |
| 2 | Second shape, same form | 16 bytes | Missing in 266 tables |
| 3 | Rotation track | 8 bytes: float value, time, next | Float before the first key: random rotation in degrees |
| 4 | Texture: image and colour table references in words 2 and 3 | | Floats at words -4 and -3 and a byte at -1 |
| 5 | Vector track | 32 bytes: four floats, the time at byte 16 | |
| 6 | Scale track | 8 bytes | Two floats before the first key |

The matrix source of the emission curve says which matrix places the emitter: 0 in 403 tables, 6 in 146, `0x144` (324) in 122, 5 in 27, and `0x104` to `0x111` in the emitters of `ee009_006`. The shape kinds at +12 of the two shapes are small numbers: 0, 1, 2, 8, 16, 19 and 20 in the first shape, 0, 1, 3, 16, 19, 20 and 23 to 27 in the second. The texture references carry bit 0x100 (package) in 86 tables and bit 0x200 in 102.

`ef\esd\ce000\ce007_020.esd` is a kind `0x40` script with both a record table (word 9 = `0x10`) and a spec list (word 10 = `0x23`). Its words 11 to 13 are the trailer `0037 0004 0000`.

| Word | Words | Meaning |
| --- | --- | --- |
| `0x22` | `0000` | Header word 0 |
| `0x23` | `0000 0005 0001 063A 0000` | Frames 0 to 5, period 1, emitter table at `0x63A`, kind 0 |
| `0x28` | `0000 0005 0001 0641 0000` | Same frames, emitter table at `0x641` |
| `0x2D` | `0000 0005 0001 0648 0000` | Same frames, emitter table at `0x648` |
| `0x32` | `1000 0000 FFFF FFFF 0000` | End entry |
| `0x63A` | `0658 06B0 06B8 06C2 06D4 06F0 07C4` | First emitter table |
| `0x641` | `0678 06B0 06B8 06C2 06D4 0738 07C4` | Second emitter table |
| `0x648` | `0698 06B0 06B8 06C2 06D4 0780 07C4` | Third emitter table |

The three emitters share their shapes, rotation, texture and scale tracks and differ only in the emission curve and the vector track. The record table of the same script has one slot at frame 0 whose event list sits right after the spec list, at word `0x37`.

The diagram shows the path from a kind `0x40` script to the data of one emitter.

```mermaid
flowchart LR
    H["kind 0x40<br/>w9 record table<br/>w10 spec list"] --> SL["spec list<br/>5 words per entry"]
    SL --> E1["emitter table<br/>7 offsets"]
    E1 --> C["emission curve<br/>count, matrix source"]
    E1 --> S1["shape 1"]
    E1 --> S2["shape 2"]
    E1 --> R["rotation track"]
    E1 --> T["texture<br/>image and colour table"]
    E1 --> V["vector track"]
    E1 --> SC["scale track"]
```

## A complete example

`ef\esd\ce300\ce304_001.esd` is 5,248 bytes: a kind 1 header, one kind 5 chunk with a 5,056-byte script, and the end chunk. The same script is the first nested file of `ef\esp\ce304.esp`, byte for byte, and the pack holds the seven images, seven colour tables and four models (ids 1 to 22) that the script names. The script starts like this.

| Word | Words | Meaning |
| --- | --- | --- |
| `0x00` | `0003 0006 FFFF 0008 FFFF 0001 FFFF 0000` | Prologue |
| `0x08` | `003C 0010` | Kind `0x3C`, record table at word `0x10` |
| `0x0A` | `0034 FFFF 0004 0000` | Trailer of the operands |
| `0x0E` | `0000 FFFF` | T-2 = 0, no sweep table |
| `0x10` | `FFFF FFFF FFFF FFFF FFFF FFFF` | No wind, camera, special, alter or flare sequence |
| `0x16` | `0001 0022 0000 0000 FFFF 0064` | Slot 0: starts at frame 1, events at `0x22`, no flags, chance 100 |
| `0x1C` | `FFFF FFFF 0000 0000 FFFF 0064` | End of the slots |
| `0x22` | `0076 0006 0008 FFFF 0000 0101 0000` | Event 0: line script `0x76`, frames 6 to 8, count 1, flags 1 |
| `0x29` | `007E 0007 0008 FFFF 0000 0101 0000` | Event 1: line script `0x7E`, frames 7 to 8 |
| `0x30` | `0086 000A 000B FFFF 0000 0001 0000` | Event 2: line script `0x86`, frames 10 to 11. Events 3 to 10 follow with line scripts `0x8E` to `0xC6` |
| `0x6F` | `FFFF 1000 1000 FFFF 0000 0001 0000` | End of the events |
| `0x76` | `00CE 00F2 0000 0000 0000 0000 0000 0001` | Line script of event 0: key table `0xCE`, line table `0xF2`, no gravity, no floor, no bounce, not attached |
| `0xCE` | `0198 0228 01B0 0240 0270 0790 07B8` | Key table: the seven tracks |
| `0xF2` | `0012 0000 0014 0000 02A0 0480 0548 07E0 0708 08CC 08DE 07C2 FFFF` | Line table: life 18 frames, speed variation 20, scale, angle, colour, alpha, part, spin, images, speed, no point events |

The position track at `0x198` has its header record at `0x190`, `0000 0000 0000 0000 0000 0000 0100 0000`: no spread and the position kind `0x100`. Its single key, `0000 0000 0000 3F80 0000 0000 0000 00FF`, places the emitter at (0, 1.0, 0) from frame 0, and the key at `0x1A0` is the end key with time `0x1000`.

The alpha track at `0x7E0` is a scalar track with four keys:

| Word | Words | time | next | value |
| --- | --- | --- | --- | --- |
| `0x7E0` | `0000 FFFF 0000 0000` | 0 | -1 | 0.0 |
| `0x7E4` | `0006 FFFF 0000 4180` | 6 | -1 | 16.0 |
| `0x7E8` | `0012 FFFF 0000 0000` | 18 | -1 | 0.0 |
| `0x7EC` | `1000 FFFF 0000 4300` | end | -1 | 128.0 |

So each point fades in to an alpha of 16 at frame 6 and out again at frame 18, the end of its life. The image list at `0x8DE` has a zero header and one record, `0012 60FF 2211 2215 0000 0000 FFFF`: time 18, no link, flags `0x60`, image `0x2211` and palette `0x2215`. As shown under [Images and colour tables](#images-and-colour-tables), these are the model chunks `wa_01.pxy` and `wa_01.txy` of the pack, so the points of this line are drawn with the model `wa_01`. The record `1000 00FE` ends the list.

The sequence diagram shows the order in which the game meets these parts while the effect plays.

```mermaid
sequenceDiagram
    participant R as record table
    participant S as slot 0
    participant E as events
    participant L as lines
    R->>S: frame 1: slot starts (chance 100)
    S->>E: read event list at 0x22
    E->>L: frame 6: line 0 (script 0x76)
    E->>L: frame 7: line 1 (script 0x7E)
    E->>L: frame 10: lines 2 to 10
    L->>L: points live 18 frames,<br/>alpha 0 to 16 to 0
    L-->>R: no line alive and no event left: slot released
```

## Older script layouts

153 scripts of the disc (164 record tables) use older forms of the record table that the current reader does not expect. They are easy to spot. The word at T-2 is `FFFF` (163 tables) or 4 (one table, `pe057_002`) instead of 0, the record table starts at most two words after the trailer `0034 FFFF 0004`, and an event list ends with the time `0x400` instead of `0x1000`. Three forms were found by trying every combination of slot start, slot size, event size and end value on each table.

| Form | Sequence words | Slots | Slot size | Event size | End time | Example |
| --- | --- | --- | --- | --- | --- | --- |
| Current | T-1 to T+5 | from T+6 | 6 words | 7 words | `0x1000` | `ce304_001` |
| A | T to T+4 | from T+5 | 8 words | 9 words | `0x400` | `ef\esp\ce301.esp`: `ce301_001` |
| B | T to T+4 | from T+5 | 5 words | 8 words | `0x400` | `ef\esd\ce000\ce000_003.esd` |
| C | T to T+3 | from T+4 | 4 words | 8 words | `0x400` | `ef\esd\ce000\ce000_004.esd` |

In form A the slot of `ce301_001` is `0000 002C 0000 0000 0000 0000 FFFF 0064` (start 0, events at `0x2C`, two flag words, link, chance 100), and its first event is `0086 0005 000A FFFF 0001 0000 0000 0000 0000`. In form B the single slot of `ce000_003` is `000F 001C 0000 0000 FFFF` and its events `0044 0000 000A FFFF 0001 0000 0000 0000` end with `FFFF 0400 0400 FFFF`.

| Where | Scripts in older forms |
| --- | --- |
| Nested files of `ef\esp\` packs, among them `ce301`, `ce302`, `ce303`, `ce305`, `ce306`, `ce380`, `ce402`, `pe533` and `pe542` | 52 |
| Loose files: `ef\esd\ce000\` 40, `ce100\` 2 (`ce102_997`, `ce102_998`), `ce200\` 10, `ce300\` 17, `ce400\` 2, `ce800\` 7, `ee100\` 16, `pe000\` 1 (`pe057_002`), `pe500\` 1 | 96 |
| `.sme` sections: `ce322` of `pac\cf\C3_kosmos.sme`, `ce332` of `pac\cf\C3_reuben.sme` and one battle pack | 5 |

The current reader would take the first slot of such a table from the wrong word and stop at the first entry that looks negative, so these effects would play nothing or the wrong lines. Whether the game ever asks for them is open. The class rules above decide where a request would find them. The 134 names sit in 153 places: 95 loose files under keys of class 0, which the game reads whenever such a key is asked for, 35 nested files of `ef\esp\` packs and 5 `.sme` sections under keys of class 2, which play when their pack is in memory, and 17 nested files under keys of class 0, which a request reaches only while their pack is loaded as a list. The loose `ef\esd\pe500\pe545_004.esd` has a key of class 2, so the game never reads that file, only its copy in `pac\bat\mac004.sme`. Only four of the 134 names have a current-form twin: `ce322_001` and `ce322_002` of `C3_kosmos.sme` are in the current form in `C3kosmos00.sme`, `C3kosmos01.sme`, `ef\esp\ce322.esp` and `ef\esd\ce300\`, and `ce332_001` and `ce332_002` of `C3_reuben.sme` in `M3reuben00.sme`, `ef\esp\ce332.esp` and `ef\esd\ce300\`.

## The epf section of .chr and .wpn containers

Character, enemy, E.S. and weapon containers carry an `epf` section, a table of points on the skeleton where effects and weapons attach. The section is a 16-byte header followed by 32-byte entries. All 349 non-empty sections were parsed (234 of the 919 `.chr` files and 115 of the 134 `.wpn` files). In each of them the size is exactly `16 + 32 × count`.

| Offset | Size | Type | Name | Meaning | On the disc |
| --- | --- | --- | --- | --- | --- |
| 0x00 | 4 | char[4] | magic | `EPF` and a space | All 349 |
| 0x04 | 4 | f32 | version | 1.1 | All 349 |
| 0x08 | 4 | u32 | count | Number of entries | 2 to 42 |
| 0x0C | 4 | u32 | header | Size of the header, 16 | All 349 |

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| 0x00 | 4 | u32 | id | Number of the point. Scripts and code ask for a point by this number |
| 0x04 | 4 | s32 | matrix | Index of the bone matrix the point hangs on, -1 for none |
| 0x08 | 12 | f32[3] | offset | Position of the point in the space of the bone |
| 0x14 | 12 | f32[3] | rotation | Rotation of the point in radians, x, y and z |

`tiMRPackageGetNodeMatrix` and `tiMRPackageGetNodePoint` in `src/main/TiGlobalColl.c` read the table. They test the version: below 1.1 the entries would be 28 bytes without the id and indexed by position, from 1.1 on they are 32 bytes and searched by id. Every section on the disc has version 1.1, so only the keyed form occurs. The ids are mostly small: 0 to 11 are the common points (348 sections have point 1), and higher ids such as 31 to 41 belong to particular models. The matrix index ranges from -1 to 115. In 5,874 of 6,070 entries the offset is not zero, and 3,327 entries have a rotation.

`mdl\chr\pc\C3shion00.chr` has its `epf` section at payload offset `0x638C0`, 592 bytes with 18 entries. The first entries are:

| id | matrix | offset | rotation |
| --- | --- | --- | --- |
| 0 | 0 | (0, 1.669, 0) | (0, 0, 0) |
| 1 | 0 | (0, 1.300, 0) | (0, 0, 0) |
| 2 | 29 | (0.039, -0.302, 0) | (π, -π/2, 0) |
| 3 | 2 | (0.022, 0, 0) | (π/2, -π/2, 0) |
| 4 | 23 | (0.214, 0.004, 0.001) | (-1.571, -0.820, -3.118) |

The weapon `mdl\wpn\kosmos_lc01.wpn` has the smallest section, 80 bytes with two points on bone 2 at heights -0.779 and -0.291.

The point table reaches the code as the resource `XAct_Rsrc_EntryTableC` of an actor. `XenoActorMulMatrix` and `XenoActorMulVector` in `src/main/xenoActor.c` use it to place things on a model, and the effect code places lines on it through `sefActorMulLocalMatrix` and `sefReadProbePoint` in `src/main/seft.c`.

The diagram shows how a request for a point is answered.

```mermaid
flowchart TD
    Q["point id requested"] --> V{"version below 1.1?"}
    V -->|"yes, never on the disc"| I["entry = id × 28 bytes"]
    V -->|"no"| K["search the 32-byte entries<br/>for the id"]
    K --> M["bone matrix of the entry"]
    I --> M
    M --> P["offset and rotation<br/>applied in bone space"]
    P --> W["world matrix of the point"]
```

## How the game loads effects

The effect files reach memory along four paths. All of them end in `svRegisterResourceFile` and `svAnalyzeChunk` (see [sv](../libraries/sv.md)), which turn a chunk chain into one of the 44 lists of 140 entries.

| Path | Files | Lists | Code |
| --- | --- | --- | --- |
| Scene package | `ef\esp\us\default.esp` (battle), `ef\esp\us\cfdef.esp` (field) | List 0 | `sefSetSceneMode`, names from the archive table row `0x04000000` in `src/main/xc_decode.c` |
| Loose effect of class 0 | `ef\esd\...\*.esd` | Lists 2 and 3, one per file, used in turn | `srsStartEffectLoad` reads the file into one of two battle buffers |
| Effect by key, map file | `.esd`, `.esp` and `ef\map\` files | First free list of 4 to 43, or one list per nested file for a map | `sceneListQueueEffectRead` and `sceneListQueueEffectParamRead` in `src/main/sceneResourceList.c`, then `srsStartResourceLoad` |
| Effects in another file | `esp` sections of `.sme` packs, effect blocks of cutscenes | First free list of 4 to 43 | `actorModelSectionELoad` in `src/main/actorChild.c`, `xenoActorEventLoadEffectFile`, `xenoActorEventLoadEffectCd` and `xenoActorEventRegisterEffect` in `src/main/XenoActorEvent_Effect.c` |

`srsStartResourceLoad` needs no file name from the caller: it reads the name at +0x14 of the kind 1 header, turns it into a key with `srsParseEffectFileName` and stores that key as the name of the list. This is why every file and `esp` section starts with a kind 1 header that carries its own file name. The cutscene player builds a name of the form `esd/<prefix><group>_<part>.esd` and registers the effect under the key `(group << 12) \| part \| 0x20000000`.

When an effect starts, `scScriptLookup` finds the list that holds a script whose name begins with the stem of the key (lists 2 to 43, or list 0 for class 1 keys), reads the script header and returns the record table. The images and colour tables are uploaded from the same list, so a script can only use the images of its own file, of its pack, or of the scene package.

The sequence diagram follows one request from the key to the record table.

```mermaid
sequenceDiagram
    participant G as game code
    participant S as srs
    participant V as sv lists
    participant E as sef
    G->>S: effect key
    S->>S: srsClassifyEffectKey
    alt class 0
        S->>V: read ef\esd file into list 2 or 3
    else class 3
        S->>V: read ef\map file, one list per nested file
    else class 1 or 2
        S->>V: package (list 0) or pack already loaded
    end
    G->>E: start effect
    E->>V: find script by name stem
    V-->>E: script and image list
    E->>E: record table, slots, lines
```

## Statistics

| Item | Count |
| --- | --- |
| Effect scripts | 4,356, of them 153 in older forms |
| Record tables in the current form | 4,603 |
| Slot entries | 12,761 |
| Event lists and events | 9,394 lists, 50,145 events |
| Line scripts | 43,575 |
| Key tables and line tables | 32,689 and 37,899 |
| Vector tracks (key tables and line tables) | 151,318 |
| Scalar tracks | 63,265 |
| Image lists and records | 23,026 lists, 27,489 records |
| Special key tables | 1,814 |
| Alter sequences | 943 |
| Point event lists | 496 |
| Camera tables and scripts | 517 and 585 |
| Flare runs | 38 |
| Spec lists and entries | 168 and 891 |
| Emitter tables | 764 |
| Images, colour tables, models | 15,298, 15,287, 5,712 geometry and 5,556 texture chunks |
| epf sections and points | 349 and 6,070 |

The largest loose file is `ef\esd\ee100\ee109_018.esd` (859,328 bytes), the largest pack is `ef\esp\pe728.esp` (358,848 bytes) and the largest map file is `ef\map\ef2240.esp` (1,267,776 bytes).

## Unused data, copies and limits

**Copies.** Of the scripts that sit in a pack, a map file or a `.sme` section and also exist as a loose file of the same name, 2,171 are identical and 70 differ. 34 nested scripts have no loose file. The 25 files of `ef\esd\us\` all have a twin of the same name in `ef\esd\ce000\`, and 23 of the pairs differ (`ce006_999` and `ce008_999` are the same). Of the 162 `.sme` sections that hold a named pack, 154 are copies of the `ef\esp\` file.

**Never read.** The eight prologue words of every script, the trailer after the operands, word T+4 of every record table, words 1, 3 and 13 of the line table, the last byte of a slot entry and of a spec entry, and the class field of every chunk are not read by the effect code. The thirteen nested files with their own images in `ce301.esp`, `ce302.esp`, `ce306.esp`, `ce380.esp`, `pe004.esp`, `pe009.esp`, `C3canan00.sme` and `C3ziggy00.sme` carry images that are never loaded. The two empty `.esd` files, the 438 empty map files and the packs `ce300.esp` and `pe588.esp` hold no data at all.

**Odd scripts.** `ef\esd\ce100\ce100_013.esd` is a kind `0x40` script whose spec list does not parse, and it belongs to class 1, so the game takes `ce100` scripts from the package and never reads the loose file. `ef\esd\ce200\ce200_900.esd`, the only kind `0x49` script, holds rows of six words (`0001 00FF 0116 0129 0000 0000` and so on, numbered 1 to 13) where the reader expects a spec list. In nine scripts (`ce368_006`, `ce368_008`, `ce368_009`, `ce372_009`, `ce372_014`, `ce374_008`, `ee101_006`, `ee108_005` and their copies) word 12 of a line table points to data that is not a list of point events. In `ce368_009` it is an image list.

**Limits.** These limits come from the reader and hold for every file of the disc.

| Limit | Value | Largest on the disc |
| --- | --- | --- |
| Entries of one list (images, tables, models, scripts) | 140 | |
| Lists | 44: list 0 for the package, 2 and 3 for loose files, 4 to 43 for the rest | |
| Package buffer | 196,608 bytes each | 190,272 (`cfdef.esp`) |
| Slots of a record table | 32 | |
| Events of a slot (lines of a slot) | 32 | |
| Points of a line | 256 | |
| Drawing packets of an image list | 30, the first 8 with a second image | 30 records |
| Spec entries | 32 | 32 (3 lists) |
| Flare parts | 16 | |
| Key time | below `0x1000` (4,095 frames) | |
| epf points | not limited by the format | 42 (`top019.chr`) |
