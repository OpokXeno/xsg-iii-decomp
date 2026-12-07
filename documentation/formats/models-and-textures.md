# Models and textures

Every 3D object of Xenosaga Episode III is drawn from a **pxy model** and a **txy texture set**. The party members, the E.S., the enemies, the field objects, the weapons, the rooms and streets of the maps and the small models of the menus and minigames all use the same two formats. A model holds data that is ready for the vector unit VU1. Its vertices are stored as VIF commands that the renderer sends to VU1 without changing them, and its materials are stored as lists of Graphics Synthesizer (GS) register values inside the same command stream. A texture set holds image uploads that are ready for the GS: bands of 32-bit pixels that land at fixed places of video memory, where the texture registers of the model read them as 8-bit, 4-bit or 32-bit textures with their palettes.

The two halves are tied together by video memory addresses. A material of the model says "read 8-bit texels at block 0x3820 with the palette at block 0x3894", and the texture set beside it is built so that its uploads put exactly those texels and that palette there. The library that draws both is the model library, described in [pxy](../libraries/pxy.md). The layout of video memory and the texture area are described in [Rendering](../architecture/rendering.md).

Most models of Episode III do not sit in files of their own. A character is a **.chr** file, an Xc container whose sections are the model, its texture set, its joint hierarchy and its node points. A weapon is a **.wpn** file with the same sections plus a motion table. The 24 small pick-up models of the field share one pack, `mdl\pac\items.chp`. Only 82 models are loose `.pxy` files with a `.txy` file beside them. The maps carry their model and texture set as the first two sections of a `.map` file.

Two picture formats share this page. A **.xtx** file is a list of plain 32-bit image uploads for 2D screens: the face portraits shown beside the dialogue, the menu windows and font sheets and a few picture sheets. A **.tm2** file is a standard TIM2 picture, used only for the logos of the episode summaries and one background picture.

[← Back to the overview](../README.md) · [Files and resources](../architecture/files-and-resources.md)

## Contents

- [Files at a glance](#files-at-a-glance)
- [How the files were checked](#how-the-files-were-checked)
- [Model containers](#model-containers)
  - [The section table](#the-section-table)
  - [Sections by directory](#sections-by-directory)
  - [Who loads a container](#who-loads-a-container)
  - [The item pack items.chp](#the-item-pack-itemschp)
  - [Menu and map containers](#menu-and-map-containers)
- [PXY models](#pxy-models)
  - [Who loads a model](#who-loads-a-model)
  - [File layout](#file-layout)
  - [The header](#the-header)
  - [Model flags](#model-flags)
  - [Part ranges](#part-ranges)
  - [The material table](#the-material-table)
  - [Geometry records](#geometry-records)
  - [Matrices and joints](#matrices-and-joints)
  - [Mesh entries](#mesh-entries)
  - [Parts](#parts)
  - [The VIF stream of a mesh](#the-vif-stream-of-a-mesh)
  - [Material batches](#material-batches)
  - [Vertex batches](#vertex-batches)
  - [Skinning data](#skinning-data)
  - [Tracks](#tracks)
  - [The WAT chunk](#the-wat-chunk)
  - [The PAM chunk](#the-pam-chunk)
  - [The CULL chunk](#the-cull-chunk)
  - [The second model of a file](#the-second-model-of-a-file)
  - [A worked example: sym01.pxy](#a-worked-example-sym01pxy)
  - [A character example: C3shion00](#a-character-example-c3shion00)
  - [A map example: HAK_B09](#a-map-example-hak_b09)
  - [Statistics](#statistics)
- [TXY texture sets](#txy-texture-sets)
  - [Who loads a texture set](#who-loads-a-texture-set)
  - [Layout](#layout)
  - [Set headers](#set-headers)
  - [Upload records](#upload-records)
  - [Texture records](#texture-records)
  - [How a model finds its texels](#how-a-model-finds-its-texels)
  - [Pixel formats, palettes and mipmaps](#pixel-formats-palettes-and-mipmaps)
  - [A worked example: sym01.txy](#a-worked-example-sym01txy)
  - [Statistics of the texture sets](#statistics-of-the-texture-sets)
- [XTX picture sheets](#xtx-picture-sheets)
  - [XTX layout](#xtx-layout)
  - [Face portraits](#face-portraits)
  - [Menu sheets](#menu-sheets)
- [TIM2 pictures](#tim2-pictures)
- [Unknown fields](#unknown-fields)
- [Source files](#source-files)

## Files at a glance

All formats of this page are in archive group 00, which is the same on both discs. Every `.pxy`, `.txy`, `.chr`, `.wpn`, `.chp`, `.xtx` and `.tm2` file has the same path and the same content on disc 1 and disc 2, so all counts on this page are counts of one disc. None of the loose files is packed. The `.chr` and `.wpn` files are Xc containers with a stored (unpacked) payload. The archive and the Xc container are described in [Scripts and archives](scripts-and-archives.md).

The loose model files come in pairs: each `.pxy` file has a `.txy` file of the same name in the same directory.

| Directory | `.pxy` | `.txy` | Sizes of the `.pxy` files | Contents |
| --- | --- | --- | --- | --- |
| `mdl\map\ev` | 21 | 21 | 2,096 to 1,650,960 | Map pieces and stage sets of events, such as `E3_EVE15L`. 12 of them carry a second model and a PAM chunk. The game does not read these loose files: the event scenes take their sets from kind 1 records of their own `.xep` packs (`xevResourceStreamLoad`). 7 of the loose pairs are byte-identical to the pack copies, 8 differ and 6 are used by no pack (see [Maps and field data](maps-and-field-data.md)) |
| `mg1\com\ModelExt` | 55 | 55 | 2,752 to 113,152 | Models of the minigame: `sym01`, `sym02`, `bg01`, `bg04`, `bgTt`, `start01`, `look`, `nulblock` and others |
| `mnu\pse` | 3 | 3 | 38,624 to 86,896 | `E3_EVE51` to `E3_EVE53`, three map models in the directory of the episode summaries |
| `mnu` | 1 | 1 | 25,440 | `umn.pxy`, a menu model. It and `umn.txy` are byte-identical to the two sections of `mnu\umn.bin` |
| `mdl\chr\npc` | 1 | 1 | 229,984 | `C3virhelm00.pxy`, with a loose `C3virhelm00.xhr` beside it. All three loose files differ from the sections of `C3virhelm00.chr` in the same directory, whose model is 234,576 bytes |
| `mdl\obj` | 1 | 1 | 86,080 | `E3obj042.pxy`, with a loose `.xhr`. The three loose files are byte-identical to the sections of `E3obj042.chr` |
| Total | 82 | 82 | 12,999,264 bytes | The `.txy` files take 14,814,080 bytes |

The containers hold most of the models.

| Directory | Files | Sizes | Contents |
| --- | --- | --- | --- |
| `mdl\chr\pc` | 95 `.chr` | 68,608 to 2,139,392 | The party in all costumes and body variants, `C3shion00`, `C3kosmos00`, `C3shionH00` and on |
| `mdl\chr\npc` | 91 `.chr` | 291,328 to 1,067,776 | Story characters |
| `mdl\chr\cfn` | 73 `.chr` | 183,104 to 398,272 | More characters of the field, soldiers and staff |
| `mdl\chr\cit` | 92 `.chr` | 33,024 to 201,856 | Townspeople |
| `mdl\ene` | 149 `.chr` | 101,056 to 1,036,736 | Enemies, `sol`, `mon`, `mac`, `rob` and `top` families |
| `mdl\obj` | 374 `.chr` | 6,272 to 5,247,424 | Field objects `E3objNNN`, the pick-ups `item001`, `Tra001`, `Tre001` and the save, event, return and shop points |
| `mdl\rob\pcr` | 12 `.chr` | 380,544 to 1,452,032 | The party's E.S. |
| `mdl\rob\npr` | 29 `.chr` | 407,680 to 967,232 | Other robot models, `M3npcr02` to `M3npcr22` |
| `mdl\etc` | 4 `.chr` | 398,208 to 441,088 | Large single models such as `elsa` and `durandal` |
| `mdl\wpn` | 134 `.wpn` | 9,472 to 93,568 | Weapons, `shion_box01` to `reuben_sp03a` |
| `mdl\pac` | 1 `.chp` | 232,128 | `items.chp`, 24 small models in one pack |
| `mnu` | 2 `.bin` | 34,688 and 43,328 | `umn.bin` and `skillbg.bin`, a model and its texture set in an Xc container |
| `mdl\map\bat` | 70 `.map` | 108,096 to 1,396,736 | Battle maps. The map container is described in [Maps and field data](maps-and-field-data.md) |
| `mdl\map\cf` | 404 `.map` | 76 to 1,926,857 (packed) | Field maps, 385 of them with a model |

The 919 `.chr` files take 287,249,984 bytes and the 134 `.wpn` files 6,016,896 bytes.

The picture formats are few.

| Directory | Files | Sizes | Contents |
| --- | --- | --- | --- |
| `kao` | 367 `.xtx` | 102,480 each | Face portraits of 160 by 160 pixels, `shion01_nol` and on |
| `mnu` | 3 `.xtx` | 65,616 to 327,760 | `ctrl.xtx`, `itemcap.xtx`, `segcap.xtx` |
| `mnu\us` | 4 `.xtx` | 36,944 to 262,224 | `window0.xtx` to `window2.xtx` and `titleobj.xtx` |
| `mg1\us` | 1 `.xtx` | 131,152 | `Picture.xtx`, the picture sheet of the minigame |
| `mnu\pse` | 1 `.tm2` | 917,568 | `haikei.tm2`, a background of 512 by 448 pixels |
| `mnu\pse\us` | 3 `.tm2` | 46,144 to 49,024 | `logo_ep1.tm2`, `logo_ep2.tm2`, `logo_pp.tm2` |

Counted by model, the disc holds 1,615 model and texture pairs: 82 loose pairs, 919 in `.chr` files, 133 in `.wpn` files, 455 in `.map` files, 2 in `.bin` files and 24 in `items.chp`. 310 of the model sections carry a second model inside, so there are 1,925 models in all.

## How the files were checked

Every statement about a layout on this page was checked by a parser that ran over every file of the disc. The parsers read the loose files, every section of every Xc container (the packed field maps after decoding), and every entry of `items.chp`. Each check below names the number of files or records it covered. The checks were:

- for every model (1,925): the header fields, the offsets and sizes of all tables, that the tables tile the file without overlap, the material, geometry, mesh entry and part records, the track records, the WAT, PAM and CULL chunks, and the second model,
- for every mesh (81,562): a decode of its whole VIF stream, every material batch (247,335) and every vertex batch (894,285), with the strip rule that gives the triangle count of the header,
- for every texture set (1,615 files, 1,964 sets): the header, the set headers, every upload record (9,287) and its VIF and GIF tags, and every texture record (115,542),
- for every pair of a model and its texture set (1,615): that each textured material batch finds a texture record with the same video memory addresses,
- for every `.xtx` (375) and `.tm2` (4) file: the header, the entries and the image tags,
- for every container (919 `.chr`, 134 `.wpn`, 1 `.chp`): the section table, the alignment and the order of the sections and the magic of each section.

Numbers on this page that come from these runs are exact counts. Statements that rest on a few samples say so.

## Model containers

A `.chr`, `.wpn` or menu `.bin` file is an Xc container. Its 0x40-byte header carries the magic `Xc`, a version, the unpacked and the stored size of the payload, the number of sections at +0x0C, the mark `Xp` at +0x0E and the names of the sections as four-byte strings from +0x10. The header and the packed form are described in [Scripts and archives](scripts-and-archives.md). This section covers what the payload of a model container holds.

### The section table

The payload starts with one pair of words per section. The first word is the offset of the section from the start of the payload, the second word is its size in bytes. The table is padded with zero bytes to 0x40, so the first section starts at payload offset 0x40.

| Offset in the payload | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| 8 × k | 4 | u32 | `offset` | Offset of section k from the start of the payload. Always a multiple of 0x40 |
| 8 × k + 4 | 4 | u32 | `size` | Size of section k in bytes. 0 when the section is absent |
| 8 × count to 0x3F | | | | Zero |

The include file `include/main/xc_decode.h` declares this pair as `XcPayloadLinks` and calls the second word `present`. The game only tests it for zero, but in the files it is the exact byte size of the section: the size of every pxy section equals the size field at +0x0C of its model header, and the size of every txy section equals the size field at +0x08 of its texture set.

The checks over all 919 `.chr` files, 134 `.wpn` files, the 2 menu `.bin` files and the 24 entries of `items.chp` found the same rules everywhere:

- the sections follow each other in the order of their names,
- each present section starts at the first multiple of 0x40 after the end of the section before it, and the 0, 16, 32 or 48 bytes between them are zero,
- the payload ends 0 to 56 bytes after the last present section,
- the first four bytes of each present section are its magic: `pxy\0`, `txy\0`, `XHR `, `EPF ` and `XAP `.

The header of `mdl\chr\pc\C3shion00.chr` and its section table read as follows.

| File offset | Bytes | Meaning |
| --- | --- | --- |
| 0x00 | `58 63 01 00` | `Xc`, version 1 |
| 0x04 | `40 3B 06 00` | Unpacked payload size 0x63B40 |
| 0x08 | `40 3B 06 00` | Stored payload size 0x63B40, so the payload is not packed |
| 0x0C | `04 00 58 70` | Four sections, the mark `Xp` |
| 0x10 | `pxy\0 txy\0 xhr\0 epf\0` | Section names |
| 0x40 | `0x40, 0x37C20` | Model at payload + 0x40, 228,384 bytes |
| 0x48 | `0x37C80, 0x296D0` | Texture set at payload + 0x37C80, 169,680 bytes |
| 0x50 | `0x61380, 0x2530` | Joint hierarchy, 9,520 bytes |
| 0x58 | `0x638C0, 0x250` | Node points, 592 bytes |

The diagram shows the same file as blocks.

```mermaid
flowchart LR
    H["Xc header<br/>0x40 bytes<br/>names pxy txy xhr epf"] --> T["section table<br/>4 pairs offset, size"]
    T --> P["pxy model<br/>228,384 bytes"]
    T --> X["txy texture set<br/>169,680 bytes"]
    T --> R["XHR hierarchy<br/>9,520 bytes"]
    T --> E["EPF node points<br/>592 bytes"]
```

### Sections by directory

All 919 `.chr` files have the four sections `pxy`, `txy`, `xhr` and `epf`, and all 134 `.wpn` files have five, with `xap` last. Not every section is filled. The table counts the present sections per directory.

| Directory | Files | `pxy` | `txy` | `xhr` | `epf` | `xap` |
| --- | --- | --- | --- | --- | --- | --- |
| `mdl\chr\pc` | 95 | 95 | 95 | 95 | 44 | |
| `mdl\chr\npc` | 91 | 91 | 91 | 91 | 16 | |
| `mdl\chr\cfn` | 73 | 73 | 73 | 73 | 0 | |
| `mdl\chr\cit` | 92 | 92 | 92 | 91 | 0 | |
| `mdl\ene` | 149 | 149 | 149 | 149 | 140 | |
| `mdl\obj` | 374 | 374 | 374 | 338 | 16 | |
| `mdl\rob\pcr` | 12 | 12 | 12 | 12 | 10 | |
| `mdl\rob\npr` | 29 | 29 | 29 | 29 | 4 | |
| `mdl\etc` | 4 | 4 | 4 | 4 | 4 | |
| `mdl\wpn` | 134 | 133 | 133 | 133 | 115 | 82 |

Every container therefore carries a model and its texture set, with one exception: `mdl\wpn\shion_sp01a.wpn` has all five sections empty and is only a header and a section table of 9,472 bytes. 37 `.chr` files have no hierarchy, all but one of them field objects that are rigid models. The node points are mostly present on enemies and E.S. models, where effects attach to named points of the body.

The sections other than the model and the texture set belong to other pages:

- `xhr` is the joint hierarchy and `xap` a motion table, both described in [Skeletons and motion](skeletons-and-motion.md),
- `epf` holds the named node points that effects attach to, described in [Effects](effects.md).

In bytes, the model sections of the `.chr` files take 171,708,688 bytes, their texture sets 111,223,120, their hierarchies 3,942,528 and their node points 177,248. In the `.wpn` files the sections take 3,160,784, 2,338,288, 62,480, 22,576 and 398,408 bytes in the same order.

### Who loads a container

The actor code reads a container as a bundle. `itemLinksLoadFromChr` in `src/main/actorGroundShadow.c` takes the address of a whole `.chr` file and fills a link entry with the address of its payload and the addresses of its first four sections. A section whose size word is zero leaves a null link. The actor keeps these links as its resource slots: the payload in `rsrc[10]`, the model in `rsrc[0]`, the texture set in `rsrc[1]`, the hierarchy in `rsrc[2]` and the node points in `rsrc[11]`. The payload is found by `xcLocatePayload` in `src/main/xc_decode.c`, which skips the 0x40-byte header when the section count at +0x0C is not zero. The actor record and its slots are described in [Actors](../libraries/actors.md).

`xevResourceFileLoad` in `src/main/XenoActorEvent_ReadItem.c` loads the files that an event names. It picks the file type from the name:

1. A name that starts with the prefix `gItemNamePrefixE3Text`, or whose base name has `_B0` at its fourth character, is loaded as a loose `.pxy` file and a loose `.txy` file.
2. A path that contains `mdl/wpn` is loaded as a `.wpn` file.
3. Every other name is loaded as a `.chr` file.

Each loaded block starts on a 64-byte boundary of the load buffer, which keeps the 16-byte alignment that the model library demands of every model and texture set.

```mermaid
flowchart TD
    N["file name from an event"] --> Q{"prefix E3 text<br/>or _B0 in the base name"}
    Q -- yes --> L["load NAME.pxy and NAME.txy"]
    Q -- no --> W{"path has mdl/wpn"}
    W -- yes --> WP["load NAME.wpn"]
    W -- no --> C["load NAME.chr"]
    C --> U["itemLinksLoadFromChr"]
    U --> S0["rsrc[0] model"]
    U --> S1["rsrc[1] texture set"]
    U --> S2["rsrc[2] hierarchy"]
    U --> S11["rsrc[11] node points"]
```

The resource keys of the containers come from the key tables of `src/main/xc_decode.c`: key 0x02000000 is `mdl\chr\pc` with the suffix `.chr`, key 0x02090000 is `mdl\wpn` with `.wpn`, key 0x020B0000 is `mdl\pac`, and so on. The tables are described in [Files and resources](../architecture/files-and-resources.md).

### The item pack items.chp

`mdl\pac\items.chp` is a pack of 24 complete Xc containers. It is the only `.chp` file. Its first 0x60 bytes are a table of 25 words, and the containers start at file offset 0x80.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0x00 | 4 | u32 | 0x60, the size of the table that follows (24 words) |
| 0x04 + 4 × k | 4 | u32 | End of entry k, relative to file offset 0x80. Entry k starts where entry k - 1 ends, entry 0 at 0x80 |
| 0x64 | 0x1C | | Zero |
| 0x80 | | | The 24 containers, one after the other |

The last end is 0x38A40, and 0x80 + 0x38A40 is 232,128, the size of the file. Every entry is a stored Xc container with the four sections `pxy`, `txy`, `xhr` and `epf`, and every entry is 0x1880, 0x2080, 0x4100 or 0xB640 bytes long.

| Entries | Model | Texture | Triangles | Parts | Joints | Sections present |
| --- | --- | --- | --- | --- | --- | --- |
| 0 to 21 | `item001` to `item022` | `icon001` to `icon022` | 12 | 2 | 0 | `pxy`, `txy` |
| 22 | `tra001` | `TrapBall` | 116 | 2 | 0 | `pxy`, `txy` |
| 23 | `Tre001` | `tre_light` | 384 | 7 | 2 | `pxy`, `txy`, `xhr` |

The 22 item models are the same box of 12 triangles with a different picture. Their geometry is named `body` and their materials `lambert1`, `blinn1` or `blinn3`. Entries 0 to 21 are byte-identical copies of the files `mdl\obj\item001.chr` to `mdl\obj\item022.chr`. Entries 22 and 23 differ from the files `mdl\obj\Tra001.chr` (13,632 bytes) and `mdl\obj\Tre001.chr` (46,656 bytes) of the same names. The key table names the file under key 0x020B0001 (entry 1 of the key record 0x020B0000, `gXcNameItemsChp` in `src/main/characterResourceTable.c`). The game keeps the whole pack in memory. `memoryBanksReserve` in `src/main/stageState.c` reserves a pool block of 0x39800 bytes with the tag 0xCF801000 for it, and `residentFileRequest` in `src/main/gameLoopRuntime.c`, called by the game loop and the scene setup, loads key 0x020B0001 into that block unless it is already there. `residentFilePartGet(k)` in the same file walks the word table: for k below 25 it returns the block address plus 0x80 plus word k (0 for k = 0), which is the start of entry k. The callers ask for entry 22, the trap ball `tra001` (`trap.c` and `trapAimMarkerCreate` in `src/main/playerSpawner.c`), entry 23, the box `Tre001` (`src/main/treasureBoxSpawn.c`), and an entry chosen by the item code (`pickupModelGet` in `src/main/pickupCreate.c`), and bind the found container to an actor with `actorModelLocate`.

### Menu and map containers

Two menu files, `mnu\umn.bin` (34,688 bytes) and `mnu\skillbg.bin` (43,328 bytes), are Xc containers with only the sections `pxy` and `txy`. Both models have tracks (header flag 0x4) and no joints. `menuBgLoadSections` in `src/main/menuBackground.c` opens `umn.bin` and keeps pointers to its two sections, see [Files and resources](../architecture/files-and-resources.md).

Each `.map` file starts with a model section and a texture set section, followed by the sections `id` and, in the 68 battle maps that have it, `dat`. The 70 battle maps of `mdl\map\bat` are stored, and the 404 field maps of `mdl\map\cf` are packed with the two-bit LZ method. 385 of the field maps hold a model. The models of the maps are checked and counted on this page together with all other models. The other sections and the map container are described in [Maps and field data](maps-and-field-data.md).

## PXY models

### Who loads a model

A model reaches the screen through the model library. The caller sets up the next model (light, matrices, joint matrices, texture set and options) and then calls `pxySubmitModel(header)` in `src/main/nml_model_set.c`. The submit refuses a model whose address is not a multiple of 16, whose first three bytes are not `pxy` or whose version times ten is not above zero. When bit 31 of the flags is set it first restores a scrambled file in place with `pxyUnscrambleHeader`. No model on the disc has bit 31 set, so the descrambler never has work to do with the shipped files. The texture set is attached before the submit with `nmlModelSetTexture`, which applies the same alignment and magic test. Its own scramble bit, bit 31 of the word at +0x0C, is also clear in all 1,615 texture sets.

The actor code calls `pxyUnscrambleHeader` on the model and on its second model when it builds an actor (`XenoActorRebuildBuffers` in `src/main/xenoActor.c`), and it reads three things of the model directly: the joint count, the second model and the PAM chunk. Everything else of the file is read by the model library and by the VU1 microcode. The library is described in [pxy](../libraries/pxy.md) and the actor in [Actors](../libraries/actors.md).

```mermaid
sequenceDiagram
    participant A as Actor or map code
    participant L as Model library
    participant V as VU1
    A->>L: nmlModelSetTexture(txy section)
    A->>L: joint matrices, light, options
    A->>L: pxySubmitModel(pxy section)
    L->>L: check alignment, magic, version
    L->>L: copy packet, file parts by range
    Note over L: once per frame
    L->>V: texture set of the part's layer (GS upload)
    L->>V: joint matrices, track values
    L->>V: VIF stream of each mesh (REF, unchanged)
```

### File layout

A model is a 0x4B0-byte header followed by tables that the header points to. All offsets are counted from the start of the model, so a model works wherever it is loaded. The parser placed every table by its offset and size and found that the tables tile each model without overlapping. The gaps between tables are shorter than 16 bytes and zero, which is the padding to the next 16-byte boundary. After the last table 0, 4, 8 or 12 bytes remain up to the size in the header. This holds for all 1,925 models apart from one gap of the version 0.14 file `mg1\com\ModelExt\look.pxy`, which has nonzero bytes before its geometry table.

The tables usually come in this order: the header, the part ranges, the material table, the geometry records, the joint base matrices, the default joint matrices, the part matrices, the mesh data, the mesh entries, the parts, the track header, the tracks, the track offsets, the WAT chunk, the PAM chunk and the second model. A table that a model does not have is left out. 599 models have exactly the first ten tables of this list and nothing more.

```mermaid
flowchart TD
    H["header 0x000 to 0x4AF"] --> RG["part ranges 0x4B0<br/>2 records of 0x20"]
    RG --> M["material table 0x4F0<br/>0x60 per material"]
    M --> G["geometry records<br/>0x70 each"]
    G --> J["joint base matrices<br/>default joint matrices<br/>0x40 each"]
    J --> PM["part matrices<br/>0x40 per geometry"]
    PM --> D["mesh data<br/>VIF streams back to back"]
    D --> E["mesh entries<br/>0x20 each"]
    E --> P["parts<br/>0x60 each"]
    P --> T["tracks<br/>header, records, offsets"]
    T --> W["WAT chunk"]
    W --> PA["PAM chunk"]
    PA --> S["second model<br/>own header and tables"]
```

### The header

The header is 0x4B0 bytes long. Its layout was checked on all 1,925 models. Only the first 0x108 bytes carry values, and the bytes from 0x108 to 0x4AF are zero in every model. The table lists every field. The names are the labels of `PxyModelHeader` in `include/main/nml_model_set.h` where one exists.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| 0x00 | 4 | char[4] | `magic` | `pxy\0` |
| 0x04 | 4 | f32 | `version` | 0.15 in 1,924 models. 0.14 in `mg1\com\ModelExt\look.pxy` |
| 0x08 | 4 | u32 | `flags` | Model flags, see [Model flags](#model-flags) |
| 0x0C | 4 | u32 | `fileSize` | Size of the model in bytes. For a first model it is the size of the file or section. For a second model it runs from the second header to the end of the file |
| 0x10 | 0x20 | char[0x20] | `name` | Model name, zero filled, for example `C3shion00` |
| 0x30 | 4 | s32 | `layerCount` | Number of layers. Equals the number of sets of the texture set in 1,614 of 1,615 pairs |
| 0x34 | 4 | s32 | `hideMaskCount` | Equal to the geometry count at +0x60 in all models |
| 0x38 | 4 | s32 | | Number of materials |
| 0x3C | 4 | s32 | `offset3C` | Offset of the mesh entries |
| 0x40 | 4 | s32 | `partOffset` | Offset of the parts |
| 0x44 | 4 | s32 | | 2 in all models, the number of part ranges |
| 0x48 | 4 | s32 | `partCount` | Number of parts |
| 0x4C | 4 | s32 | | Offset of the mesh data, the first VIF stream |
| 0x50 | 4 | s32 | | Number of mesh entries |
| 0x54 | 4 | s32 | `rangeOffset` | Offset of the part ranges. 0x4B0 in all models |
| 0x58 | 4 | s32 | `offset58` | Offset of the material table. 0x4F0 in all models |
| 0x5C | 4 | s32 | `nJointMatrix` | Number of joints |
| 0x60 | 4 | s32 | `geometryCount` | Number of geometry records |
| 0x64 | 4 | s32 | `jointMatrixOffset` | Offset of the joint base matrices |
| 0x68 | 4 | s32 | `entryMatrixOffset` | Offset of the part matrices, one per geometry record |
| 0x6C | 4 | s32 | `geometryOffset` | Offset of the geometry records |
| 0x70 | 4 | s32 | `offset70` | Offset of the default joint matrices |
| 0x74 | 4 | s32 | `offset74` | Offset of the track header, 0 without tracks |
| 0x78 | 4 | s32 | `offset78` | Offset of the track offset list |
| 0x7C | 4 | | | Zero, apart from `look.pxy` |
| 0x80 | 16 | f32[4] | `sphere` | Bounding sphere: centre x, y, z and radius. The radius is above zero in all models |
| 0x90 | 12 | f32[3] | `minX` and on | Lower corner of the bounding box |
| 0x9C | 4 | | | Zero |
| 0xA0 | 12 | f32[3] | `maxX` and on | Upper corner of the bounding box |
| 0xAC | 4 | | | Zero |
| 0xB0 | 4 | | | Zero, apart from `look.pxy` |
| 0xB4 | 4 | s32 | | Number of triangles. Equals the count of the strips in all 1,925 models |
| 0xB8 | 4 | | | Zero, apart from `look.pxy` |
| 0xBC | 4 | s32 | | A second count, at least the triangle count in all models and equal to it in 591 |
| 0xC0 | 4 | s32 | `waterFlag` | Offset of the WAT chunk, 0 without one |
| 0xC4 | 4 | s32 | | Size of the WAT chunk |
| 0xC8 | 8 | s32[2] | `trackOffset`, `entryOffsets` | Zero in all models |
| 0xD0 | 4 | s32 | `subPackOffset` | Offset of a second model, 0 without one |
| 0xD4 | 4 | s32 | | Only in second models: offset of a table of one 0x40-byte matrix per geometry record |
| 0xD8 | 0x20 | | `sortEntryOffset` at 0xE8 | Zero in all models |
| 0xF8 | 4 | s32 | | Offset of the PAM chunk, 0 without one |
| 0xFC | 4 | s32 | | Size of the PAM chunk |
| 0x100 | 4 | s32 | | Offset of the CULL chunk, 0 without one |
| 0x104 | 4 | s32 | | Size of the CULL chunk |
| 0x108 | 0x3A8 | | | Zero |

The fields at 0xC8, 0xCC and 0xE8 are offsets that the library knows how to use (best-branch entries and sort entries, see [pxy: The pxy header](../libraries/pxy.md#the-pxy-header)), but no model on the disc fills them. The fields from 0xF8 to 0x107 are read by the actor code (PAM) and by the culling code of `src/main/face_point.c` (CULL).

The packet of a model is a copy of the next-model state from `+0x300` (see [pxy](../libraries/pxy.md)). In that copy the word at +0x1C holds the address of the material table and the word at +0x20, labelled `channelTable`, holds the address of the geometry records, whose joint lists the matrix upload reads.

### Model flags

The flags word at +0x08 has twelve bits in use. The counts below are over all 1,925 models. The right column gives what the bit goes with in the files. What the library does with a bit is described in [pxy: The pxy header](../libraries/pxy.md#the-pxy-header).

| Bit | Models | Goes with in the files |
| --- | --- | --- |
| 0x1 | 441 | All 310 first models that carry a second model, and 131 other models, nearly all of them maps. Every model with this bit has a WAT chunk |
| 0x2 | 1,015 | Skinned models. 1,015 of the 1,018 models with joints, and no model without joints |
| 0x4 | 1,130 | Exactly the models with tracks |
| 0x8 | 310 | Exactly the second models |
| 0x20 | 29 | Mixed: 12 characters, 12 maps, 5 loose models |
| 0x80 | 310 | Exactly the second models, always together with 0x8 |
| 0x100 | 863 | Common on maps (475), characters (271), weapons (67) and all 24 entries of `items.chp` |
| 0x200 | 7 | Map models with tracks and a PAM chunk |
| 0x400 | 5 | Map models, 4 of them second models |
| 0x800 | 13 | Map models, all with tracks, a WAT chunk and a PAM chunk |
| 0x1000000 | 17 | Map models (14) and loose event map models (3), all with a WAT chunk |
| 0x2000000 | 41 | Skinned characters, 33 of them with more than 0x40 joints |

The bits 0x10, 0x40, 0x1000, 0x2000 and 0x80000000 are not set in any model, so the best-branch entries, the water reflection model, the depth-sorted translucent groups and the per-geometry break-up that the library supports are not used by the shipped files. The bits 0x1000000 and 0x2000000 have no reader in the library as far as it is described.

The common combinations show the kinds of model: characters mostly have 0x2, 0x6, 0x106 or 0x102, weapons 0x2 or 0x102, map models 0x105 or 0x5, and second models 0x18C, 0x8C or 0x88.

### Part ranges

The two 0x20-byte records at 0x4B0 split the parts into an opaque range and a translucent range.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| +0x00 | 16 | char[16] | `non-alpha` or `alpha`, padded with spaces to 15 characters and a zero |
| +0x10 | 4 | s32 | Kind: 0 for the opaque range, 1 for the translucent range |
| +0x14 | 4 | s32 | First part |
| +0x18 | 4 | s32 | Number of parts |
| +0x1C | 4 | | Zero |

In all 1,925 models the first range starts at part 0, the second starts where the first ends, and together they cover every part. So the parts of a model are sorted: opaque parts first, translucent parts after them. The only irregularity is in three empty models, where the second record also has kind 0 (for example the first model of `mdl\map\cf\E3_HAK01_EV03.map`). The library labels the records `PxyDrawPartRange` and reads only `first` and `count`.

### The material table

The material table always starts at 0x4F0 and holds one 0x60-byte record per material. The disc has 89,948 materials. The game does not draw from this table: the material batches in the mesh data carry the same information in the form VU1 uses. The table is the index of the materials, with their names.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| +0x00 | 0x20 | char[0x20] | Material name, for example `lambert2`, `phong13`, `shion_hair00` |
| +0x20 | 4 | u32 | Material flags (table below) |
| +0x24 | 4 | s32 | Shading type: 0 (30,480), 7 (24,842), 5 (19,963), 10 (8,580), 8 (3,262), 3 (1,468), 1 (1,276), 6 (59), 2 (18) |
| +0x28 | 1 | u8 | 0 in 69,453 records, 1 in 19,591, up to 7, and 255 in 25 |
| +0x29 | 1 | u8 | 0 in 88,895 records, otherwise 1 to 6 |
| +0x2A | 2 | u16 | Texture number |
| +0x2C | 4 | s32 | Mode: 2 (33,242), 1 (28,104), 0 (20,022), 3 (8,580) |
| +0x30 | 4 | f32 | 0 (52,678 records), 0.5 (31,939) or another value from 0.05 to 1.0 |
| +0x34 | 4 | s32 | -1 in all records |
| +0x38 | 4 | s32 | 10 (56,706) or 0 (33,242). Copied into word 2 of the material batch |
| +0x3C | 4 | f32 | 1.0 in 88,086 records, from 0 to 0.8 in the others. The same value stands in word 3 of quadword `r + 1` of the material batch of the mesh in 81,242 of 81,562 meshes |
| +0x40 | 16 | f32[4] | Texture window: u offset, u scale, v offset, v scale. Both offsets are 0 in all records |
| +0x50 | 16 | | Zero in all records |

The shading type is the value that the material batches carry in their first word: the first batch of a mesh has the type of its material in 80,899 of 81,562 meshes. The value at +0x38 equals word 2 of the first batch in all 81,562 meshes, and the u scale at +0x44 equals word 3 in 78,242. Two fields follow others exactly: mode 3 is set on exactly the 8,580 records of type 10, and mode 2 on exactly the 33,242 records with 0 at +0x38.

The names are those of the modelling tool: 21,667 start with `phong`, 16,985 with `blinn` and 5,804 with `lambert`, the rest are named after their object (`yuka`, `kabe`, `moni`).

| Bit of +0x20 | Records | Bit of +0x20 | Records |
| --- | --- | --- | --- |
| 0x1 | 88,869 | 0x100 | 1,654 |
| 0x4 | 67,412 | 0x200 | 1,121 |
| 0x8 | 66,572 | 0x800 | 356 |
| 0x40 | 25,847 | 0x80 | 86 |
| 0x10000000 | 14,795 | 0x20000000 | 85 |
| 0x2 | 8,076 | 0x8000 | 50 |
| 0x400 | 5,589 | 0x4000000 | 4 |
| 0x10 | 4,730 | 0x8000000 | 4,658 |
| 0x4000 | 3,703 | | |

No code of the game reads a material record. The library stores the address of the material table (`headerTable58` in `src/main/nml_model_set.c`) but never follows it, and the drawing takes everything from the material batches. The flags of the batches are a different set of bits: only bit 0x4 (a texture) agrees between the two. The meaning of the other bits of the material records is open.

### Geometry records

A geometry record names one node of the model in the modelling tool, and it is the unit that a part matrix moves. Each record is 0x70 bytes. The disc has 32,066 of them.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| +0x00 | 0x20 | char[0x20] | Name, for example `C3shion00_face`, `haier`, `MERGE3`, `body` |
| +0x20 | 4 | u32 | Flags: 0 (25,957), 1 (4,894), 0x4000 (907), 0x20000 (188), 0x2000000 (49), 0x1000000 (48) and a few combinations |
| +0x24 | 12 | | Zero in all records |
| +0x30 | 0x40 | u8[0x40] | Joint list: the joints that the meshes of this geometry use, as joint numbers counted from 1, ended by a zero byte |

9,856 records have a joint list, and every number in it is at most the joint count of the model. The list matters for models with more than 0x40 joints, because VU1 has room for 0x40 joint matrices only (see [Matrices and joints](#matrices-and-joints)). `pxyPacketUploadBoneMatrices` in `src/main/pxy_packet_state.c` then uploads, for the part being drawn, the matrices named by the list of its geometry, one after the other: list entry `i` with joint number `j` sends matrix `j - 1` of the joint table to VU1 address `0x228 + 4 × i`. For such a model the joint references of the vertices can only count positions in this list, because only the listed matrices are in VU1 memory.

### Matrices and joints

Three tables of 4 by 4 float matrices (0x40 bytes each) follow the geometry records.

| Header field | Rows | Content |
| --- | --- | --- |
| +0x64 | joint count | Joint base matrices. The actor multiplies its motion matrices with them before it hands them to the library |
| +0x70 | joint count | Default joint matrices, used when the caller gives none |
| +0x68 | geometry count | Part matrices, the default placement of each geometry record |

A model without joints has empty joint tables, and its offsets at +0x64 and +0x70 point to where the tables would be. The joint counts over all models are 0 (907 models), 1 (285), 2 (64), 3 to 0x40 (515) and more than 0x40 (154). The largest is 201 joints in `mdl\chr\pc\C3kosmosH03.chr`.

A model with at most 0x40 joints uploads its whole joint table to VU1 address 0x228 once. A model with exactly 0x40 joints is sent in two pieces, 0xFC quadwords to 0x228 and the last four quadwords to 0x324. A model with more joints uploads, before each part, the matrices that the joint list of the part's geometry names. The 154 large models are mostly party members (77), story characters (41) and enemies (21). Examples are `C3shion00` with 70 joints and `C3kosmosH03` with 201.

### Mesh entries

The mesh entry table at +0x3C holds one 0x20-byte entry per VIF stream. The disc has 81,562 mesh entries.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| +0x00 | 4 | u32 | Offset of the VIF stream from the start of the model. A multiple of 16 |
| +0x04 | 4 | u32 | Length of the stream in quadwords |
| +0x08 | 4 | s32 | Material index, below the material count in all entries |
| +0x0C | 4 | s32 | A number equal to the entry's own index in 78,323 entries |
| +0x10 | 16 | f32[4] | A bounding sphere of the mesh: centre and radius |

The streams lie back to back. The first starts at the offset in header field +0x4C, each next one starts where the one before it ends, and the last one ends at the start of the mesh entry table. This holds in all 1,925 models.

The sphere reading of +0x10 comes from the samples. In `sym01.pxy` the mesh is a cube from -0.3855 to 0.3855 and its entry holds the centre (0, 0, 0) and the radius 0.6677, which is half the diagonal of the cube.

### Parts

A part is what the library sorts and draws: one mesh, drawn with one part matrix, in one layer. Each part is 0x60 bytes. The disc has 87,834 parts. The library labels the record `PxyPart`, and its use of the fields and of the flags is described in [pxy](../libraries/pxy.md).

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| +0x00 | 4 | s32 | 1 in all parts |
| +0x04 | 4 | s32 | Mesh entry index, below the mesh count in all parts |
| +0x08 | 4 | s32 | Layer, below the layer count in all parts. The layer selects the texture set |
| +0x0C | 4 | s32 | Zero in all parts |
| +0x10 | 4 | s32 | Geometry index, which is also the index of the part matrix |
| +0x14 | 4 | s32 | An index that is never larger than the part's own number |
| +0x18 | 4 | u32 | Part flags (table below) |
| +0x1C | 4 | s32 | Style: 0 (80,099 parts), 1 (6,638), 2 (1,097) |
| +0x20 | 16 | f32[4] | Lower corner of the bounding box of the part |
| +0x30 | 16 | f32[4] | Upper corner of the bounding box |
| +0x40 | 16 | f32[4] | Bounding sphere of the part |
| +0x50 | 16 | | Not examined |

| Bit of +0x18 | Parts | Bit of +0x18 | Parts |
| --- | --- | --- | --- |
| 0x1 | 40,015 | 0x200000 | 364 |
| 0x1000 | 20,896 | 0x80000 | 192 |
| 0x10 | 14,825 | 0x20000 | 138 |
| 0x2000 | 11,926 | 0x2 | 133 |
| 0x8 | 9,253 | 0x100000 | 86 |
| 0x800 | 3,924 | 0x8000 | 43 |
| 0x10000 | 381 | 0x200 | 34 |
| 0x4000 | 18 | 0x100 | 9 |
| 0x40 | 8 | 0x80 | 8 |

The records point at each other as the diagram shows. A part names a mesh entry and a geometry record. The mesh entry names a material and a VIF stream. The geometry record names a part matrix and a joint list.

```mermaid
flowchart LR
    R["part range<br/>first, count"] --> P["part<br/>layer, flags, bounds"]
    P -->|"+0x04"| E["mesh entry<br/>offset, length, sphere"]
    P -->|"+0x10"| G["geometry record<br/>name, joint list"]
    G --> PM["part matrix<br/>same index"]
    G --> JL["joint list<br/>joint numbers from 1"]
    E -->|"+0x08"| M["material record<br/>name, type, window"]
    E -->|"+0x00"| S["VIF stream<br/>material and vertex batches"]
    P -->|"layer"| TS["texture set of that layer"]
```

### The VIF stream of a mesh

The mesh data is not read by the CPU. The library sends each stream to VU1 with a VIF `REF` tag, and the commands in the stream unpack the data into VU1 memory and start the microcode. A stream is a list of **batches**. Each batch is a `STCYCL` command with the value 0x0101, one or more `UNPACK` commands, and an `MSCNT` command that runs the microcode on what was unpacked. `NOP` commands pad the stream where data has to start on a boundary.

Over all 81,562 streams the parser found only these four commands: 1,141,620 `STCYCL`, 3,231,492 `UNPACK`, 1,141,620 `MSCNT` and 128,230 `NOP`. Every unpack writes relative to the double-buffer base (the TOPS flag is set), and the first unpack of every batch writes four 32-bit words per row to VU1 address 0. That first row is the **batch header**, and its second word says what the batch is:

| Header word 1 | Batches | Kind |
| --- | --- | --- |
| 1 | 247,335 | Material batch: GS registers and shading values for the vertex batches that follow |
| 0 | 812,723 | Vertex batch |
| 3 | 81,562 | The last vertex batch of a mesh. Every mesh ends with exactly one |

Every stream starts with a material batch. A stream can switch material in the middle by holding another material batch, so a mesh with one entry in the table can still draw several materials.

```mermaid
flowchart LR
    M1["material batch<br/>header y = 1"] --> V1["vertex batch<br/>y = 0"]
    V1 --> V2["vertex batch<br/>y = 0"]
    V2 --> M2["material batch<br/>y = 1"]
    M2 --> V3["vertex batch<br/>y = 0"]
    V3 --> VL["last vertex batch<br/>y = 3"]
```

### Material batches

A material batch is one unpack of 16 to 97 quadwords. It holds the material in the form the microcode and the GS use: two GIF packets with register values, and shading values after them. Most batches have 17 quadwords (227,924 of 247,335). 11,246 have 18 and 7,137 have 19. The 1,026 longer ones, of 20 to 97 quadwords, mostly carry a list of texture frames, and two batches have only 16.

The batch starts with two header quadwords. The second is a GIF tag for a list of register writes in the address-plus-data form, in which each quadword holds a 64-bit register value and a register number.

| Quadword | Word | Meaning |
| --- | --- | --- |
| 0 | 0 | Shading type, the same values as at +0x24 of the material record: 0 (179,977 batches), 7 (31,566), 5 (10,770), 10 (7,385), 1 (6,421), 3 (5,851), 8 (5,222), 6 (140), 2 (3) |
| 0 | 1 | 1, the mark of a material batch |
| 0 | 2 | 0 (192,252) or 10 (55,083), the value at +0x38 of the material record |
| 0 | 3 | The u scale of the texture window, a float |
| 1 | 0 to 2 | GIF tag: 7, 8, 9 or 10 register writes, end of packet, address-plus-data format |
| 1 | 3 | The v scale of the texture window, a float |

The register rows follow from quadword 2. In the files their register number byte is zero, apart from the rows named below. By their order and their values the rows read as follows.

| Row | Quadword | Register value | Values found |
| --- | --- | --- | --- |
| 0 | 2 | `TEX0` of the texture | See [How a model finds its texels](#how-a-model-finds-its-texels) |
| 1 | 3 | A second `TEX0` | Zero in seven-row batches. In 3,428 of them the register byte holds a number from 1 to 8 |
| 2 | 4 | `CLAMP` | Wrap modes and the texture rectangle. Repeat in both directions in 189,397 batches, clamp in both in 51,093, mixed in 4,862, mode 0 in the 1,983 untextured batches |
| 3 | 5 | `ALPHA` | 0x44 (normal blending) in 208,364 batches, 0x48 (additive) in 38,786, 0x42 (subtractive) in 185 |
| 4 | 6 | A second `ALPHA` | 0x68 with the float 128.0 in the high word in the samples |
| 5 | 7 | `TEX1` | 0x60 (linear filter, no mipmaps) in 239,969 batches. 0x160 to 0x178 in 7,366 batches: trilinear filter with 0 to 6 mipmap levels |
| 6 | 8 | A second `TEX1` | 0x60 in the samples |
| 7 | 9 | `CLAMP_2` | Only in eight-row batches, with the register number 0x09 stored in the file |
| 7, 8 | 9, 10 | `MIPTBP1_1`, `MIPTBP2_1` | Only in nine-row batches, with the register numbers 0x34 and 0x36 stored in the file |

The fourth word of a row, which the GIF does not read, holds a small number in some rows (1 to 4 in the samples). Its meaning is not established.

A batch with **eight** register rows (11,246) has a second texture, written as the second `TEX0` row and the `CLAMP_2` row. A batch with **nine** rows (7,363) has a mipmapped texture: the two extra rows hold the block addresses of mipmap levels 1 to 6. Three batches have ten rows and carry both: the flag of a second texture (0x0008) is set in exactly the eight-row and ten-row batches, and the flag of a mipmapped texture (0x0040) in exactly the nine-row and ten-row batches (see the flag table below).

After the register rows comes a second GIF tag for one register write, and then the shading values. `r` in the table is the quadword of the second GIF tag, which is 9, 10 or 11.

| Quadword | Content |
| --- | --- |
| `r` | GIF tag: one register write, end of packet, address-plus-data format |
| `r + 1` | Word 0: flags of the batch. Word 1: vertex format flags. Word 2: the float 1.0 in the samples. Word 3: the opacity, 1.0 in 243,178 batches |
| `r + 2` | Three floats, a highlight color (0.1, 0.085, 0.08 on the cloth of `C3shion00`), and an integer |
| `r + 3` | Four floats, the material color. (1, 1, 1, 1) in the samples |
| `r + 4` | The texture window: u offset, u scale, v offset, v scale |
| `r + 5` | A frame list header: the number of frames `n` and `n + 1`. (0, 1) without frames |
| then | `n` rows with one `TEX0` value each |
| then | A second list header (0, 1) |
| last | A zero quadword |

The **frame list** gives a material several pictures. 797 batches have one, with 2 to 30 frames: 30 frames in 340 batches (the battle map `mdl\map\bat\HAK_B12.map` has such a list), 26 in 270, 4 in 51, 29 and 15 in 33 each, 16 in 17 (`HOS_B01`), and down to 2. A further 228 batches of 97 quadwords have the header (26, 79), which does not follow the `n`, `n + 1` rule. Which frame is shown is a value of the tracks (see [Tracks](#tracks)).

Word 1 of quadword `r + 1` tells the microcode how the vertex batches of this material are stored. Its bit 0x8 is set in 4,327 batches and marks the 16-bit fixed-point vertices described below: all 43,133 fixed-point vertex batches follow a material batch with this bit, and none of the 851,152 float batches does. Bit 0x1 is set in 1,992 batches and bit 0x2 in 8, with unknown meanings.

The flags at word 0 of `r + 1`:

| Bit | Batches | Goes with |
| --- | --- | --- |
| 0x0004 | 245,352 | The material has a texture. Exactly the batches whose `TEX0` names a texture record of the texture set |
| 0x0008 | 11,249 | Second texture. As many as the eight-row and ten-row batches together |
| 0x0040 | 7,366 | Mipmapped texture. As many as the nine-row and ten-row batches together |
| 0x0010 | 85,786 | Not established |
| 0x0002 | 40,956 | Not established |
| 0x0400 | 38,971 | Not established |
| 0x0020 | 28,407 | Not established |
| 0x0001 | 17,122 | Not established |
| 0x0800 | 7,474 | Triangle clipper: the VU1 program cuts the triangles of the batch against five planes before it draws them (see [pxy: VU1 microcode](../libraries/pxy.md#vu1-microcode)). 7,381 of these batches belong to models with header flag 0x1, which use the Map program |
| 0x2000 | 5,230 | Not established |
| 0x4000 | 2,808 | Not established |
| 0x1000 | 95 | Not established |
| 0x0200 | 80 | Not established |

The layout of a plain batch of 17 quadwords is drawn below, with the values of the first material batch of `mg1\com\ModelExt\sym01.pxy`.

```
quadword  0   type 10 | 1 | 10 | u scale 1/64
          1   GIF tag: 7 registers, A+D        | v scale 1/64
          2   TEX0   0x20070026_A9443800   block 0x3800, 4-bit, palette 0x3801
          3   TEX0   second texture, zero
          4   CLAMP  0x0F0000FF            repeat, mask 15 x 15
          5   ALPHA  0x44
          6   ALPHA  0x68, 128.0
          7   TEX1   0x60
          8   TEX1   0x60
          9   GIF tag: 1 register, A+D
         10   flags 0x5 | 0 | 1.0 | opacity 1.0
         11   0 0 0 | 0
         12   material color 1 1 1 1
         13   u offset 0 | u scale 1/64 | v offset 0 | v scale 1/64
         14   0 | 1          frame list header, no frames
         15   0 | 1          second list header
         16   zero
```

### Vertex batches

A vertex batch holds at most 30 vertices (`n` goes from 3 to 30, most often 4, 28 or 3). The header row at VU1 address 0 is:

| Word | Meaning |
| --- | --- |
| 0 | 0x8000 + `n` |
| 1 | 0, or 3 in the last vertex batch of a mesh |
| 2 | 0 for float vertices. The position scale, a float, for fixed-point vertices |
| 3 | The vertex type (table below) |

Episode III stores vertices in three ways. The parser recognised every one of the 894,285 vertex batches as one of them.

| Encoding | Batches | First unpack | Next unpacks |
| --- | --- | --- | --- |
| Float with normals | 203,566 | 2`n` + 1 rows of four floats at address 0: header, `n` positions, `n` normals | Optional arrays |
| Float without normals | 647,586 | `n` + 1 rows of four floats: header and `n` positions | `n` single floats at address `n` + 1, the second texture coordinate, then optional arrays |
| Fixed-point 16-bit | 43,133 | 1 row: the header only | 2`n` rows of four signed 16-bit values at address 1: `n` positions and `n` normals, then optional arrays |

**Float with normals** is the general form. A position row holds x, y, z and the texture coordinate u in its fourth float. A normal row holds x, y, z and the texture coordinate v. The lowest bit of the bit pattern of v is the strip restart flag.

**Float without normals** is the form of the maps. 330 field maps and 68 battle maps use it, and only rigid batches (vertex type 0 or 1) are stored this way. The position rows carry u in their fourth float as above, and v comes as a separate array of `n` floats unpacked to address `n` + 1, the place where the normals would be. The lowest bit of each v is the restart flag.

**Fixed-point 16-bit** vertices are used on characters only: 14 party models, 16 enemies, 23 field objects, the 4 models of `mdl\etc`, 1 story character and 3 weapons. Every such batch is skinned, and the material batch before it has bit 0x8 in its vertex format word. A position row holds four signed 16-bit integers. The header word 2 is the scale of the positions, and a coordinate is the integer divided by 4,096 (12 fraction bits) times this scale. The first vertex of `C3shion00` has y = 26,735, and 26,735 / 4,096 × 0.2307 = 1.51. With this rule the highest vertex of each of the 61 models with fixed-point batches lies exactly at the top of the model's bounding box (y = 1.694 in `C3shion00`). The normal rows hold unit vectors with 12 fraction bits and no scale: their length is 4,096 in all 223,948 normals. The fourth value of a position row is the texture coordinate u and that of a normal row v, both with 12 fraction bits. The VU1 programs convert all four values of both rows with `ITOF12` and scale only x, y and z of the position (see [pxy: Fixed-point vertices](../libraries/pxy.md#fixed-point-vertices)). Divided by 4,096 they spread like the u and v of the float batches of the characters: most lie between −0.5 and 0.5, with a peak at 0 and a smaller one at 1.0. A fixed-point batch has no restart flag. Each batch is one strip of `n` - 2 triangles, and with this rule the triangle counts of all models come out right.

The arrays after the first unpack lie at fixed distances in VU1 memory, every distance a multiple of `n`:

| VU1 address | Unpack format | Rows | Content |
| --- | --- | --- | --- |
| `2n + 1` | four bytes | `n` or 1 | Vertex colors r, g, b, a. One row when the whole batch has one color |
| `3n + 1` | four floats | `n` | Face vectors (235,388 batches) |
| `4n + 1` | two or four floats | `n` | Skin weights |
| `5n + 1` | four bytes | `n` | Joint references |

Header word 3 is the **vertex type**. Its lowest bit says that the color array has one row per vertex. The bits above it are the skin code: 0 for a rigid batch, 1 for one joint per vertex, 2 for two weights and 4 for four weights.

| Vertex type | Batches | Colors | Skinning |
| --- | --- | --- | --- |
| 0 | 106,221 | One color | Rigid |
| 1 | 592,561 | Per vertex | Rigid |
| 2 | 43,018 | One color | One joint |
| 3 | 78,508 | Per vertex | One joint |
| 4 | 26,962 | One color | Two weights |
| 5 | 17,569 | Per vertex | Two weights |
| 8 | 19,492 | One color | Four weights |
| 9 | 9,954 | Per vertex | Four weights |

The parser checked on every batch that the arrays present agree with the type: the color count with bit 0, the joint references with a skin code above 0, the weights with the skin codes 2 and 4, and no weights or joint references in rigid batches.

**Strips.** The vertices of a batch form triangle strips. In the two float forms a vertex whose v has the lowest bit set starts a new strip, so it and the vertex after it close no triangle. There are 1,808,980 such flags on the disc. With this rule for the float forms and one strip per fixed-point batch, the strips of all meshes give exactly the triangle count at +0xB4 of the header, in all 1,925 models. The disc holds 14,193,124 vertices and 8,786,594 triangles.

**Colors** are four bytes red, green, blue, alpha. `sym01.pxy` uses 0x80 on all four. The first mesh of `HAK_B09`, a cloud layer, has black (0, 0, 0, 0x80) on 29 of its 36 color rows and dark greys and blues on the others. `HAK_B09` has header flag 0x1, so the Map program draws it, and that program takes the vertex color times the multiply color of the model as the final color, without directional lights (see [pxy: The Map program](../libraries/pxy.md#the-map-program)). The colors of such a map are its baked light, and a black vertex is drawn black unless a point light reaches it. The lit programs of the other models multiply the vertex color by the sum of the lights.

The layout of a float batch with all arrays in VU1 memory is shown below. In the form without normals the rows from `n + 1` to `2n` are single floats with v.

```
address   0        header   0x8000+n | 0 or 3 | 0 or scale | type
          1        position 0        x  y  z  u
          ...
          n        position n-1
          n+1      normal 0          x  y  z  v (bit 0 = restart)
          ...
          2n       normal n-1
          2n+1     colors            r g b a       (n rows or 1 row)
          3n+1     face vectors      x  y  z  w
          4n+1     weights           w0 w1 [w2 w3] (skin code 2 or 4)
          5n+1     joint references  j0 j1 j2 j3   (skin code 1, 2 or 4)
```

### Skinning data

1,018 models have joints, and 3,410,668 vertices are skinned. A joint reference is a byte, four per vertex. A used reference is a multiple of 4, because it is the VU1 address offset of a matrix of four quadwords. An unused slot holds 0xFF. In every model with at most 0x40 joints each used reference divided by 4 is below the joint count.

| Joints per vertex | Vertices |
| --- | --- |
| 1 | 2,479,588 |
| 2 | 755,477 |
| 3 | 144,956 |
| 4 | 30,647 |

The weights of each of the 1,535,227 weighted vertices sum to 1. A typical vertex of `C3shion00` has the weights (0.95, 0.05) and the references 0x04 and 0x20, so it hangs on the matrices at offsets 4 and 32, the second and the ninth slot.

### Tracks

A model with header flag 0x4 has tracks: animated values that the library evaluates once per frame and sends to VU1, where they select texture frames, scroll texture windows or follow a point given by the caller. 1,130 models have 9,425 tracks, from 1 to 46 per model. The evaluation is described in [pxy: Animated values](../libraries/pxy.md#animated-values).

The track header at +0x74 is 16 bytes: a float weight, which is 0.2 in all 1,130 models, the track count, and eight zero bytes. The list at +0x78 holds one offset per track. Each track record is:

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| +0x00 | 4 | s32 | Number of keys |
| +0x04 | 4 | s32 | Start of the loop, in frames |
| +0x08 | 4 | s32 | End of the loop |
| +0x0C | 4 | | Zero in all tracks |
| +0x10 | 4 | s32 | The track's own clock, zero in the files |
| +0x14 | 4 | f32 | Value of a track without keys |
| +0x18 | 1 | s8 | Kind: how the result is rounded or wrapped |
| +0x19 | 1 | s8 | Mode: 1 when the value comes from the caller |
| +0x1A | 6 | | A byte from 0 to 250 at +0x1A, which no code reads, and five zero bytes |
| +0x20 | 16 × keys | f32[4] | Keys: time, value, incoming slope, outgoing slope |

The kind and mode pairs are (0, 0) in 3,417 tracks, (1, 0) in 2,758, (5, 0) in 2,412, (2, 0) in 358, (0, 1) in 240 and (1, 1) in 240. The 480 tracks with mode 1 take their value from the caller instead of the keys, 240 of them with kind 0 and 240 with kind 1. The first track of `C3shion00` is one of them. Most tracks have 2 keys (4,860). In 8,318 of the 9,425 tracks the first key sits at the loop start and the last at the loop end.

### The WAT chunk

The offset at +0xC0 points at a small chunk with the magic `WAT `. 776 models have one: 706 map models (first and second models), 44 loose models and 26 characters. In Episode III the chunk is optional, and 1,149 models have none.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| +0x00 | 4 | char[4] | `WAT ` |
| +0x04 | 4 | f32 | 1.0 in all 776 chunks |
| +0x08 | 4 | s32 | A count: 0 in 766 chunks, 1 in 10 |
| +0x0C | | | Further data. The chunk is 16 bytes long in 765 models, 12 in one, and longer in the 10 with count 1, such as `E3_REN12` and `E3_DOU04` |

When +0xC0 is nonzero the library runs the water update of the model, see [pxy: The pxy header](../libraries/pxy.md#the-pxy-header) and [Animation](../libraries/animation.md).

### The PAM chunk

The offset at +0xF8 and the size at +0xFC locate a chunk with the magic `PAM `, the **parts animation** of a map. 616 chunks exist, all in models that also carry a second model: in 296 field and battle maps and 12 loose event maps, each in the first and in the second model. In all 308 files the two chunks are byte-identical copies.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| +0x00 | 4 | char[4] | `PAM ` |
| +0x04 | 4 | f32 | Version: 1.1 in 578 chunks, 1.0 in 38 |
| +0x08 | 2 | s16 | Lower bound of the play range: 1 (386 chunks), 0 (192), -1 (22), 6 (16) |
| +0x0A | 2 | s16 | Upper bound of the play range |
| +0x0C | 4 | s32 | Number of records |
| +0x10 | | | The records |

Each record starts with a part matrix index (s32), a start time and an end time (two floats), followed by animation curves of 24 channels. The curve format is shared with the joint motions and is described in [Skeletons and motion](skeletons-and-motion.md). 416 chunks are 16-byte stubs with no records. The other 200 hold from 1 to 172 records, the most in `mdl\map\cf\E3_HAK08.map`. The first record's index is below the geometry count in 199 of the 200.

The actor code is the reader. When `XenoActorRebuildBuffers` builds an actor whose model carries a second model with geometry and a PAM chunk, it:

1. points the actor's parts matrices at the part matrices of the second model,
2. hands the PAM chunk of the first model to the motion package with `tiMRPackageSetPartsAnimData`, which stores it as `pamData`,
3. allocates 12 bytes of parts state per record and resets them with `xrgPartsResetStates`.

`XenoActorUpdateTree` keeps the motion running for an actor without a hierarchy when the second model has a PAM chunk. The play functions `xrgPartsAdvance` and `xrgPartsFindState` are in `src/main/TiPartsAnim.c`, and the bounds at +0x08 and +0x0A limit the first motion state. The parts animation is described in [Animation](../libraries/animation.md).

```mermaid
flowchart TD
    F["map file"] --> M1["first model<br/>+0xF8 PAM chunk"]
    F --> M2["second model<br/>part matrices, PAM copy"]
    M1 -->|"tiMRPackageSetPartsAnimData"| PK["motion package<br/>pamData"]
    M2 -->|"+0x68"| PMX["actor parts matrices"]
    PK --> AD["xrgPartsAdvance<br/>per record: index, start, end, curves"]
    AD --> PMX
    PMX --> DRAW["second model drawn<br/>with moved parts"]
```

### The CULL chunk

The offset at +0x100 and the size at +0x104 locate a chunk with the magic `CULL`. 44 models have one: the first and the second model of 22 maps. After the magic come the float 1.0 at +0x04 and the volume count at +0x08. In `mdl\map\cf\E3_ELS05_EV01.map` it is 1,776 bytes with the count 5. Its first volume has the position (20.41, 0, −52.36), the rotation (−0.349, 0, 1.571) and the scale (100, 100, 100), the next two are thin boxes with the scale (10, 100, 100). The second model of each of the 22 maps carries a byte-identical copy of the chunk of the first. The counts range from 1 to 7, and in all 44 chunks the size is exactly 16 + 0x160 × count. The chunk holds occlusion volumes, boxes that hide whatever lies behind them from the camera. `xglCullingMapLoad` in `src/main/face_point.c` reads it when a field map is set up (`src/main/stageState.c` passes the first model of the map, and the test scene `src/main/CullingTest.c` its own model). The load only runs when the header flags at +0x08 have bit 0x1 or 0x80 set. It copies the model name into the culling table and then each volume: the chunk has its volume count at +0x08 and the volumes from +0x10, 0x160 bytes each, with the position at +0x00, the rotation at +0x10 and the scale at +0x20 of a volume. The load adds a quarter turn (π/2) to the X rotation, halves the scale and swaps its y and z, and `xglCullingVolumeSetup` builds the volume matrix and its four corners. The table has room for 10 volumes.

While the culling table holds volumes, the model library tests the parts of a model with header flag 0x1 and of every second model (flags 0x8 and 0x80) against them: `xglCullingCheck` builds five planes from the camera and the corners of each volume (`setup_occlusion`), and a part whose bounding sphere centre lies inside those planes of one volume is not drawn (`nml_model_set.c`). The test is skipped while the flag `gCullingSuspended` is set. `xglCullingSuspend` sets that flag and so stops the test, while `xglCullingResume` and `xglCullingMapClear` clear it. `battleRequestRun` in `src/main/sb_vm.c` sets the flag before it runs the state block of the game and clears it afterwards, and the battle test init of `src/ov02/test.c` sets it too. The chunk of a second model is never read, because the map passes only its first model. In 6 models the chunk does not start on a 16-byte boundary, the only tables of the format that are not aligned.

### The second model of a file

310 models have a second model: 298 maps and the 12 loose event maps that also have PAM chunks. The offset at +0xD0 points at a full model header with its own tables, and the size of that header runs to the end of the file. Second models are never skinned. They have the flags 0x8 and 0x80, the same number of materials and layers as the first model, and their own geometry and parts. Their header field +0xD4 points at a table of one 0x40-byte matrix per geometry record, which is a byte-identical copy of their part matrices at +0x68 in all 310.

The library draws the second model right after the first one, with the first one as its parent so that it shares its light, see [pxy](../libraries/pxy.md). The parts animation moves the part matrices of the second model, and the second model holds the moving pieces of a map. The names of its geometry records say so: 348 of them start with `anim` (`anim_hashira2` in `HAK_B09`, `anim_hole`, `plate1` and `plate2` in `HAK_B11`, `anim_ring` in `MIK_B11`), and many others are doors (at least 781 names start with `door`) and lifts (`elv...`). The static scenery stays in the first model, with geometry names such as `MERGE0`, `garasu` and `yuka061`. 308 of the 310 first models that have a second model also carry the PAM chunk that animates it.

### A worked example: sym01.pxy

`mg1\com\ModelExt\sym01.pxy` is one of the smallest models on the disc, 4,400 bytes. It holds two textured boxes of 12 triangles each and two animated values. The header reads:

| Offset | Value | Meaning |
| --- | --- | --- |
| 0x00 | `pxy\0` | Magic |
| 0x04 | 0x3E19999A | Version 0.15 |
| 0x08 | 0x124 | Flags 0x4 (tracks), 0x20 and 0x100 |
| 0x0C | 0x1130 | 4,400 bytes, the file size |
| 0x10 | `sym01` | Name |
| 0x30 | 1 | One layer |
| 0x34, 0x60 | 2, 2 | Two geometry records |
| 0x38 | 2 | Two materials |
| 0x3C | 0xF90 | Mesh entries |
| 0x40, 0x48 | 0xFD0, 2 | Two parts |
| 0x4C, 0x50 | 0x710, 2 | Mesh data and two meshes |
| 0x54, 0x58 | 0x4B0, 0x4F0 | Part ranges and material table |
| 0x5C | 0 | No joints |
| 0x64, 0x70 | 0x690, 0x690 | Empty joint tables |
| 0x68 | 0x690 | Part matrices |
| 0x6C | 0x5B0 | Geometry records |
| 0x74, 0x78 | 0x1090, 0x1120 | Track header and track offsets |
| 0x80 | (0, 0, 0), 0.866 | Bounding sphere |
| 0x90, 0xA0 | (-0.5, -0.5, -0.5), (0.5, 0.5, 0.5) | Bounding box |
| 0xB4, 0xBC | 24, 24 | 24 triangles |

The tables follow one another without a gap: 0x4B0 ranges, 0x4F0 materials (2 × 0x60), 0x5B0 geometry (2 × 0x70), 0x690 part matrices (2 × 0x40), 0x710 mesh data (2 × 68 quadwords), 0xF90 mesh entries (2 × 0x20), 0xFD0 parts (2 × 0x60), 0x1090 track header, 0x10A0 and 0x10E0 the two tracks of two keys each, 0x1120 the track offsets, and 8 zero bytes to the end.

The two materials are `lambert2` and `lambert21`, both of type 10 and mode 3 with the texture window scales 1/64. Their texture numbers at +0x2A are 0 and 1. The geometry records are `sym01` and `sym011` without joint lists. The ranges hold one opaque part (from 0, count 1) and one translucent part (from 1, count 1).

Each mesh is one material batch and one vertex batch. The vertex batch of mesh 0 has the header (0x8018, 3, 0, 0): 24 vertices, the last batch of its mesh, float vertices, vertex type 0 (one color, rigid). Its first unpack writes 49 rows, the header, 24 positions and 24 normals, so it is the float form with normals. One color row (0x80, 0x80, 0x80, 0x80) follows at address 49. The first two positions are (0.3855, 0.3855, -0.3855) and (-0.3855, 0.3855, -0.3855), and their u values are 0 and 1/64. A texture of 16 pixels in a sheet of 1,024 pixels spans exactly 1/64. The 24 vertices form six strips of four, one per face, which is 12 triangles per cube and 24 for the model.

### A character example: C3shion00

The model section of `mdl\chr\pc\C3shion00.chr` is 228,384 bytes. Its header holds the flags 0x26 (skinned, tracks, 0x20), one layer, 55 materials, 20 geometry records, 70 joints, 23 meshes, 49 parts and 3,125 triangles (the second count at +0xBC is 3,803). The bounding box runs from (-0.504, 0.003, -0.156) to (0.504, 1.694, 0.171), so the model stands about 1.7 units tall with its feet at y = 0.

The tables lie at 0x4F0 (materials), 0x1990 (geometry), 0x2250 (joint base matrices, 70 × 0x40), 0x33D0 (default joints), 0x4550 (part matrices), 0x4A50 (mesh data), 0x36640 (mesh entries), 0x36920 (parts), 0x37B80 (track header) and 0x37C10 (track offsets). The opaque range holds parts 0 to 25 and the translucent range parts 26 to 48.

The materials are named after the pieces of the costume (`shion_acce00`, `shion_pant01`, `shion_tagu01`, `shion_hair00`), and their texture numbers 0 to 3 lead to the texture records with the same or nearly the same names in the texture set (`shion_pant01` against `shion_pant_01`). The first geometry record `C3shion00_face` has a joint list of 39 joints. The others (`C3shion00_matu`, `haier`, `haier10`) list three or four.

Because the model has more than 0x40 joints, each part uploads only the matrices of its geometry's list. Mesh 0 is the body: 8,125 quadwords of fixed-point batches of 30 vertices with four weights per vertex (vertex type 8). Its first material batch has the vertex format flag 0x8, a highlight color of (0.1, 0.085, 0.08) and the `TEX0` value 0x20071286_69343820, an 8-bit texture at block 0x3820 in a sheet of 1,024 by 512 pixels.

### A map example: HAK_B09

The battle map `mdl\map\bat\HAK_B09.map` shows the map features. Its model section is 446,288 bytes, with the flags 0x105, 23 materials, 12 geometry records, 163 meshes, 166 parts, 7,583 triangles and 16 tracks. It has no joints. The bounding sphere has a radius of 17,435 units around (-300.9, 57.2, -613.1).

At the end of the first model lie a WAT chunk of 16 bytes at 0x6B450, a PAM chunk of 0xE0 bytes at 0x6B460 and the second model at 0x6B540 with the flags 0x8C. The PAM chunk reads:

| Offset | Value | Meaning |
| --- | --- | --- |
| 0x6B460 | `PAM ` | Magic |
| 0x6B464 | 0x3F8CCCCD | Version 1.1 |
| 0x6B468 | 1, 125 | Play range from frame 1 to 125 |
| 0x6B46C | 1 | One record |
| 0x6B470 | 0 | Part matrix 0 |
| 0x6B474 | 999,999.0 | Start time |
| 0x6B478 | -999,999.0 | End time |
| 0x6B47C | | The curves of the record |

The start time above the end time occurs in 14 chunks. `xrgPartsAdvance` in `src/main/TiPartsAnim.c` adds the speed to the time of a record every frame and sends it back to the start time (or holds it at the end time, when bit 0x1 of the record state is set) as soon as it reaches the end time. With the end at −999,999 that happens after the first frame, and the time then stays at 999,999 for good. Such a record does not animate: its parts keep the values its curves give at that time. The map `HAK_B11` has a record from 1.0 to 3,701.

The first mesh of the map is drawn with material 21. Its material batch has the `TEX0` value 0x2007CE06_693438C0, an 8-bit texture at block 0x38C0 with its palette at block 0x3E70, and a `CLAMP` value that repeats a texture of 256 by 128 pixels. Its first vertex batch holds 24 vertices in the float form without normals, with vertex type 1: 25 rows of positions such as (-300.9, 8,657, 8,628), then 24 single floats of v at address 25, then 24 color rows at address 49.

### Statistics

| Quantity | Count |
| --- | --- |
| Model sections (files and containers) | 1,615 |
| Models, second models included | 1,925 |
| Second models | 310 |
| Materials | 89,948 |
| Geometry records | 32,066 |
| Meshes (mesh entries) | 81,562 |
| Parts | 87,834 |
| Joints | 31,030 |
| Skinned models | 1,018 |
| Models with more than 0x40 joints | 154 |
| Material batches | 247,335 |
| Vertex batches | 894,285 |
| Vertices | 14,193,124 |
| Triangles | 8,786,594 |
| Models with tracks | 1,130 |
| Tracks | 9,425 |
| WAT chunks | 776 |
| PAM chunks | 616 |
| CULL chunks | 44 |

The layer counts are 1 in 1,419 models, 2 in 446, 3 in 41, 4 and 5 in 6 each, 6 in 4 and 8 in 3. Layers above one occur in 498 map models, second models included, and in 8 characters and objects.

The model kinds differ in what they use, as the table of first models per directory shows.

| Directory | Models | Triangles | Skinned | With tracks | With WAT | Vertex forms |
| --- | --- | --- | --- | --- | --- | --- |
| `mdl\chr\pc` | 95 | 472,973 | 95 | 48 | 0 | Float with normals, fixed-point in 14 |
| `mdl\chr\npc` | 91 | 364,272 | 91 | 67 | 0 | Float with normals, fixed-point in 1 |
| `mdl\chr\cfn` | 73 | 113,719 | 73 | 67 | 17 | Float with normals |
| `mdl\chr\cit` | 92 | 133,341 | 92 | 8 | 1 | Float with normals |
| `mdl\ene` | 149 | 404,010 | 149 | 76 | 3 | Float with normals, fixed-point in 16 |
| `mdl\obj` | 374 | 495,682 | 336 | 125 | 5 | All three |
| `mdl\rob\pcr` | 12 | 52,267 | 12 | 1 | 0 | Float with normals |
| `mdl\rob\npr` | 29 | 154,160 | 29 | 20 | 0 | Float with normals |
| `mdl\etc` | 4 | 13,323 | 4 | 0 | 0 | Fixed-point |
| `mdl\wpn` | 133 | 32,365 | 133 | 5 | 0 | Float with normals, fixed-point in 3 |
| `mdl\map\bat` | 70 | 446,070 | 0 | 57 | 70 | Both float forms |
| `mdl\map\cf` | 385 | 5,133,596 | 1 | 320 | 338 | Both float forms |
| `mdl\map\ev` | 21 | 178,508 | 0 | 16 | 21 | Both float forms |
| `mg1\com\ModelExt` | 55 | 5,518 | 0 | 19 | 8 | Both float forms |
| `mnu`, `mnu\pse`, with `umn.bin` and `skillbg.bin` | 6 | 2,566 | 0 | 3 | 3 | Both float forms |
| `mdl\pac\items.chp` | 24 | 764 | 1 | 2 | 0 | Float with normals |
| Loose `C3virhelm00`, `E3obj042` | 2 | 4,025 | 2 | 1 | 0 | Float with normals |

The first models of the field maps alone hold 58 percent of all triangles.

## TXY texture sets

### Who loads a texture set

A texture set is attached to the next model with `nmlModelSetTexture(txy)` before the model is submitted. The library uploads the set of a part's layer just before the part is drawn, and it skips the upload when the same set and layer are already in video memory. `nmlPacketTextureTrans(block, layer, base)` in `src/main/pxy_packet_state.c` finds the set through the offset table of the header and adds, for each upload record from the last to the first, a GIF block that sets `BITBLTBUF`, `TRXPOS`, `TRXREG` and `TRXDIR` for an image transfer, and a VIF `REF` tag that points at the pixel data in the loaded file. The destination is the texture base of the render state plus the block offset of the record, with a buffer width of 512 pixels in the 32-bit format. The upload path is described in [pxy: Texture upload](../libraries/pxy.md#texture-upload).

### Layout

A texture set starts with a 0x90-byte header. The sets follow it, each with its own header, upload records and texture records, and the pixel data of all uploads comes last. The layout was checked on all 1,615 texture sets: 82 loose `.txy` files and the txy sections of 919 `.chr` files, 133 `.wpn` files, 455 `.map` files, 2 `.bin` files and the 24 entries of `items.chp`.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0x00 | 4 | char[4] | `txy\0` |
| 0x04 | 4 | s32 | Number of sets, one per layer of the model |
| 0x08 | 4 | u32 | Size in bytes, equal to the length of the file or section in all 1,615 |
| 0x0C | 4 | u32 | Flags, 0 in all. Bit 31 would mark a scrambled set |
| 0x10 | 0x80 | s32[32] | Offset of each set. Unused slots are zero |
| 0x90 | | | The first set, at 0x90 in every file with a set |

The include file declares the header as `TxyBlock` with eight set offsets. The files reserve room for 32, and no file has more than eight sets.

| Sets | Files |
| --- | --- |
| 0 | 1 |
| 1 | 1,336 |
| 2 | 240 |
| 3 | 23 |
| 4 | 5 |
| 5 | 5 |
| 6 | 3 |
| 8 | 2 |

```mermaid
flowchart TD
    H["header 0x90<br/>magic, set count, size, flags<br/>32 set offsets"] --> S0["set 0 at 0x90"]
    H --> S1["set 1"]
    S0 --> SH["set header 0x20"]
    SH --> UR["8 upload slots of 0x20<br/>from +0x20"]
    SH --> TR["texture records of 0x60<br/>from +0x120"]
    UR --> PD["pixel data<br/>VIF and GIF tags, 32-bit pixels"]
```

### Set headers

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| +0x00 | 16 | s32[4] | (64, 16, 512, 128) in all 1,964 sets |
| +0x10 | 4 | | Zero |
| +0x14 | 4 | s32 | Number of upload records, 1 to 8 |
| +0x18 | 4 | s32 | Number of texture records |
| +0x1C | 4 | | Zero |
| +0x20 | 0x100 | | Eight upload record slots of 0x20 bytes. Unused slots are zero |
| +0x120 | 0x60 × count | | Texture records |

The four constants at the start of each set have no known reader. The upload counts per set are 4 (775 sets), 8 (633), 1 (293), 2 (154), 3 (42), 5 (25), 6 (23) and 7 (19).

### Upload records

An upload record describes one band of pixels that goes into video memory. The disc has 9,287 of them.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| +0x00 | 4 | s32 | Offset of the pixel data from the start of the texture set. A multiple of 16 |
| +0x04 | 4 | u32 | Destination block offset from the start of the texture area: 0x100 × the index of the record |
| +0x08 | 4 | s32 | Width in 32-bit pixels |
| +0x0C | 4 | s32 | Height in pixels |
| +0x10 | 4 | | Zero |
| +0x14 | 4 | s32 | Length of the data in quadwords: width × height / 4 + 2 |
| +0x18 | 4 | s32 | Width / 8 |
| +0x1C | 4 | s32 | Height / 8 |

A block offset of 0x100 is 0x100 GS blocks of 256 bytes, 64 KiB, which is a band of 512 by 32 pixels of 32 bits. So upload `i` always fills band `i` of a texture area 512 pixels wide, and eight uploads fill 512 by 256 pixels, the whole 512 KiB of the texture area described in [Rendering](../architecture/rendering.md). Most bands are 32 pixels high and 512 (3,605 records), 128 (1,804), 256 (1,434) or 384 (829) pixels wide. A band that is not full is cut short on the right.

The pixel data of each upload starts with three VIF `NOP` words and a VIF `DIRECT` word for the remaining quadwords, then a GIF tag in the image mode with the end-of-packet bit, then the pixels. The data of the last upload ends exactly at the end of the texture set, in all 1,615.

### Texture records

A texture record describes one texture inside the uploaded area. There are 115,542 of them. The game code does not read them: the model carries the same addresses in its material batches. They are the index of the set, and they give each texture a name, such as `shion_hair00` or `icon001`.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| +0x00 | 4 | s32 | Texture base block, relative to the first block of the texture area |
| +0x04 | 4 | s32 | Pixel format as a GS number: 19 (8-bit indexed) in 77,493 records, 20 (4-bit indexed) in 37,309, 0 (32-bit) in 740 |
| +0x08 | 4 | s32 | Width in pixels |
| +0x0C | 4 | s32 | Height in pixels |
| +0x10 | 4 | s32 | x position of the texture in the sheet, in pixels of its own format |
| +0x14 | 4 | s32 | y position in the sheet |
| +0x18 | 4 | s32 | Palette base block, relative to the first block of the texture area |
| +0x1C | 4 | s32 | 0 or 1. 1 in 9,117 records, for example on the four first textures of `C3shion00` |
| +0x20 | 4 | s32 | x position of the palette in the uploaded area, in 32-bit pixels |
| +0x24 | 4 | s32 | y position of the palette |
| +0x28 | 4 | s32 | 0 or 1. 1 in 15,808 records |
| +0x2C | 4 | s32 | Width of the sheet in pixels of the texture's format: 1,024 for all indexed textures, 512 for all 32-bit textures |
| +0x30 | 4 | s32 | Set index |
| +0x34 | 4 | s32 | Mipmap level: 0 for a plain texture, -1 for the base picture of a mipmapped texture, 1 and up for the smaller levels |
| +0x38 | 8 | | Zero in all records |
| +0x40 | 0x20 | char[0x20] | Name of the texture, zero filled |

In the 278 files with more than one set, the texture record tables of all sets are byte-identical. So the records of a set describe the textures of every layer, and the set index at +0x30 says where a texture really is. That is why the set index differs from the number of the set that holds the record in 42,725 records. 431 records of mipmap chains carry the set index -1.

The most common sizes are 64 by 64 (20,808 records), 32 by 32 (16,041), 128 by 128 (7,979), 64 by 32 (7,214) and 16 by 16 (7,076). The largest textures are 512 by 512 pixels (379 records).

### How a model finds its texels

The `TEX0` value of a material batch holds absolute block addresses. In all 247,335 material batches of the disc the texture base is 0x3800 or above. Block 0x3800 is the first block of the texture area for the screen mode the game uses (see [Rendering](../architecture/rendering.md)), so a model only works with the texture area at that address.

The link between a model and its texture set is:

- `TEX0` texture base = 0x3800 + the base block of a texture record,
- `TEX0` palette base = 0x3800 + the palette block of that record, for the indexed formats,
- `TEX0` pixel format = the format of the record.

The cross-check ran over all 1,615 pairs of a model section and its texture set. Every one of the 245,352 material batches with the texture flag 0x4 found a texture record with these three values. The 1,983 batches without the flag all carry the same `TEX0` value 0x0007000000003800: base and palette at block 0x3800, the 32-bit format, a size of 1 by 1 pixel and no alpha from the texture. These are the untextured materials.

The `TEX0` value always declares the whole sheet: buffer width 16 and 1,024 by 512 pixels for 8-bit textures (184,083 batches), 1,024 by 1,024 for 4-bit textures (57,449), and buffer width 8 with 512 by 256 for 32-bit textures (3,820). The texture is the corner of that sheet that starts at its base block. Three things keep the drawing inside the real texture:

- the texture coordinates of the vertices are already scaled to the sheet,
- the texture window of the material holds the scales width / sheet width and height / sheet height,
- the `CLAMP` register holds the rectangle of the texture.

The `CLAMP` value uses the region modes of the GS. A texture that repeats has region repeat with the mask width - 1: this holds in 192,649 of the 192,724 repeating batches linked to a record. A texture that does not repeat has region clamp with the limits 0 and width - 1, in 52,531 of 52,628 linked batches.

The texture number at +0x2A of the material record is the index of the texture record with the same addresses in only 34,458 of the 245,352 textured batches. The block addresses are what binds the two halves.

```mermaid
flowchart LR
    subgraph PXY["model: material batch"]
        T0["TEX0<br/>TBP0 = 0x3800 + b<br/>CBP = 0x3800 + c<br/>PSM = format"]
        CL["CLAMP<br/>rectangle w x h"]
    end
    subgraph TXY["texture set of the part's layer"]
        TR["texture record<br/>base block b, palette block c,<br/>format, w, h, name"]
        UR["upload records<br/>bands of 512 x 32 pixels<br/>at blocks 0, 0x100, 0x200 ..."]
    end
    subgraph GS["GS texture area from block 0x3800"]
        TX["texels at block b"]
        PA["palette at block c"]
    end
    UR -->|"nmlPacketTextureTrans"| TX
    UR --> PA
    T0 -.->|"same addresses"| TR
    T0 -->|"reads"| TX
    T0 -->|"reads"| PA
    CL -->|"limits the read to"| TX
```

### Pixel formats, palettes and mipmaps

Every upload is in the 32-bit format, whatever the format of the textures. The file holds the bytes of video memory as they must lie there, cut into bands of 32-bit pixels. An 8-bit or 4-bit texture is then read from the same memory with its own format. This works because a GS page holds the same 8,192 bytes in every format: one page is 64 by 32 pixels of 32 bits, 128 by 64 pixels of 8 bits or 128 by 128 pixels of 4 bits. Inside a page the GS orders the blocks and the bytes differently for each format, so the pixels of an upload look scrambled when they are viewed as a 32-bit picture. To get a texture out of the file, a tool has to copy the bands into a model of GS memory block by block and read the texture back with the block and column order of its own format.

The cross-check also placed the base block and the palette block of every texture record of the first sets that names a set into the bands. 144,754 of 145,200 blocks lie in a band that the set uploads. The 446 others all belong to mipmap levels 1 to 5.

An 8-bit texture has a palette of 256 colors, stored as 16 by 16 pixels of 32 bits, four blocks. A 4-bit texture has 16 colors in 8 by 2 pixels inside one block. In `sym01.txy` the 4-bit palette of `g00` lies at x 8 of the first band, in block 1, right beside the texels in block 0. The palette format field of `TEX0` is 0 (32-bit colors) in all but 3,818 batches, where it reads 1. All 3,818 are batches whose texture is itself 32-bit (pixel format 0), which use no palette, so the GS ignores the field there. 1,985 further batches with 32-bit textures have 0 in it. Every 8-bit and 4-bit texture has 0.

A mipmapped texture is stored as several texture records: the base picture with level -1 and the smaller pictures with levels 1, 2, 3 and up. The disc has 2,899 base records and 2,899, 2,795, 2,414, 349, 94 and 9 records of levels 1 to 6. The material batch of such a texture has the extra register rows `MIPTBP1_1` and `MIPTBP2_1` with the block addresses of the levels and a `TEX1` value with the level count.

A texture animation needs no special record. Its frames are ordinary textures of the set, and the frame list of the material batch holds one `TEX0` value per frame.

### A worked example: sym01.txy

`mg1\com\ModelExt\sym01.txy` is the texture set of the model above, 1,168 bytes.

| Offset | Value | Meaning |
| --- | --- | --- |
| 0x00 | `txy\0` | Magic |
| 0x04 | 1 | One set |
| 0x08 | 0x490 | 1,168 bytes |
| 0x0C | 0 | Flags |
| 0x10 | 0x90 | Offset of set 0 |
| 0x90 | 64, 16, 512, 128 | The set constants |
| 0xA4 | 1 | One upload |
| 0xA8 | 2 | Two texture records |
| 0xB0 | 0x270, 0, 16, 8, 0, 34, 2, 1 | Upload 0: data at 0x270, band 0, 16 by 8 pixels, 34 quadwords |
| 0x1B0 | | Texture record 0, `g00` |
| 0x210 | | Texture record 1, `g00` |
| 0x270 | | VIF `NOP` × 3, `DIRECT` 33, GIF image tag, 512 bytes of pixels to the end at 0x490 |

The upload is 16 by 8 pixels of 32 bits, two GS blocks of 8 by 8. Both records describe the 4-bit texture `g00`: base block 0, format 20, 16 by 16 pixels at (0, 0), palette block 1 at x 8, sheet width 1,024, set 0, level 0. They differ only in the flag at +0x28 (0 and 1). The material batches of both meshes of `sym01.pxy` carry `TEX0` with the base 0x3800 and the palette 0x3801, which is 0x3800 plus the blocks of this record.

### Statistics of the texture sets

| Quantity | Count |
| --- | --- |
| Texture sets (files and sections) | 1,615 |
| Sets | 1,964 |
| Upload records | 9,287 |
| Texture records | 115,542 |
| 8-bit textures | 77,493 |
| 4-bit textures | 37,309 |
| 32-bit textures | 740 |
| Mipmap base records | 2,899 |
| Records flagged at +0x1C | 9,117 |
| Records flagged at +0x28 | 15,808 |

## XTX picture sheets

### XTX layout

A `.xtx` file is a list of 32-bit images ready for upload into the texture area, with no model behind them. All 375 files on the disc were checked, and every one of them holds exactly one image.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0x00 | 4 | char[4] | `XTX\0` |
| 0x04 | 4 | u32 | Size of the file in bytes, equal to its length in all 375 |
| 0x08 | 4 | s32 | Number of images, 1 in all files |
| 0x0C | 4 | u32 | Offset of the image table, 0x10 in all files |
| 0x10 | 20 × count | | Image entries |

Each image entry is 20 bytes.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| +0x00 | 4 | u32 | Width in the low 16 bits, buffer width in units of 64 pixels in the high 16 bits |
| +0x04 | 4 | u32 | Height |
| +0x08 | 4 | u32 | Offset of the image in the texture area, 0 in all files |
| +0x0C | 4 | u32 | Length of the data in quadwords: width × height / 4 + 2 |
| +0x10 | 4 | u32 | Offset of the data from the start of the file, 0x30 in all files |

The data has the same form as an upload of a texture set: three VIF `NOP` words and a VIF `DIRECT` word, a GIF tag in the image mode, then the pixels in 32-bit RGBA. The data ends at the end of the file.

`xglPacketTextureTrans(set)` in `src/main/Packet.c` uploads every image of such a file. It writes a `BITBLTBUF` value with the destination block computed from the texture base and the offset at +0x08, and the buffer width from the high half of +0x00, or `(width + 63) / 64` when that half is zero. The pixel data is not copied: the packet points into the loaded file with a VIF `REF` tag, so the file must stay in memory until the frame is drawn. The function is described in [Rendering](../architecture/rendering.md), and its callers include the font module, the title screen, the battle sprites and the face drawing.

The buffer width stored in the files is 4 for all portraits and 8 for all other sheets, whatever the width of the image.

| Directory | Files | Width × height | Buffer width |
| --- | --- | --- | --- |
| `kao` | 367 | 160 × 160 | 4 |
| `mnu\us` (`window0` to `window2`) | 3 | 512 × 128 | 8 |
| `mnu\us` (`titleobj`) | 1 | 72 × 128 | 8 |
| `mnu` (`ctrl`) | 1 | 128 × 128 | 8 |
| `mnu` (`itemcap`) | 1 | 320 × 256 | 8 |
| `mnu` (`segcap`) | 1 | 246 × 128 | 8 |
| `mg1\us` (`Picture`) | 1 | 256 × 128 | 8 |

```mermaid
flowchart LR
    F["XTX file<br/>header 0x10"] --> E["image entry 20 bytes<br/>width, buffer width, height,<br/>offset, quadwords, data offset"]
    E --> D["data at 0x30<br/>VIF NOP x3, DIRECT<br/>GIF image tag<br/>32-bit pixels"]
    D -->|"xglPacketTextureTrans<br/>VIF REF"| GS["GS texture area"]
```

### Face portraits

The 367 files of `kao` (Japanese for face) are the portraits shown with the dialogue. Each is 102,480 bytes: the 0x30 bytes of header, entry and tags, and 160 by 160 pixels of 32 bits. The alpha bytes of the pixels vary, so the portraits carry their own transparency.

The file names are a character name with a number, an underscore and a three-letter suffix, for example `shion01_nol`, `kebin08_sal` or `virgil02_jol`. There are 96 different character and number parts, from `marglis01` with 14 portraits and `virgil02` with 12 down to characters with one. The suffixes are:

| Suffix | Files | Suffix | Files |
| --- | --- | --- | --- |
| `nol` | 89 | `apl` | 7 |
| `sal` | 48 | `nor` | 3 |
| `jol` | 39 | `sar` | 3 |
| `anl` | 38 | `anr`, `arr`, `sur`, `thr` | 2 each |
| `sul` | 38 | `awr` | 1 |
| `arl` | 34 | `fal` | 1 |
| `awl` | 32 | `jor` | 1 |
| `thl` | 25 | | |

The last letter is `l` in 351 names and `r` in 16. The first two letters name the expression. The five portraits of `shion01` show it: `no` is the neutral face, the most common one, `jo` a smile, `sa` a lowered, sad look, `su` an open mouth of surprise and `an` a frown. The last letter does not give the side the face looks to. Each of the 16 `r` portraits has an `l` twin with the same expression that looks the same way, and the two differ only in details: in `virgil02` the plaster sits on the other cheek, in `virgil04_arr` the burn scars are on the other side of the face, and the scar of `marglis01` is fainter. No `r` portrait has a key (see below), so the game never shows them.

The portraits are reached by the key table 0x020A0000 in `src/main/xc_decode.c`, whose path pattern is `kao\NAME.xtx`. The table lists 350 names. It names 347 of the 367 files on the disc. The other 20 files have no key: all 16 files whose suffix ends in `r` (seven of `marglis01`, six of `virgil02`, one of `virgil03` and two of `virgil04`), and `allen04_nol`, `kebin02_anl`, `mathews02_nol` and `yuriev02_nol`. Three names of the table have no file: `yuri02_sal`, `allen02_apl` and `doctus02_arl`. How the event scripts choose a face and how it is drawn are described in [Events](../scripting/events.md) and [Menus and windows](../libraries/ui-windows.md).

### Menu sheets

The eight other sheets belong to the menus and the minigame.

| File | Size | Used by |
| --- | --- | --- |
| `mnu\us\window0.xtx` | 512 × 128 | `gMenuAtlasBuffer`, the window and font picture, see [Fonts and text](../libraries/fonts-and-text.md) |
| `mnu\us\window1.xtx`, `window2.xtx` | 512 × 128 | The other window pictures of key 0x09000000 |
| `mnu\us\titleobj.xtx` | 72 × 128 | The pictures of the title menu, see [Title and boot](../game/title-and-boot.md) |
| `mnu\ctrl.xtx` | 128 × 128 | The controller guide that the loading screen preloads, see [Files and resources](../architecture/files-and-resources.md) |
| `mnu\itemcap.xtx` | 320 × 256 | Key 0x09010000, by its name the item captions |
| `mnu\segcap.xtx` | 246 × 128 | Key 0x09010000, by its name the segment captions |
| `mg1\us\Picture.xtx` | 256 × 128 | The font picture of the minigame, see [HaKox](../game/minigames/hakox.md) |

The `us` directories hold the files of the North American release. The code replaces the language part of the path with the language code of the console.

## TIM2 pictures

The four `.tm2` files are standard TIM2 pictures of the Sony format, each with one picture in 32-bit RGBA and no palette. All four were checked.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0x00 | 4 | char[4] | `TIM2` |
| 0x04 | 1 | u8 | Format version, 4 |
| 0x05 | 1 | u8 | Alignment, 0 (16 bytes) |
| 0x06 | 2 | u16 | Number of pictures, 1 |
| 0x08 | 8 | | Zero |
| 0x10 | 4 | u32 | Total size of the picture, header included |
| 0x14 | 4 | u32 | Palette size, 0 |
| 0x18 | 4 | u32 | Image size in bytes |
| 0x1C | 2 | u16 | Picture header size, 0x30 |
| 0x1E | 2 | u16 | Palette colors, 0 |
| 0x20 | 1 | u8 | Picture format, 0 |
| 0x21 | 1 | u8 | Number of mipmap levels, 1 |
| 0x22 | 1 | u8 | Palette type, 0 |
| 0x23 | 1 | u8 | Image type, 3 (32-bit RGBA) |
| 0x24 | 2 | u16 | Width |
| 0x26 | 2 | u16 | Height |
| 0x28 | 8 | u64 | `GsTex0` value |
| 0x30 | 8 | u64 | `GsTex1` value |
| 0x38 | 8 | u32[2] | `GsRegs` and `GsTexClut` |
| 0x40 | | | The pixels, width × height × 4 bytes, to the end of the file |

| File | Size | Width × height |
| --- | --- | --- |
| `mnu\pse\haikei.tm2` | 917,568 | 512 × 448 |
| `mnu\pse\us\logo_ep1.tm2` | 49,024 | 136 × 90 |
| `mnu\pse\us\logo_ep2.tm2` | 49,024 | 136 × 90 |
| `mnu\pse\us\logo_pp.tm2` | 46,144 | 128 × 90 |

`src/main/NarrEv.c` holds the names `logo_ep1.tm2`, `logo_ep2.tm2`, `logo_act.tm2`, `logo_pp.tm2` and `logo_test.tm2`, one per episode summary. The summary loads the logo of its entry from the language directory and frees it when it ends. `logo_act.tm2` and `logo_test.tm2` are not on the disc, and their summaries are never started. The same file sets its picture size to 512 by 448, the size of `haikei.tm2`. The summaries are described in [Cutscenes](../scripting/cutscenes.md).

## Unknown fields

| Format | Field | What is known |
| --- | --- | --- |
| pxy header | +0xBC | A count, at least the triangle count in all 1,925 models and equal to it in 591 |
| pxy header | +0xD4 | Only in second models: a copy of the part matrices. No reader found |
| pxy header | flags 0x20, 0x100, 0x1000000, 0x2000000 | Counts and the kinds of model that use them, see [Model flags](#model-flags) |
| Material record | +0x20 flags, +0x28, +0x29, +0x30 | Value counts only. No code of the game reads the material records |
| Material record | +0x2C mode | Mode 3 exactly on type 10, mode 2 exactly on the materials with 0 at +0x38 |
| Geometry record | +0x20 flags | Value counts only |
| Mesh entry | +0x0C | Equal to the entry's index in 78,323 of 81,562 entries |
| Part | +0x14, +0x1C, +0x50 to +0x5F | The library reads +0x14 and +0x1C (see [pxy](../libraries/pxy.md)). +0x50 not examined |
| Material batch | Register byte of the second `TEX0` row | 1 to 8 in 3,428 seven-row batches |
| Material batch | Fourth word of the register rows | Small numbers, 1 to 4 in the samples |
| Material batch | Flags at word 0 of `r + 1` other than 0x4, 0x8, 0x40 and 0x800 | Counts only. Read only by the VU1 programs |
| Material batch | Bits 0x1 and 0x2 of the vertex format word | 1,992 and 8 batches |
| Material batch | Frame list header (26, 79) | 228 batches of 97 quadwords |
| Track record | +0x1A | A byte from 0 to 250, not read by the library |
| WAT chunk | Everything after +0x08 | 10 chunks carry a count of 1 and more data |
| txy set header | (64, 16, 512, 128) | Constant in all sets, no reader found |
| Texture record | +0x1C, +0x28 | 0 or 1, counts only |
| Texture record | Set index -1 | 431 records of mipmap chains |
| `kao` | The last letter of the suffix | `l` in the portraits the game uses, `r` in 16 unused variants with small changes |

## Source files

| File | What it holds for these formats |
| --- | --- |
| `include/main/nml_model_set.h` | `PxyModelHeader`, `PxyPart`, `PxyDrawPartRange`, `PxyTableEntry`, `TxyBlock` and the draw packet |
| `src/main/nml_model_set.c` | `pxySubmitModel`, `pxyUnscrambleHeader`, `nmlModelSetTexture` and the model state that points into a model |
| `src/main/pxy_packet_state.c` | `nmlPacketTextureTrans`, `PxyTextureRecord`, `PxyTextureSet` and `pxyPacketUploadBoneMatrices` |
| `src/main/xenoActor.c` | `XenoActorRebuildBuffers` and `XenoActorUpdateTree`, which read the joint count, the second model and the PAM chunk |
| `src/main/actorGroundShadow.c` | `itemLinksLoadFromChr`, the reader of the `.chr` section table |
| `src/main/XenoActorEvent_ReadItem.c` | `xevResourceFileLoad`, which picks `.pxy` and `.txy`, `.wpn` or `.chr` by the file name |
| `src/main/xc_decode.c`, `include/main/xc_decode.h` | `xcLocatePayload`, `XcPayloadLinks` and the key tables of the containers and portraits |
| `src/main/menuBackground.c` | `menuBgLoadSections`, the reader of `mnu\umn.bin` |
| `src/main/TiPartsAnim.c`, `include/main/TiMRPackage.h`, `src/main/TiMRPackage.c` | The parts animation that plays the PAM chunk, `TiPamData` and `tiMRPackageSetPartsAnimData` |
| `src/main/Packet.c` | `xglPacketTextureTrans`, the uploader of `.xtx` images |
| `src/main/NarrEv.c` | The names of the `.tm2` logos and the picture size of the episode summaries |
| `src/main/characterResourceTable.c` | The name strings of the key tables, among them `items.chp` and the portrait names |
| `src/main/gameLoopRuntime.c`, `src/main/stageState.c` | The loading of `items.chp` into its pool block (`residentFileRequest`, `memoryBanksReserve`) and the lookup of its entries (`residentFilePartGet`) |
| `src/main/face_point.c` | The reader of the CULL chunk (`xglCullingMapLoad`) and the occlusion test of the model library (`xglCullingCheck`) |
