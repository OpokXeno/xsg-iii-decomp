# Runtime libraries

Close to 30 percent of the code in the main executable `SLUS_213.89` was not
written for this game. It comes from the libraries that every PlayStation 2
game of its time linked in: the start-up code and the C library of the
compiler, the system libraries of Sony's SDK, the movie and stream audio
middleware of CRI Middleware, a reduced zlib and libpng, and the EE side of the
game's sound driver, SNDF. The game's own code calls these libraries but never
the other way round, except for the single call from the start-up code into
`main`.

The libraries sit in fixed zones of the code section. Their data follows the
game's data in each data section. They talk to the second processor of the
console, the IOP, through the SIF link, and on the IOP side the game loads ten
modules from the disc. Two of those modules belong to the game: the sound
driver `SNDFI.IRX` and a small helper module of the studio, `IOPSUB.IRX`.

Many of the library functions carry descriptive labels in the source instead
of their library names. Where the calls make it clear, the likely library name
is given next to the label.

[← Back to the overview](../README.md)

## Source files

The library zones have no source of their own. These game files hold the
calls into them and the small pieces of library glue.

| File | Contents |
| --- | --- |
| `src/main/control_entry.c` | `gameBootAndScreenLoop` (the program's `main`) and `InitializeSystem`, which reboots the IOP, loads the IOP modules and starts every subsystem |
| `src/main/ioRpc.c` | The client of the `IOPSUB` module: `ioRpcCall`, the queries, the notify, the post and the fetch commands |
| `src/main/assert_fail.c` | The bind of the `IOPSUB` server (`iopSubBindRpcServer`), the assertion and error reporters, and the constant tables of zlib's `inflate` |
| `src/main/traceLog.c` | `tracePrint`, the empty `LOG` and three empty functions with the same signature |
| `src/main/xgl_cd.c` | The disc library: CRI's `ADXF` disc device, `libcdvd`, the SIF module and overlay loaders, the IOP file I/O |
| `src/main/xgl_intc.c` | Interrupt and DMA handlers through the kernel |
| `src/main/xgl_1.c` | Interrupt masking, `sceIpuSync`, the memory card library start |
| `src/main/xgl_pad.c` | The pad library |
| `src/main/xgl_mc_request.c` | The memory card library |
| `src/main/xgl_render.c`, `src/main/xgl_jpeg.c`, `src/main/Packet.c` | The graphics library and the packet library |
| `src/main/moviePlayer.c` | The Sofdec movie player |
| `src/main/sound_driver.c` | CRI ADX, the SNDF client and the sound library on the IOP |
| `src/main/game_movie.c`, `src/ov01/title.c` | The PNG reader |
| `include/main/sce_sif.h` | The SIF client record `sceSifClientData` |
| `include/main/assert_fail.h` | The prototypes of the assertion functions |
| `include/debug_break.h` | `DEBUG_BREAK`, the `break` instruction of the assertion exit |

## Library zones

The code section `.text` runs from `0x00120000` to `0x003172E8`. It holds
two ranges of game code and six library zones. The CRI middleware sits
directly after the start-up code, and the Sony SDK and the C runtime come
after the game.

| Zone | Range | Functions | Bytes |
| --- | --- | ---: | ---: |
| Start-up code (crt0) | `0x00120000`–`0x00120250` | 3 | 592 |
| CRI middleware (Sofdec, ADX) | `0x00120250`–`0x0017CE40` | 3,232 | 379,888 |
| SNDF sound client | `0x0017CE40`–`0x00181950` | 84 | 19,216 |
| Game code, first range | `0x00181950`–`0x00190720` | | |
| zlib and libpng | `0x00190720`–`0x00193468` | 21 | 11,592 |
| Game code, second range | `0x00193468`–`0x002E69B8` | | |
| Sony SDK | `0x002E69B8`–`0x00303A50` | 766 | 118,936 |
| C runtime | `0x00303A50`–`0x003172E8` | 209 | 80,024 |

The game code of the main executable has 5,594 functions with 1,450,784 bytes.
The libraries have 4,315 functions with 610,248 bytes. The overlays hold only
game code: 21 functions in `OV01`, 1,364 in `OV02` and 307 in `OV04`.

The edges of the zones follow from the call graph. Game code calls into every
library zone. The SNDF client calls CRI, the SDK and the C runtime. No
library calls game code, with one exception, the call of the start-up code at
`0x00120198` to `main` at `0x00181AF0`. The second game range starts with
the `IOPSUB` client, whose function `ioRpcCall` lies at `0x00193468`.

The data of the libraries follows the same order in each data section.

| Section | zlib | Sony SDK | CRI | SNDF client | C runtime |
| --- | --- | --- | --- | --- | --- |
| `.data` | `0x004C7C58` (8 bytes, between two game files) | `0x004EC8C0` | `0x004EE050` (152,560 bytes) | `0x00513440` | `0x00515378` |
| `.rodata` | `0x00540500` | `0x00542DF8` | | `0x0054CDF0` | `0x0054D9B0` |
| `.bss` | | `0x008E8880` | `0x008F0848` (84,216 bytes) | `0x00905140` (46,176 bytes) | `0x009105A0` |

The memory map of the whole program is described in
[memory.md](memory.md#the-ee-memory-map).

```
0x00120000 ┌──────────────────────────────┐
           │ crt0                         │  entry 0x00120008
0x00120250 ├──────────────────────────────┤
           │ CRI middleware               │  Sofdec movies, ADX audio,
           │ 3,232 functions, 371 KiB     │  ADXF disc access
0x0017CE40 ├──────────────────────────────┤
           │ SNDF sound client            │  talks to SNDFI.IRX
0x00181950 ├──────────────────────────────┤
           │ game code, first range       │  main at 0x00181AF0
0x00190720 ├──────────────────────────────┤
           │ zlib inflate, PNG reader     │
0x00193468 ├──────────────────────────────┤
           │ game code, second range      │  starts with ioRpcCall
           │ (most of the game)           │
0x002E69B8 ├──────────────────────────────┤
           │ Sony SDK 3.0                 │  kernel, SIF, cdvd, graph,
           │ 766 functions                │  pkt, pad, mc, ipu, sdr
0x00303A50 ├──────────────────────────────┤
           │ C runtime                    │  libc, libm, soft-float
0x003172E8 └──────────────────────────────┘
```

The diagram shows the direction of the calls between the zones.

```mermaid
flowchart TD
    CRT0["crt0"] -->|"main"| GAME["game code"]
    GAME --> CRI["CRI middleware"]
    GAME --> SNDF["SNDF client"]
    GAME --> ZLIB["zlib and PNG reader"]
    GAME --> SDK["Sony SDK"]
    GAME --> RT["C runtime"]
    SNDF --> CRI
    SNDF --> SDK
    SNDF --> RT
    SDK --> KERNEL["EE kernel syscalls"]
    SDK -->|"SIF"| IOP["IOP modules"]
```

## Versions

Every library has left its build strings in the executable or in its IOP
module, which dates the whole set.

| Library | Version string | Date |
| --- | --- | --- |
| Sony SDK (`libkernel`, `libcdvd`, `libdma`, `libgraph`, `libipu`, `libmpeg`, `libpkt`, `libsdr`) | banners `3000` | SDK 3.0 |
| Sony `libmc` | banner `3030` | SDK 3.0 |
| CRI Sofdec | `MWSFD/PS2EE Ver.3.65`, `CRI SFD/PS2EE Ver.1.966`, with the parts MPS, MPV, M2V, SFH, SFX, CFT and SUD | built `Aug  9 2005` |
| CRI configuration | `CRI CFG/PS2EE Ver.1.002` | built `Sep 20 2005` |
| zlib | `inflate 1.2.1 Copyright 1995-2003 Mark Adler` | |
| libpng | `libpng version 1.2.7 - September 12, 2004` | |
| SNDF driver (`IOP/SNDFI.IRX`) | `SNDF Driver Ver 2.27k` | `Jan 31 2006` |
| `IOP/IOPSUB.IRX` | `Monolithsoft_IOP_Driver`, 2,737 bytes | |
| `IOP/SDRDRV.IRX` | `SDR driver version 4.0.1 (C) SCEI` | |

The pad library, the remote memory card library and the network libraries
have no banner. The pad functions are present all the same (see
[Pads](#pads)). The CRI executable also carries ADX strings. The SNDF client
on the EE side carries the strings "EE Work Size", "IOP Work Size" and
`BASE_SFREQ`, which connect it to `SNDFI.IRX`.

## Start-up

The entry point at `0x00120008` lies in the start-up code. It sets up the
environment of the program, in the usual way of the SDK, and calls `main`,
which is `gameBootAndScreenLoop` in `src/main/control_entry.c`. The
constructor and destructor lists `.ctors` and `.dtors` at `0x00515AE4`
are 8 bytes each, room for an empty list each.

The first thing `gameBootAndScreenLoop` does is call `bootRuntimeSetup`,
a routine at `0x00309B48` in the C runtime zone. A call from `main` into
the runtime before anything else is what the GCC function `__main` is for:
it runs the global constructors. `bootRuntimeSetup` is `__main`: it sets a
flag at `0x009105B8` so that it runs only once, then calls the constructors of
the list at `0x00515AE4` from the last to the first and registers the
routine that runs the destructors at exit. Then `main` stores `argc` and `argv` in `mainParamArgc` and
`mainParamArgv`, calls `BootDisplay` (a function of overlay 1 with an empty body) and calls `InitializeSystem`.

`InitializeSystem` brings the libraries up in a fixed order.

1. `sceSifInitRpc(0)` and `sceCdInit(0)` start the SIF remote calls and
   the disc library.
2. `sceSifRebootIop("cdrom0:\IOP\IOPRP300.IMG;1")` replaces the IOP
   kernel modules with the replacement image from the disc. The call is
   repeated until it succeeds, and `sceSifSyncIop` is repeated until the IOP
   has rebooted.
3. `sceSifInitRpc(0)` again, `sceSifInitIopHeap`, `sceSifLoadFileReset`,
   `sceCdInit(0)`, `sceCdMmode(2)` (media type 2, a DVD) and `sceFsReset`
   reconnect the services that the reboot cut. `xglCdInitHookNoop` is an
   empty function in this place.
4. The IOP modules load (see the next section). Between `sdrdrv` and
   `cri_adxi` the sound library on the IOP is started with
   `soundIopDriverStart` and `soundIopParam(1, 0x8000, 0)`.
5. The game's own subsystems start: `xglCdInitial` (disc library and CRI
   disc device), `soundDriverSetup` (CRI ADX and SNDF), `xglPadInitial`,
   `xglMcInitial`, `xglDmaInitial`, `xglIntrInit` (kernel handlers),
   `iopSubBindRpcServer`, `xglGeometryInit`, the packet buffers,
   `xglRenderInit` (graphics library), `xglFontInitial`,
   `moviePlayerSetSize` and `systemStateInit`.

Back in `main`, the disc device is opened, `xglRenderScaledBegin` starts the
movie library with `moviePlayerInit`, the first frame is drawn, the
master sound bank is loaded and the logo overlay runs. Then `main` loops over
the title screen, as described in
[files-and-resources.md](files-and-resources.md#overlays) and
[title-and-boot.md](../game/title-and-boot.md).

```mermaid
sequenceDiagram
    participant C as crt0
    participant M as gameBootAndScreenLoop
    participant I as InitializeSystem
    participant S as Sony SDK
    participant P as IOP
    C->>M: main(argc, argv)
    M->>M: bootRuntimeSetup (__main)
    M->>I: InitializeSystem
    I->>S: sceSifInitRpc, sceCdInit
    I->>S: sceSifRebootIop(IOPRP300.IMG), sceSifSyncIop
    S->>P: reboot with the replacement modules
    I->>S: sceSifInitRpc, sceSifInitIopHeap, sceSifLoadFileReset
    I->>S: sceCdInit, sceCdMmode(2), sceFsReset
    I->>P: sio2man, mcman, mcserv, padman, libsd, sdrdrv
    I->>P: soundIopDriverStart, soundIopParam(1, 0x8000, 0)
    I->>P: cri_adxi, sndfi, iopsub
    I->>I: xglCdInitial, soundDriverSetup, pad, mc, dma, intc
    I->>P: iopSubBindRpcServer
    I->>I: geometry, packets, render, font, movie size, scratchpad
    M->>M: logo, then the title loop
```

## IOP modules on the disc

The folder `IOP` of the disc holds ten files. `IOPRP300.IMG` is the
replacement image of the IOP kernel modules, the other nine are modules that
`InitializeSystem` loads with `xglCdSifLoadModule(name, args)`. That
function builds the path `cdrom0:\IOP\` plus the name in capital letters
plus `.IRX;1`, measures the argument list, a list of strings that ends with
two zero bytes, and calls `xglCdIopModuleLoad`, the SDK's module loader at
`0x002ED390`. It is `sceSifLoadModule`: it binds the SIF server
`0x80000006`, the IOP's file loader, and calls its function 0, the module
load.

| Order | File | Arguments | Role |
| ---: | --- | --- | --- |
| | `IOPRP300.IMG` | | Replacement IOP kernel, loaded by `sceSifRebootIop` |
| 1 | `SIO2MAN.IRX` | | The serial bus of pads and memory cards |
| 2 | `MCMAN.IRX` | | Memory card manager |
| 3 | `MCSERV.IRX` | | Memory card server for `libmc` |
| 4 | `PADMAN.IRX` | | Pad manager for `libpad` |
| 5 | `LIBSD.IRX` | | The sound processor library |
| 6 | `SDRDRV.IRX` | | The remote server of the sound library, used by `libsdr` |
| 7 | `CRI_ADXI.IRX` | `sdinit=0`, `spucore=2` | The IOP side of CRI ADX |
| 8 | `SNDFI.IRX` | | The SNDF sound driver |
| 9 | `IOPSUB.IRX` | | The studio's helper module (see [SIF and the IOPSUB client](#sif-and-the-iopsub-client)) |

`sdinit=0` most likely tells the module not to initialise the sound
processor itself, since the game has already done that through `libsdr`.
The meaning of `spucore=2` is not visible in the game's code. The modules'
roles follow from their names and from the libraries that use them on the EE
side. How the sound modules work together is described in
[audio.md](audio.md).

```mermaid
flowchart LR
    subgraph EE["EE libraries"]
        PAD["libpad"]
        MC["libmc"]
        SDR["libsdr"]
        ADX["CRI ADX"]
        SNDFC["SNDF client"]
        IOR["ioRpc.c"]
        CDVD["libcdvd"]
    end
    subgraph IOP["IOP modules"]
        MCS["MCSERV, MCMAN, SIO2MAN"]
        PADM["PADMAN, SIO2MAN"]
        SDRD["SDRDRV, LIBSD"]
        ADXI["CRI_ADXI"]
        SNDFI["SNDFI"]
        IOPSUB["IOPSUB"]
        CDK["disc services<br/>of IOPRP300.IMG"]
    end
    PAD -->|"SIF"| PADM
    MC -->|"SIF"| MCS
    SDR -->|"SIF"| SDRD
    ADX -->|"SIF"| ADXI
    SNDFC -->|"SIF"| SNDFI
    IOR -->|"SIF RPC 0x4E3C"| IOPSUB
    CDVD -->|"SIF"| CDK
```

## The EE kernel

The kernel of the Emotion Engine is reached through system calls. The SDK
wraps each of them in a short stub at the start of its zone. The game uses
them for three purposes.

**Interrupts.** `xglIntrInit` in `src/main/xgl_intc.c` registers its
handlers with `AddIntcHandler(cause, handler, 0)` and
`AddDmacHandler(channel, handler, 0)`, and the matching enable and disable
functions switch single causes and channels on and off. The table
`xglIntcRecords` lists the GS (cause 0, twice), the start and the end of the
vertical blank (2 and 3), VIF0, VIF1, VU0, VU1, the IPU and the timers 0 and 1
(4 to 10). `xglDmaRecords` lists the DMA channels VIF0, VIF1, GIF, from IPU,
to IPU, from scratchpad and to scratchpad (0, 1, 2, 3, 4, 8, 9). Every handler
counts its events and ends with the instructions `sync` and `ei`, which is
the end of a handler as the kernel expects it. `RemoveIntcHandler` and
`RemoveDmacHandler` take them all down again. What the handlers do is
described in [xgl.md](../libraries/xgl.md#interrupts).

**Interrupt masking.** `DIntr` and `EIntr` close and open the interrupts
around short critical sections in `src/main/xgl_1.c`.

**Caches.** `FlushCache(0)` writes the data cache back to memory before the
DMA controller reads data that the CPU has just written. It is called in six
files: `src/main/xgl_cd.c`, `src/main/xgl_dma.c`, `src/main/xgl_render.c`,
`src/main/Packet.c`, `src/main/game_movie.c` and `src/main/EventViewer.c`.
`FlushCache(2)` clears the instruction cache, which `xglCdLoadOverlay`
needs after it has loaded new code into the overlay slot. The SDK function
labelled `cacheWritebackRange(start, end)` writes back only a range and is
`SyncDCache`: it turns the interrupts off when they are on, rounds both ends
down to 64 bytes, runs the write-back loop and turns the interrupts back on. It is called in `src/main/game_movie.c`,
`src/main/xgl_render.c`, `src/main/saveScreen.c` and `src/main/xgl_1.c`.

The game creates no thread and never uses the semaphores or the alarms of the
kernel (see [memory.md](memory.md#threads)).

## Sony libraries

The SDK zone holds 766 functions. The game calls more than a hundred of them
directly. The tables group them by library. A label in the
source that differs from the library name is shown with the likely library
name.

### Disc

`src/main/xgl_cd.c` is the only user of the disc library `libcdvd`. It
reads by sector through CRI's disc device when that is open, and through
`libcdvd` otherwise. The disc library and the read queue are described in
[files-and-resources.md](files-and-resources.md).

| Function | Use |
| --- | --- |
| `sceCdInit` | Start of the library, also from `InitializeSystem` |
| `sceCdMmode` | Media type, 2 |
| `sceCdRead`, `sceCdSync`, `sceCdGetReadPos`, `sceCdGetError` | Reading sectors and watching the read |
| `sceCdPause`, `sceCdBreak` | Stopping the drive and a read |
| `sceCdDiskReady` | Waiting for the drive |
| `xglCdDiscFileLocate` (`sceCdSearchFile`, a call to the SIF server `0x80000597`) | The position of a file in the ISO directory |
| `xglCdTrayStatusGet` (`sceCdStatus`, function `0x0C` of the CD command server) | The drive status, used to see an open tray |
| `xglCdTrayCheck` (`sceCdTrayReq`, function 5) | Whether the tray was opened since the last check |
| `xglCdDiscTypeGet` (`sceCdGetDiskType`, function 3) | The type of the disc in the drive |
| `xglCdClockRecordRead` (`sceCdReadClock`, function 1) | The real-time clock of the console, as BCD fields |
| `xglCdInitIopBufferPool(0x40, 0x10, address)` (`sceCdStInit`, the stream request, function 9 of the CD command server) | The stream buffer of 64 sectors in 16 parts in IOP memory |

The SIF part of the SDK loads code into both processors.

| Function | Use |
| --- | --- |
| `sceSifInitRpc`, `sceSifRebootIop`, `sceSifSyncIop` | Start of the SIF and the IOP reboot |
| `sceSifInitIopHeap`, `xglCdIopBufferAlloc` (`sceSifAllocIopHeap`, function 1 of the IOP heap server `0x80000003`) | IOP memory, `0x20080` bytes for the disc stream buffer |
| `sceSifLoadFileReset`, `xglCdIopModuleLoad` (`sceSifLoadModule`, function 0 of the file loader `0x80000006`) | Loading the IOP modules |
| `xglCdSifLoadOverlayElf` (`sceSifLoadElf`, function 1 of the file loader with the section name "all") | Loading an overlay file into EE memory. `xglCdLoadOverlay` repeats the call until it returns 0 |
| `sceSifBindRpc`, `sceSifCallRpc` | The remote calls to `IOPSUB` (see [SIF and the IOPSUB client](#sif-and-the-iopsub-client)) |
| `ioRpcSendPostedRecord` (`sceSifSetDma`, the kernel call 119), `ioRpcReplyBlockDecode` (`sceSifGetOtherData`, the SIF command `0x8000000C`) | Data transfers to and from IOP memory |

The file functions of the SDK reach files through the IOP. `sceFsReset`
resets the file service after the IOP reboot. When a path points to the development host
instead of the disc, the path resolver of `src/main/xgl_cd.c` opens the file
with `sceOpen(path, 1)` and measures it with `sceLseek`, and the read
service reads it with `sceRead`. Two development tools write files:
`src/ov02/battle_counters_dump.c` writes the battle statistics as a text
file headed "ゼノサーガ ＥＰⅢ テストプレイデータ" ("Xenosaga EP III test play
data"), and `src/ov04/board_play.c` writes a picture of a minigame board as
a BMP file, after removing the old one with `sceRemove`. Both open their
files with `sceOpen(path, 0x602, 0x1FF)`, which creates or truncates the file
for writing, and use `sceWrite` and `sceClose`.

### Pads

`src/main/xgl_pad.c` calls twelve functions of `libpad`, although the
library left no banner: `scePadInit`, `scePadPortOpen`, `scePadRead`,
`xglPadQueryState` (likely `scePadGetState`), `scePadGetReqState`,
`scePadInfoMode`, `scePadSetMainMode`, `scePadInfoAct`,
`scePadSetActAlign`, `scePadSetActDirect`, `scePadInfoPressMode` and
`scePadEnterPressMode`. The last two switch the pressure-sensitive buttons
on. The set-up machine of the pad and the vibration are described in
[xgl.md](../libraries/xgl.md#controllers).

### Memory cards

`src/main/xgl_mc_request.c` uses `libmc`: `sceMcOpen`, `sceMcRead`,
`sceMcWrite`, `sceMcClose`, `sceMcGetInfo` and `sceMcSync` (also in
`src/main/saveScreen.c`), and under its own labels
`xglMcMakeDirectory` (`sceMcMkdir`, which is `sceMcOpen` with the mode
`0x40`), `xglMcReadDirectory` (`sceMcGetDir`, function `0x0D` of the card
server), `xglMcDeleteFile` (`sceMcDelete`, function `0x0F`),
`xglMcFormatCard` (`sceMcFormat`, function `0x10`) and `xglMcUnformatCard`
(`sceMcUnformat`, function `0x11`). `xglMcSdkInit`, called from `src/main/xgl_1.c`, is most
likely `sceMcInit`. Saving is described in [save-data.md](save-data.md).

### Graphics

`libgraph` sets up the GS and synchronises with it.

| Function | Users | Use |
| --- | --- | --- |
| `xglRenderResetGraph` (`sceGsResetGraph`) | `src/main/xgl_render.c` | Reset of the GS and choice of the video mode. It writes the reset bit `0x200` to the GS register `CSR` at `0x12001000` |
| `xglRenderResetPath` (`sceGsResetPath`) | `src/main/xgl_render.c` | Reset of the paths to the GS. It resets VIF1 (`0x10003C10`) and the GIF (`0x10003000`) and writes a starting block into the VIF1 FIFO |
| `sceGsSetDefDispEnv` | `src/main/xgl_render.c`, `src/main/game_movie.c`, `src/main/screenMonitor.c` | A display environment |
| `xglRenderPutDispEnv` (`sceGsPutDispEnv`), `xglRenderPutDrawEnv` (likely `sceGsPutDrawEnv`) | `src/main/xgl_render.c` | Setting the environments. `xglRenderPutDispEnv` writes the display registers of the GS from `0x12000000` on (`PMODE`, `SMODE2`, `DISPFB`, `DISPLAY`, `BGCOLOR`) |
| `sceGsSyncV` | `src/main/xgl_render.c`, `src/main/xgl_cd.c` | Waiting for the vertical blank |
| `sceGsSyncPath` | `src/main/xgl_render.c`, `src/main/xgl_dma.c`, `src/main/saveScreen.c`, `src/main/xgl_1.c` | Waiting until the transfer paths are idle |
| `sceGsSyncVCallback` | `src/main/xgl_render.c`, `src/main/moviePlayer.c`, `src/main/sound_driver.c` | The vertical blank callback. `soundDriverSetup` installs `soundVSyncCallback`, which runs the CRI server `ADXM_ExecVint`, `xglRenderSyncInit` installs `xglRenderVSyncCallback`, and `moviePlayerTerminate` removes the callback |
| `sceGsSetDefLoadImage`, `sceGsExecLoadImage`, `sceGsSetDefStoreImage`, `sceGsExecStoreImage` | `src/main/xgl_jpeg.c`, `src/main/pxy_packet_state.c`, `src/main/cur_matrix_asm.c` | Picture transfers to and from GS memory |

How the game uses the GS is described in [rendering.md](rendering.md).

### Packets

The packet library `libpkt` writes VIF1 DMA chains. It is the most widely
used part of the SDK. `src/main/Packet.c` sets up the packet records with
`xglPacketHalfInit`. It sets the current and the base pointer of the
record to the buffer and the tag pointer to 0, the body of `sceVif1PkInit`
and of the GIF version alike, so it is likely `sceVif1PkInit` because the
records build VIF1 chains.

| Function | Files | Writes |
| --- | ---: | --- |
| `sceVif1PkCnt` | 27 | A `CNT` tag, the data follows in the chain |
| `sceVif1PkRef` | 18 | A `REF` tag that points to data elsewhere |
| `sceVif1PkOpenDirectHLCode`, `sceVif1PkCloseDirectHLCode` | 14 | A `DIRECTHL` block to the GS |
| `sceVif1PkAddDataN` | 13 | Raw quadwords |
| `sceVif1PkAddDirectDataN` | 12 | Quadwords inside a direct block |
| `sceVif1PkAddCode` | 10 | A VIF code |
| `sceVif1PkOpenUpkCode`, `sceVif1PkCloseUpkCode`, `sceVif1PkAddUpkData128N` | 7 | An `UNPACK` block to VU1 memory |
| `sceVif1PkOpenDirectCode`, `sceVif1PkCloseDirectCode` | 2 and 3 | A plain `DIRECT` block |
| `sceVif1PkAddUpkData128` | 3 | One quadword of an unpack block |
| `sceVif1PkCall`, `sceVif1PkRefLoadImage`, `sceVif1PkSize` | 2 each | A `CALL` tag, a picture upload, the used size |
| `sceVif1PkReset`, `sceVif1PkTerminate`, `sceVif1PkEnd` | 1 | Start and end of a chain, in `src/main/Packet.c` |
| `sceVif1PkReserve` | 1 | Room in a chain, in `src/main/xgl_font.c` |

The packets themselves are described in [rendering.md](rendering.md#packets).

### Movies and the IPU

The movie decoder of CRI uses the IPU, the MPEG decoder of the EE, through the
SDK. The game itself calls `sceIpuSync` once in `src/main/xgl_1.c`, and
`moviePlayerSetSize` calls a function of the SDK zone at `0x002FB030`,
labelled `moviePlayerResetDisplayState`. It is the initialisation of the IPU
from `libipu` (`sceIpuInit`): it stops the IPU's input DMA channel, resets
the IPU through bit 30 of `IPU_CTRL`, clears its input with the command
`BCLR`, feeds the tables at `0x00515170` and `0x005151C0` into the input FIFO
and gives the commands `SETIQ` (intra and non-intra), `SETVQ` and `SETTH`.
Nothing of the display is touched.
`libipu` and `libmpeg` are linked, as their banners show.

### The sound library

The sound processor of the console, the SPU2, is driven on the IOP by
`LIBSD.IRX`. The EE reaches it through `libsdr` and the server
`SDRDRV.IRX`. The game calls two functions at the end of the SDK zone.
`soundIopDriverStart` (at `0x003031D0`) is called once before the CRI
module is loaded, which fits `sceSdRemoteInit`. `soundIopParam` (at
`0x00303328`) takes a command number and its arguments, which fits
`sceSdRemote`.

| Call | File | Likely meaning |
| --- | --- | --- |
| `soundIopParam(1, 0x8000, 0)` | `src/main/control_entry.c` | Initialise the sound processor |
| `soundIopParam(1, 0x8010, 0x800, 0xFF0)`, `soundIopParam(1, 0x8010, 0x801, 0xFCC)` | `soundDriverSetup` in `src/main/sound_driver.c` | Set the mixer switches (`MMIX`, parameter `0x800` plus the core) of core 0 and core 1 |
| `soundIopParam(1, 0x8010, 0xB80 / 0xC80 / 0xB81 / 0xC81, volume)` | `soundEffectReturnWrite` | Set the left and right master volume of both cores |
| `soundIopParam(1, 0x8020, 0xB80)` | `soundEffectReturnSet` | Read the left master volume of core 0 |

The low bit of the parameter number selects the core, as the pairs
`0xB80`/`0xB81` and `0x800`/`0x801` show. The sound system is
described in [audio.md](audio.md).

## SIF and the IOPSUB client

`IOPSUB.IRX` is a small module of the studio, 2,737 bytes, which names
itself `Monolithsoft_IOP_Driver`. Its EE side is `src/main/ioRpc.c`, the
first file of the second game range, and the function
`iopSubBindRpcServer` in `src/main/assert_fail.c`.

`iopSubBindRpcServer` runs in `InitializeSystem` after the interrupt
handlers are installed. It calls `sceSifBindRpc(&gIoRpcCallBlock, 0x4E3C, 0)`
in a loop. A negative result prints "iopsub bind err" and stops the program
with a `break` instruction. A result where the field `serve` of the client
record is still 0 means that the server is not up yet: the function counts
down from `0xFFFF` in steps of 4 and tries again. `gIoRpcCallBlock` is a
`sceSifClientData` record (`include/main/sce_sif.h`) at `0x008BBF00`, at
the end of the static data of `src/main/sound_driver.c`.

`ioRpcCall(command)` sends one command with
`sceSifCallRpc(&gIoRpcCallBlock, command, 0, gIoRpcInputBlock, 0x40,
gIoRpcReplyBlock, 0x40, 0, 0)`. The call waits for the answer. The input and
the reply blocks are 16 words each, and the result is word 0 of the reply.

| Command | Function | Input | Result |
| --- | --- | --- | --- |
| `0x100` | `ioRpcQueryValue(value)` | the value | the reply word |
| `0x200 + i` | `ioRpcQueryIndexed(i)` | `i` | the reply word. No caller |
| `0x2FF` | `ioRpcSendNotify()` | | none |
| `0x400 + n` | `ioRpcPostRecord(n, source, size)` | | an IOP address, then a DMA transfer of `size` bytes from `source` to it. Returns the address, or -1 |
| `0x500 + n` | `ioRpcFetchBlock(n, destination, size)` | | an IOP address, then a copy of `size` bytes from it to `destination`. Returns the address, or -1 |

The post builds a record of four words, `{source, address, size, 0}`, and
hands it with a count of 1 to `ioRpcSendPostedRecord`, a system call stub of
16 bytes at `0x002E71E0`. The record has the layout of the SDK's
`sceSifDmaData`, and the stub is `sceSifSetDma`, the kernel call 119. The fetch calls
`ioRpcReplyBlockDecode(&receiveData, address, destination, size, 0)` at
`0x002E7C30`, which is `sceSifGetOtherData`: it sends the SIF command `0x8000000C` with
source, destination and size. The post does not
wait for its transfer to end.

The field uses these commands to keep two sound streams in IOP memory while
the EE buffers are used by other modes. `gameLoopResetRpcState` sends the
notify and queries the values `0x40800` and `0x1E800`, the sizes of the two
streams. The details are on [memory.md](memory.md#iop-memory).

```mermaid
sequenceDiagram
    participant G as game code
    participant C as ioRpc.c
    participant S as SIF (SDK)
    participant M as IOPSUB.IRX
    G->>C: ioRpcPostRecord(n, source, size)
    C->>S: sceSifCallRpc(command 0x400 + n)
    S->>M: request, 64 bytes
    M-->>S: reply word: IOP address
    S-->>C: gIoRpcReplyBlock[0]
    C->>S: sceSifSetDma({source, address, size, 0})
    S->>M: DMA EE to IOP
    G->>C: ioRpcFetchBlock(n, destination, size)
    C->>S: sceSifCallRpc(command 0x500 + n)
    M-->>C: reply word: IOP address
    C->>S: sceSifGetOtherData(address to destination)
    S-->>G: data back in EE memory
```

## CRI middleware

The largest library zone, 3,232 functions from `0x00120250` to
`0x0017CE40`, holds the middleware of CRI Middleware: the Sofdec movie player
(`MWSFD` 3.65 with the decoder `SFD` 1.966) and the ADX streaming audio
library with its file system `ADXF`. The game calls 48 functions of the zone.
`src/main/moviePlayer.c` calls the movie functions, `src/main/sound_driver.c`
and `src/ov02/kaogura.c` the audio functions and `src/main/xgl_cd.c` the
disc functions, and `src/main/xgl_render.c` runs the servers of the library. The zone keeps
152,560 bytes of initialised data and 84,216 bytes of static work memory.

### Sofdec movies

`src/main/moviePlayer.c` is the only file that talks to Sofdec. All its calls
use the CRI names, which the library's own strings confirm.

| Function | Called from | Use |
| --- | --- | --- |
| `mwPlyInitSfdFx(&params)` | `moviePlayerInit` | Starts the library with a frame rate of 59.94 and three flags |
| `mwPlyCalcWorkCprmSfd(&params)` | `moviePlayerParamsInit` | Size of the work area for the creation parameters |
| `mwPlyCreateSofdec(&params)` | `moviePlayerSetupObject` | Creates a player in a given work area |
| `mwPlyStartFileSofdec(handle, name)` | the start of a movie | Plays a file |
| `mwPlyGetCurFrm`, `mwPlyRelCurFrm` | the frame step | Takes the current decoded frame and gives it back |
| `mwPlyGetStatusSofdec` | the frame step | The player state, which tells the end of the movie |
| `mwPlyPauseSofdec(handle, value)` | the pause | Pauses and resumes |
| `mwPlySetVolumeSofdec(handle, value)` | the volume update | The movie's sound volume, through `seVolumeCurve` |
| `mwPlyStopSofdec`, `mwPlyDestroySofdec` | the end of a movie | Stops and frees the player |
| `mwPlyExecServer` | `src/main/xgl_render.c` | The per-frame server of the library |
| `korgEvagSuspend`, `mwPlyFinishSfdFx`, `ADXT_DestroyAll` | `moviePlayerTerminate` | Shut-down of the library |

`korgEvagSuspend` is a misleading label. The function lies at `0x00132140`,
in the middle of the Sofdec functions, and is called as the first of the
three shut-down calls, so it belongs to Sofdec.

The creation parameters are filled by `moviePlayerParamsInit` with fixed
values.

| Field | Value | Constant |
| --- | --- | --- |
| `file_type` | 1 | `MOVIE_FILE_TYPE` |
| `composition_mode` | 17 | `MOVIE_COMPOSITION_MODE` |
| `max_bit_rate` | 7,000,000 | `MOVIE_MAX_BIT_RATE` |
| `max_width`, `max_height` | 512 and 448 from `moviePlayerSetSize`, or the values of `moviePlayerSetDimensions` | `moviePlayerWidth`, `moviePlayerHeight` |
| `frame_pool_count` | 3 | `MOVIE_FRAME_POOL_COUNT` |
| `stream_count` | 1 | `MOVIE_STREAM_COUNT` |

The work area that `mwPlyCalcWorkCprmSfd` asks for is provided by the caller.
`moviePlayerSetupObject(player, base)` creates the player at `base`, rounds
the work area up to 64 bytes and builds the GS transfer chain of the decoded
picture right after it. `movieRenderBufferBaseSize` returns the size of both
together, which the movie screens of `src/main/game_movie.c` allocate from
the pool. The title screen puts its movie work at the fixed address
`0x01400000`. The movie playback is described in
[cutscenes.md](../scripting/cutscenes.md) and the display of the frames in
[rendering.md](rendering.md#fmv-playback).

```mermaid
sequenceDiagram
    participant G as game_movie.c
    participant P as moviePlayer.c
    participant S as Sofdec
    participant R as xgl_render.c
    G->>P: moviePlayerSetupObject(player, work)
    P->>S: mwPlyCalcWorkCprmSfd, mwPlyCreateSofdec
    G->>P: start the movie
    P->>S: mwPlyStartFileSofdec(handle, name)
    loop every frame
        R->>S: mwPlyExecServer
        P->>S: mwPlyGetStatusSofdec
        P->>S: mwPlyGetCurFrm
        P->>R: upload the frame through the GS chain
        P->>S: mwPlyRelCurFrm
    end
    P->>S: mwPlyStopSofdec, mwPlyDestroySofdec
```

### The ADXF disc device

CRI's file system `ADXF` reads the disc for the game's own loader too.
`xglCdOpenDevice` in `src/main/xgl_cd.c` opens the whole disc as one CRI
file with `ADXF_Open("CDV:DVD-ROM", 0)` and keeps the handle in
`xglCdDeviceHandle`. When the handle exists, every sector read of the loader
goes through four functions of the CRI zone that carry labels in the source.

| Label | Address | Use | Likely CRI function |
| --- | --- | --- | --- |
| `xglCdDeviceSeek(handle, lbn, 0)` | `0x0015D000` | Moves to a sector | `ADXF_Seek` |
| `xglCdDeviceReadStart(handle, sectors, buffer)` | `0x0015CBF0` | Starts a read without waiting | `ADXF_ReadNw` |
| `xglCdDeviceReadStatus(handle)` | `0x0015D408` | Read state, done or error | `ADXF_GetStat` |
| `xglCdDeviceReadSectors(handle)` | `0x0015D3A0` | Sectors read so far, for the progress events | `ADXF_Tell` |
| `ADXF_Stop`, `ADXF_StopNw` | | Cancels a read, waiting or not | |

While a read runs, the loader calls `soundAdxmExecMain` (likely
`ADXM_ExecMain`) in its wait loops, so the ADX streams keep their buffers full
during long reads. Sharing one CRI device for files and audio lets CRI order
the requests of both on the single drive. Without the device the loader falls
back to `sceCdRead`. The loader is described in
[files-and-resources.md](files-and-resources.md#reading-a-file).

### ADX streams

The music, the voices and the other streamed sound of the game play through
ADX. `src/main/sound_driver.c` creates one ADX player per sound slot and
labels every CRI function by what it does for the game.

| Label | Use in the game | Likely CRI function |
| --- | --- | --- |
| `soundAdxps2Setup(0)`, `soundAdxmSetup(0)` | First steps of `soundDriverSetup` | `ADXPS2_SetupThrd`, `ADXM_SetupThrd` |
| `soundAdxtInit()` | After the vertical blank callback is installed | `ADXT_Init` |
| `soundVoiceCreate(2, work, size)` | One player per sound slot, in the slot's work buffer | `ADXT_Create` (two channels) |
| `soundVoiceDestroy` | Before a slot is recreated | `ADXT_Destroy` |
| `soundVoiceSetReloadSct(handle, 0x1E)` | After creation | `ADXT_SetReloadSct` |
| `soundVoiceSetSvrFreq(handle, value)` | After creation and on request | `ADXT_SetSvrFreq` |
| `soundVoiceStartFile(handle, name)` | `soundSlotStartFile` | `ADXT_StartFname` |
| `soundVoiceSetLoopFlag(handle, flag)` | Before a start and to end a loop | `ADXT_SetLpFlg` |
| `soundPlaylistReset`, `soundPlaylistAddFile`, `soundPlaylistSetLoop`, `soundPlaylistStart` | A list of files played without gaps | `ADXT_ResetEntry`, `ADXT_EntryFname`, `ADXT_SetSeamlessLp`, `ADXT_StartSeamless` |
| `soundVoicePause(handle, flag)`, `soundVoiceStop` | Pause and stop | `ADXT_Pause`, `ADXT_Stop` |
| `soundVoiceStatus`, `soundVoiceGetTime(handle, &count, &rate)` | State and play time | `ADXT_GetStat`, `ADXT_GetTime` |
| `ADXT_SetOutVol(handle, volume)` | Volume | (named in the source) |
| `soundVoiceGetLevel`, `soundVoiceSetSampleCallback` | The face cut-ins of `src/ov02/kaogura.c` install a sample callback on the player of sound slot 1 and read the play time while a voice plays. `soundVoiceGetLevel` reads the same counters as `ADXT_GetTime` and returns the time in hundredths of a second | not determined |
| `soundAdxtSetParameter(handle, data)` | Plays ADX data from memory, used by the disc change prompts | `ADXT_StartMem` (its inner routine names itself `adxt_StartMem2` in its error messages) |
| `soundStreamSetMode`, `soundDriverOutputOn`, `soundDriverOutputOff` | Further settings | not determined |
| `ADXM_ExecVint(0)` | `soundVSyncCallback` and `src/main/xgl_render.c` | (named in the source) |
| `soundAdxmExecMain` | The sound update and the disc waits | `ADXM_ExecMain` |

The names that the game passes to `soundVoiceStartFile` are not paths. The
sound driver looks the file up on the disc and writes its first sector and its
length in sectors as two hexadecimal numbers, `"%08x.%08x"`, which the CRI
library accepts as a direct position on the disc. The work buffer of each
player comes from the memory of the current mode (see
[memory.md](memory.md#sound-work-buffers)). The sound system as a whole is
described in [audio.md](audio.md).

```mermaid
flowchart LR
    A["soundSlotStartFile(slot, name)"] --> B["soundVoiceSetLoopFlag (ADXT_SetLpFlg)"]
    B --> C["soundVoiceStartFile (ADXT_StartFname)<br/>name = 'sector.count'"]
    C --> D["CRI ADX player in the slot's work buffer"]
    D --> E["ADXF reads the disc"]
    D --> F["CRI_ADXI.IRX on the IOP plays the samples"]
    G["vertical blank: ADXM_ExecVint"] --> D
    H["main loop and disc waits: ADXM_ExecMain"] --> D
```

## The SNDF sound client

The zone from `0x0017CE40` to `0x00181950`, 84 functions, is the EE side of
the sound driver `SNDFI.IRX`, version 2.27k of January 2006. Its strings
"EE Work Size", "IOP Work Size" and `BASE_SFREQ` belong to the client's
start, `soundDriverStartOutputRate`, which prints the two sizes and starts the
driver at the base rate of 48,000 Hz.
The client uses CRI, the SDK and the C runtime but never calls the game. It
plays the sound effects and the sequenced sound of the game from sound banks,
while ADX plays the streams. The game calls 22 functions of the zone, all from
`src/main/sound_driver.c`, all under labels.

| Label | Use in the game |
| --- | --- |
| `soundIopDriverSetup(&setup)` | Starts the driver with a set-up block of six words: the work size `0x35100` first, the IOP work address `0x1D9000` last |
| `soundDriverStartOutputRate` | Called right after the set-up |
| `soundDriverSendCommand(channel, command, value)` | A command word to the driver: `0xA0320000` with `0x7D` at set-up, `0xA0001100` to stop a channel, `0xA0000100`, `0xA0000500`, `0xA0000600`, `0xA0000800` and `0xA0000900` for output and stream modes |
| `soundDriverSendUploadBlock(0xA4000000, 0x600)` | Sent by `seLoadMasterBank` after the master bank is installed |
| `seBankLoadFile(id, location, buffer, 0x20000, 0, 0)` | Loads a bank from the disc through a buffer of `0x20000` bytes |
| `soundBankLoadStatus(id)` | The state of a bank load |
| `soundSlotRegisterBank`, `soundSlotRegisterNumberedBank` | Registers an installed bank |
| `soundSongSetPairTable(&table)` | A table of key and value pairs for a song |
| `soundChannelStartVoice(channel, bank, program, key, index)`, `soundChannelNoteOn` | Starts a note on a channel |
| `soundChannelSetVolume`, `soundChannelSetPan`, `soundChannelSetCentre` | Volume and position of a channel |
| `soundChannelKeyOff`, `soundChannelClearActive`, `soundChannelIsPlaying`, `soundChannelSetEnable` | State of a channel |
| `soundToneStart(id, volume, pan)` | A sound effect by number, for ids tagged `0x1xxxxxxx` |
| `soundDriverDrainEvents` | Reads the events that the driver reported, once per update |
| `soundDriverReadVectorWords` | Takes the addresses of four consecutive words, passed by `soundDriverSetVector` |
| `korgEvagAllUnitsSoundOff` | Silences every channel |

`seLoadMasterBank`, called by `main` during start-up, reads
`snd\dat\Master.dap` to `0x01F00000`, installs it as bank slot 0 and sends
the upload block. The other banks follow per scene.

`korgEvagAllUnitsSoundOff` carries a name from the KORG sound driver of an
earlier game. The function lies at `0x00180838`, inside the SNDF client, and
takes a bank slot below 48, a number from 8 to 15 and two values below
`0x80`, and queues for that slot the command word
`(0xA0 + number) << 24 | value1 << 16 | value2 << 8`. Nothing in it turns
sound off by itself, and its only caller, `sndfDriverReset`, which nothing
calls, passes no arguments. The driver, its commands and its banks are
described in [audio.md](audio.md).

## Library work in every frame

Several libraries need regular calls from the game to keep their streams
running. The game makes them from the frame step `xglRenderFrame` in
`src/main/xgl_render.c`, from the vertical blank interrupt and from the wait
loops of the disc library.

| When | Call | Library | Purpose |
| --- | --- | --- | --- |
| Vertical blank interrupt | `ADXM_ExecVint(0)` in `xglRenderVSyncCallback` and `soundVSyncCallback` | CRI | The timer part of the ADX and Sofdec servers |
| `xglRenderFrame`, first step `xglRenderMove` | `sceGsSyncPath(1, 0)` in a loop of up to 128 polls inside `xglRenderSyncWait`, with `mwPlyExecServer` after every busy poll | SDK, CRI | Waits for the end of the frame's transfers and lets Sofdec decode in the meantime |
| `xglRenderFrame`, second step `soundApplySettings` | `soundDriverDrainEvents`, then `soundAdxmExecMain` | SNDF client, CRI | Reads the events of the sound driver and runs the main server of ADX |
| `xglRenderFrame`, last step `xglPadRead` | `scePadRead` | SDK | Reads both pads |
| While the disc library waits for a read | `soundAdxmExecMain` | CRI | Keeps the streams fed during long reads |

When the transfers have not ended after the 128 polls, `xglRenderSyncWait`
resets the DMA channels and the GS path with `xglRenderResetPath` and
`xglRenderResetGraph(1, 0, 0, 0)`, sends a small packet from the scratchpad
that sets the display registers again, and waits for the next vertical blank
with `sceGsSyncV(0)`. The frame step as a whole is described in
[xgl.md](../libraries/xgl.md#the-frame-step).

```mermaid
flowchart TD
    VB["vertical blank interrupt"] --> V1["xglRenderVSyncCallback<br/>soundVSyncCallback"]
    V1 --> AV["ADXM_ExecVint(0)"]
    F["xglRenderFrame"] --> M["xglRenderMove"]
    M --> SW["xglRenderSyncWait"]
    SW --> SP["sceGsSyncPath(1, 0)"]
    SP -->|"busy"| EX["mwPlyExecServer"]
    EX --> SP
    SP -->|"idle and frame time reached"| S["soundApplySettings"]
    S --> DR["soundDriverDrainEvents (SNDF)"]
    DR --> AM["soundAdxmExecMain (ADXM_ExecMain)"]
    AM --> P["xglPadRead: scePadRead"]
    CD["disc wait loops"] --> AM2["soundAdxmExecMain"]
```

## zlib and libpng

The zone from `0x00190720` to `0x00193468` holds 21 functions, 11,592
bytes: the `inflate` decompressor of zlib 1.2.1 and a small PNG reader built
on parts of libpng 1.2.7. The zone lies between two ranges of game code, which
suggests that the studio linked a trimmed copy of both libraries into the
game. The two largest functions are the fast decoding loop `inflate_fast`, at
`0x00190E00` (1,408 bytes), which uses exactly the three messages "invalid
distance too far back", "invalid distance code" and "invalid literal/length
code", and the main state machine `inflate`, at `0x001914A0` (5,184 bytes),
which uses those and the messages of the header and block checks. The function at
`0x001928E0` refers to the libpng copyright text. The game calls
only the three functions at the end of the zone.

| Function | Address | Use |
| --- | --- | --- |
| `pngContextInit(context, work)` | `0x00193028` | Prepares a decoder context with a work area provided by the caller |
| `pngContextReadInfo(context)` | `0x001930A8` | Reads the chunks of the PNG file in memory, inflates the image data and writes every row, unfiltered, into the row buffer of the context (one call of `0x00192EC8` per row) |
| `pngContextReadImage(context, pixels)` | `0x001932A8` | Converts the rows to 32-bit GS pixels at `pixels`: a palette picture through its palette, an RGB picture with the alpha 0x80, an RGBA picture with the alpha (alpha + 1) / 2 and every fully transparent pixel cleared to 0 |

The context is a record of `0x60` bytes on the caller's stack. Its first word
points to the PNG file, which the caller has already read into memory, and its
second word to the buffer that receives the decoded rows. The other `0x58` bytes belong
to the reader. The reader never touches the disc and never allocates memory:
the work area of `inflate` and every buffer come from the caller.

The constant tables of `inflate` are not in the zone's own data. They lie in
the read-only data of `src/main/assert_fail.c`, right after the text of the
error reporter: the copyright text ` inflate 1.2.1 Copyright 1995-2003 Mark
Adler `, the base and extra-bit tables of the lengths and distances, the fixed
code tables (512 length codes and 32 distance codes), the order of the code
length codes and the error messages of the decoder.

Three places decode PNG files.

| Caller | File | Picture | Work area | File data |
| --- | --- | --- | --- | --- |
| The title screen, `src/ov01/title.c` | the title texture and the background | `0xE0000` bytes each | picture + `0x1E0000` | picture + `0xE0000` |
| The movie captions, `src/main/game_movie.c` | the caption pictures, `<name><image>.png` | slices of the caption buffer | `0x00980000` | `0x00990000` |
| The synopsis screen, `src/main/game_movie.c` | the overlay picture of the language | decoded to `0x00A40000`, then blended into the background | file + `0x10000` | the synopsis load address |

The captions decode through the fixed window at `0x00980000`, which other
modes use too (see [memory.md](memory.md#the-fixed-window)). The title
screen decodes into the pool region, after the menu textures it has read to
`0x00E00000`. The picture size of `0xE0000` bytes fits 512 × 448 pixels of
4 bytes.

```mermaid
flowchart LR
    A["xglCdReadFile(path, fileData)"] --> B["context.source = fileData<br/>context.pixels = destination"]
    B --> C["pngContextInit(context, work)"]
    C --> D["pngContextReadInfo(context)<br/>chunks, inflate, unfiltered rows"]
    D --> F["inflate 1.2.1<br/>tables in assert_fail.c"]
    D --> E["pngContextReadImage(context, pixels)<br/>32-bit GS pixels"]
    E --> G["RGBA pixels in EE memory"]
    G --> H["upload to GS memory as a texture"]
```

The game's own packed format `XC` does not use zlib. It has its own decoder,
described in [files-and-resources.md](files-and-resources.md#packed-xc-blocks).

## The C runtime

The last zone, from `0x00303A50` to `0x003172E8`, holds 209 functions of the
C library, the maths library and the compiler's helpers. Its data starts at
`0x00515378` in `.data` and `0x009105A0` in `.bss`, the very end of the
program's static memory. Most game files call it, and the counts below give
the number of source files that call each function.

### Memory and strings

| Function | Files |
| --- | ---: |
| `memset` | 151 |
| `sprintf` | 43 |
| `strcpy` | 27 |
| `printf` | 23 |
| `strcat`, `strcmp` | 20 each |
| `strlen` | 19 |
| `memcpy` | 11 |
| `bcopy`, `vsprintf` | 7 each |
| `strncmp` | 5 |
| `strncpy` | 4 |
| `sscanf`, `strcasecmp`, `vprintf` | 2 each |
| `memmove` | 2, both in `OV04` |

`memset` is the usual way to clear a record before use, which explains its
count. `printf` writes to the console of the development system and has no
visible effect on a retail console. Its calls remain in the debug screens and
in the reporters described in [Assertions and debug output](#assertions-and-debug-output).

Some runtime functions carry labels in the source that describe one use
instead of the function.

| Label | Address | Files | Calls | Likely function |
| --- | --- | ---: | --- | --- |
| `stringFindSubstring` | `0x0030EF98` | 5 | a string and the text to find | `strstr` |
| `textFindCharOrEnd` | `0x0030E4FC` | 4 | `(text, ']')`, `(text, '>')`, `(text, 0)` for the end of a text | `strchr` |
| `stringFindLastChar` | `0x0030EF48` | 2 | `(text, ';')` | `strrchr` |
| `packetSlotWord` | `0x0030C108` | 3 | a text of digits, also on the scratchpad, returning the number | `atoi` |
| `xglRandomNext` | `0x0030DD10` | 3 | no argument, the result taken modulo a range | `rand` |
| `xglFontDebugTextAlloc`, `xglFontDebugTextFree` | `0x0030C440`, `0x0030C498` | 1 | a size, then the returned pointer | `malloc`, `free` |
| `bootRuntimeSetup` | `0x00309B48` | 1 | first call of `main` | `__main` |

`malloc` is called in one place only: the debug text printer of
`src/main/gs_packet_setup.c` allocates a buffer of the format length plus
10 bytes, formats into it with `vsprintf`, prints it with the debug font and
frees it. Everything else in the game takes its memory from its own
allocators (see [memory.md](memory.md)). `rand` is used by the dissolve
filter of `src/main/filter.c` and the shattering effect of
`src/main/sefLinkedObject.c`. Most random numbers of the game come from the
game's own generators `xglSRand` and `xglFRand` (see
[xgl.md](../libraries/xgl.md#random-numbers)).

### Maths

The single-precision maths functions are used for angles and distances.

| Function | Files |
| --- | ---: |
| `sinf` | 25 |
| `cosf` | 13 |
| `atan2f` | 11 |
| `sqrt` | 8 |
| `tanf` | 5 |
| `acosf` | 4 |
| `atanf` | 3 |
| `asinf`, `fmodf` | 2 each |
| `floorf` | 1 |

Most vector and matrix work runs on the vector unit VU0 through the game's own
maths library (see [math.md](../libraries/math.md)).

### Software floating point and 64-bit integers

The floating-point unit of the EE has single precision only. Arithmetic in
double precision and some conversions go through helpers of the compiler's
runtime.

| Function | Files | Purpose |
| --- | ---: | --- |
| `dptofp` | 14 | Double to float |
| `__fixunssfdi` | 13 | Float to unsigned 64-bit integer |
| `dpmul` | 8 | Double multiplication |
| `fptodp` | 5 | Float to double |
| `dpAdd` | 3 | Double addition |
| `dpsub` | 2 | Double subtraction |
| `__muldi3`, `__divdf3`, `dpcmp`, `dpFromInt`, `dpToInt` | 1 each | 64-bit multiplication, double division, comparison and conversions |

The double helpers are needed wherever an expression mixes a float with a
double constant and wherever a float is passed to a variadic function such as
`printf`, since C passes floats to them as doubles. `__fixunssfdi` converts
a float to an unsigned 64-bit value, which C uses on the way to an unsigned
integer.

### Program exit

`exit(1)` is called in four places. Three of them are in the minigame
overlay `OV04` and stop on data the code cannot handle: a character without a
glyph in `src/ov04/hud.c`, a password code without a meaning in
`src/ov04/password.c` and a board script without its stop command in
`src/ov04/board_script.c`. The fourth is in the event viewer of
`src/main/EventViewer.c`, which exits when the drive is idle and the event in
its buffer is not the one it was asked to run.

```mermaid
flowchart TD
    G["game code"] --> MS["memory and strings<br/>memset 151 files"]
    G --> PF["printf, sprintf"]
    G --> MA["sinf, cosf, atan2f, sqrt"]
    G --> SF["soft float helpers<br/>dptofp, dpmul, __fixunssfdi"]
    G --> LB["labelled functions<br/>strstr, strchr, atoi, rand"]
    G --> MF["malloc and free<br/>one debug printer"]
    G --> EX["exit(1)<br/>four places"]
    PF --> CON["development console"]
```

## Assertions and debug output

The game keeps the calls of its development checks, but in the retail program
they report nothing. Five reporters in `src/main/assert_fail.c` and four
functions of `src/main/traceLog.c` carry them.

| Function | Calls | Files | What it does |
| --- | ---: | ---: | --- |
| `assertFailed(text, file, line)` | 343 | 57 | Ignores its arguments and calls `assertExit` |
| `assertFailedWithFormat(condition, file, line, format, ...)` | 56 | 12 | The same |
| `debugLogSourcePosition(file, line, format, ...)` | 59 | 16 | Nothing |
| `assertWarnFormatted(condition, file, line, format, ...)` | 23 | 4 | Nothing |
| `errorFatal(format, ...)` | 0 | 0 | Prints "> Error!!", the formatted message, then the format string once more, and calls `assertExit` |
| `assertExit()` | | | Prints "> Exit Program ====" and stops the processor with a `break` instruction |
| `tracePrint(format, ...)` | 0 | 0 | Formats into a buffer of 256 bytes and prints it |
| `LOG(vector, format, ...)` | 6 | 2 | Nothing |
| `sefLogVectorSinkPrimary`, `Secondary`, `Tertiary` | 0 | 0 | Nothing, with the signature of `LOG` |

A failed assertion is fatal. The `break` instruction raises an exception that
a retail console does not handle, so the game stops. The message, the file and
the line are passed but never printed, since `assertFailed` drops them before
`assertExit` prints its fixed line. `iopSubBindRpcServer` ends the same way
when the bind of the `IOPSUB` server fails, after printing "iopsub bind
err".

The checks in the code come in two forms. Most test a pointer or a value and
call `assertFailed` with the text of the test, the name of a source file and
a line number, for example `assertFailed("pCol", "TiDrawCollision.euc.c",
51)`. A few report a state that should never occur, with a negated text such
as `!s_bPacketOpen` or a negated Japanese sentence, as in the item loader of
`src/main/XenoActorEvent_ReadItem.c`. The file names that the strings carry
end in `.euc.c`, which suggests that the source files were written in the
Japanese EUC-JP encoding. Thirty-two different names appear, from the
collision and animation files of the `Ti` family (`TiMtnBlend`,
`TiWindBase`, `TiWater`, `TiCameraSolver`) to the E.S. battle files
(`robo_motion`, `robo_param`, `robo_map`), the actor events
(`XenoActorEvent`) and the test screens (`BlendTest`, `CullingTest`,
`ScisTest`, `XstAnimTest`, `test`).

`errorFatal` has no caller. If it were called, it would print the message
twice, once formatted and once as the raw format text.

```mermaid
flowchart TD
    A["assertFailed(text, file, line)<br/>343 calls"] --> X["assertExit"]
    B["assertFailedWithFormat<br/>56 calls"] --> X
    E["errorFatal<br/>no caller"] --> P1["printf '> Error!!'<br/>vprintf, printf"] --> X
    X --> P2["printf '> Exit Program'"]
    P2 --> BR["break: the program stops"]
    I["iopSubBindRpcServer<br/>bind error"] --> P3["printf 'iopsub bind err'"] --> BR
    D["debugLogSourcePosition<br/>assertWarnFormatted, LOG"] --> N["empty: returns at once"]
```

The debug screens of the game print with the debug font instead of
`printf`. They are
described in [debug-tools.md](../game/debug-tools.md).

## Library functions under game labels

Some functions inside the library zones carry labels that describe their use
in the game. The table collects them with their likely library names, which
follow from the zone, the arguments and the calls around them.

| Label | Zone | Likely function |
| --- | --- | --- |
| `bootRuntimeSetup` | C runtime | `__main` |
| `xglFontDebugTextAlloc`, `xglFontDebugTextFree` | C runtime | `malloc`, `free` |
| `xglRandomNext` | C runtime | `rand` |
| `stringFindSubstring`, `textFindCharOrEnd`, `stringFindLastChar` | C runtime | `strstr`, `strchr`, `strrchr` |
| `packetSlotWord` | C runtime | `atoi` |
| `cacheWritebackRange` | SDK | `SyncDCache` |
| `ioRpcSendPostedRecord`, `ioRpcReplyBlockDecode` | SDK | `sceSifSetDma`, `sceSifGetOtherData` |
| `xglCdIopModuleLoad`, `xglCdIopBufferAlloc`, `xglCdSifLoadOverlayElf` | SDK | `sceSifLoadModule`, `sceSifAllocIopHeap`, `sceSifLoadElf` |
| `xglCdInitIopBufferPool` | SDK | `sceCdStInit` |
| `xglCdDiscFileLocate`, `xglCdTrayStatusGet`, `xglCdTrayCheck`, `xglCdDiscTypeGet`, `xglCdClockRecordRead` | SDK | `sceCdSearchFile`, `sceCdStatus`, `sceCdTrayReq`, `sceCdGetDiskType`, `sceCdReadClock` |
| `xglPadQueryState` | SDK | `scePadGetState` |
| `xglMcSdkInit`, `xglMcMakeDirectory`, `xglMcReadDirectory`, `xglMcDeleteFile`, `xglMcFormatCard`, `xglMcUnformatCard` | SDK | `sceMcInit`, `sceMcMkdir`, `sceMcGetDir`, `sceMcDelete`, `sceMcFormat`, `sceMcUnformat` |
| `xglRenderResetGraph`, `xglRenderResetPath`, `xglRenderPutDispEnv`, `xglRenderPutDrawEnv` | SDK | `sceGsResetGraph`, `sceGsResetPath`, `sceGsPutDispEnv`, `sceGsPutDrawEnv` |
| `xglPacketHalfInit` | SDK | `sceVif1PkInit` |
| `soundIopDriverStart`, `soundIopParam` | SDK | `sceSdRemoteInit`, `sceSdRemote` |
| `moviePlayerResetDisplayState` | SDK | `sceIpuInit` |
| `planeRingSetFlag2000` | SDK (first function of the zone) | not determined |
| `xglCdDeviceSeek`, `xglCdDeviceReadStart`, `xglCdDeviceReadStatus`, `xglCdDeviceReadSectors` | CRI | `ADXF_Seek`, `ADXF_ReadNw`, `ADXF_GetStat`, `ADXF_Tell` |
| `soundAdxmExecMain` | CRI | `ADXM_ExecMain` |
| `soundVoice*`, `soundPlaylist*`, `soundAdx*` | CRI | `ADXT_*` and `ADXM_*` (see [ADX streams](#adx-streams)) |
| `korgEvagSuspend` | CRI | a Sofdec shut-down function |
| `korgEvagAllUnitsSoundOff` | SNDF client | the "all channels off" command of SNDF |

`planeRingSetFlag2000` at `0x002E69B8` is the first function of the SDK
zone and is called only from `src/ov02/robo_menu.c`. Either the zone starts
one function later, or the E.S. menu calls a library function under a
descriptive label. The calls alone do not settle it.
