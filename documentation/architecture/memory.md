# Memory management

Xenosaga Episode III runs in the 32 MiB of main memory of the PlayStation 2
Emotion Engine (EE). The game divides that memory by convention, with fixed
addresses chosen in the code. The executable and its static data fill the
bottom 9 MiB. A 1 MiB window of fixed work buffers lies under the overlay
slot, the packet buffers for the graphics hardware follow the slot, and the
upper 18 MiB, from `0x00E00000` to the end of memory, belong to one large
allocator, the pool.

The pool is the centre of memory management in this game. Every file that the
field, the battle engine, the event player or a viewer loads goes into a pool
block. Each block carries a small header with tag words, and the game uses
those words to find a resident file by its key and to free whole groups of
blocks at once. A second, simpler allocator serves the menu screens in the
fixed window, and a third one, the `RgHeap` family, holds the matrices of
the actors. Large tables that must always be present, such as the font, the
system messages and the actor records, are plain static arrays of the
executable.

Two kinds of memory are reused every frame: the packet buffers and the
scratchpad. Three more kinds are not owned by the EE: the memory of the IOP,
of the sound chip and of the Graphics Synthesizer (GS). The game uses the IOP's
memory as an extra store for sound data, through a small module of its own.

[← Back to the overview](../README.md)

## Source files

| File | Contents |
| --- | --- |
| `src/main/poolBlock.c` | The pool: `poolInit`, `poolBlockAlloc`, `poolBlockFree`, `poolBlockResize`, the tag word functions `poolBlockTagWordGet`, `poolBlockTagWordSet`, `poolBlockFindByTag`, the group release functions `poolReleaseMatching` and `poolReleaseNonMatching`, `poolBlockLargestFree` and the walk `poolBlockWalkReport`. Its small data also holds the file name codes that `src/main/xc_decode.c` uses |
| `src/main/memPool.c` | The menu pool `memPool*` in the fixed window, the load completion flags (`completionRequestStart` and its flag functions) and the digit counter `unsignedDecimalDigits` |
| `src/main/systemMessageTable.c` | The system message table: `messageTextGet` and the two functions that switch it on and off |
| `src/main/heap_test.c` | The `RgHeap` allocator with its six heaps, its checks and dumps, and the windows of the heap viewer |
| `src/main/ioRpc.c` | The client of the studio's IOP module `IOPSUB`: remote calls that park data in IOP memory and fetch it back |
| `src/main/assert_fail.c` | The assertion and error reporters, the bind of the `IOPSUB` server, and the constant tables of zlib's `inflate` |
| `src/main/traceLog.c` | `tracePrint` and the empty `LOG` functions |
| `include/main/poolBlock.h` | The role values `POOL_TAG_*` of the pool blocks |
| `include/main/systemMessageTable.h` | `messageTextGet` and `systemMessageTableEnable` |
| `include/main/assert_fail.h` | The assertion functions and `iopSubBindRpcServer` |
| `include/main/sce_sif.h` | The SIF client record that `src/main/ioRpc.c` and `src/main/assert_fail.c` use |
| `src/main/control_entry.c` | `InitializeSystem`, which places the packet buffers and starts every subsystem |
| `src/main/stageState.c` | The memory banks of the field (`memoryBanksReserve`, `memoryBanksReset`, `poolBlockAcquireByTag`) and the default pool range |
| `src/main/gameScene.c` | `gameSetupSceneMemory`, which sets up the banks for each kind of scene |
| `src/main/gameLoop.c`, `src/main/gameLoopRuntime.c` | The full reset of a play session, the sound work block, the resident tables and the IOP sound stores |
| `src/main/xc_decode.c` | `xcLoadToPool`, which allocates a pool block for a file and starts its read |
| `src/main/xenoActor.c` | The actor pool and `XenoActorInitHeap`, which installs `RgHeap` 5 |
| `src/main/playerSpawner.c` | The resident file buffers in the data section |
| `src/main/xgl_cd.c` | `xglCdLoadOverlay`, which clears and fills the overlay slot |
| `src/main/Packet.c` | The two packet buffers (described in [rendering.md](rendering.md)) |
| `src/main/sound_driver.c` | The stream work buffers and the IOP work area of the sound driver |
| `src/ov02/battle_scene.c` | The pool of the battle engine |
| `src/ov04/minigame_main.c` | The pool and the moved packet buffers of the minigame |

## The EE memory map

The main executable `SLUS_213.89` is linked for `0x00120000`. Its code
section `.text` runs to `0x003172E8` and is followed by the VU microcode
section `.vutext` (`0x003172F0` to `0x00319820`). The data group starts
at `0x00319880` with `.data` (`0x1FC264` bytes), then come the
constructor lists, the VU data `.vudata` at `0x00515B00`, `.rodata` at
`0x00527800`, `.lit4`, `.sdata` at `0x00550280` and `.sbss` at
`0x00551380`. The last section is `.bss`, which starts at `0x00551600`
and is `0x3BF3C8` bytes long. The program image therefore ends at
`0x009109C8`.

Inside each section the game's own code or data comes first and the library
parts follow it, with two exceptions at the start of `.text`. The table
shows where the library parts of the data sections begin. The code zones are
listed in [runtime-libraries.md](runtime-libraries.md#library-zones).

| Section | Game part | Library part |
| --- | --- | --- |
| `.data` | `0x00319880` to `0x004EC8C0` (8 bytes of zlib data sit at `0x004C7C58`) | Sony SDK from `0x004EC8C0`, CRI from `0x004EE050`, SNDF client from `0x00513440`, C runtime from `0x00515378` |
| `.rodata` | `0x00527800` to `0x00542DF8` (zlib and its tables sit at `0x00540500`) | Sony SDK from `0x00542DF8`, SNDF client from `0x0054CDF0`, C runtime from `0x0054D9B0` |
| `.bss` | `0x00551600` to `0x008E8880` | Sony SDK from `0x008E8880`, CRI from `0x008F0848`, SNDF client from `0x00905140`, C runtime from `0x009105A0` |

Many of the game's buffers are static arrays in these sections. The effect
system, the font, the actor pool, the disc directories and the sound driver
each own more than 100 KiB of `.bss` (see
[Static buffers](#static-buffers)). Five resident file buffers, 692 KiB
together, sit in `.data`.

The main stack lies below the image. The start-up code at the entry point
`0x00120008` calls the kernel's `SetupThread` (syscall 60) with the stack
base `0x00100000` and the size `0x20000`, so the stack takes the 128 KiB from
`0x00100000` to `0x00120000`. It then calls `SetupHeap` (syscall 61) with the
end of the image, `0x009109C8`, and the size `0x10000`, which gives the C
library heap the first 64 KiB after the image. The rest of the range up to
`0x00980000`, about 380 KiB, is not assigned by any game function.

From `0x00980000` to `0x00A80000` lies the **fixed window**, 1 MiB that
the game uses through fixed addresses: the menu pool, the stream buffers of
the field, the model buffers of the battle engine and several viewers. It is
described in [The fixed window](#the-fixed-window).

The **overlay slot** starts at `0x00A80000`. All three overlays are linked
for this address, so only one of them can be in memory at a time.
`xglCdLoadOverlay` in `src/main/xgl_cd.c` clears `CD_OVERLAY_BYTES`
(`0x80000`) bytes at `CD_OVERLAY_ADDRESS` (`0x00A80000`) before it loads
an overlay, so the slot reaches to `0x00B00000`.

The **packet buffers** follow at `0x00B00000`. `InitializeSystem` calls
`xglPacketInitDoubleBuffer(0xB00000, 0x180000, 50.0f)`, which makes two
halves of 1.5 MiB that end at `0x00E00000`.

The **pool** covers the rest. The field, the battle engine and the minigame
each start it with `poolInit(0xE00000, 0x1200000)`, which hands it the 18 MiB
from `0x00E00000` to `0x02000000`, the end of main memory. Before the first
play session, while the logo and title overlay runs, no pool exists and the
upper memory is plain scratch space at fixed addresses.

The layout below shows all regions with the file or function that owns each
of them.

```
0x00000000 ┌──────────────────────────────────────────┐
           │ EE kernel, not used by game code         │
0x00100000 ├──────────────────────────────────────────┤
           │ main stack, 128 KiB (crt0)               │
0x00120000 ├──────────────────────────────────────────┤
           │ .text: crt0, CRI, SNDF client, game,     │ runtime-libraries.md
           │ zlib/libpng, game, Sony SDK, C runtime   │
0x003172F0 ├──────────────────────────────────────────┤
           │ .vutext (VU microcode)                   │
0x00319880 ├──────────────────────────────────────────┤
           │ .data: resident file buffers (692 KiB),  │ playerSpawner.c
           │ tables of the game, library data         │
0x00515B00 ├──────────────────────────────────────────┤
           │ .vudata .rodata .lit4 .sdata .sbss       │
0x00551600 ├──────────────────────────────────────────┤
           │ .bss: effect memory, font, actor pool,   │
           │ RgHeap arenas, disc directories ...      │
0x009109C8 ├──────────────────────────────────────────┤
           │ C library heap, 64 KiB (crt0)            │
0x009209C8 ├──────────────────────────────────────────┤
           │ not assigned by game code                │
0x00980000 ├──────────────────────────────────────────┤
           │ fixed window, 1 MiB                      │
           │  menus: memPool                          │ memPool.c
           │  field: stream buffers                   │ gameLoopRuntime.c
           │  battle: model buffers                   │ battle_model_load.c
0x00A80000 ├──────────────────────────────────────────┤
           │ overlay slot, 0x80000 bytes              │ xglCdLoadOverlay
           │  OV01 ends at 0x00A85570                 │
           │  OV04 ends at 0x00ABF6A4                 │
           │  OV02 ends at 0x00AC90D4                 │
0x00B00000 ├──────────────────────────────────────────┤
           │ packet half 0 (1.5 MiB)                  │ Packet.c
0x00C80000 ├──────────────────────────────────────────┤
           │ packet half 1 (1.5 MiB)                  │
0x00E00000 ├──────────────────────────────────────────┤
           │ pool, 18 MiB                             │ poolBlock.c
           │  field: memory banks, loaded files       │ stageState.c
           │  battle: models, motions, effects        │ battle_scene.c
           │  minigame, viewers: their own pools      │
           │ (before the first session: scratch for   │
           │  the logo, the title movie, the master   │
           │  sound bank)                             │
0x02000000 └──────────────────────────────────────────┘
```

The table lists the allocation schemes that the rest of this page describes.

| Scheme | Region | Freed by | Section |
| --- | --- | --- | --- |
| pool, best fit with tags | `0x00E00000`–`0x02000000` (18 MiB) | `poolBlockFree`, `poolReleaseMatching`, `poolInit` | [The pool](#the-pool) |
| memory banks | named pool blocks | `memoryBanksReset` | [Memory banks of the field](#memory-banks-of-the-field) |
| menu pool, stack-like | `0x00980000`–`0x00A80000` | `memPoolFree`, `memPoolReset` | [The menu pool](#the-menu-pool) |
| fixed addresses | the fixed window and upper memory | not managed | [The fixed window](#the-fixed-window) |
| `RgHeap` best fit | six heaps, by id | `RgHeapFree` | [RgHeap](#rgheap) |
| static arrays | `.data` and `.bss` | never | [Static buffers](#static-buffers) |
| packet attribute cursor | upper half of each packet buffer | reset every frame | [Packet buffers](#packet-buffers) |
| fixed offsets | scratchpad `0x70000000` | not managed | [The scratchpad](#the-scratchpad) |
| IOP stores | IOP memory, through `IOPSUB` | the IOP module | [IOP memory](#iop-memory) |

The diagram shows which allocator serves which part of memory and which
subsystems draw from it.

```mermaid
flowchart LR
    subgraph STATIC["Program image"]
        RES["resident file buffers<br/>font, messages, scene files"]
        AP["XenoActorDefaultPool<br/>128 actors"] --> RG5["RgHeap 5<br/>actor matrices"]
        HA["heapArenas"] --> RG0["RgHeap 0 to 4<br/>2 KiB each"]
    end
    subgraph FIX["Fixed window 0x00980000"]
        MP["memPool<br/>menu screens"]
        FB["stream and model buffers<br/>at fixed addresses"]
    end
    subgraph PKT["Packet buffers 0x00B00000"]
        CH["DMA chain"]
        AT["attribute area"]
    end
    subgraph UP["Pool 0x00E00000"]
        PL["poolBlockAlloc"] --> BK["memory banks<br/>0xCF tags"]
        PL --> LD["xcLoadToPool<br/>loaded files"]
        PL --> SW["sound work<br/>ADX streams"]
        PL --> MV["movies, event viewer,<br/>decode screens"]
    end
    subgraph IOP["IOP memory"]
        ST["IOPSUB stores"]
    end
    FB -- "ioRpcPostRecord" --> ST
    ST -- "ioRpcFetchBlock" --> FB
```

## Start-up

Memory comes to life in a fixed order. The program entry of the game is
`gameBootAndScreenLoop` in `src/main/control_entry.c`, the function that
the start-up code calls as `main`. It first calls `bootRuntimeSetup`, a
routine of the C runtime zone, then stores `argc` and `argv`, calls
`BootDisplay` (the first function of overlay 1, whose body is empty) and
calls `InitializeSystem`.

`InitializeSystem` reboots the IOP with `cdrom0:\IOP\IOPRP300.IMG;1`, resets
the IOP heap service with `sceSifInitIopHeap` and loads the IOP modules (see
[runtime-libraries.md](runtime-libraries.md#iop-modules-on-the-disc)). Then it
starts the EE side in this order:

1. `xglCdInitial` asks the IOP for `0x20080` bytes of IOP memory for the disc
   stream buffer and reads the archive directories into the static buffer
   `xglCdDirectoryBuffer` (196,608 bytes from `0x00867580`, although the
   array is declared with 37,504 bytes, see
   [Files and resources](files-and-resources.md)).
2. `soundDriverSetup` hands the SNDF sound driver its work area on the IOP,
   `0x35100` bytes at IOP address `0x1D9000` (`SOUND_IOP_WORK_SIZE` and
   `SOUND_IOP_WORK_ADDRESS` in `src/main/sound_driver.c`).
3. The pad, memory card, DMA and interrupt modules start. They use static data
   only.
4. `iopSubBindRpcServer` binds the remote call server of the module
   `IOPSUB` (see [IOP memory](#iop-memory)).
5. `xglGeometryInit`, then `xglPacketInitDoubleBuffer(0xB00000, 0x180000,
   50.0f)` sets up the two packet buffers.
6. The render and font modules start, `moviePlayerSetSize` sets the movie
   size to 512 x 448, and `systemStateInit` in
   `src/main/padStatus.c` points two text buffers of the font module into the
   scratchpad, switches the message table off (see
   [The system message table](#the-system-message-table)) and resets the scene
   state, the new game state and the memory card options.

Back in `gameBootAndScreenLoop`, `seLoadMasterBank` in
`src/main/sound_driver.c` reads the master sound bank `snd\dat\Master.dap`
to the fixed address `0x01F00000` and installs it as bank 0. No pool exists
yet, so the top of memory is free for that. The logo overlay `OV01`, which
the executable carries as a fourth loadable segment, is already in the slot.
`LogoFirst` and its slide show `logoShowSlides` in `src/ov01/logo.c` read
`mnu\credit.bin` to `0x00E00000` and decode its JPEG bands one after the
other from `0x00F00000`, 1 MiB apart. At the end of the slides the same
function loads the resident files into their static buffers (see
[Static buffers](#static-buffers)). The title screen plays its background
movie with a Sofdec work area at `0x01400000`.

The pool comes last. `Game()` in `src/main/gameLoop.c` runs
`gameRuntimeFullReset` as the first step of a play session, and that
function calls `poolInit(0xE00000, 0x1200000)`, takes the first memory bank
with `memoryBanksReserve(1)` and queues the load of a resident table into it.

```mermaid
sequenceDiagram
    participant M as gameBootAndScreenLoop
    participant S as InitializeSystem
    participant I as IOP
    participant L as OV01 logo and title
    participant G as Game()
    M->>M: bootRuntimeSetup, BootDisplay
    M->>S: InitializeSystem
    S->>I: reboot with IOPRP300.IMG, load modules
    S->>I: xglCdInitial: 0x20080 bytes of IOP memory
    S->>I: soundDriverSetup: SNDF work at IOP 0x1D9000
    S->>I: iopSubBindRpcServer (IOPSUB)
    S->>S: packet buffers 0x00B00000, 2 x 0x180000
    S->>S: systemStateInit
    M->>M: seLoadMasterBank: Master.dap at 0x01F00000
    M->>L: LogoFirst
    L->>L: credit.bin at 0x00E00000, bands from 0x00F00000
    L->>L: resident files into .data buffers
    M->>L: Title (movie work at 0x01400000)
    L->>G: a play session starts
    G->>G: gameRuntimeFullReset: poolInit(0xE00000, 0x1200000)
    G->>G: memoryBanksReserve(1), resident table load
```

## Static buffers

The largest static objects of the executable are buffers that some module
keeps for the whole run. The table lists the parts of `.bss` that are larger
than 100 KiB, by the source file that owns them.

| File | Start | Bytes | Main contents |
| --- | --- | --- | --- |
| `src/main/seft.c` | `0x0065DB20` | 1,108,320 | The effect record pool, the effect slots, the line data block and the particle allocator pool `gSefPtAllocatorPool` (see [sef.md](../libraries/sef.md)) |
| `src/main/xgl_font.c` | `0x007E7E00` | 521,600 | Font module state and glyph buffers (see [fonts-and-text.md](../libraries/fonts-and-text.md)) |
| `src/main/xenoActor.c` | `0x00771280` | 485,888 | The actor pool `XenoActorDefaultPool` and the matrix heap `XenoActorHeapMemory` |
| `src/main/xgl_cd.c` | `0x00867580` | 213,760 | Archive directories `xglCdDirectoryBuffer`, the directory cache, the driver state |
| `src/main/sdv.c` | `0x0062F830` | 185,232 | The effect sequence driver's work (see [sdv.md](../libraries/sdv.md)) |
| `src/main/sbNativeOwners.c` | `0x005815C0` | 147,504 | A file buffer and a block buffer of the script natives, and the sound cue storage (see [natives.md](../scripting/natives.md)) |
| `src/main/rg_dispmodel.c` | `0x0055E5C0` | 143,184 | The display model table `gMapUnitTable` and the light set buffer (see [pxy.md](../libraries/pxy.md)) |
| `src/main/sound_driver.c` | `0x0089BF00` | 131,120 | Sound driver work words and the remote call block of `IOPSUB` |
| `src/main/nml_model_set.c` | `0x008C28B0` | 130,496 | Render state of the model library, the bounding sphere buffer and the draw entry table `gPxyDrawEntryTable` (see [pxy.md](../libraries/pxy.md)) |
| `src/main/fieldAiSlots.c` | `0x005A8180` | 102,464 | The slot memory block, a stream section buffer and a stream work buffer of the field actors (see [actors.md](../libraries/actors.md)) |

The actor pool is a classic fixed pool. `XenoActorPoolInitDefault` in
`src/main/xenoActor.c` calls `XenoActorPoolInit(XenoActorDefaultPool,
128)`, which lays out 128 actor records of `XENO_ACTOR_POOL_STRIDE`
(`0x6D0`) bytes, then a table `XenoActorActiveTable` with one word per record,
and initialises every record. It then calls `XenoActorInitHeap` with the
static `XenoActorHeapMemory` (`0x007A7C80`) and `0x40000` bytes, which
becomes `RgHeap` 5 (see [RgHeap](#rgheap)). The actors themselves are
described in [actors.md](../libraries/actors.md).

Five more buffers sit in `.data` of `src/main/playerSpawner.c`, and two in
the files that read them. They are filled from the disc by the logo overlay at
the end of `logoShowSlides`, each through `xcLoadFile` with a file key, and
they stay in memory until the program ends. `xglMcLanguageCycle` in
`src/main/optionsSceneReturn.c` reloads the font, the two scene mode files and the
message table when the setting `language` of the system data changes, which
shows that the content of these files depends on that setting.

| Buffer | Address | Bytes | File key | Contents |
| --- | --- | --- | --- | --- |
| `gCharacterFaceTable` | `0x0031A5C0` | 32,768 | `0x03100001` | The facial motion file `mot\face_all.fap`, the face table that the character models take as resource 9 |
| `gMenuAtlasBuffer` | `0x003225C0` | 266,240 | `0x09000001` | The menu atlas picture `mnu\us\window0.xtx`. The font files go to another buffer, see [Fonts and text](../libraries/fonts-and-text.md) |
| `gFieldEffectPackage` | `0x003635C0` | 196,608 | `0x04000002` | The effect package of the field, `ef\esp\us\cfdef.esp` (see [sef](../libraries/sef.md)) |
| `gSceneMode0File` | `0x003935C0` | 196,608 | `0x04000001` | The default effect package, `ef\esp\us\default.esp` |
| `gSystemMessageTable` | `0x003C35C0` | 16,384 | `0x09000004` | The system message table |
| `gMenuBgFile` | `0x003C75C0` | 40,960 | `0x09010004` | A packed table read through `src/main/menuBackground.c` |
| `gSkillBgFile` | `0x003D15C0` | 45,056 | `0x09010003` | Two optional blocks resolved by `src/main/skillBoardBackground.c` |

The file keys and the way a key becomes a file name are described in
[files-and-resources.md](files-and-resources.md).

### The system message table

`src/main/systemMessageTable.c` is the reader of `gSystemMessageTable`. The
16 KiB block holds the system message table, a
list of short texts that the loading screen, the key guide and several menus
print. The file has three functions and two pointers:

| Function | Effect |
| --- | --- |
| `systemMessageTableEnable` | Sets `gSystemMessageTableStart` and `gBufferCursor` to `gSystemMessageTable`, which makes the table readable |
| `systemMessageTableDisable` | Sets both pointers to 0, which makes every lookup return the empty string |
| `messageTextGet(index)` | Returns the text of message `index` |

The table format is simple. Word 0 is the number of messages. Word
`index + 1` is the offset of message `index` from the start of the table.
`messageTextGet` returns the empty string when `gSystemMessageTableStart` is 0, when
`index` is negative and when it is not below the count. Otherwise it returns
the table address plus the offset.

```
gSystemMessageTable (0x003C35C0, 16 KiB)
+0x0000  count                       number of messages
+0x0004  offset of message 0         from the table start
+0x0008  offset of message 1
 ...
+4*count offset of message count-1
         text of message 0 \0
         text of message 1 \0
         ...
```

`systemStateInit` calls `systemMessageTableDisable` at boot, so no message
is available until the table has been loaded. `gameRuntimeFullReset`, the
main menu (`src/main/mainMenu.c`), the save screen
(`src/main/saveScreen.c`), `src/main/shopScreen.c`,
`src/main/sceneList.c`, `src/main/battleResultScreen.c` and
`src/ov02/battle_counters_dump.c` call `systemMessageTableEnable` when they
start, and the main menu also calls `systemMessageTableDisable`. `gBufferCursor` is
written by both functions and read by no code. Sixteen source files read
messages. The one with the most calls (26) is the battle result screen of
`src/main/battleResultScreen.c`, which adds the experience and skill points (see
[party-and-growth.md](../game/party-and-growth.md)). The key guide of `src/main/keyGuide.c` reads
its button names from messages `0x1E` to `0x2C`, and the loading screen of
`src/main/controllerScreen.c` builds its cards from messages `0x172` to
`0x179` combined with those button names. Text drawing is described in
[fonts-and-text.md](../libraries/fonts-and-text.md).

## The pool

The pool of `src/main/poolBlock.c` is a general allocator for one large
region. It keeps every block, used or free, in one doubly linked list in
address order. Each block starts with a header of `0x40` bytes and the
payload follows directly. Sizes are counted in units of 64 bytes, the size of
the header, so a block of `n` units takes `n + 1` units of memory with its
header. All payloads are therefore aligned on 64 bytes, which suits the DMA
transfers and the 128-bit loads that the game uses on loaded files.

Only one pool exists at a time. Its head is `gPoolActiveTagHead` and its
size in units is `gPoolTotalUnits`, both in the small data section of the
file. A call to `poolInit` throws the whole previous content away without
freeing anything, which is how the game resets its memory between modes.

### The block header

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `0x00` | `u16` | `magic` | `0xAAAA` (`POOL_BLOCK_MAGIC_LIVE`) for a used block, `0x1111` (`POOL_BLOCK_MAGIC_FREE`) for a free one |
| `0x02` | `u8[2]` | `unk_02` | Not used by any pool function |
| `0x04` | `s32` | `blockUnits` | Payload size in 64-byte units, without the header |
| `0x08` | `PoolBlockTag *` | `prevTag` | Previous block in address order, 0 for the first |
| `0x0C` | `PoolBlockTag *` | `nextTag` | Next block in address order, 0 for the last |
| `0x10` | `s32[12]` | `tagWords` | Tag words. The game uses words 0 to 2 |
| `0x40` | | payload | The address that `poolBlockAlloc` returns |

The magic is the only check of a header. A block whose magic is neither
value stops the walks of the allocator: `poolBlockAlloc` gives up its search,
`poolBlockLargestFree` returns 0 and `poolBlockWalkReport` returns at once.
The list is never repaired, so an overwritten header makes the rest of the
pool unreachable.

The three tag words in use have fixed roles across the whole game.

| Word | Written by | Meaning |
| --- | --- | --- |
| 0 | `xcTagBlockAndNotify` in `src/main/xc_decode.c`, when a read into the block ends | The resource key of the file in the block. 0 while the block holds nothing |
| 1 | `poolBlockTagWordSet(block, 1, role)` by the owner | The role of the block, a value of the form `0xCFxxxxxx` such as `0xCF010000` for the map bank. 0 for a block without a role |
| 2 | the effect loader | For an effect parameter block (role `0xCF102000`) the effect number |

`poolBlockAlloc` clears words 0 to 2 of every new block. The remaining nine
words are never read.

The memory of an 18 MiB pool with a few blocks looks like this.

```
0x00E00000 ┌────────────────────────────┐
           │ header  magic 0xAAAA       │  64 bytes
           │ blockUnits 0x4000          │
           │ prev 0  next ──────────┐   │
           │ tag0 key  tag1 0xCF800000 │
0x00E00040 ├────────────────────────┼───┤
           │ payload, 1 MiB         │   │  sound work
0x00F00040 ├────────────────────────▼───┤
           │ header  magic 0xAAAA       │
           │ tag1 0xCF801000            │
0x00F00080 ├────────────────────────────┤
           │ payload 0x39800            │  resident table
0x00F39880 ├────────────────────────────┤
           │ header  magic 0x1111       │
0x00F398C0 ├────────────────────────────┤
           │ free payload, the rest     │
           │ of the region              │
0x02000000 └────────────────────────────┘
```

### Allocation

`poolBlockAlloc(size)` turns the size into units, rounding up, and looks for
the best fit. It walks the whole list and remembers the free block with the
fewest units that still holds the request. An exact fit ends the walk early.
When nothing fits, it returns 0. The callers check that value and give up in
their own way: an assertion in the event player, a skipped load in most other
places.

The chosen block becomes live, its three tag words are cleared and, when it is
larger than the request, the rest is cut off. The new free block starts right
after the payload, gets the remaining units minus one for its own header and
is linked in after the chosen block. A remainder of exactly one unit leaves a
free block with a payload of 0 units, which the allocator keeps.

```mermaid
flowchart TD
    A["poolBlockAlloc(size)"] --> B["units = (size + 0x3F) / 64"]
    B --> C["walk the list from gPoolActiveTagHead"]
    C --> D{"magic of the block"}
    D -- "0x1111 free" --> E{"blockUnits >= units and<br/>smaller than the best so far?"}
    E -- yes --> F["remember it"]
    F --> G{"exact fit?"}
    G -- yes --> H
    G -- no --> C
    E -- no --> C
    D -- "0xAAAA live" --> C
    D -- "anything else" --> R["poolBlockWalkReport, stop"]
    R --> H
    C -- "end of list" --> H{"found a block?"}
    H -- no --> Z["return 0"]
    H -- yes --> I["magic = 0xAAAA, clear tag words 0 to 2"]
    I --> J{"larger than units?"}
    J -- yes --> K["new free block after the payload<br/>with the remaining units - 1"]
    J -- no --> L
    K --> L["return header + 0x40"]
```

### Freeing

`poolBlockFree(payload)` ignores a null pointer and a block whose magic is
not `0xAAAA`. A double free is therefore harmless. The block becomes free and
is merged with its neighbours. First a free successor is absorbed: its units
plus one for its header are added and the list skips it. Then, when the
predecessor is free, the block itself is absorbed into the predecessor in the
same way. The list never holds two free blocks in a row, so the walks in
`poolBlockAlloc` only see the free space in its largest possible pieces.

```mermaid
flowchart LR
    subgraph Before
        A1["free"] --- B1["live, being freed"] --- C1["free"] --- D1["live"]
    end
    subgraph After
        A2["one free block:<br/>A + header B + B + header C + C"] --- D2["live"]
    end
    Before --> After
```

### Resizing

`poolBlockResize(payload, size)` follows the usual rules of a `realloc`. A
size of 0 frees the block and returns 0, a null payload allocates. When the
size in units does not change, it only clears tag words 0 to 2. A larger size
allocates a new block, copies the old payload with `bcopy` and frees the old
block. A smaller size cuts the tail off as a free block in place and merges it
with a free successor. No code in the tree calls this function.

### Queries

| Function | Result |
| --- | --- |
| `poolBlockLargestFree()` | Size in bytes of the largest free block, 0 when the pool is full or broken |
| `poolLiveBlockPayloadSize(payload)` | Payload size in bytes of a live block, 0 for a null or a free block |
| `poolBlockTagWordGet(payload, n)` | Tag word `n` of a live block, -1 when the block is not live |
| `poolBlockTagWordSet(payload, n, value)` | Stores the word in a live block and returns 1, returns 0 otherwise |
| `poolBlockFindByTag(previous, n, expected, mask)` | The first live block after `previous` (or from the head when `previous` is 0) whose tag word `n`, masked with `mask`, equals `expected`. 0 when none matches |

`poolBlockFindByTag` is the most used function of the file. Its two usual
forms are `poolBlockFindByTag(0, 0, key, -1)`, which finds the block that
already holds a file, and `poolBlockFindByTag(0, 1, role, -1)`, which finds
the block of a role. The `previous` argument allows a loop over all blocks
that match, and the mask allows a search for a family of roles.

### Releasing groups

Two functions free many blocks at once by their tags. `poolReleaseMatching(n,
expected, mask)` frees every live block whose tag word `n`, masked, equals
`expected`. `poolReleaseNonMatching` frees every live block where the
masked word differs. Both start the walk again from the head after each free,
because the merge may have removed the next block from the list, and both
return the number of freed blocks.

The masks follow the structure of the role values. The top byte `0xCF`
marks a block with a role at all. The second byte names a bank and the low
half the block inside the bank. So `poolReleaseMatching(1, 0xCF010000,
0xFFFF0000)` frees the whole map bank, and `poolReleaseNonMatching(1,
0xCF000000, 0xFF000000)` frees every block without a role, which are the
files that loads placed in the pool without a fixed home.

### The pool walk

`poolBlockWalkReport` walks the live blocks and looks at each role. It skips
the sound work bank `0xCF800000`, the stage archive `0xCF080000` and the
effect blocks `0xCF102001`. For an effect parameter block (`0xCF102000`)
it asks `srsEffectPrepare` for the effect name in tag word 2 and finds the
last `\` in it, which would separate the file name from its folder. For
every other block it asks `xcKeyRecordName` whether tag word 0 is a known
resource key and then calls `xcKeyRecordSuffix` for it. The names it gathers
are not used afterwards: the function prints nothing in this build. It is the
memory report of a development build with its output removed.

The calls to it are still in place, and they show where the developers looked
at the pool: `gameRuntimeFullReset` and a debug pad check in `src/main/gameLoop.c`, the
end of every field frame in `partyResourcesUpdate`, the scene set-up of
`src/main/gameScene.c`, the battle loop, the battle test, the minigame, the
event player, the item reader of `src/main/XenoActorEvent_ReadItem.c`, the
decode viewer and the episode viewer of `src/main/NarrEv.c`. `poolBlockAlloc` also calls it when it meets a broken
header.

### File name codes

The small data of `src/main/poolBlock.c` also holds strings that belong to
the file name builder of `src/main/xc_decode.c`: the prefix `cf\`, 98
three-character codes and the suffix `.sb`. The codes are 22 of the form
`Bnn`, 8 `Mnn`, 3 `Snn`, one `A01`, 24 `Cnn` and 40 `Enn`. Two
unused zero words sit before `cf\`. How these codes become paths is
described in [files-and-resources.md](files-and-resources.md#resource-keys).

## Who uses the pool

The game starts the pool afresh for every major mode. The table lists every
call of `poolInit`.

| Caller | File | Start | Size | End |
| --- | --- | --- | --- | --- |
| `gameRuntimeFullReset` | `src/main/gameLoop.c` | `0x00E00000` | `0x1200000` | `0x02000000` |
| `memoryRangeInitDefault` | `src/main/stageState.c` | `0x00E00000` | `0x1200000` | `0x02000000` |
| `battleTestLoop` | `src/ov02/battle_scene.c` | `0x00E00000` | `0x1200000` | `0x02000000` |
| the battle test | `src/ov02/test.c` | `0x00E00000` | `0x1200000` | `0x02000000` |
| `minigameStart` | `src/ov04/minigame_main.c` | `MINIGAME_POOL_BASE`, `0x00E00000` | `MINIGAME_POOL_SIZE`, `0x1200000` | `0x02000000` |
| the event player | `src/main/EventViewer.c` | `0x00E00000` | `0x011B0000` | `0x01FB0000` |
| the decode screens | `src/main/dataMode.c` | `0x00F00000` or `0x00E00000` | `0x1100000` or `0x1200000` | `0x02000000` |
| `movieListScreen` | `src/main/movieList.c` | `0x00E00000` | `0xFEE50000` | see below |

The event player keeps the top `0x50000` bytes out of its pool, from
`0x01FB0000` (`gEventHeapTopAddress`), and also puts its text buffer
`gEventViewerTextBuffer` at the pool start `0x00E00000`. One start of the decode
screens, `dataModeRebuild`, places the pool 1 MiB higher at `0x00F00000`
and keeps the first MiB of the region outside it.
`movieListScreen` passes `0xFEE50000`, the negative of `0x011B0000`, which
is almost certainly a sign error. The pool then believes it is about 4 GiB
long. The screen only allocates the largest free block for a text list,
frees it again and takes a sound buffer at the start, so the error never
touches memory beyond the end.

The users of `poolBlockAlloc` fall into four groups.

| Group | Users |
| --- | --- |
| Loads by key | `xcLoadToPool` in `src/main/xc_decode.c` and `xglCdReadRecordAllocate` in `src/main/xglCdReadQueue.c` allocate a block of the file size rounded up to whole sectors and read the file into it |
| Banks | `poolBlockAcquireByTag` in `src/main/stageState.c` and the battle's `battleModelBlocksAlloc` in `src/ov02/battle_model_load.c` reserve blocks with a role (see the next section) |
| Sound | `soundWorkSourcesInit`, the battle, the event player, the movie list and the episode viewer take the work buffers of the ADX voices (see [Sound work buffers](#sound-work-buffers)) |
| Screens | The episode viewer of `src/main/NarrEv.c` (script `0x19000`, text work `0x1000`, pictures `0xE0000`), `src/main/game_movie.c` (screen buffers of `SCREEN_BUFFER_SIZE`, `0x140000`, caption images, the synopsis table), `src/main/modelViewer.c` (`0xE0000`, `0xC800`, `0x190000`, `0x214000`, `0x7800`), `src/main/dataMode.c` (`0x9800` and `0x25000` for one JPEG picture), `src/main/xglDirectQueueRecords.c` (a JPEG bit stream), and the minigame (`CHARACTER_MODEL_BUFFER_SIZE` `0x82000` and `CHARACTER_MOTION_BUFFER_SIZE` `0x10000` per character) |

The event player is the one user that sizes its demand by the free space.
`xenoActorEventAllocStreamPool(limit)` in `src/main/EventViewer.c` checks
`poolBlockLargestFree` against `limit` and, when the space is too small,
releases groups of blocks from a table of roles and masks, last entry first,
until the largest free block is big enough. Then it allocates the whole
largest free block. When even the last group does not help, it asserts with
the Japanese text "メモリがたりないくさい" ("looks like we're short on
memory").

The main menu of `src/main/mainMenu.c` offers its synopsis entry
(`MAIN_MENU_CONTROL_SYNOPSIS`) only when `poolBlockLargestFree()` is above
`0x1007FF`, a little more than 1 MiB.

```mermaid
flowchart TD
    A["xenoActorEventAllocStreamPool(limit)"] --> B{"largest free >= limit?"}
    B -- yes --> E["poolBlockAlloc(largest free)"]
    B -- no --> C["take the last role group of the table"]
    C --> D["poolReleaseMatching(1, role, mask)"]
    D --> F{"largest free >= limit?"}
    F -- yes --> E
    F -- no --> G{"more groups?"}
    G -- yes --> C
    G -- no --> H["assert: short on memory"]
```

## Memory banks of the field

The field does not leave the large files to chance. It reserves pool blocks of
fixed sizes for them, the **memory banks**, and loads each file into its
reserved block. A bank is a group of blocks whose role values share the second
byte. `src/main/stageState.c` holds the three functions of the scheme.

| Function | Effect |
| --- | --- |
| `poolBlockAcquireByTag(size, role)` | Returns the block with role `role` when one exists. Otherwise it allocates `size` bytes, writes `role` into tag word 1 and returns the new block, or 0 when the pool is full |
| `memoryBanksReserve(mask)` | Acquires every block of each bank selected in `mask` and returns 1 when all blocks exist afterwards |
| `memoryBanksReset(mask)` | Frees every block of each selected bank with `poolReleaseMatching(1, role, 0xFFFF0000)` |

`memoryBanksReserve` reserves the banks. Since `poolBlockAcquireByTag` returns an existing block unchanged, a
call for a bank that is already in place costs one search and keeps the
loaded files.

### The banks

The table lists every block of every bank, with the users found in the code.

| Mask bit | Role | Payload size | Content |
| --- | --- | --- | --- |
| `0x01` | `0xCF800000` | `0x100000` | The two ADX work buffers of the field (see [Sound work buffers](#sound-work-buffers)) |
| `0x01` | `0xCF801000` | `0x39800` | The resident item model pack `mdl\pac\items.chp` (24 models behind a table of 25 words), loaded with the key `0x020B0001` (see [Files and resources](files-and-resources.md)) |
| `0x02` | `0xCF010000` | `0x200000` | The packed map file of scene slot 0 |
| `0x02` | `0xCF010001` | `0x120080` | A model block. The battle uses the same role for its monster model |
| `0x02` | `0xCF010100` to `0xCF010102` | `0x70880` each | The first file of party member 0 to 2 |
| `0x02` | `0xCF010200`, `0xCF010201`, `0xCF010210`, `0xCF010211`, `0xCF010220`, `0xCF010221` | `0x10080` each | Two selectable files per party member, at `0xCF0102m0` and `0xCF0102m1` |
| `0x02` | `0xCF010300` | `0x4E080` | The file of the entry `cursorEntryId` of the game loop block |
| `0x04` | `0xCF020000` to `0xCF020002` | `0xA3880` each | The second file of party member 0 to 2 |
| `0x08` | `0xCF040000` to `0xCF040003` | `0x64080` each | Files of the effect script commands (`CMD_KEY_TRIPLE_A` in `src/main/sceneResourceList.c`) |
| `0x08` | `0xCF040100` to `0xCF040103` | `0x85080` each | Same (`CMD_KEY_TRIPLE_C`) |
| `0x08` | `0xCF040200` to `0xCF040203` | `0x1C080` each | Same (`CMD_KEY_TRIPLE_B`) |
| `0x10` | `0xCF080000` | from the map file | The unpacked map archive of slot 0 |
| `0x20` | `0xCF100000`, `0xCF101000`, `0xCF102000`, `0xCF102001` | per file | Effect files: `POOL_TAG_COMMAND_SUBMIT`, `POOL_TAG_COMMAND_REPLACE`, `POOL_TAG_EFFECT_PARAM`, `POOL_TAG_EFFECT` of `include/main/poolBlock.h` |

`memoryBanksReserve` asks for `0xCF010100` twice in the bank of mask bit 2.
The second request finds the first block and does nothing, so the bank has
three blocks of `0x70880` bytes, not four. The second call was most likely
meant for a fourth party member, `0xCF010103`.

The banks `0x10` and `0x20` have no entry in `memoryBanksReserve`. Their
blocks are allocated by the code that fills them: `slotZeroLoadDecode` in
`src/main/stageState.c` takes the size of the unpacked map from word 1 of
the packed file in `0xCF010000`, allocates the block `0xCF080000` and
unpacks into it with `xcBlockDecode`. The effect files get their blocks from
the effect loaders. `memoryBanksReset` can still free them by their bits.

The resident file of `0xCF801000`, the item model pack `mdl\pac\items.chp`, is loaded by `gameRuntimeFullReset`
through `residentFileRequest`. `residentFilePartGet(index)` reads part `index` (below `0x19`) of
that file: word `index` of the file is an offset, and the part starts at
`0x80` plus that offset. Part 0 starts at `0x80`. The actor spawners of
`src/main/playerSpawner.c`, `src/main/trap.c` and `src/main/treasureBoxSpawn.c`
take parts `0x16` and `0x17` as model data.

The total sizes, with the 64-byte header of each block, are these.

| Mask bit | Blocks | Memory |
| --- | ---: | ---: |
| `0x01` | 2 | `0x139880` (1.22 MiB) |
| `0x02` | 12 | `0x520080` (5.13 MiB) |
| `0x04` | 3 | `0x1EAA40` (1.92 MiB) |
| `0x08` | 12 | `0x414900` (4.08 MiB) |

All four banks together take 12.35 MiB of the 18 MiB pool. The rest is
shared by the map archive, the effect files and every file that is loaded
without a fixed home.

### Filling a bank

A bank block is filled by key. `poolBlockLoadKey(role, key)` in
`src/main/gameLoopRuntime.c` finds the block of the role and starts a load of
`key` into it with flags 3, which include `XC_LOAD_FLAG_TAG_BLOCK`. When
the block already holds the key in tag word 0, or when the key is 0, it does
nothing and returns 1. Since tag word 0 only receives the key after the read has
finished, a block whose read is still under way is loaded twice when the
function is called again before the end of the read.

The party files are queued by `partyResourcesRequest`. For each member `i` of the cached roster it queues the
member's `key` into `0xCF010100 | i`, the two selectable files named by the
member record into `0xCF0102i0` and `0xCF0102i1` (or clears tag word 0 of
those blocks when the record names none), and `secondRecordKey` into
`0xCF020000 | i`. Then it queues the file of the entry `cursorEntryId` into
`0xCF010300`. `partyResourcesUpdate` calls it after every change of the party,
so a change of the party starts the loads of the new members at once.
The battle uses the same role numbers for the same kind of data
(`POOL_TAG_UNIT_BODY`, `POOL_TAG_UNIT_MOTION`, `POOL_TAG_UNIT_WEAPON` in
`src/ov02/battle_model_load.c`), which suggests that the first file is the
model, the second the motions and the two selectable files the weapons.

```mermaid
sequenceDiagram
    participant F as partyResourcesUpdate
    participant R as partyResourcesRequest
    participant Q as poolBlockLoadKey
    participant P as pool
    participant X as xcLoadFile
    participant N as xcTagBlockAndNotify
    F->>R: every field frame
    R->>Q: role 0xCF010100 | i, member key
    Q->>P: poolBlockFindByTag(0, 1, role, -1)
    Q->>P: poolBlockTagWordGet(block, 0)
    alt tag word 0 already holds the key
        Q-->>R: 1, nothing to do
    else another file or none
        Q->>X: load key into the block, flags 3
        X-->>Q: queued
        Note over X,N: the read runs on channel 0
        X->>N: read finished
        N->>P: tag word 0 = key
    end
```

### The memory switch of a scene

`gameSetupSceneMemory` in `src/main/gameScene.c` runs whenever the field
enters a new scene. It first frees every pool block without a role with
`poolReleaseNonMatching(1, 0xCF000000, 0xFF000000)`, which drops all loose
files of the previous scene. Then it frees the banks `0x10` to `0x80`
(`memoryBanksReset(240)`), which removes the unpacked map and the effect
files, and makes sure that bank 1 exists. After that the kind of scene, the
field `sceneState` of the scene record, chooses the other banks.

| `sceneState` | Reset | Acquire | Other steps |
| --- | --- | --- | --- |
| 0 and any unlisted value | `0x0C` | `0x02` | Clears bit 0 of the loop flags |
| 1 | none | `0x0E` | Clears bit 0 and sets bit `0x20` of the loop flags |
| 2 | `0x08` | `0x06` | `musicQueueClear` |
| 3 | `0x0C` | `0x02` | |
| 4 | `0x0C` | `0x02` | `sceneSlotIdsClear(1)`, `soundCueSnapshotSave` |
| 5 | `0x08` | `0x06` | `sceneSlotIdsClear(1)`, `soundCueSnapshotSave` |
| 6 | `0x0C` | `0x02` | `sceneSlotIdsClear(1)`, `soundCueSnapshotSave` |

So every scene keeps the map bank and the party files. The scene kinds 2 and
5 add the motion bank, kind 1 adds the motion bank and the effect script bank,
and every other kind frees both. After the switch the scene's resource list
is loaded with `sceneSlotLoadRequest` when the scene has a handle, and the
scene's script file is loaded. The resource lists and the loads of a place
are described in
[files-and-resources.md](files-and-resources.md#loading-a-place), the scene
kinds on the field pages.

```mermaid
flowchart TD
    A["gameSetupSceneMemory"] --> B["poolReleaseNonMatching(1, 0xCF000000, 0xFF000000)<br/>loose files of the last scene"]
    B --> C["memoryBanksReset(0xF0)<br/>map archive, effect files"]
    C --> D["memoryBanksReserve(1)<br/>sound work, resident file"]
    D --> E{"sceneState"}
    E -- "0, 3, 4, 6, other" --> F["reset 0x0C, acquire 0x02"]
    E -- "1" --> G["acquire 0x0E"]
    E -- "2, 5" --> H["reset 0x08, acquire 0x06"]
    F --> I["sceneSlotLoadRequest when the scene has a handle"]
    G --> I
    H --> I
    I --> J["sbPlaceScriptLoad, then gameInitSceneSubsystems"]
```

The pool over a whole field session therefore looks like this, from the
bottom up. The order of the blocks depends on the order of the calls, which
is always the same after `gameRuntimeFullReset`.

```
0x00E00000 ┌─────────────────────────────────────┐
           │ 0xCF800000 sound work, 1 MiB        │ bank 0x01, first after poolInit
           │ 0xCF801000 resident file            │
           ├─────────────────────────────────────┤
           │ 0xCF010000 map file of slot 0, 2 MiB │ bank 0x02
           │ 0xCF010001 model block               │
           │ 0xCF0101xx party files, 3 x 0x70880  │
           │ 0xCF0102xx selectable files, 6 x ... │
           │ 0xCF010300 cursor entry file         │
           ├─────────────────────────────────────┤
           │ 0xCF0200xx second party files        │ bank 0x04, some scenes
           │ 0xCF04xxxx effect script files       │ bank 0x08, scene kind 1
           ├─────────────────────────────────────┤
           │ 0xCF080000 unpacked map archive      │
           │ effect files 0xCF10xxxx              │
           │ loose files of the scene (no role)   │
           │ free                                 │
0x02000000 └─────────────────────────────────────┘
```

## Sound work buffers

The stream voices of the sound driver, which play ADX data through the CRI
library, need work buffers in EE memory. The sound driver of `src/main/sound_driver.c` keeps four
**work sources**. `soundWorkSource(n, buffer, size)` sets buffer and size of
source `n` (or reads them back), and recreates the voice behind it.
`soundWorkBufferSize(count)` gives the size that a voice needs for a count
of buffered units: `count * 0xD511 + 0xDD11`, rounded down to a multiple of
`0x800`, plus `0x8200`. A count below 2 counts as 2. The voices themselves
are described in [audio.md](audio.md).

Every mode takes its work buffers from the pool.

| Mode | Function | Buffers |
| --- | --- | --- |
| Field | `soundWorkSourcesInit` in `src/main/gameLoop.c` | The block `0xCF800000` (1 MiB) is split: source 0 gets `soundWorkBufferSize(7)` = `0x73200` bytes, source 1 the next `soundWorkBufferSize(8)` = `0x80200` bytes. `0xC00` bytes of the block stay unused |
| Battle | `battleTestLoop` in `src/ov02/battle_scene.c` | Two separate blocks of `soundWorkBufferSize(2)` = `0x30200` bytes for sources 0 and 1 |
| Battle test | `battleSoundWorkSetup` in `src/ov02/test.c` | One block of `0x100000` bytes, split into `soundWorkBufferSize(12)` = `0xB5A00` bytes for source 0 and `soundWorkBufferSize(3)` = `0x3DA00` bytes for source 1 |
| Event player | `src/main/EventViewer.c` | Source 1 gets `soundWorkBufferSize(8)` bytes |
| Movie list | `movieListScreen` | Source 0 gets `soundWorkBufferSize(8)` bytes |
| Episode viewer | `narrEvPlayEpisode` in `src/main/NarrEv.c` | Source 0 gets `soundWorkBufferSize(12)` = `0xB5A00` bytes |
| Minigame | `src/ov04/minigame_main.c` | Source 0 at the fixed address `0x00A2E392` with `soundWorkBufferSize(2)` bytes |

All four sources are cleared at the start of `soundWorkSourcesInit`, so the
field always begins from a known state. The minigame is the only mode that
gives a voice a buffer outside the pool. Its address lies in the fixed window
and is not aligned, which is unusual for a buffer of this kind.

## The battle pool

The battle overlay restarts the pool in `battleTestLoop` with
`poolInit(0xE00000, 0x1200000)`, which drops every field file at once. What the
field needs after the battle lives in static memory and in the IOP stores (see
[IOP memory](#iop-memory)). The battle then takes, in this order:

1. Two sound work buffers of `0x30200` bytes.
2. Through `battleModelBlocksAlloc` in `src/ov02/battle_model_load.c`: one
   map block of `0x120000` bytes with the role `POOL_TAG_MAP_MODEL`
   (`0xCF010001`), then for each of the three unit slots a body block of
   `0x70800` bytes (`0xCF010100 + slot`), a motion block of `0xB0000` bytes
   (`0xCF020000 + slot`) and two weapon blocks of `0x10000` bytes
   (`0xCF010200 + slot * 16 + weapon`). Every block gets tag word 0 cleared.
   The function stops at the first allocation that fails.
3. Everything else the battle loads by key, such as effects and the preloaded
   bodies and motions of `POOL_TAG_PRELOAD_BODY` (`0xCF040000`) and
   `POOL_TAG_PRELOAD_MOTION` (`0xCF040100`).

The battle reuses the role numbers of the field banks for the same kinds of
data, with its own block sizes. `src/ov02/robo.c` binds the models of a unit
to its files with `RgDispModelBindNamed` and these role numbers. The battle itself is described in
[battle-engine.md](../game/battle-engine.md).

## The fixed window

The 1 MiB between `0x00980000` and the overlay slot belongs to nobody in
particular. Each mode uses it through fixed addresses written into its code,
and the modes take turns: a menu, the field streams and the battle never use
it at the same time, or they agree on disjoint parts. No allocator guards it,
so the correctness of the window rests on the order of the modes.

The table lists the uses found in the code, by address.

| Address | Size | File | Use |
| --- | --- | --- | --- |
| `0x00980000` | `0x100000` | `src/main/memPool.c` and its callers | The menu pool of the main menu, the save screen, `src/main/shopScreen.c` and `src/main/sceneList.c` |
| `0x00980000` | `0x10000` | `src/main/battleResultScreen.c` | The menu pool of the battle result screen |
| `0x00980000` | `0x100000` | `src/main/movieList.c` | The line table of the movie list (256 pointers) and its text rows from `0x00980400`. The screen clears the whole MiB first |
| `0x00980000` | `0x100000` | `src/main/XenoActorEvent_ReadItem.c` | `ITEM_SCRATCH_BUFFER`, the read buffer for the 1 MiB parts of a packed event file |
| `0x00980000` | | `src/main/game_movie.c` | `CAPTION_PNG_WORK_ADDRESS`, the work area of the PNG decoder for movie captions |
| `0x00980000` | `0x19800` per row | `src/main/messageRuntime.c` | Files of the movie counters, one row of `3 * 17 * 0x800` bytes per counter |
| `0x00980000`, `0x009C0000`, `0x00A00000`, `0x00A40000` | | `src/main/EventViewer.c` | Four read buffers given to `xglCdSetReadBuffers` |
| `0x00980800` | | `src/main/gameLoopRuntime.c` | `STREAM_PATH_BUFFER`, the path of a field stream |
| `0x00980C00` | | `src/main/gameLoopRuntime.c` | `STREAM_FOOTSTEP_NAME`, the name of the second field stream |
| `0x00990000` | up to `0x40800` | `src/main/gameLoopRuntime.c` | `STREAM_FIRST_DEST`, the first field stream, a sound bank |
| `0x009D8000` | | `src/main/gameLoopRuntime.c` | `STREAM_LOAD_BUFFER`, a sound bank read by `gameLoopLoadSoundStream` |
| `0x009FF800` | | `src/main/messageRuntime.c` | The record of the current movie |
| `0x00A40000` | | `src/main/game_movie.c` | `SYNOPSIS_PNG_PIXELS_ADDRESS`, the decoded picture of the synopsis overlay |
| `0x00A50000` | up to `0x1E800` | `src/main/gameLoopRuntime.c` | `STREAM_SECOND_DEST`, the second field stream |
| `0x00A7F800` | | `src/main/xgl_cd.c` | `CD_SYSTEM_CNF_BUFFER`, where the disc check `xglCdDiskCheck` reads `system.cnf` |
| `0x00980000` | | `src/ov02/battle_model_load.c`, `src/ov02/robo.c` | `ACTION_MODEL_BUFFER` and `BATTLE_PAYLOAD_ADDRESS`, staging of the action models of the battle |
| `0x00A19000` | | `src/ov02/battle_model_load.c`, `src/ov02/robo.c` | `ACTION_TEMPLATE_BUFFER`, the action template of the battle |
| `0x00A1C000`, `0x00A4E000` | | `src/main/srs.c` | The two fixed buffers of the effect package loader, set by `srsResetLoaders`. Their records (`gSrsFixedFileRecords`) hold effect files (see [sef](../libraries/sef.md#the-two-fixed-buffers)) |
| `0x00A2E392` | `0x30200` | `src/ov04/minigame_main.c` | Work buffer of sound source 0 in the minigame |
| `0x00A58000`, `0x00A5BC00` | `0x3C00` each | `src/ov02/kaogura.c` | Picture file buffers of the two face cut-ins of the battle |
| `0x00A5F800`, `0x00A6F800` | `0x10000` each | `src/ov02/kaogura.c` | Decode buffers of the two face cut-ins |
| `0x00A7C000` | | `src/ov02/batNativesRain.c` | `SRS_RESOURCE_ADDRESS`, an effect resource of the battle |
| `0x00A7F800` | | `src/ov02/kaogura.c` | `CAPTION_WORK_BUFFER_ADDRESS`, the buffer of the caption file of the face cut-ins |

The window splits into three groups of users. The menus use it as a pool
through `memPool`. The field keeps its sound streams in it. The battle,
which arrives with its own overlay, uses its upper part for the models and
sounds that it loads outside the pool. A menu that is opened from the field
overwrites the field streams, which is why the field parks a copy of them in
IOP memory (see [IOP memory](#iop-memory)).

```
0x00980000 ┌────────────────────────────────────────────┐
           │ menus: memPool, 1 MiB                      │
           │ field: stream path 0x980800, name 0x980C00 │
0x00990000 │ field: first stream (sound bank)           │
           │        up to 0x40800 bytes                 │
0x009D8000 │ field: sound stream load buffer            │
           │                                            │
0x00A19000 │ battle: action template                    │
0x00A1C000 │ effect file buffer 0                       │
0x00A4E000 │ effect file buffer 1                       │
0x00A50000 │ field: second stream, up to 0x1E800 bytes  │
0x00A58000 │ battle: sound slot files and decode buffers│
0x00A7C000 │ battle: effect resource                    │
0x00A7F800 │ system.cnf, sound confirmation read        │
0x00A80000 └────────────────────────────────────────────┘
```

The packed event files show how the window and the pool work together.
`xevResourceStreamLoad` in `src/main/XenoActorEvent_ReadItem.c` asks the
pool for at least `ITEM_STREAM_POOL_SIZE` (12 MiB) through
`xenoActorEventAllocStreamPool`, which releases groups of blocks until the
space exists. It reads the first part of the file, up to 4 MiB, into the top
end of those 12 MiB, takes the unpacked size from word 1 of the file, and asks
for a larger region when the unpacked data and `0x80000` bytes of head room
do not fit. Then it unpacks the first part to `0x80000` bytes after the start
of the region. The rest of the file follows in parts of 1 MiB, each read into
the fixed window at `0x00980000` and unpacked from there behind the data
already unpacked.

## The menu pool

The menus need a few large buffers for the time they are open and nothing
afterwards. `src/main/memPool.c` gives them a stack-like allocator over a
region of the fixed window. Every menu that uses it follows the same frame:

1. Save `gVsyncsPerFrame` and set it to 1.
2. `memPoolInit(0x980000, 0x100000)` (`0x10000` for the result screen).
3. Run the menu, which allocates and frees its buffers.
4. `memPoolReset()`, which clears the pool state.
5. Restore `gVsyncsPerFrame`.

`mainMenuRun` in `src/main/mainMenu.c`, the save screen of
`src/main/saveScreen.c`, `src/main/shopScreen.c`,
`src/main/sceneList.c` and `battleResultRunOnce` in
`src/main/battleResultScreen.c` all have this frame. Two of them also call
`pagedTablePoolShutdown` before the reset.

### Blocks

The pool hands out blocks that start on a `0x800` boundary, the size of a
disc sector. Each block has a header of `0x0C` bytes right below its address,
in the last bytes of the block before it.

| Offset from the block | Type | Field | Meaning |
| --- | --- | --- | --- |
| `-0x0C` | `s32` | `blockSizeCopy` | The footprint of the block when it was allocated |
| `-0x08` | `s32` | `footprintBytes` | The current footprint, which grows when a later block is merged in |
| `-0x04` | `s32` | `previousBlock` | The address of the block below, or the block itself for the first block |

The state is six words in small data: `memPoolBase`, `memPoolSize` and
`memPoolInitialSize` (set by `memPoolInit` and never checked),
`memPoolFirstBlock`, `memPoolTop` and `memPoolLastBlock`.

`memPoolInit(address, size)` puts the first block at the first `0x800`
boundary that leaves room for its header, `(address + 0x80B) & ~0x7FF`, so
`0x00980800` for the usual address. Then it allocates a block of one byte
there, which becomes `memPoolFirstBlock`. That block links to itself and
can never be freed. It anchors the walks.

`memPoolAlloc(size)` always takes memory from the top. The new block starts
at `memPoolTop`. Its footprint is the size plus the `0x0C` bytes of the next
header, rounded up to the next multiple of `0x800`. The header records the
footprint twice and links to `memPoolLastBlock`, and the top moves up by the
footprint. The function never returns 0 and never compares the top with the
size of the region: a menu that asks for too much simply runs into the
overlay slot. Several callers still test the result for 0, a test that never
succeeds.

`memPoolFree(block)` does not make memory available at once. It adds the
footprint of the freed block to the footprint of the block below it, so the
block below now covers both. When the freed block is not the last one, it
also writes the address of the block below into the `previousBlock` field
of the block above, which takes the freed block out of the chain. Then
`memPoolRestoreTop` walks the chain from the first block by footprints until
it reaches the last block. When the footprint of that block differs from its
saved copy, a block on top of it has been freed: the function restores the
footprint and lowers `memPoolTop` and `memPoolLastBlock` to the end of that
block. A free in the middle of the pool therefore only returns memory when
everything above it has been freed too, which matches the way the menus use
it.

`memPoolFlush` runs `memPoolInit` again with the saved base and initial
size. Nothing calls it.

```mermaid
flowchart TD
    subgraph S1["After three allocations"]
        A1["first block<br/>1 byte, 0x800"] --> B1["A"] --> C1["B"] --> D1["C"] --> T1["top"]
    end
    subgraph S2["memPoolFree(B)"]
        A2["first block"] --> B2["A, footprint covers B"] --> D2["C, previous = A"] --> T2["top unchanged"]
    end
    subgraph S3["memPoolFree(C)"]
        A3["first block"] --> B3["A, footprint covers B and C"] --> T3["memPoolRestoreTop:<br/>A is last, footprint != copy<br/>top = end of A"]
    end
    S1 --> S2 --> S3
```

### Users

| File | Allocations |
| --- | --- |
| `src/main/saveScreen.c` (the save screen) | The screen state `0x5BB40`, a thumbnail buffer `0xE000`, the save file buffer `0x4000` |
| `src/main/mainMenu.c` (the main menu) | The menu state `sizeof(MainMenu)`, a buffer of `0x2800` |
| `src/main/sceneList.c` | Its state, `0x7E3C0` |
| `src/main/shopScreen.c` | Its state `0x9D0` and a menu block `0x214` |
| `src/main/segmentFile.c` | Two buffers of `0x54000` and `0x20000` |
| `src/main/databaseData.c` | A transfer buffer of `0x80000` |
| `src/main/pagedTable.c` | A table page of `0x4000` |
| `src/main/jpegLoad.c` | The pixel buffers of a JPEG picture, in whole sectors |
| `src/main/menuPad.c` | A buffer of `0x6E72` bytes for a JPEG file |
| `src/main/battleResultScreen.c` | Its state block `0x470` |
| `src/main/controllerScreen.c` | The preload buffer, the size of the file `0x09010005` |

`xglJpegLoadRecord` in `src/main/menuPad.c` calls `memPoolFree(0)`
on the path where the allocation failed. That path can never run, since
`memPoolAlloc` does not fail. If it did, the call would read a header at
address `-0x0C`.

## Load completion flags

`src/main/memPool.c` also holds a small set of flags for loads that run in
the background. `completionDoneFlags` is a bit set. The record that
`completionRequestStart` fills is the `XcLoadCommand` of the load functions,
described in [files-and-resources.md](files-and-resources.md#loading-by-key),
although the file gives its fields other names.

| Function | Effect |
| --- | --- |
| `completionRequestStart(buffer, key, flag)` | Clears a load command, sets channel 0, the key, the buffer, the callback `completionRequestClearFlag` and `flag` as the callback parameter, queues it with `xcLoadFile` and, when the load was accepted, sets `flag` in the bit set. Returns 1 when accepted |
| `completionRequestClearFlag` | The callback: clears the flag of the finished load |
| `completionFlagsReset` | Clears all flags. `menuDrawListInit` in `src/main/padStatus.c` calls it |
| `completionFlagsSet(mask)` | Sets bits |
| `completionFlagsAny` | Non-zero while any bit is set |
| `completionFlagsTest(mask)` | Non-zero while a bit of `mask` is set |

The loading screen of `src/main/controllerScreen.c` is the only user that
starts such a load. `controllerPictureLoadStart` takes a buffer of the file size from
the menu pool and loads the file with the key `0x09010005` under the flag
`0x1000`. `controllerPictureLoadPoll` moves its state from 1 to 2 when the flag is
clear, and `controllerPictureLoadRelease` waits for the flag and frees the buffer. The
result screen waits with `completionFlagsAny` until no such load is running
before it starts.

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> InFlight: controllerPictureLoadStart sets flag 0x1000
    InFlight --> Done: controllerPictureLoadPoll sees the flag clear
    InFlight --> Idle: controllerPictureLoadRelease waits and frees
    Done --> Idle: controllerPictureLoadRelease frees the buffer
```

## RgHeap

The third allocator is a classic heap with diagnostics. The file
`src/main/heap_test.c` carries it together with the windows that display it.
Its assertion texts name the original file `test.euc.c`, and every block it
hands out carries the stamp `gAMe sHoW 2001.`, the first 15 characters of the
string `gAMe sHoW 2001.10.15`. The date lies five years before the release of
the game, so the heap is most likely older studio code. The game keeps up to six heaps, numbered by an
id, and refers to them only by that id.

| Id | Window title | Memory | User |
| ---: | --- | --- | --- |
| 0 | メモリ０配置状況, "Memory 0 layout status" | `0x00E00000`, `0x2EE000` bytes in the test programs | The viewers `src/main/CFLLightTest.c`, `src/main/motionViewerMenu.c` and `src/main/MotionViewer.c` |
| 1 | メモリ１配置状況, "Memory 1 layout status" | `0x010EE000`, `0x7D0000` bytes in the test programs | Same |
| 2 | メモリ２配置状況, "Memory 2 layout status" | `0x018BE000`, `0x2EE000` bytes in the test programs | Same |
| 3 | メモリ３配置状況, "Memory 3 layout status" | its 2 KiB default arena | No user |
| 4 | システム配置状況, "System layout status" | its 2 KiB default arena | No user |
| 5 | マトリクス配置状況, "Matrix layout status" | `XenoActorHeapMemory`, `0x40000` bytes at `0x007A7C80` | The actor matrices of `src/main/xenoActor.c` |

Only heap 5 is in use during the game. The test programs put heaps 0 to 2
over `0x00E00000` to `0x01BAC000`, the region that the pool owns in the
other modes.

### Heaps and blocks

Each heap is an `RgHeap` record in a slot of `0x20` bytes of the static
array `heapInstances` (`0x008E26D0`). `InstanceOfRgHeapById(id)` returns
the record. The first call for an id sets the heap up over its default arena,
one of six static arrays of `0x800` bytes in `heapArenas` (`0x008E2790`),
and marks the id in `heapArenaInitialized`. A user that wants a larger heap
calls `InitRgHeap(InstanceOfRgHeapById(id), memory, size)` afterwards, which
replaces the default arena.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `0x00` | `void *` | `top` | Start of the arena |
| `0x04` | `u32` | `arenaSize` | Size of the arena in bytes, a multiple of 16 |
| `0x08` | `RgHeapBlock *` | `freeHead` | The free block with the lowest address, head of the circular free list |
| `0x0C` | `RgHeapBlock *` | `allocHead` | Head of the circular list of allocated blocks, 0 when there are none |
| `0x10` | `int` | `mapStride` | Scale of the heap map in the viewer, `0x100` after `InitRgHeap` |
| `0x14` | | | `0x0C` bytes of the slot that no code reads |

Every block, free or allocated, starts with a header of `0x40` bytes.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `0x00` | `RgHeapBlock *` | `chainPrev` | Previous block in the circular list that holds the block |
| `0x04` | `RgHeapBlock *` | `chainNext` | Next block in that list |
| `0x08` | `u32` | `blockLength` | Size of the whole block with its header |
| `0x0C` | `u16` | `mark` | 1 while the block is allocated |
| `0x0E` | `u16` | `line` | Source line of the allocation |
| `0x10` | `char[32]` | `module` | Byte 0 is the heap id, bytes 1 to 31 the source file of the allocation |
| `0x30` | `u8[16]` | `magic` | The 15 characters `gAMe sHoW 2001.` |

The magic stamp is copied from the read-only string
`heapAssertHeapNilFormat` at offset `0x10`, through the pointer
`heapMagicStringPtr`. `_IsCollectMagicString` compares the 15 bytes, which
lets the free function tell a real block from a stray pointer.

```
RgHeap 5 at XenoActorHeapMemory (0x007A7C80, 256 KiB)

top ──► ┌──────────────────────────────┐ ◄── allocHead
        │ header: mark 1, heap id 5,   │
        │ "xenoActor.euc.c", line 235  │
        │ "gAMe sHoW 2001."            │
        ├──────────────────────────────┤
        │ local matrices of an actor   │ numTransform x 64 bytes
        ├──────────────────────────────┤ ◄── freeHead
        │ header: mark 0               │
        │ free                         │
        ├──────────────────────────────┤
        │ header: mark 1 ...           │
        │ global matrices              │
        ├──────────────────────────────┤
        │ ...                          │
0x007E7C80 └──────────────────────────────┘
```

### Allocation

`RgHeapAllocById(id, size, file, line)` needs a block of `size` rounded up
to 64 bytes plus the `0x40` bytes of the header. It prints a warning for a
size of 0 and returns 0 with a message when the heap has no free block at
all. Then it walks the whole free list for the best fit, the smallest block
that is large enough. When no block fits, it dumps the heap with the comment
"no heap `id`", prints "too big size (`size`) of allocation" with the
caller's position, and returns 0.

When the remainder of the chosen block is at least 65 bytes
(`HEAP_MIN_BLOCK_SIZE`, a header and one byte), the rest becomes a new free
block that takes the place of the chosen block in the free list. Otherwise
the caller gets the whole block. The chosen block leaves the free list, is
marked, gets the call site and the stamp, gets the heap id in `module[0]`,
and is linked into the allocated list after its head. The function checks
that the payload is aligned on 16 bytes and returns it.

```mermaid
flowchart TD
    A["RgHeapAllocById(id, size, file, line)"] --> B["need = round64(size) + 0x40"]
    B --> C{"free list empty?"}
    C -- yes --> X["print 'there is no heap', return 0"]
    C -- no --> D["walk the circular free list,<br/>keep the smallest block >= need"]
    D --> E{"found?"}
    E -- no --> Y["dump heap, print 'too big size', return 0"]
    E -- yes --> F{"remainder >= 65?"}
    F -- yes --> G["split: new free block after need bytes"]
    F -- no --> H["take the whole block"]
    G --> I["unlink from free list, mark, record file and line,<br/>stamp magic, module[0] = id"]
    H --> I
    I --> J["link into the allocated list"]
    J --> K["return header + 0x40"]
```

### Freeing

`RgHeapFree(payload, file, line)` reads the heap id from the block header and
looks the heap up, so the caller does not pass it. It runs a series of checks
and prints a message for each failure, without stopping:

- "free NIL address" for a null payload,
- "is already free", with the site of the last allocation, when the block is
  not marked but carries the stamp,
- "not allocated" when it is neither marked nor stamped,
- "heap block is destroyed or not in heap" when the stamp is wrong,
- "is not in ... HEAP memory area" when the block lies outside the arena.

Then it takes the block out of the allocated list and clears its mark. It
inserts the block into the free list in address order, before the first free
block with a higher address, or at the end when there is none, and moves
`freeHead` when the new block is the lowest. Finally `_MergeBlocks` walks
the free list once and joins every block that ends exactly where its
successor begins. Since the free list is sorted, this collects all
neighbouring free space.

`ClearRgHeap` returns a whole heap to one free block without touching the
allocated list. Nothing calls it.

The heap reports serious errors through `_Error`: it prints "Heap Assert",
the expression with file and line, a dump of the heap or "heap = NIL", and
then spins forever. The checks that call it are a broken `InitRgHeap` size,
a missing heap, a block below 65 bytes and an unaligned payload.

### Dumps

| Function | Output |
| --- | --- |
| `RgHeapDump_sub(heap, comment, file, line)` | "HEAD DUMP", then the free list ("FREE MAP") with address, size and next block of each entry, then the allocated list ("ALLOC MAP") with the payload size and the allocation site of each block |
| `RgHeapDumpBlock(heap, payload)` | The links, the size, the mark and the allocation site of one block, or "this block is not in heap" |
| `RgHeapDumpById(id)` | `RgHeapDump_sub` with the comment "heapId `id`", for ids below `HEAP_MAX` |
| `RgHeapIsInSelf(heap, address)` | 1 when the address lies inside the arena |
| `RgHeapIsInvalidMemory(heap, payload)` | 1 when the payload is null, not marked, not stamped or outside the heap |

All text goes through `printf`, which the game has kept. On a retail console
nobody sees it.

### The actor matrix heap

`XenoActorPoolInit` in `src/main/xenoActor.c` ends with
`XenoActorInitHeap(XenoActorHeapMemory, 0x40000)`, which installs heap 5 over
the 256 KiB that follow the actor records. Every time an actor gets its
skeleton, it takes three blocks of `numTransform * 64` bytes from heap 5, one
4 x 4 float matrix per bone: the local matrices, the global matrices and the
blend matrices. An actor with dynamics data takes a fourth block of
`jointRecordCount * 64` bytes. Each block is checked with an assertion. The
matrices go back to the heap when the actor is released.
`XenoActorAllocMatrixBlock(count)` and `XenoActorFreeMatrixBlock` give other
code the same service. The matrices themselves are described in
[actors.md](../libraries/actors.md) and
[animation.md](../libraries/animation.md).

The pool initialisation also clears the heap, so each new set of 128 actors
starts with an empty heap 5.

### The heap viewer

The rest of `src/main/heap_test.c` is a set of debug windows that show the
heaps: an overview with one row per heap (titled メモリ, "Memory"), a window
per heap that paints its blocks as a map, and the window "メモリ確保位置"
("Memory allocation position") that lists the allocation sites of heap 0. The
map of a heap window draws the arena in one colour and every allocated block
over it in another. The pad buttons `0x10` and `0x80` double or halve
`mapStride`, which zooms the map. The function that does this is
`heapWindowMapZoom`. The
windows and the debug screens that open them are described in
[debug-tools.md](../game/debug-tools.md).

## Packet buffers

The two packet buffers from `0x00B00000` to `0x00E00000` hold the DMA chains
that the game builds for the graphics hardware. While the hardware reads one
half, the game writes the other, and the halves swap every frame. Each half is
split in the middle into a chain area that grows upward from the start and an
attribute area for larger data that the chain refers to. Neither area is ever
freed in parts: the cursors go back to the start when the half is reused. The
layout, the record `XglPacket` and the swap are described in
[rendering.md](rendering.md#packets).

The minigame of `OV04` moves the packet buffers out of the way. `minigameMainLoop` in
`src/ov04/minigame_main.c` calls `xglPacketInitDoubleBuffer(0x01B00000,
0x200000, 50.0f)`, which puts two halves of 2 MiB at `0x01B00000` and
`0x01D00000`, and the end of the minigame restores the usual buffers with
`xglPacketInitDoubleBuffer(0xB00000, 0x180000, 50.0f)`. The new halves lie
inside the pool that `minigameStart` started just before over
`0x00E00000` to `0x02000000`. The pool does not know about them. The
minigame relies on its blocks staying below `0x01B00000`, which is what
happens as long as its allocations fit there, since the allocator fills a
fresh region from the bottom.

## The scratchpad

The Emotion Engine has 16 KiB of fast memory, the scratchpad, at
`0x70000000`. The game manages it by convention only: each user picks fixed
offsets and assumes that nothing else runs in the same moment. 37 source files
address it directly, through local macros (`SCRATCHPAD_BASE` in
`include/shared.h` and several files, `SEF_SCRATCHPAD`, `XGL_SCRATCHPAD`,
`SV_SCRATCHPAD`) or plain constants. The DMA module `src/main/xgl_dma.c`
also knows the scratchpad, because the DMA controller takes scratchpad
addresses in a special form.

| Offset | User | Use |
| --- | --- | --- |
| `0x0000` | `systemStateInit` in `src/main/padStatus.c` | `gFontEscapeBuffer`, the formatting buffer of the font module, which many files fill with `sprintf` before they print |
| `0x0100` | same | `gFontNumberBuffer`, the digit buffer of the font module |
| `0x0000` | `src/main/gs_packet_setup.c` | The A+D batch of the packet writer (see [rendering.md](rendering.md#the-scratchpad-batch)) |
| `0x0000` | `src/main/sv_get_image_item.c` | Sort keys of the lines of a picture |
| `0x0000`, `0x00F0` | `src/main/walkMesh.c` | The visited marks and the search queue of the path search on the map grid |
| up to `0x4000` | `src/main/pathAgent.c` | A work list that stops at the end of the scratchpad |
| `0x3000` | `src/main/textStep.c`, `src/main/textPacketList.c` | The packet list of the text drawing |
| `0x3000` | `src/main/xgl_jpeg.c` | Staging of the JPEG decoder |
| `0x3F10` | `src/main/fieldAiSlots.c` | A small record of the actor streams |
| `0x0010`, `0x01D0` | `src/main/seft.c` | Work areas of the effect tracks |
| `0x0000` | `src/main/filter.c`, `src/main/sdv.c` | A packet built in the scratchpad with `xglPacketBufferInit(0x70000000)` |
| `0x0100` | `src/ov01/logo.c` | `BUTTON_ICON_PACKET`, the packet of a button icon |

The other users are the effect drawing and sorting (`src/main/sefRibbon.c`,
`src/main/sefLinkedObject.c`, `src/main/sefGeometry.c`), the font module
and its helpers (`src/main/xgl_font.c`, `src/main/textStepMeasure.c`,
`src/main/textStepRows.c`), the GIF state (`src/main/gifState.c`), the
cloth deformation of `src/main/undulate.c`, the map probe of
`src/main/mapProbe.c`, the actor unpacker and the event effects
(`src/main/actorGroundShadow.c`, `src/main/XenoActorEvent_Effect.c`), the
follow slots, the episode viewer, the event player, the movie list and movie
layer, the ring source of the animation library, the battle text, the water
packets, the script natives of `src/main/sb_natives.c`, `src/main/xgl_1.c`,
`src/main/xgl_render.c` and `src/main/pxy_packet_state.c`.

Offset 0 is shared by many users, the font's formatting buffer among them. A
text formatted into `gFontEscapeBuffer` stays valid only until the next user
of the same bytes runs.

```
0x70000000 ┌───────────────────────────────────────────┐
           │ gFontEscapeBuffer, packet batch, sort keys,│ shared by turns
           │ path search marks ...                     │
0x70000100 ├───────────────────────────────────────────┤
           │ gFontNumberBuffer, title picture packet   │
           │ ...                                       │
0x70003000 ├───────────────────────────────────────────┤
           │ text packet list, JPEG staging            │
0x70003F10 │ actor stream record                       │
0x70004000 └───────────────────────────────────────────┘
```

## Threads

The game runs on one EE thread. No function of the game creates a thread or
switches between threads, and all waits are loops that call `xglSleep` or
poll a service until a flag changes. The script language has threads of its
own, which are records of the script machine that `sbRunThreads` steps once
per frame (see [sb-vm.md](../scripting/sb-vm.md)).

`src/ov02/scene_load.c` declares the kernel functions `CreateThread`,
`StartThread` and `ExitDeleteThread`, a `ThreadParam` record, a stack
`loadThreadStack` of `0x1000` bytes and the constants
`BATTLE_LOAD_THREAD_STACK_SIZE` and `BATTLE_LOAD_THREAD_PRIORITY`. The
comment beside them names `battleLoadBlockStart` and `battleLoadRequest` as
the creators of load threads. Neither function is defined anywhere, nothing
calls the thread functions, and the stack is never defined either. The
declarations describe a battle loader that this game does not contain.

## IOP memory

The IOP, the second processor of the console, has its own memory, which the
EE can only reach through the SIF, the link between the two processors. The
game uses it in three ways.

The **disc stream buffer**. `xglCdInitial` in `src/main/xgl_cd.c` asks for
`0x20080` bytes of IOP memory with `xglCdIopBufferAlloc`, aligns the address
to 128 bytes and gives it to `xglCdInitIopBufferPool(0x40, 0x10, address)`,
64 sectors in 16 parts. The CRI file system streams through this buffer (see
[files-and-resources.md](files-and-resources.md#starting-the-file-library)).

The **sound driver work area**. `soundDriverSetup` in
`src/main/sound_driver.c` hands the SNDF driver on the IOP the fixed area
`SOUND_IOP_WORK_ADDRESS` (`0x1D9000`) of `SOUND_IOP_WORK_SIZE`
(`0x35100`) bytes. The driver itself and the sound memory of the SPU2 are
described in [audio.md](audio.md).

The **IOPSUB stores**. The studio's own IOP module `IOPSUB.IRX` keeps data
for the EE. `iopSubBindRpcServer` binds its remote call server with the id
`0x4E3C` at boot. It retries with a short busy wait until the server
answers, and prints "iopsub bind err" and stops when the bind call fails. The
client in `src/main/ioRpc.c` sends one command per call through
`sceSifCallRpc`, with 64 bytes of input in `gIoRpcInputBlock` and 64 bytes
of reply in `gIoRpcReplyBlock`. Word 0 of the reply is the result.

| Command | Function | Effect |
| --- | --- | --- |
| `0x100` | `ioRpcQueryValue(value)` | Sends one word and returns the reply word |
| `0x200 + i` | `ioRpcQueryIndexed(i)` | Sends `i` and returns the reply. No caller |
| `0x2FF` | `ioRpcSendNotify()` | A command without reply |
| `0x400 + n` | `ioRpcPostRecord(n, source, size)` | Asks for the IOP address of store `n`. When the reply is not 0, it sends `size` bytes from the EE address `source` there with a SIF DMA record `{source, address, size, 0}` |
| `0x500 + n` | `ioRpcFetchBlock(n, destination, size)` | Asks for the IOP address of store `n`. When the reply is not 0, it copies `size` bytes from there to the EE address `destination` |

The functions `ioRpcSendPostedRecord` and `ioRpcReplyBlockDecode` that do
the transfers lie in the Sony SDK zone. They are `sceSifSetDma` and
`sceSifGetOtherData`: the first is the bare kernel call `SifSetDma`
(syscall 119), the second fills an RPC packet with source, destination and
size and sends it as the SIF command `0x8000000C`, the get-other-data request (see
[runtime-libraries.md](runtime-libraries.md#sif-and-the-iopsub-client)).

The field uses the stores to keep its two sound streams safe while the fixed
window is used by others. `gameLoopResetRpcState`, called by
`gameRuntimeFullReset`, sends the notify command and then queries the values
`0x40800` and `0x1E800`. The replies are kept as `firstStreamAddress` and
`streamAddress` in the game loop block. Despite those names they are used as
the store numbers `n` of the post and fetch commands. The query values are
the room of the two EE buffers (`0x00990000` plus `0x40800` stays below the
next buffer at `0x009D8000`), so the module most likely reserves a store of
the asked size and returns its number.

1. `gameLoopLoadStreams`, called every field frame, compares the stream
   names in the current state block with the names it loaded last. For a new
   first stream it reads the file to `0x00990000` and posts it to the first
   store. For a new second stream, whose name is built from a handle table
   and the first name, it reads the file to `0x00A50000` and posts it to the
   second store.
2. `streamInstallPoll` fetches the second stream back to `0x00A50000` when it
   exists and passes it to `soundBankTagsSet`.
3. `gameLoopLoadFirstStream` fetches the first stream back to `0x00990000`
   and installs it as sound bank `0x110` with `seBankInstall`.

`minigameRun` in `src/main/gameLoop.c` calls `streamInstallPoll(1)` and
`gameLoopLoadFirstStream(1)` after it has reloaded the overlays, which puts
both streams back into the window without a disc read. The sound banks are
described in [audio.md](audio.md).

```mermaid
sequenceDiagram
    participant G as gameLoopLoadStreams
    participant W as fixed window
    participant D as disc
    participant I as IOPSUB store
    participant P as streamInstallPoll and gameLoopLoadFirstStream
    G->>D: read the first stream
    D->>W: file at 0x00990000
    G->>I: ioRpcPostRecord(firstStreamAddress, 0x00990000, size)
    G->>D: read the second stream
    D->>W: file at 0x00A50000
    G->>I: ioRpcPostRecord(streamAddress, 0x00A50000, size)
    Note over W: a menu or the battle overwrites the window
    P->>I: ioRpcFetchBlock(streamAddress, 0x00A50000, size)
    I->>W: second stream back
    P->>I: ioRpcFetchBlock(firstStreamAddress, 0x00990000, size)
    I->>W: first stream back
    P->>P: seBankInstall(0x110, 0x00990000)
```

## GS memory

The 4 MiB of the Graphics Synthesizer hold the depth buffer, the display
buffer, the drawing page, a work page and 512 KiB of textures from
`0x380000`. The game places them by hand with `xglRenderSetReso` and
uploads the textures of every frame into the texture area. The layout is
described in [rendering.md](rendering.md#video-memory).

## When memory runs out

The allocators report failure by returning 0, and the callers decide what
happens. Many of them call `assertFailed` with the expression that failed,
for example `g_sEpisode.pSoundBuf` in the episode viewer or
`pAct->motionPack.pGlobalMat` in the actor code. In this build
`assertFailed` prints "> Exit Program" and stops the program with a `break`
instruction, so a full pool or a full matrix heap ends the game at once. The
assertion functions are described in
[runtime-libraries.md](runtime-libraries.md#assertions-and-debug-output).
`RgHeap` has its own `_Error`, which prints a dump and spins forever.
The pool and the menu pool have no checks of their own beyond the magic
values of the pool headers.

`src/main/assert_fail.c` holds the reporters. `assertFailed` (343 calls in
57 files) and `assertFailedWithFormat` (56 calls in 12 files) both go
straight to `assertExit`, without printing their arguments. The position
logger `debugLogSourcePosition` and the warning `assertWarnFormatted` are
empty. `errorFatal` prints "> Error!!" and its message before it exits, and
nothing calls it. `src/main/traceLog.c` adds the trace printer
`tracePrint`, which nothing calls, and `LOG`, which is empty. The same
file `src/main/assert_fail.c` also holds `iopSubBindRpcServer` (see
[IOP memory](#iop-memory)) and the constant tables of zlib's decompressor,
which belong to the library zone described in
[runtime-libraries.md](runtime-libraries.md#zlib-and-libpng).
