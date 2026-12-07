# xgl, the system library

`xgl` is the engine's own system library. It sits between the game and Sony's
SDK, and every part of the game that touches the hardware goes through it. It
owns the end of a frame, the interrupt and DMA handlers, the two controller
ports and their rumble motors, the studios with their cameras, the light sets
that models are lit with, the occlusion volumes that hide models behind walls
and a large set of vector, matrix and geometry helpers. Other parts of the
library (file reads, memory cards, JPEG pictures, text, packets and movies)
are large enough to have pages of their own and are summarised here with a
link.

Most of its functions start with `xgl`. The code is in `src/main/xgl*.c` and in
a group of helper files with other names (`pad.c`, `vibration.c`,
`face_point.c` and others). The library is part of the main executable
`SLUS_213.89`, so it is always in memory, and the code of the three overlays
(`OV01` logo and title, `OV02` battle, `OV04` the minigame) calls it freely.

The game runs on one thread. The single call `xglSleep()` ends a frame: it
sends the picture, reads the controllers, serves the disc and moves the
cameras, then returns to the caller. The section
[The frame step](#the-frame-step) describes this call and its variants.

[← Back to the overview](../README.md)

## Source files

The first table lists the files described in depth on this page. All paths
are from the repository root.

| File | Contents | Section |
| --- | --- | --- |
| `src/main/control_entry.c` | `InitializeSystem`, the program loop over the title screen and `xglSleep()`, the end of a frame | [Start-up of the library](#start-up-of-the-library), [The frame step](#the-frame-step) |
| `src/main/padStatus.c` | The menu frame step `menuFrameStep`, the filtered pad state of the menu screens, the pulse counter, the draw callback list of the 2D screens, stepped values | [The menu frame step](#the-menu-frame-step), [The menu pad status](#the-menu-pad-status) |
| `src/main/xgl_intc.c` | The ten INTC handlers, the seven DMAC handlers, their registry and the VIF1 interval timer | [Interrupts](#interrupts) |
| `src/main/xgl_dma.c` | Direct DMA transfers on VIF0, VIF1 and GIF, DMA chain buffers, the memory FIFO | [DMA](#dma) |
| `src/main/xgl_pad.c` | `PadData[2]`, controller start-up, the per-port setup machine, reading and decoding, auto-repeat | [Controllers](#controllers) |
| `src/main/pad.c` | `padGetPortData` and two button tests. Its assert names the original file `pad.euc.c` | [Button test helpers](#button-test-helpers) |
| `src/main/padAnalog.c` | Two more button tests and `xglPadGetAnalog`, the left stick as floats | [Button test helpers](#button-test-helpers) |
| `src/main/padTests.c` | Four button tests on the pad record, under the name `FlagBlock` | [Button test helpers](#button-test-helpers) |
| `src/main/vibration.c` | The rumble sequencer `VibrationEngine` and its three request functions, `padGetRightStick` | [Vibration](#vibration) |
| `src/main/xgl_studio.c` | The four studios, their light blocks and their two cameras each, the per-frame camera update | [Studios](#studios) |
| `src/main/xgl_camera.c` | The camera record, the free and look-at camera modes on the controller, the pad override, the view, frustum and clip planes | [Cameras](#cameras) |
| `src/main/xglCameraProjection.c` | Loads the active camera into the current matrix and projects points to screen positions | [Projecting points with the active camera](#projecting-points-with-the-active-camera) |
| `src/main/xglStudioCamera.c` | The cached axes of camera 0 and offsets in the camera plane | [Offsets in the camera plane](#offsets-in-the-camera-plane) |
| `src/main/xgl_light.c` | The light set, the default lights, light packs, light shapes, the six strongest lights, debug outlines, `xglSin`, `xglCos`, `xglFRand` | [Lights](#lights) |
| `src/main/face_point.c` | Occlusion culling: culling volumes, the culling map of a stage, the occlusion test of the model library, three VU0 helpers | [Culling](#culling) |
| `src/main/xgl_2.c` | Vector and matrix functions, the VU0 matrix stack, quaternions, projection through a studio camera, memory copies, random numbers, `xglGeometryInit` | [Math helpers](#math-helpers) |
| `src/main/xgl_matrix_axes.c` | A matrix from three axes, a transpose, a read of the VU1 float registers | [Matrices from axes and VU1 register reads](#matrices-from-axes-and-vu1-register-reads) |
| `src/main/xgl_vu1_regs.c` | `xglAtan2Angle` and two more VU1 register reads | [Matrices from axes and VU1 register reads](#matrices-from-axes-and-vu1-register-reads) |
| `src/main/xglVectorAngles.c` | Aim angles from one point to another with limits, a range test, an ordering helper | [Aim angles](#aim-angles) |
| `src/main/xglPointSegment.c` | A rotated offset from a point, the projection of a point on a line, the nearest point of a segment | [Points and segments](#points-and-segments) |
| `src/main/segmentPick.c` | A sphere against a list of segments, and two searches over point lists | [Points and segments](#points-and-segments) |

The other `xgl` files have their full description on another page. They are
summarised in [Other parts of xgl](#other-parts-of-xgl).

| File | Contents | Page |
| --- | --- | --- |
| `src/main/xgl_render.c`, `src/main/Packet.c`, `src/main/xglDirectQueueRecords.c` | Frame buffers, the render step, frame pacing, the double-buffered packet | [rendering.md](../architecture/rendering.md) |
| `src/main/xgl_cd.c`, `src/main/xglCdReadQueue.c`, `src/main/xglCdReadRing.c` | File lookup and reads, the read queue, archives, overlays, IOP modules | [files-and-resources.md](../architecture/files-and-resources.md) |
| `src/main/xgl_mc_request.c`, `src/main/xgl_jpeg.c`, `src/main/optionsSceneReturn.c` | Memory cards, the JPEG codec, the clock and the play time | [save-data.md](../architecture/save-data.md) |
| `src/main/xgl_font.c` and the `xglFont*.c` files | Text printing | [fonts-and-text.md](fonts-and-text.md) |
| `src/main/xgl_1.c`, `src/main/eventClusterRecords.c` | The IPU movie decoder and the block stream of the event player | [cutscenes.md](../scripting/cutscenes.md) |
| `src/main/xgl_cur_matrix.c` | The current matrix held in VU0 registers | [math.md](math.md) |

## How the parts fit together

Game code never talks to the GS, the controller ports or the DMA controller
directly. It writes into buffers and records that belong to `xgl` and the
libraries next to it: the current VIF1 packet, the text queue, the read
queue, the cameras of the studios, the vibration timers. Then it calls
`xglSleep()`. That call empties what was queued, in a fixed order, and comes
back when the next frame may start.

The controller state flows the other way. `xglPadRead()` runs at the end of the
render part of `xglSleep()` and fills `PadData[2]`. Everything that reacts to
buttons reads these two records during the next frame: the game loops, the
menus through a filtered copy, the debug cameras of the studios and the
script natives `padRead` and `analogRead`.

The 3D side is organised around **studios**. A studio holds a light block and
two cameras. The cameras turn a position, a rotation and a lens into the view
matrix, the screen mapping and the clip planes that the model library
([pxy.md](pxy.md)) draws with. The model library tests each model against the clip
planes of the active camera of each of the four studios whose camera it has
enabled (`pxyCameraEnabled`) and, when a stage has culling volumes, against the
occlusion volumes of [Culling](#culling). The lights of a model come from a
**light set**, a fixed block of six directional lights, two ambient colours
and three point lights.

The diagram below shows the producers on the left, the `xgl` records in the
middle and the hardware on the right.

```mermaid
flowchart LR
    subgraph GAME["Game code, one thread"]
        G1["models, effects,<br/>2D screens"]
        G2["camera settings"]
        G3["vibration requests"]
        G4["button tests"]
    end
    G1 --> PK["current VIF1 packet<br/>Packet.c"]
    G2 --> ST["studios and cameras<br/>xgl_studio.c, xgl_camera.c"]
    G3 --> VB["vibration timers<br/>vibration.c"]
    subgraph SLEEP["xglSleep()"]
        R["xglRenderFrame"]
        C["xglCdControlThread"]
        S["xglStudioUpdate"]
    end
    PK --> R
    R -->|"DMA channel 1"| GS[("VIF1, VU1, GS")]
    R -->|"xglPadRead"| PADS[("controller ports")]
    PADS --> PD["PadData[2]<br/>xgl_pad.c"]
    PD --> G4
    VB -->|"actuator bytes"| PD
    C --> DISC[("disc")]
    ST --> S
    S -->|"view matrices,<br/>clip planes"| G1
```

Because there is only one thread, none of these records needs a lock. A
producer and its consumer never run at the same moment. The interrupt
handlers are the only code that runs asynchronously, and they touch nothing
but a few counters and flags.

## Start-up of the library

File: `src/main/control_entry.c`

The program entry `gameBootAndScreenLoop(argc, argv)` stores `argc` and `argv`
in `mainParamArgc` and `mainParamArgv`, shows the boot display and calls
`InitializeSystem()`. The boot display, the logos and the title loop are
described on [title-and-boot.md](../game/title-and-boot.md). This section
lists what `InitializeSystem` does for the library, in its order.

The IOP is first rebooted with the image named in `iopRebootImagePath`,
`cdrom0:\IOP\IOPRP300.IMG;1`. `sceSifRebootIop` and `sceSifSyncIop` are called in
loops until they succeed. After the reboot the SIF services are started
again, the CD library is set to DVD media (`sceCdMmode(2)`) and the file
system is reset. Then eight IOP modules are loaded with
`xglCdSifLoadModule(name, args)`, and the sound driver's IOP side is started
between them:

| Order | Call | Arguments |
| --- | --- | --- |
| 1 | `sio2man` | none |
| 2 | `mcman` | none |
| 3 | `mcserv` | none |
| 4 | `padman` | none |
| 5 | `libsd` | none |
| 6 | `sdrdrv` | none |
| 7 | `soundIopDriverStart()`, `soundIopParam(1, 0x8000, 0)` | sound driver set-up |
| 8 | `cri_adxi` | `sdinit=0` and `spucore=2` |
| 9 | `sndfi` | none |
| 10 | `iopsub` | none |

The modules are described on
[runtime-libraries.md](../architecture/runtime-libraries.md) and the sound
side on [audio.md](../architecture/audio.md). The library then starts its
subsystems:

| Step | Call | What it starts |
| --- | --- | --- |
| 1 | `xglCdInitial()` | The disc drive and the archive tables ([files-and-resources.md](../architecture/files-and-resources.md)) |
| 2 | `soundDriverSetup()` | The sound driver client ([audio.md](../architecture/audio.md)) |
| 3 | `xglPadInitial()` | Both controller ports ([Controllers](#controllers)) |
| 4 | `xglMcInitial()` | The memory card library ([save-data.md](../architecture/save-data.md)) |
| 5 | `xglDmaInitial()` | Nothing: the function is empty |
| 6 | `xglIntrInit()` | The interrupt and DMA handlers ([Interrupts](#interrupts)) |
| 7 | `iopSubBindRpcServer()` | The RPC link to the `iopsub` module |
| 8 | `xglGeometryInit()` | Random seeds and the resident VU0 microprogram ([Math helpers](#math-helpers)) |
| 9 | `xglPacketInitDoubleBuffer(0xB00000, 0x180000, 50.0f)` | The two packet buffers ([rendering.md](../architecture/rendering.md)) |
| 10 | `xglRenderInit()` | GS state, frame pacing, the VIF1 interrupt |
| 11 | `xglFontInitial()` | Text printing ([fonts-and-text.md](fonts-and-text.md)) |
| 12 | `moviePlayerSetSize()` | The movie player's picture size ([cutscenes.md](../scripting/cutscenes.md)) |
| 13 | `systemStateInit()` | Two text buffers in the scratchpad, then resets of the scene, the new game state and the memory card options |

`systemStateInit` (`src/main/padStatus.c`) points `gFontEscapeBuffer` at
`0x70000000` and `gFontNumberBuffer` at `0x70000100`, the start of the EE
scratchpad. It then calls `systemMessageTableDisable`, `sceneReset`, `newGameStateReset`
and `xglMcOptionsReset`.

Back in `gameBootAndScreenLoop`, `xglCdOpenDevice()` opens the CRI file device
`CDV:DVD-ROM` with `ADXF_Open` and `xglRenderScaledBegin()` puts the renderer in the scaled display mode and
starts the movie player. Then the loop calls `xglRenderFrame()`,
`xglCdControlThread()`, `xglStudioInit()` and `xglStudioUpdate()` once each.
These are the parts of `xglSleep()` called by hand for the very first frame,
with the full studio reset in the middle. The master sound bank is loaded
with `seLoadMasterBank()`, overlay 1 is loaded and the logos run.

```mermaid
flowchart TB
    A["gameBootAndScreenLoop"] --> B["BootDisplay"]
    B --> C["InitializeSystem"]
    C --> C1["reboot the IOP with IOPRP300.IMG"]
    C1 --> C2["IOP modules and sound driver start"]
    C2 --> C3["xglCdInitial, soundDriverSetup,<br/>xglPadInitial, xglMcInitial"]
    C3 --> C4["xglDmaInitial, xglIntrInit,<br/>iopSubBindRpcServer, xglGeometryInit"]
    C4 --> C5["xglPacketInitDoubleBuffer, xglRenderInit,<br/>xglFontInitial, moviePlayerSetSize,<br/>systemStateInit"]
    C5 --> D["xglCdOpenDevice, xglRenderScaledBegin"]
    D --> E["first frame by hand:<br/>xglRenderFrame, xglCdControlThread,<br/>xglStudioInit, xglStudioUpdate"]
    E --> F["seLoadMasterBank<br/>xglCdLoadOverlay(1), LogoFirst"]
    F --> G["title loop"]
```

The title loop loads overlay 1 and calls `Title()`. `Title` returns a packed
word: the low 24 bits are the address of the chosen screen and the top byte
is the number of the overlay that holds it. A result of 0, the address of
`Title` itself or an overlay number of 1 runs the title again. Any other
result loads the named overlay with `xglCdLoadOverlay` and calls the screen.
When the screen returns, the loop starts over.

## The frame step

Files: `src/main/control_entry.c`, `src/main/xgl_render.c`, `src/main/xgl_cd.c`,
`src/main/xgl_studio.c`

Every loop of the game that shows something ends its frame with the same
call. `xglSleep()` is three lines long:

```c
void xglSleep(void)
{
    xglRenderFrame();
    xglCdControlThread();
    xglStudioUpdate();
}
```

The name describes what the call means to its caller: the caller's code
stops, the frame is shown, and the caller resumes one frame later with fresh
controller data. There is no second thread to switch to. All the waiting
happens inside `xglRenderFrame`, which returns only when the picture of the
frame has been handed to the GS and the display is due to flip. Outside
`src/main/control_entry.c` the source calls `xglSleep()` on 129 lines in 39
files: the field loop, every menu, the save and load screens, the event and
movie players, the battle overlay, the minigame and the debug programs.

### The render step

`xglRenderFrame()` is `xglRenderMove()`, then `soundApplySettings()`, then
`xglPadRead()`. The render part is described in full on
[rendering.md](../architecture/rendering.md). This page needs its order,
because it decides what a game loop sees after `xglSleep()` returns.

1. The VIF1 packet of the frame is closed. `pxyVif1EmptyPacketStart` opens the
   last part of the packet, the 3D effect records are drawn
   (`sefDrawEffectRecords3D`), `pxyFlush` ends the model pass, the glow
   callback runs, and `xglRenderFinalPacket` calls the 21 final packet
   callbacks. Then the dirty model state is consumed, the queued text is
   turned into packets (`xglFontUpdateState`) and the global fade is drawn.
2. In the scan-line mode 2 the movie texture is sent first.
3. The fade packet is sent, the empty packet is restarted and `xglPacketMove`
   swaps the two packet buffers. `xglRenderSyncWait` then waits for the GS.
4. The frame counters `xglRenderMoveCount` and `LoopCount` are increased and the
   graphics state is reset with `xglRenderResetGraph(1, 0, 0, 0)`.
5. The display and draw buffers are swapped, unless the picture is held.
6. The scaled display mode switch is applied and the draw and display environments
   are updated.
7. The clear packet of the next frame is sent on the GIF channel with
   `xglDmaDirectNormal(2, ...)` and the new packet is started.
8. `skipped_frame_count` is set to half the vertical blanks counted since
   the last frame minus one, never below zero, and the pending model work is
   reset.

The frame rate is set by `gVsyncsPerFrame`, the number of vertical blanks one
frame lasts. `xglRenderInit` sets it to 2, so the game runs at 30 frames per
second on an NTSC display. A few screens change it. The movie player of
`src/main/game_movie.c` sets 1 during playback and 2 afterwards, the
narration screen of `NarrEv` sets 1, the event viewer sets 4 or 2 and the
decode viewer sets 1 or 2.

The wait is driven by the vertical blank callback
`xglRenderVSyncCallback`. On every vertical blank it increases
`gVsyncsSinceFlip` and `vsync_tick_count` of `gRenderStateBlock`. When the frame is
due and the GIF or VIF1 is still busy (`GIF_STAT & 0xC00` or `VIF1_STAT & 3`),
it sets `path_busy_flag`. Then it calls `ADXM_ExecVint(0)`, the vertical blank
service of the CRI ADX library. `xglRenderSyncWait` polls
`sceGsSyncPath(1, 0)` up to 128 times and lets the Sofdec movie server
(`mwPlyExecServer`) work between polls. It stops when the drawing path is
idle and the frame's number of vertical blanks has passed. When the path is
still busy afterwards, it resets the DMA controller, the drawing path and
the GS, so a frame that hangs the GS does not freeze the game.

At the end of the render part `xglPadRead()` reads both controller ports.
This order means the buttons a game loop tests were read at the end of the
previous frame, as late as possible before the loop runs.

### The disc step

`xglCdControlThread()` is one step of the disc service. It counts down
the clock refresh delay `xglClockRefreshCountdown`. It counts down
`queuedReadDelay` and starts the next queued read
(`xglCdStartQueuedRead`) when the delay reaches zero. While an
asynchronous read is in progress (state `CD_STATE_ASYNC_READ`) it serves the
read with `xglCdServiceRead`. An unknown state is put back to idle. Last it
clears `xglCdServiceActive`. The reads themselves, the queue and the
archives are described on
[files-and-resources.md](../architecture/files-and-resources.md).

Because the disc is served once per frame, a read started by the game
progresses only while the game keeps calling `xglSleep()`. Loading screens
therefore loop on `xglSleep()` until the read reports that it has ended.

### The studio step

`xglStudioUpdate()` moves the cameras: unless `gStudioEntrySkip` is set it
makes the selected studio current and calls `xglStudioMove()`, which updates
every active camera of every studio. This is where the debug cameras read
the controller and where the view matrices for the next frame are computed.
[Studios](#studios) describes it. `src/main/game_movie.c` sets
`gStudioEntrySkip` to 1 while a movie plays, so the cameras stand still
during a movie.

The diagram shows one frame of a game loop and the order of the calls.

```mermaid
sequenceDiagram
    participant L as game loop
    participant S as xglSleep
    participant R as xglRenderFrame
    participant V as VSync handler
    participant C as xglCdControlThread
    participant T as xglStudioUpdate
    L->>L: game logic, models, text, effects
    L->>S: xglSleep()
    S->>R: xglRenderMove()
    R->>R: close packet, final callbacks, text, fade
    R->>R: xglPacketMove, xglRenderSyncWait
    V-->>R: gVsyncsSinceFlip reaches gVsyncsPerFrame
    R->>R: swap buffers, send clear packet
    R->>R: soundApplySettings()
    R->>R: xglPadRead() fills PadData
    S->>C: one disc step
    S->>T: move the studio cameras
    S-->>L: return, next frame starts
```

### Loops around the frame step

Most loops do more than call `xglSleep()`. The field loop
`gameLoopSceneUpdate` in `src/main/gameLoop.c` starts every frame with
`VibrationEngine()` ([Vibration](#vibration)) and then reads the active
camera of the studio to place the aim point. The menu screens use a wider
step, described in the next section. The rule is the same everywhere: one
call of `xglSleep()` per frame, with the game's own updates before and after
it.

## The menu frame step

File: `src/main/padStatus.c`

The 2D screens (the main menu, the save screen, the shop screens, the
loading screen, the stream player and the battle result screen) share a set of
helpers that sit on top of `xglSleep()`. They are in
`src/main/padStatus.c`: the menu frame step `menuFrameStep`, a filtered
copy of the first controller (`menuPadStatusGet`) and a pulse counter for
blinking cursors (`menuPulseFastGet`).

`menuFrameStep()` is the menu frame step:

1. `pxySetFieldMode(1)` switches on a scan mode of the model library.
2. `xglSleep()` ends the frame.
3. `VibrationEngine()` advances the rumble motors.
4. `padStatusSampleGroups()` copies the controller state into the menu
   pad status.
5. The pulse counter advances by one.

It is called from 18 places in 6 files: `src/main/controllerScreen.c`,
`src/main/mainMenu.c` (the main menu), `src/main/shopScreen.c` (the
shop screens), `src/main/saveScreen.c` (the save screen),
`src/main/battleResultScreen.c` and `src/main/sceneList.c`.

### The pulse counter

`gMenuPulseCounter` is a 16-bit frame counter of the menu screens. Each step
adds one and computes three bytes from it:

| Byte | Reader | Formula | Period |
| --- | --- | --- | --- |
| `gMenuPulseFast` | `menuPulseFastGet()` | `sin((n & 0x3F) * pi / 32) * 64 + 64` | 64 steps |
| `gMenuPulseMid` | `menuPulseMidGet()` | `sin((n & 0x7F) * pi / 64) * 64 + 64` | 128 steps |
| `gMenuPulseSlow` | `menuPulseSlowGet()` | `sin((n & 0xFF) * pi / 128) * 64 + 64` | 256 steps |

Each byte swings between 0 and 128, a full sine wave per period. 128 is the
full alpha value of the GS, so the screens use these bytes directly as the
alpha or brightness of a blinking cursor or a pulsing highlight. The three
periods give a fast, a medium and a slow pulse. Their readers are the menu
and shop windows, the battle roster, the save screen, the decode screen and
the stream player. `menuPulseAdvance()` makes one step without the frame
step, and `menuPulseCounterSet` and `menuPulseCounterGet` set and read the
counter. The decode screen of `src/main/dataMode.c` uses them to run the
pulse on its own.

### The completion list

The 2D screens draw through a list of callbacks. `menuDrawListAdd(f)`
appends `f` to `gMenuDrawList`, a null-terminated array of six entries,
and a null argument empties the list. `menuDrawListRun()` calls every
entry in order, empties the list and calls `xglFontFlush()`, so the text
queued by the callbacks is drawn on top of them.

`menuDrawListInit()` prepares a screen. It resets the completion flags,
clears the menu pad status (`padStatusMasksClear`), sets the pulse counter to
zero and stores `menuDrawListRun` in `gGameLoopCallbacks[0]`. That
variable is not a separate array. Its address, `0x004C83D4`, is
`gRenderStateBlock` plus `0x44`, which is slot 10 of the 21 final packet
callbacks that `xglRenderFinalPacket` calls when it closes a frame. So the
completion list runs inside `xglSleep()`, at the end of the packet, with
the 3D scene already drawn.

`menuTransitionBegin(frames)` and `menuTransitionEnd()` work on the same
block. The first sends the pair `(frames, 1)` with `filterCrossFadeStart` and
exchanges the words at `gRenderStateBlock + 0x38` and `+ 0x44`, which are
final callback slots 7 and 10. It runs once until `menuTransitionEnd` exchanges
them back. The effect is that the completion list moves to an earlier slot,
below whatever the other slot draws. Its callers pass 5, or 30 when a screen
is left by an abort. The command `0x0A` with the pair `(frames, mode)` is
also sent by the scene end code of `src/main/gameScene.c` with `(30, 1)` and by
the camera curves of `src/main/cameraBlend.c`. It starts the CROSS FADE filter
(`filterCrossFadeDraw`) on fixed slot 1: `frames` is its length and `mode` its
capture layout, so the picture from before the change fades out over the new
one in that many frames. The screen commands are described on
[screen-effects.md](screen-effects.md).

The diagram shows where the menu helpers sit around the frame step.

```mermaid
flowchart TB
    M["menu screen loop"] --> CB["menuDrawListInit<br/>slot 10 = menuDrawListRun"]
    CB --> LOOP["each frame"]
    LOOP --> ADD["menuDrawListAdd<br/>window and cursor draws"]
    ADD --> SBF["menuFrameStep"]
    SBF --> SL["xglSleep()"]
    SL --> FIN["xglRenderFinalPacket"]
    FIN --> RUN["slot 10: menuDrawListRun<br/>then xglFontFlush"]
    SBF --> VE["VibrationEngine"]
    SBF --> PS["padStatusSampleGroups<br/>gPadStatus"]
    SBF --> PU["pulse counter<br/>three 0..128 waves"]
    PS --> LOOP
    PU --> LOOP
```

### Stepped values

`SteppedValue` is a pair of a current and a target level used for fades
of menu elements. `setSteppedValue(stepped, level, target)` sets both and
`setSteppedTarget` changes the target. `stepValueTowardTarget(stepped)`
moves the level toward the target by `gVsyncsPerFrame * 16` and stops on the
target. The step depends on the frame length, so a fade takes the same time
at 30 and at 60 frames per second.

## Interrupts

File: `src/main/xgl_intc.c`

The EE has two interrupt sources the game uses: the interrupt controller
(INTC) for the GS, the vertical blank, the vector units, the IPU and the
timers, and the DMA controller (DMAC) for the end of a transfer on a
channel. `xgl_intc.c` installs one handler for each cause it knows and
keeps a small record for each.

`XglIntrRecord` (`include/main/xgl_intc.h`) is four words:

| Offset | Field | Meaning |
| --- | --- | --- |
| `+0x0` | `handle` | The handler id returned by the kernel when the handler was added |
| `+0x4` | `eventCount` | Number of interrupts seen since start-up |
| `+0x8` | `id` | The INTC cause or DMAC channel, -1 for the end of the table |
| `+0xC` | `handler` | The handler function |

There are two tables of these records:

| Table | Entries | Causes or channels, in order |
| --- | --- | --- |
| `xglIntcRecords[12]` | 11 and an end marker | 0 GS, 2 vertical blank start, 3 vertical blank end, 4 VIF0, 5 VIF1, 6 VU0, 7 VU1, 8 IPU, 9 timer 0, 10 timer 1, then GS (cause 0) a second time |
| `xglDmaRecords[8]` | 7 and an end marker | 0 VIF0, 1 VIF1, 2 GIF, 3 from IPU, 4 to IPU, 8 from scratchpad, 9 to scratchpad |

Two maps translate a cause number into a table slot:
`XGL_INTC_CAUSES` has 11 entries and `XGL_DMAC_CHANNELS` 16, both filled
with -1 for causes that have no record. `xglIntrInit()` walks both tables
up to the end marker, adds each handler with the kernel's `AddIntcHandler`
or `AddDmacHandler`, writes the slot into the map and clears the counter
and the timer variables. `xglIntrRemoveHandlers()` does the opposite, removes
every handler and disables its cause or channel. It has no caller.

Every handler is a few instructions long: it increases the `eventCount` of
its record, then ends with `sync` and `ei`, the standard end of an EE
interrupt handler. A handler does no other work, so the counters are the
only result of most interrupts.

| Function | Effect |
| --- | --- |
| `xglIntcEnable(cause)`, `xglIntcDisable(cause)` | Enable or disable an INTC cause that has a record |
| `xglIntcGetEventCount(cause)` | The number of interrupts of a cause |
| `xglDmaEnable(channel)`, `xglDmaDisable(channel)` | Enable or disable the end interrupt of a DMA channel |
| `xglDmaGetEventCount(channel)` | The number of end interrupts of a channel |

In the game only one of these is called. `xglIntcEnable(5)` enables the
VIF1 interrupt, in `xglRenderInit` and in a second place of
`src/main/xgl_render.c`. The counters, the DMA enable functions and the
event count queries have no caller. The vertical blank callback of the
renderer is installed with `sceGsSyncVCallback`, separately from these
tables.

### The VIF1 interval timer

The VIF1 handler does more than count. A VIF1 interrupt is raised by a
`VIFcode` with its interrupt bit set, so the drawing packet can mark a point
in its own stream. The handler reads the count of timer 1 at
`0x10000800`. If no interval is open, it stores the count in
`intrTimerStart` and sets `intrTimerActive`. If one is open, it adds the
difference to `intrTimerAccum` and closes the interval. Then it writes `8`
(the STC bit) to `VIF1_FBRST` at `0x10003C10`, which clears the stall that
the interrupt code put the VIF1 in, and the transfer continues.

Two marks in a packet therefore measure the time the VIF1 spends between
them, a profiling tool for the drawing code. `intrTimerReset()` clears the
sum and `intrTimerGetAccum()` returns it. Neither has a caller, so the
measurements are taken but never read.

The diagram shows a VIF1 mark from the packet to the handler.

```mermaid
sequenceDiagram
    participant P as VIF1 packet
    participant V as VIF1
    participant H as VIF1 handler
    participant T as timer 1
    P->>V: VIFcode with the interrupt bit
    V->>V: stall
    V->>H: INTC cause 5
    H->>H: eventCount++
    H->>T: read T1_COUNT
    alt no interval open
        H->>H: intrTimerStart = count, intrTimerActive = 1
    else interval open
        H->>H: intrTimerAccum += count - intrTimerStart
    end
    H->>V: VIF1_FBRST = STC
    V->>P: transfer continues
```

## DMA

File: `src/main/xgl_dma.c`

The DMA controller moves data between main memory, the scratchpad and the
units of the EE without the CPU. `xgl_dma.c` holds the few functions the
game uses to start transfers itself. Most packets of a frame are sent by the
packet code of [rendering.md](../architecture/rendering.md), which calls
into this file.

`tbl[12]` lists the register base of each channel:

| Index | Address | Channel |
| --- | --- | --- |
| 0 | `0x10008000` | VIF0 |
| 1 | `0x10009000` | VIF1 |
| 2 | `0x1000A000` | GIF |
| 3 | `0x1000B000` | from IPU |
| 4 | `0x1000B400` | to IPU |
| 5 | `0x1000C000` | SIF0 |
| 6 | `0x1000C400` | SIF1 |
| 7 | `0x1000C800` | SIF2 |
| 8 | `0x1000D000` | from scratchpad |
| 9 | `0x1000D400` | to scratchpad |
| 10, 11 | 0 | unused |

### Direct transfers

`xglDmaDirectNormal(channel, address, qwc)` sends `qwc` quadwords from
`address` in normal mode. `xglDmaDirectSrcChain(channel, address)` starts a
source chain at `address`, where each DMA tag in memory tells the
controller what to send next. Both accept only the channels below 3, that is
VIF0, VIF1 and GIF, and do nothing for the others. Both work in the same
steps:

1. Wait while the STR bit of the channel's `CHCR` is set, so a running
   transfer is never overwritten.
2. Write the count: `qwc` for a normal transfer, 0 for a chain.
3. Convert a scratchpad address. An address of the form `0x7000xxxx`
   becomes `(address & 0x3FFF) + 0x80000000`, the offset with the scratchpad
   flag in bit 31, which is how the DMAC addresses the scratchpad.
4. Write the address to `MADR` for a normal transfer or to `TADR` for a
   chain.
5. Clear the channel's bit in `D_STAT` by writing `1 << channel`.
6. Write `CHCR` with STR, TTE and DIR set, plus the chain mode bit for a
   source chain. TTE makes the controller pass the tags to the unit, which is
   what VIF packets expect.

`xglDmaDirectNormal(2, ...)` sends GIF packets that need no VIF: the
clear and fade packets of the renderer (five calls in
`src/main/xgl_render.c`), the event viewer and the save screen.
`xglDmaDirectSrcChain` starts the packet chain of a frame on VIF1
(`src/main/Packet.c`), the resident VU0 microprogram on VIF0
(`xglGeometryInit` in `src/main/xgl_2.c`) and a chain of the movie decoder
(`src/main/xgl_1.c`).

### Chain buffers

`XglDmaBuffer` is a builder for a source chain in memory. It has two words,
`chainStart` and `writeCursor`. Each function appends one DMA tag at the
cursor:

| Function | Tag | Effect |
| --- | --- | --- |
| `xglDmaBufferReset` | none | The cursor goes back to the start |
| `xglDmaBufferCnt` | `0x10000000 + qwc` (cnt) | The data follows the tag and is copied into the buffer |
| `xglDmaBufferRef` | `0x30000000` (ref) | The tag points to data elsewhere in memory |
| `xglDmaBufferCall` | `0x50000000` (call) | The tag calls another chain, which returns with a ret tag |
| `xglDmaBufferRequest` | `0x70000000` (end) | Closes the chain, writes the data cache back with `FlushCache(0)`, starts it with `xglDmaDirectSrcChain` and rewinds the cursor |

None of the buffer functions has a caller in the game. The packet code of
the renderer builds its chains on its own.

### The memory FIFO

The DMAC can run a ring buffer in main memory between the scratchpad and the GIF
or VIF1. The producer copies blocks from the scratchpad into the ring with
channel 8, and the drain channel reads from the ring as data arrives. `xgl_dma.c` has three
functions for this mode:

1. `xglDmaMFIFOSetup(ring, size, channel)` sets the drain mode to 3 (GIF) in
   `D_CTRL`, writes the ring base to `RBOR` and the size minus 16 to `RBSR`.
   It points both the `MADR` of channel 8 and the tag address of the drain
   channel (0 to 2) at the ring start and starts the drain channel in chain
   mode with an empty count.
2. `xglDmaMFIFOKick(scratchpadAddress, qwc)` waits until channel 8 is idle,
   sets its scratchpad address and count, waits until the ring has more free
   bytes than the block (the distance from the drain's tag address to the
   write address of channel 8, modulo the ring size) and starts channel 8. It
   returns the free bytes.
3. `xglDmaMFIFOLeave()` waits for the GS path with `sceGsSyncPath(0, 0)`,
   sets the drain mode back to 0 and waits until channel 8 and the drain
   channel have stopped.

None of the three has a caller. The renderer sends its packets through the
double buffer, never through the memory FIFO. `xglDmaInitial()`, called at
start-up, is empty.

The diagram shows the channels the game uses and who starts them.

```mermaid
flowchart LR
    G["xglGeometryInit"] -->|"source chain, ch 0"| VIF0[("VIF0 / VU0")]
    P["Packet.c<br/>frame chain"] -->|"source chain, ch 1"| VIF1[("VIF1 / VU1")]
    M["xgl_1.c<br/>movie decoder"] -->|"source chain"| DM[("DMAC")]
    RC["xgl_render.c<br/>clear and fade packets"] -->|"normal, ch 2"| GIF[("GIF / GS")]
    EV["EventViewer.c,<br/>saveScreen.c"] -->|"normal, ch 2"| GIF
    VIF1 --> GIF
```

The movie decoder in `src/main/xgl_1.c` drives the IPU channels 3 and 4
with its own register writes, which are described on
[cutscenes.md](../scripting/cutscenes.md).

## Controllers

Files: `src/main/xgl_pad.c`, `include/main/xgl_pad.h`

The controller code reads the two controller ports once per frame and keeps
everything about them in `PadData[2]`, an array of two `PadRecord`s of
`0x80` bytes at `0x004B3470`. Every part of the game that reacts to
buttons reads this array, either directly or through the small helpers of
the next sections. Port 0 is the player's controller. Port 1 is read the
same way and is used by the debug cameras.

### The pad record

`PadRecord` holds the raw packet of the controller, the state of the set-up,
the decoded buttons in three views, the analog values and the settings of
the port.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `u8[0x20]` | `packet` | The raw reply of the controller from `scePadRead`. Byte 0 is 0 on success, byte 1 holds the type in its high nibble and the length in its low nibble, bytes 2 and 3 the buttons (active low) |
| `+0x20` | `u8` | `mode` | Byte 1 of the last packet, the type and length of the reply |
| `+0x21` | `u8` | `actuatorCount` | Number of vibration motors, 0 for a controller without motors |
| `+0x22` | `u16` | `modeId` | The extended controller id from `scePadInfoMode` |
| `+0x24` | `u8[2]` | | Unused. Apart from the clear of the whole record in `xglPadInitial`, no code reads or writes these bytes |
| `+0x26` | `u8` | `connectionState` | The port state of this frame (see below) |
| `+0x27` | `u8` | `setupState` | The step of the set-up machine |
| `+0x28` | `u16` | `held` | Buttons held |
| `+0x2A` | `u16` | `pressed` | Buttons pressed this frame |
| `+0x2C` | `u16` | `repeated` | Buttons pressed this frame or repeated by the auto-repeat |
| `+0x2E` | `u16` | `released` | Buttons released this frame |
| `+0x30` | `u16` | `directionHeld` | Buttons held, with the left stick added as the d-pad |
| `+0x32` | `u16` | `directionPressed` | The same, pressed this frame |
| `+0x34` | `u16` | `directionRepeated` | The same, pressed or repeated |
| `+0x36` | `u16` | `directionReleased` | The same, released |
| `+0x38` | `s8[4]` | `position` | The two sticks as signed values around 0: right x, right y, left x, left y. Other controller types use it for a pointer |
| `+0x3C` | `s16` | `horizontalPressure` | D-pad pressure, right minus left |
| `+0x3E` | `s16` | `verticalPressure` | D-pad pressure, down minus up |
| `+0x40` | `u8[8]` | `pressure` | Pressure of TRIANGLE, CIRCLE, CROSS, SQUARE, L1, R1, L2, R2 |
| `+0x48` | `s8` | `repeatDelay` | Frames before the first repeat |
| `+0x49` | `s8` | `repeatInterval` | Frames between repeats |
| `+0x4A` | `u16` | `repeatMask` | Buttons that repeat |
| `+0x4C` | `u16` | `groupRepeatMask` | Stick bits that repeat |
| `+0x4E` | `s8` | `repeatCounter` | The repeat counter |
| `+0x4F` | `u8` | `actuatorMode` | When set, the motors are sent zero. No code of the game sets it |
| `+0x50` | `u8[6]` | `actuator` | Motor values sent this frame: byte 0 the small motor (on or off), byte 1 the large motor (0 to 255) |
| `+0x56` | `u8` | `horizontalDeadZone` | Stick dead zone for the stick bits, 64 |
| `+0x57` | `u8` | `verticalDeadZone` | Stick dead zone for the stick bits, 64 |
| `+0x58` | `u8[8]` | `buttonMap` | Remapping of the eight low buttons |
| `+0x60` | `u8[4]` | `axisDeadZone` | Dead zone of each axis value, 32 |
| `+0x64` | `s8[4]` | `axis` (`rightX`, `rightY`, `leftX`, `leftY`) | The sticks with the dead zone applied |
| `+0x68` | `u16` | `groupHeld` | Stick bits held |
| `+0x6A` | `u16` | `groupPressed` | Stick bits that turned on this frame |
| `+0x6C` | `u16` | `groupRepeated` | Stick bits turned on or repeated |
| `+0x6E` | `u16` | `groupReleased` | Stick bits that turned off |
| `+0x70` | `u8[0x10]` | | Unused. Apart from the clear of the whole record in `xglPadInitial`, no code reads or writes these bytes |

All button words use the same bits:

| Bit | Button | Bit | Button |
| --- | --- | --- | --- |
| `0x0001` | L2 | `0x0100` | SELECT |
| `0x0002` | R2 | `0x0200` | L3 |
| `0x0004` | L1 | `0x0400` | R3 |
| `0x0008` | R1 | `0x0800` | START |
| `0x0010` | TRIANGLE | `0x1000` | UP |
| `0x0020` | CIRCLE | `0x2000` | RIGHT |
| `0x0040` | CROSS | `0x4000` | DOWN |
| `0x0080` | SQUARE | `0x8000` | LEFT |

These are the bits of the controller's own reply, inverted so that 1 means
pressed. The header also defines `PAD_SOFT_RESET_HELD`, the combination
L1, R1 and SELECT. Held together with a fresh press of START it is the soft
reset that the menus and the script machine test for.

The stick bits are a fourth button word built from the sticks. The left
stick sets the d-pad bits (LEFT, RIGHT, UP, DOWN). The right stick sets the
face button bits: SQUARE to the left, CIRCLE to the right, TRIANGLE up and
CROSS down. A stick sets a bit when it is pushed beyond the dead zone of 64
out of 128, half of its travel.

### Start-up

`xglPadInitial()` runs once at start-up. It calls `scePadInit(0)`, opens
port 0 and port 1 at slot 0 with `scePadPortOpen`, each with its own 256-byte
half of `gPadDmaBuffer[512]` for the controller library's transfers, and
clears both records byte by byte. Then it calls `xglPadSetDefaults()`, sets
the button map to identity (entry `i` is `1 << i`), sets the two stick dead
zones to 64 and the four axis dead zones to 32 on both ports.

The button map is applied on every read: each of the eight low buttons
(L2 to SQUARE) is replaced by the value of its map entry. With the identity
map nothing changes. The game never writes another map, so the map is a
feature of the library that the game does not use.

### The set-up machine

A controller has to be configured before its analog sticks, its motors and
its pressure sensors work. `xglPadRead` runs a small state machine per port
for this, kept in `setupState`. Each step calls one function of Sony's
controller library and either waits for its answer in the next frames or
falls through to the next step in the same frame.

The port state comes from `xglPadQueryState(port, 0)`, a function of the
library zone of the executable that returns the port states of
`scePadGetState`. The values the code tests are 0 (disconnected), 2
(searching for the controller), 5 (a command is executing), 6 (stable) and
7 (error). The machine goes back to the probe step when the state is 0 or 7,
or when the port was ready and its state is anything other than 6, 5 or 2.

| State | Name in the source | Action | Next |
| --- | --- | --- | --- |
| `0x00` | `PAD_SETUP_PROBE` | Clears the decoded state. When the port is stable or searching, reads the controller id with `scePadInfoMode(port, 0, 1, 0)` and the extended id into `modeId` | id 4 (digital): `0x40`. id 7 (analog): `0x70`. Other ids: ready. No answer: stays |
| `0x40` | `PAD_TYPE_DIGITAL` | Asks whether the controller has other modes with `scePadInfoMode(port, 0, 4, -1)` | Modes: `0x41`. None: ready |
| `0x41` | `PAD_SETUP_SET_MAIN_MODE` | `scePadSetMainMode(port, 0, 1, 3)` switches to analog mode and locks the ANALOG button | Accepted: `0x42`. Refused: retried next frame |
| `0x42` | `PAD_SETUP_WAIT_MAIN_MODE` | Polls `scePadGetReqState` | 1 (failed): `0x41`. 0 (done): probe again at once. Busy: waits |
| `0x70` | `PAD_TYPE_DUALSHOCK` | Reads the motor count with `scePadInfoAct(port, 0, -1, 0)`. With motors, sends the motor alignment `gPadActAlign` | Sent: `0x71`. Not sent: retried. No motors: marked ready but continues with the next step |
| `0x71` | `PAD_SETUP_WAIT_ALIGN` | Waits while the port state is 5 | `0x80` |
| `0x80` | `PAD_SETUP_PRESSURE_INFO` | `scePadInfoPressMode` asks whether the controller has pressure sensors | Yes: `0x81`. No: ready |
| `0x81` | `PAD_SETUP_PRESSURE_ENTER` | `scePadEnterPressMode` switches the pressure mode on | Accepted: `0x82`. Refused: retried |
| `0x82` | `PAD_SETUP_WAIT_PRESSURE` | Polls `scePadGetReqState` | 1: `0x81`. 0: ready, and the read runs in the same frame |
| `0xFF` | `PAD_SETUP_READY` | Reads and decodes the controller | stays |

The alignment `gPadActAlign` is the six bytes `00 01 FF FF FF FF`: motor
0 is driven by byte 0 of the actuator data and motor 1 by byte 1, and the
other four slots are unused. This is the standard set-up of a DUALSHOCK or
DUALSHOCK 2 with its small motor (on or off) and its large motor (0 to
255).

A standard DUALSHOCK 2 therefore goes through these steps after it is
plugged in: probe, digital mode found, switch to analog mode, probe again,
analog mode found, motor alignment, pressure mode. A controller that is
already in analog mode starts at the motor step.

```mermaid
stateDiagram-v2
    [*] --> Probe
    Probe --> Digital: "id 4"
    Probe --> Analog: "id 7"
    Probe --> Ready: other id
    Digital --> SetMainMode: has other modes
    Digital --> Ready: no other modes
    SetMainMode --> WaitMainMode: accepted
    WaitMainMode --> SetMainMode: failed
    WaitMainMode --> Probe: done
    Analog --> WaitAlign: motors aligned
    Analog --> PressureInfo: no motors
    WaitAlign --> PressureInfo: command finished
    PressureInfo --> PressureEnter: has pressure
    PressureInfo --> Ready: no pressure
    PressureEnter --> WaitPressure: accepted
    WaitPressure --> PressureEnter: failed
    WaitPressure --> Ready: done
    Ready --> Probe: "state 0 or 7,<br/>or not 2, 5, 6"
```

### Reading and decoding

In the ready state `xglPadRead` reads the controller's reply with
`scePadRead` into `packet` and stores byte 1 in `mode`. When the controller
has motors, it sends the six `actuator` bytes with `scePadSetActDirect` and
clears them. The motors therefore run only as long as some code writes the
actuator bytes again every frame, which is what the vibration sequencer
does. The bytes are sent as zero when `actuatorMode` is set.

When byte 0 of the reply is 0, the reply is decoded by the type in the high
nibble of byte 1. The button bytes 2 and 3 are inverted because the
controller reports a pressed button as 0.

| Type | Controller | Decoding |
| --- | --- | --- |
| `0x10` | Mouse | Bytes 4 and 5 are the motion. They are stored in `position[2]` and `[3]` and added to `position[0]` and `[1]`, which accumulate a pointer. The two mouse buttons become CIRCLE and CROSS |
| `0x20` | NeGcon | Buttons, and bytes 4 to 7 into `position` |
| `0x30`, `0x40` | Digital | Buttons only |
| `0x50`, `0x70` | Analog joystick, DUALSHOCK | See below |
| `0x60` | Light gun | Buttons. `position[0]` is byte 4 plus `position[2]`, `position[1]` is byte 6 plus `position[3]`. When the buttons `0x6008` are held together, `position[2]` and `[3]` are set so that the current aim becomes the point (-96, 120): a calibration |
| `0xE0` | Other | Bytes 4 and 6 into `position[0]` and `[1]`, and the buttons |
| `0x80` | Multitap reply | The port is skipped for this frame: no state changes |

The types other than the DUALSHOCK are standard PlayStation controller
types. The game's own code reads the buttons, sticks and pressures of the
standard controller, and the decoding of the other types is part of the
library rather than of the game. Type
`0x60` is the Namco light gun (GunCon): in the PlayStation controller
numbering the high nibble of the reply byte is the type, and 6 is the Namco
gun, which matches the two coordinates and the calibration that the library
decodes for it.

For the analog types `0x50` and `0x70` the four stick bytes 4 to 7 are moved
from the range 0 to 255 to a signed range around 0 by adding 128 in 8 bits,
and stored in `position`: right x, right y, left x, left y. Each value is
copied to `axis` with its own dead zone: a value strictly inside
`-axisDeadZone` to `axisDeadZone` becomes 0. The pressure bytes follow.
`horizontalPressure` is byte 8 minus byte 9 (right minus left) and
`verticalPressure` is byte 11 minus byte 10 (down minus up). Bytes 12 to 19
are the pressures of TRIANGLE, CIRCLE, CROSS, SQUARE, L1, R1, L2 and R2.

When the reply is not a pressure reply (byte 1 is not `0x79`, the id of a
DUALSHOCK 2 in pressure mode), the pressures are made from the buttons: 255
for a pressed button and 0 for a released one, and the d-pad pressures
become 255, -255 or 0 from the direction buttons. Code that reads pressures
therefore works with any controller.

### The button words

After decoding, `xglPadRead` builds the four words of the frame:

1. The stick word from `position` and the two stick dead zones, as described
   above.
2. `buttons`, the decoded buttons.
3. `directions`, the buttons with the d-pad bits of the stick word added, so
   the left stick works as a d-pad.
4. The eight low bits of `buttons` and `directions` go through the button
   map.

For each of the three words (`buttons`, `directions` and the stick word) the
edges are computed against the word of the last frame: `held` is the new
word, `pressed` the bits that turned on, `released` the bits that turned
off, and `repeated` starts equal to `pressed`.

### Auto-repeat

Menus need a held direction to move the cursor again and again. The
auto-repeat of a port uses `repeatMask`, `groupRepeatMask`, the delay, the
interval and a signed counter. While some bit of `directions & repeatMask` or
of `stick & groupRepeatMask` is held, the counter grows by one per frame
from `-repeatDelay`. When it is 0 or more and larger than `repeatInterval`,
the repeat fires: `repeated` becomes `buttons & repeatMask`,
`directionRepeated` becomes `directions & repeatMask`, `groupRepeated`
becomes `stick & groupRepeatMask` and the counter restarts at 1. When nothing
of the masks is held, the counter goes back to `-repeatDelay`.

`xglPadSetRepeat(port, mask, delay, interval)` sets the mask, the delay
(at most 128) and the interval (127 when 128 or more) and resets the
counter. `xglPadSetGroupRepeat(port, mask)` sets the stick mask. A port of -1
applies the call to both ports. `xglPadSetDefaults()` sets the defaults on
both ports: the repeat mask `0xF000` (the four directions) with delay 5 and
interval 1, and the stick mask `0xF0F0` (both sticks in all four
directions). It is called at start-up and again by the field loop, the main
menu, the save screen, the shop screens, the stream player, the scene code
and the title screen of `OV01`, to undo any change a screen made.

With the defaults the first repeat comes on the eighth frame a direction is
held, counting the frame of the press, and then on every second frame. At
30 frames per second that is about a quarter of a second before the cursor
starts moving and then 15 steps per second. The menu pad status uses a delay
of 8 on port 0, which gives the first repeat on the eleventh frame.

```mermaid
flowchart TB
    PK["packet bytes 2..19"] --> DEC["decode by type"]
    DEC --> BT["buttons"]
    DEC --> POS["position: right x, y, left x, y"]
    DEC --> PR["pressure[8], d-pad pressure"]
    POS --> AX["axis[4]<br/>dead zone 32"]
    POS --> ST["stick word<br/>dead zone 64"]
    ST -->|"left stick: d-pad bits"| DIR["directions"]
    BT --> DIR
    BT --> MAP["button map<br/>low 8 bits"]
    DIR --> MAP
    MAP --> E1["held, pressed,<br/>repeated, released"]
    MAP --> E2["directionHeld, Pressed,<br/>Repeated, Released"]
    ST --> E3["groupHeld, Pressed,<br/>Repeated, Released"]
    E1 --> REP["auto-repeat<br/>delay, interval, masks"]
    E2 --> REP
    E3 --> REP
```

### Who reads PadData

Code reads the pad record in four ways:

- Directly, as `PadData[0].pressed & PAD_CIRCLE` and similar. This is the
  common case in the game loops, the menus and the debug programs.
- Through the test helpers of the next section, which take a pointer to a
  record.
- Through the menu pad status of `src/main/padStatus.c`, a filtered copy of
  port 0 for the 2D screens.
- Through the script natives `padRead` and `analogRead` of
  `src/main/sbRuntimeNatives.c`. `padRead` returns `held`, `pressed` or
  `repeated` of port 0 for the keys 0, 1 and 2, and `analogRead` returns one of
  the four `axis` bytes of port 0 for the keys 0 to 3. Their functions are
  named `scriptPadRead` and `scriptAnalogRead` in the
  source, but the native name table and the code show what they read. The
  script natives are described on [natives.md](../scripting/natives.md).

## Button test helpers

Files: `src/main/pad.c`, `src/main/padAnalog.c`, `src/main/padTests.c`

Three small files hold helpers that test bits of a pad record. All tests
have the same form: they return 1 when every bit of the mask is set in one
of the button words, computed as `(~word & mask) == 0`.

`src/main/pad.c` keeps the original file name in an assert. `padGetPortData(port)`
returns `&PadData[port]` and calls `assertFailed` with the text
`"(0<= nPort) && (nPort < 8)"`, the file `"pad.euc.c"` and line `0x19A` when the
port is 8 or more. The bound of 8 is the number of ports with two multitaps,
although the game opens only two ports and has only two records. The two
tests are:

| Function | Word tested |
| --- | --- |
| `padPressedAll(pad, buttons)` | `pressed` |
| `padHeldAll(pad, buttons)` | `held` |

They are used by the E.S. code of the battle overlay (`src/ov02/robo*.c`), by
the debug camera and by the debug pad menu.

`src/main/padAnalog.c` and `src/main/padTests.c` declare their own views of the
record with generic field names, but the offsets they read are fields of
`PadRecord`. The table names the real field of each test.

| Function | File | Offset | Real field | Users |
| --- | --- | --- | --- | --- |
| `padDirectionRepeatedAll` | `padAnalog.c` | `+0x34` | `directionRepeated` | The debug pad menu and the E.S. menu, for UP, DOWN, LEFT, RIGHT |
| `padDirectionReleasedAll` | `padAnalog.c` | `+0x36` | `directionReleased` | none |
| `padRepeatedAll` | `padTests.c` | `+0x2C` | `repeated` | none |
| `padReleasedAll` | `padTests.c` | `+0x2E` | `released` | none |
| `padDirectionHeldAll` | `padTests.c` | `+0x30` | `directionHeld` | none |
| `padDirectionPressedAll` | `padTests.c` | `+0x32` | `directionPressed` | The E.S. menu (`src/ov02/robo_menu.c`), with LEFT, RIGHT, CROSS and CIRCLE |

So `padDirectionRepeatedAll` tests a repeated direction, which is what a menu
cursor needs, and `padDirectionPressedAll` tests a fresh press with the left stick
counted as the d-pad. Together with `padPressedAll` and `padHeldAll` the
three files form one family of pad tests, one function per button word.

`xglPadGetAnalog(pad, x, y, useDpad)` returns the left stick as two floats,
each axis byte times `0.0078125` (1 / 128), so the range is -1 to just
below 1. With `useDpad` set, a held d-pad direction overrides its axis
with -1 or 1. Its caller is the E.S. movement of the battle overlay
(`src/ov02/robo_battle.c`), which turns the result into a direction
relative to the camera. `padGetRightStick(pad, x, y)` in
`src/main/vibration.c` does the same for the right stick, without the
d-pad. It has no caller.

## The menu pad status

File: `src/main/padStatus.c`

The 2D screens do not read `PadData` directly. They read `gPadStatus`, a
copy of port 0 taken once per frame by `padStatusSampleGroups()` in the menu
frame step, through two masks. `menuPadStatusGet()` returns a pointer to it.
It is used in seven other files, among them the main menu, the save screen, the
shop screens, the stream player and the battle roster.

| Field | Source | Meaning |
| --- | --- | --- |
| `held` | `PadData[0].directionHeld & gStatusBitsLow` | Held buttons, left stick as d-pad |
| `pressed` | `PadData[0].directionPressed & gStatusBitsLow` | Pressed this frame |
| `repeated` | `PadData[0].directionRepeated & gStatusBitsLow` | Pressed or repeated |
| `previousPressed` | the last frame's `pressed` | Detects a press that is new |
| `unk_08` | `PadData[0].groupPressed & gStatusBitsHigh` | Stick bits pressed |
| `unk_0A` | `PadData[0].groupRepeated & gStatusBitsHigh` | Stick bits pressed or repeated |

The masks let a screen disable buttons without touching the controller
code. `padStatusMasksClear()` sets the repeat of port 0 to mask `0xF000`,
delay 8 and interval 1, clears the words and sets both masks to all ones.
`clearStatusBits(low, high)` and `setStatusBits(low, high)` clear or set
bits in the low 16 bits of the two masks. They are used by the main menu.
`padStatusSetBits` has no caller.

Three tests are built on the copy:

| Function | True when |
| --- | --- |
| `menuPadConfirmPressed()` | `pressed` is exactly CIRCLE and nothing was pressed in the last frame |
| `menuPadCancelPressed()` | `pressed` is exactly CROSS and nothing was pressed in the last frame |
| `menuPadSoftReset()` | L1, R1 and SELECT are held and START is pressed: the soft reset |

The first two are the confirm and cancel tests of the menus: a clean press
of CIRCLE or CROSS alone. The names in the source describe the bit values
rather than the buttons.

## Vibration

File: `src/main/vibration.c`

A DUALSHOCK has two motors. The small motor is either on or off. The large
motor takes a strength from 0 to 255. `vibration.c` is a small sequencer
that drives both motors of the controller on port 0 from three requests.
Port 1 never vibrates.

The state is four values: `gPadVibrationTimers.hold`, the number of frames the
small motor still runs, `gPadVibrationTimers.fadeFramesLeft`, the remaining
steps of a fade of the large motor, and the fade's start value, end value
and length (`padVibrationFadeStart`, `padVibrationFadeEnd`,
`padVibrationFadeFrames`).

| Function | Effect |
| --- | --- |
| `padVibrationSmallStart(frames)` | Runs the small motor for `frames` frames |
| `Vibration_Set_Strong(start, end, frames)` | Runs the large motor from strength `start` to `end` over `frames` frames |
| `Vibration_Stop()` | Clears both timers and both motor bytes |
| `VibrationEngine()` | One frame of the sequencer |

`VibrationEngine()` writes the motor bytes of `PadData[0]` for the next read.
While `hold` is not zero, it sets `actuator[0]` to 1 and counts `hold`
down. While `fadeFramesLeft` is not zero, it sets `actuator[1]` to
`end + (start - end) * left / total` and counts down. The strength
therefore falls (or rises) in a straight line from `start` to just above
`end`, and the motor stops after the last step because `xglPadRead`
clears the bytes after sending them.

`VibrationEngine` is called once per frame by the field loop
(`gameLoopSceneUpdate` in `src/main/gameLoop.c`) and by the menu frame step
(`menuFrameStep`). Screens outside these two loops do not
vibrate.

The two request functions do nothing while `gVibrationOff[0]` is set. That
byte, at `0x004B3782`, is offset `0x42` of the options block
`gSaveImage` (field `vibrationOff`), which the options page of the main menu
and of the save screen toggles as its third entry. When the player switches
it back to 0, the menu calls `Vibration_Stop()`, `padVibrationSmallStart(10)`
and `Vibration_Set_Strong(0x80, 0x10, 0x3C)`, a short test rumble.
`xglMcOptionsReset` sets it to 0. The byte is therefore the vibration
setting of the options, with 0 meaning on. The options are described on
[main-menu.md](../game/main-menu.md) and their storage on
[save-data.md](../architecture/save-data.md).

The requests of the game:

| Caller | Request |
| --- | --- |
| Script native `vibration` (`sbNativeVibrationStart`) | Arguments hold, duration, start (default 255) and end (default 0). Hold and duration both zero stop the motors. Otherwise `padVibrationSmallStart(hold)` and `Vibration_Set_Strong(start, end, duration)` |
| `breakableVibrationSet` (`src/main/mapUnitHelpers.c`) | Mode 0 stops, mode 1 runs the small motor for 12 frames, mode 2 runs it for 6 frames with a large-motor fade from 255 to 0 over 30 frames |
| `src/main/messageRuntime.c` | A fade from `0x90` to 0 over 8 frames |
| The vibration option of the main menu and save screen | The test rumble above |
| `src/main/gameScene.c` (four places), `src/main/gameLoop.c`, `src/ov04/minigame_main.c` | `Vibration_Stop()` when a scene is set up, reset or ended, and when the minigame starts |

The script native is how events and scripted scenes shake the controller.
The natives are described on [natives.md](../scripting/natives.md).

```mermaid
sequenceDiagram
    participant G as game or script
    participant V as vibration.c
    participant P as PadData[0]
    participant X as xglPadRead
    G->>V: padVibrationSmallStart(10)
    G->>V: Vibration_Set_Strong(0x80, 0x10, 60)
    loop each frame
        V->>P: VibrationEngine: actuator[0] = 1 while hold
        V->>P: actuator[1] = end + (start - end) * left / total
        X->>X: scePadSetActDirect(actuator)
        X->>P: clear actuator bytes
    end
```

The source declares the label `gPadData0Actuators` at `0x004B34C0`, which is
`PadData[0] + 0x50`, the actuator bytes, and `gPadData0Axis` at
`0x004B34D4`, which is `PadData[0].axis`. Both are views into the pad
record.

## Studios

File: `src/main/xgl_studio.c`

A **studio** is a 3D view: a light block and two cameras. There are four
studios in `gStudioRecords[4]` at `0x008BC2C0`, each `0xD80` bytes. The model
library draws every model for each studio whose camera it has enabled, so
the four studios allow up to four views of the same scene in one frame. In
practice studio 0 is the game's view and the others are used by special
screens.

| Offset | Size | Contents |
| --- | --- | --- |
| `+0x000` | `0x180` | The light block, filled by `xglLightPrepare` as an `XglLightSet` ([The light set](#the-light-set)) |
| `+0x180` | `0x600` | Camera 0 |
| `+0x780` | `0x600` | Camera 1 |

The source declares the studio as `Studio` with a `StudioLight` of `0xF0`
bytes, `0x90` unnamed bytes and an array of eight cameras. The first two
together are the `0x180` bytes of the light block. The records are
only `0xD80` bytes apart, which leaves room for two cameras, and every
function of the file touches only cameras 0 and 1. The light block is filled
as a full `0x180`-byte light set, so the `StudioLight` layout with an
ambient colour, three lights and two matrices does not describe it. No code
outside `xgl_studio.c` reads the light block.

### Current and selected studio

Two indices pick a studio. The **current** studio (`pCurrentStudio`) is the
one that the camera accessors work on. `setCurrentStudio(i)` sets it,
`xglStudioGetCurrent()` returns it, `xglStudioGetCamera2(i)` returns camera
`i` of it and `studioCameraAt(&out, i)` stores the same pointer through an
argument. The **selected** studio (`gSelectedStudioIndex`) is the one whose
cameras take controller input. `setSelectedStudioIndex` has no caller, and
the reset sets the index to 0, so the selected studio is always studio 0.

| Function | Result |
| --- | --- |
| `xglStudioGetActiveCamera()` | The first of cameras 0 and 1 of the current studio whose `active` is set, or 0 |
| `xglStudioSelectGetActiveCamera(i)` | The same for studio `i`, without changing the current studio |
| `xglStudioFlushActiveCamera()` | Recomputes the view of the active camera of every studio. No caller |
| `xglStudioClearFlag()`, `xglStudioSetFlag()` | Clear or set `gStudioSceneFlag`. No callers |

`xglStudioSelectGetActiveCamera` is the main entry of the drawing code. The
model library calls it for each of the four studios when it tests a model
against the clip planes and when it computes fog, and
`xglStudioSetActiveCameraMatrices` calls it for studio 0.

### Reset and update

`xglStudioReset()` clears `gStudioEntrySkip`, clears the renderer's I/O
flag with `xglRenderIoEnd()` and then, for each of the four studios, fills
the light block with the default lights and initialises cameras 0 and 1
with `xglCameraInit`. It ends with studio 0 current, `gStudioSceneFlag` set
to 1 and the selected studio set to 0. `xglStudioMainCameraInit()` then sets
camera 0 of every studio active with state 1 (fixed). `xglStudioInit()` is
the two together. It runs once at start-up. The stage set-up of `src/main/stageState.c`, the
event viewer, the movie menu, the test programs and the minigame call the
two halves again when they set up their views.

`xglStudioUpdate()` is the third call of `xglSleep()`. Unless
`gStudioEntrySkip` is set, it makes the selected studio current and calls
`xglStudioMove()`. That function walks all four studios and cameras 0 and
1 of each. For every camera whose `active` is exactly 1 it first runs the
controller step `xglCameraPadUpdate` (only for the selected studio, and only
while `gStudioSceneFlag` is set) and then rebuilds the view with
`xglCameraMove`. It leaves studio 0 current.

The cameras are therefore moved after the frame was drawn, and their views
are ready when the game's next frame starts. Code that changes a camera
during a frame and needs the new view at once calls `xglCameraMove` itself,
as the minigame set-up does.

```mermaid
flowchart TB
    U["xglStudioUpdate"] --> SK{"gStudioEntrySkip?"}
    SK -->|"set (movie)"| NOMOVE["nothing moves"]
    SK -->|"clear"| SEL["setCurrentStudio(selected)"]
    SEL --> MV["xglStudioMove"]
    MV --> L1["for studio 0..3"]
    L1 --> L2["for camera 0, 1"]
    L2 --> A{"active == 1?"}
    A -->|"no"| L2
    A -->|"yes"| P{"selected studio and<br/>gStudioSceneFlag?"}
    P -->|"yes"| PAD["xglCameraPadUpdate"]
    P -->|"no"| CM
    PAD --> CM["xglCameraMove:<br/>screen, travel, volume"]
    CM --> L2
```

## Cameras

File: `src/main/xgl_camera.c`, types in `include/main/xgl_2.h`

A camera (`XglCamera`, `0x600` bytes) holds three blocks: the **screen**,
which maps the view onto the frame, the **travel** block, which holds the
position, rotation and lens, and the **volume**, which holds the matrices
and planes derived from the other two.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x000` | `s32` | `active` | 1 when the camera is in use. Only cameras with 1 are moved and returned as the active camera |
| `+0x004` | `s32` | `cameraState` | Who moves the camera (see below) |
| `+0x008` | `s32` | `padPort` | The controller port the camera listens to |
| `+0x010` | `XglCameraScreen` | `screen` | Screen mapping, `0x80` bytes |
| `+0x090` | `CameraTravel` | `travel` | Position, rotation, lens, matrices, `0x160` bytes |
| `+0x1F0` | `u8[0x80]` | | Unused. No function reads or writes these bytes on their own |
| `+0x270` | `CameraVolume[1]` | `volume` | View matrix, corner points and clip planes |
| `+0x5F0` | `s32` | `lookAtLocked` | Toggled by START in the look-at mode. No code reads it |
| `+0x5F4` | `f32` | `defaultScale` | Set to 1 by `xglCameraInit` |

### The screen block

`XglCameraScreen` describes the frame area of the camera and the numbers
that take a projected point to GS coordinates.

| Offset | Field | Meaning |
| --- | --- | --- |
| `+0x00` | `depthMax` | Largest Z buffer value, `0x00FFFFFF` (24 bits) |
| `+0x04` | `depthMin` | Smallest Z buffer value, 0 |
| `+0x08` | | 8 unused bytes. No function reads or writes them on their own |
| `+0x10` | `clipRange` | x the near plane, y the far plane, z and w the guard band extents |
| `+0x20` | `portEffect` | Scale of x, y and two values for the w terms of the mapping. Default (1, 1, 1, 100) |
| `+0x30` | `resolution` | Frame size (x, y and again z, w) |
| `+0x40` | `projection` | Frame size with the pixel aspect applied |
| `+0x50` | `window` | Left, top, right, bottom of the camera's area in pixels |
| `+0x60` | `screenOffset` | Translation of the mapping to GS coordinates |
| `+0x70` | `screenScale` | Scale of the mapping to GS coordinates |

`xglCameraScreenInit` sets the depth range, copies the clip range
(0.08, 14000) and the port effect, and sets the resolution and the window to
the whole frame of 512 by 448 pixels. `xglCameraResetClipRange` would set
the clip range to (0.08, 12000), but it has no caller.

`xglCameraSetWindow(camera, left, top, right, bottom)` sets the camera's
area: it orders the corners so that left is not greater than right and top
not greater than bottom, and clamps them to the frame. A window smaller
than the frame gives a picture-in-picture view.

### The travel block

`CameraTravel` holds the pose and lens of the camera, the inputs of the
controller modes and the matrices computed from them.

| Offset | Field | Meaning |
| --- | --- | --- |
| `+0x000` | `focus` | Speed step of the controller modes, 1 to 99, default 5 |
| `+0x004` | `fov` | Vertical field of view in radians, default 0.69813174 (40 degrees) |
| `+0x008` | `fov_velocity` | Change of the field of view per frame |
| `+0x00C` | `scale` | Zoom input of this frame |
| `+0x010` | `rotation` | Pitch (x), yaw (y) and roll (z) in radians |
| `+0x020` | `angle_velocity` | Rotation speed |
| `+0x030` | `angle_delta` | Rotation input of this frame |
| `+0x040` | `position` | Camera position, default (0, 1, 4) |
| `+0x050` | `place_velocity` | Movement speed |
| `+0x060` | `place_delta` | Movement input of this frame |
| `+0x070` | `chase_yaw` | Copy of the yaw at the reset |
| `+0x074` | `chase_distance` | Copy of `position.z` at the reset |
| `+0x078` | `fast_travel_frames` | Frames CROSS has been held in the free mode |
| `+0x080` | `chase_reference` | A reference point, default (0, 1, 0) |
| `+0x090` | `chase_position` | The point the look-at mode looks at, default (0, 1, 0) |
| `+0x0A0` | `frustum` | Four vectors with the frustum extents |
| `+0x0E0` | `transform` | Camera-to-world matrix |
| `+0x120` | `inverseTransform` | World-to-camera matrix |

`xglCameraTravelDefaultInit` puts the defaults of the table in place: a
camera at height 1 and 4 units back, looking down the negative z axis at
the origin height of 1, with a 40-degree lens. `xglCameraResetState` sets
`padPort` to 1, the state to 0 and `active` to 0. `xglCameraInit` is the reset
of the state, the screen and the travel block, with `defaultScale` set to 1.
`xglCameraSetPadPort(camera, port)` sets the port, with 2 and higher
falling back to 1.

### Camera states

`cameraState` decides who moves the camera.

| State | Meaning | Who sets it |
| --- | --- | --- |
| 0 | Off. `xglCameraPadUpdate` returns at once | `xglCameraResetState` |
| 1 | Fixed. The controller step does nothing, the game writes the fields | `xglStudioMainCameraInit`, the event viewer, the test programs |
| 2 | Free camera on the controller | The debug tests, the movie menu, the minigame |
| 3 | Look-at camera on the controller | none in the game code |
| 4 | Game camera. The controller step does nothing | The field camera (`cameraSetStudioState` in `src/main/game_camera.c`), the script natives, the battle mode code, the shard field, the battle overlay and the minigame |

States 1 and 4 behave the same inside `xgl`. The difference is for the
game: state 4 marks a camera that the game's camera system drives, which is
described on [cameras.md](../game/cameras.md). The two controller modes are
debug tools. The minigame of `OV04` sets both cameras of every studio to
state 2 on port 0 during its set-up and then sets camera 0 to state 4.

```mermaid
stateDiagram-v2
    [*] --> Off: xglCameraInit
    Off --> Fixed: xglStudioMainCameraInit, camera 0
    Fixed --> Game: field or battle camera
    Fixed --> Free: debug and test programs
    Free --> Game: minigame set-up
    Game --> Fixed: scene code
    Free --> Free: "SELECT + TRIANGLE<br/>resets the travel block"
```

### The controller modes

`xglCameraPadUpdate(camera)` reads the buttons as the OR of port 1 and the
camera's own port. So the second controller can always steer a debug
camera, whatever port the camera is set to. In states 2 and 3, while SELECT
is held, the mode does not run, and SELECT with a fresh press of TRIANGLE
calls `xglCameraTravelDefaultInit` to put the camera back to its defaults.
At the end of every call it calls `sdvInitSpecialWork()`, which clears the
pad override.

Both modes read the sticks of the camera's port, but when the sticks of
port 1 are deflected more in total, they take port 1's sticks and dead
zones instead.

`xglCameraTravelFocus` handles the speed step and the zoom. While none of
R2, L1 and R1 is held and `gSdvCameraHold` is clear, CIRCLE raises
`focus` by 1 up to 99 and SQUARE lowers it down to 1. Below 10 each press
counts once. From 10 upward the step repeats every frame while the button is
held, so the large values are reached quickly. R1 held sets the zoom input
`scale` to `0.0011170107` radians per frame and R2 to the negative value.

**The free camera (state 2).** `xglCameraPadUpdateFree` reads the controls
below and builds the inputs `angle_delta` and `place_delta` for the frame.
Stick values are counted from the edge of the axis dead zone.

| Input | Effect |
| --- | --- |
| Right stick up and down | Pitch, `-0.00006981317` radians per stick unit |
| Right stick left and right | Yaw, with the same factor |
| LEFT, RIGHT | Roll, `0.0022340214` radians per frame (LEFT positive) |
| Left stick | Move sideways and forward, `0.0002` per stick unit |
| L2, L1 | Move down, up by `0.0064` per frame |
| R1, R2 | Zoom |
| CIRCLE, SQUARE | Speed step up, down |
| CROSS held | Four times the speed |

`xglCameraTravelScale` then scales the inputs. CROSS held multiplies all of
them by 4 and counts `fast_travel_frames`. The zoom is multiplied by
`(focus - 5) * 0.08 + 1`. The movement is multiplied by
`(focus - 5) * 0.24 + 1 + fast_travel_frames * 0.01`, so it keeps
accelerating while CROSS is held. The rotation is multiplied by
`(focus - 5) * 0.08 + 1`. From focus 10 upward the movement factor uses
`focus * 10` in place of `focus`, which makes very fast travel possible, and
the rotation factor stays at the value of focus 9.

Then the inputs are applied with damping. The field of view grows by
`fov_velocity`, which is `fov_velocity * 0.8 + scale`. The angle and place
velocities are multiplied by 0.8 and the inputs are added. The place input
is turned by the camera's yaw (built on the matrix stack), so the left stick
moves relative to the direction the camera faces, and the vertical input is
added straight. Finally the velocities are added to the rotation and the
position. The camera glides to a stop when the controls are released.

**The look-at camera (state 3).** `xglCameraPadUpdateChase` keeps the camera
pointed at `chase_position`. Every step is scaled by the horizontal distance
between the camera and the target, so the controls feel the same near and
far.

| Input | Effect |
| --- | --- |
| Left stick left and right | Orbit the camera around the target |
| Left stick left and right, SQUARE held | Move camera and target sideways |
| Left stick left and right, CROSS held | The camera stays and the target turns around it |
| Left stick up and down | Move the camera along the view line |
| Left stick up and down, SQUARE held | Move camera and target along the view line |
| Left stick up and down, CROSS held | Move only the target along the view line |
| L2, L1 | Move the camera down, up by `distance * 0.032` per frame |
| L2, L1 with SQUARE held | Move camera and target down, up |
| L2, L1 with CROSS held | Move only the target down, up |
| START | Toggles `lookAtLocked` |

After the inputs, the yaw is computed with `atan2` from the direction to the
target and the pitch from the height of that direction against its
horizontal length, so the camera faces the target exactly.

**The pad override.** `sdvSetCameraPadOverride(held, pressed, repeated, rightX, rightY, leftX, leftY)`
writes a synthetic controller state into `sdvSpecialBuf` and sets its
`active` flag. While the flag is set, the controller modes read this record
in place of the controllers. `xglCameraPadUpdate` clears it at the end of
every call, so an override lasts one frame. The debug camera of the battle
overlay (`src/ov02/debug_camera.c`) uses it to drive a free camera from its
own input. `sdvStoreValue(value)` sets `gSdvCameraHold`, which blocks the
speed step.

### Building the view

`xglCameraMove(camera)` derives everything the drawing code needs from the
screen and travel blocks. It calls three functions with a zero shift.
`xglCameraMoveOffset(camera, shift)` does the same with a shift that is
subtracted from the camera position. It has no caller.

`xglCameraViewScreen` computes the mapping to GS coordinates. The GS draws
in a coordinate space of 4096 by 4096 units with the frame centred at 2048.

1. The window centre minus the frame centre gives the offsets `offsetX` and
   `offsetY`.
2. The frame size is scaled up to fill the GS space: by
   `(4096 - |2 * offsetX|) / width` when the frame is wider than tall, by the
   vertical equivalent otherwise.
3. `clipRange.z` and `.w` become the size of that guard band relative to
   the projection.
4. `projection` is the resolution with x and z multiplied by `25 / 22`, the
   pixel aspect of the 512-pixel-wide picture on a 4:3 screen.
5. `screenOffset` is the window centre in GS coordinates (offset plus 2048),
   the middle of the depth range, and `(1 - portEffect.z) * 255`.
6. `screenScale` is half the scaled size in x and minus half in y (GS y
   grows downward), minus half the depth range in z, and
   `portEffect.z * portEffect.w * 255` in w.

The w components of the two vectors would turn the depth into a second value
between 0 and 255, the range of the GS fog value. `_CurRotTransPersClipScreen`
(`src/main/cur_matrix_asm.c`) computes that lane and then stores `q` in its
place. The model library computes its fog from its own fog parameters
(`nmlModelGetFogParaStudio` in `src/main/nml_model_set.c`). The water code
(`src/main/waterPacketSend.c`) overwrites both w lanes with 1/512 and 0.4375
before it sends the vectors to the water program on VU1. None of these paths
uses the two w values as fog, and what `portEffect.z` and `portEffect.w` were
meant to control is not shown by the code.

`xglCameraViewTravel` computes the lens and the camera matrix. The half
height of the view at distance 1 is `tan(fov / 2)`. The four frustum vectors
hold, for the near and far planes, the vertical extents (positive and
negative) and the horizontal extents (the vertical ones times the aspect of
the projection). The lanes z and w hold the same extents for the guard
band. The camera-to-world matrix is built on the VU0 matrix stack as a
translation to the position (minus the shift), then the rotations about y,
x and z, and saved in `travel.transform`. Its inverse is saved in
`travel.inverseTransform`.

`xglCameraViewVolume` builds the view volume. It copies the frustum
vectors into `volume[0].frustum`, multiplies a perspective matrix
(`xglMatrixStackFrustum` with the extents and the clip range) by the
inverse transform and saves the result as `volume[0].viewMatrix`, the matrix
that takes world coordinates to clip space. Then it computes two sets of
eight corner points in world space, one for the visible frustum and one for
the guard band, six planes for each set through the index table
`aaiVertexIndex[6][3]`, and a transposed copy of the twelve planes in
`planeSet[4][4][4]`, three planes per group. The transposed layout lets
the model library test a bounding sphere against three planes with one
vector operation per component.

| Field of `CameraVolume` | Contents |
| --- | --- |
| `vertex[16]` | Eight corners of the visible frustum, then eight of the guard band |
| `plane[12]` | Six planes of each set |
| `frustum` | Copy of the frustum vectors |
| `viewMatrix` | World to clip space |
| 64 bytes | Unused. No function reads or writes them on their own |
| `planeSet[4][4][4]` | The planes in groups of three, transposed |

```mermaid
flowchart LR
    W["screen.window<br/>resolution, depth"] --> VS["xglCameraViewScreen"]
    VS --> SO["screenOffset, screenScale<br/>projection, guard band"]
    F["travel.fov<br/>position, rotation"] --> VT["xglCameraViewTravel"]
    SO --> VT
    VT --> TR["frustum extents<br/>transform<br/>inverseTransform"]
    TR --> VV["xglCameraViewVolume"]
    VV --> VM["volume.viewMatrix"]
    VV --> PL["16 corner points<br/>12 planes, planeSet"]
    VM --> DRAW["model library,<br/>effects, projection helpers"]
    SO --> DRAW
    PL --> CULL["clip tests and culling"]
```

## Projecting points with the active camera

File: `src/main/xglCameraProjection.c`

Some 2D elements must sit on a 3D point: a name above a character, an
effect marker, a window that points at a speaker. `xglCameraProjection.c`
holds the helpers for this.

`xglStudioSetActiveCameraMatrices()` takes the active camera of studio 0 and
loads its `viewMatrix` as the current matrix (`_CurMatrixSet`) and its
`screenScale` and `screenOffset` as the view scale and translation
(`_CurSetViewScaleTrans`). The current matrix lives in VU0 registers and is
described on [math.md](math.md).

`xglProjectPointToScreen(x, y, point)` projects a world point with the
current matrix (`_CurRotTransPersClipScreen`). When the point is clipped, it
writes 0 to both outputs and returns 0. Otherwise it returns 1 with
`x = gsX * 0.0625 - 1792` and `y = gsY * 0.0625 - 1824`. The GS coordinates
are in 1/16 pixel units, and 1792 and 1824 are 2048 minus half the width
(256) and minus half the height (224), so the result is the pixel position
from the top-left corner of the 512 by 448 picture. The effect code
(`src/main/npcBalloon.c`) uses it. `xglProjectPointToGsScreen` does the same
without the conversion and returns raw GS units. The text and window code
(`src/main/balloonCompositor.c`, `src/main/textStep.c`) uses it.

## Offsets in the camera plane

File: `src/main/xglStudioCamera.c`

Billboards and labels often need an offset that is "to the right" or "up"
as seen from the camera. `xglStudioCamera.c` keeps the three axes of camera
0 of the current studio in `xglStudioCameraAxisX`, `AxisY` and `AxisZ`,
together with the rotation they were computed for
(`xglStudioCachedCameraRotation`).

`xglStudioTransformCameraVectors()` rebuilds the axes: it rotates the unit
axes by the camera's yaw, pitch and roll on the matrix stack, in the same
order as the camera matrix. The two users check the cached rotation first
and rebuild the axes only when the camera has turned since the last call.

| Function | Result |
| --- | --- |
| `xglStudioCameraPlaneOffset(out, x, y)` | `x * axisX + y * axisY`, an offset in the plane of the screen. Used by the effect slots, the follow slots and the text steps |
| `xglStudioCameraVectorFromScale(out, scale)` | `scale.x * axisX + scale.y * axisY + scale.z * axisZ`, a vector given in camera space turned into world space. Used by the camera wave of `src/main/cameraWave.c` |

## Lights

File: `src/main/xgl_light.c`

Models are lit by a **light set**: six directional lights, two ambient
colours along an axis, shadow directions and three point lights. The light
module defines the default set that every owner of a light set starts from.
It also contains a complete system that builds a light set for a given
position from a **light pack**, an animated list of light sources with
shapes. In this build no code registers a light pack or builds a set from
one, so that part is present but unused.

### The light set

`XglLightSet` is `0x180` bytes (24 quadwords) and is declared in
`include/main/sv_get_image_item.h`. The model library loads it into VU1 when it
draws a lit model ([pxy.md](pxy.md)).

| Offset | Field | Meaning |
| --- | --- | --- |
| `+0x000` | `directions[6]` | Direction of each directional light |
| `+0x060` | `viewDirection` | The axis of the two-colour ambient light |
| `+0x070` | `colors[6]` | Colour of each directional light |
| `+0x0D0` | `ambientColor` | Ambient colour on the side the axis points to |
| `+0x0E0` | `ambientColorLower` | Ambient colour on the opposite side |
| `+0x0F0` | `shadows[3]` | Shadow directions |
| `+0x120` | `pointPositions[3]` | Positions of up to three point lights |
| `+0x150` | `pointColors[3]` | Colours of the point lights |

The debug dump `lightSetLogDump` of `src/main/sv_scene_flags.c` prints a light
set with the labels `"sDir"`, `"sCol"`, `"sSha"`, `"sPntP"` and `"sPntC"`,
the original short names of the directions, colours, shadows, point
positions and point colours.

### The default lights

`xglLightSetDefaults(set)` fills a set with the engine's standard lighting.
The first call computes it and keeps a copy in `gXglLightDefaultSet`
(`gXglLightDefaultsCached` set to 1). Later calls copy the cached set. Every
call also clears `xglLightColorScaleValid` (see [The colour scale](#the-colour-scale)).

| Element | Default |
| --- | --- |
| Light 0 | Grey 0.8, from the angles (-0.6982888, 0.53120846) |
| Light 1 | Grey 0.5, from the angles (2.3561945, 1.2733574) |
| Light 2 | Grey 0.5, from the angles (0.34906587, 3.7866313) |
| Lights 3 to 5 | Black, angle (pi / 2, 0) |
| Ambient axis | Angle (pi / 2, 0) |
| Both ambient colours | Grey 0.25 |
| Shadows, point lights | Zero |

The directions are written as two angles and converted in place by
`cfeDirectionFromAngles` into unit vectors, all seven of them. A key light
of 0.8 and two fill lights of 0.5 from widely different directions, plus a
flat ambient of 0.25, give an even, neutral lighting.

`xglLightPrepare` is the same function under another name: it calls
`xglLightSetDefaults` and passes on the set it received. The source
declares it without a parameter, while all three callers pass a light set.
The owners that start from the default set are:

| Owner | Call |
| --- | --- |
| The four studios | `xglLightPrepare` in `xglStudioReset` |
| The actor event light table | `xglLightPrepare` in `src/main/XenoActorEvent.c` |
| The light of a stage | `xglLightPrepare` in `src/main/stageState.c` |
| Each actor | `xglLightSetDefaults` in `src/main/xenoActor.c` |
| The model library state | `xglLightSetDefaults` in `src/main/nml_model_set.c` (twice) |
| The effect system | `xglLightSetDefaults` in `src/main/sv_get_image_item.c` |
| The E.S. battle and its map | `src/ov02/robo_battle.c`, `src/ov02/robo_map.c` |

### Light packs

A light pack is a block of data that starts with the three characters
`lxy` (`0x79786C` in the low bytes of its first word). It lists light
sources, each with a type and with animated parameters. The module reads
these fields of its header (`XglLightPack`):

| Offset | Field | Meaning |
| --- | --- | --- |
| `+0x00` | `signature` | `l`, `x`, `y` |
| `+0x10` | `name` | Name of the pack, 32 bytes |
| `+0x30` | `lightEntryCount` | Number of light sources |
| `+0x3C` | `keyOffset` | Offset of the array of current values, one `XglLightKey` per source |
| `+0xF0` | `lightEntryByteOffsets[]` | Offset of each source's entry |

Each source has an entry with its type, 20 channel type bytes and a data
stream, and one `XglLightKey` with its current values:

| Offset | Field | Meaning |
| --- | --- | --- |
| `+0x00` | `position` | Position of the source |
| `+0x10` | `rotation` | Rotation angles about x, y, z |
| `+0x20` | `extent` | Radii, slopes or box half sizes, by type |
| `+0x30` | `color` | Colour |
| `+0x40` | `coneAngle` | Full opening angle of a spot |
| `+0x44` | `penumbra` | Width of the soft edge of a spot, in radians |
| `+0x48` | `intensity` | Multiplier for the colour |

**The pack table.** `xglLightPackTable` has 16 slots, each a pack pointer
and a reference count. `xglLightPackRegister(pack)` checks the signature.
If the pack is already registered it adds a reference and returns 2.
Otherwise it takes the first free slot and returns 1. It returns 0 for a
wrong signature or a full table. `xglLightPackRelease(pack)` drops a
reference and frees the slot when the count reaches zero.
`xglLightPackTableInit()` and `xglLightPackTableClear()` empty the table.

**Evaluation.** `xglLightPackEvaluateAll(time)` calls
`xglLightPackEvaluate(pack, time)` for every registered pack. That
function fills the 20 floats of each source's key, channel by channel,
from the entry's stream:

| Channel type | Value |
| --- | --- |
| 1 | A curve. The stream is aligned to 16 bytes and `xglLightPackSampleCurve` samples it at `time` |
| 2 | The next float of the stream |
| 3 | 0.0 |
| 4 | 1.0 |
| other | Unchanged |

A curve has a key count, a minimum and a maximum time and rows of keys.
`xglLightPackSampleCurve` converts the time to 24.8 fixed point, clamps it to
the curve's range and interpolates with `pxyInterpolateKeys` of the model
library, with a key weight of 0.2.

**Building a light set.** `xglLightPackBuildByName(set, name, receiver)`
looks the pack up by name and calls
`xglLightPackBuildLightSet(pack, set, receiver)`. The receiver is the
world position of the object to be lit. Local sources count only when the
receiver is inside their range. The function clears the set and makes two
passes. The first handles the types below 19 and stops at the first source
of a higher type. The second handles the types from 19 upward.

| Type | Kind | Effect |
| --- | --- | --- |
| 1 | Ambient | Both ambient colours are colour times intensity |
| 2 | Two-colour ambient | `ambientColor` is colour times intensity, `ambientColorLower` is `extent` times intensity, and the axis is (0, 0, -1) rotated by the key |
| 3 | Point, as ambient | Added to both ambient colours when the receiver is in range |
| 4 | Box, as ambient | Added to both ambient colours when the receiver is in the box |
| 6 | Spot, as ambient | Added to both ambient colours when the receiver is in the spot |
| 7 | Cone, as ambient | Added to both ambient colours when the receiver is in the cone |
| 8 | Directional | A slot candidate, direction (0, 0, 1) rotated by the key |
| 9 | Colour scale | Colour times intensity goes to `xglLightColorScale` and `pxySetColorScale` |
| 10 | Shadow direction | `shadows[0]` is (0, 0, 1) rotated by the key |
| 11 | Shadow from a point | `shadows[0]` is the unit direction from the receiver to the source |
| 19 | Point light | The next of the three point lights: position, and colour times intensity times 128 |
| 20, 35 | Point | A slot candidate in the direction of the source |
| 21 | Box | A slot candidate |
| 23 | Spot | A slot candidate |
| 24 | Cone | A slot candidate |

The rotation of a key is applied on the matrix stack as z, then y, then x.

**Light shapes.** Four functions compute the colour a source gives at the
receiver and return 0 when the receiver is outside.

- `xglLightPointColor` gives the full colour inside the radius `extent.x`
  and fades it linearly to zero at `extent.y`.
- `xglLightSpotColor` rotates the axis (0, 0, -1) by the key and takes the
  angle (`acos` of the dot product) between it and the direction to the
  receiver. Beyond half of `coneAngle` there is no light. Within the last
  `|penumbra|` radians the colour fades.
- `xglLightBoxColor` brings the receiver into the box's unit frame
  (position, rotation, scale by `extent`). The receiver must lie within -1
  to 1 in x and y and at z of 0 or less. The colour fades within one unit of
  the four side faces. The light comes along the box's z axis.
- `xglLightConeColor` brings the receiver into a cone's frame scaled by
  `extent.y` and `extent.z` and compares its distance from the axis with the
  inner slope `extent.x / extent.z` and the outer slope
  `extent.y / extent.z`. Between the two slopes the colour fades. Beyond
  the end caps it measures from the end of the axis.

**The six slots.** `xglLightSlotsInsert(slots, color, direction)` takes the
largest colour component as the strength of a candidate. If it is stronger
than the weakest of the six slots, the candidate replaces it, its direction
is normalised (a zero direction becomes (0, 0, 1)) and the weakest slot is
searched again. After both passes the six winners are copied into `colors`
and `directions`, with the w of each colour set to 0. A pack can hold any
number of sources, and each object gets the six that matter most where it
stands.

```mermaid
flowchart TB
    T["xglLightPackEvaluateAll(time)"] --> K["keys: position, colour,<br/>shape, intensity of each source"]
    K --> B["xglLightPackBuildLightSet(pack, set, receiver)"]
    B --> P1["pass 1: types below 19"]
    P1 --> AMB["ambient colours and axis"]
    P1 --> SH["shadows[0]"]
    P1 --> CS["colour scale"]
    P1 --> SL["slot candidates, type 8"]
    B --> P2["pass 2: types 19 and up"]
    P2 --> PT["up to 3 point lights, type 19"]
    P2 --> SL2["slot candidates when<br/>the receiver is in range"]
    SL --> INS["xglLightSlotsInsert"]
    SL2 --> INS
    INS --> SIX["six strongest lights"]
    AMB --> SET["XglLightSet"]
    SH --> SET
    PT --> SET
    SIX --> SET
```

### The colour scale

A type 9 source sets `xglLightColorScaleValid` and stores its colour in
`xglLightColorScale`. `xglLightColorScaleGet()` returns that colour while the flag
is set, and 0 otherwise. It has no caller. `xglLightColorScaleInvalidate()` clears the
flag. `pxyFlush` of the model library calls it at the end of every frame, and
`xglLightSetDefaults` and `xglLightPackBuildByName` clear it too.

### Debug outlines

`xglLightPackDebugDrawAll()` walks all registered packs and calls a helper
for each source by type: `xglLightPackDebugBox` (types 4, 5, 21, 22),
`xglLightPackDebugSpot` (6, 23), `xglLightPackDebugCone` (24),
`xglLightPackDebugDirectional` (8, 10), `xglLightPackDebugPoint` (3, 20,
35), `xglLightPackDebugMarker` (11, 19), `xglLightPackDebugAxis` (2) and
`xglLightPackDebugEmpty` (1). The helpers transform outline points (the
corners of a unit square, an arrow, axis tips) by the source's position,
rotation and extent and draw nothing. `xglLightPackDebugDrawAll` has no
caller.

### Small helpers of the file

The file also holds four helpers of general use:

| Function | Result |
| --- | --- |
| `xglFRand()` | The next value of the VU0 random register (`vrnext`), a float from 1 up to 2 |
| `xglFRandSeed(seed)` | Seeds the VU0 random register (`vrinit`). The main menu seeds it with the seconds of the console clock |
| `F2I(x)`, `I2F(i)` | Float to integer and back through the FPU conversion instructions |
| `xglSin(a)`, `xglCos(a)` | Sine and cosine computed by the resident VU0 microprogram (entries `D_20` and `D_E8`) |

## Culling

File: `src/main/face_point.c`

Large stages contain walls that hide whole rooms. The culling module lets a
stage place up to ten **culling volumes**, rectangles in space, and skips
every model whose bounding sphere lies completely behind one of them as
seen from the camera. It is occlusion culling with hand-placed occluders.
The file name refers to `_FacePoint`, one of its geometry helpers.

### The culling volume

`CullingVolume` is `0x160` bytes:

| Offset | Field | Meaning |
| --- | --- | --- |
| `+0x000` | `position` | Centre of the rectangle |
| `+0x010` | `rotation` | Rotation angles |
| `+0x020` | `scale` | Half sizes |
| `+0x030` | `normalizedDirection` | The facing direction, unit length |
| `+0x040` | `transform` | Unit square to world |
| `+0x080` | `inverseTransform` | World to unit square |
| `+0x0C0` | `cullingCorners[4]` | The four corners in world space |
| `+0x100` | `occlusionPlanes[5]` | The face plane and four side planes, in camera space |
| `+0x150` | `occlusionDepth` | The nearest corner depth from the camera |
| `+0x154` | 12 bytes | Padding up to the `0x160`-byte stride of the volumes. No code reads or writes it |

`xglCullingVolumeSetup(volume)` builds the transform on the matrix stack as
translation, rotation about z, y and x, and scale, saves it and its inverse,
computes the facing direction and transforms the four corners of the square
from -1 to 1 into world space.

### The occlusion test

For each camera and volume, `setup_occlusion(volume, camera)` moves the four
corners into camera space (with z negated so that depth is positive),
stores the smallest depth in `occlusionDepth` and builds five planes with
`plane_from_points`: the plane of the rectangle, and four planes through
the eye (the camera-space origin) and each edge. The winding is chosen so
that the planes face the same way whichever side of the rectangle the
camera sees.

`check_occlusion(volume, camera, sphere)` moves the sphere centre into
camera space and treats its w as the radius. The sphere is hidden when its
nearest depth (z minus radius) is beyond `occlusionDepth` and it lies at
least one radius inside all five planes, that is behind the rectangle and
within the pyramid from the eye through its edges.

`xglCullingCheck(camera, sphere)` runs both for every volume of the loaded
map and returns 1 at the first volume that hides the sphere. It tests only
while `gCullingSuspended` is 0. `xglCullingSuspend()` sets the flag to 1 and so
suspends the culling, and `xglCullingResume()` sets it back to 0 and lets
the culling run. The names of the two functions say the opposite of what
they do. The script machine calls `xglCullingSuspend` at the start of its soft
reset restart (`battleRequestRun` in `src/main/sb_vm.c`) and
`xglCullingResume` at its end, so culling is suspended during the
restart. The battle overlay's test program does the same.

The model library calls `xglCullingPollCheck(camera, sphere)`, a wrapper of
`xglCullingCheck`, after a model has passed the camera's clip planes, when
the model header has flag 2. `xglCullingVolumeCount()` returns the number of
loaded volumes and is used by the same code. `xglCullingIdleHook()` is an
empty function it also calls. The clip tests are described on
[pxy.md](pxy.md).

```mermaid
flowchart TB
    M["model, bounding sphere"] --> C1["camera clip planes<br/>planeSet of the volume"]
    C1 -->|"outside"| SKIP["not drawn for this studio"]
    C1 -->|"inside, header flag 2"| CC["xglCullingPollCheck"]
    CC --> EN{"gCullingSuspended == 0?"}
    EN -->|"no"| DRAW["drawn"]
    EN -->|"yes"| LOOP["for each culling volume"]
    LOOP --> SU["setup_occlusion:<br/>corners to camera space,<br/>depth, 5 planes"]
    SU --> CO["check_occlusion"]
    CO -->|"behind and inside"| SKIP
    CO -->|"not hidden"| LOOP
    LOOP -->|"no volume hides it"| DRAW
```

### The culling map

The volumes of a stage are kept in `gCullingVolumeTable[1]`, a `CullingMap`
with a name of 32 bytes, ten volumes, a count and a pointer to an index
list.

`xglCullingMapLoad(record)` loads the volumes of a culling record. A
record has flags at `+0x08`, a name at `+0x10` and the offset of a volume
block at `+0x100`. When the flags have a bit of `0x81`, the function copies
the name and appends every volume of the block. Each volume is converted on
the way: its rotation about x gains a quarter turn (pi / 2), and its scale
is halved with the y and z scales exchanged. The rectangles are thus stored
lying in the record and stand up when loaded. Then `xglCullingVolumeSetup`
prepares the volume. The function does not check the limit of ten volumes.

The stage set-up of `src/main/stageState.c` calls `xglCullingMapLoad` with
entry 0 of the stage's scene data archive, so the culling record travels
with each map ([maps-and-collision.md](../game/maps-and-collision.md)).
`xglCullingMapClear()` sets `gCullingSuspended` to 0, empties the map and its
name. The scene code, the culling test program and the minigame call it.

| Function | Effect | Callers |
| --- | --- | --- |
| `xglCullingRecordQuery(record)` | When the flags have a bit of `0x81` and the name is the loaded map's, clears the map | none |
| `xglCullingMapCreate()` | Appends a base volume (position 0, rotation 0, scale 1) while there are fewer than ten | none |
| `xglCullingMapDisp()` | Passes each volume to `xglCullingVolumeDisplay`, which is empty | none |
| `xglCullingIndexListScan()` | Walks the index list up to its first negative entry and does nothing with it | none |
| `check_culling_map(name)` | Looks a name up in `gCullingMapNameTable` | none |

`gCullingMapNameTable` at `0x00541B70` is a table of 13 named rows and an end
row: `E2_ELS04`, `E2_SUI02`, `E2_EXB06`, `E2_EXB05`, `E2_EXB02`,
`E2_RAV03`, `E2_MID02`, `E2_MIL02`, `E2_VEC02`, `E2_UMN01`, `E2_DYU01`,
`E2_KUK06` and `E2_MIL06`. The `E2_` prefix marks map names of the
previous episode, and the other two columns of each row are only tested for
being non-zero. The table is the leftover of a list of maps with culling
from that game. The search has no caller, and the maps of this game carry
their culling volumes in their own data.

The rest of the file holds geometry helpers that only the culling code
calls: `_FacePoint` (the intersection of a line with a plane), `_CheckLine`,
`plane_from_points` (the plane through three points), and
`_ApplyMatrix33`, `applyMatrixPoint` and `_ApplyMatrix2Mat` (a vector times the
rotation part of a matrix, a point times a matrix, and a point through two
matrices). They use VU0 vector instructions for the products.

## Math helpers

Files: `src/main/xgl_2.c`

`xgl_2.c` is the general maths file of the engine. It works on `Vector4` (four
floats, 16 bytes) and `Matrix4` (four rows) and does most of the work on VU0,
either with inline vector instructions or by calling small programs of the
resident VU0 microprogram. The maths library as a whole, with the current
matrix of `src/main/xgl_cur_matrix.c`, is described on [math.md](math.md).
This section lists what `xgl_2.c` provides.

| Group | Functions | Notes |
| --- | --- | --- |
| Angles | `xglAtan2`, `xglWrapAngleSigned`, `xglWrapAnglePositive`, `xglEulerFromRotation` | `xglAtan2` is a polynomial approximation used in six files. The wraps bring an angle into -pi to pi or 0 to 2 pi. `xglEulerFromRotation` takes Euler angles from a rotation matrix (camera solver, actor events) |
| Memory copies | `xglMemCopy64`, `64b`, `16`, `16b`, `8`, `8b`, `4`, `4b`, `2`, `2b` | Copies in units of 64, 16, 8, 4 and 2 bytes, forward and backward. The packet state code uses the 64 and 16 byte forms |
| Vectors | `xglVectorScale`, `ScaleAdd`, `ScaleSub`, `Div`, `MulAdd`, `MulSub`, `DivAdd`, `DivSub`, `Inter` (each also as an `XYZ` form that keeps w) | Component arithmetic and linear interpolation |
| Products | `xglVectorInner4`, `xglVectorOuter`, `xglVectorOuterNormal`, `xglTriangleOuter`, `xglTriangleNormal` | Dot and cross products, the normal of a triangle |
| Lengths | `xglVectorLength`, `xglPointLength`, `xglPointLengthXZ`, `xglVectorNormal` | Length, distance of two points, horizontal distance, normalisation |
| Projection | `xglRotTransPers`, `xglRotTransPersScreen` | A point through a studio camera to GS coordinates. The screen form subtracts `0x700` and `0x720` (1792, 1824) to give pixels, as in [Projecting points with the active camera](#projecting-points-with-the-active-camera). The E.S. menu uses it |
| Matrices | `xglMatrixUnit`, `Unit4s`, `Mul`, `Reverse`, `Inverse`, `Scale`, `Trans`, `RotV`, `RotX`, `RotY`, `RotZ` | Matrices in memory. `xglMatrixInverse` is used in ten files |
| Matrix stack | `xglMatrixStackUnit`, `Mul`, `Reverse`, `Inverse`, `Scale`, `Trans`, `RotV`, `RotX`, `RotY`, `RotZ`, `Frustum`, `Save`, `Load`, `PushUnit`, `Push`, `Pop`, `MulVector`, `RTPS` | A matrix stack held in VU0. The top lives in the registers vf28 to vf31 |
| Quaternions | `xglMatrix2Quaternion`, `xglQuaternion2Matrix` | Conversions used by the effect and animation code |
| Directions | `xglVectorLookRotation`, `xglDirectionToRotation` | Rotation angles that point along a direction (E.S. code, move scripts) |
| Tests | `xglWithinTolerance`, `xglPointWithinRadius` | Closeness tests of numbers and points |
| Random | `xglSRandInit`, `xglSRand`, `xglLRand` | See below |

### The VU0 matrix stack

The matrix stack is the main tool for building transforms. Every stack
function sets VU0 register `vi27` to the address of a small program in VU0
micro memory and starts it with `vcallmsr`, after loading its arguments into
`vf4` to `vf7`. The top matrix stays in `vf28` to `vf31`, so a chain of
calls never touches main memory until `xglMatrixStackSave` stores the result.

`xglMatrixStackUnit()` sets the top to the identity. `Trans`, `RotX`,
`RotY`, `RotZ`, `RotV` (about an axis), `Scale` and `Mul` multiply the top by
a translation, a rotation, a scale or a given matrix. The callers rely on
this: the camera builds its matrix as Unit, Trans, RotY, RotX, RotZ, and the
culling volume as Unit, Trans, RotZ, RotY, RotX, Scale. `Inverse` and
`Reverse` replace the top with its inverse or its transpose.
`xglMatrixStackFrustum(left, right, bottom, top, near, far)` writes the six
values to VU0 data memory at `0x11004800` and runs the frustum program
(entry `D_4A8`), which multiplies the top by a perspective matrix.
`Save` and `Load` copy the top to and from memory. `PushUnit`, `Push` and
`Pop(n)` keep earlier matrices in VU0 memory. `MulVector(out, in)` transforms
a vector by the top and `RTPS` projects one.

```mermaid
sequenceDiagram
    participant C as caller
    participant S as stack functions
    participant V as VU0 microprogram
    C->>S: xglMatrixStackUnit()
    S->>V: vi27 = unit entry, vcallmsr
    C->>S: xglMatrixStackTrans(position)
    S->>V: vf4 = position, vcallmsr
    C->>S: xglMatrixStackRotY(yaw)
    S->>V: vf4 = yaw, vcallmsr
    Note over V: top matrix in vf28..vf31
    C->>S: xglMatrixStackSave(matrix)
    S-->>C: sqc2 vf28..vf31 to memory
```

The microprogram is `xglVu0ResidentMicroprogram` at `0x00516B20`.
`xglGeometryInit()`, step 8 of the start-up, seeds the VU0 random register
with 0.1 (`vrinit`), seeds the integer generator with `0x12345678` and sends
the microprogram to VU0 with `xglDmaDirectSrcChain(0, ...)`. From then on the
sine, cosine, frustum and stack programs are resident.

### Random numbers

`xglSRand()` is a linear congruential generator on a 64-bit state:
`state = state * 1103515245 + 12345`, returning bits 16 to 30 (0 to 32767).
It is used in 29 files: effects, enemy behaviour, the minigame and others.
`xglLRand()` makes two steps and combines them into 32 bits.
`xglSRandInit()` puts the seed back to `0x12345678`. Because the seed is
fixed at start-up, the integer sequence is the same at every boot until
something reseeds it. The float generator `xglFRand` of `xgl_light.c` uses
the separate VU0 random register.

## Matrices from axes and VU1 register reads

Files: `src/main/xgl_matrix_axes.c`, `src/main/xgl_vu1_regs.c`

These two files hold a few more maths functions and three register dumps.

| Function | File | Result | Callers |
| --- | --- | --- | --- |
| `xglMatrixFromAxes(m, a, b, c)` | `xgl_matrix_axes.c` | A matrix whose rows are the three axes, each negated and normalised, then transposed | The water packet sender (`src/main/waterPacketSend.c`) |
| `xglMatrixTranspose(out, in)` | `xgl_matrix_axes.c` | The transpose of a matrix | internal |
| `xglAtan2Angle(x, y)` | `xgl_vu1_regs.c` | The angle of a 2D vector in the range 0 to 2 pi. An x of exactly 0 is replaced by `1e-5` | The motion solver, the glow test actor |
| `xglVu1ReadFloatRegisters()` | `xgl_matrix_axes.c` | Reads the 32 VU1 float registers | none |
| `xglVu1ReadIntegerRegisters()` | `xgl_vu1_regs.c` | Reads the 16 VU1 integer registers | none |
| `xglVu1ReadControlRegisters()` | `xgl_vu1_regs.c` | Reads the 16 VU1 control registers | none |

The VU1 registers are visible to the EE through a window in VU0 data
memory: the float registers at `0x400` (32 quadwords), the integer
registers at `0x420` and the control registers at `0x430` (16 each, in
quadword units). The three read functions load every register and discard
the values. They look like the remains of a register dump whose output was
removed.

## Aim angles

File: `src/main/xglVectorAngles.c`

`xglVectorToAngles(angles, target, base, pitchLimits, yawLimits)` computes
the angles that turn something at `base` toward `target`. It normalises the
direction, takes the yaw as `xglAtan2(-dx, -dz)` (the engine's forward is the
negative z axis) and clamps it to `yawLimits`. Then it turns the direction
back by the clamped yaw and takes the pitch from the turned vector, clamped
to `pitchLimits`. The results go to `angles[1]` (yaw) and `angles[0]`
(pitch), with `angles[3]` set to 1. Its caller is the camera tracking code of
`src/main/cameraTrack.c` ([cameras.md](../game/cameras.md)).

`xglIsBetweenOnWideAxis(start, end, point)` returns 1 when `point` lies
between the two ends on whichever of x and z the ends differ more in.
`intPairOrder(a, b)` swaps two integers so that the first is not greater.
Neither has a caller.

## Points and segments

Files: `src/main/xglPointSegment.c`, `src/main/segmentPick.c`

These helpers place points relative to other points and lines.

| Function | Result | Callers |
| --- | --- | --- |
| `xglPointAddRotatedOffset(out, base, angles, offsetZ)` | `base` plus the vector (0, 0, `offsetZ`) rotated by the yaw and then the pitch of `angles`: a point at a distance in front of or behind `base` | The camera module (`src/main/cameraModule.c`) |
| `xglPointProjectOnLine(out, start, direction, point)` | The projection of `point` onto the line through `start` with the unit `direction`: the foot of the perpendicular | `segmentPick.c` |
| `xglPointClampToSegment(out, start, end, point)` | The nearest point of the segment to `point`: the foot of the perpendicular, or the nearer end when the foot is outside | The spline segments (`src/main/segmentSpline.c`) |

The parameter names of `xglPointProjectOnLine` in the source
(`segmentStartPoint`, `offsetVector`, `segmentEndPoint`) suggest a segment,
but the third argument is a direction and the fourth is the point that is
projected.

`segmentPick.c` finds where a sphere meets a list of segments. It keeps an
axis and a sign in two variables of the file:

1. `xglSegmentSelectAxis(points)` picks z when the two given points differ
   in z, otherwise x, and the sign +1 when the second point is lower on that
   axis than the first, otherwise -1. The sign is the direction of travel
   along the axis.
2. `xglSegmentSphereHit(out, points, count, origin, radius)` walks the
   segments (`points[0]`, `points[1]`), (`points[2]`, `points[3]`) and so
   on. For each it projects `origin` onto the segment's line, and when the
   foot is closer than `radius` it computes the two points on the line at
   distance `radius` from `origin` (the foot plus and minus
   `sqrt(radius² - d²)`). A point counts when it lies between the two ends
   on the axis and ahead of both the foot and `origin` in the direction of the
   sign. The first such point is written to `out` and the function returns
   1.
3. `xglPointListFindDistance(out, points, count, origin, distance)` returns
   the point ahead of `origin` whose distance from it is closest to
   `distance`.
4. `xglPointListFindAxisExtreme(out, points, count)` returns the point
   farthest along the axis in the direction of the sign.

The user is `mapProbeSegmentTest` in `src/main/mapProbe.c`. It collects up to
80 hit points of a probe segment against a map record in the scratchpad,
selects the axis from the probe segment and then tries the three searches
in order: a sphere hit (result 2), a point at the given distance (result
1) and the farthest point (result 1). It returns -1 when the probe hits
nothing. The maps are described
on [maps-and-collision.md](../game/maps-and-collision.md).

## Other parts of xgl

The remaining files of the library have their full description on other
pages. This section says what each part does for the rest of `xgl` and where
it is described.

### Files and the disc

Files: `src/main/xgl_cd.c`, `src/main/xglCdReadQueue.c`, `src/main/xglCdReadRing.c`

The disc part finds files on the DVD, reads them into memory in the
background and loads the overlays and the IOP modules. `xglCdInitial()` sets
it up at start-up, `xglCdSifLoadModule` loads the IOP modules listed in
[Start-up of the library](#start-up-of-the-library) and
`xglCdLoadOverlay(n)` loads overlay `n` over the overlay area before the title
loop or a screen calls into it. File reads go through a queue
(`xglCdReadQueueAdd`, `xglCdReadQueueService`) and a ring of read slots, and
`xglCdControlThread` advances them once per frame, as described in
[The disc step](#the-disc-step). Files are found by name inside the game's
archives (`xglCdArcFileFind`, `xglCdArcDirectoryWalk`). The same file also
reads the console clock (`xglClockRead`, with its BCD conversion
`BCD2INT`). All of this is described on
[files-and-resources.md](../architecture/files-and-resources.md).

`src/main/xglDebugFile.c` belongs to the same page. It holds the timer 0
helpers `xglTimer0Reset` and `xglTimer0Get` (the 16-bit count at `0x10000000`),
`xglGetLanguageCode`, which returns a two-letter code from the table
`jp`, `jp`, `us`, `en`, `de`, `fr`, `it`, `es`, `zh`, `ko` by the language
setting (0 meaning `us`), and three debug file functions that only print
`"Don't use xglDebFileSize()"` and similar texts and stop. Those texts keep
the original names of the debug file interface, which this build has
switched off.

### Memory cards, the clock and JPEG

Files: `src/main/xgl_mc_request.c`, `src/main/xgl_jpeg.c`, `src/main/optionsSceneReturn.c`

`xglMcRequest` queues a memory card operation and `xglMcMain` runs the
queue: card checks, directory scans, creating, loading and saving the game
files with their icon files (`/icon.sys`, `/system.ico`, `/copy.ico`,
`/delete.ico`). `xglMcInitial` (which sits in `src/main/xgl_1.c`) starts the card
library at boot. `xgl_jpeg.c` is a complete baseline JPEG encoder and decoder
(`xglJpegEncode`, `xglJpegDecode`) with the DCT, quantisation and Huffman
stages. Its users are the logo screen, the narration and movie screens,
the decode screen, the stream player, the save screen, the picture loader
of `src/main/jpegLoad.c` and the battle overlay. `optionsSceneReturn.c`
holds the reset of the game options (`xglMcOptionsReset`, among them the
vibration byte of [Vibration](#vibration)) and play-time helpers. These
files are described on [save-data.md](../architecture/save-data.md).

### Text

Files: `src/main/xgl_font.c`, `src/main/xglFontDraw.c`, `src/main/xglFontEscape.c`,
`src/main/xglFontQueue.c`

The text part loads the font at start-up (`xglFontInitial`), lets any code
print strings with colour and control escapes during a frame, and turns the
queued text into packets in `xglFontUpdateState` during the render step.
`xglFontQueue.c` adds the small sprites that menus draw with the text:
cursors, gauges, bars and frame caps. `xglFontFlush` is called at the end of
the 2D completion list ([The completion list](#the-completion-list)). The
whole subject is on [fonts-and-text.md](fonts-and-text.md).

### Rendering and packets

Files: `src/main/xgl_render.c`, `src/main/Packet.c`, `src/main/xglDirectQueueRecords.c`

The renderer owns the frame buffers, the display and draw environments, the
frame pacing of [The render step](#the-render-step), the clear and fade
packets and the 21 final packet callbacks of `gRenderStateBlock` at
`0x004C8390`. Systems hook their late drawing into these slots: slot 9 is
the battle's (`RENDER_FINAL_CALLBACK_BATTLE`), slot 10 holds the 2D completion
list of the menus and is also used by the range indicator of
`src/main/njPlane.c`. `Packet.c` holds the double-buffered VIF1 packet that
all 3D drawing writes into, set up by
`xglPacketInitDoubleBuffer(0xB00000, 0x180000, 50.0f)` and sent each frame
with `xglDmaDirectSrcChain(1, ...)`. `xglDirectQueueRecords.c` adds texture
transfers, image uploads and lines to a direct queue. All of this is
described on [rendering.md](../architecture/rendering.md).

### Movies

Files: `src/main/xgl_1.c`, `src/main/eventClusterRecords.c`

`xgl_1.c` holds an IPU movie decoder: `xglMovieOpen`, `xglMoviePlay`,
`xglMovieRewind` and `xglMovieIpuReset`. It programs the IPU DMA channels
3 and 4 with its own register writes (`myDmaDirectFromIPU`, `setD3_CHCR`,
`setD4_CHCR`) and holds all DMA channels while it writes a channel
register. None of these functions is called from outside the file. The
movies of the game are played by the Sofdec player of
`src/main/moviePlayer.c`, which the render step serves through
`mwPlyExecServer`. `eventClusterRecords.c` holds drive and ready-status flags
that the event viewer reads and sets, together with accessors of actor
records. Both are described on
[cutscenes.md](../scripting/cutscenes.md).

## Who uses xgl

The table lists the main links between `xgl` and the rest of the game.

| System | What it uses |
| --- | --- |
| Boot and title ([title-and-boot.md](../game/title-and-boot.md)) | `InitializeSystem`, `xglCdLoadOverlay`, the first frame by hand, `xglPadSetDefaults` |
| Field ([field.md](../game/field.md)) | `xglSleep`, `VibrationEngine`, the active camera of studio 0, `PadData` |
| Game cameras ([cameras.md](../game/cameras.md)) | Studio cameras in state 4, `xglVectorToAngles`, `xglPointAddRotatedOffset`, `xglStudioCameraVectorFromScale` |
| Model library ([pxy.md](pxy.md)) | The active cameras of the four studios, clip planes, culling, light sets, `xglLightColorScaleInvalidate` |
| Effects ([sef.md](sef.md)) | Projection to the screen, offsets in the camera plane, light sets, `xglSRand` |
| Menus and 2D screens ([main-menu.md](../game/main-menu.md), [ui-windows.md](ui-windows.md)) | The menu frame step, the menu pad status, the pulse counter, the completion list, the vibration option |
| Scripts ([natives.md](../scripting/natives.md)) | The natives `padRead`, `analogRead` and `vibration`, culling suspended during a soft reset restart |
| Maps ([maps-and-collision.md](../game/maps-and-collision.md)) | The culling record of a stage, the segment and sphere searches of the map probe |
| Battle and E.S. battle ([battle.md](../game/battle.md), [es-battle.md](../game/es-battle.md)) | `xglSleep`, final callback slot 9, the pad tests, `xglPadGetAnalog`, light sets |
| Cutscenes ([cutscenes.md](../scripting/cutscenes.md)) | `gStudioEntrySkip`, `gVsyncsPerFrame` 1 during movies, the Sofdec server in the render step |
| Minigame ([hakox.md](../game/minigames/hakox.md)) | Free cameras in all studios, then camera 0 in state 4, `Vibration_Stop`, `xglCullingMapClear` |
| Debug programs ([debug-tools.md](../game/debug-tools.md)) | The free and look-at cameras on port 1, the pad override, the pad tests |

```mermaid
flowchart LR
    subgraph XGL["xgl"]
        SL["xglSleep"]
        PD["PadData"]
        ST["studios and cameras"]
        LS["light sets"]
        CU["culling"]
        VI["vibration"]
        MA["maths"]
    end
    FIELD["field loop"] --> SL
    MENU["menu screens"] --> SL
    BATTLE["battle overlay"] --> SL
    PD --> FIELD
    PD --> MENU
    PD --> SCRIPT["script natives"]
    ST --> PXY["model library"]
    LS --> PXY
    CU --> PXY
    ST --> SEF["effects"]
    SCRIPT --> VI
    MENU --> VI
    MA --> PXY
    MA --> SEF
    MA --> CAM["game cameras"]
    CAM --> ST
```
