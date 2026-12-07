# The model library

The model library draws every 3D model of Xenosaga Episode III. Characters, the E.S., enemies, field maps, props, event scenery and the models of the minigame all reach the screen through it. A model is a `.pxy` file loaded in memory. The game describes how one model is to be drawn this frame with a set of small setter calls (matrix, scale, transparency, light set, fog, shadow kind, texture block, clip planes), then hands the file to `pxySubmitModel`. The library copies the settings into a packet, decides which cameras see the model and which of its parts are visible, and files the parts into opaque and translucent draw lists. Once per frame `pxyFlush` walks those lists for each camera and builds the DMA chain that runs the VU1 microprograms and feeds the Graphics Synthesizer.

The library also owns the shadows of models (projected texture shadows, the soft circle under a character and the flattened planar shadow), the fog of models, the clip planes that cut a model in two, the "break-up" effect, the animated values stored in model files, the upload of every constant the VU1 programs read, a set of fixed GS register lists, and the VU0 helpers that keep a "current matrix" in the vector unit for fast point transforms. Many other parts of the game borrow these helpers: the fonts, the 2D menus and the effect system all build their GS packets with functions of `src/main/pxy_packet_state.c` and project points with the current matrix primitives of `src/main/cur_matrix_asm.c`.

The library code is spread over four source files. The prefixes `pxy`, `nml`, `xgl` and `_Cur` all appear inside them. The `nml` names (`nmlModelSetDrawMatrix`, `nmlPacketGsInit`) are the older public interface, and the `pxy` names are the internal functions. Both groups act on the same state.

[← Back to the overview](../README.md)

## Files

| File | Contents |
|------|----------|
| `src/main/nml_model_set.c` | The next-model state block `gPxyModelRenderStateStorage` and all its setters, `pxySubmitModel` and `pxyModelEnqueue`, the model header descrambler, the animated track values, the bounds, camera, part and fog tests, the batch tables and draw-entry lists, the projected and circle shadow set-up, the draw passes, `pxyFlush` and the module start-up `nmlModelConstruct`. |
| `src/main/pxy_packet_state.c` | The packet side: the choice of the VU1 microprogram, the per-camera, per-model and per-part uploads to VU1 memory, bone matrices, texture uploads, the GS register queue and its flush, fixed GS register lists (default draw state, frame clears, sprites, the shadow fade), the circle shadow quad, packet reservation and copy helpers, the direct queue and the packet usage percentages. |
| `src/main/cur_matrix_asm.c` | The current matrix primitives (`_CurMatrixSet`, `_CurSetViewScaleTrans`, `_CurRotTransPersClipScreen` and friends) that keep a matrix and a viewport in VU0 registers, plus three small packet builders: the circle shadow texture send, the movie frame state and the screen sample state. |
| `src/main/model_calc_clip.c` | Sphere-against-planes tests for cameras and parts (`_ModelCalcClipInitMat1`, `_ModelCalcClipMat1`), the fog and float projections of a point, the cubic and linear key interpolation `pxyKeyInterpolate` and the 3x3 normalizing transform `_CurMatrixMul33normXYZW`. |
| `include/main/nml_model_set.h` | The model file structures (`PxyModelHeader`, `PxyPart`, `PxyDrawPartRange`, `PxyTableEntry`, `TxyBlock`), the shadow projector `PxyShadow`, the draw packet `PxyDrawPacket`, the scratchpad work block `PxyDrawWork` and the flag names. |
| `include/main/pxy_packet_state.h` | The prototypes of the packet functions used by other files and the `GifQword` union. |
| `include/main/cur_matrix_asm.h` | The prototypes of the current matrix primitives used by other files. |

`src/main/model_calc_clip.c` has no header of its own. Its functions are declared where they are used.

## Using the library

Drawing a model takes two steps. During the frame the game fills the "next model" settings and submits the model. At the end of the frame the renderer flushes everything that was submitted. The settings are reset after every submit, so each model starts from the same defaults and only states what differs.

The actor code in `src/main/xenoActor.c` is the largest user and shows the full sequence. For each actor that has a model it calls, in this order:

1. `nmlModelSetDrawMatrix` with the actor's local matrix and `nmlModelSetScale` with its scale.
2. `pxySetReceiverPartList` when the actor has a colour index block.
3. `pxySetParentModel` with the parent actor's model when the actor is attached to another one. This sets the parent model, not a light (see [Parent models and the slot ring](#parent-models-and-the-slot-ring)). Otherwise it binds a light set with `nmlModelSetLight` and turns on point lights with `nmlModelSetFlagBit40` when the light is bright enough.
4. `nmlModelSetFogCol` and `nmlModelSetFogDist` when the actor carries its own fog.
5. `nmlModelSetStencil(1)`, `nmlModelSetZwrite(1)` and `nmlModelSetTransparency` when the actor is partly transparent. A transparency of zero or below aborts the model with `pxyAbortModel`.
6. `nmlModelSetHideMask` with the actor's part hide mask, `nmlModelSetSortOffset` and `pxySetModelPosition`.
7. `pxySetShadowMode` with the actor's shadow kind, and `pxySetPlaneParams` for the height range the projected shadow covers.
8. `xglPacketReserve` for the joint matrices of the frame, filled with the actor's motion, then `pxySetJointMatrices` and `pxySetMotionGlobalMatrices`.
9. `nmlModelSetTexture` with the actor's texture block.
10. The optional effects: clip planes (`pxySetClipPlaneWithAngle`, `pxyAddClipPlanePair`), the break-up (`pxySetBreakup`), the white fog flash (`pxyRenderStatusSetBit10`).
11. `pxySetAnimTime`, `pxyAddRenderLevel` and finally `pxySubmitModel`.
12. `pxyIsModelHidden` after the submit, to learn whether any camera sees the model.

A model file can carry a second model (the header field `subPackOffset`). The actor code submits it right after the first one, with `pxySetParentModel` pointing at the first model so that the second one shares its light, shadow and batches.

Simpler users skip most of the steps. The optional block display of `src/main/skillBoardBackground.c` and the shard field of `src/main/shardField.c` only set a matrix, the translucency, the transparency and the texture before `pxySubmitModel`, and call `pxyFlush` themselves to draw at once. The minigame board of `src/ov04/board_play.c` also sets z-writing and the animation time. The image items of the effect layer in `src/main/sv_get_image_item.c` copy a light set into the packet with `pxySetLightCopy` and add render level bits (see [the sv layer](sv.md)).

The frame side belongs to `xglRenderMove` in `src/main/xgl_render.c`. It adds a VIF interrupt marker (`pxyVif1EmptyPacketStart`), draws the 3D effects, calls `pxyFlush`, runs the final-packet callbacks, calls `pxyStateConsumeDirty` (a second, separate-only flush when some model asked for it), sends the fade, adds the closing marker (`pxyVif1EmptyPacketRestart`), sends the packet and, after the frame swap, calls `pxyResetAndDisablePending` to clear every list for the next frame. The rendering frame itself is described in [Rendering](../architecture/rendering.md).

The sequence below shows one actor model from the setters to the screen.

```mermaid
sequenceDiagram
    participant Actor as "xenoActor.c"
    participant State as "next-model block"
    participant Submit as "pxySubmitModel"
    participant Lists as "batches and draw entries"
    participant Flush as "pxyFlush"
    participant VU1 as "VIF1 / VU1 / GS"
    Actor->>State: nmlModelSetDrawMatrix, nmlModelSetScale
    Actor->>State: light, fog, transparency, shadow mode
    Actor->>State: joint matrices, texture block
    Actor->>Submit: pxySubmitModel(header)
    Submit->>Submit: descramble, tracks, bounds,<br/>camera and part visibility
    Submit->>Lists: copy 0x37 quadwords as the packet,<br/>file parts into entries, sort the batch
    Submit->>State: reset to defaults
    Note over Flush: once per frame, from xglRenderMove
    Flush->>Lists: walk the lists per camera
    Flush->>VU1: constants, matrices, MSCAL per part
```

Several frame-wide switches are set by the game loop rather than per model. `src/main/gameLoop.c` sets the field mode (`pxySetFieldMode(1)`), the shadow caster mode (`pxySetSyncMode(2)`), the global colour scale (`pxySetColorScale`) and the glow switch (`pxyEnableFlag8`) every frame, and drops cached texture maps with `pxySetTranslucentFirstAll` when its loop flags ask for it. The title screen, the event viewer, the decoration viewer, the E.S. battle and the minigame set their own combinations. These switches live in the `drawFlags` word and are listed in [Frame options](#frame-options).

## Model data

### The pxy header

A `.pxy` file starts with a header of 0x4B0 bytes, followed by the tables it points to. The table below lists the fields that the library reads. The fields end at +0x107 and the rest of the header is zero (the complete byte layout, checked on every model of the discs, is on [Models and textures](../formats/models-and-textures.md)). Every table is found by an offset from the start of the file, so a model can be used where it was loaded. The file must be 16-byte aligned. `pxySubmitModel` rejects a model whose address is not a multiple of 16, whose first three bytes are not `pxy`, or whose version times ten is not above zero. The format itself is covered in [Models and textures](../formats/models-and-textures.md). The table below lists what the library reads.

| Offset | Type | Name | Meaning |
|--------|------|------|---------|
| 0x00 | char[4] | `magic` | `"pxy"`. The library compares the low 24 bits of the first word with 0x797870. |
| 0x04 | float | `version` | Must give a positive value when multiplied by 10. |
| 0x08 | u32 | `flags` | Model flags (next table). Bit 31 means the file is still scrambled. |
| 0x0C | u32 | `fileSize` | Size of the file in bytes. The descrambler walks this many bytes. |
| 0x10 | char[0x20] | `name` | Model name. |
| 0x30 | int | `layerCount` | Number of draw layers. Parts are entered layer by layer. |
| 0x34 | int | `hideMaskCount` | Number of hide mask bits the map code clears. |
| 0x3C | int | `offset3C` | Offset of the mesh entry table: entries of 0x20 bytes with the offset and size of a VU1 data stream, a material index and a bounding sphere. |
| 0x40 | int | `partOffset` | Offset of the 0x60-byte part records. |
| 0x48 | int | `partCount` | Number of parts. |
| 0x54 | int | `rangeOffset` | Offset of the two part ranges (opaque and translucent). |
| 0x58 | int | `offset58` | Offset of the material table, records of 0x60 bytes. It is 0x4F0 in every model of the discs. The bone id lists of skinned parts are not here: they are in the geometry records at 0x6C. |
| 0x5C | int | `nJointMatrix` | Number of joint matrices. The assert text `pPxyHead->nJointMatrix` in `src/main/xenoActor.c` gives the original field name. |
| 0x60 | int | `geometryCount` | Number of geometry records. |
| 0x64 | int | `jointMatrixOffset` | Offset of the bind matrices the actor multiplies with its motion. |
| 0x68 | int | `entryMatrixOffset` | Offset of the default part matrices (0x40 bytes each). |
| 0x6C | int | `geometryOffset` | Offset of the 0x70-byte geometry records. Each starts with its name and carries the joint list that `pxyPacketUploadBoneMatrices` reads. |
| 0x70 | int | `offset70` | Offset of the default joint matrices, used when the caller gives none. |
| 0x74 | int | `offset74` | Offset of the track table header of the animated values. |
| 0x78 | int | `offset78` | Offset of the offset list of the animated value tracks. |
| 0x80 | Vector4 | `sphere` | Bounding sphere, centre in xyz and radius in w. |
| 0x90 | float | `minX` | Lower x of the bounding box. |
| 0x98 | float | `minZ` | Lower z of the bounding box. |
| 0xA0 | float | `maxX` | Upper x of the bounding box. |
| 0xA8 | float | `maxZ` | Upper z of the bounding box. |
| 0xC0 | int | `waterFlag` | Offset of the water chunk (magic `WAT `, size at 0xC4), 0 when the model has none. The library only tests it: when it is not zero it calls `tiWaterObjectUpdate` (see [Animation](animation.md)). |
| 0xC8 | int | `trackOffset` | Offset of the track table header of the best-branch entries. Zero in every model of the discs, like `entryOffsets` and `sortEntryOffset`. |
| 0xCC | int | `entryOffsets` | Offset of the offset list of the best-branch entries. |
| 0xD0 | int | `subPackOffset` | Offset of a second model inside the file, 0 when there is none. |
| 0xE8 | int | `sortEntryOffset` | Offset of the sort entries used to order translucent part groups. |
| 0xF8 | int | | Offset of the parts animation chunk (magic `PAM `, size at 0xFC), which the actor code hands to the motion package (see [Actors](actors.md)). Not read by the library itself. |
| 0x100 | int | | Offset of a chunk with the magic `CULL` (size at 0x104), the occlusion volumes of a map model. The pxy functions do not read it. `xglCullingMapLoad` in `src/main/face_point.c` loads its volumes when a field map is set up, and `xglCullingCheck` then hides the parts of map models and second models that lie behind them (see [xgl: The culling map](xgl.md#the-culling-map) and [Models and textures: The CULL chunk](../formats/models-and-textures.md#the-cull-chunk)). |

The model flags decide how the whole model is treated. The bits the library tests are listed here. A model can have several of them.

| Bit | Effect in the library |
|-----|-----------------------|
| 0x1 | Overlay model (with 0x80). Parts are entered only when at least one camera sees them. The VU1 program of mode 1 is used. No projected shadow is built and the fog does not scale the vertex alpha. |
| 0x2 | Occlusion test through `xglCullingPollCheck` and distance fade in the field (see [Fading by distance](#fading-by-distance)). With shadow modes 1, 4 and 5 it adds render level 0x80. |
| 0x4 | The file carries animated value tracks (`offset74` and `offset78`). |
| 0x8 | Always visible. Part spheres are transformed by their part matrix before the test. |
| 0x10 | The file carries best-branch entries (`trackOffset` and `entryOffsets`). |
| 0x20 | Z-write. Sets the z-write batch bit 0x8000000. |
| 0x40 | Water reflection model. When the frame asked for a texture copy pass (draw flag 0x2) it sets draw flag 0x1, the reflection pass. Its batches get bit 0x4000000. |
| 0x80 | Always visible, and with 0x1 an overlay model. The second part mask applies to it. |
| 0x100 | Glow model. With draw flag 0x8 it sets draw flag 0x4. Its batches get bit 0x2000000. |
| 0x200 | Translucent parts form groups (a leader part and its followers). Batches get bit 0x800000. |
| 0x400 | Screen-sampled parts. Sets render status 0x1000. |
| 0x481 | Any of these bits also sets render status 0x1000. |
| 0x800 | Early mode-4 pass. Sets draw flag 0x8000 and batch bit 0x20000. |
| 0x1000 | Translucent groups are depth sorted with the sort entries. |
| 0x2000 | Per-geometry break-up mask. The actor code builds a bit mask of the geometry records whose word at +0x20 has bit 0x100000. |
| 0x80000000 | The file is still scrambled. |

Not every bit is used by the files of the discs. Bits 0x10, 0x40, 0x1000 and 0x2000 are set in no model. Bits 0x8 and 0x80 are set on exactly the 310 second models, the copies inside a map file that carry the animated parts. Two more bits, 0x1000000 and 0x2000000, are set in a few models and are not tested by the library.

### Parts

A model is drawn part by part. A part is one block of VU1 data in the file (a mesh piece with one material), with its bounds, its matrix index and its flags. Parts are 0x60 bytes long and stored as an array at `partOffset`.

| Offset | Type | Name | Meaning |
|--------|------|------|---------|
| 0x04 | s16 | `entryIndex` | Index into the entry table of the model, which gives the offset and size of the part's VU1 data. |
| 0x08 | s8 | `layer` | Draw layer. Also selects the texture set of the part. |
| 0x10 | s16 | `matrixIndex` | Index of the part matrix and the bit of the hide mask that hides the part. |
| 0x14 | s16 | `index` | Index into the per-part flag bytes of the packet. |
| 0x18 | u32 | `flags` | Part flags (next table). |
| 0x1C | s8 | `styleLevel` | Style level, sent to VU1 with the part style. |
| 0x20 | Vector4 | `boundsMin` | Lower corner of the part box. |
| 0x30 | Vector4 | `boundsMax` | Upper corner of the part box. |
| 0x40 | Vector4 | `sphere` | Part sphere, centre and radius. |

The other bytes of the record are not read by the library. The part flags tested by the draw code are these.

| Bit | Meaning |
|-----|---------|
| 0x4 | Drawn only in shadow draw mode 1. |
| 0x8 | Bone-local part. Its matrix is multiplied by the inverse of the first bone before it is used. |
| 0x10 | Opaque only. Skipped when the whole model is drawn translucent. |
| 0x20, 0x40 | The part is marked visible to the camera even when its sphere is outside. With 0x200 they also mark followers of a translucent group. |
| 0x80 | Leader of a translucent group. Also clears the frame to grey before the part. |
| 0x100 | Clears the frame to black before the part. |
| 0x200 | Excluded from translucent groups. |
| 0x1000 | Does not receive projected shadows. |
| 0x2000 | Drawn only in shadow draw mode 2. |
| 0x4000 | Frame mask part, sent with frame masks. |
| 0x8000 | Screen-sampled part. |
| 0x10000 | Drawn only in draw mode 4. |
| 0x20000 | Shadow caster in caster mode 2. |
| 0x40 | Drawn with the frame buffer alpha bit (FBA) on. |
| 0x80000 | Drawn without fog. |
| 0x200000 | Not a shadow receiver in the field. |

Bit 0x40 has two uses: inside `pxyDrawBatch` it turns on FBA, and in translucent groups it marks a follower. Which use applies depends on the pass.

### Part ranges and layers

The table at `rangeOffset` holds two 0x20-byte ranges. Range 0 lists the opaque parts and range 1 the translucent parts, each as a first index (+0x14) and a count (+0x18) into the part array. The other fields of a range are not read.

Inside a range the parts carry a layer number from 0 to `layerCount` minus one. Opaque parts are entered in rising layer order, translucent parts in falling layer order, so the last layer is drawn first and the first layer is drawn on top. With render level 0x2 a model with translucent groups enters only its last layer.

### Entries and geometry records

The entry table is an array of 0x20-byte `PxyTableEntry` records. Each gives an offset from the start of the file (+0x00) and a size in quadwords (+0x04). When a part is drawn, `pxyDrawPartData` adds a DMA reference to exactly that block, so the part data goes from the model file to VU1 without a copy.

The geometry records (0x70 bytes, at `geometryOffset`) start with a zero-ended name. `cfeModelFindPart` returns the index of the first record whose name matches a given string, and `pxyGetEntry` returns the address of record number n, both after checking the `pxy` magic. No other file calls them. The library itself uses the geometry count for the hide mask and the per-geometry fog factors.

### Joint and part matrices

A model can be skinned. The header gives the number of joint matrices `nJointMatrix` and their bind matrices at `jointMatrixOffset`. The actor code reserves room for that many matrices in the packet buffer (four quadwords each), multiplies the actor's motion matrices with the bind matrices, and passes the result with `pxySetJointMatrices`. When no joint matrices are given, the library uses the default set at `offset70`.

Each part also has a part matrix, chosen by `matrixIndex`. The caller can give its own array with `nmlModelSetPartMatrices`. Otherwise the library uses the default part matrices of the file at `entryMatrixOffset`. The part matrix places the part inside the model and is used for the part sphere test of always-visible models and for the model matrix sent to VU1.

A third pointer, the global matrices set with the second argument of `pxySetJointMatrices` and by `pxySetMotionGlobalMatrices`, gives the motion matrices in world space. The library uses their translation rows for the camera fallback test and the depth of sorted translucent groups.

### Animated values

A model with header flag 0x4 carries animated values. They drive material and texture changes inside the VU1 programs without touching the model data. The track table at `offset74` starts with a weight (float) and a count, and `offset78` is a list of record offsets. Each record is laid out like this.

| Offset | Type | Name | Meaning |
|--------|------|------|---------|
| 0x00 | int | `keyCount` | Number of keys. |
| 0x04 | int | `minTime` | Start of the loop. |
| 0x08 | int | `maxTime` | End of the loop. |
| 0x10 | int | `time` | Own clock, 24.8 fixed point. |
| 0x14 | float | `leafValue` | The value of a record without keys. |
| 0x18 | s8 | `trackValueKind` | How the result is rounded or wrapped. |
| 0x19 | s8 | `trackValueMode` | Nonzero when the value comes from the caller instead of the keys. |
| 0x20 | Vector4[] | `keys` | Keys: x time, y value, z incoming slope, w outgoing slope. |

`pxyUpdateHeaderTracks` evaluates every record once per frame. A model that is already in the list of tracked headers is only updated again when the caller set a time with `pxySetAnimTime` (render status 0x100), so a model drawn twice in a frame does not advance twice. For each record:

1. A record with a nonzero mode takes its value from the caller (next paragraph) and skips the rest.
2. The record clock advances by 256 (one frame) unless the library is paused (`pendingFlag`).
3. The time is the caller's animation time when status 0x100 is set, otherwise the record clock converted to frames.
4. The time is wrapped into the loop with `fmodf` over `maxTime - minTime`, plus `minTime`.
5. `pxyInterpolateKeys` evaluates the keys at that time (see [Key interpolation](#key-interpolation)).
6. Kind 2 adds 0.5 when the fraction of the result is 0.5 or more. Kinds 0 and 1 wrap the result into the range from -8 to 8.
7. The value goes into slot k + 1 of the 80-float array `trackValues` (20 quadwords), which is sent to VU1 at address 0x370.

A record with mode 1 copies one of two caller values instead: kind 0 takes the value set by `pxySetTrackCallerValues` as its first argument, kind 1 the second argument. The actor code passes its focus coordinates there, so a model can follow the actor's focus point (for example eyes that look at a target). `pxySetTrackCallerValues` sets these two track inputs.

```mermaid
flowchart TD
    A["record k"] --> B{"trackValueMode != 0"}
    B -- yes --> C["kind 0: value A of pxySetTrackCallerValues<br/>kind 1: value B"]
    B -- no --> D["clock += 256 unless paused"]
    D --> E["time = animTime or clock / 256"]
    E --> F["wrap into minTime .. maxTime"]
    F --> G["pxyInterpolateKeys"]
    G --> H{"kind"}
    H -- 2 --> I["round half up"]
    H -- "0 or 1" --> J["wrap into -8 .. 8"]
    H -- other --> K["keep"]
    C --> L["trackValues[k + 1]"]
    I --> L
    J --> L
    K --> L
    L --> M["VU1 0x370, 20 quadwords"]
```

### Best-branch entries

Header flag 0x10 adds a second kind of animated data. The table at `trackOffset` has the same header (weight and count), and `entryOffsets` lists entries of this form.

| Offset | Type | Name | Meaning |
|--------|------|------|---------|
| 0x00 | int | `count` | Number of branches, at most 31. |
| 0x04 | int | `loopStart` | Loop start in frames. |
| 0x08 | int | `loopEnd` | Loop end in frames. |
| 0x0C | int | `time` | Own clock, 24.8 fixed point. |
| 0x10 | int[31] | `partOffsets` | Offsets of the branch records (same layout as the track records). |
| 0x8C | s8 | `frozen` | Nonzero stops the entry. |

Each frame the clock advances by 256 unless paused or frozen. Past `loopEnd` it jumps back by the loop length, and below `loopStart` it is clamped to the start. Every branch is then evaluated at the clock time (a branch without keys gives its leaf value), and the largest value wins. The library stores the largest value, the index of the winning branch and the branch count in one quadword of `trackBestRecords`. Four of these quadwords are sent to VU1 at 0x37C. The VU1 program uses them to pick one of several alternatives, which suits blended expressions or switching texture frames.

### The txy texture block

The textures of a model come in a separate `txy` block, set with `nmlModelSetTexture`. The block must be 16-byte aligned and start with `txy`. Its header is 16 bytes, followed by 32 set offsets, so the first set starts at 0x90.

| Offset | Type | Name | Meaning |
|--------|------|------|---------|
| 0x00 | char[4] | `magic` | `"txy"`. |
| 0x04 | int | `setCount` | Number of texture sets. |
| 0x08 | u32 | `size` | Size of the block in bytes. |
| 0x0C | u32 | `flags` | Bit 31 set while the block is still scrambled. |
| 0x10 | int[] | `setOffset` | One offset per layer, to the texture set of that layer. |

The first time a block is set while bit 31 is on, `nmlModelSetTexture` walks every byte from offset 16 to `size`. A byte of 1 becomes 0xFF, any other nonzero byte is decremented, and zero bytes stay zero. Then bit 31 is cleared, so the work happens once per loaded block. The upload of the texture sets is described in [Texture upload](#texture-upload).

### The header scramble

Model files can be stored scrambled. Bit 31 of the flags marks such a file, and `pxyUnscrambleHeader` restores it in place the first time it is submitted. It is also called by the actor loaders in `src/main/xenoActor.c` and `src/main/XenoActorEvent.c` for the model and its sub-model right after loading. The descrambling has two passes over the whole file, with the first 16 bytes left alone.

The first pass undoes a byte shuffle. For every byte index i from `fileSize - 1` down to 16 it computes a partner index:

```
j = (((2121 * i - 909) * (i - 1) + 0x16253495) - 1) % i      (32-bit unsigned arithmetic)
```

When both bytes are nonzero and j is 16 or more, the two bytes are swapped. Zero bytes never move, so the large zero areas of a model stay in place.

The second pass undoes a swap inside each 32-bit word. For word i from 4 to the end, when the word is not zero, two of its bytes are exchanged as given by row `i % 8` of the table `pxyHeaderShuffleTable`: {0,1}, {1,2}, {2,3}, {3,0}, {0,2}, {1,3}, {2,0}, {3,1}. Finally bit 31 is cleared.

```mermaid
flowchart LR
    A["flags bit 31 set"] --> B["pass 1: for i = size - 1 down to 16<br/>j = formula(i) % i<br/>swap bytes i and j if both nonzero"]
    B --> C["pass 2: for word i = 4 .. size / 4<br/>swap two bytes by row i % 8"]
    C --> D["clear bit 31"]
```

## The next-model block and the packet

All settings of the model being prepared live in one large global, `gPxyModelRenderStateStorage` (the source also calls it `pxyState`). The block holds three things at once: the next-model settings, the frame lists filled by every submit, and the work tables of the flush. It is about 120 KB long.

The next-model settings are laid out so that one part of them can be copied as a whole. `pxySubmitModel` copies the 0x37 quadwords (0x370 bytes) that start at offset 0x300 into the packet buffer with `xglPacketCopy16`. That copy is the "packet" of the model, a `PxyDrawPacket`. Every field of a packet sits 0x300 bytes below the field of the block it was copied from: the render status at block offset 0x300 becomes packet offset 0x00, the model header at 0x314 becomes 0x14, the track values at 0x4F0 become 0x1F0. After the copy the block is reset to its defaults with `pxyResetGlobals`, so the next model can be described from scratch while the copy waits in the packet buffer for the flush.

```
gPxyModelRenderStateStorage
+0x00000  light set (0x180 bytes)                  copied in by pxyModelRenderStateLoadLight
+0x00180  lightSlotTable[24] (quadwords)
+0x00300  ┌ renderStatus, camera, shadow mode ...    ┐
          │ pointers into the model file           │
          │ alpha values, shadow values            │  0x370 bytes copied
          │ render level, clip planes, fog          │  to the packet buffer
          │ draw matrix, inverse, scale            │  by pxySubmitModel
          │ camera visibility and fog factors      │
          │ fog colour and parameters, position    │
          │ track values, best records             │
+0x00670  └ ─────────────────────────────────────── ┘
+0x00670  batch counts, slot index, sort offset
+0x00694  pendingFlag (pause), drawFlags, callbacks, camera, draw pass ...
+0x00700  drawCallbacks[16]
+0x00740  boundSphere, global fog colour and parameters
+0x00770  overlayBatches[32], shadowBatches[32], separateBatches[32]
+0x00A70  batchTables[2]: 256 batches of 0x20 bytes each, plus a tail
+0x04A90  slots[4]: the ring of recently submitted packets
+0x04AD0  entryQueue[3035]: the direct send queue (16 bytes each)
+0x10880  flagSearchHeaders[256]: tracked headers start at index 52
+0x10D50  drawEntryTable[6656]: opaque 0 .. 4095, translucent 4096 .. 6655
+0x1DD50  resetWork[0x30]
```

### The fields of the next-model block

The light set at the start is the default light. `pxyModelRenderStateLoadLight` copies 0x180 bytes over it, which is how a scene installs its light for all models that do not bring their own. The light set layout is described in [The xgl library](xgl.md).

The fields from 0x300 on are the ones a submit copies. The ones the library reads are listed below with their packet offset. Fields not listed are not used by the library code.

| Block | Packet | Type | Name | Meaning |
|-------|--------|------|------|---------|
| 0x300 | 0x00 | u32 | `renderStatus` | The status bits of the model (next section). |
| 0x304 | 0x04 | int | `activeCameraIndex` | The studio camera the model is entered for. Its position gives the batch depth. Set by `nmlModelSetCamera`. |
| 0x308 | 0x08 | int | `shadowMode` | The shadow kind, 0 to 5. In the packet it is called `drawMode`. |
| 0x30C | | pointer | `hideMask` | One bit per part matrix. A set bit hides the parts of that matrix. Set by `nmlModelSetHideMask`. |
| 0x310 | | pointer | `secondPartMask` | One byte per part matrix. Zero hides the part, other values give its second-pass strength. Set by `nmlModelSetPartStrengths`. |
| 0x314 | 0x14 | pointer | `modelHeader` | The model file. |
| 0x318 | 0x18 | pointer | `partRanges` | The two part ranges. |
| 0x31C | 0x1C | pointer | `headerTable58` | The material table (`offset58`). |
| 0x324 | 0x24 | pointer | `parts` | The part array. |
| 0x328 | | pointer | `defaultPartMatrices` | The part matrices of the file. |
| 0x32C | | pointer | `defaultJointMatrices` | The joint matrices of the file. |
| 0x330 | 0x30 | pointer | `jointMatrices` | The joint matrices of this frame. |
| 0x338 | 0x38 | pointer | `partVisibilityFlags` | One byte per part: bits 0 to 3 are the four cameras, bit 0x40 marks a merged translucent follower, bit 0x80 means visible. Reserved in the packet buffer. |
| 0x33C | 0x3C | pointer | `secondPartFlags` | One byte per part, copied from `secondPartMask`. 0xFF means the part has no second pass. |
| 0x340 | 0x40 | pointer | `txyBlock` | The texture block. |
| 0x348 | | pointer | `parentHeader` | The parent model. Set by `pxySetParentModel`. |
| 0x34C | 0x4C | float | `reflTransparency` | A second alpha factor, multiplied into the vertex alpha scale and faded by distance. Set by `nmlModelSetReflectTransparency`. |
| 0x350 | 0x50 | float | `transparency` | The transparency given to `nmlModelSetTransparency`. |
| 0x354 | 0x54 | float | `mainAlpha` | A copy of the transparency, faded with the model. It is the main alpha of the model, used for the vertex alpha and the circle shadow. |
| 0x360 | 0x60 | float | `shadowAlpha` | The strength of the shadow. |
| 0x364 | 0x64 | pointer | `partMatrices` | The part matrices. In the packet it is called `boneMatrices`. |
| 0x368 | | float | `trackCallerA` | First caller value for the animated tracks. |
| 0x36C | | float | `trackCallerB` | Second caller value for the animated tracks. |
| 0x370 | 0x70 | pointer | `geometryFogFactors` | Per-geometry fog factors, four ints per geometry. |
| 0x374 | 0x74 | pointer | `currentLight` | The light set of the model. Defaults to the light set at the start of the block. |
| 0x380 | 0x80 | u64 | `alphaRegValue` | A GS ALPHA register value. |
| 0x388 | 0x88 | u64 | `alphaRegAddress` | The GS register address 0x42 (ALPHA_1). With `alphaRegValue` it forms an A+D pair sent to VU1 0x3DB. |
| 0x390 | 0x90 | pointer | `currentShadow` | The shadow projector. |
| 0x394 | 0x94 | int | `renderLevel` | The render level bits (see [Render level bits](#render-level-bits)). |
| 0x398 | | float | `modelScaleMax` | The largest scale component. |
| 0x39C | | float | `animTime` | The time given to `pxySetAnimTime`. |
| 0x3A0 | | int | `clipEnabled` | Set by `pxySetClipEnabled`. Not read by the library. |
| 0x3A4 | 0xA4 | float | `shadowPlaneHeight` | Height of the planar shadow plane. |
| 0x3A8 | 0xA8 | pointer | `shadowMatrix` | The planar shadow matrix of mode 3. |
| 0x3AC | 0xAC | int | `frameMask` | GS frame write mask of the model. |
| 0x3B4 | 0xB4 | s16 | `clipPlaneCount` | Number of clip planes, at most 2. |
| 0x3B6 | 0xB6 | u16 | `breakupMode` | Break-up direction (2 reverses it). |
| 0x3B8 | 0xB8 | pointer | `clipPlanes` | The clip plane table. |
| 0x3BC | | pointer | `globalMatrices` | Joint matrices in world space. |
| 0x3C0 | 0xC0 | float | `breakupProgress` | Break-up time factor. |
| 0x3C4 | 0xC4 | pointer | `breakupMask` | Geometry mask of the break-up. |
| 0x3C8 | 0xC8 | float | `breakupScale` | Break-up plane distance scale. |
| 0x3CC | 0xCC | float | `breakupPush` | Break-up push strength. |
| 0x3D0 | 0xD0 | float | `shadowHeightLower` | Lower height of the shadow receivers, relative to the model. |
| 0x3D4 | 0xD4 | int | `secondPartBitMask` | Set by `nmlModelSetSecondPartBitMask`. The packet reads it as a pointer to a bit mask of part matrices drawn only outside mode 4. |
| 0x3D8 | 0xD8 | float | `shadowHeightUpper` | Upper height of the shadow receivers. |
| 0x3DC | | float | `fadeMetric` | The size of the model on screen (see [Fading by distance](#fading-by-distance)). |
| 0x3E0 | 0xE0 | pointer | `receiverPartList` | A list of up to 16 part indices ended by 0xFF. When set, the projected shadow of this model falls only on receiver parts whose index is in the list. Set by `pxySetReceiverPartList`. |
| 0x3E4 | 0xE4 | int | `stateFlags3E4` | The packet flags: 0x1 no translucent pass, 0x4 untextured, 0x8 glow. |
| 0x3E8 | 0xE8 | float | `fadeAlpha` | Fade value sent to VU1 0x3CE. |
| 0x3F0 | 0xF0 | matrix | `drawMatrix` | Model to world. |
| 0x430 | 0x130 | matrix | `drawInverseMatrix` | World to model. |
| 0x470 | | Vector4 | `modelScale` | The scale. |
| 0x480 | 0x180 | int[4] | `cameraVisible` | Nonzero where a camera sees the model. |
| 0x490 | 0x190 | int[4] | `cameraFog` | Fog factor per camera, out of 4080. |
| 0x4A0 | 0x1A0 | Vector4 | `fogColor` | Fog colour. |
| 0x4B0 | 0x1B0 | Vector4 | `fogParams` | Fog parameters, sent to VU1 0x39C. |
| 0x4C0 | 0x1C0 | Vector4 | `modelPosition` | Centre of the bounding sphere, radius in w. |
| 0x4D0 | 0x1D0 | int | `preDrawHook` | A value latched by `pxyLatchValueA`. The packet reads it as a function pointer called before the model is drawn. |
| 0x4E0 | 0x1E0 | int | `postDrawHook` | A value latched by `pxyLatchValueB`. The packet reads it as a function pointer called after the model is drawn. |
| 0x4F0 | 0x1F0 | float[80] | `trackValues` | Animated values, sent to VU1 0x370. |
| 0x630 | 0x330 | quadword[4] | `trackBestRecords` | Best-branch results, sent to VU1 0x37C. |

`secondPartBitMask` is stored as an int and read by the packet as a pointer. `preDrawHook` and `postDrawHook` are the packet's `preDraw` and `postDraw` hooks. No file in the game calls `pxyLatchValueA`, `pxyLatchValueB` or `nmlModelSetSecondPartBitMask`, so these hooks stay zero in practice. `frameMask` is the frame write mask: it is set to -1 for render level 0x10, which masks every colour bit so that the model writes only depth.

### Render status bits

`renderStatus` is the main flag word of a model. Setters turn bits on, and the submit derives more from the model flags. It is copied into the packet and into the batch flags.

| Bit | Set by | Meaning |
|-----|--------|---------|
| 0x1 | `nmlModelSetFogCol`, `nmlModelSetFogDist`, global fog, white fog | Fog is on. Fog factors are computed and the fog constants are sent. |
| 0x2 | `pxySetShadowMode` with modes 1, 4, 5, `pxyHideModel` | The model is drawn to every enabled camera. For shadow casters the projector clears it again when the shadow box is outside the view. |
| 0x4 | `nmlModelSetStencil`, the size fade | Translucent. All parts go into the translucent list. |
| 0x8 | `nmlModelSetZwrite` | Z-write for translucent parts. |
| 0x10 | camera test, frozen models | Hidden. No camera sees the model. |
| 0x20 | submit | The light has no horizontal direction (x and z both zero). |
| 0x40 | `nmlModelSetFlagBit40` | Point lights are sent. |
| 0x80 | `nmlModelSetAlphaReg` | The ALPHA_1 pair at 0x80 of the packet is sent to VU1 0x3DB. |
| 0x100 | `pxySetAnimTime` | The caller gave an animation time. |
| 0x400 | `pxyRenderStatusSetBit10` | White fog: fog colour 255, 255, 255 and fog factor 0xA00 on every camera. Used for a flash. |
| 0x800 | `pxyEnableRenderFlag800` | Always visible, with part spheres moved by their part matrices. |
| 0x1000 | header flags 0x400, 0x1, 0x80 | The model has screen-sampled parts. |
| 0x2000 | `pxySetClipPlaneWithAngle` | One-sided clip planes. |
| 0x4000 | `pxyAddClipPlanePair`, the shadow receiver test | Clip plane pairs. |
| 0x8000 | `pxySetBreakup` | The break-up effect. Selects VU1 program 2. |
| 0x10000 | `pxyEnableRenderFlag10000` | Sends flag bit 0x400 to VU1. |
| 0x20000 | `pxyEnableRenderFlag20000` | Drawn in mode 4, the early pass. |
| 0x40000 | `pxyEnableRenderFlag40000`, draw flag 0x400 | The translucent parts are drawn before the shadows and the overlay models. |
| 0x80000 | `nmlModelSetFlagBit80000` | A soft halo around the model after it is drawn. |
| 0x200000 | `nmlModelSetFlagBit200000` | Always visible. Also sends flag bit 0x400 to VU1. |
| 0x1000000 | mode 3 pass | Temporary: the planar shadow is being drawn. |
| 0x10000000 | shadow pass | Temporary: the model is drawn into its shadow texture. |
| 0x20000000 | receiver pass | Temporary: the model is drawn as a shadow receiver. |

### Render level bits

`renderLevel` is a second flag word. The actor code passes its own value with `pxyAddRenderLevel` and adds 0x2 and 0x40 from its draw flags. The effect layer adds 0x4, 0x8, 0x100 and 0x200.

| Bit | Meaning |
|-----|---------|
| 0x1 | Sends flag bit 0x100 to VU1. |
| 0x2 | Only the last translucent layer of a grouped model is entered. |
| 0x8 | Always visible. The four camera bits are set on every part. |
| 0x10 | The model writes only depth (frame mask -1) and is sorted to the front of the list. |
| 0x40 | Separate batch: the model is drawn apart from the sorted list (batch flag 0x100000). |
| 0x80 | Joint fallback: when the sphere test fails, the joints are tested one by one. Added by the submit for header flag 0x2 with a projected shadow. |
| 0x100 | Ignores the global fog. |
| 0x200 | Depth test GEQUAL instead of GREATER. |
| 0x800 | Faded out: part style 1. Set by the size fade when the alpha reaches zero. |
| 0x1000 | Fade by size between 209000 and 223000. |

### Frame options

`drawFlags` holds options for the whole frame. They are cleared only by `pxyClearEntryTable`, which runs from `pxyResetAndDisablePending` at the end of every frame, so callers set them again each frame. Some of them are set by the submit from the model flags.

| Bit | Set by | Meaning |
|-----|--------|---------|
| 0x1 | submit | Water reflection pass: header flag 0x40 with draw flag 0x2. `pxyWaterReflectionPendingGet` reads it. |
| 0x2 | `pxyRequestTextureCopyPass` | A water model asked for the reflection pass (`src/main/TiWater.c`). |
| 0x4 | submit, `pxyGlowPendingSet` | Glow pass. `pxyGlowPendingGet` is read by `src/main/gifState.c`. |
| 0x8 | `pxyEnableFlag8` | Glow models (header flag 0x100) start the glow pass. |
| 0x10 | `pxySetFieldMode` | Field mode: shadow fading, box shapes and receiver tests change, models with header flag 0x2 fade by size, VU1 program 3 is used (the Scene program of [VU1 microcode](#vu1-microcode)). |
| 0x20 | `nmlModelSetFogFarDist`, `nmlModelSetGlobalFogCol` | Global fog for every model without its own (and without level 0x100). |
| 0x40 | `pxySkipTextureUpload` | No texture uploads, and the untextured GIF tag templates are used. |
| 0x80 | `pxySetBlackFog` | Black fog: the fog colour is cleared and VU1 flag 0x800 is sent. |
| 0x100 | `pxyStateConsumeDirty` | The flush draws only the separate batches. |
| 0x200 | `pxySkipGlowDraw` | The glow pass into the work buffer draws nothing. |
| 0x400 | `pxySetTranslucentFirstAll` | Every model gets render status 0x40000. |
| 0x800 | `pxyEnableFrameMaskPass` | Enables the depth-only redraw of opaque parts that have part flag 0x10 and not 0x800. |
| 0x1000 | `pxyForceCameraVisibleSet` | Every model counts as visible. |
| 0x2000 | `pxySetOverlayAlphaMaskMode` | The glow pass draws into the display buffer with FBA. |
| 0x4000 | `pxyRequestFrameClearOnly` | The reflection and early passes clear their frame but draw no models, and the main pass ends by clearing the colour channels again, so only the depth and the alpha written by the models remain. No file calls it. |
| 0x8000 | header flag 0x800, `pxyEnableRenderFlag20000` | The early mode-4 pass runs. |
| 0x20000 | `pxySetShadowUploadFlag` | Set by the test map of `src/main/Gtest.c`. Not read by the library. |
| 0x40000 | `pxySetReceiverHeightPlanesOff` | No height clip planes on the shadow receivers in field mode. |
| 0x80000 | `pxyEnableFlag80000` | VU1 program 4. Models with header flag 0x2 fade by size. |
| 0x100000 | `pxyEnableRenderFlag40000` | The shadows are drawn before the overlay translucent parts. |
| 0x400000 | `pxyEnableFlag400000` | Shadow receivers are not tested against the shadow box. |
| 0x800000 | `pxyEnableFlag800000` | The main pass does not clear the frame first. |

Most of these setters have names that only repeat the bit they set. The more descriptive ones are not always right either. `pxySetFieldMode` turns on the field mode, `pxySkipGlowDraw` skips the glow pass, `pxySetTranslucentFirstAll` moves translucent parts ahead of the shadows, and `pxySetReceiverHeightPlanesOff` only removes the receiver height planes.

The flags `pxyEnableFlag8` and `pxySetFieldMode` are set every frame by the field loop of `src/main/gameLoop.c`, by the event code of `src/main/XenoActorEvent.c`, by the title screen of `src/ov01/title.c`, by the E.S. battle of `src/ov02/robo_battle.c` and by the battle slots of `src/ov02/battleMapRecord.c`. The decoration viewer of `src/main/modelViewer.c` and the title screen also set `pxyEnableFlag800000` to keep the frame they draw behind the models. The effect code of `src/main/sefGeometry.c` switches the field mode off and sets `pxyEnableFlag80000` for one of its scenes.

### Resets and module start

`nmlModelConstruct` starts the library. It runs from `xglRenderInit` in `src/main/xgl_render.c`. It clears the profile switch, the packet slots and the counters, enables camera 0 only, loads the default light set (`xglLightSetDefaults`), clears the light slot table with x = 1 in its first seven rows, clears the batch tables, builds the circle shadow texture (`CONSTRUCT_CIRCLR_SHADOW`) and installs two final-packet callbacks in the render state: `pxyFrameCopyCallback` at index 14 and `pxyPlayEntryGroupFive` at index 13 (see [Rendering](../architecture/rendering.md)).

Three levels of reset exist.

| Function | When | What it clears |
|----------|------|----------------|
| `pxyResetGlobals` | After every submit, on every rejected submit, from `pxyAbortModel` | The next-model settings: identity draw matrix, unit scale, transparencies 1.0, camera fog 0xFF0 on all four cameras, shadow heights 0.5 above and -1.0 below, shadow scale 1.0, every pointer cleared, the light set pointer back to the default light, and 0x30 bytes of work. |
| `pxyInitGlobals` | Each frame, through `pxyInitModuleState` | `pxyResetGlobals`, then caster mode 1, translucent cursor 0x1000, opaque cursor 0, the model and tracked-header counts. |
| `pxyClearEntryTable` | Each frame, through `pxyInitModuleState` | The global colour back to (1, 1, 1, 1), the direct send entries and their group mask, the pause flag, the 16 draw callbacks, the frame options and the single draw callback. |

`pxyResetAndDisablePending` runs at the end of `xglRenderMove`. It calls `pxyInitModuleState` (packet slots, globals, entry table, batch tables), clears the flush-done flag and turns off the pending packet mode. Everything a model submitted therefore lives for exactly one frame.

### The setters

The table lists every setter of the next-model block. Each acts on the model that will be submitted next.

| Function | Effect |
|----------|--------|
| `nmlModelSetDrawMatrix(m)` | Copies the model-to-world matrix. |
| `nmlModelSetScale(v)` | Stores the scale and its largest component. The largest component scales the bounding sphere and the part spheres. |
| `nmlModelSetTexture(txy)` | Sets the texture block (see [The txy texture block](#the-txy-texture-block)). |
| `nmlModelSetStencil(on)` | Status 0x4: the model is translucent. |
| `nmlModelSetZwrite(on)` | Status 0x8: translucent parts also write depth. |
| `nmlModelSetTransparency(a)` | Clamps a to 0..1 and stores it as the transparency and the main alpha. |
| `nmlModelSetReflectTransparency(a)` | Clamps a to 0..1 and stores it as the second alpha factor. No file calls it. |
| `nmlModelSetLight(light)` | Sets the light set of the model. |
| `pxySetLightCopy(light)` | Copies a light set into the packet buffer and uses the copy. |
| `nmlModelSetFlagBit40()` | Status 0x40: point lights. |
| `nmlModelSetFogCol(c)` | Fog colour and status 0x1. |
| `nmlModelSetFogDist(near, far, min, max)` | Fog parameters and status 0x1 (see [Fog](#fog)). |
| `nmlModelSetHideMask(mask)` | The hide mask, one bit per part matrix. |
| `nmlModelSetPartStrengths(mask)` | The second part mask, one byte per part matrix. |
| `nmlModelSetPartMatrices(matrices)` | The part matrices. No file calls it. |
| `nmlModelSetSortOffset(d)` | Added to the batch depth. |
| `nmlModelSetCamera(i)` | The studio camera used for the depth. No file calls it. |
| `nmlModelSetAlphaReg(alpha)` | An ALPHA_1 register value for the model and status 0x80. |
| `nmlModelSetFlagBit80000()` | Status 0x80000: the halo of the model. |
| `nmlModelSetFlagBit200000()` | Status 0x200000: always visible. |
| `nmlModelSetTexProreal()` | Packet flag 0x1: no translucent pass. No file calls it. |
| `pxySetModelPosition(p)` | The centre used for the bounds of a skinned model. |
| `pxySetParentModel(header)` | The parent model. |
| `pxySetReceiverPartList(list)` | The part index list of the shadow receivers. |
| `pxySetJointMatrices(joints, global)` | Joint matrices and their world-space versions. |
| `pxySetMotionGlobalMatrices(m)` | The motion matrices in world space. |
| `pxySetAnimTime(t)` | The time of the animated values, status 0x100. |
| `pxySetTrackCallerValues(a, b)` | The two caller values of the animated tracks. |
| `pxyAddRenderLevel(bits)` | ORs render level bits. |
| `pxySetShadowMode(mode, alpha, height, scale)` | The shadow kind. Ignored when alpha is not positive. |
| `pxySetPlaneParams(upper, lower)` | The receiver heights of the projected shadow. |
| `pxySetClipPlaneWithAngle`, `pxyAddClipPlanePair`, `pxySetBreakup` | Clip planes and the break-up (see [Clip planes and the break-up](#clip-planes-and-the-break-up)). |
| `pxyHideModel()` | Marks the model hidden (status 0x10) unless render level 0x10 is set: it stays out of the sorted lists and `pxyIsModelHidden` reports it. It also sets status 0x2. |
| `pxyRenderStatusSetBit10()` | White fog flash. |
| `pxySetStateFlag4()` | Packet flag 0x4: untextured. |
| `pxyStateSetFlag3E4Bit3()` | Packet flag 0x8: the model joins the glow pass. |
| `pxyStateSetDirty()` | Asks for the separate-only second flush. The actor code adds render level 0x40 at the same time. |
| `pxyAbortModel()` | Drops all settings. |
| `pxyIsModelHidden()` | After a submit, 1 when no camera sees the model. |

## Submitting a model

`pxySubmitModel(header)` turns the next-model settings into a packet and files the parts of the model into the frame lists. It returns 0 when the model was accepted (also when it was faded out) and 1 when it was refused. The steps are always the same.

1. **Checks.** The active camera of the model must exist, fewer than 256 models may have been submitted this frame, the opaque batch table must have room (256 batches), the header must be 16-byte aligned, start with `pxy` and have a positive version. A failed check resets the settings and returns 1.
2. **Descramble and tracks.** `pxyUnscrambleHeader` and `pxyUpdateHeaderTracks` run (see [Model data](#model-data)).
3. **Frame flags from the model.** Header flag 0x40 with draw flag 0x2 sets draw flag 0x1 (water reflection). Header flag 0x100 with draw flag 0x8, or packet flag 0x8, sets draw flag 0x4 (glow). Header flag 0x800 sets draw flag 0x8000 (early pass).
4. **Status from the model and the frame.** Global fog is copied in when draw flag 0x20 is set and render level 0x100 is not. Header flags 0x400, 0x1 or 0x80 set status 0x1000. Header flag 0x2 with a projected shadow adds level 0x80. Level 0x10 sets the frame mask to -1. Draw flag 0x80 clears the fog colour to black. Draw flag 0x400 sets status 0x40000. Status 0x400 sets fog and a white fog colour. A light whose horizontal direction is zero sets status 0x20.
5. **Pointers into the file.** Parts, ranges, channel table, geometry records, default part and joint matrices, track tables.
6. **Per-model buffers.** The per-geometry fog factor table (status 0x800 or header flags 0x88, with fog on), the part visibility bytes (all set to 0x80), and the second part bytes when a second part mask is given (all set to 0xFF). These live in the packet buffer, so they are freed with it.
7. **Model space clip planes.** When status 0x2000, 0x4000 or 0x8000 is set, every clip plane is moved into model space (see [Clip planes and the break-up](#clip-planes-and-the-break-up)).
8. **Parent or bounds.** A model with a parent takes the light, the shadow, the shadow matrix and, when it has none, the texture block of its parent. A model without a parent takes a new slot and gets its bounds, its camera visibility and its fog factors computed.
9. **Fading by size.** The two fade rules of the next section can drop the model or make it translucent.
10. **Part visibility.** The per-part camera bits are computed, then the hide mask and the second part mask clear the visible bit of hidden parts.
11. **Default joints.** A skinned model without joint matrices uses the default joints of the file.
12. **Shadow set-up.** For models without a parent, modes 1, 4 and 5 build the shadow projector (unless the model is an overlay model) and mode 3 builds the planar shadow matrix.
13. **Packet.** The 0x37 quadwords from 0x300 are copied into the packet buffer.
14. **Batches.** A new opaque and a new translucent batch are opened, or the parent's batches are reused. Batch flags are derived.
15. **Draw entries.** Every visible part is entered into the opaque or the translucent list, layer by layer.
16. **Sorting.** The new batch is linked into the right list, the entry cursors advance and the settings are reset.

```mermaid
flowchart TD
    S["pxySubmitModel(header)"] --> C{"camera, counts,<br/>alignment, magic"}
    C -- fail --> X["pxyResetGlobals, return 1"]
    C -- ok --> D["pxyUnscrambleHeader<br/>pxyUpdateHeaderTracks"]
    D --> F["frame flags and status<br/>from header flags"]
    F --> P{"parentHeader set"}
    P -- yes --> Q["take light, shadow, texture<br/>from the parent slot"]
    P -- no --> R["new slot<br/>pxyCalcModelBounds<br/>pxyCalcCameraVisibility"]
    Q --> G["pxyCalcFogFactors"]
    R --> G
    G --> H{"size fade"}
    H -- "fully faded" --> X0["pxyResetGlobals, return 0"]
    H -- visible --> V["pxyCalcPartVisibility<br/>hide mask, second mask"]
    V --> SH["shadow projector or<br/>planar shadow matrix"]
    SH --> K["copy 0x37 quadwords<br/>to the packet buffer"]
    K --> E["enter parts into<br/>opaque and translucent entries"]
    E --> L["pxyDrawSlotSortBatch"]
    L --> Z["pxyResetGlobals, return 0"]
```

`pxyModelEnqueue` is a reduced variant. It skips the header checks, the descrambler, the parent search, the fog factors, the fading, the shadows and the translucent groups, and it appends the batch at the end of the list (`pxyDrawSlotAppendBatch`) instead of sorting it. No file of the game calls it.

### Parent models and the slot ring

The library remembers the last four packets in a small ring, `slots[4]`. Each slot holds a packet pointer and the indices of its opaque and translucent batches. A new model without a parent takes the next slot.

A model with a parent (set with `pxySetParentModel`) searches the ring backwards from the newest slot for a packet whose header is the parent header. When found, the child shares the parent's light set, shadow projector, shadow matrix and texture block, and its parts are appended to the parent's batches instead of opening new ones. The batch flags get bit 0x400000 to mark the shared batch, and the parent's translucent batch gets bit 0x80000000 and the child's z-write bit. A child model gets no bounds of its own, no camera test and no shadow of its own. It is drawn together with its parent, in the parent's place in the depth order.

The actor code uses this for weapons and attached pieces (an actor with a parent) and for the second model of a file (`subPackOffset`). Because the ring has four entries, a parent must have been submitted no more than four models earlier.

```mermaid
flowchart LR
    subgraph ring["slots[4]"]
        S0["slot 0<br/>packet A<br/>batch 12 / 12"]
        S1["slot 1<br/>packet B<br/>batch 13 / 13"]
        S2["slot 2<br/>packet C<br/>batch 14 / 14"]
        S3["slot 3<br/>empty"]
    end
    N["child model<br/>parentHeader = B"] -- "search back<br/>from slotWriteIndex" --> S1
    S1 --> J["append parts to<br/>batches 13 and 13<br/>batch flag 0x400000"]
```

### Bounds and camera visibility

`pxyCalcModelBounds` computes the bounding sphere in world space. The centre is the header sphere centre for a rigid model, or the position given with `pxySetModelPosition` for a skinned model, moved by the draw matrix. The radius is the larger of the radii of the model and its sub-model, times the largest scale component. The two shadow receiver heights are made absolute by adding the model's y. Finally the size metric is computed (next section).

`pxyCalcCameraVisibility` tests the sphere against each of the four studio cameras that is enabled in `pxyCameraEnabled` (only camera 0 is enabled at start, and only `pxySetCameraEnabled` changes that, which no file calls). For each camera:

- Status 0x800, level 0x8, header flags 0x8 or 0x80, status 0x200000 or draw flag 0x1000 make the camera see the model at once.
- Otherwise the sphere is tested against the six planes of the camera volume with `_ModelCalcClipMat1`. A model with header flag 0x2 must also pass the occlusion test `xglCullingPollCheck`.
- When the sphere is outside and the model has level 0x80, world-space joints and no field mode, each joint position is tested as a point with radius 1. One joint inside is enough.
- Status 0x2 always makes the camera see the model.

When no camera sees the model and nothing forces it, status 0x10 is set. Status 0x10 is also set for a model marked by `pxyHideModel` unless render level 0x10 is set. A model with status 0x10 still gets a packet, but its parts are entered only when status 0x2 is also set, and the sorted lists skip it. `pxyIsModelHidden` returns 1 after such a submit, and the actor code keeps that in its own flags.

### Part visibility

`pxyCalcPartVisibility` fills the visibility byte of every part. The byte starts at 0x80 (visible). For each enabled camera the part sphere is tested against the camera volume and the camera's bit (1, 2, 4 or 8) is set when the part is inside.

- For models with status 0x800 or header flags 0x8 or 0x80, each part sphere is moved by the draw matrix times the part matrix first, and the occlusion test runs when culling is on.
- For other models the part sphere is scaled by the largest scale component and tested in model space (the volume planes are moved into model space by `_ModelCalcClipInitMat1`). Overlay models (header flag 0x1) also run the occlusion test.
- Skinned models (joint matrices present) and level 0x8 set all four camera bits on every part, because the part spheres do not follow the bones.
- Parts with part flag 0x20 or 0x40 get the camera bit even when they are outside.

After that, the hide mask (`nmlModelSetHideMask`) clears the visible bit of every part whose matrix index has its bit set, for models with fewer than 256 geometry records. For header flag 0x80, the second part mask (`nmlModelSetPartStrengths`) gives each part a byte from its matrix index. A zero byte hides the part, and the byte is kept in `secondPartFlags` for the second pass.

The draw code tests the camera bit again for each entry, so a part that one camera cannot see costs no VU1 time for that camera.

### Fading by distance

The library fades models by their size on screen rather than by plain distance. `pxyCalcFadeMetric` projects the centre of the bounding sphere with camera 0 and computes:

```
fadeMetric = screenZ * radius / tan(fov / 2)
```

`screenZ` is the integer depth of the projected point, which grows as the point comes closer to the camera. The metric therefore grows when the model is closer, larger, or seen through a narrower field of view. A point behind the camera gives 10000000.

Two fade rules use it.

| Rule | Condition | Below the low value | Between | Above the high value |
|------|-----------|---------------------|---------|----------------------|
| Header fade | Draw flag 0x10 or 0x80000, and header flag 0x2 | The second alpha and the fade value become 0, render level 0x800 is set | Both scale by 1 - (1073000 - metric) / (1073000 - 839000) | Unchanged |
| Level fade | Render level 0x1000 | The model is dropped, the submit returns 0 | Status 0x4 is set and every alpha scales by 1 - (223000 - metric) / (223000 - 209000) | Unchanged |

A third rule belongs to the shadow projector: in field mode a projected shadow is dropped when the metric is below 139000 and fades out between 139000 and 173000 (see [Projected shadows](#projected-shadows)).

## Draw entries and batches

### Draw entries

A draw entry is 8 bytes: a part pointer and a packet pointer. All entries of the frame live in one table of 6656 entries. Entries 0 to 4095 belong to opaque batches and entries 4096 to 6655 to translucent batches. Two cursors (`opaqueEntryCursor` starting at 0, `translucentEntryCursor` starting at 0x1000) mark where the next model writes. When a range is full, the remaining parts of the model are dropped.

The entries of a model are written in this order:

1. When the model is not translucent, every visible part of range 0 goes into the opaque batch, layer 0 first.
2. When the model is translucent (status 0x4), every visible part of range 0 without part flag 0x10 goes into the translucent batch instead, layer 0 first.
3. Unless packet flag 0x1 is set, the parts of range 1 go into the translucent batch, the last layer first.

Overlay models (header flag 0x1) only enter parts that some camera sees. A hidden model (status 0x10 without 0x2) enters nothing.

### Translucent groups

A model with header flag 0x200 groups its translucent parts. A part with part flag 0x80 leads a group. The parts right after it with flags 0x40 or 0x200 follow it: they are entered right after the leader, even when they are not visible on their own, and get the merged bit 0x40 in their visibility byte so they are not entered a second time. The group ends at the next leader or at the first part without those flags. Parts with part flag 0x200 alone are not entered. This keeps the pieces of one translucent object (for example a glass surface and its edges) together in the draw order.

### Sorting translucent parts inside a model

A model with header flag 0x1000 and a sort entry table (`sortEntryOffset`) sorts its translucent parts by depth. The sort entry table has one record per part matrix. Each record gives a sort key, a matrix index and a position. Parts with a negative key are not sorted.

1. The translucent parts of the layer are entered as usual and counted.
2. Consecutive parts with the same key form one item. Consecutive items form a group, which ends at a part with a negative key or at the end of the layer. A group holds at most 32 items, and there are at most 8 groups.
3. Each item's position is moved by the draw matrix (and by the world-space joint of its matrix index when the model has one), and its depth is the distance to the camera.
4. The items of each group are sorted by descending depth with a bubble sort.
5. The entries are copied back group by group in the new order.

The result is that the far pieces of a translucent object are drawn before the near ones.

```mermaid
flowchart TD
    A["translucent parts of one layer<br/>entered in file order"] --> B["split into items<br/>by sort key"]
    B --> C["split into groups<br/>at negative keys"]
    C --> D["item depth = distance<br/>from camera to item position"]
    D --> E["bubble sort each group<br/>far to near"]
    E --> F["copy entries back<br/>in sorted order"]
```

### Batches

A batch is the set of entries of one model in one pass. Batches live in two tables of 256 batches each, one for the opaque pass and one for the translucent pass. A submit opens one batch in each table at the same index. Each batch is 0x20 bytes.

| Offset | Type | Name | Meaning |
|--------|------|------|---------|
| 0x00 | s16 | `firstDrawEntry` | First entry in the entry table. |
| 0x02 | s16 | `drawEntryCount` | Number of entries. |
| 0x04 | float | `depth` | Distance from the camera position to the model centre plus the sort offset. Only the opaque batch carries it. |
| 0x08 | u32 | `batchFlags` | The render status of the model plus the batch bits below. |
| 0x0C | pointer | `packet` | The packet of the model. |
| 0x10 | s16 | `unk10` | Index of the previous batch in the sorted list, -1 for none. |
| 0x12 | s16 | `nextBatch` | Index of the next batch in the sorted list, -1 for none. |
| 0x14 | pointer | `translucent` | In the opaque batch, the translucent batch of the same model. |

The last 8 bytes are not used.

The batch bits added by the submit tell the draw code what work a batch needs.

| Bit | Set when | Effect |
|-----|----------|--------|
| 0x20000 | header flag 0x800 or status 0x20000 | Drawn in mode 4. |
| 0x100000 | render level 0x40 | Separate batch. |
| 0x400000 | the batch is shared with a child model | Matrices are uploaded per part. |
| 0x800000 | header flag 0x200 | Translucent groups. |
| 0x2000000 | header flag 0x100 or packet flag 0x8 | Drawn in the glow pass (mode 2). |
| 0x4000000 | header flag 0x40 | Drawn in the water reflection pass (mode 1). |
| 0x8000000 | header flag 0x20 or status 0x8 | Z-write parts are drawn first in the translucent pass. |
| 0x40000000 | status 0x800 or 0x8000, header flags 0x8 or 0x80 | Matrices are uploaded for every part. |
| 0x80000000 | the model has per-geometry fog factors, or a translucent batch shared with a child | Flags and fade are uploaded for every part. |

When a batch has none of the bits 0x6920000 and the packet has no glow flag, the draw code uses a short path that does not test the draw modes at all. With bits 0xC0400000 it still uploads matrices and fog per part, and without them it only uploads the texture, the bones and the part style before each part.

### The batch lists

`pxyDrawSlotSortBatch` files the new batch in one of three places.

- Overlay models (header flags 0x1 or 0x80) go into `overlayBatches` (up to 32). They are drawn before and after the sorted list, in submit order, and the shadow pass uses them as the receivers of projected shadows, which fits large scenery such as the field map.
- Batches with bit 0x100000 go into `separateBatches` (up to 32). They are drawn only by the separate flush.
- All other batches go into the sorted list, a doubly linked list through `unk10` and `nextBatch` that starts at `firstBatch`. The list is kept sorted by falling depth: a new batch is inserted before the first batch that is nearer than itself, so the farthest model is drawn first. A batch whose model has render level 0x10 is always inserted at the head, and new batches never pass it, so depth-only models are drawn before everything else. Batches whose model has a shadow mode are also added to `shadowBatches` (up to 32).

The 32-entry lists have no bound check of their own, so they rely on the scenes staying within the limit.

```mermaid
flowchart TD
    B["new opaque batch"] --> O{"header flags & 0x81"}
    O -- yes --> OL["overlayBatches[]<br/>submit order"]
    O -- no --> SP{"batch flag 0x100000"}
    SP -- yes --> SL["separateBatches[]"]
    SP -- no --> SM{"shadow mode != 0"}
    SM -- yes --> SH["also shadowBatches[]"]
    SM -- no --> L
    SH --> L["sorted list<br/>firstBatch, far to near<br/>level 0x10 at the head"]
```

### Direct sends

Other code can put ready-made VIF data into the model flush with `nmlModelDirectSend(key, data, quadwords)` and its variants. The library keeps up to 3048 requests in `entryQueue` (16 bytes each). The key decides three things:

- Bit 0 clear: the data is copied into the packet buffer, so the caller may reuse its buffer. Bit 0 set: the data is sent in place.
- `(key % 12) / 2` is the group, 0 to 5.
- `key / 12` is the row. Row 1 marks data that is a list of A+D register pairs.

`nmlModelDirectSendWithFlag` adds a send flag, which the filtered groups compare with the camera number, and `nmlModelDirectSendWithState` adds the DMA tag bits of the reference. After the flush of the frame has run (`flushDoneFlag`), new requests are dropped until the frame is reset.

The groups are sent at fixed points of the frame.

| Group | When | How |
|-------|------|-----|
| 3 | At the start of `pxyFlush` | All entries, by reference. |
| 4 | Main pass of each camera, after the overlay opaque models | Entries whose send flag is the camera. Row 1 as register pairs. |
| 0 | Main pass, after the sorted opaque models | Same filter. |
| 1 | End of the main pass | Same filter. |
| 2 | End of `pxyFlush` | All entries. |
| 5 | Final-packet callback 13, after the frame's other packets | All entries. |

The only user is the drop shadow and circle shadow code of `src/main/actorGroundShadow.c`, which sends its set-up, its quads and its restore lists with keys 8 and 9 (group 4, row 0, copied and in place). With send flag 0 they are drawn for camera 0 only.

## Flush

`pxyFlush` draws everything that was submitted during the frame. `xglRenderMove` calls it once per frame, and a few scenes call it directly to draw at once (the optional blocks, the shard field). It runs these steps:

1. Starts the profile entry `"pxyFlush"` (see [Rendering](../architecture/rendering.md) for the profiler).
2. Resets the packet counter, enters the plain VU1 program, and sends the global colour scale (`pxySetColorScale`) to VU1 0x341.
3. Sends the frame options to the packet side: black fog (draw flag 0x80) through `pxySetBlackFogFlag`, the rotation step of the break-up (draw flag 0x40 also selects the untextured templates), field mode (0x10) and program 4 (0x80000), and the pause flag.
4. Calls `xglCullingIdleHook` when the light set was marked dirty with `pxyStateSetLightDirty`.
5. Queues the default draw state, then sends direct group 3.
6. When anything was submitted (models, direct sends or draw callbacks), calls `pxyRenderModelBatches` once for each of the four cameras.
7. Sends direct group 2 and resets the light bank (`xglLightColorScaleInvalidate`).
8. Ends the profile entry, draws the profile when it is switched on, and clears it.
9. Records the statistics: packets sent, the fill of the packet buffer by size and by cursor, and the use of the opaque and translucent entry ranges in percent. The getters `pxyStatFlushSubmitCountGet` to `pxyStatTranslucentEntryUsagePercentGet` return them. No file calls the getters.
10. Sets `flushDoneFlag` and enables the pending packet mode.

`pxyStateConsumeDirty`, called by `xglRenderMove` after the final-packet callbacks, runs a second flush when some model called `pxyStateSetDirty` during the frame. It sets draw flag 0x100 first, so the second flush draws only the separate batches.

```mermaid
flowchart TD
    A["pxyFlush"] --> B["profile, plain program,<br/>colour scale, frame options"]
    B --> C["default draw state<br/>direct group 3"]
    C --> D{"anything submitted"}
    D -- yes --> E["for camera 0 .. 3:<br/>pxyRenderModelBatches"]
    D -- no --> F
    E --> F["direct group 2<br/>xglLightColorScaleInvalidate"]
    F --> G["profile end, statistics,<br/>flushDoneFlag = 1"]
```

### One camera

`pxyRenderModelBatches` draws one camera. It stops at once when the camera does not exist in the studio or is not enabled in `pxyCameraEnabled`. Otherwise it clears the texture, model and matrix caches, sends the camera constants (`pxyPacketCacheCamera`), enters the plain program and queues the default draw state. Then it runs up to four passes, each with its draw mode and target frame.

| Pass | Condition | Target | Draw mode | Frame clear |
|------|-----------|--------|-----------|-------------|
| Water reflection | Draw flag 0x1 | Work buffer | 1 | Flags 3 (colour and alpha) |
| Early pass | Draw flag 0x8000 | Display buffer | 4 | Flags 3, only for cameras other than 0 or with the reflection pass |
| Main pass | Always | Display buffer | 0 | Flags 11 (colour, alpha, depth), skipped with draw flags 0x8000 or 0x800000 |
| Glow | Draw flag 0x4 | Work buffer, or the display buffer with draw flag 0x2000 | 2 | Flags 7 (black) into the work buffer, or a grey clear of the display alpha |

Each pass sets the scissor to the camera window, sends the VU1 constants of the camera (`xglPacketInitVuState`), clears, calls `pxyDrawBatches` and restores the full scissor.

- The water reflection pass draws into the work buffer, then copies it with two textured quads: the camera window of the work buffer is drawn into the top-left quarter of the display buffer, and that quarter is copied back into the work buffer. The water program reads the result as its reflection texture (see [Animation](animation.md)).
- The early pass runs before the main pass when a model asked for mode 4. After it, the single draw callback (`pxySetDrawCallback`, used by `src/main/TiWater.c` to draw its water) is called with the camera number.
- The main pass draws mode 0 and then calls every registered draw callback (16 slots, filled by `pxyRegisterDrawCallback`, which refuses duplicates) and the single draw callback unless the early pass already called it. With draw flag 0x4000 it then clears the colour channels.
- The glow pass draws mode 2 into the work buffer, which the screen effects then blur and add (see [Screen effects](screen-effects.md)). With draw flag 0x2000 it draws into the display buffer instead, with the alpha correction flag (FBA) on.

With draw flag 0x100 none of these run. The camera then only draws its separate batches in mode 3 (`pxyDrawSeparateBatches`).

```mermaid
flowchart TD
    A["pxyRenderModelBatches(camera)"] --> B{"camera exists<br/>and enabled"}
    B -- no --> Z["return"]
    B -- yes --> C{"draw flag 0x100"}
    C -- yes --> SEP["pxyDrawSeparateBatches(3)<br/>display buffer"]
    C -- no --> W{"draw flag 0x1"}
    W -- yes --> W1["mode 1 into work buffer<br/>copy through two quads"]
    W -- no --> E
    W1 --> E{"draw flag 0x8000"}
    E -- yes --> E1["mode 4 into display buffer<br/>single draw callback"]
    E -- no --> M
    E1 --> M["clear 11, mode 0 into display buffer<br/>16 draw callbacks"]
    M --> G{"draw flag 0x4"}
    G -- yes --> G1["mode 2 glow<br/>work buffer or display alpha"]
    G -- no --> Y["done"]
    G1 --> Y
```

### The order inside a pass

`pxyDrawBatches(drawMode, frameBase)` draws all lists in a fixed order. A batch is drawn for a camera when the camera is enabled with value 1 or is the model's own camera, and the model's visibility for that camera is set. The mode also filters whole batches: mode 4 needs status or batch bit 0x20000, mode 1 needs batch bit 0x4000000 and mode 2 needs batch bit 0x2000000. Before every batch, the fill of the packet buffer is checked. When either measure passes 85 percent the pass stops, so a crowded frame loses its last models instead of overflowing.

1. **Overlay models, opaque.** In submit order. In mode 0 the packet's pre-draw and post-draw hooks run around each one.
2. **Direct group 4** (mode 0 only).
3. **Sorted list, opaque.** Far to near. Models with status 0x10 are skipped. A packet with flag 0x4 switches to the untextured GIF tag templates (`pxyPacketUploadGifTemplates(1)`) and the next textured packet switches back. Models with status 0x80000 get a halo (see [The halo of a model](#the-halo-of-a-model)).
4. **Direct group 0** (mode 0 only), after the frame mask is reset.
5. **Sorted list, translucent, early.** Only models with status 0x40000. For each: the z-write parts, the screen-sampled parts, the translucent batch, then the depth-only frame mask parts of the opaque batch.
6. **Shadows** when draw flag 0x100000 is set (mode 0 only): projected shadows, circle shadows, planar shadows.
7. **Overlay models, translucent.** The z-write parts, the screen-sampled parts, then the translucent batch.
8. **Overlay models, second pass.** The opaque and then the translucent batches again through `pxyDrawBatchPass`, which draws only the parts that have a second part byte.
9. **Shadows** when draw flag 0x100000 is not set (mode 0 only).
10. **Sorted list, translucent.** All models without status 0x40000, far to near, with the same steps as in 5.
11. **Direct group 1** (mode 0 only).

Packet flag 0x1 keeps a model out of steps 5 and 10.

```mermaid
flowchart TD
    O1["1 overlay opaque"] --> G4["2 direct group 4"]
    G4 --> SO["3 sorted opaque<br/>far to near"]
    SO --> G0["4 direct group 0"]
    G0 --> T1["5 sorted translucent<br/>status 0x40000 only"]
    T1 --> SA{"draw flag 0x100000"}
    SA -- yes --> SH1["6 shadows"]
    SA -- no --> OT
    SH1 --> OT["7 overlay translucent"]
    OT --> O2["8 overlay second pass<br/>pxyDrawBatchPass"]
    O2 --> SB{"draw flag 0x100000"}
    SB -- no --> SH2["9 shadows"]
    SB -- yes --> T2
    SH2 --> T2["10 sorted translucent<br/>the rest"]
    T2 --> G1["11 direct group 1"]
```

### Drawing a batch

`pxyDrawBatch(mode, batch, frameBase, frameMask)` draws the entries of one batch. It points the scratchpad work block (`PxyDrawWork` at the start of the scratchpad) at the batch, clears the model and matrix caches, writes FRAME_1 and FRAME_2 with the target frame and the packet's frame mask, sends the per-model state (`pxyPacketUploadModelState`) and selects the VU1 program. Then for each entry:

1. Parts with a second part byte other than 0xFF are left for the second pass.
2. Parts that the current camera does not see are skipped.
3. The draw mode decides which parts belong to it:
   - part flag 0x4 parts are drawn in mode 1 and only there
   - part flag 0x2000 parts are drawn in mode 2 and only there, and in mode 2 a part needs that flag unless the packet has the glow flag 0x8
   - mode 3 stops at the first entry unless the batch is a separate batch
   - mode 4 draws exactly the parts of models with status 0x20000 or the parts with part flag 0x10000. With a mode-4 part mask (`secondPartBitMask`), the parts whose matrix bit is set stay in the other modes.
4. In the translucent pass, part flag 0x80 clears the frame to grey first (`pxyFrameClearAlphaMsb`).
5. Part flag 0x4000 writes its own frame mask. Without part flag 0x1000 every channel is masked, so the part writes only depth. With part flag 0x1000 the alpha channel is masked. A part with flags 0x200 and 0x1000 but not 0x4000 is skipped.
6. FBA_1 is set to 1 for parts with part flag 0x40, otherwise to the alpha correction flag of the pass.
7. The texture and fog are uploaded unless textures are off (draw flag 0x40 or packet flag 0x4), then the bone matrices.
8. The matrices are uploaded when the batch needs them per part or the packet changed, and the flags and fade when the batch has per-geometry fog.
9. Part flag 0x80000 draws the part without fog: the fog bit is cleared in the packet, the flags are sent again, and both are restored after the part.
10. The part style is sent and `pxyDrawPartData` starts the VU1 program on the part's data.
11. After a frame mask part the packet's frame mask is restored. In the translucent pass, part flag 0x100 clears the frame to black after the part.

At the end the frame mask is reset and the matrix cache cleared.

`pxyDrawBatchPass` is the same loop for the second pass. It draws only the parts that do have a second part byte, sets the cache value to 1, and sends the flags with `pxyPacketUploadFlagsWithStrength`, which scales the alpha by the part's byte divided by 255. A part can therefore be drawn a second time at its own strength, which the actor code uses for its part alpha (`nmlModelSetPartStrengths` with the actor's `partAlpha`).

### The halo of a model

A model with status 0x80000 (`nmlModelSetFlagBit80000`) gets a soft halo around its outline. The actor code sets it for actors with draw flag 0x200000, and the title screen for its models.

1. Before the batch, `pxyFrameClearAlphaMsb` runs with the packet's frame mask and FBA_1 is set to 1, so every pixel the model writes gets alpha bit 7 set.
2. The batch is drawn normally, then FBA_1 goes back to 0.
3. For each band of half the screen height, the band of the frame is copied into the texture page at `texture_base`.
4. The frame band is drawn into that page again, shifted right, left, down and up by a texel offset, with an alpha blend. The alpha test passes only source pixels with alpha 0x80 or more, so only the model's pixels are smeared outwards. The shift and the blend alpha come from the first entries of `gPxyBlurTexelShifts` and `pxyBlurPassAlphaTable`. The loop over these tables runs one time.
5. The band is drawn once more without shift or blend, under the same alpha test, so the model's own pixels stay sharp in the page.
6. The page is drawn back into the frame with the destination alpha test. It passes only where the frame alpha bit is clear, which is outside the model. The smeared copy therefore shows only as a soft rim around the model, while the model itself and the rest of the frame keep their pixels.

### Special parts in the translucent pass

Three helpers run around each translucent batch in modes 0, 2 and 4.

- `pxyDrawZwriteParts` draws, before the translucent batch, the parts of z-write models (status 0x8 or batch bit 0x8000000) or with part flag 0x2, with every colour channel masked. Part flag 0x100000 excludes a part. The VU1 constants of mode 8 turn off the destination alpha test and turn on z writing. The translucent parts then draw over their own depth, so overlapping pieces of one translucent model hide each other correctly.
- `pxyDrawScreenSampledParts` runs for models with status 0x1000. It first draws the shown frame (the display buffer) as a 128 by 128 sprite into the texture page, then sends the screen sample state (`nmlPacketSendScreenSampleState`) and draws the parts with part flag 0x8000. These parts read the shrunken copy of the screen as their texture, for refraction and heat-haze looks.
- `pxyDrawFrameMaskParts` runs only with draw flag 0x800. It redraws the opaque parts with part flag 0x10 (and without 0x800) with every channel masked and the alpha reference at 64, then restores the alpha reference 117. These parts lay their depth down again after the translucent batch.

### Separate batches

`pxyDrawSeparateBatches` draws the separate batches of one camera: first all opaque batches with draw pass 0, then the translucent ones with their z-write and screen-sampled parts. It is used by the separate-only flush with draw mode 3. In that mode `pxyDrawBatch` draws a separate batch normally (the mode 3 stop only applies to other batches).

### The frame copy callback

`pxyFrameCopyCallback`, installed as final-packet callback 14, copies the whole frame from `flip_base` to `display_buffer_base` with a GS local-to-local transfer when `frameCopyRequest` is set, and clears the request. The request is set by `pxyStatFrameCopyRequestSet`, which no file calls, so the copy does not happen in the shipped game.

## Shadows

A model can have one of five shadow kinds. `pxySetShadowMode(mode, alpha, planeHeight, scale)` chooses it for the next model. A call with an alpha of zero or less is ignored, so a shadow can be faded out by its alpha alone. The actor code maps its own shadow kind to these modes: actor kind 1 gives mode 1, kind 9 mode 5, kind 8 mode 4, kind 2 mode 2 and kind 3 mode 3. The alpha passed is the product of two actor values, and the actor skips the shadow while its distance fade is below 0.7.

| Mode | Kind | How it is drawn |
|------|------|-----------------|
| 0 | None | |
| 1 | Projected texture, darkening | The model is drawn into a small texture seen from the light, then the receivers are drawn again with that texture, multiplying the frame. In field mode the receivers are cut to the height range of the shadow. |
| 2 | Circle | A soft dark disc is drawn on the ground under the model. |
| 3 | Planar | The model is flattened onto a horizontal plane along the light direction and drawn into the frame alpha, which then darkens the frame. |
| 4 | Projected texture, subtractive | As mode 1, but the shadow colour is subtracted from the frame and scaled by the camera fog. |
| 5 | Projected texture, darkening, without height cut | As mode 1, without the receiver height planes. |

Modes 1, 4 and 5 also set status 0x2, so a shadow caster is drawn to every enabled camera. Its own shadow pass then decides whether the shadow is visible.

Only a model without a parent gets a shadow. A child model shares its parent's projector.

The shadows are drawn by the main pass of each camera, either before or after the overlay translucent parts (draw flag 0x100000). `pxyDrawShadowPass` draws the projected shadows, `pxyDrawCircleShadows` the circle shadows and `pxyDrawMode3Pass` the planar ones, always in this order.

### Projected shadows

A projected shadow needs a projector, a `PxyShadow` block of 0x36 quadwords in the packet buffer. `pxySetupShadowProjector` builds it during the submit.

| Offset | Type | Name | Meaning |
|--------|------|------|---------|
| 0x000 | matrix | `light` | Light space to world. |
| 0x040 | matrix | `textureInverse` | World to shadow texture coordinates. |
| 0x080 | matrix | `view` | World to light space. |
| 0x0C0 | matrix | `project` | World to the shadow texture on screen. |
| 0x100 | 0x180 bytes | `lighting` | A light set cleared for each model, with only the first direction and colour filled in. |
| 0x280 | int[4] | `x`, `y`, `width`, `height` | The texture rectangle: 0, 0, 128, 64. |
| 0x290 | s16[2] | `repeatU`, `repeatV` | Repeat instead of clamp. Both 0. |
| 0x294 | s16 | `psm` | Pixel format: PSMCT32. |
| 0x296 | s16 | `frameBase` | The texture page: `texture_base`. |
| 0x298 | int | `clutOffset` | 0. |
| 0x2A0 | Vector4 | `scale` | Texture scale, 64 / (zoom * 128) in x and y. |
| 0x2B0 | u64 | `tex0` | GS TEX0 of the texture. |
| 0x2B8 | u64 | `clamp` | GS CLAMP of the texture. |
| 0x2C0 | Vector4 | `uv` | Offset and scale of u and v. |
| 0x2D0 | Vector4 | `unk2D0` | A point 1000 units down the light axis. |
| 0x2E0 | Vector4 | `direction` | The light direction in world space, reversed. |
| 0x2F0 | Vector4 | `center` | The model centre. |
| 0x300 | Vector4 | `min` | Lower corner of the shadow box. |
| 0x310 | Vector4 | `max` | Upper corner of the shadow box. |
| 0x320 | Vector4 | `bounds` | Centre and radius of the shadow box. |
| 0x338 | u64 | `alphaData` | GS ALPHA_1 value: 0x42 in mode 4, 0x89 otherwise. |

The set-up runs these steps.

1. **Field fade.** In field mode the shadow is dropped (mode 0) when the size metric is below 139000, and its alpha fades linearly between 139000 and 173000.
2. **Size.** The projector covers three times the model radius, or five times for a radius of 1 or more, and never less than 0.968. A zoom factor of 0.968 over that extent scales the shadow texture so that the whole model fits.
3. **Light direction.** The first shadow direction of the light set is used when its w is not zero. Otherwise the first light direction is used with its y replaced by 2 (outside field mode), which gives a steep shadow under the model.
4. **Shadow box.** The box starts as the model sphere and is stretched along the horizontal light direction. Away from the light it grows by 1.3 times the radius times the slope in field mode, and by 1.5 times plus an extra lift elsewhere (1.9 times the radius for a radius of 5 or more, the radius for 2 or more). Towards the light it grows by 0.3 times. The slope is the horizontal length squared over the vertical part of the direction, at least 1. Vertically the box reaches 1.5 radii below and 0.5 above when the light comes from below, and 0.5 below and one radius above otherwise.
5. **Visibility.** The sphere around the box is tested against camera 0. When it is outside, or occluded in field mode, status 0x2 is cleared and no shadow is drawn. A hidden model whose light has no horizontal direction loses its shadow too.
6. **Matrices.** The view matrix looks along the light from the model centre. The light matrix sits three units along the light from the centre and is turned a quarter turn around z. The project matrix maps the light space into a 128 by 64 rectangle at the top-left of the screen area, with scale `shadowScale * 128` in x, `-shadowScale * 128` in y and 8000 in z, times the zoom.
7. **Texture.** TEX0 points at `texture_base` as a 512 by 512 CT32 page. CLAMP clamps to the 128 by 64 rectangle. `uv` maps the light space onto the rectangle. ALPHA is 0x42 in mode 4, which computes Cd - Cs times As (a subtraction), and 0x89 otherwise, which computes Cd times As (a darkening).
8. **Light for the receivers.** The light set of the projector gets the reversed light direction and a white colour, so the receivers can shade the shadow by the angle of their surface.

During the flush, `pxyDrawShadowPass` handles every shadow batch with mode 1, 4 or 5 whose status 0x2 is still set and whose camera matches. It stops when the packet buffer is more than 85 percent full. For each caster:

1. The target becomes the texture page, with z writing off and the second frame masked. The scissor is cut to the top 64 rows and the texture repeats.
2. `pxyPacketQueueAlphaMsbSprite` sets the alpha bit over the top 64 rows.
3. The caster's parts are drawn with status 0x10000000. The VU1 program then uses the projector's project matrix as its screen matrix and part style 3, so the parts land in the 128 by 64 rectangle as a silhouette.
4. `pxyPacketQueueShadowFade` turns the silhouette into the shadow texture. Inside the silhouette it draws the shadow shade: in mode 4 a grey of `shadowAlpha * 128 * alpha * fog / 4080`, otherwise grey 0x80 with an alpha of 0x80 minus that amount. It then copies the strip and draws a line strip around its border.
5. The scissor goes back to the camera window and `pxyDrawShadowReceivers` draws the receivers.

`pxyDrawShadowReceivers` draws the receivers of one shadow: the receiving models with the caster's texture, not the caster. The receivers are all overlay models.

1. ZBUF without writing, FBA off, depth test GEQUAL, and the projector's CLAMP, TEX0 and ALPHA are set.
2. In field mode, for modes 1 and 4 and unless draw flag 0x40000 is set, the receiver gets two clip planes: a plane facing down at the lower receiver height and a plane facing up at the upper height (status 0x4000). The shadow therefore falls only on surfaces between the two heights given with `pxySetPlaneParams`, which keeps it off ceilings and lower floors.
3. Each receiver is drawn into the frame with its colour channels masked except alpha. Its opaque batch is drawn, then its translucent batch, unless the caster mode is 1, which stops after the opaque batch.
4. Before the parts, the texture matrix (texture inverse times receiver matrix) goes to VU1 0x39E, the uv vector to 0x3C3, and a light matrix with the projector's direction, its centre and the scale 128 / (2 * radius) to 0x392. In mode 4 a flag word in that matrix is set.
5. Each part is drawn with status 0x20000000 (part style 4). Parts are skipped when the caster's part list excludes them, when they have part flag 0x1000, in field mode when they have part flag 0x200000, and by the caster mode rules: mode 1 skips part flag 0x10, and mode 2 draws only part flag 0x20000 parts in the translucent batch and skips part flag 0x10 parts without 0x20000 in the opaque batch.
6. Unless draw flag 0x400000 is set, each part box (field mode) or part sphere is tested against the shadow box first, so only receivers that can be touched by the shadow cost VU1 time.
7. Receivers with header flag 0x80 have per-part matrices. For them the texture and light matrices are rebuilt per part from the part's bone matrix.

The caster mode is set with `pxySetSyncMode`. It is 1 after each reset of the module, and the field loop and the event code set it to 2 every frame.

```mermaid
sequenceDiagram
    participant Pass as "pxyDrawShadowPass"
    participant Page as "texture page<br/>128 x 64"
    participant VU1 as "VU1"
    participant Recv as "receivers<br/>(overlay models)"
    participant Frame as "frame"
    Pass->>Page: alpha MSB sprite on the top 64 rows
    Pass->>VU1: caster parts, status 0x10000000<br/>project matrix as screen matrix
    VU1->>Page: silhouette
    Pass->>Page: pxyPacketQueueShadowFade<br/>shade inside the silhouette
    Pass->>Recv: pxyDrawShadowReceivers
    Recv->>VU1: texture matrix 0x39E, uv 0x3C3,<br/>light matrix 0x392
    VU1->>Frame: receiver parts with the shadow texture,<br/>ALPHA 0x89 (darken) or 0x42 (subtract)
```

### Circle shadows

The circle shadow is the soft round shadow under a character. Its texture is built once by `CONSTRUCT_CIRCLR_SHADOW` (a misspelling of "circular") when the module starts.

The texture is 64 by 64 texels in PSMT8, one byte per texel. Each byte holds a level from 0 to 31 that depends on the distance r from the texel to the centre (32, 32):

```
r <= 1       level = 31
r > 32       level = 0
otherwise    level = (1 - (r - 1) / 31) * 31     (truncated)
```

So the texture is a cone of levels, full in the middle and empty at the edge. The look of the shadow comes from the palette. `pxyBuildFadeRamp(spread)` fills 32 palette entries, each a 32-bit colour of which only the alpha byte is set. Entry 0 (the outside) has alpha 0x80. For the next entries a level L starts at 0 and grows by a step that starts at `spread` and grows by `spread * 0.2` each time. The alpha of entry i is 128 minus L, or 0 once L reaches 129. The entries are written through the index table `gPxyFadeRampIndexTable` (0 to 7, 16 to 23, 8 to 15, 24 to 31), which is the order the GS expects for a CSM1 palette.

The circle is drawn with ALPHA (1, 2, 0, 2), which computes Cd times As. Alpha 0x80 leaves the frame as it is, and smaller alphas darken it. A larger spread makes the palette fall to zero sooner, so the shadow gets darker and its dark core wider. At start the ramp is built with spread 0.3. During the flush `pxyDrawCircleShadows` rebuilds it for every shadow with `shadowAlpha * alpha` as spread, so each circle has its own strength.

For each shadow batch with mode 2 whose camera matches:

1. The palette is rebuilt.
2. `nmlPacketSendCircleTexture` sends the texture (a reference to its 258 quadwords) and copies the palette (66 quadwords) into the packet. The texture goes to `texture_base` and the palette 128 blocks after it.
3. `pxyDrawCircleShadowQuad` draws the quad. Its four corners are placed around the model centre at ± 0.35 times the sum of the model's x and z extents (from the header box), at the height of the shadow plane plus 0.005. Each corner is projected with `_CurRotTransPersClipScreen`. A corner outside the clip volume is sent with XYZ3 (no drawing kick), and the corners after it in the strip follow, so a partly clipped quad does not draw a broken triangle. The depth is multiplied by 1.01 to keep the shadow above the ground. The alpha test is set to never pass with frame-only writes, so the shadow changes the colour but never the depth.

```mermaid
flowchart LR
    A["CONSTRUCT_CIRCLR_SHADOW<br/>once"] --> B["64 x 64 levels<br/>31 centre .. 0 edge"]
    C["pxyBuildFadeRamp(alpha)"] --> D["32 palette alphas<br/>0x80 outside, falling inside"]
    B --> E["nmlPacketSendCircleTexture<br/>texture + palette"]
    D --> E
    E --> F["pxyDrawCircleShadowQuad<br/>ground quad, Cd * As"]
```

The actor code also has drop shadows of its own in `src/main/actorGroundShadow.c`, sent through the direct queue (see [Direct sends](#direct-sends) and [Actors](actors.md)).

### Planar shadows

Mode 3 flattens the model onto a horizontal plane. The submit reserves a matrix in the packet buffer and builds it from the light direction d (the shadow direction of the light set, or the first light direction with y = 2 outside field mode), normalized:

```
| 1          0    0          0 |
| -dx / dy   0    -dz / dy   0 |
| 0          0    1          0 |
| -h * m10   h + 0.01   -h * m12   1 |
```

where h is the plane height passed to `pxySetShadowMode` and m10, m12 are the two slope terms of the second row. A point (x, y, z) goes to (x - (y - h) dx / dy, h + 0.01, z - (y - h) dz / dy). Every point slides along the light direction until it reaches the plane at height h, lifted by 0.01 to stay above it.

`pxyDrawMode3Pass` draws these shadows. For the first planar shadow of the camera it fills the frame alpha with 0x80 (`pxyFillFrameAlpha80`) and masks every channel but alpha. Each caster is then drawn with status 0x1000000. The VU1 program uses the screen matrix times the shadow matrix and part style 5, and the flags quadword it receives carries `1 - shadowAlpha * alpha` as its offset term. The pass writes the alpha channel only, so this term is the alpha the shadow leaves in the frame. At the end the frame colour is multiplied by its alpha (`pxyModulateFrameByAlpha`), so the frame darkens where a flattened model was drawn. The two frame helpers belong to [Rendering](../architecture/rendering.md).

## Fog

Fog on the PS2 is a per-vertex value F from 0 to 255 that the GS uses to blend the pixel towards the fog colour: 255 means no fog and 0 means the full fog colour. The library computes a shade for the whole model or for each geometry record, and the VU1 program uses it for the vertices.

### Fog parameters

`nmlModelSetFogDist(near, far, fogMin, fogMax)` turns four readable values into the four numbers the vertex code needs. `nmlModelFogPara` computes them:

```
shadeNear = clamp((1 - fogMin) * 255, 0, 255)          stored in y
shadeFar  = clamp((1 - fogMax) * 255, 0, 255)          stored in x
z = ((shadeFar - shadeNear) * (far + near) / (far - near) + shadeFar + shadeNear) / 2
w = far * near * (shadeNear - shadeFar) / (far - near)
```

The shade of a point at view depth d is then `z + w / d`, clamped between x and y. At d = near this gives exactly `shadeNear` and at d = far exactly `shadeFar`. Between the two the shade follows 1 / d, which matches the way the depth buffer spreads depth. The fog amount therefore goes from `fogMin` at the near distance to `fogMax` at the far distance. The four numbers are stored in `fogParams` and sent to VU1 at 0x39C for every fogged model.

`nmlModelSetFogCol` sets the fog colour. Both setters set status 0x1. The test map of `src/main/Gtest.c` shows typical values: near 16, far 150, fog from 0.1 to 0.25.

`nmlModelSetFogFarDist` and `nmlModelSetGlobalFogCol` store the same values as a global fog and set draw flag 0x20. Every model submitted while draw flag 0x20 is set takes the global fog, unless it has render level 0x100.

Three overrides exist.

- Draw flag 0x80 (`pxySetBlackFog`) clears the fog colour to black for every model and tells VU1 through flag bit 0x800.
- Status 0x400 (`pxyRenderStatusSetBit10`) gives white fog with a fixed factor of 0xA00 on every camera. The actor code uses it for a flash on a model (actor draw flag 0x10000000).
- Part flag 0x80000 draws one part without fog.

### Fog factors

`pxyCalcFogFactors` runs for every fogged model. For each enabled camera `nmlModelGetFogParaStudio` projects the centre of the bounding sphere with that camera's view matrix through `_CurRotTransPersFog` and returns the shade. The result is stored shifted left by 4 in `cameraFog`, so the values run from 0 to 4080 (255 << 4). A point behind the camera gets the near shade, and a missing camera gives 255.

When the model also has a per-geometry fog table (status 0x800 or header flags 0x8 or 0x80), the shade is also computed for each geometry record, at the bounding sphere centre moved by the translation of the matching part matrix. These four values per geometry let a large model, such as a long piece of scenery, fade in fog piece by piece. The draw code then uses the value of the part's matrix index instead of the model value (batch bit 0x80000000).

The fog factor reaches VU1 in the flags quadword at 0x3C5. Its second word is the fog value, and for fogged models that are not overlay models the vertex alpha scale is also multiplied by fog / 4080. A distant translucent model therefore also becomes more transparent as it goes into the fog.

## Lights

A model is lit by a light set (`XglLightSet`, 0x180 bytes): six directional lights with colours, a view direction, two ambient colours, three shadow directions and three point lights. The light set itself, its defaults and the light packs of scenes belong to [The xgl library](xgl.md). This page covers how the model library uses one.

The light of a model is chosen in this order:

1. A light set given with `nmlModelSetLight` or copied with `pxySetLightCopy` for this model.
2. The light of the parent model, when there is one.
3. The light set at the start of `gPxyModelRenderStateStorage`, loaded with `pxyModelRenderStateLoadLight`. The field, battle, title, event and viewer code load their scene light there once per frame.

The light set is read at draw time through the packet, not copied, so a light set must stay in place until the flush. `pxySetLightCopy` exists for callers whose light set is temporary: it reserves 0x19 quadwords in the packet buffer and copies the 0x180-byte light set there.

When the packet is drawn, `pxyPacketUploadMatrices` moves the light set into the space of the model, so that the VU1 program can light vertices without transforming normals:

| VU1 address | Quadwords | Content |
|-------------|-----------|---------|
| 0x384 | 3 | Directions 0 to 2 in model space, normalized, as columns, with the camera position in model space as the fourth column. |
| 0x33E | 1 | The camera position in model space. |
| 0x387 | 3 | Directions 3 to 5 and the view direction in model space, normalized, as columns. |
| 0x38A | 8 | The six colours and the two ambient colours. The w lanes of the first three colours carry the direction from the model centre to the camera, in model space. |
| 0x3D4 | 4 | The three point light positions in model space, as columns (status 0x40 only). |
| 0x3D8 | 3 | The three point light colours (status 0x40 only). |

The model space comes from the inverse draw matrix. For a part with part flag 0x8 the inverse of its part matrix is applied as well, so its lights are in the part's own space. `_CurMatrixMul33normXYZW` does the direction work: it multiplies four direction vectors by the 3x3 part of the current matrix, normalizes each result and writes them transposed (see [The current matrix primitives](#the-current-matrix-primitives)).

The light slot table (`lightSlotTable`, 24 quadwords at offset 0x180) is cleared at start with x = 1 in its first seven rows. The library does not read it afterwards.

## Clip planes and the break-up

A model can be cut by up to two planes. The VU1 program removes or fades the geometry on one side. Three setters fill the plane table, a 5-quadword block reserved in the packet buffer on first use.

| Function | Status | Planes | Use |
|----------|--------|--------|-----|
| `pxySetClipPlaneWithAngle(plane, angle, rotation)` | 0x2000 | Adds one plane, at most two. The two values of `rotation` go into the last two lanes of the angle row. | Actor draw flag 0x80000, together with translucency and z-write. The VU1 data is only sent for translucent models. |
| `pxyAddClipPlanePair(plane, angle)` | 0x4000 | Adds one plane, at most two. The first call also fills the second slot. Rows that are all zero are ignored. | Actor draw flag 0x100000, with two pairs. Also the shadow receiver height planes. |
| `pxySetBreakup(plane, angle, mode, blend, scale, push, mask)` | 0x8000 | Replaces the table with one plane. | The break-up effect. Also sets render level 0x8. |

Each plane is given in world space as a point (the plane row) and two angles (the first two lanes of the angle row). During the submit (step 7) the library turns them into a plane equation in model space:

1. The point gets w = 1 and is moved by the inverse draw matrix.
2. The normal (0, 0, 1) is turned around y by the second angle and around x by the first angle, on top of the inverse draw matrix.
3. The plane is stored as (nx, ny, nz, -n · p).
4. The angle row is rearranged: its first two lanes take its last two lanes, and its third lane becomes their sum.

`pxyPacketUploadModelState` sends 6 quadwords to VU1 0x352 when the planes apply (status 0x2000 with translucency, 0x4000 or 0x8000). Their w lanes carry the first plane and the two angle values, their z lanes the second plane (or the first again) and the reciprocal of the second angle value. The VU1 flags word gets bit 0x200 for the first two kinds and 0x1000 for the break-up, and status 0x2000 sets the vertex alpha scale to zero.

### The break-up

The break-up makes a model fall apart into its pieces, which drift away from a plane while they turn. It is driven by the clip sweep of the actor code (`src/main/xenoActor.c`), which moves the plane through the model from four actor values that the battle command `unitCmdVanish` or the `sdv` effect keys set (see [Actors: The clip sweep](actors.md#the-clip-sweep)). `pxySetBreakup` stores these fields, which the packet holds under the same names:

| Field | Meaning |
|-------|---------|
| `breakupMode` | The mode. Mode 2 sends the pieces the other way. |
| `breakupProgress` | A time or progress factor. |
| `breakupScale` | A distance scale, at least 1 when it is sent. |
| `breakupPush` | A push strength. |
| `breakupMask` | One bit per part matrix: the pieces that break up. |

Status 0x8000 selects VU1 program 2. For each part, `pxyPacketUploadMatrices` sends:

- To 0x3C9, four quadwords. The 3x3 part is a wobble rotation, the w lanes hold the blend factor, the direction sign (1, or -1 in mode 2), the mode, and 1 when the part's bit is set in the mask. The fourth row holds the offset of the bounding centre from the model origin.
- To 0x3CD, one quadword: the scale (at least 1), its reciprocal and the push strength.

The wobble rotation is advanced once per flush by `pxyPacketStepRotation`: the angle a grows by 0.1 radian each frame (unless the library is paused) and wraps at 2π, and the matrix is a rotation around x by sin(a) followed by a rotation around y by a. All breaking models share it.

The actor code builds the mask from the geometry records when the model has header flag 0x2000: a geometry whose word at +0x20 has bit 0x100000 breaks up.

## Packets

Everything the library draws reaches the hardware as a VIF1 DMA chain built in the packet buffer of the rendering module (`XglPacket`, see [Rendering](../architecture/rendering.md)). The chain mixes three kinds of content. VIF unpacks write constants and matrices into VU1 data memory. VIF REFs point at data that already sits in memory: the VU1 programs, the geometry entries of a `.pxy` model and the texture images. GIF direct blocks and the direct queue carry GS register writes. `src/main/pxy_packet_state.c` holds all the code that writes the chain for models. Every upload goes through the same three SDK-style calls (open an unpack at a VU1 address in V4-32 format, add quadwords, close), and `pxyPacketUploadUnpack(data, count, address)` wraps them for one block.

### VU1 programs

There are five VU1 programs. Each is a block of microcode in the executable with a quadword count and three code entry points. `pxyPacketGetProgramField(field)` returns one property of the program selected in `xglPacketMode`:

| Field | Meaning |
|-------|---------|
| 0 | Address of the program data (`gPxyVu1MicrocodeModeZero` to `gPxyVu1MicrocodeModeFour`). |
| 1 | Its size in quadwords. |
| 2 | The entry that draws one geometry entry, in doubleword units for MSCAL. |
| 3 | The entry that sends a GS register packet from the context area at 0x330. |
| 4 | The entry that sends a GS register packet from the large area at 0x228. |

`pxyPacketSelectMode(packet)` picks the program for a model before its parts are drawn:

1. Status 0x8000 (the break-up) selects program 2.
2. Otherwise header flag 0x1 selects program 1.
3. Otherwise program 4 when `pxyModeFourEnabled` is set, else program 3 when `pxyModeThreeEnabled` is set, else program 0.

When the program differs from the loaded one, a VIF REF sends the whole program to VU1 code memory. The loaded program is cached in `xglPacketMode`, and `xglPacketModeReset` sets it to -1 to force a reload. `pxyPacketEnterPlainMode` loads program 0 and runs its entry 3, which is how the VU1 state set-up starts. The two enable flags are set at the start of every flush from the frame options: `pxyPacketSetModeFlagFour` from draw flag 0x80000 and `pxyPacketSetModeFlagThree` from draw flag 0x10, the field mode (see [Frame options](#frame-options)). Models without header flag 0x1 therefore use program 3 on the field, program 4 in the scene that sets draw flag 0x80000, and program 0 when neither flag is set.

The selection flowchart follows the order of the tests.

```mermaid
flowchart TD
    A["pxyPacketSelectMode(packet)"] --> B{"status 0x8000<br/>(break-up)?"}
    B -- yes --> P2["program 2"]
    B -- no --> C{"header flag 0x1?"}
    C -- yes --> P1["program 1"]
    C -- no --> D{"pxyModeFourEnabled?"}
    D -- yes --> P4["program 4"]
    D -- no --> E{"pxyModeThreeEnabled?"}
    E -- yes --> P3["program 3"]
    E -- no --> P0["program 0"]
    P0 --> F{"same as xglPacketMode?"}
    P1 --> F
    P2 --> F
    P3 --> F
    P4 --> F
    F -- no --> G["VIF REF of the program data<br/>xglPacketMode = program"]
    F -- yes --> H["keep the loaded program"]
```

### Constants for one camera

`xglPacketInitVuState` sends the constants that stay the same for a whole draw pass. The flush of one camera calls it before each of its passes (reflection, early, main, glow and separate), right after the camera scissor is set. `nmlPacketClrAll` clears every cache and calls it too.

| VU1 address | Content |
|-------------|---------|
| 0x340 | The screen offset of the camera. |
| 0x33F | The screen scale of the camera. |
| 0x32D, 0x33A | Two copies of a GIF tag pair: one A+D register write, end of packet. |
| 0x342 | A list of six GS register numbers: TEX0_1, CLAMP_1, ALPHA_1, ALPHA_2, TEX1_1, TEX1_2. |
| 0x3BF | {1, 0.4, 0.4, 2.5}. |
| 0x3C0 | {0, 128, 256, 0}. |
| 0x35C, 0x3BA, 0x33C | The GIF tag templates (`pxyPacketUploadGifTemplates`). |
| 0x328 | Four quadwords of fixed scissor and clamp words. |
| 0x339 | A field of view factor in all four lanes: tan(20°) / tan(fov / 2) when the camera's field of view is under 40°, otherwise 1. |
| 0x341 | The vector set by `pxyPacketSetUploadVector`. |
| 0x3E2 | Five small records of a count, an address and a sign (2, 0x820, -1), (1, 0x208, -1), (1, 0x104, 1), (0, 0x82, -1), (0, 0x41, 1). |

It then loads program 0, starts a direct queue batch and writes ZBUF_2 with the depth buffer base and the 24-bit format, then flushes it.

The tables that `pxyPacketUploadGifTemplates` sends (`pxyGifTagTemplates` and `pxyGifParamTemplates`, or their untextured forms) are a set of GIF tags. Each quadword is a tag with an end bit, a primitive word and a register list, for 16 combinations of primitive type and shading (the seventh byte of each tag varies through 0x06, 0x0E, 0x16, 0x1E, 0x26, 0x2E, 0x36 and 0x3E, which give the PRIM words of Gouraud-shaded triangle strips with and without texture, fog and alpha blending, and the register list holds three or five registers). The alternate set, chosen when `pxyTexturesOff` is set, holds the same tags with the texture bit cleared. The VU1 program copies the tag it needs in front of each vertex batch. `pxyTexturesOff` is set by `pxyPacketStepRotation`, which the flush calls with draw flag 0x40 (textures off). The flag is 1 when that argument is non-zero. With textures off, the alternate tags draw every model untextured.

### State for one model

`pxyPacketUploadModelState(mode, packet)` runs before the parts of a model are drawn. The mode argument is the kind of pass: `renderStatus & 4` (0 or 4, translucent) for the normal passes, 8 for the Z-write parts, 0x1000 for the screen-sampled parts and `renderStatus & 0x1000000` for the planar shadow. First it chooses the part style for the whole model:

| Style | Condition |
|-------|-----------|
| 4 | Status 0x20000000, the model is drawn as a shadow receiver. |
| 3 | Status 0x10000000, the model is drawn into a shadow texture. |
| 5 | Status 0x1000000, the planar shadow. |
| 2 | Mode 8, the Z-write parts. |
| 6 | Mode 0x1000, the screen-sampled parts (also mode bit 0x2, which no caller passes). |
| 0 | Everything else. |

The rest is sent only when this packet differs from the last uploaded one (`pxyUploadedPacket`), so a model with many batches pays for it once:

1. The fog constants to 0x39C, when status 0x1 is set.
2. The 20 track values to 0x370, when header flag 0x40 is set.
3. The 4 best records to 0x37C, when header flag 0x20 is set.
4. The ALPHA_1 pair to 0x3DB, when status 0x80 is set.
5. {1, 1, 1, 0} to 0x39D.
6. {4096 / (frame width + 4), 4096 / (frame height + 4) / 1.4351852, 1.001, 0} to 0x3E7.
7. The clip planes to 0x352 (see [Clip planes and the break-up](#clip-planes-and-the-break-up)).
8. The light and model matrices (`pxyPacketUploadMatrices`), the flags and fade (`pxyPacketUploadFlagsAndFade`) and the default part style (`pxyUploadPartStateDefault`).
9. Six GS register writes to 0x3DC: four TEST_1 values and two ZBUF_1 values.

The VU1 program picks from the six writes of step 9 as it draws. They depend on the pass:

| Case | TEST values | ZBUF values |
|------|-------------|-------------|
| Status 0x10000000 (into a shadow texture) | Four times depth test GEQUAL | Depth writes off |
| Status 0x20000000 (shadow receiver) | Four times depth test only | Depth writes off |
| Mode 8 | Alpha test GEQUAL against the alpha reference, with and without destination alpha test | First on, second off |
| Mode 4 (translucent) | Depth test only, and depth test with destination alpha test | Depth writes off |
| Cache value 1 (second pass) | Alpha test LESS against the alpha reference | Depth writes off |
| Otherwise | Alpha test GEQUAL against the alpha reference | Depth writes on for the alpha-tested pair |

The depth test is GEQUAL, or ALWAYS for models with render level 0x200. The alpha reference is `pxyAlphaRef`, which `pxyPacketSetAlphaRef` can set for one model. It returns to 0x75 (117) after every model upload.

### Flags for one part

`pxyPacketUploadFlagsAndFade(mode)` builds the quadword at 0x3C5 that tells the VU1 program what to do with the part. Its four lanes are a flag word, the fog value, the vertex alpha scale and a second alpha value.

| Flag | Condition |
|------|-----------|
| 0x2 | Fog on (status 0x1). |
| 0x4 | Mode 8. |
| 0x8 | Mode 4 (translucent). |
| 0x10 | The second pass (cache value 1). |
| 0x20 | Shadow receiver (status 0x20000000). |
| 0x40 | Point lights (status 0x40). |
| 0x80 | The ALPHA_1 pair is in use (status 0x80). |
| 0x100 | Render level 0x1. |
| 0x200 | The clip planes are on (status 0x2000 with translucency, or 0x4000). |
| 0x400 | Status 0x10000 or 0x200000. |
| 0x800 | Black fog (draw flag 0x80, passed through `pxySetBlackFogFlag`). |
| 0x1000 | The break-up (status 0x8000). |

The alpha scale is the main alpha (`mainAlpha`) times the model alpha, times fog / 4080 for fogged models without header flag 0x1, and zero for status 0x2000. The second alpha value is 1 in mode 8, the main alpha otherwise, and 1 - shadowAlpha × main alpha for the planar shadow. The uniform scale follows in all three lanes of 0x3CE.

`pxyPacketUploadFlagsWithStrength(mode, strength)` is the version for the second pass. Both alpha values are multiplied by strength / 255, and flag 0x8 is set only when the part is translucent and its strength is below 255.

`pxyPacketUploadPartStyle` sends the part style quadword to 0x3C6 for each part: x is 1 for parts with a style level of 2 or more and -1 otherwise, y is the style level when it is below 4, z is 4 and w the model style chosen above. A model style of 0 becomes 1 when the model alpha is 0 or render level 0x800 is set. A second quadword follows at 0x3FC. Its first word is the `unk28` word of the draw work block, which is 1 while a depth-only frame mask part is drawn (part flag 0x4000 without 0x1000) and 0 otherwise. `pxyUploadPartStateDefault` sends the model style with no part and a zero word.

### Joint matrices on VU1

`pxyPacketUploadBoneMatrices` sends the joint matrices that the vertices of a part are bound to, four quadwords each, from VU1 address 0x228:

- Models with up to 64 joint matrices send the whole table once per model (`pxyMatrixCache` remembers the model). With exactly 64 the table is split into 252 quadwords at 0x228 and the last 4 at 0x324, which shows that VU1 space ends there.
- Larger models send, for every part, only the matrices listed in the part's channel record (a zero-terminated byte list at +0x30 of the 0x70-byte record), into consecutive slots from 0x228.

The matrices are the joint matrices built at submit time (see [Joint and part matrices](#joint-and-part-matrices)).

### Texture upload

Textures are loaded into GS memory part by part, just before the part is drawn. `pxyPacketUploadTextureFog` compares the packet's texture block and the part's layer (see [The txy texture block](#the-txy-texture-block)) with the cached pair (`pxyTextureTableCache`, `pxyTextureChannelCache`). When either differs:

1. `nmlPacketTextureTrans(block, layer, base)` loads the texture set of that layer. For each record, from the last to the first, it adds a VIF FLUSH, a GIF block that sets BITBLTBUF, TRXPOS, TRXREG and TRXDIR for an image transfer to the texture base of the render state plus the record's block offset, with a buffer width of 512 pixels in 32-bit format, and a VIF REF of the record's image data.
2. A direct queue batch writes FOGCOL with the packet's fog colour and TEXFLUSH.
3. The cache is updated.

FOGCOL is written only together with a texture change. A model that shares its texture block and layer with the model drawn just before it keeps the fog colour of that model. `nmlPacketClrTextureCache` forgets the cache at the start of each camera, before some special passes and in the water code of `src/main/TiWater.c`. `pxyPacketSendTextureRecords` is a second loader that sends a texture set through the model direct queue instead. It has no caller.

### The GS register queue

GS register writes that are not part of the vertex stream go through the direct queue (`xglDirectQueueBuffer`, counted by `xglDirectQueueCount`). Each entry is one A+D quadword. `nmlPacketGsInit` starts a batch with an empty header entry and a GIF tag entry for A+D writes, then the callers add register writes. `nmlPacketAddGsFlush` closes the batch when it holds at least 3 entries: it writes a VIF unpack header into the first entry (to 0x330), a GIF tag into the second, adds a VIF REF to the entries, runs program entry 3 (MSCAL) and a VIF MSCNT (0x17000000) so that VU1 sends them to the GS, then a VIF FLUSH. `nmlPacketAddGsFlushWide` does the same through 0x228 and entry 4, for longer lists, and also clears the matrix cache because it overwrites the joint matrices.

Many short fixed register lists are built this way:

| Function | What it sends |
|----------|---------------|
| `pxyPacketQueueDefaultDrawState` | ZBUF, FBA, TEST (depth GEQUAL), FRAME at the display page and ALPHA for both contexts. |
| `pxyPacketQueueCameraScissor` | SCISSOR_1 and SCISSOR_2 set to the camera's window. |
| `pxyPacketQueueFullScissor` | SCISSOR_1 and SCISSOR_2 set to the whole screen. |
| `pxyPacketQueueAlphaMsbSprite` | A sprite over the top 64 rows with FBA_1 on, which sets the alpha high bit there. |
| `pxyPacketQueueFrameClear(frame, flags, ...)` | A sprite in the clear colour over the camera rectangle. Flags: 1 clears alpha and the upper mask bits, 2 keeps only the alpha bits, 4 clears the colour, 8 writes depth. |
| `pxyPacketQueueTextureQuad` | Draws a rectangle of one frame buffer into another with a textured sprite. |
| `pxyPacketQueueTextureBlend` | Blends a whole frame buffer over another with a full-screen sprite. |
| `pxyPacketQueueShadowFade` | The shadow strip: a coloured strip, a textured copy of it and a black outline, in three flushes. |
| `pxyPacketQueueZbufferSave`, `pxyPacketQueueZbufferRestore` | A GS local-to-local copy of the depth buffer to a spare page and back. |
| `pxyPacketQueueAdPair(list, count)` | Writes an A+D list. Its loop writes every value into the same entry, so only the last value is sent. |

`xglDirectQueueSubmitRef` and `xglDirectQueueDefer` close a batch in other ways, as one VIF REF or through the direct send queue (see [Direct sends](#direct-sends)).

### Caches and packet helpers

Four caches keep uploads from repeating: the loaded program, the texture pair, the uploaded model packet and the joint matrix model. `nmlPacketClrTextureCache`, `nmlPacketClrModelCache`, `nmlPacketClrMatrixCache` and `xglPacketModeReset` clear one each, and `nmlPacketClrAll` clears all and sends the camera constants again.

The other helpers in the file work on the packet buffer itself:

- `xglPacketReserve(count)` reserves count + 1 quadwords at the cursor and returns the old cursor. It returns 0 when less than 0x8010 bytes plus the request would stay free at the top of the buffer.
- `xglPacketCopy16`, `xglPacketCopy64`, `xglPacketCopyBytes` and `pxyPacketAppendMatrix` copy data into the buffer and return where it went. Plane tables, light copies and matrix tables are placed this way.
- `xglPacketAddRef`, `xglPacketAddRefFlagged`, `xglPacketAddVifFlush` and `xglPacketAddVifFlushIrq` add one VIF code.
- `xglPacketUsedPercentBySize` and `xglPacketUsedPercentByCursor` give the fill of the buffer. The draw passes stop above 85 percent, and the flush stores both values in `packetFillPercent` and `packetBufferPercent`.
- `xglPacketCeilLogTwo` gives ceil(log2(n)) for counts 3 to 2048, the size exponent of a TEX0 register. The sprite code of the battle overlay (`src/ov02/ksprite.c`) uses it. `xglPacketRoundUpToPowerOfTwo` rounds to the next power of two and has no caller. `xglPsmBufferWidth` and `xglPsmBufferWidthEven` give the buffer width of an image in 64-pixel units for the 32-bit, 8-bit and 4-bit pixel formats.

A marker record with the string `"PxyHeap"` sits in the file's data next to the vector {-1, -1, 1, 1}.

The order of the uploads for one batch, from `pxyDrawBatch` to the hardware, is summed up below.

```mermaid
sequenceDiagram
    participant D as pxyDrawBatch
    participant S as pxy_packet_state
    participant V as VIF1 chain
    participant U as VU1
    D->>S: pxyPacketUploadModelState(mode, packet)
    S->>V: fog, tracks, ALPHA pair, planes, matrices, flags, TEST/ZBUF list
    D->>S: pxyPacketSelectMode(packet)
    S->>V: REF of the program (when it changes)
    loop every entry of the batch
        D->>S: pxyPacketUploadTextureFog
        S->>V: image transfers, FOGCOL, TEXFLUSH
        D->>S: pxyPacketUploadBoneMatrices
        S->>V: joint matrices at 0x228
        D->>S: pxyPacketUploadPartStyle
        S->>V: part style 0x3C6, batch word 0x3FC
        D->>S: pxyDrawPartData
        S->>V: MSCAL entry 2, REF of the geometry entry, FLUSH
        V->>U: run the program on the entry
    end
```

## The current matrix primitives

`src/main/cur_matrix_asm.c` and part of `src/main/model_calc_clip.c` hold small vector unit routines that work on a "current matrix" kept in VU0 registers vf27 to vf30 (four rows). `_CurMatrixSet(m)` loads it. The routines then transform points without reloading the matrix each time. Two more registers hold a view scale (vf25) and a view translation (vf26), loaded by `_CurSetViewScaleTrans(scale, translation)`. The matrix maths of the rest of the engine is described in [Math and matrices](math.md).

| Function | Maths |
|----------|-------|
| `_CurTransformPoint(out, p)` | out = M · (p.x, p.y, p.z, 1), without a divide. |
| `_CurTransformDirection(out, d)` | out = the 3x3 part of M times d. No caller. |
| `_CurMatrixMul(m)` | M = M · m. No caller. |
| `_CurMatrixScale(s)` | Scales the first three rows of M by s.x, s.y and s.z. No caller. |
| `_CurRotTransPersClipScreen(out, p)` | v = M · (p, 1). The clip flags of v against ±w are collected. Then v is divided by w, multiplied by the view scale and moved by the view translation. x and y are stored as 12.4 fixed point, z as an integer and w as 1 / w. Returns the six clip flags. |
| `_CurRotTransPersClipFloat(out, p)` | The same with a float result. No caller. |
| `_CurRotTransPersFog(out, p, fog)` | v = M · (p, 1). Stores v with w replaced by clamp(fog.z + fog.w / v.w, fog.x, fog.y). |
| `_CurBoxVisible(min, max)` | Projects the eight corners of the box min to max, takes the screen bounds and returns 0 when the box is wholly right of 0.125, above 0.125, left of -0.125, below -0.125 or behind z = 0. No caller. |
| `_CurMatrixMul33normXYZW(dst, src)` | Multiplies four direction vectors by the 3x3 part of M, normalizes each result and stores the three result rows transposed, so that each source vector becomes a column. |

The source comment of `_CurRotTransPersFog` gives the fog formula as fog.z × (1 / w) + fog.w, but the code computes fog.z + fog.w / w, which is the formula of [Fog parameters](#fog-parameters).

`_CurRotTransPersClipScreen` is the most used routine of the set. Besides the model library it is used by the 2D sprite and font code, the camera tracking, the scene and plane slot code, the shadow effects, the battle sprites (`src/ov02/ksprite.c`) and the minigame actor and HUD of OV04. `pxySetBlackFogFlag` sits in the same file but only stores the black fog flag for the packet flags.

The data flow of the screen projection is shown below.

```mermaid
flowchart LR
    P["point p"] --> M["M · (p, 1)<br/>vf27..vf30"]
    M --> C["clip flags<br/>against ±w"]
    M --> D["divide by w"]
    D --> S["× view scale vf25<br/>+ view translation vf26"]
    S --> F["x, y to 12.4 fixed<br/>z to integer<br/>w = 1 / w"]
    C --> R["return flags & 0x3F"]
```

## Clip tests and key interpolation

### Sphere tests against the camera

`_ModelCalcClipInitMat1(planes, matrix)` loads eight quadwords of plane data into vf24 to vf31 and a 4x4 matrix into vf20 to vf23. The callers always pass the plane set of a camera volume (`camera->volume[0].planeSet`) and either the draw matrix of the model, a draw matrix times a part matrix, or the unit matrix. The plane data are two blocks of four rows, transposed, so that one matrix product gives three plane distances at once.

`_ModelCalcClipMat1(sphere)` moves the sphere centre by the matrix into camera space, then computes six plane values with the two plane blocks. The sphere counts as visible only when every value is less than the radius. It returns 1 for visible and 0 for outside. The library uses it for the whole model, for each part matrix of large models, for each part sphere and for the shadow box of a projected shadow (see [Bounds and camera visibility](#bounds-and-camera-visibility)). `_ModelCalcClipMat1Xy` is a variant with four plane values and no caller.

### Key interpolation

`pxyKeyInterpolate(A, B, time, blend)` interpolates the animated values of a model between two keys (see [Animated values](#animated-values)). A key is a quadword: x is the time, y the value, z the incoming slope and w the outgoing slope. With t = (time - A.x) / (B.x - A.x), the result is the cubic Hermite curve:

```
y = A.y + (A.y - B.y)(2t³ - 3t²) + (time - A.x)(t - 1)(B.z · t + A.w (t - 1))
```

The value leaves A with the slope A.w and arrives at B with the slope B.z. When `blend` is negative the function returns the straight line A.y (1 - t) + B.y · t instead. `pxyInterpolateKeys`, the only caller, finds the pair of keys around the time and always passes a blend of 1, so the models of the game always use the cubic curve.

## Limits

| Limit | Value |
|-------|-------|
| Models submitted per frame (slot ring) | 256 |
| Batches per frame | 256 in each of the two tables |
| Overlay, separate and shadow list entries | 32 each |
| Draw entries | 6656 (opaque 0 to 4095, translucent 4096 to 6655) |
| Direct send queue | 3048 entries |
| Clip planes per model | 2 |
| Joint matrices sent whole | 64 |
| Next-model packet | 0x37 quadwords |
| Packet buffer stop | 85 percent full |

## VU1 microcode

The game draws with eight VU1 programs. Five of them draw `.pxy` models, and the
packet code of this library loads them one at a time. One draws the sprites,
polygons, ribbons and line effects of the effect systems. One draws water. One
belongs to the full-screen filter that turns the picture into a single tint.
All eight are data in the executable, each stored as a ready VIF1 packet that
the C code only references. A ninth program runs on VU0 and is described in
[VU0 microprograms](#vu0-microprograms).

A VU instruction **pair** is 8 bytes. It holds an upper instruction for the
vector units and a lower instruction for loads, stores, branches, integer
registers and the divider, and both run in the same cycle. VU1 has 16 KiB of
program memory, which is 2048 pairs, and 16 KiB of data memory, which is 1024
quadwords. In this section addresses of program memory are given in pairs and
addresses of data memory in quadwords. The C code names entry points by byte
address, so an entry at pair 0x601 appears in the source as `D_3008`, and
the code divides that address by 8 before it puts it into an `MSCAL` code.

| Program | Packet symbol | Pairs | Loaded by | Draws |
| --- | --- | --- | --- | --- |
| Plain | `gPxyVu1MicrocodeModeZero` | 1674 | `pxyPacketEnterPlainMode`, mode 0 | Lit models when no other mode applies |
| Map | `gPxyVu1MicrocodeModeOne` | 1708 | `pxyPacketSelectMode`, mode 1 | Models with header flag 0x1, whose light is baked into vertex colors |
| Break-up | `gPxyVu1MicrocodeModeTwo` | 1536 | `pxyPacketSelectMode`, mode 2 | A model that falls apart behind a moving plane |
| Scene | `gPxyVu1MicrocodeModeThree` | 1738 | `pxyPacketSelectMode`, mode 3 | Lit models in almost every scene of the game |
| E.S. battle | `gPxyVu1MicrocodeModeFour` | 1661 | `pxyPacketSelectMode`, mode 4 | Lit models during the E.S. battle loop |
| Effect | `svStaticRefQuadwords` | 1181 | `svDrawSendStaticRef`, called by `svDrawScene` | Sprites, effect polygons, ribbons and line effects |
| Water | `gXglPacketRefEntries` | 372 | `xglPacketRefTable`, called by `tiWaterSendFrame` | Water sheets |
| Filter | `gFilterHsvPacketData` | 134 | `filterMonotoneDraw` | The monotone screen filter |

The first column gives the names used in this section. They describe what each
program does or where the game uses it. Mode 3 is switched on by
`pxySetFieldMode(1)`, which the main game loop in
`src/main/gameLoop.c`, the title screen in `src/ov01/title.c`, the E.S.
battle loop in `src/ov02/robo_battle.c` and most test programs call every
frame, so most models of the game go through it. Mode 4 is switched on by
`pxyEnableFlag80000`, and its only caller is the E.S. battle loop in
`src/ov02/robo_battle.c`. Three packet symbols do not
match their content: `svStaticRefQuadwords` is the effect program,
`gXglPacketRefEntries` is the water program and `gFilterHsvPacketData` is the
filter program. The word in front of each packet is its length in quadwords,
which the C code passes to `sceVif1PkRef` (`svStaticRefQuadwordCount`,
`gXglPacketRefCount`, `gFilterHsvPacketQwc` and the five
`gPxyVu1Microcode...Qwords` words).

Loading a program replaces the previous one, because every program starts at
address 0. The effect code, the water code and the filter code therefore load
their own program each time they draw. The model code remembers the loaded
model program in `xglPacketMode` and loads a program only when the mode
changes. `xglPacketModeReset` sets that variable to -1, which forces the next
model to load its program again. `tiWaterDrawAll` calls it after the water and
`pxyRenderModelBatches` calls it before the models of each camera.
`nmlPacketClrAll` resets it together with the other caches, but no C code
calls that function. The effect and filter code do not reset the mode, so the
reset at the start of each camera's models is what brings a model program
back after them.

The flowchart shows which C code puts which program into VU1.

```mermaid
flowchart TD
    subgraph models["model packet code (src/main/pxy_packet_state.c)"]
        E0["pxyPacketEnterPlainMode"] --> P0["Plain, mode 0"]
        SM["pxyPacketSelectMode"] --> P1["Map, mode 1"]
        SM --> P2["Break-up, mode 2"]
        SM --> P3["Scene, mode 3"]
        SM --> P4["E.S. battle, mode 4"]
        SM --> P0
    end
    SV["svDrawScene → svDrawSendStaticRef"] --> EF["Effect program"]
    TW["tiWaterDrawItem → tiWaterSendFrame<br/>→ xglPacketRefTable"] --> WA["Water program"]
    FM["filterMonotoneDraw"] --> FI["Filter program"]
    EF -.->|"used without loading"| SD["sdv ribbons, sef line effects"]
    WA --> R["tiWaterDrawAll → xglPacketModeReset:<br/>next model reloads its program"]
    PR["pxyRenderModelBatches,<br/>each camera"] --> R
```

### What the C side sets up

The C side selects one of five VU1 programs per model in `pxyPacketSelectMode` and loads it with a VIF REF of the program data (`gPxyVu1MicrocodeModeZero` to `gPxyVu1MicrocodeModeFour`). `pxyPacketEnterPlainMode` loads program 0 for the camera set-up. The programs are started at three entry points through VIF MSCAL codes: entry 2 in `pxyDrawPartData` for each geometry entry, entry 3 in `nmlPacketAddGsFlush` and entry 4 in `nmlPacketAddGsFlushWide` for GS register packets. Before a part is drawn, the C side has written into VU1 data memory the camera constants (0x328 to 0x342, 0x339, 0x3BF, 0x3C0, 0x3E2), the GIF tag templates (0x35C, 0x3BA, 0x33C), the per-model block (fog constants 0x39C, track values 0x370, best records 0x37C, ALPHA pair 0x3DB, 0x39D, 0x3E7, clip planes 0x352, TEST/ZBUF list 0x3DC), the light and model matrices (0x384, 0x33E, 0x387, 0x38A, 0x3D4, 0x3D8 and the model and screen matrices), the break-up data (0x3C9, 0x3CD), the joint matrices from 0x228, the flags and fade quadword at 0x3C5, the uniform scale at 0x3CE, the part style at 0x3C6 and the batch word at 0x3FC. The geometry itself is passed by reference, as the geometry entry of the part in the model file.

### Where the programs are stored

All eight VU1 programs and the VU0 program are packets in the data of the
executable. Seven sit in `.vudata`, a section of 0x11cc0 bytes at virtual
address 0x515b00. The effect program sits alone in `.vutext`, a section of
0x2530 bytes at 0x3172f0. The four model packets that follow the filter fill
`.vudata` to its last byte.

| Program | Unit | Section | Count word | Packet | Packet size | Code |
| --- | --- | --- | --- | --- | --- | --- |
| Effect | VU1 | `.vutext` | 0x3172f0 | 0x317300 | 594 quadwords | 1181 pairs, 9448 bytes |
| Water | VU1 | `.vudata` | 0x515b00 | 0x515b10 | 188 quadwords | 372 pairs, 2976 bytes |
| Filter | VU1 | `.vudata` | 0x5166d0 | 0x5166d4 | 68 quadwords | 134 pairs, 1072 bytes |
| VU0 resident | VU0 | `.vudata` | none | 0x516b20 | 114 quadwords, a DMA chain | 224 pairs, 1792 bytes |
| E.S. battle | VU1 | `.vudata` | 0x517240 | 0x517250 | 835 quadwords | 1661 pairs, 13288 bytes |
| Break-up | VU1 | `.vudata` | 0x51a680 | 0x51a690 | 772 quadwords | 1536 pairs, 12288 bytes |
| Scene | VU1 | `.vudata` | 0x51d6d0 | 0x51d6e0 | 873 quadwords | 1738 pairs, 13904 bytes |
| Plain | VU1 | `.vudata` | 0x520d70 | 0x520d80 | 841 quadwords | 1674 pairs, 13392 bytes |
| Map | VU1 | `.vudata` | 0x524210 | 0x524220 | 858 quadwords | 1708 pairs, 13664 bytes |

Each VU1 packet holds only VIFcodes. An `MPG` code loads each run of up to 256
pairs, and the runs fill program memory from address 0, so a program of 1674
pairs takes seven `MPG` codes. Each `MPG` code is a single word that sits just
before an 8-byte boundary, padded with a `NOP` code, so that the pairs behind
it are aligned. The packets of the model programs, the effect program and the
water program end with the two codes `BASE` and `OFFSET`, which set up the
double buffer described in [The double buffer](#the-double-buffer). The filter
packet has no `BASE` and no `OFFSET`, because its program does not use the
double buffer.

The filter packet has a peculiarity. Its count word at 0x5166d0 is directly
followed by the `MPG` code at 0x5166d4, and `filterMonotoneDraw` references
the packet at that unaligned address. The DMA controller keeps the low four bits of
every address at 0, so the transfer starts at 0x5166d0 and the count word
(68, which is a `NOP` when read as a VIFcode) passes through VIF1 harmlessly. 68 quadwords from
0x5166d0 end at 0x516b10, and the stray word 0x72 at 0x516b10 is then never
sent.

The VU0 program is stored differently. It is a DMA chain for VIF0: a `CNT` tag
with 112 quadwords, whose VIF words are a `NOP` and an `MPG` of 224 pairs at
address 0, then the code, then an `END` tag with no data.

The executable also carries a DVP overlay table (`.DVP.ovlytab`) with 43
entries of 12 bytes: the offset of a section name, the address of a run of
code in the executable and the VU address of that run. Each entry belongs to
one `MPG` run of the packets above and gives its VU address, and the matching
`.DVP.overlay` section gives its size. The bytes of those sections are filler
(0xa5a5, 0x3d3d, zero) and not the code. The game never reads the table. It is
a record of how the packets were assembled, and it agrees with every run.

The diagram shows the order of the packets in `.vudata`.

```
0x515b00  +--------------------------------------------+
          | water: count word, 188 quadwords           |
0x5166d0  +--------------------------------------------+
          | filter: count word, 68 quadwords, 0x72     |
0x516b20  +--------------------------------------------+
          | VU0 resident program: DMA chain            |
0x517240  +--------------------------------------------+
          | E.S. battle (mode 4): count, 835 quadwords |
0x51a680  +--------------------------------------------+
          | Break-up (mode 2): count, 772 quadwords    |
0x51d6d0  +--------------------------------------------+
          | Scene (mode 3): count, 873 quadwords       |
0x520d70  +--------------------------------------------+
          | Plain (mode 0): count, 841 quadwords       |
0x524210  +--------------------------------------------+
          | Map (mode 1): count, 858 quadwords         |
0x5277c0  +--------------------------------------------+  end of .vudata
```

### The model programs

The five model programs are variants of one source. They share the dispatcher,
the material routine, the skinning loops, the geometry pass and most helper
routines, and they keep the same layout of data memory. They differ in the
drawing routines that follow the geometry pass.

| Program | Compared with Plain |
| --- | --- |
| Scene | The same structure. The lighting loops are rewritten: the one-layer loop uses three directional lights and one ambient color, and the clip plane fade is built into the loops. The two bump kinds 9 and 12 have no routine |
| E.S. battle | The same routines as Plain without point lights, without the clip plane fade and without the shadow styles 3 and 4. It keeps the bump kinds 9 and 12, and it has a fast loop for the reflection kinds 8 and 11 |
| Map | No skinning. Vertex colors instead of directional lights, fog per vertex, a triangle clipper, a shadow receiver with a distance falloff, and a screen sampling style of its own |
| Break-up | The vertex loops are replaced by a loop over single triangles |

Two changes run through all programs except Map. A new **fixed-point vertex
routine** converts vertex arrays stored as integers into floats before
anything else reads them (see [Fixed-point vertices](#fixed-point-vertices)).
And no program has a morph step: a batch is never blended with morph targets
on VU1, so the track records at 0x37c are uploaded but not read by any model
program.

`pxyPacketSelectMode` chooses the program for each model from its packet.
The order of the tests decides which program wins when several apply.

```mermaid
flowchart TD
    A["pxyPacketSelectMode(packet)"] --> B{"render status bit 0x8000<br/>(set by pxySetBreakup)"}
    B -->|"set"| M2["mode 2: Break-up"]
    B -->|"clear"| C{"header flag 0x1"}
    C -->|"set"| M1["mode 1: Map"]
    C -->|"clear"| D{"pxyModeFourEnabled<br/>(draw flag 0x80000)"}
    D -->|"set"| M4["mode 4: E.S. battle"]
    D -->|"clear"| E{"pxyModeThreeEnabled<br/>(draw flag 0x10)"}
    E -->|"set"| M3["mode 3: Scene"]
    E -->|"clear"| M0["mode 0: Plain"]
    M0 --> L{"same as xglPacketMode?"}
    M1 --> L
    M2 --> L
    M3 --> L
    M4 --> L
    L -->|"no"| R["REF of the program packet,<br/>xglPacketMode = new mode"]
    L -->|"yes"| K["keep the loaded program"]
```

### Entry points

Every model program has three entry points. `pxyPacketGetProgramField`
returns them for the current mode as fields 2, 3 and 4, already divided by 8.
Fields 0 and 1 are the packet and its quadword count.

| Mode | Program | Model entry (field 2) | GS entry (field 3) | Wide GS entry (field 4) |
| --- | --- | --- | --- | --- |
| 0 | Plain | 0x601 (`D_3008`) | 0x198 (`D_CC0`) | 0x19d (`D_CE8`) |
| 1 | Map | 0x635 (`D_31A8`) | 0x1d5 (`D_EA8`) | 0x1da (`D_ED0`) |
| 2 | Break-up | 0x578 (`D_2BC0`) | 0x192 (`D_C90`) | 0x197 (`D_CB8`) |
| 3 | Scene | 0x639 (`D_31C8`) | 0x198 (`pxyVu1Mode3Label0CC0`) | 0x19d (`pxyVu1Mode3Label0CE8`) |
| 4 | E.S. battle | 0x5f9 (`D_2FC8`) | 0x195 (`D_CA8`) | 0x19a (`D_CD0`) |

The first pair of every entry point carries the E bit, the "end program" flag.
An `MSCAL` to an entry point therefore stops at once and only sets the address
at which the next `MSCNT` resumes. `pxyPacketEnterPlainMode` sends such an
`MSCAL` to the GS entry right after loading the Plain program.

The two GS entries are three-pair loops. `nmlPacketAddGsFlush` collects the
GS register writes of the direct queue (`xglDirectQueueBuffer`), unpacks them
with a GIF tag in front to address 0x330, sends `MSCAL` to the GS entry and
then `MSCNT`. The `MSCNT` runs three pairs: `XGKICK` of address 0x330 and a
branch back to the entry, where the program stops again. The wide entry is the
same with address 0x228. `nmlPacketAddGsFlushWide` uses it, and because the
list then overwrites the joint matrices at 0x228, that function also clears
the matrix cache. A register list reaches the GS through PATH1 this
way, in order with the strips that the same program kicks.

```mermaid
sequenceDiagram
    participant C as nmlPacketAddGsFlush
    participant V as VIF1
    participant U as VU1 model program
    participant G as GS
    C->>V: UNPACK GIF tag and register writes to 0x330
    C->>V: MSCAL GS entry (field 3)
    V->>U: start at the entry, E bit: stop at once
    C->>V: MSCNT
    V->>U: resume after the entry
    U->>G: XGKICK 0x330 (register list through PATH1)
    U->>U: branch back to the entry, E bit: stop
    C->>V: FLUSH
```

### Batches of a part

The model entry is a dispatcher. `pxyDrawPartData` sends `MSCAL` to the model
entry and then references the VIF data of the part inside the `.pxy` file.
That data is a series of **batches**. Each batch is one or more `UNPACK` codes
followed by `MSCNT`, and each `MSCNT` runs the dispatcher once. The dispatcher
reads the address of the batch with `XTOP` and looks at the first quadword, the
batch header.

| Header lane | Content |
| --- | --- |
| x | The count of vertices in the low 15 bits. In a setup batch, the material kind |
| y | The batch type |
| z | In a vertex batch with fixed-point data, the scale of the positions |
| w | Bit 0 says that the batch has a color per vertex. Bits 1 to 4 select the skinning form, and the value 2 means one bone per vertex |

The batch type selects what the dispatcher does.

| Type | Batch | Action |
| --- | --- | --- |
| 0, 3 | Vertex batch | Convert fixed-point data, skin the vertices, then jump to the drawing routine that the last setup batch chose |
| 1 | Setup batch | Read the material, send its GS registers and choose the drawing routine |
| 2 and others | Flush batch | Kick the TEXFLUSH packet at 0x32d |

After each batch the program returns to the model entry and stops. VIF1 then
unpacks the next batch and resumes it. The flowchart shows one run of the
dispatcher in the Plain program. The pair numbers are those of Plain.

```mermaid
flowchart TD
    A["MSCNT resumes at the model entry 0x601"] --> B["XTOP: address of the batch<br/>read header lane y"]
    B --> C{"batch type"}
    C -->|"1"| D["setup batch"]
    C -->|"0 or 3"| E["vertex batch"]
    C -->|"other"| F["XGKICK the TEXFLUSH<br/>packet at 0x32d"]
    D --> D1{"part style<br/>0x3c6 lane w"}
    D1 -->|"0"| D2["routine by material kind"]
    D1 -->|"1 to 6"| D3["routine of the style"]
    D2 --> D4["store routine address<br/>at 0x3fd"]
    D3 --> D4
    D4 --> D5["material routine at address 0:<br/>registers, tags, material values"]
    E --> E1["copy the strip tag from 0x3b8<br/>183 quadwords behind the header,<br/>set NLOOP"]
    E1 --> E2["fixed-point routine (0x186)"]
    E2 --> E3["skinning routine (0x1a2)"]
    E3 --> E4["jump to the routine<br/>stored at 0x3fd"]
    E4 --> E5["geometry pass, color pass,<br/>XGKICK"]
    D5 --> Z["stop on the E bit"]
    E5 --> Z
    F --> Z
```

### The setup batch and the material

A material is the content of the setup batch, and the material routine of each
model program reads it. The routine sits at address 0 in Plain and Map and at
pair 0x12 in Break-up, Scene and E.S. battle, where the fixed-point routine
takes address 0. The routine does four things.

It first sends the GS registers of the material. The second quadword of the
setup batch is a GIF tag, and the register writes that follow it are copied
to the output area together with the tag. The routine raises the count of the
tag by two and appends a `TEST_1` value and a `ZBUF_1` value, which it picks
from the six values at 0x3dc by material flags. `pxyPacketUploadModelState`
prepared those six values for the current pass, and the material chooses
among them. The routine writes the register numbers of the six templates at
0x342 into the list and into the two small register packets at 0x3ac and
0x3b2, which hold the texture state of the first and the second layer.
`xglPacketInitVuState` uploads those templates: `TEX0_1`, `CLAMP_1`, `ALPHA_1`,
`ALPHA_2`, `TEX1_1` and `TEX1_2`. The routine kicks the list and the packet at
0x3ac before it returns, so the texture of the first layer is set once per
material and not once per strip.

It then resolves the animated values of the material. Several values of the
batch are stored next to an index and a lane number. The routine reads the
quadword at 0x370 plus the index, which is one of the 20 track values that
`pxyPacketUploadModelState` sends for models with header flag 0x4, rotates it
by the lane number and multiplies. The UV scroll of both layers is built this
way, so a track of the model can scroll a texture without any C code that
knows the material.

It stores the material values that the loops read later.

| VU1 address | Stored value |
| --- | --- |
| 0x3be | UV scroll of the first layer in x and y |
| 0x3c7 | UV scroll of the second layer in x and y |
| 0x3c1 | Specular color in x, y and z, multiplied by the fade vector of 0x3ce. Lane w is the specular exponent count |
| 0x3c2 | A material vector. Lane w scales the bump offset |
| 0x3c3 | UV scale of the second layer |
| 0x3c4 | The material flag word. Lane y holds more flags, among them bit 0x8 for fixed-point data |
| 0x39b | Two values for the distance fade of the Map program, in z and w |
| 0x3fb | The multiply color, a copy of the global color at 0x341 |

It finally chooses the GIF tag of the strips. The table at 0x35c holds 16 tags
for triangle strips with Gouraud shading, which `pxyPacketUploadGifTemplates`
uploads from `pxyGifTagTemplates` or `pxyGifTagTemplatesUntextured`. The
index is built from bits.

| Index bit | Meaning | Set when |
| --- | --- | --- |
| 1 | No texture | Part style 5, or a material flag says so |
| 2 | Alpha blending | Flag bit 0x10 of 0x3c5, draw pass 1 |
| 4 | Five registers per vertex | The material kind has two layers |
| 8 | Fog | Flag bit 0x2 of 0x3c5 is set and the material does not turn fog off |

The tags with three registers list `ST`, `RGBAQ` and `XYZF2`. The tags with
five registers list `ST`, a no-operation register, `RGBAQ`, another
no-operation register and `XYZF2`. The chosen tag is stored at 0x3b8. The tag
of the second layer is taken from the two tags at 0x3ba (uploaded from
`pxyGifParamTemplates`) and stored at 0x3b9. It lists a
no-operation register, `ST`, another no-operation register, `RGBAQ` and
`XYZF2`, and it selects GS context 2. The empty end tag at 0x33c closes every
strip.

When flag bit 0x800 of 0x3c5 is set (`gPxyBlackFogFlag` in the C code) and the
material does not opt out, the routine stores zero in the multiply color and
clears the red, green and blue of every light color, both ambient colors and
the point light colors in VU1 memory. The material is then drawn black. An
unlit material makes the light loader replace all light colors by zero and both
ambient colors by one, so the vertex color passes through unchanged.

### Material kinds and part styles

The setup batch chooses the drawing routine from two numbers. The part style
comes from the C code, in lane w of 0x3c6, which `pxyPacketUploadPartStyle`
writes. The material kind comes from the file, in lane x of the batch header.
The kind is used only for part style 0.

| Part style | Set by the C code when | Routine of the Plain program |
| --- | --- | --- |
| 0 | None of the cases below | By material kind |
| 1 | | The one-layer lit routine, whatever the kind |
| 2 | Model mode bit 0x8 | Geometry only. The color is a constant 128, with the alpha scaled by the color scale of 0x3c5 |
| 3 | Render status 0x10000000, the shadow camera | Shadow texture, see [Shadow styles](#shadow-styles) |
| 4 | Render status 0x20000000 | Shadow receiver, see [Shadow styles](#shadow-styles) |
| 5 | Render status 0x1000000, the shadow map | Geometry only, without texture |
| 6 | Model mode bit 0x1000 or 0x2 | Screen sampling, see [Screen sampling](#screen-sampling) |

The lit programs handle the material kinds 5 to 12. The table gives the
routines of Plain. Kinds 9 and 12 are drawn only by the E.S. battle program.

| Kind | Layers | Plain entry | Routine |
| --- | --- | --- | --- |
| 10 | 1 | 0x5cf | Diffuse light |
| 7 | 1 | 0x5db | Diffuse light and a specular highlight |
| 5, 6 | 2 | 0x5e7 | Highlight, and a second texture layer that uses the same coordinates with its own scroll and scale |
| 8, 11 | 2 | 0x5f3 | Highlight, and a second layer whose coordinates come from the reflection vector |
| 9, 12 | 2, drawn in three kicks | none in Plain | E.S. battle only: the second coordinates are shifted along the direction of light 0. Kind 12 first clears the specular color |

Kinds 6 and 8 fall back to the one-layer routine when two bits of a word in
the setup batch are both set and the part is not in draw pass 1. An unknown
kind selects the routine at 0x687, which only kicks the TEXFLUSH packet, so
the part is not drawn. In Plain the kinds 9 and 12 also land there.

The flowchart shows the choice in the setup batch of the Plain program.

```mermaid
flowchart TD
    S["setup batch"] --> PS{"part style (0x3c6.w)"}
    PS -->|"4"| R4["copy blended tag 0x35e to 0x3b8<br/>receiver 0x59c, skip material routine"]
    PS -->|"3"| R3["shadow texture 0x5b6"]
    PS -->|"2 or 5"| R2["constant color 0x5a4"]
    PS -->|"6"| R6["screen sampling 0x5ac"]
    PS -->|"1"| R1["one-layer lit 0x5cf"]
    PS -->|"0"| K{"material kind"}
    K -->|"10"| R1
    K -->|"7"| K7["highlight 0x5db"]
    K -->|"5, 6"| K5["two layers 0x5e7"]
    K -->|"8, 11"| K8["reflection layer 0x5f3"]
    K -->|"other"| TF["TEXFLUSH only 0x687"]
    R3 --> MR["material routine"]
    R2 --> MR
    R6 --> MR
    R1 --> MR
    K7 --> MR
    K5 --> MR
    K8 --> MR
```

### A vertex batch

A vertex batch holds arrays of n quadwords each, one after the other behind
the header. The first array holds the positions, with the texture coordinate s
in lane w. The second holds the normals, with t in lane w. The low bit of the
t word is also read as an integer and marks the first vertex of a new strip,
so one batch can hold several strips. The arrays that follow depend on the
batch: bone weights and bone indices for a skinned batch and a color array
when bit 0 of header lane w is set.

The lit programs work on a batch in up to four steps. Each step is a loop over
all vertices.

1. **Fixed-point conversion.** When bit 0x8 of lane y of the material word at
   0x3c4 is set, the positions and normals arrive as integers and are
   converted in place. See [Fixed-point vertices](#fixed-point-vertices).
2. **Skin.** When bits 1 to 4 of header lane w are not zero, positions and
   normals are transformed in place by the joint matrices at 0x228. See
   [Skinning](#skinning).
3. **Geometry pass.** Each position is transformed, clipped, projected and
   written to the output area together with its texture coordinates. See
   [The geometry pass](#the-geometry-pass).
4. **Color pass.** Each vertex is lit and its color is written into the slot
   that the geometry pass left free. See [Lighting](#lighting).

The output area starts 183 quadwords behind the batch header. Its first
quadword is the strip tag from 0x3b8 with `NLOOP` set to the vertex count.
Three or five quadwords per vertex follow. The color pass ends the strip with
the empty end tag from 0x33c. When every vertex of the batch failed the clip
test, the routine skips the color pass and the kick and only kicks the
TEXFLUSH packet.

```mermaid
flowchart LR
    A["batch in the<br/>input buffer"] --> B["fixed point to float<br/>(0x3c4.y bit 0x8)"]
    B --> C["skin<br/>(header lane w)"]
    C --> D["geometry pass:<br/>STQ and XYZF2"]
    D --> E{"all vertices<br/>outside?"}
    E -->|"yes"| F["TEXFLUSH only"]
    E -->|"no"| G["color pass:<br/>RGBAQ"]
    G --> H["XGKICK, once per layer"]
```

### Fixed-point vertices

The Plain, Break-up, Scene and E.S. battle programs accept vertex arrays
stored as fixed-point integers. The routine sits at pair 0x186 in Plain and at
pair 0 in the three others. The vertex batch calls it before the skinning
routine.

The routine reads lane y of the material word at 0x3c4 and does nothing when
bit 0x8 is clear. Otherwise it walks both arrays of the batch together:

1. It reads a position and a normal as four integers each.
2. It converts both with `ITOF12`, which treats each integer as a number with
   12 fraction bits, so 4096 becomes 1.0.
3. It multiplies x, y and z of the position by lane z of the batch header.
4. It writes both back in place, so the following loops see ordinary floats.

The texture coordinates s and t in the w lanes are converted with the same
12 fraction bits. The likely purpose is compact vertex data. VIF1 can unpack
16-bit integers into these 32-bit lanes, and the scale in the header restores
the size of the model. The Map program has no such routine, so map
models always carry float vertices.

```mermaid
flowchart TD
    A["vertex batch"] --> B{"0x3c4 lane y<br/>bit 0x8"}
    B -->|"clear"| Z["return: arrays are floats"]
    B -->|"set"| C["for each of the n vertices"]
    C --> D["position = ITOF12(position)<br/>xyz × header lane z"]
    C --> E["normal = ITOF12(normal)"]
    D --> F["store in place"]
    E --> F
    F --> C
    F --> Z
```

### The geometry pass

The geometry pass uses the matrix at 0x396, which `pxyPacketUploadMatrices`
uploads as camera matrix times model matrix (times the shadow matrix for a
shadow-map pass). For one vertex the program:

1. Multiplies the position by the matrix. The result is the clip coordinate.
2. Multiplies x, y and z of the clip coordinate by the vector at 0x39d, which
   `pxyPacketUploadModelState` sets to (1, 1, 1, 0), and tests the result
   against w with `CLIPW`.
3. Divides by w, which gives Q = 1/w, then multiplies x, y and z by the
   screen scale at 0x33f, adds the screen offset at 0x340 and converts to the
   12.4 fixed point of the GS.
4. Builds the texture coordinates as s plus the scroll x and t plus the scroll
   y of 0x3be, and writes s, t and 1, each multiplied by Q and by the
   field-of-view scale at 0x339.
5. Writes the flag bits and the fog value into lane w of the position.

`xglPacketInitVuState` computes the field-of-view scale: when the field of
view of the camera is below 40 degrees it is tan(20°) / tan(fov / 2),
otherwise 1. It multiplies S, T and Q by the same factor, so the texture
stays where it is and only Q changes. The GS computes the mipmap level from Q
as `(log2(1 / Q) << L) + K`, so a larger Q selects a finer level. Below 40
degrees the factor is above 1, and a zoomed view keeps sharper textures.

The lit programs copy lane y of 0x3c5, the fog value of the whole model, into
the fog field of every `XYZF2`. The Map program computes fog per vertex, see
[The Map program](#the-map-program).

The programs do not send a kick per triangle. They mark triangles that must
not be drawn with the `ADC` bit of `XYZF2`, bit 15 of lane w. The GS stores
such a vertex without drawing the triangle that it closes. The bit comes from
a small shift register in an integer register. For each vertex the program
ORs flags into it, doubles it and writes it into lane w. A flag therefore
reaches bit 15 one vertex later for every position that it starts lower.

```
value ORed in   why                              ADC set on
-------------   ------------------------------   ---------------------------
0x6000          first vertex of a strip          this vertex and the next
0x7000          this vertex failed CLIPW         this vertex and the next two
0x4000          the triangle faces away          this vertex only
```

The four integer constants at 0x328 (0x6000, 4095, 0x7fff and 0x7000, written
by `xglPacketInitVuState`) let the loop pick these values with an indexed load
instead of a branch. A vertex outside the clip volume removes all three
triangles that it belongs to. Except in the Map program, the model programs
never cut a triangle.

The **face test** runs when lane y of 0x3c6, the style level of the part, is
not zero. The loop keeps the last two positions at 0x335 and 0x336. For each
vertex it takes the cross product of the two edges of the new triangle and the
dot product of that normal with the direction to the camera, whose position in
model space sits in lane w of the three light rows at 0x384. The sign of the
result, the parity of the strip and the sign in lane x of 0x3c6 decide.
`pxyPacketUploadPartStyle` sets that sign to 1 or -1 by the style level, so
the level chooses which side is removed.

```mermaid
flowchart TD
    P["position (model space)"] --> M["× matrix 0x396"]
    M --> CL["xyz × 0x39d, CLIPW against w"]
    CL --> DV["Q = 1 / w"]
    DV --> SC["xyz × Q × screen scale 0x33f<br/>+ screen offset 0x340"]
    SC --> FX["FTOI4: 12.4 fixed point"]
    P --> ST["(s + scroll.x, t + scroll.y, 1)<br/>× Q × fov scale 0x339"]
    CL --> SR["shift register:<br/>0x7000 on clip fail"]
    FT["face test (style level)"] --> SR
    SR --> W["ADC bit and fog in lane w"]
    FX --> O["XYZF2 slot"]
    W --> O
    ST --> O2["ST slot"]
```

### Skinning

The Plain, Scene, E.S. battle and Break-up programs skin on their own. The Map
program has no skinning code. Skinning runs as a separate loop after the
fixed-point conversion and overwrites the positions and normals of the batch,
so the drawing routines are the same for skinned and rigid batches.

A skinned batch has two more arrays. One holds four weights per vertex. The
other holds four integers per vertex, and each integer is the offset of a
joint matrix from 0x228, the area that `pxyPacketUploadBoneMatrices` fills
(up to 64 matrices of four quadwords). The value 255 ends the list of a
vertex. The loop transforms the position by each matrix, including its
translation, and the normal by its upper three rows, multiplies by the weight
and adds up. Up to four joints per vertex are possible.

When bits 1 to 4 of header lane w have the value 2, each vertex has one joint
and no weights. The loop then transforms position and normal by that single
matrix.

When flag bit 0x400 of 0x3c5 is set, which the C code does for render status
bits 0x10000 and 0x200000, a second form of both loops is used. It scales
every skinned normal back to unit length with `ERLENG`, the reciprocal length.
This is needed when the joint matrices carry a scale.

### Lighting

The color pass reads the light data that `pxyPacketUploadMatrices` prepared in
model space. The three rows at 0x384 hold the directions of lights 0 to 2,
transposed, so that one multiply-add sequence gives all three dot products at
once. The three rows at 0x387 hold lights 3 to 5 in lanes x, y and z and a
seventh direction, the view direction, in lane w. The eight rows at 0x38a hold
the six light colors, the ambient color and the lower ambient color. The light
set itself is described under [Lights](#lights).

For one vertex with normal N and vertex color V the Plain and E.S. battle
programs compute:

1. The six dot products of N with the light directions, each clamped at 0.
2. A hemisphere factor h = (N · view direction + 1) / 2.
3. The light sum: each light color times its dot product, plus the ambient
   color times h, plus the lower ambient color times (1 - h).
4. The color: light sum times V, plus the point light sum, limited to 255.
5. The alpha: vertex alpha times lane w of the ambient color.

V is the color of the vertex when the batch has a color array. Otherwise the
loop reads the same quadword for every vertex. The two ambient colors make a
two-color ambient light. A normal that points along the view direction gets
the upper color, one that points against it gets the lower color, and normals
in between get a mix.

```mermaid
flowchart TD
    N["normal N"] --> D1["N · light 0, 1, 2<br/>clamped at 0"]
    N --> D2["N · light 3, 4, 5<br/>clamped at 0"]
    N --> H["h = (N · view direction + 1) / 2"]
    D1 --> S["light sum"]
    D2 --> S
    H --> A["ambient × h +<br/>lower ambient × (1 - h)"]
    A --> S
    S --> M["× vertex color"]
    P["point lights<br/>(flag 0x40, Plain only)"] --> ADD["+"]
    M --> ADD
    SP["highlight<br/>(kinds 5 to 9, 11, 12)"] --> ADD
    ADD --> C["limit to 255,<br/>convert to integers"]
    C --> O["RGBAQ slot of the vertex"]
```

**Specular highlight.** The kinds with a highlight compute the direction from
the vertex to the camera position at 0x33e, scale it to unit length and
reflect it about the normal. They take the dot product of the reflection with
the directions of lights 0 to 2 and clamp it at 0. Each result is then squared
k + 1 times, where k is the integer in lane w of 0x3c1, which raises it to the
power 2^(k+1). The three powers weight the colors of lights 0 to 2. The sum is
multiplied by the vertex color, by the specular color of 0x3c1 and by lane z
of 0x3c5, and added to the color. Lights 3 to 5 give no highlight.

**Point lights.** When flag bit 0x40 of 0x3c5 is set, a helper adds up to
three point lights. The positions sit at 0x3d4 to 0x3d6 transposed: the x of
the three lights, then their y, then their z. One subtraction per row thus
gives the offsets from the vertex to all three lights. The helper computes,
for each light, the dot product of the normal with the offset, clamps it at 0
and divides it by the squared distance. The three results weight the colors at
0x3d8 to 0x3da. Two of the three reciprocals come from the divider and the
third from the `ERSADD` instruction, which needs the third light once more as
a plain vector at 0x3d7. `pxyPacketUploadMatrices` uploads the four position
rows and the three colors. In the Plain program the helper sits at 0x388.

**Clip plane fade.** When flag bit 0x200 of 0x3c5 is set, a helper reads the
plane in the w lanes of 0x352 to 0x356. It computes the distance of the vertex
from the plane, clamps it between 0 and a limit in lane w of 0x357, and
multiplies the vertex alpha by it. Geometry thus fades out as it comes near
the plane instead of ending with a hard edge. The C code sets the flag for
translucent models with render status 0x2000 or for status 0x4000. In the
Plain program the helper sits at 0x3b3.

The Scene program uses a shorter formula in its one-layer loop: the colors of
lights 0 to 2, each times its clamped dot product and the vertex color, plus
the ambient color times the vertex color. It has no hemisphere term, no lights
3 to 5 and no point lights in that loop, and the clip plane fade is part of
the loop.

### Two layers

A two-layer kind writes five quadwords per vertex: the first texture
coordinates, the second texture coordinates, the first color, the second color
and the position. The program sends this one block to the GS more than once
and changes only the GIF tag in front of it. The no-operation registers in
each tag make the GS skip the two quadwords that belong to the other layer.

For kinds 5, 6, 8 and 11 the order is:

1. `XGKICK` the register packet of the first texture at 0x3ac.
2. `XGKICK` the strip with the tag that lists `ST`, skip, `RGBAQ`, skip,
   `XYZF2`.
3. `XGKICK` the register packet of the second texture at 0x3b2.
4. Overwrite two lanes of the tag with the second-layer tag from 0x3b9 and
   `XGKICK` the same strip again. It now lists skip, `ST`, skip, `RGBAQ`,
   `XYZF2` and draws with GS context 2.

In Plain the kick sequence of one layer sits at 0x5be and that of two layers
at 0x5c2. The second coordinates of kinds 5 and 6 are s and t plus the second
scroll of 0x3c7, times the scale of 0x3c3. The second coordinates of kinds 8
and 11 are a reflection map. The reflection vector of the highlight is turned
into world space by the upper three rows of the model matrix at 0x3a7, its x
and y are moved from the range -1 to 1 into 0 to 1 and scaled by 0x3c3, and
the result is multiplied by Q.

```mermaid
sequenceDiagram
    participant C as packet code
    participant V as VIF1
    participant U as VU1
    participant G as GS
    C->>V: UNPACK part state, MSCAL model entry
    C->>V: REF part data in the .pxy file
    V->>U: UNPACK setup batch, MSCNT
    U->>G: XGKICK material registers and first texture
    V->>U: UNPACK vertex batch, MSCNT
    U->>U: fixed point, skin, geometry pass, color pass
    U->>G: XGKICK first texture registers (0x3ac)
    U->>G: XGKICK strip, first layer tag
    U->>G: XGKICK second texture registers (0x3b2)
    U->>G: XGKICK same strip, second layer tag
    V->>U: UNPACK next vertex batch, MSCNT
    C->>V: FLUSH
```

### Shadow styles

**Drawing into the shadow texture** is part style 3, chosen for the shadow
camera (render status 0x10000000). The routine writes the position times the
matrix at 0x396 without a divide, the constant color 128 and no texture
coordinates.

**Receiving a shadow** is part style 4. The setup batch copies the blended,
textured tag at 0x35e to 0x3b8 and selects the receiver routine, and the
material routine is not run. The routine transforms each position as usual.
It computes the texture coordinates from the matrix at 0x39e, the shadow
texture matrix: the position is multiplied by it, and x and y are scaled and
moved by the four values at 0x3c3. The color is constant.

The receiver routine also decides which triangles may show the shadow. The
rows at 0x392 hold the shadow light, transposed like the other lights. The
routine takes the dot product of the vertex normal with the light direction and
with the offset from the vertex to the light. When either result is negative,
it sets the flag 0x4000, which reaches the `ADC` bit, and the triangle is not
drawn. A shadow therefore does not appear on the far side of an object. In
Plain the receiver sits at 0x54d, the shadow texture routine at 0x321.

The receiver routine of the Map program does more. It first moves the position
into world space with the matrix at 0x3a7. It takes the distance to the shadow
light in x and z with a square root, multiplies it by a factor and subtracts
the result, limited to 128, from 128. The shadow thus gets weaker with the
distance from its light and ends where the value reaches zero.

The E.S. battle program has no routine for the part styles 3 and 4, so in
that mode a part with one of these styles is not drawn.

### Screen sampling

Part style 6 draws a part with the frame buffer as its texture. Ten quadwords
at 0x348 hold a GIF tag, five register writes and three scale vectors. The
routine first kicks the register packet at 0x348, then works on each vertex.

It computes the direction from the camera position at 0x33e to the vertex and
scales it to unit length. It builds a second point from the vertex, the view
direction and the normal, and projects that point with the same matrix as the
vertex itself. The screen position of the second point, scaled and moved by
the vectors at 0x34f to 0x351, becomes the texture coordinate. The part thus
shows the picture behind it, shifted by an amount that depends on the normal,
which gives the look of refraction through glass or heat. In Plain the routine
sits at 0x2d6.

The Map program has screen sampling too, as a new routine at 0x18a entered
through 0x61f, which kicks 0x348 first. It uses the constant color 128 for
every vertex instead of the vertex color.

### The Map program

The Map program draws models whose light is baked into vertex colors. It is
selected by header flag 0x1 of the model. It differs from the lit programs in
several ways.

**Vertex colors.** The color of a vertex is its color from the batch times the
multiply color at 0x3fb, limited to 255. No directional light is used in the
one-layer kinds. The two-layer kinds read the directions and colors of lights
0 to 2 for a highlight.

**Point lights.** When flag bit 0x40 is set, the helper at 0x1df adds up to
three point lights, so a map can still be lit by a light that moves. Its
weighting differs from the helper of the Plain program. The dot product of the
normal with the offset to the light is replaced by a constant weight of one,
so each point light falls off only with the inverse square of its distance and
lights every face of the map the same way.

**Fog per vertex.** When flag bit 0x2 is set, the loop computes the fog of each
vertex from the fog parameters at 0x39c, which `pxyPacketUploadModelState`
sends for render status bit 0x1. The value is parameter z plus parameter w
times Q, clamped between parameters x and y. It is converted to 12.4 fixed
point, masked with 0xff0 and written into the fog field of `XYZF2`.

**Distance fade.** When a material flag asks for it, a helper computes the
distance from the vertex to the camera, subtracts the start distance in lane z
of 0x39b and divides by the range in lane w. The alpha of the vertex is
multiplied by one minus that value, clamped at 0. Parts with this flag fade
out with distance.

**Triangle clipper.** When material flag 0x800 is set, the batch is not drawn
as it is. A routine (whose setup sits at 0x508 and runs at the start of every
vertex batch) first multiplies the rows of the matrix by the guard band
factors at 0x3e7 and transforms all vertices. It then cuts each triangle
against five planes, one after the other, with two work buffers 44 and 85
quadwords behind the batch header that swap roles after each plane. The five
records at 0x3e2 that `xglPacketInitVuState` uploads describe the planes. Each
holds a count that selects the coordinate, the pair of `CLIPW` flag bits of
the plane and a sign: (2, 0x820, -1), (1, 0x208, -1), (1, 0x104, 1),
(0, 0x82, -1) and (0, 0x41, 1). Where an edge crosses a plane, the routine
computes the crossing point and interpolates position, texture coordinates
and color. `pxyPacketUploadModelState` computes the guard band factors from the
frame size: 4096 / (width + 4), 4096 / (height + 4) / 1.4351852 and 1.001.
Large floor and wall polygons near the camera are thus cut at the edge of the
guard band instead of being removed whole.

The Map program has its own material kinds and part styles.

| Kind | Entry | Drawing |
| --- | --- | --- |
| 0, 1, 2 and unknown kinds | 0x5fa | One layer |
| 3, 8 | 0x629 | Two layers |
| 13 | 0x60e | Five quadwords per vertex, kicked once |
| 4 | 0x6a9 | Not drawn: only the TEXFLUSH packet |

| Part style | Entry | Drawing |
| --- | --- | --- |
| 0 | by kind | See above |
| 2 | 0x5fa | The one-layer routine |
| 4 | 0x5f2 | Shadow receiver with distance falloff (routine 0x36c) |
| 6 | 0x61f | Screen sampling with constant color (routine 0x18a) |
| others | | Not drawn |

The Map program chooses between three one-layer loops. The general loop runs
the face test, the distance fade and the point lights through helper calls.
Two shorter loops are used when none of these is needed, one with fog and one
without.

```mermaid
flowchart TD
    A["one-layer kind,<br/>part style 0 or 2"] --> CL{"material flag 0x800?"}
    CL -->|"yes"| CP["clip triangles against<br/>five guard band planes"]
    CL -->|"no"| B{"style level, distance fade,<br/>or point lights?"}
    CP --> B
    B -->|"yes"| G["general loop:<br/>face test, distance fade,<br/>point lights, fog"]
    B -->|"no"| C{"fog flag 0x2?"}
    C -->|"yes"| F["short loop with<br/>fog per vertex"]
    C -->|"no"| P["short loop<br/>without fog"]
```

### The Break-up program

The Break-up program is loaded for a model with render status bit 0x8000.
`pxySetBreakup` sets that bit, and `XenoActorDrawMotion` in
`src/main/xenoActor.c` calls it with the plane, a second plane row, a count,
three values and the mask of the geometries whose flag 0x100000 is set. The
C code calls the bit `PXY_STATUS_BREAKUP` and the uploaded block "reflect",
but the program reflects nothing. It treats the vertices of a batch as single
triangles and kicks every triangle on its own.

For each triangle it computes the centroid, the mean of the three positions
(a multiply by 0.333333). It then tests the centroid against the plane at
0x352. The test runs only when flag bit 0x1000 of 0x3c5 is set, which
`pxyPacketUploadFlagsAndFade` does for status 0x8000, and when lane w of 0x3cc
is not zero, which `pxyPacketUploadMatrices` sets for the geometries named in
the mask. A triangle on the near side of the plane is drawn unchanged. A
triangle on the far side is changed as follows.

1. A time t is the distance of the centroid from the plane, times lane y of
   0x3cd, times lane w of 0x3c9. The C code puts a blend value
   (`breakupProgress` in the source) into 0x3c9.w.
2. A scale factor between 1 and 1.5 is taken from the sine of a number made
   from the index of the triangle and its first position, so every triangle
   gets a different one. The program carries its own copy of the sine routine
   for this.
3. The three corners are moved to the centroid, scaled by the factor, turned
   by the matrix at 0x3c9 to 0x3cb and moved back. The normals are turned by
   the same matrix.
4. A horizontal push is added: the direction from the center at 0x3cc to the
   centroid in x and z, scaled to unit length, times 0.5, times t, times lane
   z of 0x3cd.
5. A vertical move is added: 4.9 times t squared (half of 9.8, the
   acceleration of a fall), times the sign in lane w of 0x3ca.

The triangle then goes through the usual transform and lighting. The farther a
triangle lies behind the plane, the more it has turned, drifted away from the
center and fallen. When the C code moves the plane through the model, the
model crumbles from one side to the other. The matrix at 0x3c9 is the one that
`pxyPacketStepRotation` turns a little further in every frame (draw flag
0x40), so the pieces tumble. The sign is -1 when the mode value
(`breakupMode`) is 2, which makes the pieces rise instead of fall.

```mermaid
flowchart TD
    A["three vertices"] --> B["centroid c"]
    B --> C{"flag 0x1000 and<br/>geometry in the mask?"}
    C -->|"no"| N["draw unchanged"]
    C -->|"yes"| D{"c behind the plane<br/>at 0x352?"}
    D -->|"no"| N
    D -->|"yes"| E["t = distance × 0x3cd.y × 0x3c9.w"]
    E --> F["scale about c by 1 to 1.5,<br/>turn by the matrix at 0x3c9"]
    F --> G["push away from the center in x and z,<br/>move by 4.9 t² × sign in y"]
    G --> H["transform, light,<br/>XGKICK the triangle"]
    N --> H
```

### The Scene program

The Scene program (mode 3) draws most models of the game, because the main
loop enables it every frame. Its structure follows Plain, with the routines in
other places and the one-layer lighting rewritten as described under
[Lighting](#lighting). Its material routine sits at pair 0x12 and its
fixed-point routine at pair 0.

| Selector | Entry | Drawing |
| --- | --- | --- |
| Kind 10, style 1 | 0x605 | One layer |
| Kind 7 | 0x611 | One layer with highlight |
| Kinds 5, 6 | 0x61d | Two layers. Kind 6 falls back to 0x605 |
| Kinds 8, 11 | 0x629 | Two layers with a reflection map. Kind 8 falls back to 0x605 |
| Kinds 9, 12 | 0x637, 0x635 | A bare return, see below |
| Style 2, 5 | 0x5da | Constant color |
| Style 3 | 0x5ec | Shadow texture |
| Style 4 | 0x5d2 | Shadow receiver |
| Style 6 | 0x5e2 | Screen sampling, kicks 0x348 first |
| Unknown kinds | 0x6c7 | TEXFLUSH only |

The bump kinds 9 and 12 select two pairs that hold only a return through
`vi15`. The vertex batch reaches its drawing routine with a jump from pair
0x658, and `vi15` then still holds 0x657, the return address of the skinning
call. The return therefore lands on 0x657, which loads the routine address
from 0x3fd again and jumps to the same return. A batch of kind 9 or 12 would
keep VU1 in this loop and never stop. The game's field models evidently never
use these kinds. The skinning call enters at 0x1a2, where eight empty pairs
come before the skinning code at 0x1aa.

```mermaid
stateDiagram-v2
    [*] --> Dispatch: MSCNT, vertex batch
    Dispatch --> FixedPoint: jalr vi15 (pair 0)
    FixedPoint --> Skin: return, jalr vi15 (0x1a2)
    Skin --> Load: return to 0x657, vi15 = 0x657
    Load --> Routine: load 0x3fd, jr
    Routine --> Draw: kinds 5 to 8, 10, 11
    Draw --> [*]: XGKICK, stop on the E bit
    Routine --> Load: kinds 9 and 12, jr vi15
```

### The E.S. battle program

The E.S. battle program (mode 4) is loaded while the E.S. battle loop of
`src/ov02/robo_battle.c` runs. It keeps the routines of Plain except for the
point lights, the clip plane fade and the shadow styles 3 and 4, and it differs
from Plain in two places.

**The reflection kinds 8 and 11** (entry 0x5c2, color routine 0x497) have a
fast loop that runs when flag bit 0x200 of 0x3c5 is clear. It computes the
diffuse light of lights 0 to 2 plus the ambient color, times the vertex color,
without the hemisphere term, without lights 3 to 5 and without a highlight,
and it builds the reflection coordinates of the second layer through the model
matrix at 0x3a7. When the flag is set, the full loop at 0x4d5 runs instead.

**The bump kinds 9 and 12** (entries 0x5ce and 0x5f7) are kept. Kind 12 clears
the specular color at 0x3c1 and continues as kind 9. The routine calls a
geometry pass and a color pass, then kicks the strip three times: once with
the first texture packet at 0x3ac, then twice with the second texture packet
at 0x3b2, each time after storing one of the quadwords at 0x3c0 and 0x3bf into
its `ALPHA_2` slot at 0x3b4 and after copying two tag lanes from 0x3bc or
0x3bd into the strip tag. Two details suggest that these kinds are leftovers.
The call that would skin the frame vectors of each vertex (pair 0x28a) is a
bare return, so the frame is never skinned. And `xglPacketInitVuState` writes
the floats (1, 0.4, 0.4, 2.5) to 0x3bf and (0, 128, 256, 0) to 0x3c0, which
are not meaningful `ALPHA_2` register writes.

```mermaid
flowchart TD
    K["kind 8 or 11, E.S. battle"] --> F{"0x3c5 flag 0x200"}
    F -->|"clear"| FL["fast loop 0x497:<br/>lights 0-2 + ambient, × vertex color,<br/>reflection UV through 0x3a7"]
    F -->|"set"| SL["full loop 0x4d5:<br/>hemisphere, six lights,<br/>highlight, clip plane fade"]
    FL --> KI["kick both layers"]
    SL --> KI
    B["kind 9 or 12"] --> B1["frame skinning: bare return"]
    B1 --> B2["geometry and color pass"]
    B2 --> B3["kick 1: first texture"]
    B3 --> B4["kick 2: ALPHA_2 from 0x3c0,<br/>tag lanes from 0x3bc"]
    B4 --> B5["kick 3: ALPHA_2 from 0x3bf,<br/>tag lanes from 0x3bd"]
```

### The double buffer

`BASE` and `OFFSET` make VIF1 double buffer the batches. Every `MSCAL` and
`MSCNT` swaps the input buffer between the address in `BASE` and that address
plus `OFFSET`. An `UNPACK` with the `FLG` bit counts its address from the
current buffer, and `XTOP` gives a program the address of the buffer that VIF1
has just filled. VIF1 can unpack the next batch into one buffer while VU1
works on the other.

| Program | BASE | OFFSET | Buffers | Output |
| --- | --- | --- | --- | --- |
| Model programs | 0 | 0x114 | 0x000 and 0x114 | 183 quadwords behind the batch header |
| Water | 0 | 0x1aa | 0x000 and 0x1aa | Behind the arrays of the batch |
| Effect | 0x28 | 0x1ea | 0x028 and 0x212 | In place, or the quad packet at 0x1e |
| Filter | none | none | none | Its own two buffers at 0 and 32 |

In the model programs the two buffers end at 0x228, where the joint matrices
begin. A buffer of 0x114 quadwords with the output at 183 leaves 93 quadwords
for the tag and the vertices of one strip.

```mermaid
sequenceDiagram
    participant V as VIF1
    participant A as buffer A (BASE)
    participant B as buffer B (BASE + OFFSET)
    participant U as VU1
    V->>A: UNPACK batch 1 (FLG)
    V->>U: MSCNT, XTOP = A
    U->>A: work on batch 1
    V->>B: UNPACK batch 2 while VU1 runs
    U-->>V: E bit: stop
    V->>U: MSCNT, XTOP = B
    U->>B: work on batch 2
    V->>A: UNPACK batch 3
```

### VU1 memory of the model programs

The C code uploads its parameters to fixed addresses above the two buffers,
and the programs keep their own work values between them. The diagram lists
quadword addresses. Entries marked with a star are written by the microcode
itself. The uploads of the C code are listed with their functions under
[Packets](#packets).

```
0x000  +----------------------------------------------------+
       | batch buffer 0: header, arrays, output from 0x0b7  |
0x114  +----------------------------------------------------+
       | batch buffer 1: header, arrays, output from 0x1cb  |
0x228  +----------------------------------------------------+
       | joint matrices, 4 quadwords each, up to 64         |
       | (also the register list of the wide GS entry)      |
0x324  | last joint matrix of a 64-matrix model             |
0x328  | integer constants: 0x6000, 4095, 0x7fff, 0x7000    |
0x32d  | GIF tag and TEXFLUSH                               |
0x330  | register list of the GS entry                      |
0x335  | * last two positions of the face test              |
0x339  | field-of-view scale       0x33a  second TEXFLUSH   |
0x33c  | empty end tag             0x33e  camera position   |
0x33f  | screen scale              0x340  screen offset     |
0x341  | global color                                       |
0x342  | six register templates: TEX0_1, CLAMP_1, ALPHA_1,  |
       | ALPHA_2, TEX1_1, TEX1_2                            |
0x348  | screen sampling: tag, five registers, three scales |
0x352  | clip planes (6)                                    |
0x35c  | 16 strip tags                                      |
0x370  | track values (20)                                  |
0x37c  | best records (4), read by no model program         |
0x384  | light directions 0-2, w = camera position          |
0x387  | light directions 3-5, w = view direction           |
0x38a  | light colors 0-5, ambient, lower ambient           |
0x392  | shadow light (4)                                   |
0x396  | model to screen matrix (4)                         |
0x39a  | * state of the clipper (Map program)               |
0x39b  | * distance fade values    0x39c  fog parameters    |
0x39d  | clip scale (1, 1, 1, 0)                            |
0x39e  | shadow texture matrix (4)                          |
0x3a7  | model to world matrix (4)                          |
0x3ac  | * register packet of the first texture             |
0x3b2  | * register packet of the second texture            |
0x3b8  | * strip tag               0x3b9  * second tag      |
0x3ba  | two second-layer tags     0x3bc  two more tags     |
0x3be  | * UV scroll                                        |
0x3bf  | (1, 0.4, 0.4, 2.5)        0x3c0  (0, 128, 256, 0)  |
0x3c1  | * specular color, exponent  0x3c2 * material vector|
0x3c3  | * second UV scale, or shadow texture offset, scale |
0x3c4  | * material flags          0x3c5  render flags      |
0x3c6  | part state                0x3c7  * second scroll   |
0x3c9  | break-up matrix and values (4)   0x3cd  its scales |
0x3ce  | uniform scale (s, s, s, 0)                         |
0x3d4  | point light positions (4) 0x3d8  their colors (3)  |
0x3db  | ALPHA_1 of the caller                              |
0x3dc  | TEST_1 and ZBUF_1 values (6)                       |
0x3e2  | five clip plane records                            |
0x3e7  | guard band factors                                 |
0x3fb  | * multiply color          0x3fc  batch word        |
0x3fd  | * drawing routine address and tag index            |
0x3ff  +----------------------------------------------------+
```

The four lanes of the **render flags** at 0x3c5 are the flag word, the fog
value, the alpha of the model, which also scales the specular color, and the
color scale. `pxyPacketUploadFlagsAndFade` builds the flag word.

| Bit | Set by the C code when | Read by the microcode as |
| --- | --- | --- |
| 0x2 | Fog is on | Fog tags, per-vertex fog in Map |
| 0x4 | Model mode bit 0x8 | |
| 0x8 | Model mode bit 0x4 | |
| 0x10 | The cache value is 1, the translucent pass | Alpha blending tags, no two-layer fallback |
| 0x40 | Point lights are on | Point light helper |
| 0x100 | Render level bit 0x1 | |
| 0x200 | Translucent with status 0x2000, or status 0x4000 | Clip plane fade, full loop of E.S. battle kinds 8 and 11 |
| 0x400 | Status 0x10000 or 0x200000 | Normalised skinning |
| 0x800 | `gPxyBlackFogFlag` | Black material |
| 0x1000 | Status 0x8000 | Break-up test |

The four lanes of the **part state** at 0x3c6 are the sign of the face test,
the style level that turns the face test on, the float 4.0 and the part style.

### The effect program

The effect program is a collection of small routines for flat, textured
shapes. The draw-list routines of the sv layer and the ribbon routine of
`sdv` fill its first 0x37a pairs. The rest serves a special packet of `sdv`
and the line effects of `sef`. `svDrawSendStaticRef`, which `svDrawScene` calls first, is the only
function that loads it. The ribbon code and the line code call their entry
points without loading anything, so they depend on that call.

| Entry (pairs) | Byte symbol | Caller | Work |
| --- | --- | --- | --- |
| 0x00a | `D_50` | `svUploadViewFrame` | Kicks the GS setup packet at address 0 |
| 0x010, 0x022 | `gSvDrawModeProgramA`, `gSvDrawModeProgramB` | `svDrawSubmitMode` | Load the constants into registers and kick the state packet at 0x20. A for draw modes below 5, 11 and 12, B for the rest |
| table | `svDrawModeTagTable` | `svDrawListFlush` | One routine per draw mode, see below |
| 0x36e | `gSdvVu1SegmentEntry` | `src/main/sdv.c` | Ribbons of the effect sequence driver |
| 0x37a | `gSdvVu1FlushEntry` | `src/main/sdv.c` | Kicks a GS packet placed at address 0 |
| 0x3f8 | `D_1FC0` | `sefBuildDrawPacket` | Setup of a line effect |
| 0x409 | `D_2048` | the line drawing loop of `src/main/sefRibbon.c` | Setup of one line node |
| 0x417 | `D_20B8` | `sefBuildSegmentPacket` | One batch of line keys |
| 0x491 | | none | Kicks a list of 10-quadword packets |

The **draw list** routines work on records. `svDrawListEmit` unpacks the
queued records to address 0x28 and writes a header in front of them: the
record count in x and the record size in y. The routine of the draw mode then
walks the records. A record already is a GS packet with a GIF tag, register
writes and room for four vertices. The routine reads the inputs of the sprite
from the record, computes the four corners, writes them into the same record
and kicks it. A single `UNPACK` carries at most 256 quadwords, so a longer
list is sent as 257 quadwords, one carried quadword at 0x128 and a second
`UNPACK` from 0x129.

| Draw mode | Entry | Record size | Shape |
| --- | --- | --- | --- |
| 1, 2 | 0x0da, 0x13b | 14, 28 | Billboard. The center is moved to view space, the record matrix is combined with the base matrix of the state block, and one divide is used for all four corners |
| 3, 4 | 0x03b, 0x086 | 14, 28 | Screen sprite. Corners are scaled and offset without a divide and without a clip test |
| 5, 7, 9 | 0x1a5, 0x1a7, 0x1a9, each a branch to 0x1e5 | 17 | Board in space. The record matrix is multiplied by the view matrix, each corner has its own divide, and the texture coordinates are multiplied by Q |
| 6, 8, 10 | 0x1ab, 0x1ad, 0x1af, each a branch to 0x254 | 34 | The same with two layers |
| 11, 12 | 0x2d1, 0x31b | 14, 28 | Billboard without the base matrix product |
| 13, 14 | 0x1b1, 0x1bb | 3 per vertex | A polygon cut on the EE. Each vertex is transformed and divided |
| 0, 15 | 0x000 | | Kicks every record unchanged. `svDrawListFlush` never flushes mode 0, so only mode 15 reaches it |

The even modes of each pair draw two layers. The record then holds two GS
packets, the routine writes the same corners into both and kicks both. The
billboard and board routines test all four corners with `CLIPW`. A sprite with
any corner outside the volume is not kicked. The sv side of this is described
in [sv.md](sv.md).

The **ribbon** entry draws the alter strips of `src/main/sdv.c` (see
[sdv.md](sdv.md)). The normal case unpacks seven quadwords of GS state to
address 0, sends `FLUSH` and `MSCAL` to 0x36e and then sends batches with
`MSCNT`. The first `MSCNT` kicks the state at address 0 and loads the view
matrix from the state block at 0x14 and the screen scale and offset from 0x0e
and 0x0f. Each later `MSCNT` draws one batch, whose header holds the vertex
count in x and the form in y. A batch whose y is not zero is a line strip with
two quadwords per vertex. Otherwise it is a triangle strip of vertex pairs,
one vertex on each edge of the ribbon, and the routine draws it three times.
It splits the ribbon into three bands along its length, with the inner edges
at one third and two thirds between the outer edges and the second texture
coordinate at 1/3 and 2/3, and kicks each band as its own strip from three
copies 180 quadwords apart. Narrow bands keep a wide, curved ribbon from
showing the texture distortion of long thin triangles. Both forms set the
`ADC` bit (0x8000) on vertices that fail the clip test.

The **special** entry 0x37a serves the other case of the same code in
`sdv.c`. The C code builds a small GS packet in the scratchpad (a GIF tag,
`FBA_1`, `TEST_1`, `ALPHA_1`, `FRAME_1`, a `PRIM` of 0x146, which is an
alpha-blended sprite, an `RGBAQ` and two `XYZ2`), unpacks it to address 0 and
sends `MSCAL` 0x37a. The entry kicks address 0 at once and stops. A following
`MSCNT` resumes at 0x37e and kicks address 0 again.

The **line effects** of `src/main/sefRibbon.c` use three entries. They
draw a trail of camera-facing textured quads, one per key of each node of a
line effect.

1. `sefBuildDrawPacket` unpacks six quadwords of GS state
   (`gSefDrawUploadBlock`: a GIF tag, `TEX0_1`, `CLAMP_1`, `TEST_1`,
   `ALPHA_1` and `FRAME_1`) to address 0 and ten quadwords to address 6, then
   sends `MSCAL` 0x3f8 and a 1-quadword GIF tag to 0x1e. The entry loads the
   block into registers, kicks the state at 0 and stops.
2. For each node of the trail, the line loop unpacks three or seven
   quadwords to 0x11 and sends `MSCAL` 0x409. The entry loads them and
   stops. Three quadwords are enough when every key has its own angle,
   because each key then carries its own matrix.
3. `sefBuildSegmentPacket` sends the keys in batches of up to 250 quadwords
   with an `UNPACK` that has the `FLG` bit, followed by `MSCAL` 0x417. The
   batch header holds the key count in x and the quadwords per key in y
   (2, or 6 with a matrix per key).

The blocks have these lanes. The names in quotes are those of the C structures,
several of which do not match what the program does with the values.

| VU1 address | C source | Use in the program |
| --- | --- | --- |
| 0x006 | `mode`, `hasLight` | x: 1 when every key carries a matrix. y is loaded but not used |
| 0x007 | `scaleS`, `scaleT` times 0.005 | Half width and half height of a quad |
| 0x008-0x00b | the camera matrix | World to clip transform |
| 0x00c | "vectorA" (camera vectorB) | Screen scale |
| 0x00d | "vectorB" (camera vectorA) | Screen offset |
| 0x00e | "lightPosition", zero without a record | Offset added to every key position |
| 0x00f | "lightColour", w the mean of x, y, z, one without a record | x, y, z scale the key position, w scales the quad size |
| 0x011 | "alpha", `texU`, `texV` | x scales the quad size, y and z are the texture offset |
| 0x012 | `node` | Offset added to every key position |
| 0x013 | "offsets" | The `RGBAQ` color of every quad |
| 0x014-0x017 | `transform` | Orientation of the quads when the keys have no matrix |
| 0x01e | tail GIF tag | Quad packet: `PRE`, `PRIM` 0x54 (textured, blended triangle strip), nine registers `ST`, `RGBAQ`, `XYZ2`, then `ST` and `XYZ2` three times |

For each key the batch routine at 0x417:

1. Reads a matrix of four quadwords when the keys carry one (pair 0x48a),
   then the position and the size of the key.
2. Adds the node offset, multiplies the size by the size factor of 0x11 and
   the axes of the matrix by the size and by lane w of 0x0f.
3. Builds the center as position times 0x0f plus 0x0e.
4. Builds four corners at plus and minus the half width and height of 0x07
   along the first two axes of the matrix.
5. Multiplies each corner by the camera matrix, tests it with `CLIPW` and
   divides by w. The texture coordinates of the corners are the offset of 0x11
   plus 0 or 1 in s and t, multiplied by Q.
6. When any corner failed the clip test, skips the key. Otherwise it scales
   and offsets the corners, converts them to 12.4 fixed point, kicks the GS
   state at address 0 again, writes the four corners and the color of 0x13 into
   the packet at 0x1e and kicks it.

```mermaid
sequenceDiagram
    participant C as sef line drawing
    participant V as VIF1
    participant U as effect program
    participant G as GS
    C->>V: UNPACK GS state to 0, REF draw block to 6
    C->>V: MSCAL 0x3f8, FLUSH, UNPACK quad tag to 0x1e
    V->>U: load camera, sizes, offsets
    U->>G: XGKICK GS state (0)
    loop every node
        C->>V: REF node block to 0x11, MSCAL 0x409
        V->>U: load size factor, texture offset, color, matrix
        loop every batch of up to 250 quadwords
            C->>V: UNPACK keys (FLG), MSCAL 0x417
            loop every key inside the view
                U->>G: XGKICK GS state (0)
                U->>G: XGKICK quad packet (0x1e)
            end
        end
    end
```

The routine at 0x491 reads a count from the header of the current buffer and
kicks that many 10-quadword packets one after the other. No C code calls it.

The flowchart shows how the three users of the program reach it.

```mermaid
flowchart TD
    L["svDrawScene → svDrawSendStaticRef:<br/>load the effect program"] --> A
    A["svUploadViewFrame<br/>MSCAL 0x00a"] --> B["svDrawSubmitMode<br/>MSCAL 0x010 or 0x022"]
    B --> C["svDrawListFlush<br/>MSCAL routine of svDrawMode"]
    C --> D["one XGKICK per record<br/>or per layer"]
    L --> R["sdv ribbons<br/>MSCAL 0x36e, MSCNT per batch"]
    R --> R1["ribbon in three bands,<br/>or a line strip"]
    L --> S["sdv special packet<br/>MSCAL 0x37a"]
    L --> P["sefBuildDrawPacket<br/>MSCAL 0x3f8, 0x409, 0x417"]
    P --> P1["one quad per key"]
```

The data memory of the effect program is small. The sv draw list and the line
effects share its first 0x28 quadwords, and each user uploads its blocks before
it calls its entries.

```
0x000  +-------------------------------------------------+
       | sv: GS setup packet, tag and 7 register writes  |
       |     (TEST_1, TEX1_1, CLAMP_1, ZBUF_1, FBA_1,    |
       |      FRAME_1, SCISSOR_1)                        |
       | sef: GS state (6), then 0x006 to 0x00f block    |
0x00a  | sv: unit matrix (4)                             |
0x00e  | sv: screen scale        0x00f  screen offset    |
0x010  | sv: texture corners of a unit quad (4)          |
0x011  | sef: node block, 0x011 to 0x017                 |
0x014  | sv: state block: view matrix (4), base matrix   |
       |     (4), corner table (4), tag, CLAMP_1,        |
       |     ZBUF_1, ALPHA_1                             |
0x01e  | sef: quad packet, tag and nine registers        |
0x028  +-------------------------------------------------+
       | record header, then the records                 |
       | (ribbons and line keys: buffers at 0x028        |
       | and 0x212)                                      |
0x3ff  +-------------------------------------------------+
```

### The water program

The water program draws the sheets of `src/main/TiWater.c` (see
[animation.md](animation.md)). For each water item `tiWaterDrawItem` calls
`tiWaterSendFrame`, which loads the program through `xglPacketRefTable` and
uploads the constants. Then, for each pass the item has, it sends the GS state
of the pass, an `MSCAL` to an entry, and `tiWaterSendGrid`, which sends one
batch per strip of at most 29 columns, each followed by `MSCNT`. A batch is
unpacked with the `FLG` bit and holds a GIF tag, the flat positions of the
strip with y = 0 and the vectors of the height field. The program has six
entry points, and the C code uses three of them.

| Entry (pairs) | Byte symbol | Used for |
| --- | --- | --- |
| 0x0d1 | `D_688` | The surface pass, item flag 0x4 |
| 0x0fe | `D_7F0` | The second pass, item flag 0x2, when `tiWaterDepthProgramSelect` is set |
| 0x13e | `D_9F0` | The second pass otherwise |
| 0x03a, 0x06d, 0x095 | | No caller. A lit textured strip, a strip with vertex colors, and a lit strip whose texture coordinates come from the normal |

Every entry loads its constants into registers and stops. Each `MSCNT` then
transforms one strip with the matrix at 0x3c2, the view matrix times the
transform of the sheet. The position is flat, so the waves never move a
vertex. They only move the texture coordinates. A vertex outside the clip
volume gets the `ADC` bit.

The **surface pass** samples the copy of the screen that the C code placed in
the frame page. The texture coordinate of a vertex is its own screen position,
measured from the center of the screen and divided by 512, plus 0.5 in s and
7/16 in t, plus 0.05 times the x and z of the height field vector. The result
is halved and moved by one half in s, because the C code clamps this pass to
the right half of the page (region clamp from 256 to 510). The color is the
constant 128 from the last row of `tiWaterFixedMatrix`. The vector of the
height field bends the lookup, and the screen behind the water appears
distorted by the waves.

The **second pass** adds light on top. For each vertex the program computes the
direction from the camera position at 0x3d2 to the vertex in world space, with
the transform at 0x3c6, and scales it to unit length. It takes the dot product
d with the height field vector. The brightness is the pair of the item at
0x3da: x plus y times (1 - |d|) to the fourth power. The water is brightest
where the view grazes the surface, which is how a real water surface reflects.
The texture coordinate is the same screen position with the same offsets,
minus 0.7 times the height field vector and without the halving. The C code
clamps this pass to the left part of the page (0 to 254), so it looks up a
different picture with a much stronger bend. The entry at 0x13e is a cheaper
form. It uses the single direction at 0x3d6, from the camera to the sheet,
for all vertices.

The source names the second pass after depth (`TI_WATER_ITEM_DRAW_DEPTH`,
`tiWaterDepthGridHeader`, `tiWaterDepthProgramSelect`). The program does
nothing with depth in it. Its GS state adds the texture to the frame with a
fixed factor, so it works as a reflection pass.

```mermaid
flowchart TD
    A["tiWaterSendFrame:<br/>load program, upload 0x3c0 to 0x3de"] --> B{"item flag 0x4?"}
    B -->|"yes"| C["MSCAL 0x0d1<br/>surface pass"]
    C --> D["per strip: UNPACK, MSCNT<br/>screen copy bent by 0.05 × wave"]
    B -->|"no"| E
    D --> E{"item flag 0x2?"}
    E -->|"yes"| F{"tiWaterDepthProgramSelect?"}
    F -->|"set"| G["MSCAL 0x0fe<br/>view direction per vertex"]
    F -->|"clear"| H["MSCAL 0x13e<br/>one view direction"]
    G --> I["per strip: UNPACK, MSCNT<br/>brightness x + y × (1 - |d|)^4,<br/>bend 0.7 × wave"]
    H --> I
```

The water program keeps its constants at the top of data memory.

| VU1 address | Sent by | Content |
| --- | --- | --- |
| 0x3c0 | `tiWaterSendParamRows` | Screen scale of the camera, with 1/512 in w |
| 0x3c1 | `tiWaterSendParamRows` | Screen offset of the camera, with 7/16 in w |
| 0x3c2 | `tiWaterSendTransformed` | View matrix times the transform of the sheet |
| 0x3c6 | `tiWaterSendMatrix` | Transform of the sheet |
| 0x3ca | `tiWaterSendOrientedMatrix` | A light matrix built from `tiWaterAxes`. Only the unused lit entries read it |
| 0x3ce | `tiWaterSendFixedMatrix` | `tiWaterFixedMatrix`. Its last row (128, 128, 128, 1) is the color of the surface pass |
| 0x3d2 | `tiWaterSendDirection` | Camera position |
| 0x3d6 | `tiWaterSendDirection` | Unit direction from the camera to the sheet |
| 0x3da | `tiWaterSendItemPair` | Base brightness and grazing brightness of the second pass |
| 0x3de | `tiWaterSendFramePair` | The pair (0.7, 0.05): the bend of the second pass and of the surface pass |

### The filter program

The filter program belongs to screen filter 9, the one named MONOTONE in the
game's filter name list, drawn by `filterMonotoneDraw` in
`src/main/filter.c` (see [screen-effects.md](screen-effects.md)). It turns
the picture into shades of one tint. The C code builds all GS packets in VU1
memory, and the program only kicks them in the right order and repeats one
sprite pattern a few thousand times with changing coordinates. It has two
entry points and uses neither `XTOP` nor the double buffer.

`filterMonotoneDraw` sends, in one VIF1 stream:

1. A `REF` of the filter packet, which loads the program.
2. To 0x40: the steps (256.0, 64.0), the counts (0x20, 0x38), and at 0x42 to
   0x49 32 `CLAMP_1` values 0x000201f3 + k × 0x80000.
3. To 0x60: a GIF packet that uploads a 16 × 16 CLUT, a gray ramp in which
   entry i is (i, i, i, i), in the GS order CSM1, followed by `TEXFLUSH` and a
   `TEX0_1` that loads it.
4. `MSCAL` 0 (`gFilterVuMicrocodeStart`) and `FLUSHA`. Entry 0 reads the two
   counts into `vi4` and `vi5`, kicks the CLUT packet at 0x60 and stops.
5. To 0xc0, 0xe0, 0xf0 and 0x100: the packets of the passes.
6. For each half of the frame (224 rows): four quadwords of a full-width
   sprite and four quadwords of a sprite template to 0x50, `MSCAL` 8
   (`D_40`) and `FLUSHA`, then the two C helpers `xglFilterQueueCopy`
   and `xglFilterDrawSprite`, which use the blend settings of the filter.

Entry 8 does the work of one half frame.

1. It copies the four quadwords at 0x50 (`UV`, `XYZF2`, `UV`, `XYZF2` of the
   half-frame sprite) into the pass-1 packet at 0xcd and into the pass-2
   packet at 0xe6, and kicks the pass-1 packet at 0xc0. That packet sets up
   scissor, depth, frame and texture, draws the half frame as a sprite, and
   ends by switching `FRAME_1` and `TEX0_1` to the 16-bit format PSMCT16.
2. Loop 1 draws 32 sprites from the template at 0x54 to 0x57 with the
   one-sprite tag at 0xd3. Each sprite is 8 pixels wide and 448 rows tall in
   the 16-bit view, and each one is moved 16 pixels to the right of the last
   in both screen and texture coordinates. Two output buffers at 0 and 32
   alternate, so the next sprite is written while the last one is still being
   sent.
3. It kicks the packets at 0xe0 (the half frame blended with a fixed
   `ALPHA_1`), 0xf0 (`TEXFLUSH`, then a sprite that reads the
   frame in the format PSMT8H, the top byte of each 32-bit pixel, through the
   gray CLUT) and 0x100 (the tint: `FRAME_1`,
   a `TEX0_1` in the 8-bit indexed format PSMT8 with the gray CLUT, and an
   `RGBAQ` with the filter color from `colorHsvToRgb`).
4. Loop 2 runs over 32 columns of 16 pixels. At every column it writes a
   `CLAMP_1` packet (tag 0x104, the next of the 32 values, taken four at a
   time from 0x42 and rotated with `MR32`) and kicks it. Then it runs 56 rows
   of 4 pixels: each row writes the tag at 0x106 and the six `UV` and `XYZF2`
   quadwords of three sprites from 0x107 to 0x112, moved by 4 pixels down and
   8 texels down per row, and kicks them. The column step moves 16 pixels right
   and 32 texels right.
5. It stops at pair 0x81. Pair 0x83 is an endless loop that no path reaches.

The `CLAMP_1` values use region repeat in u with a mask of 0x1f and a fixed
part of 8 + 32 × k for column k. Together with the PSMT8 view of a 32-bit page
and the three small sprites, the program reads one byte of every pixel as an
8-bit index, and the gray CLUT turns that byte into a gray level. The tint of
the `RGBAQ` then colors the gray picture. This matches the common way of
reading a single color channel of the frame buffer with the GS alone. Which
channel the program picks is not certain from the code.

```mermaid
flowchart TD
    A["filterMonotoneDraw"] --> B["REF filter packet: load program"]
    B --> C["UNPACK 0x40: steps, counts,<br/>32 CLAMP values"]
    C --> D["UNPACK 0x60: CLUT upload"]
    D --> E["MSCAL 0: kick CLUT packet"]
    E --> F["UNPACK 0xc0-0x112: pass packets"]
    F --> H{"half frame"}
    H -->|"top, then bottom"| G["UNPACK 0x50: sprite and template<br/>MSCAL 8"]
    G --> G1["kick pass 1 (0xc0)"]
    G1 --> G2["32 sprites, PSMCT16 view"]
    G2 --> G3["kick 0xe0, 0xf0, 0x100"]
    G3 --> G4["32 columns: CLAMP_1,<br/>56 rows × 3 sprites, PSMT8 + CLUT"]
    G4 --> G5["xglFilterQueueCopy,<br/>xglFilterDrawSprite"]
    G5 --> H
```

The data memory of the filter program:

```
0x000  +---------------------------------------------+
       | output buffer A (5 quadwords, or 13)        |
0x020  | output buffer B                             |
0x040  | steps (256, 64)       0x041  counts (32, 56)|
0x042  | 32 CLAMP_1 values (8 quadwords)             |
0x050  | half-frame sprite (4), sprite template (4)  |
0x060  | CLUT upload packet                          |
0x0c0  | pass 1 packet, one-sprite tag at 0x0d3      |
0x0e0  | pass 2 packet          0x0f0  copy packet   |
0x100  | tint packet, CLAMP packet at 0x104,         |
       | three-sprite tag at 0x106, sprites 0x107-   |
       | 0x112                                       |
0x113  +---------------------------------------------+
```

### Relation to the Episode II programs

Every program of this section except the filter has a counterpart in
*Xenosaga Episode II*, and the two sets come from the same source. Code
compared pair by pair, with branch targets ignored, gives this picture.

| Program | Episode II program | Share in common blocks | Differences |
| --- | --- | --- | --- |
| VU0 resident | VU0 resident program | identical | None |
| Water | water program | identical | None |
| Break-up | Break-up | 93 % | Fixed-point routine added, morph removed, one material bit dropped |
| Scene | mode 3 (field) | 88 % | Fixed-point routine, no morph, no bump kinds (two bare returns), padding at 0x1a2 |
| Plain | Plain | 86 % | Fixed-point routine, no morph, the bump kinds 9 and 12 removed with their skinning, geometry and color code. A few dead loads remain |
| Map | Map | 86 % | No morph, kind 4 removed, new screen sampling style 6, point lights without the normal weighting |
| Effect | effect program | 85 % | Draw-list and ribbon code unchanged (one extra load at 0x27b). The particle routines are replaced by the special packet entry and the three line effect entries |
| E.S. battle | mode 4 (battle) | 82 % | Fixed-point routine, no morph, frame skinning reduced to a return, fast loop for kinds 8 and 11 |
| Filter | none | | New |

## VU0 microprograms

VU0 is the smaller vector unit. The EE drives it mostly in macro mode, with
COP2 instructions inside C functions (see [math.md](math.md)). Besides that,
VU0 has 4 KiB of program memory (512 pairs) and 4 KiB of data memory (256
quadwords), and the game keeps one program resident there for the whole run.
The EE starts a routine of it with `VCALLMS` (a constant address) or
`VCALLMSR vi27` (an address in the VU0 register `vi27`) and waits for the
result with an interlocked move. This program is identical to the one of
*Xenosaga Episode II*.

### The resident microprogram

The program is the DMA chain `xglVu0ResidentMicroprogram` at 0x516b20 in
`.vudata`: a `CNT` tag with 112 quadwords that carry an `MPG` of 224 pairs to
address 0, then an `END` tag. `xglGeometryInit` in `src/main/xgl_2.c` sends
it with `xglDmaDirectSrcChain(0, ...)`, channel 0 being VIF0. The start-up
code in `src/main/control_entry.c` calls `xglGeometryInit` once, after the DMA
and interrupt setup and before the packet double buffer is created. The same
function seeds the VU0 random generator with `VRINIT` from the float 0.1 and
sets the seed of the C generator to 0x12345678.

Every routine follows one convention. Its entry pair sets the return register
(`vi15` for the trigonometry, `vi14` for the matrix routines) to 0, and the
routine ends with a jump to that register. Pair 0 carries the E bit, so the
final jump lands on it and the program stops. The two trigonometry routines can
also be called from inside other routines with `BAL vi15`, which gives them a
real return address. The **current matrix** lives in `vf28` to `vf31`, one row
each. Arguments arrive in `vf4` and up, and results leave in `vf1`, `vf5` or
`vf7`.

```mermaid
sequenceDiagram
    participant C as EE (C code)
    participant V as VU0
    C->>V: CTC2 vi27 = entry address / 8
    C->>V: QMTC2 or LQC2 arguments into vf4, vf5 ...
    C->>V: VCALLMSR vi27
    V->>V: entry: vi14 or vi15 = 0
    V->>V: routine works on vf28-vf31 and the arguments
    V->>V: jump to vi14 or vi15 = pair 0, E bit: stop
    C->>V: QMFC2.I or CFC2.I (waits for the end)
    V-->>C: result in vf1, vf5 or vf7
```

### The routines

The C code names the entries by byte address. `config/symbols/main.txt`
gives the matrix routines names of the form `gXglMicroMatrixStack...`, and
the C wrappers of the same names in `src/main/xgl_2.c` call them.

| Byte entry | Pair | Symbol | C wrapper | Work |
| --- | --- | --- | --- | --- |
| 0x020 | 0x04 | `D_20` | `Vu0Sin`, `xglSinOfAngle` | vf1.x = sin(vf4.x) |
| 0x0e8 | 0x1d | `D_E8` | `Vu0Cos`, `xglCosOfAngle` | vf1.x = cos(vf4.x) |
| 0x108 | 0x21 | `gXglMicroMatrixStackUnit` | `xglMatrixStackUnit` | Current matrix = unit matrix |
| 0x130 | 0x26 | `gXglMicroMatrixStackMul` | `xglMatrixStackMul` | Current = M × current, M in vf4 to vf7 |
| 0x1b8 | 0x37 | `gXglMicroMatrixStackReverse` | `xglMatrixStackReverse` | Current = its transpose |
| 0x218 | 0x43 | `gXglMicroMatrixStackInverse` | `xglMatrixStackInverse` | Current = its inverse, for a rotation, scale and translation |
| 0x2e8 | 0x5d | `gXglMicroMatrixStackScale` | `xglMatrixStackScale` | Row i of current times lane i of vf4 |
| 0x310 | 0x62 | `gXglMicroMatrixStackTrans` | `xglMatrixStackTrans` | Row 3 = x × row 0 + y × row 1 + z × row 2 + w × row 3 |
| 0x338 | 0x67 | `gXglMicroMatrixStackRotV` | `xglMatrixStackRotV` | Current = rotation about the axis vf5 by angle vf4.x × current |
| 0x3d0 | 0x7a | `gXglMicroMatrixStackRotX` | `xglMatrixStackRotX` | Rotate rows 1 and 2 by angle vf4.x |
| 0x418 | 0x83 | `gXglMicroMatrixStackRotY` | `xglMatrixStackRotY` | Rotate rows 0 and 2 |
| 0x460 | 0x8c | `gXglMicroMatrixStackRotZ` | `xglMatrixStackRotZ` | Rotate rows 0 and 1 |
| 0x4a8 | 0x95 | `D_4A8` | `xglMatrixStackFrustum` | Current = frustum matrix × current |
| 0x538 | 0xa7 | `gXglMicroMatrixStackPushUnit` | `xglMatrixStackPushUnit` | Push current, then current = unit |
| 0x580 | 0xb0 | `gXglMicroMatrixStackPush` | `xglMatrixStackPush` | Push current |
| 0x5c8 | 0xb9 | `gXglMicroMatrixStackPop` | `xglMatrixStackPop` | Pop vi1 matrices, load the new top |
| 0x620 | 0xc4 | `gXglMicroMatrixStackMulVector` | `xglMatrixStackMulVector` | vf5 = vf4 × current |
| 0x648 | 0xc9 | `gXglMicroMatrixStackRTPS` | `xglMatrixStackRTPS` | Transform, divide, scale and offset a point to the screen |
| 0x6a8 | 0xd5 | | none | Builds two matrices from registers, see below |

The matrix routines are used through the `xglMatrixStack` wrappers in 35 C
files of the main executable and the three overlays, and the sine and cosine
entries through the macros of `include/vu0_macro.h` and inline helpers in 11
files. Two more wrappers do not call the program: `xglMatrixStackLoad` and
`xglMatrixStackSave` move the current matrix between memory and `vf28` to
`vf31` directly with `LQC2` and `SQC2`.

All products put the new matrix on the left. With row vectors, a point p is
transformed as p × current, so `xglMatrixStackMul(M)` makes the next point
go through M first and then through the old current matrix, as in a classic
matrix stack of nested transforms. The rotation, scale and translation
routines follow the same rule. They write their result into `vf24` to `vf27`
and share one tail at pair 0x40 that copies those rows into the current
matrix.

```mermaid
flowchart TD
    U["unit 0x21"] --> CUR
    MUL["mul 0x27:<br/>vf24-27 = M × current"] --> TAIL["tail 0x40:<br/>current = vf24-vf27"]
    ROTV["RotV 0x67:<br/>sin, cos → rotation in vf4-7"] --> MUL
    FR["frustum 0x95:<br/>projection in vf4-7"] --> MUL
    RX["RotX, RotY, RotZ:<br/>sin, cos → two new rows"] --> TAIL
    SC["scale 0x5d"] --> TAIL
    TR["reverse 0x37"] --> TAIL
    TAIL --> CUR["current matrix vf28-vf31"]
    INV["inverse 0x43"] --> CUR
    TRANS["trans 0x62:<br/>new row 3"] --> CUR
```

### Sine and cosine

The sine routine works on lane x of `vf4`. It first reduces the angle to the
range from -π/2 to π/2 and then evaluates a polynomial.

1. n = x / π rounded to the nearest integer. The routine computes
   x × 0.31831 + 0.5 and x × 0.31831 - 0.5 and truncates the first when x is
   positive and the second when x is negative.
2. r = x - n × π. The parity of n is kept in an integer register.
3. sin r ≈ r - 0.166667 r³ + 0.00833303 r⁵ - 0.000198074 r⁷ +
   0.00000260188 r⁹. The coefficients are close to 1/3!, 1/5!, 1/7! and
   1/9!, slightly adjusted for a smaller error over the reduced range.
4. When n is odd, the result is negated, because sin(r + nπ) = -sin r for odd
   n.

The cosine entry adds 1.5708 (π/2) to the angle and continues as sine. The
result is in lane x of `vf1`.

```mermaid
flowchart TD
    A["angle x in vf4.x"] --> C{"entry"}
    C -->|"cos 0x1d"| B["x = x + π/2"]
    C -->|"sin 0x04"| D
    B --> D["n = round(x / π)"]
    D --> E["r = x - n π"]
    E --> F["p = r - r³/6 + r⁵/120<br/>- r⁷/5040 + r⁹/362880<br/>(tuned coefficients)"]
    F --> G{"n odd?"}
    G -->|"yes"| H["vf1.x = -p"]
    G -->|"no"| I["vf1.x = p"]
```

### The matrix stack

The stack lives in VU0 data memory, quadwords 0 to 127, which is room for 32
matrices. `vi13` is the stack pointer. A push stores `vf28` to `vf31` at
`vi13`, adds 4 and masks the result with 124, so the stack wraps around after
32 entries instead of overflowing. A pop subtracts 4 × `vi1` (`xglMatrixStackPop`
passes the depth in `vi1`), masks with 124 and loads the four rows at the new
position. The stack thus behaves like a ring: pushing more than 32 matrices
silently overwrites the oldest ones, and a pop with the wrong depth returns an
old matrix instead of failing.

```
VU0 data memory (quadwords)
0x000  +---------------------------------------+
       | matrix stack: 32 slots of 4 quadwords |
       | vi13 = slot × 4, masked with 124      |
0x080  +---------------------------------------+
       | frustum input 1: left, bottom, near   |
0x081  | frustum input 2: right, top, far      |
0x082  +---------------------------------------+
       | unused by the resident program        |
0x0ff  +---------------------------------------+
```

```mermaid
stateDiagram-v2
    [*] --> Current: unit or load
    Current --> Stored: push (vi13 += 4, mask 124)
    Stored --> Current: pop n (vi13 -= 4n, mask 124, load)
    Current --> Current: mul, rot, scale, trans, inverse
    Current --> [*]: save to memory (SQC2)
```

### Inverse, frustum and screen projection

The **inverse** routine assumes an affine matrix: three rows of rotation and
scale and a translation row. It forms the cofactors of the upper 3 × 3 part
with cross products of its rows, takes the determinant as a dot product,
divides once with `DIV` and scales the cofactors by the reciprocal. The new
translation row is minus the old translation times the new 3 × 3 part. The w
lanes become 0, 0, 0 and 1. A matrix with a perspective column is not
inverted correctly by this routine.

The **frustum** routine reads its inputs from data memory, where
`xglMatrixStackFrustum` writes them through the VU0 memory window of the EE at
0x11004800 (quadword 128): left, bottom and near in quadword 128, right, top
and far in quadword 129. It builds the standard perspective matrix: 2n/(r-l)
and 2n/(t-b) on the diagonal, (r+l)/(r-l) and (t+b)/(t-b) in the third row,
-(f+n)/(f-n) and -1 in the third column, -2fn/(f-n) in the last row. Three
divides compute 1/(r-l), 1/(t-b) and 1/(f-n). It then multiplies this matrix
into the current matrix through the shared multiply code.

The **RTPS** routine (rotate, translate, perspective, scale) takes a point in
`vf4`, a screen scale in `vf5` and a screen offset in `vf6`. It transforms the
point by the current matrix, divides x, y and z by w, multiplies them by the
scale, adds the offset and writes `vf7`: x and y converted to 12.4 fixed
point, z converted to an integer and w set to 1/w. `xglMatrixStackRTPS`
stores `vf7` as a screen vector, ready for a GS `XYZ2` write.

```mermaid
flowchart LR
    P["point vf4"] --> M["× current matrix"]
    M --> Q["q = 1 / w"]
    Q --> D["xyz × q"]
    D --> S["× scale vf5<br/>+ offset vf6"]
    S --> F["x, y: FTOI4<br/>z: FTOI0<br/>w = q"]
    F --> O["vf7, stored by<br/>xglMatrixStackRTPS"]
```

### The unused routine

The routine at pair 0xd5 (byte 0x6a8) has no caller in the C code. It builds
the current matrix from the rows `vf5`, `vf7` and `vf9` with w = 0 and `vf4`
with w = 1 as the translation row, and it fills `vf20` to `vf22` with the
transpose of the three vectors `vf6`, `vf8` and `vf10` and `vf23` with
(0, 0, 0, 1). It then stops. Its purpose cannot be read from the program alone.
