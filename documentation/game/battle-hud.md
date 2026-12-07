# Battle HUD

The battle HUD is the layer of the main executable that draws everything a battle shows on top of the 3D scene. It draws the three party panels with their HP, EP and break gauges, the panel of the current target, the spinning target reticles, the turn order lane with its portraits, the two boost gauges, the boost button prompts, the command lists and grids, the damage markers that float over the units and a sliding reward banner. All of it is built from nj planes, nj strings and the font queue, and all of it lives in `SLUS_213.89` itself. The battle overlay `OV02` owns the rules and feeds the HUD with numbers through a set of small setter functions.

Two front ends drive the same parts. `sceneSystemsInit` in `src/main/hudScene.c` starts the HUD of the ordinary battle, and its frame pair `sceneFrameUpdate` and `sceneDrawLayers` runs every frame from then on. `sceneEnter` in `src/main/hudSequence.c` starts the HUD of the E.S. battle, with its own frame pair `mainFrameUpdate` and `sceneDispatchFrame`. The E.S. front end uses the same party panels in a second layout, with the E.S. points gauge in place of the break gauge, and it shares the command lists, the reward banner and the reticles.

Each part keeps its state in a fixed block of the main executable. The party panels are `SlotRecord` records of 0xCF0 bytes, the turn order lane is a block of sixteen `PlaneGroup` records of 0x370 bytes, the reticles are eight effect records of 0xE40 bytes, and the command lists live in two "pack" blocks. A bit field of sixteen flags decides which parts are drawn in a frame, and `OV02` turns those flags on and off as the battle moves between its phases.

[← Back to the overview](../README.md)

## Files

| File | Contents |
|------|----------|
| `src/main/hudScene.c` | The front end of the ordinary battle: `sceneSystemsInit`, the frame update `sceneFrameUpdate`, the draw pass `sceneDrawLayers`, the `BattleSpoils` view of `gHudSceneStorage` with its open-animation counters and the flag word, the flag setters that `OV02` calls, the parameter setters of the panels (`sceneSlotParamApply`), the boost gauge copy (`sceneQuadPairSet`) and the command list wrappers of `OV02` |
| `src/main/hudSequence.c` | The front end of the E.S. battle and the event viewer test: `sceneEnter`, `mainFrameUpdate`, `sceneDispatchFrame`, the `MainGlobals` words at `gMainGlobals`, the slide-in of the E.S. layout (`counterBoxFrameUpdate`), the record setter of the E.S. panels (`sceneSlotRecordApply`) and the command list wrappers of the E.S. menus |
| `src/main/hudPanels.c` | Most of the HUD: the party panels and the target panel (`SlotRecord`), their layout tables, update and draw, the command lists ("packs", modes A and B), the turn order lane (`gTurnOrderLane` and its plane groups), the target reticles (`gEffectPool`), the damage marker tables (`gDamageMarkerTableA`, `gDamageMarkerSetB`), the debug overlay of the lane and the on-screen test |
| `src/main/sceneStateBlock.c` | The definition of `gTurnOrderLane`, the 0x3900-byte state of the turn order lane at 0x005EAB90 (its layout is in `include/main/sceneStateBlock.h`) |
| `src/main/sceneStateLayout.c` | Forwarders that `OV02` calls (damage markers, the caption text, voice slots, the pad actor), and the cell marker that follows one actor on screen (`sceneCellPlaneFollow`) |
| `src/main/turnOrderEntry.c` | The break glow around a panel whose break gauge is full or nearly full (`breakGlowDraw`), the entry points of the turn order lane that `OV02` calls (`turnOrderApplyKeys`, `turnOrderBoostWait` and the state setters) and the HUD timer `gHudTimer` |
| `src/main/boostGauge.c` | The boost gauge display (`boostGaugeDraw`, `boostGaugeBarsUpdate`, `boostGaugeSparkleDraw`), the boost button prompts (`boostPromptDraw`), the reticle entry point `reticlePoint` and the wave plane |
| `src/main/hudBanner.c` | The HUD text table `gHudTextTable` and its loader, the lookup `hudTextLookup`, and the sliding reward banner (`bannerSlideUpdate`, `bannerDraw`) |
| `src/main/sceneEntryLayout.c` | The two small boxes of the E.S. front end (the remaining enemy counter and the caption box) and forwarders of the reward banner |
| `src/main/submitWrappers.c` | Three forwarders that `OV02` calls to show damage numbers and the hit total |
| `src/main/menuCursor.c` | `ringCursorMove`, a wrapping cursor step used by the debug menus of `OV02`, and two empty functions |

The HUD calls into many parts that have their own pages. The plane, string, glyph and gauge primitives are described in [The nj 2D layer](../libraries/nj.md). The font queue, digits and the colour words are in [Fonts and text](../libraries/fonts-and-text.md). The key guide, sheets and digit readouts belong to [Windows and widgets](../libraries/ui-windows.md). The voice slots, the voice cursor and the label kinds used by the damage markers are in [The Database and the Segment File](database-and-segment-file.md#battle-message-window-and-markers). The battle rules that produce the numbers are in [Battle rules and flow](battle.md) and the overlay that calls the HUD is in [The battle engine](battle-engine.md).

## Where the HUD sits

`OV02` is the battle overlay. It decides who acts, computes damage and runs the menus, but it draws almost nothing itself. Every frame it copies the numbers the HUD needs into the HUD's records, and at the right moments it turns parts of the HUD on and off. The HUD reads those records, animates them and draws them in a fixed order.

The ordinary battle starts the HUD from `src/ov02/scene_load.c` with `sceneSystemsInit`. That function installs `sceneDrawLayers` as callback 0 of `gGameLoopCallbacks`, so the draw pass runs once per frame from the game loop. The frame update `sceneFrameUpdate` is called from `src/ov02/battleMapRecord.c`, at the battle's own update step. The E.S. battle starts the HUD from `src/ov02/robo_menu.c` with `sceneEnter`, which installs `sceneDispatchFrame` as the draw callback. The E.S. menus call `mainFrameUpdate` (through `entryCancelCurrent`) as their update step.

The diagram shows the two front ends and the parts they share.

```mermaid
flowchart TD
    OV02N["OV02 ordinary battle<br/>scene_load.c, battleMapRecord.c, data_vpad.c"] --> INIT1["sceneSystemsInit"]
    OV02R["OV02 E.S. battle<br/>robo_menu.c, robo_state.c"] --> INIT2["sceneEnter"]
    INIT1 --> FU1["sceneFrameUpdate<br/>(update)"]
    INIT1 --> DR1["sceneDrawLayers<br/>(gGameLoopCallbacks[0])"]
    INIT2 --> FU2["mainFrameUpdate<br/>(update)"]
    INIT2 --> DR2["sceneDispatchFrame<br/>(gGameLoopCallbacks[0])"]
    FU1 --> PANELS["Party panels and target panel<br/>gLayoutSlotRecords, gTargetPanel"]
    FU2 --> PANELS
    FU1 --> LANE["Turn order lane<br/>gTurnOrderLane"]
    FU2 --> LANE
    FU1 --> PACKS["Command lists<br/>mrPack modes A and B"]
    FU2 --> PACKS
    FU1 --> RET["Target reticles<br/>gEffectPool"]
    FU2 --> RET
    FU1 --> BOOST["Boost gauges and prompts<br/>boostGauge.c"]
    FU1 --> MARK["Damage markers<br/>gDamageMarkerTableA, gDamageMarkerSetB"]
    FU2 --> MARK
    FU1 --> BANNER["Start bonus banner<br/>hudBanner.c"]
    FU2 --> BANNER
    FU2 --> BOXES["Counter and caption boxes<br/>sceneEntryLayout.c"]
```

The state blocks of the HUD sit at fixed addresses of the main executable. The table lists the large ones with the addresses of `config/symbols/main.txt`.

| Block | Address | Size | Contents |
|-------|---------|------|----------|
| `gHudSceneStorage` | 0x005C1240 | declared 0xE60 bytes, used up to 0xF74 | The boost gauge display and its open animation, read as `BattleSpoils` by `src/main/hudScene.c` and as `BoostGaugeState` by `src/main/boostGauge.c` |
| `sceneMaskBits` | 0x005C21AC | 5 words | The draw mask of the ordinary front end (offset 0xF6C of `BattleSpoils`) |
| `gHudTextTable` | 0x005C21C0 | 1024 bytes | The loaded HUD text table |
| `gLayoutSlotRecords` | 0x005C25C0 | 3 x 0xCF0 | The three party panels |
| `gTargetPanel` | 0x005C4C90 | 0xCF0 | The target panel, right after the party panels |
| `gMrPackStateBlock` | 0x005D0670 | | The mode A command list |
| `gDamageMarkerTableA` | 0x005D0380 | 5 x 0x40 | The damage marker table A |
| `gDamageMarkerSetB` | 0x005D04C0 | 5 x 0x40 | The damage marker table B |
| `gNjPlaneRegistryStorage` | 0x005D0EE0 | | The mode B command lists |
| `gEffectPool` | 0x005E2590 | 8 x 0xE40 | The target reticles |
| `gTurnOrderLane` | 0x005EAB90 | 0x3900 | The turn order lane |
| `gMainGlobals` | 0x00609040 | | The words of the E.S. front end |
| `gHudTimer` | 0x0055149C | 1 float | The phase of the break glow |

## Screen coordinates, colours and pulses

The HUD works in screen pixels of a 512 by 448 frame. Planes take pixel positions directly. The font queue and the direct rectangles take GS window coordinates in 12.4 fixed point, so the HUD converts with `x * 16 + 0x6FF8` and `y * 16 + 0x71F8` before it queues a rectangle, and with other offsets (0x7038, 0x7228, 0x74F8 ...) where the text sits a few pixels inside a box. Text positions are masked with 0xFFF8, which rounds them down to a half pixel.

The other direction appears wherever the HUD places something over a unit. A world point goes through the active camera with `_CurMatrixSet`, `_CurSetViewScaleTrans` and `_CurRotTransPersClipScreen` (the view matrix, then the screen scale and offset, then the perspective divide). The result is in 12.4 window units, and `x / 16 - 0x700` and `y / 16 - 0x720` give the pixel. The projection returns nonzero when the point is clipped, and every caller skips the point then. `screenProbeIsOnScreen` uses the same steps and accepts a point only when it lies inside 0..512 by 0..448.

Colours come in two forms. `njPlaneSetTint` takes three floats from 0 to 255 for red, green and blue, and `njPlaneSetLevel` sets the alpha, where 128 is fully opaque in the PS2 convention. `njPlaneSetTintWord` and `fontQueueColorState` take one word with the alpha in the top byte and the colour in the low three bytes, low byte red. A word like `0x80767B5D` is therefore alpha 0x80 with red 0x5D, green 0x7B and blue 0x76. The HUD builds many of these words as `(alpha << 24) | colour` so that a fade reaches the text and the gauges at the same time.

| Word | Use |
|------|-----|
| `0x80767B5D` | Name text of the selected panel and of a panel lit by the reticle |
| `0x80626262` | Name text of the other panels |
| `0x80656565`, `0x80323232` | Normal and disabled rows of the command lists |
| `0x545934` | HUD text 0 beside the HP digits of a panel, and the plane of the reward banner |
| `0x562E2D` | HUD text 1 beside the EP digits |
| `0x146771` | HP digits when HP is a quarter of the maximum or less |
| `0x000080` | HP digits when HP is 0 |
| `0xCC728E` | The E.S. points level digit |
| `0xA16864`, `0x656189` | The two boost gauges |

The HUD pulses with sine waves. `sineWavesAdvance` and `sineWavesReset` belong to the shared wave helpers, and `sineWaveFastGet` and `sineWaveMidGet` return the current value of the fast and the middle wave, 16 + 16 sin (0 to 32) and 32 + 32 sin (0 to 64). A pulsing plane sets its level to `sineWaveFastGet() + 42` or `128 - sineWaveFastGet() * 2`. Some parts keep their own phase: `gHudTimer` advances 0.2 per frame and wraps at 2π, the panel pulse `gPulsePhase` advances 0.19634955 (π/16) per frame, and the reticles turn by 0.05235988 (3 degrees) per frame.

## The ordinary front end

### Starting the HUD

`sceneSystemsInit` brings every part of the HUD to its start state and installs the draw pass. `src/ov02/scene_load.c` calls it when a battle scene is set up. It runs these steps in this order.

1. `commandListSystemInit` loads the HUD text table and resets both command lists (see [The HUD text table](#the-hud-text-table)).
2. Two key guide entries are prepared: selector 8 with HUD text 0x29 and selector 4 with HUD text 0x28.
3. `slotSystemReset` clears the party panels, then `slotLayoutPlaceAll(0)` places them with the ordinary layout.
4. `sceneStateBlockClear` clears the 0x3900 bytes of the turn order lane, and the head word of `gHudSceneStorage` is cleared.
5. `boostGaugePlanesReset` and `boostGaugeGroupsReset` prepare the boost gauge display.
6. `reticlesInit` prepares the eight reticles.
7. `keyGuideReset`, which clears the counters of the key guide (`src/main/keyGuide.c`), runs. Then the key guide is rebuilt with the two entries of step 2 and committed.
8. `helpLineReset`, `damageNumbersReset`, `damageMarkerAClear`, `damageMarkerBClear`, `hitReadoutInit(0)` and `actionBannerInit` clear the help sheet, the damage number planes, both damage marker tables, the digit readouts and the caption block.
9. The voice slots, the voice cursor, the voice state and the voice bank planes are reset, and `sceneCellPlaneReset` clears the cell marker.
10. `bannerStateClear` and `bannerSetPhase(0)` reset the reward banner.
11. `gHudTimer` is set to 0, `sceneFlagsClearSlots` clears the panel highlight flags, the draw mask is set to 0xFFFF and the flag word to 0x4100.
12. `sceneSharedModeSet(0)` selects the ordinary layout for the shared code, `sineWavesReset` restarts the waves, one `sceneFrameUpdate` runs, and `sceneWordBlockReset` restarts the open animation.
13. `gGameLoopCallbacks[0]` becomes `sceneDrawLayers`.

The start flags 0x4100 turn on the damage markers (0x100) and the gauge menu (0x4000). Every other part waits until `OV02` turns its flag on. When the battle ends, `src/ov02/scene_load.c` calls `sceneHookClear`, which sets `gGameLoopCallbacks[0]` back to 0.

### The open animation

The HUD does not appear at once. `sceneWordBlockReset` sets the open flag (offset 0xF5C of `BattleSpoils`) and clears the level counter at 0xF50. From then on `sceneLevelStep` raises the counter by one each frame while the open flag is set, and every part of the HUD derives its own fade and slide from that counter with a different delay. A level value reaches 128 after about seven frames, since the scale is 19.166666 per frame.

| Value | Formula with counter t | Used by |
|-------|------------------------|---------|
| Panel 1 position | `min - (t - 4) * 10`, not below `min` | First party panel slides in from the right |
| Panel 2 position | `min - (t - 6) * 10` | Second party panel |
| Panel 3 position | `min - (t - 8) * 10` | Third party panel |
| Panel levels | `(t - 2) * 19.17`, `(t - 4) * 19.17`, `(t - 6) * 19.17` | Fades of the three panels |
| `sceneFloatE30` | `t * 19.17`, clamped to 0..128 | Back of the boost gauge display |
| `sceneFloatE34` | `(t - 2) * 19.17` | Second boost gauge |
| `sceneFloatE38` | `(t - 4) * 19.17` | First boost gauge and the frame |
| Font alpha `sceneWordF58` | `(t - 6) * 19.17` for t above 6 | Text drawn under flag 0x10 |
| Boost rows | `399 - (t - 2) * 10`, `399 - (t - 4) * 10`, `399 - (t - 6) * 10` | The three boost prompt rows (`boostPromptRowSet`) |

When the font alpha reaches 128 and `sceneFloatE38` is at 128, `sceneLevelStep` clears the open flag and sets the done word at 0xF60. A second counter at 0xF54 counts up to 100 and drives `sceneSlotPairsUpdate`, which slides the command list rows in. `sceneCountersResetAndUpdatePacks` resets that counter when the command list asks for it (`counterGetValue` is nonzero), so a new list slides in again.

The state diagram shows the life of the open animation.

```mermaid
stateDiagram-v2
    [*] --> Opening: sceneWordBlockReset<br/>open flag 1, counter 0
    Opening --> Opening: sceneLevelStep<br/>counter + 1, fades and slides follow
    Opening --> Open: font alpha 128 and E38 at 128<br/>open flag 0, done word 1
    Open --> Opening: sceneWordBlockReset again
    Open --> [*]: sceneHookClear
```

### One frame of the ordinary HUD

The ordinary HUD splits a frame in two. `sceneFrameUpdate` moves and fades everything, and `sceneDrawLayers` queues the drawing. The update runs in this order.

1. `gHudTimer` advances by 0.2 and wraps to 0 past 2π. `sineWavesAdvance` moves the shared waves.
2. `sceneLevelStep` runs the open animation (above).
3. `commandListUpdateModes` and `reticlesTick` update the command lists and the reticles.
4. `slotPulseUpdate(0)` advances the panel pulse and lays out the three party panels and the target panel in the ordinary layout.
5. `sceneSlotPairUpdate(0)` runs the turn order lane.
6. `boostGaugeAnimate` and `boostGaugeBarsUpdate` animate the boost gauge display and its bars.
7. `actionBannerFadeUpdate` updates the gauge menu ramp, `damageNumbersStep(1)` moves the damage number planes, `damageMarkerATick` and `damageMarkerBTick` move the damage markers and `hitReadoutUpdate` updates the digit readouts.
8. `unitMarkersStep` refreshes the voice slots, `sceneCellPlaneFollow` moves the cell marker, `analysisPanelStep` and `battleMessageStep` update the voice cursor and its text window, and `keyGuideUpdate` scrolls the key guide.
9. `helpLineSetText(commandListCurrentValue())` selects the help sheet of the current command and `helpLineUpdate` animates it.
10. `bannerSlideUpdate` slides the reward banner and `pointerRingStep` turns the voice bank ring.
11. `sceneCountersResetAndUpdatePacks` restarts the command list slide when a new list was armed.

`sceneDrawLayers` checks the draw mask first. While the mask word (offset 0xF6C of `BattleSpoils`, the symbol `sceneMaskBits`) is nonzero, the flag word at 0xF70 decides what is drawn. `sceneMaskSet` writes 0xFFFF or 0 to that mask, and `src/ov02/battleSoundNatives.c` and `src/ov02/batNativesActor.c` call it so that a battle script can hide the whole HUD during a scripted scene. The draw pass runs these steps.

1. `xglFontBindAtlas` starts a new font batch.
2. Flags 0x200, 0x400 and 0x800 are copied to the "shown" word of party panels 0, 1 and 2 through `slotSetWordA`, and flag 0x1000 to the shown word of the target panel.
3. Flag 0x8 runs `sceneDispatchGroupUpdate` (the turn order lane) and `wavePlaneDraw`.
4. Flag 0x20 draws the boost gauge display with `boostGaugeDraw`.
5. With flag 0x40 the reticles are drawn (`effectPoolPlanePass`) and the target panel too (`targetPanelDraw(0)`). Without it `reticlesClearActors` drops the reticle targets.
6. Flag 0x1 runs `commandListTickModeBOff`, which keeps the B command lists closed.
7. `hudSlotPanelsDraw(0)` draws the three party panels.
8. Flag 0x2000 draws the boost prompts with `boostPromptDraw`.
9. `breakGlowDraw(i)` draws the break glow for each of the four panels whose shown word is set.
10. With flag 0x2 the B command list is drawn (`commandListModeBDraw`) and the font queue is flushed with `hudSheetFrameDraw`. Otherwise flag 0x1 draws the cell marker (`sceneCellUpdateIfEnabled`).
11. Flag 0x4000 draws the gauge menu (`actionBannerDraw`).
12. Flag 0x100 draws the damage markers: `damageMarkerATexts`, `damageNumbersDraw` and `damageMarkerBTexts`.
13. `hitReadoutDraw` draws the digit readouts.
14. Flag 0x10 draws the queued text masked with 0xB at the font alpha of the open animation. Flag 0x80 draws it with the default mask.
15. The voice slots, the voice cursor and the voice bank are drawn, then `bannerDraw` draws the reward banner.
16. `sceneHookRunStep` clears the reticle tails for the next frame (`effectPoolClearTails`) and `xglFontFlush` sends the font queue.

The order matters. Party panels are drawn before the glow that surrounds them, the lists come after the panels so that they cover them, and the reward banner is drawn last so it slides over everything.

```mermaid
flowchart TD
    A["sceneDrawLayers"] --> M{"mask word<br/>nonzero?"}
    M -- no --> Z["nothing drawn"]
    M -- yes --> S["0x200/0x400/0x800/0x1000<br/>panel shown words"]
    S --> L["0x8: turn order lane<br/>and wave plane"]
    L --> B["0x20: boost gauges"]
    B --> R["0x40: reticles and target panel"]
    R --> P["hudSlotPanelsDraw(0)<br/>always"]
    P --> Q["0x2000: boost prompts"]
    Q --> G["break glow per shown panel"]
    G --> K["0x2: B command list<br/>else 0x1: cell marker"]
    K --> GM["0x4000: gauge menu"]
    GM --> D["0x100: damage markers"]
    D --> T["0x10 / 0x80: queued text"]
    T --> V["voice slots, banner,<br/>font flush"]
```

### The flag word

`OV02` drives the ordinary HUD almost only through the flag word at offset 0xF70 of `BattleSpoils`. Every bit has a setter of the form `f(bitOn)` in `src/main/hudScene.c`. The table names the part each bit controls.

| Bit | Setter | Callers in OV02 | Part |
|-----|--------|-----------------|------|
| 0x1 | `hudCommandMenuSetOpen` | `battleUnitVPadEnable` and `vpadDisableChannels` in `data_vpad.c` | The command menu of a unit is open: the B lists stay closed and the cell marker is drawn |
| 0x2 | `hudCommandListOpen` sets it, `hudCommandListClose` clears it | `battle_menu.c` | A B command list is open |
| 0x8 | `hudTurnLaneSetVisible` | `vpadSceneFlagsSet` and `vpadSceneFlagsClear` in `data_vpad.c` | The turn order lane |
| 0x10 | `hudFadingTextSetVisible` | `battleUnitVPadEnable` | Queued text at the open-animation alpha |
| 0x20 | `hudBoostGaugesSetVisible` | as 0x8 | The boost gauge display |
| 0x40 | `hudReticlesSetVisible` | `sceneEnableBlockFlags` and `sceneDisableBlockFlags` in `battle_unit_panel.c` | Reticles and the target panel. Clearing it also calls `reticleAssignActor(0)`, which drops every reticle target |
| 0x80 | `hudQueuedTextSetVisible` | `battleUnitVPadEnable` | Queued text at full alpha |
| 0x100 | `hudDamageMarkersSetVisible` | `battle_scene.c`, `actionSession.c` | Damage markers. Clearing it also calls `damageNumbersReset` |
| 0x200, 0x400, 0x800 | `hudPartyPanelSetVisible(1..3, on)`, or mode 4 for all three | `vpadPartyStatsUpdate` | Party panels 1, 2 and 3 |
| 0x1000 | `hudTargetPanelSetVisible` | `sceneEnableBlockFlags` | The target panel |
| 0x2000 | `hudBoostPromptsSetOpen` | `vpadActionEnable` while R1 or R2 is held | The boost prompts |
| 0x4000 | set at start | | The gauge menu |

`hudBoostPromptsSetOpen` also writes its argument to the head word of `gHudSceneStorage`, which the boost prompts read. `vpadSceneFlagsSet` and `vpadSceneFlagsClear` in `src/ov02/data_vpad.c` only switch the lane and the boost gauges on and off. `src/ov02/scene_load.c` calls the first one when the battle scene is ready.

The panels also carry per-panel highlight flags. `sceneIndexFlagSet(n)` sets the used flag of entry `n` of the turn order lane and `sceneRecordFlagSet(r)` sets the highlight of the fixed lane group `r`, and `sceneFlagsClearSlots` clears the 32 used flags and both highlights. `vpadUnitPanelHighlight` in `src/ov02/battle_unit_panel.c` uses them to mark the portrait of the unit under the cursor in the lane while it also points a reticle at the unit.

## The E.S. front end

### Starting it

`sceneEnter` is the E.S. counterpart of `sceneSystemsInit`. `src/ov02/robo_menu.c` calls it when an E.S. battle is entered, and `src/main/battleHudBench.c` reaches the same front end for its test screen. It runs these steps.

1. `commandListSystemInit` loads the HUD text table and resets both command lists. Two key guide words are cached: selector 8 with HUD text 42 and selector 4 with HUD text 40.
2. `slotSystemReset` clears the panels and `slotLayoutPlaceAll(1)` places them with the E.S. layout.
3. `esEnGaugeInit` prepares the plane ring of the E.S. menus, `reticlesInit` the reticles and `sceneStateBlockClear` the turn order lane.
4. The key guide is cleared and gets one entry, selector 4 with HUD text 40.
5. The help sheet, the damage number planes, damage marker table A, the digit readouts (`hitReadoutInit(1)`) and the caption block are reset, then the voice parts.
6. `bannerStateClear` and `bannerSetPhase(1)` reset the reward banner with phase 1.
7. The enable word of `gMainGlobals` becomes 0xFFFF, the flag word 0, and `sceneSharedModeSet(1)` selects the E.S. layout for the shared code.
8. The ring phase, the waves and the animation words of `gMainGlobals` are cleared, one `mainFrameUpdate` runs, and `gGameLoopCallbacks[0]` becomes `sceneDispatchFrame`.

The E.S. front end does not draw the boost gauges, the boost prompts or the cell marker, and it only uses damage marker table A.

### The words at gMainGlobals

The E.S. front end keeps its state in `MainGlobals`, a block at `gMainGlobals` (0x00609040) that other parts of the game share. Only the words from 0x5044 on belong to the HUD.

| Offset | Type | Name | Meaning |
|--------|------|------|---------|
| 0x5044 | s32 | `sequenceEnable` | The draw mask: nothing is drawn while it is 0. `sceneEnter` sets 0xFFFF |
| 0x5048 | s32 | `sequenceFlags` | The flag word of the E.S. HUD |
| 0x504C | s32 | `counterValue` | The number shown in the enemy counter box. This is the same word as `gPublishedCountStorage` (0x0060E08C), where `publishedCountSet` in `src/main/esEnGauge.c` stores the remaining enemy count |
| 0x5050 | f32 | `counterBoxX` | x of the enemy counter box |
| 0x5054 | f32 | `counterBoxY` | y of the enemy counter box |
| 0x5058 | s32 | `counterBoxFade` | Fade level of the counter box |
| 0x505C | s32 | `slideInActive` | The slide-in runs while this is set |
| 0x5060 | s32 | `slideInDone` | Set to 1 when the slide-in is done |
| 0x5064 | s32 | `running` | The command list slide runs while this is set |
| 0x5068 | s32 | `listSlideResult` | Result of the command list slide |
| 0x506C | s32 | `slideInFrames` | The slide-in counter |
| 0x5070 | s32 | `listSlideFrames` | The command list slide counter, up to 100 |
| 0x5074 | s32 | `textAlpha` | Alpha of the text drawn under flag 0x40 |

### One frame of the E.S. HUD

`mainFrameUpdate` keeps its own phase `gEsEnGaugePhase`, which advances 0.2 per frame and wraps at 2π, and then runs `sineWavesAdvance`, `counterBoxFrameUpdate`, `commandListUpdateModes`, `reticlesTick`, `slotPulseUpdate(1)`, `esEnGaugeUpdateSpans`, `sceneSlotPairUpdate(1)`, `helpLineSetText(commandListCurrentValue())`, `helpLineUpdate`, `damageNumbersStep(0)`, `damageMarkerATick`, `hitReadoutUpdate`, the voice updates, `actionBannerFadeUpdate`, `keyGuideUpdate`, `bannerSlideUpdate` and `pointerRingStep`.

`counterBoxFrameUpdate` is the slide-in of the E.S. layout. While `slideInActive` is set, `slideInFrames` counts frames. The panels slide with `slotLayoutUpdate(slideInFrames, 1)`, the command list origin slides from the right to `gLayoutPointTable[0]` by 10 pixels per frame after a delay of 6 frames, and the counter box slides to `gLayoutPointTable[28..29]`. Three fades follow the same counter with delays of 4 and 6 frames and the scale 19.166666. When all three reach 128, `slideInActive` is cleared and `slideInDone` becomes 1. `counterBoxReset` puts the box back at its home position, and `mainSequenceStart` sets `running` and flag 0x1 when an E.S. turn begins (`roboActorStartEntry` in `src/ov02/robo_menu.c`).

`sceneDispatchFrame` is the draw pass. It does nothing while `sequenceEnable` is 0. Otherwise it runs these steps.

1. Flags 0x200, 0x400, 0x800 and 0x1000 set the shown words of panels 0 to 3.
2. Flag 0x20 runs the turn order lane (`sceneDispatchGroupUpdate`).
3. Flag 0x8 draws the enemy counter box (`layoutDrawCounterBox`).
4. Flag 0x10 draws the reticles, otherwise their targets are dropped.
5. Flag 0x2 draws the plane ring cursor of the E.S. menus (`esEnGaugeDraw`).
6. Flag 0x1 ticks the B command list (`commandListTickModeBOff` and `commandListTickModeB`).
7. `hudSlotPanelsDraw(1)`, `targetPanelDraw(1)` and `actionBannerDraw` always run.
8. Flag 0x40 draws the queued text masked with 0xB at `textAlpha`, flag 0x80 with the default mask.
9. Flag 0x100 draws damage marker table A and the damage number planes.
10. `hitReadoutDraw` and `unitMarkersDraw` run.
11. Flag 0x2000 draws the caption box (`layoutDrawCaptionBox`).
12. The voice parts, the reward banner, `effectPoolTailsClearAll` and `xglFontFlush` end the frame.

The E.S. flags are set from `OV02` through `esHudSetCommandListLayer`, `esHudSetCounterBoxLayer`, `esHudSetUnitPanelLayer` and their siblings in `src/main/esEnGauge.c`. They mean other things than the bits of the ordinary flag word, so the two words must not be read with the same table.

| Bit | Part of the E.S. HUD |
|-----|----------------------|
| 0x1 | The B command list ticks |
| 0x2 | The plane ring cursor |
| 0x8 | The enemy counter box |
| 0x10 | Reticles |
| 0x20 | The turn order lane |
| 0x40 | Queued text at `textAlpha` |
| 0x80 | Queued text at full alpha |
| 0x100 | Damage markers |
| 0x200, 0x400, 0x800 | Panels 1, 2 and 3 |
| 0x1000 | The target panel |
| 0x2000 | The caption box |

The sequence diagram shows how an E.S. turn feeds the HUD.

```mermaid
sequenceDiagram
    participant RM as robo_menu.c (OV02)
    participant MS as hudSequence.c
    participant SS as hudPanels.c
    participant GL as game loop
    RM->>MS: sceneEnter()
    MS->>GL: gGameLoopCallbacks[0] = sceneDispatchFrame
    RM->>MS: sceneSlotRecordApply(1..3, 5, snapshot)
    MS->>SS: slotSetWordB, slotSetPairA, slotSetPairB ...
    RM->>MS: mainSequenceStart()
    loop every frame
        RM->>MS: mainFrameUpdate()
        MS->>SS: slotPulseUpdate(1), sceneSlotPairUpdate(1)
        GL->>MS: sceneDispatchFrame()
        MS->>SS: hudSlotPanelsDraw(1), targetPanelDraw(1)
    end
```

### The command list wrappers of the E.S. menus

`src/main/hudSequence.c` also holds the functions that `src/ov02/robo_menu.c` uses to fill and steer the command lists. `packAppendCallsModeA` and `packAppendCallsModeB` append entries to the A and B lists. `packSetModeAndArm(packMode)` maps the E.S. list kinds to the layout modes of the B list (1 to 1, 2 to 2, 3 to 7, 4 to 1, 5 to 8, 6 to 9, 7 to 10, anything else to 0), stores the mode with `njPlanePendingSet` and arms the B list. `mainActorPrepare` clears the strings of the plane ring and arms the A list. `packDispatchUpdate(step)` passes one step to the current list: 1 `commandListUpdateByState`, 2 `commandListCheckCurrentEntry`, 3 `commandListUpdateModeB`, 4 `commandListRefreshModeB`, 5 `commandListFinishCurrent`, 6 `commandListFlushCurrent`. `mainSelectEntry` hands a table of entry states to `esChoicePanelBind`.

The remaining wrappers have names that hide what they do. `targetPanelInfoLevelSet` calls `targetPanelSetInfoLevel`, which sets the display mode of the target panel. `partyPanelsSetDisplayMode` calls `slotSetDisplayModeAll`, which sets the display mode of the three party panels, and `src/ov02/robo_menu.c` sets it while the pad buttons with mask 4 or 1 are held. `mainTickSubsystemC`, `mainStepPackCurrent` and `mainReadPackCurrentField` call `commandListTickStateA`, `commandListStepCurrent` and `commandListGetCurrentField`. `mainClearPackStates`, `mainClearPackStateA` and `mainClearPackStateB` close the lists. `mainGetStatusA` and `mainGetStatusB` return the first words of `sSequenceStatusWordsA` and `sSequenceGateWordsB`, and `mainCallbackHookClear` sets `gGameLoopCallbacks[0]` to 0.

## The HUD text table

All fixed words of the HUD come from one small table. `hudTextLoad` in `src/main/hudBanner.c` loads it once per front end: it clears an `XcLoadCommand`, sets the resource key 0x09000005 and the buffer `gHudTextTable` (1024 bytes), starts `xcLoadFile` and waits with `xglCdWaitQueueDrain` until the read has landed. The loading path and the resource keys are described in [Files and resources](../architecture/files-and-resources.md).

`hudTextLookup(key)` returns the text for a key. It reads word 1 of the table, which is the offset of a subtable, and resolves the key in that subtable with `tableResolveEntry`. The result is a pointer into the table, ready for the font functions. The table is shared with other screens, and the keys found in the source are these.

| Keys | Used by | Use |
|------|---------|-----|
| 0, 1 | `hudSlotPanelsDraw`, `src/main/hudBarsAndBanner.c`, `src/main/battleHudWidgets.c` | The two labels drawn beside the HP and EP digits |
| 3 to 13 | the B command lists | Column headers of the list layouts |
| 4, 7, 11, 12, 16 | `src/main/selectPanel.c` | Texts of the settings panel |
| 14, 15, 50 | `src/main/digitReadout.c` | Texts of the digit readouts |
| 0x11 to 0x1F | `hudLabelDraw` in `src/main/battleHudWidgets.c` | The coloured words of the damage markers (kinds 1 to 15) |
| 40, 41, 42 | `sceneSystemsInit`, `sceneEnter` | Key guide texts (0x28 and 0x29 are 40 and 41) |
| 49 | `layoutDrawCaptionBox` | The text of the E.S. caption box |

The functions of `src/main/hudBanner.c` that carry the name "scene link" are mostly about the start bonus banner. The text table only shares the file with it.

## The party panels

### What a panel shows

The ordinary battle shows up to three party panels, stacked in the lower right part of the screen at x 248 and y 341, 366 and 391. Each panel shows the character's name, an HP gauge with the HP number, an EP gauge with the EP number and the break gauge, plus two small status icons. Holding L1 or L2 slides the gauges a little to the right and fades them, and a line of status names fades in instead. A panel lights up when it belongs to the unit whose turn it is, and it lights up blue when a reticle points at that unit.

The E.S. battle shows the same three panels in a second layout, with x 220 instead of 248. The E.S. panel shows HP and EN (the energy of an E.S., kept in the fields that hold the EP of a character) and replaces the break gauge with the Anima gauge of the E.S. Points are counted in hundreds: the number of full hundreds is shown as a level digit and as one of three level icons, and the rest of the current hundred is a short bar. When the E.S. has an active mode, a mode icon replaces the level icons.

### The SlotRecord

The three party panels are `gLayoutSlotRecords[3]` at 0x005C25C0, and the target panel `gTargetPanel` follows at 0x005C4C90. All four are `SlotRecord` records of 0xCF0 bytes. The source gives the same record several partial views (`SlotRecord`, `SlotRecordDraw`, `SlotRecordSecond`, `SlotRecordFourth`), each with its own field names. The table merges them.

| Offset | Type | Name | Meaning |
|--------|------|------|---------|
| 0x000 | f32 | `x` | Panel x, set by the layout |
| 0x004 | f32 | `y` | Panel y |
| 0x008 | s32 | `pairFirst` | The name: a message pointer of the unit. The panel is skipped while it is 0 |
| 0x00C | s32 | `pairSecond` | Not read by the draw code |
| 0x010 | njString | `text` | The name string |
| 0x124 | s32 | `linkedIndex` | The lookup key of the unit (ordinary battle) or its battle key (E.S. battle) |
| 0x128 | s32 | `pairAFirst` | HP |
| 0x12C | s32 | `pairASecond` | Maximum HP |
| 0x130 | s32 | `pairCFirst` | EP |
| 0x134 | s32 | `pairCSecond` | Maximum EP |
| 0x138 | s32 | `pairBFirst` | Break gauge (ordinary battle) or E.S. points |
| 0x13C | s32 | `pairBSecond` | Break maximum or the E.S. mode cost |
| 0x140 | s32 | `stage`, `barCount` | E.S. only: `pairBFirst / 100` |
| 0x144 | s32 | `stepStart`, `barDecay` | E.S. only: the active mode of the E.S. |
| 0x148 | s32 | `stepEnd`, `barMax` | E.S. only: `pairBSecond / 100` |
| 0x14C | s32 | word D | E.S. only: the active flag of the actor, not read by the draw code |
| 0x150 | f32[2] | `homePos` | Home position of the back plate |
| 0x170 | f32[2] | `labelPos` | Position of HUD text 0 |
| 0x180 | f32[2] | `anchorPos` | Position of HUD text 1 and the anchor of the E.S. ring |
| 0x190 | f32[2] | `counterPos` | Position of the HP digits |
| 0x1A0 | f32[2] | `numberPos` | Position of the EP digits or the E.S. level digit |
| 0x1B0 | plane x 10 | `planes`, `sprite` | Ten planes of 0xC0 bytes (plane and matrix): E.S. icons and the points bar |
| 0x930 | plane | `plane_a` | First status icon (glyph 124) |
| 0x9F0 | plane | `plane_b` | Second status icon (glyph 125) |
| 0xAB8 | draw entry | `label` | HP gauge |
| 0xAD4 | draw entry | `pairLabel`, `labelB` | EP gauge |
| 0xAF0 | draw entry | `gaugeLabel`, `labelC` | Break gauge |
| 0xB10 | njString | `string` | The status name line |
| 0xC10 | pointer x 40 | `effects`, `list` | The status names collected this frame |
| 0xCB0 | s32 | `labelShown`, `gaugesShown` | Shown word, written by `slotSetWordA` from the flag word |
| 0xCB8 | s32 | `maskA` | Status row 1 bits (24 are read) |
| 0xCBC | s32 | `prevMaskA` | Last frame's `maskA` |
| 0xCC0 | s32 | `maskB` | Status row 0 bits (16 are read) |
| 0xCC4 | s32 | `prevMaskB` | Last frame's `maskB` |
| 0xCC8 | s32 | word H | The stat word at offset 0x24 of the unit's stats, not read by the draw code |
| 0xCCE | s16 | `level` | Fade of the panel, clamped to 0..128 |
| 0xCDC | s16 | `draw_count` | Fade of the gauges while L1 or L2 is held |
| 0xCDE | s16 | `stringAlpha` | Fade of the status line |
| 0xCE0 | s8 | `displayMode` | 1 while L1 or L2 is held (party panels), the information level (target panel) |
| 0xCE1 | s8 | `shownMode` | The display mode of the last frame |
| 0xCE2 | u8[5] | `styleBytes` | Five resistance bytes, stored in the order 0, 1, 3, 2, 4 by `slotSetStyleBytes` |
| 0xCE7 | s8 | `resetByteA` | Index of the status name shown now |
| 0xCE8 | s8 | `resetByteB` | Number of status names less one |
| 0xCE9 | s8 | `slideStep` | The slide of the gauges, 0 to 4 |
| 0xCEA | s8 | `slideTimer` | Frame counter of the status line, 0 to 30 |

### How OV02 fills the panels

`OV02` fills the panels with a snapshot every frame. In the ordinary battle `vpadPartyStatsUpdate` in `src/ov02/data_vpad.c` walks the party table. For each unit it fills a `VPadStatSnapshot` with `vpadStatSnapshotFill`, sets the panel flag through `hudPartyPanelSetVisible(i + 1, 1)` and hands the snapshot to `sceneSlotParamApply(i + 1, ...)`. A missing unit, or one with targeting flag 0x4000, only clears its panel flag. At the end, `sceneCellBytesSet` sets the display mode of all three panels to 1 while L1 or L2 is held and to 0 otherwise. `vpadTargetStatsUpdate` does the same for the picked target with slot 5, which is the target panel, and sets the target panel's display mode with `sceneDataByteSet(vpadInfoLevelGet())`.

`sceneSlotParamApply(slot, snapshot)` spreads the snapshot over the panel through the setters of `src/main/hudPanels.c`. Slots 1, 2 and 3 are the party panels 0, 1 and 2, and slot 5 is the target panel. Slots 6 to 9 go to the four draw objects of the gauge menu instead (`reservePanelSetName`, `reservePanelSetHp`, `reservePanelSetEp` and `reservePanelSetBreak`). Each setter writes a party panel for index 0..2 and the target panel for any other index.

| Snapshot field | Setter | Panel field |
|----------------|--------|-------------|
| `name` | `slotSetWordB` | 0x008 |
| `hp`, `maxHp` | `slotSetPairA` | 0x128, 0x12C |
| `ep`, `maxEp` | `slotSetCounterPairs` | 0x130, 0x134 |
| `breakAmount`, `maxBreak` | `slotSetPairB` | 0x138, 0x13C |
| `lookupKey` | `slotSetWordE` | 0x124 |
| `rowMask1` | `slotSetWordMaskedF` | 0xCB8, with bits 20 to 23 cleared |
| `rowMask0` | `slotSetWordG` | 0xCC0 |
| resistance bytes | `slotSetStyleBytes` | 0xCE2 |
| `field20` (stats word 0x24) | `slotSetWordH` | 0xCC8 |

In the E.S. battle `publishEntryRecords` in `src/ov02/robo_menu.c` fills a `UnitSnapshot` for each of the four E.S. with `battleUnitSnapshotFill` and hands it to `sceneSlotRecordApply(record, ...)`, which uses the same setters with a different field order. The E.S. snapshot puts the current points and the cost of the current mode in pair B, the active mode in word C (0x144), the battle key in word E and the active flag in word D. `publishEntryRecord` publishes one E.S. as the target panel with record 5. Both apply functions return without doing anything for any other record number, and `sceneSlotRecordApply` returns 1 when it wrote a panel and 0 otherwise.

The diagram shows the path of one HP value from the battle unit to the screen.

```mermaid
flowchart LR
    U["BattleUnit stats<br/>hp, maxHp"] --> F["vpadStatSnapshotFill<br/>(data_vpad.c)"]
    F --> S["VPadStatSnapshot<br/>gVPadPartyStats"]
    S --> A["sceneSlotParamApply(i + 1)"]
    A --> P["slotSetPairA(i)"]
    P --> R["gLayoutSlotRecords[i]<br/>0x128, 0x12C"]
    R --> UP["hudSlotSecondUpdate<br/>HP gauge scale 65"]
    R --> DR["hudSlotPanelsDraw<br/>HP digits size 15"]
```

### Layout tables

Two tables of 24 integers in `src/main/hudPanels.c` hold the panel layout. `gSlotLayoutTableA` (0x004025C0) is the ordinary layout and `gSlotLayoutTableB` (0x00402620) the E.S. layout. The first six values are the home positions of the three panels. The rest are offsets from a panel's position.

| Index | Table A | Table B | Use in table A (`hudSlotSecondUpdate`) | Use in table B (`hudSlotFourthUpdate`) |
|-------|---------|---------|--------------------------|----------------------------|
| 0, 1 | 248, 341 | 220, 341 | Panel 1 position | Panel 1 position |
| 2, 3 | 248, 366 | 220, 366 | Panel 2 position | Panel 2 position |
| 4, 5 | 248, 391 | 220, 391 | Panel 3 position | Panel 3 position |
| 6, 7 | 109, 3 | 121, 3 | HUD text 0 | HUD text 0 |
| 8, 9 | 108, 13 | 120, 13 | HP gauge, status line | HP gauge, status line |
| 10, 11 | 180, 3 | 201, 4 | HUD text 1 | Anchor of the E.S. icons and rings |
| 12, 13 | 179, 13 | 112, 0 | EP gauge | Name string x (`slotSetPosition`) |
| 14, 15 | 48, 13 | 272, 11 | Break gauge (`slotSetHomePosition`) | Status icons, the second 11 lower |
| 16, 17 | 100, 0 | 193, 0 | Name string x, one pixel above the panel | HP digits |
| 18, 19 | 240, 11 | 252, 3 | Status icons, the second 11 lower | E.S. level digit |
| 20, 21 | 172, 0 | 225, 5 | HP digits | The pulsing plane while a mode is active |
| 22, 23 | 232, 0 | 208, 2 | EP digits | The mode icon while a mode is active |

The back plate of a panel has the size `512 - x` by 21, so it always reaches the right edge of the screen. Its home position comes from `slotSetHomePosition`, which the ordinary layout uses, while the E.S. layout uses `slotSetPosition`. `slotLayoutPlaceAll(layoutMode)` places the three panels at their home positions at once, and `slotLayoutUpdate(t, useSecondTable)` places them during the open animation with the formulas of [The open animation](#the-open-animation).

### Updating a panel

`slotPulseUpdate(mode)` runs once per frame. It advances `gPulsePhase` by π/16 and wraps it at 2π, and derives `gPlaneLevel = (sin + 1) * 16` and `gPulseScale = sin + 1`. Then it updates the three party panels with `hudSlotSecondUpdate` in mode 0 or `hudSlotFourthUpdate` in mode 1, and the target panel with `targetPanelUpdate`.

`hudSlotSecondUpdate` updates an ordinary panel in these steps.

1. When the display mode turns on, the slide and the status line restart. When it turns off while the status line was shown, the status timer is set to 3 so that the line fades out over three frames.
2. When either status mask changed since the last frame, the status line restarts at its first name.
3. While the display mode is on, `slideStep` rises to 4 and `slideTimer` counts frames. At frame 31 the line moves to the next status name, wrapping to the first, or stays at 30 when there is only one name. While the display mode is off, both count down to 0.
4. The gauges, the HUD texts and the status icons are placed at the table offsets plus `slideStep * 6` pixels.
5. The status names are collected: one name per set bit of `maskA` (bits 0 to 23) through `battlePairEntryTextGet(1, bit, 0)`, then one per set bit of `maskB` (bits 0 to 15) through `battlePairEntryTextGet(0, bit, 0)`. With no status and HP above 0 the line shows message 65. With HP at 0 it shows message 104. Message numbers refer to `stringTableGet`.
6. The first status icon pulses (`64 + sineWaveFastGet() * 2`) while `maskA` has any bit, and the second while `maskB` has any bit.
7. While the shown word is set, the three gauges get their lengths: HP over 65 pixels, EP over 54 pixels and break over 54 pixels. A nonzero value is never shorter than 1 pixel.
8. The fades follow: the gauges at `128 - slideStep * 42`, the status line at `slideTimer * 42`, the break gauge and the name at the panel level.

`hudSlotFourthUpdate` is the E.S. version. It first sets `stage = pairBFirst / 100` and `stepEnd = pairBSecond / 100`, then runs the same slide and status steps with the offsets of table B. Its HP gauge is 78 pixels long and its EP gauge 54. The points bar is plane 1 of the panel: it shows `pairBFirst % 100` over 47 pixels, or a full bar when the level count has reached its maximum, at level 96 and 15 pixels high. The second status icon of the E.S. panel pulses only when `maskB` has a bit other than bit 0. While a mode is active, the level count is lowered by the mode number, the mode icon is placed at table B index 22, and plane 1 becomes a pulsing square of `24 + 4 * gPulseScale` pixels in (95, 255, 227) at table B index 20.

The state diagram shows the status line of one panel.

```mermaid
stateDiagram-v2
    [*] --> Hidden
    Hidden --> Showing: L1 or L2 held<br/>displayMode 1
    Showing --> Showing: slideTimer + 1 each frame
    Showing --> NextName: slideTimer reaches 31<br/>and more than one name
    NextName --> Showing: resetByteA + 1, wraps to 0<br/>slideTimer 0
    Showing --> Restart: maskA or maskB changed
    Restart --> Showing: resetByteA 0
    Showing --> Fading: buttons released<br/>slideTimer set to 3
    Fading --> Hidden: slideTimer reaches 0
```

### Drawing the panels

`hudSlotPanelsDraw(mode)` draws the three panels. It saves the font colour index and state mask, sets the colour index 0xFFFF01, and restores both at the end. A panel with no name (word 0x008 at 0) is skipped. For each other panel it runs these steps.

1. The back plate is a textured rectangle of `512 - x` by 21 pixels at the panel's home position, at the panel level capped to 64.
2. The panel whose index equals `gSelectedSlot[0]` is the selected panel. Its plate is tinted (95, 255, 227) and pulses at `sineWaveFastGet() + 42`, and its name is tinted `0x80767B5D`. The other plates are black and their names grey (`0x80626262`).
3. While reticle 0 is active and the target panel holds a party key (word E below 18, the party keys), the plate is lit blue (95, 128, 255) with the pulse. When reticle 1 is active too, every plate is lit, otherwise only the plate whose `linkedIndex` equals the target's key. This is how a healing or support command shows the party member it will reach.
4. The gauges are drawn with `hudGaugeBarDraw`: in mode 0 the break gauge, then HP and EP, in mode 1 only HP.
5. HUD text 0 is drawn in colour `0x545934` at the label position and, in mode 0, HUD text 1 in `0x562E2D` at the anchor position, both at size 13.
6. The HP number is drawn at size 15. Its colour is `0x000080` (red) at 0 HP, `0x146771` when HP is a quarter of the maximum or less, and white otherwise.
7. Mode 0 draws the EP number in white. Mode 1 draws the E.S. block instead (below).
8. The name string is set to the unit's message and drawn, the status line is drawn, and the two status icons are drawn as glyphs 124 and 125.

The E.S. block of step 7 depends on the active mode at 0x144. When it is nonzero and HP is above 0, the panel shows glyph 36 and the mode icon glyph `128 + mode - 1` (clamped to 128..130), and `slotDrawPlanes` puts a pulsing ring of eight glyphs 0x89 around the anchor (offset 30, 5) at the level `gPlaneLevel`. Otherwise the panel shows glyph 32 and level icons. When the level count has reached its maximum (`stage` equal to `stepEnd` and above 0), `hudSlotThirdDrawRing` adds a ring of eight copies of the current level icon (glyph `33 + stage - 1`) around the anchor, pulsing with `sineWaveMidGet`. The level number is drawn in colour `0xCC728E`.

| `stage` | `stepEnd` | Icons drawn |
|---------|-----------|-------------|
| 0 | any | glyph 33 |
| 1 | 1 | glyph 33 |
| 1 | other | glyph 33 behind, glyph 34 in front |
| 2 | 2 | glyph 34 |
| 2 | other | glyph 34 behind, glyph 35 in front |

The selected panel is set by the turn order lane. `sceneSlotPairUpdate` looks up the unit at the window cursor of the lane, compares its key with `slotGetWordE` of the three panels, and passes the matching index to `slotSelectCurrent`, or 4 when no panel matches. When the selection changes it also clears damage marker table A with `damageMarkerAClear` and the four fade words of the A command list with `stateTailClear`.

### The break glow

`breakGlowDraw(i)` draws a glow around the break gauge of panel `i` when the gauge is nearly full. The ordinary draw pass calls it for every panel whose shown word is set, panels 0 to 2 and the target panel 3. The glow is eight planes of mode 0x20 placed around one point, four at distance 2 on the axes and four at distance 1 on the diagonals. The point is the anchor of the panel plus (48, 13) for a party panel and minus (30, 40) for the target panel. The planes have the origin 54 by 8 (party) or 60 by 8 (target), and the level `(sin(gHudTimer) + 2) * 4` makes them breathe between 4 and 12.

| Break gauge | Glow |
|-------------|------|
| equal to its maximum | red (128, 0, 0) |
| at least 80 % of the maximum | grey (64, 64, 64) |
| below 80 % | none |

The target panel only glows at display mode 2 or more, so an enemy's break gauge shows its warning only when the party has enough information about it. The file of the glow, `src/main/turnOrderEntry.c`, also holds the entry points of the turn order lane (see [The turn order lane](#the-turn-order-lane)).

## The target panel

### What it shows

The fourth `SlotRecord`, `gTargetPanel` at 0x005C4C90, is the panel of the current target. It floats over the target unit instead of sitting at a fixed place. Its name appears on a plate 70 pixels above the unit's projected point. Depending on how much the party knows about the unit it adds an HP gauge and a break gauge over the unit, and below the unit a status line and five resistance cells. The name "fallback" in the source only refers to the way the setters treat it: every panel setter writes a party panel for index 0..2 and falls back to this record for any other index.

`OV02` fills it with `sceneSlotParamApply(5, ...)` in the ordinary battle and `sceneSlotRecordApply(5, ...)` in the E.S. battle. Its display mode at 0xCE0 is the information level. In the ordinary battle `vpadTargetStatsUpdate` sets it from `vpadInfoLevelGet` in `src/ov02/data_vpad.c`: 0 while the current advance entry has flag 0x88, otherwise 2, or 3 when a party member has the bonus of kind 0xB at level 2 (checked with `unitPoolBonusGet`). The E.S. battle sets it with `targetPanelInfoLevelSet`, which `actorSetOwnerMode` in `src/ov02/robo_menu.c` calls with 3 when the same kind of bonus is present and 2 otherwise.

| Display mode | What the target panel adds |
|--------------|----------------------------|
| 0 | Five frame pieces only |
| 1 | The name plate, the name and two marks beside it |
| 2 | HP gauge and break gauge (E.S. battle: HP gauge only), and the break glow |
| 3 | The status line in a dark box, and the five resistance cells |

### Placing it

The target panel follows reticle 0. Each frame the reticle projects its unit (see [Target reticles](#target-reticles)), and when the reticle has a fresh point it calls `targetPanelLayout(x, y)` with the screen position. That function places the panel in these steps.

1. The panel position becomes (x, y), and the panel is marked on screen when the point lies inside 0..512 by 0..448.
2. The home position, where the cells sit, is 34 pixels below the point. When that is lower than y 258, the home moves to the side instead: 100 pixels right and 32 up, or 100 pixels left when the right side would pass x 390.
3. The home x is kept between 72 and 440.
4. The name string gets the zoom 14 by 14 and the tint `0x80626262`, and its width is measured with `njStringLayoutAll`.
5. The bubble is centred on x at `y + gFallbackBubbleOffsets[1]`, which is 70 pixels above the point. A bubble that would pass the left edge starts at x 10, and one that would pass the right edge ends at x 492.
6. The five cell planes are placed 24 pixels apart from `home_x - 62`.

`targetPanelUpdate(compact)` animates the panel every frame. Its HP and EP gauges are 60 pixels wide at `(x - 30, y - 50)`, or `(x - 30, y - 45)` in the compact E.S. form, and its break gauge sits at `(x - 30, y - 40)` in the ordinary form only. At display mode 3 the status line runs the same 30-frame cycle as a party panel and slides in from the right by `(3 - step) * 6` pixels at `home_y + 46`. The two side pieces of the bubble fade in over six frames with alpha `frame * 16` and close in from 6 pixels outside. The five cell planes get level 96 at display mode 3 and 0 below it. A frame counter at `modeTimer` counts to 100 while the display mode is below 2, and `targetPanelReset` restarts the panel whenever reticle 0 moves to another unit.

### Drawing it

`targetPanelDraw(mode)` draws nothing, and clears the target panel's shown word, unless reticle 0 has a unit and is active, projected and fresh. It also needs the shown word (flag 0x1000) and the on-screen word at 0xCB4. Then it draws:

1. at display mode 2 or more, the HP gauge and (ordinary form) the break gauge,
2. five frame pieces, glyph 0x7A,
3. five cells 24 pixels apart from `home_x - 62`: atlas cell `i` of the font for `i` 0 to 4, and below it glyph `117 + shade` when the cell's resistance byte is nonzero, all at the cell's level (96 at display mode 3, 0 below it, so the cells are only seen at mode 3),
4. at display mode 3, a dark box of four gradient rectangles 22 pixels high behind the status line string at 0xB10, at most at alpha 64,
5. above display mode 0, the name plate (four rectangles in `0x40000000`, dark at half alpha, fading at both ends), the name string and two glyphs 0x7B.

The five cells take their shade from the five resistance bytes at 0xCE2, which `OV02` fills from `stats->resist[0..4]`. The first byte becomes 2 when the unit has stat bit 0x1000 in row 1 (`calcStatGet(unit, 1, 0x1000)`). The cells are the element icons of the target, one per element, the same atlas cells 0 to 4 that the nj strings draw as attribute icons. The shade is the resistance code that `calcElementResist` returns for an attack of that element and that `calcDmg` (`src/ov02/calc_hit.c`) applies: 1 halves the damage, 2 makes it 0, 3 turns it negative so that the target absorbs it, and 4 multiplies it by 1.5. The mark under the cell is glyph 117 plus the code, and a 0 draws no mark. Stat bit 0x1000 therefore makes the first element Null.

## Target reticles

### The effect pool

The spinning target markers are eight effect records of 0xE40 bytes at `gEffectPool` (0x005E2590). The array is defined in `src/main/selectPanel.c`, but every function that uses it is in `src/main/hudPanels.c`. Each record holds one reticle: the actor it points at, a projected point, fourteen plane cells and two rotation matrices.

| Offset | Type | Name | Meaning |
|--------|------|------|---------|
| 0x000 | s32 | `headWordA`, `curHead` | The actor the reticle points at |
| 0x004 | s32 | `headWordB`, `prevHead` | The actor of the last frame |
| 0x010 | Vector4 | `viewVector` | The world point of the actor, w holding the last screen y |
| 0x020 | s32 | `resetWord` | Cleared when the reticle is idle |
| 0x024 | s32 | `tailWordA`, `refreshFlag` | Active this frame |
| 0x028 | s32 | `tailWordC`, `projected` | Projected this frame |
| 0x02C | s32 | `tailWordD`, `changed` | The point was refreshed this frame. `reticleSetActor` also sets it when another reticle already has the actor |
| 0x030 | s32 | `tailWordB`, `mode` | The colour set, 0 to 2 |
| 0x034 | s32 | `stateWord`, `counter` | Frames since the reticle took its actor, up to 30 |
| 0x040 | f32 x 64 | corners | Sixteen corner pairs at ±39.5 and ±0.5 |
| 0x140 | plane x 4 | | Four corner pieces, 40 by 40, flip modes 0, 4, 8, 12 |
| 0x440 | plane x 6 | | The rotating ring pieces |
| 0x8C0 | plane x 4 | | Cross lines: 68 by 2, 2 by 68, 12 by 2, 2 by 14 |
| 0xBC0 | Vector4 x 16 | | Ring A corners, turned each frame |
| 0xCC0 | Vector4 x 16 | | Ring B corners |
| 0xDC0 | Matrix4 | | Rotation of ring A |
| 0xE00 | Matrix4 | | Rotation of ring B |

### Pointing a reticle

`OV02` points reticles through `reticlePoint(actor, colour)` in `src/main/boostGauge.c` and its twin `esReticlePoint` in `src/main/esEnGauge.c`. Both call `reticleSetColourSet(colour)`, which writes the colour set of all eight records, then `reticleAssignActor(actor)`, which hands the actor to the reticles.
`reticleAssignActor(actor)` walks the eight records. With actor 0 it clears the active word of every record. Otherwise it offers the actor to each idle record through `reticleSetActor`, which works like this.

1. With value 0 the record becomes idle and nothing else happens.
2. If another active record already points at this actor, the record only sets its word 0x2C and stays idle. So the first idle record takes the actor and the others pass.
3. Otherwise the record takes the actor. When the actor differs from last frame's, its point and counter are cleared so that the reticle starts its fade-in again. The record becomes active.

The active word is cleared at the end of every frame by `sceneHookRunStep` (`effectPoolClearTails`) in the ordinary front end and by `effectPoolTailsClearAll` in the E.S. front end. A reticle therefore only stays up while `OV02` keeps pointing it, frame after frame. Clearing flag 0x40 also calls `reticleAssignActor(0)`.

| Caller | Colour set | Situation |
|--------|------------|-----------|
| `vpadUnitPanelHighlight` (`battle_unit_panel.c`) | 2 for a party unit, 0 for an enemy | The unit under the target cursor |
| `sceneActorResetFlags` (`battle_unit_panel.c`) | 1 | A single unit without panel highlight |
| `actorSetOwnerMode` (`robo_menu.c`) | the owner mode | The E.S. under the cursor |

The flowchart shows how one call reaches a record.

```mermaid
flowchart TD
    C["reticlePoint(actor, colour)"] --> T["reticleSetColourSet(colour)<br/>all 8 records: mode = colour"]
    T --> M["reticleAssignActor(actor)"]
    M --> Z{"actor == 0?"}
    Z -- yes --> OFF["every record: active = 0"]
    Z -- no --> LOOP["for each idle record:<br/>reticleSetActor(record, actor)"]
    LOOP --> H{"another active record<br/>has this actor?"}
    H -- yes --> PASS["word 0x2C = 1<br/>record stays idle"]
    H -- no --> TAKE["curHead = actor<br/>active = 1"]
    TAKE --> NEW{"actor changed?"}
    NEW -- yes --> CLR["clear point and counter<br/>(fade-in restarts)"]
```

### Animating and drawing

`reticlesTick` runs once per frame. It turns angle B up and angle A down by 3 degrees (0.05235988 radians), each wrapped to 0..2π. Each active record with an actor runs `reticleUpdate`, and every other record has its word 0x20 cleared. `reticleUpdate` then works through these steps.

1. The counter rises to 30. The fade of the inner pieces is `counter * 8 - 120`, clamped to 0..128, so the inner pieces appear after 15 frames and are full after 31.
2. When the actor changed since last frame, `targetPanelReset` restarts the target panel.
3. When the reticle is active and keeps its actor, or had none, the point is refreshed with `xenoActorJointPointTransform` and the record is marked fresh. That function takes joint 1 of the actor with `xenoActorTransformJointPoint`. In its first form it keeps the actor's x and z and the joint's y, and replaces the stored point only when the new screen y differs from the stored one by more than 30 pixels, so the reticle does not shake with small movements. In its second form it copies the joint point as it is. The form is chosen by the first byte of the target panel's HP word.
4. The point is projected with the active camera.
5. The sixteen corner vectors of each ring are copied from the template corners, multiplied by the ring's rotation (a unit matrix turned about z by angle A or B with `xglMatrixRotZ`, applied with `xglVectorMulMat`) and moved to the projected point. Ring A turns one way and ring B the other.
6. Six ring planes take the turned corners as their matrices, the four cross lines are centred on the point, and the four corner pieces are placed at the point plus their offsets.
7. The colour set gives the tints (below). Two ring planes use the fade of step 1 as alpha.
8. The record is marked projected. When the point was refreshed, `targetPanelLayout` moves the target panel to it.

| Colour set | Ring and corners | Cross, long lines | Cross, short lines |
|------------|------------------|-------------------|--------------------|
| 0 | `0x73A3BF1F` | `0x1AE3FF5F` | `0x33E3FF5F` |
| 1 | `0x731FA3BF` | `0x1A5FE3FF` | `0x335FE3FF` |
| 2 | `0x73BF401F` | `0x1AFF805F` | `0x33FF805F` |

With the low byte red, set 0 is a green, set 1 an orange and set 2 a blue. A party member under the cursor therefore gets a blue reticle and an enemy a green one.

`effectPoolPlanePass` draws, from record 7 down to 0, every record that is active, projected and fresh. The draw function is `reticleDraw`. It draws the four corner pieces as glyph 0x25, four ring pieces as font cell quads of glyph 0x26 and two of glyph 0x27, and submits the four cross lines as GS records.

## Damage markers and numbers

### The two marker tables

Short coloured words rise from a unit when a hit lands on it. `gDamageMarkerTableA` (0x005D0380) holds five such markers, each a 0x40-byte `AuxSlot`. `OV02` registers a unit with `damageMarkerAdd(actor, channels)`, which calls `damageMarkerARegisterActor`. The channel mask picks up to three words.

| Offset | Type | Name | Meaning |
|--------|------|------|---------|
| 0x00 | XenoActor * | `actor` | The unit |
| 0x10 | Vector4 | `position` | Its joint point at the time of the hit |
| 0x20 | f32 | `screenX` | Projected x |
| 0x24 | f32 | `screenY` | Projected y, less 17 |
| 0x28 | f32[3] | `timer` | Alpha of each channel, from 128 down |
| 0x34 | s32 | `active` | In use |
| 0x38 | s8[3] | `count` | Frames shown, per channel, up to 127 |
| 0x3B | s8 | `flags` | The channel mask |

| Mask bit | Channel | Label kind | HUD text | Colour |
|----------|---------|------------|----------|--------|
| 4 | 0 | 6 | 0x16 | (148, 117, 167) |
| 2 | 1 | 4 | 0x14 | (148, 117, 167) |
| 1 | 2 | 3 | 0x13 | (90, 91, 172) |

`damageMarkerARegisterActor` does nothing when the actor already has a marker. Otherwise the first free slot takes it, stores its joint point and starts each requested channel at alpha 128. `damageMarkerATick` moves the markers every frame. Channels are processed from 2 down to 0, and a channel younger than 8 frames stops the walk, so the words appear one after the other, 8 frames apart. A channel's count rises each frame, and its alpha falls by 8 per frame once the count has reached 4. When all channels have faded the slot is cleared. The joint point is projected each frame, so the marker follows the screen when the camera moves.

`damageMarkerATexts` draws one label per running channel with `hudLabelDraw`, at the marker x and at `y - count * 2 - 16`, so each word climbs 2 pixels per frame. Priority is 18 and the alpha is the channel's timer.

The callers decide the mask. `src/ov02/battle_scene.c` registers mask 1 when a status attack meets a unit that is immune to it (its stat word 0x24 has the attack's bit). `src/ov02/actionSession.c` registers the result of `combatHitStateGet` for every target of an action: 4 when the target's kind word is 0, 1 when a status attack of action kind 4 meets a unit whose stat word 0x24 has the attack's bit, and 0 otherwise. A mask of 0 registers nothing.

`gDamageMarkerSetB` (0x005D04C0) is a second table of the same shape with four channels and the HUD texts 0x1C to 0x1F (label kinds 12 to 15). `damageMarkerBRegisterActor` fills it from bits 2, 4, 8 and 0x10 of its mask, `damageMarkerBTick` animates it like the first table and `damageMarkerBTexts` draws it. The only entry point from outside, `damageMarkerBAdd`, has no caller in the source.

### Damage numbers

The numbers themselves are drawn by the plane slots of [The nj 2D layer](../libraries/nj.md). `src/main/submitWrappers.c` holds the three forwarders that `OV02` uses.

| Function | Forwards to | Use in `src/ov02/actionSession.c` and `battle_action_state.c` |
|----------|-------------|---------------------------------------------------------------|
| `damageNumberShow(actor, value, style)` | `damageNumberSubmit(actor, value, 0, style)` | A damage number over a unit |
| `damageNumberShowLevel(actor, value, style, level)` | `damageNumberSubmit(actor, value, level, style)`, a level of 0 or less becomes 2 | A number in another style: level 1 for a negative result of the damage kinds (1, 3, 9), level 2 or 3 for target kinds 4 and 10 and for the second result, levels 4 and 5 on the attacker for kinds 7 and 8 |
| `comboTotalSet(value, hits, negative)` | `hitReadoutTotalDigitsSet(value, hits, 0, negative)` | The running total of a combo and its hit count |

`hudDamageMarkersSetVisible(1)` turns the marker flag on after each hit. `src/ov02/actionSession.c` also calls `hudDamageMarkersSetVisible(0)`, which hides the markers and clears the number planes with `damageNumbersReset`. The meaning of each style and level is decided by the plane slot code and the battle rules (see [Battle rules and flow](battle.md)).

## The cell marker

`src/main/sceneStateLayout.c` holds a single marker that follows one actor. `cellMarkerSetActor(actor)` stores the actor in the first word of the file's table `gCellMarker`, and the same word is read as `cellUpdateEnabled` at offset 0xE60 of `gHudSceneStorage`. `OV02` sets it to the unit whose command menu opens (`battleUnitVPadEnable`) and clears it when the menu closes or the cursor times out.

`sceneCellPlaneFollow` runs each frame. It gets the actor's point with `XenoActorMulVector(actor, 2, point, 1)`, keeps the actor's x and z, projects the point with camera 0 of the active studio, and converts it to pixels. A move of less than 30 pixels on an axis is ignored, so the marker stays still while the unit sways. The marker plane is placed at `(x - 30, y - 16)` and pulses with the level `128 - sineWaveFastGet() * 2`. Without an actor the marker is reset. `sceneCellUpdateIfEnabled` draws it as glyph 0x2A while the actor is set.

## The start bonus banner

A banner slides in from the right at the start of a battle when the party gets a bonus. It is driven by `src/main/hudBanner.c`, whose functions carry "scene link" names.

`startBonusBannerShow(value)` in `src/main/hudPanels.c` and `esBonusBannerShow(value)` in `src/main/sceneEntryLayout.c` both store the value as the banner's icon number (`bannerSetIcon`, the byte at 0x005EFE44) and start the banner (`bannerStart`). `battleStepFirstTurn` in `src/ov02/scene_load.c` calls the first one with the start boost award when it is above 0, and `src/ov02/robo_state.c` calls the second one with the bonus level 1 to 3 of an E.S. battle. `flushPending` and `esBonusBannerEnd` stop the banner. The phase byte at 0x005EFE45 is set to 0 by `sceneSystemsInit` and to 1 by `sceneEnter`.

| Offset | Type | Name | Meaning |
|--------|------|------|---------|
| 0x00 | f32 | `fromX` | x of the text and icon |
| 0x04 | f32 | `fromY` | y of the text and icon |
| 0x10 | f32 | `toX` | x of the background |
| 0x14 | f32 | `toY` | y of the background |
| 0x18 | s32 | `slideStepCount` | Frames since the start |
| 0x1C | s32 | `fadeLevel` | Alpha, `frame << 5` for the first four frames |
| 0x20 | s32 | `enabled` | Shown |
| 0x24 | s8 | `iconNumber` | The icon number |
| 0x25 | s8 | `phase` | 0 in the ordinary battle, 1 in the E.S. battle |

`bannerSlideUpdate` counts the frames. During the first four it raises the alpha by 32 per frame and moves the banner from 30 pixels right of its place to its place, 10 pixels per frame, using `gBannerPositionTable` = {462, 200, 296, 200, 216, 22, 0, 0}. After 31 frames the banner switches itself off. `bannerDraw` draws, while the banner is on:

1. a background at (296, 200), 22 pixels high: 64 pixels of black fading in from the left, then black at half the banner's alpha up to x 512 (`toX + 216`),
2. the icon glyph `0x35 + iconNumber` at `fromX + 10` in colour `0x545934`,
3. message 74 (ordinary battle) or 75 (E.S. battle), right-aligned at `fromX`, size 18, colour (45, 46, 86).

The banner therefore shows an icon for the bonus value next to a fixed text, and disappears after 31 frames.

```mermaid
sequenceDiagram
    participant SL as scene_load.c
    participant SS as hudPanels.c
    participant LK as hudBanner.c
    SL->>SS: startBonusBannerShow(boostAward)
    SS->>LK: bannerSetIcon(boostAward)
    SS->>LK: bannerStart()
    loop frames 1 to 4
        LK->>LK: alpha + 32, slide 10 px left
    end
    loop frames 5 to 30
        LK->>LK: bannerDraw: icon 0x35 + award, message 74
    end
    LK->>LK: frame 31: enabled = 0
```

## The E.S. boxes

`src/main/sceneEntryLayout.c` draws two small boxes of the E.S. front end.

`layoutDrawCounterBox` shows the number of remaining enemies. It draws a dark rectangle of 65 by 55 pixels at `(counterBoxX, counterBoxY)` of `gMainGlobals`, a shadow pair under it, two digits of the count in red (255, 92, 92) at offset (50, 27), and glyph 18 as a 52 by 17 frame at offset (3, 7). Everything uses the fade level at 0x5058. Flag 0x8 of the E.S. flag word shows it, and `publishEntryRecords` in `src/ov02/robo_menu.c` sets that flag and the count each time it publishes the E.S. records.

`layoutDrawCaptionBox` draws HUD text 49 at `gLayoutPointTable[30..31]` plus 10, size 18, colour (72, 119, 114), over a dark rectangle of 100 by 19 pixels in colour `0x60000000`. Flag 0x2000 of the E.S. flag word shows it.

The other functions of the file are forwarders: `entryCaptionShow` and `entryCaptionHide` reach the voice slots, `labelSlotBindActor` binds an actor to a voice slot (`unitMarkerBind`), `entryLabelSlotsReset` resets them, and `esBonusBannerShow` and `esBonusBannerEnd` start and stop the banner.

## The turn order lane

### What it shows

Along the top of the screen the HUD shows the order in which the units act, as a row of small portraits. The lane lives in `gTurnOrderLane`, a block of 0x3900 bytes at 0x005EAB90 that `src/main/sceneStateBlock.c` defines and `src/main/hudPanels.c` runs. It holds sixteen plane groups of 0x370 bytes, a queue of 32 unit keys with a kind for each, and the cursors that move along the queue.

The groups have fixed roles.

| Groups | Role |
|--------|------|
| 0 | The portrait of a party unit that has boosted and waits to act, at (42, 30) |
| 1 | The portrait of an enemy that has boosted, at (14, 30) |
| 2 | A copy that moves from group 0 or 1 into the lane |
| 3 | A copy that leaves the lane |
| 4 to 15 | The window of twelve portraits, 28 pixels apart from (80, 30) |

The positions come from `gSceneOriginTable` = {80, 30, 42, 30, 14, 30} in `src/main/battleMarkerData.c`: the lane origin, then the homes of groups 0 and 1. A new lane is built with the portraits 38 pixels right of their places, so they slide in when the lane opens.

### The plane group

Each group carries three planes and two matrices for the portrait, its frame and its shadow, and the words that animate it.

| Offset | Type | Name | Meaning |
|--------|------|------|---------|
| 0x000 | f32 | `x` | Current x |
| 0x004 | f32 | `y` | Current y |
| 0x010 | f32 | `depth` | Horizontal speed of a slide, negative to the left |
| 0x014 | f32 | `scale` | Step of a fall or shrink |
| 0x020 | f32 | `labelX` | Target x |
| 0x024 | f32 | `labelY` | Target y |
| 0x030 | NjPlane | `plane_30` | The portrait icon |
| 0x0F0 | NjPlane | `plane_f0` | The frame, with its matrix at 0x170 |
| 0x1B0 | NjPlane | `plane_1b0` | A second frame plane |
| 0x270 | NjPlane | `plane_270` | The back plane, with its matrix at 0x2F0 |
| 0x330 | s32 | `originX` | Home x |
| 0x334 | s32 | `originY` | Home y |
| 0x338 | s32 | `activityMode` | What the portrait is doing (table below) |
| 0x33C | s32 | `pendingMode` | The mode queued after the current one |
| 0x340 | f32 | `alpha` | Level of the planes |
| 0x344 | s32 | `enabled` | The unit key shown, 0 for an empty group |
| 0x350 | s32[4] | `stateWords` | Four floats in fact: the extra offset (x, y) of `plane_30` and the extra offset (x, y) of the other planes of the group while stage 3 of `planeGroupStageStep` (`src/main/hudPanels.c`) shrinks the group over 9 steps. Each step adds 1.3 and 2.25 to the first pair and 1.5 and 2.85 to the second, which keeps the shrinking planes in place. The stages 1, 2, 5 and 6 reset them. The view in `src/main/hudPanels.c` names them `planeOffsetX`, `planeOffsetY`, `planeTintX` and `planeTintY` |
| 0x360 | s32 | `phase` | Step counter of the current mode |
| 0x364 | s32 | `rowValue` | Frame counter of the opening fade |
| 0x368 | s32 | `highlightFlag` | The unit is under the target cursor |
| 0x36C | s32 | `queued` | A copy of `table_3840` that `sceneWindowSlotsSync` makes for the groups 4 and up. It is always 0, and only the debug overlay `sceneDebugTextOverlay` prints it |

The portrait icon is chosen by `unitPortraitGlyph(key)`, which returns a glyph number. For keys 18 to 194 it reads the kind of the character record: kind 0 gives glyph 15, kind 1 glyph 17 and kind 2 glyph 16. Other keys use `gEquipPosToJointTable[key]`, so party members (keys below 18) have their own portrait glyphs. `planeGroupSecondUpdate` draws the icon only when this glyph is nonzero and the group has a mode.

### The block

| Offset | Type | Name | Meaning |
|--------|------|------|---------|
| 0x0000 | PlaneGroup[16] | `groups` | The groups above |
| 0x3700 | s32[16] | `levels` | Fade level of each window portrait |
| 0x3740 | s32[32] | `queue` | Unit keys in turn order |
| 0x37C0 | s32[32] | `table_37C0` | The kind of each queued unit |
| 0x3840 | s32[32] | `table_3840` | A state per queued unit, typed as the `SceneQueueState` values IDLE and PENDING. The code only ever writes 0 (IDLE) when it clears the queue, and `sceneWindowSlotsSync` copies it into `queued` |
| 0x38C0 | s32 | `cursor` | Copy of `queueTail` during a boost |
| 0x38C4 | s32 | `word_38C4` | One more than the group a broken unit left |
| 0x38C8 | s32 | `activeSlot` | The window entry being changed |
| 0x38CC | s32 | `queueTail` | The queue index of the unit whose turn it is |
| 0x38D0 | s32 | `queueHead` | The index shown last frame |
| 0x38D4 | s32 | `headMark` | The index the window starts from |
| 0x38D8 | s32 | `windowCursor` | The window entry of the current unit |
| 0x38E4 | s32 | `flagRequested` | A boosted unit waits in group 0 or 1 |
| 0x38E8 | s32 | `flagAccepted` | The waiting unit is the current one |
| 0x38EC | s32 | `flagDone` | Set when `OV02` has acknowledged a new queue |
| 0x38F0 | s32 | `flagF0` | The waiting unit has kind 4 |
| 0x38F4 | s32 | `resetCounter` | Frames in the current lane mode |
| 0x38F8 | s32 | `modeChangePending` | The current lane mode has finished |
| 0x38FC | s8 | `counterLimit` | The lane mode: 1, 2, 4 or 8 |
| 0x38FD | s8 | `statusFlag` | Cleared when the waiting unit acts |

`gSceneLaneMode` is a label on `counterLimit`, not on `statusFlag`. So `scenePollStatus`, which `OV02` reads to refuse a boost, really tests whether the lane is still in mode 1.

### Filling the queue

`OV02` writes the turn order into the lane at the start of every turn. `advanceNextUnit` in `src/ov02/battle_advance.c` picks the next unit and calls `vpadTurnOrderPanelUpdate` in `src/ov02/data_vpad.c`. That function walks the unit table and gives each live unit a kind with `turnOrderSetKind(index, kind)`, which stores it in `table_37C0` through `valueTableSet`.

| Kind | Unit | Activity mode it leads to |
|------|------|---------------------------|
| 1 | Acts after the current unit | 1, normal portrait |
| 2 | Acts before the current unit | 2, grey portrait |
| 3 | Broken | 3, shrinks |
| 4 | Untargetable | 4, falls out of the lane |
| 5 | Empty entry | 5, hidden |
| 6 | Entry being added | 6, slides in from the right |

Then `counterSetNonNegative` writes the current index into `queueTail`. The keys themselves come from `keyBuffClear` in the same file, which lists the lookup keys of the live, targetable units in table order, and from `src/ov02/battle_unit_steps.c`, which lists every live unit. Both pass their list to `turnOrderApplyKeys` in `src/main/turnOrderEntry.c`. That function stores the leading nonzero keys in the queue with kind 1, clears every entry from the first zero on, and calls `sceneFlagRequestAcknowledge`, which sets `flagDone` while a boost waits and synchronises the window with the queue.

### The lane modes

`counterLimit` holds the mode of the whole lane. Each frame `sceneSlotPairUpdate` runs the step of the mode and `sceneDispatchGroupUpdate` runs the draw pass of the mode.

| counterLimit | Debug name | Frame step | Draw pass |
|--------------|------------|------------|-----------|
| 1 | PHASE | `sceneGroupsFrameUpdate`: the portraits fade in one after the other, the first `resetCounter / 2` of them rising by 64/3 per frame. When the last one is up, `modeChangePending` is set | `scenePlanePassSubmit`, which moves to mode 2 when the opening has finished |
| 2 | NORMAL | `sceneWindowUpdate`: each portrait moves towards its place and runs its activity mode | `sceneMarkerPass` |
| 4 | BOOST | `sceneSlotStep`: the current portrait slides left and fades by 16 per frame while group 2 moves in | `scenePlanePassRecords`, then `sceneWindowAdvance` when the move has ended |
| 8 | fade | none | `sceneFadePass`: the whole lane fades out with alpha `128 - 32 * n` |

`sceneSlotGroupsReset` (through `turnOrderReset` and `hudResetSceneGroupsAndDamageNumbers`) clears the lane and starts mode 1. `sceneCounterLimitReset`, called by `effectPoolResetCounters` in `src/main/esEnGauge.c`, starts mode 8 when the E.S. front end is torn down (`entryDrainThenTeardown` in `src/ov02/robo_menu.c`). The debug names come from `sceneDebugTextOverlay`, which prints "PHASE", "NORMAL" or "BOOST" with the format `"%s,%02d"`, the cursors with `"c:%02d,v:%02d, o:%02d, o2:%02d"` (`queueTail`, `windowCursor`, `queueHead`, `headMark`) and each entry with `"X:[%02d]:%d,%d"`. It has no caller in the source.

The state diagram shows how the lane moves between its modes.

```mermaid
stateDiagram-v2
    [*] --> PHASE: sceneSlotGroupsReset
    PHASE --> NORMAL: all portraits faded in
    NORMAL --> BOOST: sceneSlotActivate<br/>or sceneSlotQueuePop with a boost waiting
    BOOST --> NORMAL: group 2 has arrived<br/>(sceneWindowAdvance)
    NORMAL --> FADE: sceneCounterLimitReset
    BOOST --> FADE: sceneCounterLimitReset
    FADE --> [*]
```

### What each portrait does

Every group runs its own `activityMode`. Two functions read it: `planeGroupStageStep` sets the planes, and `sceneWindowUpdate` moves the portrait.

| Mode | Planes (`planeGroupStageStep`) | Movement (`sceneWindowUpdate`) |
|------|-------------------------------|------------------------------|
| 1 | Tint (105, 179, 168), or red (255, 0, 0) while highlighted | At its place, level 128 |
| 2 | Grey, tint (77, 77, 77) | Fades by 16 per frame, target 28 pixels left |
| 3 | Shrinks from 26 by 45 over 9 steps (2.6 and 4.5 pixels per step) | Waits until no portrait is in mode 2 or 4, then steps to phase 9 |
| 4 | Falls to y 448 | Fades out |
| 5 | Tint (105, 179, 168), alpha 0 | At its place, level 128 |
| 6 | Tint (105, 179, 168), or red while highlighted | Fades in by 8 per frame and slides left at 17.5 pixels per frame |

`sceneRecordsFill`, reached through a forwarder in `src/main/esEnGauge.c`, appends new keys behind the last used window entry. Each new entry gets kind 6 and starts at `x = 512 + 38 * i`, off the right edge of the screen. Unused entries are parked at x 540.

### Boosting

A boost lets a unit act next, out of turn. The lane shows it in three stages. First the unit's portrait appears in group 0 (party) or group 1 (enemy). `unitBoostApply` in `src/ov02/battle_advance.c` calls `vpadBindLookupKey`, which reaches `turnOrderBoostWait` and `sceneSlotEnable(side, key)`. That function refuses when the group already holds a waiting unit, and otherwise stores the key with activity mode 1 and alpha 128. While group 0 or 1 waits, `slotPairActive` is true and `wavePlaneDraw` pulses glyph 0x15 at `gWavePlaneOffset` with level `128 - 2 * wave`.

When the boosted unit's turn comes, `advanceNextUnit` calls `vpadApplyCountLimit`. For a unit that is not broken this calls `turnOrderBoostCancel(side)` and `sceneSlotActivate`. The waiting key is inserted into the queue right after the current index, group 0 or 1 is copied into group 2, which moves 6 pixels per frame towards the lane origin, and the lane switches to BOOST. For a broken unit `turnOrderBoostEnter` sets activity mode 3 on the side and calls `sceneSlotQueuePop`, which moves the waiting portrait into group 3 instead and lets it leave. `vpadUnitPanelClear`, called when a unit is defeated or vanishes, gives its entry kind 4 and, when the unit sits in one of the four cells that `boostGridCellGet` reads (`gBoostCells` of `src/ov02/battle_turn_order.c`, the table of waiting boosted units: one row per side, one column per boost level, filled by `boostGridStore` and emptied by `battleTurnOrderNext` when the boosted unit takes its turn), sets activity mode 4 on its side with `turnOrderBoostDrop`.

The sequence diagram follows one boost from the press of the button to the end of the slide.

```mermaid
sequenceDiagram
    participant BA as battle_advance.c
    participant DV as data_vpad.c
    participant WS as turnOrderEntry.c
    participant LN as hudPanels.c lane
    BA->>DV: unitBoostApply: vpadBindLookupKey
    DV->>WS: turnOrderBoostWait(side, key, flag)
    WS->>LN: sceneSlotEnable: group 0 or 1 = key, mode 1
    Note over LN: wave glyph 0x15 pulses
    BA->>DV: advanceNextUnit: vpadApplyCountLimit
    DV->>WS: turnOrderBoostCancel(side)
    WS->>LN: sceneSlotActivate: key inserted after queueTail
    LN->>LN: counterLimit = 4 (BOOST)
    loop each frame
        LN->>LN: sceneSlotStep: old portrait fades, group 2 moves
    end
    LN->>LN: sceneWindowAdvance: counterLimit = 2
```

## The boost gauges and prompts

### The two gauges

`src/main/boostGauge.c` draws two boost gauges and the boost prompts. Its state is `BoostGaugeState` at the start of `gHudSceneStorage` (0x005C1240), the same block that `src/main/hudScene.c` reads as `BattleSpoils`.

`OV02` fills the gauges every frame with `vpadBoostGaugesUpdate` in `src/ov02/data_vpad.c`. It reads `boostGaugeAt(0)` and `boostGaugeAt(1)` and passes each as {progress, 100, stock, maximum stock} to `sceneQuadPairSet(0)` and `sceneQuadPairSet(1)`.

| Offset | Type | Name | Meaning |
|--------|------|------|---------|
| 0x000 | s32 | `active` | The boost prompt is open (the head word of `BattleSpoils`) |
| 0x0E0 | PointRow | `origin` | Origin of the prompt, (`home_x` of party panel 0 less 32, 321) |
| 0x0F0 | PointRow x 3 | `rowCursorTop`, `rowCursorMiddle`, `rowCursorBottom` | The three prompt rows |
| 0x420 | s32 | `animationStep` | 0 to 6 |
| 0x424 | s32 | `fadeBase` | Level of the prompt title |
| 0x428 | s32 x 3 | `fadeSlotZero` .. `fadeSlotTwo` | Levels of the three rows |
| 0x440 | PointRow | `panel` | Origin of the gauge panel |
| 0x450 | plane x 13 | `planes` | Gauge planes, the bars are planes 2 and 8 |
| 0xE10 | f32[3][2] | `groupOrigin` | Origins of the panel and of the two gauges |
| 0xE3C | s32 | `barValueA` | Gauge A progress |
| 0xE40 | s32 | `barTotalA` | Gauge A total, 100 |
| 0xE44 | s32 | `stockA` | Gauge A stock |
| 0xE48 | s32 | `maxStockA` | Gauge A maximum stock |
| 0xE4C | s32 | `barValueB` | Gauge B progress |
| 0xE50 | s32 | `barTotalB` | Gauge B total, 100 |
| 0xE54 | s32 | `stockB` | Gauge B stock |
| 0xE58 | s32 | `maxStockB` | Gauge B maximum stock |

`boostGaugeBarsUpdate` places the label planes and computes the bars. A bar is `progress * 64 / total` pixels wide and 10 pixels high, so a full gauge is 64 pixels. When the stock equals the maximum, the bar is drawn full whatever the progress. Gauge A sits 15 pixels below its origin and gauge B 40 pixels below its own.

`boostGaugeDraw` draws the gauge panel. It is a dark rectangle of 113 by 55 pixels with a shadow pair and glyph 19 as its frame. Gauge A gets glyphs 27, 23 and 24, its stock in digits, a separator sprite (number 17) in colour `0xA16864` and the maximum stock. Gauge B gets glyphs 28, 23 and 25 and its two numbers in colour `0x656189`. `boostGaugeGroupsReset` gives the bars of gauge A the tints (200, 141, 141) and (137, 97, 101) and those of gauge B (128, 137, 249) and (100, 104, 161), so one gauge is red and the other blue. `boostGaugeSparkleDraw` adds eight sparkles around a gauge whose stock is full, glyph 24 or 25 at the offsets of `gBoostSparkOffsets`, with a level of half the sine wave.

### The boost prompt

While the player holds R1 or R2 during a command, `advanceBoostInput` in `src/ov02/battle_advance.c` calls `hudBoostPromptsSetOpen(1)`. That sets flag 0x2000 of the HUD flag word and the `active` word, and the prompt opens. Square, triangle and circle then boost the party member of slot 0, 1 or 2.

`boostGaugeAnimate` runs the opening and closing. While `active` is set, `animationStep` rises by one per frame up to 6. Each of the three rows sits at the origin plus (3, 19), (3, 44) or (3, 69) and slides in from the left by 2 pixels per step, each row one step later than the one above. The row levels are `step * 42`, `step * 42 - 42` and `step * 42 - 84`, clamped to 0..128, and the title level is `step * 25`. When `active` is cleared the step falls back to 0 and the rows close in the opposite order.

`boostPromptDraw` draws the prompt. Glyph 21 is the title at `fadeBase`. For each of the three party panels that is shown and has HP left (its word at 0x128), it draws glyph 26 at the row and queues the pad button symbol with `xglFontQueueFlaggedRow`: mask 128 (square) for the top row, 16 (triangle) for the middle and 32 (circle) for the bottom.

`calcBoostChk` in `OV02` refuses a boost while `scenePollStatus` returns nonzero, which is while the turn order lane is still opening (mode PHASE).

The state diagram shows the prompt animation.

```mermaid
stateDiagram-v2
    [*] --> Closed
    Closed --> Opening: R1 or R2 held<br/>hudBoostPromptsSetOpen(1)
    Opening --> Open: animationStep reaches 6
    Open --> Closing: buttons released<br/>hudBoostPromptsSetOpen(0)
    Opening --> Closing: buttons released
    Closing --> Closed: animationStep reaches 0
    note right of Opening
        rows slide in 2 px per step
        levels step * 42, -42, -84
    end note
```

## The command lists

### Two kinds of list

The battle menus are drawn by two list engines in `src/main/hudPanels.c`, named "mrPack" modes A and B in the source. Mode A is the top command menu of a unit. Mode B shows the sub lists (items, skills, the reserve members and the E.S. lists). Only one mode is active at a time: arming one disarms the other.

Mode A holds up to 10 entries of 0x18 bytes in `gMrPackStateBlock`. `vpadMenuBuild` in `src/ov02/data_vpad.c` fills eight entries (`gVPadMenuSlots`) and passes them through `mrPackModeAAppendRecords`. Three rows are visible at a time. Each row is a plane of 144 by 25 pixels. A stage counter moves in steps of three (one page) and a frame counter gives the row within the page, so the current entry is their sum. `commandListModeALayout` writes the texts of the three visible entries and colours them.

Mode B is a registry of up to 128 entries in `gNjPlaneRegistryStorage`. `mrPackModeBAppendLatchRecords` (four words per entry) and `mrPackModeBAppendWideRecords` (five words) fill it. The layout mode, set with `njPlanePendingSet`, decides how the list looks. In the ordinary battle `hudCommandListOpen(menu)` sets flag 2 of the HUD flag word and maps the menu to a layout. In the E.S. battle `packSetModeAndArm` does the same with its own table (see [The command list wrappers of the E.S. menus](#the-command-list-wrappers-of-the-es-menus)).

| Layout | Opened by | Geometry | Header texts |
|--------|-----------|----------|--------------|
| 1, 9 | E.S. lists 1 and 4 (layout 1), 6 (layout 9) | Panel 198 by 90 at (21, 325), split 163 + 35, rows 25 pixels apart, a value column at x + 194 | 13 and 3 (layout 1), 11 and 4 (layout 9) |
| 8 | E.S. list 5 | Panel 198 by 90 at (21, 325), one column | 6 and 4 |
| 2 | `hudCommandListOpen(5)`, E.S. list 2 | A sheet at (48, 101) with 14 visible cells, values in a second column | 10 and 5 |
| 3 | `hudCommandListOpen(3)` | The same sheet | 9 and 1 |
| 4 | `hudCommandListOpen(2)` | The same sheet | 8 and 1 |
| 5 | `hudCommandListOpen(7)` | Four panel objects at x 85, y 172 to 238 (22 pixels apart), cursor 325 by 22 | none |
| 6 | `hudCommandListOpen(4)` | Seven rows from (64, 116), 22 pixels apart, cursor 394 by 22 at x 51 | 11 and 7 |
| 10 | E.S. list 7 | The settings panel of `src/main/selectPanel.c` at `gEsChoicePanelPosition` | 13 and 3 |
| 0, 7 | `hudCommandListOpen(1)` and `(6)`, E.S. list 3 | Nothing is drawn | |

`src/ov02/battle_menu.c` opens the ordinary sub lists. Each opener fills `battleSlotRecords` or `gVPadActionSlots` with name, help text, cost and a usable flag for every entry the unit has, appends them, selects the layout and seeks the cursor to the line remembered for that unit and menu (`sceneStateDispatch(cursorMemoryGet(unit, menu)->line)`). The four lists are item entries 1 to 0x58 (layout 4), slot entries 1 to 0x57 (layout 3), battle slot entries below 0x40 whose ready flags have both bits 0xA (layout 2) and action entries 1 to 0x36 with a level (layout 6). The reserve members list (layout 5) shows up to four reserve members as panels filled with `sceneSlotParamApply`, and a short list of up to seven entries from `unitCommandListGet` uses layout 6 too. Closing any of them calls `hudCommandListClose`, which clears flag 2 and arms mode A again.

Entries are coloured by state in both modes.

| Tint | Entry |
|------|-------|
| `0x80767B5D` | The selected entry, usable |
| `0x80656565` | Another usable entry |
| `0x80323232` | An entry the unit cannot use now |

The cursor plane pulses with the level `wave + 42`. Layouts 1, 8 and 9 add a scroll bar (`scrollBarDraw`), and the sheet layouts make the selected cell pulse with `sheetFrameSetCellAlpha`.

### Moving in a list

`vpadMenuInput` and `vpadMenuInputVertical` in `src/ov02/data_vpad.c` read the pad once per frame and pass one step to `mrPackDispatchMode`.

| Step | Button (names of `src/ov02/data_vpad.c`) | Function |
|------|------------------------------------------|----------|
| 1 | Up | `commandListUpdateByState`: one entry back (mode A counts the row, then the page, down) |
| 2 | Down | `commandListCheckCurrentEntry`: one entry forward |
| 3 | Right | `commandListUpdateModeB`: mode B step counters |
| 4 | Left | `commandListRefreshModeB`: mode B steps back |
| 5 | Circle | `commandListFinishCurrent`: keeps the mode B window inside the entry count |
| 6 | Square | `commandListFlushCurrent`: in layouts 2 to 4, moves the window back one step |

On the last entry, `commandListCheckCurrentEntry` returns to the first only when bit 0x4000 of `gPadDirectionPressed[0]` is set. This reads as a wrap on a fresh press, so a held button stops at the end. Before and after the step the input functions read the current value with `sceneStateTick` (the selected entry's value, `commandListGetCurrentField`) and play sound 1 when it changed. The value is what the battle menu acts on when the player confirms.

The flowchart shows the life of one sub list.

```mermaid
flowchart TD
    OPEN["battle_menu.c opener"] --> FILL["fill battleSlotRecords<br/>name, help, cost, usable"]
    FILL --> APP["mrPackModeBAppendLatchRecords<br/>(up to 128 entries)"]
    APP --> SEL["hudCommandListOpen(menu)<br/>flag 2 on, layout via njPlanePendingSet"]
    SEL --> ARM["commandListArmModeB<br/>mode A off"]
    ARM --> SEEK["sceneStateDispatch(remembered line)"]
    SEEK --> FRAME["each frame: vpadMenuInput<br/>mrPackDispatchMode(step)"]
    FRAME --> VAL["sceneStateTick<br/>selected value, sound 1 on change"]
    VAL --> FRAME
    VAL --> CLOSE["hudCommandListClose<br/>flag 2 off, commandListArmModeA"]
```

## Entry points of sceneStateLayout.c

`src/main/sceneStateLayout.c` is a small file of entry points that `OV02` calls, plus the cell marker described above.

| Function | What it does | Callers |
|----------|--------------|---------|
| `turnLaneTailReset` | Calls `hitReadoutReset` | `src/ov02/battle_action_state.c` |
| `damageMarkerAdd(actor, mask)` | Registers a damage marker (`damageMarkerARegisterActor`) | `src/ov02/battle_scene.c`, `actionSession.c` |
| `damageMarkerBAdd` | Calls `damageMarkerBRegisterActor` without arguments | none |
| `captionShow(text, ...)` | Shows a caption line: resets the draw block, sets two draw flags and the text | `src/ov02/scene_layout_text.c`, `battle_menu.c` |
| `captionHide` | Hides the caption line | `src/ov02/scene_layout_text.c` |
| `labelSlotBind(actor)` | Binds an actor to a label slot (`unitMarkerBind`) | `src/ov02/actionSession.c` |
| `labelSlotsReset` | Resets the label slots (`unitMarkersReset`) | `src/ov02/actionSession.c` |
| `cellMarkerSetActor(actor)` | Sets the actor of the cell marker | `src/ov02/battle_advance.c`, `data_vpad.c` |
| `sceneCellPlaneReset` | Clears the cell marker | |
| `sceneCellPlaneFollow` | Moves the cell marker | the HUD frame |
| `sceneCellUpdateIfEnabled` | Draws the cell marker | the HUD draw pass |

The label slots of `src/main/battleHudWidgets.c` draw words and sprites over units. They belong to the battle screen helpers of that file, described in [The Database and the Segment File](database-and-segment-file.md).

## A shared ring cursor

`src/main/menuCursor.c` holds `ringCursorMove(cursor, direction, wide)`, which moves a cursor one step back (direction 0) or forward (direction 1) and wraps at both ends. With `wide` set the step is two entries. The cursor record has the position at offset 0 and the entry count at offset 0xC. The function is the move callback of the twelve debug menu tables (`OvTextBlock`) of `src/ov02/test.c`. The two empty functions of the file, `debugMenuNoopHead` and `debugMenuNoopTail`, are the do-nothing callbacks of the same tables and of `src/main/effectTestPages.c`. None of this is part of the battle HUD.

## Limits

| Limit | Value | Where |
|-------|-------|-------|
| Party panels | 3 | `gLayoutSlotRecords` |
| Target panels | 1 | `gTargetPanel` |
| Panel record size | 0xCF0 bytes | `SlotRecord` |
| Target reticles | 8, 0xE40 bytes each | `gEffectPool` |
| Reticle fade-in | 30 frames | `reticleUpdate` |
| Reticle turn | 3 degrees per frame | `reticlesTick` |
| Damage markers | 5 per table, 3 channels in table A, 4 in table B | `gDamageMarkerTableA`, `gDamageMarkerSetB` |
| Marker stagger | 8 frames | `damageMarkerATick` |
| Turn order window | 12 portraits | `gTurnOrderLane.groups[4..15]` |
| Turn order queue | 32 keys | `gTurnOrderLane.queue` |
| Boost gauges | 2, bars 64 by 10 pixels | `BoostGaugeState` |
| Boost prompt rows | 3 | `boostPromptDraw` |
| Mode A list | 10 entries, 3 visible | `commandListModeAAppendEntry` |
| Mode B list | 128 entries | `commandListModeBAppendEntry` |
| Start bonus banner | 31 frames | `bannerSlideUpdate` |
| HUD text table | 1024 bytes | `gHudTextTable` |
| Target panel cells | 5 | `targetPanelDraw` |
