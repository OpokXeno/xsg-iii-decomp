# Rendering pipeline

Every picture of Xenosaga Episode III is built as one long list of commands per
frame, called a packet. The game writes the packet in main memory while it
runs the frame. At the end of the frame the render step closes the packet,
waits for the vertical sync, prepares the display and starts a DMA transfer
that feeds the packet to the PS2's vector unit and graphics chip. While the
hardware draws that packet, the game is already writing the next one into a
second buffer.

Several engine layers write into the same packet. The model library `pxy`
draws 3D models through VU1 microcode, `sef` draws effects, the font module
draws windows and text, the screen filters and the `gifState` modes draw
full-screen effects, the `nj` planes draw the newer 2D screens, and a number
of small users write raw GS register lists. The render module in
`src/main/xgl_render.c` ties them together. It owns the frame buffers and the
display, runs the hooks of the other layers in a fixed order, applies the
screen brightness and decides when the frame is over.

Episode III renders every frame at 512 x 448 pixels in 32-bit colour, but in
normal play it does not show that picture directly. At the start of each
packet a stretch pass copies the finished picture into a 640 x 448 display
buffer in 16-bit colour, with bilinear filtering and an alternating dither
pattern. The source calls this the scaled display mode. The FMV player uses
the same path, and the game turns it on at boot and keeps it on. The older
512-pixel mode with two 32-bit buffers that swap every frame still exists and
is used by the event viewer. Both modes run on the game's own thread, inside
`xglSleep`, which every game loop calls once per frame.

[← Back to the overview](../README.md)

## Source files

| File | Contents |
| --- | --- |
| `src/main/xgl_render.c` | The render state `gRenderStateBlock`, the draw, display and clear environments, the two display modes and the stretch pass, the page swap, the vsync callback and the wait for the hardware, the final packet callbacks, the global fade and the screen brightness pass, the render step `xglRenderMove` and the frame entry `xglRenderFrame` |
| `src/main/Packet.c` | The two packet halves, `xglPacketInitDoubleBuffer`, `xglPacketMove` with the overflow check, `xglPacketSend`, the texture set upload `xglPacketTextureTrans`, and two data tables with no reader |
| `src/main/xglDirectQueueRecords.c` | Small users of the direct queue: texture uploads with a texture flush, image loads into the texture area, the two-half image sprite of the picture viewer, screen lines for the panels, a projected world line, and the JPEG file decoder `xglJpegLoadDecode` |
| `src/main/gs_packet_setup.c` | The scratchpad batch `xglPacketScratch*`, `gsMakeFrame` and `gsFramePageTexture` (register values for the three frame pages), the two OV04 fade bands, a flat sprite, plus unrelated helpers: a scripted camera initialiser, a two-line geometry helper, a debug print, a string compare and a word counter |
| `src/main/draw_list.c` | Slot helpers of the effect draw list `svDrawList`, and `resetWaitForPad` |
| `src/main/pxyFrameFill.c` | Four full-screen passes on the alpha channel and the depth buffer that the model passes use as masks, and `pxyDrawWorldLine` |
| `src/main/debugDraw.c` | A vector font of line-strip glyphs and the functions that draw text with it through the direct queue |
| `src/main/pxyProfile.c` | Named timers on EE timer 1 and their on-screen list |
| `src/main/waterPacketSend.c` | The packet writers of the water surface: matrices and constants unpacked into VU1 memory, and the strips of the height grid |
| `include/gs.h` | GS register numbers, GIF tag constants, the `GS_SET_*` value macros and `GS_PUT` |
| `include/main/xgl_render.h` | `XglRenderStateBlock`, `GsAdPair`, `GsDispEnv` and the display register layouts, `XglClearPacket`, the callback slot constants |
| `include/main/Packet.h` | `XglPacket`, the packet record shared with Sony's `sceVif1Pk*` functions |
| `include/main/xgl_direct_queue.h` | `XglDirectQueueEntry`, one pair of the direct queue |
| `include/main/gs_packet_setup.h`, `include/main/pxyProfile.h`, `include/main/xglDirectQueueRecords.h` | Prototypes of the files above |

The page also describes parts of `src/main/pxy_packet_state.c` and
`src/main/nml_model_set.c` as far as they form the path from a model to the
packet, and the frame entry `xglSleep` in `src/main/control_entry.c`. Those
files belong to [pxy.md](../libraries/pxy.md) and
[title-and-boot.md](../game/title-and-boot.md). The DMA and interrupt code of
`src/main/xgl_dma.c` and `src/main/xgl_intc.c` is described in
[xgl.md](../libraries/xgl.md).

## The hardware path

The PS2 has no single graphics processor. Drawing goes through a chain of
units. The **EE** (Emotion Engine) is the main CPU that runs the game code.
The **DMA controller** copies data from main memory to the other units
without the CPU. **VIF1** is the interface in front of vector unit 1. It reads
a stream of VIFcodes and data, unpacks data into VU1 memory and starts VU1
programs. **VU1** is a small vector processor that runs microcode. The
microcode transforms and lights vertices and writes ready-to-draw GS packets
into its own memory. The **GIF** is the gateway to the **GS** (Graphics
Synthesizer), the rasterizer that owns 4 MiB of video memory and draws the
pixels.

The GIF accepts data from three paths. PATH1 is VU1 itself: the microcode
sends a GS packet from VU1 memory. PATH2 is VIF1 in direct mode: a `DIRECT`
or `DIRECTHL` VIFcode inside the VIF1 stream passes the following data
straight to the GIF. PATH3 is the GIF's own DMA channel, which sends GS
packets from main memory without VIF1.

The game uses all three. The frame packet is one DMA source chain on channel 1
and carries the first two paths. The model library uploads matrices and
constants with `UNPACK` VIFcodes and starts VU1 programs with `MSCAL` and
`MSCNT`. Many GS register changes also travel through VU1:
`nmlPacketAddGsFlush` unpacks a list of register writes into VU1 memory and
calls a kick entry of the current microcode, which passes the list to the GIF.
Text, windows, full-screen effects, the stretch pass, sprites and texture
uploads are written as direct blocks inside the same VIF1 stream. A few jobs
bypass the packet and send a small GS packet over the GIF DMA channel at once:
the clear sprites of the 512-pixel mode, the mode switch, the copy after a
hung frame, and the frame copy of the event viewer.

The draw and display environments take a fourth route. `sceGsPutDrawEnv` and
`sceGsPutDispEnv` from Sony's graphics library write them right after the
page swap, before the new packet starts, so every packet begins with the
drawing state that the render step chose.

The diagram below shows how the data flows from main memory to the screen.

```mermaid
flowchart LR
    EE["EE game code<br/>writes the packet"] --> MEM["packet half in main memory<br/>0x00B00000 or 0x00C80000"]
    MEM -->|"DMA channel 1<br/>source chain"| VIF1
    VIF1 -->|"UNPACK, MSCAL, MSCNT"| VU1["VU1 microcode"]
    VU1 -->|"kick, PATH1"| GIF
    VIF1 -->|"DIRECT / DIRECTHL, PATH2"| GIF
    SMALL["small GS packets<br/>clear sprites, mode switch, recovery"] -->|"DMA channel 2, PATH3"| GIF
    ENV["DrawEnv and DispEnv<br/>sceGsPutDrawEnv, sceGsPutDispEnv"] --> GS
    GIF --> GS["GS<br/>4 MiB video memory"]
    GS --> TV["display read circuits"]
```

### DMA channels

Two functions of `src/main/xgl_dma.c` start every transfer of this page.
`xglDmaDirectNormal(channel, address, count)` sends one plain block of
`count` quadwords, and `xglDmaDirectSrcChain(channel, address)` starts a
source chain that begins with the DMA tag at `address`. The render code uses
channel 1 (VIF1) for the frame packet and channel 2 (GIF) for the small
immediate packets. A source chain is a list of DMA tags in memory. Each tag
names a block of data and tells the controller where the next tag is. A `CNT`
tag is followed directly by its data, a `REF` tag points at data elsewhere in
memory, and an `END` tag closes the chain. The packet builder writes all
three through Sony's `sceVif1Pk*` functions. The channel table and the
interrupt handlers are described in [xgl.md](../libraries/xgl.md).

Several immediate senders build their GS packet in the scratchpad, the 16 KiB
of fast memory at `0x70000000`. Before the transfer they execute `sync` and
`FlushCache(0)`, so that the DMA controller reads the finished data and not
stale cache lines.

## The frame on the main thread

A game loop in Xenosaga Episode III is a plain loop on the main thread. The
field loop `Game` in `src/main/gameLoop.c` runs `while (xglSleep(),
gameRoutineStackRun())`. The logo and title screens of `OV01`, the menus,
the battle scene of `OV02` and the minigame of `OV04` have the same shape: do
the work of one frame, then call `xglSleep`. That function, in `src/main/control_entry.c`,
is three calls long.

1. `xglRenderFrame` runs the render step `xglRenderMove`, then
   `soundApplySettings`, then `xglPadRead`.
2. `xglCdControlThread` gives the disc code its turn (see
   [files-and-resources.md](files-and-resources.md)).
3. `xglStudioUpdate` moves the cameras (see [xgl.md](../libraries/xgl.md)).

None of this changes threads. `xglRenderMove` returns only after the wait for
the hardware and the vertical sync, so the call of `xglSleep` is also what
limits the frame rate.

The work of a frame falls into three groups. Game code runs first and mostly
records what should be drawn: models are submitted to `pxy`, text is queued
in the font module, effects are updated, small GS blocks are queued as direct
entries. Some users also write straight into the current packet at this time.
The render step then turns the recorded requests into packet data in a fixed
order, closes the packet and hands it to the hardware. Finally the hardware
draws the packet during the next frame while the game is already filling the
other buffer.

The sequence below shows one frame from the point of view of the main thread,
the interrupt handlers and the hardware.

```mermaid
sequenceDiagram
    participant G as Game loop
    participant R as xglRenderMove
    participant I as Interrupt handlers
    participant H as DMA, VIF1, VU1, GS
    Note over G: scripts, map objects, actors, effects<br/>pxy submissions, font queue, direct entries
    G->>R: xglSleep() calls xglRenderFrame()
    Note over R: sef 3D records, pxyFlush,<br/>21 final packet callbacks, font flush,<br/>global fade, brightness pass
    R->>R: xglPacketMove() closes packet N
    I-->>R: xglRenderVSyncCallback counts vertical syncs
    R->>H: xglRenderSyncWait() waits for packet N-1 and the vsync count
    R->>R: page swap or stretch block, mode switch
    R->>H: DrawEnv and DispEnv, clear sprites in the 512-pixel mode
    R->>H: xglPacketSend() starts packet N
    R->>G: return, then sound settings, pad, disc, cameras
    Note over H: draws packet N
    H-->>I: VIF1 interrupt at the two markers of packet N
    Note over G: builds packet N+1
```

## Packets

A packet is an `XglPacket` record plus one half of a packet buffer.
`InitializeSystem` in `src/main/control_entry.c` calls
`xglPacketInitDoubleBuffer(0xB00000, 0x180000, 50.0f)`. The two records are
`sPacketHalves[0]` and `sPacketHalves[1]` in `src/main/Packet.c`, at
`0x008BC260`. Their halves start at `0x00B00000` and `0x00C80000` and are
1.5 MiB each, so the second one ends at `0x00E00000`. The record is used
through Sony's `sceVif1Pk*` packet functions, so its first fields follow the
SDK's layout. `xglPacketHalfInit` is Sony's packet initialiser: it stores the
base address in the first two words.

| Offset | Field | Meaning |
| --- | --- | --- |
| +0x00 | `write_cursor` | Where the next DMA tag or VIFcode is written |
| +0x04 | `start` | Start of the half and of the DMA chain, the address `xglPacketSend` gives to the DMA controller |
| +0x08 | `directCode` | Address of the open `DIRECT` VIFcode while a direct block is open |
| +0x0c | `directState` | State of the open direct or unpack block |
| +0x10 | | Further words of the SDK record, not read by game code |
| +0x20 | `limit` | End of the chain area and start of the attribute area |
| +0x24 | `cursor` | Allocation cursor of the attribute area |
| +0x28 | `buffer` | Start of this packet's half |
| +0x2c | `bufferSize` | Size of the half, `0x180000` |

Each half is split into two areas by the third argument of
`xglPacketInitDoubleBuffer`, a percentage. The function clamps it to the
range 1 to 99, takes that share of the half, rounds it up to 16 bytes and
reserves it at the top. With the value 50 the split is in the middle, so each
area is 768 KiB. The lower area is the **chain area**: DMA tags, VIFcodes and
small inline data, written by the `sceVif1Pk*` functions upward from
`start`. The upper area is the **attribute area**: larger data that the chain
refers to with `REF` tags. Its `cursor` starts at `limit` and also grows
upward.

The diagram below shows the layout of the first half while it is being
written.

```
0x00B00000  buffer, start +----------------------------------------+
                          | chain area                             |
                          | CNT/REF tags, VIFcodes, UNPACK headers,|
                          | DIRECT blocks from the scratchpad      |
                          |               |                        |
                          |               v  grows upward          |
           write_cursor ->+----------------------------------------+
                          |              free                      |
0x00BC0000  limit         +----------------------------------------+
                          | attribute area                         |
                          | direct queue lists, matrices and model |
                          | state, copies of direct entries        |
                          |               |                        |
                          |               v  grows upward          |
                 cursor ->+----------------------------------------+
                          |              free                      |
0x00C80000  buffer + size +----------------------------------------+
                          | second half, the same layout           |
0x00E00000                +----------------------------------------+
```

The attribute area is where the direct queue builds its register lists (see
[The direct queue](#the-direct-queue)) and where the model library copies
data that the hardware reads a frame later. The allocators of the model
library, `nmlPacketSetAttributeData` and `nmlPacketSetAttributeAlloc16N`,
are described in [pxy.md](../libraries/pxy.md). Data copied there stays
valid until the packet has been drawn, so code can copy temporary data into
the packet and the hardware still reads the copy a frame later.

Two functions of `src/main/pxy_packet_state.c` report how full the current
packet is. `xglPacketUsedPercentBySize` divides the chain size reported by
`sceVif1PkSize` by the size of the chain area, and
`xglPacketUsedPercentByCursor` does the same for the attribute area. The
model passes in `src/main/nml_model_set.c` and the screen filters in
`src/main/filter.c` check both and stop adding work when either is above 85
percent. `pxyFlush` stores both values every frame for the debug displays.

`xglPacketGetCurrent` returns the packet being written in this frame. At the
end of the frame `xglPacketMove` closes it.

1. `sceVif1PkEnd` and `sceVif1PkTerminate` end the chain with an `END` tag.
2. `FlushCache(0)` writes the data cache back, so that the DMA controller
   sees the writes.
3. While `xglPacketSendMode` is not 0, it computes the share of the chain
   area that the packet used. At 99 percent or more it reports a failed
   assertion with the condition text `"fPacket<0.99f"`, the original source
   name `"Packet.euc.c"`, line 132 and the EUC-JP message
   パケットがオーバーしたので落としました ("the packet overflowed, so it was
   dropped"). The assertion handler is described in
   [memory.md](memory.md).
4. The closed packet becomes `pSendPacket` and its attribute cursor goes back
   to `limit`.
5. The other half becomes the current packet and `sceVif1PkReset` empties
   its chain.

`xglPacketSendMode` is 0 by default. `xglPacketSetSendMode` is the only
writer, and its only caller is a debug menu in `src/main/debugMenus.c` that
copies one of its loop flags into it (see
[debug-tools.md](../game/debug-tools.md)). In normal play the overflow check is
therefore off.

`xglPacketSend` starts the DMA with `xglDmaDirectSrcChain(1,
pSendPacket->start)` when a packet is waiting. The render step calls it right
after the new frame's environments are set up.

Each buffer goes through the same cycle every two frames, as the state diagram
below shows.

```mermaid
stateDiagram-v2
    [*] --> Writing: xglPacketInitDoubleBuffer or sceVif1PkReset
    Writing --> Closed: xglPacketMove
    Closed --> Sending: xglPacketSend
    Sending --> Idle: DMA and GS finish
    Idle --> Writing: the next xglPacketMove switches to it
```

Before a new packet is sent, `xglRenderSyncWait` asks `sceGsSyncPath` whether
the previous transfer and its drawing are complete, and waits for that. The
two halves therefore never overlap in use.

The minigame of `OV04` moves the buffer. `minigameMainLoop` in
`src/ov04/minigame_main.c` calls `xglPacketInitDoubleBuffer(0x01B00000,
0x200000, 50.0f)`, which places two 2 MiB halves from `0x01B00000` to
`0x01F00000`, and restores the normal buffer with the original arguments when
it ends. The minigame's entry `minigameStart` sets up its own memory pool
with `poolInit(0x00E00000, 0x01200000)`, which reaches `0x02000000`, so the
moved halves lie inside the top of the pool's range. The pool code does not
reserve that area. The pool hands out a fresh pool from its bottom, and the
minigame's own loads stay far below it: its 107 resource files
(`gResourcePaths`) take 1,325,293 bytes on the disc, and the five model
buffers of `0x82000` bytes and five motion buffers of `0x10000` bytes add
`0x2DA000` bytes, about 4.1 MiB in all, so they end near `0x01220000`, about
9 MiB under the halves. Allocations that other code makes from the same pool
while the minigame runs are not part of this count. The minigame itself is described in
[hakox.md](../game/minigames/hakox.md).

### Writing into a packet

The game has several ways to put GS register writes into the packet. They
differ in where the data is built and which path it takes.

| Method | Built in | Path | Used by |
| --- | --- | --- | --- |
| Scratchpad batch `xglPacketScratch*` | the scratchpad at `0x70000000`, copied into the chain | PATH2 | `gs_packet_setup.c`, window, blend and movie overlays |
| Scratchpad block of the render module | the scratchpad, copied into the chain by `sceVif1PkAddDirectDataN` | PATH2 | the stretch pass, the global fade, the line-blend pass of `xgl_render.c` |
| `gifState` register lists | the lists of the screen effect modes | PATH2 | full-screen effects, see [screen-effects.md](../libraries/screen-effects.md) |
| Direct queue, submitted by reference | attribute area, `REF` tag in the chain | PATH2 | `xglDirectQueueRecords.c`, `debugDraw.c` |
| Direct queue, flushed through VU1 | attribute area, `REF` tag, unpacked into VU1 memory | PATH1 | `pxyFrameFill.c`, `pxy_packet_state.c`, `nml_model_set.c` |
| Direct queue, deferred | attribute area, played later by the model library | as built | `pxyDrawWorldLine`, `debugDrawChar` |
| Ready data by reference | anywhere in memory, `REF` or `CALL` tag | as built | texture sets, the brightness packet, FMV frames |
| Unpack to VU1 | the chain or the scratchpad | PATH1 through a program | `waterPacketSend.c`, the model library |

Most of these write the same kind of data: a GIF tag that announces "address
plus data" pairs, called A+D, followed by the pairs. One pair is a 64-bit
register value and the number of the GS register it goes to. `GsAdPair` in
`include/main/xgl_render.h` and `XglDirectQueueEntry` in
`include/main/xgl_direct_queue.h` are that pair, and `include/gs.h` has the
register numbers and the macros that pack the fields of each register.

| Macro or constant in `include/gs.h` | Meaning |
| --- | --- |
| `GS_PRIM` ... `GS_TRXDIR` | GS register numbers, from `0x00` (`PRIM`) to `0x53` (`TRXDIR`) |
| `GIF_AD` | The register descriptor `0xE` that makes a GIF tag carry A+D pairs |
| `GIF_SET_TAG(nloop, eop, pre, prim, flg, nreg)` | Packs a GIF tag |
| `GS_PUT(p, reg, value)` | Appends one A+D pair at a 64-bit cursor and advances it by two words |
| `GS_SET_PRIM`, `GS_SET_RGBAQ`, `GS_SET_UV`, `GS_SET_XYZ`, `GS_SET_TEX0`, `GS_SET_TEX1`, `GS_SET_CLAMP`, `GS_SET_SCISSOR`, `GS_SET_ALPHA`, `GS_SET_TEST`, `GS_SET_FRAME`, `GS_SET_ZBUF`, `GS_SET_BITBLTBUF`, `GS_SET_TRXREG` | Pack the fields of one register value as the GS manual lays them out |
| `GS_PRIM_LINE`, `GS_PRIM_LINE_STRIP`, `GS_PRIM_TRIANGLE_STRIP`, `GS_PRIM_SPRITE` | Plain primitive types `0x01`, `0x02`, `0x04` and `0x06` |
| `GS_PRIM_SPRITE_ABE`, `GS_PRIM_TEXTURED_SPRITE` | The sprite with alpha blending (`0x46`), and the blended textured sprite with UV coordinates (`0x156`) |
| `GS_TEST_ZTE_ALWAYS` | A `TEST` value whose depth test always passes (`0x30000`) |
| `GS_PSMCT32` ... `GS_PSMT4` | Pixel formats: 32, 24 and 16-bit colour, 24-bit depth, 8 and 4-bit palette images |
| `GS_ZTST_GEQUAL` | The depth method "greater or equal", used by every 3D draw |

Screen coordinates are given in the 12.4 fixed-point format of the vertex
registers. The draw environment centres the 512 x 448 picture at GS coordinate
2048, so its top left pixel is at (1792, 1824). That pair appears all over the
2D code as `0x700` and `0x720`, or as `0x7000` and `0x7200` once shifted by
four bits.

### The scratchpad batch

`src/main/gs_packet_setup.c` holds a small batch writer that builds a list of
A+D pairs in the scratchpad and copies it into the packet as one `DIRECTHL`
block. Its state is three file globals: the packet the batch goes to, the
pointer `xglScratchQuads` (always `0x70000000`) and the count
`xglScratchBatchQuadCount`.

| Function | Effect |
| --- | --- |
| `xglPacketScratchBegin` | Remembers the current packet, resets the count and writes the first quadword: the GIF tag `0x1000000000008000` (end of packet, one register per loop, no loop yet) with the register list `0xE` |
| `xglPacketScratchAddQuad(reg, data)` | Appends one pair. The first argument goes to the register half, the second to the data half |
| `xglPacketScratchGetBatch(&quads, &count)` | Hands out the array and the address of the count, so that a caller can copy a prepared block of pairs in place and add its size |
| `xglPacketScratchFlush` | Adds the number of pairs to the loop count of the tag, then writes `sceVif1PkCnt`, `sceVif1PkOpenDirectHLCode`, `sceVif1PkAddDirectDataN` and `sceVif1PkCloseDirectHLCode` into the packet |

The batch has no overflow check. The scratchpad holds 1024 quadwords, and the
callers write far fewer. The users are the two fade bands and the flat sprite
of the same file (see [2D drawing](#2d-drawing)), the window templates of
`src/main/balloonCompositor.c` and `src/main/facePicture.c`, and the movie
overlays of `src/main/messageControl.c` and `src/main/messageRuntime.c`. Several
of them copy ready-made templates through `xglPacketScratchGetBatch`, for
example `fadeLayerAppend` in `src/main/windowFrame.c`, which appends a
seven-quadword fade block.

A `DIRECTHL` block differs from a plain `DIRECT` block in one point: VIF1
waits until PATH3 is free before it passes the data on. A small packet that
was sent over the GIF channel a moment earlier therefore cannot be cut by a
direct block of the frame packet.

### The direct queue

The direct queue is a list of A+D pairs that grows in the attribute area of
the current packet. Two globals hold its state: `xglDirectQueueBuffer`
points at the list and `xglDirectQueueCount` counts its quadwords.
`nmlPacketGsInit` in `src/main/pxy_packet_state.c` starts a list at the
packet's attribute `cursor` and writes two header quadwords: one whose last
word is `0x50000000` (a `DIRECT` VIFcode without a count) and the A+D GIF tag
`0x1000000000008000`. Code then appends pairs, mostly with `GS_PUT` on a
local cursor followed by a single update of the count, sometimes with
`xglDirectQueueAddRegister` or `xglDirectQueueAddEntry`. The list then
leaves through one of four exits.

- `xglDirectQueueSubmitRef` turns the first header word into a `DIRECT` of
  the list minus its first quadword, sets the loop count of the GIF tag to the
  number of pairs with the end bit, adds a `REF` tag to the chain and advances
  the attribute cursor past the list. The value stored with
  `pxyPacketSetSecondCount` goes into the second VIFcode slot of that tag and
  is then cleared. The GS receives the list straight from VIF1.
- `nmlPacketAddGsFlush` needs at least one pair. It turns the first header
  word into an `UNPACK` of four 32-bit components to VU1 address `0x330`,
  adds the `REF`, then `MSCAL` with the GS kick entry of the current
  microcode, `MSCNT` and a `FLUSH`. The microcode passes the list to the
  GIF.
- `nmlPacketAddGsFlushWide` does the same at VU1 address `0x228` with the
  wide kick entry, and clears the bone matrix cache of the model library,
  because that VU1 memory holds the matrices.
- `xglDirectQueueDefer(sendFlag, key)` writes the same `DIRECT` header but
  does not touch the chain. It hands the list to `nmlModelDirectSendFull` as
  a direct entry by reference, with `key | 1`, and the model library plays it
  later (see [Direct entries](#direct-entries)).

Routing register writes through VU1 keeps the order right. VU1 programs draw
asynchronously after VIF1 has started them. A register write that went
straight through PATH2 could reach the GS before the triangles of the previous
model. A write that VU1 itself kicks is always in order with the model data.
That is why every user of this page that changes state between models, such
as the mask passes of `src/main/pxyFrameFill.c`, uses one of the two flush
exits.

The flowchart below shows the four exits of the direct queue.

```mermaid
flowchart TD
    A["nmlPacketGsInit()<br/>list at packet->cursor"] --> B["GS_PUT or xglDirectQueueAddRegister<br/>A+D pairs"]
    B --> C{"exit"}
    C -->|"xglDirectQueueSubmitRef"| D["header word = DIRECT<br/>REF tag in the chain"]
    D --> E["VIF1 passes the list to the GIF<br/>PATH2"]
    C -->|"nmlPacketAddGsFlush"| F["header word = UNPACK to 0x330<br/>REF, MSCAL GS kick, MSCNT, FLUSH"]
    F --> G["VU1 kicks the list<br/>PATH1"]
    C -->|"nmlPacketAddGsFlushWide"| H["UNPACK to 0x228<br/>wide GS kick, matrix cache cleared"]
    H --> G
    C -->|"xglDirectQueueDefer"| I["direct entry by reference,<br/>played later by the model library"]
```

## Video memory

The GS has 4 MiB of local memory. Frame buffers, depth buffers and textures
all live in it, and the game decides by hand where each one goes. Addresses
come in two units. A **page** is 8 KiB, the unit of the `FBP` and `ZBP`
fields of the `FRAME` and `ZBUF` registers and of the display address in
`DISPFB`. A **block** is 256 bytes, the unit of the texture base `TBP` in
`TEX0` and of the transfer addresses in `BITBLTBUF`. One page is 32 blocks.
A 512 x 448 picture in 32-bit colour needs exactly 112 pages, `0x70`, and
that number sets the whole layout.

`xglRenderSetReso` in `src/main/xgl_render.c` writes the layout into the
render state at the start and after every mode change. It takes a resolution
argument, but ignores it, and always writes the same values.

| Field | Page | Byte address | Use |
| --- | --- | --- | --- |
| `zbuf_base` | `0x000` | `0x000000` | Depth buffer, 24-bit (`PSMZ24`, value `0x31`), 512 x 448 |
| `dispfb_base` | `0x070` | `0x0E0000` | Display buffer. In the scaled mode it holds the 640 x 448 16-bit output picture |
| `prev_dispfb_base` | `0x0E0` | `0x1C0000` | The page the GS draws the frame into. In the scaled mode it stays fixed |
| `work_buffer_base` | `0x150` | `0x2A0000` | A third full-screen page for the filters, the frame copies and the movie backdrop |
| `aux_page` | `0x0C0` | `0x180000` | Set, never read |
| `texture_base` | `0x1C0` | `0x380000` | Start of the texture area, 512 KiB up to the end of memory |
| `aux_page2` | `0x1E0` | `0x3C0000` | Set, never read |

The texture area holds what the model library, the font module and the 2D code
upload during a frame (see [Textures and image uploads](#textures-and-image-uploads)).
Several files read `texture_base` under the names `gFontClutBase` and the
upload helpers of `src/main/xglDirectQueueRecords.c` use its block number
`0x3800` (14336) directly.

The layout in the scaled mode, which is the normal state of the game, is shown
below. The display buffer is smaller than its 112 pages: 640 x 448 pixels in
16-bit colour fill 70 pages, from `0x70` to `0xB6`.

```
GS page   byte addr   contents (scaled mode)
0x000     0x000000    +------------------------------------------+
                      | depth buffer 512 x 448, PSMZ24           |
0x070     0x0E0000    +------------------------------------------+
                      | display buffer 640 x 448, PSMCT16        |
0x0B6     0x16C000    |   (70 pages used, the rest free)         |
0x0E0     0x1C0000    +------------------------------------------+
                      | draw buffer 512 x 448, PSMCT32           |
                      |   every packet draws here                |
0x150     0x2A0000    +------------------------------------------+
                      | work page 512 x 448, PSMCT32             |
                      |   filters, copies, movie backdrop        |
0x1C0     0x380000    +------------------------------------------+
                      | texture area (block 0x3800)              |
                      |   fonts, model textures, 2D images       |
0x200     0x400000    +------------------------------------------+
```

In the 512-pixel mode the two pages `0x70` and `0xE0` are both 32-bit frame
buffers. One is shown while the other is drawn, and they swap every frame
(see [The page swap](#the-page-swap)).

### The render state

The render state is `gRenderStateBlock` at `0x004C8390`, an
`XglRenderStateBlock` of `0x88` bytes declared in
`include/main/xgl_render.h`. The draw and display code reads and writes it
everywhere, and many files of other subjects reach into it through views of
their own (`XglDrawBuffers` in `src/main/filter.c`, `ShatterRenderState`,
`SefDrawStateBlock`, `VideoModePages`, `VuScreenParams` and others), or
through aliases at its addresses such as `gRenderDepthBase`,
`gRenderWorkBufferBase`, `gFontClutBase`, `gRenderDisplayBufferBase` and
`gRenderFadeCallbacks`.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| +0x00 | `short` | `depth_psm` | Pixel format of the depth buffer, `0x31` |
| +0x02 | `short` | `psm` | Pixel format of the draw buffer, 0 (32-bit) |
| +0x04 | `short` | `frame_width` | 512 |
| +0x06 | `short` | `frame_height` | 448 |
| +0x08 | `u16` | `zbuf_base` | Depth buffer page |
| +0x0A | `u16` | `dispfb_base` | The page the display circuit reads |
| +0x0C | `u16` | `prev_dispfb_base` | The page the draw environment targets |
| +0x0E | `u16` | `work_buffer_base` | The work page |
| +0x10 | `u16` | `aux_page` | `0xC0`, no reader |
| +0x12 | `u16` | `texture_base` | Start of the texture area |
| +0x14 | `u16` | `aux_page2` | `0x1E0`, no reader |
| +0x16 | `u16` | `display_buffer_base` | The page the packet being built draws into, as seen by effects that sample it |
| +0x18 | `u16` | `flip_base` | The page that holds the previous picture |
| +0x1A | | | Unused |
| +0x1C | function pointer[21] | `finalPacketCallbacks` | The final packet callbacks, see [The final packet callbacks](#the-final-packet-callbacks) |
| +0x70 | function pointer | `globalFadeCallback` | Called before the global fade, never set |
| +0x74 | `u8` | `render_status` | Cleared by every page swap, no reader |
| +0x75 | `u8` | `frame_delta` | 1 when the last frame took longer than planned |
| +0x76 | `u8` | `path_busy_flag` | Set by the vsync callback while the previous packet is still being drawn |
| +0x78 | `u16` | `frame_count` | Advanced by `frame_delta` at every swap |
| +0x7A | `u16` | `vsync_tick_count` | Vertical syncs since the last render step |
| +0x7C | `s16` | `skipped_frame_count` | Half the ticks of the last frame minus one, at least 0 |
| +0x80 | `u8` | `palMode` | PAL output. Only ever set to 0 |
| +0x81 | `u8` | `progressiveMode` | 480p output. Only `xglRenderStart` sets it, and nothing calls it |
| +0x82 | `u8` | `scaledDisplayMode` | The scaled 640-pixel output is on |
| +0x83 | `u8` | `stretchFullColor` | The scaled output is 32-bit without dither, used during FMV playback |
| +0x84 | `u8` | `syncBacklogFull` | The wait found the hardware idle only after three or more vertical syncs |
| +0x86 | `u8` | `fade_gain` | Brightness gain, `0x80` = 1.0, never changed |
| +0x87 | `u8` | `fade_level` | Screen brightness set by the options, `0x80` = 1.0 |

The block also has a second name. `sRender` is declared at `0x004C8386`, ten
bytes before the block, and two files read the block through it with struct
types of their own. `xglRenderDispEnvMove` uses the `XglRenderState` type of
the header, whose field `vram.flip_base` reaches `dispfb_base`, and
`src/main/gs_packet_setup.c` its own `SRenderState` type, whose fields carry
the names of the fields they reach. The table converts the names.

| Name in the source | Used in | Real field of `gRenderStateBlock` |
| --- | --- | --- |
| `sRender.vram.flip_base` (`sRender` + 0x14) | `xglRenderDispEnvMove` | `dispfb_base` (+0x0A) |
| `sRender.pages.workBufferBase` | `gs_packet_setup.c` | `work_buffer_base` (+0x0E) |
| `sRender.pages.textureBase` | `gs_packet_setup.c` | `texture_base` (+0x12) |
| `sRender.pages.display_buffer_base` | `gs_packet_setup.c` | `display_buffer_base` (+0x16) |
| `sRender.pages.flipBase` | `gs_packet_setup.c` | `flip_base` (+0x18) |

## The two display modes

The display circuits of the GS read a frame buffer from video memory and send
it to the television. The register `PMODE` turns the two read circuits on
and blends them, `DISPFB` names the page, width and format of the picture each
circuit reads, and `DISPLAY` places it on the screen and gives the horizontal
magnification `MAGH`. In NTSC interlaced mode the video clock gives 2560
units per line, and `MAGH` divides them into pixels: a value of 3 makes each
pixel four units wide (640 pixels), a value of 4 makes it five units wide
(512 pixels).

Episode III has two ways to bring the 512 x 448 picture of a frame to the
screen. The flag `scaledDisplayMode` of the render state chooses between them. The
functions around it are `xglRenderScaledBegin`, `xglRenderScaledModeSet`,
`xglRenderScaledModeIsOn` and `xglRenderBuildStretchPass`. The FMV player
uses the same path, and the path is used for every frame of the game.

| | Scaled mode (`scaledDisplayMode` = 1) | Page swap mode (`scaledDisplayMode` = 0) |
| --- | --- | --- |
| Display buffer | page `0x70`, 640 x 448, 16-bit (`DISPFB` = `0x11470`, `MAGH` 3) | pages `0x70` and `0xE0` in turn, 512 x 448, 32-bit (`MAGH` 4) |
| Draw buffer | always page `0xE0` | the page that is not shown |
| End of frame | a stretch pass copies `0xE0` into `0x70` at the start of the next packet | the pages swap |
| Clear | clear sprites inside the packet, after the stretch | clear sprites over the GIF channel before the packet |
| Brightness | colour of the stretch sprites | a multiply pass at the end of the packet |
| Used by | boot, title, field, battle, menus, FMV playback | the event viewer |

`xglRenderScaledBegin` in `src/main/xgl_render.c` turns the scaled mode on at
boot: it sets `scaledDisplayMode` and `sScaledModeRequested` to 1, runs
`xglRenderInit` and starts the FMV player with `moviePlayerInit`.
`gameBootAndScreenLoop` in `src/main/control_entry.c` calls it right after
`InitializeSystem`. Nothing turns the mode off in normal play.
`xglRenderScaledModeSet` is the switch. It has two callers.

- `EventViewer` in `src/main/EventViewer.c` turns the mode off when it starts
  and back on when it stops. The event viewer is the player of the cutscenes
  of the game, described in [Cutscenes](../scripting/cutscenes.md).
- `renderScaledModeOffOnPad` in `src/main/gifFade.c` turns it off when bit
  `0x2` of `gPad0HeldButtons` is set. That symbol is the held-button word
  of the first controller at `0x004B3498`, and the function has no caller.

`xglRenderScaledModeSet` also forces the mode on when `palMode` or
`progressiveMode` is set, but neither is ever set.

### The scaled mode

In the scaled mode the GS always draws into page `0xE0`. The draw environment
`FRAME` uses `prev_dispfb_base`, which stays `0xE0`. The display circuit
always reads page `0x70`. Between the two, the stretch pass converts the
finished picture of the last frame. `xglRenderBuildStretchPass` writes the pass
into the scratchpad as A+D pairs, and `xglRenderSwapBase` copies it into a
`DIRECTHL` block at the very start of the next packet. The GS therefore runs
it before anything else of that frame, at a time when the last frame is
complete.

The pass writes these registers in order.

| Register | Value | Effect |
| --- | --- | --- |
| `TEXFLUSH` | 0 | Makes the GS forget cached texture data |
| `DTHE` | 1, or 0 when `stretchFullColor` is set | Dither on for the 16-bit output |
| `DIMX` | `0x6071243571603524` or `0x7160352460712435` | One of two dither matrices, swapped every frame by `sStretchFrameParity` |
| `FRAME_1` | `dispfb_base`, width 640 (`FBW` 10), 16-bit, or 32-bit with `stretchFullColor` | Target is the display buffer |
| `TEST_1` | depth test always passes | |
| `ZBUF_1` | depth writes masked | The depth buffer of the frame stays intact |
| `SCISSOR_1` | 0..639 x 0..511 | |
| `TEX0_1` | `prev_dispfb_base`, 512 x 512, 32-bit | The finished picture is the texture |
| `TEX1_1` | `0x60` | Bilinear filtering for magnification and reduction |
| `PRIM` | `0x116` | Textured sprite with UV coordinates, not blended |
| `RGBAQ` | grey of the brightness value, Q = 1 | Modulates the picture, see [Brightness and the global fade](#brightness-and-the-global-fade) |
| `UV`, `XYZ2` x 8 | eight strips | Each strip maps 64 texels to 80 pixels |
| `SCISSOR_1`, `FRAME_1`, `TEST_1`, `ZBUF_1`, `DTHE` | the normal values | Back to drawing 512 x 448 into `0xE0` with the depth test `GEQUAL` |

The strips cover the picture in eight vertical bands. Strip `i` takes texels
`i*64` to `i*64+64` and draws them at screen pixels `i*80` to `i*80+80`, so
the whole picture is widened by the factor 1.25. Strips 64 texels wide are the
usual way to keep the texture reads of a GS copy inside its texture cache,
which is the likely reason for the split. In
height the sprites cover 448 lines from Y `0x71F7` to `0x8DF7` in 12.4 fixed
point (or to `0x91F7` for PAL), with the texture V coordinates 0 to 448, so
there is no vertical scaling.

After the pass the same `DIRECTHL` block carries the clear sprites of the new
frame, unless the render is locked (see [Clearing the frame](#clearing-the-frame)).

The dither matrices of the two parities are the same pattern with the rows
moved by two. Alternating them every frame hides the dither pattern of the
16-bit output on an interlaced screen.

### The page swap

`xglRenderSwapBase` runs once per render step after the wait for the
hardware, unless `xglRenderHoldSet` has set the hold flag. In the scaled mode
it adds the stretch block and the clear sprites to the new packet as described
above. In the page swap mode it rotates the pages.

1. `prev_dispfb_base` takes the value of `dispfb_base`. The picture that was
   just shown becomes the next draw target.
2. `dispfb_base` takes `flip_base`, the page that was just drawn, so it is
   shown from now on.
3. `display_buffer_base` takes `flip_base` as well, and `flip_base` takes the
   old `display_buffer_base`.

In both modes the function then clears `render_status` and adds
`frame_delta` to `frame_count`.

The two fields at the end are used by effects that sample the screen. During a
frame in the page swap mode, `display_buffer_base` names the page the packet
draws into, and `flip_base` the page with the previous picture. The frame copy
of the model library, the screen filters and the motion blur of the
`gifState` modes read them (see [screen-effects.md](../libraries/screen-effects.md)).
In the scaled mode both are fixed at `0xE0`, the draw buffer, because the
previous picture has already been copied out to the display buffer by the
stretch pass.

### Switching modes

`xglRenderScaledModeSwitch` runs inside every render step and compares
`sScaledModeRequested` with `scaledDisplayMode`. When they differ it performs the
change at a point where the hardware is idle. A switch from the page swap mode
waits until `dispfb_base` is `0x70`, so it can take one more frame.

- **Leaving the scaled mode** sends `gXglRenderCopyDisplayPacket` over the GIF
  channel: a six-quadword local copy of the 512 x 448 picture from page `0xE0`
  to page `0x70`. It then sets `DISPFB` of the display environment to
  `0x10E0` (page `0xE0`, width 512, 32-bit) with `MAGH` 4, sets
  `xglRenderClearSkip` so that the next clear is left out, makes `dispfb_base`
  `0xE0` and `prev_dispfb_base` `0x70`. The page swap takes over from the
  next frame.
- **Entering the scaled mode** builds the stretch pass at once and sends it over
  the GIF channel, then sets `dispfb_base` to `0x70` and `prev_dispfb_base` to
  `0xE0`.

In both cases the function sets `display_buffer_base` to `0xE0` and
`flip_base` to `prev_dispfb_base`, then stores the new `scaledDisplayMode`.
`xglRenderScaledModeIsOn` returns the flag, and `src/main/filter.c` reads it in
13 places to choose between the two page roles.

The state diagram below shows the two modes and the switch.

```mermaid
stateDiagram-v2
    [*] --> Scaled: xglRenderScaledBegin at boot
    Scaled --> PageSwap: xglRenderScaledModeSet(0)<br/>copy 0xE0 to 0x70, DISPFB 0xE0, MAGH 4
    PageSwap --> Scaled: xglRenderScaledModeSet(1)<br/>stretch pass sent at once
    Scaled --> Scaled: each frame<br/>stretch 0xE0 into 0x70, clear 0xE0
    PageSwap --> PageSwap: each frame<br/>swap 0x70 and 0xE0
```

### FMV playback

`src/main/game_movie.c` plays the pre-rendered movies with CRI Sofdec (see
[cutscenes.md](../scripting/cutscenes.md) for when they play). It changes the
render state for the time of the movie.

1. It clears the depth buffer with `xglRenderClearDepth`, locks the render
   with `xglRenderLockSet` and sets `stretchFullColor`.
2. It sets `dispfb_base` to `0x150` and `texture_base` to `0xC0`, builds a
   32-bit 640 x 448 display environment with `sceGsSetDefDispEnv` and applies
   the monitor settings with `monitorSetupRun(0)`.
3. It sets `gVsyncsPerFrame` to 1, so that the render step waits one vertical
   sync per frame and the movie runs at 60 fields per second.
4. During playback the player of `src/main/moviePlayer.c` uploads each
   decoded frame into page `prev_dispfb_base` with a 512-wide transfer and adds
   it to the frame packet with `sceVif1PkCall`. The stretch pass then draws it
   into the 32-bit display buffer at `0x150` without dithering.
5. At the end it puts back `gVsyncsPerFrame` 2, `dispfb_base` `0x70`,
   `texture_base` `0x1C0` and the saved display environment, clears
   `stretchFullColor`, swaps once and unlocks the render.

While the render is locked the clear sprites are left out, so the movie frame
in the draw buffer is not erased. The movie code also saves the global fade
value with `xglRenderGlobalFadeValueGet`, sets it to 0 for the time of the
movie and restores it at the end, so no fade colour covers the movie. The
brightness option still applies through the colour of the stretch sprites.

The display buffer of the movie is larger than the normal one. A 32-bit
picture of 640 x 448 needs 140 pages, so from page `0x150` it reaches
`0x1DC` and covers the start of the normal texture area at `0x1C0`. That is
why the texture base moves down to `0xC0` while a movie plays.

## The GS environments

The GS keeps its drawing state in registers. The game sets that state up in
three blocks of `src/main/xgl_render.c`: the draw environment, the display
environment and the clear packet. All three are built by `xglRenderSetReso`
at start-up and after a mode change, and refreshed or sent by the render step
every frame.

### The draw environment

`xglRenderBuildDrawEnv` writes the draw environment into
`gXglRenderDrawPacket` at `0x004C80C0`: a GIF tag with 15 A+D pairs. The GS has
two drawing contexts, selected per primitive by the `CTXT` bit of `PRIM`.
The game sets both to the same values.

| Register | Value | Meaning |
| --- | --- | --- |
| `FRAME_1`, `FRAME_2` | page `prev_dispfb_base`, width `frame_width / 64` = 8, format `psm` | Draw into the draw buffer, no write mask |
| `ZBUF_1`, `ZBUF_2` | page `zbuf_base`, format `depth_psm` | Depth buffer on, writes enabled |
| `XYOFFSET_1`, `XYOFFSET_2` | `(2048 - 256) << 4`, `(2048 - 224) << 4` | The frame is centred at GS coordinate 2048 |
| `SCISSOR_1`, `SCISSOR_2` | 0..511 x 0..447 (0..511 x 0..511 for PAL) | Clip to the frame |
| `TEST_1`, `TEST_2` | depth test on, `GEQUAL` | Larger depth values are nearer |
| `PRMODECONT` | 1 | Primitive attributes come from `PRIM` |
| `TEXA` | `0x80` for both alpha values | Alpha of 24-bit and 16-bit textures |
| `COLCLAMP` | 1 | Colours are clamped, not wrapped |
| `DTHE` | 0 | No dither |
| `DIMX` | `0x6071243571603524` | Dither matrix, used when dither is turned on |

`xglRenderDrawEnvMove` runs once per render step after the page swap. It
writes the current `prev_dispfb_base` and `zbuf_base` into both contexts,
writes the data cache back over the block and gives it to `sceGsPutDrawEnv`
(named `xglRenderPutDrawEnv` in the source), which sends it to the GS over the
GIF channel. Every packet therefore starts with the draw buffer of its frame
and a clean set of draw registers. Code that changes these registers inside
the packet writes the normal values back when it is done. The stretch pass
and the mask passes of `src/main/pxyFrameFill.c` are examples: both end by
writing `FRAME_1` and `TEST_1` again.

### The display environment

`xglRenderDispEnvBlock` at `0x004C81C0` is a `GsDispEnv`, the block Sony's
`sceGsPutDispEnv` sends to the display registers, plus a few more registers
that the game writes itself. Its fields are declared in
`include/main/xgl_render.h`.

| Offset | Field | Register |
| --- | --- | --- |
| +0x00 | `pmode` | `PMODE`: circuit enables, blend mode, blend value `ALP` |
| +0x08 | | `SMODE2`, interlace settings, filled by Sony's code |
| +0x10 | `firstDispfb` | `DISPFB2` of read circuit 2, the circuit Sony's library uses |
| +0x18 | `firstDisplay` | `DISPLAY2` |
| +0x20 | | `BGCOLOR` |
| +0x28 | `secondDispfb` | `DISPFB1` of read circuit 1, written by the game |
| +0x30 | `secondDisplay` | `DISPLAY1` |
| +0x38 | `extbuf` | `EXTBUF`, cleared |
| +0x40 | `extdata` | `EXTDATA`, cleared |
| +0x48 | `extwrite` | `EXTWRITE`, cleared |
| +0x50 | `baseDisplay` | A copy of the first `DISPLAY` as set up, the base for screen position offsets |

The field names "first" and "second" follow the order in the block, which is
the reverse of the circuit numbers of the GS.

`xglRenderDispEnvInit` fills the block. In the scaled mode it calls
`sceGsSetDefDispEnv` with format 2 (16-bit), width 640 and height 448, or 512
for PAL. In the page swap mode it passes the format, width and height of the
render state. It then clears two bits of `PMODE`: bit `0x2`, the enable of
read circuit 2, and bit `0x40`. With progressive output it moves the picture
16 lines down. Finally it copies the circuit 2 settings into the circuit 1
fields and into `baseDisplay` and clears the three external input registers.

Because bit `0x2` is cleared, the screen stays dark after every
`xglRenderSetReso` until something sets it again. `xglRenderDispEnvFlagSet`
sets the bit and `xglRenderDispEnvFlagClear` clears it. The logo screen of
`OV01` calls `xglRenderDispEnvFlagSet` after its first frame is drawn, and
the minigame of `OV04` calls it once its render state is set up, so neither
shows a half-drawn first frame.

`xglRenderDispEnvMove` runs once per render step after the draw environment.

1. It points `DISPFB2` at `dispfb_base` (read through the shifted `sRender`
   view).
2. It applies the scan line mode `ScanLineInterpolate` (see
   [Scan line interpolation](#scan-line-interpolation)).
3. It writes the data cache back and calls `sceGsPutDispEnv` (named
   `xglRenderPutDispEnv`).
4. It writes `DISPFB1`, `DISPLAY1`, `EXTBUF`, `EXTDATA` and `EXTWRITE`
   directly to the GS registers, and writes 16 to `CSR`, which sets bit 4 of
   that register.

The screen adjust menu of the game works on the same block.
`monitorSetupRun` in `src/main/screenMonitor.c` loads `mnu\monitor.bin`,
lets the player move the picture with the directional buttons and change a
brightness level, and keeps both in the save data. It moves the picture by
writing `DX` (5 units per step) and `DY` (1 line per step) of the first
`DISPLAY` field, which `xglRenderDispEnvMove` then sends every frame. The
brightness level goes to the render state (see
[Brightness and the global fade](#brightness-and-the-global-fade)). With a null
argument the function only applies the saved values, and `game_movie.c` calls
it that way after it builds the movie display.

### Scan line interpolation

`ScanLineInterpolate` selects how the two read circuits are used. The value
is set to 1 by `xglRenderScanLineInit` and nothing else writes it, so mode 1
is the only one in use.

| Value | Effect in `xglRenderDispEnvMove` | Effect in the render step |
| --- | --- | --- |
| 0 | Circuit 1 off, only circuit 2 shows the picture | none |
| 1 | Circuit 1 reads the same page as circuit 2, one line higher (`DY - 1`), and is enabled whenever circuit 2 is. `ALP` = `0x80` | none |
| 2 | Display left as it is | `xglRenderLineBlendSend` draws the picture over itself, one line down, at 50 percent |

Mode 1 merges the two circuits with the blend value `0x80`, about one half.
Each line on the television is then a mix of two neighbouring lines of the
frame. On an interlaced screen this softens the flicker of thin horizontal
detail. Mode 2 does the same work in the draw buffer: it binds
`display_buffer_base` as a 512 x 512 texture, sets `ALPHA` with a fixed
factor of `0x40` (one half) and draws the picture onto itself with the texture
V coordinate starting at 1.

`xglRenderScanLineInit` also starts the display hardware. It clears the
error masks of VIF0 and VIF1 at `0x10003820` and `0x10003C20`, waits for a
vertical sync with `sceGsSyncV` and resets the GS with `sceGsResetGraph`
(named `xglRenderResetGraph`) in one of three video modes.

| Condition | Arguments | Video mode |
| --- | --- | --- |
| `palMode` = 0, `progressiveMode` = 0 | `(0, 1, 2, 0)` | NTSC, interlaced, field mode |
| `palMode` = 0, `progressiveMode` = 1 | `(0, 0, 0x50, 1)` | 480p, frame mode |
| `palMode` = 1 | `(0, 1, 3, 0)` | PAL, interlaced, field mode |

It ends with `xglRenderSyncInit`, which installs the vsync callback (see
[Frame pacing](#frame-pacing)). `palMode` is only ever set to 0 and
`progressiveMode` only by `xglRenderStart`, which has no caller, so the
release always runs in NTSC interlaced mode.

### Clearing the frame

The clear packet is `gEnvFlags` at `0x004C8240`, an `XglClearPacket` of 21
quadwords. `xglRenderClearEnvInit` builds it.

| Offset | Content |
| --- | --- |
| +0x00 | The VIF words, with a `DIRECTHL` code for the 20 quadwords that follow (`0x51000014`) |
| +0x10 | The GIF tag `0x1000000000008013`: 19 A+D pairs, end of packet |
| +0x20 | `TEST_1` value, chosen by `xglRenderClearFrame` or `xglRenderClearDepth` |
| +0x30 | `PRIM` = sprite |
| +0x40 | `RGBAQ` = the clear colour, default `0x80000000` (black, alpha `0x80`) |
| +0x50 | Eight sprites, two `XYZF2` corners each, covering 512 x 448 in strips 64 pixels wide, depth 0 |

Three small functions change it.

- `xglRenderClearFrame` selects `TEST` = `0x30003`: alpha and depth tests
  always pass, so the sprites write colour, alpha and depth. This clears the
  whole frame.
- `xglRenderClearDepth` selects `TEST` = `0x32001`: the alpha test never
  passes and a failed pixel updates only the depth buffer. This clears the
  depth buffer to 0, the farthest value under `GEQUAL`, and keeps the colour.
- `xglRenderClearColor(0xAABBGGRR)` sets the colour bytes.

The setting stays until it is changed. The field loop `Game`, the title
screen, the logo screen, the FMV player, `gameScene` and the minigame of
`OV04` call `xglRenderClearDepth`. The logo screen, the battle scene and the
test screen of `OV02`, the minigame record drawer `placedRecordsDraw` of
`OV04`, `gameScene`, the event viewer and `resetWaitForPad` call
`xglRenderClearFrame`. Only the logo screen calls `xglRenderClearColor`, and
the minigame of `OV04` writes the colour bytes of `gEnvFlags` itself.
`placedRecordsDraw` is a final packet callback, so its call takes effect at
the clear of the next frame.

Where the clear goes depends on the mode.

- In the scaled mode `xglRenderSwapBase` copies all 21 quadwords into the new
  packet with `sceVif1PkCnt` and a direct block, right after the stretch pass.
  The clear then runs on the GS after the old picture has been copied out of
  the draw buffer.
- In the page swap mode the render step sends the GIF part (20 quadwords from
  `+0x10`) over DMA channel 2 just before it starts the packet.

Two flags suppress the clear. `xglRenderLockSet` sets `xglRenderLocked` and
`xglRenderLockClear` clears it. While it is set the clear is left out in both
modes, so whatever the last frame left in the draw buffer stays. The FMV player
and the event viewer set it, and many screens clear it when they start.
`xglRenderClearSkip` leaves out one clear of the page swap mode and is reset by
the render step after use. The switch out of the scaled mode sets it, so the
copied picture survives the first frame.

The hold flag `xglRenderHeld` belongs here too. `xglRenderHoldSet` sets it
and `xglRenderHoldClear` clears it. While it is set the render step skips
`xglRenderSwapBase`, so the same page stays on screen. Only the event viewer
uses it.

## The render step

`xglRenderMove` in `src/main/xgl_render.c` is the end of every frame. It runs
in this order.

1. `pxyVif1EmptyPacketStart` adds the VIFcode `0x91000000` to the packet:
   a `FLUSH` with the interrupt bit. When VIF1 reaches it, it waits for VU1
   and the GIF and then raises an interrupt. The handler of
   `src/main/xgl_intc.c` uses the pair of markers to time the drawing of the
   packet with EE timer 1 (see [xgl.md](../libraries/xgl.md)).
2. `sefDrawEffectRecords3D` writes the 3D effect records of `sef` (see
   [sef-drawing.md](../libraries/sef-drawing.md)).
3. `pxyFlush` writes all the model work of the frame: the queued draw entries,
   the passes of the four cameras, shadows and the direct entry groups 0 to 4
   (see [Model drawing](#model-drawing)).
4. `gifStateUpdateGlowCallback` installs the motion blur callback of the
   `gifState` modes into final packet slot 2 when its mode needs it (see
   [screen-effects.md](../libraries/screen-effects.md)).
5. `xglRenderFinalPacket` calls the 21 final packet callbacks in slot order.
6. `pxyStateConsumeDirty` runs a second `pxyFlush` with draw flag `0x100`
   when `pxyStateSetDirty` was called during the frame. Only
   `src/main/xenoActor.c` calls it.
7. `xglFontUpdateState` writes the text and window sprites queued in the font
   module (see [fonts-and-text.md](../libraries/fonts-and-text.md)). Text is
   therefore drawn over everything above.
8. `xglRenderGlobalFadeDraw` draws the global fade colour over the frame.
9. When `ScanLineInterpolate` is 2, `xglRenderLineBlendSend` adds the
   line blend.
10. `xglRenderGlobalFadeSend` adds the brightness pass of the page swap mode.
11. `pxyVif1EmptyPacketRestart` adds the second `0x91000000` marker.
12. `xglPacketMove` closes the packet and switches to the other half.
13. `xglRenderSyncWait` waits until the previous packet is drawn and enough
    vertical syncs have passed (see [Frame pacing](#frame-pacing)).
14. The counters `xglRenderMoveCount` and `LoopCount` go up by one.
15. `xglRenderResetGraph(1, 0, 0, 0)` calls Sony's `sceGsResetGraph` in its
    mode 1, which resets the drawing paths and keeps the video mode.
16. `xglRenderSwapBase` swaps the pages or adds the stretch pass and the clear,
    unless the hold flag is set.
17. `xglRenderScaledModeSwitch` performs a pending mode change.
18. `xglRenderDrawEnvMove` and `xglRenderDispEnvMove` send the environments.
19. Unless `xglRenderClearSkip` is set, and only in the page swap mode without
    the lock, the clear sprites go out over DMA channel 2. Then
    `xglPacketSend` starts the closed packet on DMA channel 1.
20. `xglRenderClearSkip` goes back to 0.
21. `skipped_frame_count` becomes half the vertical syncs counted since the
    last step minus one, at least 0, and the count is reset.
22. `pxyResetAndDisablePending` resets the per-frame state of the model
    library.

The flowchart below shows the same order in groups.

```mermaid
flowchart TD
    A["marker 0x91000000"] --> B["sefDrawEffectRecords3D"]
    B --> C["pxyFlush<br/>models, shadows, direct entries"]
    C --> D["gifStateUpdateGlowCallback"]
    D --> E["xglRenderFinalPacket<br/>21 callbacks"]
    E --> F["pxyStateConsumeDirty<br/>second pxyFlush if requested"]
    F --> G["xglFontUpdateState<br/>text and windows"]
    G --> H["global fade, line blend,<br/>brightness pass"]
    H --> I["marker 0x91000000<br/>xglPacketMove"]
    I --> J["xglRenderSyncWait"]
    J --> K["xglRenderResetGraph(1,0,0,0)"]
    K --> L{"xglRenderHeld"}
    L -->|"0"| M["xglRenderSwapBase"]
    L -->|"1"| N
    M --> N["xglRenderScaledModeSwitch"]
    N --> O["DrawEnv, DispEnv"]
    O --> P{"page swap mode,<br/>not locked, no skip"}
    P -->|"yes"| Q["clear sprites by GIF DMA"]
    P -->|"no"| R
    Q --> R["xglPacketSend"]
    R --> S["skipped frames, pxyResetAndDisablePending"]
```

`xglRenderFrame` calls `xglRenderMove`, then `soundApplySettings` and
`xglPadRead`. Reading the controller right after the wait gives the game the
newest input for the next frame.

## The final packet callbacks

The render state holds 21 function pointers at `+0x1C`, the final packet
callbacks. `xglRenderFinalPacket` calls every one that is set, in slot order,
with the current packet as its argument. `xglRenderInit` clears all 21. They
are the hook through which systems that are not models add their drawing to
the frame after `pxyFlush` and before the text. A slot is written directly
through the render state or through one of the aliases other files declare at
its address (`gRenderFadeCallbacks`, `gRoboSceneHookTable`,
`gGameLoopCallbacks`, `gifStateModeHook`, `gFrameUpdateHooks`,
`gStateFrameCallbacks`, `gGameLoopRuntimeFlag`).

Slot `n` is at offset `0x1C + 4n`. The table lists every writer found in the
source.

| Slot | Offset | Callbacks installed | Installed by |
| --- | --- | --- | --- |
| 0 | +0x1C | none found | |
| 1 | +0x20 | `sefDrawGlowPageSprites` | `sefInstallDrawCallbacks` in `src/main/seft.c` |
| 2 | +0x24 | `gifStateDrawEchoBlur` | `gifStateUpdateGlowCallback` during the render step |
| 3 | +0x28 | none found | |
| 4 | +0x2C | `sefDrawEffect2D` | `sefInstallDrawCallbacks` |
| 5, 6 | +0x30, +0x34 | none found | |
| 7 | +0x38 | `slotSendFrame` | `slotSystemInit` in `src/main/filter.c` |
| 8 | +0x3C | `sefDrawEffect3DCallback` | `sefInstallDrawCallbacks` |
| 9 | +0x40 | `roboSceneHookCall`, which calls `faceCutInsDraw` | the battle scene of `OV02` (`src/ov02/robo_battle.c`). `src/main/sb_vm.c` and the battle shutdown clear it |
| 10 | +0x44 | the screen drawer of the current mode: `menuDrawListRun`, `dataModeDraw`, `sceneDispatchFrame`, `sceneDrawLayers`, `njPlaneDrawRangeIndicator`, or `placedRecordsDraw` in `OV04` | each screen when it starts |
| 11 | +0x48 | `gifStateEffectDraws[mode]` | `src/main/debugTestMenu.c`, cleared by `src/main/glow.c` and `src/main/TiWater.c` |
| 12 | +0x4C | none found | |
| 13 | +0x50 | `pxyPlayEntryGroupFive` | `nmlModelConstruct` |
| 14 | +0x54 | `pxyFrameCopyCallback` | `nmlModelConstruct` |
| 15 | +0x58 | `messageFrameDraw` | `src/main/messageControl.c` |
| 16 | +0x5C | `sefDrawEffect3DFlagged` | `sefInstallDrawCallbacks`, when the effect camera selection is 1 |
| 17 | +0x60 | `sceneShatterTransitionUpdate`, `gifFadeFrameCallback`, `eventViewerFrameCallback` | the shatter transition, the `gifFade` effect, the event viewer |
| 18 | +0x64 | `slotSetFixedValue` | `src/main/filter.c` |
| 19 | +0x68 | `njPlaneDrawMessageZTest` or `njPlaneDrawMessage343` | `src/main/databaseNatives.c` |
| 20 | +0x6C | none found | |

The order of the slots is the order of drawing. 3D effects come first, then
the motion blur of slot 2, 2D effects, the filter slots, the 3D effects of the
second list, the mode-specific screen of slot 10, the `gifState` effect of
slot 11, the deferred direct entries of group 5, the frame copy, the movie
overlay, the third effect list, the screen transitions, the filter value and
the `nj` message layer. Text from the font module is written after all of
them.

Some screens move the slots around. `menuTransitionBegin` in
`src/main/padStatus.c` exchanges slots 7 and 10 and `menuTransitionEnd`
exchanges them back. Before the exchange `menuTransitionBegin` also passes
its argument (30 or 5) to `filterCrossFadeStart` as command `0x0A`. The main
menu (`src/main/mainMenu.c`), the save screen (`src/main/saveScreen.c`),
the shop screen (`src/main/shopScreen.c`), `src/main/battleResultScreen.c` and
`src/main/sceneList.c` call the pair. Between the two calls the screen
drawer of slot 10 runs at the place of slot 7, before the effects of slot 8,
and the filter callback of slot 7 runs after them. The screens themselves are
described on [The main menu](../game/main-menu.md),
[Save data](save-data.md), [The shop](../game/shop.md),
[Battle rules and flow](../game/battle.md) (the result screen of
`battleResultScreen.c`) and [The field](../game/field.md) (the scene list of
`sceneList.c`).

The effect slots are described in [sef-drawing.md](../libraries/sef-drawing.md),
the filter slots and the `gifState` slots in
[screen-effects.md](../libraries/screen-effects.md), the `nj` slots in
[nj.md](../libraries/nj.md) and the model library's slots in
[pxy.md](../libraries/pxy.md).

## Model drawing

The model library `pxy` writes most of each packet. Its subject is
[pxy.md](../libraries/pxy.md), and this section only shows how it fits into
the frame. During the frame, actors and map objects submit draw requests, and
other code queues direct entries. At the render step `pxyFlush` in
`src/main/nml_model_set.c` turns them into packet data.

1. It starts the profile timer `"pxyFlush"` (see [Profiling](#profiling)).
2. It resets the packet state of the model library and sets the mode values
   from the draw flags.
3. When the light set changed, it calls `xglCullingIdleHook` and clears
   `gPxyLightDirtyFlag`, which `src/main/debugDraw.c` defines.
4. It queues the default draw state with `pxyPacketQueueDefaultDrawState`.
5. It plays the direct entries of group 3.
6. It renders the model batches of each of the four cameras with
   `pxyRenderModelBatches`, when there is anything to draw.
7. It plays the direct entries of group 2.
8. It resets the light bank, stops the profile timer, clears the profile
   slots, stores the fill statistics and sets `flushDoneFlag`.

### Direct entries

A direct entry is a ready GS list that some code hands to the model library
so that it is played at a fixed point of the model passes.
`nmlModelDirectSendFull(key, data, qwc, sendFlag, sendState)` in
`src/main/nml_model_set.c` adds one to a queue of at most 3048 entries. The
`key` decides where it goes.

| Part of `key` | Meaning |
| --- | --- |
| bit 0 | 1: the data is used where it is. 0: the data is copied into the attribute area of the packet with `xglPacketCopy16` |
| `(key % 12) >> 1` | The group, 0 to 5 |
| `key / 12` | The row, kept with the entry |

Entries submitted after `pxyFlush` has run are dropped, because
`flushDoneFlag` stays set until the next frame. The groups are played at
these places. Groups 4, 0 and 1 are played once per camera and only send the
entries whose `sendFlag` equals the camera number.

| Group | Played by | Place in the frame |
| --- | --- | --- |
| 3 | `pxyFlush` | before the cameras |
| 4 | `pxyDrawBatches` in draw mode 0 | per camera, after the first loop over the batches |
| 0 | `pxyDrawBatches` in draw mode 0 | per camera, at the end of draw pass 0 |
| 1 | `pxyDrawBatches` in draw mode 0 | per camera, at the end of draw pass 1, unless the packet is over 85 percent full |
| 2 | `pxyFlush` | after all cameras |
| 5 | `pxyPlayEntryGroupFive` in final packet slot 13 | after the effects of slots 1 to 12 |

The direct queue exit `xglDirectQueueDefer(sendFlag, key)` submits the
current direct queue list as such an entry with `key | 1`. The two deferred
users of this page both pass key 10, which is group 5 and row 0, so their
lines are drawn late in the frame, on top of the models. `pxyDrawWorldLine`
passes the camera number as `sendFlag`, while `debugDrawChar` passes 0.

### Frame alpha masks

`src/main/pxyFrameFill.c` holds four passes that the model library uses
around special parts. Each is a full-screen sprite of 512 x 448 pixels written
through the direct queue and flushed through VU1, so it lands in the right
place between the models. All four turn off depth writes or colour writes with
the masks of `FRAME` and `ZBUF`. All four put `TEST_1` back to the depth test
`GEQUAL` when they are done, and the three that change `FRAME_1` restore it
with the mask of the current model packet. The arguments are the frame mask to restore and the frame page to draw
into.

| Function | Registers | Effect |
| --- | --- | --- |
| `pxyFrameClearAlphaMsb(frameMask, frameBase)` | `FBA_1` 0, depth writes off, `FRAME` mask `0x7FFFFFFF`, depth test always, colour `(0x80, 0x80, 0x80, 0)` | Only bit 31 of each pixel can be written, the top bit of the alpha byte. The sprite clears it over the whole frame. The colour channels are not touched |
| `pxyFillFrameAlpha80(frameMask, frameBase)` | depth writes off, `FRAME` mask `0xFFFFFF`, depth test always, colour `(0, 0, 0, 0x80)` | Sets the alpha byte of every pixel to `0x80` and keeps the colour. Flushed with the wide exit |
| `pxyModulateFrameByAlpha(unused, unused)` | `ALPHA` = `(Cd - 0) * Ad + 0`, depth writes off, depth test always, blended sprite | Multiplies the colour of every pixel by its own alpha divided by 128. Both arguments are ignored. Flushed with the wide exit |
| `pxyFrameOpenDepthByAlphaMsb(frameMask, frameBase)` | depth writes on, `FRAME` mask `0xFFFFFFFF`, destination alpha test on (pass where bit 31 is set), depth test always, depth 0 | Writes no colour. Where the top alpha bit is set it writes depth 0, the farthest value, so later models draw over those pixels |

The names `pxyFrameClearAlphaMsb` and `pxyFrameOpenDepthByAlphaMsb` come from the colour
values of their sprites. Both passes work only on the top alpha bit and the
depth buffer and leave the colour of the frame unchanged.

The model library uses them in three places.

- The shadow pass for casters of draw mode 3 starts with
  `pxyFillFrameAlpha80`, then draws the shadow casters (packets of draw mode
  3 that have a shadow matrix) with the `FRAME_1` mask `0x00FFFFFF`, so only
  their alpha reaches the frame, and ends with `pxyModulateFrameByAlpha`. The
  function is `pxyDrawMode3Pass` in `src/main/nml_model_set.c`. Where no shadow fell, alpha is still
  `0x80` and the colour is unchanged. Where a shadow lowered it, the colour is
  darkened by the same factor.
- In the second draw pass a model part with part flag `0x80`
  is preceded by `pxyFrameClearAlphaMsb`, and a part with part flag `0x100` is
  followed by `pxyFrameOpenDepthByAlphaMsb`. A part can thus mark pixels in the top
  alpha bit and a later part can open the depth buffer at those pixels. The
  model data decides which parts carry the flags, and the code does not show
  which effect the artists built with them.
- For the glow, when draw flags `4` and `0x2000` are set, `pxyRenderModelBatches`
  sets the camera scissor, resets the VU state, clears the top alpha bit of
  `display_buffer_base` with `pxyFrameClearAlphaMsb(0, ...)` and draws the batches
  in draw mode 2 into that page. The glow itself is described in
  [screen-effects.md](../libraries/screen-effects.md).

The flowchart below shows the shadow sequence on the frame's alpha channel.

```mermaid
flowchart LR
    A["pxyFillFrameAlpha80<br/>alpha = 0x80 everywhere"] --> B["shadow casters<br/>draw into alpha only"]
    B --> C["pxyModulateFrameByAlpha<br/>colour = colour x alpha / 128"]
    C --> D["normal colour,<br/>darker under shadows"]
```

## VU1 programs

The microcode that VU1 runs is part of the main executable. The section
`.vutext` at `0x003172F0` holds 9,520 bytes (`0x2530`) of VU1 code and
`.vudata` at `0x00515B00` holds 72,896 bytes (`0x11CC0`) of data for VU
memory, and the executable carries 43 `.DVP.overlay` sections that place
pieces of the microcode at their VU addresses. The model library uploads and
selects these programs. The packet only needs three VIFcodes for that:
`MSCAL` starts the program at an address, `MSCNT` continues the program that
stopped last at its next instruction, and `FLUSH` waits until VU1 and the
GIF are idle.

VU1 memory is used as a double buffer. An `UNPACK` with bit 15 of its
address set adds the VIF register `TOPS`, which points at the half of the
input area that VU1 is not working on. The game writes model and strip data
that way, so VIF1 can unpack the next batch while VU1 still transforms the
current one.

### Water packets

`src/main/waterPacketSend.c` writes the packet data of the water surface. The
water simulation and its draw loop live in `src/main/TiWater.c` and are
described in [animation.md](../libraries/animation.md). This file only feeds
VU1. All its functions write to `xglCurrentPacket`, which
`nmlPacketSetCurrent` sets to the current packet.

| Function | Writes |
| --- | --- |
| `xglPacketBeginUnpack(vuAddress)`, `xglPacketEndUnpack` | Open and close an `UNPACK` of 32-bit four-component vectors (`0x6C`) to a VU1 address |
| `xglPacketRefTable` | A `REF` to `gXglPacketRefEntries` (`0x00515B10`) of `gXglPacketRefCount` quadwords (`0x00515B00`), the first block of `.vudata` |
| `xglPacketFlush` | A `FLUSH` VIFcode |
| `tiWaterSendFrame(camera, objectMatrix)` | The table reference, then the matrices and constants below |
| `tiWaterSendStrip`, `tiWaterSendGrid` | The height grid in strips |
| `xglMatrixFromRows` | Builds a matrix from four row pointers |

`tiWaterSendFrame` fills a block of constants at the top of VU1 memory.

| VU1 address | Content |
| --- | --- |
| `0x3C0` | The camera's screen scale, with `w` = 1/512 |
| `0x3C1` | The camera's screen offset, with `w` = 7/16 |
| `0x3C2` | The camera's view matrix times the object matrix, four rows |
| `0x3C6` | The object matrix |
| `0x3CA` | The rotation and scale of the object matrix (translation cleared), multiplied by a matrix built from the three axis rows `tiWaterAxes` |
| `0x3CE` | A fixed matrix whose last row is (128, 128, 128, 1) |
| `0x3D2` | The camera position, from `tiWaterSendDirection` |
| `0x3D6` | The unit vector from the camera to the object position, from `tiWaterSendDirection` |
| `0x3DA` | A pair of values from `tiWaterSendItemPair` |
| `0x3DE` | The pair (0.7, 0.05) |

`tiWaterSendGrid` copies a GIF tag into the scratchpad and sends the grid row
pair by row pair. Each row pair is cut into strips of `tiWaterStripColumns` =
29 columns. For each strip, `tiWaterSendStrip` writes, after the GIF tag, the
flat positions of the strip's vertices (two per column, one on each row, with
`y` = 0) and then the simulated vertices of the same points, and unpacks the
block into the double buffer. An `MSCNT` after each strip lets the program
draw it, and a `FLUSH` closes each row pair that has a shorter last strip.
The loop count of the GIF tag is set to the number of vertices of the strip,
so the program sends a triangle strip of the right length.

## Frame pacing

Episode III runs its game loop at a fixed share of the display rate. The
number of vertical syncs one frame should take is `gVsyncsPerFrame` at
`0x00551206`. `xglRenderInit` sets it to 2, so the game normally runs at 30
frames per second on the 60 fields per second of NTSC. Several screens change
it.

| Writer | Value | When |
| --- | --- | --- |
| `xglRenderInit` | 2 | start-up |
| `Game` in `src/main/gameLoop.c` | 2 | at the start of the field loop |
| the logo screen of `OV01` | 2 | |
| `src/main/game_movie.c` | 1, then 2 | for the time of a movie |
| `src/main/NarrEv.c` | 1 | narrated picture events |
| `src/main/EventViewer.c` | 4 or 2 | developer event viewer |
| `src/main/modelViewer.c`, `src/main/dataMode.c` | 1 or 2 | the picture viewers |
| `mainMenuRun` (main menu), the save screen of `saveScreen.c`, the shop screen of `shopScreen.c`, `battleResultScreen.c`, `sceneList.c`, `dataMode.c` | 1 | while the screen is open: they save the old value, set 1, run the screen and restore the value when it closes |

Code that animates in frame steps reads the same variable to scale its
speed: the key guide (`src/main/keyGuide.c`), the battle roster
(`src/main/partyRoster.c`), `sceneList`, `padStatus`, `shopScreen`
and `battleResultScreen` advance their fades by an amount times `gVsyncsPerFrame`,
so a fade takes the same time at 30 and at 60 frames per second. The menu
screens in the table run at 60 frames per second, the field loop at 30.

### The vsync callback

`xglRenderSyncInit` installs `xglRenderVSyncCallback` with Sony's
`sceGsSyncVCallback`. The callback runs in the vertical sync interrupt.

1. It counts the sync in `gVsyncsSinceFlip` (`0x00551214`) and in
   `vsync_tick_count` of the render state.
2. When at least `gVsyncsPerFrame` syncs have passed and the GIF status shows
   an active path (`GIF_STAT` bits `0xC00`) or VIF1 is busy (`VIF1_STAT` bits
   `0x3`), it sets `path_busy_flag`. Otherwise it clears it.
3. It calls `ADXM_ExecVint(0)`, the vertical sync hook of the CRI ADX
   middleware (see [audio.md](audio.md)).
4. It ends the handler with `sync` and `ei`.

### Waiting for the hardware

`xglRenderSyncWait` runs in the render step after the packet is closed.

1. It sets `frame_delta` to 1 when more syncs have passed than
   `gVsyncsPerFrame`, the frame was late, and to 0 otherwise.
2. It polls `sceGsSyncPath(1, 0)` up to 128 times. That call only reports
   whether the DMA channels and the GS paths are still busy. When the path is
   idle and `gVsyncsSinceFlip` has reached `gVsyncsPerFrame`, the loop ends.
   Between polls it calls `mwPlyExecServer`, the server function of the CRI
   Sofdec movie player, so a playing movie keeps decoding while the game
   waits.
3. The first time it sees the path idle with three or more syncs counted, it
   sets `syncBacklogFull`. `src/main/XenoActorEvent.c` reads this flag.
4. When the path is still busy after the last poll, the previous packet is
   treated as hung. The function stops DMA channels 1 and 2 (it holds the
   controller with `D_ENABLEW` = `0x10000`, clears both `CHCR` registers and
   releases it), resets the paths with `sceGsResetPath` and the GS with
   `sceGsResetGraph(1, 0, 0, 0)`, waits with `sceGsSyncPath(0, 0)`, and then
   sends a seven-quadword GS packet from the scratchpad over the GIF channel:
   `TEXFLUSH`, a local copy of 512 x 448 pixels from `dispfb_base` to
   `prev_dispfb_base`, and `TEXFLUSH` again. It then waits for the path and
   for one vertical sync.
5. It resets `gVsyncsSinceFlip` to 0.

The copy in step 4 puts the picture that is on screen into the draw page, so
that the next frame starts from a complete picture instead of the half-drawn
one. The game goes on with the next packet, and the dropped packet is never
drawn.

After the swap, the render step turns `vsync_tick_count` into
`skipped_frame_count`: half the count minus one, at least 0. At the normal
rate of two syncs per frame the value is 0, and it grows by one for every
frame the game fell behind.

The sequence below shows a normal frame at `gVsyncsPerFrame` = 2.

```mermaid
sequenceDiagram
    participant V as Vsync interrupt
    participant R as xglRenderSyncWait
    participant H as GS paths
    Note over R: packet N closed
    V->>V: gVsyncsSinceFlip = 1
    R->>H: sceGsSyncPath(1, 0)
    H-->>R: busy
    R->>R: mwPlyExecServer()
    V->>V: gVsyncsSinceFlip = 2
    R->>H: sceGsSyncPath(1, 0)
    H-->>R: idle
    Note over R: count 2 reached, leave the loop
    R->>R: gVsyncsSinceFlip = 0
    Note over R: swap, environments, send packet N
```

## Brightness and the global fade

The render module darkens or tints the whole frame in two independent ways.

### Screen brightness

The screen adjust menu of `src/main/screenMonitor.c` keeps a brightness level
from -64 to 63 in the save data. `monitorBrightnessStore` turns it into the
`fade_level` byte of the render state: a level of 0 or more becomes
`level * 2 + 0x80` as a byte, a negative level becomes `level + 0x80`. The
byte therefore runs from `0x40` (half brightness) through `0x80` (normal) to
`0xFE` (almost double). `fade_gain` is set to `0x80` by `xglRenderInit` and
never changed. `xglRenderFadeAlpha` multiplies the two and divides by 128,
with a limit of `0xFF`.

How the value is applied depends on the display mode.

- In the scaled mode it is the grey colour of the stretch sprites. The GS
  multiplies each texel by the vertex colour divided by 128, so the copy into
  the display buffer is darker or brighter by that factor.
- In the page swap mode `xglRenderGlobalFadeSend` writes the value into the
  `FIX` byte of the 21-quadword `xglRenderFadePacket` and adds a `REF` to it at
  the end of the packet. The packet opens a `DIRECTHL` block and draws eight
  64-pixel strips over the frame with `PRIM` `0x46`, `TEST` `0x33001`, which
  keeps alpha and depth, and `ALPHA` `0xA9`, which computes
  `Cd * FIX / 128`. The frame is multiplied by the same factor.

`monitorBrightnessStore` is the brightness setter of the screen adjust menu.

### The global fade

`xglRenderGlobalFadeValue` at `0x005511FC` is a colour word `0xAABBGGRR`.
`xglRenderGlobalFadeDraw` turns it into a full-screen colour at step 8 of the
render step.

1. It calls `globalFadeCallback` of the render state when it is set, but
   nothing sets it.
2. When the alpha byte and the whole value are both nonzero, it builds a GS
   list in the scratchpad: depth writes off, `ALPHA` =
   `(Cs - Cd) * FIX / 128 + Cd` with `FIX` = the alpha byte, depth test
   always, `RGBAQ` = the colour, and one sprite from (`0x7000`, `0x7200`) to
   (`0x9000`, `0x8E00`), the whole 512 x 448 frame. The frame is mixed
   towards the colour by alpha / 128.
3. Otherwise it builds the same list with `ALPHA` `0x68` and `FIX` 0, which
   leaves the frame unchanged.
4. Both lists end with 80 more writes of `ALPHA` `0x68`, which change nothing
   on screen. The list goes into the packet as one `DIRECTHL` block.

`xglRenderGlobalFadeValueSet` and `xglRenderGlobalFadeValueGet` write and read
the value. `xglRenderGlobalFadeSet(red, green, blue, alpha)` builds it from
four floats, each clamped to 0..1, with the colours scaled by 255 and alpha by
128, but it has no caller. `xglRenderGlobalFadeReset` sets 0. The users are
the FMV player (save, 0 during the movie, restore), `src/main/filter.c`,
`src/main/sb_natives.c` (which sets 0) and, for the reset, the title screen
and the minigame of `OV04`. The fades that scripts and menus use are mostly
drawn by the screen filters (see
[screen-effects.md](../libraries/screen-effects.md)).

## Textures and image uploads

Textures reach video memory as image transfers inside the packet. The GS
accepts an image after four registers are set: `BITBLTBUF` gives the
destination block, buffer width and format, `TRXPOS` the position, `TRXREG`
the width and height, and `TRXDIR` = 0 starts a transfer from the host. The
pixel data then follows as a GIF image packet.

### Texture sets

`xglPacketTextureTrans(set)` in `src/main/Packet.c` uploads every image of a
texture set into the texture area. The sets on the disc are the XTX picture
sheets of [Models and textures](../formats/models-and-textures.md), which are
not the TXY texture sets of models. A set starts with a header whose word at
`+0x08` is the number of images and whose word at `+0x0C` is the offset of an
entry table. Each entry is 20 bytes.

| Offset | Field | Meaning |
| --- | --- | --- |
| +0x00 | `widthAndBlocks` | Image width in the low 16 bits. When the high 16 bits are nonzero they are the buffer width in 64-pixel units, otherwise it is `(width + 63) / 64` |
| +0x04 | `height` | Image height |
| +0x08 | `vramOffset` | Word offset of the image from the start of the texture area |
| +0x0C | `quadwordCount` | Size of the pixel data in quadwords |
| +0x10 | `pixelDataOffset` | Offset of the pixel data from the start of the set |

For each image it fills two words of the 14-quadword template
`xglPacketTextureTransSetup`: `BITBLTBUF` with the block
`((texture_base << 11) + vramOffset) >> 6` and the buffer width (the format
stays 0, 32-bit), and `TRXREG` with width and height. It copies the template
into the packet as 28 words and adds a `REF` to the pixel data. The template
holds a VIF `NOP` and `DIRECTHL`, a GIF tag with five A+D registers
(`TEXFLUSH`, `BITBLTBUF`, `TRXPOS`, `TRXREG`, `TRXDIR` 0), and the GIF tag
of the image data. The pixel data itself is never copied. It stays in the
loaded file, which must stay in memory until the packet is drawn.

The users are the sprite sets of the battle scene (`src/ov02/ksprite.c`), the
title screen (`src/ov01/title.c`), the font module
(`src/main/xglFontDraw.c`), `src/main/windowFrame.c`,
`src/main/facePicture.c`, `src/main/screenMonitor.c` and
`xglDirectQueueAppendTextureTrans`.

### Image helpers of the direct queue

`src/main/xglDirectQueueRecords.c` adds four helpers on top of this.

| Function | Effect | Callers |
| --- | --- | --- |
| `xglDirectQueueAppendTextureTrans(set)` | `xglPacketTextureTrans(set)`, then a direct queue list with one `TEXFLUSH`, submitted by reference. Remembers the set in `xglLastTextureTransSet` | `src/main/segmentFile.c` |
| `xglDirectQueueLoadImage(data, width, height)` | Uploads a 32-bit image of `width` x `height` to block `0x3800` (14336, the start of the texture area at page `0x1C0`) with Sony's `sceVif1PkRefLoadImage`, buffer width `width / 64 + 1`, then a `TEXFLUSH` | `src/main/jpegLoad.c`, `src/main/dataMode.c` |
| `xglImageUploadHalves(request)` | Uploads an image in two halves to block `0x3800` and draws each half at once as a textured sprite (see below) | `src/main/modelViewer.c` |
| `xglJpegLoadDecode(request)` | Allocates `width * height` bytes from the pool, loads the file named by the request's key into it through `xcLoadFile`, waits for the disc queue, decodes it with `xglJpegDecode` into the request's destination and frees the buffer | `src/main/modelViewer.c` |

`xglImageUploadHalves` splits the image at half its height. The texture area
is 512 KiB, enough for 512 x 256 pixels in 32-bit colour, A full-screen
picture of 512 x 448 pixels needs 896 KiB, so it cannot be uploaded in one
piece, and each half of 448 KiB fits. For each
half it uploads the pixels, then draws them with a direct queue list:
`TEXFLUSH`, `TEX0` (block `0x3800`, 512 x 512, 24-bit, so the alpha of the
image is ignored), scissor 512 x 448, a test that passes only where the
destination alpha bit is 0, with the depth test `GEQUAL`, normal alpha
blending, the blended textured sprite primitive, clamping, a neutral colour,
and the two corners from screen pixel (0, h × i) to (width, h × (i + 1)),
where `h` is half the image height and `i` the number of the half. The picture
viewer of `src/main/modelViewer.c` draws its pictures this way after
`xglJpegLoadDecode` has decoded them. The JPEG decoder itself is described in
[save-data.md](save-data.md).

`xglJpegLoadDecode` belongs to the picture loading code and only lives in
this file.

## 2D drawing

The game has no general 2D library at the render level. 2D drawing is done by
writing GS register lists in one of the ways described under
[Writing into a packet](#writing-into-a-packet). The larger 2D systems, the
font module, the windows and the `nj` planes, have their own pages
([fonts-and-text.md](../libraries/fonts-and-text.md),
[ui-windows.md](../libraries/ui-windows.md), [nj.md](../libraries/nj.md)).
This section covers the small helpers of the owned files.

### Frame page values

Two functions of `src/main/gs_packet_setup.c` return register values for the
three full-screen pages. They read the render state through the shifted
`SRenderState` view of that file, so their page names differ from the real
fields.

| `framePage` | Name in the file | Real field | Page in the scaled mode |
| --- | --- | --- | --- |
| 0 | `display_buffer_base` | `display_buffer_base` (+0x16) | `0xE0`, the draw buffer |
| 1 | `draw_buffer_base` | `flip_base` (+0x18) | `0xE0`, the draw buffer |
| 2 | `flip_base` | `work_buffer_base` (+0x0E) | `0x150`, the work page |

- `gsMakeFrame(framePage, unused)` returns a `FRAME` value for that page,
  512 pixels wide (`FBW` 8), 32-bit, no mask. The second argument is ignored.
  Callers are `src/main/windowFrame.c`, `src/main/messageControl.c`,
  `src/main/balloonCompositor.c` and the fade bands below.
- `gsFramePageTexture(framePage, tcc)` returns a `TEX0` value that binds the
  page as a 512 x 512 32-bit texture with the given `TCC`. For page 0 the
  palette base `CBP` is set to `texture_base`. Callers are
  `src/main/windowFrame.c` and `src/main/balloonCompositor.c`.

With these, a 2D effect can draw into the current frame, sample the previous
picture or use the work page as a scratch surface.

### Fade bands of the minigame

`src/main/gs_packet_setup.c` also holds two fades that only the minigame of
`OV04` uses. Each has an eight-byte block: a byte `fadeIn` and a float
`fade`. Every call moves `fade` by 0.1 towards 1 when `fadeIn` is set and
towards 0 when it is not, so a fade takes ten frames.

- `gsLetterboxFadeDraw` draws black bars at the top and bottom of the screen
  while its fade is not 0. Each bar is `sin(fade * 1.57) * 30` pixels high
  and drawn as Gouraud-shaded, blended triangle strips (`PRIM` `0x4C`) into
  page 0: solid black (alpha `0x80`) up to five pixels before the edge, then
  a five-pixel gradient to alpha 0. `gsLetterboxFadeSet` controls it. The board
  scripts of `src/ov04/board_script.c` set it while demo input is on, and
  `src/ov04/board_play.c` clears it.
- `gsMenuDimFadeDraw` adds `FRAME_1` for page 0 and a seven-quadword fade
  template through `fadeLayerAppend` in `src/main/windowFrame.c`, whose
  colour alpha is `fade * 70`. `src/ov04/menus.c` calls `gsMenuDimFadeSet(1)`
  when it opens one of its menus, and `board_play.c` clears it.

Both are called at the start of `placedRecordsDraw` in
`src/ov04/transform_pool.c`, which `OV04` installs in final packet slot 10.
`gsLetterboxFadeClear` and `gsMenuDimFadeClear` reset the blocks when the
minigame starts.

### Sprites and lines

| Function | File | What it draws | Callers |
| --- | --- | --- | --- |
| `gsSpriteDrawRect(left, top, right, bottom)` | `gs_packet_setup.c` | A blended flat sprite in grey `0x40202020` into page 0, through the scratchpad batch | none |
| `xglDirectQueueLineScaled(start, end, color)` | `xglDirectQueueRecords.c` | A line (`PRIM` `0x141`, blended) with normal alpha blending, the alpha scaled by `xglFontScaleAlpha`, from float screen pixels | the panels of `segmentFile.c`, `selectPanel.c`, `hudPanels.c`, `databaseScreen.c` |
| `xglDirectQueueLineFlat(start, end, color)` | `xglDirectQueueRecords.c` | The same line with a ready colour word | the same files |
| `xglDirectQueueAppendWorldLine(start, end, color)` | `xglDirectQueueRecords.c` | Projects two world points through the active camera and draws a line between them when neither is clipped | none |
| `pxyDrawWorldLine(from, to, color)` | `pxyFrameFill.c` | Projects two world points through each of the four studio cameras that is enabled and defers a depth-tested line for it with key 10 | none |

The screen lines convert pixel coordinates with `(x + 1792) * 16` and
`(y + 1824) * 16` and use the depth `0xFFFF00`, close to the nearest value, so
they pass a `GEQUAL` depth test against almost everything. `pxyDrawWorldLine` refuses points that are not 16-byte aligned or
whose first point is not between `0x00100000` and `0x01FAFFFF`, which
rejects pointers outside the game's part of main memory, and clamps the colour
to 0..255.

### Vector debug text

`src/main/debugDraw.c` holds a small vector font that the developer tools draw
with. Each glyph is a byte array: the advance (7 for every glyph), then pairs of
(x, y) points in a cell of about 6 x 8, where the pair `0xFE, 0xFE` lifts the
pen and `0xFF` ends the glyph. There are glyphs for the digits, the upper and
lower case letters and the characters `.`, `/`, `_`, `(` and `)`. A space
advances 7 and any other character draws nothing and advances 0. Two tables
index the glyphs: one for `0` to `9` and `A` to `Z` (36 entries), one for
`a` to `z`.

`debugDrawChar(character, x, y, scale, color, z, flushNow)` turns one glyph
into a direct queue list: `TEST` with the depth test `GEQUAL`, depth writes
on, the colour, then `PRIM` = line strip and one `XYZF2` per point at
`(x + point * scale + 1792) * 16`. A pen lift writes `PRIM` again, which starts
a new strip. With `flushNow` the list is submitted at once by reference.
Otherwise it is deferred with key 10 and drawn with group 5 in final packet
slot 13.

| Function | Effect |
| --- | --- |
| `debugDrawString(text, x, y, scale, color, depth, flushNow)` | Draws a string, advancing by the glyph advance times the scale |
| `debugDrawStringShadow(...)` | Draws the string in black one pixel down and right, then in colour |
| `debugDrawStyleSet(color, depth, scale)` | Sets the colour, depth and scale for `debugDrawPrintf` |
| `debugDrawPrintf(x, y, format, ...)` | Formats into a 512-byte buffer and draws it at once |

The event viewer and the profile list use the shadowed form. The file also
defines `gPxyLightDirtyFlag`, the light change flag that `pxyFlush` tests.

### Debug print through the font

`xglFontDebugPrintAt(x, y, format, ...)` in `gs_packet_setup.c` formats into
a buffer from `xglFontDebugTextAlloc` and prints it with `xglFontDebugPrintf`
at half the given coordinates, behind the control code prefix
`0x0B 0x0D 0x02`. The callers are camera and movie debug code
(`src/main/cameraTrack.c`, `src/main/cameraModule.c`,
`src/main/segmentSpline.c`, `src/main/messageRuntime.c`). The control codes are
described in [fonts-and-text.md](../libraries/fonts-and-text.md).

### The effect draw list helpers

`src/main/draw_list.c` holds eight small helpers on `svDrawList`, the draw
list of the `sv` layer at `0x00771180`. They append quadword slots to
`svDrawList.entries` at `end_index` and advance it.

| Function | Effect |
| --- | --- |
| `drawListSetFlushCode(code)` | Sets the closing record that `svDrawListFlush` appends |
| `drawListGetSlots` | Returns the slot table |
| `drawListGetNextSlot` | Returns the first free slot |
| `drawListCommitSlot`, `drawListCommitSlots(n)` | Advance `end_index` by 1 or `n` |
| `drawListAppendSlot(slot)` | Appends a slot given by value |
| `drawListAppendSlotHalves(low, high)` | Appends a slot given as two doublewords |
| `drawListAppendFourSlots(slots)`, `drawListAppendSlotCopy(slot)` | Append copies of four slots or one slot |

None of them has a caller in the executable. The draw list itself is used by
`src/main/sv_get_image_item.c` and described in [sv.md](../libraries/sv.md).

The same file holds `resetWaitForPad`, which prints `"RESET"` with the debug
font, selects the full clear and calls `xglSleep` until SELECT and START are
held together on the first controller. It has no caller either.

## Profiling

`src/main/pxyProfile.c` measures named sections of a frame with EE timer 1.
The timer's count register is at `0x10000800`. Each tick is counted as
0.0052173799 milliseconds, about 5.2 microseconds. There are 32 slots of
`0x110` bytes at `0x008C06B0`.

| Offset | Field | Meaning |
| --- | --- | --- |
| +0x00 | `startTicks` | Timer count at the last `pxyProfileBegin` |
| +0x04 | `totalTicks` | Sum of the measured intervals |
| +0x0C | `inUse` | Slot taken |
| +0x10 | `name[128]` | The section name |
| +0x90 | `text[128]` | The formatted line `"%s  %3.2f"` |

| Function | Effect |
| --- | --- |
| `pxyProfileBegin(name)` | Finds the slot with that name, or takes the first free one and clears it, then stores the timer count |
| `pxyProfileEnd(name)` | Adds the ticks since the start to the total, writes the text line and returns the total in milliseconds |
| `pxyProfileEndMs(name)` | The same without the text line |
| `pxyProfileGetMs(name)` | Returns the total of a slot in use |
| `pxyProfileGetMsUnchecked(name)` | Returns the total of any slot with that name, in use or not |
| `pxyProfileClearEntries` | Frees all 32 slots |
| `pxyProfileDrawEntries` | Draws the text of every slot in use with `debugDrawStringShadow`, from y = 100 in steps of 17, at scale 1.3 |

`pxyFlush` measures itself as `"pxyFlush"`, draws the list when
`pxyProfileDrawFlag` is set and clears all slots at its end. The field loop
in `src/main/gameLoop.c` measures its phases under the names `AI`, `Obj`,
`ActorDoit`, `Camera`, `Effect`, `Talk` and `ActorDisp`, and
`src/main/NarrEv.c` measures `DecodeJpeg`. Because `pxyFlush` clears the
slots, only sections that run between two flushes appear in the list.
`pxyProfileDrawFlag` is never set to a nonzero value, so the list is not
drawn in the release.

The interrupt handler of VIF1 in `src/main/xgl_intc.c` uses the same timer to
measure how long the hardware takes for a packet, between the two
`0x91000000` markers of the render step (see [xgl.md](../libraries/xgl.md)).

## Start-up

The render system is set up in `InitializeSystem` in
`src/main/control_entry.c`, after the IOP modules are loaded (see
[title-and-boot.md](../game/title-and-boot.md)). The rendering part runs in
this order.

1. `xglDmaInitial` and `xglIntrInit` set up the DMA channels and the
   interrupt handlers (see [xgl.md](../libraries/xgl.md)).
2. `xglGeometryInit` prepares the geometry state.
3. `xglPacketInitDoubleBuffer(0xB00000, 0x180000, 50.0f)` creates the two
   packet halves.
4. `xglRenderInit` sets brightness gain and level to `0x80`, clears the PAL,
   progressive and full colour flags, runs `xglRenderScanLineInit` (VIF error
   masks, GS reset for NTSC, vsync callback) and `xglRenderSetReso(0)`
   (render state, draw, display and clear environments, then
   `xglStudioReset` and `xglStudioMainCameraInit`), clears the counters, sets
   `gVsyncsPerFrame` to 2, clears the 21 final packet callbacks, resets the
   global fade, constructs the model library with `nmlModelConstruct` (which
   installs slots 13 and 14), turns state exchange off, enables interrupt 5
   with `xglIntcEnable`, and clears the lock and the hold.
5. `xglFontInitial`, `moviePlayerSetSize` and `systemStateInit`
   prepare the font module, the movie player size and two text buffers in the
   scratchpad.

`gameBootAndScreenLoop` then opens the disc, calls `xglRenderScaledBegin`,
which turns the scaled mode on, runs `xglRenderInit` a second time in that
mode and starts the movie player, and renders one frame with
`xglRenderFrame`. The display is still dark at this point, because
`xglRenderDispEnvInit` cleared the enable bit. The logo screen of `OV01`
turns it on with `xglRenderDispEnvFlagSet` after its first frame.

The flowchart below shows the start-up of the render system.

```mermaid
flowchart TD
    A["InitializeSystem"] --> B["xglDmaInitial, xglIntrInit"]
    B --> C["xglPacketInitDoubleBuffer<br/>0xB00000, 2 x 1.5 MiB"]
    C --> D["xglRenderInit"]
    D --> D1["xglRenderScanLineInit<br/>sceGsResetGraph NTSC, vsync callback"]
    D1 --> D2["xglRenderSetReso<br/>pages, DrawEnv, DispEnv, ClearEnv"]
    D2 --> D3["gVsyncsPerFrame = 2,<br/>callbacks cleared, nmlModelConstruct"]
    D3 --> E["xglFontInitial, moviePlayerSetSize"]
    E --> F["gameBootAndScreenLoop:<br/>xglRenderScaledBegin"]
    F --> G["scaledDisplayMode = 1,<br/>xglRenderInit again"]
    G --> H["xglRenderFrame"]
    H --> I["OV01 logo:<br/>xglRenderDispEnvFlagSet, display on"]
```

`xglRenderStart(mode)` would set `progressiveMode`, rerun the scan line set
up, enable the interrupts and turn the display on, but nothing calls it.

## The order of drawing in a frame

Putting the parts together, a packet of the field in the scaled mode holds
its data in this order. Each line is drawn on top of the ones before it.

| Order | Content | Written by |
| --- | --- | --- |
| 1 | Stretch pass of the previous frame into the display buffer | `xglRenderSwapBase` at the start of the packet |
| 2 | Clear of the draw buffer (depth only in the field) | `xglRenderSwapBase` |
| 3 | Direct blocks and texture uploads written during the frame | code that writes into the current packet directly, such as `xglPacketTextureTrans` |
| 4 | First `0x91000000` marker | `pxyVif1EmptyPacketStart` |
| 5 | 3D effect records | `sefDrawEffectRecords3D` |
| 6 | Models of the four cameras with their shadows, mask passes and direct entry groups 3, 4, 0, 1, 2 | `pxyFlush` |
| 7 | Final packet callbacks 0 to 20: effect lists, motion blur, filters, the screen of slot 10, the `gifState` effect, direct entry group 5, frame copy, movie overlay, transitions, `nj` messages | `xglRenderFinalPacket` |
| 8 | Models flagged dirty, once more | `pxyStateConsumeDirty` |
| 9 | Text and window sprites | `xglFontUpdateState` |
| 10 | Global fade colour | `xglRenderGlobalFadeDraw` |
| 11 | Brightness pass, page swap mode only | `xglRenderGlobalFadeSend` |
| 12 | Second marker, end tag | `pxyVif1EmptyPacketRestart`, `xglPacketMove` |

Item 3 needs a word. Code that writes into the current packet while the frame
is running, rather than queuing for the render step, lands before the models.
`xglPacketTextureTrans` writes straight into the current packet, so a texture
set uploaded during the frame is in video memory before every draw that the
render step adds later.

The diagram below shows the same order as layers.

```mermaid
flowchart TB
    S["stretch pass and clear"] --> U["uploads and direct blocks<br/>written during the frame"]
    U --> M["models, shadows, mask passes<br/>direct entry groups"]
    M --> CB["final packet callbacks<br/>effects, filters, screens, overlays"]
    CB --> T["text and windows"]
    T --> FADE["global fade and brightness"]
```

## Other code in the owned files

Some files of this page also hold functions that have nothing to do with
rendering.

**`scriptedCameraSetupInit(setup)`** in `src/main/gs_packet_setup.c` clears a
208-byte camera setup record and fills its defaults: the pitch and yaw limits at `+0x50` and
`+0x58` as -π to π (`3.1415903568267822`), the field of view at `+0x30` set
to `0.6981312` (40 degrees in radians), the record id at `+0x94` set to 9999,
which means no record, and the two focus slots at `+0xB0` and `+0xBC`, the
depth of field bands. Slot 0 gets the alpha byte `0xC0`, 1 pass, a count of
2 and the length 0.3, slot 1 the alpha 95, 1 pass, a count of 2 and the
length 1.0. When the player model, the display model with key 0, has flag
`0x100` (tested by `rgDispModelHasFlag100`), the two lengths are 3.0 and 10.0
instead. [Cameras](../game/cameras.md) describes these fields. The caller is
`src/main/scriptedCamera.c`, described with the cameras in
[xgl.md](../libraries/xgl.md).

**`xglPointOffsetAlongDirection(result, origin, firstDirection, base,
secondDirection)`** in the same file solves the closest approach of two lines.
With `d = base - origin`, `a = |first|²`, `b = first · second`,
`c = |second|²`, `e = d · first` and `f = d · second`, it computes
`t = (b·e - a·f) / (a·c - b²)` and writes `base + t * second`, the point on
the second line `base + t * second` that is closest to the first line through
`origin`. It returns 0 without writing when the lines are parallel. The two
vector additions are done with VU0 instructions. The caller is
`src/main/cameraViewFit.c`. The maths helpers are described in
[math.md](../libraries/math.md).

**`xglStringCompareUntilEnd(left, right)`** returns 1 at the first differing
character and 0 when either string ends first, so a string equals every
prefix of itself. `src/main/keywordLabel.c` uses it. **`countWordsUntilZero`**
counts the words before the first zero word and has no caller.

**`src/main/Packet.c`** also holds two data tables that no code reads:
`gPacketUnreadFloatTable`, 384 floats, and `gPacketUnreadSentinelWords`, twelve
words of `0xFFFFFFFF`.
