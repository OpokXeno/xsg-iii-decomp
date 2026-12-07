# Boot, logos and title screen

When the console starts the executable, the C runtime start-up code calls the program's main function. In this source it is `gameBootAndScreenLoop` in `src/main/control_entry.c`. The function restarts the I/O processor, loads the IOP modules, initialises every `xgl` library module, opens the disc device and the movie player, shows the first frame by hand, loads the master sound bank and then enters OV01, the small overlay that holds the device check, the logo pictures and the title screen. OV01 is also built into the main executable, so the first title screen appears without an overlay read.

`gameBootAndScreenLoop` is also the dispatcher of the whole program. The title screen returns one 32-bit word. The low 24 bits are a function address and the top byte is an overlay number. The dispatcher loads that overlay and calls that function. In the shipped game two functions can come back from the menu: `Game()`, the play session described in [field.md](field.md), and `dataModeRun()`, the third menu entry ([section 6](#the-third-entry)). Both come with overlay 2 (OV02, the battle overlay). When the function returns, the title screen starts again.

A play session has its own set of picture screens that are drawn by the main executable and not by OV01: the story synopsis that is shown while a saved game loads, the disc change request, the intermission offered by scripts between chapters and the game over picture. They live in `src/main/game_movie.c` and are described here because they open and close a session.

All the screens on this page draw in the same way. A picture is stored on the disc as a JPEG or PNG file, it is decoded into a raw 512 by 448 image with 4 bytes per pixel, and that image is sent to the GS every frame while text or a fade is drawn on top of it.

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/main/control_entry.c` | `gameBootAndScreenLoop()` (the program's main function), `InitializeSystem()`, `xglSleep()`, the IOP module names and the start-up arguments `mainParamArgc` and `mainParamArgv` |
| `src/ov01/boot_display.c` | `BootDisplay()`, a function with an empty body that is called first |
| `src/ov01/frame_end_hook.c` | `frameEndHook()`, a function with an empty body that the device check and the title loop call once per frame |
| `src/ov01/logo.c` | `LogoFirst()`, the device check `device_check_sync()`, `logoWaitPad()`, `hdd_check()`, the memory card check `mc_check()`, the credit pictures `logoShowSlides()` and `logoDrawCreditBand()`, the button pictures `logoButtonIconDraw()` and their two small textures |
| `src/ov01/title.c` | `Title()`, the packet senders `titleSendFrameTags()`, `titleSendBackground()`, `titleVifPacketReopen()`, `titleDrawMenu()` and `titleSendDirectBlock()`, the fade `titleFadeTransition()`, the movie rotation `titleAdvanceMovie()` and all the packet templates of the screen |
| `src/main/game_movie.c` | Shared with the movie and caption player ([cutscenes.md](../scripting/cutscenes.md)). The functions used here are `gameOverScreen()`, `intermissionScreenRun()`, `discChangeScreenRun()`, `synopsisLoad()`, `synopsisShow()`, `GameSynopsisCrossfadeWait()`, `synopsisViewer()`, the picture helpers `DrawImage()`, `DrawBack()`, `redraw_frame()`, `movieCopyDisplayPage()`, `GameSynopsisDrawPanel()` and the text table relocation `captionTableRelocate()` |
| `include/main/control_entry.h`, `include/ov01/frame_end_hook.h`, `include/ov01/logo.h` | Prototypes, the memory card state union `McSlotState`, the status constants `LOGO_MC_STATUS_*` and the packet structs shared by the logo and the title |

The sections below follow the order of events. [Section 1](#1-start-up-from-the-c-runtime-to-the-first-frame) covers the start-up, [section 2](#2-the-overlays-and-the-title-loop) the overlays and the dispatcher, [section 3](#3-the-device-check-and-the-memory-card-check) and [section 4](#4-the-credit-pictures) the screens before the title, [section 5](#5-the-title-screen) the title screen, [section 6](#6-new-game-load-game-and-the-third-entry) the three menu entries, [sections 7 to 10](#7-starting-a-session) the screens around a play session and [section 11](#11-drawing-a-decoded-picture) the drawing code they share.

## 1. Start-up: from the C runtime to the first frame

The C runtime start-up code is the only code of the runtime that calls into game code. It calls `gameBootAndScreenLoop()` at address `0x00181AF0`, which is the second function of the game range after `InitializeSystem()` at `0x00181950`. The function never returns. It performs the whole start-up itself and then turns into the title loop. Its steps are:

1. `bootRuntimeSetup()` runs first. It belongs to the C runtime zone and has no source here.
2. It stores `argc` and `argv` in `mainParamArgc` and `mainParamArgv`. Nothing in the game reads them again.
3. `BootDisplay()` is called. It is the first function of OV01 (`0x00A80000`, 8 bytes) and its body is empty. The call works at this point only because OV01 is already in memory (see [section 2](#2-the-overlays-and-the-title-loop)).
4. `InitializeSystem()` restarts the IOP, loads the IOP modules and initialises the library modules ([below](#initializesystem)).
5. `xglCdOpenDevice()` clears the busy byte of the disc service and opens the CRI file device `"CDV:DVD-ROM"` with `ADXF_Open`. The handle stays in `xglCdDeviceHandle`.
6. `xglRenderScaledBegin()` sets the movie mode of the render state, runs `xglRenderInit()` a second time and starts the movie library with a frame rate of 59.94.
7. One frame is run by hand: `xglRenderFrame()` (draw, sound settings and pad read), `xglCdControlThread()` (one tick of the disc service), `xglStudioInit()` (reset every studio and activate the main cameras) and `xglStudioUpdate()`. The first, second and fourth call are the body of `xglSleep()`. `xglStudioInit()` sits between them because the studios must exist before they can be updated.
8. `seLoadMasterBank()` reads the file `snd\dat\Master.dap` to `0x01F00000`, installs it as sound bank 0 and sends an upload block to the sound driver. See [audio.md](../architecture/audio.md).
9. `xglCdLoadOverlay(1)` and `LogoFirst()` run the device check and the credit pictures.
10. The endless title loop of [section 2](#2-the-overlays-and-the-title-loop) starts.

Every screen of this page runs in one thread. The only thread code in the source belongs to the battle loader of OV02: `src/ov02/scene_load.c` declares `CreateThread`, `StartThread` and a stack of `0x1000` bytes (`loadThreadStack`) for its load threads ([battle-engine.md](battle-engine.md)). `xglSleep()` at `0x00181BC0` is three calls and nothing else: `xglRenderFrame()` runs `xglRenderMove()`, applies the sound settings and reads the pads, `xglCdControlThread()` ticks the disc service and `xglStudioUpdate()` moves the cameras. Every screen of this page is a loop that draws something and calls `xglSleep()` once per frame. The length of a frame is set by the byte `gVsyncsPerFrame`. `logoWaitPad()` sets it to 2 (so a frame lasts two vertical syncs) and the save screen sets it to 1 for its own duration.

The diagram shows the order of the start-up.

```mermaid
sequenceDiagram
    participant crt as C runtime start-up
    participant main as gameBootAndScreenLoop
    participant init as InitializeSystem
    participant iop as IOP
    participant ov1 as OV01 in the executable
    crt->>main: call
    main->>main: bootRuntimeSetup, store argc and argv
    main->>ov1: BootDisplay (empty)
    main->>init: call
    init->>iop: reboot with IOPRP300.IMG, wait for sync
    init->>iop: load sio2man, mcman, mcserv, padman, libsd, sdrdrv
    init->>iop: load cri_adxi, sndfi, iopsub
    init->>init: xglCdInitial ... systemStateInit
    main->>main: xglCdOpenDevice, xglRenderScaledBegin
    main->>main: first frame by hand, xglStudioInit
    main->>iop: seLoadMasterBank (Master.dap, bank 0)
    main->>ov1: xglCdLoadOverlay(1) (already loaded, skipped)
    main->>ov1: LogoFirst: device check, credit pictures
    loop forever
        main->>ov1: xglCdLoadOverlay(1), Title()
        ov1-->>main: selection word
        main->>main: load the overlay of the top byte, call the entry
    end
```

### InitializeSystem

`InitializeSystem()` follows a fixed order. It first brings the IOP into a known state:

1. `sceSifInitRpc(0)` and `sceCdInit(0)` start the remote procedure calls and the disc driver.
2. `sceSifRebootIop` restarts the IOP with the module image `cdrom0:\IOP\IOPRP300.IMG;1`. The call is repeated until it succeeds. Then `sceSifSyncIop()` is polled until the IOP answers.
3. `sceSifInitRpc(0)`, `sceSifInitIopHeap()`, `sceSifLoadFileReset()` and `sceCdInit(0)` set the services up again on the fresh IOP.
4. `sceCdMmode(2)` selects DVD media and `sceFsReset()` resets the file system. `xglCdInitHookNoop()` follows and does nothing.

It then loads nine IOP modules with `xglCdSifLoadModule()`. That function builds the path `cdrom0:\IOP\`, the module name in upper case and `.IRX;1`, counts the length of the optional argument block (a list of zero-terminated strings that ends with an empty string) and passes both to the IOP loader. The sound driver gets two extra calls in the middle of the list.

| Order | Name | Arguments | Role |
| --- | --- | --- | --- |
| 1 | `sio2man` | none | Serial bus manager for pads and memory cards |
| 2 | `mcman` | none | Memory card manager |
| 3 | `mcserv` | none | Memory card server used by the EE library |
| 4 | `padman` | none | Controller driver |
| 5 | `libsd` | none | Sound chip library |
| 6 | `sdrdrv` | none | Sound chip remote driver |
| | `soundIopDriverStart()` and `soundIopParam(1, 0x8000, 0)` | | Calls into the sound driver client, which has no source here |
| 7 | `cri_adxi` | `sdinit=0` and `spucore=2` | CRI ADX stream driver for music files and movie sound |
| 8 | `sndfi` | none | The IOP side of the SNDF sound driver |
| 9 | `iopsub` | none | The developer's own IOP module (`IOPSUB.IRX`), reached later through `iopSubBindRpcServer()` in `src/main/assert_fail.c` |

The sound modules are described in [audio.md](../architecture/audio.md) and [runtime-libraries.md](../architecture/runtime-libraries.md).

Last, the function initialises the library modules in this order:

| Call | What it prepares |
| --- | --- |
| `xglCdInitial()` | The disc service. It also records that overlay 1 is the overlay in memory (`xglCdLoadedOverlay = 1`) |
| `soundDriverSetup()` | The EE side of the sound driver: no song, the IOP driver with its work area, every channel and slot record cleared |
| `xglPadInitial()` | The controller layer |
| `xglMcInitial()` | The memory card layer |
| `xglDmaInitial()` | The DMA channels |
| `xglIntrInit()` | The interrupt handlers |
| `iopSubBindRpcServer()` | The connection to the `iopsub` module |
| `xglGeometryInit()` | The geometry state |
| `xglPacketInitDoubleBuffer(0xB00000, 0x180000, 50.0f)` | Two packet halves of `0x180000` bytes each from `0xB00000`. The top 50 percent of each half is reserved. See [rendering.md](../architecture/rendering.md) |
| `xglRenderInit()` | The render state |
| `xglFontInitial()` | The font module |
| `moviePlayerSetSize()` | Resets the movie display state and sets the movie size to 512 by 448 |
| `systemStateInit()` | Points the font escape and number buffers at the scratchpad (`0x70000000` and `0x70000100`), then resets the buffer cursor, the scene, the new game state and the memory card options |

The meaning of each region is explained in [memory.md](../architecture/memory.md), and the modules in [xgl.md](../libraries/xgl.md). The packet buffer starts at `0xB00000`, the address where the overlay slot of `0x80000` bytes ends ([section 2](#2-the-overlays-and-the-title-loop)).

```mermaid
flowchart TD
    A["sceSifInitRpc, sceCdInit"] --> B{"sceSifRebootIop(IOPRP300.IMG)<br/>returns nonzero?"}
    B -->|no| B
    B -->|yes| C{"sceSifSyncIop() nonzero?"}
    C -->|no| C
    C -->|yes| D["sceSifInitRpc, InitIopHeap,<br/>LoadFileReset, sceCdInit"]
    D --> E["sceCdMmode(2), sceFsReset"]
    E --> F["load sio2man ... sdrdrv"]
    F --> G["soundIopDriverStart,<br/>soundIopParam(1, 0x8000, 0)"]
    G --> H["load cri_adxi, sndfi, iopsub"]
    H --> I["xglCdInitial ... xglMcInitial"]
    I --> J["xglDmaInitial, xglIntrInit,<br/>iopSubBindRpcServer"]
    J --> K["xglGeometryInit,<br/>xglPacketInitDoubleBuffer"]
    K --> L["xglRenderInit, xglFontInitial,<br/>moviePlayerSetSize,<br/>systemStateInit"]
```

## 2. The overlays and the title loop

The program has three overlay files on the disc, `OV01.OVL`, `OV02.OVL` and `OV04.OVL` (there is no overlay 3). All three are linked for the same address, `0x00A80000`, so only one of them can be in memory at a time.

| Overlay | Number | Section size | Contents |
| --- | --- | --- | --- |
| OV01 | 1 | `0x5570` bytes | Device check, credit pictures and title screen (the five files of this page). 21 functions in `0x00A80000-0x00A820D8` |
| OV02 | 2 | `0x490D4` bytes | The battle engine ([battle-engine.md](battle-engine.md)) |
| OV04 | 4 | `0x3F6A4` bytes | The minigame ([minigames/hakox.md](minigames/hakox.md)) |

OV01 is special because the main executable `SLUS_213.89` carries a copy of it. The executable has a loadable section at `0x00A80000` whose bytes are identical to the `ov01` section of `OV01.OVL`. The console's loader therefore places OV01 in the overlay slot together with the main program, and `xglCdInitial()` records this by setting `xglCdLoadedOverlay` to 1. The requests for overlay 1 in `gameBootAndScreenLoop()` before the first title screen are skipped, and the device check, the credit pictures and the first title screen appear without an overlay read. The copy on the disc is needed later, when a play session has replaced OV01 in the slot with OV02.

`xglCdLoadOverlay(n)` in `src/main/xgl_cd.c` loads an overlay. It does nothing when `n` equals `xglCdLoadedOverlay`. Otherwise it stores the new number, builds the name `cdrom0:\OVnn.OVL;1` with two decimal digits, clears `0x80000` bytes at `0x00A80000` (up to `0x00B00000`, where the packet buffers start), flushes the caches, loads the file with `xglCdSifLoadOverlayElf()` until it succeeds and flushes the caches again.

```
0x00A80000 +--------------------------------------+  overlay slot (0x80000 bytes)
           | OV01 (0x5570), resident at boot      |
           |  or OV02 (0x490D4)                   |
           |  or OV04 (0x3F6A4)                   |
0x00B00000 +--------------------------------------+  packet buffers start (2 x 0x180000)
           | packet halves                        |
0x00E00000 +--------------------------------------+  title assets, session pool start
           | ...                                  |
0x01400000 +--------------------------------------+  movie work area of the title screen
           | ...                                  |
0x01F00000 +--------------------------------------+  master sound bank at boot,
           |                                      |  synopsis table during a session start
0x02000000 +--------------------------------------+
```

### The game ships on two discs

Disc 1 boots `SLUS_213.89` and disc 2 boots `SLUS_214.17`. The two executables are byte for byte the same file, and `OV01.OVL`, `OV02.OVL`, `OV04.OVL`, the archive `X3.00` and every file of the `IOP` directory are identical on both discs. The program cannot tell the disc from its own code and asks the drive instead.

`xglCdDiskCheck()` in `src/main/xgl_cd.c` identifies the disc. It requires a PlayStation 2 DVD. It looks up the files `x3.10` and `x3.20`, which are the headers of the archive sets of the two discs. A file of 1 to `0x10000` bytes sets a flag: `x3.10` sets `CD_DISC_FLAG_ARC10` (1) and `x3.20` sets `CD_DISC_FLAG_ARC20` (2). A disc with neither file is refused. The function also reads `system.cnf` and checks that the third character after the backslash of the executable name is `U`, the mark of the North American release. The result is the flag word, so 1 means disc 1 and 2 means disc 2. A return of 0 means no disc, and the negative values mean an unsupported disc (-1), an open tray (-2) and a drive that is not ready (-3). Once a disc is identified, later calls only check the tray. The archives are described in [files-and-resources.md](../architecture/files-and-resources.md).

The disc number is used in three places on this page. The title screen shows it as a picture. `synopsisShow()` asks for the disc that fits the story progress when a session starts. The intermission asks for disc 2 when the story reaches the end of disc 1 ([section 9](#9-the-intermission)).

### The title loop and the selection word

After `LogoFirst()` the main function repeats the same few steps for ever:

1. `xglCdLoadOverlay(1)` reads `OV01.OVL` only when another overlay is in the slot.
2. `Title()` returns an unsigned 32-bit selection.
3. A selection of 0 starts again at step 1. The title screen returns 0 when the chosen action ends on the title screen, for example a cancelled load.
4. The low 24 bits (`selection & 0xFFFFFF`) are taken as a function address. If that address is `Title` itself, the loop starts again.
5. If the top byte is 1 the loop starts again. An entry of overlay 1 would be a function of the overlay that is already in memory, and the loop does not call it.
6. Otherwise the overlay of the top byte is loaded with `xglCdLoadOverlay(selection >> 24)` and the function is called. When it returns, the loop starts again.

`Title()` builds its result with the macro `TITLE_ENTRY(overlay, entry)`, which is `(unsigned int) entry + (overlay << 24)`. The function address fits in 24 bits because all code lies below `0x01000000`.

```mermaid
flowchart LR
    subgraph word["32-bit selection returned by Title()"]
        direction LR
        H["bits 31..24<br/>overlay number<br/>(passed to xglCdLoadOverlay)"]
        L["bits 23..0<br/>entry address<br/>(called by the loop)"]
    end
    H --- L
```

The table lists every value that `Title()` can produce.

| Value | Overlay | Entry | Meaning | Reachable from the menu |
| --- | --- | --- | --- | --- |
| `TITLE_ENTRY(2, Game)` | 2 (OV02) | `Game` in `src/main/gameLoop.c` | Start a session (New Game, Load Game) | yes |
| `TITLE_ENTRY(2, dataModeRun)` | 2 (OV02) | `dataModeRun` in `src/main/dataMode.c` | The third menu entry ([section 6](#the-third-entry)) | yes |
| `0` | none | none | Stay on the title screen | yes |
| `TITLE_ENTRY(2, Game)` from cursor position 4 | 2 (OV02) | `Game` | Starts `Game()` in boot mode -1, which opens the debug stage menu | no |
| `TITLE_ENTRY(1, logoShowSlides)` | 1 (OV01) | `logoShowSlides` | Show the credit pictures again. The loop skips it because the overlay is 1 | no |
| `-1` after the slow fade | none | none | Written as an end of the unused slot 4 arm | no |

`Game()` is in the main executable. It is called after overlay 2 is loaded because a session needs the battle code and the script natives of OV02 resident ([field.md](field.md), [battle-engine.md](battle-engine.md)). The minigame is started by the script native `minigame` (`vmMinigame()` in `src/main/sbRuntimeNatives.c`), which calls `minigameRun()` in `src/main/gameLoop.c`. That function loads OV04, calls the OV04 function at `0x00AA0C30` (the minigame, see [minigames/hakox.md](minigames/hakox.md)) and then loads OV02 again. After `Game()` returns, the loop requests overlay 1 again and OV01 is read from the disc.

```mermaid
flowchart TD
    A["start-up"] --> C["LogoFirst()<br/>device check and credit pictures"]
    C --> D["xglCdLoadOverlay(1)"]
    D --> E["selection = Title()"]
    E --> F{selection == 0?}
    F -->|yes| D
    F -->|no| G["entry = selection & 0xFFFFFF"]
    G --> H{entry == Title?}
    H -->|yes| D
    H -->|no| I{"selection >> 24 == 1?"}
    I -->|yes| D
    I -->|no| J["xglCdLoadOverlay(selection >> 24)"]
    J --> K["entry()<br/>Game() or dataModeRun()"]
    K --> D
```

## 3. The device check and the memory card check

`LogoFirst()` in `src/ov01/logo.c` runs once per boot. It first prepares the screen and loads the text of the device check:

1. It sets `gLogoShown` to 1, turns frame clearing on with `xglRenderClearFrame()`, sets the clear colour to `0x80000000` (black) and runs one frame. `xglRenderDispEnvFlagSet()` follows.
2. The path `mnu\xx\devchk.txd` gets the two-letter language code of the game in place of `xx`. `xglGetLanguageCode()` in `src/main/xglDebugFile.c` takes the language setting byte (0 selects entry 2) and returns an entry of a table of ten codes: `jp`, `jp`, `us`, `en`, `de`, `fr`, `it`, `es`, `zh` and `ko`. With the default setting the code is `us`, so the file is `mnu\us\devchk.txd`.
3. The file is read to `0xE00000` and its text table is prepared in place ([below](#the-text-table-of-the-device-check)).
4. `logoWaitPad()` waits until the pad layer is ready. It sets `gVsyncsPerFrame` to 2 and runs the device check frame while the setup state of pad 1 is neither 0 nor `0xFF`.
5. `hdd_check()` is called. In this release it returns 1 and nothing else, so the memory card check `mc_check()` always runs.
6. The one-byte font control string `gLogoFontModeText` (`0x19`) is printed and `logoShowSlides()` shows the credit pictures ([section 4](#4-the-credit-pictures)).

### The frame of the device check

`device_check_sync()` is the frame helper of the whole check. It calls `xglMcMain()`, which advances the memory card service and returns the state of both ports as one word, then `frameEndHook()` (empty), then `xglSleep()`. After the frame it prints the font control string `gDeviceCheckText` (the bytes `0x19 0x01 0x0F` and the letter `D`, then a zero byte that ends the string). The effect of these codes is decided by the font module ([fonts-and-text.md](../libraries/fonts-and-text.md)). It returns the card state word.

`mc_check()` reads that word through the union `McSlotState` as two halfwords. `pair.slot0` is MEMORY CARD slot 1 and `pair.slot1` is MEMORY CARD slot 2.

| Halfword value | Name | Meaning |
| --- | --- | --- |
| 1 | `LOGO_MC_STATUS_READY` | A formatted card is present |
| 2 | `LOGO_MC_STATUS_UNFORMATTED` | A card is present but not formatted |
| `0x80` | `LOGO_MC_STATUS_ERROR` | The port reports an error while it settles |
| `0xFF` | `LOGO_MC_STATUS_BUSY` | A request is running |
| other | | No usable card |

### The text table of the device check

The file `devchk.txd` holds the texts of the check. It starts with a table of 32-bit offsets. The code adds the load address to each word, and the first word (after the addition) is the end of the table, so the table has as many entries as it says. A second pass rewrites every string in place and expands escape sequences:

| Escape | Result |
| --- | --- |
| `\n` | A line feed |
| `\m` | The two characters `95`. This is the number of kilobytes of free space that the check requires ([below](#the-card-check)) |
| `\b` followed by six characters | A picture inside the text. The code writes the record `0x17`, the 24-bit address of `logoButtonIconDraw` and three zero bytes. The sixth character after `\b` is a digit and becomes the argument of the picture function (0 or 1) |
| `\` followed by octal digits | The character with that octal code. The loop adds 0x100 internally so that `\000` writes a zero byte without ending the string |
| A byte of 0x80 or more | Copied together with the next byte, as the first half of a two-byte character |
| anything else | Copied |

`logoButtonIconDraw()` is a font draw callback. When the font code reaches the record `0x17` it calls the function with the font cursor and the argument. The function closes any open direct packet, uploads one of two small textures (`gButtonIconTextureA` or `gButtonIconTextureB`, each `0x3C` quadwords, a 20 by 24 picture in 16-bit colour) and draws it as a textured sprite at the cursor with a modulation colour of `0x80`. The cursor then moves right by 20 pixels. The two pictures are the Circle and Cross button symbols that the prompt of the check needs. Decoded as 16-bit colour, texture A is a round button with a red ring and texture B a round button with a blue cross. The texts write them as `\button0` (argument 0, Circle) and `\button1` (argument 1, Cross), for example "\button0 button: Yes / \button1 button: No".

```mermaid
flowchart TD
    A["LogoFirst: read devchk.txd to 0xE00000"] --> B["pass 1: add the base to each table word,<br/>first word = end of table"]
    B --> C["pass 2: walk every string"]
    C --> D{"character"}
    D -->|"\\ + n, m, b, octal"| E["expand the escape in place"]
    D -->|"byte >= 0x80"| F["copy two bytes"]
    D -->|"other"| G["copy one byte"]
    E --> H{"end of string?"}
    F --> H
    G --> H
    H -->|no| C
    H -->|yes| I["next string, until the end of the table"]
```

### The card check

`mc_check()` turns the memory card state into one of seven texts, and the numbers of the table below index `gDeviceCheckTexts`, the relocated table of `devchk.txd`. The texts below are those of the US `devchk.txd`, with `\m` expanded and the line breaks left out.

| Index | Printed when | Text |
| --- | --- | --- |
| 0 | Printed together with every warning. The escape `\m` expands to 95, the number of kilobytes that the check compares against | "Xenosaga III requires 95KB of free space to save data." |
| 1 | Neither port has a ready or unformatted card | "No memory card (8MB) (for PlayStation®2) in MEMORY CARD slot 1 and MEMORY CARD slot 2." |
| 2 | The card in slot 1 is full and no other card can take the save | "Insufficient space on memory card (8MB) (for PlayStation®2) in MEMORY CARD slot 1." |
| 3 | The card in slot 2 is full and no other card can take the save | The same for MEMORY CARD slot 2 |
| 4 | Both cards are full | The same for MEMORY CARD slot 1 and MEMORY CARD slot 2 |
| 5 | The question that asks whether to start the game anyway. It is answered with Circle or Cross | "Start the game?" with "Circle button: Yes / Cross button: No" |
| 6 | The request to insert a card, shown after Cross | "Please insert a memory card (8MB) (for PlayStation®2) with 95KB of free space into MEMORY CARD slot 1 or MEMORY CARD slot 2." with "Cross button: Cancel" |

One pass of the check works as follows:

1. Eight frames pass through `device_check_sync()` so that the card state can settle.
2. Four requests are sent with `xglMcRequest()`, two per port. Request 1 (`LOGO_MC_REQUEST_FREE_SPACE`) returns the free space of the card in kilobytes into `free_kb`. Request 3 (`LOGO_MC_REQUEST_LIST`, the list request) with file number -1 counts the saves of the game on the card into `save_count`. Its status callback `logoMcStatusCheck()` resets the card layer for a non-negative status and always returns -1.
3. `device_check_sync()` is called until nine polls in a row show neither port busy. A busy port sets the counter back to zero. A port in the error state sets the flag `busy` and also restarts the count. When `busy` is set at the end, the pass is not evaluated.
4. If neither port holds a ready or an unformatted card, the warning is text 1.
5. If either card is unformatted, there is no warning. The save screen can format such a card: it reports "Memory card (8MB) (for PlayStation®2) in MEMORY CARD slot %d is unformatted." and asks "Format memory card (8MB) (for PlayStation®2)?" (messages 0x28E and 0x260 of `menutext.txd`).
6. Otherwise a ready card is full when it holds no save of the game (`save_count <= 0`) and has less than 95 KB free (`LOGO_MC_FREE_KB_WARNING`). A card that already holds a save is never full, because that save can be overwritten. There is no warning when the card in slot 1 or the card in slot 2 is ready and not full. The remaining cases select text 2, 3 or 4 by the bit mask of the full slots (`LOGO_WARNING_SLOT0` is 1 and `LOGO_WARNING_SLOT1` is 2).
7. With no warning the check ends.

A warning is printed every frame at (16, 64) with `xglFontPrint`, followed by text 0 and text 5 with `xglFontPrintDirect`. While the question is shown, the card state is read every frame. The player has three ways out:

- Circle plays voice 2 and ends the check. The game starts without a usable card.
- Cross plays voice 8 and shows text 6. The text stays until the card state changes or Cross is pressed again (voice 8 once more). Then the pass is repeated from step 2. The eight settling frames of step 1 run only once.
- Any change of the card state, for example a card being inserted, repeats the pass at once.

When the check ends, one more `device_check_sync()` runs.

```mermaid
flowchart TD
    A["mc_check()"] --> B["settle 8 frames"]
    B --> C["request free space and save count<br/>on both ports"]
    C --> D["poll until 9 calm polls in a row"]
    D --> E{card in any slot?}
    E -->|no| W1["warning: text 1, no memory card"]
    E -->|yes| F{any card unformatted?}
    F -->|yes| OK[no warning]
    F -->|no| G{"a ready card with a save<br/>or at least 95 KB free?"}
    G -->|yes| OK
    G -->|no| W2["warning: text 2, 3 or 4<br/>slot 1, slot 2 or both"]
    W1 --> Q["print warning, text 0 and the question (text 5)"]
    W2 --> Q
    Q -->|Circle| OK
    Q -->|Cross| I["text 6, insert a card,<br/>until Cross or a card change"]
    Q -->|card state changes| C
    I --> C
    OK --> R[return to LogoFirst]
```

## 4. The credit pictures

`logoShowSlides()` shows a sequence of full-screen pictures, each of which fades in, stays and fades out. The source calls them credit bands. The four pictures of `mnu\credit.bin` are, in order, the logo of Bandai Namco Games, the namco logo, the logo of Monolith Software and the logos of the CRI middleware Sofdec and ADX. While the pictures are on screen, the function also preloads seven resource buffers, so that the disc reads hide behind the pictures.

### The file

`mnu\credit.bin` is read with a blocking read to `0xE00000` (`XC_LOAD_BUFFER`, the address where the text of the device check was loaded and which it overwrites). It is a pack of JPEG pictures:

| Offset | Content |
| --- | --- |
| `0x00` | Size of the table in bytes. The number of pictures is this value divided by 4 |
| `0x04` and on | One 32-bit word per further picture: its offset from the start of the picture data, which is the end of the previous picture (in `mnu\credit.bin` the words 0x4F50, 0x9F2C and 0xD22E are each the offset just after the end marker of the picture before). Picture k starts at that value rounded up to 64 bytes |
| after the table | The JPEG pictures, each on a 64-byte boundary. The data starts at the table size plus 4, rounded up to 64 |

The first word doubles as the offset of the first picture, which is 0, so the function overwrites it with 0 after reading the size. It then decodes every picture with `xglJpegDecode()` (see [save-data.md](../architecture/save-data.md) for the JPEG decoder). Picture `n` is decoded to `0xF00000 + n * 0x100000` (`CREDIT_DECODE_BUFFER` and `CREDIT_DECODE_STRIDE`) and the table entry is replaced by that address. A decoded picture is 512 by 448 pixels with 4 bytes per pixel, which is `0xE0000` bytes, so each fits in its 1 MiB slot. The file on the disc holds four pictures, each a JPEG of 512 by 448 pixels (see [Movies, images and icons](../formats/movies-images-and-icons.md)).

### The preload

When `gLogoShown` is nonzero, which it always is after `LogoFirst()`, the function then clears the read queue (`xglCdReadQueueClear()`, `xcLoadTablesReset()`) and queues seven packed resource files on read channel 2 with `xcLoadFile()`. The reads are queued before the pictures start and the disc service is ticked by every `xglSleep()` while they play. At the end, `xglCdWaitQueueDrain(3, 1, 0)` waits for the queue to empty.

| Key | Destination | Size of the buffer |
| --- | --- | --- |
| `0x03100001` | `gCharacterFaceTable` | `0x8000` bytes |
| `0x09000001` | `gMenuAtlasBuffer` | `0x41000` bytes |
| `0x04000002` | `gFieldEffectPackage` | `0x30000` bytes |
| `0x04000001` | `gSceneMode0File` | `0x30000` bytes |
| `0x09000004` | `gSystemMessageTable` | `0x4000` bytes |
| `0x09010004` | `gMenuBgFile` | `0xA000` bytes |
| `0x09010003` | `gSkillBgFile` | `0xB000` bytes |

The keys name the files in the packed archives ([files-and-resources.md](../architecture/files-and-resources.md)). The destinations are static buffers of the main executable. The font and the two scene mode files are the same three buffers that `xglMcLanguageCycle()` in `src/main/optionsSceneReturn.c` reloads when an option changes, together with the buffer arena.

### The drawing

`logoDrawCreditBand(band, level)` draws one picture with a fade. The picture is sent to the frame buffer in two halves of `0x7000` quadwords (`CREDIT_HALF_QWC`, `0x70000` bytes each) between a header packet, two spacer packets and a footer packet. The header sets the destination buffer of the transfer to the current display buffer and its width to 512. When `level` is below 128, a sprite that covers the screen is drawn over the picture with the three colour words set to `gCreditFadeColor` and the alpha word set to 128 minus `level`. The packet is a full-screen alpha blend and the words behave as a brightness. A call with no picture draws only the sprite.

The state machine in `logoShowSlides()` runs once per picture:

| State | What happens each frame |
| --- | --- |
| `CREDIT_STATE_FADE_IN` | The level goes 0, 4, 8 and so on (`CREDIT_FADE_STEP` is 4) until it reaches 128. That is 32 frames |
| `CREDIT_STATE_HOLD` | The picture is drawn at level 128 for `CREDIT_HOLD_FRAMES` (`0x3C`, that is 60) frames |
| `CREDIT_STATE_FADE_OUT` | The level goes down from 128 in steps of 4. That is 32 frames |
| `CREDIT_STATE_DONE` | The picture ends and the next one starts |

START, Cross or Circle pressed during the hold ends the picture at once. The fade colour is the byte `gCreditFadeColor`. It starts as 0 (black), so the first picture fades in from black. During the hold of the first picture it is set to `0xFF` (white), so that picture fades out to white and the next picture fades in from white. From the hold of the next picture on it is 0 again. Since a frame lasts two vertical syncs here, the hold is about two seconds and each fade about one second.

After the first picture the index goes from 0 to 2, not to 1, because the loop adds 1 to a zero index before it increments. The second picture of the file is therefore never shown. After the last picture the function draws two frames with no picture and a fully opaque black sprite, so that both display buffers end black.

```mermaid
stateDiagram-v2
    [*] --> Decode: read credit.bin, decode all pictures
    Decode --> Preload: queue seven resource files
    Preload --> FadeIn: first picture
    FadeIn --> FadeIn: level += 4
    FadeIn --> Hold: level reaches 128
    Hold --> Hold: 60 frames
    Hold --> FadeOut: time is up
    Hold --> Next: START, Cross or Circle
    FadeOut --> FadeOut: level -= 4
    FadeOut --> Next: level reaches 0
    Next --> FadeIn: another picture
    Next --> Black: no picture left
    Black --> Drain: two black frames
    Drain --> [*]: xglCdWaitQueueDrain
```

## 5. The title screen

`Title()` in `src/ov01/title.c` combines four elements: a looping background movie, a real-time 3D object with a camera and lights, two full-screen pictures (the background `titlebg.png` and the language-specific title picture `title1.png`) and the menu. The order in which they cover each other is decided by the depth values of their packets, which the code sets but does not explain ([Drawing the menu](#drawing-the-menu)). The function loads its files on every call, runs a frame loop until the player accepts an entry, performs the action of the chosen entry and returns the selection word of [section 2](#2-the-overlays-and-the-title-loop).

### Loading

Before it loads anything, `Title()` clears the first `0x200` bytes of `gGameLoopRuntimeStorage` (the game loop block, which the next session starts from), sets the pad defaults, resets the global fade, releases the fixed slots, clears the depth buffer, sets the master volume to `0x3265` and prints the font tag string `$init;`. `titleSendFrameTags()` then copies the previous display page into the work buffer (see [section 11](#11-drawing-a-decoded-picture)).

Then it prepares the data of the screen:

1. It polls `xglMcMain()` until neither port is busy or in error. It queues request 2 (`MC_REQ_EXIST`) with file number -1 for each port. The result per port is stored in `save_found` and tells whether a save of the game exists on that card. A third entry is set to -1 and stays so. The answers arrive while the files below load, and the function waits for the card service to settle before it reads them.
2. `xglFontLoad(1, 0)` loads font 1.
3. It spins on `xglCdDiskCheck()` until the result is 1 or 2 and keeps that number in `gTitleState.disc`. The disc number is drawn as a picture on the menu. Then it waits until the disc service is idle.
4. The two paths with `xx` are completed with the language code (`mnu\us\title1.png` and `mnu\us\titleobj.xtx` for the North American release).
5. `titleobj.xtx` is read to `0xE00000`. It is a texture set that holds the menu pictures, the disc pictures and the bars of the menu. It is uploaded with `xglPacketTextureTrans()` every frame.
6. When `xglCdGetFileSize()` finds `title1.png`, the file is read and decoded into a raw 512 by 448 image with the PNG reader of the executable (`pngContextInit`, `pngContextReadInfo` and `pngContextReadImage`). `titlebg.png` follows in the same way. A missing file leaves its region as it was.
7. The model `mdl\obj\E3obj288.chr` and the motion `mnu\obj288.xap` are read, and `soundWorkSource(0, ..., 0x80000)` gives sound slot 0 a work buffer of `0x80000` bytes behind the motion.

Each decoded picture takes `0xE0000` bytes (`TITLE_IMAGE_REGION_SIZE`). The compressed file is read into the next region and the PNG work area goes `0x1E0000` bytes after the picture, so the later files overwrite the earlier work areas. The layout in memory is:

```
0x00E00000 +--------------------------------------+  gTitleState.textures
           | titleobj.xtx                         |
           +--------------------------------------+  titlePicture (rounded up to 64)
           | decoded title1.png        0xE0000    |
           +--------------------------------------+  backgroundPicture = titlePicture + 0xE0000
           | decoded titlebg.png       0xE0000    |
           +--------------------------------------+  model = backgroundPicture + 0xE0000
           | E3obj288.chr (rounded up to 64)      |
           +--------------------------------------+  motion
           | obj288.xap (rounded up to 64)        |
           +--------------------------------------+
           | sound slot 0 work buffer  0x80000    |
           +--------------------------------------+
0x01400000 | movie work area of the background movie
```

### The 3D object and the camera

The actor is the generic `XenoActor` ([actors.md](../libraries/actors.md)). `Title()` resets the actor pool with `XenoActorPoolInitDefault()`, allocates one actor, clears its position and rotation and gives it the resources of the model file. The file has a header of `0x40` bytes, and the words at offsets `0x00`, `0x08` and `0x10` after the header are three offsets that become `rsrc[0]`, `rsrc[1]` and `rsrc[2]` of the actor. The motion is `rsrc[4]`. `XenoActorRebuildBuffers()` and `XenoActorSetMode(actor, 0)` finish the set-up.

The camera is camera 0 of the studio. Its travel record is set to the position (-0.13, -1.3, 10.0), zero rotation, zero scale and a field of view of `0.69813174` radians, which is 40 degrees.

The lights are stored in the 24 rows of `gTitleState.lights`. The first seven rows are directions. Each is made by rotating the vector (0, 0, 1, 1) with the matrix stack, first about X by `gTitleLightAngles[i][0]` and then about Y by `gTitleLightAngles[i][1]`. The next eight rows (rows 7 to 14) hold the RGB triples of `gTitleLightColors`: (0.8, 0.8, 0.8), (0.5, 0.5, 0.5), (0.5, 0.5, 0.5), three black ones and two of (0.25, 0.25, 0.25). Each frame the table is passed to `pxyModelRenderStateLoadLight()` before the actor is drawn. See [pxy.md](../libraries/pxy.md) for how the model code uses them.

### The background movie

The movie is a Sofdec file. `gTitleMovieName` points to the name `titlebg1.sfd`, and `moviePlayerStartFile()` in `src/main/moviePlayer.c` puts the folder prefix `mov\` (`gMoviePathPrefixText` in `src/main/xgl_1.c`) in front of it, so the file is `mov\titlebg1.sfd`. The digit is the byte at offset 7 of the name, and `titleAdvanceMovie()` rewrites it. The movie player record is set up for 512 by 448 with a work area at `0x01400000`, a vertical origin of 20 and a volume of 0, so the movie has no sound. The three clips themselves are 512 by 320 pixels and 1,200 frames long, and each carries a sound track that the volume of 0 mutes. At the start the digit is set to `'1'` (`TITLE_MOVIE_RESTART_INDEX`, 0x31). Every time `moviePlayerUpdate()` reports that the movie ended, the next digit is read from `gMovieSuccessorTable` at index `digit * 2 + (xglSRand() & 1)`, where `digit` is the character code. So each clip has two possible successors and a random bit picks one.

`gMovieSuccessorTable` is a label at `0x00A83196` in the data of OV01, `0x62` bytes before the string `"231312"` that follows the name pointer in `gTitleMovieName` (at `0x00A831F8`). The character codes `'1'`, `'2'` and `'3'` (0x31 to 0x33) times 2 are `0x62`, `0x64` and `0x66`, so they index exactly that string. Clip 1 is followed by clip 2 or 3, clip 2 by clip 1 or 3, and clip 3 by clip 1 or 2. The title therefore rotates through `titlebg1.sfd`, `titlebg2.sfd` and `titlebg3.sfd` and never plays the same clip twice in a row.

### The music

The title music is the numbered stream `M78` on sound slot 0. The loop counts frames in `frames`. When the count passes 150 (`TITLE_SOUND_START_FRAMES`) it stops slot 0, starts `M78`, sets its volume to 0 and then to 96 with ramp step 1, which fades the music in. The count then jumps to `TITLE_FRAMES_DONE` (`0x1000`) so that this runs once. When an entry is accepted, `soundWorkSource(0, 0, 0)` takes the work buffer back.

### State

All the state of the screen is in the file-local block `gTitleState`.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| `0x00` | `s32` | `titlePicture` | Address of the decoded `title1.png` |
| `0x04` | `s32` | `backgroundPicture` | Address of the decoded `titlebg.png` |
| `0x08` | `void *` | `textures` | The texture set `titleobj.xtx` |
| `0x0C` | `XenoActor *` | `actor` | The 3D object |
| `0x10` | `u8 *` | `model` | Resource 0 of the actor |
| `0x14` | `u8 *` | `modelB` | Resource 1 |
| `0x18` | `u8 *` | `modelC` | Resource 2 |
| `0x1C` | `u8 *` | `motion` | The motion file |
| `0x20` | `s32` | `cursorRow` | Cursor position, 0 to 3 |
| `0x24` | `s32` | `unk_24` | Set to -1 and never read |
| `0x28` | `s16` | `fade_level` | Fade-in from the previous screen, 128 down to 0 |
| `0x2A` | `s16` | `unk_2A` | Set to 96 and never read |
| `0x2C` | `s16` | `menuAlpha` | Alpha of the menu and the pictures, 0 to 128 |
| `0x2E` | `u8` | `unk_2E` | Set to 0 and never read |
| `0x2F` | `u8` | `disc` | The disc in the drive, 1 or 2 |
| `0x38` | `s8[4]` | `groupSlot` | Entry shown at each cursor position, -1 for none |
| `0x40` | `float[24][4]` | `lights` | The light table |

The menu rows are described by the arrays `gTitleRowY` (the y positions 340, 357, 374 and 391, with a fifth entry of 391) and `groupSlot`. After loading, `groupSlot` is set to 0, 1, 2 and -1: the picture slots 0, 1 and 2 of `titleobj.xtx` are in rows 0 to 2 and row 3 is empty. The cursor starts at row 1 when a save was found on card 1 or card 2, and at row 0 otherwise. So the cursor rests on the second entry for a player who has a save.

### The frame loop

Each frame runs these steps:

1. The menu alpha moves by 16 per frame. While Square is held it falls to 0, otherwise it rises to 128 (`TITLE_ALPHA_MAX`). With Square held the menu, the title picture and the background fade away and the player sees the object and the movie alone.
2. The menu is active only when the alpha is 128. Then the input lock-out counter (`inputLockout`, 4 frames at the start, `TITLE_INPUT_LOCKOUT_FRAMES`) runs down. When it is 0, `fade_level` is 0 and START or Circle is pressed, while none of L1, R1 and Select is held (`PAD_SOFT_RESET_HELD`), the entry is accepted.
3. Up and Down (the repeat bits `directionRepeated` of pad 1) move the cursor to the next row whose `groupSlot` is not -1. A move plays sound 1 (`TITLE_SOUND_CURSOR_MOVE`) and sets the lock-out counter back to 4, so an entry cannot be accepted within four frames of a cursor move.
4. `fade_level` falls by 4 per frame to 0. It starts at 128, so the screen fades in over 32 frames.
5. The music counter and the movie are advanced.
6. The model light table is loaded and the render flags for the actor are set (`pxyEnableFlag800000()`, `nmlModelSetFlagBit80000()` and `pxyEnableFlag8()`). `XenoActorDoit()` and `XenoActorDisp()` update and draw the actor.
7. `titleDrawMenu()` draws the menu and the pictures, `frameEndHook()` (empty) runs and `xglSleep()` ends the frame.

```mermaid
flowchart TD
    A["Title(): load files, start movie"] --> B["menuAlpha: Square held = -16, else +16"]
    B --> C{"menuAlpha == 128?"}
    C -->|no| H["fade_level -= 4"]
    C -->|yes| D{"lock-out > 0?"}
    D -->|yes| E["lock-out -= 1"]
    D -->|no| F{"fade_level == 0 and<br/>START or Circle pressed<br/>and no soft reset keys?"}
    F -->|yes| X["accepted"]
    F -->|no| G
    E --> G["Up or Down: move the cursor,<br/>voice 1, lock-out = 4"]
    G --> H
    H --> I["music timer, movie update"]
    I --> J["lights, XenoActorDoit, XenoActorDisp"]
    J --> K["titleDrawMenu"]
    K --> L["frameEndHook, xglSleep"]
    L --> B
```

### Drawing the menu

`titleDrawMenu()` builds the packets of one frame:

1. It adds the fixed menu packet `gTitleMenuPacket` (`0xB4` words) and uploads the textures of `titleobj.xtx`.
2. For each of the four rows with a slot it draws a bar sprite. The selected row uses a wide bar (141 by 17 pixels at x=183) and the other rows a narrower one (93 by 11 pixels at x=207). The alpha of the sprites is `menuAlpha`.
3. For each of the same rows it draws the label sprite taken from `titleobj.xtx` at the vertical position `slot * 0x120` of the texture. The selected label is 120 by 18 pixels at x=195, the others 80 by 12 pixels at x=215. The row positions are 340, 357, 374 and 391.
4. The disc picture follows at (195, 312) with a size of 120 by 18 pixels. It is taken from the same texture at `disc * 0x120 + 0x360`.
5. `titleSendBackground()` sends `titlebg.png` as four horizontal strips of 112 rows (`0x3800` quadwords each, `0x38000` bytes apart). The first three strips use `menuAlpha` and the last one always uses 128.
6. `xglFontPrintExtFunc(0, titleVifPacketReopen, 0)` schedules a callback in the font queue. When the font code runs it, `titleVifPacketReopen()` closes the open direct packet, sends `title1.png` the same way (with a depth word of -1) and reopens the packet.
7. The actor gets its alpha: when `menuAlpha` is below 128 the actor is marked as fading (`ACTOR_STATE_FADING`) with an alpha of `menuAlpha / 128`, otherwise it is opaque.
8. While `fade_level` is above 0, a fade packet is added whose alpha is `fade_level`.

`titleSendBackground()` takes a third argument that it writes into the depth words of both corners of the sprite. `titleDrawMenu()` passes 0 and `titleVifPacketReopen()` passes -1.

Coordinates in the packets are GS fixed-point values: x and y are multiplied by 16 and the origin of the screen is at `0x6FF8` and `0x71F7` (1791.5 and 1823.4375 in pixels).

### The fade out

`titleFadeTransition(mode)` fades the picture out when an entry has been accepted. `titleSendFrameTags()` has copied the last frame into the work buffer. The function then draws that copy multiplied by a colour that falls to 0. For mode 0, the only mode reachable from the menu, the colour is the same for red, green and blue and falls by 16 per frame from 128, so the fade lasts 8 frames. When the level reaches 0 the packet is sent twice so that both display buffers are black. Mode 1 (4 per frame) lowers the three channels at different rates, red first, green next and blue last, and is used only by the unreachable slot 4. A negative mode starts the level at 1. After the loop, `titleSendFrameTags()` and one more frame follow.

## 6. New Game, Load Game and the third entry

When an entry is accepted, the code first plays sound 2 (`TITLE_SOUND_ACCEPT`), releases the movie handle and the sound work buffer, resets the actor pool and sends the frame tags for one frame. The accepted row is `gTitleState.cursorRow` and the entry is `groupSlot[cursorRow]`. The entry decides what happens.

| Entry | Menu entry | `gGameBootMode` | Actions | Result |
| --- | --- | --- | --- | --- |
| 0 | New Game | 0 | `titleFadeTransition(0)`, then `saveScreenRun(2)`. If that returns 0, the title returns 0. Otherwise it sends the frame tags and fades out again | `TITLE_ENTRY(2, Game)` |
| 1 | Load Game | 1 | `titleFadeTransition(0)`, then `saveScreenRun(1)`. If that returns 0, the title returns 0 | `TITLE_ENTRY(2, Game)` |
| 2 | Third entry | 2 | `titleFadeTransition(0)` | `TITLE_ENTRY(2, dataModeRun)` |
| 4 | not shown | | `titleFadeTransition(1)` | `-1` |

The names New Game and Load Game follow from what each entry does: entry 0 runs the save screen in mode 2 and the default map, entry 1 runs the save screen in mode 1 and starts from the saved placement ([section 7](#7-starting-a-session)). The pictures of the entries are in `mnu\us\titleobj.xtx`, a texture of 72 by 128 texels with five lines of lettering. Its texels are not stored in plain row order, and the words of the five lines are not decoded.

`gGameBootMode` (a 16-bit variable defined in `src/main/messageRuntime.c`) is the way the title tells the session what to do. It is read by `synopsisShow()`, by `intermissionScreenRun()` (which does nothing in mode 2), by `gameRuntimeFullReset()`, by `placeChangeRequest()` in `src/main/gameLoop.c`, by a script native of `src/main/scriptCommandNatives.c` that reports whether the mode is 2 and by the save screen, which uses other message texts when the mode is 2. Besides the title, only the Data mode of `src/main/dataMode.c` writes it: it sets the mode to 2 again before it starts a replay.

### New Game

New Game calls `saveScreenRun(2)` in `src/main/saveScreen.c`, the new game configuration of the save screen ([save-data.md](../architecture/save-data.md)). The save screen runs with its own memory pool at `0x980000` and one frame per sync. In mode 2 it builds a paged table of four entries (the values 0, 1, 2 and 4) and starts with a confirmation box, drawn by `saveChoiceBoxDraw()` from up to four lines of message text starting at message 820, unless the abort flag of the save screen is set, in which case it goes straight to the file menu. The key guide of the confirmation shows message 158 on the Cross button and message 30 on Circle. The screen returns a nonzero value when the player has chosen how to continue, and 0 when the player backs out. Backing out returns 0 from `Title()`, so the title screen restarts.

### Load Game

Load Game calls `saveScreenRun(1)`, the load screen. Every save screen mode except mode 2 plays voice 11 first, and the load screen lets the player choose a save file on a card. A nonzero result means that a save was loaded into the saved state block (`gSaveImage.savedState`) and the session can start. Backing out returns 0 and the title screen restarts.

### The third entry

The third entry sets the boot mode to 2 and returns `dataModeRun`, which is defined in `src/main/dataMode.c`. The function sets `gVsyncsPerFrame` to 1, calls `dataModeEnter()`, `dataModeStateMachine()` and `dataModeLeave()` and restores the byte. `dataModeStateMachine()` is a state machine with its own screens. Its first state clears the save tables and runs the load screen (`saveScreenRun(1)`). Other states play the narrated picture events with `narrEvPlayEpisode()` for episodes 0, 1 and 3, and one state calls `Game()`. The screens of this machine are described in [database-and-segment-file.md](database-and-segment-file.md) and [database-viewer.md](database-viewer.md). When `Game()` runs from there, the boot mode is still 2, so `gameRuntimeFullReset()` starts the map that was requested through `gReplayRequest` and `synopsisShow()` shows nothing. The [Database viewer page](database-viewer.md) identifies this mode as the **Data** option of the title menu, from its text file `njDataText.bin`: a viewer that loads a save and replays the parts of the story that the save has reached, including the narrated episodes. The label of the entry on the title screen is a picture in the title texture.

### The unreachable arms

The switch in `Title()` has more arms than the menu can produce. They are kept in the shipped code and are listed here because they show what the title screen once offered.

- A cursor position of -2 sets the boot mode to -2 and returns 0 (`titleZeroResult()`).
- A cursor position of -1 returns `TITLE_ENTRY(1, logoShowSlides)`. The dispatcher skips it, as overlay 1 is already loaded.
- A cursor position of 4 fades out with `titleFadeTransition(-1)` (one pass), sets the boot mode to -1 and returns `TITLE_ENTRY(2, Game)`. A session in boot mode -1 skips the synopsis and starts the debug stage menu (`gameEnterPadRepeatState()` then `debugStageMenuStep()` in `src/main/gameScene.c`). See [debug-tools.md](debug-tools.md).
- An entry value of 4 at a valid cursor position fades out with mode 1 and returns -1.

Nothing in the cursor logic can produce these values: `groupSlot` has only the values 0, 1, 2 and -1, the cursor never leaves rows 0 to 3, and because row 3 holds -1 it stops at row 2. `titleDrawMenu()` also loops over a fifth row and breaks before drawing it. The function `titleSendDirectBlock()` (a 0x20-word packet send) is never called.

## 7. Starting a session

After the title returns `TITLE_ENTRY(2, Game)`, the dispatcher loads OV02 and calls `Game()` in `src/main/gameLoop.c` ([field.md](field.md)). The first things that `Game()` does belong to this page:

1. `xglSleep()`, then the loop flags are cleared and `gVsyncsPerFrame` is set to 2.
2. `synopsisShow()` runs. It asks for the right disc and shows the synopsis picture ([below](#the-synopsis)).
3. If the loop flag `LOOP_FLAG_ABORT` is set, `Game()` returns at once. The flag is set by the soft reset keys during the screens of this page ([section 12](#12-the-soft-reset)).
4. Otherwise the value slot machine is reset and the first step is `gameRuntimeFullReset()`.

`gameRuntimeFullReset()` initialises the pool with `poolInit(0xE00000, 0x1200000)`, clears the read queue and the load tables, clears the first `0x200` bytes of the game loop block, resets the save tables, the script owner tables, the sound state, the pads, the effect system and the font command queue, and then picks the next step from `gGameBootMode`:

| Boot mode | Set by | Next step | What it does |
| --- | --- | --- | --- |
| 0 | New Game | `gameStartDefaultMap()` | Starts map 7000 (the placement fields are filled with 7000 and -1), resets the party roster and adds the roster entries 1, 8 and 7, clears the script tables and continues in `gameLoadMapStep()` |
| 1 | Load Game | `gameStartSavedPlacement()` | Takes the map id from the low half of the saved state's tag and the position from the saved state, restores the state with `stateRestore()` and `xglMcImageUnpack()` and continues in `gameLoadMapStep()`. A saved map id of `0x1DB0` is moved to map `0x5A0` at (8.2, 1.2, 4.31) and the story progress is set to `0x16E` |
| 2 | Third entry | `gameStartRequestedMap()` | Starts the map named in `gReplayRequest` (word 1) with two flag bits from word 0, restores the saved state and continues in `gameLoadMapStep()` |
| -1 and -2 | Unreachable title arms | `gameEnterPadRepeatState()` | Clears the frame and opens the debug stage menu |

`gameLoadMapStep()` in `src/main/gameScene.c` is where the intermission can appear ([section 9](#9-the-intermission)): it calls `intermissionScreenRun()` before it loads the map file with `gameIdFileLoad()`. The map and the scene load belong to [maps-and-collision.md](maps-and-collision.md) and [events.md](../scripting/events.md).

### The synopsis

`synopsisShow()` runs before the pool exists, so it uses fixed buffers (`0x01F00000` for the synopsis table and `0xE00000` for the disc change screen). Its steps are:

1. It clears `imageAddress` of the file-local block `synopsisCrossfadeState`.
2. It returns at once for a boot mode of 2 or more or below 0.
3. When the saved story progress (`gSaveImage.savedState.storyProgress`) is not negative, it calls `discChangeScreenRun()` with `0x11` when the progress is below `0xF0` (240) and with `0x12` otherwise. The two values ask for disc 1 and disc 2 ([section 8](#8-the-disc-change-screen)). A New Game starts at the beginning of the story, so its progress is expected to be below 240 and it asks for disc 1. A saved game from the second disc asks for disc 2. If the player quits the screen with the soft reset keys, the function returns.
4. For New Game (mode 0) the function returns here. The synopsis picture appears only for Load Game.
5. `synopsisLoad()` loads the picture and the text for the story progress and returns the row of the step table.
6. After one frame, the function draws the picture and the texts of the row on two consecutive frames (one per display buffer).

`synopsisLoad(address)` prepares the screen at `address`:

1. The story progress selects a row of `gSynopsisStepTable`. The table has 79 rows of a threshold and a picture number. The row is the first one whose threshold is above the progress. For example the progress 0 selects the first row (picture 5, a file that is not on the discs, so the earliest part of the story shows no synopsis) and the progress 240 selects the row after the entry `{ 240, 540 }`. A negative progress selects a row directly: a progress of `-n` uses entry `n - 1` of the table, which is row `n` when the rows are counted from 1 as the text table counts them. When the progress is `0x186` (390) or more and the save holds a nonzero count of inventory category 8, item `0x31`, the progress is replaced by `0x16E` (366). The picture numbers run from 5 to 670, and the largest threshold is 393.
2. The picture is the JPEG `mnu\syno\NNN.jpg` with the picture number in three digits. If the file is missing the function returns -1 and the synopsis is skipped. The picture is decoded to `address + 0x1FE00`.
3. `mnu\us\syno.png` (the language code replaces `xx`) is read and decoded to `0xA40000`. It is a picture of 512 by 128 pixels with an alpha channel. `synopsisLoad` sets the pixel buffer of the PNG context to `0xA40000` and calls `pngContextInit` and `pngContextReadInfo`, which inflates the image data and writes every unfiltered row into that buffer. `pngContextReadImage` is not called, so the pixels stay in the byte order of the file, red, green, blue and alpha, with the alpha from 0 to 255 (see [Runtime libraries](../architecture/runtime-libraries.md)). Its first `0x10000` pixels (128 rows of 512 pixels) are blended over the bottom 128 rows of the decoded picture, starting at `+0xA0000` bytes. The weight of each pixel is its alpha halved (out of 128) and the three colour channels are mixed as (destination * (128 - weight) + source * weight) / 128.
4. A panel of 512 by 64 pixels is taken from the bottom of the blended picture (`+0xC0000` bytes, `SYNOPSIS_PANEL_WIDTH` and `SYNOPSIS_PANEL_HEIGHT`), and the alpha byte of each pixel is set to `0x80`. `GameSynopsisDrawPanel()` can draw it again later at (0, 384).
5. `mnu\us\synopsis.txd` is read to `address` and relocated with `captionTableRelocate()` (the same routine that prepares the text of the disc change screen, see [section 8](#8-the-disc-change-screen)). The first two strings are copied into two blocks of 0x100 bytes at `address + 0xFFF00` (the out text) and `address + 0xFFE00` (the in text).

The text table is an array of string pointers. The strings are used as follows:

| Index | Name in the source | Use |
| --- | --- | --- |
| 0 | out text | Printed first. The crossfade fades it out |
| 1 | in text | The crossfade fades it in |
| 2 | `SYNOPSIS_STRING_TITLE` | Title line of the synopsis viewer |
| 3 | `SYNOPSIS_STRING_TEXT_PREFIX` | Font tags that place the text heading |
| 4 | `SYNOPSIS_STRING_LABEL_PREFIX` | Font tags that place the label heading |
| 5 | `SYNOPSIS_STRING_TEXT_HEADING` | The heading of the text line |
| 6 | `SYNOPSIS_STRING_LABEL_HEADING` | The heading of the label line |
| 7 | `SYNOPSIS_STRING_LINE_PREFIX` | Font tags that place the body line |
| 8 and on | pairs | One text and one label per row of the step table. Row numbers start at 1 |

When the text of a row begins with `-`, the label is printed with the outline in place of the text heading, the rest of the text (after the `-`) becomes the body line and no label line follows. When only the label begins with `-`, the label heading and the label line are left out. The headings are drawn five times with offsets of one pixel in the four directions and a grey copy on top, which produces an outline (`fontPrintOutlined()`). The source calls the two lines text and label. In the US `mnu\us\synopsis.txd` the text is a summary of the story so far, under the heading "The story so far..." (string 5), and the label is the next goal, under the heading "Current objective:" (string 6), for example "Obtain the top secret data hidden at the core of Vector's S-Line Division." for row 2. The out text (string 0) is "Loading..." and the in text (string 1) is the Start line with the two button pictures.

After `Game()` has started the session, the scene loads in the background. When the streams of the first scene are loaded, `sceneRecordUpdate()` in `src/main/gameScene.c` calls `GameSynopsisCrossfadeWait()`. The function returns at once when no synopsis picture was loaded (`imageAddress` is 0). Otherwise it clears `imageAddress`, plays voice 4 and loops every frame:

1. It draws the panel at (0, 384) with alpha 128.
2. The counter `alpha` rises by 4 per frame up to 128.
3. It prints the out text with the alpha tag `128 - alpha` and the in text with the alpha tag `alpha`, which crossfades them.
4. Circle or Cross ends the wait. The soft reset keys set `LOOP_FLAG_ABORT` and return 1.

After the wait, voice 2 plays, the panel is drawn on two more frames, and the loading continues. The picture on the screen is the one sent by `synopsisShow()`. `synopsisShow()` draws it on two frames in a row, so both display buffers hold it, and the wait draws only the panel and the two texts over it. It therefore stays on screen as long as nothing that runs between the two calls draws into the display buffers. In a session of Load Game this means that the player sees the story so far while the scene loads and then presses a button to go on.

The same screen is available from the main menu: when the pool has room (`MAIN_MENU_CONTROL_SYNOPSIS`), pressing L2 or R2 in the menu of `src/main/mainMenu.c` calls `synopsisViewer(0)` ([main-menu.md](main-menu.md)). The viewer allocates a table of `0x100000` bytes from the pool, plays voice 4, loads the picture for the current story progress with `synopsisLoad()` and draws the picture and the text of the row until Circle or Cross is pressed (voice 2). It prints the title string (index 2) as the header. With a table supplied by the caller it uses string 1 instead, and the pool is not touched.

```mermaid
sequenceDiagram
    participant T as Title()
    participant M as dispatcher
    participant G as Game()
    participant S as synopsisShow()
    participant D as discChangeScreenRun
    participant R as gameRuntimeFullReset
    participant C as sceneRecordUpdate
    T-->>M: TITLE_ENTRY(2, Game)
    M->>M: xglCdLoadOverlay(2)
    M->>G: call
    G->>S: synopsisShow()
    S->>D: disc 1 or 2 by story progress
    D-->>S: 0 (disc ready) or 1 (soft reset)
    S->>S: Load Game only: picture and texts, two frames
    S-->>G: return
    G->>R: first value slot step
    R->>R: pool, tables, sound, pads, effects
    R->>R: start step by gGameBootMode
    R->>C: scene loads over many frames
    C->>C: GameSynopsisCrossfadeWait: Circle or Cross
    C->>C: the scene starts
```

## 8. The disc change screen

`discChangeScreenRun(discMode)` makes sure that the disc the story needs is in the drive. The low four bits of `discMode` are the wanted disc (1 or 2, anything else returns -1). Modes above `0x10` (the `0x11` and `0x12` of `synopsisShow()`) use the fixed work area at `0xE00000` because the pool does not exist yet. Mode 2 (the intermission) allocates `0x140000` bytes from the pool, plus `0x40000` when sound slot 1 needs a work buffer (step 1 below), and frees the block at the end. The function returns 1 when the player left with the soft reset keys and 0 otherwise.

1. It saves the global fade value and sets it to 0. When sound slot 1 has no work buffer, it hands the slot the first `0x40000` bytes of the work area and takes them back at the end.
2. It calls `xglCdDiskCheck()`. A result of -2 (tray open) sets a pending flag and the check is repeated. When the result is a flag word that contains the wanted disc, the screen is skipped. If the pending flag was set the archive tables are reset first with `xglCdArcReset()` because the player may have swapped discs.
3. Otherwise it loads the texts with `screenTextTableLoad()`: the file `mnu\us\discchg.txd` goes to the start of the work area. The relocation replaces every digit character from 0 to 7 in the strings with the wanted disc number (the `tag` argument of `captionTableRelocate()`), so one text serves both discs.
4. `mnu\diskchg.bin` is read behind the texts. It is a table of offsets that the code turns into addresses. Entry 0 is a JPEG that becomes the background and is decoded behind the table. The other entries are sound blocks that are started on sound slot 1.
5. Each frame, the function draws the picture, polls the disc and picks the text. It prints text 0 (a header) and then the chosen text with the alpha tag `$alpha0,1,0,1,0,0x80;`.
6. A disc with the right flag must be seen twice in a row. The first sighting calls `xglCdArcReset()` and sets the pending flag. The screen ends on the next frame in which the flag is still seen. If the disc disappears in between, the status counts as -3.

The text is chosen as follows. Until the tray has been opened once (the check returned -2), text 1 is shown. After that the text depends on the last result:

| Result | Text index |
| --- | --- |
| -2, tray open | 1 |
| -1, unsupported disc | 2 |
| 0, no disc | 3 |
| -3, drive not ready or the disc was removed | 4 |
| a disc that is not the wanted one | 2 |
| the wanted disc | 4 |

The screen plays a voice for each text. `gDiscChangeSoundIndexTable` has one byte per text and disc: `0x01` and `0x02` for text 1, `0x43` and `0x53` for text 2, `0x46` and `0x56` for text 3 and `0x07` for text 4 on both discs. The low nibble is the number of the sound block that starts when the byte changes. The high nibble is a second block that starts when the first one ends (sound slot status 5). The sound blocks are inside `diskchg.bin`: seven short ADX clips, one channel at 24,000 Hz, between 1.0 and 1.7 seconds long.

The soft reset keys end the screen with the result 1, except while text 4 is shown.

```mermaid
flowchart TD
    A["discChangeScreenRun(mode)"] --> B{"disc = mode & 15<br/>is 1 or 2?"}
    B -->|no| Z["return -1"]
    B -->|yes| C["fade value = 0, work area"]
    C --> D["xglCdDiskCheck (twice after -2)"]
    D --> E{"wanted disc in the drive?"}
    E -->|yes| Y["restore the fade, return 0"]
    E -->|no| F["load discchg.txd and diskchg.bin,<br/>decode the picture"]
    F --> G["draw the picture, poll the disc"]
    G --> H{"wanted disc seen twice?"}
    H -->|yes| Y
    H -->|no| I["choose text and voice<br/>from the status"]
    I --> J{"soft reset keys<br/>and text is not 4?"}
    J -->|yes| K["set LOOP_FLAG_ABORT, return 1"]
    J -->|no| G
```

## 9. The intermission

`intermissionScreenRun()` shows a full-screen picture with two text lines between two chapters of the story. It offers the player a chance to save and, at the end of disc 1, asks for the second disc. The scene loader calls it at every map load (`gameLoadMapStep()`), and the script native `setIntermis` (`scriptIntermisSet()` in `src/main/sbRuntimeNatives.c`) calls it at once when its second argument is nonzero. The first argument of the native is stored in `gPendingIntermission`. The function reads the number of the picture from the halfword `pendingMovie` at offset `0x172` of the game loop block. The source declares the two as separate variables, but both are at `0x003E4822`: `gGameLoopRuntimeStorage` starts at `0x003E46B0`, and `0x003E46B0 + 0x172` is `0x003E4822`. The native therefore writes the picture number that the screen reads.

The function returns without doing anything when `LOOP_FLAG_ABORT` is set, when `pendingMovie` is 0 or when the boot mode is 2. Otherwise it:

1. Clears `pendingMovie`, resets the sound channels and ramps the volume of sound slots 0 and 1 to 0.
2. Waits until the disc service is idle and allocates a work block of `0x140000` bytes.
3. Builds the path `mnu\intm\NN.jpg` from the two decimal digits of the number, reads it to `+0x100000` in the block and decodes it to the start of the block. If the file cannot be read, the function returns.
4. Reads the texts with `screenTextTableLoad(..., 0)` over the JPEG, which is no longer needed. The texts come from the same file as the texts of the disc change screen (`discchg.txd`).
5. Copies the last frame into the work buffer and fades the picture in with `DrawBack()` over 64 frames, then holds it for 6 more frames.
6. Starts the sound `sys\system08` on sound slot 1.

Then the screen loops each frame. It draws the picture and prints text 10 (the font setup commands `$init;$ax32;$ay32;$az1;$bg3;$prop1;$han1;`) and text 11, "Save the game?" followed by a Yes line for the first button and a No line for the second:

- Circle plays voice 2, fades the sound out and opens the save screen with `saveScreenRun(4)`. Mode 4 is the save mode of the game loop with an extra flag set in the save screen. When the save screen returns a nonzero value, the intermission ends. Otherwise the sound restarts and the loop continues.
- Cross plays voice 8, starts the playlist `sys\system09` followed by `sys\system10` and shows text 12, "Proceeding without saving the game. Are you sure?" with Yes and No, until Circle or Cross is pressed. Circle plays voice 2, redraws the picture on two frames and leaves the screen. Cross plays voice 8 and returns to the first loop with the original sound.
- The soft reset keys set `LOOP_FLAG_ABORT` and leave.

After the loop the work block is freed. When the player did not quit and `storyProgressGet()` returns `0xF0` (240), the function calls `discChangeScreenRun(2)` and so asks for disc 2. The story progress 240 is the same boundary that `synopsisShow()` uses to ask for disc 2 when a saved game is loaded.

Text 11 is the offer to save (Circle) or to skip (Cross), and text 12 the confirmation of the skip. Both are in `discchg.txd`.

```mermaid
stateDiagram-v2
    [*] --> Check: intermissionScreenRun
    Check --> [*]: BIT26 set, no picture queued or boot mode 2
    Check --> Fade: load picture and texts
    Fade --> Offer: fade in 64 frames, hold 6, start system08
    Offer --> Save: Circle
    Save --> End: saveScreenRun(4) returns nonzero
    Save --> Offer: save screen cancelled
    Offer --> Confirm: Cross
    Confirm --> End: Circle
    Confirm --> Offer: Cross
    Offer --> Quit: soft reset keys
    End --> Disc2: progress is 0xF0 and no quit
    End --> [*]
    Disc2 --> [*]: discChangeScreenRun(2)
    Quit --> [*]
```

## 10. Game over

When a battle ends, `battleStepRelease()` in `src/ov02/scene_load.c` stores the advance status of the battle as the resume action of the script thread block. The status 2 is named `ADVANCE_STATUS_DEFEAT`, the defeat of side 0 of the battle. `gameApplyResumeAction()` in `src/main/gameScene.c` then handles the result. For the resume action 2, when the loop flag `0x80` is clear, it clears flag `0x100`, clears the frame, sets `gameStopTasks()` as the next step and pushes `gameResetRuntimeState()` on top of it ([battle.md](battle.md)).

`gameResetRuntimeState()` shuts the scene down: it releases the fixed slots, the movie, the sound state, the effect resources and the actor pool, stops the vibration and clears the frame, and then pops its own slot. `gameStopTasks()` pops two more value slots and calls `gameOverScreen()`. When that returns, the stack of value slots is empty, the loop of `Game()` has nothing to run and `Game()` returns to the dispatcher. The title screen follows.

`gameOverScreen()` in `src/main/game_movie.c` shows the game over picture:

1. It resets the sound channels and slots, copies the last frame to the work buffer (`movieCopyDisplayPage()`) and clears the depth buffer.
2. It allocates a block of `0x140000` bytes, builds the path `mnu\us\gameov1.jpg` with the language code, reads the file to `+0xE0000` and decodes it to the start of the block.
3. The picture fades in. A counter starts at 128 and falls by 2 per frame. Each frame the picture is drawn and `DrawBack()` blends the saved game frame over it with the counter as strength, so the game picture dissolves into the game over picture over 64 frames.
4. When the fade is done, an idle counter runs. START or Circle ends the screen once the counter has reached `0x79` (121). With two vertical syncs per frame the picture therefore stays for about six seconds at least, counting the 64 frames of the fade in.
5. The fade out uses the packet `gGameOverFadePacket`, whose ALPHA register value is `0x62`, so that the colour of the frame becomes the frame minus the fade colour times a factor that rises from 4 to `0xFF` in steps of 4 per frame. The picture goes dark over 64 frames.
6. The sound slots are reset again, two frames pass and the block is freed.

```mermaid
stateDiagram-v2
    [*] --> Prepare: battle ends with side 0 down
    Prepare --> Load: reset sound, copy last frame
    Load --> FadeIn: decode gameov1.jpg
    FadeIn --> FadeIn: counter -= 2, DrawBack
    FadeIn --> Hold: counter is 0
    Hold --> Hold: idle frames less than 121 or no button
    Hold --> FadeOut: START or Circle
    FadeOut --> FadeOut: factor += 4
    FadeOut --> Done: factor reaches 0xFF
    Done --> [*]: reset sound, free block, Game returns
```

## 11. Drawing a decoded picture

All the screens of this page send a raw picture to the GS in the same way, and each file has its own copy of the packet templates.

`DrawImage(framebuffer)` in `src/main/game_movie.c` draws a 512 by 448 picture at `framebuffer`. It writes the number of the current display buffer into the BITBLTBUF word of the template `movieImageBitbltPacket` (destination buffer width 8, which is 512 pixels). It then adds the packets to the current packet half in this order: the setup packet, a sync packet, the first half of the picture (`0x7000` quadwords, `0x70000` bytes) as a DIRECTHL transfer, the sync packet again, the second half and a flush packet. A null pointer draws nothing.

`movieCopyDisplayPage()` copies the page that was displayed last (`prev_dispfb_base`) into the work buffer (`work_buffer_base`) with a full-screen sprite and then restores the frame setup. `titleSendFrameTags()` in the title screen has the same shape. The saved page is then the source of the blend that `DrawBack(alpha)` draws: a full-screen textured sprite from the work buffer with the alpha register in the fixed mode (`0x64`) and the alpha word in the strength. `redraw_frame(framebuffer)` calls `xglSleep()`, `DrawImage()`, `xglSleep()`, `DrawImage()` and `xglSleep()`, so that both display buffers hold the picture.

`GameSynopsisDrawPanel(panel, x, y, alpha)` uploads the panel image as a DIRECTHL transfer and draws it as a sprite at (x, y) with the given alpha. The corners are converted to GS fixed point: `x * 16 + 0x6FF8` and `y * 16 + 0x71F7`. The drawing of the credit pictures (`logoDrawCreditBand()`) and of the title background (`titleSendBackground()`) differ only in the template that they use and in the split of the picture.

```mermaid
flowchart LR
    A["DrawImage(framebuffer)"] --> B["BITBLTBUF setup<br/>display buffer, width 512"]
    B --> C["sync packet"]
    C --> D["first half<br/>0x7000 qw, DIRECTHL"]
    D --> E["sync packet"]
    E --> F["second half<br/>0x7000 qw, DIRECTHL"]
    F --> G["flush packet"]
```

The rendering path of the packets is explained in [rendering.md](../architecture/rendering.md).

## 12. The soft reset

The soft reset is the combination of L1, R1 and Select held with START pressed (`PAD_SOFT_RESET`). It has these effects on this page:

- In the title screen, an entry cannot be accepted while any of the three keys is held.
- In the disc change screen (except at text 4), the intermission and the synopsis wait, the combination sets `LOOP_FLAG_ABORT` with `gameAbortRequest()` and leaves the screen. `synopsisViewer()` does the same.
- `Game()` checks the flag right after `synopsisShow()` and returns at once if it is set, so the title screen comes back.
- During the session, the pause menu of `gameLoopStartMenuUpdate()` sets the same flag when START is pressed with the combination held, and the scene loader leaves through `gameAbortSceneShutdown()` when it finds the flag set.
- The script native `abort` (`scriptAbort()` in `src/main/sbRuntimeNatives.c`) sets the flag too, and `intermissionScreenRun()` and the caption movie player return at once when it is set.

## Unused and empty code

- `BootDisplay()` and `frameEndHook()` have empty bodies. `titleFrameHookNoOp()` is empty as well.
- `hdd_check()` always returns 1.
- `titleSendDirectBlock()` is never called.
- `gLogoSpareWords` in `src/ov01/logo.c` is an unused pair of words between the code and the texture data.
- The argument of `logoMcStatusCheck()` only decides whether the card layer is reset. The function always returns -1.
- `discChangeScreenRun()` has a comment about a work area for a mode of `0x10` that is allocated and never freed. That mode cannot be requested, because disc 0 returns first.

## Data files

| File | Used by | Contents |
| --- | --- | --- |
| `cdrom0:\IOP\IOPRP300.IMG;1` | `InitializeSystem()` | The replacement IOP module image |
| `cdrom0:\IOP\NAME.IRX;1` | `InitializeSystem()` | The nine IOP modules of the table above |
| `snd\dat\Master.dap` | `seLoadMasterBank()` | The master sound bank, read to `0x01F00000` |
| `mnu\xx\devchk.txd` | `LogoFirst()` | The texts of the device check. The code uses entries 0 to 6 |
| `mnu\credit.bin` | `logoShowSlides()` | The pack of JPEG credit pictures |
| `mnu\xx\title1.png`, `mnu\xx\titleobj.xtx` | `Title()` | The title picture and the texture set of the menu |
| `mnu\titlebg.png` | `Title()` | The background picture |
| `mdl\obj\E3obj288.chr`, `mnu\obj288.xap` | `Title()` | The 3D object of the title and its motion |
| `mov\titlebg1.sfd`, `mov\titlebg2.sfd`, `mov\titlebg3.sfd` | `titleAdvanceMovie()` | The three background clips of the title, chained by the string `"231312"` |
| `M78` | `Title()` | The title music stream on sound slot 0 |
| `mnu\xx\discchg.txd`, `mnu\diskchg.bin` | `discChangeScreenRun()`, `intermissionScreenRun()` | The texts of the disc change screen and the intermission, and the picture and sounds of the disc change screen |
| `mnu\intm\NN.jpg` | `intermissionScreenRun()` | The intermission pictures |
| `sys\system08`, `sys\system09`, `sys\system10` | `intermissionScreenRun()` | The intermission sounds |
| `mnu\syno\NNN.jpg`, `mnu\xx\syno.png`, `mnu\xx\synopsis.txd` | `synopsisLoad()` | The synopsis picture, its overlay and its text table |
| `mnu\xx\gameov1.jpg` | `gameOverScreen()` | The game over picture |

The formats of these files are described in [Movies, images and icons](../formats/movies-images-and-icons.md), [Text and fonts](../formats/text-and-fonts.md) and [Scripts and archives](../formats/scripts-and-archives.md).
