# Battle engine

The battle overlay `OV02` carries the whole battle of *Xenosaga Episode III*: the turn rules, the commands, the targeting, the E.S. combat and the battle screens. Under all of that sits a small engine of its own. It owns the frame loop of a battle scene, a few fixed slot tables with update and draw hooks, the battle units with their command queues, the action sessions that run one attack from its start to its last hit reaction, the motion phases of the unit actors, the loading of unit and map models into the memory pool, the battle data file with its record sections and names, the virtual pad and the menu input of the battle screens, a direct GS sprite packet builder, the face cut-ins with their voices and captions, the move scripts that fly units along key tracks, the light and the fog of the battle map, the `bat` script natives, the battle voice slots and the effect requests of units.

The rules of a battle (turn order, boost, break, damage, the flow from the encounter to the result screen) are on [Battle system](battle.md). The HUD that the menus fill is on [Battle HUD](battle-hud.md). The E.S. battle is on [E.S. battle](es-battle.md) and [E.S. battle commands](es-battle-commands.md). Several engine parts live in the main executable and are shared with field scenes: the battle mode block, the battle camera director and the big battle data block. They are described here because the overlay drives them every frame.

The engine is written around one idea. Each piece of battle state lives in a fixed table in the overlay's data, and each table entry starts with the same three words: a flags word, an update hook and a draw hook. A battle frame is a sweep over those tables in a fixed order, followed by the actor, effect and camera updates of the main executable. Everything else (the command queues, the step stack, the action sessions) is built on top of those sweeps.

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/ov02/battle_slot.c` | The two-entry callback slot table and the shared slot claim, clear and release helpers |
| `src/ov02/battle_task.c` | The 32-entry battle task table: claim, update sweep, draw sweep, clear |
| `src/ov02/battleStepStack.c` | The step stack (`SaveStack`) of the battle step chain: new, push, pop, successor step |
| `src/ov02/actionSession.c` | The action session engine: the primary command queue, the secondary step queue, session start and end, hits and reactions |
| `src/ov02/battleMapRecord.c` | The battle scene loop, the soft reset, the map model record, the map colour, `rnd` and the percent roll |
| `src/ov02/battleMapRecords.c` | The two-entry map record table and its sweeps, plus the task and unit side release helpers |
| `src/ov02/unit_cmd.c` | Unit creation and release, placement helpers, the short step, the unit command runner and 28 of the 29 unit commands |
| `src/ov02/unit_cmd_vanish.c` | Unit command 24 (the vanish of a defeated enemy) and the unit fade task |
| `src/ov02/unit_motion.c` | The motion phases of a unit actor, the dead motion, the refresh by health and break state, the mode motions |
| `src/ov02/unit_side_table.c` | The nine-entry unit side table that holds the `BattleUnit` objects, and the per-frame update and draw of all tables |
| `src/ov02/unit_target_submit.c` | One-line wrappers that pass a unit's table slot to the camera shot submitters in main |
| `src/ov02/unit_tbl.c` | The eight-entry unit table: party slots 0 to 2, enemy slots 3 to 7, counts and live counts |
| `src/ov02/battle_unit_slots.c` | The unit actor table, unit values by id, equipment of battle entries, the use of Ether and items on units |
| `src/ov02/battle_unit_steps.c` | Secondary queue steps 8 to 15 and the application of equipment and pool items to unit stats |
| `src/ov02/battle_unit_panel.c` | Small helpers between units and the HUD: block flags, panel highlight |
| `src/ov02/battle_model_load.c` | Pool block allocation, model and motion loading of units, map, weapons and action templates |
| `src/ov02/battle_data_records.c` | Access to the sections of the battle data file and to its records |
| `src/ov02/battle_text.c` | Names and help texts of battle records from the string section of the battle data file |
| `src/ov02/battle_menu.c` | The top battle menu, the Arts, Ether, item, special move and reserve submenus and their input |
| `src/ov02/data_vpad.c` | The virtual pad: button reading, pad modes, the per-frame stat snapshot task |
| `src/ov02/battle_noop_callbacks.c` | Empty callbacks and identical flag clearers used as table fillers |
| `src/ov02/pool_thunks.c` | Thunks to the pool allocator and to the sound effect reset |
| `src/ov02/kmisc.c` | `"kmisc.euc.c"`: string and path helpers, coloured text building, key interpolation, the spring vector rows |
| `src/ov02/ksprite.c` | `"ksprite.euc.c"`: a GS A+D packet builder for lines, strips, quads, textured sprites and image uploads |
| `src/ov02/kaogura.c` | `"kaogura.euc.c"`: the face cut-ins (JPEG face pictures, voice, caption, letterbox) |
| `src/ov02/batNativesMapLook.c` | The `mapAngle` and `mapColor` natives and the light reload of unit actors |
| `src/ov02/battle_actor_stats.c` | Move script stepping of battle actors and the clamped HP and EP adders |
| `src/ov02/battleFogLight.c` | The `setFog`, `batInitLight` and `setLight` natives |
| `src/ov02/roboFacing.c` | The facing offset of the current E.S. battle record |
| `src/ov02/float_blend.c` | Self-relative offset resolution, float lerp and a cubic blend |
| `src/ov02/movescript.c` | `"movescript.euc.c"`: the move scripts (MVS) that fly units along position, direction and motion keys |
| `src/ov02/battle_counters_dump.c` | A test play CSV dump of the battle counters to the host file system |
| `src/ov02/scene_layout_text.c` | Shows and clears a battle message line |
| `src/ov02/batNativesVPad.c` | The `VPadEnable`, `VPadDisable` and `VPadSet` natives |
| `src/ov02/batNativesMsgOpen.c` | The `msgOn`, `msgOff` and `msgOpen` natives |
| `src/ov02/batNativesMsgWindow.c` | The `msgWait`, `msgClose`, `tutorial`, `showCursor` and `hideCursor` natives |
| `src/ov02/batNativesUnit.c` | 21 natives over battle units: thinking, targets, parameters, stats, boost, random |
| `src/ov02/batNativesActor.c` | The `faceSet`, `eneSet`, `partsHide`, `partsShow`, `cinemaOn`, `cinemaOff`, `motSet`, `motGet` and `liveGet` natives |
| `src/ov02/battleSoundNatives.c` | Learning, map field type, sound mode, music, ADX voice, caption and scale natives |
| `src/ov02/battle_sound_slots.c` | The eight battle sound slots, bank loading and the `bat_voice\\` name builder |
| `src/ov02/sound_effect.c` | One-time initialisation and thin wrappers of the sound slot system |
| `src/ov02/battle_sef.c` | Effect (`sef`) requests of units and actions, and the status effect overlays |
| `src/ov02/batNativesRain.c` | The `rainLoad`, `rainLoadWait`, `rain` and `rainOff` natives |
| `src/main/battleMode.c` | The battle mode block, the battle update step of the main executable and the camera phase dispatch |
| `src/main/battleCamShot.c` | The battle camera director: shot lists, random shot choice, the shot command stream |
| `src/main/battleCamShotState.c` | The camera shot state: look-at and eye points between two actors, mirroring, framing |
| `src/main/battleCamShotLists.c` | More shot lists and their submitters |
| `src/main/battle_shared.c` | The battle data blocks of the main executable: unit stats, experience records, counters, the battle data file buffer, formation records |

## Where the engine sits

A battle starts when the main executable loads `OV02` and calls its entry points. The caller is `battleRequestRun` in `src/main/sb_vm.c`, which for a character battle calls `battleSceneInit`, picks the formation, calls `sceneStartSubsystem` and then tears the battle down (both functions are in `src/ov02/scene_load.c`, and [Battle system](battle.md) describes the whole sequence). `battleTestLoop` in `src/ov02/battle_scene.c` makes the same two calls inside a loop of its own, but only a test entry that nothing calls reaches it. `battleSceneInit` resets every battle subsystem in a fixed order. The engine parts on this page appear in that list: `battleEnterModeZero` (the battle mode block in main), `battleResetCallbacksAndTables` (the slot tables), `battleSceneFrameCountReset`, `battleVPadReset` (the virtual pad), `battleMapReset` (the map record and its colour), `unitInit` (the unit table), `actionCommandQueuesInit` (the action session queues) and finally `battleStepChainStart`, which creates the step stack and gives it its first step `battleStepSceneScript`.

`sceneStartSubsystem` then calls `battleSceneLoop` in `src/ov02/battleMapRecord.c`, and the battle runs inside that loop until it ends. The loop is the frame loop of a battle. It runs until `battleSoftResetPressed` returns 1 or `battleSceneIsDone` reports that the step chain has reached its last step.

Each pass of the loop does the following:

1. `pxySetFieldMode(1)` and `pxyEnableFlag8` prepare the model draw path for the frame (see [Rendering](../architecture/rendering.md)).
2. `battleMapColorApply` loads the map colour (`gBattleMapColor`) as the colour scale of the draw path.
3. `battleSceneSkipFrameHook` is asked whether to skip the frame. It always returns 0, so the frame always runs.
4. `sbRunThreads` runs the battle script threads of the [SB virtual machine](../scripting/sb-vm.md).
5. `battleRunUpdateAll` sweeps the slot tables of the engine (callback slots, tasks, map records, unit sides).
6. `slotSetAllPaused(0)` (in `src/main/filter.c`) clears bit 0x10 of the control flags of every record of the main executable's slot directory (`gSlotDirectory` and `gFixedSlots`).
7. `XenoActorDoit` updates every actor, `sefFrameUpdate` updates the effects (see [Actors](../libraries/actors.md) and [Effects](../libraries/sef.md)).
8. `battleCameraUpdate` (in `src/main/battleMode.c`) runs the battle camera director of the main executable.
9. `XenoActorDisp` draws the actors, `sceneFrameUpdate` draws the battle scene layers of the HUD.
10. If `battleSceneIsDone` is nonzero the loop ends. Otherwise the frame counter `gBattleSceneFrameCount` goes up by one.
11. `xglSleep` waits for the next frame.

The soft reset is the usual reset combination of the game. `battleSoftResetPressed` returns 1 when START is pressed while L1, R1 and SELECT (`PAD_SOFT_RESET_HELD`, `include/main/xgl_pad.h`) are held. It then also sets bit 26 of the effect flags (`gameAbortRequest`) and the global `gSoftResetPressed`, which the script VM restart `battleRequestRun` in `src/main/sb_vm.c` reads and clears. The E.S. battle has its own loop in `src/ov02/robo_battle.c` that sets the same flag.

`gBattleSceneFrameCount` counts the frames the battle has run. `battleSceneFrameCountGet` returns it to the battle code that times things in frames.

The flowchart shows one battle frame.

```mermaid
flowchart TD
    A["battleSceneLoop"] --> B{"battleSoftResetPressed?"}
    B -- yes --> Z["leave the loop<br/>gSoftResetPressed = 1"]
    B -- no --> C["pxySetFieldMode(1)<br/>pxyEnableFlag8<br/>battleMapColorApply"]
    C --> D["sbRunThreads<br/>(battle scripts)"]
    D --> E["battleRunUpdateAll<br/>callback slots, tasks,<br/>map records, unit sides"]
    E --> F["slotSetAllPaused(0)"]
    F --> G["XenoActorDoit<br/>sefFrameUpdate"]
    G --> H["battleCameraUpdate<br/>(camera director in main)"]
    H --> I["XenoActorDisp<br/>sceneFrameUpdate"]
    I --> J{"battleSceneIsDone?"}
    J -- yes --> Z2["leave the loop"]
    J -- no --> K["gBattleSceneFrameCount++"]
    K --> L["xglSleep"]
    L --> B
```

The update hooks run before the actors are updated, so a unit command that moves an actor or changes its motion phase in a frame is seen by `XenoActorDoit` in the same frame. The camera director runs after the actors, so a camera shot always frames the actor positions of the current frame.

## Slot tables

Every piece of live battle state is kept in one of a few fixed tables in the data of `OV02`. Each entry of every table starts with the same 12-byte header.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `int` | flags | Bit 0x1 (`BATTLE_SLOT_CLAIM`): the entry is in use. Bit 0x2 (`BATTLE_SLOT_SKIP_UPDATE`): the update sweep skips it. Bit 0x4 (`BATTLE_SLOT_SKIP_DRAW`): the draw sweep skips it |
| +0x04 | function pointer | update hook | Called by the update sweep with the entry as argument |
| +0x08 | function pointer | draw hook | Called by the draw sweep with the entry as argument |

The helpers in `src/ov02/battle_slot.c` work on any entry with that header. `battleSlotClaim` sets the flags word to 1 and returns 1 when the claim bit was clear before, and 0 when the entry was already in use. `battleSlotClear` and `battleSlotRelease` zero the three words, which frees the entry and removes both hooks. A table's claim function walks its entries from the first and returns the first entry that `battleSlotClaim` accepts, or 0 when the table is full. A sweep walks all entries and calls the hook of every entry whose claim bit is set and whose skip bit is clear.

The tables of the engine are these. The addresses are those of the overlay's data.

| Table | Address | File | Entries | Entry size | Holds |
| --- | --- | --- | --- | --- | --- |
| `battleCallbackSlotTable` | `0x00ABFA70` | `src/ov02/battle_slot.c` | 2 (`BATTLE_CALLBACK_SLOT_COUNT`) | 0x60 | General callback slots. The step stack of the battle step chain lives in one of them |
| `battleTaskTable` | `0x00ABFB30` | `src/ov02/battle_task.c` | 32 | 0x1C | Small tasks: unit fades and the virtual pad task |
| `gBattleMapRecords` | `0x00ABFEB0` | `src/ov02/battleMapRecords.c` | 2 | 0x60 | Map records (`BattleMapRecord`) |
| `gUnitSideSlotTable` | `0x00ABFF70` | `src/ov02/unit_side_table.c` | 9 (`UNIT_SIDE_COUNT`) | 0x310 | Battle units (`BattleUnit`) |

The callback slot table has its own claim and release (`battleCallbackSlotClaim`, `battleCallbackSlotRelease`), its clear (`battleCallbackSlotsClear`) and its update sweep (`battleCallbackSlotsRunUpdate`). It also has a draw sweep (`battleCallbackSlotsRunDraw`), which nothing in the overlay calls.

The task table is handled by `battleTaskClaim`, `battleTaskRunUpdate`, `battleTaskRunDraw` and `battleTaskClearAll` in `src/ov02/battle_task.c`. The release of a task, `battleTaskRelease`, sits in `src/ov02/battleMapRecords.c` next to the map record functions. A task entry is 0x1C bytes: the 12-byte header and four free words that the owner uses as it likes. The unit fade task (below) is the clearest example.

The map record table is handled by `battleMapRecordClaim`, `battleMapRecordsUpdate`, `battleMapRecordsDraw` and `battleMapRecordsClear`, also in `src/ov02/battleMapRecords.c`. Its entries use the `CallbackSlot` size of 0x60 bytes.

The unit side table is handled by `unitSideClaim` and `unitSideRelease` in `src/ov02/unit_side_table.c`. An entry is 0x310 bytes. The first 0xC bytes are the header and the rest is the `BattleUnit` body, so `unitSideClaim` returns a `BattleUnit` pointer to the start of the entry. Nine entries are available for eight unit table places, so a unit can be created before the old unit of the same place has released its entry.

`src/ov02/unit_side_table.c` also declares a 64-entry table `objSlotTable` with 0xB0-byte entries (`OBJ_SLOT_COUNT`). No source file defines that table and no code sweeps it.

Three functions in `src/ov02/unit_side_table.c` work on all tables at once.

| Function | What it does |
| --- | --- |
| `battleRunUpdateAll` | Update sweep of the callback slots, the tasks, the map records and the unit sides, in that order. Called once a frame by `battleSceneLoop` |
| `battleRunDrawAll` | Draw sweep of the map records, the unit sides and the tasks. Nothing in the source calls it |
| `battleResetCallbacksAndTables` | Clears the callback slots (`battleCallbackSlotsClear`), then the tasks, the map records and the unit sides (`battleClearTaskAndSlotTables`) |

The release of a map record entry is `battleMapRecordRelease`, which also sits in `src/ov02/unit_side_table.c`. It calls `battleSlotRelease` without an argument, so the entry it frees is whatever value the caller left in the argument register. Its only caller is `battleMapRelease`, which has the record in that register at the time of the call.

Since the draw sweep has no caller, the draw hooks of the tables do not run from the battle loop. The draw of a battle frame is done by `XenoActorDisp` and `sceneFrameUpdate`, which draw the actors that the update hooks moved.

The diagram shows the four tables and what lives in their entries.

```mermaid
flowchart LR
    subgraph CB["battleCallbackSlotTable<br/>2 x 0x60"]
        CB0["slot 0<br/>step stack"]
        CB1["slot 1"]
    end
    subgraph TK["battleTaskTable<br/>32 x 0x1C"]
        TK0["fade tasks"]
        TK1["virtual pad task"]
    end
    subgraph MS["gBattleMapRecords<br/>2 x 0x60"]
        MS0["map record"]
    end
    subgraph US["gUnitSideSlotTable<br/>9 x 0x310"]
        US0["BattleUnit<br/>update: unitTickCommandQueues"]
    end
    U["battleRunUpdateAll"] --> CB
    U --> TK
    U --> MS
    U --> US
```

## The step stack

The battle flow (setup, turns, actions, results) is a chain of step functions. The chain is held by a `SaveStack` (declared in `include/ov02/battle_turn_order.h`), which `battleStackNew` in `src/ov02/battleStepStack.c` takes from the callback slot table. The stack is therefore a callback slot, and the word at +0x04 that holds the current step is the slot's update hook. The update sweep of the callback slots calls the current step once a frame with the stack as its argument. The steps themselves are on [Battle system](battle.md).

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `int` | `unmodeled_00` | The slot flags word, set to 1 by the claim |
| +0x04 | `SaveStackStep` | `step` (also `top`) | The current step, called each frame as the slot's update hook |
| +0x08 | `int` | `unmodeled_08` | The slot's draw hook word, zeroed by `battleStackNew` |
| +0x0C | `int` | `unmodeled_0c` | The step saved by a push from depth 0 |
| +0x10 | `int[19]` | `cells` | Four levels of five cells (the first level shares its saved-step cell with +0x0C) |
| +0x5C | `int` | `count` | The depth, 0 to 3 |

Each level has `SAVE_STACK_LEVEL_CELLS` (5) cells. Cells 0 to 3 of a level are local variables of the step that runs at that level. `battleStackGetSlot` and `battleStackSetSlot` (in `src/ov02/battle_turn_order.c`) read and write cell `count * 5 + n`. Cell 4 of a level (the cell just before the next level) keeps the step that a push from the next depth saved. There are `SAVE_STACK_LEVELS` (4) levels.

The four stack functions work like this.

| Function | What it does |
| --- | --- |
| `battleStackNew` | Claims a callback slot, sets `count`, `step` and the word at +0x08 to 0, returns the stack or 0 when no slot is free |
| `battleStackSetSuccessorStep` | Stores a new current step. The next sweep calls it |
| `battleStackPush` | Saves the current step in `cells[depth * 5 - 1]`, increments the depth and makes the pushed step current. When the new depth would reach 4, the depth is held at 3 and the current step is not replaced |
| `battleStackPop` | Decrements the depth and restores the step saved by the matching push. A pop at depth 0 leaves the depth at 0 and does not change the step |

A step moves the battle on by calling `battleStackSetSuccessorStep` with the next step. A step that needs a sub-flow (for example the action phase inside a turn) pushes the first step of the sub-flow, and the last step of the sub-flow pops to return to the step that pushed it. Because the locals of each level are separate, a pushed sub-flow does not overwrite the cells of the step it returns to.

```mermaid
sequenceDiagram
    participant Sweep as battleCallbackSlotsRunUpdate
    participant Stack as SaveStack
    participant A as step A (depth 0)
    participant B as step B (depth 1)
    Sweep->>Stack: call step (A)
    Stack->>A: A(stack)
    A->>Stack: battleStackPush(B)<br/>cells[-1] = A, count = 1
    Sweep->>Stack: next frame: call step (B)
    Stack->>B: B(stack), cells[5..8] are its locals
    B->>Stack: battleStackPop<br/>count = 0, step = A
    Sweep->>Stack: next frame: call step (A)
    Stack->>A: A continues with cells[0..3]
```

## The map record

The second table of 0x60-byte entries, `gBattleMapRecords`, holds `BattleMapRecord` entries (`include/ov02/battleMapRecord.h`). Each record holds the model of the battle map, and `battleMapRecordCreate` creates one. In a character battle, the step `battleStepBuildFormation` (in `src/ov02/scene_load.c`) calls `battleMapRecordCreate(battleMapNumberGet())` and then `battleMapModelBind`, which binds the model loaded under pool tag `POOL_TAG_MAP_MODEL` (`0xCF010001`, the 0x120000-byte block described in [Model loading](#model-loading-and-pool-blocks)). In an E.S. battle, `src/ov02/robo_map.c` (its assert names the original file `"robo_map.euc.c"`) calls `battleMapRecordCreate` with the model name of the map. The value that `battleMapNumberGet` returns, `gBattleMapNumber`, is therefore the number of the battle map: it is 1 by default, the battle debug start in `src/ov02/test.c` sets it to 38 with `battleMapNumberSet`, and `mapModelKeyMake` turns it into the file key `0x01010000 + map`. The E.S. battle in `src/ov02/robo_battle.c` makes the same key from the same value.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `int` | `flags` | Slot flags (`BATTLE_SLOT_*`) |
| +0x04 | function pointer | `update` / `callback` | Update hook, cleared by `battleMapRecordInit` |
| +0x08 | function pointer | `draw` / `initWord08` | Draw hook, cleared by `battleMapRecordInit` |
| +0x0C | `unsigned int` | `initWord0C` | Cleared by `battleMapRecordInit`, otherwise unused |
| +0x10 | `void *` | `initArgument` | The spawn argument: the map number or the map model name |
| +0x14 | `XenoActor *` | `actor` | The actor that draws the map |

The functions of `src/ov02/battleMapRecord.c` handle that record.

| Function | What it does |
| --- | --- |
| `battleMapRecordCreate` | `battleMapRecordInit` plus `battleMapActiveInsert`. Returns the record or 0 |
| `battleMapRecordInit` | Claims a record with `battleMapRecordClaim`, stores the argument, clears the hook words and allocates the actor |
| `battleMapAllocActor` | `XenoActorAlloc`, sets `ACTOR_STATE_HIDDEN`, puts the actor at the origin and sets `rotation.y` from `batMapAngleGet` (the map angle, see [Light and fog](#light-fog-and-the-map-angle)) |
| `battleMapRelease` | Frees the record, releases the actor and removes the record from the active entry |
| `battleMapShowActor`, `battleMapHideActor` | Clear or set `ACTOR_STATE_HIDDEN` on the map actor |
| `battleMapActiveGet` | Returns the address of the single active entry `gBattleMapActive` |
| `battleMapActiveInsert`, `battleMapActiveRemove` | Fill or empty that entry and keep its count |
| `battleMapNumberSet`, `battleMapNumberGet` | The map number |
| `battleMapColorStore`, `battleMapColorApply` | The map colour, white (1.0 in all four channels) after `battleMapReset`. The `mapColor` native stores it |
| `rnd` | `xglSRand() % (n + 1)`, a random number from 0 to n |
| `battleRollPercent` | Returns 1 when `p >= rnd(99) + 1`, so a percentage p succeeds p times in 100 |

`battleMapModelBind` (in `src/ov02/battle_model_load.c`) locates the payload of the map file and points resources 0 and 1 of the actor at its first and second parts. When the payload has a fourth part, that part is handed to `soundSlotLoadEvent`: the map file carries the sound bank of its own map sounds, which goes to the event slot of the [battle sound slots](#battle-sound).

During an action session the map can be hidden and shown by effect flags. `actionApplyActorFlags` in `src/ov02/actionSession.c` shows the map record when the attacking actor's effect flags carry 0x80 and hides it when they carry 0x100. An effect can in this way remove the map for part of an attack and bring it back afterwards.

## Battle units

A battle unit (`BattleUnit`, `include/ov02/unit_tbl.h`) is one fighter on the field, a party member or an enemy. It is an entry of the unit side table, so it begins with the slot header, and it owns the unit's command queue, its actors and its movement vectors. The battle stats of the unit (`BattleStats`, 0xE8 bytes, `include/main/battle_stats.h`) live in a separate pool and are linked by pointer. `battleEntryAcquire` in `src/ov02/calc.c` takes them from `gBattlePoolA` (10 entries, keys below 18) or `gBattlePoolB` (5 entries, enemies), both in the overlay's data. The meaning of the stats fields is on [Battle system](battle.md).

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x000 | `int` | flags | Slot flags |
| +0x004 | function pointer | update hook | `unitTickCommandQueues`, which runs the unit's command queue each frame |
| +0x008 | function pointer | draw hook | `unitActorSetKey`, which samples the key range of the unit's motion actor (`scWaterCrossingSample(motionActor, lookupKey)`) |
| +0x00C | `unsigned int` | `targetingFlags` | Unit state bits, see the next table |
| +0x010 | `CommandQueue` | `commandQueue` | The queue header (0x18 bytes) |
| +0x028 | | | 8 bytes that no function of the game reads or writes |
| +0x030 | `unsigned char[]` | `commandQueueStorage` | The queue entries: 32 entries of 0x14 bytes, 0x280 bytes up to +0x2B0 |
| +0x2B0 | `BattleStats *` | `stats` | The unit's battle stats |
| +0x2B4 | `XenoActor *` | `motionActor` | The actor of the unit's body |
| +0x2B8 | `XenoActor *[4]` | `children` | Child actors: weapons and the attached template actor (child 3) |
| +0x2C8 | | | 8 bytes that no function of the game reads or writes. They fill the space up to `stepVectors`, which starts on a 16-byte boundary |
| +0x2D0 | `AlignedVector4[3]` | `stepVectors` | Velocity, acceleration and target of the short step |
| +0x300 | `FadeTask *` | `fade` | The running fade task, 0 when none runs |

The bits of `targetingFlags` are used all over the battle code. The values below are those set and tested by the engine files.

| Bit | Name in the source | Meaning |
| --- | --- | --- |
| 0x0001 | `BATTLE_UNIT_COMMAND_ACTIVE` | A unit command is running. Set by the command runner, cleared by the finishing commands |
| 0x0002 | `BATTLE_UNIT_HIDDEN` | The unit's actors are hidden (`unitSetDrawFlagTree`) |
| 0x000C | | Set on every enemy by `unitEnemyCreate` |
| 0x0010 | | Set by command 9 (`unitCmdFinishFlagged`) |
| 0x0080 | | Set by command 23 (`unitCmdResetPlacement`), cleared at the end of a session |
| 0x0100 | | Hit reaction latch: a hit with target kind 0 is applied only once per session |
| 0x0200 | | Second reaction latch, cleared together with 0x100 at the end of a session |
| 0x0400 | | The unit faces away |
| 0x0800 | | Tested by the `boostAct` native |
| 0x1000 | | `unitResetMotion` keeps the motion position |
| 0x2000 | | Set by command 27 (`unitCmdStartCode7`) |
| 0x4000 | | Set together with 0x8000 when an enemy has vanished |
| 0x8000 | `BATTLE_UNIT_UNTARGETABLE` | The unit cannot be targeted: it has vanished or left the battle. Target pickers, menus and natives skip it |

### Creating and releasing units

Units are created by `src/ov02/unit_cmd.c`. `unitPlayerCreate(id)` creates a party unit on side 0 and stores the unit table slot that `unitTblSet` gives back in `stats->tblSlot`. `unitEnemyCreate(id)` does the same on side 1 and sets bits 0xC of `targetingFlags`. It sets those bits before it checks the unit for 0, so a failed enemy creation writes to address 0x0C.

`unitCreate(id, side)` does the common work:

1. `unitSideClaim` takes a free entry of the unit side table. When none is free the function returns 0.
2. The update hook becomes `unitTickCommandQueues` and the draw hook `unitActorSetKey`. `targetingFlags` is cleared.
3. `commandQueueInit` prepares the queue with the storage at +0x30 and a capacity of 32 entries.
4. `battleEntryFindByKey(id)` looks for an existing stats entry of that unit id, and `battleEntryAcquire` binds one to the unit. When no stats entry can be had the function returns 0. When the entry is new, `unitSideInitEntry` fills it from the battle data file.
5. `waitWeight` is set to 1 and `soundSlot` to -1 (no voice slot yet).
6. `unitCreateActors` allocates the actors.

`unitCreateActors` allocates the motion actor with shadow kind 2, the value 0.5 at actor offset +0xA0, alpha 0 and draw flags 8, so a new unit is invisible until its first fade or motion. For each of the four weapon ids in the stats whose texture base `weaponModelFileKeyGet` is not 0, a child actor is allocated with alpha 0. The weapon models are bound later by `unitModelBind`.

`unitReleaseResources` takes a unit down: `unitSendAttackSefs` releases its effects, the child actors and the motion actor are released, party units release their move effect records (`srsReleaseEffectRecordsByKey(sequenceIndex << 12, 1)`), the side table entry is freed and the unit leaves the unit table. `unitReleaseSoundAndResources` first frees the voice slot of a party unit (`unitSoundSlotRelease`).

### Placement and the short step

Positions in the battle data and in scripts are in hundredths. `unitSetPositionPercent(unit, x, z)` puts the motion actor at `(x / 100, 0, z / 100)` and wraps its rotation. `unitSetTargetPercent` stores a target x and z in the stats, and `unitSnapActorToTarget` moves the actor to the stored z. When the actor plays motion slot 14 or 15, the snap also switches it to motion phase 0x13. `unitSetFacing` sets the y rotation and clears x and z.

`unitActorNudgeZ` moves a unit forward on z: by 2.0 for a party unit and by twice the actor's z scale backwards for an enemy. It does nothing while the actor plays motion slot 0x12.

The short step is the small step forward that a unit makes when it acts. `unitSetupShortStep(unit, reverse)` sets the target to the current position plus 0.5 on z for a party unit or minus 0.5 for an enemy (the other way when `reverse` is set), the velocity to a quarter of that distance per frame and the acceleration to 0. `unitUpdateShortStep` adds the acceleration to the velocity and the velocity to the position each frame. It reports arrival when the position equals the target, when it has passed the target in the direction of travel or when it is within 0.000001 of it, and then snaps the position onto the target. With a velocity of a quarter of the distance, the step takes four frames.

`unitSetDrawFlagTree` hides a unit: `ACTOR_STATE_HIDDEN` on the motion actor and on every child, and `BATTLE_UNIT_HIDDEN` on the unit. `unitClearDrawFlagTree` undoes this and also clears `ACTOR_STATE_FADING`.

### The unit table

`src/ov02/unit_tbl.c` keeps `unitTbl`, eight unit pointers. Places 0 to 2 are the party and places 3 to 7 the enemies. `unitPlNum` and `unitEnNum` count the occupied places of each side.

| Function | What it does |
| --- | --- |
| `unitInit` | Empties the table and both counts |
| `unitTblSet(side, unit)` | Puts the unit in the first free place of its side and returns the place, or -1 when the side is full. A party unit also counts its id with `counterBlockIncrementById(lookupKey)` (the battle counters of the [test play dump](#the-test-play-dump)) |
| `unitTblRemove(unit)` | Clears the unit's place and decrements the count of its side |
| `unitTblGet(side, &table)` | Gives the start of a side and returns its size: 3 for side 0, 5 for side 1, all 8 places for side 2 |
| `unitTblEntryGet(index)` | Returns the unit at a place, 0 to 7. The bound check is `count < index`, so the index 8 passes it and reads past the table |
| `unitLiveNumGet(side)` | Counts the units of a side that are targetable, plus the untargetable ones that have bit 1 or bit 2 of stat row 1 set |
| `unitCountCommandActive(side)` | Counts the units of a side that are running a command |
| `unitPlNumGet`, `unitEnNumGet` | The two counts |

The script natives address units by their place number in this table. That number is also kept in `stats->tblSlot` and is the actor slot number of the camera director (slots 0 to 2 party, 3 to 7 enemies).

```mermaid
flowchart LR
    subgraph T["unitTbl[8]"]
        P0["0"] --- P1["1"] --- P2["2"]
        E3["3"] --- E4["4"] --- E5["5"] --- E6["6"] --- E7["7"]
    end
    P0 -.-> U0["BattleUnit<br/>in gUnitSideSlotTable"]
    U0 --> S0["BattleStats<br/>gBattlePoolA or gBattlePoolB"]
    U0 --> A0["motionActor"]
    U0 --> C0["children[4]"]
    U0 --> Q0["command queue<br/>32 x 0x14"]
```

## Unit command queues

Every unit has a queue of unit commands. The battle code pushes commands into it ("play the attack motion", "wait 31 frames", "fade out and release") and the unit's update hook runs them one after the other, one or more each frame. The queue code is in `src/ov02/command_queue.c` and `include/ov02/command_queue.h`.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `void *` | `entryStorage` | The entry array |
| +0x04 | `int` | `cursor` | Index of the entry being run |
| +0x08 | `int` | `limit` | Index of the last pushed entry, -1 when empty |
| +0x0C | `int` | `entryCapacity` | Number of entries the storage holds |
| +0x10 | `int` | `commandSteps` | Steps the running command has taken, 0 until its start has run |
| +0x14 | `int` | `commandWaitFrames` | Frames the running command has waited |

`commandQueueReset` sets the cursor to 0, the limit to -1 and both counters to 0. `commandQueuePush` increments the limit and copies one 0x14-byte entry into place only when the new limit is below the capacity, so a push into a full queue is lost. `commandQueueNext` returns the entry at the cursor, or resets the queue and returns 0 once the cursor has passed the limit. `commandQueueAdvance` moves the cursor on. `unitCommandQueuePush`, `unitCommandQueueReset` and `unitCommandQueueDone` in `src/ov02/unit_cmd.c` are the unit versions.

A queue entry is a `BattleUnitCommand` (declared in `include/main/saveScreen.h`). Only the first 0x14 bytes are copied into the queue.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `int` | `command` | The unit command number, 0 to 28 |
| +0x04 | `int` | `state` | A pointer to a `CombatCommand` record for commands 1 and 2, otherwise a phase or 0 |
| +0x08 | `int` | `code` | A motion code, a voice code or a frame count, depending on the command |
| +0x0C | `int` or `BattleUnit *` | `arg` | A wait flag or the owner unit |
| +0x10 | `BattleUnit *` | `faceTarget` | The unit to face, or a packed kind and flag for command 11 |

### The command runner

`unitCommandQueueRun` is the whole runner. It loops while the queue has an entry:

1. A command number of 29 or more (`UNIT_COMMAND_COUNT` is 0x1D) clears both counters, advances the queue and returns 0.
2. A command other than 0 that has not waited yet sets `BATTLE_UNIT_COMMAND_ACTIVE` on the unit.
3. The handler from `gUnitCommandHandlers` is called. When it returns 0 the command is not done: `commandWaitFrames` goes up by one and the runner returns 1 for this frame.
4. When it returns nonzero the counters are cleared, the queue advances and the loop goes on with the next command in the same frame.

Commands that finish at once therefore chain in one frame, and a command that waits holds the queue until it is done. The table `gUnitCommandHandlers` has 32 entries, of which the last three are 0.

Most handlers follow the same pattern. On the first call `commandSteps` is 0: they start something (a motion phase, a sound, a fade) and increment `commandSteps`. On later calls they test whether the thing is over (the actor's motion is done, a frame count is reached) and return 1 when it is.

```mermaid
stateDiagram-v2
    [*] --> Empty
    Empty --> Running: unitCommandQueuePush
    Running --> Running: handler returns 1<br/>advance, next command same frame
    Running --> Waiting: handler returns 0<br/>commandWaitFrames++
    Waiting --> Running: next frame
    Running --> Empty: cursor past limit<br/>queue reset
    Running --> Empty: number >= 29<br/>advance, return 0
```

### The 29 unit commands

The handlers are in `src/ov02/unit_cmd.c`, except command 24 in `src/ov02/unit_cmd_vanish.c`. "Phase" means a motion phase set with `unitSetMotionPhase` (see [Motion phases](#motion-phases)). "Sound slot n" means `unitSoundSlotStart(unit, n)`, voice n of the unit's voice bank. "Selector" is the face selector of the actor.

| No. | Handler | What it does |
| --- | --- | --- |
| 0 | `unitCmdNoop` | Nothing. Done at once |
| 1 | `unitCmdStartSlotCode` | Takes `state` as a `CombatCommand` record and starts the phase in its `code` byte. When the actor's motion is done, a record with flag 0x20 sets phase 1, and the command ends |
| 2 | `unitCmdStartSlotCodeRefresh` | The same, but the end refreshes the phase by health with `unitRefreshPhase` |
| 3, 4 | `unitCmdRefreshPhaseWait`, `unitCmdRefreshPhaseWait2` | Refresh the phase, then wait 31 frames (0x1F) |
| 5 | `unitCmdDeadMotionWait` | Start the dead motion (`unitStartDeadMotion`) and wait until the actor is done |
| 6 | `unitCmdRelease` | Phase 0xB and a fade out. When the fade is over, `unitReleaseSoundAndResources` |
| 7 | `unitCmdFadeOut` | For a party unit phase 0xB. Fade out, reset stat rows 0 and 1, release the unit's effects. When the fade is over, hide a party unit, clear the active bit and set `releaseSide` of the advance block to 1 for the party or 2 for an enemy |
| 8 | `unitCmdFinish` | Refresh the phase, clear the active bit |
| 9 | `unitCmdFinishFlagged` | Set bit 0x10, then as command 8 |
| 10 | `unitCmdStartCodeA` | Phase 0xA, then wait for the actor |
| 11 | `unitCmdSlotMotionStep` | The reaction motion. `faceTarget` holds a packed kind and flag. A short z step plays, and face kind 2 adds `unitActorNudgeZ` and phase 0x12 |
| 12 | `unitCmdWaitClearActive` | Phase 6 and sound slot 1 |
| 13 | `unitCmdShortStep` | Phase 7, sound slot 2 and the short step forward |
| 14 | `unitCmdStartMotionSef` | Defeat: see below |
| 15 | `unitCmdStartCode` | Phase `state`. Waits for the actor when `code` is set |
| 16 | `unitCmdPoseArrive` | The arrival pose. A party unit not at a quarter of its HP plays sound slot 9 and phase 0x14, an enemy phase 1. Stat rows are reset and the break value set to 0. Waits 70 frames (0x46), or 100 (0x64) at a quarter of HP |
| 17 | `unitCmdClearActive` | Clears the active bit |
| 18 | `unitCmdSoundWaitRefresh` | Phase 0x12 and voice kind 11 (`rec`). Then clears the untargetable and active bits, restarts the unit's action effects (`battleUnitRefreshActionCode`) and refreshes the phase. This is the recovery of a unit |
| 19 | `unitCmdSetupPhaseActor` | Phase 9, selector 4, the effect `(0x136, 0x11)` on the unit and sound slot 3. At the end selector 0 |
| 20 | `unitCmdPlayCodeSound` | Phase 8, selector 0xD. Codes 0x41 to 0x44 play sound slots 4 to 7, other codes sound slot 3 |
| 21 | `unitCmdPlayOwnerSound` | Phase 5. If the battle slot record of `code` has flag 1, sound slot 8 when the owner is the unit itself, else sound slot 9 |
| 22 | `unitCmdPlayMotionAndWait` | Phase 4, sound slot 0x11 |
| 23 | `unitCmdResetPlacement` | Puts the actor at z -2.0 with rotation 0, phase 1, sets bit 0x80 |
| 24 | `unitCmdVanish` | The vanish of a defeated enemy, see below |
| 25 | `counterReachesLimit` | Waits until `commandWaitFrames` reaches `code`. A plain frame wait |
| 26 | `unitCmdSessionTryEnd` | Calls `actionSessionTryEnd`: waits until the running action session can end |
| 27 | `unitCmdStartCode7` | Phase 7, sets bit 0x2000, waits 24 frames (0x18), refreshes the phase |
| 28 | `unitCmdFaceCutInsFree` | Calls `faceCutInsAllFree` (in `src/ov02/kaogura.c`), which returns 1 when no face cut-in record is in use. The handler is declared without a return value, but its body is only that call, so the value the dispatcher reads is the result of `faceCutInsAllFree`: the command waits until the face cut-ins are over |

Command 14, `unitCmdStartMotionSef`, plays the defeat of a unit. The low two bits of the stats' `motionFlags` choose the face selector (15, 14 or 13) and a voice (40, 42 or 41). When `motionFlags` has bit 0x80 the unit plays phase 17 and sound slot 8, otherwise phase 19 and selector 10. The unit's stat rows are reset, except that a party unit keeps bits 1 and 2 of row 1, the same two bits that `unitLiveNumGet` counts. An enemy (key 18 or more) without bit 0x80 gets the defeat effect `(310, selector)`, the default voice and is hidden. Enemy key 179 with bit 0x80 gets the effect `(728, 10)`. Voice kind 10 (`dead`) is played. On later frames a unit with bit 0x80 sets phase 37 when its actor is done or after 321 frames, and other units wait until the defeat effect group `0x136000 | selector` is gone from the actor (`sefGroupHasMatch`). An enemy without bit 0x80 is released at the end.

### The vanish of an enemy

Command 24, `unitCmdVanish` in `src/ov02/unit_cmd_vanish.c`, removes a defeated enemy with an after-image effect. On its first call it sets up the motion actor: draw flag 0x800, reset flag 1, a shadow value of 0.5 with a shadow count of 3, a sweep speed of 1, a third shadow value of 1, sweep phase 0 and move state 2. The child actors are hidden, the unit's effects are released, the shadow kind is set to 0 and sound effect 0x31 starts. These actor fields drive the trail and sweep drawing of the actor, described on [Actors](../libraries/actors.md).

After 91 frames (0x5B) the command finishes the removal: `vpadUnitPanelClear` removes the unit from the HUD panel, `boostGridRemove` removes it from the turn order, its stat rows are reset and its break value set to 0, the unit is hidden, and `targetingFlags` gets 0x8000 and 0x4000 with the active bit cleared.

### The unit fade

A fade is a battle task. `unitFadeOutStart` claims a task entry and fills its four free words as a `FadeTask`:

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `int` | flags | Task slot flags |
| +0x04 | function pointer | update hook | `unitFadeOutStep` |
| +0x08 | function pointer | draw hook | Not used |
| +0x0C | `BattleUnit *` | unit | The unit that fades |
| +0x10 | `float` | progress | Starts at 1.0 |
| +0x14 | `float` | step | 1/15 |
| +0x18 | `float` | | Not used by the fade functions |

The task stores itself in `unit->fade` and sets `ACTOR_STATE_FADING` and alpha 1.0 on the unit's actor and on every child actor. Each frame `unitFadeOutStep` lowers the progress by the step and writes it to the alpha of the actor and of the children. A fade therefore lasts 15 frames. When the progress reaches 0 the alphas are set to 0, the task frees its entry and `unit->fade` is cleared. Commands 6 and 7 wait until `unit->fade` is 0 again.

## Motion phases

The body of a unit plays motions from motion table 0 of its actor. The battle code names a motion by its phase number, which is the motion slot plus one. `src/ov02/unit_motion.c` holds the functions that pick and start phases.

`unitSetMotionPhase(unit, phase)` does the following:

1. Phase 0 does nothing.
2. When the actor already plays that phase from table 0, the call is ignored, except for phases 12 to 14 and 21 to 27, which restart.
3. Phases 1 to 3 and 37 clear reset flag 2 of the actor, every other phase sets it. Phases 1 to 3 are the standing motions, so reset flag 2 marks a motion that should not loop back to a stand by itself.
4. A channel value is chosen. It is 8.0 when the actor plays from table 0, its current motion is not slot 5 or slots 20 to 26, the new phase is not 10 or 11, and either the current motion is a standing motion (slots 1, 2 or 17) or the new phase is 2 or 3. Otherwise it is 0. The value is the blend length in frames of the animation library (see [Animation](../libraries/animation.md)): a unit that moves from one stand to another blends over 8 frames, while an attack starts at once.
5. `XenoActorSetMode(actor, phase - 1)` starts the motion. Every child actor that has an XAP resource (a weapon with its own motion) gets reset flag 2, channel value 0 and the same motion slot.

`unitSetupPhaseActor(unit, selector)` sets the face of a unit: unless reset flag 0x200 is set it enables channel B with the value 7.0, and then calls `XenoActorSetFaceMode`. The `faceSet` native calls it, which shows that the selector picks a face expression. Several unit commands set selectors (4, 5, 10, 13, 15 and others).

`unitRefreshPhase` puts a unit back into the right stand after an action:

| Condition | Phase | Selector |
| --- | --- | --- |
| The unit is dead and its motion slot is 0x1B to 0x24 (key minus one in 0x1C to 0x25) | 0x13 (lying) | unchanged |
| The unit is broken | 3 | 5 |
| A party unit, or an enemy with key 0x98 to 0xBA, at a quarter of its HP or less | 2 | 5 |
| Otherwise | 1 | 0 |

The other functions of the file:

| Function | What it does |
| --- | --- |
| `unitResetMotion` | Rebuilds the actor's buffers, sets channel value 0 and mode 0, resets the solver bodies. Without bit 0x1000 it sets the actor's first word to 0x14 and starts motion 0 at `rangeMin + tblSlot * (range * 0.125)`, so the eight units of the table do not breathe in step |
| `unitResetActor` | The same reset for a single actor without the start frame |
| `unitActorKeyNext` | The current motion slot plus one, that is the current phase |
| `unitStartDeadMotion` | Plays from motion table 1: slot 0 on the unit, slot i + 1 on child i, and child 3 is shown |
| `unitSetSlotMode` | Plays a slot of motion table 2 |
| `unitClearSlotCounters` | Clears the counters of the slot motions |
| `unitIsActorDone` | Whether the actor's current motion has ended |
| `unitSetModeMotion` | The mode motions of a command: the `unk_1F` slot of the record, or by mode 0 phase 0xC with sound slot 4, mode 1 phase 0xD or 0xE with sound slot 5, mode 2 phase 0xF with sound slot 6 or 0x10 with sound slot 7 |

The phases that the engine files use give a partial map of the motion slots of a unit model.

| Phase | Used by | Likely motion |
| --- | --- | --- |
| 1 | `unitRefreshPhase`, commands 1, 16, 23 | Normal stand |
| 2 | `unitRefreshPhase` | Stand at low HP |
| 3 | `unitRefreshPhase` | Stand while broken |
| 4 | command 22 | An action motion with a voice |
| 5 | command 21 | Reaction to an ally's skill |
| 6 | command 12 | An action start with voice 1 |
| 7 | commands 13, 27 | Step forward |
| 8, 9 | commands 20, 19 | Skill and item use |
| 0xA | command 10 | Queued only at the end of a party swap (kind 6), as a request to the unit record of the member who left, after the new member has been shown (see [Starting a session](#starting-a-session)). Which motion slot 10 of a character model holds is not visible in the code |
| 0xB | commands 6, 7 | Leaving the battle |
| 0xC to 0x10 | `unitSetModeMotion` | Mode motions |
| 0x12 | commands 11, 18 | Reaction, recovery |
| 0x13 | `unitRefreshPhase`, `unitSnapActorToTarget` | Lying down |
| 0x14 | command 16 | Arrival pose |
| 17, 19 | command 14 | Defeat |
| 37 | command 14 | After the defeat |

## Action sessions

An action session runs one action of one unit: the attack, an Art, an Ether, an item, a swap, from the moment the command is chosen to the last hit reaction. `src/ov02/actionSession.c` holds the session engine. The code works on every unit. The rules (who hits, how much, which status) are computed in the calculation files of [Battle system](battle.md). The engine turns their results into unit commands, camera shots, damage numbers and effects.

The engine has two queues besides the unit queues.

The primary queue `actionCommandSlots` holds up to 0x40 `ActionQueuedCommand` entries of 0x18 bytes (0x600 bytes). An entry is a unit pointer followed by a `BattleCommand` (kind, command, argument, target and one more word). The menus and the enemy thinking push into it. `actionCommandQueueRun` takes one entry at a time.

The secondary queue holds up to 0x30 `ActionStep` entries of 0x1C bytes (0x540 bytes). An entry names a step number and its arguments. `actionStepQueueRun` runs the steps through the table `gActionSecondarySteps`. A step number of 0x10 or more ends the run. A step that returns 0 is not done: its wait counter goes up and the run returns 1 for this frame. A finished step lets the queue advance.

| Step | Function | What it does |
| --- | --- | --- |
| 0 | `actionStepAlwaysReady` | Nothing, done at once |
| 1 | `actionStepUnitCommand` | Pushes a unit command into a unit's queue |
| 2 | `battleTargetUnitStep` | The target step of the turn code |
| 3 | `actionStateStep` | Runs the action state of the session |
| 4 | `battleReviveQueueTryClose` | Closes the status queue when it is empty |
| 5 | `battleExecDead` | Handles the units that died |
| 6 | `battleTurnEndUpdate` | The end of a turn |
| 7 | `battleReviveQueueWait` | Waits for the status queue |
| 8 | `unitStepModelLoad` | Starts loading the models of a unit entry that is swapped in (`actionDispatchDefault`). Steps 8 to 15 are in `src/ov02/battle_unit_steps.c` |
| 9 | `unitPlaceAt` | Creates the swapped-in party unit at the step's position, faces it to PI, binds its model and, when the bind succeeds, refreshes its phase and hides it |
| 10 | `unitStepWaitDisc` | Waits until no voice plays on the primary sound slot and CD read queue 3 is empty |
| 11 | `unitStepActionModelLoad` | Starts loading the action model named by the step |
| 12 | `unitStepActionModelBind` | For action kind 5 attaches the template actor, then binds the action model |
| 13 | `unitStepWaitVoiceBanks` | Waits until `soundSlotLoadUpdate` reports the voice banks loaded |
| 14 | `unitActionInitFromTable` | Restarts the action effects of the unit in the step's table slot and shows it |
| 15 | `menuWepSpPanelSetUnits` | Copies the key of every unit into `gMenuUnitKeys` and applies the panel slots of the HUD |

### Starting a session

`actionCommandQueueRun` looks at the kind of the queued `BattleCommand`. A unit that is untargetable is skipped.

| Kind | Handling |
| --- | --- |
| 1, 2 | Straight to `actionSessionStart` |
| 3 | First `calcStatGet(row 0, 0x400)` is tested. When it is set the unit cannot use this kind: message string 0x3F is shown and unit command 0x14 queued. When the record slot of the command is not usable, string 0x40 is shown. Then as kinds 4 and 5 |
| 4, 5 | Steps 0xB, 0xA, 0xC and 0xD are queued (load the action model, wait for the disc, bind it, wait for the voice banks), then `actionSessionStart` |
| 6 | A swap of a party member: a request, step 2, then steps 8, 0xA, 9, 0xD and 0xE (load the new member, wait, create and bind it, wait for its voices, show it), a request with command 0xA, step 0xF, `actionLinkActorToTarget` and `battleCameraSuspend(1)` |
| 7 | A request for every live unit of the side, `battleTextSceneEnd` and message string 0xD |
| 9 | A request and steps 6, 5, 7 and 4 |
| Other | A request only |

`actionSessionStart` builds the session in the record block of the battle (`battleRecordBlockGet` returns the `CombatSession`):

1. Step 2 is queued and the attacker is recorded as the first combatant.
2. `combatSessionPickTargets` fills the targets.
3. The unit command of the kind is queued: kind 1 command 0x16 unless the command record has flag 0x20, kind 2 command 0x13 with the camera shot `unitCamShotTargetSecondary`, kind 3 command 0x14 with its code and the shot `unitCamShotTargetLatched`, kind 4 command 0x15 and the shot `unitCamShotTargetLatchedSecond`.
4. A request is pushed. `combatSessionTargetEvades` decides for each target whether the action misses (outcome 0xC) or computes its outcomes.
5. Step 3 is queued and `unitPayCommandCost` takes the cost of the action from the unit.

`actionSessionBegin` opens the session: it starts screen filter command 0x29 through the scratchpad (`filterCutInStart`, the filter code is in `src/main/filter.c`), plays sound effect 0x23 and calls `battleCameraSuspend(1)`. That flag is the `suspended` byte of the battle mode block, so the camera director of the main executable stops while the session runs and the attack's own camera work takes over. `actionSessionSavePositions` saves the position and facing of every attacker and target, copies resource 4 (the motion data) of the first attacker into resource 6 of every target actor, and hides every unit that is neither an attacker nor a target, so an attack is played with only the units involved on screen.

### Hits and reactions

During the session the attack's effects call back into the engine through effect flags on the attacker's actor (the flags are set by the effect scripts, see [Effects](../libraries/sef.md)). `actionApplyHits` runs over the targets of the session each time the effect signals a hit:

1. `actionApplyActorFlags` and `actionApplySefFlags` read the flags of the attacker and the target.
2. When the target's actor has no hit flag (bit 1) the target is skipped. A target of kind 0 is hit only once per session (latch bit 0x100).
3. `battleUnitSetValueByKindSecondary` applies the value. When the target's actor has flag 0x10000000, `calcHitStateStep` moves the hit state on.
4. `actionQueueReaction` queues the reaction of the target.
5. The damage number is shown with a style built from the target kind word. The kinds are those of `COMBAT_KIND_*` in `src/ov02/calc_hit.c`. Kinds 1 (HP damage), 3 (EP damage) and 9 (Break gauge gain) show the result with `damageNumberShow` (or `damageNumberShowLevel` level 1 for a negative result, a heal) and add to the session total and hit count shown by `comboTotalSet`. Kinds 2 (HP healing), 4 (EP healing) and 10 (Break gauge loss) show the value at level 1, 2 and 3, and a second value at level 2 when the target has one. A Break gauge loss on a unit that is already broken shows nothing. Kinds 7 (HP drain) and 8 (EP drain) show a drain on the target and the gain on the attacker (levels 4 and 5). These numbers are drawn by the HUD, see [Battle HUD](battle-hud.md).
6. When a party attacker kills a target with a kind 4 command, `labelSlotBind` settles the target's numbers.

The effect flags that the engine reads are these.

| Flag | Meaning |
| --- | --- |
| 0x00000001 | A hit lands now |
| 0x00000008, 0x00000010 | On the target's actor: clear or set reset flag 1 of the target |
| 0x00000020 | On the attacker's actor: play the named voice of the command (`unitSoundPlayNamed`) |
| 0x00000080, 0x00000100 | On the attacker's actor: show or hide the battle map |
| 0x08000000 | The action is ready to go on |
| 0x10000000 | Step the hit state |
| 0x20000000 | On the target's actor: start the alternate sound (`soundSlotAlternateStart`) |

`actionQueueReaction` turns the outcome of a target into a unit command for that target. Outcomes 0xB and 0xD can be overridden by the target's state. A command record with the single-reaction flag queues the reaction only once per target (latch bit 0x200).

### Ending a session

`actionSessionTryEnd` (unit command 26) succeeds when the screen filter state reports that no filter slot is active (`filterCutInCapturing` returns 0) and one is inactive (`filterCutInIdle` returns nonzero). It then clears the pending flag, which lets the camera director run again. `actionSessionEnd` closes the session:

1. Every attacker gets its saved position and facing back, its queue is reset and command 8 (finish) pushed, bit 0x80 is cleared, its slot counters are cleared, the template actor is detached and the current sound slot is released.
2. For every target the saved position and facing come back and `calcBoostGain` adds the boost gain of that target to the attacker. When the boost stock grew, sound effect 0x21 plays, or 0x22 when the stock is now full. A pending reaction command 0xC at the head of the target's queue is dropped, command 8 is pushed, bits 0x300 are cleared and the target's action effects restart (`unitRestartAttackSefs`).
3. For every target of a kind other than 0, script event 2 is sent to the battle scripts with the target, the attacker and the command.
4. Every unit is snapped to its target z, and the units hidden by `actionSessionSavePositions` are shown again unless they carry bit 0x4000 (vanished).
5. `hudDamageMarkersSetVisible(0)`, `labelSlotsReset` and `sefReleaseUnflaggedRecords` clear the HUD state of the action and release its effects. `objectApplyLinkedValue(-1, 1)` and `objectApplyLinkedFlag(-1, 1)` undo the calls with 0 made when the positions were saved.

`battleUnitsFaceFront` runs once the turn order is done in round 0. It turns every unit that carries the facing-away bit 0x400 to angle PI for a party unit or 0 for an enemy, the two sides facing each other, and clears the bit. `actionAttachActor` and `actionDetachActor` put a template actor into child slot 3 of a unit (weapon 3, attached to a joint) for actions that need an extra model.

```mermaid
sequenceDiagram
    participant Menu as menu or thinking
    participant PQ as primary queue
    participant S as actionSessionStart
    participant SQ as secondary queue
    participant U as unit queues
    participant FX as effects
    participant Cam as camera director
    Menu->>PQ: push unit + BattleCommand
    PQ->>S: actionCommandQueueRun
    S->>SQ: step 2, step 3
    S->>U: unit command 0x13..0x16
    S->>Cam: unitTargetApply* (shot)
    U->>FX: motion and effect start
    FX->>S: hit flag 1 on the actor
    S->>U: reaction commands (actionQueueReaction)
    U->>S: command 26: actionSessionTryEnd
    S->>U: command 8 to every unit
```

## Equipment and stats of units

When a unit is set up for a battle, the equipment it carries changes its stats. `unitApplyEquippedItems` in `src/ov02/battle_unit_steps.c` walks the equipment by the kind of unit, and every equipment record names up to four pool items that `unitApplyPoolItem` applies.

| Unit keys | Equipment walked |
| --- | --- |
| 1 to 12 (characters) | The three accessories (records of the target section, `battleAccessoryEntryGet`), four items each. Then every experience flag 1 to 0x77 that `skillIsLearned` reports for the character applies the pool item of the same number |
| 13 to 17 (E.S.) | The ten disks (records of the motion section, `battleEsDiskEntryGet`), four items each |
| 18 and up (enemies) | The three extra items of the stats record (`extraEntries`) |

The experience record of a character (`gExpRecords`) holds one flag per pool item number from 1 to 0x77, so every flag that is set applies its pool item in every battle. These flags are the passive skills a character has learned: the skill board sets them with `skillLearn` when a node of kind 0 is learned, with the pool entry number of the skill (see [Party and growth](party-and-growth.md)).

A pool item (`ItemPoolEntry`, 0x14 bytes, section 0x38) has a kind, a value and a flags word. `unitApplyPoolItem` handles three kinds:

| Kind | Name | Effect |
| --- | --- | --- |
| 1 | `POOL_KIND_STAT` | The value is added to every stat whose bit is set in the flags, each clamped after the change |
| 4 | `POOL_KIND_RESIST` | The value names one element by its first set bit. The flags word becomes the resistance of that element when it is higher than the current one |
| 5 | | The value is ORed into the stats word at +0x28 when flags bit 1 is set, and into the word at +0x24 when bit 2 is set |

The stat bits of kind 1 and their limits are these.

| Bit | Stat | Range after the change |
| --- | --- | --- |
| 0x001 | Physical attack | 0 to 999 |
| 0x002 | Physical defence | 0 to 999 |
| 0x004 | Hit rate | 0 to 99 |
| 0x008 | Evade rate | 0 to 99 |
| 0x010 | Ether attack | 0 to 999 |
| 0x020 | Ether defence | 0 to 999 |
| 0x040 | Roll bias | 1 to 99 |
| 0x080 | Critical rate | 1 to 99 |
| 0x100 | Max HP | 0 to 9999 for keys below 13, 99999 for the E.S., 999999 for enemies |
| 0x200 | Max EP | 0 to 999 |
| 0x400 | Max break | 0 to 999 |
| 0x800 | Gauge percent | 0 to 100 |

`src/ov02/battle_unit_slots.c` holds more unit helpers:

| Function | What it does |
| --- | --- |
| `unitPlNumUpdate`, `unitEnNumUpdate` | Refresh the party and enemy counts of the battle |
| `unitActorTableBuild` | Fills `gUnitActorTable` (10 entries) with the units' actors |
| `unitMotionResultGet` | For one of the first eight places: the unit's percent size over 100, the y of its scaled vector and the address of its `motionActor` field. The camera director reads it in character battles (as `func_A86CB8` in `src/main/battleMode.c`) |
| `unitMotionFlagBitsGet` | The size bits 0x300 of the stats' `motionFlags` for one of the first eight places |
| `unitGetValueById` | The stats of a unit id from 1 to 0xC2 |
| `battleEntryEquip` | Puts one item into a stats entry by kind: 2 weapon, 3 armor, 4 accessory (3 places), 5 frame, 6 generator, 7 CPU, 8 disk (10 places). Kinds 5 to 8 are the E.S. parts |
| `unitEtherCostGet` | Whether a unit can pay the cost of an entry |
| `unitUseEtherOnTargets` | Uses an entry outside a battle, on the target or on every member of the party roster |
| `unitUseItemOnTargets` | Uses a battle slot on its target, or on a range of units when it targets the party: units 13 to 16 when `readyFlags` has bit 0x10, else 1 to 10 |

`src/ov02/battle_unit_panel.c` connects units to the HUD panels. `sceneEnableBlockFlags` and `sceneDisableBlockFlags` turn the scene state flags 0x40 and 0x1000 on and off (the second also clears the scene slots). `vpadUnitPanelHighlight` marks one unit on the HUD: it sets the slot value of its actor (level 2 for the party, 0 for enemies), flags its index among the present units and flags the row of the turn grid where it stands. `sceneResetAndRun`, `sceneActorResetFlags`, `sceneResetBlockFlags` and `sceneRunDefault` are variants that clear the slots first or highlight without clearing. The scene slots and flags are described on [Battle HUD](battle-hud.md).

## Model loading and pool blocks

Battle models are loaded from the `X3` archives with the `xc` loader into blocks of the memory pool (see [Files and resources](../architecture/files-and-resources.md) and [Memory](../architecture/memory.md)). A pool block carries two tag words. Tag word 1 says what the block is for and tag word 0 says which file key it holds, so a model that is already resident is not loaded again.

`battleModelBlocksAlloc` in `src/ov02/battle_model_load.c` reserves the blocks of the party and the map once. It is called by the battle start code with the other init calls (`src/ov02/test.c` shows the order). It allocates:

| Block | Size | Tag word 1 | Count |
| --- | --- | --- | --- |
| Map model | 0x120000 | `0xCF010001` (`POOL_TAG_MAP_MODEL`) | 1 |
| Party body | 0x70800 | `0xCF010100 + place` | 3 |
| Party motion | 0xB0000 | `0xCF020000 + place` | 3 |
| Party weapon | 0x10000 | `0xCF010200 + place * 16 + weapon` | 2 per place |

The allocation stops at the first block that does not fit. Together the blocks take 0x120000 + 3 × (0x70800 + 0xB0000 + 2 × 0x10000) = 0x4B1800 bytes of the pool.

The loaders choose between fixed blocks and new blocks by the unit kind:

| Function | What it does |
| --- | --- |
| `battleMapModelLoad(map)` | Loads the map file `0x01010000 + map` (`mapModelKeyMake`) into the map block, unless that key is already resident |
| `actionDispatchByKind(kind, place)` | Kinds below 0x12 (party and E.S.) go to `unitModelLoad`, the others (enemies) to `unitModelPreload` |
| `actionDispatchDefault` | `unitModelLoad` without the kind test |
| `unitModelLoad(kind, place)` | Loads the body file and the motion file of the kind into the fixed blocks of the place, and the weapon files into the weapon blocks, skipping resident keys |
| `unitModelPreload(kind, place)` | For enemies: loads the body and motion files with `xcLoadToPool`, which allocates a new block, and tags the blocks `0xCF040000 + place - 3` and `0xCF040100 + place - 3`. A key already resident or already waiting in CD read queue 3 is skipped |
| `unitModelBind(unit, kind)` | Binds a resident unit model to a unit, see below |
| `unitChildModelBind` | Binds a weapon or template model to a child actor and attaches it to the joint of the unit's actor with the same index |
| `actionModelLoad(kind, value)` | Loads the model of a special action into the fixed buffer at 0x980000: kind 3 key `0x030100E2`, kind 4 `0x0301013A`, kind 5 `0x030100AD`, each plus `value - 1`. For kind 5 with a template id, the template model goes to 0xA19000 |
| `actionModelBind(unit, kind, id)` | Points resource 5 of the unit's actor and of its weapon children at the action model, starts its move effect data and, for kind 5, binds the template to child 3, resets it and hides it |
| `scriptImageLoad(handle)` | Loads `0x06010000 + handle` into the script image buffer, native buffer 1 of the script VM (`gSbScriptImageHandle`) |
| `battleDataSectionsLoad` | Loads `0x06010045` into `battleDataSectionTable` and waits until CD read queue 3 is empty |

The file keys of a unit come from two lookups in the main executable. `unitBodyFileKeyGet(kind)` and `unitMotionFileKeyGet(kind)` return words 0 and 1 of the entry of the kind in the table that `characterResourceGet` reads: the body file and the motion file. `weaponModelFileKeyGet(weapon)` returns the weapon model file from the table that `weaponModelKeyAt` reads.

`unitModelBind` puts the files together on the unit's actor:

1. The body block and the motion block are found by their keys. If either is missing the bind fails, and the caller tries again on a later frame.
2. Resources 0, 1 and 2 of the actor point at the first three parts of the body file, resource 11 at its optional fourth part.
3. Resource 4 points at the motion data, resource 9 at `gCharacterFaceTable`, the shared facial motion file (key `0x03100001`, `mot\face_all.fap`) that the boot loads.
4. `unitResetMotion` starts the stand motion.
5. When the motion file has a second part, it is handed to `srsStartResourceLoad`: the move effect data of the unit.
6. For a party unit, each weapon whose model is resident in the weapon block of its place is bound to its child actor.
7. When the motion file has a third part, `unitSoundSlotAssign` gives the unit a voice slot with that part as its voice bank.

A unit file therefore carries the model, the motions, the effects and the voices of a character in two files. The resource numbers are those of the actor library, see [Actors](../libraries/actors.md).

```mermaid
flowchart TD
    K["unit kind"] --> TB["unitBodyFileKeyGet<br/>body key"]
    K --> TN["unitMotionFileKeyGet<br/>motion key"]
    TB --> BB["body block<br/>0xCF010100 + place"]
    TN --> MB["motion block<br/>0xCF020000 + place"]
    BB --> R0["rsrc 0, 1, 2, 11<br/>model"]
    MB --> R4["rsrc 4<br/>motions"]
    MB --> SRS["part 2: srsStartResourceLoad<br/>move effects"]
    MB --> SND["part 3: unitSoundSlotAssign<br/>voice bank"]
    W["weapon id"] --> AT["weaponModelFileKeyGet"] --> WB["weapon block<br/>0xCF010200 + place*16 + w"] --> CH["child actor<br/>attached to joint"]
```

## The battle data file

All battle numbers (unit stats, commands, equipment, names, formations) come from one file. `battleDataSectionsLoad` reads file key `0x06010045` into `battleDataSectionTable`, a 0x20000-byte buffer in the main executable at `0x004CC8C0` (defined in `src/main/battle_shared.c`). The file stays there for the whole battle and the overlay reads it in place.

The file begins with a table of 32-bit offsets. `battleDataSectionGet(id)` in `src/ov02/battle_data_records.c` reads the word at byte `id` of the file and returns the file start plus that word, so a section id is the byte position of its offset in the table. Records are numbered from 1, and entry 0 always means "none".

| Id | Accessor | Record | Contents |
| --- | --- | --- | --- |
| 0x08 | `batUnitRecordGet` | 0x38 bytes | Unit records 1 to 17 (party and E.S.) |
| 0x0C | `batUnitRecordGet` | 0x38 bytes | Unit records from 18 on (enemies). The section holds 177 records, keys 18 to 194. The code accepts keys up to 0xBA (186), and the last 8 records are unused placeholders |
| 0x10 | `battleStartEquipmentGet` | 0x14 bytes | The starting equipment of the 17 party and E.S. keys: three weapons, armor, three accessories, frame, generator and CPU as u16 values (read by `src/ov02/calc.c`) |
| 0x14 | `unitCommandListGet` | 7 × s16 | The command list of every unit: seven command numbers for each of the 194 unit keys, party, E.S. and enemies alike. `src/ov02/battle_advance.c`, `src/ov02/battle_action_pick.c` and `src/ov02/calc_hit.c` read it with the key of any unit |
| 0x18 | `battleCommandEntryGet` | 0x20 bytes | Commands 1 to 98 |
| 0x1C | `battleCommandEntryGet` | 0x20 bytes | Commands from 99 on |
| 0x20 | `battleEtherEntryGet` | 0x20 bytes | Ether (the "slot" records) |
| 0x24 | `battleArtsEntryGet` | 0x28 bytes | Arts (the "item" records) |
| 0x28 | `battleSpecialEntryGet` | 0x28 bytes | Special moves (the "action" records) |
| 0x2C | `battleItemRecordGet` | 0x28 bytes | Items (the "battle slot" records) |
| 0x30, 0x34 | `battlePairEntryGet` | 8 bytes | The named status records, pair set 0 and 1: 16 bad statuses in section 0x30 and 32 good statuses in section 0x34, numbered from 0 |
| 0x38 | `battleSkillEntryGet` | 0x14 bytes | The 120 passive skills (the "pool items" of the code), for example Add Fire, Add Lightning and HP Drain |
| 0x3C | `battleAccessoryEntryGet` | 0x14 bytes | Accessories |
| 0x40 | `battleWeaponEntryGet` | 0x1C bytes | Weapons |
| 0x44 | `battleArmorEntryGet` | 0x18 bytes | Armor |
| 0x48 | `battleEsFrameEntryGet` | 0x14 bytes | E.S. frames |
| 0x4C | `battleEsGeneratorEntryGet` | 0x14 bytes | E.S. generators |
| 0x50 | `battleEsCpuEntryGet` | 0x14 bytes | E.S. CPUs |
| 0x54 | `battleEsDiskEntryGet` | 0x18 bytes | E.S. disks |
| 0x58 | `battleDropRecordGet` | 0x14 bytes | Drops of enemies (unit 18 is entry 0) |
| 0x5C | `battleGrowthEntryGet` | 0x2C bytes | Growth of party forms |
| 0x60 | `battleExpNeededGet` | 4 bytes | The experience needed for each level: 99 words, 0 for level 1 and then 10 × n² for level n |
| 0x64 | `stringTableGet` | s16 offsets | The string table of battle messages, ids from 1 |
| 0x68 | `battleLevelLearnEntryGet` | 0x14 bytes | What a party member learns |
| 0x6C | `battleEnemyFlagsGet` | s16 | The behaviour flags of each enemy (169 values and a pad), read by the thinking code of `src/ov02/battle_think.c` and `src/ov02/battle_boost_roll.c` |
| 0x70 | `battleFormationEntryGet` | 8 bytes | Enemy formations, 0x190 entries |
| 0x74 | `battleKeyItemEntryGet` | 8 bytes | The 59 key items (item category 8), each with a name and a help text: the EK Devices, the Decoders 01 to 15, Allen's Swimsuit and the like. The code names them "small" entries and reserves room for 0x40 |

The names of the source call several sections by generic words ("slot", "item", "action", "template", "profile", "target", "def", "sequence", "effect", "motion"). The test play dump in `src/ov02/battle_counters_dump.c` labels the same tables in its CSV header, which gives their real content: the "item" records are the Arts (`artsUses`, 88 entries), the "slot" records are the Ether (`etherUses`, 87 entries) and the "action" records are the special moves (`specialUses`, 54 entries), and the equipment kinds of `battleEntryEquip` match the "template" (weapon), "profile" (armor), "target" (accessory), "def" (frame), "sequence" (generator), "effect" (CPU) and "motion" (disk) sections. The "battle slot" records are the consumable items (inventory category 0, section 0x2C of `bat\us\batdat.bin`, for example "Analyze Ball"). Their menu offers only the entries that have a count above zero.

`battleEntryByteByKind(kind, entry)` returns byte +0x0E of a record of the equipment tables by kind 1 to 9 (1 battle slot, 2 weapon, 3 armor, 4 accessory, 5 frame, 6 generator, 7 CPU, 8 disk, 9 key item).

### Names and help texts

`src/ov02/battle_text.c` reads the names. Every record with a name starts with two s16 offsets, the name and the help text, measured from the start of its section. `battleNameOrHelpGet(table, record, field)` returns the help text for field 1 and the name otherwise. `battleNameOrHelpGetB` is a second copy with the same body.

| Function | Names of |
| --- | --- |
| `batUnitNameGet` | Units. The name offset is the s16 at +0x16 of the unit record. Entry 0 returns `"Null"` |
| `battleChunkedEntryTextGet` | Commands |
| `battleArtsEntryTextGet`, `battleEtherEntryTextGet`, `battleSpecialEntryTextGet`, `battleItemRecordTextGet` | Arts, Ether, special moves, items |
| `battlePoolEntryTextGet` | Pool items |
| `battleAccessoryEntryTextGet` to `battleEsDiskEntryTextGet` | The equipment tables |
| `battlePairEntryTextGet` | Status records |
| `battleKeyItemTextGet` | Key items |
| `stringTableGet(id)` | Battle messages: the s16 at `(id - 1) * 2` of section 0x64 |
| `battleCommandNameByKind` | A command by kind: 1 Ether, 2 Arts, 3 special move, 4 pool item |
| `battleRecordNameByKind` | A record by the kinds of `battleEntryByteByKind` |

The battle messages are shown by string id, for example 0x3F and 0x40 when a kind 3 command cannot be used and 0xD for kind 7 in the session code. The texts themselves are in the data file.

```text
battleDataSectionTable (0x004CC8C0, 0x20000 bytes)
+0x00  s32 offset[...]      offset table, indexed by byte id
       +0x08 -> unit records 1..17     (0x38 each)
       +0x0C -> unit records 18..0xBA  (0x38 each)
       ...
       +0x64 -> string table: s16 off[n], then the strings
       +0x70 -> formations (8 bytes x 0x190)
       +0x74 -> key items        (8 bytes x 0x40)
...    section bodies, each starting with its records,
       followed by the name and help strings of the section
```

## Battle data in the main executable

`src/main/battle_shared.c` defines the battle data blocks that live in the main executable, outside the overlay. They survive the unloading of `OV02`, so the field can read and change what the battle left (HP, experience, counters) and the next battle starts from it.

| Object | Address | Type | Contents |
| --- | --- | --- | --- |
| `gBattleKeySlots` | `0x004CAC00` | `BattleStats[18]` | One stats record per party and E.S. key (0 to 17), 0xE8 bytes each |
| `gExpRecords` | `0x004CBC50` | `ExpRecord[18]` | Experience and learned skill flags of the same units, 0x58 bytes each |
| `partyRecordTable` | `0x004CC280` | `int[]` | The party formation records (entry id, position, facing) |
| `enemyRecordTable` | `0x004CC2C0` | `int[]` | The enemy formation records |
| `gBattleStatusBlock` | `0x004CC320` | `BattleStatusBlock` | A status block of the battle, see [Battle system](battle.md) |
| `gBattleCounters` | `0x004CC350` | `BattleCounterBlock` | Play counters (battles, escapes, uses), read by the test play dump |
| `battleDataSectionTable` | `0x004CC8C0` | `unsigned char[0x20000]` | The battle data file |

The stats of the units on the field during a battle are the entries of the two pools of `src/ov02/calc.c` described under [Battle units](#battle-units). Enemy entries are filled from their unit records when the units are created and disappear with the overlay.

## The virtual pad

The battle menus never read the controller directly. They read a virtual pad, which a battle script can take over to press buttons by itself. That is how the tutorial battles drive the menus while a message explains them. The pad functions are in `src/ov02/battle_turn_order.c` and `src/ov02/data_vpad.c`, and the three natives that control the pad are in `src/ov02/batNativesVPad.c`.

| Function | What it does |
| --- | --- |
| `dataVPadModeSet(mode)` | Sets `padMode` and clears `padData`. Mode 0 reads the controller, mode 1 reads `padData` |
| `dataVPadSet(bits)` | Converts a 14-bit script button word into pad bits through `padConvTbl` and stores it in `padData` |
| `dataVPadReadButtons(kind)` | In mode 0 the held (0), pressed (1) or repeated (2) direction word of port 0. In mode 1 `padData` |
| `dataVPadReadTailWord(kind)` | The same for the second word of the pad record |

The script button word uses its own bit order. `padConvTbl` maps it to the pad bits of `include/main/xgl_pad.h`.

| Script bit | Button | Script bit | Button |
| --- | --- | --- | --- |
| 0 | Up | 7 | Circle |
| 1 | Down | 8 | L1 |
| 2 | Left | 9 | L2 |
| 3 | Right | 10 | R1 |
| 4 | Triangle | 11 | R2 |
| 5 | Cross | 12 | START |
| 6 | Square | 13 | SELECT |

The natives `VPadEnable` and `VPadDisable` call `dataVPadModeSet(1)` and `dataVPadModeSet(0)`, and `VPadSet` passes the low 16 bits of its argument to `dataVPadSet`. A script therefore switches the pad to scripted mode, sets a word for each press, and switches back. All three return 1, so the script goes on at once.

### Menu input

`vpadMenuInput` reads the repeated buttons and the pressed second word. The first button found of up, down, left, right, circle and square is turned into a mode of the menu pack code (`mrPackDispatchMode`, in the HUD): 1 up, 2 down, 3 right, 4 left, 5 circle, 6 square. When the scene state of the HUD changed during the call, sound effect 1 (the cursor sound) plays. The function returns the new scene state, which the select functions use as the cursor position. `vpadMenuInputVertical` is the same without left and right, for the lists that only scroll.

### The top menu

`battleUnitVPadEnable` opens the command menu for a unit: it builds the top menu, enables the pad channels, sets the scene state flags 0x10 and 0x80, stores the unit's actor (the HUD uses it to point at the unit) and puts the cursor on the line that the unit's targeting slot 0 remembers. `vpadDisableChannels` closes it. The menu lines and the HUD drawing of the menu are on [Battle HUD](battle-hud.md).

`vpadMenuBuild` fills eight `gVPadMenuSlots` from `gVPadMenuTable`. Each line has an id, a name string id and a help string id (strings of section 0x64 of the battle data file). It then decides which lines can be chosen:

| Line | Id | Strings | Usable when |
| --- | --- | --- | --- |
| 0 | 1 | 1, 2 | Always |
| 1 | 2 | 3, 4 | The unit has an Arts entry from 1 to 0x57 (`techAttackIsLearned`) and stat row 0 bit 0x200 is clear |
| 2 | 3 | 5, 6 | The unit has an Ether entry from 1 to 0x57 (`etherIsLearned`) and stat row 0 bit 0x400 is clear |
| 3 | 4 | 9, 10 | The unit holds a special move key from 1 to 0x35 (`specialAttackIsLearned`) |
| 4 | 5 | 7, 8 | A party unit and an item from 1 to 0x3F has a count and `readyFlags` bits 0x2 and 0x8 |
| 5 | 6 | 105, 106 | Always |
| 6 | 7 | 11, 12 | A party unit with at least one reserve member (`reserveMembersGet`), so a swap is possible |
| 7 | 8 | 13, 14 | Script thread flag bit 2 is clear and the unit does not face away (bit 0x400) |

The two stat bits that close lines 1 and 2 are statuses that seal Arts and Ether. The texts of the lines are in the data file. `vpadSlotValueGet` reads the vertical cursor and returns the id of the chosen line, or 0 when the line is not usable, and remembers the choice in targeting slot 0.

### The submenus

`src/ov02/battle_menu.c` builds the lists behind the lines. Every list is a table of `battleSlotRecords` (256 entries) with a name, a help text, a value and a usable flag, plus `gVPadSlotIds` and `gVPadActionSlots` for the ids. Each build fills the table and hands it to the HUD, and each select reads the cursor and, when the line is usable, records the choice with `cursorMemorySet` and returns the entry id.

| Build | Select | Entries | Plane |
| --- | --- | --- | --- |
| `vpadArtsMenuBuild` | `vpadArtsMenuSelect` | Arts 1 to 0x57 that the unit has (`techAttackIsLearned`), each with its cost (`entryCostGet`) and usable as `unitTechAttackUsable` decides | 2 |
| `vpadEtherMenuBuild` | `vpadEtherMenuSelect` | Ether 1 to 0x57 flagged for the unit | 3 |
| `vpadBattleItemMenuBuild` | `vpadBattleItemMenuSelect` | Items 1 to 0x3F with a count above 0 and `readyFlags` 0xA | 5 |
| `vpadActionMenuBuild` | `vpadActionMenuSelect` | Special moves 1 to 0x36 whose key the unit holds, with cost and level (`specialAttackLevelGet`, or `slotLevelGet` for moves 0x11 and 0x15), usable as `unitSpecialAttackUsable` decides. The list scrolls vertically | 4 |
| `vpadReservePanelsUpdate` | `activeSlotGetValue` | Up to four reserve members (`reserveMembersGet`) as stat snapshots in the four panel scene slots. The select returns the key of the member at the cursor | 7 |
| `buildSmallSlotTable` | | The seven commands of the unit from section 0x14 (`unitCommandListGet`), named by their command records | 4 |

`activeSlotGetValue` and `activeSlotGetNumber` read the value and the id at the vertical cursor. `unitShowCommandName` puts the name of the command a unit uses on the HUD: by its kind it reads the command table (an E.S. key), the Arts, the Ether, the items or the special moves.

The functions `vpadArtsMenuClose` to `vpadSmallMenuClose` of the same file are six copies of one body, a call to `hudCommandListClose`, which clears scene state flag 0x2. One copy follows each submenu in the file, most likely the close function of each list.

### The pad task and the panels

`vpadTaskStart` claims a battle task and sets its update hook to `vpadTickAll`. When no task is free it returns 0. When the claim succeeds the function ends without a return statement, so its result in that case is not defined by the code. `vpadTaskStop` clears the three sub-modes, releases the task and clears scene flag 0x20 and the action entries.

`vpadTickAll` runs every frame while the task lives:

1. `vpadPartyStatsUpdate` fills a `VPadStatSnapshot` for each unit of the party (name, HP, EP, break gauge, stat row masks, resistances and the word at +0x24) and gives it to scene slot `i + 1`. A missing unit or a unit with bit 0x4000 gets a cleared entry. It also sets the cell bytes of the panel while L1 or L2 is held.
2. `vpadTargetStatsUpdate` does the same for the target picked by the advance block, in scene slot 5, and sets the data byte from `vpadInfoLevelGet`.
3. `vpadBoostGaugesUpdate` copies the two boost gauges (progress, maximum 100, stock, maximum stock) into the scene.

`vpadInfoLevelGet` returns how much the target panel shows. It returns 0 when the battle's entry has flag 0x88. Otherwise it walks the party units in order and stops at the first that has pool bonus 0xB: sub kind 2 gives 3, sub kind 1 gives 2. Without such a unit the result is 2. In `bat\us\batdat.bin` bonus 0xB/2 is the skill "Display Data" ("Display simple enemy data.", also on the accessories Dragon's Eye, Snake Eye, Panther Eye and Eagle Eye) and bonus 0xB/1 the skills "Display HP/BL" and "Display HP". Because the walk stops at the first unit with either bonus, a unit with only "Display HP" placed before a unit with "Display Data" keeps the panel at level 2.

`vpadTurnOrderPanelUpdate` fills the turn order panel: one record per live unit, with panel kind 4 for an untargetable unit, 3 for a broken unit, and 2 or 1 for the units before or after the counter unit. `vpadUnitPanelClear` gives a unit kind 4 and switches the panel's alternate state when the unit sits in the 2 by 2 grid. `keyBuffClear` rebuilds the list of the lookup keys of the live units (32 entries) for the weapon and special move panel, and `vpadBindLookupKey`, `vpadApplyCountLimit`, `vpadActionEnable` and `vpadActionDisable` set its states. `vpadSceneFlagsSet` and `vpadSceneFlagsClear` set and clear the scene state flags 0x8 and 0x20 together. They have nothing to do with the studio camera.

```mermaid
flowchart TD
    A["battleUnitVPadEnable(unit)"] --> B["vpadMenuBuild<br/>8 lines, usable flags"]
    B --> C["vpadSlotValueGet<br/>vertical cursor"]
    C -->|"line 1"| D1["vpadArtsMenuBuild<br/>Arts"]
    C -->|"line 2"| D2["vpadEtherMenuBuild<br/>Ether"]
    C -->|"line 3"| D3["vpadActionMenuBuild<br/>special moves"]
    C -->|"line 4"| D4["vpadBattleItemMenuBuild<br/>items"]
    C -->|"line 6"| D6["vpadReservePanelsUpdate<br/>swap"]
    D1 --> S["*MenuSelect<br/>cursorMemorySet"]
    D2 --> S
    D3 --> S
    D4 --> S
    S --> Q["BattleCommand<br/>to the primary queue"]
```

## The sprite packet builder

`src/ov02/ksprite.c` (assert file name `"ksprite.euc.c"`) builds small GS packets of A+D register writes and hands them to the direct queue of the xgl renderer (`xglDirectQueueSubmitRef`, see [Rendering](../architecture/rendering.md)). It draws 2D and 3D lines, strips, textured sprites and screen quads without going through the model pipeline.

| Function | What it does |
| --- | --- |
| `gsPacketBegin`, `gsPacketEnd` | Open and close a packet. Both assert that a packet is closed or open, so packets cannot nest |
| `gsPacketAddAD(register, value)` | Appends one A+D write: a GS register number and its 64-bit value |
| `gsPacketResetContextState` | Writes the default context: TEXFLUSH, ALPHA_1, CLAMP_1, TEX1_1, ZBUF_1 and TEST_1 with the depth test GEQUAL |
| `gsPacketAddLine2D`, `gsPacketAddStrip2D` | Lines and strips in screen coordinates |
| `gsPacketAddLine3D`, `gsPacketAddStrip3D` | Lines and strips in world space, projected through each of the up to four studio cameras that are enabled (`pxyCameraEnabled`, `_CurRotTransPersClipScreen`) |
| `gifAdDrawPrim`, `gifAdDrawCameraPrim`, `gifAdDrawQuadPrim`, `gifAdDrawRectPrim`, `gifAdDrawScreenQuad` | Textured and plain primitives. The texture base of TEX0 is `0x3800` plus the buffer base |
| `gsPacketSetTexture` | Sets a texture for the next primitives |
| `gsTextureTransfer(descriptor, buffer)` | Uploads a texture: the size in quadwords is the pixel count divided by 16 for PSMT8, by 32 for PSMT4 and by 4 otherwise |
| `gsImageUpload` | An image transfer with a VIF DIRECT tag and the BITBLTBUF, TRXPOS, TRXREG and TRXDIR registers |

Screen positions are written in the GS 12.4 fixed point format with the drawing offset of the frame (0x7000 and 0x7200 added to x and y, the centre of the GS coordinate space).

Only `src/ov02/kaogura.c` calls this builder from outside the file: it opens a packet, resets the context, sets ZBUF and TEST, uploads the face picture with `gsTextureTransfer` and draws it with `gifAdDrawRectPrim`. The line, strip, prim, quad, screen quad and image upload functions have no caller in the game. They are most likely tools that remained from development.

## Face cut-ins

`src/ov02/kaogura.c` (assert file name `"kaogura.euc.c"`) plays the face cut-ins of a battle: a character's face picture slides in over the battle, the character speaks a line and a caption shows the words. The original file name begins with *kao*, Japanese for face. Every function and global of the file carries a "sound slot" name, but the file plays pictures, voices and captions together. The E.S. battle calls it from `src/ov02/robo_kaogura.c` and `src/ov02/robo_script.c` (see [E.S. battle commands](es-battle-commands.md)), and the `caption` native calls it for a caption without a picture.

The state is `gFaceCutIns`, 0x140 bytes: two records of 0x90 bytes, then a work buffer and the caption state.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `float[4][4]` | `matrix` | The placement of the picture |
| +0x40 | `Vector4` | `unk_40` | The scale of the picture during the animation |
| +0x50 | `s32` | `inUse` | The record shows a cut-in |
| +0x54 | `FaceCutInImage *` | `image` | The face picture (its name and a value), 0 for none |
| +0x58 | `const char **` | `captionName` | The name of the voice and caption |
| +0x5C | `s32` | `tag` | Flags given at the start (placement left or right, hold flags 0x1000, 0x10000) |
| +0x60 | `u8 *` | `jpegBytes` | The file buffer of the picture |
| +0x64 | `u8 *` | `decodedBuffer` | The decoded picture |
| +0x68 | `s32` | `enabled` | The picture is ready |
| +0x6C | `s32` | `playState` | 0 appearing, 1 playing, 2 leaving, 3 released |
| +0x70 | `s32` | `timer` | Frames in the current state |
| +0x7C | `float` | `unk_7C` | The fade of the picture |
| +0x80 | `float` | `unk_80` | 100.0 at the start, multiplied with the fade for the alpha |
| +0x84 | `float` | `unk_84` | 80.0 at the start, then the value of the image |

The buffers are fixed addresses below the overlay: the picture files of the two records at `0xA58000` and `0xA5BC00`, the decoded pictures at `0xA5F800` and `0xA6F800`, the caption work buffer at `0xA7F800`.

`faceCutInStart(slot, image, captionName, flags)` starts a cut-in:

1. The record is marked in use with the flags, image and caption name, state 0 and timer 0.
2. The placement is chosen from the flags: centre `(0, 1.5, -10)` tilted by 0.349 radians (20 degrees), left `(-2.8, 0, -10)` turned by 0.2618 radians (15 degrees), right `(2.8, 0, -10)` turned the other way. The matrix is built with the matrix stack.
3. When there is an image, `bat\bat_face\<name>.jpg` is read into the file buffer. The read callback `faceCutInJpegReadDone` decodes it with `xglJpegDecode`, marks the record ready and plays sound effect 0x27.
4. When there is a caption name, the language code of the game is fetched and `mov/<lang>/bat/<name>.txt` is looked up. If the file exists, it is read into the work buffer (`captionConfirmLoad`) and the camera window is narrowed to the letterbox band. Otherwise the caption state is reset.

`faceCutInsUpdate` runs each frame. While a record appears (state 0) its first 12 frames play the pop-in keys of `gFaceCutInKeyframes` (x scale, y scale, fade): the picture starts as a thin line (0.5, 0.01) and opens to full size with a small overshoot (1.5 then 1.2 and 1.1). After 12 frames, when the caption file is not still loading, the voice `bat_voice\<name>` starts on sound slot 1 and the record goes to state 1. A record that leaves (state 2) plays the five keys of `gFaceCutInColourKeys`, which shrink the picture vertically and fade it, and is then released (state 3, not in use).

When the caption file has arrived, the update starts the caption with `caption_begin` and moves the caption state to 3. While the voice plays, its level is sampled: `faceCutInVoiceLevelSample` is installed as the sample callback of voice `gSoundVoices[4]` and averages eight samples, and 30 percent of `soundVoiceGetLevel` is stored for the caption drawing (`captionPlayIndex`). When every record is past its appearance and the voice has stopped, records in state 1 without hold flag 0x10000 go to state 2 and the caption is reset.

`faceCutInsDraw` draws the cut-ins: the caption text with the control string `gCaptionControlCodes` (`$bg3;$prop1;$han1;...`, a proportional font with a shadow, see [Fonts and text](../libraries/fonts-and-text.md)), then each ready picture as a textured quad of 256 by 128 placed by the record's matrix, scale and translation.

The letterbox is a camera window. `cameraWindowSetBand` sets the window of the active studio camera to the band from y 0x45 to 0x17B of the 512 by 448 frame, and `cameraWindowSetFull` restores the whole frame. Both act only when their argument is set or `gLetterboxFlag` is 1. `letterboxOn` and `letterboxOff` switch the band on and off for the `cinemaOn` and `cinemaOff` natives.

| Function | What it does |
| --- | --- |
| `faceCutInsInit`, `faceCutInsShutdown` | Clear the state, set the buffers and install or remove the voice sample callback |
| `faceCutInRequestStop` | Stops the voice and sends a record in use to state 2 |
| `faceCutInRelease` | Releases a record at once |
| `faceCutInSetTag`, `faceCutInSetCaptionName` | Change the flags or the caption of a record |
| `faceCutInGetInUse`, `faceCutInIsFinished` | Whether a record is in use, whether it is leaving, released or has played for a given number of frames |
| `faceCutInsAllFree` | 1 when no record is in use |
| `faceCutInVoiceSetPaused` | Pauses or resumes the voice and the animation |
| `faceCutInsReset` | Clears both caption names and stops the voice |

```mermaid
stateDiagram-v2
    [*] --> Appearing: faceCutInStart<br/>picture read and decoded
    Appearing --> Playing: 12 frames<br/>voice bat_voice\name starts
    Playing --> Leaving: voice over<br/>or faceCutInRequestStop
    Leaving --> Released: 5 frames
    Released --> [*]
```

## Small helpers (kmisc)

`src/ov02/kmisc.c` (assert file name `"kmisc.euc.c"`) collects helpers of the E.S. battle code.

| Function | What it does |
| --- | --- |
| `xglCameraGetFrameStep` | Reads the float at +0x5F4 of the current camera. Move scripts and E.S. actors use it as their frame step |
| `textBuildColored` | Builds a text with font control codes for a colour into a 264-byte buffer |
| `formatCopyName` | Formats a resource name |
| `stringCopyLower`, `stringCopyUpper` | Copy a string in lower or upper case |
| `pathCopyWithSeparator` | Copies a path and adds the separator |
| `keysFindSegment` | Finds the key interval around a time in a key table |
| `scalarKeysInterpolate` | Interpolates a scalar between keys with Catmull-Rom weights (tension 0.5) |
| `vectorRowsUpdate` | Updates a `VectorRows` record (0x30 bytes): a spring offset, rotated by the y and x rotation of the current vector, that follows its target until it is within 0.1 |

The file also holds `gFaceCutInTextureDescriptors`, the two texture descriptors of the face pictures (128 by 128 in the first format, 128 by 64 in the second).

## Move scripts

`src/ov02/movescript.c` (assert file name `"movescript.euc.c"`, debug tag `[MVS]`) moves an E.S. through the air during its attacks. A move script is a short key track: positions, directions and motions over a number of frames. The E.S. attack sequence (`src/ov02/robo_attackseq_state.c`) starts one with `moveScriptStart`, and `battleActorAdvanceMoveScript` in `src/ov02/battle_actor_stats.c` steps it each frame.

The scripts live in the file `bat\robo_mvs.bin` (1,190 bytes), which the battle loads into the base block of the script storage: `moveScriptParamInit` takes its address from `moveScriptBufferGet`. The file is laid out on [Game tables](../formats/game-tables.md). The block's header lists 11 categories at +0x10, each a pair of s16 (first script index, number of scripts). `blockResolveFourOffsets` (in `src/ov02/float_blend.c`) resolves four self-relative offsets of the block: the scripts, the position keys, the direction keys and the motion keys.

| Category | Name |
| --- | --- |
| 0 | `CATE_BLOW_PARALLEL` |
| 1 | `CATE_BLOW_UP` |
| 2 | `CATE_BLOW_DOWN` |
| 3 | `CATE_SHOT_PARALLEL` |
| 4 | `CATE_SHOT_UP` |
| 5 | `CATE_SHOT_DOWN` |
| 6 | `CATE_NEAR_SHOT` |
| 7 | `CATE_BLOW_ESCAPE` |
| 8 | `CATE_SHOT_ESCAPE` |
| 9 | `CATE_SPECIAL0` |
| 10 | `CATE_SPECIAL1` |

The names suggest that "blow" scripts are melee approaches and "shot" scripts ranged attacks, that "parallel", "up" and "down" give the height of the target relative to the attacker, and that the "escape" scripts move the defender.

The position of an E.S. is classified by height. Below 3.0 it is `GROUND`, at 42.0 and above `HIGHEST`, in between `AIR`. The height difference to the target counts as up or down when it exceeds 3.0 either way, and heights are clamped to 0 to 45.

`moveScriptStart` chooses a script:

1. The selector holds the position and target, the category and the selection flags.
2. `moveScriptChooseScript` picks a start index among the scripts of the category: flag 0x2 the first, flag 0x4 the last, flag 0x8 a random one from the second on, no flag a random one. A category without scripts fails an assert.
3. From the start index the scripts are tested in turn against the height rules. Category 0 wants no height difference, 1 an upward and 2 a downward one. Categories 3 to 8 reject an upward script at `HIGHEST`, a downward one on the `GROUND`, and in the `AIR` a script that goes against the direction to the target. Flag 0x1 lets a script with a height difference pass without the rules.
4. An invalid category or a failed search writes a Japanese line to the debug log ("Invalid category cate:%d", "Failed to find the MVS script for category %d") with a dump of the category table and the two positions, and the start fails.
5. `moveScriptSetRange` sets the range: the x axis is mirrored at random (sign ±1), categories 0 to 2 scale z by the distance to the target over the script's base distance, and the height ratio is stored.

The player (`MoveScriptPlayer`, 0x130 bytes) then runs the script frame by frame:

| Function | What it does |
| --- | --- |
| `moveScriptPositionFromKeys` | Position keys are 4 bytes (frame, x, y, z). The four keys around the frame are blended with Catmull-Rom weights, multiplied by the mirror vector, rotated by the look matrix, and the script weight times the frame is added to y. The result is kept at y 0 or above |
| `moveScriptRotationFromKeys` | Direction keys hold an s16 angle in degrees at +2. Flag byte +1 equal to 1 adds the yaw of the look rotation. Mirrored scripts negate the angle |
| `moveScriptMotionAtFrameGet` | Motion keys are (frame, motion) byte pairs. The motion of the last key reached is used, `STAND` before the first. Mirrored scripts swap `UP` and `LEFT` |
| `moveScriptChooseMotion` | Without motion keys the motion is chosen from the movement: up or down when the vertical part beats the horizontal part (threshold 0.25), otherwise `FRONT` when the movement's yaw is under 0.6109 radians (35 degrees), `BACK` at 2.5307 (145 degrees) and above, and a side motion in between |
| `moveScriptAdvance` | Steps the frame by the time scale and clamps it at the total frame count |
| `moveScriptIsAttackEndDue`, `moveScriptEndAttack`, `moveScriptIsAttackEnded` | The attack end frame of the script, where the hit happens |
| `moveScriptIsEnable`, `moveScriptIsFinished` | State queries |

The motions are `STAND`, `FRONT`, `BACK`, `RIGHT`, `LEFT`, `UP`, `DOWN` and `ATTACKEND`. `gMoveScriptMotionIndexTable` (`{0, 0, 1, 2, 3, 4, 5, 6}`) maps them to motion slots of the actor.

```mermaid
flowchart TD
    A["moveScriptStart(category, flags)"] --> B["classify heights<br/>GROUND / AIR / HIGHEST<br/>up / down beyond 3.0"]
    B --> C["moveScriptChooseScript<br/>start index"]
    C --> D{"selection flags"}
    D -- "0x2" --> E1["first"]
    D -- "0x4" --> E2["last"]
    D -- "0x8" --> E3["random from 2nd"]
    D -- "none" --> E4["random"]
    E1 --> R["test in turn<br/>against height rules"] --> F["moveScriptSetRange<br/>mirror x, scale z"]
    E2 --> R
    E3 --> R
    E4 --> R
    F --> G["each frame:<br/>moveScriptAdvance<br/>position, direction, motion"]
    G --> H{"frame >= total?"}
    H -- no --> G
    H -- yes --> I["finished"]
```

`src/ov02/float_blend.c` holds the shared maths: `blockResolveFourOffsets`, `floatLerpStore` (a linear blend stored in place) and `floatCubicEvaluate`, a cubic Hermite blend with zero tangents, so the blend eases in and out between its two values.

`src/ov02/battle_actor_stats.c` holds `battleActorAdvanceMoveScript`, which advances the move script of an E.S. actor by `xglCameraGetFrameStep`, `battleActorStoreAndRefresh`, and `battleHpAddClamped` and `battleEpAddClamped`, which add to the HP and EP in the stats of the unit behind an E.S. actor (`BattleActor`, 0x2F0 bytes, `include/ov02/robo.h`) and clamp the result to the range from 0 to the maximum.

## Light, fog and the map angle

Three small files set the light and the fog of a battle from the battle script. `src/ov02/battleFogLight.c` holds the light block of the battle (`lightBlock`, a `XenoLight`) and two vectors for the fog. `src/ov02/batNativesMapLook.c` copies the light block into the units, and `src/ov02/roboFacing.c` gives the E.S. battle access to the same block.

`batInitLight` fills the light block with the defaults of the xgl library (`xglLightSetDefaults`) and loads it into the model render state (`pxyModelRenderStateLoadLight`). `batSetLight` (the `setLight` native) then changes one light at a time. Argument 1 is the light kind, arguments 2 to 4 a colour in bytes (divided by 255) and arguments 5 to 7 a direction. A colour argument left empty by the script means grey 0.5, an empty direction means `(0, 0, 1)`.

| Kind | What it sets |
| --- | --- |
| 0 to 2 | Directional light 0 to 2: its direction and colour |
| 3 | The view light: the view direction and the ambient colour |
| 4 | The lower ambient colour |
| 5 to 7 | Shadow direction 0 to 2. With an empty colour or direction its w becomes 0. The model code then ignores the shadow direction and uses the first light direction with its y set to 2 (`src/main/nml_model_set.c`). Only shadow 0 is read when a model is drawn |

After every change the block goes to the render state and to the actor of every unit of side 2 (`unitTblBodySetLight`, which copies the whole block into `motionActor->light`). The lights themselves are described on [Rendering](../architecture/rendering.md).

`batSetFog` (the `setFog` native, 8 arguments) takes four floats (arguments 2 to 5) and three integers (arguments 6 to 8) into two static vectors, `gFogParams` and `gFogColor`. They are written into the `color` and `colorBlock` fields of actors and passed to `sefSetFogOverride`, whose first vector holds the four fog distances and whose second holds the fog colour (see [Effects: The fog override](../libraries/sef.md#the-fog-override)). The four floats are therefore the fog distances and the three integers the fog colour. Argument 1 selects the targets: bit 0 fogs the battle map (`monsActorSetFog`, which also sets bit 0 of the map actor's `drawFlags` and the effect fog override), bit 1 fogs every unit of side 2 (`unitTblBodySetFog`). `batFogGet` hands out both vectors but has no caller.

`batMapAngle` (the `mapAngle` native) picks a random angle between its two arguments in degrees and stores it in radians in `gBattleMapAngle`. The map record (`src/ov02/battleMapRecord.c`) and the E.S. battle read it back with `batMapAngleGet` and turn the battle map by it, so the same map can appear at a different angle in each battle. `batMapColor` (the `mapColor` native) turns three colour bytes into a colour with alpha 1 and stores it as the map colour (`battleMapColorStore`).

`src/ov02/roboFacing.c` has three helpers of the E.S. battle: `pxyLoadCurrentLight` reloads the light block into the render state, `roboFacingOffsetSet` stores the yaw from one actor's home position to another's minus the first actor's home yaw in an E.S. battle record (`RoboBattleState`, field `facingOffset`) and sets the flag that applies it, and `roboFacingOffsetClear` clears that flag. The E.S. attack sequence uses them to turn an E.S. toward its target (see [E.S. battle](es-battle.md)).

## Script natives of the battle

The battle script talks to the engine through 60 natives registered under the module name `"bat"`. `src/ov02/formation_records.c` holds the table (`gBatNativeTable`, 61 entries with the end marker) and registers it with `sbNativeOwnerAdd`. How natives are called and how arguments are read (`vmArgGet`, `vmArgFloatGet`, `vmStringGet` for strings) is on [Script natives](../scripting/natives.md) and [The SB virtual machine](../scripting/sb-vm.md). The table serves the whole battle, and only two of its natives concern music. The natives over units are in `src/ov02/batNativesUnit.c` (21 functions) and `src/ov02/batNativesActor.c`, the message and tutorial natives in `src/ov02/batNativesMsgOpen.c` and `src/ov02/batNativesMsgWindow.c`, the pad natives in `src/ov02/batNativesVPad.c` and the sound natives in `src/ov02/battleSoundNatives.c`. The light, fog and rain natives sit with the code they drive.

| Native | Args | Function | What it does |
| --- | --- | --- | --- |
| `thinkG` | 1 | `batThinkG` | Starts the thinking of a unit (`unitThinkStart`) |
| `thinkDmgG` | 1 | `batThinkDmgG` | Runs the thinking after damage (`unitThinkBoost`) |
| `thinkSet` | 4 | `batThinkSet` | Sets the command of a unit (kind, argument, target). A linked unit goes to `targetPickLinked`, otherwise the command is checked with `unitCommandUsable` and dispatched. Returns 0 when it cannot be used |
| `tgtGet` | 2 | `batTgtGet` | A target by rule: 0 random, 1 highest break, 2 highest HP, 3 lowest HP, 4 most slots, 5 last broken, 6 last at a quarter of HP, 7 lowest break |
| `tgtBicGet` | 3 | `batTgtBicGet` | The place of a targetable unit with a given lookup key on side 2, or a random other unit. -1 when there is none |
| `tgtBicOnlyChk` | 2 | `batTgtBicOnlyChk` | 1 when every targetable unit of the key's side has that key |
| `unitParaGet`, `unitParaSet` | 2, 3 | `batUnitParaGet`, `batUnitParaSet` | Reads or writes a parameter field of a unit |
| `tecParaGet` | 2 | `batTecParaGet` | Reads a field of a command record |
| `partyParaGet`, `partyParaSet` | 2, 3 | `batPartyParaGet`, `batPartyParaSet` | Reads or writes a field of the boost gauge |
| `thinkChk` | 3 | `batThinkChk` | Whether a unit can use a command |
| `statGet`, `statSet`, `statClr` | 2, 3, 3 | `batStatGet`, `batStatSet`, `batStatClr` | Reads, sets or clears status bits of a row |
| `boost`, `boostChk` | 2 | `batBoost`, `batBoostChk` | Tries a boost (`calcBoostChk`) and applies it, or only checks it |
| `boostAct` | 1 | `batBoostAct` | 1 when targeting flag 0x800 of the unit is set |
| `statBadProtect` | 3 | `batStatBadProtect` | Sets or clears a mask in the stats word at +0x24 |
| `spAdd` | 2 | `batSpAdd` | Adds points to a party record |
| `rnd` | 1 | `batRnd` | A random number below the argument |
| `VPadEnable`, `VPadDisable`, `VPadSet` | 0, 0, 1 | same names | The [virtual pad](#the-virtual-pad) |
| `msgOn`, `msgOff` | 1, 0 | `batMsgOn`, `batMsgOff` | Show or clear a message line |
| `msgOpen`, `msgWait`, `msgClose` | 3, 0, 0 | `batMsgOpen`, `batMsgWait`, `batMsgClose` | The tutorial message window |
| `tutorial` | 0 | `batTutorial` | The saved thread slot of the VM, -1 when none is saved |
| `showCursor`, `hideCursor` | 2, 0 | `batShowCursor`, `batHideCursor` | Show the window cursor at a position, hide it |
| `setFog`, `batInitLight`, `setLight` | 8, 0, 1 | `batSetFog`, `batInitLight`, `batSetLight` | Fog and lights (above) |
| `mapAngle`, `mapColor` | 2, 3 | `batMapAngle`, `batMapColor` | Map angle and colour (above) |
| `learnSPset` | 1 | `batLearnSPSet` | Adds action keys to battle entry slots (`formActionKeysAdd`) |
| `learnElset` | 1 | `batLearnElSet` | Sets flag 0x41 to 0x44 on slots 1 to 7 |
| `mapFieldType` | 1 | `batMapFieldTypeSet` | Stores the field type of the map, which the E.S. battle reads |
| `sndMode` | 1 | `batSndMode` | Selects a song set (`soundLayoutModeSelect`) |
| `bgm` | 1 | `batBgm` | Starts music on sound slot 0 at full volume |
| `adxPlay`, `adxWait` | 1, 0 | `batAdxPlay`, `batAdxWait` | Starts a stream on sound slot 1 and waits for its end |
| `caption`, `captionWait` | 1, 0 | `batCaption`, `batCaptionWait` | Plays a caption without a picture through the [face cut-ins](#face-cut-ins) and waits for it |
| `scale` | 2 | `batScale` | Scales a unit's actor to a percentage |
| `rainLoad`, `rainLoadWait`, `rain`, `rainOff` | 0 | `batRainLoad`, `batRainLoadWait`, `batRain`, `batRainOff` | The rain effect (below) |
| `faceSet` | 2 | `batFaceSet` | Sets up a unit's face actor phase |
| `eneSet` | 0 | `batEneSet` | The number of the enemy formation entry chosen for the battle |
| `partsHide`, `partsShow` | 2 | same names | Hide or show a named part of a unit's actor |
| `cinemaOn`, `cinemaOff` | 0 | `batCinemaOn`, `batCinemaOff` | Letterbox on (scene mask cleared) and off (scene mask set) |
| `motSet` | 2 | `batMotSet` | Sets the [motion phase](#motion-phases) of a unit |
| `motGet` | 1 | `batMotGet` | Advances the actor key of a unit (`unitActorKeyNext`) |
| `liveGet` | 1 | `batLiveGet` | The live count of a side (`unitLiveNumGet`) |

Units are named by their place in the [unit table](#the-unit-table). Several natives that return a value to the script (`unitParaGet`, `tecParaGet`, `partyParaGet`, `thinkChk`, `statGet`, `boostChk`, `rnd`, `motGet`, `liveGet`) are written as functions without a result whose last action is the call that computes the value. The script still receives that value, because the native returns straight after the call with the value left in the return register.

The four wait natives (`msgWait`, `adxWait`, `captionWait`, `rainLoadWait`) take a second argument, a pointer to a busy flag. They set it while the thing they wait for still runs, and the VM calls them again in the next frame. `msgWait` stays busy until the window closes or Circle is pressed, `adxWait` until the stream on slot 1 reports status 5 or 6, `captionWait` until no cut-in record is in use (it sets the scene mask when the wait ends), `rainLoadWait` until CD channel 3 has no queued read.

The tutorial window natives call the message window code of the main executable in `src/main/battleHudWidgets.c` (`battleMessageStart`, `battleMessageOpen`, `pointerRingSetOrigin`, `pointerRingSetActive`). That code draws a message window with a cursor, as the natives `msgOpen`, `showCursor` and `hideCursor` show. It is described on [Fonts and text](../libraries/fonts-and-text.md).

## Battle sound

`src/ov02/battle_sound_slots.c` manages eight sound slots of the battle. Each slot is a sound bank of the SNDF driver (see [Audio](../architecture/audio.md)) with a driver slot id and the id of its first voice.

| Slot | Driver id | First voice | Use |
| --- | --- | --- | --- |
| 0 to 2 | 4, 5, 6 | 96, 120, 144 | The voices of party units (lookup keys below 18) |
| 3 to 5 | 8, 9, 10 | 168, 192, 216 | The voices of enemy units |
| 6 | 11 | 240 | The current action (`gCurrentSoundId`) |
| 7 | 7 | 64 | The map's sound event, from the fourth part of the map file |

`soundSlotClaim` returns the slot that already holds a unit's lookup key or claims a free slot of the unit's group, and `unitSoundSlotAssign` stores the slot number in the unit's stats. `soundSlotSystemReset` keeps the party slots whose roster entry did not change, so voices of party members stay loaded between battles. The banks are installed one at a time by a small state machine (`soundSlotLoadUpdate`): install the next loaded bank, wait until the driver is idle, repeat, and report ready when no bank is left. While it runs the driver is disabled, and it is enabled again at the end. `src/ov02/sound_effect.c` wraps this code: its functions initialise the slot system once (`seInitOnce`) before they bind a unit's bank, set the current bank or load the event bank, and `seReleaseIfReady` polls the loader. `seInitFlagClearThunk` in `src/ov02/pool_thunks.c` clears the once flag again for the next battle.

```mermaid
stateDiagram-v2
    [*] --> Start
    Start --> Wait: a bank was installed
    Start --> Ready: no bank left<br/>driver enabled
    Wait --> Start: driver idle
    Ready --> [*]
```

Spoken lines of the characters are streams named `bat_voice\<name>`. `unitSoundNameGet` builds the name from the unit's lookup key and a sound kind, and `unitSoundPlay` plays it on sound slot 1 with `soundSlotStartNumbered`.

| Lookup key | Name part |
| --- | --- |
| 1 | `shion` |
| 2 | `jin` |
| 3 | `momo` |
| 4 | `ziggy` |
| 5 | `kosmos`, followed by `1` or `2` (`2` when `saveProgressIsLate` returns nonzero) |
| 6 | `chaos` |
| 7 | `jr` |
| 8 | `miyuki` |
| 9 | `canan` |
| 10 | `allen` |

Then comes `_` and the kind: 1 `bst`, 2 `bed`, 3 to 7 `etl1` to `etl5`, 8 and 9 `itm1` and `itm2`, 10 `dead`, 11 `rec`, 12 to 14 `sp01a` to `sp03a`. Kind 1 adds a random variant (`1` for rolls below 51, `2` up to 80, `3` above), kind 2 adds `2` when the unit is at a quarter of its HP or less and `1` otherwise. A complete name looks like `bat_voice\kosmos2_bst3`. The kind names suggest boost, a damaged state, five Ether levels, items, a knock-out, recovery and three special moves. The key table holds only ten pointers, so key 10 reads the next table in memory, whose first entry is `allen`.

`unitSoundPlayNamed` plays a voice named by a command record: the number in `values[3]` plus `0x5200000` (plus 3 for the late KOS-MOS) is looked up as a key record name. `unitSoundPlayRandom` plays a line of a random targetable party unit, and `soundSlotAlternateStart` alternates voices 2 and 3 of the current action slot.

`src/ov02/battleSoundNatives.c` holds the sound natives listed in the table above and two oddities. `batMapFieldTypeSet` (the `mapFieldType` native) does not play music: it only stores a value that the E.S. battle reads back with `batMapFieldTypeGet`. `formActionKeysAdd` (behind `learnSPset`) adds action keys: form 1 adds keys 13 to 16 with codes 0x17, 0x1A, 0x1D and 0x20 and sets the mode number of those four battle entry slots to 2, form 2 the codes 0x18, 0x1B, 0x1E and 0x21 with mode 3, form 3 adds key 2 with code 6 and form 4 key 5 with code 15.

## Effects of units

`src/ov02/battle_sef.c` asks the effect system (see [Effects (sef)](../libraries/sef.md)) for the visual effects of units. An effect group id is a category shifted left by 12 bits with an event in the low 12 bits. The effects are visual effects only.

The category of an action depends on the command kind (`commandSefBaseGet`): 0 for kind 2, 0xC8 for kind 3, the unit's sequence index plus 0x32 (party) or 0x64 (enemies) for kind 4, and the unit's own sequence index otherwise. `combatSessionSpawnSef` spawns the action's effect once per target, with the attacker's actor and three of its children, each target's actor, lookup key and size, and for a target kind of 1 the command's element in request word 0x3C.

Each unit also carries lasting effects:

| Effect | Event | When |
| --- | --- | --- |
| Base action effect | 8 of the unit's own category | Always, respawned by `battleUnitRefreshActionCode` |
| Attack code effect | 0xF to 0x12 | When the unit's pool bonus 3 gives attack flags 0x2, 0x4, 0x8 or 0x10 (`battleAttackCodeFromFlags`) |
| Status effects | 10 to 12 and 22 to 30, category 0x136 | While a status bit that maps to the event is set |

`unitUpdateStatSefs` counts, for the 32 bad and the 32 good status bits of the unit, the events of `gStatBadSefCodes` and `gStatGoodSefCodes` (12 distinct events in `gStatSefWords`) and spawns or releases each event's effect so that exactly the needed ones run. `unitRestartAttackSefs` restarts the base and attack code effects and runs them forward by 120 frames in steps of 20, and `unitSendAttackSefs` releases all of them.

`src/ov02/batNativesRain.c` holds the rain natives. They act only when the save state index (`storyProgressGet`) lies between 0xDA and 0xE5, a stretch of 12 values of the story progress counter. Only one battle script of the disc calls them, `bat\us\KYO_B02.sb`, which turns the rain off for its cut scenes (`cinemaOn`, `caption`) and loads and starts it again afterwards. `rainLoad` asks the SRS code for the file of effect group 0x1003200A and reads it to 0xA7C000, `rainLoadWait` waits for the read, `rain` starts the resource and spawns the group, and `rainOff` releases every effect record of that resource.
## Messages and small glue

`src/ov02/scene_layout_text.c` shows a text as the scene layout line of the main executable (`captionShow` with both draw flags 0) and clears it (`captionHide`). Its functions are `sceneLayoutTextShow`, `sceneLayoutTextClear` and `sceneLayoutTextClearNow`. `msgOn` and `msgOff` use them, and the battle sequence clears the line at the start and the end of a battle.

`src/ov02/battle_noop_callbacks.c` holds six fillers for callback tables: three empty functions (`sceneScriptNoOp`, `battleCallbackNoOp`, `battleResetNoOp`) and three that return 1 (`battleAlwaysTrue`, `battleAlwaysReady`, `battleAlwaysEnabled`). `src/ov02/pool_thunks.c` holds three one-call wrappers: `bufferAllocThunk` allocates a pool block and drops the handle, `poolBlockFreeIf` frees a pool block when its argument is nonzero, and `seInitFlagClearThunk`.

## The battle camera director

The camera of a character battle is directed by code in the main executable: `src/main/battleMode.c`, `src/main/battleCamShot.c`, `src/main/battleCamShotState.c` and `src/main/battleCamShotLists.c`. The last three files hold the camera shots. A shot has a name such as `c03` or `r80` and is made of commands, each one step of the shot. In `src/main/battleCamShot.c`, `gBattleCamShotCommandHandlers` is the handler table of the shot commands and the `gBattleCamShotRShotStream*` arrays are the command streams of `r` shots. The only text in these files is the name of the empty shot, カメラ無し ("No camera").

### The battle mode block

`gBattleModeActors` (at 0x3E0170) is a small block that the overlay and the main executable share.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `s8` | `battleMode` | 0 character battle, 1 E.S. battle, 2 a third mode |
| +0x01 | `s8` | `firstActorSlot` | The first actor of the current shot |
| +0x02 | `s8` | `secondActorSlot` | The second actor |
| +0x03 | `u8` | `nextSyncMode` | The camera phase (`gBattlePhase`) |
| +0x04 | `u8` | `syncMode` | The phase copied before the camera moves |
| +0x05 | `s8` | `suspended` | Nonzero stops the director (`battleCameraSuspend`) |

`battleSceneInit` enters mode 0 (`battleEnterModeZero`), and `src/ov02/battle_camera_shot.c` enters mode 1 for the E.S. battle. `battleEnterModeTwo` has no caller. Each enter clears the block and the 0xA0-byte camera record `gBattleRecord` and resets the camera state (`battleResetState`): the active studio camera gets state 4, the camera slots, tables and pending values are cleared, the shot state and the actor slots are reset. Actor slots 0 to 2 are the party and 3 to 7 the enemies, the places of the [unit table](#the-unit-table). The mode decides how an actor slot is measured: in mode 0 through `unitMotionResultGet` of the overlay, in mode 1 through the E.S. code. With no mode the radius is 0.5.

`battleCameraUpdate` runs once per frame after the actors are updated, unless the block is suspended. It selects the camera slots, restores pending camera values, loads the actor slots, runs the shot commands (`camShotResume`), updates the shot points (`camShotUpdate`), dispatches the phase, updates the camera slots, copies the phase and moves the camera (`cameraSyncMove`). The camera slots and tracks are described on [Cameras](cameras.md).

| Phase | Set by | Each frame |
| --- | --- | --- |
| 0 | `camShotIdle` | Nothing |
| 1 | `battleCameraResetFacing`, `battleCameraSetupSpecialMove` | `cameraTracksUpdate` on fixed camera values. Entering phase 1 also suspends shot requests for that frame |
| 2 | Any shot start (`camShotSet`) | `cameraTracksUpdate` plus the shot points |
| 3 | `camShotSetupPair` | `cameraAnimUpdate` on `gBattleRecord`, filled for an actor pair with the field of view 0.698 radians (40 degrees) and the base distance 13.0 of the camera from the actor it looks at (the radius of that actor is added) |
| 4 | `camShotEnd` | `battleCameraFramingUpdate` on `gBattleRecord` |

```mermaid
stateDiagram-v2
    [*] --> Idle: battleEnterModeZero
    Idle --> Fixed: battleCameraResetFacing<br/>or special move
    Idle --> Shot: camShotSet
    Fixed --> Shot: camShotSet
    Shot --> Shot: next shot
    Shot --> Pair: camShotSetupPair
    Shot --> Finish: camShotEnd
    Pair --> Finish: camShotEnd
    Finish --> Idle: camShotIdle
```

### Shots and their command stream

A shot (`CamShotEntry`) is a pair of pointers: a stream of floats and a name. A list of shots is a null-terminated array of shot pointers. `camShotSubmitRandom(list, slotA, slotB)` stores the two actor slots, and unless requests are suspended picks one shot of the list at random (`camShotPickRandom`), sets phase 2, makes the shot current (`camShotSet`), calls `cameraViewFitSetMargins(0.7, 0.55)` and clears the camera tables. Some submitters re-roll until the shot differs from the last one.

The stream is a list of commands, each a code followed by its arguments, all stored as floats. `camShotRunCommands` runs commands until one asks to wait or the stream ends, and continues from there in the next frame. A code outside 1 to 6 ends the shot.

| Code | Handler | Arguments | Meaning |
| --- | --- | --- | --- |
| 0 | none | none | End of the shot |
| 1 | `camCmdWait` | frames | Wait that many frames |
| 2 | `camCmdStart` | flags | Start the shot (`camShotBegin`) |
| 3 | `camCmdLookAt` | blend, x, y, z | The look-at point |
| 4 | `camCmdEye` | blend, x, y, z | The eye point |
| 5 | `camCmdMove` | kind, frames | Start a camera move. The points that follow become the end of the move |
| 6 | `camCmdRoll` | angle | An angle in radians (the shots use 0.5 to 12 degrees): the roll of the camera, set through `cameraRollSet` |

A point is placed between the two actors of the shot: the blend value 0 is the first actor, 1 the second, and x, y, z are an offset. The eye point is also pushed away from the actors by their radii (blended the same way) and never goes below a height of 0.5. Shot `c15`, for example, is the stream `2 0 | 3 0 0 -0.4 0 | 4 0 0.8 0.4 -1.05 | 1 12 | 5 4 10 | 3 0 0.15 -0.5 -0.15 | 4 0 2.05 1.25 -2.5 | 0`: a start, a still view of the first actor for 12 frames, then a move with curve kind 4 (a fast start) over 10 frames to a second view.

The flags of code 2 shape the shot. The state lives in `gCamShotStateStorage` (0xF0 bytes).

| Flag | Meaning |
| --- | --- |
| 0x1 | Keep refreshing the points after the first frame |
| 0x2 | Push the eye point out along x only |
| 0x4, 0x8, 0x10, 0x20, 0x2000, 0x4000 | Points that must fit in the frame: the two actors, all eight actors, or the actors of one side (`cameraViewFitMoveBack` with a 40 degree view) |
| 0x40 | Recompute the eye height from the distance to the look-at point |
| 0x80 | Keep the second actor's point at the first actor's height |
| 0x100 | Never mirror the shot |
| 0x200 | Pass the eye point to `cameraOrbitSet` instead of `cameraPositionSet` |
| 0x400 | Use the centre of one side (`battleActorGroupCentre`) instead of the second actor, without the radius push |
| 0x800 | Set the camera angles every frame |
| 0x1000 | Turn the offsets with the line between the actors |
| 0x8000 | Swap the actors when the first is an enemy |
| 0x10000 | Mirror x at random |
| 0x20000 | In mode 0, mirror by where the camera stands relative to the actors |

Shots are mirrored so that the camera stays on its side of the battle: x is negated when the current camera looks from the other side, z when the first actor is an enemy.

```mermaid
flowchart TD
    A["camShotSubmitRandom(list, slotA, slotB)"] --> B{"requests suspended?"}
    B -- yes --> Z["only the actor slots change"]
    B -- no --> C["random shot from the list<br/>phase 2"]
    C --> D["each frame: camShotRunCommands"]
    D --> E{"code"}
    E -- "1" --> F["wait frames"] --> D
    E -- "2" --> G["start: flags, mirror"] --> E
    E -- "3 / 4" --> H["look-at / eye point"] --> E
    E -- "5" --> I["move: kind, frames"] --> E
    E -- "6" --> J["roll angle"] --> E
    E -- "0 or other" --> K["shot ends"]
```

### Shot lists

`src/main/battleCamShot.c` holds 68 shots named `cNN` and `rNN` and 18 more named `r06` and `r23` to `r38`, `src/main/battleCamShotLists.c` 17 more (`r40` to `r100`). A few names start with four extra bytes, the byte 0x0C and three bytes `C0 40 40` or `40 C0 40`. Nothing in the game reads the names: `camShotSet` stores the pointer in the shot control block (`BattleCamShotControl.shotName`) and no code reads that field back, so the names and their extra bytes have no effect. The overlay picks the list by the moment of the battle:

| Caller | Moment | Lists |
| --- | --- | --- |
| `combatSessionStartEvent` (`src/ov02/combat_session_place.c`) | Start of an action | By command kind, action kind and command flags: `camShotSubmitTier*` (shots `c50` to `c59`, `c85` to `c88`), `camShotSubmitIndexEntry` (`c07` to `c13`), `camShotSubmitScoredEntry` (`c60` to `c62`), `camShotSubmitSlotPairByLevel` (`c02` to `c06`, `c23` to `c27`, `c33` to `c37`) |
| `combatSessionStartEvent` | Special moves with move flag 0x400 and command 0x41 to 0x44 | `battleCameraSetupSpecialMove` (fixed values, phase 1) |
| `src/ov02/unit_target_submit.c` | Target views | `c20`, `c15` to `c17`, `c40` and `c41`, `c45` and `c46`, `c70` and `c71`, `c90` to `c93`, and `c95` or `c96` by whether every party unit has targeting flag 0x4000 |
| `src/ov02/battle_advance.c` | Turn changes | `battleCameraResetFacing` |
| `battleCameraShotSet` (`src/ov02/battle_camera_shot.c`) | E.S. battle, 27 modes | The `r` shots of both files |

Several lists are chosen by a level that the overlay reports for each actor slot (`actorSlotGetLevel`), in three bands: 0 or less, 1 to 256, above 256. The level is the size class of the unit, bits 0x300 of the `motionFlags` of its stats (`unitMotionFlagBitsGet`, reached through `battleSlotLevelGet` of `src/main/battleMode.c`), the same bits that set the gaps of the formation (see [Battle rules and flow: The formation](battle.md#the-formation)). The bands are therefore normal units (0), class 0x100, and classes 0x200 and 0x300. Outside the character battle the level is always 0. `camShotSubmitSlotPairByLevel` also splits by the attacker's side (slot below 3). `camShotFinishScene` stores one of two records of five values in `gBattleRecord`, chosen by the highest enemy level, with a random sign on two of them, and ends the scene (phase 4).

```mermaid
sequenceDiagram
    participant S as action session (OV02)
    participant D as camera director (main)
    participant C as camera slots
    S->>D: combatSessionStartEvent picks a list
    D->>D: random shot, phase 2
    loop every frame
        D->>D: camShotRunCommands
        D->>C: look-at and eye points
        C->>C: cameraSyncMove
    end
    S->>D: battleCameraSuspend(1) during the attack
    S->>D: battleCameraSuspend(0) after it
    S->>D: camShotFinishScene (phase 4)
```

## The test play dump

`src/ov02/battle_counters_dump.c` writes the battle counters (`gBattleCounters`, see [Battle system](battle.md)) as CSV files to the development host: `host0:/home/xeno3/work/testplaydata/xeno3_NN.csv`. The texts are in Japanese and are converted from EUC-JP to Shift-JIS before writing (`eucToShiftJis`). A file has a title ("Xenosaga EP III test play data"), the start and end positions, a table of the ten party characters (level, battles joined, skills learned, both weapons, armour, ring, bracelet, necklace), a table of the E.S. (battles joined, weapons, frame, generator, CPU, ten disks), the overall counts (play time, encounters, escapes, money, segments, boost uses, charge uses), a table of Arts, Ether and special move uses, and per mode the average battle time and turns, for all battles and for bosses. Times are counted at 30 frames per second.

`battleCountersDumpAll` loops over the file numbers 0 to 49 and dumps each one that `stubReturnZeroSecondary` accepts. That function always returns 0 and `battleCountersDumpAll` has no caller, so the dump never runs in the released game.

## Limits and constants

| Constant | Value |
| --- | --- |
| Callback slots, task slots, map records, unit side slots | 2, 32, 2, 9 |
| Battle units with a lookup key (party) | 18 (`BATTLE_UNIT_COUNT`) |
| Actor slots of the camera director | 8 (0 to 2 party, 3 to 7 enemies) |
| Unit commands | 29 |
| Command queue entries per unit | 32 of 0x14 bytes |
| Step stack | 4 levels |
| Battle data file buffer | 0x20000 bytes |
| Face cut-in records | 2 |
| Move script categories | 11 |
| Battle sound slots | 8 |
| Status effect events | 12 |
| Script natives of `"bat"` | 60 |
| Camera shot commands | 6 codes plus the end |
