# sef effects: simulation and drawing

The visual effects of the game run as small particle systems. An effect that has been started owns **slots**, each slot starts **lines** at given frames, and each line is an emitter that creates **points**. A point is one sprite or one small model on screen. This page follows that work through one frame: how the running effects are stepped, how keyed tracks give every value its course in time, where a point is born and how it moves, turns, changes colour and dies, and how the result reaches the drawing code. It also covers a second, lighter kind of effect that draws textured ribbons from trails of nodes, the noise and random helpers the effects use, and the draw passes that the effect system installs in the frame.

The effect numbers, the effect files, the scripts inside them, the effect records and the way an effect is requested and released are the subject of [sef, the visual effect system](sef.md). The sequences that run beside an effect (the camera schedule, the actor sweep, wind, the slot effects, ribbon trails and lens flares) belong to [sdv](sdv.md). The sprite and model draw functions that turn points into packets are part of the sv layer described in [sv](sv.md).

The code of this page comes from one source file of the original program. Two debug messages in `src/main/seft.c` name it `"seft.euc.c"` (see [Leftover start-up messages](#leftover-start-up-messages)).

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/main/seft.c` | The object pools and their allocators, the step block, keyed tracks and cursors, ease and Hermite curves, line set-up from the slot scripts, line stepping and emission, point spawning and point stepping (motion, gravity, floor, orientation, spin), the per-frame loop over the effect records, the actor entry table and its probe points, the draw tallies, the draw entry points and their callbacks, the atan table |
| `src/main/sefGeometry.c` | Memory fill helpers, the random generator and the noise table, effect and camera matrices, position kinds and source matrices, battle points and kind tables, emission shapes, line emission points, part placement, light points that effects lend to actors, group centres, the effect flag word |
| `src/main/sefRibbon.c` | The lighter effect groups: track stepping for their particles, the per-frame group step, the visible hit list, and the ribbon drawing that builds VIF packets for the vector unit |
| `include/main/seft.h` | `SefTrackKey`, the 8-byte key of a scalar track |
| `include/main/sefGeometry.h` | `SefEffectRecord` (the fields this code reads), `SefLinkedContext` (the request key block), `SefLocalData` (a partial line record), `SefHermiteKey`, the scratchpad macro `SEF_SCRATCHPAD` and several small views |
| `include/main/sefEffectRuntime.h` | `SefEntry` and `SefEntryTable` (the actor entry table), `SefSpawnRequest` |

All three source files work on the same objects. `src/main/seft.c` holds the storage of the pools and most of the global state, and `src/main/sefGeometry.c` declares the same globals as externals. `src/main/sefRibbon.c` works on a separate set of tables (`gSefEffectTable` and `gSefEffectPool`) that the record code of [sef](sef.md) fills.

## How one frame of effects runs

The effect work of a frame starts in `sefFrameUpdate` in `src/main/sefEffectRuntime.c`. When flag 0x400 of `gGameLoopRuntimeStorage` is set it only clears the draw callbacks. Otherwise it runs `sefRunEffectStep` unless value 1 of the effect flag word `sefEffectFlags` is set, and then installs the draw callbacks with `sefInstallDrawCallbacks`. The flag word works as a pause switch: while value 1 is set the effects are drawn but not stepped.

`sefRunEffectStep` in `src/main/seft.c` does five things in order:

1. It clears the 45 draw tallies (`sefEffectTallies`).
2. It calls `sefAdvanceStepCounter` (in `src/main/sc_get.c`), which adds 1 to the step counter `gSefExecSteps` and runs `sefRunEffectRecords(0)`. That function steps every live effect record, its slots, its lines and their points.
3. It runs `sdvExecAlters`, the alter objects of [sdv](sdv.md).
4. It runs `sefUpdateAllEffectGroups`, which steps the lighter effect groups (see [The lighter effect groups](#the-lighter-effect-groups)).
5. It sums the tallies with `sefSumEffectTallies` and clears `gSefLatchedRecordKeyWord` and `gSdvHitReceived`.

Later in the frame the render code draws what the step produced. `xglRenderMove` calls `sefDrawEffectRecords3D` directly, and the final packet pass of `xglRenderFinalPacket` calls the four callbacks that `sefInstallDrawCallbacks` put into `gRenderStateBlock` (see [The draw passes](#the-draw-passes)).

The diagram shows the order of the calls in one frame.

```mermaid
flowchart TD
    FU["sefFrameUpdate<br/>(sefEffectRuntime.c)"] -->|"flag 0x400 of the game loop"| RDS["sefResetDrawState"]
    FU -->|"sefEffectFlags value 1 clear"| STEP["sefRunEffectStep"]
    FU --> INST["sefInstallDrawCallbacks"]
    STEP --> CLR["clear 45 tallies"]
    STEP --> ASC["sefAdvanceStepCounter<br/>gSefExecSteps + 1"]
    ASC --> RER["sefRunEffectRecords(0)"]
    RER --> SLOT["sefRunEffectSlotScript<br/>32 slots per record"]
    SLOT --> LINE["sefUpdateLineRecord<br/>each line of the slot"]
    LINE --> EMIT["sefEmitLocalEffectSteps<br/>new points"]
    LINE --> TICK["sefStepLinePoints<br/>sefAdvanceParticle per point"]
    STEP --> ALT["sdvExecAlters"]
    STEP --> GRP["sefUpdateAllEffectGroups<br/>lighter effect groups"]
    STEP --> SUM["sefSumEffectTallies"]
    INST --> CB["four draw callbacks<br/>in gRenderStateBlock"]
```

## The object pools

### Sizes

The running effects live in four fixed pools. `src/main/seft.c` defines the storage, and `sefResetEffectSystem` in `src/main/sefSystemReset.c` writes the counts again at every reset.

| Pool | Pointer | Count | Size of one | Total | Contents |
| --- | --- | --- | --- | --- | --- |
| Effect records | `sefEffectRecords` (`gSefEffectRecordPool`) | 40 (`sefEffectRecordCount`) | 0x150 | 0x3480 | One running effect with its 32 slot handles |
| Effect slots | `sefEffectSlots` | 250 (`sefEffectSlotCount`) | 0x6C | 0x6978 | One timed script of an effect with up to 32 line handles |
| Lines | `sefLineDataRecords` (`sefLineDataBlock`) | 170 (`sefLineDataCount`) | 0x8B0 | 0x5C4E0 | One emitter with its tracks, image packets and up to 256 point handles |
| Points | `sefPtAllocatorState` (`gSefPtAllocatorPool`) | 1100 (`sefPtAllocCount`) | 0x270 | 0x10 + 0xA7940 | One sprite or model with its tracks and motion state |

`sefInitRecordPools` in `src/main/sefSystemReset.c` can also carve the point, line and record pools out of one memory block of 0x107340 bytes, and the reset code of the game decides which storage is used (see [sef](sef.md)).

The point pool starts with a 16-byte control block. Its first two words are the head and the tail of a ring of free point numbers kept in `sefPtFreeSlots` (1104 shorts). The point data follows the control block, 0x270 bytes for each point. `sevGetPtAllocator2` answers 0 for a point number below 0 or of 1100 or more.

The four pools form a tree. A record names its slots, a slot names its lines and a line names its points, always by index into the next pool.

```
sefEffectRecords[40]            0x150 bytes each
 +0xFC  short slotHandles[32] ----+
                                  |
sefEffectSlots[250]   <-----------+  0x6C bytes each
 +0x00  short lineHandles[32] ----+
 +0x40  u8    lineTags[32]        |
 +0x60  int   id / events         |
 +0x64  u32   flags               |
 +0x68  short effectKind          |
 +0x6A  s8    lineCount           |
 +0x6B  s8    time scale percent  |
                                  |
sefLineDataRecords[170] <---------+  0x8B0 bytes each
 +0x69C short pointHandles[256] --+
 +0x89C short cursor              |
 +0x89E u16   pointCount          |
                                  |
sefPtAllocatorState  <------------+  0x10 control + 1100 x 0x270
 +0x00  int freeHead, freeTail    (ring over sefPtFreeSlots[1104])
 +0x10  point 0 data ...
```

### The point allocator

The free point numbers form a ring. `sevInitPtAllocator` clears the whole point pool (0xA7950 bytes) and 736 bytes of the request key block, then writes the numbers 0 to 1099 into `sefPtFreeSlots`. `sevAllocPtAllocator` takes the number at the head of the ring and moves the head forward. It answers -1 when the next head would meet the tail, so one entry of the ring always stays unused. `sevFreePtAllocator` writes a number back at the tail. It ignores negative numbers, numbers of 1100 or more and a ring whose head and tail already meet.

`sefGetParentLine` does the same with an extra index that must not be negative.

### Point handles of a line

A line keeps up to 256 point handles (`SEF_LINE_PARTICLE_COUNT`) in the array at +0x69C. A handle of -1 marks an empty place. `sefAllocLocalData` gives a line one more point:

- The search starts at the cursor at +0x89C.
- When the short at +0x67E is 0, only the place under the cursor is tried. A taken place means no new point.
- Otherwise the places are scanned forward, wrapping at 256, until a free one is found or the scan comes back to the place before the cursor.
- A point number is taken from the ring. When the ring is empty the line gets no point.
- The handle is stored, the cursor moves one place past it and the count at +0x89E grows by one.

The function returns the place number, or -1. `sefFreeLocalData` returns the point number to the ring, writes -1 into the place and lowers the count. `sefDestroyLocalData` frees every live place of a line.

The short at +0x67E has a second use. `sefInitLine` fills it from the line table as the speed variation of the points (see [Starting a line](#starting-a-line)). A line with no speed variation therefore fills its places strictly in order and stops making points when it wraps around to a place that is still alive.

### Lines and slots

`sefAllocLineData` takes the first line record whose word at +0x694 is 0 and writes 32 there (the in-use flag of the line flags). `sefFreeLineData` destroys the points of a line and clears that word.

A slot holds its lines through `sefAllocEffectData`. The function looks at the place given by the line count of the slot (+0x6A). It refuses when the count is 32 or the place is taken, takes a line record, stores the line number and the tag of the line in the slot and raises the count. `sefFreeEffectData` frees the line at one place of a slot. The lines of a slot are therefore always appended, and a freed place is not used again before the slot itself is released.

`sefInitEffectData` prepares a slot: it fills the first 64 bytes (the line handles) with -1, stores the slot id and the effect kind, clears the top bit of the flags and sets the line count to 0. `sefFindFreeEffectSlot` scans the slot table in a circle from the cursor `gSefEffectSlotCursor`, takes the first slot whose id is 0 and moves the cursor past it. `sefReleaseEffectSlot` frees all 32 lines of a slot, clears its id, kind and flags, and moves the cursor back to the freed slot so that it is found first next time. `sefDestroyEffectData` does the same work for a slot that is not in the cursor scheme.

The effect records are taken with `sefClaimAllocRecord` in the same circular way, with the cursor `gSefAllocRecordCursor`. Their life is described in [sef](sef.md).

```mermaid
flowchart LR
    REC["effect record<br/>sefClaimAllocRecord"] -->|"sefSpawnRecordItems<br/>one slot per item"| SL["effect slot<br/>sefFindFreeEffectSlot"]
    SL -->|"script event due<br/>sefAllocEffectData"| LN["line<br/>sefAllocLineData"]
    LN -->|"emission<br/>sefAllocLocalData"| PT["point<br/>sevAllocPtAllocator"]
    PT -->|"life below 0"| FPT["sefFreeLocalData<br/>sevFreePtAllocator"]
    LN -->|"life over"| FLN["sefFreeEffectData<br/>sefFreeLineData"]
    SL -->|"no live line"| FSL["sefReleaseEffectSlot"]
    REC -->|"no live slot"| FREC["restart or<br/>sefReleaseEffectRecord"]
```

## Time and the step block

### Frames counted in thousandths

Effect time is counted in frames. The step of one update is kept as an integer number of thousandths of a frame, and most clocks are integers in the same unit, so that the sums do not drift. `sefResetEffectSystem` sets the step to 1000, one whole frame. `sefRunEffectFrames` in `src/main/sefEffectRuntime.c` changes it for a while when it runs an effect ahead of time.

The step values live in the 16-byte block `sefKeyframeStepBlock`. Several views of the code read it with different field names. Its four words are:

| Offset | Type | Meaning |
| --- | --- | --- |
| +0x00 | int | Step in thousandths of a frame, 1000 by default |
| +0x04 | float | Step in frames, times the time scale of the studio camera, rounded to a thousandth |
| +0x08 | float | The previous value times the speed of the current record, rounded to a thousandth. [sdv](sdv.md) reads this word as `gSdvFrameDelta` |
| +0x0C | float | The step of the current point: the previous value times the speed of the point. The track cursors read this word as `sefTrackFrameStep` |

Rounding uses two small helpers of `src/main/seft.c`. `sefFramesToThousandths` turns a frame count into thousandths of a frame as `(int)((x + 0.0001) * 1000)`, and `sefRoundFrames` turns the result back into frames.

The time scale comes from the float at +0x5F4 of the studio camera (`defaultScale` in `include/main/xgl_2.h`, 1.0 after `xglCameraInit`). Effects can change that value themselves, which slows the whole effect system down (see [Time scale from slots](#time-scale-from-slots)).

### Clocks and their rebase

Each record keeps its clock at +0x0C in thousandths of a frame. Each line keeps the frame it has reached at +0x68C and the frame of its last emission at +0x690, also in thousandths. A point keeps its birth frame at +0x140 as a whole frame.

A clock in thousandths overflows the range of the short keys after a long time. `sefRebaseRecordTimes` runs for a record whose clock is above 0xFA0000 (16,384,000, which is 16,384 frames). It takes 5,000,000 thousandths off the record clock and off the two line clocks of every line of every slot of the record, and 5000 frames off the birth frame and the 32 per-slot frames of every point of those lines, never going below 0. The loop that walks the lines reuses the slot counter, so only the lines of the first live slot are rebased in practice.

## Tracks and keys

### Key formats

Almost every value of a line or a point follows a **track**: an array of keys in the effect script, with one value per key and a key time in frames. A key time of 0x1000 (4096, `SEF_TRACK_END_KEY`) ends a track. The code knows three key formats.

**Scalar keys** (`SefTrackKey` in `include/main/seft.h` and `SefKeyframeEntry` in `src/main/seft.c`) are 8 bytes long.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | short | `key` | Key time in frames, 0x1000 at the end |
| +0x02 | short | `nextKeyIndex` | Index of the key to jump to when this key is reached, -1 to go on to the next key |
| +0x04 | float | `sampleValue` | Value of the key |

A second view of the same 8 bytes (`SefKeyframe`) reads the value as an unsigned short at +0x04. It is used for a count track of the lines (see [Emission](#emission)).

**Vector keys** (`SefHermiteKey` in `include/main/sefGeometry.h`, `SefTrackKey16` and `SefHermiteKeyPoint` in `src/main/seft.c`) are 16 bytes long.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | float[3] | x, y, z | Value of the key |
| +0x0C | short | `key` | Key time in frames, 0x1000 at the end |
| +0x0E | s8 | `nextKeyIndex` | Index of the key to jump to, negative to go on |
| +0x0F | u8 | `curveFlags` | Low nibble: curve kind of the segment that starts here (0 straight, 1 Hermite). High nibble: ease mode |

**Lighter effect keys** are used by the particles of [the lighter effect groups](#the-lighter-effect-groups) and are described there.

A track is preceded by a header in the script. The code reads several header words at negative offsets from the first key. The short two halfwords before the first key (`keys[-2]` as a short array) is the **tag** of the track. For the position track of a line the tag is the position kind of the emitter, and for the angle track it selects how the points are oriented. A line whose track has a second key with time 0x1000 holds a single constant value. `sefInitLine` records such constant tracks as bits of the word at +0x0E8 (see [The line record](#the-line-record)).

### Cursors

A **cursor** walks a track in time. The common cursor `SefTrackCursor` is 12 bytes: the key index (+0x00), a sampled short (+0x02), the time in frames as a float (+0x04) and a sampled float (+0x08). Vector and colour cursors add the sampled value at +0x10.

Four functions advance a cursor by one step. They differ only in the key format and in the step they add.

| Function | Keys | Step added |
| --- | --- | --- |
| `sefAdvanceKeyframeCursor` | 8 bytes, time read unsigned | the float at +0x0C of the step block |
| `sefAdvanceTrackCursor` | 8 bytes | `sefTrackFrameStep` (the same word) |
| `sefAdvanceVectorKeyframeCursor` | 16 bytes | `sefTrackFrameStep` |
| `sefAdvanceVectorTrackCursor` | 16 bytes | `sefTrackFrameStep` |

The rule is the same for all of them:

1. Add the step to the cursor time.
2. If the time (as a whole frame) is still below 0x1000, the current key is not the end key and the time has reached the key after the current one, move to that next key.
3. If the next key has a link of 0 or more, jump to the linked key instead and set the time to the key time of the linked key.
4. Otherwise just count the key index up by one.
5. Return the key the cursor is now on.

A link back to an earlier key makes a track loop. `sefAdvanceKeyframeCursor` adds the step once more after a jump, the other three set the time to the plain key time.

```mermaid
flowchart TD
    A["time += step"] --> B{"whole time < 0x1000<br/>and current key not the end<br/>and time >= time of next key?"}
    B -->|no| R["return current key"]
    B -->|yes| C{"link of next key >= 0?"}
    C -->|yes| D["key index = link<br/>time = key time of the linked key"]
    C -->|no| E["key index + 1"]
    D --> R
    E --> R
```

### Samplers

The samplers turn the cursor into a value. Each first checks that the key after the current one is not the end key, advances the cursor and then interpolates over the segment it is on.

| Function | Result | How |
| --- | --- | --- |
| `sefSampleTrack` | float at +0x08 of the cursor | Straight line between the two keys. At the end key the value of the last key is held. A segment whose two keys share a time leaves the value as it was |
| `sefSampleTrackTruncated` | short at +0x02 of the cursor | The same straight line, stored as a short. Nothing is done at the end |
| `sefSampleKeyframeTrack` | float at +0x08 | No interpolation: the value of the key the cursor is on |
| `sefSampleKeyframeValue` | short at +0x02 | No interpolation, the value read as a short |
| `sefSampleVectorCurveTrack` | vector at +0x10 | Eased segment, straight or Hermite. Returns 0 at the end, 1 otherwise |
| `sefSampleColorTrack` | four integers at +0x10 | Straight line on x, y and z, multiplied by a colour scale vector, clamped to 255 and converted to integers |

The colour sampler works on the vector unit. It loads the two keys, takes their difference, multiplies by the fraction and adds the first key back, multiplies the result by the scale vector, takes the minimum with 255 on x, y and z and converts all four lanes to integers. The w lane of the second key is cleared before the subtraction, so the fourth lane comes from the first key times the scale.

### Ease curves

`sefEaseCurve(mode, time, duration)` maps the time spent in a segment to a fraction between 0 and 1. The ease mode is the high nibble of the curve flags of the first key of the segment.

| Mode | Curve |
| --- | --- |
| 1 | In-out quartic. Up to half the duration the fraction is 0.5 × (2t/d)⁴, after that 1 − 0.5 × (2 − 2t/d)⁴ |
| 2 | Ease in: (t/d)² |
| 3 | Ease out: 1 − (1 − t/d)² |
| any other | Linear: t/d |

The result is clamped to 0 and 1.

The curve kind (low nibble) then selects the interpolation. Kind 0 and unknown kinds use `MMathLerpKeyPoint`, a straight line between the two key points. Kind 1 (`SEF_CURVE_KIND_HERMITE`) builds a Hermite segment. `MMathHermiteKeyNeighbors` picks the four keys it needs:

- the previous key, which is the current key itself when the current key time is 0,
- the current key,
- the next key, which is the current key again when the next key is the end key,
- the key after the next one, which follows the link of the next key when it has one, and falls back to the next key when the track ends there.

`MMathCalcHermitePrm` turns the four keys into two tangents and `MMathCalcHermite` evaluates the segment at the eased fraction. These functions belong to the maths library (see [Math](math.md)).

```mermaid
flowchart LR
    K["current key"] --> E["sefEaseCurve<br/>high nibble = ease mode"]
    E --> S{"low nibble"}
    S -->|"0 or other"| L["MMathLerpKeyPoint"]
    S -->|"1"| H["MMathHermiteKeyNeighbors<br/>MMathCalcHermitePrm<br/>MMathCalcHermite"]
    L --> V["sampled vector"]
    H --> V
```

### Image animation tracks

The images of a line can change over the life of each point, like the frames of a flip-book. The line keeps the animation as a list of 14-byte records in the script (`SefAnalyzeRecord`), whose address sits at +0x17C of the line. The list ends with a record whose time is 4096.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | short | `time` | Frame at which this image starts, 4096 at the end of the list |
| +0x02 | s8 | link | Where the animation goes after this image (see below) |
| +0x03 | u8 | `flags` | Image flags, copied into the image packet |
| +0x04 | short | `imageId` | Image number in the image list of the effect. Bit 0x100 selects the common image list 0. In the effect files the word can also carry bit 0x2000, which marks an id that names a model (a `pxy` and `txy` pair) instead of an image, and bit 0x200. The lookup ignores both and compares the low byte (see [Effect files](../formats/effects.md)) |
| +0x06 | short | `paletteId` | Number of the palette (CLUT) of the image |
| +0x08 | short | `secondaryImageId` | Optional second image drawn with the first |
| +0x0A | short | `secondaryPaletteId` | Palette of the second image |
| +0x0C | short | group | Group number. Records that follow each other with the same group form one group, -1 means no group |

`sefAnalyzeAnim` turns the list into **image packets** when a line starts. Each packet is 0x20 bytes (`SefImagePacket`). The line holds 30 packets at +0x1A0 and 8 second-image packets at +0x560.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | float | `scaledWidth` | Image width times 0.005, the size of the sprite in world units |
| +0x04 | float | `scaledHeight` | Image height times 0.005 |
| +0x08 | pointer | `image` | Pixel data of the image |
| +0x0C | pointer | `palette` | Palette data |
| +0x10 | u64 | `tex0` | GS TEX0 register: texture base, buffer width, pixel format PSMT8 (0x13) for 8-bit images and PSMT4 (0x14) otherwise, width and height exponents, colour component RGBA, palette base, palette load on |
| +0x18 | float | `time` | Start frame of the image |
| +0x1C | u16 | `flags` | Record flags, plus 0x4000 when a second image exists |
| +0x1E | u16 | `resourceKind` | Kind of the image resource, 4 for an empty packet |

The image lists come from `svGetImageListItem` (see [sv](sv.md)), with the entry id of the current effect record as the list number. A record with flag 0x10 and an image or palette number of 0 ends the analysis with an empty packet of resource kind 4. A record whose image or palette cannot be found gives a zeroed packet. Only the first 30 records become packets, and only the first 8 can carry a second image. The function returns the number of records it walked.

`sefAdvanceImageAnimation` moves a point through these packets. Each point keeps a cursor at +0x150 (the record index and pointers to the current packet in both arrays) and its animation time at +0x1B8.

- With a negative advance the animation restarts. The function counts the records of the first group, picks one of them with `MMathRandomNext() % count`, points the cursor at that packet and sets the time to 0. A new point therefore starts on a random image of the first group.
- When value 8 of `gSefCurveFlagWord` is set, the cursor skips forward over records that carry a link to the first record without one, and moves to the record after it.
- Otherwise nothing happens until the time reaches the start frame of the current packet. Then a link of 0 or more jumps to a random record of the group that starts at the link, and the time is set to the start frame of that packet minus the start frame of packet 0. A link of -1 moves to a random record of the next group. A link of -2 stays on the current image.
- In all cases except the jumps the time grows by the step passed in.

The function returns 0x1000 after a jump through a link, 1 after a move to the next group or a skip, and 0 otherwise. `sefSpawnLocalPart` restarts the animation for every new point, and `sefAdvanceParticle` steps it for lines with two images or more (line flag 8, word 0x2D8 of the parameter block, see [The parameter block](#the-parameter-block)). Random groups let one effect show a different flame or spark image on each point without extra script code.

```mermaid
flowchart TD
    S["new point"] -->|"advance -1"| R["random record of the first group<br/>time = 0"]
    R --> W{"time >= start frame<br/>of current packet?"}
    W -->|no| T["time += step"]
    T --> W
    W -->|"link >= 0"| J["random record of the group at link<br/>time = packet start - packet 0 start"]
    W -->|"link -1"| N["random record of the next group"]
    W -->|"link -2"| H["hold the image"]
    J --> W
    N --> W
```

## The line record

A **line** is one emitter. It is started by an event of a slot script, reads its tracks from the line script of the effect file, and keeps its own clock. Its record is 0x8B0 bytes (`SefLineData` in `src/main/seft.c`). Other functions of the same file read it through smaller views (`SefSlotLineRecord`, `SefLineDataView`, `SwLd`) with other field names. The table uses the names of `SefLineData` and adds what the other views show.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x000 | float[4] | `matrix[0]` | Base orientation of the points as a quaternion (see the angle origin below) |
| +0x010 | Vector4 | | Emission point of the current sub-step, from the position track |
| +0x030 | Vector4 | | Second emission point, from the second position track |
| +0x050 | Vector4 | `direction` | Constant direction of the points, normalized |
| +0x070 | Vector4 | `noise` | Random offset of the line, the noise vector times the spread of the position track |
| +0x080 | Vector4 | `position` | Position of the anchor of the line |
| +0x090 | Vector4 | | Motion of the anchor in this frame |
| +0x0A0 | cursor | | Cursor of the first position track |
| +0x0A8 | float | `scaleTime` | Random spread of the speed of the points, from the header of the speed track |
| +0x0B0 | Vector4 | `positionValue` | First position: an offset from the point of its position kind |
| +0x0C0 | cursor | | Cursor of the second position track |
| +0x0C8 | short | `directionMode` | Tag of the direction track: the direction kind of the points |
| +0x0D0 | Vector4 | `secondPosition` | Second position, the aim point of the points |
| +0x0E8 | int | `constantKeys` | Bits of the tracks that hold one constant value (table below) |
| +0x100 | cursor | | Cursor of the first emission volume track |
| +0x110 | Vector4 | `firstVolume` | Size of the emission shape around the first position |
| +0x120 | cursor | | Cursor of the second emission volume track |
| +0x130 | Vector4 | `secondVolume` | Size of the emission shape around the second position |
| +0x142 | short | | Number of points made at each emission, from track 5 |
| +0x150 | float | | Emission interval in frames, from track 6 |
| +0x160 | pointer[7] | `keys` | The seven line tracks: first position, first emission volume, second position, second emission volume, direction, count, interval |
| +0x17C | pointer | `images` | Image animation records (see [Image animation tracks](#image-animation-tracks)) |
| +0x180 | Vector4 | `driftVector` | Constant drift vector stored in front of the image records |
| +0x190 | pointer | `extraKeys` | Track 12 of the line table |
| +0x1A0 | SefImagePacket[30] | `packets` | Image packets |
| +0x560 | SefImagePacket[8] | | Second-image packets |
| +0x660 | pointer | `scaleKeys` | Scale track of the points |
| +0x664 | pointer | `angleKeys` | Angle track of the points |
| +0x668 | pointer | `colorKeys` | Colour track of the points |
| +0x66C | pointer | `alphaKeys` | Alpha track of the points |
| +0x670 | pointer | `spinKeys` | Spin track of the points |
| +0x674 | pointer | `partKeys` | Part track of the points (an attachment point on a model) |
| +0x678 | pointer | `speedKeys` | Speed track of the points (see below) |
| +0x67C | short | `pointLife` | Life of each point in frames, 0x2000 or more for no end |
| +0x67E | short | `speedVariation` | Random speed variation of the points in percent |
| +0x680 | float | `gravityPercent` | Gravity in percent |
| +0x684 | float | `floorHeight` | Floor height |
| +0x688 | float | `lifeLeft` | Life left in frames |
| +0x68C | int | `frame` | Elapsed time in thousandths of a frame |
| +0x690 | int | `emitFrame` | Time of the last emission, -1000 at start |
| +0x694 | int | `inUse` | Line flags (table below), 0 for a free record |
| +0x698 | short | `startTime` | Start frame of the event. For a kind 12 line, the youngest age of a parent point that emits |
| +0x69A | short | `startFrameShort` | End frame of the event. For a kind 12 line, the oldest age of a parent point that emits |
| +0x69C | short[256] | `pointHandles` | Point handles, -1 for none |
| +0x89C | short | `cursor` | Next place the allocator tries |
| +0x89E | short | `pointCount` | Number of live point handles |
| +0x8A0 | short | `count` | Number of points alive after the last tick |
| +0x8A2 | short | `bouncePercent` | Bounce factor in percent |
| +0x8A6 | u8 | `link` | Place of the parent line in the slot, -1 for none |
| +0x8A7 | u8 | `mode` | Bit 1: the event asked for no points. Bit 2: the line never ages |
| +0x8A8 | u8 | `kind` | Line kind from the event, 12 for a line that emits from the points of its parent |
| +0x8A9 | u8 | `imageMode` | Draw mode of the points, the byte 20 bytes before the image records |

The first key value of `speedKeys` becomes the base speed of a point and the header value at +0x0A8 gives a random extra speed, and the sum multiplies every motion step (see [Motion](#motion)). `lifeLeft` is the remaining life of the line. `driftVector` is added to each point every frame. `link`, `mode` and `kind` are described below.

### Starting a line

A line script is 16 bytes (`SefLineScript`): two table offsets at +0x00, the gravity at +0x04, the floor height at +0x08, the bounce at +0x0C and a drop flag at +0x0E. The first table lists the seven line tracks and the second lists the point tracks and values. `sefInitLine` reads them through `scGetImmAdrImmIdx2`, which turns a halfword offset of the script into an address relative to `sLineScriptBase` and answers 0 for an absent entry.

| Index of the second table | Field | Contents |
| --- | --- | --- |
| 0 | `pointLife` | Life of the points in frames. 0x2000 also sets flag 0x4000000 of the current effect record |
| 2 | `speedVariation` | Random speed spread in percent |
| 4 | `scaleKeys` | Scale track |
| 5 | `angleKeys` | Angle track |
| 6 | `colorKeys` | Colour track |
| 7 | `alphaKeys` | Alpha track |
| 8 | `partKeys` | Part track |
| 9 | `spinKeys` | Spin track |
| 10 | `images` | Image animation records |
| 11 | `speedKeys` | Speed track |
| 12 | `extraKeys` | Track kept at +0x190 |

The steps of `sefInitLine` are:

1. Clear the record and fill the point handles with -1. Store the parent place, the start and end frames of the event and the line kind. Set `emitFrame` to -1000.
2. Set mode bit 1 when the event asks for no points and bit 2 when the end frame is 0 or the kind is 12.
3. Keep the gravity only when the first word of `gSefFieldTypeFlags` is set, and the bounce only when the second is set. Otherwise they are 0.
4. Add 0x20 and the event flags to the line flags. Add 0x100 when the drop flag of the script is set. Store the remaining life as end frame minus start frame when the end frame is not 0.
5. Read the seven line tracks. Draw a noise vector and multiply it by the spread vector stored before the position track. Copy the first keys of the two emission volume tracks and the two position tracks. A position track whose tag selects a kind pair (`sefSelectRunThreshold` answers 0 or more) sets flag 0x8000 or 0x10000.
6. Read the point tracks of the second table.
7. Look at the angle origin, the vector two keys before the angle track. When it is not zero the line gets an orientation: the origin {1, 1, 0, 0} gives a turn of +π/4 around z, the origin {1, -1, 0, 0} a turn of -π/4, and any other origin a rotation from the axis {0, 0, 1} to the origin vector. Each sets flag 0x40. The quaternion is normalized.
8. Set the constant bits for tracks whose second key is the end key. Take the speed spread from the header of the speed track.
9. When the direction track holds one value, normalize it into `direction` and set constant bit 2. A direction of exactly {0, 0, 1} sets flag 0x400, and {0, 0, -1} sets flag 0x800.
10. Copy the drift vector before the image records and set flag 0x200 when it is not zero.
11. Build the image packets with `sefAnalyzeAnim` and set flag 0x8 when there are two images or more. Image flag 0x20 of the first packet sets line flag 0x4000, and image flag 0x80 sets line flag 0x80.
12. When the angle tag is 0x3000, the first word of `gSefAngleTagGateWords` is set and line flag 1 is set, choose the frame of the line: when the low three bits of the word before the angle header are clear, set flag 0x20000, and also 0x40000 when the first image is not of resource kind 6. Without 0x20000, set flags 0x6.
13. For a position kind other than 16 and 17, resolve the anchor position of the line with `sefGetPosition` (kind 0 when flag 0x8000 or 0x20000 is set).

### Line flags

| Bit | Set by | Meaning |
| --- | --- | --- |
| 0x1 | event | The points follow the drift of the anchor or of their parent point |
| 0x2, 0x4 | angle tag 0x3000 | Vector mode of the line, copied to `sefVectorMode` while the line runs |
| 0x8 | `sefAnalyzeAnim` | Two images or more: the image animation runs |
| 0x20 | `sefAllocLineData` | Record in use |
| 0x40 | angle origin | The line has a base orientation. The request key block points at the line while it runs |
| 0x80 | image flag 0x80 | Copied from the first image |
| 0x100 | drop flag of the script | Gravity moves the points down directly instead of through their velocity |
| 0x200 | drift vector | The points drift by `driftVector` every frame |
| 0x400, 0x800 | direction track | Constant direction straight along +z or -z |
| 0x1000 | child line | A child line of kind 0x11 uses this line's part transform |
| 0x2000 | event link flag | Linked to the object of the record, the item draw kind is prepared every frame |
| 0x4000 | image flag 0x20 | Counted in `gSefWideFlagLineCount` and in tally lane 2 |
| 0x8000 | first position track | First position follows a kind pair frame |
| 0x10000 | second position track | Second position follows a kind pair frame |
| 0x20000, 0x40000 | angle tag 0x3000 | Source frame of the points |

The constant bits at +0x0E8 skip the sampling of a track whose value never changes.

| Bit | Track |
| --- | --- |
| 0x1 | Angle |
| 0x2 | Direction |
| 0x8 | Colour |
| 0x10 | Scale |
| 0x20 | Speed |
| 0x40 | Alpha |

## Slot scripts

### Events

Each effect slot runs a small script of timed events. The slot holds a pointer to the event list at +0x60 and its start frame at +0x68. Each event is 14 bytes (`SefScriptEvent`).

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | short | | Offset of the line script of the event |
| +0x02 | short | `startTime` | Frame, counted from the start of the slot, at which the line starts. 0x1000 ends the list |
| +0x04 | short | `frame` | End frame of the line. 0 makes a line without an end and also sets flag 0x4000000 of the record |
| +0x06 | short | `link` | Place of the parent line in the slot, -1 for none |
| +0x08 | short | `tag` | Tag kept in the slot beside the line handle |
| +0x0A | s8 | `count` | 0 when the line makes no points |
| +0x0B | s8 | `flags` | Line flags added to the new line |
| +0x0C | s8 | `linkFlag` | Links the line to the object of the record (line flag 0x2000) |
| +0x0D | s8 | `kind` | Line kind |

The byte at +0x6A of the slot is at the same time the event cursor and the number of lines of the slot. Every event makes exactly one line, so the index of an event is also the place of its line in the slot. This is why `link` can name a parent line by its event number.

### Running a slot

`sefRunEffectSlotScript` is called for each of the 32 slot handles of a record with the record time in whole frames.

1. A slot that does not exist or has no events answers 0. The top bit of the slot flags is cleared.
2. While the slot has not started, it answers 1. Five frame steps before the start, a slot with flag 1 sends entry flag 0x40000000 to the target of the request once. This happens only when bits 2 and 3 of `gCameraSelectFlags` are clear and no hit is waiting.
3. When the start frame is reached, the slot flags are passed on to the actors of the request (table below) and cleared.
4. The events that are due are turned into lines. An event whose first track has the tag 0x143, 0x243 or 0x242 is skipped unless the first word of `gSefScriptSkipWords` is set. The loop stops at the end of the list, at 32 events, or when no line record is free.
5. A line with the link flag gets line flag 0x2000 and copies the position kind of its parent into +0x8A4. A parent line whose child has the position kind 0x11 gets flag 0x1000.
6. Every line of the slot is updated with `sefUpdateLineRecord`. Before each call `gSefPendingLineHandle` holds the line number and `sefActiveLineIndex` the number of the parent line or -1.
7. The slot is released when no line is alive and no event is left. Otherwise it answers 1.

| Slot flag | Sent to | Entry flag sent | Extra work |
| --- | --- | --- | --- |
| 0x1 | target | 0x1 | Without a waiting hit the slot is released at once. With one, `gSdvHitReceived` is set |
| 0x2 | target | 0x2 | With record flag 0x2000000: clear scene flag 1, set record flag 0x40, send 0x2 and 0x8000000 to the source and 0x8000000 to the target, reset the studio camera when flagged |
| 0x4 | target | 0x4 | |
| 0x8 | target | 0x8 | Only when 0x10 is clear |
| 0x10 | target | 0x10 | |
| 0x20 | source | 0x20 | |
| 0x40 | target | 0x40 | |
| 0x80 | source | 0x80 | |
| 0x100 | source | 0x100 | Only when 0x80 is clear |
| 0x10000000 | target | 0x10000000 | |
| 0x20000000 | target | 0x20000000 | |
| 0x40000000 | target | 0x40000000 | Sent early, five steps before the start |

The entry flags are the way an effect tells the actor it hits when the hit happens. Flag 1 is the hit itself, and a slot with flag 1 that finds no waiting hit ends at once. The meaning of the other entry flags belongs to the battle code (see [Battle](../game/battle.md)).

```mermaid
stateDiagram-v2
    [*] --> Waiting
    Waiting --> Waiting: before the start frame
    Waiting --> Started: start frame reached<br/>slot flags sent to the actors
    Started --> Released: flag 1 and no waiting hit
    Started --> Running
    Running --> Running: due events make lines<br/>lines updated
    Running --> Released: no live line and no event left
    Released --> [*]
```

### Updating a line

`sefUpdateLineRecord` runs a line for one frame.

1. Copy the step at +0x08 of the step block to +0x0C. Set `sefVectorMode` from line flags 0x6.
2. Age the line, unless mode bit 2 is set and record flag 0x800 is clear. The life at +0x688 goes down by the step. When it falls below 0 after the line has run for some time:
   - a line whose event asked for no points is freed together with every line of the slot whose parent it is,
   - a line with no point left is freed, and its kind 12 children get a life of -1 and lose mode bit 2,
   - any other line waits with a life of -1 until its points are gone.
3. Fill the motion block `sefMotionFloorCurve` for the points of this line: the drop flag (line flag 0x100), the gravity per step (gravity × step × 0.01), the bounce (bounce × 0.01), the floor (height plus the height of the owner object for records of the first owner class) and the speed track.
4. Point the request key block at the line when line flag 0x40 is set. Count lines with flag 0x4000.
5. Save the previous track values in the scratchpad: the two positions at 0x00 and 0x10, the two emission volumes at 0x20 and 0x30, and the last two emission points at 0x40 and 0x50.
6. Sample the two position tracks and the two emission volume tracks with the vector sampler, the count track as a short and the interval track as a float.
7. Mark the line when the angle track and its header both carry the tag 0x241.
8. Emit with `sefEmitLocalEffectSteps` while the life is not below 0. A line that no longer emits keeps the camera motion as its anchor motion for position kinds 1 and 2, or no motion for kinds 3 and 7.
9. For a position kind of 0x20 and above, resolve the anchor position again and keep its motion at +0x90.
10. For a line with flag 0x2000, prepare the item draw kind with `svInitItemDrawKind` and correct the floor by the item scale.
11. Store the line address at scratchpad 0x0 and step all points with `sefStepLinePoints`. Keep the number of live points at +0x8A0.
12. Add the step to the elapsed time at +0x68C.

```mermaid
flowchart TD
    A["sefUpdateLineRecord"] --> B{"line ages?"}
    B -->|"yes"| C["life -= step"]
    C --> D{"life < 0?"}
    D -->|"no points asked"| F1["free line and its children"]
    D -->|"no point left"| F2["free line<br/>end kind 12 children"]
    D -->|"points alive"| W["life = -1<br/>wait for the points"]
    B -->|"no"| E
    D -->|"life >= 0"| E["motion block<br/>save and sample tracks"]
    W --> E
    E --> G{"life >= 0?"}
    G -->|yes| EM["sefEmitLocalEffectSteps"]
    G -->|no| TK
    EM --> TK["sefStepLinePoints<br/>all points"]
    TK --> H["elapsed += step"]
```

## Emission

### When a line emits

`sefEmitLocalEffectSteps` creates the new points of a line in one frame. The interval at +0x150 is turned into thousandths. The count track gives the number of points per emission at +0x142.

- Nothing is emitted while value 0x80 of `gSefCurveFlagWord` is set.
- A line of kind 0 emits only when the time since the last emission has reached the interval.
- An interval of 0 emits nothing.

The function walks the frame in sub-steps of one interval, from 0 up to the step at +0x0C of the step block. A line with an interval of a quarter frame therefore emits four times in one frame. For each sub-step it computes the fraction of the frame that has passed and places the emission between the old and the new anchor positions. This keeps a fast-moving emitter from leaving gaps.

At each sub-step a copy of the remaining life is counted down by the record step. Unless mode bit 2 is set, the loop stops when that copy has run out. At the end the time of the emission is stored at +0x690.

### Emitters without a parent

A line without a parent line (`sefActiveLineIndex` below 0) and of kind 0 places its points from the first position track (first emission point, +0x010) and the second position track (second point, +0x030):

1. The position kinds of both tracks are taken from their tags, or 0 when a kind-pair or source-frame flag is set.
2. Inside a frame (fraction between 0 and 1) the point is blended. When the last emission point is known, the new point is placed with `sefGetPosition` and blended from the saved point. Otherwise the track value is blended from the saved value first and then placed.
3. The noise vector of the line is added to the first point.
4. Position kind 63 places with vector mode -1.
5. Position kinds 0x141 and 0x142 emit at a list of attachment points. `gSefPartIdsKey141` lists the ids 0x104 to 0x11F, and `gSefPartIdsKey142` the ids 0x106 and 0x108 to 0x116. Each id whose linked flag is set (`sefGetLinkedFlag(id - 257)`) gets the count of points at its own position.
6. Every other line makes the count of points with `sefSpawnLocalPart(line, -1, fraction)`.

### Emitters on a parent line

A line with a parent emits from the live points of that line, one emission for each parent point. This is how sparks follow a trail or a burst leaves smoke behind every fragment.

1. The parent point becomes the active link (`gSefActiveLinkIndex` and `D_005510A4_1FE6F0`).
2. Lines of kind 12 only use parent points whose age lies between +0x698 and +0x69A. Each parent point keeps one stamp per child line in the 32 shorts at +0x230, and a point that has emitted for the line within one interval is skipped.
3. A position kind of 17 takes the part transform mode from the header of the part track of the parent.
4. With position kind 16 or 17 the point starts at the position of the parent point. When the parent is older than one frame, its motion over the sub-step is taken off, so that the point starts where the parent was at that moment.
5. The two emission points are placed with `sefGetPosition` and the noise vector is added.
6. The count of points is made with `sefSpawnLocalPart(line, parent point, 1 - fraction)`.

```mermaid
flowchart TD
    A["sefEmitLocalEffectSteps"] --> B{"flag 0x80 of<br/>gSefCurveFlagWord?"}
    B -->|yes| X["no emission"]
    B -->|no| C{"interval reached?"}
    C -->|no| X
    C -->|yes| D{"parent line?"}
    D -->|yes| E["for each live parent point<br/>kind 12: age window and stamp"]
    E --> F["sub-steps of one interval"]
    D -->|"no, kind 0"| G["sub-steps of one interval<br/>blend saved and new points"]
    G --> H{"kind 0x141 or 0x142?"}
    H -->|yes| I["each linked attachment point"]
    H -->|no| J["count points"]
    F --> K["sefSpawnLocalPart"]
    I --> K
    J --> K
    K --> L["emitFrame = elapsed"]
```

## Points

### The point record

A **point** is one particle: a sprite with an image, or a small model, that moves, turns and fades over its life. Its record is 0x270 bytes. `sefAdvanceParticle` reads it as `SxPt`, `sefSpawnLocalPart` as `SefPart`, and the motion functions as `SefMotionObject` and `SefMotionState`. Many fields hold a track cursor (12 bytes, the sampled value at +0x08 of the cursor) or a vector cursor (the value at +0x10 of the cursor).

| Offset | Type | Meaning |
| --- | --- | --- |
| +0x000 | Matrix4 | Orientation matrix, rebuilt from the quaternion |
| +0x040 | Vector4 | Random start rotation as a quaternion |
| +0x050 | Vector4 | Random angles of the point in radians |
| +0x070 | Vector4 | Start point, a copy of +0x0A0 |
| +0x080 | Vector4 | Base orientation quaternion |
| +0x0A0 | Vector4 | Position |
| +0x0B0 | Vector4 | Second point, used as a target by the direction code |
| +0x0C0 | Vector4 | Scale used for drawing |
| +0x0E0 | Vector4 | Motion of the last step |
| +0x0F0 | Vector4 | Offset of the point from the part position of this frame |
| +0x100 | Vector4 | Random scale factor |
| +0x110 | Vector4 | Random colour factor |
| +0x120 | Vector4 | Position of the parent point or attachment point at birth |
| +0x130 | u8[4] | Colour drawn: red, green, blue and alpha |
| +0x140 | short | Birth frame, the elapsed time of the line in whole frames |
| +0x142 | short | Number of the line that made the point |
| +0x158 | pointer | Current image packet |
| +0x160 | Vector4 | Accumulated drift |
| +0x170 | cursor | Scale track. Value at +0x180 |
| +0x178 | float | Random extra speed |
| +0x17C | float | Speed factor of the point |
| +0x190 | cursor | Angle track |
| +0x1B0 | cursor | Direction track |
| +0x1B8 | float | Age, also the time of the image animation |
| +0x1BC | float | Life left in frames, 8192 or more for no end |
| +0x1C0 | Vector4 | Direction of motion |
| +0x1D0 | cursor | Colour track. Value at +0x1E0 |
| +0x1DA | short | Parent point number, -1 for none |
| +0x1DC | float | Motion clock |
| +0x1F0 | cursor | Part track |
| +0x1F8 | int | Point flags: 1 resting on the floor, 2 motion basis set, 4 direction set, 8 random start rotation, 0x10 following, 0x20 part key header set |
| +0x200 | Vector4 | Constant part value |
| +0x210 | cursor | Spin track. Value at +0x218 |
| +0x21C | cursor | Speed track. Value at +0x224, the base speed |
| +0x228 | cursor | Alpha track. Value at +0x22A |
| +0x230 | short[32] | Emission stamps for the child lines of each slot place, -1 at birth |

### Birth of a point

`sefSpawnLocalPart(line, parent, fraction)` creates one point.

1. Take a place in the line and a point number. Clear the 0x270 bytes and fill the 32 emission stamps with -1.
2. Store the line number, the parent point and the birth frame.
3. Compute the first and second points with `sefEvalLinePoint` and `sefEvalSecondLinePoint` for the given fraction. Copy the current part position to +0x120 and the first point to +0x070.
4. Set the speed factor to 1 plus a noise value times the speed variation in percent. Set the life from `pointLife`.
5. Start the image animation at a random image of the first group.
6. When the angle track exists, draw a noise vector and multiply it by the angle spread (the vector before the angle keys). Its z is kept at +0x198. When the point has an orientation (its image is not of resource kind 4, or the angle header word is set) and the vector is not zero, the angles are turned into a rotation matrix in the order y, x, z and then into the quaternion at +0x040, and point flag 8 is set.
7. When the speed track exists, take the base speed from its first key and draw a random extra speed between 0 and the spread.
8. When the direction track header is set, draw random angles from the direction spread in degrees and convert them to radians (× 0.017453292). A constant direction is copied from the line.
9. A constant part value and the part key header are taken from the part track.
10. With a constant angle, copy it and build the orientation with `sefRotateBlockUpdate`.
11. Take the alpha kind from the alpha track header, and a constant alpha from its first key.
12. Compute the random scale factor. When the spread has a negative second value, one random value is used for all three axes: 1 minus noise times the first value. Otherwise each axis gets 1 minus its own noise times its spread. The factor is multiplied by the value stored before the scale keys. A constant scale is applied at once.
13. For angle mode 0x3000 lines whose image is of resource kind 4 (or 6 without line flag 1), and for lines with flag 0x8000, scale by the length of the request key vector, which is the size of the actor the effect is attached to.
14. Compute the random colour factor in the same way as the scale. A constant colour is converted with `sefVecToIntColor` and clamped to 255.

The noise values come from `sefNoiseNext` and `sefNoiseNextVector` (see [Noise and random numbers](#noise-and-random-numbers)).

### Stepping a point

`sefStepLinePoints` steps all points of a line. It loads the parameter block (next section) and calls `sefAdvanceParticle` for each place, until 256 places are walked or the counter of live points at scratchpad 0x2DC reaches 0.

`sefAdvanceParticle` does this for one point:

1. Set the step of the point (+0x0C of the step block) to the record step times the speed factor of the point.
2. Take the step off the life, unless the life is 8192 or more. A point whose life falls below 0 is freed.
3. Compute the part position of this frame at scratchpad 0x1F0, from the part transform or the plain position.
4. Sample the colour track, the alpha track, the speed track and the part track. Constant tracks are skipped.
5. Sample the angle track. When it moved, rebuild the orientation with `sefRotateBlockUpdate`.
6. Sample the direction track. When it moved, normalize the direction.
7. Look up the parent point. A parent whose life is exactly 0 has ended, and the link is cut.
8. Sample the scale track. When it moved, the drawn scale becomes the track value times the random scale factor.
9. Build the colour drawn from the colour track and the alpha value.
10. Add the drift of the line to the accumulated drift when the line has a drift vector.
11. When the first image has image flag 0x10, lend the point to the actors as a light (see [Lights lent to actors](#lights-lent-to-actors)).
12. Advance the image animation, or only the age when the line has a single image.
13. Sample the spin track. A spin other than 0 makes the direction code rebuild the orientation every frame.
14. When line flag 1 is set the point follows: from the second frame on, it moves by the offset of its parent point (position kinds 16 and 17) or by the anchor motion of the line.
15. Run the motion with `sefAdvanceMotionState` and the orientation with `sefUpdateDirectionState`.
16. Store the offset of the point from the part position at +0x0F0.
17. For images of resource kind 6, queue the effect events of the line with `sefQueueEffectEvents`.
18. When the owner key of the record is 0x1006402A, copy the position and the scale of the record onto the point.

```mermaid
flowchart TD
    A["sefAdvanceParticle"] --> B["step = record step × speed factor"]
    B --> C{"life < 8192?"}
    C -->|yes| D["life -= step"]
    C -->|no| E
    D --> F{"life < 0?"}
    F -->|yes| G["free the point"]
    F -->|no| E["sample colour, alpha,<br/>speed, part, angle,<br/>direction, scale"]
    E --> H["drift, light, image animation, spin"]
    H --> I["follow the parent or the anchor"]
    I --> J["sefAdvanceMotionState"]
    J --> K["sefUpdateDirectionState"]
    K --> L["offset from the part position"]
```

### Motion

`sefAdvanceMotionState` moves a point by one step. The values of the scratchpad come from the motion block of the line.

1. Add the step to the motion clock.
2. When the line follows a kind pair frame (scratchpad 0x2B0) or a source frame (0x2B4), carry the position into that frame.
3. Unless the point rests on the floor, compute the motion of this step with `sefComputeMotionStep`. When that function moves the point by itself (the Hermite path or a zero step), take the point back out of the frame and stop. Otherwise add the motion, except for a point lying exactly on the floor with a negative bounce.
4. Add the velocity times the step.
5. Apply gravity. With the drop flag the y of the position goes down by the gravity at every step. Without it the y of the velocity goes down by the gravity once for every whole frame of the motion clock.
6. Take the point back out of the frame.
7. Apply the floor. With a bounce above 0, a point at or below the floor height is put on the floor, its motion is added to its velocity on the first contact, the velocity is scaled by the bounce, a downward y is turned upward, and point flag 1 marks it as resting. With a bounce below 0, the point is only kept from going below the floor.

The motion step of `sefComputeMotionStep` has the length (base speed + random extra speed) × point step. For angle mode 0x3000 lines it is also scaled by the length of the request slot matrix, and for kind-pair lines by the length of the request key vector.

- When the motion block holds a Hermite track the point follows a curve. The track point is evaluated at the motion clock, rotated by the orientation of the point and scaled by the distance from the origin to the target. The motion is the difference to the last curve point.
- A step of 0 gives no motion.
- Otherwise the motion runs along the basis vector at scratchpad 0x220, which is the direction blended with the basis of the point. The basis is rotated by a matrix chosen from the direction kind: kinds of 32 and above head toward the target (or along the normalized difference when line flags 0xC00 are set), kind 16 follows the motion of the linked object, kind 12 uses the slot matrix of the request, and kinds of 9 and above keep the orientation of the point. The result is scaled by the step length.

```mermaid
flowchart TD
    A["motion clock += step"] --> B{"resting on the floor?"}
    B -->|no| C["sefComputeMotionStep"]
    C -->|"Hermite or zero step"| R["return"]
    C -->|"direction × length"| D["position += motion"]
    B -->|yes| E
    D --> E["position += velocity × step"]
    E --> F{"drop flag?"}
    F -->|yes| G["y -= gravity each step"]
    F -->|no| H["velocity y -= gravity<br/>each whole frame"]
    G --> I{"bounce?"}
    H --> I
    I -->|"> 0 and below the floor"| J["on the floor, velocity × bounce<br/>y upward, resting"]
    I -->|"< 0 and below the floor"| K["clamp to the floor"]
```

### Orientation

`sefUpdateDirectionState(point, angle kind, angle tag, flags)` keeps the orientation matrix of a point up to date. The angle kind is the tag of the angle track and the angle tag is the word nine halfwords before the angle keys.

| Kind or tag | Orientation |
| --- | --- |
| tag 0x2000 or 0x4000 | Along the motion of the point. For 0x2000 a point at rest keeps its last direction |
| tag 0x3000 | From the source frame of the request, or from the line orientation when the vector mode is 0 |
| tag 0x3001 | From a matrix of the request kind tables. The selector bits 0x100, 0x200, 0x400, 0x800 and 0x1000 pick the table, and `sefLoadMatrixEntry` reads the entry, which is multiplied by the kind 0x200 matrix |
| 0x10 | From the motion of the linked object |
| 0x100, 0x200, 0x241 | Fixed kinds that only apply when the tag equals the kind |
| 32 and above | Toward an anchor point resolved from the kind (scratchpad 0x230 or 0x240). Kind 0x21 aims from the second point |
| below 0xD | The quaternion of the point alone |

The direction is normalized and combined with the quaternion of the point by a weighted cross product. The matrix comes from the quaternion by `vu0QuatToMatrix`. Spin turns the orientation further around the direction by the spin value of the frame.

## The parameter block

`sefLoadLineParameters` prepares the stepping of one line. It copies the track pointers and the flags of the line into fixed words of the scratchpad, so that `sefAdvanceParticle` reads them from fast memory for every point. The scratchpad is the 16 KB on-chip memory of the main processor at 0x70000000, which the macro `SEF_SCRATCHPAD` addresses.

| Offset | Contents |
| --- | --- |
| 0x250 | Scale track |
| 0x254 | Angle track |
| 0x258 | Speed track |
| 0x25C | Alpha track |
| 0x260 | Colour track |
| 0x264 | Direction track |
| 0x268 | Drift vector of the line |
| 0x26C | Address of the anchor motion of the line |
| 0x270 | Gravity per step, multiplied by the request key length for kind-pair lines |
| 0x274 | Bounce |
| 0x278 | Floor height |
| 0x27C | Length of the request key vector |
| 0x280 | Drop flag |
| 0x284 | Entry id of the record, used as the tally index |
| 0x288 | Angle kind (tag of the angle track) |
| 0x28C | Angle tag (nine halfwords before the angle keys) |
| 0x290 | Angle header word |
| 0x294 | Direction kind of the line |
| 0x298 | 1 when the direction kind equals the angle kind |
| 0x29C | 1 when the position kind is 16 or 17 |
| 0x2A0 | Line flag 1: follow |
| 0x2A4 | Line flag 0x1000 with a part track: part transform |
| 0x2A8 | 1 when the point has an orientation |
| 0x2AC | 1 when the drift vector is not zero |
| 0x2B0 | Line flags 0x8001 both set: kind pair frame |
| 0x2B4 | Line flag 0x20000: source frame |
| 0x2B8 to 0x2C8 | Constant bits 1, 2, 0x10, 8 and 0x20: skip the angle, direction, scale, colour and speed tracks |
| 0x2CC | Image flag 0x10: lend lights |
| 0x2D0 | Part transform mode from the part track header, -1 for none |
| 0x2D4 | Line flags 0xC00 |
| 0x2D8 | Line flag 8: image animation |
| 0x2DC | Number of live points left to step |

Angle kinds and tags of 32 and above resolve their anchor points into 0x230 and 0x240. Kind-pair lines build their frame into 0x50 and its inverse into 0x90 with `sefBuildKindPairFrame`. Source-frame lines take the source matrix into 0xD0 (normalized through a quaternion) and 0x150, the two anchor points into 0x100 and 0x180 and the inverses into 0x110 and 0x190.

The whole work area of a line looks like this while it is being stepped.

```
0x70000000  +0x000  current line address / saved samples of the line (0x00-0x5F)
            +0x050  kind pair frame (matrix)
            +0x090  its inverse
            +0x0D0  source matrix
            +0x100  first anchor point
            +0x110  inverse of the source matrix
            +0x150  second source matrix
            +0x180  second anchor point
            +0x190  inverse of the second source matrix
            +0x1D0  evaluated curve point
            +0x1E0  motion of the current step
            +0x1F0  part position of this frame
            +0x200  transformed part point
            +0x210  light position
            +0x220  motion basis
            +0x230  anchor of the angle tag
            +0x240  anchor of the angle kind
            +0x250  parameter words (table above) up to +0x2DC
```

## Draw tallies

The draw code needs to know how much there is to draw before it builds packets. `sefStepLinePoints` therefore adds the number of live points of each line to the tallies `sefEffectTallies`: 45 entries of 0x18 bytes, one for each image list number (the entry id of the record) and the last one for the total. `sefRunEffectStep` clears them at the start of the step and `sefSumEffectTallies` sums the first 44 into entry 44 at the end.

| Word | Counts |
| --- | --- |
| 0 | Sprite points of ordinary lines, weighted |
| 1 | Sprite points of lines whose image or direction kind is 8, weighted |
| 2 | Sprite points of lines with flag 0x4000, weighted |
| 3 | Points of lines of other draw modes, one each |

For lines of draw mode 4 the weight of a point is 14, or 17 when the angle header word is set, and twice as much when the first image carries a second image. These weights are likely the number of quadwords each sprite takes in the packet. `svDrawEffectRecords3D` in `src/main/sv_get_image_item.c` draws an image list only when word 3 of its tally is above 0.

The tick also reads the record flags that the request key block holds at +0x2B8. With flag 0x80 but not 0x800 the line counts as alive even without points. With flag 0x800 a line without points gets a life of -0.1, so that it ends in the next frame.

## Stepping the effect records

### The record loop

`sefRunEffectRecords(only)` steps the effect records. With 0 it steps all of them, and with a record address it steps only that one (`sefRunEffectFrames` uses this to run one effect ahead of time). The record table and the life of a record belong to [sef](sef.md). This section follows what one frame does with them.

Before the records it prepares the shared state:

1. Clear `gSefWideFlagLineCount` and the vector mode.
2. Refresh the actor entries: `sefUpdateEntryLights`, `sefRebuildEntryTable`, `sefRefreshProbePoints` (see [The actor entry table](#the-actor-entry-table)).
3. Count down the group timers and reset the entry flags and origin.
4. Keep the camera of the last frame and take the camera of this frame from the active studio camera (the matrix at +0x170 of the camera). The y of both translations is set to 0, and their difference is the camera motion at `sefCameraMatrixBlock` +0x80. Position kinds 1 and 2 use it to keep effects fixed to the screen while the camera moves.
5. Compute the step of this frame at +0x04 of the step block: the default step times the time scale of the studio camera, rounded to a thousandth.
6. When all records run, call `sefApplySlotTimeScale` (see [Time scale from slots](#time-scale-from-slots)).

Then, for every record in use:

1. A frozen record (flag 0x400000) only adds its tallies and starts its slot events.
2. A record with a delay counts its delay frames (+0x142) down and waits.
3. Otherwise the record becomes the current record. Its step at +0x08 of the step block is its speed (+0x74) times the frame step. Its time in frames is its clock (+0x0C) divided by 1000, and the clock moves forward by the step.
4. The request key block is filled (see [The request key block](#the-request-key-block)) and the direction slots are claimed.
5. For records of the first owner class, the floor height of the motion block starts at the height of the owner object (+0x24).
6. The group centre of the record is looked up, and the effect matrix of the record is built from its rotation (+0x20), translation (+0x10) and scale (+0x30) with `sefBuildEffectMatrix`. Record flag 0x1000000 says the matrix is not the identity.
7. A record with flag 0x10000000 (and not flag 2) sends entry flag 4 to the source once its time passes 2 frames.
8. The 32 slot scripts run with the time in whole frames.
9. The sequences of [sdv](sdv.md) run for the record: the camera schedule (whose start sets the battle phase 1 once), the shadow sequence, the wind keyframes, the owner specials, the sequence alters, the effect packets and the slot events.
10. When no slot is alive the record ends. A record whose link byte (+0x143) is negative and which lacks flag 0x20 is released. Any other record loops: its slots are released, its clock restarts at the link byte (counted in thousandths of a frame, so the effect starts again from its beginning), its items are spawned again with `sefSpawnRecordItems`, and the same record is run again at once.
11. A record that goes on has its clocks rebased when they grow too large.
12. Flags 1 and 8 of the record are cleared at the end of the frame.

After the loop `sefHandOverLightPoints` gives the collected light points to the actors. The function answers 1 when a record is still running or waiting.

```mermaid
sequenceDiagram
    participant RR as sefRunEffectRecords
    participant ET as entry table
    participant CAM as studio camera
    participant REC as record
    participant SS as slot scripts
    participant SDV as sdv sequences
    RR->>ET: lights, rebuild, probe points
    RR->>CAM: camera matrices and time scale
    RR->>RR: sefApplySlotTimeScale
    loop every record in use
        RR->>REC: delay, step, clock
        RR->>REC: request key block, direction slots
        RR->>SS: 32 slots
        RR->>SDV: camera, shadow, wind, alters, packets
        alt no live slot
            RR->>REC: release or loop
        end
    end
    RR->>ET: sefHandOverLightPoints
```

### Time scale from slots

`sefApplySlotTimeScale` runs before the records, unless bits 2 and 3 of the studio flags are set. For every record that is in use, not delayed, not frozen and has none of the flags 0x400502, it looks at the 32 slots. A slot whose start frame (+0x68) has been reached and whose byte at +0x6B is 0 or more sets the time scale of the studio camera to that byte in percent. A value within 0.000001 of 1 is stored as exactly 1. The frame step at +0x04 of the step block is then computed again with the new scale. When a slot with flag 1 is found, the request callbacks of the record run with `sefRunRequestCallbacks`.

The byte at +0x6B therefore lets an effect slow the whole game down, for example for the slow-motion moment of a strong attack, and set it back to 100 percent later. Since every clock of the effect system uses the scaled step, all running effects slow down together.

The function turns the clock of the record into frames (`recordFrame`) and compares them with the start frame of each slot before it scales time.

### The request key block

The request key block `sefRequestKeyBlock` (`SefLinkedContext` in `include/main/sefGeometry.h`, returned by `sefGetRequestKeys`) describes the actors of the effect that is being stepped. `sefFillRequestKeyBlock` fills it for each record from the six actor words of the record (+0x58 to +0x6C).

| Offset | Contents |
| --- | --- |
| +0x000 | Source actor (the one who acts) |
| +0x004 | Target actor |
| +0x008 to +0x014 | Four more actors. The last two are 0 outside the normal studio mode |
| +0x018 | Owner key of the record |
| +0x020 | A hit is waiting |
| +0x070 | Matrix of the source, the identity without a source (position kind 256) |
| +0x0B0 | Matrix of the target (position kind 512) |
| +0x0F0 onward | Matrices of the four other actors |
| direction matrix | From the source toward the target in the ground plane, at the position of the target. Without a source, the target matrix |
| +0x2B0 | Address of the current line when it has a base orientation |
| +0x2B8 | Flags of the record |
| +0x2BC | Flag 2 of the record |
| +0x2C4 | A height value of the record (+0xF4) |
| +0x2C8 | Entry of the source in the actor entry table |
| +0x2CC | Entries of the target and the four other actors |

The key scale `gSefKeyScale` is the scale percent of the record times 0.01, or the scale of the target entry times 0.1 when the record has none.

`sefClaimDirectionSlots` then reads the line scripts of all slots of the record and finds which of the position kinds 59 to 65 they use. Kind 59 gives bit 1, 61 bit 2, 62 bit 0x10, 63 bit 0x20 and 64 or 65 bits 0x2E. For each kind in use it claims a direction slot of `gSefDirectionSlots` (36 slots of 0x40 bytes) and keeps its number in the bytes +0x144 to +0x149 of the record. The slots hold matrices between the source, the target and the other actors that these position kinds read. The nested function `sefHitFlagsForKind` calls these bits hit flags, but they mark the direction slots in use, and the function collects them in the local `directionBits`. Nothing is done in camera select modes other than 0 or for records with flag 0x1000.

## Positions and shapes

### Position kinds

Every position track and every direction track starts with a **position kind** in its header. `sefResolveKindPoint(dest, offset, kind)` in `src/main/sefGeometry.c` turns a kind and an optional offset into a point in the world and returns the matrix it used, or 0. `sefGetPosition` is the usual entry: it maps the kinds 321 and 322 to 256 and sets w to 1.

| Kind | Point |
| --- | --- |
| 1, 4, 5, 6 | Relative to the camera, flat: the offset is applied to the camera matrix of this frame |
| 2 | Relative to the camera of the studio |
| 3, 7, 8 and other kinds below 9 | The offset alone, in world space |
| 16 | The position of the linked object (the parent point) plus the offset |
| 17 | A point of the part transform of the linked object, with `gSefPartTransformMode` |
| 32 | The group origin of the record |
| 59 to 65 | Points of the direction slots claimed by the record (see the request key block) |
| 63 | Also uses the second slot when the vector mode is -1 |
| 256 | The source matrix |
| 0x100 + n | Point n of the source (`sefGetBattlePoint(dest, n - 1, 1)`). 323 and 324 keep the y of the source |
| 512 | The target matrix |
| 0x200 + n | Point n of the target. 577 and 578 add a depth offset in the frame of the target, 579 uses the target position. With `gSefSecondaryMatrixSelect` the second target matrix is used |
| 0x400 + n | Point n of the actor table 2 |
| 0x800 + n | Point n of the actor table 3, or table 2 when only that one exists |
| 0x1000 + n | Point n of the actor table 4 |
| 0x2000 and above | No point |

With a vector mode other than 0 the source, actor and table kinds copy the slot vector of the object (`sefCopyBattleObjectSlot`) instead of a point. The kinds 0x141 and 0x142 of the emission code are lists of source points (see [Emitters without a parent](#emitters-without-a-parent)).

The points of an actor are the probe points of its entry in the actor entry table. `sefGetBattlePoint` sets the flag byte of the point to -128 when it was 0. `sefTransformByKindMatrix` turns an emission offset by the matrix of the kind, and `sefGetMatrixPoint` and `sefCopyKindTableMatrix` read matrices and points of the kind tables. These functions are also used by [sdv](sdv.md).

### Kind pairs

A position track can name two kinds at once, a **kind pair**. `sefSelectRunThreshold` reads a run table in the track header and answers the pair index or -1. `sefBuildKindPairFrame` builds a frame from the two points: its origin is at the first point and its axis runs to the second. `sefCopyMatrixMidpoint` moves the origin to the middle of the two points (factor 0.5). `sefGetKindDistanceOffset` scales the offset by the distance between the points (kind 20 is read as 21). A line whose position follows a kind pair keeps its points in that frame, so that an effect stretched between two actors follows both of them.

### Emission shapes

Each line has two emission points. `sefEvalLinePoint` computes the first and `sefEvalSecondLinePoint` the second:

1. Blend the emission volume of the frame from the saved value by the fraction of the frame.
2. For a kind pair, scale the volume by the distance between the two points, add the emission point and carry it into the pair frame unless line flag 1 is set.
3. Otherwise draw an offset inside the emission shape with `sefGetEmissionOffset`, turn it by the matrix of the position kind (unless the vector mode or line flag 0x20000 is set) and add the emission point.

The shape number is the header word 16 bytes before the emission volume keys. The volume vector gives its sizes: x is the radius, y and z extra sizes.

| Shape | Offset drawn |
| --- | --- |
| 0 | Sphere: a random direction at a random radius up to x |
| 1 to 6 | Half spheres toward +y, -y, +z, -z, -x and +x, random radius |
| 7 | The positive eighth of a sphere, random radius per axis (x, y, z) |
| 8 | Sphere surface at radius x |
| 9 to 14 | Half sphere surfaces toward +y, -y, +z, -z, -x and +x |
| 15 | Surface of the positive eighth, sizes per axis |
| 0x10 | Inside a box centred on the point |
| 0x11 | Inside a box above the point |
| 0x12 | Inside a box below the point |
| 0x13 | On a circle of radius x, turned by the angles of the volume |
| 0x14 | Inside a disc of radius x (drawn in a box and rejected until inside), height random up to y |
| 0x15 | The same disc, height from the noise table times y |
| 0x17 | Along a source direction at a random length up to x |
| 0x18 | Along a source direction at length x |
| 0x19 | Along a source direction at length x, turned by the angles of the volume |
| 0x1A | Along a source direction, added to it and clamped to length x |
| 0x1B | Along a source direction, inside the source length |

The half spheres take one coordinate from `sefRandf` (0 to 1, or its negative) and the two others from the noise table (-0.5 to 0.5), normalize the result and scale it. The source direction is 0 in the two line point functions, so shapes 0x17 to 0x1B only work for callers outside this page (`src/main/sdv.c` and `src/main/sefEffectTable.c` also call `sefGetEmissionOffset`).

```mermaid
flowchart LR
    V["emission volume<br/>blended by the fraction"] --> P{"kind pair?"}
    P -->|yes| KP["scale by the pair distance<br/>into the pair frame"]
    P -->|no| SH["sefGetEmissionOffset<br/>shape from the track header"]
    SH --> KM["sefTransformByKindMatrix"]
    KP --> OUT["emission point"]
    KM --> ADD["+ emission point"]
    ADD --> OUT
```

### Part placement

Position kind 17 and the part track place a point on a part of a model, such as a hand or a weapon. `sefPlacePart` fills the item draw block `gSdvCameraPartTransform` (`SefPartPlacement`: matrix at +0x000, translation at +0x0A0, scale at +0x0C0, point at +0x200) and answers a scale. `sefTransformPartPoint` carries a point through that placement with a transform mode taken from the header of the part track. `sefGetPartKindPoint` and `sefFindSearchKey` look up the part. The light radius of a point (see below) is the x scale of the point times the scale of the placement.

### Effect and camera matrices

`sefBuildEffectMatrix(rotation, translation, scale, out)` starts from the identity (the scratchpad at 0x0 when `out` is 0). It sets the translation when it is not zero, rotates in the order z, y, x when the rotation is not zero, and scales when the scale is not 1 on all three axes. It answers how many of the three steps it did, so that 0 means the identity. `sefGetCameraPos` gives the position of the studio camera to the 2D draw pass.

## The actor entry table

The effects need the positions of the actors they act on, and the actors need the light the effects give. Both meet in the **entry table** `sefEffectEntryTable` (`SefEntryTable` in `include/main/sefEffectRuntime.h`): 24 entries of 0x15A0 bytes, an origin vector at +0x20700 and the entry count at +0x20710.

| Offset | Contents |
| --- | --- |
| +0x0000 | 51 (0x33) local matrices of the probe points of the actor |
| after them | Camera points, local points and point flags of the probe points |
| +0x1320 | Light points: 16 points and 16 colours |
| +0x1550 | Entry id (the actor) |
| +0x1554 | Entry flags, sent by the slot scripts |
| +0x1558 | Half height, clamped between 0.25 and 4, used as the scale of the entry |
| +0x155C | Slot flags |
| +0x1590 | Mode value |
| +0x1592 | Number of light points this frame |
| +0x1596 | Light hand-over flag |

`sefRegisterEntry` and `sefRebuildEntryTable` fill the table from the six actor words of every running record without flag 0x400 (the source as entry kind 1, the target as kind 0 and the others as kind 2, the last two only in studio mode 0) and from the two actors of each of the 40 actor slots of `sefGetActorSlot`. `sefRefreshProbePoints` reads the probe points of each actor model. `sefFindEntryById` finds the entry of an actor for the request key block.

### Lights lent to actors

A point whose first image has image flag 0x10 lights the actors near it. `sefAddLightPointsNearPoint(point, colour, radius)` walks the entries:

1. Skip entries without an actor, with 16 light points already, or of kind 2.
2. Take the light position of the actor (slot vector 3).
3. When the point is closer than the radius, the falloff is (r² − d²) / r² / 128. The light colour is the point colour times the falloff, so a point at the centre adds its full colour divided by 128.
4. On the first light of the frame, lights 3 to 5 of the actor are cleared.
5. Points near the source or the target are flagged.

`sefHandOverLightPoints` runs after all records. It copies the collected points into the lights 3 to 5 of each actor, flagged points first, so that a fireball lights the face of the character who throws it.

### Group timers

`sefGroupTimers` holds 8 group entries of 0x20 bytes, each with an owner, a key, a centre and a counter. `sefRegisterGroupCenter(owner, key)` averages the positions of the objects of all records in use with that owner and key (each object counted once, at most 24, records with the exclusion flag left out) and stores the centre in the entry of that owner and key, or in a free entry. It sets the counter to 600 frames. It runs when an effect of a group is started (see [sef](sef.md)). `sefTickGroupTimers` counts the counters down every frame, and `sefGetGroupCenter` gives the centre to position kind 32, or the origin when no entry matches.

### The effect flag word

`sefEffectFlags` is a word of global switches of the effect system with set, clear and test functions in `src/main/sefGeometry.c`. Value 1 stops the stepping of all effects while they are still drawn.

## Noise and random numbers

The effects use three sources of random numbers.

The **effect generator** in `src/main/sefGeometry.c` is a linear congruential generator over the 32-bit seed `sefRandSeed`: seed = seed × 0xF82D + 0x303B. The result is bits 16 to 30 of the new seed, a number from 0 to 32767.

| Function | Result |
| --- | --- |
| `sefRandf` | 0 to 1, the 15 bits divided by 32768 |
| `sefRandfUpperQuarter` | 0.75 to 1 |
| `sefRandAngle` | 0 to 2π |
| `sefRandVector` | Four lanes at once with the 128-bit integer unit |

`sefRandVector` keeps four seeds in `sefRandVectorSeeds`. It multiplies the first three by 0xF82D, adds the four increments of `sefRandVectorIncrements` with one 128-bit addition, stores the new seeds, shifts each lane right by 16, masks x, y and z with 0x7FFF and w with 1, and converts the lanes to floats on the vector unit. The result holds three integers from 0 to 32767 and a w of 0 or 1.

The **noise table** `sefNoiseTable` holds 1027 samples of the maths library generator minus 0.5, so between -0.5 and 0.5. `sefNoiseInit` fills it once, after seeding the maths generator with 0, so the table is the same in every run. `sefNoiseNext` reads the next sample and wraps the index at 1024. Three extra samples let a reader take a vector at the end of the table.

`sefNoiseNextVector` draws a fresh vector from the maths library generator (`MMathMakeRandom`) with x, y and z between -0.5 and 0.5 and w = 1. The same generator, through `MMathRandomNext`, picks the random images of the animation tracks and the random items of a record (see [Math](math.md)).

## The lighter effect groups

### Groups, entries and particles

Next to the record, slot, line and point tree there is a second, lighter kind of effect. Its stepping and drawing live in `src/main/sefRibbon.c`, and its tables are created and filled by `src/main/sefEffectTable.c` (see [sef](sef.md)). It draws **ribbons**: trails of nodes made of keys, drawn as textured strips by a microprogram of the vector unit 1. Sword trails and streaks that follow a moving point are effects of this shape.

The objects are:

- the **group**, one started effect with up to 32 entry ids, a time in thousandths, a rate and two actors,
- the **entry**, one emitter of the group with a start time, an end time (0x2000 for no end), a period and a list of particles. The entry pool `gSefEffectPool` holds 400 records of 0x70 bytes,
- the **particle** or node, which has a life and either curve tracks or a set of keys taken from the key ring,
- the **key ring**: 5000 keys at the start of `gSefEffectTable`, used as a circular buffer by all ribbons.

The table `gSefEffectTable` also holds the 40 group entries at +0x47180, a gate word and counters near +0x494B2.

### Stepping a group

`sefUpdateAllEffectGroups` clears two counters of the table and steps the live groups among the 40 entries. The word called `gate` holds the number of live groups, and the walk stops when that many have been stepped. `sefEffectGroupStep(group)` steps one group:

1. A group with flag 0x200 is only counted: each of its entries is counted for drawing (when flag 0x100 is set) and nothing moves.
2. Compute the frame step from the time scale of the studio camera, as the record loop does, and the group step as that step times the rate of the group. Fill the request key block with the two actors of the group.
3. For each entry:
   - An entry whose end time has passed, which has no end of 0x2000 and no particle left is released.
   - While the time lies between the start and the end time, the entry emits. A period of -1 emits once at the start time and releases the entry when its particles are gone. In studio modes other than 0 it emits once when a whole period has passed since the last emission. In normal play it emits once for every whole period in the time that passed, so that no emission is lost when the step is long.
   - Each particle loses the group step from its life. A dead particle is freed. In a studio mode the rest of the list is dropped with it. A live particle advances its curve object and its three keyframe tracks, or takes new keys with `sefTakeKeys` when it has no curves.
4. Release the group when no entry is left, or advance the group time.

The three tracks of a particle are scalar, vector and shifted keyframe tracks. `sefAdvanceKeyframeTrack`, `sefAdvanceVectorKeyframeTrack` and `sefAdvanceShiftedKeyframeTrack` step them, and `sefEvalKeyframeTrack`, `sefEvalVectorKeyframeInts` and `sefEvalShiftedKeyframeTrack` read them at draw time. A track index of -1 means the track is absent.

```mermaid
flowchart TD
    G["sefEffectGroupStep"] --> F{"flag 0x200?"}
    F -->|yes| CNT["count entries only"]
    F -->|no| S["group step = frame step × rate"]
    S --> E["each entry"]
    E --> END{"ended and empty?"}
    END -->|yes| REL["sefEffectPoolRelease"]
    END -->|no| EMIT["emit by period<br/>sefEffectPoolAddNode"]
    EMIT --> P["each particle: life -= step"]
    P -->|"dead"| FREE["sefEffectNodeRelease"]
    P -->|"alive, curves"| TR["curve object and keyframe tracks"]
    P -->|"alive, keys"| TK["sefTakeKeys"]
    E --> DONE{"no entry left?"}
    DONE -->|yes| GR["sefEffectInstanceRelease"]
    DONE -->|no| T["time += step"]
```

### Hits and requests

`sefWriteEffectRequests` walks the groups whose flags masked by 0xD00 equal 0x900 and writes their requests. `sefAppendVisibleEffectHits` adds the entries of kind 2 with a clip depth to the visible slots `svVisibleSlots` of [sv](sv.md), so that the scene sorter can place them among the models. Both are called from `src/main/sv_get_image_item.c`.

### Drawing a ribbon

`sefRibbonDraw(index, lastResourceType)` draws one ribbon. It is called by the sv draw code for every ribbon of a draw list.

1. A ribbon is drawn in the effect scene pass only when bit 0x10000 of its binding is set, and in the other passes only when it is clear.
2. A light is taken from the actor slot of the ribbon entry when the slot is below 40 and its light is active.
3. Per-key angles are used when the value before the angle list is not 0.
4. `sefBuildDrawPacket` uploads the draw state (below). When the image list of the ribbon differs from the last one drawn, it is loaded with `svLoadImageList` and `svRefMapperPacket`.
5. The transform is the battle matrix for animation kind 256, or for kinds 59 and 60 a matrix built from the quaternion and position of each node.
6. For every node with keys:
   - Reserve packet space for the keys. The age is the duration of the line minus the birth time of the node, and the life fraction is the age divided by the duration, clamped to 0 and 1.
   - The drop is age × (age − 1) × fade × 0.5, a fall that grows with the square of the age.
   - Read the offset vector of the node, scaled by the scale of the light record, the roll angle (degrees to radians) and the alpha.
   - Scroll the texture: u and v are the age times the scroll rates, wrapped to 0 to 1.
   - Write a header of the segment with the alpha, the texture scroll, the node position and the offsets. Without per-key angles, the header also holds the camera matrix turned by the roll angle around z.
   - Write each key: with per-key angles, a camera matrix turned by the roll plus the angle of the key (4 quadwords), then the key point lowered by the drop (and blended by the life fraction when the line interpolates keys), carried through the transform, then a quadword with the width of the key.
   - Every 250 quadwords, close the segment with `sefBuildSegmentPacket` and start a new one. The key index wraps at 5000.

```mermaid
flowchart TD
    A["sefRibbonDraw"] --> B{"binding bit 0x10000<br/>matches the pass?"}
    B -->|no| X["skip"]
    B -->|yes| C["sefBuildDrawPacket<br/>camera, light, alpha"]
    C --> D["load the image list<br/>when it changed"]
    D --> N["each node"]
    N --> H["segment header:<br/>alpha, texture scroll, offsets"]
    H --> K["each key: matrix, point - drop, width"]
    K -->|"250 quadwords"| SP["sefBuildSegmentPacket"]
    SP --> K
    K -->|"last key"| SP2["sefBuildSegmentPacket"]
```

### The VIF packets of a ribbon

The ribbon is drawn by a microprogram on the vector unit 1. The main processor only sends the data. `sefBuildDrawPacket` builds the first part:

1. It sets three words of the upload block `gSefDrawUploadBlock`: a packet word of the object, 5 or 0 for the draw flag, the alpha blend register from `sdvAlphaBlendTable` indexed by the header word of the object, and the frame register of the effect scene or of the plain scene.
2. It sends the 6 quadwords of the upload block to the vector unit memory at address 0 (VIF UNPACK).
3. It reserves 13 quadwords for a draw block. The draw block starts with FLUSH (0x11000000), STCYCL 1,1 (0x1000101) and UNPACK of 10 quadwords to address 6 (0x6C0A0006). It holds the mode (per-key angles or not), the light flag, the texture scale (× 0.005), the camera matrix and two camera vectors, and the light position and colour. The w of the light colour is the average of red, green and blue. Without a light the position is 0 and the colour is 1.
4. It starts the microprogram at the address of `D_1FC0` (MSCAL, 0x14000000 with the address divided by 8).
5. It sends a tail block to address 0x1E (0x6C01001E): a GIF tag for one textured, alpha-blended triangle strip (PRIM 0x54) with nine registers ST, RGBAQ, XYZ2, ST, XYZ2, ST, XYZ2, ST, XYZ2.

Each segment header then goes to address 0x11 and starts the microprogram at `D_2048`, and `sefBuildSegmentPacket` sends the keys of a segment and starts the program at `D_20B8`. The microprogram turns each key into the corners of the strip. Its code is part of the vector unit 1 programs of the game (see [Rendering](../architecture/rendering.md)).

```
VU1 data memory while a ribbon is drawn (quadword addresses)

0x00  upload block (6 qw)      packet word, draw flag, alpha register,
                               frame register
0x06  draw block (10 qw)       mode, light flag, texture scale,
                               camera matrix (4 qw), 2 camera vectors,
                               light position, light colour
0x11  segment header           alpha, u, v, node position, offsets,
                               [roll matrix 4 qw]
0x1E  tail block (1 qw)        GIF tag: tri strip, 9 registers
...   keys of the segment      [matrix 4 qw], point, width
```

### Drawing groups

`sefDrawEffectGroup(key)`, whose parameter is the index of a group, draws the entries of one group. When the flags of the group masked by 0xC00 are 0x400, or 0x800 with draw mode 0, the entries are first sorted by object priority with an insertion sort in the scratchpad. `sefDrawEffectsForKey` draws the groups of one draw key. Both are called from the sv draw code in `src/main/sv_get_image_item.c`.

The file ends with small look-ups used by other parts of the effect system. `sefGetActorSlot(index)` gives one of the 40 actor slots. `sefFindEffectById` finds a group by its id, `sefGetEffectTransform` returns the transform of an effect, and `sdvGetSpecialRecord` gives one of 32 special records of 128 bytes used by [sdv](sdv.md).

## The draw passes

The effect system draws in four passes of the frame. `sefInstallDrawCallbacks` writes their functions into the render state block `gRenderStateBlock` every frame, and `sefResetDrawState` clears them.

| Slot of `gRenderStateBlock` | Function | Pass |
| --- | --- | --- |
| +0x20 | `sefDrawGlowPageSprites` | The effect scene: `svDrawSceneEffects` begins the draw list of the glow pass (selector 2 of the draw tallies, see [sv](sv.md)) with `svEffectSceneFlag` set |
| +0x2C | `sefDrawEffect2D` | The 2D effects: `sefGetCameraPos`, then `svDrawScene2D` begins the draw list of the 2D pass (selector 1) |
| +0x3C | `sefDrawEffect3DCallback` | The 3D effects: `sefDrawEffect3D` calls `svDrawSceneSprites`, which begins the draw list of the 3D pass (selector 0), when the draw-enabled flag is set |
| +0x5C | `sefDrawEffect3DFlagged` | Only when the camera select is 1: sets `sefDraw3DForced` and draws the 3D effects |

The kind is the argument of `svDrawListBegin`. It selects the draw tally word that sizes the packet reserved for the pass, and it is not the number of an image list (see [sv](sv.md)).

These slots lie in the array of final packet callbacks of the render state block (from +0x1C), which `xglRenderFinalPacket` calls one after the other with the frame packet (see [xgl](xgl.md)). When the 3D draw flag or the first 3D draw override is set, `sefInstallDrawCallbacks` also asks the pxy layer for its glow pass with `pxyGlowPendingSet` (see [pxy](pxy.md)). The slot +0x5C is only written when the camera select is 1, so it keeps whatever it held before in the other modes.

A fifth pass is called directly: `xglRenderMove` calls `sefDrawEffectRecords3D` at the start of the render move. When flags 0x40000400 of the game loop state are set it resets the draw state instead. Otherwise, while `sefDrawEnabled` is set, it stores the camera position into `sefCameraMatrix` and calls `svDrawEffectRecords3D`, which sets up the camera and projection matrices, culls the records and draws each of the 44 image lists whose tally word 3 is above 0.

The pass flags are words of the tally block. `sefDraw3DFlag` and `sefDraw2DFlag` hold the pending bit `SEF_DRAW_FLAG_PENDING` (0x04000000), and `sefDrawEnabledFlag` gates the 3D draw. `sefDrawEnabled` starts at 0 and is set to 1 by `sefResetEffectSystem`, so the record pass draws nothing before the first reset.

```mermaid
sequenceDiagram
    participant FU as sefFrameUpdate
    participant RS as gRenderStateBlock
    participant XR as xglRenderMove
    participant SV as sv draw code
    FU->>RS: sefInstallDrawCallbacks
    XR->>SV: sefDrawEffectRecords3D<br/>svDrawEffectRecords3D
    XR->>RS: xglRenderFinalPacket
    RS->>SV: sefDrawGlowPageSprites (kind 2)
    RS->>SV: sefDrawEffect2D (kind 1)
    RS->>SV: sefDrawEffect3DCallback (kind 0)
    RS->>SV: sefDrawEffect3DFlagged
    SV->>SV: sprites, models and ribbons<br/>sefRibbonDraw
```

The sprites and models of the points are turned into packets by the sv layer, which reads the line records, the image packets and the point records described on this page (see [sv](sv.md)).

## Other contents of the files

### The atan table

`src/main/seft.c` also holds `gSrsAtanTable`, 1025 floats with atan(n / 1024) for n from 0 to 1024, and `srsAtan2(x, y)`, a fast two-argument arctangent that reads the table through the uncached mirror of main memory (the address plus 0x20000000). It answers the angle of the vector (x, y) measured from the y axis toward x: 0 along +y, ±π/2 along ±x and π along -y. It divides the smaller of |x| and |y| by the larger, scales the quotient by 1024 to index the table, and then mirrors the angle into the right octant. Outside this page it turns directions into pitch and yaw angles (`src/main/vu0_rotate.c`, `src/main/mmathHermite.c`) and serves a script native in `src/main/find_native_method.c` that takes and returns hundredths and ten-thousandths.

### Small helpers

`sefMemZero` and `sefMemFillWords` (present in both `src/main/seft.c` and `src/main/sefGeometry.c`) fill memory with zero or a word value. `sefVecToIntColor` multiplies a colour by a factor, clamps it to a maximum and converts it to integers. `sefIsVectorNonZero` tests the four lanes of a vector at once.

### Leftover start-up messages

Two functions of `src/main/seft.c` only print a message with `debugLogSourcePosition` and clear a flag. `sefFlushPendingEffectSetup` (line 0x1709 of `"seft.euc.c"`) prints "sefInitEffectCf(void)をymInitTypeEffect(YMINIT_CF_TYPE)に変えてください", which asks the programmer to replace a call of sefInitEffectCf by ymInitTypeEffect(YMINIT_CF_TYPE). `sefFlushPendingEffectTeardown` (line 0x1719) prints "sefDestroyEffectCf(void)をymDestroyEffect(void)に変えてください", which asks for ymDestroyEffect instead of sefDestroyEffectCf. The flags `sefSetupPending` and `sefTeardownPending` start at 1, so each message appears once. Nothing in this build calls the two functions.

## Related pages

- [sef, the visual effect system](sef.md): effect files, scripts, records and requests
- [sdv](sdv.md): the sequences that run beside each record and the special records
- [sv](sv.md): the draw lists, the image lists and the sprite and model packets
- [Math](math.md): the vector, matrix, Hermite and random functions
- [xgl](xgl.md): the render state block and the frame packet
- [Rendering](../architecture/rendering.md): the vector unit 1 programs and the frame
