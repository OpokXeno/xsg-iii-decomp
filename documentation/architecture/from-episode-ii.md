# From Episode II to Episode III

*Xenosaga Episode III* (2006) was built on the engine of *Xenosaga Episode II* (2004). The two games share the same studio, the same main load address, the same overlay slot, the same SB script machine and many of the same libraries. Yet the third game is organised differently in almost every large system. The script machine left the battle overlay and moved into the main executable. The battle overlay, now numbered `OV02`, still stays loaded for the whole session, but a minigame overlay can take its place for a while. The sound driver changed vendor, the music changed from sequences to streams, and the disc archives gained a new compressed container.

The sections below follow the systems of the game one by one, from the programs and the discs to the battle and the debug leftovers. Each names what the earlier game did, what the later one does and which names belong to the same code. Functions and files are named as they appear in the two source trees, and when one piece of code carries two different labels in the two games, the section names both.

The comparison uses the words of the two trees. In the Episode II tree the battle overlay is `OV01` and the title overlay `OV02`. In Episode III the numbers are swapped: `OV01` is the logo and title, `OV02` is the battle. A third overlay, `OV04`, holds the puzzle minigame HaKox. There is no `OV03` in either game.

[← Back to the overview](../README.md)

## The two games in numbers

The table gives the scale of the two programs. The function and byte counts include only the game's own code, without the Sony libraries, the CRI middleware, the sound client, zlib, libpng and the C runtime.

| | Episode II (`SLUS-20892`) | Episode III (`SLUS-21389`) |
| --- | --- | --- |
| Game functions of the EE programs | 5,055 | 7,286 |
| Game code in bytes | 1,316,628 | 1,835,364 |
| Main executable | `SLUS_208.92`, 5,877,344 bytes | `SLUS_213.89`, 4,513,232 bytes |
| Load address of the main executable | `0x00120000` | `0x00120000` |
| Overlays | two, at `0x00A80000` | three, at `0x00A80000` |
| Overlay sizes in bytes | `OV01` 450,848 (battle), `OV02` 20,160 (title) | `OV01` 26,120 (title), `OV02` 303,468 (battle), `OV04` 263,996 (HaKox) |
| Overlay embedded in main | `OV02`, the title | `OV01`, the title |
| Sony SDK release | 2.7.x, `IOPRP271.IMG` | 3.0, `IOPRP300.IMG` |
| Middleware | CRI ADX and Sofdec, KORG sound client | CRI ADX and Sofdec, SNDF sound client, zlib 1.2.1, libpng 1.2.7 |
| CRI functions | 2,778 (363,944 bytes) | 3,232 (379,888 bytes) |
| IOP sound modules | `KORGIVAG.IRX`, `CRI_ADXI.IRX` | `SDRDRV.IRX`, `SNDFI.IRX`, `CRI_ADXI.IRX`, plus the studio's `IOPSUB.IRX` |
| Discs | two DVDs, group 00 plus one story group each | two DVDs, group 00 plus one story group each |
| Records in all archive directories | 17,635 | 15,323 |
| SB script machine | in `OV01` | in the main executable |
| Native script functions | 268 in 17 tables | 327 in 22 owners |

The main executable of Episode III is smaller on disc than the one of Episode II, yet it holds more code. Its `.text` section is about 25% larger (`0x1f72e8` bytes against `0x193740`), while its `.data` section is about half the size. Its biggest work buffers are uninitialised `.bss`, which takes no room in the file, and seven large tables are read from the disc at start-up. The game code grew by about 39% in bytes. Most of the growth is in the main executable: 1,450,784 of the 1,835,364 bytes are in main, 227,560 in the battle overlay, 148,612 in HaKox and 8,408 in the title overlay. See [Runtime libraries](runtime-libraries.md) for the library zones.

## What stayed, what evolved, what is new

The table summarises the page, one row per subject. Each row is treated in a section below.

| Subject | Stayed | Evolved | Replaced or new |
| --- | --- | --- | --- |
| Overlays | One slot at `0x00A80000`, the overlay number in the top byte of the title result, the title overlay embedded in main, the battle overlay resident all session | The battle overlay is numbered `OV02` and holds no script machine | `OV04` holds the minigame HaKox and swaps with `OV02` |
| Discs and archives | Two discs, the group numbers 00, 10 and 20, the directory record format with front-coded names, 1 GiB pieces | Larger story groups, a disc check through `SYSTEM.CNF` | ARX packing is gone. The `Xc` container compresses 2,300 files |
| Threads and frame | One thread, `xglSleep` as the frame boundary with the same three calls, 30 frames per second | The frame count moved into `gVsyncsPerFrame` | The battle load thread is gone |
| Memory | `RgHeap` with six heaps, two packet buffers, best-fit blocks | One 18 MiB tagged pool, field banks chosen by a mask, a fixed 1 MiB window below the overlay slot | `WorkEnd` and the 128-entry resource table are gone |
| Files | `xglCd*` and the CRI file layer under every read | Resource keys resolved by 38 key records into a folder, a language folder, a name and a suffix, a read queue of three channels | `Xc` files unpacked on load |
| Scripting | The SB machine, its stack, jump slots and messages, natives grouped by owner | 99 opcode values, 32 threads, 22 owners, 327 natives | The machine runs in main, no `.sbl` libraries, resource scripts `.t` with 8 commands |
| Cutscenes | Cutscenes run inside the field loop | Narrated summaries of the earlier episodes | The `cfe` key-track player is replaced by the event player and the `.xev` and `.xep` files |
| Models | `pxy`, `.pxy` models, VIF streams for VU1, `nml*` wrappers | The VU1 programs share most of their code with the earlier ones | A screen filter program, a draw at 512 × 448 stretched to the display |
| Actors | `XenoActor`, the `Ti` library, water, ground shadows | 128 records of `0x6D0` bytes instead of 48 of `0x7F0` | XST baked animation, position-based dynamics |
| Effects | `sef`, `sdv`, `srs`, `sv`, `.esd` and `.esp` files | Smaller effect records, more slots, new `sdv` blocks | `filter.c` with 48 screen filters, the shatter transition, the effect group system |
| Sound and movies | CRI ADX streams and Sofdec movies | Four ADX sound slots, music as ADX streams | The SNDF driver and DTPK banks replace KORG, `.vsf`, `.prj` and MIDI |
| Field | `Game()`, `UnduCheck`, units with keys, script-driven units | A table of 255 display model records, a step stack | The slot AI for enemies and people, `enepc` behaviour programs |
| Menus and content | One menu loop, the U.M.N. scene list, Segment Addresses | 11 menu pages, 15 Segment Addresses | Database, Segment File screen, shop files, skill board, Data mode, HaKox |
| Save data | A plain image on the card, the JPEG thumbnail, a bonus for the previous game | A `0x130B0`-byte image | The bonus reads Episode II clear data |
| Battle | Boost, Break, the `bat` owner, units and command queues, `calc` functions | A Boost stock of up to 9 kept between battles | A separate E.S. battle program (`robo*`), the battle camera director in main |
| Debug leftovers | Test programs named after programmers, `.euc.c` assert names | Developer paths under `host0:/home/xeno` | The event player's developer HUD, NAKAJIMA_TEST, MatuzawaTest |

The diagram shows the lineage of the main parts. Solid arrows mark code that carried over with its names, dotted arrows mark a job that moved to new code, and the boxes without an arrow are new in Episode III.

```mermaid
flowchart LR
    subgraph X2["Episode II"]
        A2["OV01: battle,<br/>SB VM, natives"]
        B2["OV02: title"]
        C2["KORG driver<br/>MIDI and banks"]
        D2["cfe key tracks"]
        E2["ARX packing"]
        F2["WorkEnd and<br/>resource table"]
        G2["uwamono records,<br/>Enemy_* behaviours"]
        H2["gifState transition"]
    end
    subgraph X3["Episode III"]
        A3["main: SB VM, natives,<br/>battle driver"]
        A3b["OV02: battle and<br/>E.S. battle"]
        B3["OV01: logo and title"]
        C3["SNDF driver<br/>DTPK banks, ADX music"]
        D3["Event player<br/>.xev and .xep"]
        E3["Xc container"]
        F3["Tagged pool<br/>and field banks"]
        G3["Display model table,<br/>slot AI"]
        H3["Shatter transition,<br/>filter.c"]
        I3["OV04: HaKox"]
        J3["Data mode,<br/>Database"]
    end
    A2 --> A3
    A2 --> A3b
    B2 --> B3
    C2 -.-> C3
    D2 -.-> D3
    E2 -.-> E3
    F2 -.-> F3
    G2 --> G3
    H2 -.-> H3
```

## 1. Programs and overlays

Both games load one main executable at `0x00120000` and use one overlay slot at `0x00A80000`. In Episode III the slot is `0x80000` bytes long and is cleared before each load. Only one overlay can be present at a time, so a switch of overlay always replaces the one before it.

The two games give the overlays different jobs. Episode II put the battle, the SB script machine and the data accessors in `OV01` (450,848 bytes) and the boot and title in `OV02` (20,160 bytes), which is also embedded in the main executable. Episode III keeps the idea of a small title overlay embedded in main but numbers it `OV01`. It holds 21 functions, from `BootDisplay` to `frameEndHook`, and a `0x2000`-byte buffer for the memory card directory. `xglCdInitial` marks overlay 1 as loaded at start-up. The battle is `OV02` (303,468 bytes), and the new `OV04` (263,996 bytes) holds the puzzle minigame HaKox and nothing else. The ends of the three overlays in memory are `0x00A85570` for `OV01`, `0x00AC90D4` for `OV02` and `0x00ABF6A4` for `OV04`. See [Title and boot](../game/title-and-boot.md).

| | Episode II | Episode III |
| --- | --- | --- |
| Title overlay | `OV02`, 20,160 bytes, embedded in main | `OV01`, 26,120 bytes, embedded in main |
| Battle overlay | `OV01`, 450,848 bytes | `OV02`, 303,468 bytes |
| Script machine | in the battle overlay `OV01` | in main, `src/main/sb_vm.c` |
| Other overlays | none | `OV04`, HaKox, 263,996 bytes |
| Overlay chosen by the title | in the top byte of the result | in the top byte of the result, always 2 |
| When the battle overlay is loaded | after the title, until the session ends | after the title, until the session ends, except while HaKox runs |
| Overlay swaps during play | none | `OV04` for HaKox, then `OV02` again |

The title screen of both games returns a 32-bit word with the address of the next screen in its low 24 bits and the overlay number in its top byte. Episode II loaded `OV01` there and kept it until the session ended. In Episode III the title always returns overlay 2, so the battle overlay is loaded as soon as the title ends and stays loaded while the player is in the field. As in Episode II, the main executable calls into the resident overlay at fixed addresses, but the calls are fewer, because the script machine is no longer in the overlay. `gameRuntimeFullReset` calls `battleInit` (`0x00A859A0`) and `battleSendCommandAndWait` (`0x00A9FF28`), the scene set-up calls `sceneSetupPair` (`0x00A85A20`), the save point calls `battleEntriesResetToMax` (`0x00A83760`) to heal the party, and `battleEntrySlot` (`0x00A982F0`) is reached from the field as well. When a place is set up, the field registers the two battle owners of the script machine through `batNativesRegister` (`0x00A8E148`) and `sbRegisterNativeOwner` (`0x00AB3218`), both in the overlay. The names of these two functions do not describe them: `batNativesRegister` registers the native owner `bat`, and `sbRegisterNativeOwner` registers `robo`.

Episode II never swapped overlays during play. In Episode III the battle overlay leaves memory only for the minigame. The native `minigame` of the place script runs `minigameRun`, which loads `OV04`, calls its entry `minigameMainLoop` at `0x00AA0C30` and loads `OV02` again when the minigame returns. The diagram shows the order of the overlays in one session.

```mermaid
flowchart LR
    A["Boot<br/>OV01 embedded in main"] --> B["Logo and title<br/>OV01"]
    B -->|"title result<br/>top byte 2"| C["OV02 loaded"]
    C --> D["Field in main<br/>calls OV02 by address"]
    D -->|"battle"| E["Battle or E.S. battle<br/>in OV02"]
    E --> D
    D -->|"native minigame"| F["OV04 loaded<br/>HaKox"]
    F -->|"OV02 reloaded"| D
```

### What moved between main and the overlays

The largest move is the script machine. Episode II ran the SB machine and its tables from the battle overlay, so the battle overlay had to stay present whenever a script ran. In Episode III the machine is in `src/main/sb_vm.c`, with 118 functions in its cluster. Only 22 of them have a body equal to an Episode II function. The battle driver of the main executable lives in the same file. `battleRequestRun` is that driver: it calls the battle overlay by address, waits for the fight to end and then runs the result screen.

Other parts of the battle also live in main in Episode III. The battle screen with its gauges and panels is drawn by `src/main/hudScene.c` and `src/main/hudSequence.c`. The battle camera director, with 104 shots, is in `src/main/battleCamShot.c` and its neighbours, and the face cut-ins of the battle are in `src/main/kaogura.c`. The overlay keeps the rules, the units, the commands, the thinking and the E.S. battle. See [The battle screen](../game/battle-hud.md) and [Cameras](../game/cameras.md).

| Job | Episode II | Episode III |
| --- | --- | --- |
| Script machine and native registry | `OV01` | main |
| Battle driver called from the field | `OV01` | main, `battleRequestRun` in `src/main/sb_vm.c` |
| Battle rules, units, commands | `OV01` | `OV02` |
| Battle screen (HUD) | battle code (`menuStockObj`, `menuBoostObj`) | main, `src/main/hudScene.c` and `src/main/hudSequence.c` |
| Battle camera | `camera` natives of the script machine | main, the shot director of `src/main/battleCamShot.c`, plus the `bcam` natives |
| E.S. fights | E.S. units inside the battle | a separate program in `OV02`, the `robo*` files |
| Title | `OV02` | `OV01` |
| Minigame | none | `OV04` |

### The two discs

Both games ship on two DVDs, and both boot executables are the same program. In Episode III disc 2 boots `SLUS_214.17`, which has the same contents as `SLUS_213.89`. The game tells the two discs apart by which story group is present (see the next section). Both discs load the same set of ten IOP files from the `IOP` folder: `IOPRP300.IMG`, then the SIO2, memory card and pad modules, `libsd`, `SDRDRV`, `CRI_ADXI` (with `sdinit=0` and `spucore=2`), `SNDFI` and `IOPSUB`. `IOPSUB.IRX` is 2,737 bytes and names itself `Monolithsoft_IOP_Driver`. Episode II loaded `KORGIVAG.IRX`, `CRI_ADXI.IRX` and the stream module `CDVDSTM`, which Episode III does not load.

## 2. Discs and archives

The archive system of Episode III is the one of Episode II with new names and one new layer. Both games keep their files in numbered archive pieces of up to 1 GiB, grouped by number: group 00 holds the files common to both discs, group 10 the story of disc 1 and group 20 the story of disc 2. Episode II called the pieces `XENOSAGA.nn`, Episode III calls them `X3.nn`. The directory record format is the same in both, with names front-coded against the record before. Even the padding text that fills the slack of the Episode III archives was kept from the earlier game: it reads `MONOLITHSOFT Xenosaga Episode.2`. See [Files and resources](files-and-resources.md) and [Scripts and archives](../formats/scripts-and-archives.md).

| | Episode II | Episode III |
| --- | --- | --- |
| Piece names | `XENOSAGA.00` to `.02`, `.10` to `.14`, `.20` to `.24` | `X3.00` to `.02`, `X3.10` to `.13`, `X3.20` to `.23` |
| Directory of group 00 | 108,544 bytes | 112,640 bytes |
| Directory of group 10 | 6,144 bytes | 53,248 bytes |
| Directory of group 20 | 4,096 bytes | 26,624 bytes |
| Records in all directories | 17,635 | 15,323 |
| Packed files | ARX, three files per disc | `Xc` container, 2,300 files plus 24 embedded blocks |
| Packed bit (bit 6) of a record | used for the ARX files | clear in every record |

The story groups grew most. The directory of group 10 is almost nine times larger in Episode III, and the one of group 20 more than six times. In Episode II most of the records are in group 00. In Episode III group 00 holds 9,867 files, group 10 holds 3,649 and group 20 holds 1,709, so a player sees 13,516 files on disc 1 and 11,576 on disc 2.

The archive slots are fixed. `x3.00` uses slot 0, `x3.10` or `x3.20` slot 1, and a piece named `d.00` is given slot 3, but no such piece exists on either disc. The disc check reads `SYSTEM.CNF`, requires the executable it names to have `U` as its third letter, and tells disc 1 from disc 2 by which of `x3.10` and `x3.20` exists with a size of at most `0x10000`.

### From ARX to Xc

Episode II packed only three files per disc in the ARX format, the title pictures in the `yajima` folder, and decoded them with `xglArxExtract`. Episode III uses no ARX file. A declaration of `xglArxExtract` is still in the source of the CD layer, but nothing on the disc carries the format and the packed bit of the directory is never set.

The compression moved one level down, into the files. A compressed file of Episode III starts with the magic `Xc`, a version word and the unpacked size. 2,300 files on the two discs use the container, and 24 more blocks are embedded inside other files. The versions select the coding.

| Version | Coding | Use |
| --- | --- | --- |
| `0x0001` | stored | files kept without compression |
| `0x0101`, `0x0201` | LZ with 12-bit distances | most packed files |
| `0x0301` | LZ with 16-bit distances | 72 files |
| `0x0401` | two copy forms | the 404 field maps |

The event packs `.xep` use the same LZ coding with a 16-byte header and are read one MiB at a time. The block decoder `xcBlockDecode` has a single caller, the map loader. See [The Xc container](../formats/scripts-and-archives.md#the-xc-container).

The diagram compares the path of a file read in the two games.

```mermaid
flowchart TB
    subgraph Two["Episode II"]
        A2["file id"] --> B2["XENOSAGA.nn directory"]
        B2 --> C2{"packed bit?"}
        C2 -->|"yes, 3 files"| D2["xglArxExtract"]
        C2 -->|"no"| E2["data in memory"]
        D2 --> E2
    end
    subgraph Three["Episode III"]
        A3["resource key"] --> K3["key record:<br/>folder + us\ + name + suffix"]
        K3 --> B3["X3.nn directory"]
        B3 --> Q3["read queue<br/>3 channels x 64"]
        Q3 --> C3{"magic Xc?"}
        C3 -->|"yes, 2,300 files"| D3["Xc decoder"]
        C3 -->|"no"| E3["data in memory"]
        D3 --> E3
    end
```

## 3. Threads and the frame

Episode II had already removed the four system threads of Episode I and kept their jobs as three plain calls. Episode III keeps that design without change. The game runs on one thread, the main executable has no call to `CreateThread`, and `xglSleep` is still the frame boundary. It calls `xglRenderFrame` (which runs `xglRenderMove`, applies the sound settings with `soundApplySettings` and reads the pads with `xglPadRead`), then `xglCdControlThread` and `xglStudioUpdate`. The middle call keeps the word "thread" in its name in both games and is an ordinary function. In Episode III `xglSleep` lives in `src/main/control_entry.c` instead of `src/main/xgl_thread.c` and is called on 129 lines in 39 files. Its body is one of the functions that are identical in the two games. See [The frame step](../libraries/xgl.md#the-frame-step).

The one thread that Episode II still started was a short-lived load thread in its battle overlay. Episode III has no such thread. The battle file `src/ov02/scene_load.c` still declares a load thread with `CreateThread` and a stack of `0x1000` bytes, but the declaration is never defined or called, and the battle loads through the ordinary read queue inside its step chain.

The frame rate is set the same way in both games, by a count of vertical blanks per frame. Episode II keeps it in `xglRenderVSyncInterval`, Episode III in `gVsyncsPerFrame`. Both start at 2, which gives 30 frames per second.

Episode II changed the count for movies (1) and for one phase of the title screen (3). Episode III changes it in many more places.

| Screen | `gVsyncsPerFrame` in Episode III |
| --- | --- |
| Field, battle and E.S. battle | 2 (30 fps) |
| Logo, while it waits for the pad | 2 |
| Movies | 1 |
| Main menu, shop, save screen, result screen, stream screens | 1 (60 fps) |
| Data mode of the title | 1 |
| Event player | 4 or 2, set against the audio clock |

Episode III raises the menus to 60 frames per second. The main menu (`mainMenuRun` in `src/main/mainMenu.c`) saves the count, sets it to 1 and puts it back when it closes, and the shop, the save screen and the result screen do the same. The event player is the only part that goes the other way: it can drop to one picture every four blanks while it waits for the sound of the event to catch up.

```mermaid
flowchart LR
    G["Game loop pass"] -->|"xglSleep"| R["xglRenderFrame<br/>xglRenderMove,<br/>soundApplySettings,<br/>xglPadRead"]
    R --> C["xglCdControlThread<br/>one step of the reads"]
    C --> S["xglStudioUpdate"]
    S -->|"return after<br/>gVsyncsPerFrame blanks"| G
```

The diagram holds for both games. Only the content of `xglRenderFrame` and the name of the frame counter differ.

## 4. Memory

Both games divide the 32 MiB of main memory into the program image, the overlay slot, packet buffers for the GPU and a large area for data read from the disc. The way that area is managed changed completely. Episode II had a bump pointer `WorkEnd` for a 1 MiB work area at `0x00B00000` and a 16 MiB resource area at `0x01000000` managed by `gameResBlockTable[128]` with best fit. Episode III has neither. It has one pool of 18 MiB with tagged blocks, a fixed window of 1 MiB below the overlay slot, and banks of field memory that are allocated by mask. See [Memory](memory.md).

| | Episode II | Episode III |
| --- | --- | --- |
| Overlay slot | `0x00A80000` | `0x00A80000` to `0x00B00000` |
| Work area | `WorkEnd`, 1 MiB at `0x00B00000` | none |
| Packet buffers | two of 2 MiB, at `0x00C00000` and `0x00E00000` | two of 1.5 MiB, from `0x00B00000` to `0x00E00000` |
| Resource area | 16 MiB at `0x01000000`, `gameResBlockTable[128]` | one pool, `poolInit(0xE00000, 0x1200000)`, 18 MiB to the end of memory |
| Blocks | best fit, with owners and callbacks | best fit, 64-byte headers with the magic `0xAAAA` (live) or `0x1111` (free) and key and role words |
| `RgHeap` | six heaps, heap 5 of `0x38000` bytes | six heaps, only heap 5 used, `0x40000` bytes at `0x007A7C80` |
| Battle memory | a 10 MiB heap in `OV01` | the pool is restarted, the master sound bank read to `0x01F00000` |

The memory map shows the two layouts side by side. Episode III moves the packet buffers down into the old work area and gives the pool the whole top of memory.

```mermaid
flowchart TB
    subgraph Two["Episode II"]
        direction TB
        a2["0x00120000 main executable"]
        b2["0x00A80000 overlay slot<br/>battle OV01 or title OV02"]
        c2["0x00B00000 WorkEnd work area, 1 MiB"]
        d2["0x00C00000 packet buffer 0, 2 MiB"]
        e2["0x00E00000 packet buffer 1, 2 MiB"]
        f2["0x01000000 resource area, 16 MiB<br/>gameResBlockTable[128]"]
        a2 --> b2 --> c2 --> d2 --> e2 --> f2
    end
    subgraph Three["Episode III"]
        direction TB
        a3["0x00120000 main executable<br/>image ends 0x009109C8"]
        w3["0x00980000 fixed window, 1 MiB<br/>menu pool, streams, event ring"]
        b3["0x00A80000 overlay slot<br/>OV02 battle, or OV04"]
        c3["0x00B00000 packet buffers<br/>2 x 1.5 MiB"]
        f3["0x00E00000 pool, 18 MiB<br/>tagged best-fit blocks"]
        a3 --> w3 --> b3 --> c3 --> f3
    end
```

### The pool and the banks

The pool of Episode III replaces both the work area and the resource table. `poolInit(0xE00000, 0x1200000)` prepares it, and every block has a 64-byte header with a live or free magic and two tag words, a key and a role. The roles have the form `0xCFxxxxxx` and name the use of the block, so that the field can free all blocks of one kind at once. Blocks are found by best fit, as the resource table of Episode II did.

On top of the pool the field builds banks. A bank is a group of blocks with fixed sizes that a place asks for by a mask bit. The four banks that the test function `memoryBanksReserve` knows add up to 12.35 MiB.

| Mask | Size | Contents |
| --- | --- | --- |
| `0x01` | `0x139880` bytes, 2 blocks | the two ADX work buffers of the field and a resident packed file of 25 parts |
| `0x02` | `0x520080` bytes, 12 blocks | the packed map of slot 0, a model block, the files of party members 0 to 2 and their selectable files |
| `0x04` | `0x1EAA40` bytes, 3 blocks | the second file of party members 0 to 2 |
| `0x08` | `0x414900` bytes, 12 blocks | files of the effect script commands |

Two more bits, `0x10` and `0x20`, mark blocks that their loaders allocate themselves: the unpacked map archive and the effect files.

The battle restarts the pool for its own use and reads the master sound bank `Master.dap` to `0x01F00000`. Episode II gave its battle a separate 10 MiB heap in the overlay instead.

### The fixed window

Episode III places a set of buffers at fixed addresses between the end of the program image and the overlay slot, in the 1 MiB from `0x00980000` to `0x00A80000`. They are used one at a time by systems that never run together: the private pool of the main menu (`memPoolInit(0x980000, 0x100000)`), the stream buffers of the field, the model buffers of the battle, the ring of the event player (four blocks of 256 KB at `0x980000`) and the face picture cache. See [The fixed window](memory.md#the-fixed-window).

### Static buffers and resident files

Some of the largest buffers of Episode III are static. The effect file `src/main/seft.c` owns 1,108,320 bytes, the font code `src/main/xgl_font.c` 521,600 bytes and the actor pool `src/main/xenoActor.c` 485,888 bytes. Seven files stay resident from the logo screen to the end of the session. The logo screen reads them under the keys `0x03100001`, `0x09000001`, `0x04000002`, `0x04000001`, `0x09000004`, `0x09010004` and `0x09010003`, among them the menu atlas, the two effect packages of the battle and the field and the system message table.

The sound memory of the IOP is reached through the studio module `IOPSUB.IRX` with the RPC id `0x4E3C`: commands `0x400 + n` post a block and `0x500 + n` fetch it. The SNDF driver keeps a work area of `0x35100` bytes at `0x1D9000` in IOP memory.

## 5. Files and resources

Both games read every file through the CRI file layer. In Episode III `xglCdOpenDevice` opens the drive with `ADXF_Open("CDV:DVD-ROM")`, and the `xglCd*` functions of `src/main/xgl_cd.c` sit on top of it as in Episode II. Thirteen functions of that file have bodies identical to the earlier game, among them `xglCdReset`, `xglCdArcNameExpand`, `xglCdCheckFile`, `xglCdGetFileSize` and `xglCdReadCancel`.

What changed is how a file is named. Episode II gave each file an id with a named group. Episode III asks for a file by a resource key, and 38 key records turn the key into a path: a folder, a language folder, the name and a suffix. The language folder is always `us\` in the North American release, although the save data stores ten language codes. A place script is `cf\us\NNNN.sb`, a battle script `bat\us\NAME.sb`, and an effect package `ef\esp\us\default.esp`. Reads go through a queue of three channels with 64 requests each, and a file that starts with the `Xc` magic is unpacked on the way. See [The key table](files-and-resources.md#the-key-table).

The table compares the counts of the main file kinds on the discs. Episode II numbers are from its documentation, Episode III numbers count the files of both discs together.

| File kind | Episode II | Episode III |
| --- | --- | --- |
| Effect scripts `.esd` | 1,022, in `simajiri\` | 2,083, in `ef\esd\` |
| Effect packages `.esp` | 125, in `simajiri\` | 926, in `ef\esp\` |
| Place scripts `.sb` | 352, each with a `.sbl` library | 647 in `cf\us\` |
| Battle scripts | 113 `.bin` scripts with `.sbl` libraries | 68 `.sb` in `bat\us\` |
| Scene resource scripts | 314 `cf\cfNNNN.txt` | 647 `.t` files |
| Sound banks | 1,074 `.vsf` and `.prj` pairs | 1,460 banks in 950 files, listed by 607 `.dap` files |
| Music | 31 MIDI songs (`.mid`) | ADX streams |
| ADX streams `.adx` | 657 | 5,593 |
| Movies `.sfd` | 50 | 39 |

Episode III adds kinds of its own: 71 `.xev` events and 72 `.xep` event packs, 919 character files `.chr`, 474 map files `.map` (404 of the field and 70 of the battle) and 25 shop lists `.shp`. The main executable also links zlib 1.2.1 and libpng 1.2.7, which Episode II did not have. See [Runtime libraries](runtime-libraries.md).

## 6. Scripting, events and cutscenes

### The SB machine

Both games run their places and battles on the SB virtual machine, a stack machine with big-endian operands, threads that run once per frame, jump slots, messages and native functions grouped by owner. The machine of Episode III is the same design with other limits. It lives in the main executable instead of the battle overlay, it has a smaller thread table that the place script and the battle script share, and it has more opcode values but fewer handlers per value. See [The SB virtual machine](../scripting/sb-vm.md).

| | Episode II | Episode III |
| --- | --- | --- |
| Where it runs | `OV01` | main, `src/main/sb_vm.c` |
| Opcodes | 46 | 99 values (`0x00` to `0x62`), 39 handler functions, 65 values used by the scripts |
| Threads | 80 | 32, shared by the place and the battle script |
| Stack | 128 words | 128 words with tag bytes |
| Jump slots | 8 | 8 |
| Messages | 16 | 16 |
| Owners and methods | 17 tables | at most 128 owners and 1,024 methods |
| Size of the tables | about 113 KiB | 49,664 bytes |
| Libraries | `.sbl` libraries beside every script | none, `sbLibraryLink` has no caller |

Episode III reads the place script into `gSbPlaceScriptBuffer` (`0x14000` bytes) and the battle script into `gSbBattleScriptArea` (`0x10000` bytes), and its values are integers only. The `.sbl` libraries of Episode II are gone. The link function is still in the machine, but no code calls it, and each Episode III script is linked only against the native registry. The machine keeps one clue to its age: `sbIsSbImage`, `sbIsSblImage`, `sbThreadEnqueueByName` and `sbQueueGet` are among the functions that are identical in both games.

### Native owners

Episode II had 268 natives in 17 tables and two sets of owners. The field set of 15 owners and 200 natives was registered whenever a place script was loaded. The battle set of 5 owners and 120 natives (`bat`, `camera`, `math`, `samp` and `deb`) replaced it whenever a battle started, and the field set had to be registered again afterwards because the owner numbers of the two sets differ. Episode III has one registry with 327 natives in 22 owners, and every place registers all of them: the 20 owners of main and the two battle owners `bat` and `robo` of `OV02`, which the place set-up reaches by address. The battle that a place starts runs its script against the same registry, so the battle needs no registration of its own and the owner numbers stay valid after it. See [Script natives](../scripting/natives.md).

The owners changed in name and in size. Some kept their names, some were split, and some are new. The table pairs them where the two games have the same job.

| Job | Episode II owner and count | Episode III owner and count |
| --- | --- | --- |
| Debug print | `deb` 1 | `deb` 1 |
| General runtime | `runtime` 34 | `runtime` 52 |
| Map objects | `objx` 15, `uwamono` 5 | `objx` 24 |
| Arithmetic | `math` 4 | `math` 4 |
| Cameras | `camera` 50 | `inv` 1, `cam` 26, `effcam` 7, `bcam` 11 (45 in all) |
| Talk and messages | `talk` 16 | `talk` 11, `extalk` 7 |
| Ids | `id` 7 | `id` 10 |
| Enemies and people | `enepc` 18 | `enepc` 12 |
| Menus and party | `menu` 11 | `mm` 22, the party rosters |
| Segment Addresses | `seg` 2 | `seg` 3 |
| Cutscene player | `cfe` 29 | none, the native `event` of `runtime` starts the event player |
| Paths and ladders | `g2path` 4, `ladder` 2 | none |
| Character battle | `bat` 63 | `bat` 60 |
| E.S. battle | none | `robo` 31 |
| Map settings | none | `cfmap` 14 |
| Sound | none | `sound` 16 |
| Database and model viewer | none | `database` 2, `modelviewer` 1 |
| Screen fades and filters | `Samplefade` 5, never registered | `fade` 5, `filter` 7 |
| Test output | `samp` 2 | none |

The cameras grew into four owners, one for the field cameras, one for effect cameras, one for the battle camera and a single native `inv`. The cutscene owner `cfe` disappeared with the player it served, and the paths and ladders of Episode II have no owner of their own. The new owners follow the new systems: the E.S. battle, the screen filters, the Database and the map settings of `cfmap`.

```mermaid
flowchart LR
    subgraph Two["Episode II: 268 natives, 17 tables"]
        F2["field set<br/>15 owners, 200 natives"]
        B2["battle set<br/>5 owners, 120 natives"]
    end
    subgraph Three["Episode III: 327 natives, 22 owners"]
        M3["main: 20 owners, 236 natives<br/>registered by the place set-up"]
        O3["OV02: bat 60, robo 31<br/>registered by address"]
    end
    F2 -->|"camera split in four,<br/>cfe removed"| M3
    B2 -->|"bat kept"| O3
```

Episode III also has three development paths that build smaller registries. `battleTestLoop`, reached only through the test module MatuzawaTest, registers 88 natives in 4 owners, and the battle test of `src/ov02/test.c` registers 246 natives in 11 owners.

### Places and resource scripts

Both games describe a place with a resource script beside its SB script. Episode II read `cf\cfNNNN.txt` with 13 commands, the markers `#scn` and `#end` and `;` comments. Episode III reads `cf\us\NNNN.t`, or `cf\NNNN.t` when the language copy is missing. Its format has eight commands (`map`, `act`, `ene`, `mdl`, `mot`, `effect`, `event` and `mapse`), `#` starts a comment and `$` ends the file. See [Events](../scripting/events.md).

Place numbers keep their role. A new game of Episode II starts at place 7001, a new game of Episode III at place 7000 with the party set to the roster entries 1, 8 and 7. Episode III numbers its places from 1010 to 9248: 1000 to 4999 are field maps, the 6000s are battles, the 7000s are event scenes and 8000 and above are event rooms. Each place has a scene kind, one of the seven letters `TDBERMG` numbered 0 to 6.

The field talks to its place script through seven event slots, one per event kind. A script installs a handler with the `runtime` native `message`, and the field queues the handler as a new thread when the event happens (a crate breaks, a character touches a trigger, an item is picked up). Kind 4 has no sender. See [Events sent to scripts](../scripting/events.md#events-sent-to-scripts).

### Cutscenes

The cutscene system was replaced. Episode II played its scenes with the `cfe` key-track player, which ran inside the field loop from a pool of 6,144 nodes and answered 29 natives. Episode III plays every real-time cutscene with the event player of `src/main/EventViewer.c`, started by the native `event`. Despite the name of its file, `eventViewerRunEvent` is the in-game player. An event is an `evt\NAME.xev` file (a `0x1800`-byte header followed by clusters of `0xB0` bytes plus data) or an `.xep` pack of the same content compressed with LZ. See [Cutscenes](../scripting/cutscenes.md).

| | Episode II | Episode III |
| --- | --- | --- |
| Player | `cfe` key tracks | the event player, `eventViewerRunEvent` |
| Data | key tracks driven by the place script | `.xev` files and `.xep` packs, 71 and 72 on the discs |
| Memory | a pool of 6,144 nodes | a ring of four 256 KB blocks at `0x980000` and a 12 MB pool block |
| Timing | the field frame | 30 pictures per second, locked to ADX sound slot 1 |
| Script interface | 29 `cfe` natives | the native `event` |
| Animation | key tracks | cluster elements and XST baked animation |

The event player reads one cluster after another. A cluster holds elements of several kinds: cameras, motion links, lights (up to 33 elements), effects, actor placements, render globals, screen filters (kinds `0x29` to `0x30`), wind and collision. The player keeps the picture in step with the sound by reading the position of ADX sound slot 1 (`soundSlotPositionFrames(1)`) and by waiting four or two blanks per picture.

```mermaid
flowchart LR
    subgraph Two["Episode II"]
        S2["place script"] -->|"cfe natives"| K2["cfe key tracks<br/>6,144 nodes"]
        K2 --> A2["actors and camera"]
    end
    subgraph Three["Episode III"]
        S3["place script"] -->|"native event"| E3["eventViewerRunEvent"]
        F3[".xev or .xep<br/>clusters"] --> R3["ring of 4 x 256 KB"]
        R3 --> E3
        E3 --> A3["actors, camera, lights,<br/>effects, filters"]
        Q3["ADX slot 1 position"] -->|"30 fps clock"| E3
    end
```

### Movies and narrated episodes

Both games play their full-motion videos with CRI Sofdec from `.sfd` files, through a function whose name still speaks of MPEG-2 (`runtime.mpeg2`). Episode III shows them at 512 × 320 at line 55 with captions read from `mov/us/NAME.txt` (`moviePlayWithCaptions`). The IPU decoder in `src/main/xgl_1.c` is still in the program but has no use.

Episode III adds narrated summaries of the earlier games. `narrEvPlayEpisode` in `src/main/NarrEv.c` plays still pictures that fade over a black screen while a narrator speaks and the text appears line by line. The Data mode of the title offers the summaries of Episode I (`mnu/pse/episode1.txt`) and Episode II (`mnu/pse/episode2.txt`). A third show, `ep_pp.txt`, most likely about *Xenosaga: Pied Piper*, has code that no menu row reaches. See [Narrated events](../scripting/cutscenes.md#narrated-events).

## 7. Models and rendering

Both games draw their models with the `pxy` library and `.pxy` model files. The game sets up one model with small setter calls, hands it to `pxySubmitModel`, and the library builds VIF streams for VU1 when the frame is flushed. The older `nml*` names of Episode I survive in both games as a thin public interface over `pxy`. Episode III has 169 functions with the prefix `pxy` and 47 with `nml`. See [The model library](../libraries/pxy.md) and [Rendering](rendering.md).

### The display

Episode III draws its frame at 512 × 448 pixels with 32-bit colour and stretches it every frame onto a display of 640 × 448 pixels with 16-bit colour. The code calls this way of drawing the scaled display mode. A second mode, which swaps whole pages, is used only by the event player. The final packet of a frame runs up to 21 callbacks stored at `gRenderStateBlock` + `0x1C`, which draw the effects and the screen filters on top of the models. See [The two display modes](rendering.md#the-two-display-modes).

Episode II could draw for four cameras of the studio. Episode III keeps the camera loop, but only camera 0 is ever enabled: the function that enables a camera, `pxySetCameraEnabled`, has no caller. Each camera still runs up to four passes (a water reflection, an early pass, the main pass and a glow pass).

| Limit of `pxy` | Episode III |
| --- | --- |
| Models submitted per frame | 256 |
| Draw entries | 6,656 (4,096 opaque, 2,560 translucent) |
| Direct sends | 3,048 |
| Next-model packet | `0x37` quadwords |
| Packet fill at which drawing stops | 85% |

### The VU programs

Episode II had seven VU1 programs: five model programs chosen by the packet mode, one effect program and one water program. Episode III has eight VU1 programs and the resident VU0 program. The model programs are Plain (mode 0), Map (mode 1), Break-up (mode 2), Scene (mode 3) and E.S. battle (mode 4). The others draw effects, water and one screen filter. All VU code is in the main executable, and the overlays carry none. See [VU1 microcode](../libraries/pxy.md#vu1-microcode).

| | Episode II | Episode III |
| --- | --- | --- |
| VU1 programs | 7 | 8 |
| `.vutext` | 9,696 bytes | 9,520 bytes |
| `.vudata` | 78,432 bytes | 72,896 bytes |
| DVP overlay sections | 46, 87,528 bytes | 43, 81,824 bytes |

The programs of the two games come from the same source. The table compares them pair by pair. The share counts the blocks of code that both programs have in common.

| Episode III program | Episode II program | Share | Main differences |
| --- | --- | --- | --- |
| VU0 resident | VU0 resident | identical | none |
| Water | water | identical | none |
| Break-up (mode 2) | Break-up | 93% | fixed-point routine added, morph removed |
| Scene (mode 3) | mode 3, field | 88% | fixed-point routine, no morph, no bump kinds |
| Plain (mode 0) | Plain | 86% | fixed-point routine, no morph, bump kinds 9 and 12 removed |
| Map (mode 1) | Map | 86% | no morph, a new screen sampling style 6 |
| Effect | effect | 85% | particle routines replaced by a special packet entry and three line effect entries |
| E.S. battle (mode 4) | mode 4, battle | 82% | fixed-point routine, no morph, a fast loop for kinds 8 and 11 |
| Filter | none | new | the MONOTONE screen filter |

Three changes run through all model programs. The morph step is gone from every one of them, a routine that reads fixed-point vertices was added to most, and the effect program lost its particle code. The two games name two of the modes differently. Episode II calls mode 3 the field mode and mode 4 the battle mode. Episode III calls the programs Scene and E.S. battle, and its `pxy` code still calls draw flag `0x10` the field mode.

```mermaid
flowchart LR
    subgraph Two["Episode II VU1"]
        p2["Plain"]
        m2["Map"]
        b2["Break-up"]
        f2["mode 3, field"]
        e2["mode 4, battle"]
        x2["effect"]
        w2["water"]
    end
    subgraph Three["Episode III VU1"]
        p3["Plain, 86%"]
        m3["Map, 86%"]
        b3["Break-up, 93%"]
        s3["Scene, 88%"]
        es3["E.S. battle, 82%"]
        x3["effect, 85%"]
        w3["water, identical"]
        fl3["filter, new"]
    end
    p2 --> p3
    m2 --> m3
    b2 --> b3
    f2 --> s3
    e2 --> es3
    x2 --> x3
    w2 --> w3
```

### Shadows

The ground shadows carried over with their names and their bodies. `DrawZeldaShadowSub`, `DrawDropShadowSubChk`, `DrawDropShadowSubBack`, `DrawDropShadowSubFront`, `ACT_DrawShadowBegin` and `ACT_DrawShadowEnd` are identical in both games. Episode II kept them in `src/main/act_3.c`, Episode III in `src/main/actorGroundShadow.c`. `pxy` still has its projected, circle and planar shadows. See [Shadows](../libraries/pxy.md#shadows).

## 8. Actors and animation

Both games keep their animated characters in a pool of `XenoActor` records, and both animate them with the `Ti` library. The pool of Episode III is much larger and each record smaller.

| | Episode II | Episode III |
| --- | --- | --- |
| Actor records | 48 | 128 |
| Size of a record | `0x7F0` bytes | `0x6D0` bytes |
| Whole pool | 97,536 bytes | 223,232 bytes, plus a 512-byte table of active actors |
| `TiMRPackage` | `0x100` bytes | `0x140` bytes, at actor + `0x560` |
| Heap 5 of `RgHeap` | `0x38000` bytes | `0x40000` bytes |
| Functions named `XenoActor*` | 64 | 89 |

The `Ti` library grew. Episode III adds baked animation streams, the XST files with the tags `"XST "`, `"CLST"`, `"ECHR"` and `"ECAM"`, a key of type 6 with fixed-point values, a position-based dynamics model for hair and cloth, a new parts animation and a scene collision built from event records. The water simulation is the same in idea, and four of its functions (`tiWatSimComputeNormals`, `tiWatSimDisturbAt`, `tiWatSimDisturbAll` and `tiWatSimRandomizeAll`) are identical in both games. The quaternion and vector helpers of `src/main/TiPartsAnim.c` (`XrgQuaternionToMatrix`, `XrgQuaternionMultiply` and others) are identical as well. Episode II names the function that turns a matrix into a quaternion `xglMatrix2Quaternion`, Episode III `XrgMatrixToQuaternion`, and the two bodies are the same. See [Actors](../libraries/actors.md) and [Animation](../libraries/animation.md).

## 9. Effects

The effect system kept its parts and their names: `sef` runs the effects, `sdv` the sequences, `srs` loads the resources, `sc` reads the effect scripts and `sv` draws. Episode II kept every effect file in the programmer's folder `simajiri\`. Episode III moved them into `ef\esd\`, `ef\esp\` and `ef\map\` and has about twice as many effect scripts and seven times as many packages. Two packages, `default.esp` for the battle and `cfdef.esp` for the field, stay resident at 196,608 bytes each. The assert text of `seft.euc.c` asks the programmers to replace `sefInitEffectCf` with `ymInitTypeEffect`. See [The effect system](../libraries/sef.md).

| `sef` pool | Episode II | Episode III |
| --- | --- | --- |
| Effect records | 64 of `0xA70` bytes | 40 of `0x150` bytes |
| Slots | 32 | 250 of `0x6C` bytes |
| Lines | 192 | 170 of `0x8B0` bytes |
| Particles or points | 1,100 | 1,100 points of `0x270` bytes |
| Effect scripts `.esd` | 1,022 | 2,083 |
| Effect packages `.esp` | 125 | 926 |

The effect records became much smaller and the slots much more numerous, so an effect in Episode III is a light handle that owns many slots. Beside the old pools, Episode III adds an effect group system with 5,000 particle records, 400 emitters, 900 emissions and 40 groups. Effect time is counted in thousandths of a frame. Effects are named by keys of four kinds (`pe`, `ce`, `ee`, `ef`).

Eighteen functions of `src/main/sefGeometry.c` are identical to Episode II, among them the random numbers (`sefRandf`, `sefRandVector`), the matrix helpers (`sefBuildEffectMatrix`, `sefMergeMatrixPos`) and `sefGetCameraPos`. `sefClipPolygon` (1,140 bytes) and the draw list functions of `src/main/sv_get_image_item.c` (`svDrawListEmit`, `svDrawListFlush`, `svAnalyzeChunk`) are identical too.

### Sequences

Both games have six kinds of `sdv` sequence. Their list changed.

| Episode II sequence | Episode III run block |
| --- | --- |
| alters | alter, the ribbon trails, up to 49 |
| wind | wind, up to 4 wind slots |
| battle camera | camera |
| specials | special, the slot effects of `filter.c`, up to 32 |
| shadows | sweep, a clip plane that moves across an actor |
| effect objects | flares, up to 16 heads |

The first four blocks keep their jobs. The last two rows only share a place in the list. The sweep block moves a clip plane across an actor, and the flare functions (`sdvFlare*`) draw lens flares. A hit signal, `gSdvHitReceived`, connects the sequences to the battle. The wind functions `sdvWindAcquireSlot`, `sdvWindReleaseSlots`, `sdvWindFindSlot` and `sdvWindClearFirstSlot` in `src/main/sdv.c` are identical in both games. See [The sequence driver](../libraries/sdv.md).

### Screen filters and transitions

Episode II drew its full-screen effects in six layers, with `gifState` and its seven modes, a defocus system and the fade controller, and it played the battle transition through `gifState`. In Episode III `gifState` has six modes and is reached only from test code. The screen effects of the game are in `src/main/filter.c`, a file of 196 functions with 48 filters and a table of 50 handler slots (`gSlotHandlers[50]`). Scripts reach them through the new owner `filter`, which maps names such as Monochrome (9), Negaposi (6), Correct (29), Gradation (32) and Fog (36) to filter numbers, and through `fade` with Wipe, Cross, In, Out and Clear. See [Screen effects](../libraries/screen-effects.md).

A battle of Episode III opens with a shatter transition: the last picture of the field breaks into 29 × 14 hexagonal shards. Scene changes use a cross fade (command `0x0A`). The glow code of `src/main/glow.c` still loads a model from a developer path, `host0:/home/xeno/work/iwase/nep.pxy`.

```mermaid
flowchart LR
    subgraph Two["Episode II screen effects"]
        G2["gifState, 7 modes<br/>battle transition"]
        D2["defocus, 16 slots"]
        F2["fade controller"]
    end
    subgraph Three["Episode III screen effects"]
        G3["gifState, 6 modes<br/>test code only"]
        T3["filter.c<br/>48 filters, 50 handler slots"]
        S3["shatter transition<br/>29 x 14 shards"]
        F3["fade owner<br/>Wipe, Cross, In, Out, Clear"]
    end
    G2 --> G3
    G2 -.->|"battle opening"| S3
    F2 --> F3
```

## 10. Sound and movies

The sound of Episode III is built differently from Episode II. Both games stream long audio as CRI ADX files and play movies with CRI Sofdec, but the short sounds and the music changed engine. Episode II played banks and MIDI sequences through the KORG driver `KORGIVAG.IRX`. Episode III plays its banks through the SNDF driver (`SNDFI.IRX`, `SNDF Driver Ver 2.27k` of January 2006) and plays all of its music as ADX streams. No KORG string remains in Episode III. See [Audio](audio.md) and [Sound files](../formats/sound.md).

| | Episode II | Episode III |
| --- | --- | --- |
| IOP bank driver | `KORGIVAG.IRX`, KORG IOP Sound Driver | `SNDFI.IRX`, SNDF driver 2.27k, over `libsd` and `SDRDRV` 4.0.1 |
| Bank files | `.vsf` samples and `.prj` project, 1,074 pairs | DTPK banks (`ps2_DTPK`), 1,460 banks in 950 files, grouped by `.dap` lists |
| Music | 31 MIDI songs that play a bank | ADX streams on sound slot 0, `snd\adx\NAME.adx` |
| ADX players | two, with work buffers of `0x30200` and `0x3DA00` bytes | four sound slots, buffers of `0x30200` to `0xB5A00` bytes |
| ADX files | 657 | 5,593 |
| Movies | 50 `.sfd` files, Sofdec | 39 `.sfd` files, Sofdec |

The work buffers show the common ancestry. Episode III computes the buffer of a sound slot with `soundWorkBufferSize(n)`, and its two smallest results, `0x30200` and `0x3DA00` bytes, are exactly the two buffers of the Episode II stream players. The battle gives both of its slots the smallest size, and HaKox gives its slot 0 the same size at `0x00A2E392`.

The four sound slots have fixed roles. Slot 0 plays the music of the field through a ring of 32 commands that always fades out, stops, starts and fades in. Slot 1 plays the sound tracks of events and the voices, and the event player reads its position to keep the picture in step. Short sounds play on 63 voice channels. The game keeps 64 cue records for sounds that fade with distance, ambient loops of each area and fades started by scripts. Footsteps choose a bank named after the leader and the map (`fs_<leader>_<map>`), and each area of a map sets its own reverb. A battle loads its voices from `bat_voice\` into eight battle sound slots.

```mermaid
flowchart TB
    subgraph Two["Episode II"]
        G2["game code<br/>src/main/sound_driver.c"] --> K2["KORG client"]
        K2 -->|"SIF RPC"| KI2["KORGIVAG.IRX<br/>MIDI, .vsf and .prj"]
        G2 --> A2["CRI ADX, 2 players"]
        A2 --> AI2["CRI_ADXI.IRX"]
    end
    subgraph Three["Episode III"]
        G3["game code<br/>src/main/sound_driver.c"] --> S3["SNDF client"]
        S3 -->|"SIF RPC"| SI3["SNDFI.IRX<br/>DTPK banks, 63 channels"]
        G3 --> A3["CRI ADX, 4 sound slots<br/>music, events, voices"]
        A3 --> AI3["CRI_ADXI.IRX"]
        SI3 --> L3["libsd and SDRDRV"]
    end
```

Episode III uses three sound layouts, one for the field (0), one for the battle (1) and one for HaKox (3), which decide which bank slots hold which banks. The field has 22 bank slots. The master bank holds the common sounds of the menus: sound 1 is the cursor, 2 confirm, 3 refuse and 8 leave.

## 11. Field

### The game loop

Both games run the field in a function named `Game()`. Episode II had it in `src/main/game_data.c` with a large record `gameWork` and two nested loops, one per place and one per frame. Episode III has it in `src/main/gameLoop.c` at `0x001BAFB8`. It runs a stack of up to eight step routines, which the source keeps in `src/main/gameRoutineStack.c` (`gameRoutineStackPush`, `gameRoutineStackPop`, `gameRoutineStackRun`). A step can push another one, for example the battle request `gameRequestContactBattle`, and the stack returns to the step below when it is done. The state of the loop is the game loop block of `0x200` bytes at `0x003E46B0`. See [The field](../game/field.md).

One frame of play in Episode III runs the scripts, then the map flags (`elevatorStepAll`), the slot AI (`slotRunCallbacks`), the display models (`mapUnitUpdateAll`), the actors (`XenoActorDoit`), the camera (`cameraUpdateFrame`), the distance driver, the effects and `sefFrameUpdate`.

```mermaid
flowchart LR
    subgraph Two["Episode II: Game in game_data.c"]
        O2["outer loop<br/>one pass per place"] --> I2["inner loop<br/>one pass per frame"]
        I2 --> W2["gameWork"]
    end
    subgraph Three["Episode III: Game in gameLoop.c"]
        S3["step stack<br/>up to 8 routines"] --> P3["gameMainPlayStep<br/>one frame of play"]
        S3 --> B3["battle request step"]
        P3 --> L3["game loop block<br/>0x200 bytes at 0x003E46B0"]
    end
```

### Map units

The map units of Episode II, the `uwamono` records, became the display model table of Episode III. The table `gMapUnitTable` has 255 records of `0x230` bytes, one fewer than the 256 `uwamonoRecords` of Episode II, and each record is an `RgDispModel`. A record holds one of 15 kinds of unit: the player, people, cast members, breakable objects, doors, treasure boxes, pickups, locators, parts of the map model with flags, effects, save and service points (kind `0x8000`) and traps (kind `0x10000`). Scripts create and drive them with the `objx` natives, as in Episode II. The two `uwamono` functions that survive (`boardProjectToScreen` and `quadEdgesVisible`) have bodies identical to Episode II, and one of them sits in the HaKox overlay. See [Map units](../game/map-units.md).

| | Episode II | Episode III |
| --- | --- | --- |
| Unit table | `uwamonoRecords`, 256 | `gMapUnitTable`, 255 records of `0x230` bytes |
| Control by scripts | `objx` 15 and `uwamono` 5 natives | `objx` 24 natives |
| Field hazards | explosions that stun an enemy | traps set by the player, which use item 56 and stun an enemy for 300 frames |
| Save points | units | service points: save, scene list, shop. The save point heals the party |

The data of the field units is larger in Episode III: 193 encounter rows, 383 breakable objects (names starting with `ck_` and `rk_`) and 288 item rows.

### Enemies and people

Episode II drove its visible enemies with the `Enemy_*` functions of `src/main/enemy_1.c` (`Enemy_Route`, `Enemy_Chase`, `Enemy_Escape` and others). Episode III has no `Enemy_*` function. Enemies and people share one slot AI in `src/main/fieldAiSlots.c` and `src/main/slotBehaviours.c`, with 20 slots. A place script chooses a behaviour with the `enepc` native `setAlgoType`, one of thirteen behaviour types (wander, stand, guard, routes, an ellipse, follow, hide, talk to others and a default). The slot AI sees and hears the player, searches paths over the collision triangles with a breadth-first search, and shows a warning effect (`0x10064024`) when it notices the player. See [Field enemies and people](../game/field-enemies.md).

A battle still starts by touch, as in Episode II, but the touch is seen from the player's side. Every frame `playerEnemyContact` checks whether the player's record touches a display model of the enemy kind, and if so the field pushes `gameRequestContactBattle`, which fills the battle request. Scripts can also ask for a battle with the `runtime` natives `encount` and `encountBoss`, which set loop flag `0x10000`.

### Maps and collision

The collision test kept its name. `UnduCheck` (at `0x002AA490` in Episode III) takes the position and movement of one frame, walks from triangle to triangle over the map mesh, slides along walls and returns the height of the floor. Every walking actor owns a 48-byte collision object for it. Episode III has four `Undu*` functions, Episode II nine. The map is a `.map` file packed with the `Xc` coding `0x0401`, the collision is sorted into groups of types `0x100` to `0xF00`, and eight elevator records move parts of the map. Gravity is -9.8 divided by 465. The player walks at 5 units per second on foot and 25 in an E.S. See [Maps and collision](../game/maps-and-collision.md).

## 12. Menus and optional content

### The main menu

Both games open the main menu from the field and run it in a loop of its own while the field waits. Episode II had it in `src/main/menu_scene.c` with six cards (items, ethers, skills, tech, status and party) and a second row for the U.M.N. page, the quest screens and the options. Episode III has it in `src/main/mainMenu.c`. The menu has eleven pages and runs at 60 frames per second in a private pool of 1 MiB at `0x980000`. See [The main menu](../game/main-menu.md).

| Page | Episode III constant | Contents |
| --- | --- | --- |
| 0 | `MAIN_MENU_PAGE_MAIN` | the main list, money, play time |
| 1 | `MAIN_MENU_PAGE_ITEM` | items |
| 2 | `MAIN_MENU_PAGE_ETHER` | ethers |
| 3 | `MAIN_MENU_PAGE_SKILL_BOARD` | the skill board in 3D |
| 4 | `MAIN_MENU_PAGE_EQUIP` | equipment of characters and E.S. |
| 5 | `MAIN_MENU_PAGE_STATUS` | status lists |
| 6 | `MAIN_MENU_PAGE_ROSTER_ORDER` | party order and leader |
| 7 | `MAIN_MENU_PAGE_SEGMENT_FILE` | the Segment File |
| 8 | `MAIN_MENU_PAGE_DATABASE` | the Database |
| 9 | `MAIN_MENU_PAGE_OPTIONS` | the options |
| 10 | `MAIN_MENU_PAGE_PROMPT` | the prompt that leaves a temporary scene |

The constants of pages 7, 8 and 9 speak of sound, but the pages are the Segment File, the Database and the options. The skill board of Episode III is a page of its own, with node costs from 25 to 300 points.

### Optional content

The optional content of Episode II ran beside the story: the G.S. Campaign of 36 quests, 18 Segment Addresses and the debt of 10,000,000 G. Episode III keeps the Segment Addresses and adds a set of screens and a minigame.

| | Episode II | Episode III |
| --- | --- | --- |
| Segment Addresses | 18, opened with decoders | 15, listed on the Segment File screen with their state and prize |
| Shops | shop windows opened by the `talk` natives of a script | a shop screen with 25 lists `mnushopNN.shp`, money up to 99,999,999, selling at half price |
| Scene list | U.M.N. page with eight destinations | U.M.N. scene list with eight entries, places 1010 to 4010 |
| Content beside the story | G.S. Campaign of 36 quests, the debt of 10,000,000 G | the Database, the Data mode of the title, HaKox in `OV04` |

The Database is the new encyclopedia of the main menu. It has up to 30 banks and 512 entries, each with up to three tiers of text that unlock as the story advances, and a cleared game opens 393 of them.

The Database and the Segment File share one set of files, whose labels speak of sounds and voices although no sound plays there. Scripts reach them through three new owners, `seg`, `database` and `modelviewer`, and their flags travel in the save image. See [The Database and the Segment File](../game/database-and-segment-file.md).

The Data mode is the third entry of the title menu. It asks for a save, then offers the Memory Code (a replay of the cutscenes already seen in that save, in ten chapters, with a swimsuit mode after a clear), a model viewer with a free camera, and the narrated summaries of Episode I and Episode II. See [The Data mode and the Database viewers](../game/database-viewer.md).

HaKox is the puzzle minigame "HaKox!? Surrealistic Puzzle Action". Up to four characters walk by themselves over a board of 19 × 8 × 19 cells, and the player moves lifts so that they reach the goal. The overlay holds 102 boards, 21 characters and 100 stage pictures in BMP files, and new characters and board groups unlock when the story progress of the main game reaches 28, 102, 164, 256 and 284. The prizes include the second decoder and a Skill Upgrade. The board editor still names its developer path `host0:/home/xeno/vcd-f/x3u/mg1/`. Several of its geometry helpers are older than the game: 16 functions of `src/ov04/get.c`, among them `Get_MiddlePoint_Parabora`, `Get_Distance`, `Check_CrossingOver` and `CalcCrossPoint`, are identical to Episode II functions. See [HaKox](../game/minigames/hakox.md).

```mermaid
flowchart TB
    subgraph Two["Episode II optional content"]
        Q2["G.S. Campaign<br/>36 quests"]
        S2["18 Segment Addresses"]
        D2["debt of 10,000,000 G"]
        U2["U.M.N. page"]
    end
    subgraph Three["Episode III optional content"]
        S3["15 Segment Addresses<br/>Segment File screen"]
        DB3["Database<br/>512 entries"]
        SH3["Shops<br/>25 lists"]
        U3["U.M.N. scene list"]
        DM3["Data mode<br/>Memory Code, model viewer,<br/>narrated summaries"]
        H3["HaKox, OV04"]
    end
    S2 --> S3
    U2 --> U3
```

## 13. Save data

Both games write one image to the memory card as a plain copy and both make a JPEG thumbnail with the software codec of `src/main/xgl_jpeg.c`, whose 21 functions (`xglJpegEncode`, `xglJpegDecode`, `HuffmanEncode`, `StartOfScan` and the others) are identical in the two games. The image of Episode III is almost four times larger. It is saved in folders named `/BASLUS-21389Xeno3NN`, with save numbers 0 to 49 and 95 KB per save.

| | Episode II | Episode III |
| --- | --- | --- |
| Save image | `SaveData`, `0x5160` bytes (20,832) | `gSaveImage`, `0x130B0` bytes (78,000) |
| Bonus for the previous game | Episode I, `/BASLUS-20469Xeno` | Episode II, `/BASLUS-20892Xeno2` |
| What the bonus reads | six numbers from an Episode I save of `0x163B0` bytes | one byte, `0x50E6`, of a `0x163B0`-byte read |

The type of the Episode III image, `SaveImage`, and its variable `gSaveImage` are named after a small ring of recent items inside it. The structure is the whole saved game: options, thumbnail, party rosters, the shop rows, Segment File and Database flags, the state of the field (`StateSaveImage`, `0xA40` bytes) and the battle state (`SaveBattleState`, `0x1754` bytes). See [Save data](save-data.md).

### The Episode II bonus

Episode II looked for saves of Episode I when a new game started. Episode III does the same with Episode II. The search folders are stored in a copy of disc data: `/BISLPS-29002Xeno`, `/BISLPS-29005Xeno` and `/BISLPS-25353` (Japanese releases) and `/BASLUS-20892Xeno2` (the North American Episode II). The request starts at the last entry, so only Episode II saves are searched. For each save found, the code reads `0x163B0` bytes, which is the size of an Episode I save image, and tests byte `0x50E6`. In the `0x5160`-byte image of Episode II that byte is `mapFlag`, which is 1 when the save was made on the map at the end of the game, so the test finds a cleared game. When the player accepts the data, `gEpisodeTwoBonusFlag` (a flag whose name does not fit its role) is set, and the new game gives item `0x4D` of category 2. See [The Episode II bonus](save-data.md#the-episode-ii-bonus).

```mermaid
sequenceDiagram
    participant T as New game configuration
    participant MC as Memory card layer
    participant C as Card
    T->>MC: CHECK_OLD request
    MC->>C: list /BASLUS-20892Xeno2*
    C-->>MC: Episode II folders
    MC->>C: read 0x163B0 bytes of the save
    MC-->>T: data[0] = byte 0x50E6 is non-zero
    T->>T: player accepts, gEpisodeTwoBonusFlag = 1
    T->>T: new game gives item 0x4D of category 2
```

The JPEG codec carried over, and so did the memory card helpers `xglMcBuildPath`, `xglMcEasyLoad`, `xglMcEasySave` and `xglMcFindNearestSlot`, all identical. Place 7600 is a special case of Episode III: a game saved there loads in place 1440 instead.

## 14. Character battle and E.S. battle

### Where the battle runs

Episode II ran its battles in `OV01`, together with the script machine. A battle replaced the field's native registry with the battle set and linked the battle script with its `.sbl` library. Episode III runs its battles in `OV02`, which is also resident, and calls them from the driver `battleRequestRun` in main. The battle script, `bat\us\NAME.sb`, is linked against the registry the place built. See [Battle rules and flow](../game/battle.md) and [The battle engine](../game/battle-engine.md).

A character battle runs `battleSceneInit` (`0x00A85A88`), picks the enemy group with `formationPickEntry`, runs the frame loop `sceneStartSubsystem` and ends with `battleSceneTeardown`. When bit 1 of the thread flags is set, the driver runs an E.S. battle instead: `roboBattleStateReset` (`0x00A9FF88`), `roboBattleStartup`, `roboBattleMainLoop` and `battleShutdown`. Both paths end in the battle counters and the result screen of `src/main/battleResultScreen.c`, which is skipped when the party lost. The overlay's own entry `battleTestLoop`, which loops over battles and sets up its own memory, is reached only from the test module MatuzawaTest.

```mermaid
flowchart TD
    subgraph Two["Episode II"]
        F2["field place script"] -->|"battle request"| L2["resident OV01<br/>registers the battle set"]
        L2 --> S2["battle scene loop"]
        S2 --> R2["field set registered again"]
    end
    subgraph Three["Episode III"]
        F3["field contact or script"] --> D3["battleRequestRun<br/>in main"]
        D3 --> C3{"thread flag bit 1?"}
        C3 -->|"no"| B3["battleSceneInit<br/>sceneStartSubsystem<br/>battleSceneTeardown"]
        C3 -->|"yes"| E3["roboBattleStateReset<br/>roboBattleStartup<br/>roboBattleMainLoop<br/>battleShutdown"]
        B3 --> K3["battle counters<br/>result screen"]
        E3 --> K3
        K3 --> F3b["field resumes"]
    end
```

### The rules of a character battle

The two games share the names of the rule families and many single functions. Episode II had 88 `calc*` functions and 54 `unitCmd*` functions, Episode III has 32 and 26. The bodies of the small helpers `battleStackPush`, `battleStackPop`, `unitInit`, `unitCmdFinish`, `unitTblRemove` and `battleMapRecordCreate` and the slot and task runners (`battleTaskRunUpdate`, `battleMapRecordsUpdate` and their siblings) are identical in both games. The rules themselves changed.

| | Episode II | Episode III |
| --- | --- | --- |
| Overlay | `OV01` | `OV02` |
| Break | Break zones: the right order of zones breaks an enemy | a Break gauge per unit (`breakAmount` up to `maxBreak`). A broken unit loses its turns, is always hit and takes +25 critical score |
| Saved attacks and costs | Stock, 0 to 3, per character | commands paid with EP, Boost paid with Boost stock |
| Boost | a Boost gauge | two gauges, party and enemies, 3 stock plus bonuses and at most 9. The party's stock and progress are kept between battles |
| Enemy thinking | the battle script through `bat.thinkSet` | the battle script through `bat.thinkSet`, `thinkG` and `thinkDmgG`, with built-in rules in `unitThinkEnemy` |
| `bat` natives | 63 | 60 |
| Unit keys | E.S. at keys 11 to 15 | party 1 to 10, E.S. 13 to 16, enemies from 18 |

Episode II fought with E.S. inside the ordinary battle: E.S. were units with an energy value of 200 or 300 and two pilots. Episode III keeps E.S. stats in the character code, but its E.S. fights are a separate program.

### The E.S. battle

The E.S. battle of Episode III is a battle program of its own inside `OV02`, in the files named `robo*` (284 functions with that prefix). It has its own start-up, main loop, state machine, turn order and actor record, and it reuses the lower layers of the character battle: the unit table, the stat blocks, the status rows, the hit and damage arithmetic of `calc_hit.c`, the battle records and the script machine. Each E.S. has HP and EN, the energy that pays for its attacks and is refilled at the start of each turn. It can queue several attacks in one turn while its EN lasts, flies at one of several heights, and collects Anima points that open three levels of Anima Awakening at costs of 100, 200 and 300. Up to five enemies are on the field at once and up to nine in one battle. See [E.S. battles](../game/es-battle.md) and [E.S. battle commands](../game/es-battle-commands.md).

| | E.S. in Episode II | E.S. battle in Episode III |
| --- | --- | --- |
| Program | units of the ordinary battle | a separate program in `OV02`, `robo*` |
| Energy | `esEnergy`, cap 200 or 300 | EN, refilled each turn |
| Commands | E.S. specials in the battle menu | commands 0 to 23 (Charge, weapons, Anima 1 to 3, specials), a queue of 20 |
| Slots | keys 11 to 15, three used | 13 actor slots, 13 flow states, 35 actor states |
| Script interface | the `bat` natives | the `robo` owner, 31 natives |

### The battle screen and camera

Episode II kept its HUD objects (`menuStockObj`, `menuBoostObj`, `menuNumPut`) with the battle code and moved its camera through the `camera` natives of the script machine. In Episode III the battle screen is drawn by the main executable (`src/main/hudScene.c` and `src/main/hudSequence.c`, on `nj` planes), and the camera is directed by a table of 104 shots in `src/main/battleCamShot.c`, steered by the 11 natives of `bcam`. The face cut-ins come from `src/main/kaogura.c`. A test play logger can still write CSV files to `host0:/home/xeno3/work/testplaydata/`. See [The battle screen](../game/battle-hud.md) and [Cameras](../game/cameras.md).

## 15. Debug leftovers and developer names

Both executables keep the tools the programmers used and cut off the way in. Episode III holds a launcher of sixteen test scenes (`debugTestMenuMain`), a debug menu of nine pages that edits the save state, a battle test bench in `OV02` with twelve option menus, a heap viewer, a screen effect test program titled TEST MENU and a motion viewer that loads files from a development PC. No function calls the launcher or the debug menu. The debug text needs a font flag bit that `xglFontSetFlags` cannot set, and the host file functions `xglDebFile*` are stubs that print "Don't use" and stop the machine. A debug stage menu still prints "Compiled on Jul 12 2006 13:22:53". See [Debug tools](../game/debug-tools.md) and [The channel test program](../game/test-menu.md).

Two things in these files are live. The event player, `eventViewerRunEvent`, plays every cutscene of the game, and the screen position setup `monitorSetupRun` is used by the menus and the movie player. Episode II removed the in-game debug menu of Episode I. Episode III has a debug menu again in `src/main/debugMenus.c`, but its only caller is never called.

The names in the code changed with the team. No Episode III test function or data folder carries the programmer names of Episode II (`yajima`, `yosikawa`, `yamamoto`, `matumoto`, `simajiri`), and the effect files left `simajiri\` for `ef\`. One name stays: `iwase`, which Episode II had added to the list, is the busiest name of the Episode III test code.

| Name | Where it appears in Episode III |
| --- | --- |
| `iwase` | `host0:/home/xeno/work/iwase/` with the models of the Blend, Culling, Scis, Xst, Glow and Water scenes, also `iwase/EP3`, `iwase/xst_test` and `_prog/iwase` |
| `tetsuya` | `host0:/home/xeno/work/tetsuya/`, characters and maps of the screen effect test |
| Matuzawa | the test module MatuzawaTest, the only way to `battleTestLoop` |
| Nakajima | NAKAJIMA_TEST, the bench of the battle HUD |
| `zaku` | `_prog/zaku/cf`, Zaku, Gundam and Amuro models of the Gtest scenes |
| `xeno3` | `host0:/home/xeno3/work/testplaydata/`, battle test play logs |
| `vcd-f` | `host0:/home/xeno/vcd-f/x3u/mg1/`, the HaKox board editor |
| `EV_EP3` | `host0:/home/xeno/work/EV_EP3/VCD/` and `_particle`, the event item loader |

Episode III also keeps traces of Episode II data. `gCullingMapNameTable` lists 13 map names with the prefix `E2_`, and the test scenes name `E2_MOM04_EVA`, `E2_KML02` and `E2_SUI02`. The map loader `xcLoadTablesReset` adds the folders `mdl\map\cf\tst\` and `chk\` for test copies of the maps. The assert texts name the original source files with the ending `.euc.c`, as in Episode II.

## 16. What carried over unchanged

439 functions of Episode II with a length of at least eight instructions have a body equal to a function of Episode III. Most of them keep their name. The largest are the JPEG encoder `xglJpegEncode` (2,260 bytes), `StartOfScan` (1,332 bytes), `sefClipPolygon` (1,140 bytes) and the shadow routine `DrawZeldaShadowSub` (720 bytes). Counted over the whole program, about 1,442 functions of Episode III, or 19.8%, have a counterpart in Episode I or Episode II. The table lists the files of Episode III that hold the largest groups of identical functions.

| Area | File in Episode III | Identical functions | Examples |
| --- | --- | ---: | --- |
| Game math | `src/main/m_math.c` | 58 | `MMathCalcLookAtMatrix`, `MMathRotTransPers`, `MMathQuatToMatrix`, `MMathVectorInterpolation` |
| JPEG codec | `src/main/xgl_jpeg.c` | 21 | `xglJpegEncode`, `xglJpegDecode`, `HuffmanDecode`, `ConvertYUV2RGB` |
| Effect drawing and clipping | `src/main/sv_get_image_item.c` | 21 | `svDrawListEmit`, `svAnalyzeChunk`, `sefClipPolygon`, `svProjectVertex` |
| Effect geometry | `src/main/sefGeometry.c` | 18 | `sefRandf`, `sefBuildEffectMatrix`, `sefGetCameraPos` |
| Current matrix | `src/main/xgl_cur_matrix.c` | 17 | `xglCurMatrixMul`, `xglCurSetRotateX`, `xglCurMulScaleXYZ` |
| Geometry of HaKox | `src/ov04/get.c` | 16 | `Get_MiddlePoint_Parabora`, `Get_Distance3D`, `Check_CrossingOver`, `CalcCrossPoint` |
| `RgHeap` and the heap viewer | `src/main/heap_test.c` | 15 | `_MergeBlocks`, `ClearRgHeap`, `RgHeapDump_sub`, `heapWindowPaintMap` |
| Disc and clock | `src/main/xgl_cd.c` | 13 | `xglCdReset`, `xglCdCheckFile`, `xglCdReadCancel`, `xglClockUInt2DayTime` |
| Font commands | `src/main/xgl_font.c` | 12 | `xglFontCopyTextUnit`, `xglFontInlineCommand`, `xglFontCharToEuc` |
| Interrupts | `src/main/xgl_intc.c` | 12 | `xglIntcHandlerVblankStart`, `xglIntrInit`, `xglDmaEnable` |
| Quaternions | `src/main/TiPartsAnim.c` | 10 | `XrgQuaternionToMatrix`, `XrgQuaternionMultiply` |
| VU0 rotations | `src/main/vu0_rotate.c` | 9 | `vu0RotateCurrentXYZ`, `vu0SetRotationFromDirection` |
| DMA | `src/main/xgl_dma.c` | 8 | `xglDmaDirectNormal`, `xglDmaDirectSrcChain`, `xglDmaMFIFOKick` |
| Synopsis panels and captions | `src/main/game_movie.c` | 7 | `GameSynopsisDrawPanel`, `DrawImage`, `caption_nextline` |
| Memory card | `src/main/xgl_mc_request.c` | 6 | `xglMcBuildPath`, `xglMcEasyLoad`, `xglMcEasySave` |
| Shadows | `src/main/actorGroundShadow.c` | 6 | `DrawZeldaShadowSub`, `DrawDropShadowSubFront`, `ACT_DrawShadowBegin` |
| Wind and strips | `src/main/sdv.c` | 6 | `sdvWindAcquireSlot`, `sdvSetStripHeader` |
| Map triangles | `src/main/undulate.c` | 6 | `mapTriangleEdgePlanes`, `mapPointOutsideTriangle` |
| Water | `src/main/TiWatSim.c` | 4 | `tiWatSimDisturbAt`, `tiWatSimComputeNormals` |
| Battle tasks and slots | `src/ov02/battle_task.c`, `src/ov02/battleMapRecords.c`, `src/ov02/battle_slot.c` | 13 | `battleTaskRunUpdate`, `battleMapRecordClaim`, `battleCallbackSlotsRunDraw` |
| Script machine | `src/main/sb_vm.c` | 4 | `sbIsSbImage`, `sbThreadEnqueueByName`, `sbQueueGet` |

The pattern is the one Episode II showed against Episode I. Mathematics, hardware helpers, the JPEG codec and the disc layer barely changed, while the systems that make up the game itself (the script machine, the field, the sound and the battle rules) were rewritten around the old helpers. A few identical bodies have different names in the two trees: `xglMatrix2Quaternion` of Episode II is `XrgMatrixToQuaternion` of Episode III, `unduCheckAngle` is `Check_Angle` in the HaKox overlay, and the font commands `alpha` and `ax` of Episode II are `xglFontCmdAlpha` and `xglFontCmdAx`.

The next table counts the functions of each name family in the two games. A drop in a family means that the code was rewritten under other names or removed. A new family marks a new system.

| Family | Episode II | Episode III |
| --- | ---: | ---: |
| `xgl*` | 569 | 663 |
| `sef*` | 330 | 281 |
| `calc*` | 88 | 32 |
| `MMath*` | 73 | 77 |
| `nml*` | 55 | 47 |
| `unitCmd*` | 54 | 26 |
| `sdv*` | 54 | 50 |
| `Check*` | 20 | 6 |
| `HitCheck*` and `CrossCheck*` | 17 | 0 |
| `Enemy_*` | 14 | 0 |
| `Undu*` | 9 | 4 |
| `pxy*` | 143 | 169 |
| `XenoActor*` | 64 | 89 |
| `robo*` | 0 | 284 |

The `robo*` row is the E.S. battle, the largest new system of Episode III. The rows of `Enemy_*` and `HitCheck*` are the field code that the slot AI and the display model table replaced. `xgl*`, `MMath*`, `pxy*` and `XenoActor*` grew, which fits a game that kept its engine and added to it.
