# The sv layer: effect drawing, image lists, depth sorting and effect lights

The **sv layer** is the drawing back end of the visual effect system. An effect
is a set of animated lines, and every line owns up to 256 points. A point is
drawn as a textured quad (a sprite), as a polygon clipped on the EE, or as a
small model of the model library. The sv layer turns the points of all running
effects into VU1 packets once per frame. It also keeps the **image lists**, the
catalogues of the textures, palettes, models and scripts of the effect files
that are in memory, and it uploads those textures to video memory when a pass
needs them.

The layer draws in five passes. One pass submits the effect models to the model
library before the models of the frame are flushed. Four passes run later, as
final packet callbacks of the render step: the effect scene pass that adds
glowing sprites to the glow page, the ordinary sprite pass, a pass for sprites
placed in screen space, and a forced variant of that last pass. Inside a pass,
whole effect records are ordered by depth, and a record can ask for its sprites
to be sorted one by one into depth buckets.

Two smaller subjects live in the same code. The effect system keeps its own
light sets next to the draw code, and the light that reaches an effect model is
built here from the colour of the item. The file `src/main/sv_scene_flags.c`
holds the two scene words of the layer, `svSceneFlags` and
`svEffectSceneFlag`, and a log dump of a light set. The effect system itself
(effect keys, files, scripts, records, lines and points) is described in
[sef, the visual effect system](sef.md) and
[sef effects: simulation and drawing](sef-drawing.md).

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/main/sv_get_image_item.c` | The whole sv layer: the effect light sets, the depth buckets, the draw list and its VU1 runs, the view frame and draw state uploads, the image lists (chunk analysis, registration, video memory placement, texture upload), the culling and depth sort of effect records, the record builders for sprites, the polygon clipper, the model submission of effect models, and the five pass entry points |
| `src/main/sv_scene_flags.c` | The scene flag word `svSceneFlags` with its set, clear and toggle functions, the effect scene word `svEffectSceneFlag`, and `lightSetLogDump`, which walks a light set with the labels `sDir`, `sCol`, `sSha`, `sPntP` and `sPntC` |
| `include/main/sv_get_image_item.h` | `DrawList`, `DrawListEntry`, `DrawStatePacket`, `SvTypeList`, `SvTypeListEntry` and `XglLightSet`, shared with the effect, sequence and model code |

The name `sv_get_image_item.c` comes from one small lookup function,
`svGetImageListItem`. The file holds the complete drawing layer of the effect
system, of which that lookup is a minor part. The small accessor file
`src/main/draw_list.c`, which lets other files append quadwords to the same draw
list, is described in [Rendering](../architecture/rendering.md). The general
path of a frame from packet buffers to the screen is described there too.

Several neighbours call into the layer or are called by it:

| Neighbour | Relation |
| --- | --- |
| [sef](sef.md) (`src/main/srs.c`, `src/main/sefSystemReset.c`) | Loads effect files and registers them as image lists, sets the scene mode and the scene flag |
| [sef drawing](sef-drawing.md) (`src/main/seft.c`, `src/main/sefGeometry.c`, `src/main/sefRibbon.c`) | Owns the records, lines, points and draw tallies that this layer reads, installs the pass callbacks, draws ribbons and effect groups between the records |
| [sdv](sdv.md) (`src/main/sdv.c`, `src/main/sdvFlare.c`, `src/main/sdvFlareTable.c`) | Draws its strips ("alters") and flare blocks inside the passes of this layer, using its view and state helpers |
| [The model library](pxy.md) | Receives the effect models, with their light, blend, fog and sort settings |
| [xgl](xgl.md) | Gives the active camera, the packet buffer and the render state block |

## The passes of a frame

The effect system draws every frame in a fixed order. The render step
`xglRenderMove` (`src/main/xgl_render.c`) calls `sefDrawEffectRecords3D` first.
That function calls `svDrawEffectRecords3D`, which submits the effect models to
the model library. `pxyFlush` follows and draws all models of the frame,
including the effect models. Later in the same step, `xglRenderFinalPacket`
calls the 21 final packet callbacks of the render state block
`gRenderStateBlock`. Four of them belong to the effect system.
`sefInstallDrawCallbacks` (`src/main/seft.c`) writes them every frame from
`sefFrameUpdate`.

| Order | Slot of `gRenderStateBlock` | Callback | sv entry point | `_draw3D` | What it draws |
| --- | --- | --- | --- | --- | --- |
| 1 | (direct call) | `sefDrawEffectRecords3D` | `svDrawEffectRecords3D` | 2 | The model points (part kind 6) of every record, submitted to the model library |
| 2 | +0x20, callback 1 | `sefDrawGlowPageSprites` | `svDrawSceneEffects` | 0 | The sprites of lines with mode flag 0x4000, into the work page that the glow pass uses |
| 3 | +0x2C, callback 4 | `sefDrawEffect2D` | `svDrawScene2D` | 0 | All other sprites and polygons of the records, the strips of the sequence driver, line effects and flare blocks |
| 4 | +0x3C, callback 8 | `sefDrawEffect3DCallback` | `svDrawSceneSprites` | 1 | The sprites of lines of item kind 8, placed in screen space |
| 5 | +0x5C, callback 16 | `sefDrawEffect3DFlagged` | `svDrawSceneSprites` with `sefDraw3DForced` set | 1 | Only the kind 8 sprites of records whose owner key is 0x1006402A. Installed only when the camera select field is 1 |

The variable `_draw3D` tells all shared functions which pass is running. The
source gives its values the names below.

| Value | Name | Meaning |
| --- | --- | --- |
| 0 | `SV_RENDER_2D` | Sprites and polygons in world space, drawn through the draw list |
| 1 | `SV_RENDER_2D_SPRITE` | Sprites of item kind 8, drawn through the draw list with a fixed screen transform |
| 2 | `SV_RENDER_3D_MODEL` | Model points, handed to the model library. The draw list is not used |

`svDrawSceneSprites` draws flat screen-space sprites (mode 1). The callback
`sefDrawGlowPageSprites` draws ordinary sprites into the glow page (mode 0).
Only `svDrawEffectRecords3D` deals with 3D models.

The sequence below shows one frame. The callbacks of other systems that run
between the effect callbacks are left out.

```mermaid
sequenceDiagram
    participant RM as xglRenderMove
    participant SV as sv layer
    participant PX as Model library
    participant FP as xglRenderFinalPacket
    RM->>SV: sefDrawEffectRecords3D<br/>svDrawEffectRecords3D (_draw3D = 2)
    SV->>PX: pxySubmitModel for each model point
    RM->>PX: pxyFlush (all models, effect models included)
    RM->>FP: final packet callbacks
    FP->>SV: callback 1: svDrawSceneEffects<br/>(glow page, _draw3D = 0)
    FP->>SV: callback 4: svDrawScene2D<br/>(frame page, _draw3D = 0)
    FP->>SV: callback 8: svDrawSceneSprites<br/>(screen sprites, _draw3D = 1)
    FP->>SV: callback 16: svDrawSceneSprites with sefDraw3DForced
```

Each of the three draw list passes starts with `svDrawListBegin`, which reserves
room for the draw list in the packet buffer. When nothing can be reserved the
pass is skipped, see [Reserving the list](#reserving-the-list). The passes then
share one body, `svDrawScene`, described in [The scene pass](#the-scene-pass).
The 2D callbacks run only while drawing is enabled (`sefDrawEnabled`) and their
request word or override is set. The direct call is skipped when flags
0x40000400 of the game loop state are set, and the draw state is cleared
instead.

## Image lists

### The list table

An effect file in memory is a chain of chunks: images, palettes, models and
scripts. The sv layer does not copy them. It builds an **image list**, a
catalogue that points at every chunk and records what the drawing code needs to
know about it. The source also calls an image list a "type list" or an "image
mapper". All lists live in one table, `svResourceTypeLists` at 0x475600: 44
lists (`SvTypeList`) of 5,084 bytes (0x13DC), a 44-byte header followed by 140
entries of 36 bytes.

The number of a list is the number by which records, lines and tallies refer
to their textures. A record keeps it as its entry index (+0x08), and the draw
tallies of [sef drawing](sef-drawing.md#draw-tallies) have one entry per list.
The effect code uses the numbers in fixed ranges, described from the loading side
in [The image lists](sef.md#the-image-lists).

```
svResourceTypeLists at 0x475600, 44 lists of 0x13DC bytes
+-----------+ list 0      package of the scene (default.esp in battle,
|           |             cfdef.esp in the field), set by sefSetSceneMode
+-----------+ list 1      never filled. svDrawScene skips it
+-----------+ lists 2..3  the two fixed load buffers of srsStartEffectLoad
|           |
+-----------+ lists 4..43 forty lists for effect files registered by
|           |             srsStartResourceLoad, and the parts of
|    ...    |             a map effect file
+-----------+
```

A second table of the same type, `svResourceTypeListScratch` at 0x4AC2C0, holds
one more list. `svImageListCreate` clears it, but nothing calls that function
and nothing else reads the scratch list.

### The list header

Several header names of the source do not say what the field holds. The table
gives the source name and the meaning shown by the code that writes and reads
it.

| Offset | Type | Source name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `int` | `used` | Address of the effect file (for a part list, of the part chunk). 0 when the list is free |
| 0x04 | `int` | `size` | Start of the video memory area of the list in 32-bit words: 0xE0000 for list 0 (byte 0x380000), 0xF0000 for all others (byte 0x3C0000) |
| 0x08 | `int` | `capacity` | 0x10000, the size of one area in words (256 KB). Set at start and never read |
| 0x0C | `unsigned int` | `savedSize` | Video memory cursor in 32-bit words. Reset to `size` when the list is destroyed and advanced by every image and palette |
| 0x10 | `char[20]` | `fileName` | Name of the file, copied with `strcpy` at registration. The source declares only the first byte |
| 0x24 | `int` | `pendingCount` | Effect key of the file (see [Effect keys](sef.md#effect-keys)) |
| 0x28 | `short` | `entryCount` | Number of effect records and groups that use the list. The effect code counts it up and down. The scene pass uploads and draws a list only while this count is above 0 |
| 0x2A | `signed char` | `typeKind` | Release flag: when the count falls to 0 and this byte is set, the effect code releases the records of the file |
| 0x2B | | | Not used |
| 0x2C | `SvTypeListEntry[140]` | `entries` | The catalogue |

### List entries

An entry (`SvTypeListEntry`, 36 bytes) points into the chunk it was built from.
Nothing is copied, so an entry is valid only while the file stays in memory.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `void *` | `data` | Pixel data of an image, colour data of a palette, the model data after the chunk header, or the script data |
| 0x04 | | | Not used |
| 0x08 | `int` | `used` | 1 while the entry is in use |
| 0x0C | `short` | `resourceKind` | 3 palette, 4 image, 5 script, 6 model |
| 0x0E | `unsigned short` | `typeFlags` | Copied from the chunk. Its low byte (`type`) is the number by which effects ask for the item. Models get bit 0x2000 added |
| 0x12 | `unsigned short` | `basePointer` | Video memory address of an image or palette in units of 64 words, 256 bytes (the TBP or CBP of the GS) |
| 0x14 | `unsigned short` | `bitsPerPixel` | 4 or 8 for images. For palettes the depth of the image that uses them |
| 0x16 | `unsigned short` | `bufferWidthPixels` | Width of the upload rectangle in pixels |
| 0x18 | `unsigned short` | `width` | Width in pixels (0 for models and scripts) |
| 0x1A | `unsigned short` | `height` | Height in pixels (0 for models and scripts) |
| 0x1C | `unsigned short` | `textureWidthExponent` | log2 of the width, for the TW field of TEX0 |
| 0x1E | `unsigned short` | `textureHeightExponent` | log2 of the height, for the TH field of TEX0 |
| 0x20 | `const char *` | `name` | Name of the item inside the chunk |

`svImageListAlloc` returns the first entry with `used` equal to 0, or -1 when
all 140 are taken. Every add function starts with it, so a file with more than
140 items loses the rest silently.

### Chunks of an effect file

Every chunk starts with a 0x40-byte header (`SvResourceBlob` in the source).
The fields the layer reads are the size of the chunk at +0x00, its kind at
+0x08 and its type flags at +0x0A. Chunks follow each other: the next chunk
starts `byteSize` bytes after the current one, except for the kinds 1 and 2,
which consist of the header alone.

`svAnalyzeChunk(list, &first)` walks the chain from the first chunk and adds
every chunk it knows to the list.

| Kind | Handler | Entry | Details |
| --- | --- | --- | --- |
| 0 | | | End of the chain |
| 1, 2 | | | Header only, skipped (0x40 bytes) |
| 3 | `svAddClut` | Palette | Colour data at +0x40 of the chunk, name at +0x14, width, height and depth at +0x0C, +0x0E and +0x10 |
| 4, 7 | `svAddImage` | Image | Pixel data after the 0x40-byte header, size of the pixel data at +0x04, width, height and depth at +0x0C, +0x0E and +0x10, name at +0x14 |
| 5 | `svAddScript` | Script | Data after the header, name at +0x14 |
| 6, 9 | `svAddModel` | Model | Data after the header, name at +0x14, bit 0x2000 added to the type flags |
| 10 | `svAddScript2` | Script | Data at +0xC0 of the chunk, name at +0x14 |
| 8 and others | | | The walk stops |

The data pointer of a model entry is the `.pxy` model that the 3D pass submits,
see [Models drawn by effects](#models-drawn-by-effects). Script entries hold the
effect scripts (`sc`) that the effect system runs, see
[Effect scripts](sef.md#effect-scripts-sc).

### Registering a file

`svRegisterResourceFile(list, request)` takes a request of four words: the file
address, its name, its effect key and the release flag. The effect key decides
how the file is registered.

1. A key whose bits 28 and 29 are not both set is a plain file. The list
   `list` receives the name (or a zero byte when the name pointer is 0), the
   key, the file address and the release flag, and `svAnalyzeChunk` fills its
   entries from the first chunk.
2. A key of kind 3 (bits 28 and 29 both set) marks a map effect file, which
   packs several effects. The function then ignores `list`. It walks the chunks
   of the file itself. Every chunk of kind 5 or 10 opens a new part: the
   function looks for the first free list from 4 to 43, gives it the name, the
   key and the address of the chunk after the part header, and runs
   `svAnalyzeChunk` from there until a chunk of kind 0, 8 or an unknown kind.
   The outer walk then goes on after the chunk that follows the part header,
   using that chunk's own size. Chunks of kinds 3, 4, 6, 7 and 9 met by the
   outer walk are stepped over, kinds 1 and 2 count as headers, and a
   chunk of kind 8 or of an unknown kind ends the file. When all forty lists are
   taken, the part is skipped.

The callers are `sefSetSceneMode` (list 0, the package of the scene),
`srsFixedReadComplete` (lists 2 and 3) and `srsStartResourceLoad` (the first
free list from 4). Those loaders are described in
[Registering a loaded file](sef.md#registering-a-loaded-file).

```mermaid
flowchart TD
    A["svRegisterResourceFile(list, request)"] --> B{"key bits 28-29<br/>both set?"}
    B -- no --> C["list gets name, key,<br/>file address, release flag"]
    C --> D["svAnalyzeChunk from the first chunk"]
    B -- yes --> E["walk the chunks of the file"]
    E --> F{"chunk kind"}
    F -- "1, 2" --> G["skip 0x40 bytes"] --> E
    F -- "3, 4, 6, 7, 9" --> H["skip byteSize bytes"] --> E
    F -- "5, 10" --> I["first free list 4..43"]
    I --> J["part list gets name, key,<br/>part address"]
    J --> K["svAnalyzeChunk from the chunk<br/>after the part header"]
    K --> K2["continue after that chunk"] --> E
    F -- "0, 8, other" --> L["done"]
    D --> M{"chunk kind"}
    M -- "3" --> N["svAddClut"]
    M -- "4, 7" --> O["svAddImage"]
    M -- "5" --> P["svAddScript"]
    M -- "10" --> Q["svAddScript2"]
    M -- "6, 9" --> R["svAddModel"]
    M -- "1, 2" --> S["skip header"]
    M -- "0, other" --> L
```

### Images and palettes in video memory

Effect textures are palette images of 4 or 8 bits per pixel. Each list places
its images and palettes one after the other in video memory, starting at the
`size` of the list. The cursor counts 32-bit words. List 0 starts at word
0xE0000 (byte 0x380000, 3.5 MB into the 4 MB of the GS) and all other lists at
word 0xF0000 (byte 0x3C0000). Each area is 256 KB, so the package of the scene always has its own area, and all other
lists share one area. Only one of lists 2 to 43 can therefore be in video
memory at a time, and the scene pass uploads them one after the other.

```
GS local memory (byte addresses)
0x380000 +-----------------------------+
         | list 0: package of the      |  images and palettes of the scene
         | scene, placed in file order |  package, uploaded once per pass
0x3C0000 +-----------------------------+
         | the list being drawn        |  every list from 2 to 43 starts
         | (one of lists 2..43)        |  here, so each upload replaces the
         |                             |  previous one
0x400000 +-----------------------------+  end of GS memory
```

`svAddImage(list, chunk)` fills an image entry.

1. It copies the width, height, depth, type flags and name, and points the data
   at the pixels after the header.
2. `svGetSizeBit` turns the width and the height into the exponents of TEX0.
   It returns the index of the lowest set bit from bit 1 up, which is log2 of a
   power of two.
3. The storage the image takes starts as the size of its pixel data. For an
   image that is not square, it is multiplied by half the ratio of the longer
   side to the shorter side. A square 4-bit image of at most 16 pixels takes the
   fixed amount 0x100 instead.
4. The upload width is half the width for a 4-bit image. For an 8-bit image it
   is the width, or for an image taller than wide, the width times the height
   divided by the width.
5. The base pointer is the cursor divided by 64, and the cursor advances by a
   quarter of the storage, which turns the byte count into words.

`svAddClut(list, chunk)` fills a palette entry the same way: the base pointer is
the cursor divided by 64, the upload width is four times the width, and the
cursor advances by 256 words (1 KB, 256 colours of 4 bytes) for a palette of
an 8-bit image and by 128 words for a 4-bit one.

### Looking up an item

Effects name the textures of their points by type number. Five functions of
other files read the lists through `svGetImageListItem(list, typeKey)`:
`sefAnalyzeAnim`, `sefBuildSpecEntries` and `sefQueueEffectEvents` in
`src/main/seft.c` and `src/main/sefEffectTable.c`, and the sequence code
`sdvFlareEncodeImagePair` and `sdvStartSequenceAlters`.

1. When bit 0x100 of the key is set, the search goes to list 0, the package of
   the scene. So an effect file can use the textures of the package.
2. A negative list number gives 0.
3. `svGetImageListItemSub` returns the first used entry whose type byte equals
   the low byte of the key, or 0.

The callers usually look up two items, an image and its palette, and build a
TEX0 value from both entries. `svGetTypeList(n)` returns the address of list
`n`. The lookups by name, for scripts, are in `src/main/srs.c`
(`svFindEffectMapperIndex`, `svFindEffectEntryByStem`) and are described in
[Finding the script of a key](sef.md#finding-the-script-of-a-key).

### Uploading a list

`svLoadImageList(list)` queues the upload of every image and palette of a list in
the current packet and returns the number of images. Before the first image it
adds a VIF FLUSH, so the transfers wait for the drawing in progress.
`svLoadTexture` adds one image transfer with `sceVif1PkRefLoadImage`: the
destination is the base pointer, the format PSMT8 (0x13) for 8-bit images or
PSMT4 (0x14) for 4-bit ones, the buffer width is the upload width divided by 64
plus 1, and the size is the upload width times the height divided by 16
quadwords. The transfer refers to the pixel data in the file, so the file must
stay in memory until the packet is sent. `svLoadClut` uploads a palette as a
PSMCT32 rectangle of 16 by 16 colours (64 quadwords) for an 8-bit image, or 8 by
2 colours (4 quadwords) for a 4-bit image.

After every upload the callers add `svRefMapperPacket`, which refers the packet
to the three quadwords of `svMapperPacketEnv`: a VIF DIRECT code of two
quadwords with a GIF tag and the GS register TEXFLUSH. The GS then drops its
texture cache, so the next sprites read the new textures. Besides the scene
pass, two functions of other files upload lists: `sefRibbonDraw` (the
ribbons of [sef drawing](sef-drawing.md#drawing-a-ribbon)) switches to the list
of a ribbon when it changes, and `sdvFlareBlockDraw` uploads the list of a
flare block.

### Clearing lists

| Function | Effect |
| --- | --- |
| `svInitImageMapper` | Clears all 44 lists and sets their area start and cursor (word 0xE0000 for list 0, word 0xF0000 for the others) and the capacity 0x10000. Called by `sefResetEffectSystem` |
| `svImageListRelease(list)` | Calls `svImageListDestroy` for list `n`. `srs.c` calls it before a list is reused, and `sefSetSceneMode` before the package of the scene is registered |
| `svImageListDestroy(list)` | Frees the 140 entries, clears the address, name byte, key, count and release flag, and puts the video memory cursor back to the start of the area |
| `svImageListCreate` | Clears the scratch list. No caller |

## The VU1 side of the layer

The sv layer draws its sprites with its own VU1 microprogram. The EE writes one
record per sprite, and the microprogram turns each record into GS primitives.
Every draw list pass sets up VU1 in the same order: microprogram, view frame,
draw state, then runs of records.

### The microprogram

`svDrawSendStaticRef` adds a VIF FLUSH and refers the packet to
`svStaticRefQuadwords` at 0x317300, whose length in quadwords is the word before
it, `svStaticRefQuadwordCount` (594, 0x252). The block starts with the VIF code
MPG (0x4A000000), so it is the microprogram of the layer, loaded into VU1
micro memory at the start of every pass.

The entry points of the program are VU1 addresses that the EE passes to the VIF
code MSCAL (address divided by 8):

| Address | Started by | Work |
| --- | --- | --- |
| 0x50 | `svUploadViewFrame` | Takes in the view frame block |
| 0x80 | `svDrawSubmitMode`, draw modes 1 to 4, 11 and 12 | Takes in the draw state for those modes |
| 0x110 | `svDrawSubmitMode`, the other draw modes | Takes in the draw state for those modes |
| 0x1D8 to 0x18D8 | `svDrawListFlush` | One program per draw mode, see [Draw modes](#draw-modes) |

### VU1 memory of the layer

The EE writes four areas of VU1 data memory with UNPACK V4-32 codes (format
0x6C, cycle 4,4). The addresses are quadword addresses.

```
VU1 data memory (quadwords)
0x000 +-------------------------------+
      | GIF tag + 7 GS registers      |  svUploadViewFrame (8 quadwords)
      | TEST, TEX1, CLAMP, ZBUF, FBA, |
      | FRAME, SCISSOR                |
0x00A +-------------------------------+
      | svViewUpload: unit matrix,    |  svUploadViewFrame (10 quadwords)
      | screen scale, screen offset,  |
      | unit quad corners             |
0x014 +-------------------------------+
      | draw state packet: two        |  svDrawSubmitMode or
      | matrices, corner table,       |  svBuildDrawStatePacket
      | GIF tag, CLAMP, ZBUF, ALPHA   |  (16 quadwords)
0x024 +-------------------------------+
      | (unused)                      |
0x028 +-------------------------------+
      | run header (1 quadword after  |  svDrawListEmit
      | the VIF codes): primitive     |  (up to 257 quadwords in one
      | count, record size, line      |   UNPACK, the rest from 0x129)
      | value                         |
      | records of the run ...        |
      +-------------------------------+
```

### The view frame

`svUploadViewFrame` sends the view of the active camera. It runs at the start of
every pass, again for every record that is drawn, and again after a ribbon
(line effect) has been drawn between two lines.

1. It fills two registers of `gSvViewGsRegisters`. FRAME_1 gets the frame page,
   the buffer width (the frame width of `gRenderStateBlock` divided by 64) and
   the pixel format of the render state block. The page is `work_buffer_base`
   (+0x0E) while `svEffectSceneFlag` is set and `display_buffer_base` (+0x16)
   otherwise. SCISSOR_1 gets the window of the active camera
   (`screen.window`, x0, x1 - 1, y0, y1 - 1).
2. It sends the eight quadwords of `gSvViewGsRegisters` to address 0. The fixed
   registers are TEST_1 0x5000D (alpha above 0, depth GEQUAL), TEX1_1 0x60
   (bilinear filtering), CLAMP_1 5 (clamp in both directions), ZBUF_1
   0x131000000 (24-bit depth at page 0, depth writes masked) and FBA_1 0.
3. It builds `svViewUpload`: the unit matrix, a scale vector, an offset vector
   and the unit quad corners `svUnitQuadCornerMatrix` ((0, 0), (1, 0), (0, 1),
   (1, 1) with z 1). The scale and the offset are the camera's
   `screen.screenScale` and `screen.screenOffset`, or in the screen sprite pass
   (`_draw3D` 1) the fixed pair `gSvViewOffsetScale`: offset (2048, 2048,
   268435360) and scale (1, -1.142857, 0.0625). The z of both is multiplied by
   0.0625 and their w is set to 0.
4. It sends the ten quadwords to address 0x0A and starts the program at 0x50.

The fixed pair of the screen sprite pass centres the sprites on the GS drawing
area (2048, 2048), flips the y axis and stretches it by 8/7.

### The draw state packet

The draw state packet is a block of 16 quadwords (`DrawStatePacket`) at
`gSvDrawStatePacketStorage`, reached through the pointer `svDrawStatePacket`.
The functions that draw a line fill it, and `svDrawSubmitMode` sends it to VU1
address 0x14 before the records of the line.

| Offset | Field | Content |
| --- | --- | --- |
| 0x00 | `matrixA` | The view matrix of the active camera, or its product with the matrix of the record, of an item kind, or of a linked actor (see [Matrices of a line](#matrices-of-a-line)) |
| 0x40 | `baseMatrix` | The rotation that the quad corners take: the view matrix times the camera matrix `sefCameraMatrix`, scaled by the scale of the record, so that sprites face the camera. For item kinds 3 and 7 the unit matrix |
| 0x80 | `stateWords` | The corner table of the draw mode, four corners of the quad |
| 0xC0 | `gif_tag` | GIF tag 0x1000000000008003 with the register list 0xE: three A+D writes follow |
| 0xD0 | `clamp` | CLAMP_1: 0 (repeat) when the line has mode flag 0x200 and its repeat byte is 0, otherwise 5 (clamp) |
| 0xE0 | `zbuf` | ZBUF_1 0x131000000 (24-bit depth, writes masked) |
| 0xF0 | `alpha` | ALPHA_1 from `svAlphaTestTable` by the blend index of the line |

`svDrawSetState(clampEnable, alphaTableIndex, clampRepeat)` writes the last four rows.

The four corner tables set the plane in which a quad is drawn. Each corner is
a point (x, y, z, 1). The size of the sprite travels in its record, see
[Record builders](#record-builders).

| Table | Corners | Used by |
| --- | --- | --- |
| `gSvDrawStateTableA` | (-1, 1, 0), (1, 1, 0), (-1, -1, 0), (1, -1, 0) | Plain sprites, draw modes 5 and 11: the XY plane |
| `gSvDrawStateTableB` | (-1, 0, 1), (1, 0, 1), (-1, 0, -1), (1, 0, -1) | Draw mode 7: the XZ plane |
| `gSvDrawStateTableC` | (0, 1, -1), (0, 1, 1), (0, -1, -1), (0, -1, 1) | Draw mode 9: the YZ plane |
| `gSvDrawStateTableD` | (-100, 100, 0), (100, 100, 0), (-100, -100, 0), (100, -100, 0) | Screen sprites (draw modes 3 and 4) |

`svDrawSubmitMode` adds a FLUSH, the 16 quadwords and a second FLUSH, and starts
the state program at 0x80 or 0x110 depending on the draw mode. It does nothing in
the 3D pass. `svBuildDrawStatePacket` sends the same packet without starting a
program, and `svLoadDrawViewMatrix` writes the view matrix of the active camera
into `matrixA`. The strips of the sequence driver (`sdvDrawAlters`,
`sdvAlterDrawOwned`) use these two before they draw.

### Blend and test words

Every sprite record carries its own TEST_1 and ALPHA_1 values. The ALPHA
register of the GS computes (A - B) * C / 128 + D from the source colour Cs, the
destination colour Cd, the source alpha As, the destination alpha Ad and a
fixed value FIX. The blend index of a point (+0x1FC of the point record) picks
the value from one of two tables.

| Index | `svAlphaTestTable` | Blend | `svPairAlphaTable` | Blend |
| --- | --- | --- | --- | --- |
| 0 | 0x44 | (Cs - Cd) * As + Cd, ordinary transparency | 0x54 | (Cs - Cd) * Ad + Cd |
| 1 | 0x48 | Cs * As + Cd, additive | 0x58 | Cs * Ad + Cd |
| 2 | 0x8000000042 | Cd - Cs * As, subtractive | 0x8000000052 | Cd - Cs * Ad |
| 3 | 0x6A | Cd, the colour is left unchanged | 0x6A | Cd |
| 4 | | | 0 | |

The test word `svZTestWord` is either 0x5000D or 0x3000D. Both reject pixels
whose alpha is 0 (alpha test GREATER with reference 0). With 0x5000D the depth
test is GEQUAL, so effects are hidden behind nearer geometry. With 0x3000D every
pixel passes the depth test. A line gets 0x3000D when its mode flag 0x80 is set
or when the record has switched the depth test off.

`svSetZTestEnv(enable)` stores the record's choice: it writes 0x5000D or
0x3000D into `svDrawStateTagArea` (a VIF DIRECT block of TEST_1 and ZBUF_1) and
into `svZTestWord`, and keeps the flag in `svZTestEnable`. `svDrawEntry` passes
the inverse of bit 0x4 of the record flags, and `svDrawScene` switches the test
on at the start of each pass. No code of the layer sends `svDrawStateTagArea`
itself. The depth buffer is never written by effect sprites, since ZBUF has its
write mask set.

## The draw list

The layer collects the records of its sprites in a **draw list** inside the
packet buffer and sends them to VU1 in runs of up to a few
hundred quadwords, each run followed by one start of the microprogram of the
draw mode.

### Reserving the list

The list is described by `svDrawList` at 0x771180 (`DrawList` with one more
word): the address of the 16-byte slots, the code of the run header (0x28,
also reachable as `svDrawListFlushCode`), `end_index` (slots written so far),
`begin_index` (first slot of the current run) and the reserved size.

`svDrawListBegin(selector)` reserves the list at the start of a pass with
`xglPacketReserve`. The size in quadwords comes from the sum entry (index 44) of
the draw tallies, which count how many quadwords the sprites of the frame will
take (see [Draw tallies](sef-drawing.md#draw-tallies)).

| Pass | Selector | Size when the tally word is not 0 | Size when it is 0 |
| --- | --- | --- | --- |
| `svDrawScene2D` | 1 | tally word 0 + margin | minimum |
| `svDrawSceneSprites` | 0 | tally word 1 + 0x400 | 0, the pass is skipped |
| `svDrawSceneEffects` | 2 | tally word 2 + margin | minimum |

The margin is 0x800 quadwords and the minimum 0x200, or 0x1000 and 0x400 in
scene mode 2 (the viewers). The plain and glow passes always reserve at least
the minimum. They also draw strips, ribbons and flare blocks, which the
tallies do not count. The
function returns the reserved size, or 0 when the packet buffer had no room.
Callers use the result only as a yes or no.

### Runs

A run starts with `svDrawListAppend(vuAddress, a, b)`. It writes two slots at
the end of the list and makes them the start of the new run.

```
slot 0  | VIF FLUSH   | VIF NOP | STCYCL 4,4  | UNPACK V4-32, NUM 1, addr 0x28 |
        | 0x11000000  | 0       | 0x01000404  | 0x6C010028                     |
slot 1  | count       | a       | b           | 0                              |
        | (primitives)| (record | (line value |                                |
        |             |  size)  |  of the run)|                                |
slot 2..| records of the run ...                                              |
```

The draw code always passes VU address 0x28. The first operand starts at 0 and
is replaced by the record size when the run is sent. The second operand carries
the transform order of the line (`svTransformOrder`, see
[Matrices of a line](#matrices-of-a-line)).

The record builders then append their slots. After every sprite the draw code
calls `svDrawListTryFlush`, which sends the run when it holds 0x1AE (430) slots
or more. A run is also sent when the line changes and at the end of every line.

### Sending a run

`svDrawListFlush(count)` sends the current run when it has at least three slots,
the pass is not the 3D pass and a draw mode is set.

1. `svDrawListEmit` patches the run header. The primitive count is the slot
   count minus 1 divided by the record size of the draw mode, or for the
   polygon modes 13 and 14 the count minus 8 (or minus 14, halved) divided by
   the record size. The first operand becomes the record size.
2. The UNPACK code of slot 0 gets the number of quadwords to unpack (the count
   minus 1, the VIF code itself excluded). The run is then referenced from the
   packet with `sceVif1PkRef`, without a copy.
3. An UNPACK moves at most 256 quadwords. For a longer run the function refers
   the first 257 slots, sends the quadword that follows as a separate UNPACK to
   address 0x128, and turns that slot of the list into a new UNPACK header for
   the rest, which goes to address 0x129.
4. The packet gets a FLUSH, an MSCAL with the program of the draw mode, and a
   FLUSH.
5. A new run header is appended with the operands of the old one.

```mermaid
flowchart TD
    A["record builders append slots"] --> B["svDrawListTryFlush"]
    B --> C{"slots in run >= 0x1AE?"}
    C -- no --> A
    C -- yes --> D["svDrawListFlush(count)"]
    E["line changes or ends"] --> D
    D --> F{"count >= 3, not the 3D pass,<br/>draw mode > 0?"}
    F -- no --> Z["nothing sent"]
    F -- yes --> G["svDrawListEmit: primitive count,<br/>record size, UNPACK size"]
    G --> H{"count - 1 <= 256?"}
    H -- yes --> I["one reference to the slots"]
    H -- no --> J["257 slots, one carried quadword<br/>to 0x128, the rest to 0x129"]
    I --> K["FLUSH, MSCAL program of the mode, FLUSH"]
    J --> K
    K --> L["svDrawListAppend: new run header"]
```

### Draw modes

The variable `svDrawMode` names the record format and the microprogram of the
run. `svDrawModeTagTable` gives, for each of its 16 entries, the VU1 address of
the program and the number of quadwords of one record.

| Mode | Program | Quadwords | Record builder | Used for |
| --- | --- | --- | --- | --- |
| 1 | 0x6D0 | 14 | `svDrawListAppendPart` | Plain sprite (line without mode bits) |
| 2 | 0x9D8 | 28 | `svDrawListAppendStatePair` | Plain sprite, paired |
| 3 | 0x1D8 | 14 | `svDrawListAppendSpriteRecord` | Screen sprite (kind 8) |
| 4 | 0x430 | 28 | `svDrawListAppendSpriteRecordPair` | Screen sprite, paired |
| 5 | 0xD28 | 17 | `svDrawListAppendRecordB` | Quad in the XY plane of the point (mode bit 1) |
| 6 | 0xD58 | 34 | `svDrawListAppendRecordBPair` | The same, paired |
| 7 | 0xD38 | 17 | `svDrawListAppendRecordB` | Quad in the XZ plane (mode bit 2) |
| 8 | 0xD68 | 34 | `svDrawListAppendRecordBPair` | The same, paired |
| 9 | 0xD48 | 17 | `svDrawListAppendRecordB` | Quad in the YZ plane (other mode bits) |
| 10 | 0xD78 | 34 | `svDrawListAppendRecordBPair` | The same, paired |
| 11 | 0x1688 | 14 | `svDrawListAppendRecordA` | Quad with its own matrix, turned about z (mode bit 8) |
| 12 | 0x18D8 | 28 | `svDrawListAppendRecordAPair` | The same, paired |
| 13 | 0xD88 | 3 | `svDrawPolygonItem` | Polygon clipped on the EE (image flag 0x2) |
| 14 | 0xDD8 | 3 | `svDrawPolygonItem` | The same, with an overlay pass |
| 0, 15 | 0 | 0, 14 | | Unused. Mode 0 means "nothing to send" |

The mode bits are the value of the line's mode key (`s19Keys[-1]` of the line
record). A line with value 0 draws plain sprites. The odd modes become the next
even mode when bit 0x4000 of the line's image flags is set, which selects the
paired records described below.

### Record builders

All builders write at the end of the list and advance `end_index` by the size
of the record. The sprite records share one layout of 14 quadwords, which the
paired builders write twice (28 quadwords) and the B builders extend by three
quadwords.

| Quadword | Content |
| --- | --- |
| 0 | GIF tag: one loop, PRIM 0x54 (textured, alpha blended triangle strip), packed mode |
| 1 | TEX0_1: the TEX0 value of the image of the point |
| 2 | TEST_1: `svZTestWord` |
| 3 | ALPHA_1: `svAlphaTestTable` by the point's blend index |
| 4 | Position: the position the caller passes (part, A and B records, B with the PRIM word and the colour swapped in quadwords 5 and 6) or the vector at +0xA0 of the point record (screen sprites) |
| 5 | Colour of the point (+0x130 of the point record) as four integers, scaled and clamped (see below) |
| 6 | PRIM word of the point record (+0x160) |
| 7 | The offset vector at +0x200 of the point record |
| 8 | u, v (the size of the sprite from the part of the point), 0 and 1.0 |
| 9 | The scale vector at +0xC0 of the point record, or (1, 1, 1, 1) when the part of the point has flag 0x10 (A, B and part records) |
| 10..13 | Matrix of the sprite |

The builders differ in the matrix they write and in where the size goes.

| Builder | Size | Matrix |
| --- | --- | --- |
| `svDrawListAppendPart` | u, v in quadword 8 | The point's own matrix, rows scaled by the record scale when the record matrix applies. With a linked actor matrix the position is moved by it |
| `svDrawListAppendSpriteRecord` | u, v | The point's own matrix |
| `svDrawListAppendRecordB` | u, v placed on the plane of the mode: (u, v, 0) for mode 5, (u, 0, v) for mode 7, (0, u, v) for mode 9 | The point's matrix, scaled by the part scale and the record scale when they apply |
| `svDrawListAppendRecordA` | u, v | The base matrix of the draw state packet turned about z by the angle of the point (+0x198 plus +0x1A8), and the position built on VU0 from the record matrix or the effect matrix, the point and the point's own matrix |

#### Paired records

When bit 0x4000 of the line's image flags is set, every sprite is written as two
records. The first record uses the second image of the point (the texture word
at +0x15C of the point record), the fixed test word 0x31003 (no alpha or depth
rejection, alpha failures still write the frame buffer) and the blend value
0x4A, which leaves the colour of the frame unchanged. Its only visible result
is the alpha it writes into the frame buffer. The second record uses the image
of the point and a blend value of `svPairAlphaTable`, which weights the colour
by the destination alpha Ad. The second image therefore works as a mask: the
effect shows only where the mask image has alpha. The second record carries the
second PRIM word of the point (+0x168) and the first record the first (+0x160).
This reading follows from the GS registers the two records set.

#### The colour scale

A record can scale the colour of all its points. When the vertex scale vector
of the record (+0x40 of the effect record) is not (1, 1, 1, 1), `svDrawEntry`
points `svColourScale` at it. Every builder then converts the colour of the
point to floats, multiplies it by the vector, clamps each lane at 255
(`svColourClampMax`) and converts it back. When `sefEffectFlagTest(2)` is
set outside the 3D pass, points with blend index 0 use `gSvOriginPoint`
(0, 0, 0, 1) as scale, which turns their colour black while keeping their alpha.

### Polygons clipped on the EE

A line whose image flag 0x2 is set draws its points as polygons that are
clipped against the view volume on the EE (draw modes 13 and 14). A large quad
that crosses the camera planes keeps the part that lies inside the volume.

`svDrawPolygonItem(point, position, call, scaled)` builds the quad and clips it.

1. The caller sends the current run first, so the polygon starts a run of its
   own.
2. On VU0 it builds the matrix of the quad: the unit rotation with the position
   as translation, times the point's own matrix, times the part scale when the
   camera part transform has one, the point's scale and its offset vector
   (+0x200) in the order set by the line value (see
   [Matrices of a line](#matrices-of-a-line)), and the size of the part on two
   axes. The axes follow the plane of the
   mode (XY for 5, XZ for 7, YZ otherwise, kept in `svPolygonAxesMode`). The
   record matrix and a linked actor matrix are multiplied in when they are set.
3. `sefClipPolygon` transforms the four corners of the draw state packet by
   that matrix and clips the quad against the first five planes of the active
   camera's view volume.
4. The colour of the point is scaled like the colour of a sprite.
5. The function writes a GIF packet into the list: a header of A+D writes
   (TEX0_1, TEST_1, ALPHA_1 and the CLAMP of the draw state), then a tag with
   PRIM 0x55 (textured, blended triangle fan) and three registers per vertex
   (ST, RGBAQ, XYZ2), then one ST, colour and position triple per clipped
   vertex. The texture coordinates are moved by the texture offsets of the
   point (+0x160, +0x164).
6. With the overlay flag (`gSvPolygonOverlayEnabled`, the paired form) the
   overlay packet comes first with the second image, its offsets (+0x168,
   +0x16C), the test word 0x31003 and the blend 0x4A, then the base packet with
   `svPairAlphaTable`. Without it there is one packet with `svAlphaTestTable`.
7. The caller sends the run right after the polygon.

`sefClipPolygon(state, matrix, out)` is a Sutherland-Hodgman clipper with two
buffers of nine vertices.

1. The four corners are read in the order 0, 1, 3, 2, so that they form a loop,
   and transformed by the matrix.
2. The two edges from corner 0 to corners 1 and 3 are kept with their squared
   lengths. A quad with an edge of length 0 gives 0 vertices.
3. For each of the five planes, `sefClipPlaneDistance` gives the signed distance
   of every vertex (minus the dot product minus the plane's w). Vertices at
   distance 0 or more are kept. Where an edge crosses the plane,
   `sefClipEdgeToPlane` computes the crossing point on VU0
   (p1 + (p1 - p2) * t with t from the two dot products). When fewer than three
   vertices are left, the polygon is dropped.
4. Every vertex is written as a position with w = 1 and a texture coordinate:
   the projections of the vertex on the two edges divided by their squared
   lengths, so that the coordinate runs from 0 to 1 across the quad.

```mermaid
flowchart LR
    A["4 corners of the draw state<br/>times the quad matrix"] --> B["plane 1"]
    B --> C["plane 2"] --> D["plane 3"] --> E["plane 4"] --> F["plane 5"]
    F --> G{"3 vertices or more?"}
    G -- no --> H["polygon dropped"]
    G -- yes --> I["vertices with (s, t) from<br/>the two edges"]
    I --> J["GIF packet: A+D header,<br/>triangle fan of ST, RGBAQ, XYZ2"]
```

The camera planes come from `volume[0].plane` of the active camera, see
[Cameras](xgl.md#cameras).

## Drawing the effect records

### The effect record as the layer sees it

The effect system keeps 40 effect records of 0x150 bytes (`sefEffectRecordCount`
is 0x28, the table is returned by `sefGetScheduler`). A record is one running
effect. The record itself is described in [Effect records](sef.md#effect-records).
The sv layer reads these fields of it.

| Offset | Source name | Meaning for drawing |
| --- | --- | --- |
| +0x04 | `ownerGroupFlags` | Record flags, see the table below |
| +0x08 | `entryIndex` | Number of the image list of the effect |
| +0x0A | `gate` | The record is drawn only while this halfword is not 0 |
| +0x10 | `position` | Position of a placed record, and the culling point of plain records |
| +0x20 | `rotation` | Rotation of a placed record |
| +0x30 | `scale` | Scale of the record. It scales the sprite corners and, for placed records, the record matrix |
| +0x40 | `vertexScale` | Colour scale of all points, see [The colour scale](#the-colour-scale) |
| +0x50 | `inUse` | Record in use |
| +0x54 | `hasFlares` | The record has a flare owner block at +0xE4, drawn by `sdvFlareBlockDraw` |
| +0x58 | `flagOwner` | Object that the record follows under flag 0x2000. Also the condition for the linked actor matrix |
| +0x5C | `ownedObject` | Object that the record follows under flag 0x4000 |
| +0x60 | `actors[4]` | Four more objects, passed to the request key block |
| +0x70 | `ownerKey` | Owner key. A record with key 0 is not drawn. Key 0x1006402A marks the records of the forced pass |
| +0xE4 | `flareOwner` | The flare owner block of the sequence driver (`SdvFlareOwner`, up to four flares) |
| +0xF4 | `cullRadius` | Copied into the request block (+0x2C4 of `sefGetRequestKeys`) when the record is drawn |
| +0xF8 | `clipRadius` | Radius of the visibility test |
| +0xFC | `subSlotBusy[32]` | The 32 effect slots of the record |
| +0x13E | `entryId` | Id of the effect group whose ribbons are drawn with the record |

| Record flag | Meaning |
| --- | --- |
| 0x4 | Effect sprites ignore the depth buffer (`svSetZTestEnv(0)`) |
| 0x10 | Never culled |
| 0x2000 | Culled at the position of `flagOwner` |
| 0x4000 | Culled at the position of `ownedObject` |
| 0x800000 | The sprites of the record are depth sorted one by one in the plain sprite pass |
| 0x1000000 | Placed record: it has its own rotation, position and scale, built into a record matrix |

### Culling and ordering the records

`svDrawEffectRecords3D` builds the list of visible records once per frame with
`sefCullSchedulerEntries`, and the later passes reuse it. The list
`svVisibleSlots` holds 8-byte entries: a record or group index, a kind word
(`disabled` in the source) and a depth. It is declared with 82 entries and
cleared over 80 (0x280 bytes), which is room for the 40 records and the 40
entries of the effect group table.

1. The view matrix of the active camera is loaded into VU0 registers vf21 to
   vf24, and the clip planes of the camera volume into the clip registers
   (`sefInitClipViewVolume`). The depth of the world origin under the view
   matrix is kept as the default depth.
2. Every record that is in use, has an owner key and has its gate set gets an
   entry of kind 0.
3. A record with one of the flags 0x1000000, 0x4000 or 0x2000 is tested. The
   point is the position of `flagOwner` (0x2000), of `ownedObject` (0x4000) or
   the record's own position. For a placed record with a scale above 1 the
   radius is multiplied by its x scale. `sefTransformClipPoint` gives the depth
   of the point. `sefClipViewVolumeA(point, radius)` tests the sphere against
   the six planes of the view volume and the record is dropped when it lies
   outside, unless flag 0x10 is set. All other records are kept with the depth
   of the origin.
4. `sefAppendVisibleEffectHits` (`src/main/sefRibbon.c`) appends one entry of
   kind 2 for every active entry of the effect group table with flag 0x100
   whose transform record is set, with the depth of that record.
5. A Shell sort (gaps halving from half the count) orders the list by
   falling depth. Two entries are swapped through a scratch entry at
   0x70000010 in the scratchpad.

`sefClipViewVolumeA` is one block of VU0 code. It returns 0 at once in scene
mode 0 (battle), so records are never culled in battle. Otherwise it
transforms the point by the two clip matrices of the camera (three planes
each), compares each of the six results with the radius, and returns 1 as soon
as one of them is not below the radius.

```mermaid
flowchart TD
    A["sefCullSchedulerEntries"] --> B["view matrix to vf21..vf24,<br/>clip planes to VU0"]
    B --> C["for each of the 40 records"]
    C --> D{"in use, owner key,<br/>gate set?"}
    D -- no --> C
    D -- yes --> E{"flag 0x1000000,<br/>0x4000 or 0x2000?"}
    E -- no --> F["keep with the depth<br/>of the world origin"]
    E -- yes --> G["point: flagOwner, ownedObject<br/>or record position"]
    G --> H["depth = view z of the point"]
    H --> I{"flag 0x10 clear and<br/>sphere outside the volume?"}
    I -- yes --> C
    I -- no --> J["keep with its depth"]
    F --> C
    J --> C
    C --> K["sefAppendVisibleEffectHits:<br/>effect groups as kind 2"]
    K --> L["Shell sort by falling depth"]
```

The depth most likely grows away from the camera, since the sprite sort drops
points with a negative depth as lying behind it. The largest depth first is
then the far to near order of a painter. Translucent effects drawn in that order
blend correctly over each other.

### The scene pass

`svDrawScene` is the body of the three draw list passes.

1. When the forced flag `sefDraw3DForced` is set, every pass except the screen
   sprite pass returns at once.
2. It uploads the microprogram (`svDrawSendStaticRef`), sends the view frame and
   switches the depth test on.
3. It reads the tally of list 0 to decide whether list 0 has work for this pass:
   tally word 0 in the plain sprite pass, word 1 in the screen sprite pass, or
   word 2 while `svEffectSceneFlag` is set.
4. When list 0 holds a file, it uploads list 0 with a TEXFLUSH.
5. The records are then drawn in one of two orders.
6. Outside the glow pass, every record with a flare block becomes the current
   record and its block is drawn with `sdvFlareBlockDraw`.

The order of step 5 depends on mask 0x1 of `svSceneFlags`.

- **Depth order** (mask set, plain or glow pass): the visible list is walked
  from far to near. A record entry whose list number is 2 or more uploads its
  list when that list is not already in video memory and has users. A record
  with its gate set is drawn with `svDrawEntry`, followed by its strips
  (`sdvAlterDrawOwned`). A group entry (kind 2) is drawn with
  `sefDrawEffectGroup`, which may switch the list itself. Effects of all files
  are interleaved, at the cost of more texture uploads.
- **List order** (mask clear, or the screen sprite pass): the records of list 0
  are drawn with `svDrawEntriesByKind(0)`, then the strips of layer 0. Then for
  each list from 2 to 43 that has users, the list is uploaded, its records are
  drawn (when its tally has work for the pass), the view frame is sent again
  if a ribbon was drawn, and its strips and, outside the screen sprite pass,
  its effect groups (`sefDrawEffectsForKey`) are drawn. Each list is uploaded
  once, and effects of different files are not ordered against each other.

The mask is set in the field and in the viewers and cleared in battle (see
[Scene flags](#scene-flags)), so battle effects are drawn in list order.

`svDrawEntriesByKind(list, unused)` walks the visible list and draws every record
entry (kind 0) whose list number is `list`. With `sefDraw3DForced` set it draws
only records with the owner key 0x1006402A. `svDrawAlters(layer)` calls
`sdvDrawAlters` in the plain and glow passes only. The strips themselves are
described in [sdv](sdv.md).

```mermaid
flowchart TD
    A["svDrawScene"] --> B["microprogram, view frame,<br/>depth test on"]
    B --> C["upload list 0 if it holds a file"]
    C --> D{"svSceneFlags mask 1<br/>and _draw3D = 0?"}
    D -- yes --> E["walk the visible list far to near"]
    E --> F{"entry kind"}
    F -- "0, record" --> G["upload its list if needed"] --> H["svDrawEntry, sdvAlterDrawOwned"]
    F -- "2, group" --> I["sefDrawEffectGroup"]
    D -- no --> J["records of list 0, strips of layer 0"]
    J --> K["for list 2..43 with users:<br/>upload, records, strips, groups"]
    H --> L{"svEffectSceneFlag = 0?"}
    I --> L
    K --> L
    L -- yes --> M["flare blocks of all records"]
```

### One record

`svDrawEntry(record)` draws one record. It does nothing when the record is not in
use or its gate is 0.

1. Outside the 3D pass it sends the view frame again and sets the depth test
   from record flag 0x4.
2. The record becomes the current record (`sefCurrentEffectRecord`). Its two
   owners are kept in `svRecordFlagOwner` and `svRecordOwnedObject`, its owner
   key and the value at +0xF4 go into the request block, and
   `sefFillRequestKeyBlock` fills the request key block from its six objects.
3. The record matrix is reset: `svRecordMatrix` is cleared and `svEffectMatrix`
   becomes the unit matrix. `svViewMatrix` points at the view matrix of the
   active camera, which also goes into `matrixA` of the draw state packet.
4. A placed record (flag 0x1000000) gets `svEffectMatrix` from its rotation and
   position (`sefBuildEffectMatrix`), and `svEffectScaledMatrix` as that matrix
   scaled by the record scale. `svRecordMatrix` points at the scaled matrix,
   and `matrixA` becomes the view matrix times it.
5. The record scale is copied to `svEffectScaleVector`, and `baseMatrix` of the
   draw state packet becomes the view matrix times the camera matrix
   `sefCameraMatrix`.
6. `svCollectSortedLines` lists the lines of the record in the scratchpad at
   0x70000000.
7. The colour scale is set from +0x40 of the record.
8. In the plain sprite pass a record with flag 0x800000 is drawn sprite by
   sprite in depth order (see [Depth sorting of sprites](#depth-sorting-of-sprites)).
   Otherwise the lines are drawn in the order of the list. A line pair is
   drawn with `svDrawImageItem(line, sortKey)`, skipping in the plain and glow
   passes the lines whose flag 0x4000 does not match the pass (glow lines in the glow pass
   only, other lines in the other passes). A ribbon pair is drawn with
   `sefRibbonDraw` in the plain and glow passes, and the next line then sends the view
   frame again, since the ribbon code has replaced it.

### Lines in sort-key order

`svCollectSortedLines(record, pairs)` collects the lines of a record. A record
has 32 effect slots (`subSlotBusy`, +0xFC), and every effect slot
(`sefGetEffectSlot`) has 32 line indexes and 32 sort keys. For every slot with
bit 31 of its flags set, every line index that is not negative becomes a pair
of 6 bytes (line index, sort key, 0) when the line has rows and is not hidden.
A line is hidden when bit 0x10 of its image flags is set and mask 0x2 of
`svSceneFlags` is clear.

`sefWriteEffectRequests(entryId, pairs, count)` then appends the ribbons of the
effect group with the record's id: one pair per pool slot of the group, with
the pool kind as sort key and the third word set to 1. The pairs are finally
sorted by rising sort key with a simple exchange sort. The sort key is a
signed byte that the effect slot stores for each of its lines, so it decides
which lines of an effect are drawn over which.

### Drawing a line

`svDrawImageItem(line, sortKey)` draws one line of a record in the current pass.
A line record (`SvDrawItem` in the source, the line record of
[sef drawing](sef-drawing.md#the-line-record)) is read through these fields.

| Offset | Source name | Meaning for drawing |
| --- | --- | --- |
| +0x160 | `entries` | Key table of the line. The halfword two places before it (`entries[-2]`) is the **item kind** |
| +0x1BC | `imageFlags` | Image flags, see below |
| +0x664 | `s19Keys` | Key table whose last value (`s19Keys[-1]`) is the **mode key** (plane and record form) and whose value before it is the source key |
| +0x66C | `keyHeaders` | Key table whose last header kind is the **blend index** of the line (0 to 3, see [Blend and test words](#blend-and-test-words)) |
| +0x674 | `transformOrder` | Key table whose last value is the **transform order** of the line (`svTransformOrder`) |
| +0x694 | `modeWords.modeFlags` | Mode flags, see below |
| +0x69C | `pointHandles[256]` | Index of the point record of each row, -1 for an empty row |
| +0x89E | `rowCount` | Number of rows in use |
| +0x8A0 | `count` | Number of live points |
| +0x8A4 | `kindOverride` | Item kind used instead of kinds 16 and 17 |
| +0x8A9 | `clampRepeat` | Repeat byte for the CLAMP choice |

| Item kind | Meaning |
| --- | --- |
| 3 | Placed in the frame of the camera (`gSvItemMatrixPair[0]`, the camera transform), so the sprites move with the camera |
| 7 | Placed with `gSvItemMatrixSingle`, the inverse view matrix combined with the fixed perspective matrix `gSvVolumeProjectionMatrix` |
| 8 | Screen sprite, drawn only in the screen sprite pass |
| 16, 17 | Replaced by `kindOverride` for the part scale |
| bit 0x100 | The scale of the record applies to the matrix rows, when the record is placed and its scale is not (1, 1, 1, 1) |

| Image flag | Meaning |
| --- | --- |
| 0x1 | Effect model: render level 4 |
| 0x2 | Sprites as clipped polygons (draw modes 13 and 14). Effect model: render level 8, always visible |
| 0x4 | Effect model lit with the default effect light set |
| 0x8 | Effect model writes depth |
| 0x10 | Hidden unless mask 0x2 of `svSceneFlags` is set, which never happens |
| 0x40 | Effect model without fog and with render level 0x100 |
| 0x80 | Effect model: render level 0x200 |
| 0x4000 | Paired records (mask image), see [Paired records](#paired-records) |

| Mode flag | Meaning |
| --- | --- |
| 0x1 | Scaled positions are scaled about the position of the camera part transform instead of the pivot of each point |
| 0x2 | With a flag owner: the matrix of position kind 256 (`kind256Matrix` of the request block) is multiplied in, see [Matrices of a line](#matrices-of-a-line) |
| 0x80 | No depth test |
| 0x200 | Repeat the texture instead of clamping it (with `clampRepeat` 0) |
| 0x2000 | Part scale: positions grow with the size of the actor the effect is attached to |
| 0x4000 | Glow line, drawn only in the glow pass |
| 0x8001 (both bits) | Positions are placed in a frame built between two position kinds (`sefBuildKindPairFrame`, `sefCopyMatrixMidpoint`) |
| 0x20000 | Positions are moved by the source matrix of the source key (`sefGetSourceMatrix`) |

The function first decides whether the line belongs to the pass. A line
hidden by image flag 0x10 is skipped, the screen sprite pass takes only lines of
kind 8, and the other passes take only lines of other kinds. It then chooses
the draw mode.

```mermaid
flowchart TD
    A["svDrawImageItem(line)"] --> B{"_draw3D"}
    B -- "1, screen sprites" --> C["mode 3, or 4 with flag 0x4000<br/>corner table D"]
    B -- "2, models" --> D["mode 0, light block:<br/>default set (flag 0x4) or effect set"]
    B -- "0, sprites" --> E["depth word from flag 0x80"]
    E --> F{"mode key"}
    F -- "0" --> G["mode 1, or 2 with flag 0x4000<br/>corner table A"]
    F -- "bit 1" --> H["mode 5, table A (XY)"]
    F -- "bit 2" --> I["mode 7, table B (XZ)"]
    F -- "bit 8" --> J["mode 11, table A,<br/>view matrix alone"]
    F -- "other" --> K["mode 9, table C (YZ)"]
    H --> L{"image flag 0x2?"}
    I --> L
    J --> L
    K --> L
    L -- yes --> M["mode 13"]
    L -- no --> N["keep"]
    M --> O{"flag 0x4000?"}
    N --> O
    O -- yes --> P["mode + 1, overlay on"]
    O -- no --> Q["overlay off"]
```

The model draw flags (`svModelDrawFlags`) are the image flags masked with 0xCB.
In scene mode 0 (battle) a line with a blend index other than 0 also gets 0x40,
so blended effect models in battle never take the fog override. For mode bit 8
and for plain sprites the image flag 0x2 is removed, so those never become
polygons.

After the matrices (next section), a line with a draw mode writes the draw state
(`svDrawSetState` with flag 0x200, the blend index and the repeat byte), sends it
(`svDrawSubmitMode`) and opens a run (`svDrawListAppend(0x28, 0, svTransformOrder)`).
The function then walks the 256 rows of the line until `rowCount` live rows
have been seen. A row points at a point record of 0x270 bytes in the point pool
(`sevGetPtAllocator2(0)`, see [The point record](sef-drawing.md#the-point-record)).
A point without draw data (+0x13C) is skipped. The kind of the point's part
(+0x158) decides what is drawn: kind 4 is a sprite and kind 6 a model.

| Pass | Part kind | Work for each point |
| --- | --- | --- |
| Models | 6 | Build the model matrix and submit the model, see [Models drawn by effects](#models-drawn-by-effects) |
| Screen sprites | 4 | `svDrawListAppendSpriteRecord`, or the pair form, with the point's blend index |
| Sprites | 4 | Move the position (part scale, kind pair frame, source matrix), then call the builder of the draw mode. Polygons send the run before and after |

After the last row the run is sent and a FLUSH closes the line.

### Matrices of a line

The draw state packet holds two matrices for the microprogram: `matrixA`, which
takes the positions of the points to the screen, and `baseMatrix`, which turns
the corners of the quads. They are built per line.

| Case | `baseMatrix` | `matrixA` |
| --- | --- | --- |
| Item kind 3 or 7 | Unit matrix | View matrix times the item matrix of the kind |
| Other kinds | View matrix times the camera matrix `sefCameraMatrix`, scaled by the record scale unless the record scale is applied per row (kind bit 0x100) | View matrix |
| Mode bit 8 | as above | View matrix alone |
| Record matrix set, image flag 0x2 clear | as above | Times the record matrix (scaled), or times `svEffectMatrix` (unscaled) when the scale is applied per row |
| Part scale | Rotation part scaled by the part scale, w of the last row 1 | as above |
| Mode flag 0x2 with a flag owner, draw modes 5 to 10 | as above | Times the linked matrix `kind256Matrix` |

`sefCameraMatrix` is the camera's travel matrix, written by `sefGetCameraPos`
before every pass. Multiplying the view matrix by it cancels the rotation of
the camera, so a sprite whose corners are turned by `baseMatrix` always faces
the screen. That is the usual billboard of particle effects. The item matrices
of kinds 3 and 7 are written by `svDrawEffectRecords3D` at the start of the
frame, from the camera transform (`travel.transform`) and from the inverse of
the view matrix times `gSvVolumeProjectionMatrix` (x scale 0.264445, y scale
0.343435, a perspective z row of -1.000002 and -0.02, w -z).

The builders that place a point with its own matrix (A and B records, polygons,
models) use the **transform order** of the line, the value the source keeps in
`svTransformOrder` and sends as the second operand of the run header. The value is
-1 when the line has no such key.

| Value | Order |
| --- | --- |
| 0 | The offset vector of the point (+0x200) is applied first, then the scale (+0xC0) |
| above 0 | The scale first, then the offset vector |
| below 0 | The scale only |

This is the same rule that `sefTransformPartPoint` in `src/main/sefGeometry.c`
follows for its transform mode.

### The part scale

Effects that are attached to an actor can grow and shrink with it. When mode
flag 0x2000 is set, `svInitItemDrawKind(part, line, keyA, keyB)` takes the item
kind of the line (kinds 16 and 17 replaced by `kindOverride`) and calls
`sefInitPartTransform(part, kind, keyA, keyB)`. The two keys are the words at
+0x58 and +0x5C of the current record, the same words that hold its flag
owner and its owned object.

1. Kinds with bit 0x100, and the kinds 59 and 62, take the scale of the entry
   of the first key. Kinds with bit 0x200, and the kinds 61, 63, 64 and
   65, take the scale of the entry of the second key. All others keep 1.
   `sefGetEntryScale` returns the scale of an entry of the actor entry table
   (the half height of the actor, see
   [The actor entry table](sef-drawing.md#the-actor-entry-table)), or 1.
2. With a scale other than 1 the part transform gets the scale, the kind and
   the position of that kind (`sefGetPosition`), and its matrix becomes the unit
   matrix scaled by the scale, with the position in the last row.

The layer keeps the result in `gSdvCameraPartTransform`, which the sequence
driver also fills for its own points (`sdvBuildCameraPoint`,
`sdvProjectEffectPoint`). For a sprite, the position of each point is then
moved toward the pivot of the point (+0x120 of the point record), or toward the
position of the part transform when mode flag 0x1 is set, by the factor of the
scale. The record builders also scale their matrix rows by it, so the sprites
grow with the actor.

## Depth sorting of sprites

Records with flag 0x800000 have their sprites sorted one by one in the plain and
glow passes, so that the sprites of different lines of one effect overlap in
the right order. The structure is a bucket sort with ordered buckets.

```
svDepthBuckets[40] (12 bytes each)      svDepthNodes[1100] (12 bytes each)
+----+------+--------+------+-------+   +------+--------+------+------+-------+
|next|itemId|itemFlags| tail |depth |   | next | point  | line | tail | depth |
+----+------+--------+------+-------+   +------+--------+------+------+-------+
bucket = (int)(depth * 20), at most 39   linked by "next", -1 ends a chain,
the head of a bucket is a node itself    every chain in falling depth order
```

`svSortReset` sets every byte of the 40 buckets (480 bytes) and of the 1100 nodes
(13,200 bytes) to 0xFF, so all links are -1, and the node count to 0.
`svDepthListInsert(point, line, depth)` adds one node.

1. A negative depth drops the sprite, except in scene mode 2 (the viewers),
   where it is raised to 0.
2. The bucket is the depth times 20, at most 39. Depths of 1.95 and more all
   share bucket 39.
3. When 1100 nodes are in use, the sprite is dropped.
4. In an empty bucket the node becomes the head. Otherwise the chain is walked
   from the head and the node is linked in before the first node with a
   smaller depth, or at the end.

Since the chains are ordered and the buckets are read from 39 down to 0, the
result is a complete order by falling depth.

`svSortLineSlotsByDepth(record, pairs, count, camera)` fills the buckets. It
loads the view matrix of the camera volume into VU0, walks the line pairs of the
record and skips lines without points and lines of kind 8. For each of the 256
rows of a line it takes the point record, skips hidden points (part flag 0x10
without mask 0x2), points whose part is not of kind 4 and points without draw
data, and inserts the point with the view depth of its position (+0xA0). It
returns the number of points of all lines.

`svDrawSortedLines(record)` draws the buckets from 39 down to 0. It keeps the run
open as long as consecutive sprites belong to the same line. When the line
changes it sends the pending run and sets up the new line as
`svDrawImageItem` would: glow filter, item kind, mode key, depth word,
transform order, draw mode and corner table (copied only when it changed),
part scale, matrices, draw state and a new run header. Then each sprite goes to
the builder of the draw mode.

```mermaid
flowchart TD
    A["svDrawEntry, record flag 0x800000,<br/>plain or glow pass"] --> B["svSortLineSlotsByDepth"]
    B --> C["svSortReset: 40 buckets,<br/>1100 nodes to -1"]
    C --> D["for each line pair, each row:<br/>sprite point of part kind 4"]
    D --> E["depth = view z of the position"]
    E --> F["svDepthListInsert:<br/>bucket depth * 20, ordered chain"]
    F --> G["svDrawSortedLines"]
    G --> H["bucket 39 down to 0,<br/>chain in falling depth"]
    H --> I{"same line as<br/>the last sprite?"}
    I -- no --> J["send the run, set up the line:<br/>mode, corners, matrices, state"]
    I -- yes --> K["builder of the draw mode"]
    J --> K
    K --> H
```

A sprite sorted this way costs more than a sprite drawn line by line, since
every change of line restarts the run and resends the draw state.

## Models drawn by effects

Effects can show small models, stored in the effect file as chunks of kind 6
or 9. Their points have a part of kind 6. They are not
drawn by the microprogram of the layer. In the 3D pass (`svDrawSceneSprites` and
`svDrawEffectRecords3D`, `_draw3D` 2) every such point builds a matrix and hands
its model to the model library, which draws it with the other models of the
frame (see [the model library](pxy.md)).

### The model matrix

`svBuildItemMatrix(point, transform, useFixedMatrix, useItemRows, ignoreRecordTranslation)`
builds the matrix of one model on VU0 and leaves it in the current matrix
registers.

1. The start depends on the record. With the first flag (a placed record whose
   scale is applied per row, kind bit 0x100) it is `svEffectMatrix`, the
   unscaled matrix of the record, moved to the position, times the point's own
   matrix (the first 0x40 bytes of the point record), with every row scaled by
   the record scale. Otherwise it is the record matrix moved to the position
   (without the record's translation when the last flag is set), or the unit
   matrix with the position as translation, times the point's own matrix.
2. The transform order of the line decides how the scale of the point
   (+0xC0) and its offset vector (+0x200) are applied, as for sprites (see
   [Matrices of a line](#matrices-of-a-line)).
3. With mode bit 8 of the line (the item rows), the rotation rows are
   replaced by the rotation of the point (a quaternion at +0x60), scaled by the
   record scale and by the point's scale, and multiplied on the right by the
   camera matrix `sefCameraMatrix`.
In `svDrawImageItem` the matrix is followed by the part scale
(`MMathScaleMatrixRotS`) when the line has one.

### The render state of a model

`svSetModelRenderState(point, matrix, sortKey)` turns the line state into
settings of the model library. The model is the one the part of the point
refers to.

1. The blend index of the point selects a stencil value: none for index 0 with
   transparency 0x80 (opaque), otherwise the ALPHA value of
   `svAlphaTestTable`. With a value it calls `nmlModelSetStencil` and
   `nmlModelSetAlphaReg`, so the model is blended like a sprite of the
   same index.
2. The colour of the point (three integers at +0x130), scaled by the colour
   scale and clamped like a sprite colour, is multiplied by 1/128 (0.0078125) and
   written into two colours of the light block of the line (+0xD0 and +0xE0, the
   ambient colours). The effect colour thus tints the model through its
   lights.
3. When the part has a texture block and a model, the light block is handed
   to the model (`pxySetLightCopy`), the animation time of the point is set
   (`pxySetAnimTime`), the texture block is attached (`nmlModelSetTexture`),
   the matrix is set (`nmlModelSetDrawMatrix`), and the transparency of the
   model becomes the point's transparency divided by 128, times the w of the
   colour scale.
4. The model draw flags of the line become render levels and options of the
   model, see the table below.
5. A sort key above 0 moves the model in the depth order of the model library
   by the key times -0.1 (`nmlModelSetSortOffset`), so lines with a higher key
   are drawn as if they were nearer.
6. The scale of the model is set, and the model is submitted with
   `pxySubmitModel`.

| Draw flag | Effect on the model |
| --- | --- |
| 0x1 | Render level bit 4 (`pxyAddRenderLevel(4)`) |
| 0x2 | Render level bit 8: drawn for every camera, see [Render level bits](pxy.md#render-level-bits) |
| 0x8 | Depth writes on (`nmlModelSetZwrite(1)`). Without it, depth writes are off |
| 0x40 | Render level bit 0x100: the global fog is skipped. Set for every blended line in battle |
| 0x80 | Render level bit 0x200 |
| none of 0x40 | The fog override of the effect system (`sefGetFogOverrideBlock`) is applied when it is enabled: four distances (+0x10) and a colour (+0x20), see [The fog override](sef.md#the-fog-override) |

The meaning of render level bits 4 and 0x200 inside the model library is
described in [Render level bits](pxy.md#render-level-bits).

```mermaid
flowchart TD
    A["point of part kind 6<br/>in the 3D pass"] --> B["svBuildItemMatrix"]
    B --> C["part scale"]
    C --> D["svSetModelRenderState"]
    D --> E["stencil from the blend index"]
    E --> F["point colour / 128<br/>into the ambient colours<br/>of the light block"]
    F --> G["pxySetLightCopy, pxySetAnimTime,<br/>texture, matrix, transparency"]
    G --> H["render levels, depth writes,<br/>fog override"]
    H --> I["sort offset, scale"]
    I --> J["pxySubmitModel"]
```

## Lights of effects

### The two light sets

The layer owns two light sets in the format of the system library (`XglLightSet`,
0x180 bytes, see [The light set](xgl.md#the-light-set)).

| Set | Address | Role |
| --- | --- | --- |
| `sefActiveLightSet` | 0x76D660 | The base point lights that actors get when effect lights are lent to them or taken back. `sefLightSetActiveGet` returns its address |
| `gSefDefaultLightSet` | 0x76D4E0 | The lights of effect models whose line has image flag 0x4 |

`sefLightSetsResetDefault` fills the active set with the default lights of the
library (`xglLightSetDefaults`) and copies it to the default set.
`sefLightSetsApply(lights)` copies a given set into both. Neither function is
called in the game, so both sets keep what the effect code writes into them at
run time. In the source the comment above these functions speaks of three
sets, but the game has only these two.

### How light reaches an effect model

The light block of a line, `svCurrentVertexViewBlock`, is chosen in the 3D pass.

1. A line with image flag 0x4 uses `gSefDefaultLightSet`.
2. All others use `gSvVertexViewVectors`, a block of 0x180 bytes that
   `svDrawEffectRecords3D` clears every frame and whose row 6 it sets to
   (1, 0, 0, 0). All its lights are black except that row.
3. For every model point the colour of the point overwrites the two ambient
   colours of the block, and the block is copied into the model
   (`pxySetLightCopy`).

An effect model therefore shows mostly its own colour. Because the block is a
shared one, the colour of the last point stays in it, and with image flag 0x4
the default set itself is changed.

```mermaid
flowchart LR
    A["svDrawEffectRecords3D"] --> B["gSvVertexViewVectors<br/>cleared, row 6 = (1,0,0,0)"]
    C{"image flag 0x4?"} -- yes --> D["gSefDefaultLightSet"]
    C -- no --> B
    D --> E["svCurrentVertexViewBlock"]
    B --> E
    F["point colour / 128"] --> E
    E --> G["pxySetLightCopy:<br/>light block of the model"]
```

### Lights lent to actors

The active set leaves the layer through `sefLightSetActiveGet`, whose only caller
is `sefHandOverLightPoints` in `src/main/sefGeometry.c`. For every actor of the
actor entry table that has effect light points, that function first copies the
three point lights 3 to 5 of the active set into the light set of the actor,
then overwrites them with up to three light points of the effect. When the
points are gone, it copies the three point lights of the active set back once.
A glowing effect thus lights the characters around it while it lasts. The
mechanism is described in [Lights lent to actors](sef-drawing.md#lights-lent-to-actors).

### The light set log

`lightSetLogDump(set)` in `src/main/sv_scene_flags.c` writes a light set to the
debug log in five runs: 7 directions (`sDir`), 8 colours (`sCol`), 3 shadow
values (`sSha`), 3 point light positions (`sPntP`) and 3 point light colours
(`sPntC`). The log call does nothing in the release, and the function has no
caller.

## Scene flags

`src/main/sv_scene_flags.c` holds the two switches that change how effects are
drawn.

| Variable | Address | Meaning |
| --- | --- | --- |
| `svSceneFlags` | 0x5510B8 | Mask 0x1: records in depth order in the scene pass. Mask 0x2: lines and points with the hidden flag (0x10) are shown |
| `svEffectSceneFlag` | 0x5510BC | Set while the glow pass runs |

`svSceneFlagsSet(mask)`, `svSceneFlagsClear(mask)` and `svSceneFlagsToggle(mask)`
set, clear and flip bits of `svSceneFlags`. The scene modes write them.

| Caller | Call |
| --- | --- |
| `sefSetSceneMode`, mode 0 (battle) | Clears mask 1 |
| `sefSetSceneMode`, modes 1 (field) and 2 (viewers) | Sets mask 1 |
| `sefResetEffectSystem` | Clears mask 1 |
| `sefSpawnEffectFromRequest`, spawn mode 65 | Sets mask 1 |
| `sefRunEffectSlotScript`, a slot with flag 2 asked to stop | Clears mask 1 |

Every call in the game uses mask 1, and the toggle has no caller. Mask 2 is
therefore never set, so lines and points with the hidden flag 0x10 are never
drawn. Spawn mode 65 switches to depth order (which matters in battle, where the mask
is clear), and the stop of its slot switches back to list order.

`svEffectSceneFlag` is written only by `svDrawSceneEffects`, which sets it before
`svDrawScene` and clears it after. While it is set:

- the view frame draws into the work page instead of the display page,
- the scene pass reads tally word 2, draws only glow lines (mode flag 0x4000)
  and skips the flare blocks,
- the strips of the sequence driver are not drawn,
- the ribbon code of `src/main/sefRibbon.c` binds only lines with its own
  glow bit (0x10000).

The glow page is later blurred and added to the screen, see
[Screen effects](screen-effects.md).

```mermaid
stateDiagram-v2
    [*] --> ListOrder: sefResetEffectSystem
    ListOrder --> DepthOrder: sefSetSceneMode(1 or 2)
    ListOrder --> DepthOrder: spawn mode 65
    DepthOrder --> ListOrder: sefSetSceneMode(0)
    DepthOrder --> ListOrder: slot stop
```

## Small helpers

| Function | Work |
| --- | --- |
| `svGetSizeBit(value)` | Index of the lowest set bit from bit 1 up, 0 when none |
| `svGetTypeList(n)` | Address of image list `n` |
| `svImageListAlloc(list)` | First free entry of a list, or -1 |
| `svDrawSetState` | Writes CLAMP, ZBUF and ALPHA of the draw state packet |
| `svDrawSendStaticRef` | References the microprogram |
| `svSortReset` | Empties the depth buckets |
| `sefClipPlaneDistance` | Signed distance of a point from a clip plane |
| `sefClipEdgeToPlane` | Crossing point of an edge with a clip plane |
| `sefTransformClipPoint` | Transforms a point by the view matrix kept in vf21 to vf24 |
| `sefInitClipViewVolume` | Loads the clip planes of the camera into VU0 (`Vu0SetClipMatrices`) |
| `svProjectVertex(out, point)` | Projects a point to 12.4 fixed point screen coordinates and sets 0x8000 when it lies outside the unit cube. No caller |

## Functions without callers

Six functions of the two files are not reached from the main program or from
any overlay, neither by a call nor by a stored address.

| Function | File |
| --- | --- |
| `svSceneFlagsToggle` | `src/main/sv_scene_flags.c` |
| `lightSetLogDump` | `src/main/sv_scene_flags.c` |
| `sefLightSetsResetDefault` | `src/main/sv_get_image_item.c` |
| `sefLightSetsApply` | `src/main/sv_get_image_item.c` |
| `svImageListCreate` | `src/main/sv_get_image_item.c` |
| `svProjectVertex` | `src/main/sv_get_image_item.c` |

## Limits

| Limit | Value | Where |
| --- | --- | --- |
| Image lists | 44 (lists 0 to 43) | `svResourceTypeLists` |
| Lists for loaded files and map parts | 40 (lists 4 to 43) | `svRegisterResourceFile` |
| Entries per list | 140 | `SvTypeList` |
| Bytes per list | 5,084 | `SvTypeList` |
| Effect records | 40 | `sefEffectRecordCount` |
| Visible list | 80 entries cleared, 82 declared | `svVisibleSlots` |
| Lines of a record | 32 slots of 32 lines | `svCollectSortedLines` |
| Rows of a line | 256 | `pointHandles` |
| Depth buckets | 40, depth times 20 | `svDepthBuckets` |
| Depth nodes | 1,100 | `svDepthNodes` |
| Slots per run before a forced send | 430 (0x1AE) | `svDrawListTryFlush` |
| Quadwords per UNPACK | 256, longer runs split at 257 | `svDrawListEmit` |
| Draw list margin | 0x800 quadwords, 0x1000 in the viewers | `svDrawListBegin` |
| Draw list minimum | 0x200 quadwords, 0x400 in the viewers | `svDrawListBegin` |
| Microprogram | 594 quadwords | `svStaticRefQuadwordCount` |
| Clipped polygon | 9 vertices, 5 planes | `sefClipPolygon` |
| Video memory area of list 0 | 256 KB from byte 0x380000 | `svInitImageMapper` |
| Video memory area of other lists | 256 KB from byte 0x3C0000 | `svInitImageMapper` |
