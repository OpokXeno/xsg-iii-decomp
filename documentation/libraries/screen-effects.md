# Screen effects

Screen effects are everything the game draws over a finished picture by reading the picture back as a texture. The GS of the PS2 can use any part of video memory as a texture, so a frame that has been drawn can be copied into a spare page, shrunk, stretched, shifted, tinted or cut into strips, and then drawn back over itself with a blend. Blurs, depth of field, heat shimmer, ripples, colour correction, monochrome scenes, noise, wipes, cross fades, fades to a colour and the bubble dissolve of scene changes are all made this way. None of them uses a model or a texture file. They only use the frame itself, a few spare pages of video memory and the GS blend unit.

Three families of code share this work. The largest is the filter system of `src/main/filter.c`: 48 numbered filters (BLUR, MOSAIC, MONOTONE, CROSS FADE, RIPPLE, SHIMMER, CUT IN and the others) that scripts, cutscenes, cameras, menus and the battle code request through small parameter records called slots. A per-frame callback runs every requested filter after the scene has been drawn. The second family is `gifState` in `src/main/gifState.c`, a small register queue with six screen modes (radial blur, ring, camera quad, jitter grid, fade quad and none), an echo blur that gives models a soft glow, and a few full-screen passes. The third is the draw environment record, one structure that describes a single rectangle copy from one page to another with a blend, used by the filters and by the effect system for its own glow.

All of these effects run late in the frame, after models, effects and the packet flush, through the final-packet callbacks of the render state. The page explains the video memory pages they use, the GS register values that come back again and again, the slot system that schedules the filters, every filter in turn, the `gifState` modes, the glow passes, and the small test programs that exercise them.

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/main/filter.c` | The filter system: the draw environment record and its packet, the area senders, rectangle fills, the packet builder `xglPacket*`, the slot tables and the per-frame dispatcher, the handlers of all 48 filter numbers, the two particle emitters and their effect slots, and the fixed-slot commands used by fades and transitions (196 functions) |
| `src/main/gifState.c` | The `gifState` register queue (`gifStateReset`, `gifStateAddReg`, `gifStateFlush`), the setup context, the five drawing modes, the echo blur and its custom variant, the depth fade, the glow passes, the offset copies, the camera travel blur and the per-frame glow hook (28 functions) |
| `src/main/gif_state_model.c` | `gifStatus`, the parameter block of the `gifState` modes, and its nine setters |
| `src/main/gifFade.c` | `gifFadeFrameCallback`, a fading copy of the previous frame used by the `Gtest` program, plus two small functions of other subjects (`renderScaledModeOffOnPad` and `quadVertexSlotReset`) |
| `src/main/glow.c` | The glow test scene (`glowRunScene`), original file name `"glow.euc.c"`: a landscape and a character moved with the pad |
| `src/main/drawArea.c` | Three setters of the draw environment record (`drawAreaSetWindow`, `drawAreaSetExtended`, `drawAreaSetExtendedWide`) |
| `include/main/gifState.h` | The `GifStatusBlock` layout |
| `include/main/filter.h` | The one public prototype of `filter.c` used by the battle overlay (`filterCutInStart`) |

## Where the effects run in a frame

The frame of the game ends in `xglRenderMove` (`src/main/xgl_render.c`). Its first steps finish the 3D picture and its last steps hand the picture to the display. Screen effects sit between the two. The order of the calls is fixed:

1. `pxyVif1EmptyPacketStart` opens the packet of the frame.
2. `sefDrawEffectRecords3D` draws the 3D effects (see [sef](sef.md)).
3. `pxyFlush` sends the remaining model packets (see [pxy](pxy.md)).
4. `gifStateUpdateGlowCallback` decides whether the echo blur glow runs this frame (see [The glow hook](#the-glow-hook)).
5. `xglRenderFinalPacket` runs the final-packet callbacks in order, from slot 0 to slot 20.
6. `pxyStateConsumeDirty` and `xglFontUpdateState` finish model and font state, so text is drawn after the screen effects and is not blurred by them.
7. `xglRenderGlobalFadeDraw` and `xglRenderGlobalFadeSend` draw the global fade, a full-screen colour whose value the fade filters can set (see [GLOBAL FADE, PREV FADE and POST FADE](#global-fade-35-prev-fade-39-and-post-fade-40)).
8. `xglPacketMove` and `xglRenderSyncWait` send the packet and wait for the vertical blank.

The render state block `gRenderStateBlock` (at `0x004C8390`, described on the [rendering page](../architecture/rendering.md)) holds 21 final-packet callbacks at +0x1C. Each is a function that takes the current packet. `xglRenderFinalPacket` calls every slot that is not zero. The screen effects own several of these slots. The table lists every slot whose owner is known from the code.

| Callback slot | Offset in the block | Installed by | What it draws |
| --- | --- | --- | --- |
| 2 | +0x24 | `gifStateUpdateGlowCallback` | `gifStateDrawEchoBlur`, the glow of models that asked for one (the source calls this slot `gRenderFadeCallbacks`) |
| 7 | +0x38 | `slotSystemInit` | `slotSendFrame`, the filter dispatcher |
| 9 | +0x3C | the battle overlay | A battle callback cleared when a battle ends |
| 10 | +0x40 | `njPlaneSetHook` | A range indicator |
| 11 | +0x48 | `gifStateSetMode` | The selected `gifState` mode (the source calls this slot `gifStateModeHook`) |
| 13 | +0x50 | `nmlModelConstruct` | Model entry group 5 |
| 14 | +0x54 | `nmlModelConstruct` | The model frame copy |
| 17 | +0x60 | the `Gtest` program | `gifFadeFrameCallback` (the source calls this slot `gStateFrameCallbacks`) |
| 18 | +0x64 | `slotSystemInit` | `slotSetFixedValue`, which runs POST FADE |

So within one frame the glow is drawn first, then the filters, then the `gifState` mode, then the model frame copy, and POST FADE comes last of all. A fade to black requested as POST FADE therefore covers every other screen effect, and a blur requested as a filter blurs the glow too.

The flowchart shows the end of the frame with the screen effect callbacks in their order.

```mermaid
flowchart TD
    A["sefDrawEffectRecords3D<br/>pxyFlush"] --> B["gifStateUpdateGlowCallback<br/>arm or disarm the echo blur"]
    B --> C["xglRenderFinalPacket"]
    C --> S2["slot 2: gifStateDrawEchoBlur<br/>(glow, when armed)"]
    S2 --> S7["slot 7: slotSendFrame<br/>all requested filters"]
    S7 --> S11["slot 11: gifState mode<br/>radial blur, ring, camera quad ..."]
    S11 --> S14["slots 13 and 14: model passes"]
    S14 --> S17["slot 17: gifFadeFrameCallback<br/>(Gtest only)"]
    S17 --> S18["slot 18: slotSetFixedValue<br/>POST FADE"]
    S18 --> D["font state, global fade"]
    D --> E["xglPacketMove, VSync, page swap"]
```

## Pages and coordinates

Every screen effect moves rectangles between pages of video memory. A page here is a base address in GS memory given in units of 2048 words (the FBP of a FRAME register, multiplied by 32 for the TBP of a TEX0 register). The render state block keeps the page numbers as 16-bit words. Three files read the same words under different names, which is worth knowing when reading the code.

| Offset | `xgl_render.h` name | `filter.c` name | `gifState.c` name | Role in the effects |
| --- | --- | --- | --- | --- |
| +0x08 | `zbuf_base` | `depthBase` | | The depth buffer, used by the filters that test depth |
| +0x0A | `dispfb_base` | `displayPage` | | The page the display circuit reads, the 640-wide 16-bit display buffer in the scaled display mode |
| +0x0E | `work_buffer_base` | `workBase` | `GIF_PAGE_WORK` (index 7) | A full-size spare page, the main scratch page of the effects |
| +0x10 | `aux_page` | `unk10` | | A half-size spare page (256 by 224 copies go here) |
| +0x12 | `texture_base` | `spareBase` | `GIF_PAGE_GLOW_SOURCE` (index 9) | A second spare page, used at half size |
| +0x14 | `aux_page2` | `unk14` | | A third half-size spare page |
| +0x16 | `display_buffer_base` | `drawBase` | `GIF_PAGE_SCREEN` (index 11) | The page the frame is being drawn into, which the effects read and write back |
| +0x18 | `flip_base` | `largeBase` | index 12 | The other page of the double buffer, which holds the previous frame. At the end of a frame `src/main/xgl_render.c` makes the drawn page `flip_base`, and `xglRenderDispEnvMove` points the display at it, so it is the picture on the screen while the next frame is drawn |

In `filter.c` the page `drawBase` is the picture of the current frame, and `spareBase` is a spare page that the filters use as a second work area. The rest of this page calls the pages by their role: "the work page" (`workBase`), "the frame page" (`spareBase`) and "the display page" (`drawBase`).

### GS coordinates

The GS works in 12.4 fixed point inside a 4096 by 4096 window. The game places its 512 by 448 picture with its top-left pixel at (1792, 1824), which is `gifStateOriginX = 0x700` and `gifStateOriginY = 0x720`. A pixel coordinate becomes a GS coordinate as

```
gsX = (0x700 + x) * 16 - 8     (top-left 0x6FF8)
gsY = (0x720 + y) * 16 - 9     (top-left 0x71F7)
```

The half pixel shift (−8) and the slightly larger vertical shift (−9) put sprite edges exactly on pixel centres, which keeps a copy of the screen from drifting by a fraction of a pixel. `gifState.c` writes these formulas as the macros `GIF_X` and `GIF_Y`. `filter.c` uses the same numbers as constants: the full screen sprite always runs from `0x71F76FF8` (x low, y high) to `0x8DF78FF8`, that is from (0, 0) to (512, 448). Texture coordinates use the same 12.4 format without the shift, so a UV of `512 << 4` is the right edge of a 512-wide texture.

In the scaled display mode the display page is 640 pixels wide (TBW 10) with 16-bit pixels (PSM 2). The filters that read the display page scale their source rectangle by 1.25 so that the 640-wide picture maps onto the 512-wide screen.

### Blend equations

The GS blends a source colour Cs with the destination colour Cd as `(A − B) × C / 128 + D`, where A, B and D are chosen among Cs, Cd and zero, and C is the source alpha, the destination alpha, or a fixed value FIX. The ALPHA register packs the four choices in its low byte and FIX in bits 32 to 39. The same few values appear everywhere in this code.

| Low byte | Selection | Equation | Use |
| --- | --- | --- | --- |
| `0x64` | A=Cs, B=Cd, C=FIX, D=Cd | `(Cs − Cd) × FIX + Cd` | Normal blend, a cross fade by FIX |
| `0x68` | A=Cs, B=0, C=FIX, D=Cd | `Cs × FIX + Cd` | Additive blend, glows and brightening |
| `0x62` | A=0, B=Cs, C=FIX, D=Cd | `Cd − Cs × FIX` | Subtractive blend, darkening |
| `0xA8` | A=Cs, B=0, C=FIX, D=0 | `Cs × FIX` | A plain copy scaled by FIX (with FIX `0x80` an exact copy) |
| `0x54` | A=Cs, B=Cd, C=Ad, D=Cd | `(Cs − Cd) × Ad + Cd` | Normal blend weighted by the destination alpha |
| `0x58` | A=Cs, B=0, C=Ad, D=Cd | `Cs × Ad + Cd` | Additive blend weighted by the destination alpha |
| `0x52` | A=0, B=Cs, C=Ad, D=Cd | `Cd − Cs × Ad` | Subtractive blend weighted by the destination alpha |
| `0x98` | A=Cs, B=0, C=Ad, D=0 | `Cs × Ad` | Copy weighted by the destination alpha |
| `0xA4` | A=Cs, B=Cd, C=FIX, D=0 | `(Cs − Cd) × FIX` | Used by NEGAPOSI: a white sprite minus the picture is its negative |
| `0x44`, `0x48`, `0x42` | C = source alpha | normal, additive, subtractive by the vertex alpha | Used by MOSAIC, SHIMMER and the mist emitter |

The four variants that use the destination alpha (`0x54` to `0x98`) are how several filters limit an effect to part of the screen. They first write a mask into the alpha channel of the destination (with FBA, which forces the top bit of every written alpha, or with a plain alpha fill), then draw with a blend that reads that alpha back. The other way to limit an effect is the depth test: a sprite drawn at depth Z with ZTEST GEQUAL (TEST value `0x50000`) only covers pixels whose stored depth lets it through, so an effect drawn at a chosen depth only touches the part of the scene in front of or behind that depth.

### The GS registers used

The effects write a small set of GS registers through A+D packets. Every effect packet is a list of these pairs.

| Register | Address | What the effects use it for |
| --- | --- | --- |
| PRIM | `0x00` | Sprite (6), triangle fan (5), triangle strip (4), line strip, with texture, gouraud, blend and UV bits |
| RGBAQ | `0x01` | The vertex colour. `0x80808080` with Q 1.0 is the neutral colour that leaves a texture unchanged |
| UV | `0x03` | Texture coordinates in 12.4 |
| XYZF2 / XYZ2 | `0x04` / `0x05` | Vertex positions, Z carries the test depth |
| TEX0_1 | `0x06` | The texture page, width, format and size |
| CLAMP_1 | `0x08` | Clamping or a region repeat of the texture |
| TEX1_1 | `0x14` | Bilinear filtering (value `0x60` turns on linear magnification and minification) |
| SCISSOR_1 | `0x40` | The drawing window, usually the camera window |
| ALPHA_1 | `0x42` | The blend equation and FIX |
| TEST_1 | `0x47` | Depth test and destination alpha test |
| FBA_1 | `0x4A` | Forces the alpha MSB of drawn pixels, used to write masks |
| FRAME_1 | `0x4C` | The target page, its width and a write mask |
| ZBUF_1 | `0x4E` | The depth page, with depth writes masked during effects |
| TEXFLUSH | `0x3F` | Waits until earlier drawing has reached memory before reading it as a texture |
| COLCLAMP | `0x46` | Clamps blended colours instead of wrapping them (CORRECT turns it on) |

A TEXFLUSH starts almost every effect packet. Without it the GS could read a page as a texture while an earlier sprite was still being written into it.

## The draw environment record

Most simple screen copies go through one structure: the draw environment record `gDrawArea`, a static `DrawEnvRecord` in `src/main/filter.c`. `drawEnvGetRecord` returns its address, a setter fills it, and `drawEnvSendRecordPacket` turns it into one GIF packet that copies a rectangle of a source page into a rectangle of a target page with a chosen blend. Copies at half size, double size, with an offset or with a tint are all the same packet with other numbers.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `s32` | `workBase` | The source page, read as the texture (TEX0 TBP is this times 32) |
| +0x04 | `s32` | `frameBase` | The target page (FRAME FBP) |
| +0x08 | `s32` | `red` | Tint red, used only when `DRAW_FLAG_COLOR` is set |
| +0x0C | `s32` | `green` | Tint green |
| +0x10 | `s32` | `blue` | Tint blue |
| +0x14 | `s32` | `blendFix` | FIX of the ALPHA register, 0x80 is full strength |
| +0x18 | `s32` | `blendMode` | 0 to 7, picks the blend equation (table below) |
| +0x1C | `s32[4]` | `sourceRect` | Source rectangle in texels: left, top, right, bottom |
| +0x2C | `s32[4]` | `destinationRect` | Target rectangle in pixels: left, top, right, bottom |
| +0x3C | `s32` | `textureBlockWidth` | Texture buffer width in units of 64 pixels (TEX0 TBW) |
| +0x40 | `s32` | `frameBlockWidth` | Frame buffer width in units of 64 pixels (FRAME FBW) |
| +0x44 | `s32` | `texturePsm` | Texture pixel format (TEX0 PSM) |
| +0x48 | `s32` | `framePsm` | Frame pixel format (FRAME PSM) |
| +0x4C | `s32` | `unk4C` | Unused: no code reads or writes it |
| +0x50 | `s64` | `zbuf` | The ZBUF register value |
| +0x58 | `s64` | `test` | The TEST register value |
| +0x60 | `s64` | `clamp` | The CLAMP register value |
| +0x68 | `s32` | `flags.word.z` | The Z written with every vertex |
| +0x6C | `s32` | `flags.word.bits` | Edge, inset and colour flags (the high word of the 64-bit `flags`) |

`slotSystemInit` gives the record its defaults: TEST `0x30000` (depth test on, ALWAYS pass), CLAMP 0, and ZBUF on the depth page with format `0x31` and depth writes masked. Effects therefore never change the depth buffer when they copy pictures around.

The blend mode number selects one of eight equations. The numbering is the same everywhere a filter takes a "blend mode" parameter that it passes through to the record.

| `blendMode` | ALPHA low byte | Result |
| --- | --- | --- |
| 0 (and any other value) | `0x64` | Normal blend by FIX |
| 1 | `0x68` | Add the source scaled by FIX |
| 2 | `0x62` | Subtract the source scaled by FIX |
| 3 | `0xA8` | Copy the source scaled by FIX |
| 4 | `0x54` | Normal blend by the destination alpha |
| 5 | `0x58` | Add by the destination alpha |
| 6 | `0x52` | Subtract by the destination alpha |
| 7 | `0x98` | Copy by the destination alpha |

The high word of `flags` holds three groups of bits. They are cleared by every send, so a caller sets them again for each copy.

| Bits of the 64-bit word | Name | Effect |
| --- | --- | --- |
| 32 to 35 | `DRAW_FLAG_EDGE(0..3)` | For each set bit (top, bottom, left, right) draw a one-pixel textured line along that edge of the target with the exact edge texels, then move that edge of the target rectangle in by one pixel |
| 40 to 43 | `DRAW_FLAG_INSET(0..3)` | For each set bit (top, bottom, left, right) move that edge of the source rectangle in by one texel |
| 48 | `DRAW_FLAG_COLOR` | Use the record colour as the vertex colour, otherwise the neutral `0x80808080` |

Both the edge lines and the insets solve the same problem. A bilinear copy at a different scale reads half a texel outside the source rectangle at its border, and the border pixels pick up colour from beyond the window. The edge lines copy the outermost row or column without filtering. The insets shrink the source so the filter never reaches outside it.

### Sending the record

`drawEnvSendRecordPacket` builds its packet in the scratchpad at `0x70000000` with the packet builder described below, then sends it as direct data. The steps:

1. Open a GIF tag (`0x8000` end of packet, one register per loop in A+D mode).
2. TEXFLUSH, FBA 0, then ZBUF, TEST and CLAMP from the record.
3. FRAME: the target page, its width, its format, and a write mask of `0xFF000000` so that only the colour channels change and the alpha of the target survives.
4. ALPHA from `blendMode` and `blendFix`.
5. TEX0: the source page, its width and format, a texture size of 1024 by 512 (TW 10, TH 9) so that any rectangle of a page can be addressed, and TCC 1 (the texture alpha is used).
6. TEX1 `0x60`: bilinear filtering for both magnification and minification.
7. RGBAQ: the record colour with alpha `0x80` when `DRAW_FLAG_COLOR` is set, otherwise the neutral grey.
8. If any edge flag is set, the edge lines (PRIM `0x152`, a textured blended line with UV coordinates) and the moved target rectangle. Otherwise, if any inset flag is set, the moved source rectangle.
9. The main sprite (PRIM `0x156`: sprite, textured, alpha blending on, UV coordinates) from the source rectangle to the target rectangle at depth `z`.
10. Close the tag, send it, and clear the flag bits.

The flowchart follows one call.

```mermaid
flowchart TD
    A["setter fills gDrawArea<br/>pages, rectangles, blend, flags"] --> B["drawEnvSendRecordPacket"]
    B --> C["TEXFLUSH, FBA, ZBUF, TEST, CLAMP"]
    C --> D["FRAME target page<br/>alpha channel masked"]
    D --> E["ALPHA from blendMode and blendFix"]
    E --> F["TEX0 source page, TEX1 bilinear, RGBAQ"]
    F --> G{"edge flags?"}
    G -- yes --> H["one-pixel lines on flagged edges<br/>shrink target rectangle"]
    G -- no --> I{"inset flags?"}
    I -- yes --> J["shrink source rectangle"]
    I -- no --> K["main sprite"]
    H --> K
    J --> K
    K --> L["send, clear flag bits"]
```

### The setters in drawArea.c

`src/main/drawArea.c` holds three functions that fill the same record. Its own `DrawArea` struct gives the words other names than `DrawEnvRecord`. What the functions write, by offset:

| Function | Arguments | Words written |
| --- | --- | --- |
| `drawAreaSetWindow` | 10 | +0x14 (FIX), +0x18 (blend mode), +0x1C to +0x28 (source rectangle), +0x2C to +0x38 (target rectangle) |
| `drawAreaSetExtended` | 16 | the same, plus +0x00 (source page), +0x3C (source width), +0x44 (source format), +0x04 (target page), +0x40 (target width), +0x48 (target format) |
| `drawAreaSetExtendedWide` | 19 | the same, plus the colour words +0x08, +0x0C, +0x10, and it sets flag bit 48 (`DRAW_FLAG_COLOR`) |

In `drawArea.c` the words at +0x14 and +0x18 are `blendFix` and `blendMode`, and the two rectangles are spelled out corner by corner (`sourceLeft` to `sourceBottom` and `destinationLeft` to `destinationBottom`). The call `drawAreaSetWindow(0x80, 3, 0, 0, 0x200, 0x1C0, 0, 0, 0x200, 0x1C0)` means "copy at full strength (blend 3, FIX 0x80) the rectangle (0, 0)-(512, 448) to (0, 0)-(512, 448)".

The biggest user of `drawAreaSetExtended` outside the filters is the battle shatter effect in `src/main/sefLinkedObject.c` (see [sef](sef.md)). While its scene state is 2 it builds a glow of the shards with a run of record copies:

1. Clear a 256 by 224 area of the glow source page to black with `drawRectOnPageColour`.
2. Copy the full 512 by 448 outline page into the glow page at half size (blend 3, FIX `0x80`).
3. For five rows, with an alpha of 20, 16, 12, 8 and 4 (`4.0 × (5 − row)`), add the half-size picture into the glow source page four times, shifted by one more pixel each row towards each of the four diagonals (blend 1).
4. Add the glow source back onto the screen page twice at full size, once shifted by one pixel down and right and once up and left (blend 1).
5. Reset the record to a plain full-screen window with `drawAreaSetWindow(0x80, 1, ...)` and send `drawEnvSendWorkDisplayArea`.

The result is a soft halo, wider where the picture is bright, laid additively over the screen.

### Area senders

Fourteen `drawEnvSend*` functions in `filter.c` are presets for the record. Each sets the source and target pages, their widths in blocks of 64 pixels, the pixel formats and the flags, and then calls `drawEnvSendRecordPacket`. The caller sets the rectangles and the blend first, usually with one of the window setters below. "8" blocks is a full-size page (512 pixels wide), "4" blocks a half-size page (256 pixels).

| Function | Source (texture) | Target | Widths (source, target) | Flags |
| --- | --- | --- | --- | --- |
| `drawEnvSendLargeArea` | display | work | 8, 8 | none |
| `drawEnvSendHalfDrawArea` | display | `unk10` | 8, 4 | edges |
| `drawEnvSetFieldArea` | display page (width 10, format 2) in the scaled display mode, otherwise the previous frame (`largeBase`) | work | 10 or 8, 8 | none |
| `drawEnvSendWorkFrameArea` | work | frame | 8, 4 | edges |
| `drawEnvSendHalfDrawLastArea` | work | `unk14` | 8, 4 | edges |
| `drawEnvSendWorkFrameEdges` | work | `unk10` | 8, 4 | edges |
| `drawEnvSendWorkDisplayArea` | work | display | 8, 8 | none |
| `drawEnvSendSecondaryFrameArea` | `unk14` | frame | 4, 4 | none |
| `drawEnvSendSecondaryDisplayInsets` | `unk14` | display | 4, 8 | insets |
| `drawEnvSendHalfDisplayArea` | `unk10` | display | 4, 8 | insets |
| `drawEnvSendHalfDisplayNextArea` | `unk10` | work | 4, 8 | insets |
| `drawEnvSendPrimaryFrameArea` | `unk10` | frame | 4, 4 | none |
| `drawEnvSendFrameWorkInsetArea` | frame | work | 4, 8 | insets |
| `drawEnvSendFrameDisplayInsetArea` | frame | display | 4, 8 | insets |

The pattern is clear from the table. A copy from a full-size page into a half-size page shrinks, and gets the edge lines. A copy from a half-size page back into a full-size page stretches, and gets the insets. Copies between pages of the same size need neither.

### Window setters

The window setters fill only the blend and the two rectangles with `drawAreaSetWindow`. All of them use FIX `0x80` and blend 3, a plain copy.

| Function | Source rectangle | Target rectangle |
| --- | --- | --- |
| `drawEnvSetLarge` | 512 by 448 | 512 by 448 |
| `drawEnvSetHalfDraw` | 512 by 448 | 256 by 224 |
| `drawEnvSetField` | 640 by 447 in the scaled display mode, otherwise 512 by 447 | 512 by 447 |
| `drawEnvSetHalfDisplay` | 256 by 224 | 512 by 448 |
| `drawEnvSetHalfDisplayNext` | 256 by 224 | 512 by 448 |
| `drawEnvSetHalfDrawNext`, `drawEnvSetHalfDrawLast`, `drawEnvSetHalfDrawRepeat` | 512 by 448 | 256 by 224 |

A filter that wants a blurred copy of the screen typically calls `drawEnvSetHalfDraw` with `drawEnvSendHalfDrawArea` (shrink into a half page, which already averages four pixels into one with bilinear filtering), then `drawEnvSetHalfDisplay` with `drawEnvSendHalfDisplayArea` (stretch it back). Repeating the pair gives a stronger blur.

### Rectangle fills

Five functions fill a rectangle of a page without a texture. They also build their packet in the scratchpad and send it at once. Their page width is 256 when the page is the frame page, `unk14` or `unk10`, and 512 for any other page. All of them leave FRAME at the end with the alpha channel masked again.

| Function | What it writes |
| --- | --- |
| `drawRectOnPage(page, alpha, x0, y0, x1, y1)` | Only the alpha channel (FRAME mask `0x00FFFFFF`), set to `alpha` |
| `drawRectOnPageNoFba(page, x0, y0, x1, y1)` | Only the alpha channel, set to 0 |
| `drawRectOnPageFba(page, x0, y0, x1, y1)` | Only the alpha channel, with FBA 1, so every pixel gets the alpha MSB (0x80) |
| `drawRectOnPageDepth(page, depth, x0, y0, x1, y1)` | Only the alpha channel, with FBA 1 and TEST `0x70000` (depth GREATER) at Z `depth`, so only pixels that pass the depth test against the scene get the MSB |
| `drawRectOnPageColour(page, 0xRRGGBB, x0, y0, x1, y1)` | Only the colour channels, filled with the colour |

The first four are mask writers. A filter clears the alpha of the display page, marks a region with FBA or with a depth test, and then draws with a destination-alpha blend (modes 4 to 7) or a destination alpha test, so that the effect only lands inside the marked region. WIPE, NOISE, DOF and SCR BLUR all work this way.

## The packet builder

The filters build most of their packets in the scratchpad with a small set of functions also in `filter.c`. They keep a cursor (`gPacketCursor`), the base (`gPacketBufferBase`), the address of the open GIF tag (`gPacketLastTag`), an entry count (`gPacketEntryCount`) and a quadword count for the tag (`gTagQuadCount`).

| Function | Action |
| --- | --- |
| `xglPacketBufferInit(base)` | Start a packet at `base` (always `0x70000000`, the scratchpad) |
| `xglPacketAppendEntry(w0, w1, w2, w3)` | Append one quadword of four words, used for GIF tags |
| `xglPacketAppendWordQuad`, `xglPacketAppendFloatQuad` | Append a quadword of integers or floats, used for vertex data |
| `xglPacketAppendQuad(register, value)` | Append an A+D pair: the 64-bit value then the register address |
| `xglPacketFinishTag` | Write the loop count into the open GIF tag |
| `xglPacketSendDirect` | Send everything from the base to the cursor to the GS through VIF1 as direct data |
| `xglPacketGetEntryCount`, `xglPacketGetQuadCount`, `xglPacketSetEntryWords`, `xglPacketSetEntryQuad` | Read the counts and patch entries already written |

The scratchpad is 16 KB of fast memory inside the EE (see [memory](../architecture/memory.md)). Building there and then copying into the frame packet is faster than writing to main memory, and the packets of one filter step are small. Larger effects with many vertices (the ring filters, the dissolve, the particle fans) write a GIF tag and then stream vertex quadwords, or use `sceVif1PkAddDataN` to copy a ready-made template such as `gFilterQuadPacketTemplate`.

### Shared helpers

A few helpers appear in many filters.

| Function | Action |
| --- | --- |
| `drawEnvSetCameraScissor` | Sends SCISSOR_1 for the active camera window (left, top, right − 1, bottom − 1). The dispatcher calls it before every filter, so filters only draw inside the 3D view |
| `xglPacketSendFixedHeader` | Sends a full-screen scissor, 0 to 511 by 0 to 447 |
| `colorHsvToRgb` | Converts a hue, saturation and value into red, green and blue with the usual six sectors of the hue circle |
| `interpolateLinear`, `interpolateLinearFixed16` | Linear interpolation in floats and in 16.16 fixed point |
| `xglSetPacketBudgetMargin(value)` | Stores `gXglPacketBudgetMargin`, the safety margin of the packet budget. The channel test program sets it to 30 |
| `xglFilterPacketBudgetExceeded` | True when either measure of packet use (`xglPacketUsedPercentBySize`, `xglPacketUsedPercentByCursor`) is above `85 − gXglPacketBudgetMargin` percent |
| `xglFilterShouldSkip` | True when the studio block has flag 1 set and its word at +0x18 is 0, or when `xglFilterPacketBudgetExceeded` is true |

Every filter handler begins by calling `xglFilterShouldSkip` and returns at once when it is true. A full packet buffer therefore drops screen effects before it drops anything else, and the frame still completes. With the default margin of 0 the limit is 85 percent, the same threshold the model code uses (see [pxy](pxy.md)).

## The filter slots

A filter is requested by filling a slot: a 0x54-byte record that names the filter and carries its parameters. The dispatcher `slotSendFrame` runs the slots once per frame. The record layout is shared by all filters, and each filter reads its parameters through its own struct laid over the same bytes.

### Filter numbers and names

The game keeps the names of the filters as a table of 16-byte strings in `gScreenFilterNames` (`src/main/sb_natives.c`, at `0x0053E420`). The first entry is `"filter"`, the owner name of the filter script natives, and the next 49 entries are the filter names indexed by filter number. The handler table `gSlotHandlers` (50 entries) uses the same numbers. Both tables agree everywhere a name exists, so the names below are the original names of the filters.

| Number | Name in the game | Handler | What it does |
| --- | --- | --- | --- |
| 4 | BLUR | `filterBlurDraw` | Redraws the camera window over itself with an offset and insets |
| 5 | MOSAIC | `filterMosaicDraw` | A sprite whose texels snap to square blocks through a region-repeat clamp |
| 6 | NEGAPOSI | `filterNegaposiDraw` | Negative of the picture |
| 9 | MONOTONE | `filterMonotoneDraw` | Greyscale through a colour lookup table, then tinted |
| 10 | CROSS FADE | `filterCrossFadeDraw` | Captures the old picture and fades it out over the new one |
| 11 | SWELL2 | `filterSwell2Draw` | A grid of sprites whose texture corners move on sine waves |
| 12 | WAVY BLUR | `filterWavyBlurDraw` | Radial zoom blur from a point |
| 13 | TORUS | `filterTorusDraw` | A twisted, blurred ring |
| 14 | DIR BLUR | `filterDirBlurDraw` | One shifted ghost of the picture |
| 17 | RIPPLE | `filterRippleDraw` | Rings that push the picture along the radius |
| 18 | RIPPLE2 | `filterRipple2Draw` | Rings that push the picture along both axes |
| 19 | DISTORT | `filterDistortDraw` | A scrolling sine distortion of the whole picture |
| 20 | SWELL | `filterSwellDraw` | The same with a global scroll and a cross pattern |
| 21 | DOF | `filterDofDraw` | Depth of field: blurs what lies beyond a depth |
| 22 | NOISE | `filterNoiseDraw` | Random dots over the picture, whole, in a rectangle or in an ellipse |
| 23 | NOISE2 | `filterNoise2Draw` | Random horizontal or vertical line jitter |
| 24 | SPECULER | `filterSpeculerDraw` | A colour pass with repeated blits whose blend the request chooses, read as a highlight bloom |
| 25 | SHIMMER | `filterShimmerDraw` | Particles that refract the picture like heat haze |
| 26 | REFRACT | `filterRefractDraw` | A lens bulge at a point |
| 27 | (no name) | `xglMistEmitterDraw` | 3D particles that refract the picture |
| 28 | (no name) | `filterRingDraw` | Blur outside an ellipse |
| 29 | CORRECT | `filterCorrectDraw` | Brightness, contrast and tint |
| 30 | SOFTFOCUS | `filterSoftFocusDraw` | A soft glow blur of the camera window |
| 31 | WIPE | `filterWipeDraw` | A hard-edged wipe from the old picture to the new one |
| 32 | GRADATION | `filterGradationDraw` | A colour gradient band, corner or frame |
| 33 | SCR BLUR | `filterScreenBlurDraw` | A depth-of-field blur by passes |
| 34 | COLOR | `filterColorDraw` | A tinted copy of the window |
| 35 | GLOBAL FADE | `filterFadeDraw` | Fades through the global fade colour |
| 36 | PLANE | `filterPlaneDraw` | One full-screen colour sprite |
| 37 | DOF2 | `filterDof2Draw` | A softer depth of field |
| 38 | WAVY BLUR2 | `filterWavyBlur2Draw` | Radial blur burst with a coloured centre |
| 39 | PREV FADE | `filterFadeDraw` | The fade, run before the other fixed slots |
| 40 | POST FADE | `filterFadeDraw` | The fade, run last of all screen effects |
| 41 | CUT IN | `filterCutInDraw` | The bubble dissolve between two scenes |
| 42 to 48 | TEST to TEST7 | `filterTestDraw` to `filterTest7Draw` | Developer tests |

Numbers 0 to 3, 7, 8, 15 and 16 have neither a name nor a handler. Numbers 27 and 28 have a handler but no name. The script natives use the names (see [Script natives](#script-natives)), the cutscene player and the cameras use the numbers directly.

### The slot record

Every slot is a `SlotControlBlock` of `SLOT_SIZE` = 0x54 bytes.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `u8` | `filterNumber` | The filter number, the index into `gSlotHandlers` and `gSlotReleaseHooks` |
| +0x01 | `u8` | `unk01` | A state byte. The dispatcher moves it from 0 to 1 after the first run. Filters with steps (CROSS FADE, WIPE, CUT IN) keep their state here |
| +0x02 | `u8` | `allocIndex` | The index of the record in its table |
| +0x03 | `u8` | `slotId` | The key the caller chose, 0 when the record is free |
| +0x04 | `s32[15]` | `sendBlock` | The parameters of the filter, copied from the request. In the fixed slots the first word doubles as a frame count (`issuedCount`) |
| +0x40 | `s32` | `doneCount` | The first word of the filter's running state, usually a frame counter |
| +0x44 | `s32[3]` | | More running state (phases, scroll positions) |
| +0x50 | `u32` | `controlFlags` | Control bits (table below) |

| Bit | Mask | Meaning |
| --- | --- | --- |
| 0 | `0x01` | Run this frame. Set by a request, cleared after the run |
| 1 | `0x02` | Release at the end of this frame. Set by a request in send mode 1, or by a filter when it has finished |
| 2 | `0x04` | A mode bit set by `slotRecordClaimUpdate`. Several filters read bit 2 as their own option (a composite or additive pass) |
| 3 | `0x08` | Delayed, copied from `gSlotDelayEnabled` at request time and cleared by the run. Wave filters read bits 3 and 4 as freeze flags |
| 4 | `0x10` | Paused. Time-based filters stop counting while it is set |
| 5 | `0x20` | Pinned. Set for CUT IN, protects the record from the pool release |

The two tables the dispatcher uses to call into a filter are `gSlotHandlers[50]` and `gSlotReleaseHooks[50]`. Only numbers 25 (SHIMMER) and 27 (the mist emitter) have a release hook, `xglEffectSlotRelease`, which frees the particle buffer of the filter.

### The four tables of slots

The slots live in four static tables. They differ in how often a request is run and in who uses them.

| Table | Size | Active list | Run by `slotSendFrame` | Used by |
| --- | --- | --- | --- | --- |
| `gSlotDirectory` | 32 records | `gSlotActiveList[32]` | Only when bit 0 is set (a fresh request this frame), and always for filter 27 | Cutscenes, cameras, menus, the effect sequencer: callers that resend every frame |
| `gSlotPoolDirectory` | 8 records | `gSlotPoolActiveList[8]` | Every frame until released | The script natives of the `filter` owner |
| `gFixedSlots` | 5 records | | Slots 0 to 3 every frame, slot 4 from final callback 18 | Fades, wipes, cross fades and the cut-in, through `slotSendCommand` |
| `gFixedRecordSlot` | 1 record | | Every frame | CORRECT from cutscenes |

The directory acts as a one-shot table. A caller such as the cutscene player sends the parameters of a filter every frame, with animated values, and the filter runs once per send. When the caller stops sending, the filter stops drawing, and the record stays until it is released. The pool acts as a persistent table. A script starts a filter once and it keeps running until the script calls `Clear`.

There is one exception to the one-shot rule. When the studio block has flag 1 set and its word at +0x18 is not zero, `slotInvokeHandler` sets bit 0 again after the run, so directory filters keep drawing without new requests. The same condition, with the word at 0, makes every filter skip itself through `xglFilterShouldSkip`. The studio block is described on the [xgl page](xgl.md). No code sets bit 0 of the first word of that block (`gSbStudioBlock`, `0x00452D40`) or writes its word at +0x18. `src/main/sefEffectTable.c` starts the block at 0, and no store instruction of the four files reaches those offsets, so neither branch is ever taken in this game.

### Requesting a filter

The functions that write a slot are thin wrappers around three workers.

| Function | Table | Action |
| --- | --- | --- |
| `slotSetupRecord(id, kind, params, mode)` | directory | Find the record of `id` or claim one (a zero `id` takes a free id from `slotFindFreeId`, 1 to 31), store the filter number, set bit 0, copy bit 3 from `gSlotDelayEnabled`, set bit 5 for kind 41, copy 15 words of parameters. Returns the id |
| `slotSetupMode0`, `slotSetupMode1` | directory | `slotSetupRecord` with send mode 0 or 1 |
| `slotRecordClaimUpdate(id, kind, params, mode)` | directory | Claim the record and run the filter at once, in the current packet |
| `slotUpdateMode0`, `slotUpdateMode1` | directory | `slotRecordClaimUpdate` with mode 0 or 1 |
| `slotSendPoolRecord(id, kind, params, mode)` | pool | Find or claim a pool record, set bit 0 and bit 1 from the mode, copy the parameters |
| `slotPoolSendKeep`, `slotPoolSendOnce` | pool | `slotSendPoolRecord` with mode 0 or 1 |
| `slotSendCommand(command, params)` | fixed | Copy a payload into the fixed slot that belongs to the command |
| `slotFixedRecordSetHead`, `slotFixedRecordSetPayload` | fixed record | Fill the single CORRECT record |

Releases:

| Function | Action |
| --- | --- |
| `slotReleaseChecked(id, force)` | Release the directory record of `id` unless it is pinned and not asked to go (flags `& 0x22` equal to `0x20`), call its release hook, clear it |
| `slotReleaseKind8Checked` | The same for a pool record |
| `slotReleasePoolHooks` | Release every pool record, unless one is pinned, then clear the pool |
| `slotReleaseAllPools` | Clear every table of slots |
| `slotRelease(i)`, `slotReleaseSlot1`, `slotReleaseFixedSlots` | Release one fixed slot, fixed slot 1, or all five |
| `slotSetPaused(id, on)` | Set or clear bit 4 (pause) of one directory record |
| `slotSetAllPaused(on)` | Set or clear bit 4 (pause) of every directory record and every fixed slot |
| `slotPauseCrossFade(on)` | Pause or resume fixed slot 1 while it runs a cross fade that has frames left |

`slotSetAllPaused` is the pause of the screen effects. `src/main/gameLoop.c` calls it with 1 when the START menu opens and with 0 when it closes, and the cutscene player calls it when the player pauses an event. A fade or a cross fade in progress stops where it is and resumes afterwards.

### The fixed-slot commands

Fades and transitions use the five fixed slots, addressed by command numbers that are equal to the filter numbers. `slotSendCommand` copies the payload and sets `filterNumber`.

| Command | Filter | Fixed slot | Payload |
| --- | --- | --- | --- |
| `0x27` (39) | PREV FADE | 0 | 6 words: length, red, green, blue, alpha, mode. Resets the frame counter |
| `0x1F` (31) | WIPE | 1 | 3 words, plus a word that says whether the slot was already busy |
| `0x0A` (10) | CROSS FADE | 1 | 2 words, plus the same busy word |
| `0x23` (35) | GLOBAL FADE | 2 | 6 words like PREV FADE |
| `0x29` (41) | CUT IN | 3 | No payload. Sets the state byte to 1 (START) |
| `0x28` (40) | POST FADE | 4 | 6 words like PREV FADE |

The fixed slots are not released when a new command arrives. A new WIPE or CROSS FADE replaces the parameters of slot 1 and records whether a transition was already in progress, so the filter can continue from the current picture instead of capturing a new one.

The public senders load five words into the scratchpad parameter block with `scratchpadLoadParams`, store the fade mode in the sixth word (`SCRATCHPAD_MODE`), and send the command. The command code is in the name of each function.

| Function | Command | Fade mode | Typical caller |
| --- | --- | --- | --- |
| `filterGlobalFadeAwayStart` | GLOBAL FADE | 0 (global colour fades away) | The battle overlay at the end of a battle, the OV04 helpers, the camera track |
| `filterGlobalFadeInStart` | GLOBAL FADE | 1 (global colour fades in) | The battle overlay, the shop and save screens |
| `filterPrevFadeAwayStart` | PREV FADE | 2 (colour sprite fades away, then finishes) | `gameScene.c`, after a save, with (5, 0, 0, 0, 0x80) |
| `filterPrevFadeStayStart` | PREV FADE | 3 (colour sprite fades in and stays) | No caller found |
| `filterPrevFadeInStart` | PREV FADE | 4 (same as mode 2) | The `fade` native `In` |
| `filterPrevFadeOutStart` | PREV FADE | 5 (same as mode 3) | The `fade` native `Out` |
| `filterWipeStart` | WIPE | | The `fade` native `Wipe` |
| `filterCrossFadeStart` | CROSS FADE | | The `fade` native `Cross`, scene changes in `gameScene.c` with (0x14, 1) and (0x1E, 1), the cutscene player, camera blocks, the battle test |
| `filterCutInStart` | CUT IN | | E.S. attack sequences (`src/ov02/robo_attackseq_state.c`) and the monster session start (`src/ov02/actionSession.c`) |

No code sends command `0x28`, so POST FADE in fixed slot 4 is never started in this build, although `slotSetFixedValue` runs it every frame.

Three helpers report progress to callers that wait for a transition.

| Function | Returns |
| --- | --- |
| `slotTransitionFramesLeft` | Word +0x04 minus word +0x40 of fixed slot 1: the frames left in the current CROSS FADE or WIPE. `gameScene.c` and the save screen wait for 0 |
| `slotGlobalFadeFramesLeft` | The same for fixed slot 2, the frames left in a GLOBAL FADE. The battle overlay waits on it |
| `filterCutInCapturing`, `filterCutInIdle` | Whether the state byte of fixed slot 3 is 1 or 2 (CUT IN is still capturing the old picture) or not. The battle code starts the dissolve and changes the scene only after the capture |

### One frame of the dispatcher

`slotSendFrame` is installed as final callback 7 by `slotSystemInit`. `slotSystemInit` itself runs when the effect system resets (`src/main/sefSystemReset.c`), when the event viewer starts and when the channel test program starts. One call does the following:

1. Send `gSlotScissorPacket` with the scissor set to the active camera window.
2. Walk `gSlotActiveList` and run every directory record that has bit 0 set or is filter 27.
3. Walk `gSlotPoolActiveList` and run every pool record.
4. Run fixed slots 0 to 3 in order (PREV FADE, WIPE or CROSS FADE, GLOBAL FADE, CUT IN), then the fixed CORRECT record.
5. Release every directory, pool and fixed record (except fixed slot 4) that has bit 1 set.
6. In the scaled display mode, when no fixed slot is in use and `shatterTransitionDone` is true, send a full-screen scissor, copy the frame to a half-size page with `drawEnvSetHalfDraw`, and restore the camera scissor.
7. Send `gStudioCameraWindowPacket`, which writes a FRAME register for the page the frame is drawn into (`gRenderDisplayBufferBase`) and a 512 by 448 scissor.

`slotInvokeHandler` wraps each run. It checks that the filter number is between 1 and 48 and has a handler, sends the camera scissor, calls the handler with the record and the packet, moves the state byte from 0 to 1, clears bit 0 (or keeps it set under the studio condition described above), and clears bit 3.

The flowchart shows the same steps.

```mermaid
flowchart TD
    A["slotSendFrame(packet)"] --> B["scissor = camera window"]
    B --> C["directory records<br/>with bit 0 or filter 27"]
    C --> D["pool records"]
    D --> E["fixed slots 0, 1, 2, 3<br/>then the CORRECT record"]
    E --> F["release records<br/>with bit 1"]
    F --> G{"scaled mode and<br/>no fixed slot busy?"}
    G -- yes --> H["half-size copy of the frame"]
    G -- no --> I["studio camera window packet"]
    H --> I
    I --> J["later in the frame:<br/>slotSetFixedValue runs fixed slot 4"]
```

The life of one directory request, as a state diagram:

```mermaid
stateDiagram-v2
    [*] --> Free
    Free --> Requested: slotSetupRecord sets bit 0
    Requested --> Drawn: slotSendFrame runs the handler
    Drawn --> Idle: bit 0 cleared
    Idle --> Requested: caller sends again next frame
    Drawn --> Released: bit 1 set by the request or the filter
    Idle --> Released: slotReleaseChecked
    Released --> Free: release hook, record cleared
```

### Who requests filters

The callers below are all the code outside `filter.c` that starts filters. The table gives the filter numbers they use.

| Caller | Filters | How |
| --- | --- | --- |
| `src/main/XenoActorEvent.c`, the cutscene player | 4 BLUR, 29 CORRECT, 30 SOFTFOCUS, 9 MONOTONE, 10 CROSS FADE, 33 SCR BLUR | Event entry kinds `0x29` to `0x30` read animated values from the event file every frame and send them with key `0xA0 + entry index`. A CROSS FADE is sent when its trigger value reaches 0.9999 |
| `src/main/sdv.c`, the effect sequencer | any | A sequence opcode carries a filter number and its parameters (see [sdv](sdv.md)) |
| `src/main/cameraTrack.c`, `src/main/cameraBlend.c` | 4 BLUR, 21 DOF | Camera tracks and blocks blur the view or focus on a depth (see [cameras](../game/cameras.md)) |
| `src/main/shopScreen.c`, `src/main/saveScreen.c` | 34 COLOR | The shop screen and the save screen tint the field behind the menu with key `0xA0` |
| `src/main/gameScene.c` | 10 CROSS FADE, 39 PREV FADE | Scene changes and the save path |
| `src/main/sb_natives.c` | 9, 6, 29, 32, 36 and the fades | The script natives below |
| OV02 battle files | 35 GLOBAL FADE, 41 CUT IN | Battle start and end |
| `src/main/effectTestPages.c`, the channel test | many | Starts filters for testing under the keys 200 + n and releases them under the bare number n, so its own records stay until the whole directory is cleared at exit (see [The channel test program](../game/test-menu.md)) |

### Script natives

The script VM ([natives](../scripting/natives.md)) has two owners for screen effects, both registered by `sbNativeOwnersRegister`. The `filter` natives put filters into the pool with `slotPoolSendKeep(0x40 + number, number, ...)`, so the key of each pool record is `0x40` plus the filter number and the same filter is never started twice.

| Owner | Method | Function | Arguments | What it starts |
| --- | --- | --- | --- | --- |
| `filter` | `Monochrome` | `vmFilterMonochrome` | 5 | MONOTONE (9) |
| `filter` | `Negaposi` | `vmFilterNegaposi` | 3 | NEGAPOSI (6), over the whole camera window at depth `0xFFFFFF`, with the colour from the script |
| `filter` | `Correct` | `vmFilterCorrect` | 4 | CORRECT (29) |
| `filter` | `Gradation` | `vmFilterGradation` | 6 | GRADATION (32) |
| `filter` | `GradFrame` | `vmFilterGradFrame` | 9 | GRADATION (32), with the position and size made relative to the centre of the camera window |
| `filter` | `Fog` | `vmFilterFog` | 4 | PLANE (36), a full-screen colour |
| `filter` | `Clear` | `vmFilterClear` | 0 | Releases every pool filter (`slotReleasePoolHooks`) |
| `fade` | `Wipe` | `vmFadeWipe` | 2 | WIPE with (frames, capture kind 2, wipe kind) |
| `fade` | `Cross` | `vmFadeCross` | 1 | CROSS FADE with (frames, capture kind 2) |
| `fade` | `In` | `vmFadeIn` | 5 | PREV FADE mode 4 with (frames, red, green, blue, alpha) |
| `fade` | `Out` | `vmFadeOut` | 5 | PREV FADE mode 5 with the same five values |
| `fade` | `Clear` | `vmFadeClear` | 0 | Releases the fixed slots and sets the global fade value to 0 |

The script name of PLANE is "Fog": a flat colour over the whole view at a chosen alpha, which reads as fog or a colour wash.

## The filters

Each filter below is described with its parameter record (the words of the slot from +0x04, which is word 0 of the request), what it draws, and the pages it uses. All of them start by reading their parameters, check `xglFilterShouldSkip`, and draw inside the camera window scissor that the dispatcher has set. Filters that keep a running state store it from +0x40, and filters that can stop or freeze read the control bits at +0x50.

### BLUR (4)

BLUR redraws the camera window over the display with an offset, with insets on each side, and with a blend. Its record is `WindowCopy`.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x04 | `alpha` | FIX of the blend (low byte) |
| +0x08 | `blendMode` | 1 additive, 2 subtractive, 3 copy, anything else normal |
| +0x0C to +0x18 | `insetLeft`, `insetRight`, `insetTop`, `insetBottom` | Texels cut from each side of the source (low bytes) |
| +0x1C, +0x20 | `offsetX`, `offsetY` | Shift of the drawn copy in pixels |
| +0x3C | `source` | 0 reads the other page of the double buffer, anything else reads the work page |
| +0x50 bit 2 | `large` | Draw into the work page first, then copy to the display through the destination alpha |

With `source` 0 the texture is the page that holds the previous picture (the display page in the scaled display mode, read at 1.25 times the scale because it is 640 pixels wide). Blending the previous picture over the current one at a FIX below 128 leaves a fading trail behind everything that moves, so this setting is a motion blur. With any other `source` the filter first copies the current picture into the work page (`drawEnvSetLarge`) and then draws that copy shifted, which gives a ghost of the current picture. The insets shrink the source while the target keeps the window size, which zooms the copy slightly and makes the blur radial when all four insets are equal.

When `large` is set the copy goes into the work page, and a second sprite copies the work page onto the display with blend `0x54`, so only the pixels whose destination alpha allows it receive the blur.

The cutscene player (event entry kind `0x29`), the camera tracks and the camera blocks send BLUR with eight animated words.

### MOSAIC (5)

MOSAIC draws one sprite of the given size, centred on a point, with a texture taken from the page named by `gRenderDisplayBufferBase` and a region-repeat clamp. Its record is `MosaicParams`.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x04 | `depth` | The Z of the sprite |
| +0x08, +0x0C | `centerX`, `centerY` | Centre in pixels |
| +0x10, +0x14 | `width`, `height` | Size in pixels |
| +0x18 | `tagBits` | Block size mask |
| +0x1C to +0x28 | `red`, `green`, `blue`, `alpha` | Red, green, blue and alpha of the vertex colour |
| +0x2C | `type` | 1 additive (`0x48`), 2 subtractive (`0x42`), otherwise normal (`0x44`), all by the vertex alpha |

The CLAMP register is written as REGION_REPEAT with both masks equal to `tagBits ^ 0x3FF`. In that mode the GS computes each texel address as `u & mask`, which clears the low bits of the coordinate. Every texel inside a block of `tagBits + 1` texels therefore reads the same texel, and the sprite shows the picture as square blocks of that size. The packet is a ready-made template `gFilterQuadPacketTemplate` (14 quadwords) patched with the page, the clamp and the blend, followed by the sprite built in the scratchpad.

### NEGAPOSI (6)

NEGAPOSI draws an untextured sprite with blend `0xA4` and FIX 128, that is `Cs − Cd`. With a white sprite colour each pixel becomes 255 minus its value, the negative of the picture. Other colours invert some channels more than others. Its record is `ScreenQuad`: the depth (`depth`), centre, width and height, and the colour (`red`, `green`, `blue`). Bit 2 of the control word sends the drawing into the work page instead of the display. The script native `Negaposi` fills the centre and size from the camera window and the depth with `0xFFFFFF`, so the whole view is inverted.

### MONOTONE (9)

MONOTONE turns the picture into shades of grey and then tints it with a colour. Its record is `ScreenFilter`.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x04 | `hue` | Tint hue |
| +0x08 | `saturation` | Tint saturation |
| +0x0C | `value` | Tint value |
| +0x10 | `blendFix` | Strength of the final blend |
| +0x14 | `blendMode` | Blend of the tinted picture onto the display |
| +0x50 bit 2 | `additiveBlend` | Add the result instead of blending it |

The greyscale step uses a colour lookup table. The filter uploads a 256-entry ramp as a CLUT (with the CSM1 arrangement) to the frame page, then has VU1 microcode (`gFilterVuMicrocodeStart` with the data `gFilterHsvPacketData`) redraw the picture while reading each colour channel of each pixel as an 8-bit index (PSM `0x1B`, an 8-bit view of a 32-bit page). Each channel byte is looked up in the ramp and the results are summed with blend passes (ALPHA `(1, 2, 2, 0)` with FIX `0x26` and `(0, 2, 2, 1)` with FIX `0x4B`), so each pixel gets a weighted sum of its channels: a luminance. A last pass multiplies the grey picture by the RGB colour computed from the hue, saturation and value with `colorHsvToRgb`.

The picture is processed in two halves of 224 rows each. `xglFilterQueueCopy` queues the copies and `xglFilterDrawSprite` draws the result back over the display with the additive or normal blend at `blendFix`. The VU1 microcode is described on the [pxy page](pxy.md).

The cutscene player sends MONOTONE from two event entry kinds (`0x2C` and `0x2D`), the script native `Monochrome` starts it from a script.

The flowchart summarises the passes.

```mermaid
flowchart LR
    A["display picture"] --> B["CLUT ramp<br/>uploaded to the frame page"]
    B --> C["VU1 redraw<br/>channels read as 8-bit indices"]
    C --> D["weighted sum of channels<br/>= grey picture"]
    D --> E["multiply by colorHsvToRgb<br/>(hue, saturation, value)"]
    E --> F["blend onto the display<br/>normal or additive at blendFix"]
```

### CROSS FADE (10)

CROSS FADE keeps the picture from before a cut and fades it out over the new picture. Its record is `CrossFadeParams`.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x01 | `state` | 0 capture, 1 draw |
| +0x04 | `duration` | Length in frames |
| +0x08 | `kind` | Capture layout, 0 to 3 |
| +0x0C | `nextPass` | When not zero, restart from the capture at the end of this frame |
| +0x40 | `elapsed` | Frames drawn so far |
| +0x50 bit 1 | `done` | Set at the end, releases the slot |
| +0x50 bit 4 | `paused` | Stops the clock |

The alpha of the old picture is `128 − elapsed / duration × 128`, so the old picture starts fully visible and disappears linearly.

In state 0 the filter captures the current picture once:

| `kind` | Capture |
| --- | --- |
| 0 (and others) | The whole display into the work page at full size |
| 1 | The display into the half-size page `unk10` at 256 by 224 |
| 2 | The display squeezed to 512 by 224 into `unk10`, with top and bottom edge lines |
| 3 | The display squeezed to 256 by 448 into `unk10`, with left and right edge lines |

The dispatcher moves the state byte to 1 after this first run. From then on each frame draws the captured picture back over the display with blend 0 at the current alpha, stretching it back to full size for kinds 1 to 3 with the matching insets. When `elapsed` reaches `duration` the filter sets `done` and the slot is released. Kind 0 costs a full page but keeps the old picture sharp. The other kinds use a quarter or a half of the memory and give a slightly soft old picture.

Scene changes in `src/main/gameScene.c` use kind 1 with 20 or 30 frames (`0x14` and `0x1E`), the script native `Cross` uses kind 2, and the cutscene player uses kind 1.

```mermaid
stateDiagram-v2
    [*] --> Capture: command 0x0A
    Capture --> Draw: dispatcher moves state to 1
    Draw --> Draw: elapsed + 1, alpha falls
    Draw --> Capture: nextPass set
    Draw --> Done: elapsed == duration
    Done --> [*]: bit 1, slot released
```

### SWELL2 (11)

SWELL2 cuts the screen into a grid of 16 by 14 sprites of 32 pixels and moves the texture corners of each sprite on sine waves, so the picture swells and ripples like a flag. Its record is `WaveFilter`.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x04 | `depth` | Z of the sprites |
| +0x08, +0x0C, +0x10 | `amplitudeX`, `phaseStepX`, `offsetStepX` | Horizontal wave: strength, speed, spacing along the grid |
| +0x14, +0x18, +0x1C | `amplitudeY`, `phaseStepY`, `offsetStepY` | Vertical wave |
| +0x20 | `blendAmount` | FIX of the blend |
| +0x24 | `mode` | Blend mode |
| +0x40, +0x44 | `offsetX`, `offsetY` | Current phases, 12-bit angles (4096 to a full turn) |
| +0x50 bits 3 and 4 | `frozen`, `stopped` | Stop the phases from advancing |

Each frame the filter fills two tables of 17 sine values (one per grid line) with the phase converted to radians (`phase × 0.0015343555`, which is 2π / 4096) and a step between grid lines of `(255 − phaseStep) × π / 255`. The texture coordinates of the inner corners are shifted by the wave, the outer edge of the screen stays fixed so the picture does not tear at the border, and every corner is clamped to the camera window. The sprites are drawn from a copy of the picture in the work page.

### WAVY BLUR (12)

WAVY BLUR is a radial zoom blur from a point. Its record is `WavyBlurParams`.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x04 | `alpha` | Strength |
| +0x08, +0x0C | `originX`, `originY` | Centre of the zoom |
| +0x10 | `step` | Spacing in pixels of the fan points along the screen edge, at least 4 |
| +0x14 | `enabled` | Also used as FIX |
| +0x18 | `mode` | Blend |
| +0x1C | `useFieldAreas` | Nonzero: use the field draw areas (display-sized in the scaled display mode), otherwise the large areas |

The filter first copies the picture into the work page at half scale in four quadrant copies (the area senders with 256 by 224 targets). It then draws a triangle fan from the centre to points every `step` pixels around the edge of the window. Each edge point reads its texel at a random scale between 0.9 and 1.0 of its distance from the centre. The scales come from `gXglWarpRandomScales` (512 entries, filled with `xglSRand() % 11 × 0.01 + 0.9`). Pulling the edge texels towards the centre by a slightly different amount on each spoke gives the streaks of a zoom blur. An origin outside the window is mirrored back inside it.

### TORUS (13)

TORUS draws a blurred ring that twists the picture around a centre. Its record is `TwistRingFilter`: depth, centre, horizontal and vertical radius, ring width, twist in degrees, noise, red, green, blue, alpha, blend mode and a half-height flag for interlaced field drawing.

The filter makes a blurred copy of the picture first: three shrink and expand passes, the expansions drawn with TEST `0x50000` at Z = depth, so the blur only lands on pixels in front of the given depth. It then draws a ring of 36 slices of 10 degrees in three bands. The texture position of each vertex is rotated around the centre by `sin(phase) × twist`, so the picture inside the band appears turned. Each slice gets a random radius change of up to `noise`, and the inner and outer bands have alpha 0 at their edge, so the ring fades into the picture on both sides.

### DIR BLUR (14)

DIR BLUR draws one copy of the work page over the window, shifted by (`offsetX`, −`offsetY`), at a depth and an alpha. Its record is `ScreenQuadRecord`: depth, offset X and Y, alpha, blend mode and the field flag. With a small offset and a low alpha it gives a directional smear, a single ghost in one direction.

### RIPPLE (17) and RIPPLE2 (18)

Both numbers run `xglObjectRippleDraw` with an `XglObject` record, after setting `modeId` to 1 or 2.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x04 | `depth` | Z of the vertices |
| +0x08, +0x0C | `centerX`, `centerY` | Centre |
| +0x10 | `wavelength` | Distance between wave crests |
| +0x14 | `amplitude` | Displacement in texels |
| +0x18, +0x1C | `extentX`, `extentY` | Radius of the effect |
| +0x20 | `phaseStep` | Speed |
| +0x24, +0x28 | `blendAmount`, `blendMode` | Blend |
| +0x2C | `halfHeight` | Field drawing |
| +0x3C | `modeId` | 1 radial, 2 both axes |
| +0x40, +0x44 | `phaseX`, `phaseY` | Running phases, wrapping at `wavelength × 32` |
| +0x50 bits 3 and 4 | | Freeze |

The ripple is a set of rings around the centre. The ring step is `wavelength / 8` pixels (at least 6), each ring has 18 slices of 20 degrees, and rings are added until the extent is reached (at most 1024 vertices). The texture coordinate of each vertex is moved by a sine of its distance and the phase, multiplied by `cos(π / 2 × ring / ringCount)`, so the waves are strongest near the centre and fade to nothing at the outer ring, where the picture joins without a seam. RIPPLE moves texels along the radius, so the rings look like waves on water. RIPPLE2 moves them in X and Y separately with the two phases, which looks like a wobble.

### DISTORT (19)

DISTORT covers 512 by 448 with strips of cells 8 pixels wide and shifts the texture of each vertex by a sine wave. Its record is `ScrollWaveFilter`: vertex Z, wave size, speed X and Y, alpha, blend mode, field flag, and the scroll positions at +0x40 and +0x44. The wave amplitude is half of `size` and its wavelength is `size`. The scroll advances by the speeds each frame and wraps at `size × 32`. Texture coordinates that leave the screen are folded back at the edge (`waveWrap`), so the edge pixels do not stretch. Bits 3 and 4 of the control word stop the scroll.

### SWELL (20)

SWELL is DISTORT with two differences. It uses the global scroll position `gXglWaveScrollX` and `gXglWaveScrollY` instead of a per-slot one, so several SWELL requests move together. The horizontal shift of a vertex comes from the row table and the vertical shift from the column table, which crosses the waves and gives a swelling, breathing look instead of a flowing one. Its record is `GlobalScrollWaveFilter`: depth, wavelength, amplitude, speed X and Y, alpha, blend mode and the field flag.

### DOF (21)

DOF blurs the part of the picture that lies beyond a depth. Its record is `FrameDrawParams`.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x04 | `focusDepth` | The focus depth, used as Z |
| +0x08 | `count` | Number of blur passes, at most 10 |
| +0x0C | `alpha` | The alpha |
| +0x10 | `enabled` | Use a destination alpha mask instead of the depth test |

Each pass shrinks the display into a half-size page and stretches it back with ZTEST GEQUAL (`0x50000`) at Z = focus depth, so the blurred copy only lands where the scene is at or behind the focus depth. With `enabled` set the filter first clears the work page, writes a depth rectangle as an alpha mask (`drawRectOnPageDepth`), and uses TEST `0x34000` (the destination alpha test) for the passes. At the end the work page is copied onto the display. Camera tracks send DOF with their focus depth.

### NOISE (22)

NOISE lays random dots over the picture. Its record is `NoiseFilter`.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x04 | `drawFlags` | Z of the mask |
| +0x08 | `count` | Number of dots (14 bits) |
| +0x0C to +0x14 | `red`, `green`, `blue` | Dot colour. The values 1, 2 and 3 pick a random colour per dot |
| +0x18, +0x1C | `blendAmount`, `blendMode` | Blend |
| +0x20 | `shape` | 0 the whole window, 1 a rectangle, 2 an ellipse |
| +0x24 to +0x30 | `centerX`, `centerY`, `radiusX`, `radiusY` | Shape |

The filter builds a noise texture and then tiles it:

1. Clear a 256 by 256 area of the frame page and draw `count` random points into a 128 by 128 square, 500 points per packet.
2. Tile the screen with 8 by 7 tiles of 64 pixels, each taken from a random quadrant of the noise square, into the work page. Picking quadrants at random every frame makes the pattern change without drawing new points.
3. For shape 1 or 2 write a mask into the destination alpha with FBA: a rectangle, or an ellipse fan of 37 points at 10 degree steps.
4. Blend the work page onto the display at the given depth with TEST `0x5000D` or `0x5400D`, the second adding the destination alpha test so the noise stays inside the mask.

### NOISE2 (23)

NOISE2 jitters lines of the picture, like a bad signal. Its record is `LineJitterFilter`: depth, a `vertical` flag, the jitter `range`, the `chance` in percent, a fixed alpha, the blend mode and the half-height flag. The picture is drawn as lines two pixels thick, 224 horizontal rows or 256 vertical columns. For each line a random number decides, with the given chance, whether the line is shifted, and by a random amount within the range. A shifted line wraps around, so it is drawn as two pieces that together cover the full width.

### SPECULER (24)

SPECULER is a colour pass built from repeated blits. Its record is `SpecularParams`: a depth (`pageRow`), a blit count of at most 10, a page selection (`copyPages`), a colour, two blend arguments (`argA`, `argB`), the half-field flag and, at bit 2 of the control word, a composite flag. The filter fills the frame page with the inverted colour, copies the picture into the work page with a subtractive blend, then repeats the blits with the depth test or the destination alpha test. With the composite flag the work page is copied onto the display with blend `0x54` at the end. The blend of the repeated blits is not fixed: the filter takes it from `argA` and `argB` of the request, so the result depends on the caller. With an additive blend, subtracting a colour and then adding the result back in several shifted blits keeps only the bright parts of the picture and spreads them, which gives a highlight bloom and fits the name. The name is the game's spelling of "specular".

### SHIMMER (25)

SHIMMER is a particle effect that bends the picture. Its record is `ParticleEmitter`.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x01 | `staggered` | Spawn the particles at different times |
| +0x04 to +0x0C | `originX`, `originY`, `originZ` | Emitter position in the world |
| +0x10, +0x14 | `spreadBase`, `spreadRange` | Fall speed |
| +0x18 | `extentX` | Particle size |
| +0x1C | `count` | Particles, at most 128 |
| +0x20 | `amplitude` | Spawn spread |
| +0x24 | `extentY` | Strength of the bend in texels |
| +0x28 | `lifeMax` | Hold time, at most 128 |
| +0x2C | `colour` | RGBA |
| +0x30 | `pattern` | Segment and style choice |
| +0x34 | `motion` | Pointer to the motion of a source (`sefFillRequestKeyBlock`) |
| +0x3C | `shape` | 1 additive, 2 subtractive, otherwise normal |
| +0x40 | `slot` | The effect slot that holds the particles |
| +0x50 bits 3 and 4 | | Freeze |

The particles live in an effect slot. `xglEffectSlotAlloc` claims one of eight slots from the bit mask `gXglEffectSlotMask` and returns 1 to 8. A slot holds 128 `EffectParticle` records of 0x30 bytes (position, a timer, two angles, a life, a mode and a step). `xglEffectSlotRelease`, the release hook of this filter, clears the slot and frees its bit. The buffer behind the slots is `gXglEffectSlots` (16400 bytes, static).

Each particle runs a small cycle:

| Mode | Behaviour |
| --- | --- |
| SPAWN | Pick a random position near the origin (`sefNoiseNext`) and a life of 9 |
| FALL | Move down at the fall speed and fade in with `cos(life × 20°)` |
| HOLD | Stay for `lifeMax` frames |
| TURN | Fade out, then wait `xglSRand() % 30` frames before spawning again |

Each particle is projected to the screen with `sdvProjectEffectPoint` and drawn as a fan of nine spokes at 45 degree steps. The outer vertices read the picture at their own position, the centre vertex reads it at a point offset by `extentY × cos(angle)`. The picture inside the fan is therefore pulled slightly towards one side, like air above a hot surface. The fans are drawn from the display into the work page and then back, so overlapping particles do not read their own output.

```mermaid
stateDiagram-v2
    [*] --> Spawn
    Spawn --> Fall: random position, life 9
    Fall --> Hold: faded in
    Hold --> Turn: lifeMax frames
    Turn --> Spawn: wait xglSRand() % 30 frames
```

### The mist emitter (27)

Filter 27 has no name in the game's list. Its handler `xglMistEmitterDraw` is a 3D version of SHIMMER. Its record is `MistEmitter`: origin, velocity X, Y and Z, size base and range, count, amplitude, bend strength, a `lives` word (low half the total life, high half the fade time), alpha, pattern, motion pointer and slot. Its control word has its own bits: 0 spawning, 1 finished, 3 and 4 frozen, 5 drawn.

The particles (`MistParticle`: position, velocity, size) move in 3D. The source matrix comes from `sefGetSourceMatrix` and is applied with `MMathApplyMatrix`, so the mist follows the object that emits it. Each particle goes through APPEAR, HOLD and VANISH with a cosine fade, and is drawn with the same nine-spoke bending fan as SHIMMER. When spawning has stopped and no particle is left the filter sets its finished bit. Filter 27 is the one kind the dispatcher runs every frame from the directory without a fresh request, and it has the same release hook as SHIMMER.

### REFRACT (26)

REFRACT draws a lens bulge. Its record is `RefractParams`: a Z (`depth`), the centre (`offsetX`, `offsetY`), the radii as ratios (`ratioX`, `ratioY`), a `phase`, the alpha (`alphaFix`), the blend mode and the field flag. The filter draws 36 slices of 10 degrees with rings every 16 pixels. The texel of each vertex is pushed outwards by `cos(phase × 0.012319972) × (1 − cos(π / 2 × j / steps))`, where `j` is the ring index. The push is zero at the centre and largest at the rim, and the phase makes it pulse, so the picture looks seen through a moving lens.

### The ring blur (28)

Filter 28 has no name either. Its handler `filterRingDraw` uses a `FilterRing` record: a Z (`frameTag`), a pass count and two radii. It fills the alpha of the work page with 192, draws an ellipse fan of alpha 0 (37 points) centred on the screen (256, 224), runs `count` blur passes with the depth test, and copies the result to the display. In the fan only the centre vertex has alpha 0 and the 37 rim points have 0xC0, and every write goes into the alpha of the work page alone (FRAME mask `0xFFFFFF`). The passes shrink the work page into the frame page at FIX `0x81` with blend mode 3 and enlarge it back into the work page with the depth test GEQUAL (TEST `0x50000`) at the Z `frameTag`. The last copy from the work page to the display also uses blend mode 3. No step reads the alpha of the work page: every copy keeps the target alpha and none has an alpha test. The ellipse therefore has no visible effect, and the result is a blur of the parts of the picture that lie beyond the depth `frameTag`.

### CORRECT (29)

CORRECT changes brightness, contrast and colour. Its record is `ColorFilter`.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x04 | `brightness` | Added to the copy FIX, around 0 |
| +0x08 | `contrast` | Contrast change, around 0 |
| +0x0C to +0x14 | `red`, `green`, `blue` | The tint, or hue, saturation and value − 0x80 when `alpha` is 0 |
| +0x18 | `alpha` | 0 selects the HSV form of the tint |
| +0x50 bit 2 | `composite` | Work in the work page and add the result onto the display |

The filter turns COLCLAMP on so that colours saturate instead of wrapping. Brightness is a copy of the page onto itself with FIX `0x80 + brightness`. Contrast is built from a threshold at the middle grey (the page minus `0x80`), an added scaled copy, an inversion, a repeat and another inversion, which stretches the values away from the middle. The tint multiplies the picture by the vertex colour (texture times RGBAQ).

The cutscene player fills the fixed CORRECT record through `slotFixedRecordSetPayload` (event entry kind `0x2A`), with brightness and contrast as animated values times 255 minus `0x80` and the colour times 255. `slotFixedRecordSetHead` fills the same record from five words, scales the third byte by 1.412, and sets bits 0 and 1 so it runs once and is released. The script native `Correct` uses the pool.

### SOFTFOCUS (30)

SOFTFOCUS gives the camera window a soft glow. Its record is `BlurParams`: alpha, an offset pattern (0 radial, 1 diagonal, 2 horizontal, 3 vertical) and a pass count. It shrinks the window into a 256 by 224 corner of the frame page, darkens a 148 by 132 area of it, then draws the copy over itself with offsets of ±pass pixels in the chosen pattern, shrinking it again after every pass (down to 64 by 56). Finally it stretches the result back over the window. The darkening keeps the repeated additions from washing the picture out. The method is the same as the echo blur of `gifState` (see [The echo blur](#the-echo-blur)), and it uses the `gifState` register queue. The cutscene player sends it from event entry kind `0x2B`.

### WIPE (31)

WIPE changes from the old picture to the new one behind a moving hard edge. Its record is `WipeParams`.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x01 | `state` | 0 capture, then running |
| +0x04 | `phaseLimit` | Length in frames |
| +0x08 | `drawMode` | Capture layout (0, 1 or 2, like CROSS FADE) |
| +0x0C | `wipeKind` | Shape of the wipe, 0 to 10 |
| +0x10 | `restartRequested` | Start again from the capture |
| +0x40 | `step` | Frames done |
| +0x50 | `flags` | Bit 1 when done |

After the capture each frame clears the alpha of the display (`drawRectOnPageNoFba`) and marks a rectangle that grows with `step` using FBA. It then draws the old picture back with TEST `0x34000`, the destination alpha test, so the old picture only covers the pixels outside the marked rectangle. As the rectangle grows the new picture takes over.

| `wipeKind` | Growing area |
| --- | --- |
| 0 | From the left edge to the right |
| 1 | From the right edge to the left |
| 2 | From the top down |
| 3 | From the bottom up |
| 4 to 7 | From each of the four corners |
| 8 | A box from the centre |
| 9 | A vertical bar from the centre |
| 10 | A horizontal bar from the centre |

The script native `Wipe` sends WIPE through the fixed slot command `0x1F`.

### GRADATION (32)

GRADATION draws a colour gradient with gouraud shading (PRIM `0x4C`). Its record is `GradationParams`: red, green, blue and alpha bytes, a `kind` from 0 to 9, a `position` from 0 to 512, the centre Y, a width and a height.

| `kind` | Shape |
| --- | --- |
| 0 to 3 | A band that fades in from one screen edge |
| 4 to 7 | A triangle in one corner |
| 8 | Colour everywhere except an ellipse hole (41 steps of 0.1570796 radians) |
| 9 | Colour everywhere except a rectangular hole |

Kinds 8 and 9 frame a part of the picture, like a spotlight or a letterbox. The script natives `Gradation` (6 values) and `GradFrame` (9 values, positions relative to the camera window centre) start it.

### SCR BLUR (33)

SCR BLUR is a depth of field built from passes. Its record is `FocusBlurParams`: the depth of the sharp plane, a pass count, the alpha, a `depthTest` flag and the blend mode.

1. With `depthTest` set, mark the pixels behind the plane in the alpha of the display with FBA and a depth test.
2. Shrink the window to 256 by 224.
3. Ping-pong between the frame page and the work page for `passCount + 1` passes, each pass at a size of `640 / (n + 2)` by `560 / (n + 2)`, which blurs more with every pass.
4. Blend the result back onto the display with the destination alpha test (when the mask was written) or with a depth test at the plane depth.

The cutscene player sends it from event entry kinds `0x2F` and `0x30`. Kind `0x2F` computes the plane depth from a point in the scene (`xenoActorEventDepthOfPoint`), kind `0x30` uses `0xFFFFFF`, the far plane, which blurs the whole picture.

### COLOR (34)

COLOR copies the window into the work page and draws it back tinted. Its record is `ColorTintParams`: red, green, blue, FIX and blend mode as bytes. The tint is the vertex colour of the copy, and the blend mode picks a normal, additive or subtractive blend at `fix`. The shop screen (`src/main/shopScreen.c`) and the save screen (`src/main/saveScreen.c`) use COLOR to darken or tint the field behind their windows.

### GLOBAL FADE (35), PREV FADE (39) and POST FADE (40)

The three fade numbers share one handler, `filterFadeDraw`, with a `FadeRecord`.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x04 | `length` | Length in frames |
| +0x08 to +0x14 | `red`, `green`, `blue`, `alpha` | The fade colour and its full alpha |
| +0x18 | `mode` | 0 to 5 |
| +0x40 | `clock.frame` | Frames done |
| +0x50 bit 1 | | Finished, the slot is released |
| +0x50 bit 4 | `paused` | Stops the clock |

The current alpha is `alpha × t` or `alpha × (1 − t)` with `t = frame / length`.

| Mode | Alpha | How it is drawn | At the end |
| --- | --- | --- | --- |
| 0 | falls | Sets the global fade colour (`xglRenderGlobalFadeValueSet`, packed `alpha << 24 \| blue << 16 \| green << 8 \| red`) | Finished |
| 1 | rises | Sets the global fade colour | Finished, the colour stays |
| 2 | falls | `filterPlaneDraw`, a full-screen sprite | Finished |
| 3 | rises | `filterPlaneDraw` | Keeps drawing at full alpha |
| 4 | falls | `filterPlaneDraw` | Finished |
| 5 | rises | `filterPlaneDraw` | Keeps drawing at full alpha |

Modes 0 and 1 fade through the global fade of the renderer, which is drawn after everything else including text. Modes 2 to 5 fade with a sprite, which sits under the text and under later screen effects. A fade out with mode 3 or 5 stays on screen until the slot is released, which the `fade` native `Clear` does.

The three numbers only differ in their fixed slot and so in their place in the frame. PREV FADE runs first among the fixed slots, GLOBAL FADE third, and POST FADE from final callback 18 after all other effects.

### PLANE (36)

PLANE draws one full-screen sprite (`0x71F76FF8` to `0x8DF78FF8`) on the display page with the normal blend at FIX = alpha and the colour of its record (`FadeColor`: red, green, blue, alpha). The fades use it, and the script native `Fog` starts it on its own as a colour wash.

### DOF2 (37)

DOF2 is a softer depth of field. Its record is `ScreenEffectArgs`: the focus depth (`pageOffset`), a `blendSource` (the alpha is `blendSource / 4`) and a `wholeFrame` flag. It shrinks the picture, draws four copies shifted by ±3 pixels blended together, and copies the result back with a depth test at the focus depth, or over the whole frame when `wholeFrame` is set.

### WAVY BLUR2 (38)

WAVY BLUR2 is a radial burst with a coloured centre. Its record is `RadialBlur`: depth, centre, radius, a sector count from 3 to 500, a stretch (divided by 10000), red, green, blue and alpha bytes, the blend mode and the field flag. The filter copies the window into the work page at (256, 0)-(512, 256), clamps the texture to the region `0x101` to `0x1FF`, and draws a fan (PRIM `0x15D`: fan, gouraud, textured, blended) around the centre. The centre vertex has the given colour and alpha, the rim vertices alpha 0, and each rim texel is pushed outwards by a random stretch. The result is a glow that streaks out from the centre and fades towards the rim.

### CUT IN (41)

CUT IN is a dissolve transition used inside battles. The old picture breaks up behind a slanted edge that sweeps across the screen, and pieces of it float away as hexagonal bubbles. Its record is `DissolveEffect`.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x01 | `phase` | 1 START, 2 CAPTURE, 3 RUN, 4 DONE |
| +0x40 | `row` | Position of the edge in rows (float) |
| +0x44 | `previousRow` | Position at the previous frame |
| +0x48 | `fadeCounter` | Frames left in the capture phase, from 5 |
| +0x4C | `isCapturing` | 1 until the capture phase ends |
| +0x50 bit 1 | `isFinished` | Set in phase 4 |
| +0x50 bit 4 | `isPaused` | Stops the sweep |

The sequence:

1. Command `0x29` (`filterCutInStart`) sets the phase to START.
2. START: clear the cell table `gXglDissolveCells`, squeeze the display into the half-size page `unk10` as 512 by 224 with top and bottom edge lines, and go to CAPTURE.
3. CAPTURE: for 5 frames show the old picture, darkened a little more each frame (shade `128 − (5 − fadeCounter) × 10`, down to 78). The game can now replace the scene behind it. Then go to RUN.
4. RUN: each frame, mark the whole display alpha with FBA, write a soft slanted band of alpha 0 to `0x80` at the edge and alpha 0 on the swept side, and draw the old picture back through the destination alpha (blend 4). The old picture stays on the side not yet swept and the new scene shows on the other side. The edge moves by 4 rows per frame (row step 31 pixels).
5. Each row passed by the edge sets its cells to alpha 127 (the current row) or 95 (rows in between) with a random speed from 32 to 87. Every frame a live cell is drawn as a hexagon (7 corners at 60 degrees, radius 17) textured with the old picture at its alpha, plus a tinted hexagon of colour (`0x80`, `0xC8`, `0xC2`) at half that alpha, and its alpha falls by its speed until it is gone. The grid has 36 rows of 19 cells, rows 31 pixels apart and cells 27 pixels apart.
6. When the edge reaches row 36 the phase becomes DONE, the finished bit is set, and the slot is released.

Slot records of kind 41 are pinned (bit 5). `filterCutInCapturing` is true during START and CAPTURE. Its callers are both in the battle overlay. `src/ov02/robo_attackseq_state.c` starts it when the move script of an E.S. attack sequence has finished and the sequence moves to its next state (see [E.S. battle commands](../game/es-battle-commands.md)). `actionSessionBegin` in `src/ov02/actionSession.c` starts it together with a sound call (`0x23`) and a pending flag of the battle, and `actionSessionTryEnd` clears the flag only once `filterCutInCapturing` is false, so the battle does not go on until the old picture has been captured (see [battle engine](../game/battle-engine.md)).

```mermaid
stateDiagram-v2
    [*] --> Start: command 0x29
    Start --> Capture: old picture copied to unk10
    Capture --> Capture: fadeCounter - 1, picture darkens
    Capture --> Run: fadeCounter == 0
    Run --> Run: edge + 4 rows, bubbles spawn and fade
    Run --> Done: row >= 36
    Done --> [*]: finished bit, slot released
```

### TEST to TEST7 (42 to 48)

The seven test filters are developer tools.

| Number | Handler | Behaviour |
| --- | --- | --- |
| 42 TEST | `filterTestDraw` | Empty |
| 43 TEST2 | `filterTest2Draw` | Empty |
| 44 TEST3 | `filterTest3Draw` | Copies its 14 words to the scratchpad. Holding pad bit `0x10` pauses a running cross fade (`slotPauseCrossFade`), pressing bit 4 starts a CROSS FADE (30 frames, kind 2), pressing bit 1 starts one with kind 3 |
| 45 TEST4 | `filterTest4Draw` | Copies 9 words. Pressing bit `0x80` starts CUT IN, holding `0x10` asks `filterCutInIdle` |
| 46 TEST5 | `filterTest5Draw` | Draws a half-size copy of the display into its lower-right quarter |
| 47 TEST6 | `filterTest6Draw` | Copies the display at quarter size into `unk10` and back into the lower-right quarter |
| 48 TEST7 | `filterTest7Draw` | Empty |

TEST3 and TEST4 show how the transitions were tried out: a scene with a filter slot of number 44 or 45 lets the pad start the cross fade and the cut-in by hand.

## The gifState register queue

`src/main/gifState.c` (original file name `"gifState.euc.c"`, from its asserts) builds its packets differently from `filter.c`. It keeps a queue of up to 64 quadwords, `gifStatePacket`, in which quadword 0 is a GIF tag and the others are A+D register pairs. The tag is written for one register per loop in A+D mode with end of packet set. The count of queued pairs is `gifStateNumPacket`.

| Function | Action |
| --- | --- |
| `gifStateReset` | Empty the queue and write the tag header |
| `gifStateAddReg(address, data)` | Queue one register pair. It asserts `"numPacket < (STATEPACKET_MAX - 1)"`, so at most 62 pairs fit |
| `gifStateAddRawQword(w0, w1, w2, w3)` | Queue a raw quadword under the same assert |
| `gifStateFlush` | Put the count into the tag and copy the tag and the pairs into the current packet with `sceVif1PkAddDirectDataN` |
| `gifStateTexFlush`, `gifStateSetAlphaFix`, `gifStateSetScissor`, `gifStateSetZBufFormat` | One-register shortcuts: TEXFLUSH, a normal blend at a FIX, a scissor rectangle, and ZBUF format `0x31` |

A drawing function opens a direct section of the VIF1 packet (`sceVif1PkCnt` and `sceVif1PkOpenDirectHLCode`), resets the queue, adds registers, flushes, and closes the section. Several such blocks in a row make one effect.

The file uses its own names for the pages, as macros over the render state words: `GIF_PAGE_WORK` (the work page), `GIF_PAGE_GLOW_SOURCE` (the frame page), `GIF_PAGE_SCREEN` (the display page) and index 12 (the previous picture). `GIF_PAGE_FRAME(page)` writes a FRAME of width 8 blocks with the alpha channel masked, and `GIF_PAGE_TEX0(page)` a TEX0 of a 512 by 512 texture with TCC set. `GIF_BLEND_FIXED_ALPHA(fix)` is the additive blend `Cs × FIX + Cd`, the blend of every glow pass. Larger vertex lists are written straight into the scratchpad as a `GifPacket` (a tag and up to `(0x4000 − 0x10) / sizeof(GifVertex)` vertices of UV, colour and XYZ) and sent in one piece.

## The gifState modes

The `gifState` modes are six full-screen effects selected by a mode number. A mode draws every frame from final callback 11 until it is cleared, and fades itself out through a ratio that falls by a fixed step each frame.

### The status block

The parameters live in `gifStatus`, a `GifStatusBlock` defined in `src/main/gif_state_model.c`.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `int` | `state` | The selected mode, 0 to 5 |
| +0x04 | `int` | `centerX` | Centre of the ring and the radial blur, in pixels |
| +0x08 | `int` | `centerY` | |
| +0x0C | `int` | `effectAlphaType` | 0, 1 or 2: normal, additive or subtractive blend by the vertex alpha in the radial modes |
| +0x10 | `int` | `effectAlpha` | Full strength of the effect |
| +0x14 | `int` | `fbp` | Source picture: 1 reads the previous picture, otherwise the current one |
| +0x18 | `int` | `blur` | Size of the blur, jitter or shift, depending on the mode |
| +0x1C | `int` | `depth` | Z of the effect vertices |
| +0x20 | `f32` | `ratio` | Current strength, from 1.0 down to 0 |
| +0x24 | `f32` | `ratioStep` | Amount taken from `ratio` each frame |
| +0x28 | `int[4]` | `modeParams` | Four integer parameters, read differently by each mode |
| +0x38 | `f32[4]` | `modeFloatParams` | Four float parameters, no reader in the modes |
| +0x48 | `int` | `decreaseGate` | When not zero the camera quad does not lower the ratio |
| +0x4C | | | Four bytes, not used |
| +0x50 | `Vector4` | `blurDirection` | A direction in the world, used by the camera quad |

The nine setters in `gif_state_model.c` each write one or two fields: `gifStateSetCenter`, `gifStateSetEffectAlpha`, `gifStateSetDecrease` (`ratioStep`), `gifStateSetDepth`, `gifStateSetFbp`, `gifStateSetBlur`, `gifStateSetModeParam(index, value)` and `gifStateSetModeFloatParam(index, value)` (both ignore an index of 4 or more), and `gifStateSetBlurDirection` (a quadword copy).

### Selecting a mode

`gifStateSetMode(mode)` (in `src/main/debugTestMenu.c`) accepts 0 to 5. It writes `gifStateEffectDraws[mode]` into final callback 11 (`gifStateModeHook`), stores the mode in `gifStatus.state` and sets `ratio` to 1.0. `gifStateClearModeHook` empties the callback. The table `gifStateEffectDraws` has 16 entries, of which the first six are used.

| Mode | Function | Effect |
| --- | --- | --- |
| 0 | `gifStateDrawRadialBlur` | Radial blur from the centre |
| 1 | `gifStateDrawRing` | An expanding ring that bends the picture |
| 2 | `gifStateDrawCameraQuad` | The picture shifted against the camera rotation |
| 3 | `gifStateDrawJitterGrid` | A grid of randomly jittered texels |
| 4 | `gifStateDrawFadeQuad` | A quad whose corners move by the four parameters |
| 5 | `gifStateDrawNone` | Nothing |

Every mode except 5 returns when `ratio` is 0 or less, so once the ratio has run out the mode stays installed but draws nothing.

### The setup context

`gifStateSetupContext(packet, alphaFix)` prepares the GS for the modes. It patches the prepared packet `gifStateSetupPacket` (15 quadwords) so that it draws into the work page from the display page (or from the previous picture when `fbp` is 1), sends CLAMP `1, 1` and that packet, which copies the whole 512 by 448 picture into the work page, and then queues the state for the effect itself:

1. FBA 1 and FRAME on the display page.
2. ALPHA: in mode 1 by the vertex alpha with the type in `effectAlphaType` (normal, additive or subtractive), in the other modes a fixed blend at `alphaFix` of the same type.
3. CLAMP as a region of 0 to 511 by 0 to 447, so texels never come from outside the picture.
4. TEX1 bilinear, TEX0 on the work page, TEST with ZTEST GEQUAL, TEXFLUSH, and ZBUF format `0x31` with writes masked.

After this the mode draws geometry that reads the work page (the copy of the picture) and writes the display page, so it can move the picture around without reading its own output.

```mermaid
flowchart LR
    A["gifStateSetMode(n)"] --> B["final callback 11<br/>= gifStateEffectDraws[n]"]
    B --> C{"ratio > 0?"}
    C -- no --> Z["draw nothing"]
    C -- yes --> D["gifStateSetupContext<br/>copy picture to work page"]
    D --> E["mode geometry<br/>work page to display"]
    E --> F["ratio -= ratioStep"]
```

### Mode 0: radial blur

The radial blur sets `gifBlurMinScale = ratio × 0.9` and fills 512 random scales with `xglSRand() % 10 × 0.01 + gifBlurMinScale`. It draws a fan from the centre to the screen edges with a vertex every `modeParams[0]` pixels (at least 4, `GIF_BLUR_MIN_STEP`). Each edge vertex reads the picture at a random scale of its distance from the centre. As the ratio falls the scales fall too, the streaks grow longer, and the blending at `effectAlpha × ratio` fades the effect away.

### Mode 1: ring

The ring is a triangle strip around the centre with `gifStateRingCount` (90) segments. The outer strip joins points at radius `modeParams[1]` to points at radius `modeParams[1] + modeParams[2]`, whose texels are pulled inwards by `blur` pixels, which bends the picture across the ring. `modeParams[0]` chooses which of the two edges carries the alpha (`effectAlpha × ratio`): with 0 the outer trail is visible, otherwise the ring edge. A second strip joins the outer points to points at radius `modeParams[1] + modeParams[3]`, starting from an angle scaled by the ratio. All points are clamped to the 512 by 448 screen.

### Mode 2: camera quad

The camera quad draws the whole picture as one quad shifted against the motion of the camera. It builds the rotation of the active camera (Y, then X, then Z) with `xglCurMulRotateY` and the others, inverts it, scales `blurDirection` by `blur`, and multiplies the vector by the inverse rotation. The X and Y of the result (X negated) shift all four corners of a 512 by 448 quad. The quad is blended at `effectAlpha × ratio` at Z `depth`. A world direction therefore becomes a screen shift that follows the camera, which gives a motion blur along that direction. The ratio only falls when `decreaseGate` is 0.

### Mode 3: jitter grid

The jitter grid covers the screen with a grid of step `gifStateGridStep` (10 pixels) and moves the texel of every vertex by a random amount, `(xglSRand() % blur) × ratio` in each axis (a `blur` of 0 is treated as 1). The picture breaks into shimmering cells that calm down as the ratio falls.

### Mode 4: fade quad

The fade quad draws one full-screen quad whose four corners are moved by the four `modeParams` values times the ratio. It gives a zoom or a skew of the picture that returns to rest.

### Mode 5: none

`gifStateDrawNone` is empty. Selecting mode 5 keeps a callback installed that draws nothing.

### Who sets the modes

The `gifState` modes are only reached from developer code in this build.

| Caller | What it does |
| --- | --- |
| `src/main/Gtest.c` | On a key press takes a default direction, turns it by the Y rotation of its test object, and sets the camera quad: `gifStateSetBlurDirection`, `gifStateSetEffectAlpha(0, 64)`, `gifStateSetDecrease(0.05)`, `gifStateSetDepth(0xFFFFFF)`, `gifStateSetFbp(0)`, `gifStateSetBlur(15)`, `gifStateSetMode(2)`. With a step of 0.05 the effect lasts 20 frames. While its hold state is 1 it writes `decreaseGate`, which keeps the ratio from falling |
| `src/main/TiWater.c` | `tiWaterDebugUpdate` copies its debug values into the centre, alpha, step, page, blur and the four `modeParams` words every frame, and clears the mode on exit |
| `src/main/debugTestMenu.c` | Holds `gifStateSetMode` and the table, and `glowRunScene` is one of its menu entries |
| `src/main/sdv.c` | Clears the mode with `gifStateClearModeHook` when it resets |
| `src/main/Gtest.c` | The test scenes clear the mode with `gifStateClearModeHook` as well |
| `src/main/glow.c` | Clears the mode when the glow test ends |

## The glow

### The glow hook

`gifStateUpdateGlowCallback` runs every frame from `xglRenderMove`, just before the final callbacks. It asks the model code whether a glow was requested this frame (`pxyGlowPendingGet` in `src/main/nml_model_set.c`, set by `pxyGlowPendingSet` from the effect drawing code in `src/main/seft.c`).

- When a glow is pending and `gifStateGlowHold` is 0, it installs `gifStateDrawEchoBlur` as final callback 2 and returns.
- Otherwise it clears final callback 2, sends a FRAME register for the display page, and clears `gifStateGlowHold`.

`gifStateEnableFlag` sets `gifStateGlowHold` to skip the glow for one frame, but nothing calls it.

### The echo blur

`gifStateDrawEchoBlur` is the glow itself. It takes the content of the work page, which the drawing code fills with the parts of the scene that should glow (see [sef drawing](sef-drawing.md)), blurs it and adds it onto the display. The steps:

1. Add the camera window of the work page onto the display (`GIF_BLEND_FIXED_ALPHA(0x80)`, in strips 64 pixels wide, with FBA 1).
2. Shrink the window of the work page into the glow source page at half size, placed at (100, 100), with a black border around it, and set the blend FIX to the echo alpha.
3. Darken a corner area of 129 by 113 pixels by `40 / gifStateEchoDarkenDivisor` (the divisor is 3).
4. Draw offset copies of the shrunk picture onto itself in passes (`gifStateDrawQuad`), shrinking it again after each pass and restoring its border (`gifStateRestorePageBorder`). The offsets are `gifStateEchoOffsetStep × passScale` with `passScale = pass / 2` (at least 1). The minimum size is 64 by 56.
5. Stretch the result (a 128 by 112 region of the glow source page) back over the camera window with the additive blend at FIX `0x80`, and restore the full-screen scissor.

The echo alpha is 15, or `gifStateEchoAlphaBase / gifStateEchoPassCount` when the pattern is not 0. The pattern decides the directions of the copies.

| `gifStateEchoPattern` | Passes | Copies per pass |
| --- | --- | --- |
| 0 | 5 | Four diagonals, plus the four axis directions from pass 3 on |
| 1 | `gifStateEchoPassCount − 1` | Diagonals and axis directions |
| 2 | `gifStateEchoPassCount − 1` | Diagonals only |
| 3 | `gifStateEchoPassCount − 1` | Horizontal only, two pairs |
| 4 | `gifStateEchoPassCount − 1` | Vertical only, two pairs |
| 5 | `gifStateEchoPassCount − 1` | Two diagonal copies through `gifStateDrawPageQuadInset` at twice the alpha, minimum size 128 by 112 |

Each pass adds copies shifted further out at a low alpha onto a picture that is shrunk further, so the glow spreads as a soft halo whose shape follows the pattern: round for 0 and 1, a star for 2, a horizontal or vertical streak for 3 and 4.

The pattern, the alpha base and the pass count are set by `gifStateSetTimings(pattern, alphaBase, passCount)` (a count of 0 or less becomes 1) and reset to 0, 90 and 6 by `gifStateResetTimings`.

| Caller | Values |
| --- | --- |
| `src/main/XenoActorEvent.c`, the cutscene player | From an animated light record: pattern, base × 128, count |
| `src/main/xenoActorLight.c` | From the curve values of an actor light, the same way |
| `src/main/gameLoop.c` | (1, `0x80`, 1) every frame while the loop's display flag `GAME_LOOP_DISPLAY_FLAG_TIMINGS` is set, otherwise a reset |
| `src/main/CFLLightTest.c` | (5, `0x80`, 15) in the light test |
| `src/main/EventViewer.c`, `src/ov02/scene_load.c`, `src/ov02/battle_state.c` | Reset to the defaults |

So cutscenes and actor lights can change the shape and strength of the glow over time, and battles and the event viewer put it back to the default.

```mermaid
flowchart TD
    A["seft.c: pxyGlowPendingSet<br/>effects that glow"] --> B["gifStateUpdateGlowCallback"]
    B -- "pending, no hold" --> C["final callback 2 =<br/>gifStateDrawEchoBlur"]
    B -- otherwise --> D["callback 2 cleared"]
    C --> E["add work page to display"]
    E --> F["shrink into glow source page<br/>darken corner"]
    F --> G["passes of offset copies<br/>pattern 0 to 5"]
    G --> H["stretch back, add at FIX 0x80"]
```

### Other glow passes

`gifState.c` holds five more full-screen passes. None of them has a caller in this build.

| Function | What it draws |
| --- | --- |
| `gifStateDrawCustomEchoBlur(packet, pattern, alpha, passCount)` | The echo blur with explicit parameters instead of the globals, and offsets that grow by `gifStateEchoPassOffsetStep` per pass. Patterns 0 to 5 as above |
| `gifStateDrawDepthFade(packet, ratio)` | Five packets: copy the display into the work page at half size, write alpha 0 into the whole display, write the alpha MSB with a depth GEQUAL test at `ratio × 0xFFFFFF`, then stretch the half-size copy back over every pixel whose alpha MSB is still 0 (destination alpha test). The pixels on one side of the depth keep the sharp picture and the others receive the soft half-size copy, a depth of field |
| `gifStateDrawGlowPasses(packet, passCount, ratio)` | Copy the display into the glow source page, shrink it to `1 / (pass + 2)` of the screen and back `passCount` times, then blend it onto the display with the normal blend at FIX `0x40` and a depth GEQUAL test at `ratio × 0xFFFFFF`. A depth-limited blur |
| `gifStateDrawOffsetCopies(packet, offset, maxIndex, alphaFix)` | Copy the previous picture into the work page, then draw it onto the display `maxIndex + 1` times, shifted by `offset × i`, at a fixed alpha. A trail of copies |
| `gifStateDrawCameraTravelBlur(packet)` | Store the camera position (`gifStateCameraPrevPosition`), turn its movement since the last frame (times `gifStateTravelScale`, 20) into camera space, then copy the previous picture into the work page and blend it over the display at `gifStateTravelAlpha` (42). A motion blur from camera travel, although the shift it computes is not applied to the drawn quad |

## The fading copy (gifFade.c)

`gifFadeFrameCallback(packet)` in `src/main/gifFade.c` blends the previous picture over the current one while a frame counter counts down. While `gGtestEffectFrames` is above 0 it queues: TEXFLUSH, CLAMP, ZBUF, FBA 1, TEST `0x30000`, ALPHA `(frames << 32) | 100` (the normal blend `0x64` at FIX = frames), TEX1 96 (bilinear), FRAME on the display page, TEX0 on the previous picture, a grey RGBAQ with every channel equal to the frame count, PRIM `0x156` and a full-screen sprite. It then subtracts 3 from `gGtestEffectFrames`.

`src/main/Gtest.c` installs it as final callback 17 and sets the counter in two places. `gtestZakuStep` sets it to 150 when the actor value at float index 316 lies between 25 and 30 and the target is within a distance of 15. It then clears the depth buffer with `xglRenderClearDepth` and returns 1, which restarts the scene. L2 pressed sets the counter to 160. The previous picture starts at full strength and fades out over about 50 frames, so the scene restart and the L2 press both show a decaying afterimage of the last picture.

The file holds two unrelated functions.

| Function | What it does |
| --- | --- |
| `renderScaledModeOffOnPad` | Calls `xglRenderScaledModeSet(0)` when bit `0x2` of `gPad0HeldButtons[0]` is set: a movie control step (see [cutscenes](../scripting/cutscenes.md)) |
| `quadVertexSlotReset(slot)` | Writes a unit quad of five corners into a record and sets its `enabled` word to 1. `Gtest.c` calls it on every one of its actor records |

## The glow test scene (glow.c)

`src/main/glow.c`, original name `"glow.euc.c"`, is a small test program reached from the developer test menu (`src/main/debugTestMenu.c`), where it is the fourth entry, labelled `・ＧＬＯＷ` ("GLOW") in the menu text (see [debug tools](../game/debug-tools.md)). The next entry, `・ＷＡＴＥＲ`, runs the water scene of `src/main/TiWater.c`, which also drives the `gifState` parameters. It shows a landscape and one character and lets the pad move the character, so that the glow and the screen modes can be watched on a real scene.

1. Set the load cursor to `0x00E00000` and reset the actor pool (`XenoActorPoolInitDefault`).
2. Allocate the landscape actor and load `host0:/home/xeno/work/iwase/nep.pxy` and `nep.txy` as its model and texture. The asserts `"pLandscape"`, `"pLandscape->rsrc[XAct_Rsrc_MDL]"` and `"pLandscape->rsrc[XAct_Rsrc_TEX]"` (lines 167, 170 and 171) stop the program if any is missing.
3. Allocate a second actor and load `host0:/home/xeno/work/iwase/shionH00.pxy` and `shionH00.txy`. Its asserts (lines 174, 177 and 178) call it `pChaos`, although the file name points to a Shion model. Place it at x = 2.0.
4. Until SELECT and START are pressed together: clear the frame, move the character with `glowUpdateFromPad`, place the camera of studio 0 (`studioCameraAt`), set the model flag 8 (`pxyEnableFlag8`), update and draw the actors, and wait for the next frame.
5. Release all actors, clear the frame, and clear the `gifState` mode.

`glowUpdateFromPad` moves the actor by the left stick times 0.001 in X and Z, by 0.1 in Y for each frame the up or down button is held, and turns it to face the stick direction with `xglAtan2Angle`. `glowUpdateEmpty` is an empty update step.

The paths use `host0:`, the PC file server of the development kit, so this scene can only run on a development machine. Model and texture files are described on the [pxy](pxy.md) and [actors](actors.md) pages.

## Summary of the layers

| Layer | Entry | Runs from | Typical users |
| --- | --- | --- | --- |
| Draw environment record | `drawEnvSendRecordPacket` and the setters | Inside filters and effects | Every filter, the battle shatter glow |
| Directory filters | `slotSetupRecord` and wrappers | Final callback 7, once per request | Cutscenes, cameras, the effect sequencer, menus |
| Pool filters | `slotSendPoolRecord` | Final callback 7, every frame | Script natives |
| Fixed slots 0 to 3 | `slotSendCommand` and the `filter*Start` senders (`filterCrossFadeStart`, `filterWipeStart`, `filterGlobalFadeAwayStart` and the others) | Final callback 7, every frame | Fades, cross fades, wipes, the battle dissolve |
| Fixed slot 4 | command `0x28` | Final callback 18 | Not started in this build |
| `gifState` modes | `gifStateSetMode` | Final callback 11 | Test programs |
| Echo blur glow | `gifStateUpdateGlowCallback` | Final callback 2 | Effects that glow, shaped by cutscenes and actor lights |
| Fading copy | `gifFadeFrameCallback` | Final callback 17 | The `Gtest` program |
| Global fade | `xglRenderGlobalFadeValueSet` | After all callbacks | GLOBAL FADE modes 0 and 1, the `fade` native `Clear` |

The diagram puts the layers together, from the code that asks for an effect to the place in the frame where it is drawn.

```mermaid
flowchart LR
    subgraph Requesters
        S["scripts<br/>filter and fade natives"]
        C["cutscenes<br/>XenoActorEvent"]
        K["cameras, sdv, menus"]
        B["battle overlay"]
        E["effects that glow"]
    end
    S --> P["pool slots"]
    S --> F["fixed slots"]
    C --> D["directory slots"]
    C --> F
    C --> R["CORRECT record"]
    K --> D
    B --> F
    E --> G["glow hook"]
    P --> X["slotSendFrame<br/>final callback 7"]
    D --> X
    F --> X
    R --> X
    G --> Y["echo blur<br/>final callback 2"]
    Y --> X
    X --> Z["final callbacks 11 to 18<br/>then the global fade"]
```
