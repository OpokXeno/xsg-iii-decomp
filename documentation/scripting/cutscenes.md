# Cutscenes, movies and narrated events

Xenosaga Episode III tells most of its story in real-time cutscenes. The game calls them events. An event is a file in the `evt` directory of the disc, `NAME.xev`, with a companion resource pack `NAME.xep`. The event file is a stream of time slices called clusters. Each cluster holds, for a span of frames, the animated values of the camera, the lights, the characters, the effects, the screen filters, the wind and the collision helpers. The player reads the clusters from the disc while the event runs, keeps four of them in memory at a time and plays them against an ADX voice and music track, so the pictures stay in step with the sound.

The same group of files also plays the pre-rendered movies (Sofdec `.sfd` files in `mov`, with their own caption scripts), draws the captions of both kinds of scene, and runs the narrated picture shows that the database screen offers as summaries of the earlier episodes. A small IPU movie decoder, the game over screen, the intermission picture, the disc change screen and the synopsis viewer live in these files too, and are covered briefly at the end.

The event player is driven by the script VM. The script native `event` plays an event by name, the native `mpeg2` plays a movie, and the scene loader preloads the resource pack of the next event while the map is still loading. The page follows an event from the native call to its last frame, then turns to movies, captions and the narrated events.

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/main/EventViewer.c` | The in-game event player: the run loop behind the native `event`, the boot of an event (buffers, heap, resources, sound), pause and quit, the frame pacing against the audio, the letterbox window, the developer HUD and the developer file menu |
| `src/main/XenoActorEvent.c` | The cluster interpreter: opening the `.xev`, reading the header and the clusters through the ring, the frame step that applies camera, lights, actors, render globals, screen filters, wind, collision and cuts, the audio sync, the matrix tables and the status words |
| `src/main/XenoActorEvent_Effect.c` | Event effects: loading the `.esd` effect files, registering them, spawning effects from the effect records of each cluster and pushing their animated values every frame |
| `src/main/XenoActorEvent_ReadItem.c` | The resources of an event: the LZSS-packed `.xep` pack and its record kinds, the alternate costume table, and the developer loaders that read the same resources as loose files |
| `src/main/eventClusterRecords.c` | Record walkers for the element lists of a cluster, the reset of the event descriptor, the mode word setters and the actor registration |
| `src/main/game_movie.c` | Movie playback with captions, the caption script parser (text and `mono` formats), the caption drawer, plus the game over screen, the intermission picture, the disc change screen and the synopsis viewer |
| `src/main/moviePlayer.c` | The thin layer over the CRI Sofdec player: creation parameters, starting a file by sector address, fetching decoded frames and building the GS upload chain |
| `src/main/xgl_1.c` | An IPU decoder for small in-memory movies, the GS upload chain it uses, and the memory card initialisation `xglMcInitial` |
| `src/main/NarrEv.c` | Narrated events: script-driven picture shows with text and an ADX narration, used by the database screen for the summaries of the earlier episodes |

The headers `include/main/XenoActorEvent.h`, `include/main/moviePlayer.h` and `include/main/game_movie.h` declare the shared parts. The actor objects that an event moves are described on the [actors page](../libraries/actors.md). The effect system is on the [effects page](../libraries/sef.md), the screen filters on the [screen effects page](../libraries/screen-effects.md), and wind, collision and motion on the [animation page](../libraries/animation.md).

## Names in these files

The files use names that do not say what the code does, and a reader who searches the source needs both. The ones that matter most on this page are listed here once.

| Name in the source | What it is |
| --- | --- |
| `gEventDesc`, `gEventDescLoadFile`, `gEventDescLoadCd` | Views of `gXevDesc`, one static block, the event descriptor. Assert texts name it `sXevDesc`. |
| `XenoActorEvent_ReadItem.c`, "items" | The resources of an event: models, textures, effect files. |
| `xenoActorEventGetStatusNNN` readers | Readers of descriptor fields, mostly counters shown by the developer HUD. |

## Where events come from

An event is always played by `eventViewerRunEvent(name)` in `src/main/EventViewer.c`. Two callers reach it, the script native and a developer menu, and a preparation step of the scene loader comes before the first.

The first caller is the script native `event`. The native table in `src/main/sbRuntimeNatives.c` binds the name `"event"` to `scriptEventPlay` with one argument. That function, in `src/main/scriptCommandNatives.c`, refuses a call with two or more arguments, checks that the argument has the string tag (type 2), reads the text of the keyed entry, ORs bit 0x1 into the mode word with `xevAddModeBits(1)` and calls `eventViewerRunEvent` with the text. The native returns 1 when the event is over, so the script continues on the next instruction. The VM and its natives are described on the [script VM page](sb-vm.md) and the [natives page](natives.md).

The preparation happens before the native runs. When the scene loader of `src/main/gameScene.c` finds a scene whose state is 4 (an event scene), `gameSetupSceneNatives` sets the mode word to 1 with `xevSetMode(1)`, calls `eventViewerResetStart` with the event name kept at +0x5E4 of the scene block, and then `eventViewerCdPoll`. The reset opens the event file name (see [Opening the event](#opening-the-event)) and `eventViewerCdPoll` loads the whole `.xep` resource pack into memory and sets mode bit 0x8 to record that the pack is in. When the script later calls the native `event` with the same name, the resources are already there and only the cluster stream has to be read. The scene side is described on the [events page](events.md).

The second caller is the developer file menu `eventViewerFileMenu`, which lists the file `evt\.flist` and plays any event of the list. It sets its own mode word and is described in [Developer tools](#developer-tools).

`eventViewerRunEvent` guards the first path against a mismatch. Unless mode bit 0x10 is set, the name passed by the script must be equal to buffer C of the descriptor, the bare event name stored by the last `eventViewerResetStart`. When the two differ, the function calls `exit(1)`. In normal play the scene loader prepares the event that the script then plays, so the check is expected to hold.

The script natives `openingNarr` (`sbNativeAlwaysSucceed`, which does nothing and returns 1) and `mpeg2` (a movie, see [Movies](#movies)) sit next to `event` in the same table. The native `dynamaki` (`sbNativeModelsTimeoutSet`) works with the cut handling of events and is mentioned in [Cuts](#cuts).

The diagram shows the three paths and the work done before the run loop starts.

```mermaid
flowchart TD
    A["Scene loader<br/>gameSetupSceneNatives<br/>scene state 4"] --> B["xevSetMode(1)"]
    B --> C["eventViewerResetStart(name)<br/>open evt\NAME.xev"]
    C --> D["eventViewerCdPoll<br/>load NAME.xep, set mode bit 0x8"]
    E["Script native event<br/>scriptEventPlay"] --> F["xevAddModeBits(1)"]
    F --> G["eventViewerRunEvent(name)"]
    H["Developer menu<br/>eventViewerFileMenu"] --> I["xevSetMode<br/>0x32, 0x13 or 0x12"]
    I --> J["eventViewerResetStart + eventViewerCdPoll"]
    J --> G
    D -.->|"later, same name"| E
    G --> K{"mode bit 0x10 set<br/>or name equals buffer C?"}
    K -->|no| L["exit(1)"]
    K -->|yes| M["eventViewerInit<br/>eventViewerBoot<br/>run loop"]
```

## Opening the event

`eventViewerResetStart(name)` runs `eventViewerReset` and then `xenoActorEventOpenFile(name)`.

`eventViewerReset` prepares the player for a new event. It loads font set 0, waits until no disc request is pending, sets the top of the letterbox window to 0x37 (55 lines), resets the screen-filter timings with `gifStateResetTimings`, resets the actor pool with `XenoActorPoolInitDefault`, calls `xevResetGameMode` (which sets mode bit 0x1, points the effect loader at its default path and resets the whole descriptor, see [The event descriptor](#the-event-descriptor)) and clears the pause state and the resource pointer `gEventBlock`.

`xenoActorEventOpenFile` builds the three name buffers of the descriptor from the name it receives. Any extension in the name is dropped first.

1. Buffer C (+0x1890) receives the bare name, for example `NAME`.
2. Buffer A (+0x1810) receives `evt\NAME.xev`, the path of the cluster stream.
3. Buffer B (+0x1850) receives a copy of buffer A whose last character is replaced by `p`, which gives `evt\NAME.xep`, the path of the resource pack.

The function then sets the state word (+0x3F1C) to 1, clears the read offset, the frame within the cluster, the global frame and both ring indexes, and marks the cached pack size (+0x415C) and the cached file size as unknown with -1.

The ADX track of the event is derived from buffer A as well. `xenoActorPlayAdxSound` in `src/main/xenoActorAdxSound.c` cuts the text at its first dot and formats `snd/adx/%s.adx`, which gives `snd/adx/evt\NAME.adx`. An event without such a file plays without a track and without audio sync.

## The event descriptor

All state of the event player lives in one static block that starts at `gXevDesc` (0x3E7300). Assert texts in `src/main/XenoActorEvent.c` refer to it as `sXevDesc` (for example `"sXevDesc.pCluster"`). The source reaches it through many overlapping structure views with different names, so the table below gives the layout by offset. It covers what the code reads and writes, and leaves out the bytes no code touches.

| Offset | Size | Contents |
| --- | --- | --- |
| +0x0000 | 0x1800 | Header buffer. `xenoActorEventPrefetchBlock` reads the first 0x1800 bytes of the `.xev` file here. |
| +0x1800 | 4 × 4 | `ringEntry[4]`, the addresses of the four cluster buffers |
| +0x1810 | 0x40 | Buffer A, `evt\NAME.xev` (`gXenoActorBufferA`, 0x3E8B10) |
| +0x1850 | 0x40 | Buffer B, `evt\NAME.xep` (`gXenoActorBufferB`, 0x3E8B50) |
| +0x1890 | 0x40 | Buffer C, the bare event name (`gXenoActorBufferC`, 0x3E8B90) |
| +0x18D0 | 4 | Pointer to the header buffer, set by the prefetch (`gXenoCurrentActorRange`) |
| +0x18D4 | 4 | Pointer to the current cluster (`gXenoCurrentActorRecord`) |
| +0x18D8 | 4 × 128 | Registered actors, the handles that `eventActorRegister` appended |
| +0x1B00 | 64 × 0x90 | `gXenoActorEffectRecords`, the effect groups (see [Effects](#effects)) |
| +0x3F00 | 4 | Ring read index, the buffer the next disc read fills |
| +0x3F04 | 4 | Ring entry index, the buffer of the current cluster |
| +0x3F08 | 4 | Read stage of the slot reader: 0 idle, 1 reading, 2 start the next read |
| +0x3F0C | 4 | Number of registered actors. The frame step does nothing while it is 0. |
| +0x3F10 | 4 | Bytes of resources loaded so far |
| +0x3F14 | 4 | Number of resource items the header announces |
| +0x3F18 | 4 | Read offset in the `.xev` file |
| +0x3F1C | 4 | State word, 1 after opening, incremented at every cluster change |
| +0x3F20 | 4 | Frame within the current cluster |
| +0x3F24 | 4 | Global event frame (shown as FRAME by the HUD) |
| +0x3F28 | 4 | Address of the cut count in the header |
| +0x3F2C | 4 | Address of the cut frame list in the header |
| +0x3F30 | 4 | Extra-update counter of the current second |
| +0x3F34 | 4 | Latched value of +0x3F30, taken every 30 frames |
| +0x3F38 | 4 | Running count of extra updates |
| +0x3F3C | 4 | Bytes of character models loaded |
| +0x3F40 | 4 | Bytes of `.pxy`/`.txy` models and textures loaded |
| +0x3F44 | 4 | Bytes of effect files loaded |
| +0x3F48 | 4 | Payload size of the unpacked `.xep` |
| +0x3F4C | 4 | Mode word (`gXevMode`) |
| +0x3F50 | 4 | Frame status word (`gXevFrameStatus`) |
| +0x3F54 | 4 × 128 | `gXenoActorMatrixTable`, one matrix table pointer per resource source |
| +0x4154 | 4 | Stream cursor of the pack reader |
| +0x415C | 4 | Cached size of the `.xep` file, -1 when unknown |

`eventDescReset` in `src/main/eventClusterRecords.c` clears this block between events. It reinitialises the ring counters with `xglCdInitReadRing`, clears the cluster pointers, the actor count, the load counters, the 128 actor handles and the matrix table pointers, resets the effects with `xevResetEffectsOnReset` and finally resets the event light state with `xenoActorLightStateInit`.

The block layout as a picture, with the four ring buffers that live outside it:

```
gXevDesc 0x3E7300
+0x0000  +--------------------------------------+
         | .xev header (0x1800 bytes)           |
         |   +0x000C/+0x0010 event frame range  |
         |   +0x0014 wrap size of the stream    |
         |   +0x0050 resource list              |
         |   +0x1000 cut count                  |
         |   +0x1004 cut frames                 |
+0x1800  +--------------------------------------+
         | ringEntry[4] ---------------------------> 0x980000 0x9C0000
         | name buffers A, B, C                 |    0xA00000 0xA40000
+0x18D0  | header pointer, cluster pointer      |    (4 x 256 KB)
+0x18D8  | 128 registered actor handles         |
+0x1B00  | 64 effect groups x 0x90              |
+0x3F00  | ring indexes, counters, frames       |
+0x3F4C  | mode word | frame status word        |
+0x3F54  | 128 matrix table pointers            |
+0x4154  | pack cursor, cached sizes            |
         +--------------------------------------+
```

### The mode word

The mode word at +0x3F4C says how the event is to be played. It is set once before the event and read everywhere.

| Bit | Set by | Meaning |
| --- | --- | --- |
| 0x1 | `xevSetMode(1)` in the scene loader, `xevAddModeBits(1)` in the native, `xevResetGameMode` | Game mode. The resources come from the packed `.xep`. |
| 0x2 | Developer menu | Loop the event at its end instead of returning |
| 0x4 | `xenoActorPlayAdxSound` | An ADX track is playing. The frame counter follows the audio. |
| 0x8 | `eventViewerCdPoll` | The `.xep` pack is already in memory |
| 0x10 | Developer menu | Skip the name check of `eventViewerRunEvent`, and load the resources at boot without waiting for a preload |
| 0x20 | Developer menu | Load the resources as loose files from the disc instead of the pack |

The developer menu writes 0x32 when the pressed buttons include SQUARE (0x80), 0x13 when the held buttons include L2 (0x1), and 0x12 otherwise. The game itself only ever sets 0x1, and bit 0x4 when a track exists.

### The frame status word

The frame status word at +0x3F50 is cleared at the start of every frame step and collects what happened during the step. The run loop and the HUD read it afterwards.

| Bit | Meaning |
| --- | --- |
| 0x1 | Event lights are active this frame (the HUD shows `LIGHT EVENT`, otherwise `LIGHT CF`) |
| 0x2 | The event has reached its last cluster |
| 0x4 | Fast step: the frame advanced by 6 instead of 1. It also clears the audio sync bit 0x4 of the mode word. |
| 0x8 | Drop the texture maps of the models (`pxySetTranslucentFirstAll`) after the step |
| 0x10 | Keep the default model flag. When clear, `pxyEnableFlag8` runs after the step. |
| 0x40 | The audio is ahead of the picture. The run loop adds an update. |
| 0x80 | The audio is behind the picture by more than 2 frames. The frame did not advance. |
| 0x100 | The frame advanced |

Bits 0x8 and 0x10 are set from the render globals of the cluster (see [Render globals](#render-globals)). Bit 0x4 has no writer in the files of this page.

## The event file

An event file `evt\NAME.xev` has two parts: a header of 0x1800 bytes and a stream of clusters that starts right after it, at file offset 0x1800.

### The header

`xenoActorEventPrefetchBlock` reads the header once, into the first 0x1800 bytes of the descriptor. It then points +0x3F28 at header +0x1000 (the cut count) and +0x3F2C at header +0x1004 (the cut frames), and stores the header address at +0x18D0. The fields the code uses are these.

| Offset | Type | Meaning |
| --- | --- | --- |
| +0x08 | s32 | Number of clusters. Not read by the code |
| +0x0C | s32 | First frame of the event range. It is 0 in all 71 event files of the discs |
| +0x10 | s32 | End of the event range. The event is over when the global event frame reaches `end - first - 1`. `xenoActorEventGetCurrentRangeLength` returns `end - first`. |
| +0x14 | u32 | Size of the cluster stream. The ring reader wraps back to file offset 0x1800 when it reaches 0x1800 plus this size. |
| +0x50 | list | The resource list: a count, 12 unused bytes, then one entry per resource from +0x60. Each entry is 0x24 bytes: a 0x20-byte file name followed by a 32-bit count, the number of actors that share the resource. |
| +0x1000 | u32 | Number of cuts |
| +0x1004 | u32[] | The frames at which a new cut starts (see [Cuts](#cuts)) |

The rest of the header is not read by the code of these files.

### Clusters

A cluster is a 0xB0-byte header followed by its data. The size of the data is in the cluster header at +0x0C, so a whole cluster takes `0xB0 + dataSize` bytes. The header gives the frame span of the cluster and, for each kind of element, the number of records and the offset of the first one. The offsets are relative to the cluster start.

| Count | First record | Record size | Variable part size at | Elements |
| --- | --- | --- | --- | --- |
| +0x10 | +0x14 | 0x20 | +0x10 | Camera |
| +0x18 | +0x1C | 0x80 | +0x1C | Motion links of actors |
| +0x20 | +0x24 | 0x118 | +0x54 | Lights |
| +0x30 | +0x34 | 0x60 | +0x14 | Effects |
| +0x38 | +0x3C | 0x60 | +0x10 | Actor placements |
| +0x40 | +0x44 | 0x60 | +0x10 | Render globals |
| +0x48 | +0x4C | 0xD4 | +0x90 | Screen filters |
| +0x50 | +0x54 | 0x90 | +0x50 | Wind |
| +0x58 | +0x5C | 0x150 | +0x110 | Collision helpers |

The other cluster header fields used by the code are +0x04 and +0x08, the first and last frame of the cluster. The last frame belongs to the cluster, so it holds `+0x08 - +0x04 + 1` frames, 30 in most clusters. Each record of a cluster starts with a tag of four letters: `ECAM` (camera), `ECHR` (character pose), `ELGT` (lights), `EEFF` (effects), `EMAP` (set placement), `ERGL` (render settings), `EPEF` (screen filters) and `ECOL` (collision). The byte layout of the event files and of every record is on [Skeletons and motion](../formats/skeletons-and-motion.md).

Every record has a fixed part and a variable part. The fixed part holds the identity of the element (which actor, which light, which effect), and the variable part holds the animated values, a block of keyed tracks that `tiMotionReadAnimatedValues` evaluates at the frame within the cluster. To reach record n the code starts at the first record and adds, n times, the fixed size plus the variable size of the record it passes. `src/main/eventClusterRecords.c` holds one such walker per record size: `eventRecordAt144` (0x90), `xenoActorEntryAt336` (0x150), `actorRecordsEnd` (0xD4), `xenoActorEntryAt96` (0x60), `tiSlotTableEnd` (0x20) and the two counted forms `xenoActorCountedEntryAt96` and `xenoActorCountedEntryAt128`, which return 0 for an index past the count. The track format and the evaluation belong to the [animation page](../libraries/animation.md) and the format page for [skeletons and motion](../formats/skeletons-and-motion.md).

Because a cluster carries every element that is visible during its span, a cluster can be played without knowing the ones before it. The player only ever holds the current cluster and the ones read ahead.

### The cluster ring

The clusters are read from the disc while the event plays. `eventViewerBoot` registers four buffers with `xglCdSetReadBuffers(0x980000, 0x9C0000, 0xA00000, 0xA40000)`, each 256 KB, so a cluster can be at most 256 KB. `src/main/xglCdReadRing.c` keeps them filled.

1. `xenoActorEventReadNextChunk` makes the first read during the boot. It moves the read offset to 0x1800, reads 0x800 bytes there into the ring buffer of the read index to learn the cluster size, makes the buffer of the entry index the current cluster, and reads the whole cluster, `dataSize + 0xB0` bytes. The read offset moves past it.
2. Every frame, `xglCdPollRead` looks at the buffer after the one being read. When it is not the buffer of the current cluster and no disc request is pending, it asks for the next read by setting the read stage to 2.
3. `xglCdServiceSlotRead` drives the stages. Stage 2 moves the read index to the next buffer (modulo 4), reads 0x800 bytes of the next cluster into it and sets stage 1. In stage 1, once the disc is idle, it reads the full cluster at the same offset, moves the read offset past it and returns to stage 0. When the offset reaches the end of the stream (0x1800 plus header +0x14), it wraps back to 0x1800.
4. `xenoActorEventAdvanceRing` moves to the next cluster when the frame within the cluster has passed the cluster span. It takes back from the global frame (+0x3F24) the frames that overshot the cluster span, so that the new cluster starts on its first frame, clears the frame within the cluster, moves the entry index (modulo 4) and increments the state word. If the new entry index is the buffer still being read, it waits for the disc and finishes the pending read first. The new buffer becomes the current cluster, and when the global frame has reached the end of the event range, bit 0x2 of the frame status word is set.

The ring always reads ahead of the current cluster. A cluster in the buffer of the entry index is never overwritten, because the reader stops when the next buffer is the current one.

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Queued: xglCdPollRead<br/>next buffer is free
    Queued --> HeadRead: xglCdServiceSlotRead<br/>stage 2, read 0x800 bytes
    HeadRead --> Idle: disc idle<br/>read dataSize + 0xB0 bytes<br/>advance offset, wrap at stream end
    Idle --> Idle: next buffer holds<br/>the current cluster
```

The next diagram shows the four buffers during play. The current cluster is played from the entry index while the reader fills the buffers after it.

```mermaid
flowchart LR
    subgraph ring["Four cluster buffers"]
        B0["0x980000"] --> B1["0x9C0000"] --> B2["0xA00000"] --> B3["0xA40000"] --> B0
    end
    E["Entry index<br/>current cluster"] --> B1
    R["Read index<br/>disc reads"] --> B3
    D[".xev on disc<br/>0x1800 + clusters"] -->|"0x800 head<br/>then whole cluster"| R
```

## Event resources

Every model, texture and effect file an event needs is named in the resource list of the header. In the game they come from one file, the pack `evt\NAME.xep`. `src/main/XenoActorEvent_ReadItem.c` reads the pack, unpacks it and turns its records into registered actors and effects. The same file also holds developer loaders that take the resources as loose files, from the disc or from a host machine.

### Memory for the event

`xenoActorEventAllocStreamPool(size)` in `src/main/EventViewer.c` finds one block for the whole event. It records the requested size in `gEventHeapSize` and takes the largest free block of the memory pool if that is big enough. If not, it releases pool blocks by tag until the largest free block fits. The tags come from a table of nine patterns, `0xCF010000`, `0xCF010001`, `0xCF010100`, `0xCF010101`, `0xCF010102`, `0xCF010200`, `0xCF010210`, `0xCF010220` and `0xCF010300` (the three ending in 0, 10 and 20 with a mask of `0xFFFFFFF0`), released from the last to the first. If nothing fits after the last release, it stops with the assert `"nTop!=0 || !\"メモリがたりないくさい\""` ("looks like we are short on memory"). The pool and its tags are described on the [memory page](../architecture/memory.md).

The block is laid out the same way in every mode.

```
event block (gEventBlock)
+0x00000  +---------------------------------+
          | event captions (evt/<lang>/...) |  captionLoadFile
          +---------------------------------+
          | actor heap                      |  XenoActorInitHeap, rest of 0x80000
+0x80000  +---------------------------------+
          | unpacked .xep payload           |  streamCursor
          |   count, 0x14-byte records      |
          |   model, texture, effect data   |
          +---------------------------------+
          | (first packed chunk read here,  |
          |  at the end of the 12 MB block) |
+0xC00000 +---------------------------------+
```

### Reading and unpacking the pack

`eventViewerCdPoll` calls `xevResourceStreamLoad` when mode bit 0x1 is set, mode bit 0x8 is still clear and the pack exists. The load works like this.

1. It asks `xenoActorEventAllocStreamPool` for 12 MB (0xC00000). Failure stops with the assert `"pTop"`.
2. It reads the first part of the pack, at most 4 MB, rounded up to 2048 bytes, into the end of the block. Word 1 of the pack header is the unpacked payload size, which goes to +0x3F48 of the descriptor.
3. If the payload plus 0x80000 does not fit in 12 MB, the block is freed and a larger one is requested.
4. Unpacking writes from +0x80000 of the block. The input starts 16 bytes into the file, after the header. The packed chunk sits at the end of the block and the output grows from near its start, so the packed and the unpacked data share one block.
5. The rest of the file is read in 1 MB pieces into 0x980000, the area the cluster ring uses later, and unpacked piece by piece. The unpacker keeps its state between pieces, so a back reference may cross a piece boundary.

The compression is a byte-oriented LZSS, implemented by `xevResourceLzssUnpack`.

| Element | Meaning |
| --- | --- |
| Flag byte | Eight flags, read from the top bit down. Each flag describes the next item. |
| Flag set | A literal: one byte copied to the output |
| Flag clear | A back reference of three bytes: a length byte L, then a 16-bit distance D stored low byte first. The unpacker copies `L + 1` bytes from `D + 1` bytes back in the output. |
| Length byte 0 | End of the stream |

The unpacker stops when the announced payload size has been produced.

### Records of the pack

`xevResourceIndexResolve` walks the unpacked payload. It begins with a record count that must equal the count of the header resource list, otherwise it stops with `"アイテム数が一致しません"` ("the item count does not match"). The assert `"not read"` fires when the pack was never loaded. Each record is 0x14 bytes: a kind word and four offsets relative to the payload start. The n-th record belongs to the n-th entry of the header resource list, whose count word says how many actors share the resource.

| Kind | Meaning |
| --- | --- |
| 0 | Invalid. Stops with `"不正なコンバートが行われました"` ("an invalid conversion was performed"). |
| 1 | An actor resource. For each of the count actors, `eventActorRegister` allocates an actor, its four resource links are set to the payload start plus the four offsets (0 gives no link), and `XenoActorRebuildBuffers` prepares it. |
| 2 | A character model. Same as kind 1, unless the costume swap below replaces it. |
| 3 | An effect file, registered by `xenoActorEventRegisterEffect` (see [Effects](#effects)) |
| 4 | Nothing to do |
| other | Stops with `"パッキングデータが壊れています"` ("the packed data is broken") |

After the records, `xenoActorMatrixTableLoad` runs for each resource source. It allocates a matrix block for source n the first time and copies the matrices of the actor's sub-pack into it, so that `gXenoActorMatrixTable` keeps one set per source. `xenoActorMatrixTableStore` copies them back.

The four links of an actor are the four resource kinds an actor can use. The developer host loader below fills them from `.pxy`, `.txy`, `.xhr` and `.epf` files, which shows what they are: the model, its textures, its skeleton and its effect points. The [actors page](../libraries/actors.md) describes the actor object and the [model format page](../formats/models-and-textures.md) the files.

### Costume swap

A kind 2 record can be replaced by another model when bit `0x01000000` of the game loop flags is set (`LOOP_FLAG_RANDOM_ROLL` in `include/main/gameLoop.h`). The only writer of this bit is `gameStartRequestedMap` in `src/main/gameScene.c`, which sets it when the map request it receives has bit 0x1. That request is filled by the Data mode of the title screen in `src/main/dataMode.c` (`memoryCodeStartReplay`) when its Memory Code starts a scene replay, from an option flag of its own state (the swimsuit mode). So the swap is a feature of scenes replayed from the Memory Code, described on [The Memory Code](../game/database-viewer.md#the-memory-code).

The table `itemSourceExtensions` lists 29 model paths. The first one that occurs in the resource name selects a replacement group and a condition kind. If `itemHeldOrWornTest(kind)` in `src/main/gameLoopRuntime.c` agrees and the replacement file exists, the replacement `.chr` file is read from the disc into 0x980000 and copied over the record's model data, and its actors are registered from it with `itemLinksLoadFromChr`. Kinds 1 to 9 pass when item `0x40 + kind` of category 2 is in the inventory or worn by a character, and kind 10 passes when item 0x31 of category 8 is in the inventory. When the condition passes but the replacement file is missing, the record registers no actors at all.

| Models replaced (all in `mdl/chr/pc/`) | Replacement | Condition |
| --- | --- | --- |
| `C3chaos00` / `C3chaosH00` | `C3chaos01` / `C3chaosH01` | kind 6, item 0x46 |
| `C3jin00` / `C3jinH00` | `C3jin02` / `C3jinH02` | kind 2, item 0x42 |
| `C3jr00` / `C3jrH00` | `C3jr02` / `C3jrH02` | kind 7, item 0x47 |
| `C3kosmos00`, `C3kosmos04` | `C3kosmos07` | kind 5, item 0x45 |
| `C3kosmosH00`, `C3kosmosH01`, `C3kosmosH04`, `C3kosmosH05` | `C3kosmosH07` | kind 5, item 0x45 |
| `C3momo00` / `C3momoH00` | `C3momo01` / `C3momoH01` | kind 3, item 0x43 |
| `C3shion00`, `C3shion03`, `C3shion05` | `C3shion06` | kind 1, item 0x41 |
| `C3shionH00`, `C3shionH03`, `C3shionH05` | `C3shionH06` | kind 1, item 0x41 |
| `C3ziggy00` / `C3ziggyH00` | `C3ziggy01` / `C3ziggyH01` | kind 4, item 0x44 |
| `C3allen00`, `C3allen01`, `C3allen02` | `C3allen03` | kind 10, item 0x31 of category 8 |
| `C3allenH00`, `C3allenH02` | `C3allenH03` | kind 10, item 0x31 of category 8 |
| `C3kosmos01`, `C3kosmos05` | `C3kosmos18` | kind 5, item 0x45 |

Each party member has one costume item, and Allen's depends on a different item category. Public guides describe swimsuit costumes for the party that also appear in replayed scenes, which fits this table, but the item names themselves are not in this code. The `H` models are a second form of each character model whose role is not shown here. Item categories and equipment are described on the [party page](../game/party-and-growth.md).

The diagram follows one pack record from the payload to its actors.

```mermaid
flowchart TD
    A["Record n of the payload<br/>kind + 4 offsets"] --> B{"kind"}
    B -->|0| X1["assert: invalid conversion"]
    B -->|"5 and up"| X2["assert: packed data broken"]
    B -->|4| N["nothing"]
    B -->|3| E["xenoActorEventRegisterEffect"]
    B -->|1| L["register count actors<br/>links = payload + offsets"]
    B -->|2| C{"loop flag 0x01000000<br/>and name in costume table?"}
    C -->|no| L
    C -->|yes| R{"itemHeldOrWornTest(kind)<br/>item held or worn?"}
    R -->|no| L
    R -->|yes| F{"replacement .chr<br/>exists?"}
    F -->|no| S["record skipped"]
    F -->|yes| G["read .chr into 0x980000<br/>copy over the model data<br/>itemLinksLoadFromChr"]
    L --> M["XenoActorRebuildBuffers"]
    G --> M
```

### Developer loaders

The developer menu can play an event from loose files instead of the pack. `xenoActorEventReadDispatch` picks the loader from the mode word: mode bit 0x20 or a clear bit 0x1 selects `xevResourceListLoad`, and bit 0x1 alone selects the pack resolver above. `xevResourceListLoad` goes through the header resource list itself.

- Names starting with `CM_` or `PS2` are skipped.
- Names of the form `?e???_*` whose first letter is `e`, `c` or `p` are effect files. With mode bit 0x20 they are read from the disc by `xenoActorEventLoadEffectCd`, otherwise from the host by `xenoActorEventLoadEffectFile`.
- Other names are read from the disc by `xevResourceFileLoad` when mode bit 0x20 is set. A name that contains `E3_` or whose file part has `_B0` at its fourth character loads a `.pxy` model and a `.txy` texture file. A path that contains `mdl/wpn` loads a `.wpn` weapon file. Everything else loads a `.chr` character file. The bytes are counted in the model or the character counters of the descriptor.
- Without bit 0x20 the name is appended to `host0:/home/xeno/work/EV_EP3/VCD/` and `xevResourceLoadLinked` reads the `.pxy`, `.txy`, `.xhr` and `.epf` files from the developer's host machine, with asserts such as `"rsrc[XAct_Rsrc_MDL] != NULL"`.

In both cases, every loaded resource registers its actors, and `xenoActorMatrixTableLoad` runs for each source at the end. The `host0:` paths cannot work on a retail console.

## Running an event

### Initialisation and boot

Once the name check has passed, `eventViewerRunEvent` calls `eventViewerInit` and `eventViewerBoot`, then enters its loop.

`eventViewerInit` prepares the renderer and the effect system for an event.

1. `xglRenderScaledModeSet(0)` leaves the movie state of the renderer.
2. The frame callback of the state exchange becomes `eventViewerFrameCallback` (see [Captions of events](#captions-of-events)).
3. `gifStateResetTimings` resets the timings of the screen filters.
4. `sefResetEffectWorld` and `sefResetEffectSystem` clear every effect, and `sefSetSceneMode(2)` puts the effect system in its event mode.
5. Sound slot 1, the slot of the event track, gets the full volume 0x7F.

`eventViewerBoot` then builds the event in memory.

1. It releases all actors, reinitialises the actor pool and the studio, selects studio 0, sets up the main camera, puts camera 2 in state 1 and binds it to pad port 1. The studio and the cameras are described on the [xgl page](../libraries/xgl.md).
2. It registers the four cluster buffers with `xglCdSetReadBuffers`.
3. In game mode (mode bit 0x1 set and bit 0x10 clear) it calls `eventViewerCdPoll`, which loads the pack if the scene loader has not done it yet, waits for the disc, reads the header with `xenoActorEventPrefetchBlock` and, if the pack size is known, loads the event captions with `captionLoadFile(block, "evt/", name)` at the start of the event block, starts the actor heap after them with `XenoActorInitHeap` (the rest of the first 0x80000 bytes) and resolves the pack with `xenoActorEventReadDispatch`.
4. In the developer modes (bit 0x10 set or bit 0x1 clear) it reads the header first, takes the whole event heap with `xenoActorEventAllocStreamPool(gEventHeapSize - 0xFF)` (assert `"g_pEvAddrTop!=0"`), loads the captions, starts the actor heap and loads the loose resources the same way.
5. `xenoActorEventReadNextChunk` reads the first cluster.
6. `xenoActorPlayAdxSound` starts the event track. When `snd/adx/evt\NAME.adx` exists, it sets mode bit 0x4, starts the track paused in slot 1 with `soundSlotStartNumbered`, waits until the slot reports status 3 (the stream is ready), and unpauses it. The sound slots are described on the [audio page](../architecture/audio.md).
7. It waits until no disc request is pending.

The sequence diagram puts the boot of a game-mode event in order.

```mermaid
sequenceDiagram
    participant RE as eventViewerRunEvent
    participant B as eventViewerBoot
    participant P as Pack loader
    participant D as Disc
    participant S as Sound slot 1
    RE->>B: eventViewerInit, then boot
    B->>B: reset actors, studio, camera 2
    B->>B: xglCdSetReadBuffers(4 buffers)
    B->>P: eventViewerCdPoll
    P->>D: read NAME.xep (if not preloaded)
    D-->>P: packed chunks, unpacked at +0x80000
    B->>D: header, first 0x1800 bytes of NAME.xev
    B->>B: captions, actor heap, pack records
    B->>D: first cluster (0x800 head, then whole)
    B->>S: snd/adx/evt\NAME.adx, wait status 3
    S-->>B: track running, mode bit 0x4
    B-->>RE: enter the run loop
```

### The run loop

The loop of `eventViewerRunEvent` runs once per displayed picture and does the same steps every time.

1. If the held buttons are L1, R1 and SELECT and START is pressed (the soft reset combination 0x0800010C), it sets the soft reset bit with `gameAbortRequest` and leaves.
2. While the event is paused and TRIANGLE (0x10) is pressed, it restores the game clock with `xglClockShiftStartTime`, plays sound 2 and leaves. This is how the player skips a scene.
3. `eventViewerRender` clears the frame, switches the state exchange on or off (on during normal play) and sets the window of the active camera to the letterbox: x 0 to 512, y from the window top (0x37) to the window top plus 0x140, that is 320 lines of picture.
4. `eventViewerNoop` does nothing.
5. `eventViewerPauseToggle` handles START (see [Pause, skip and end](#pause-skip-and-end)).
6. `eventViewerFrameStep` runs one or more frame steps of the event (see [Frame pacing](#frame-pacing)).
7. `XenoActorDoit` and `XenoActorDisp` update and draw every actor, see the [actors page](../libraries/actors.md).
8. `sefFrameUpdate` advances the effects, unless the pause flag is set.
9. `xglSleep` ends the picture and waits for the next one.
10. `eventViewerIsFinished` tests the end bit and leaves when the event is over.

After the loop, `eventViewerStop` undoes everything the event changed. It waits for the disc, releases all actors, calls `xevResetGameMode` (which resets the descriptor and sets mode bit 0x1 again), clears the frame, removes the frame callback, restores the full 512 × 448 camera window, reinitialises the screen-filter slots, resets the filter timings, sets two vertical blanks per picture, silences sound slot 1 with `eventViewerSilenceSound`, frees the event block, clears the runtime flag of the game loop, restores the default heap values (text buffer 0xE00000, heap size 0x011B0000, heap top 0x01FB0000), flushes the fonts, cycles the render lock and hold states, returns the renderer to its normal state, clears the state exchange override and loads font set 1. Finally `eventViewerRunEvent` prints the font reset text `gEventViewerInitText` and returns to the script.

### The frame step

`xenoActorEventFrameUpdate` in `src/main/XenoActorEvent.c` applies one event frame. It does nothing while no actor is registered. Otherwise it clears the frame status word and calls these steps in a fixed order. Each step uses the frame within the cluster (+0x3F20) to evaluate the animated values of its records.

| Step | Function | Work |
| --- | --- | --- |
| 1 | `xenoActorEventApplyCamera` | Camera position, rotation and field of view, see [Camera](#camera) |
| 2 | `xevApplyRenderGlobals` | Clip range and screen-filter timings, see [Render globals](#render-globals) |
| 3 | `xglStudioMove` | Moves the studio cameras with the new values |
| 4 | `xenoActorEventSetupLights` | Event lights, see [Lights](#lights) |
| 5 | `xenoActorSlotEntriesReset` | Hides every registered actor and clears its event flags |
| 6 | `xenoActorEventUpdateSlots` | Places the actors of this cluster, see [Actors](#actors) |
| 7 | `xenoActorEventLinkSlots` | Binds actors to their motion records |
| 8 | `xevApplyWind` | Wind, see [Wind and collision](#wind-and-collision) |
| 9 | `xevApplyCollision` | Collision helpers |
| 10 | `xevHandleCut` | Cut handling, see [Cuts](#cuts) |
| 11 | `xenoActorEventSpawnEffects` | Effects, see [Effects](#effects) |
| 12 | `xenoActorEventSetSyncMode` | Model header scan off while event lights are active, on otherwise, then `pxySetSyncMode(2)` |
| 13 | `xevApplyScreenFilters` | Screen filters, see [Screen filters](#screen-filters) |
| 14 | `xglCdServiceSlotRead` | Cluster ring, the read stages |
| 15 | `xglCdPollRead` | Cluster ring, queue the next read |
| 16 | `xenoActorEventEmptyHookB` | Nothing |
| 17 | `xenoActorEventAudioSyncStep` | Audio sync, frame advance, cluster change |
| 18 | | Frame status 0x8 drops texture maps, a clear 0x10 calls `pxyEnableFlag8` |

The model functions `pxySetFieldMode`, `pxySetSyncMode`, `pxySetTranslucentFirstAll` and `pxyEnableFlag8` belong to the [pxy page](../libraries/pxy.md).

The diagram shows the same order as a chain, with the parts that only read the cluster on the left and the parts that move time and data on the right.

```mermaid
flowchart TD
    S0["clear frame status"] --> S1["camera"] --> S2["camera timings<br/>render globals"] --> S3["xglStudioMove"] --> S4["lights"]
    S4 --> S5["hide all actors"] --> S6["place actors"] --> S7["link motions"] --> S8["wind"] --> S9["collision"]
    S9 --> S10["cut check"] --> S11["effects"] --> S12["sync mode"] --> S13["screen filters"]
    S13 --> T1["ring: service read"] --> T2["ring: poll read"] --> T3["audio sync<br/>advance frame<br/>advance ring"] --> T4["texture drop<br/>model flag 8"]
```

### Time and audio sync

An event runs at 30 frames per second. `xenoActorEventAudioSyncStep` decides at the end of each step whether the frame may advance.

1. It reads the position of sound slot 1 in frames with `soundSlotPositionFrames(1)`, which converts the sample position to frames at 30 per second.
2. If the frame status has the fast step bit 0x4, it clears the audio sync bit 0x4 of the mode word, so a fast-stepped event no longer follows its track.
3. It clears the bits 0x40 and 0x80 of the frame status.
4. If the mode word has the audio sync bit and the slot status is not 5, it compares the audio frame with the global event frame. A positive drift sets 0x40 (the audio is ahead). A drift below -2 sets 0x80 (the audio is behind) and stops the advance.
5. When the advance is allowed, `xenoActorEventAdvanceFrame` adds one frame (six with the fast step bit) to the frame within the cluster and to the global frame, unless the pause argument is 1. Every 30 global frames it latches the extra-update counter +0x3F30 into +0x3F34 and clears it. `xenoActorEventAdvanceRing` then changes the cluster when needed, and the frame status gets 0x100.

When the audio runs behind, the picture waits for it, so the voice never lags the mouths. When the audio runs ahead, the run loop below lets the picture catch up.

### Frame pacing

`eventViewerFrameStep` decides how many event frames to run for one displayed picture. It stops at once when the end bit 0x2 is set, and records in `gEventViewerFrameAdvanced` whether any of its steps advanced the frame.

1. It runs one frame step.
2. If `xevHalfRateMode` reports true, the display runs at one picture every four vertical blanks (`gVsyncsPerFrame = 4`), the extra-update counters +0x3F30 and +0x3F38 count one more, and a second frame step runs. The function reports true when the audio is not behind and byte +0x84 of the render state block (`gRenderStateBlockTail`) is non-zero. Otherwise the display runs at two vertical blanks per picture, which on a 60 Hz display is 30 pictures per second, one per event frame.
3. If the audio is ahead (0x40), one more frame step runs, and in the four-blank mode a fourth one.
4. If the frame status has both bit 0x4 (fast step) and bit 0x20 set, three further steps run.

The four-blank mode keeps the event at its own pace while the renderer draws only 15 pictures per second. `xevHalfRateMode` reports this mode, and the purpose of the render state byte that switches it is not shown by these files. In step 4 the status word is tested with the mask 0x24, and no code in these files sets bit 0x20 of the frame status, so this branch does not run as far as the code shows.

The diagram follows one call of `eventViewerFrameStep`.

```mermaid
flowchart TD
    A["eventViewerFrameStep"] --> B{"end bit 0x2?"}
    B -->|yes| Z["return"]
    B -->|no| C["frame step"]
    C --> D{"audio not behind and<br/>render state byte +0x84 set?"}
    D -->|yes| E["4 vblanks per picture<br/>count extra update<br/>second frame step"]
    D -->|no| F["2 vblanks per picture"]
    E --> G{"audio ahead 0x40?"}
    F --> G
    G -->|yes| H["extra frame step<br/>(two in 4-vblank mode)"]
    G -->|no| I{"status bits 0x24<br/>both set?"}
    H --> I
    I -->|yes| J["three more frame steps"]
    I -->|no| Z
    J --> Z
```

## The elements of a cluster

This section goes through the element lists of a cluster in the order of the frame step. Every element reads its animated values with `tiMotionReadAnimatedValues(values, &cursor, frame, count)` at the frame within the cluster.

### Camera

`xenoActorEventApplyCamera` walks the camera records (count at cluster +0x10, 0x20-byte records) and applies each to the active camera of studio 0. A missing record stops with the assert `"pElemCamera"`. The animated data starts 0x20 bytes into the record.

| Value | Use |
| --- | --- |
| 0 to 2 | Camera position, written to the travel position of the camera |
| 3 to 5 | Camera rotation, converted with `xglEulerFromRotation` into the travel rotation |
| 6 (second read) | Field of view |

The clip range is forced to near 0.08 and far 15000 at the same time, and the render globals can override it in the next step. When a cluster holds several camera records, the last one wins, because all write the same camera. The camera object belongs to the [xgl page](../libraries/xgl.md), and the game cameras outside events are on the [cameras page](../game/cameras.md).

### Render globals

`xevApplyRenderGlobals` reads the render global records (count at cluster +0x40, 0x60-byte records, data at +0x60, assert `"pRg"`) and evaluates up to 36 values. Seven of them are used.

| Value | Use |
| --- | --- |
| 0 | Near clip distance of the camera |
| 1 | Far clip distance |
| 2 | When at least 0.99999, frame status bit 0x8, which drops the texture maps of the models after the step |
| 3 | When below 0.00001, frame status bit 0x10, which keeps `pxyEnableFlag8` from running after the step |
| 4, 5, 6 | `gifStateSetTimings(v4, v5 × 128, v6)`, the timing parameters of the screen filters |

`gifStateSetTimings` and the default values that `gifStateResetTimings` restores are described on the [screen effects page](../libraries/screen-effects.md).

### Lights

`xenoActorEventSetupLights` rebuilds the event light table every frame.

1. It clears the light flags with `xenoActorLightFlagsClear`, clears bit 0x1 of the frame status, and prepares the light table with `xglLightPrepare`.
2. For each light record (count at cluster +0x20, 0x118-byte records walked by `xevResourceAt`, assert `"pLight"`), it loads the primary frame with `xenoActorLightLoadPrimaryFrame`, then up to 0x21 (33) light elements. The element count is at record +0x90, and the element offsets, relative to the record, follow from +0x94.
3. When a light flag was set during the loading, bit 0x1 of the frame status is set, which the HUD shows as `LIGHT EVENT`.
4. `pxyModelRenderStateLoadLight` hands the table to the model renderer.

`xenoActorLightStateInit` in `src/main/eventClusterRecords.c` resets the light state at every descriptor reset. The light elements themselves (ambient, directional and point lights and their animated colours) are interpreted in `src/main/xenoActorLight.c`, described on the [actors page](../libraries/actors.md).

### Actors

The registered actors are the characters, props and set pieces of the event. They are drawn only when a record of the current cluster places them.

`xenoActorSlotEntriesReset` starts with every actor hidden. For each registered actor it sets flag 0x4, clears flags 0x1, 0x8, 0x10, 0x10000, 0x80000 and 0x100000, and clears the words +0xFC, +0x640 and +0x644.

`xenoActorEventUpdateSlots` then walks the placement records (count at cluster +0x38, 0x60-byte records). Word +0x0C of a record is the actor index, the position in the list of registered actors. An index past the actor count is ignored. The record reads nine values from +0x60.

| Value | Written to | Meaning |
| --- | --- | --- |
| 0 to 2 | actor +0x20 | Position |
| 3 to 5 | actor +0x50 | Rotation |
| 6 to 8 | actor +0x80 | Scale |

The actor loses flag 0x4 and gains 0x18, so it is drawn. The record pointer goes to actor +0x644. Two more steps follow for each placement.

- `xenoActorMatrixTableStore` copies the matrix set of the actor's resource source back into its sub-pack, which undoes the changes of the previous frame.
- `xenoActorSubPackApplyPlacements` treats the placement record as a list of node placements. The count is at +0x14 of the record and the offset of their data at +0x18 (word +0x00 holds the tag `EMAP`). When the count equals the matrix count of the model's sub-pack, it reads nine values per node: translation, rotation and scale. A node whose X translation is above -99999 gets a new matrix, built as translation, then rotation about Z, Y and X, then scale. The matrix is stored in the sub-pack and its flag 0x1 is set. The value -99999 marks a node the event leaves alone.

When word +0x1C of the placement is non-zero, 15 extra values are read from the record offset in word +0x20. In the event files of the discs that word is 0 in every set placement record, so the path runs only for the character records, which have their own count of extra values. Value 0 is the opacity, stored at actor +0x94. Below 0.999 the actor gets flag 0x10000 (drawn translucent). Value 1 above 0.99999 sets flag 0x1000. The role of that flag and of the other 13 values is not shown by this code.

`xenoActorEventLinkSlots` handles the motion links (count at cluster +0x18, 0x80-byte records, assert `"sXevDesc.pCluster"`). For each record, the actor named by its index (+0x20) gets the record at +0x640 and the frame within the cluster at +0x648, and the flags change as for a placement: 0x4 cleared, 0x18 set. The actor code then plays the motion data of the record for that frame. This is how characters move their skeletons and faces during an event. The motion data and its evaluation belong to the [animation page](../libraries/animation.md).

### Wind and collision

Two helpers of the animation library get their parameters from the event.

- `xevApplyWind` walks the wind records (count at cluster +0x50, 0x90-byte records) and passes each one with the frame to `tiWindApplySetEntries`. The wind acts on the same hair and cloth simulation.
- `xevApplyCollision` first clears the collision tables with `tiGlobalCollBuildTables(0, 0)`, then passes every collision record (count at cluster +0x58, 0x150-byte records, assert `"pColl"`) to `tiGlobalCollBuildTables`. These are most likely the shapes that the hair and cloth simulation collides with.

Both libraries (TiWind and TiGlobalColl) are described on the [animation page](../libraries/animation.md).

### Cuts

The header lists the frames at which the event changes shot. `xevHandleCut` compares every cut frame with the global frame. On a match:

1. `xenoActorEventResetEffects` releases every effect of the event (`sefReleaseOwnerEffects(-1)`), releases the screen-filter pools and clears the effect handles of the 64 effect groups.
2. Every registered actor with a motion link (+0x640 set) gets `XenoActorSetSolverPasses(actor, 30)`.

`XenoActorSetSolverPasses` writes the first word of the actor's second TiMR package, part of its dynamics. The script native `dynamaki` (`sbNativeModelsTimeoutSet`) writes the same word on every field model of kind 7, with a frame count from its argument (30 by default), so the word is a timeout in frames. The likely purpose at a cut is to let the hair and cloth simulation settle anew instead of swinging on from the pose of the previous shot. The dynamics are on the [animation page](../libraries/animation.md).

The reset of the effects at a cut matters for the effect emitters below: an effect that should continue across a cut must be emitted again in the new shot.

### Effects

`src/main/XenoActorEvent_Effect.c` plays the effects of an event: sparks, smoke, beams, glows and every other particle effect. The effect system itself is described on the [effects page](../libraries/sef.md).

#### Effect files

An effect file is named by a group number and a part number, for example `ee200_000`. In the pack, kind 3 records point at effect data. `xenoActorEventRegisterEffect` takes the name of the resource entry, reads the group from its characters 2 to 4 and the part from characters 6 to 8, and registers the data under the key `(group << 12) | part | 0x20000000` with `srsRegisterFileResult`. A failure logs `"failed regist effect"`.

The developer loaders build the file name with `xenoActorEventEsdPath`: `esd/<prefix><group/100×100>/<prefix><group>_<part>.esd`, where the prefix is one of `pe`, `ce` and `ee`. From the disc the path gets the prefix `ef\`, so `ee200_000` becomes `ef\esd/ee200/ee200_000.esd`. A missing file logs `"effect no file %s"`. The host loader uses `host0:/home/xeno/work/_particle/`, the default path that `xevResetGameMode` sets. The effect bytes are counted at +0x3F44 of the descriptor.

#### Effect records and groups

Each effect record of a cluster (count at cluster +0x30, 0x60-byte records, assert `"pElemEff"`) has a group number at +0x20, a part number at +0x24 and an actor index at +0x18 (negative for none). Record n drives effect group n of the descriptor. There are 64 groups, so `xenoActorEventSpawnEffects` logs `"not enough effect buffer !!"` for any record past the 64th.

| Group offset | Contents |
| --- | --- |
| +0x00 | Position (x, y, z, 1) |
| +0x10 | Rotation (x, y, z, 1) |
| +0x20 | Vector Q (x, y, z, 1) |
| +0x30 | Vector R (x, y, z, 1) |
| +0x40 | Linked float |
| +0x44 | Emit flag |
| +0x46 | Pre-run frame count |
| +0x48 | 16 effect handles |

Every frame the record yields 15 values from +0x60.

| Value | Meaning |
| --- | --- |
| 0 to 2 | Position |
| 3 to 5 | Rotation |
| 6 to 8 | Vector Q, an effect parameter whose meaning depends on the effect |
| 9 | Emit: a new instance is spawned on each frame where this is above 0 |
| 10 | Number of frames to run a new instance ahead, with `sefRunEffectFrames(handle, n, 4.0)` |
| 11 | The linked float, a parameter passed to the effect, doubled in the four-blank pacing mode |
| 12 to 14 | Vector R. When its three components add up to 0.0001 or less, the instances are hidden. |

#### Spawning and updating

For each record the spawner fills the group, prepares a spawn request with the key of the effect, a copy of the group's first 64 bytes and the actor found by `xenoCdActorSlotFind` (or none), and classifies the name `ee%03d_%03d` with `xenoActorEventClassifyId`.

- `ee200_000` (kind 1) spawns nothing. It writes the group's position, rotation and vector Q into the target actor at +0x460, +0x480 and +0x4A0, and sets actor flag 0x80000 when the emit value is above 0. This is the first clip plane of the actor, and a model can be cut along it.
- `ee200_001` (kind 2) writes a second plane. When the actor already has flag 0x100000, the values go to +0x470 and +0x490, otherwise to the first plane and the flag is set.
- Any other effect is spawned with `sefSpawnEffectFromRequest` when the emit value is above 0 and the event is not paused. The handle goes into a free entry of the group's 16 handles, the instance runs ahead by the pre-run count, and the linked float is set. A failure logs `"*** failed craete effect %d %d"`. Then `xenoActorEffectGroupUpdate` runs.

`xenoActorEffectGroupUpdate` visits the 16 handles of the group. A handle whose effect has finished is released and cleared. Every live instance receives the position, the rotation, the vectors Q and R, the visibility from vector R and the linked float. So all instances of one group follow the same animated values, which lets an emitter leave a trail of instances that all keep moving with it.

The diagram shows what happens to one effect record on one frame.

```mermaid
flowchart TD
    A["effect record n<br/>(n below 64)"] --> B["read 15 values<br/>fill group n"]
    B --> C{"name ee%03d_%03d"}
    C -->|"ee200_000"| D["write clip plane 1 into actor<br/>flag 0x80000 if emitting"]
    C -->|"ee200_001"| E["write clip plane 2<br/>flag 0x100000"]
    C -->|other| F{"emit value above 0<br/>and not paused?"}
    F -->|yes| G["sefSpawnEffectFromRequest<br/>add handle to group<br/>run ahead, linked float"]
    F -->|no| H["xenoActorEffectGroupUpdate"]
    G --> H
    H --> I["release finished handles<br/>push position, rotation, Q, R,<br/>visibility, linked float"]
```

### Screen filters

`xevApplyScreenFilters` turns the screen-filter records of the cluster (count at cluster +0x48, 0xD4-byte records walked by `actorRecordsEnd`, assert at line 0x229) into requests to the filter slots of `src/main/filter.c`. It first releases the slot pools with `slotReleaseAllPools`. Each record holds up to 16 entries: the entry count is at +0x0C, the kinds follow from +0x10 and the offsets of their animated values, relative to the record, from +0x50. The variable part size is at +0x90. Entry i of a record is sent to filter slot `0xA0 + i`.

| Kind | Values | Request |
| --- | --- | --- |
| 0x29 | 8 | All eight as integers to hook 4 (`filterBlurDraw`) |
| 0x2A | 5 | Colour correction through `slotFixedRecordSetPayload`: `v3 × 255 - 128`, `v4 × 255 - 128`, `v0 × 255`, `v1 × 255`, `v2 × 255` and a fixed 0x80 |
| 0x2B | 3 | Hook 30 (`filterSoftFocusDraw`) with the three values as integers |
| 0x2C | 3 | Hook 9 (`filterMonotoneDraw`) with `v0`, `v1 × 255`, `v2 × 255` and 0 |
| 0x2D | 5 | Hook 9 with `v0`, `v1 × 255`, `v2 × 255`, `v3` and `v4` |
| 0x2E | 2 | When `v0` is at least 0.9999, `filterCrossFadeStart({v1, 1})`, which starts the cross-fade filter (fixed slot 1, hook 10 `filterCrossFadeDraw`) with `v1` as its parameter |
| 0x2F | 5 | Hook 33 (`filterScreenBlurDraw`), a depth blur: the depth of the point `(0, 0, -v3)` in front of the camera from `xenoActorEventDepthOfPoint`, then `v0`, `v2 × 128`, `v4` and `v1` |
| 0x30 | 3 | Hook 33 with the far depth 0xFFFFFF, then `v0`, `v2 × 128` and 0 |

At the end, every filter slot is enabled when the run argument is 1 and disabled otherwise. The hooks, the slots and the cross-fade command are described on the [screen effects page](../libraries/screen-effects.md).

`xenoActorEventDepthOfPoint` projects a point given in camera space with the frustum of the active camera and returns `z / w` scaled by the depth scale and offset of the camera, the value the Z buffer holds at that distance. A point behind the camera gives 0. This is how a depth blur is focused at a distance `v3` in front of the camera.

## Captions of events

Events carry their spoken lines as captions. The caption file of an event is a text file in the language directory of `evt`: `captionLoadFile(block, "evt/", name)` builds `evt/<lang>/NAME.txt`, where the two letters of the language come from `xglGetLanguageCode`. It reads the file to the start of the event block, converts it in place and returns the next free address, rounded up to 64 bytes. The actor heap starts there. When the file is missing, the event simply has no captions. The same loader serves the movies (see [Caption scripts](#caption-scripts)).

The captions are drawn by the frame callback of the state exchange, `eventViewerFrameCallback`, which the renderer calls at the end of every picture.

1. It sends a packet that sets the scissor to 512 × 448.
2. While the event is paused it selects the final font callback with `xglFontSelectFinalCallback(1)`, otherwise it clears the runtime flag of the game loop.
3. It calls `captionStepText(global frame, show)`, where `show` is true unless the display mode word `gEventViewerDisplayMode` is 2.
4. It flushes the fonts.

`captionStepText` keeps a cursor on the current caption. When the frame has reached the start frame of the next caption, the cursor moves to it. Then the caption is printed from y 0x13D (317) with the style string `$bg3;$prop1;$han1;$xx0,24;$xx1,8;$xx2,0;$xx6,1;$alpha0,2,0,2,0,0x80;$shadow+1,+1,01000000;` (font settings, size, alpha and a one-pixel drop shadow, see the [fonts page](../libraries/fonts-and-text.md)), then the prefix line of the file, then the caption text. Line 317 lies inside the picture, but the prefix line of every movie and event caption file on the discs starts with `$ay375;`, which moves the text to line 375, the first line below the 512 by 320 picture (battle caption files use line 390). A caption whose text begins with a dot or a space is always drawn, and the dot is replaced by a space. Any other caption is drawn only when byte +0x3F of the system settings (`gSaveImage.subtitlesOn`) is non-zero. This byte is the Subtitles option of the settings, so ordinary lines follow the option and the lines marked with a dot appear in every case. The settings block is described on the [save data page](../architecture/save-data.md).

When an event loops (developer mode bit 0x2), `caption_rewind` puts the cursor back on the first caption.

## Pause, skip and end

`eventViewerPauseToggle` runs once per picture.

1. While paused, the actors get their hold flag with `XenoActorSetHoldFlag` and the pause flag is 1. Otherwise the hold flag is cleared and the pause flag is 0.
2. If no frame step advanced during the last picture, the actors are held as well, so their animation waits with the event.
3. START (0x800) toggles the pause. It plays sound 26 in both directions. Pausing samples the game clock with `xglClockSampleDayTime` and pauses sound slot 1. Resuming shifts the clock start with `xglClockShiftStartTime`, so the play time does not count the pause, and unpauses the slot.
4. The input of the renderer is started with `xglRenderIoBegin` during play and ended with `xglRenderIoEnd` during the pause.

While paused, the run loop leaves on TRIANGLE, which skips the rest of the event. The script continues exactly as if the event had ended. The soft reset combination leaves at any time and sets `LOOP_FLAG_ABORT` (0x04000000) in the game loop flags with `gameAbortRequest`. Screens such as the movie player return at once while this bit is set, and the game loop quits on it, which is how a soft reset unwinds to the title. The game loop is described on the [field page](../game/field.md).

`eventViewerIsFinished` ends the event normally. When the frame status has the end bit 0x2, it returns true, unless mode bit 0x2 asks for a loop. A loop rewinds the captions, resets the ring with `xglCdInitReadRing` and restarts the event track with `xenoActorPlayBufferedAdx`, which calls `xenoActorPlayAdxSound` with buffer A.

The state diagram sums up the run loop as seen by the player.

```mermaid
stateDiagram-v2
    [*] --> Playing
    Playing --> Paused: START<br/>sound 26, clock sampled,<br/>slot 1 paused
    Paused --> Playing: START<br/>clock shifted, slot 1 resumed
    Paused --> Skipped: TRIANGLE<br/>sound 2
    Playing --> Ended: end bit 0x2<br/>and no loop bit
    Playing --> Playing: end bit 0x2 with loop bit<br/>rewind captions, ring, track
    Playing --> Reset: L1+R1+SELECT held, START pressed
    Paused --> Reset: L1+R1+SELECT held, START pressed
    Skipped --> [*]: eventViewerStop
    Ended --> [*]: eventViewerStop
    Reset --> [*]: eventViewerStop, reset flag
```

## Developer tools

Two parts of `src/main/EventViewer.c` serve the developers only. The [debug tools page](../game/debug-tools.md) describes the menu that reaches them.

### The event file menu

`eventViewerFileMenu` is entry 0 of the action table of `src/main/debugTestMenu.c`. It loads the list `evt\.flist` with `eventViewerLoadLineFile` (one event name per line, a dot ends the visible part of a line) and shows 15 names per page with a page counter `"%2d / %2d"`. UP and DOWN move within the page, LEFT and RIGHT change the page, and the menu ends on SELECT held with START pressed. CIRCLE or SQUARE (pressed mask 0xA0) plays the selected event.

1. It resets the heap values to text buffer 0xE00000, heap top 0x01FB0000 and heap size 0x011B0000, and calls `poolInit(0xE00000, 0x011B0000)`.
2. It reserves the sound work buffer of slot 1 (`soundWorkBufferSize(8)`) and takes it off the heap size.
3. It sets the mode word: 0x32 when SQUARE was the button (loose files from the disc, no name check, loop), 0x13 when L2 is held (pack, no name check, loop), 0x12 otherwise (host files, no name check, loop).
4. It draws the event name and `"NOW LOADING..."` for three pictures with `eventViewerDrawCaption`.
5. It calls `eventViewerResetStart`, `eventViewerCdPoll` and `eventViewerRunEvent`, like the game does.

While the menu is shown, the camera window is reduced to the band from line 0x1C to 0x15C, and on exit the actors are released and the full window is restored.

### The HUD

`eventViewerDebugHud` draws a status display. No code calls it. It shows:

- the event name, `CUT %d` (the cut number of the current frame, from `xevCurrentCut`), `FRAME %4d / %4d` (the global frame and the event length) and `TIME %2x/%2x/%2x` (the global frame as minutes, seconds and frames in BCD, from the helpers `evBcdMinutes`, `evBcdSeconds` and `evBcdFrames` that divide by 1800 and 30),
- `DISP %3d / 30`, 30 minus the number of extra updates latched in the last second, so a value below 30 means the event had to catch up,
- when the display mode word is 2, `LIGHT EVENT` or `LIGHT CF`, `READ VCD` or `READ EV_EP3` (pack or loose files), `STREAM %6d Byte`, and the memory lines: in pack mode `ALL`, `MAT` and `XEP` in MB against a limit of 17.6875 MB, otherwise the counts `ALL`, `OBJ`, `MAP` and `EFF` of used and available elements and `MEM %2.2f / %2.2fMB`. A line turns red when the use is within 2 MB of the limit and yellow within 5 MB. In some modes it shows `WARNING BREAK CF (MAP) MEM`.

The mode word `gEventViewerDisplayMode` starts at 1, is set to 0 by every reset and is never set to 2 by any code, so the extended lines of the HUD and the hiding of captions for it are not reachable.

## Movies

The pre-rendered movies of the game are CRI Sofdec streams (`.sfd`) in the `mov` directory. `moviePlayWithCaptions(name)` in `src/main/game_movie.c` plays one, with its caption script. Two callers reach it: the script native `mpeg2` (`scriptMoviePlay` in `src/main/scriptCommandNatives.c`, one string argument, same checks as `event`) and the developer movie list of `src/main/movieList.c`, described on the [debug tools page](../game/debug-tools.md). The function `talkWindowPrintf` of `src/main/messageControl.c` is a different path that plays movie layers inside scenes, covered on the [events page](events.md).

### Playing a movie

`moviePlayWithCaptions` goes through these steps.

1. It returns at once when the soft reset bit `LOOP_FLAG_ABORT` is set.
2. It waits for the disc, loads font set 0 and sets the movie size to 512 × 320 with `moviePlayerSetDimensions`.
3. It allocates a work buffer for the Sofdec player and its upload chain (`movieRenderBufferBaseSize()` plus 0x4000), clears the depth buffer, locks the renderer, clears the GS memory with `movieClearGsMemory`, switches the renderer to full colour and pauses sound slot 0.
4. It appends `.sfd` to the name (the suffix is stored right after the seek error text).
5. It loads the caption script with `captionLoadFile(buffer, "mov/", name)`, which reads `mov/<lang>/NAME.txt`.
6. It creates the player with `moviePlayerSetupObject`, places the picture at x 0, y 55, and starts the file. When the start fails, the player is released and the function ends.
7. It saves the display environment, sets the frame buffer base word to 0x150 and the texture base to 0xC0, builds a default 640 × 448 display with `sceGsSetDefDispEnv`, copies the first display settings into the second so that both fields show the same buffer, and sets one vertical blank per picture.
8. It calls `moviePlayerFrameStep` until the movie ends.
9. It releases the player, restores two vertical blanks per picture, the base words 0x70 and 0x1C0 and the saved display environment.
10. When the seek error screen asked for a replay, it starts again at step 5.
11. Finally it restores the renderer, loads font set 1, prints `$init;` to reset the font state, frees the caption image buffer and the work buffer, and unpauses sound slot 0.

The picture is 320 lines high and starts at line 55, which leaves black bars of 55 lines above and 73 below on the 448-line screen. The same window is used by events (top 0x37 = 55, height 0x140 = 320), so movies and real-time scenes share the same letterbox.

### Controls during a movie

For the first 32 pictures after the start (`waitFrames`), and after each change, the pad is ignored. After that START pauses the movie.

1. `moviePlayerPause(player, 1)` pauses the Sofdec player. A soft reset combination at that moment sets the soft reset bit and ends the movie.
2. It samples the game clock, plays sound 0x1A (26) and selects the final font callback, so the frozen picture stays on screen.
3. It waits, again ignoring the first 32 pictures, until TRIANGLE or START.
4. TRIANGLE ends the movie with sound 2. START plays sound 26, resumes the player and redraws the captions of the current frame with `captionPlayIndex`. A soft reset combination ends the movie with the soft reset bit.

The clock is shifted on resume, so the play time does not count the pause.

`moviePlayerFrameStep` runs once per picture. It calls `moviePlayerUpdate`, and when a new frame was uploaded it fills the part below a short frame (height below 0x141) with a fill packet and draws the captions of the frame stamp with `captionPlayIndex`. A positive status ends the movie. A negative status means a read error. The step then prints the error text twice with the pause backdrop:

```
A seek error has occured.


○ Button: Replay

△ Button: Skip
```

The circle is drawn in red and the triangle in green by colour codes inside the text. The step waits for TRIANGLE (skip) or CIRCLE (replay, which sets the choice that restarts the movie), then plays sound 0x1A. The spelling "occured" is the game's.

```mermaid
stateDiagram-v2
    [*] --> Start: moviePlayWithCaptions
    Start --> Playing: captions loaded,<br/>player started
    Playing --> Paused: START after 32 pictures
    Paused --> Playing: START<br/>captionPlayIndex
    Paused --> Done: TRIANGLE (sound 2)
    Playing --> Done: status PLAY_END (3)
    Playing --> SeekError: status ERROR (4)
    SeekError --> Start: CIRCLE (replay)
    SeekError --> Done: TRIANGLE (skip)
    Playing --> Done: soft reset
    Paused --> Done: soft reset
    Done --> [*]: restore renderer,<br/>free buffers
```

### The Sofdec layer

`src/main/moviePlayer.c` wraps the CRI Sofdec library, whose code has no source and is described from its calls. The player record (`MoviePlayerRecord` in `include/main/moviePlayer.h`) holds the Sofdec handle, the volume, the origin of the picture, the frame size, the address of the upload chain, the stamp of the last frame, the frame-held flag and the wait counter.

| Function | Work |
| --- | --- |
| `moviePlayerInit` | Initialises the Sofdec library at 59.94 fields per second |
| `moviePlayerSetSize` | Sets the default movie size 512 × 448, called during boot |
| `moviePlayerSetDimensions` | Sets another size (512 × 320 for the story movies) |
| `moviePlayerParamsInit` | Creation parameters: file type 1, maximum bit rate 7000000, the movie size, 3 frame pools, 1 stream, composition mode 17, and the work area size from `mwPlyCalcWorkCprmSfd` |
| `movieRenderBufferBaseSize` | Work area size plus the size of the upload chain, each rounded to 64 bytes |
| `moviePlayerSetupObject` | Creates the Sofdec player in the work area and builds an empty upload chain after it |
| `moviePlayerStartFile` | Sets the volume, builds the path `mov\NAME.sfd` (slashes become backslashes), looks up the file on the disc and starts the player on the key `"%08x.%08x"`, the start sector and the sector count of the file |
| `moviePlayerUpdate` | Releases the previous frame, fetches the current one, rebuilds the chain for it, aims the transfer at the frame buffer base `prev_dispfb_base` and calls the chain. Returns 1 for status 3 (play end), -1 for status 4 (error), else 0. |
| `moviePlayerPause` | Pauses or resumes the player, and on resume sends the held frame again |
| `moviePlayerReleaseHandle` | Stops and destroys the player |
| `moviePlayerTerminate` | Removes the vertical blank callback, calls `korgEvagSuspend`, ends the Sofdec library and destroys all ADX handles |

Starting by sector key instead of by name lets the Sofdec library read the file directly from its disc position. `korgEvagSuspend` is declared without a body in these files and its role is not shown here, see the [audio page](../architecture/audio.md).

`makeGstransChain` builds the DMA chain that uploads one decoded frame into GS memory. Sofdec delivers a frame as 16 × 16 macroblocks of 32-bit pixels, 0x400 bytes each, stored column by column. The chain starts with a BITBLTBUF and a TRXREG of 16 × 16, then for each macroblock a TRXPOS at its place (plus the picture origin), a TRXDIR, an image GIF tag of 0x40 quadwords and a REF tag that points straight at the macroblock in memory. A RET tag ends the chain. Called with address 0, the function only returns the size of the chain in quadwords, which is how `movieRenderBufferBaseSize` sizes it.

`movieClearGsMemory` clears a 256 KB buffer, uploads it to GS memory and then copies that block over the rest of the GS memory with 15 local copies of 512 × 128 pixels, so the movie starts on black.

## Caption scripts

Movie captions and event captions share one loader, `captionLoadFile`. The first four bytes of the file decide the format. The word `mono` selects the cue format, anything else the text format. Both are converted in place.

### The text format

The text format is the one used by events and by most movies. It is a plain text file.

- Empty lines and lines starting with `;` are skipped everywhere. No line is skipped because of its position: the first line of every file on the discs is a caption of time 0 that holds only font commands, and it becomes the prefix line described in the last item.
- Each caption line starts with a time, followed by its text. A time is `frames` or `minutes:seconds:frames` at 30 frames per second. The first colon multiplies the running total by 60 and a later one by 30, so a time with a single colon reads as the first number times 60 plus the second, in frames. The files use only the other two forms. A `+` before the time makes it relative to the previous caption.
- A `\` in the text continues the caption on a new line of the screen. The character after it is skipped (the files always write `\n`), and each screen line gets its own centring header.
- `[base/ruby]` writes a word with furigana: it is expanded to `$rubyb;base$rubys;ruby$rubye;`.
- If the first caption has time 0, its text becomes a prefix that is printed before every caption, typically font control codes.

`caption_convert` turns each caption into a record: a 16-bit start frame, then for each screen line the control byte 1 followed by minus half the line width (which centres the line), the text and a zero. A start frame of -1 ends the list. `captionStepText` moves at most one record per call, so a caption with an earlier time than the one before it (12 files have one) appears one frame after that one. `captionStepText` draws them as described in [Captions of events](#captions-of-events). In movies, `captionPlayIndex(frame stamp)` calls it with the stamp of the decoded frame, so the captions follow the movie even when frames are dropped.

### The cue format

The `mono` format places timed text and full-screen pictures at fixed positions. After the magic word, the first line is skipped and each line is one cue: start time, x, y, then fade-in, hold and fade-out durations, then the text or a picture name. A comma instead of a duration keeps the previous value. `captionConvertMono` parses the file twice: the first pass counts the distinct pictures, then a buffer of 0xA0000 bytes (one picture of 512 by 320 pixels at 32 bits) is allocated per picture and one more for the texts of the cues, and the second pass writes 16-byte cue records over the file.

| Offset | Size | Contents |
| --- | --- | --- |
| +0x00 | 2 | Start frame, -1 ends the list |
| +0x02 | 2 | x |
| +0x04 | 2 | y |
| +0x06 | 2 | Fade-in frames |
| +0x08 | 2 | Hold frames |
| +0x0A | 2 | Fade-out frames |
| +0x0C | 4 | Text address, or picture address when x and y are 0 |

A cue at x 0 and y 0 is a picture. Its name, with `.png` added, is read from the same language directory as the script, decoded at 0x980000 into its 512 × 320 slot of the picture buffer, and reused when the name appears again. `captionDrawCues` draws every cue whose time span contains the frame. The alpha rises from 0 to 0x80 during the fade-in, holds 0x80 and falls during the fade-out. Pictures are drawn by `captionDrawImage` in four transfers of 80 lines (0x28000 bytes each). Text cues are drawn at (x, y + 0x37) with the alpha written as two hex digits into a `$alpha` tag, and only when the caption option byte is set. Pictures are always drawn.

The diagram shows how one caption file becomes drawn captions in both formats.

```mermaid
flowchart TD
    A["captionLoadFile(buffer, prefix, name)<br/>prefix/lang/NAME.txt"] --> B{"first word<br/>'mono'?"}
    B -->|no| C["caption_convert<br/>16-bit frame + centred lines"]
    B -->|yes| D["captionConvertMono<br/>pass 1: count pictures<br/>pass 2: 16-byte cues, decode PNGs"]
    C --> E["captionStepText(frame)<br/>y 0x13D, prefix + text"]
    D --> F["captionDrawCues(frame)<br/>fades, pictures, positioned text"]
    E --> G{"text starts with<br/>dot or space?"}
    G -->|yes| H["always drawn"]
    G -->|no| I["drawn when the caption<br/>option byte is set"]
    F --> I
```

### Captions outside events and movies

`caption_begin(text)` converts a text-format script that is already in memory and makes it current, and `captionPlayIndex(frame)` draws it. The battle overlay uses both in `src/ov02/kaogura.c`: `faceCutInsUpdate` starts the caption of the voice work buffer, and the captions are stepped with a frame count derived from the voice slot (`soundVoiceGetLevel` × 30 / 100). The battle side is described on the [battle page](../game/battle.md).

## The IPU movie decoder

`src/main/xgl_1.c` holds a second, small movie player that decodes a stream held entirely in memory with the IPU, the MPEG decoder of the PS2. No code outside the file calls it, so it is most likely a leftover of the engine. The functions are kept here because they belong to the movie subject.

The stream starts with a 16-byte header: the signature `ipum`, the width, the height and the frame count. `xglMovieOpen` checks the signature (resetting the IPU when it is wrong), computes the quadwords of one strip of 16 lines and of one frame, and prepares DMA channel 4 (to the IPU) to read the stream after the header. `xglMovieInfoInit` fills the default work record: two packet buffers at fixed scratch addresses, no loop, thresholds 0 and no memory decode buffer.

`xglMoviePlay` decodes one frame.

1. When channel 4 is idle, it resets the IPU, sets the thresholds, clears the bit position and restarts channel 4 where the last frame left off.
2. In the direct modes, for each strip of 16 lines it starts channel 3 (from the IPU) into one of two image buffers with `myDmaDirectFromIPU`, issues the decode command (FDEC of the picture header byte, then IDEC) on the first strip, builds the GS upload of the strip with `make_gstrans` (macroblocks as in the Sofdec chain, aimed at the first or the second frame buffer or at a given BITBLTBUF) and sends it on the GIF channel while the next strip decodes. A strip waits for channel 3 with a bounded poll.
3. In the memory mode, it decodes each strip to the scratchpad (or a given buffer), logs `"ipu time out:%d"` when the poll runs out, and reorders the macroblocks into a linear image in memory.
4. It skips the 32-bit start code of the next picture, counts the frame and, at the end of the stream, stops the channels or rewinds with `xglMovieRewind` when looping. Otherwise it saves the stream position (address, quadwords, tag and bit position) for the next call.

`xglMovieIpuReset` stops channel 4, resets the IPU and clears its bit buffer. The file also holds `xglMcInitial`, the memory card initialisation, which belongs to the [save data page](../architecture/save-data.md), and the channel helpers `setD3_CHCR` and `setD4_CHCR`. `gMoviePathPrefixText` (`mov\`), used by the Sofdec layer, is stored in this file as well.

## Narrated events

`src/main/NarrEv.c` plays narrated picture shows: still pictures that fade in and out over a black screen while a narrator speaks and the text appears line by line. The assert texts name the main state `g_sEpisode` and the script reader `psEpReadScript(pszEpisode[nEpisode], pWork)`. The Data mode of the title screen offers them as summaries of the story so far: `dataMode.c` calls `narrEvPlayEpisode(0)`, `narrEvPlayEpisode(1)` and `narrEvPlayEpisode(3)` from three states of its Data menu, see [The narrated episodes](../game/database-viewer.md#the-narrated-episodes).

| Episode | Script | Logo | Called from |
| --- | --- | --- | --- |
| 0 | `mnu/pse/episode1.txt` | `logo_ep1.tm2` | Data menu, row 2 |
| 1 | `mnu/pse/episode2.txt` | `logo_ep2.tm2` | Data menu, row 3 |
| 2 | `mnu/pse/ep_action.txt` | `logo_act.tm2` | Not called |
| 3 | `mnu/pse/ep_pp.txt` | `logo_pp.tm2` | A fifth case of the Data menu (row 4) that the cursor cannot reach, because the menu ends at row 3 |
| 4 | `mnu/pse/test.txt` | `logo_test.tm2` | Not called |

Episodes 0 and 1 are the summaries of Episode I and Episode II. The names `ep_pp` and `logo_pp` fit Xenosaga: Pied Piper, the mobile episode of the series, which is the likely subject of episode 3. The code that would play it is still there, but no row of the menu leads to it, and its script on the disc is a stub of three cuts that shows Japanese test text. `ep_action` and `test` are not reachable either, and their pictures are not on the discs. The scripts, their message files and what is missing are listed on [Text and fonts](../formats/text-and-fonts.md). The logo files are read from `mnu/pse/<lang>/`.

### The episode script

A script is a text file of directives, read by `narrEvParseScript` into a buffer of 0x19000 bytes.

| Directive | Meaning |
| --- | --- |
| `#MAXCUT %d` | Number of cuts. Each cut gets a record of 0x290 bytes. |
| `#MESFILE %s` | The message file, read from `mnu/pse/<lang>/%s` |
| `#CUT %d` | Starts the directives of cut n |
| `#ADX %s` | The narration track of the cut (record +0x250) |
| `#IMG_READ %d %s` | Picture slot (0 to 3) and file name, read from `mnu/pse/` |
| `#IMG_FRAME %d %d %d %d %d` | Picture slot, start time, x, y and scale in percent. The start time is a frame count (1/60 s) from the start of the cut: the cut timer that `narrEvIncrementCounter` raises once per frame is set back to 0 by `narrEvAdvanceWhenIdle` when a cut begins. The picture covers x to `x + 512 × scale / 100` and y to `y + 448 × scale / 100`. |
| `#IMG_ANIM %d %d` | Picture slot and fade duration n. The alpha moves by `128 / n` per frame. |

The message file is a list of `#MESSAGE %d` blocks. `narrEvLoadEntryText` copies each block into a text area of 0x7EC (2028) bytes. Lines end with CR LF.

### Playback

`narrEvPlayEpisode(n)` sets one picture per vertical blank, allocates the sound work buffer of slot 0 (assert `"g_sEpisode.pSoundBuf"`) and a 0x1000-byte text work area, reads the script and the message file, decodes the pictures of the first cut (JPEG files decoded into buffers of 0xE0000 bytes by the read jobs `narrEvReadJob*` of this file), loads the logo and installs `narrEvDrawHud` as the frame callback. Then it loops until CROSS (0x40) is pressed or the last cut is done.

1. `narrEvIncrementCounter` advances the cut timer unless it is paused. The frame callback feeds this timer to `narrEvEnvelopeTableUpdate`, which drives the start times and fades of the pictures. The narration of the cut plays in sound slot 0.
2. While slot 0 reports status 5 (the narration has finished), a wait counter rises.
3. CIRCLE (0x20) shows all lines of the cut at once, or when all are shown, sets the wait counter to 30 to move on.
4. When the disc is idle, the wait counter has reached 30 and all lines are shown, `narrEvAdvanceWhenIdle` releases the pictures of the cut, moves to the next cut, decodes its pictures and preloads those of the cut after it.

`narrEvDrawHud` draws the text. One more line of the cut appears every 60 frames. The newest line fades in with an alpha of `timer × 2.1333`, which reaches 128 after 60 frames, while the older lines stay at full alpha. The first line alone is drawn at (20, 40). Once two or more lines are shown, the block is drawn at x 20 and y `224 - 18 × lines of the cut`, which centres the whole cut around line 224 at 36 pixels per line. The x of the block has no effect on the lines: `narrEvCopyEntryText` gives every line a header that sets its x to 255 minus half of its width, so each line is centred on the screen. Then the frame callback sets up a sprite of the full screen and uploads the current picture with `narrEvUploadPicture`. The pictures are drawn as sprites by `narrEvDrawEnvelopeSprite` with the alpha of their envelope.

At the end it stops sound slot 0, releases all pictures, frees every buffer, loads font set 1 and sets one vertical blank per picture. `narrEvCatPictureTest` is a developer test that decodes `_prog/iwase/cat.jpg`.

```mermaid
sequenceDiagram
    participant DB as Database screen
    participant NE as narrEvPlayEpisode
    participant CD as Disc and JPEG jobs
    participant S0 as Sound slot 0
    participant H as narrEvDrawHud
    DB->>NE: episode 0, 1 or 3
    NE->>CD: script, messages, cut 0 pictures, logo
    loop every frame until CROSS or last cut
        NE->>S0: narration of the cut (#ADX)
        H->>H: one more line every 60 frames<br/>picture fades by envelope
        S0-->>NE: status 5, wait counter rises
        NE->>CD: next cut pictures when idle
    end
    NE->>DB: buffers freed, font set 1
```

## Other screens in game_movie.c

Several full-screen pictures of the game live in `src/main/game_movie.c`. They belong to other subjects and are described here only as far as the file goes.

- The game over screen `gameOverScreen` decodes `mnu\xx\gameov1.jpg` (with the language code in place of `xx`), fades it in, waits at least 121 frames for START or CIRCLE and fades out. It is started from `gameStopTasks` in `src/main/gameScene.c`. See the [title and boot page](../game/title-and-boot.md).
- The intermission screen `intermissionScreenRun` shows a numbered picture `mnu\intm\NN.jpg` with its text entries between story parts, over the music `sys\system08`. It is queued by the native `setIntermis` and shown by `gameLoadMapStep`. CIRCLE opens the save screen (`saveScreenRun(4)`) and leaves when a save was made. CROSS plays the sound list `sys\system09` and `sys\system10` and shows a confirmation text, where CIRCLE leaves without saving and CROSS returns. When the save state index is 0xF0 at the end, the disc change screen asks for disc 2.
- The disc change screen `discChangeScreenRun` loads `mnu\diskchg.bin` and the text `mnu\xx\discchg.txd` and waits until the requested disc (1 or 2) is in the drive, showing a status text for each drive state. A soft reset quits.
- The synopsis `synopsisShow`, `synopsisLoad`, `synopsisViewer` and `GameSynopsisCrossfadeWait` show the story so far: a background `mnu\syno\NNN.jpg` picked from a table of story progress thresholds, the overlay `mnu\xx\syno.png` and the text `mnu\xx\synopsis.txd`, with a cross-fade between two text blocks. `Game` in `src/main/gameLoop.c` calls `synopsisShow` every time the game loop starts. See the [title and boot page](../game/title-and-boot.md).
- `movieFontIconDraw` draws the button icons that the font inserts into text, as 18 × 17 sprites, and `captionTableRelocate` with `screenTextTableLoad` load the text tables of these screens.

## How the parts fit together

The last diagram places the files of this page between the script VM above and the libraries below.

```mermaid
flowchart TD
    VM["Script VM natives<br/>event, mpeg2, setIntermis"] --> EV["EventViewer.c<br/>run loop, boot, pacing"]
    VM --> GM["game_movie.c<br/>moviePlayWithCaptions"]
    SC["gameScene.c<br/>scene state 4"] --> EV
    DBS["dataMode.c<br/>database"] --> NE["NarrEv.c<br/>episode summaries"]
    EV --> XE["XenoActorEvent.c<br/>clusters, frame step, sync"]
    EV --> RI["XenoActorEvent_ReadItem.c<br/>.xep pack, costumes"]
    XE --> EF["XenoActorEvent_Effect.c<br/>effect groups"]
    XE --> BS["eventClusterRecords.c<br/>record walkers, reset"]
    XE --> RR["xglCdReadRing.c<br/>cluster ring"]
    EV --> CAP["captions<br/>game_movie.c"]
    GM --> CAP
    GM --> MP["moviePlayer.c<br/>Sofdec layer"]
    XE --> LIB["actors, Ti animation, sef effects,<br/>filters, pxy models, sound slots"]
    EF --> LIB
    MP --> CRI["CRI Sofdec / ADX"]
```
