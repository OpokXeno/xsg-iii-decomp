# Maps and collision

A map is the 3D place the player walks through in the [field](field.md): a
corridor of a ship, a street of a colony, a room of a research station. It
reaches memory as one packed file per place. Once unpacked it is an archive of
three entries: the scene data that the map model is built from, extra data for
that model, and a block of collision data. The engine keeps everything that
belongs to the current place in one record, the game state block, and the code
that loads the map, builds the map model and resets the collision code lives
in `src/main/stageState.c`.

The collision data is called the **undulation** data in the code (`Undu`,
`undulate`). It is a set of triangle meshes. The main mesh says where the
floor is and where the walls are. More meshes of the same block mark areas
with a meaning: sound areas, camera areas, a floor light colour, invisible
walls that a script can switch off, and the floors of elevators that move
with their platform. Each triangle carries a kind code. The kind decides
whether the triangle can be stepped on, whether it blocks, whether it belongs
to an elevator and how it changes the movement of whoever walks on it
(moving walkways, slow ground, slopes that push).

Every actor that walks on the map owns a 48-byte collision object. The probe
`UnduCheck` takes the position and the movement of one frame, walks from
triangle to triangle across the mesh, slides along walls, keeps the actor out
of closed areas and returns the height of the floor under the new position.
Scripts steer the dynamic parts through the natives of the `id` module:
elevators, slopes, keep-off areas, camera areas and sound areas.

[← Back to the overview](../README.md)

## Source files

| File | Contents |
| --- | --- |
| `src/main/stageState.c` | The game state block (`gGameStateBlock`, `stateBlockGet`), reading a place's resource list (`gameIdFileLoad`), the map slots (`sceneSlotLoadRequest`, `slotLoadDone`), unpacking the map (`slotZeroLoadDecode`), `stageSetup` and `stateBlockReset`, markers, jump points, floor light ratio slots, the foot effect table, part alpha of the map model, the memory bank tests, the studio camera set-up and a few small helpers |
| `src/main/undulate.c` | The collision data and the probe: block fix-up (`mapFixupBlockRelocate`), `mapCollisionInit`, `mapRecordGroupFind`, the collision object defaults, the triangle tests written for VU0, the full search, the triangle walk (`mapStepRecord`, `UnduCheckSubCrossCheck`), the blocking rules, the push out of edges, keep-off blocks, moving floor meshes, the grid index, `UnduCheck` itself, the sound area object (`mapSoundAreaProbe`) and the camera area search |
| `src/main/undulateFlags.c` | The 32 keep-off flags (`gKeepOffFlags`) and the 32-bit camera area mask (`gCameraAreaMask`) |
| `src/main/undulatePoints.c` | The 16 slope records (`gSlopeRecordsStorage`, `gSlopeFlags`) and `slopeApplyPush`, which adds the push of a slope to a movement |
| `src/main/mapProbeTransform.c` | `floorKindMove`: turns the kind code of the floor under an actor into a change of its movement (walkway push, slow ground, slope) |
| `src/main/elevator.c` | The eight elevator records ("map flags"): their flag bits, binding to a map object, the move to a target, the per-frame step `elevatorStepAll`, and the push that keeps an actor inside the platform box |
| `src/main/mapProbeCollision.c` | The floor light probe: the collision object bound to the 0xA00 mesh and `mapFloorLightColourAt`, which reads a light colour from the vertex colours of the floor |
| `src/main/mapProbe.c` | The guide mesh probe of camera objects (group 0x200): `mapProbeSpanHit`, `mapProbeSegmentTest`, `mapProbeNearestPoint`, plus `cameraAnglesWrapPi`, a camera helper |
| `src/main/mapCollision.c` | Segment tests against the edges of a mesh: `mapCollisionSegmentIntersectXZ`, `mapCollisionGroupAllEdgeHits` and two helpers without callers |
| `include/main/undulate.h` | The triangle (`MapRecord`), the mesh entry (`MapFixupEntry`), the probe state (`MapRecordSet`), the collision object (`MapCollisionObject`) and the block header |
| `include/main/stageState.h` | `GameStateBlock`, `SceneData`, `StageModel`, the marker row `VecEntry` and the point slot `PointSlot` |
| `include/main/undulateFlags.h`, `include/main/undulatePoints.h`, `include/main/mapProbeCollision.h`, `include/main/mapProbeTransform.h` | Prototypes of the small files above |

Several files of other pages take part. `src/main/idModule.c` holds the
natives of the `id` module that scripts use to drive elevators, slopes and
areas (described in [Natives](../scripting/natives.md) and summarised in
[The id natives](#the-id-natives)). `src/main/gameScene.c` runs the steps
that enter a place ([Events](../scripting/events.md)). The actors that call
the probe are described in [Actors](../libraries/actors.md),
[Field enemies](field-enemies.md), [Field movement](field-movement.md) and
[Map units](map-units.md).

## How the parts fit together

The map of a place passes through three stages. First the packed file is read
into the bank of map slot 0. Then `slotZeroLoadDecode` unpacks it into a
block of its own, and `stageSetup` takes the archive apart, creates the map
model and hands the collision block to `mapCollisionInit`. From then on the
collision block stays where it is, and every probe of the frame reads it in
place.

The collision code keeps no copy of the meshes. It keeps pointers into the
block, a few tables of pointers to groups of the same kind, and some small
state that scripts can change: 32 keep-off flags, a 32-bit mask of camera
areas, 16 slope records and 8 elevator records. Actors, the camera and the
sound code each own collision objects and call `UnduCheck` or one of the
smaller probes with them.

```mermaid
flowchart TD
    F["packed map file<br/>bank 0xCF010000"] --> D["slotZeroLoadDecode<br/>xcBlockDecode"]
    D --> A["unpacked archive<br/>block 0xCF080000"]
    A --> S["stageSetup"]
    S --> E0["entry 0: scene data<br/>culling, model, record tables"]
    S --> E1["entry 1: model data"]
    S --> E2["entry 2: collision block"]
    E0 --> M["map model<br/>XenoActorAlloc"]
    E1 --> M
    E2 --> C["mapCollisionInit"]
    C --> G["group tables, flags,<br/>slopes, elevators"]
    G --> P["UnduCheck and the<br/>area probes"]
    N["id natives<br/>(scripts)"] --> G
    P --> AC["actors, camera,<br/>sound, light"]
```

## The stage state

### The game state block

`gGameStateBlock` (storage `gGameStateBlockStorage` at 0x0055CC00) is the
record of the current place. `stateBlockGet` returns its address and is the
only way most files reach it. `stateBlockClear` fills it with zeros once
when the game loop starts. Many files read the block through their own partial
views, which is why the same offset can carry different names in different
files.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x000` | int | `headValue` | Set by `stateBlockSetHead` when a scene starts (`gameSetupSceneMemory`) from the game loop word `+0x1C4`. Every writer of that word stores 0 (`src/main/gameScene.c`), and no code reads `headValue`, so the field carries no information |
| `+0x004` | s16 | `pendingValue` | Number of the place whose resource list is being read or was read last |
| `+0x008` | `SceneResourceList` | `pendingRecord` | The parsed resource list of that place, 0x304 bytes |
| `+0x30C` | s16 | `committedValue` | The place number that was entered |
| `+0x310` | `SceneResourceList` | `committedRecord` | Its resource list, copied by `stateBlockCommit` |
| `+0x614` | int[2] | `slotIds` | The key held by map slot 0 and map slot 1 |
| `+0x61C` | int[2] | `slotFlags` | 1 when the file of the slot has arrived |
| `+0x624` | int | `currentSlot` | The map key of slot 0 at the time `stageSetup` ran |
| `+0x630` | 16 x 32 bytes | (`gJumpPoints`) | The jump points, see [Jump points](#jump-points) |
| `+0x830` | `StageModel *` | `stageModel` | The map model. Other files call it `partsSelf` |
| `+0x834` | float | `gravity` | The gravity, set by the `cfmap` native `setGravity` (default -0.0210752692) |
| `+0x838` | float | `gravityParam` | The second value of `setGravity` (default 0.5). `RgDispModelReset` copies it into every new unit as the damping of its bounce (`+0x130`) |
| `+0x83C` | float | `unitRange` | 3.0 after `stageSetup`. `RgDispModelReset` multiplies it by the scale of the game loop block (`+0x16C`) to give every new unit its default range (`halfScale0`, see [Map units](map-units.md#the-slot-record)) |
| `+0x840` | float | `unitHeightBand` | 10000.0 after `stageSetup`. `RgDispModelReset` gives it, times the same scale, to every new unit as the height band of its examine test (`halfScale1`), so by default the band does not limit the test |
| `+0x850` | Vector4 | `vector850` | The colour scale of the models, (1, 1, 1, 1) after `stageSetup`. The `runtime` native `setMapColor` (`scriptMapColorSet` in `src/main/slotObjectNatives.c`) stores red, green and blue divided by 255 in it. `gameLoop` hands it to the model library every field frame (`pxySetColorScale`), and the save screen (`src/main/saveScreen.c`) does the same, so it tints every model drawn on the map |
| `+0x860` | 0x180 bytes | `light` | The light set of the map, prepared by `xglLightPrepare` and loaded into the model renderer |
| `+0x9E0` | int | `floorLightId` | The keep id of the floor light mesh, set by the native `setFloorLightID` |
| `+0x9E4` | `PointSlot[16]` | `floorLightRatios` | The floor light ratio slots, see [The floor light mesh](#the-floor-light-mesh-0xa00) |
| `+0xAE4` | int[100] | `footEffects` | The foot effect table (`gEffectWordTable`), see [The foot effect table](#the-foot-effect-table) |
| `+0xC74` | float | `shadowStrength` | The shadow strength of the place, 0.2 after `stageSetup`. No fade reads it. The units created by `src/main/doorSpawner.c` and `src/main/playerSpawner.c` copy it into the shadow strength of their actor (`+0xA0`, see [Actors](../libraries/actors.md)), and the `cfmap` native `setLight` with light 3 writes argument 2 in hundredths into it and into the actor of every unit of the kinds 0x1, 0x2 and 0x4 (mask 7: the player, people and cast characters, `sbNativeSetLight` in `src/main/find_native_method.c`) |
| `+0xC78` | `SceneData *` | `sceneData` | Archive entry 0 |
| `+0xC7C` | void * | `extraData` | Archive entry 1 |
| `+0xC80` | void * | `collisionData` | Archive entry 2, the collision block |
| `+0xC84` | u8 * | `markerTable` | The marker table, entry 0 of group 0x300 |
| `+0xC88` | `VecEntry *` | `markerEntries` | Its first row |
| `+0xC8C` | int | `sceneRecordCount` | Number of records of the first record table of the scene data |
| `+0xC90` | u8 * | `sceneRecords` | That table |
| `+0xC94` | int | `subSceneRecordCount` | Number of records of the second table |
| `+0xC98` | u8 * | `subSceneRecords` | That table |
| `+0xC9C` | `SceneData *` | `subSceneData` | The second header inside the scene data |
| `+0xCA0` | u8[256] | `partFlags` | One flag byte per part of the map model |
| `+0xDA0` | float[256] | `partWeights` | One weight per part, 1.0 after `stageSetup` |

The block is 0x11A0 bytes long. Other pages use parts of it: the resource
lists and the map slots are described in
[Files and resources](../architecture/files-and-resources.md#loading-a-place)
and [Events](../scripting/events.md), and the `cfmap` natives that write the
gravity, the lights and the map parts are listed in
[Natives](../scripting/natives.md).

### Loading the map of a place

The read of a place is described in full in
[Files and resources](../architecture/files-and-resources.md#loading-a-place).
In short, `gameIdFileLoad(place, isPositive)` reads the resource list
`cf\NNNN.t` (the code first tries `cf\us\NNNN.t`, which no place has) into the 2048-byte buffer
`gGameIdFileBuffer` at 0x0055DDC0. Its callback `stateBlockCdReadDone`
parses it into `pendingRecord`, and when the number was passed positive it
also starts the read of the packed map into slot 0 with
`sceneSlotLoadRequest(mapKey, 0, 0)`. Two map slots exist. Slot `n` has
the pool bank with the role `0xCF010000 + n`.

| Function | What it does |
| --- | --- |
| `sceneSlotLoadRequest(key, slot, channel)` | Does nothing when the slot already holds `key`. A key of 0 clears the load token of the slot. Otherwise it finds the bank of the slot and queues the file with `xcLoadFile`. Returns 1 when the slot holds the key or the read is queued |
| `slotLoadDone` | The callback of that read. When the slot still waits for this key, it tags the pool block with the key and sets `slotFlags[slot]` |
| `slotLoadedId(slot)` | -1 for an empty slot, 0 while the file is on its way, the key once it has arrived |
| `sceneSlotIdsClear(slot)` | Forgets the key and the loaded flag of a slot |
| `stateBlockCommit` | Copies `pendingValue` and `pendingRecord` into `committedValue` and `committedRecord` |

When the steps of the scene runtime reach `sceneRecordUpdate`
(`src/main/gameScene.c`) and slot 0 reports the map as loaded, the map is
taken apart in three calls.

1. `stateBlockReset` clears the pointers of the old place: the map model,
   the three archive entries, the marker table and both record tables. It
   clears the jump points (`jumpPointsClear`) and the floor light slots
   (`floorLightSlotsReset`) and calls `mapCollisionInit` with the cleared
   collision pointer, which leaves the collision code without a block.
2. `slotZeroLoadDecode` finds the packed map in the bank `0xCF010000`. It
   finds the block with the role `0xCF080000`, or allocates one of the size
   in the second word of the packed file and tags it with that role, and
   unpacks the map into it with `xcBlockDecode`. It returns 1 when the
   decoder reports success. The packed format and the decoder are described
   in [Files and resources](../architecture/files-and-resources.md).
3. `stageSetup` builds the place from the unpacked archive. Both steps 2 and
   3 are skipped when the loop flag 2 says that the place has no map.

```mermaid
sequenceDiagram
    participant Scene as sceneRecordUpdate
    participant State as stageState.c
    participant Coll as undulate.c
    participant Actor as XenoActor
    Scene->>State: slotLoadedId(0) != 0
    Scene->>State: stateBlockReset
    State->>Coll: mapCollisionInit(0)
    Scene->>State: slotZeroLoadDecode
    State->>State: xcBlockDecode into 0xCF080000
    Scene->>State: stageSetup
    State->>Coll: mapCollisionInit(collision entry)
    State->>Coll: mapRecordGroupFind(0x300, -1)
    State->>Actor: XenoActorAlloc, XenoActorRebuildBuffers
    State->>Actor: XenoActorSetPartFlags, SetPartWeights
```

### `stageSetup` step by step

`stageSetup` returns 0 when there is no block with the role `0xCF080000`
or when no actor record is free for the map model, and 1 otherwise. It works
in this order.

1. It stores the key of slot 0 in `currentSlot` and clears the jump points.
2. It sets the four floats at `+0x834` to `+0x840` to -0.0210752692, 0.5,
   3.0 and 10000.0, and the vector at `+0x850` to (1, 1, 1, 1).
3. It resets the light blocks of the actors (`xenoActorLightResetBlocks`),
   prepares the light set of the block with `xglLightPrepare` and loads it
   into the model renderer with `pxyModelRenderStateLoadLight`.
4. It frees the 16 floor light slots (`floorLightSlotsReset`).
5. It copies the 100 default words `gFootEffectDefaults` into the foot effect
   table at `+0xAE4` (0x190 bytes).
6. It reads the archive header. The archive starts with rows of
   (offset, size). A row with size 0 is an absent entry. Entry 0 becomes
   `sceneData`, entry 1 `extraData` and entry 2 `collisionData`. A field map
   has these three rows. Only battle maps have a fourth one, which is not
   read here (the byte layout of the map files is on
   [Maps and field data](../formats/maps-and-field-data.md)).
7. It sets `shadowStrength` to 0.2, hands the scene data to
   `xglCullingMapLoad` (the culling volumes of the map, described in
   [xgl](../libraries/xgl.md)) and sets the fade distance scale of the actors
   to 1.0.
8. It calls `mapCollisionInit(collisionData)`, which fixes up the collision
   block and resets all dynamic collision state (see
   [Initialising the collision state](#initialising-the-collision-state)).
9. It looks up the marker table, the first entry of group 0x300. The rows
   start 0x10 bytes after the entry.
10. When there is scene data, it reads the count at `+0x34` and the table
    offset at `+0x6C` of the scene data header into `sceneRecordCount` and
    `sceneRecords`. The offset at `+0xD0` leads to a second header of the
    same form, whose count and table become `subSceneRecordCount` and
    `subSceneRecords`. What the two tables hold is the subject of
    [Map units](map-units.md) and
    [Maps and field data](../formats/maps-and-field-data.md).
11. It creates the map model (`XenoActorAlloc`), described below.

```
unpacked map (block 0xCF080000)
+0x00  entry 0: offset, size  -> scene data (SceneData header)
+0x08  entry 1: offset, size  -> model data (extraData)
+0x10  entry 2: offset, size  -> collision block (MapFixupBlock)
+0x18  entry 3: offset, size  (battle maps only, not read by stageSetup)
...    entry data

SceneData
+0x34  recordCount        +0x6C  recordTableOffset
+0xD0  subSceneOffset -> a second SceneData-like header
```

### The map model

The map is drawn as an actor of the actor pool, which lets it use the model
code, the lights and the part animation of the characters (see
[Actors](../libraries/actors.md)). `stageSetup` sets bit 0x40000000 of its
draw flags, puts it at the origin with no rotation and a scale of 1, clears
its two 32-byte visibility masks, stores the scene data and the model data in
it and calls `XenoActorRebuildBuffers(model, extraData)`. Then it zeroes
`partFlags` and sets all 256 `partWeights` to 1.0, and hands both tables to
the model with `XenoActorSetPartFlags` and `XenoActorSetPartWeights`.

The `StageModel` view of the actor record names the fields that this code
and the map natives touch.

| Offset | Field | Meaning |
| --- | --- | --- |
| `+0x20` | `position` | (0, 0, 0, 1) |
| `+0x50` | `rotation` | (0, 0, 0, 1) |
| `+0x80` | `scale` | (1, 1, 1, 1) |
| `+0x90` | `drawFlags` | Bit 0x40000000 is set for the map. Its meaning belongs to the actor page |
| `+0x2F0` | `visibility` | 256 bits, one per part. The `cfmap` native `visibleMapParts(part, show)` sets the bit of a part when `show` is 0 and clears it otherwise, so a set bit hides the part |
| `+0x310` | `subVisibility` | A second mask of 256 bits, cleared by `stageSetup` |
| `+0x350` | `partAlpha` | One alpha byte per part |
| `+0x504` | `sceneData` | The scene data of the place |
| `+0x508` | `extraData` | The model data of the place |

`stagePartAlphaSet(part, weight)` changes the transparency of one part. It
refuses a part number above 0x100, clears bit 0 of `partFlags[part]` and
writes the alpha byte: 255 for a weight above 0.99, otherwise
`weight * 255`. The display models of [Map units](map-units.md) call it.

### Markers

The marker table is the first entry of group 0x300 of the collision block. Its
first halfword is the number of rows, and the rows start at `+0x10`. Each row
(`VecEntry`) is 16 bytes.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x0` | float[3] | `x`, `y`, `z` | Position in the map |
| `+0xC` | s16 | `value` | A direction. `gameScene.c` multiplies it by 0.0015339807 (2π / 4096), so the unit is 1/4096 of a turn |
| `+0xE` | u16 | `id` | The marker number |

`markerPositionGet(out, id)` first writes (0, 0, 0, 1) to `out`. For id -1
or a map without markers it returns 0. Otherwise it searches the rows for the
id and writes the position and returns the direction. An id that is not in the
table falls back to the first row, so a wrong marker number puts an actor at
the first marker of the map. The natives that use markers are `jumpLocator`,
which moves the player to a marker, and `jumpPos` through
`jumpPointAdd` (see [Natives](../scripting/natives.md)). The scene code
places the camera object on a marker when it enters a place.

### Jump points

The 16 records of `gJumpPoints` (at `+0x630` of the state block, 32 bytes
each) are the exits of the place. The native `jumpPos` adds one with
`jumpPointAdd(id, place, entry, offset)`. The position comes from the
offset argument when one is given, otherwise from the marker with the same id,
whose direction goes into `w`.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | float[4] | `x`, `y`, `z`, `w` | Position and direction |
| `+0x10` | s16 | `id` | Point number, -1 for a free record |
| `+0x12` | s16 | `destinationPlace` | The place the point leads to |
| `+0x14` | s16 | `destinationEntry` | The entry number in that place |

`jumpPointAdd` takes the first free record, or updates the place and the
entry of a record with the same id. It returns 0 when all 16 are used.
`jumpPointFind(id)` stops at the first free record. `jumpPointNearest
(position)` returns the point nearest to a position within 14 units times the
runtime scale, with a bonus of 3 units for points whose place equals the key
in map slot 0. How the field preloads the place of the nearest point and how
the jump itself happens is described in
[Events](../scripting/events.md) and
[Files and resources](../architecture/files-and-resources.md#loading-a-place).

### The foot effect table

The 100 words at `+0xAE4` of the state block (`gEffectWordTable`, named
`footEffects` in the header) map a sound area number to an effect.
`wordTableGet(n)` and `wordTableSet(n, value)` read and write a word and
refuse `n` of 100 or more. The `cfmap` native `setFootEffect(n, file)`
stores the effect named by a file argument. `stageSetup` fills the table
from `gFootEffectDefaults` (at 0x00531388), which has 24 non-zero words.

| Area numbers | Default word |
| --- | --- |
| 41 to 43 | `0x101F4029` |
| 44 to 46 | `0x101F402C` |
| 47 to 49 | `0x101F402F` |
| 50 to 52 | `0x101F4032` |
| 53 to 55 | `0x101F4035` |
| 56 to 58 | `0x101F4038` |
| 71 to 73 | `0x101F4047` |
| 74 to 76 | `0x101F404A` |

All other words are 0. The footstep effect code of `src/main/sc_get.c`
probes the sound area under a foot (see
[The sound area mesh](#the-sound-area-mesh-0x700)), takes the word of that
area and spawns the effect. For the areas 71 to 76 it also keeps the height of
the area mesh, so the effect sits on a surface above the floor. A word is an
effect key of the [sef](../libraries/sef.md) library: kind 1 (`ce`), index 500
and the sub number in the low twelve bits, so `0x101F4029` is the file
`ef\esd\ce500\ce500_041.esd`. The sub number of each default is the first
area number of its group, and three neighbouring areas share one effect (the
footstep sound is still chosen by the area number itself, see
[The sound area mesh](#the-sound-area-mesh-0x700)). The texture names stored
in the eight effect files show the surface of each group.

| Areas | Effect file | Textures in the file | Surface |
| --- | --- | --- | --- |
| 41 to 43 | `ce500_041.esd` | `siba_04_.bmp`, `tuti_02_.bmp` | Grass and earth |
| 44 to 46 | `ce500_044.esd` | `tuti_02_.bmp` | Earth |
| 47 to 49 | `ce500_047.esd` | `hamon47.bmp` | Ripples, shallow water on the floor |
| 50 to 52 | `ce500_050.esd` | `hai01_50.bmp` | Ash |
| 53 to 55 | `ce500_053.esd` | `hai01_53.bmp` | Ash, a second kind |
| 56 to 58 | `ce500_056.esd` | `suna01.bmp` | Sand |
| 71 to 73 | `ce500_071.esd` | `hamon03.bmp` | Ripples on a water surface |
| 74 to 76 | `ce500_074.esd` | `tubu74_01.bmp` | Drops, a splash of water |

The texture names are Japanese words: *shiba* is grass, *tsuchi* earth,
*hamon* ripples, *hai* ash, *suna* sand and *tsubu* drops. The areas 71 to 76,
the only ones whose effect is lifted to the height of the area mesh, are
therefore a water surface that the actor wades through.

### Other functions of `stageState.c`

The file also holds functions that have little to do with the map. They are
listed here so that every function of the file has a home.

| Function | What it does |
| --- | --- |
| `memoryBanksReserve(mask)` | Reserves the pool banks of the scene kinds selected in `mask` with `poolBlockAcquireByTag`, which returns an existing block with the role or allocates and tags a new one. Mask bit 0x1: `0xCF800000` (0x100000 bytes) and `0xCF801000` (0x39800). Mask bit 0x2: the map slot banks `0xCF010000` (2 MiB) and `0xCF010001` (0x120080), `0xCF010100` to `0xCF010102` (0x70880 each, the role `0xCF010100` is asked for twice), `0xCF010200`, `0xCF010201`, `0xCF010210`, `0xCF010211`, `0xCF010220`, `0xCF010221` (0x10080 each) and `0xCF010300` (0x4E080). Mask bit 0x4: `0xCF020000` to `0xCF020002` (0xA3880 each). Mask bit 0x8: `0xCF040000` to `0xCF040003` (0x64080), `0xCF040100` to `0xCF040103` (0x85080) and `0xCF040200` to `0xCF040203` (0x1C080). Returns 1 when every block was obtained |
| `memoryBanksReset(mask)` | Releases the blocks of the selected banks with `poolReleaseMatching`: mask bit 0x1 `0xCF80xxxx`, 0x2 `0xCF01xxxx`, 0x4 `0xCF02xxxx`, 0x8 `0xCF04xxxx`, 0x10 `0xCF08xxxx` (the unpacked map), 0x20 `0xCF10xxxx` |
| `memoryRangeInitDefault` | Initialises the pool over 0x00E00000 to 0x01200000. No caller |
| `poolBlockAcquireByTag(size, role)` | Used by `memoryBanksReserve`, see above |
| `studioCameraInit` | Resets the studio and initialises its main camera (`xglStudioReset`, `xglStudioMainCameraInit`) |
| `studioMainCameraSetup` | Selects studio 0, initialises camera 0 on pad port 0 and activates it, with the value -0.104719758 (-6 degrees in radians) at `+0xA0` and 2.5 at `+0xD4` |
| `collisionSetPositionY(position, delta, object)` | Runs `UnduCheck` and stores the height in `position->y`, keeping the words at `+0x00`, `+0x04` and `+0x24` of the object (the hit triangle, the previous triangle and the kind) unchanged. No caller |
| `angleWrapTurns(angle, turns)` | Converts radians to degrees, scales by `turns` with rounding (`roundScaledToInt`) and wraps into 0 to `turns * 360`. The script natives that return an angle call it with 100, so scripts see angles in hundredths of a degree from 0 to 35999 |
| `roundScaledToInt(a, b)` | `a * b` rounded half away from zero |
| `actorFacingError` | The absolute angle between an actor's facing (`rotation.y`) and a direction computed by `MMathCalcDir`. Its callers in [Map units](map-units.md) and [Field](field.md) pass a point as a second argument and compare the result with 30, 45, 60 and 80 degrees |

How the scene kinds choose their banks is shown in
[Files and resources](../architecture/files-and-resources.md) and the pool
itself in [Memory](../architecture/memory.md).

## The collision block

### Blocks, groups and entries

The collision block is archive entry 2 of the unpacked map. It is a small tree
of tables whose pointers are stored as offsets from the start of the block and
turned into addresses once, when the block is first used.

- The block header (`MapFixupBlock`) starts with a flag byte, a group count
  and a halfword. The fix-up copies the halfword into
  `sMapFixupBlockHeaderWord`, and no code reads it there or in the block, so
  it has no effect on the game. Its values in the files (2 to 24) match no
  count of the block (see
  [Maps and field data: The header](../formats/maps-and-field-data.md#the-header)).
  The group offsets follow from `+0x04`, one word per group.
- Each group (`MapFixupGroup`) starts with a type halfword, an entry count
  byte and a relocation byte. The entry offsets follow from `+0x04`.
- Each entry is one mesh (`MapFixupEntry`, also `MapRecordGroup`), or for a
  few group types some other table.

```
MapFixupBlock               MapFixupGroup               MapFixupEntry (mesh)
+0x00 flags  (3, then 0x83) +0x00 groupType  (u16)       +0x00 recordCount (u16)
+0x01 groupCount            +0x02 entry count (u8)       +0x02 keepId      (u16)
+0x02 halfword (not read)   +0x03 relocation byte        +0x04 vertices    -> Vector4[]
+0x04 group offset 0        +0x04 entry offset 0         +0x08 planes      -> Vector4[]
+0x08 group offset 1        +0x08 entry offset 1         +0x0C kindTable   -> 8-byte rows
...                         ...                          +0x10 records     MapRecord[recordCount]
```

The keep id is the number by which code and scripts select one mesh of a
group. Elevator and keep-off code also use `keepId - 1` as an index into their
own tables, so keep ids of those groups start at 1.

### Fixing up the block

`mapFixupBlockRelocate(block)` runs once per block. It first stores the block
as the current block (`sCurrentFixupBlock`). A null block or a block whose
flag byte already has bit 0x80 is left alone. A flag byte other than 3 marks
the block as unusable: the current block and all group tables are cleared.
For a block with flag 3 it walks the groups.

1. It turns each group offset into an address.
2. A group of type 0x0F00 is the grid index (see [The grid index](#the-grid-index)).
   Its two pointer arrays are relocated, every 0x30-byte grid record between
   the two offsets stored at `+0x0C` and `+0x14` of the index header has its two cell
   sizes at `+0x18` and `+0x1C` replaced by their inverses, and
   `mapGridIndex` points to the group data.
3. A group whose type has the high byte 0x0B is a list of keep-off blocks.
   Each entry offset becomes an address and only the vertex pointer of the
   entry is relocated. The first such group becomes the keep-off block table
   (`mapSweepBlockEntries`, `mapSweepBlockCount`).
4. A group with the high byte 0x05 holds moving floor meshes. The three
   pointers of each entry are relocated, and the first such group becomes
   `mapMovingFloorTable` and `mapMovingFloorCount`.
5. A group with the high byte 0x04 holds camera area meshes. The same
   relocation, and the first such group becomes `mapCameraAreaTable` and
   `mapCameraAreaCount`.
6. Every other group is relocated by its relocation byte: 0 relocates the
   three pointers of each entry, 1 relocates nothing, 3 relocates only the
   word at `+0x04`.

At the end it sets bit 0x80 of the flag byte, so a loaded block reads 0x83.

```mermaid
flowchart TD
    A["mapFixupBlockRelocate(block)"] --> B{"block == 0 or<br/>flags & 0x80?"}
    B -->|yes| Z["return"]
    B -->|no| C{"flags == 3?"}
    C -->|no| X["clear current block<br/>and all group tables"]
    C -->|yes| D["for each group:<br/>offset -> address"]
    D --> E{"group type"}
    E -->|"0x0F00"| G["grid index:<br/>relocate arrays,<br/>invert cell sizes"]
    E -->|"0x0Bxx"| K["keep-off blocks:<br/>vertex pointer only"]
    E -->|"0x05xx"| M["moving floors:<br/>three pointers"]
    E -->|"0x04xx"| S["camera areas:<br/>three pointers"]
    E -->|other| O["by relocation byte<br/>0: three, 1: none, 3: one"]
    G --> F["flags |= 0x80"]
    K --> F
    M --> F
    S --> F
    O --> F
```

### Group types

The group types are known from the code that asks for them. Most callers use
`mapRecordGroupFind(type, keepId)` and keep the returned pointer.

| Type | Contents | Used by |
| --- | --- | --- |
| `0x0100` | The walkable meshes. The first entry is the main floor of the map. An actor can be bound to another entry by its keep id | `mapSetupCollisionObject` (default mesh), the actor and spawn code of [Map units](map-units.md) and [Field enemies](field-enemies.md) |
| `0x0200` | Guide meshes for moving camera objects, selected by keep id | `src/main/mapProbe.c`, see [Guide meshes of camera objects](#guide-meshes-of-camera-objects-0x200) |
| `0x0300` | The marker table | `stageSetup`, see [Markers](#markers) |
| `0x04xx` | Camera area meshes: boxed meshes whose kind `0x300 + c` replaces the camera code of the 0x0600 mesh while their bit is switched on | `mapSetKindFromCameraAreas`, see [Camera areas](#camera-areas-0x400) |
| `0x05xx` | Moving floor meshes of the elevators | `mapMovingFloorProbe`, see [Moving floor meshes](#moving-floor-meshes-0x500) |
| `0x0600` | The camera mesh: a triangle mesh whose kind `0x300 + c` names the camera `c` of the place the player stands in | `cameraMeshSelect` in `src/main/game_camera.c`, see [Cameras](cameras.md) |
| `0x0700` | Sound area meshes | The sound area object, see [The sound area mesh](#the-sound-area-mesh-0x700) |
| `0x0A00` | Floor light meshes, whose vertices carry colours | The floor light object, see [The floor light mesh](#the-floor-light-mesh-0xa00) |
| `0x0Bxx` | Keep-off blocks, meshes whose open edges act as walls that scripts can remove | `mapSweepBlockList`, see [Keep-off blocks](#keep-off-blocks-0x0b00) |
| `0x0C00` | The spline paths of the field camera: a list of 31 slots, each path with two or three curves (track, position, look) | `cameraPathBlocksSelect` in `src/main/cameraModule.c`, see [Cameras](cameras.md) |
| `0x0F00` | The grid index that speeds up the full search | `mapCheckGridCells`, see [The grid index](#the-grid-index) |

Several comments in other files call `mapRecordGroupFind` an allocator and
read the type as a byte size ("the 0x600-byte camera resource"). The function
allocates nothing. It only finds an entry of an existing block.

### Finding an entry

`mapRecordGroupFind(type, keepId)` returns 0 without a current block. It
fixes up the block when that has not happened yet and returns 0 when the flag
byte is not 0x83. Then it walks the groups and skips those whose type
halfword is not exactly `type`. In the first matching group:

- A negative keep id returns the first entry, unless the relocation byte is 3.
- With relocation byte 0 (or any other value but 3) it returns the first entry
  whose keep id equals `keepId`.
- With relocation byte 3 it returns the first entry itself for any keep id
  other than -1, and for -1 the word at `+0x04` of the first entry.

When the first matching group has no entry with the keep id, the walk goes on
with the next group of the same type. It returns 0 when nothing matches.

### Triangles

A mesh entry holds a vertex array, a plane array, a kind table and the
triangles. Vertices are `Vector4` (x, y, z, w). The triangles
(`MapRecord`) are 16 bytes each.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x0` | u16 | `kind` | Index into the kind table of the entry, or the kind code itself when the entry has no kind table |
| `+0x2` | s16[3] | `neighbour` | Index of the triangle across edge 0 (vertex 0 to 1), edge 1 (1 to 2) and edge 2 (2 to 0). -1 marks an open edge, the border of the mesh |
| `+0x8` | u16[3] | `vertexIndex` | The three corners in the vertex array |
| `+0xE` | u16 | `planeIndex` | The plane of the triangle in the plane array |

The kind table has 8-byte rows. The first word of a row is the **kind code**.
The second word is not read by the collision code. Since several triangles
share a row, the kind table keeps the mesh small and lets one change of a row
change many triangles. The plane vector is used by `mapPlaneDistance` to
compute the floor height at a point. The height at a point `p` is
`corner.y + (corner - p).x * plane.x + (corner - p).z * plane.z`, where
`corner` is the first corner of the triangle. A plane is therefore stored as
`(gx, ny, gz, 0)`: `x` and `z` are the height gradients along X and Z with
the sign reversed, and `y` is the Y component of the unit normal,
`1 / sqrt(1 + gx² + gz²)`. The plane needs no stored distance, because the
corner gives the height. The values of the disc files follow these relations
(see [Maps and field data: Vertices and planes](../formats/maps-and-field-data.md#vertices-and-planes)).
The `y` of the plane is also used to measure how steep a triangle is (see
[The result](#the-result)).

### Kind codes

The kind code decides how a triangle behaves. The code tests the following
patterns.

| Kind code | Meaning |
| --- | --- |
| `3`, with an attribute in bits 4 to 7 | A blocking triangle. With attribute 0 it blocks every actor. With attribute `n` it blocks only the actors whose class byte is `n` (see [What stops a step](#what-stops-a-step)) |
| `4` | No floor. The height searches ignore such a triangle, and an exit through its edge starts a full search |
| `0x100 + n` (n in the low byte) | An exit of the place. The field reads the kind under the player every frame and, for a kind of this range, leaves through jump point `n + 1` (`playerExitTriangleCheck` in `src/main/gameLoop.c`, see [The field](field.md) and [Jump points](#jump-points)) |
| `0x200 + n` (n from 0 to 7, in bits 0 to 3) | The floor of elevator `n`. Its height comes from the elevator, not from the plane (see [Map flags: elevators and moving floors](#map-flags-elevators-and-moving-floors)) |
| `0x10000 + d * 0x100 + w` (d from 1 to 15) | A moving walkway. It pushes the walker in one of eight directions (45 degrees apart, d and d + 8 give the same direction) with the weight `w` |
| `0x10000 + c` (c from 0 to 3) | Slow ground. The movement is shortened by the steepness of the step |
| `0x10000 + s * 0x10 + 4...15` | A slope driven by slope record `s` (see [Slopes](#slopes)) |
| any other | Plain floor. The movement is scaled by the steepness of the step |

Codes of the camera area, sound area and floor light meshes are numbers chosen
by the map data: the camera code reads the low byte, the sound code the low
byte plus one, the light code the low four bits plus one.

### The grid index

The full search tests every triangle of a mesh. A large map makes that slow,
so the block can carry a grid index in a group of type 0x0F00. When
`mapGridIndex` points to one, `mapCheckAll` and
`mapCheckAllByProbeDistance` first ask `mapCheckGridCells`.

The index header (`MapBlockIndex`) names the meshes it covers.

| Offset | Field | Meaning |
| --- | --- | --- |
| `+0x00` | `recordSetCount` | Number of indexed meshes |
| `+0x04` | `recordTables` | Per mesh, the address of its triangle array |
| `+0x08` | `gridTables` | Per mesh, its top grid |
| `+0x0C` | `subGridBase` | Base of the offsets of sub-grids |
| `+0x10` | `listBase` | Base of the offsets of triangle lists |
| `+0x14` | `dataBase` | Base of the offsets of cells and entries |

A grid (`MapGrid`) covers a rectangle of the XZ plane.

| Offset | Field | Meaning |
| --- | --- | --- |
| `+0x00` | `cellsOffset` | One byte per cell |
| `+0x04` | `entriesOffset` | One word per cell |
| `+0x08` | `minX`, `minZ` | The corner of the grid |
| `+0x18` | `scaleX`, `scaleZ` | 1 / cell size, inverted at fix-up |
| `+0x20` | `width`, `depth` | Number of cells along X and Z |

The cell of a point is `(x - minX) * scaleX` by `(z - minZ) * scaleZ`, and
the cell number is `cellX * depth + cellZ`. A cell byte of 0xFF means that
the cell is divided further: its word is the offset of a sub-grid, and the
point is placed in that sub-grid, clamped to its edges. Any other byte is the
number of triangles in the cell, and the word is the offset of a list of
triangle numbers (s16). Only those triangles are tested. A point outside the
top grid counts as handled with no hit, so there is no floor outside the
indexed area. A mesh that is not in the index is searched in full.

```mermaid
flowchart TD
    A["mapCheckGridCells(set, flag)"] --> B{"set's triangles<br/>in the index?"}
    B -->|no| N["return 0:<br/>search every triangle"]
    B -->|yes| C["cell of the point<br/>in the top grid"]
    C --> D{"inside the grid?"}
    D -->|no| H["return 1:<br/>no hit"]
    D -->|yes| E{"cell byte == 0xFF?"}
    E -->|yes| F["move to the sub-grid,<br/>clamp the cell"]
    F --> E
    E -->|no| L["test the listed triangles<br/>(plane or edge distance)"]
    L --> R["return 1"]
```

## The collision object

Everything that walks on the map owns a **collision object**
(`MapCollisionObject`, 48 bytes). Actors carry one at `+0x6A0` of their
record, map objects, emitters and the camera own one, and the collision code
keeps three of its own. The object remembers the triangle under its owner from
frame to frame, which lets the next probe start there instead of searching the
whole mesh. `mapCollisionObjectInit` writes the defaults.

| Offset | Type | Field | Default | Meaning |
| --- | --- | --- | --- | --- |
| `+0x00` | `MapRecord *` | `record` | 0 | The triangle the owner stands on, 0 when it stands on none |
| `+0x04` | `MapRecord *` | `previousRecord` | 0 | The triangle of the probe before |
| `+0x08` | u16 | `flags` | 0 | The keep id of the moving floor the owner stands on, 0 for none (see [Moving floor meshes](#moving-floor-meshes-0x500)) |
| `+0x0A` | u16 | `bits` | 0 | Behaviour bits of the probe, table below |
| `+0x0C` | u32 | `countWord` | 0 | The wall edge touched last: two vertex numbers, the first in the low half |
| `+0x10` | u8 | `count` | 4 | Number of passes of the triangle walk |
| `+0x11` | u8 | `loopCount` | 200 | Number of triangles one pass may cross |
| `+0x12` | u8 | `missCount` | 0 | Probes in a row without a triangle |
| `+0x13` | u8 | `wallClass` | 0xFF | The class of the owner for class walls (see [What stops a step](#what-stops-a-step)). 0xFF matches no wall |
| `+0x14` | float | `heightTolerance` | 1.0 | How far above the owner a floor may be and still be taken |
| `+0x18` | float | `distance` | -1000.0 | The floor height of the last probe |
| `+0x1C` | `MapRecordGroup *` | `block` | 0 | The mesh to probe. 0 means the first mesh of group 0x100 |
| `+0x20` | `MapRecordSet *` | `recordSet` | 0x70000000 | Where the probe keeps its work state, the scratchpad by default |
| `+0x24` | int | `kind` | 0 | The kind code of the triangle under the owner |
| `+0x28` | float | `unitWeight` | 1.0 | A movement factor computed from the steepness of the step (see [The result](#the-result)) |
| `+0x2C` | float | `radius` | 0.5 | Radius of the owner for the push out of walls |

The value -1000.0 (`MAP_HEIGHT_NONE` in the source) means "no floor" in every
height of this code.

### Behaviour bits

The halfword at `+0x0A` selects what a probe does.

| Bit | Meaning |
| --- | --- |
| `0x0007` | The slide mode used when the movement meets a wall: 0 stop, 1 stop but leave the mesh freely, 2 slide along the wall, 3 stop at the wall (see [Slide modes](#slide-modes)). Values 4 to 7 act like 0 |
| `0x0010` | Compute `unitWeight` from the steepness of the step |
| `0x0020` | When the full search finds no triangle, retry with the triangles whose edge is within 0.02 of the point |
| `0x0100` | Push the owner out of walls closer than its radius |
| `0x0200` | After more than 60 probes in a row without a triangle, snap the owner to the nearest triangle |
| `0x0400` | After the probe, set `kind` from the camera area meshes |
| `0x0800` | Ignore class walls (kind 3) and skip the keep-off blocks |
| `0x1000` | Do a full search on the next probe. The probe clears the bit |
| `0x2000` | Test the moving floor meshes of the elevators first |
| `0x4000` | Always do a full search, never walk from the last triangle |
| `0x8000` | Probing is off. `UnduCheck` only adds the movement to the position |

The objects of the code use these values.

| Object | Bits | Mesh |
| --- | --- | --- |
| Actors (`XenoActorAlloc` resets them) | 0, then set by the actor code | First entry of group 0x100, or one chosen by keep id |
| The sound area object `gMapSoundAreaObject` | 0x4800 | Group 0x700 |
| The floor light object `gMapFloorLightObject` | 0x4800 | Group 0x0A00 |
| The field camera probe `gCameraProbe` (`src/main/game_camera.c`) | 0x4C00 | Group 0x100 |
| The guide probe `gMapProbeObjectStorage` (`src/main/mapProbe.c`) | 0x803, height tolerance 1000 | Group 0x200 |
| The stream actor runtime (`src/main/fieldAiSlots.c`) | 0x803 | Group 0x100 |

### The probe state

A probe works in a record set (`MapRecordSet`), a 0x1A0-byte block that
`mapSetupCollisionObject` fills at the start of each probe. By default it is
the start of the scratchpad, the fast 16 KiB memory of the EE at 0x70000000,
shared with the effect code. The source knows the record set through several
partial views, and only the offsets below are named.

| Offset | Field | Meaning |
| --- | --- | --- |
| `+0x00` | work start | A copy of the start, used inside a moving floor |
| `+0x10` | work point | A copy of the moving point, used inside a moving floor |
| `+0x20` | `start` | The position before the move |
| `+0x30` | `origin` | The moving point: the end of the move, pulled back by walls |
| `+0x40` | `motion` | The move in X and Z, written by the triangle walk |
| `+0x54` | `motion` pointer | The movement vector, or 0 for a probe on the spot |
| `+0x58` | `collisionObject` | The object of the probe |
| `+0x5C` | `triangleCount` | Triangles of the mesh |
| `+0x60`, `+0x64`, `+0x68`, `+0x6C` | `vertices`, `planes`, `records`, `kindTable` | The arrays of the mesh |
| `+0x70` | `heightTolerance` | Copied from the object |
| `+0x74` | `collisionHeight` | The best floor height so far, -1000 for none |
| `+0x78` | `collisionRecord` | The triangle of that height |
| `+0x80`, `+0x81` | pass and step counters | Count down from `count` and `loopCount` |
| `+0x84` | `hitKind` | Kind code of the last edge or neighbour tested |
| `+0x88` | `hitEdge` | The wall edge touched last (two vertex numbers) |
| `+0x90`, `+0x94` | `edgeStart`, `edgeEnd` | The edge being tested |
| `+0xA0` | `radius` | Copied from the object |
| `+0xA4` | `heightBase` | The height of the start |
| `+0xAC` | moving floor keep id | Copied from and back to the object's `flags` |
| `+0xB0`, `+0xC0` | `planeA`, `planeB` | The three edge values of the end point and of the start |
| `+0xD0` | `triangleVertex[3]` | The corners of the triangle being tested |
| `+0xE0` | `hit` | A crossing point or a push direction |
| `+0x100`, `+0x110` | elevator words, shift | The position of an elevator, the shift of a moving floor |
| `+0x140`, `+0x144` | `probeStart`, `origin` pointers | Point to `+0x20` and `+0x30`, or to the work copies |

The push out of walls also uses work arrays after the record set: 300
triangle numbers from `+0x150`, 300 edge bytes from `+0x3A8`, then a bit per
triangle and the list of touched edges, each aligned to 16 bytes.

`mapSetupCollisionObject(position, delta, object)` returns 0 when the block
cannot be fixed up or when the object has no mesh and the block has no group
0x100. Otherwise it copies the arrays of the mesh, sets the start to the
position, the height to -1000 and the triangle to none, clears `countWord`,
copies the radius, the height tolerance and the moving floor keep id, and
points `probeStart` and `origin` at the two vectors of the set. A delta whose
x, y or z word holds 0x7FFFFFFF is treated as no movement.

## The probe: `UnduCheck`

`UnduCheck(position, delta, object)` is the movement and height test of the
game. 13 files outside `src/main/undulate.c` call it: the player movement,
the field enemies, the path walkers, the stream actors, map units, the camera
and others. It moves the owner by `delta` (or tests it on the spot when
`delta` is 0), keeps it on the mesh and out of walls, writes the new X and Z
into `position` and returns the floor height. It does not write
`position->y`. The callers do that themselves, usually after smoothing.

### Step by step

1. When there is no current block, or the object has bit 0x8000, the delta is
   added to the position and the probe fails: `record` and `kind` become 0,
   `distance` 0 and `unitWeight` 1, and the result is -1000.
2. `mapSetupCollisionObject` prepares the record set. Without one the probe
   fails the same way.
3. With bit 0x200, `missCount` counts the probes without a triangle. Past 60
   the position is snapped to the nearest triangle and the previous triangle
   is forgotten. A probe with a triangle resets the count.
4. With bit 0x2000, the moving floor meshes are tried first. When the owner
   is on one, the result is written and returned at once.
5. When the object has no triangle, or bit 0x4000 or 0x1000 is set, or it
   stands on an elevator floor, a **full search** at the start point is done
   (`mapCheckAll`) and the result written. When that finds nothing and bit
   0x20 is set, the search is repeated with the edge test
   (`mapCheckAllByProbeDistance`). When there is still nothing, the probe
   returns -1000. Otherwise the result is cleared again and the walk goes on.
6. The walk starts at the object's triangle, or its previous one. A pointer
   that lies outside the triangle array of the mesh (the owner changed mesh)
   is replaced by the first triangle.
7. The end point is the start plus the movement. When the end point lies in
   the start triangle, its height there is the result. When there is no
   movement, a full search is done. Otherwise the **triangle walk**
   `UnduCheckSubCrossCheck` follows the movement across the mesh.
8. Unless bit 0x800 is set, the movement is tested against the keep-off blocks
   (`mapSweepBlockList`).
9. With bit 0x100 and a triangle found, the owner is pushed out of walls that
   are closer than its radius (`mapPushOriginOutOfRecordEdges`).
10. `UnduCheckResultCheck` writes the result into the object. With bit 0x400
    the camera area meshes then set `kind` (`mapSetKindFromCameraAreas`).

```mermaid
flowchart TD
    A["UnduCheck(position, delta, object)"] --> B{"block and<br/>not 0x8000?"}
    B -->|no| X["position += delta<br/>return -1000"]
    B -->|yes| C["mapSetupCollisionObject"]
    C --> D{"0x2000 and on a<br/>moving floor?"}
    D -->|yes| R["UnduCheckResultCheck"]
    D -->|no| E{"no triangle, 0x4000,<br/>0x1000 or elevator?"}
    E -->|yes| F["full search at the start<br/>(edge search with 0x20)"]
    F --> G{"found?"}
    G -->|no| Y["return -1000"]
    G -->|yes| H
    E -->|no| H["start triangle"]
    H --> I{"end point in<br/>start triangle?"}
    I -->|yes| J["height there"]
    I -->|"no, no movement"| K["full search"]
    I -->|"no, movement"| L["triangle walk<br/>UnduCheckSubCrossCheck"]
    J --> M["keep-off blocks<br/>(unless 0x800)"]
    K --> M
    L --> M
    M --> N["push out of walls<br/>(with 0x100)"]
    N --> R
    R --> O["camera area kind<br/>(with 0x400)"]
```

### The triangle tests

Several tests run on the vector unit VU0 in macro mode, with the three corners
of a triangle loaded into vector registers. The maths is plain 2D geometry in
the XZ plane.

- `mapTriangleEdgePlanes` computes, for a point and the three edges of a
  triangle, the three 2D cross products "edge times (point - edge start)". The
  sign of each says on which side of the edge the point lies.
- `mapPointOutsideTriangle(point)` runs that computation and compares the
  three values with zero using the clip flags of VU0. It returns 0 when the
  point lies inside the triangle (or on its border).
- `mapStoreEdgePlanes(out)` stores the three values for later use.
- `mapPlaneDistance(point, corner, plane)` returns the height of the
  triangle's plane at the point, as given in [Triangles](#triangles).
- `mapRecordPlaneDistance(set, triangle)` returns that height when the
  moving point lies inside the triangle, otherwise -1000.
- `UnduCheckSub(set, triangle)` returns the plane height when the point is
  within 0.02 of one of the three edges (`mapSegmentDistanceXZ`), otherwise
  -1000. It catches points that fall just between two triangles.

### The full search and the height rule

`mapCheckAll(set)` asks the grid index first. When the mesh is not indexed it
tests every triangle with `mapRecordPlaneDistance`. A triangle with kind code
4 is skipped. Every other hit goes to `mapCheckSubHeightCheck`, which keeps
one floor:

- The first hit is always kept.
- A later hit replaces it when its height is closer to the height of the
  moving point than the kept one, and is not higher than the point plus the
  height tolerance.

With several floors above each other (a bridge over a street, two storeys of a
room), the floor nearest the owner's feet wins, and a floor above the head is
taken only when nothing else was found. `mapCheckAllByProbeDistance` is the
same search with the edge test `UnduCheckSub` instead of the inside test.

### Walking across triangles

`mapStepRecord(set, triangle, start, end)` decides what happens to a movement
that starts in a triangle. It computes the edge values of the end point. When
all three say "inside", it returns 4. Otherwise it computes the edge values of
the start and looks for an edge that the start is inside of and the end is
outside of, and whose line the movement really crosses (the 2D cross products
of the movement with both edge ends have opposite signs). For that edge:

- An open edge (neighbour -1) returns the edge number plus 1 (1, 2 or 3) and
  stores the kind code of the triangle in `hitKind`.
- A neighbour that stops the step (see below) returns the edge number plus
  257.
- Any other neighbour is returned as a pointer, and the walk continues there.

It returns 0 when no edge qualifies, which ends the walk.

```mermaid
flowchart TD
    A["mapStepRecord(set, tri, start, end)"] --> B{"end inside tri?"}
    B -->|yes| C["return 4"]
    B -->|no| D["find the edge the<br/>movement crosses"]
    D --> E{"edge found?"}
    E -->|no| Z["return 0"]
    E -->|yes| F{"neighbour == -1?"}
    F -->|yes| G["hitKind = kind of tri<br/>return edge + 1"]
    F -->|no| H{"mapRecordBlocksProbe or<br/>mapRecordEdgeMissesSegment?"}
    H -->|yes| I["return edge + 257"]
    H -->|no| J["return neighbour<br/>(walk on)"]
```

### What stops a step

A step into a neighbour triangle is refused when
`mapRecordBlocksProbe(set, neighbour)` returns 1. It reads the kind code of
the neighbour into `hitKind` and checks four cases.

1. **Class walls.** The neighbour has the kind 3 pattern (code 3 with any
   attribute in bits 4 to 7) and the object lacks bit 0x800. Attribute 0
   blocks everyone. Attribute `n` blocks only an object whose class byte at
   `+0x13` is `n`. The default class 0xFF matches no attribute, so most
   actors are stopped only by attribute 0. The player has class 1, and people,
   cast characters and field enemies have class 2 (see
   [Map units: Ground binding](map-units.md#ground-binding)). The maps of the
   disc use both: 185 ground triangles are walls for class 1 only, which stop
   the player and let people and enemies through, and 44 are walls for class
   2 only, which keep people and enemies in their zone while the player walks
   on. No map has a wall for a class above 2 (see
   [Maps and field data: Ground](../formats/maps-and-field-data.md#ground-0x0100)).
2. **Leaving an elevator.** The owner stands on an elevator floor (`kind`
   0x200 + n) and the neighbour is not an elevator floor. When bit 1 of
   elevator `n` is clear the step is refused. When it is set, the step is
   refused if the middle of the crossed edge is 0.5 or more above or below the
   owner.
3. **Boarding an elevator.** The owner is not on an elevator floor and the
   neighbour is the floor of elevator `n`. When bit 0 of elevator `n` is
   clear the step is refused. When it is set, the step is refused if the
   elevator's height differs by 0.5 or more from the owner's.
4. Otherwise the step is allowed.

A second test, `mapRecordEdgeMissesSegment`, guards slope triangles. When the
neighbour is a slope (kind `0x10000 + s * 0x10 + 4...15`, no walkway
direction) and the owner is not already on that same kind, the movement of the
frame is turned by slope record `s` (`slopeApplyPush`). When the
turned movement is parallel to the crossed edge, or crosses its line outside
the edge, the step is refused. An owner can therefore walk onto a slope only
when the slope's push does not carry it straight back out.

### Slide modes

`UnduCheckSubCrossCheck(set, object, triangle)` runs the walk. It makes up to
`count` passes (4 by default). In each pass it calls `mapStepRecord` up to
`loopCount` times (200), following the neighbours. A pass ends in one of
three ways.

- The end point lies in a triangle (result 4). Its plane height is offered to
  the height rule and the walk is over.
- The movement leaves the mesh or is refused (results 1 to 3, or 257 to 259).
  The edge is a wall, and the slide mode decides.
- The walk finds no edge or runs out of steps.

When the edge that ended the pass has the kind code 4, a full search is made at
the end point, and the walk ends when it finds a floor. When a triangle was kept, the two
vertex numbers of its edge with the number of the result are stored as
`hitEdge`. Then the
slide mode (`bits & 7`) acts.

| Mode | Behaviour at a wall |
| --- | --- |
| 0, 1, 4 to 7 | The walk stops. No new floor is found, so the result keeps no triangle. In mode 1 the owner is still moved to the end point (it may leave the mesh), in the other modes it stays |
| 2 | Slide. In the first two passes the end point is moved straight onto the line of the wall (along the wall's normal, with a margin of 0.001 times the edge length), and the next pass starts again from the start triangle. The owner keeps the part of its movement that runs along the wall. When the angle between the movement and the wall changes sign between passes (a corner), or from the third pass on, the end point is put 0.01 before the crossing of the wall, or back at the start when the crossing lies outside the movement. In the last pass the start triangle gives the height and the walk ends |
| 3 | Stop at the wall. The end point is put 0.01 before the crossing, the height of the current triangle is taken and the walk ends |

When all passes are used without an end, the start triangle is kept with the
last height of the object, and the end point is put back on the start.

```mermaid
stateDiagram-v2
    [*] --> Pass
    Pass --> Step: mapStepRecord
    Step --> Step: neighbour, steps left
    Step --> Inside: result 4
    Step --> Wall: result 1-3 or 257-259
    Step --> End: no edge
    Inside --> [*]: height kept
    Wall --> Search: edge kind 4
    Search --> [*]: floor found
    Search --> Mode: no floor
    Wall --> Mode
    Mode --> End: mode 0, 1
    Mode --> Pass: mode 2, slide and retry
    Mode --> [*]: mode 3, stop at wall
    Mode --> [*]: mode 2, last pass
    End --> [*]
```

### Pushing out of walls

A movement that ends just beside a wall leaves the owner's body half inside it.
With bit 0x100, `mapPushOriginOutOfRecordEdges` moves the owner out. It repeats
up to 10 times.

1. A flood fill starts at the triangle found. It visits neighbours across every
   edge that lies within 1.2 times the radius of the point, up to 300
   triangles (a bit per triangle marks the visited ones). Each open edge or
   edge into a refused neighbour that lies that close is a **contact edge**.
   When there is none, the push ends.
2. The movement from the saved start to the point is cut into substeps. With
   two contact vertices (one edge) there is one substep. Otherwise the count
   is the length of the movement divided by 0.04 times the radius, plus one,
   at most 10. The point goes back to the start.
3. For each substep the point advances. Every contact edge closer than the
   radius pushes it away along the edge's normal by the overlap plus 0.001,
   and the pushes are averaged. When the nearest point of an edge is one of
   its ends, that corner pushes the point away radially in a second loop.
4. The triangle walk runs again from the start to the corrected point. When it
   finds no floor, the triangle and height from before are restored.

```mermaid
flowchart TD
    A["mapPushOriginOutOfRecordEdges"] --> B["flood fill from the found triangle<br/>edges within 1.2 x radius"]
    B --> C{"contact edges?"}
    C -->|no| Z["done"]
    C -->|yes| D["substeps: 1, or length / (0.04 x radius) + 1, at most 10"]
    D --> E["advance, push from edges<br/>and corners within the radius"]
    E --> F{"anything pushed?"}
    F -->|no| Z
    F -->|yes| G["triangle walk again"]
    G --> H{"10 rounds?"}
    H -->|no| B
    H -->|yes| Z
```

### Keep-off blocks (0x0B00)

Keep-off blocks are small meshes whose open edges act as walls. They are not
part of the floor. Each one belongs to a flag that a script sets and clears
with the `id` native `keepoff(n, value)` (`undulateFlagSetNative`), so a
map can close a passage and open it again when the story moves on. 53 maps
of the disc have such blocks, 141 in all (see
[Maps and field data: Keep-off blocks](../formats/maps-and-field-data.md#keep-off-blocks-0x0b00)).
Each block (`MapRecordBlock`) has a bounding box.

| Offset | Field | Meaning |
| --- | --- | --- |
| `+0x00` | `recordCount` | Number of triangles |
| `+0x02` | `keepId` | The keep-off flag of the block is `keepId - 1` |
| `+0x04` | `vertices` | The vertex array |
| `+0x08` | `yMax`, `yMin` | Height range |
| `+0x10` | `xMax`, `xMin` | X range |
| `+0x18` | `zMax`, `zMin` | Z range |
| `+0x20` | `records` | The triangles |

`mapSweepBlockList(set, triangle)` runs after the floor was found (it does
nothing when the walk kept no triangle). For each block of the table:

1. When the keep-off flag `keepId - 1` is 0, the block is skipped.
2. Up to three sample points along the movement (at 0, 0.35 and 0.7 of the way
   from the moving point back to the start) are tested against the box,
   widened by the radius in X and Z and by 0.01 in height. The first sample
   inside the box selects the block.
3. `mapSweepOpenEdges` tests each open edge of the block against the line
   from the moving point to the start (`mapRaySegmentXZ`). On a crossing the
   point is put 80% of the way from the start to the crossing, and the
   triangle walk runs again.
4. When bit 0 of the flag byte with the number of the block (its position in
   the table, not its keep id) is set, `mapPushOriginOutOfOpenEdges` also
   pushes the point out of every open edge closer than the radius, in five
   passes, and runs the triangle walk again.

After `mapCollisionInit` every flag is 1, so every block is active with the
push. A script removes a barrier with `keepoff(n, 0)`. A value with bit 0
clear but other bits set (2, for example) keeps the crossing test without the
push.

```mermaid
flowchart LR
    A["mapSweepBlockList"] --> B{"flag keepId-1<br/>!= 0?"}
    B -->|no| S["skip block"]
    B -->|yes| C{"a sample point<br/>in the box?"}
    C -->|no| S
    C -->|yes| D["mapSweepOpenEdges:<br/>stop before the edge"]
    D --> E{"flag bit 0<br/>of block index?"}
    E -->|yes| F["mapPushOriginOutOfOpenEdges"]
    E -->|no| S
```

### The result

`UnduCheckResultCheck(set, object, position)` copies the outcome into the
object and returns the height.

1. It clears bit 0x1000 of the object, copies `hitEdge` into `countWord` and
   the height into `distance`.
2. With a triangle: the old triangle becomes `previousRecord`, the new one
   `record`, and its kind code `kind`.
3. `unitWeight` is 1, except when bit 0x10 is set and there was a movement.
   On slow ground (kind `0x10000 + c`, c below 4, no walkway direction) it is
   the height change of the step divided by the movement length times the
   length of the vector (-nx * ny, 1 - ny, -nz * ny) built from the plane,
   capped at 1. On any other floor it is the horizontal length of the step
   divided by its length in 3D, the cosine of the climb, when the step is at
   least 0.001 long.
4. On an elevator floor the height is replaced by the elevator's height and
   `unitWeight` is 1.
5. The moving floor keep id goes back to `flags`, and with a movement the X
   and Z of the moving point are written into `position`.
6. Without a triangle, `record` and `kind` become 0. In slide mode 1 with a
   movement, the position still moves to the end point.

`unitWeight` is how the floor slows the owner down. The movement code passes
it to `floorKindMove` for the next frame (see
[Floor kinds and movement](#floor-kinds-and-movement)).

### Snapping and other entry points

`mapSnapToNearestTriangle(position, object)` puts the position, in X and Z,
on the centroid of the triangle whose centroid is nearest. It is used by the
recovery of bit 0x200 and by `mapBindAndSnapObject`, which prepares the object
first. `mapProbeScratchMove(position)` sets up a collision object at the
start of the scratchpad with its record set at 0x70000030 and probes on the
spot. `mapBindAndSnapObject`, `mapProbeScratchMove` and two stubs,
`mapHookNoop` and `mapHookReturnZero`, have no caller.

## Floor kinds and movement

The kind of the floor under an actor changes how it moves in the next frame.
The movement code builds the movement vector of the frame, with the speed in
`w`, and passes it through `floorKindMove(out, in, object, always)`
before it calls `UnduCheck`. The function reads two fields of the actor's
collision object: the kind code at `+0x24` and `unitWeight` at `+0x28`
(the source views them as a `FloorKindView` with `modeWord` and
`scale`). Two wrappers exist: `floorKindMoveAlways` passes `always = 1` and is
used by the player's walking code (`src/main/playerController.c`) and the flat
map objects (`src/main/trap.c`). `floorKindMoveStream` passes 0 and is used
by the stream-driven actors of `src/main/fieldAiSlots.c`.

| Floor kind | New movement |
| --- | --- |
| `0x10000 + d * 0x100 + w`, d from 1 | Moving walkway. The angle is 180 - 45 * (d - 1) degrees, the weight is `w` (0.5 when `w` is 0). The movement gains `(sin angle, 0, cos angle) * speed * weight`. d = 1 pushes toward -Z, 3 toward +X, 5 toward +Z, 7 toward -X |
| `0x10000 + c`, c from 0 to 3 | Slow ground. X and Z are multiplied by `1 - c * unitWeight`, or by `1 - unitWeight * 0.5` when c is 0 |
| `0x10000 + s * 0x10 + 4...15` | Slope record `s`. With `always = 1`, or when bit 2 of the record's flags is set, the slope push of `slopeApplyPush` is applied. Otherwise X and Z are multiplied by `unitWeight` |
| any other | X and Z are multiplied by `unitWeight` |

In every case the new movement has Y = 0. Since `unitWeight` is the cosine of
the climb on plain floor, a climb shortens the horizontal step, and slow ground
can shorten it much more.

```mermaid
flowchart TD
    A["floorKindMove(out, in, object, always)"] --> B{"kind & 0xFFFF0000<br/>== 0x10000?"}
    B -->|no| P["out = in x unitWeight"]
    B -->|yes| C{"walkway direction<br/>bits 8-11?"}
    C -->|yes| W["out = in + direction x speed x weight"]
    C -->|no| D{"low nibble < 4?"}
    D -->|yes| S["out = in x (1 - c x unitWeight)"]
    D -->|no| E{"always, or slope<br/>flag bit 2?"}
    E -->|yes| T["slopeApplyPush<br/>slope s"]
    E -->|no| P
```

### Slopes

The map has 16 slope records (`gSlopeRecordsStorage` at 0x008E5D30, 16
`Vector4`) and one flag byte per record (`gSlopeFlags` at
0x008E5E30). A record holds the sine and the cosine of a direction, a speed
and a weight. The source calls them "undulate points" or "vectors".

| Field | Meaning |
| --- | --- |
| `x` | sine of the direction |
| `y` | cosine of the direction |
| `z` | speed of the push |
| `w` | weight kept of the walker's own movement |
| flag bit 0 (1) | Constant mode, set by `slopeSpeed` |
| flag bit 1 (2) | Speed mode, set by `slopeSet` |
| flag bit 2 (4) | The slope also acts on the stream-driven actors, see below |

`slopeApplyPush(out, in, s)` computes the new movement.

- In speed mode the push is `(x, 0, y) * z * in.w`: it grows with the speed
  of the walker. The result is `in * w + push` in X and Z.
- In constant mode the push is `(x, 0, y) * z`, the same every frame. The
  result is `in * w + push`.
- With neither mode the movement is not changed.

The script natives of the `id` module write the records. The first argument
is the record number from 1 to 16.

- `slopeSet(n, angle, speed, weight)` (`slopeSetSpeedMode`): the angle
  is in hundredths of a degree, speed and weight are in hundredths. Speed
  mode.
- `slopeSpeed(n, angle, speed, weight)` (`slopeSetConstantMode`): the
  same, but the speed is also divided by 30. The push is added once per frame
  and the field runs at 30 frames per second (`gVsyncsPerFrame` 2, see
  [Rendering](../architecture/rendering.md)), so the script gives this speed
  per second. Constant mode.
- `slopeoff(n, value)` (`slopeSetStreamActors`): a value of 0 sets bit
  2, any other value clears it.

The slope push always acts on the player (`always = 1`). Bit 2 extends it to
the stream-driven actors. After `mapCollisionInit` every record is
(0, 0, 0, 1) with no flag, so every slope of the map does nothing until its
place script sets it. A slope with a strong constant push and a weight of 0
moves anyone on it in one direction, like a slide or a current. The slope
edge test of [What stops a step](#what-stops-a-step) uses the same records.
`slopeDirectionGet` returns the direction of a record as (x, 0, y, 0)
and has no caller.

## Map flags: elevators and moving floors

The source calls them map flags (`mapFlag*`). The names of their script
natives, `elvActive`, `elvNoOut`, `elvMove` and `elvSetBox`, show what they
are: elevators. More precisely, an elevator here is any map object that moves
on a script's order and carries the actors standing on it: lifts, moving
platforms, bridges. There are eight of them per place.

### The elevator table

The eight records are kept as parallel arrays in one 0x160-byte table at
0x008E5E40 (`gElevatorTableBytes`). The source reaches parts of it through
four names and three struct views.

| Offset | Type | Contents |
| --- | --- | --- |
| `+0x000` | u8[8] (16 reserved) | Flag byte of each elevator |
| `+0x010` | pointer[8] | Where the position is written after each step: the position vector of the map object's source record |
| `+0x030` | pointer[8] | The model of the map object (`gElevatorModelPtrs`, 0x008E5E70). Its position is at `+0x20`, its size at `+0x10`, its rotation about Y at `+0x54` |
| `+0x050` | int[8] | The id of the elevator, -1 when free. Scripts select an elevator by this value |
| `+0x070` | float[8] x 3 | Target X, Y and Z (`gElevatorTargetsX` names the start) |
| `+0x0D0` | float[8] x 3 | Step per frame in X, Y and Z |
| `+0x130` | u16[8] | Edge mask of the box (`gElevatorEdgeMask`) |
| `+0x140` | u16[8] | Length of the move in frames |
| `+0x150` | u16[8] | Frame counter of the move |

| Flag bit | Set by | Meaning |
| --- | --- | --- |
| `0x01` | `elvActive` | Actors may step onto the elevator floor |
| `0x02` | `elvNoOut` | Actors may step off the elevator floor |
| `0x04` | `elvMove` | The elevator is moving |
| `0x08` | `elvSetBox` | The box edges keep actors on the platform |

`elevatorTableReset` clears the flag bytes and the model pointers and sets all
ids to -1. It runs from `mapCollisionInit` and again from
`gameInitSceneSubsystems` when a scene starts. The flag bits are tested with
`elevatorTestActive` to `elevatorTestBox` and set with `elevatorSetActive` and
`elevatorSetExitOpen`. The name of `elvNoOut` reads as "no way out", but the code
lets actors off only while its bit is set. The place scripts pass 0 to close
the platform and 1 to open it again (see [Riding](#riding)). No script of the
disc calls `elvSetBox`.

### Binding a map object

An elevator comes to life when the map objects of the place are created.
`elevatorPartCreate` in `src/main/doorSpawner.c` (see
[Map units](map-units.md)) creates a map object from one row of a table of the
scene data, with a model and a matrix, and then calls
`elevatorBind(resourceId, variant, object)`. The variant number (1 to 8) is
the elevator number plus one.

1. The position vector of the object's source record (at `+0x30` of the record
   at `+0x158` of the object) is copied into the model's position at `+0x20`.
2. The elevator gets the model pointer, the resource id as its id, and the
   address of that source vector as its output.
3. `mapMovingFloorSetOrigin(variant, position)` tells the moving floor mesh with
   the keep id `variant` where its platform stands (see
   [Moving floor meshes](#moving-floor-meshes-0x500)).
4. The steps are cleared and the target is set to the present position.

### Moving

`elvMove(id, x, y, z, frames)` calls `elevatorStartMove`. Each of x, y and z is
in hundredths and may be left out, which keeps that coordinate. With 0 frames
the elevator jumps to the target at once. Otherwise the step per frame is
`(target - position) / frames` and bit 0x04 is set.

`elevatorStepAll` runs once per frame in the frame loop of the field, right
after the script threads and before the update callbacks of the map objects
and the actors (`src/main/gameLoop.c`, see [Field](field.md)). For each
elevator with bit 0x04:

1. While the frame counter is below the frame count, the step is added to the
   model's position.
2. When the counter reaches the frame count, the position is set to the
   target, the steps are cleared and bit 0x04 is cleared. When bit 0x08 is set
   and the high nibble of the edge mask is not 0, the edge mask is replaced by
   that nibble (see [The box](#the-box)).
3. The counter is incremented and the position is copied to the output vector,
   so the map object follows the model.

A move of `n` frames therefore has `n` steps and a last frame that lands on
the target exactly. `elevatorStep` steps one elevator the same way and has
no caller.

```mermaid
stateDiagram-v2
    [*] --> Free: elevatorTableReset
    Free --> Bound: elevatorBind
    Bound --> Moving: elvMove, frames > 0
    Bound --> Bound: elvMove, frames = 0 (jump)
    Moving --> Moving: elevatorStepAll, counter < frames
    Moving --> Bound: counter = frames, snap to target,<br/>pending box edge opens
    Bound --> Free: next place
```

### Riding

The floor of an elevator is a set of triangles of the main mesh with the kind
code `0x200 + n`. The probe treats them in three ways.

- **Height.** On such a triangle the floor height is the height of elevator
  `n` (the Y of its model), whatever the plane of the triangle says
  (`UnduCheckResultCheck`). The rider goes up and down with the platform.
- **Full search.** A probe that starts on an elevator floor always begins with
  a full search, so the rider is found again after the platform moved.
- **Boarding and leaving.** The rules of
  [What stops a step](#what-stops-a-step) let an actor step on only when bit
  0x01 is set and the platform is within 0.5 of its height, and step off only
  when bit 0x02 is set and the floor beyond is within 0.5 of its height.

Scripts use this to open and close a lift. When a place starts, its script
calls `elvActive(id, 1)` and `elvNoOut(id, 1)` and puts the platform at its
stop with an `elvMove` whose frame count is left empty, which moves it at
once. For a ride the script changes the bits first and sets them again at the
destination. The place scripts of the disc (`cf\us\*.sb`) do it in two ways.

- Both bits cleared. The scripts of the places whose maps have moving floor
  meshes (see below), for example 1450, 1870, 1900, 1920, 3230, 3410 and 4370,
  call `elvActive(id, 0)` and `elvNoOut(id, 0)` before the ride and
  `elvNoOut(id, 1)` and `elvActive(id, 1)` at the stop. Place 1450 moves a lift
  to the height 12 over 150 frames in this state.
- Only `elvNoOut` cleared. Place 3110 calls `elvNoOut(601, 0)` before its
  moves and `elvNoOut(601, 1)` after them, so the party may board but not
  step off while the platform travels.

Over all place scripts `elvActive` is called 128 times with 1 and 63 times
with 0, `elvNoOut` 174 times with 1 and 145 times with 0, in 56 scripts. The
ids are 600 to 606 and 999.

### The box

A platform can also have a fence. With bit 0x08, the stream-driven actors that
stand on elevator `n` are kept inside a rectangle by
`elevatorBoxPush(n, out, movement, actor)`, which the slide code of
`src/main/slotBehaviours.c` calls (see
[Field movement](field-movement.md)).

The rectangle is the size vector of the model, halved, turned by the model's
rotation about Y and placed at its position. Its corners in the model's own
frame are A (+x, +z), B (-x, +z), C (+x, -z) and D (-x, -z). Each side has a
bit in the edge mask.

| Bit | Side |
| --- | --- |
| `0x1` | A to B, the +Z side |
| `0x2` | B to D, the -X side |
| `0x4` | C to D, the -Z side |
| `0x8` | A to C, the +X side |

A side whose bit is set is open. A closed side, or every side while the
elevator moves, pushes the actor away when its centre comes closer than its
radius (`mapPointStepOut`, which also adds 0.0001). The pushes are added to the
movement.

`elvSetBox(id, a, b)` calls `elevatorSetBox`. With `a = 0` the mask and bit
0x08 are cleared. Otherwise the mask becomes `1 << (a - 1)`, so side `a` (1 to
4) is open now. A non-zero `b` adds `1 << (b + 3)`, a bit of the high nibble,
and bit 0x08 is set. When the next move ends, the high nibble replaces the
mask, so side `b` opens and side `a` closes. A lift that is entered from one
side and left from the other is set up with one call.

```
          +Z
     B ---------- A        bit 0x1: A-B
     |            |        bit 0x2: B-D
 -X  |  platform  |  +X    bit 0x4: C-D
     |            |        bit 0x8: A-C
     D ---------- C
          -Z
 (model frame, turned by rotation.y, size = model +0x10 halved)
```

### Moving floor meshes (0x500)

A group of type 0x05xx holds meshes that belong to an elevator platform. The
keep id of such a mesh is the elevator number plus one. Its entries have a
longer header (`MapMovingFloorGroup`).

| Offset | Field | Meaning |
| --- | --- | --- |
| `+0x00` | `recordCount`, `keepId` | As in every mesh |
| `+0x04` | `vertices`, `planes`, `kindTable` | As in every mesh |
| `+0x10` | `maxBounds` | Upper corner of the mesh in X and Z |
| `+0x20` | `minBounds` | Lower corner |
| `+0x30` | `basePosition` | Position of the mesh in the map data |
| `+0x40` | (16 bytes) | Not read |
| `+0x50` | `movedPosition` | `basePosition` minus the platform position at binding time, written by `mapMovingFloorSetOrigin` |
| `+0x60` | `records` | The triangles |

`mapMovingFloorProbe` (bit 0x2000 of the probe) tests them before anything else.

1. When the owner stands on the floor of elevator `n` and that elevator is
   moving, the start of the probe is shifted by the step of the elevator in
   this frame, so the owner is carried along.
2. For each moving floor mesh whose elevator has neither bit 0x01 nor bit 0x02
   set, the shift is the elevator's present position plus `movedPosition`. The
   start, minus the shift, gives a point in the mesh's own frame. A point
   outside the X and Z bounds, or in no triangle, skips the mesh.
3. Otherwise the record set is switched to this mesh. With a movement, the end
   point is tested in the triangle and, when it lies outside, the triangle walk
   runs. Without a movement, the plane height is taken. With bit 0x100 the
   owner is pushed out of the mesh's walls.
4. The point and the height are shifted back into the map, the keep id of the
   mesh is stored, and the probe ends there.

When no moving floor holds the owner, the record set is restored. When the
owner was on a moving floor in the previous probe, the stored keep id and the
object's triangle are cleared, which makes the next walk on the main mesh start
with a full search. The source names this function and its tables
"keep-off", which they are not.

The code thus has two ways to stand on a platform: elevator floor triangles of
the main mesh, used while the elevator accepts riders (bit 0x01 or 0x02), and
a separate mesh that travels with the platform, used while it does not. Both
bits are clear only while a script holds the lift closed, and the scripts of
the places whose maps have moving floor meshes clear both bits for every ride
(see [Riding](#riding)). The separate mesh is therefore the floor that carries
the party while the platform travels, and the floor triangles of the main
mesh serve at the stops. Eleven maps of
the disc have such meshes, 17 in all, and every triangle of them carries the
floor code `0x200 + n` of its own elevator (see
[Maps and field data: Moving floors](../formats/maps-and-field-data.md#moving-floors-0x0500)).

```mermaid
sequenceDiagram
    participant Script as place script
    participant Id as id natives
    participant Elv as elevator table
    participant Loop as frame loop
    participant Probe as UnduCheck
    Script->>Id: elvActive(id, 1), elvSetBox(id, a, b)
    Id->>Elv: flag bits, edge mask
    Script->>Id: elvMove(id, x, y, z, frames)
    Id->>Elv: elevatorStartMove: step, bit 0x04
    loop every frame
        Loop->>Elv: elevatorStepAll: position += step
        Loop->>Probe: rider probes
        Probe->>Elv: height of elevator n
    end
    Elv->>Elv: last frame: snap, open side b
```

## Area meshes

Four groups of the collision block are not floors. They are meshes laid over
the map to divide it into areas, and the probes against them return an area
number, a colour or a point instead of a height. The sound, light and camera
probes use collision objects with bit 0x4000 (always a full search, since
they probe on the spot) and bit 0x0800.

### The sound area mesh (0x700)

`gMapSoundAreaObject` (at 0x008E5FD0) is bound to a mesh of group 0x700.
`mapSoundAreaInit` resets it with bits 0x4800 and binds the first
entry of the group. The native `seid(n)` of the `id` module calls
`mapSoundAreaSelect(n)`, which binds the entry with keep id `n` instead, or
no mesh when there is none.

`mapSoundAreaProbe(position, height)` probes on the spot. With a hit it
writes the height of the area mesh and returns the low byte of the kind code
plus one, the **sound area number**. It returns -1 when there is no mesh or no
triangle under the point. `mapSoundAreaHitKind` returns the kind of the last hit,
or -9999 without a mesh, and has no caller.

| Caller | Use of the area number |
| --- | --- |
| `soundCueListenerUpdate` (`src/main/soundCue.c`) | Every frame, the area under the player. A change of area is stored as the active area of the sound cues (see [Audio](../architecture/audio.md)) |
| The footstep effects (`src/main/sc_get.c`) | The area under the foot of an actor picks the footstep sound (`footstepCommand(0, -2, area, 0)`) and the effect of the [foot effect table](#the-foot-effect-table). For areas 71 to 76 the height of the area mesh places the effect |
| `roboFoot` (`sbNativeMapProbeRequest`, `src/main/sbSoundNatives.c`) | A script native that plays a footstep cue for the area under the player |
| `pointObjectOverlayDraw` (`src/main/playerController.c`) | A debug overlay that prints the position, the angle and the attribute word of a focused actor and the area under it as `"SEID:%2d"` |

The area number is therefore the floor material for footsteps and the zone for
area sounds. The debug overlay prints it with the label `SEID`, the same name as
the native `seid`.

### Camera areas (0x400)

Groups of type 0x04xx hold camera area meshes. Their tables are kept in
`mapCameraAreaTable` and `mapCameraAreaCount`. In these meshes the plane
pointer leads to two vectors, the upper and the lower corner of the mesh's box
(the code keeps the upper corner in a variable called `minimum`).

`mapSetKindFromCameraAreas(set)` runs at the end of a probe with bit 0x400.
For each mesh whose bit `keepId - 1` is set in `gCameraAreaMask`, it checks
that the probe point lies in the box (in height within 0.01) and looks for the
first triangle that contains the point. When it finds one, the object's
`kind` becomes the kind code of that triangle. A later mesh overrides an
earlier one.

The field camera owns the probe object `gCameraProbe` with bits 0x4C00.
`cameraEntryProbe` in `src/main/game_camera.c` probes the position of the
player actor and returns the low byte of the kind, the **camera area number**. The
camera code stores it as its pending camera flag and later makes it the
current one (see [Cameras](cameras.md)).

The mask is set to all ones by `cameraAreaMaskSetAll` in `mapCollisionInit`.
The native `camxid(n, value)` calls `cameraAreaMaskSetBit(n - 1, value)`, which
sets the bit for a non-zero value and clears it for 0. A script thus switches
whole camera area meshes off and on, for example to change the camera of a
room after an event. `undulateMaskTestBit` reads one bit.

### The floor light mesh (0xA00)

A mesh of group 0x0A00 carries colours. Each vertex is stored as three floats
and a colour word (`MapColouredVertex`). `mapUnpackVertexColour` turns the
word into four channels from 0 to 1, the top byte first.

The collision object `gMapFloorLightObject` (at 0x008E5FA0) is bound to
the first mesh of the group by `mapFloorLightInit` (from `mapCollisionInit`).
The `cfmap` native `setFloorLightID(n)` stores `n` (or -1 without an
argument) at `+0x9E0` of the state block and calls `mapFloorLightSelect(n)`,
which binds the mesh with keep id `n`. `floorLightSlotsReset` calls it with -1.

`mapFloorLightColourAt(out, point)` probes on the spot. Without a mesh or
a triangle it writes a zero colour and returns -1. With a triangle it reads the
three vertex colours and mixes them.

1. For each edge `i` it computes the 2D cross product of the offsets from the
   point to the two ends of the edge. That is twice the area of the small
   triangle between the point and the edge. The weight of the edge is the
   inverse of that area, and the three weights are normalised to a sum of 1.
   An edge near the point has a small area and a large weight.
2. For each edge it projects the point onto the edge (`mapSegmentProjectRatio`,
   a ratio from 0 to 1) and mixes the two vertex colours of the edge by that
   ratio.
3. The result is the weighted sum of the three edge colours.

It returns the low four bits of the kind code plus one. The map objects use
this to light their models from the floor (`mapUnitLightBuild` in
`src/main/mapUnitHelpers.c`, see [Map units](map-units.md)). The returned number
selects one of the 16 **floor light ratio slots** of the state block. When the
slot exists, the colour times its `x` is added to light colour 0, times its
`y` to light colour 1 and times its `z` to the ambient colour, each clamped to
0 to 1.

The slots (`PointSlot`, 16 bytes: a key and three floats) are written by the
`cfmap` native `setFloorLightRatio2(?, key, a, b, c)` through
`floorLightRatioStore`. Its first argument is read and ignored. `a` is the ambient
share in hundredths (default 0.4), `b` and `c` are the shares of light
colours 0 and 1 (default each half of what `a` leaves). `floorLightRatioStore`
updates the slot with the same key or takes the first free one, and returns 0
when all 16 are used. `floorLightRatioFind(key)` stops at the first free slot.
`floorLightSlotsReset` frees all slots (key -1). The native `setFloorLightRatio`
does nothing.

```mermaid
flowchart LR
    A["map object position"] --> B["mapFloorLightColourAt<br/>mesh 0x0A00"]
    B --> C["colour mixed from<br/>three vertex colours"]
    B --> D["area = (kind & 0xF) + 1"]
    D --> E["floorLightRatioFind(area)"]
    E --> F["ratios x, y, z<br/>(setFloorLightRatio2)"]
    C --> G["light 0 += colour x x<br/>light 1 += colour x y<br/>ambient += colour x z"]
    F --> G
    G --> H["model light set"]
```

### Guide meshes of camera objects (0x200)

`src/main/mapProbe.c` tests points and lines against a mesh of group 0x200
that the caller selects by keep id. Its collision object
`gMapProbeObjectStorage` (at 0x0055A7E0) gets bits 0x803 and a height
tolerance of 1000 from `mapProbeObjectInit`. `mapProbeObjectReset` runs the
same initialisation and is called by `cameraAuxReset` in
`src/main/cameraTrack.c`.

| Function | What it does |
| --- | --- |
| `mapGuideMeshSelect(id)` | Binds the mesh with keep id `id` of group 0x200. Returns 0 when there is none. Nothing is allocated |
| `mapProbeSegmentHits(buffer, segment, 80)` | Moves both ends of the segment by -0.001 in X and collects the crossings of the segment with all three edges of every triangle (`mapCollisionGroupAllEdgeHits`), at most 80. With fewer than two crossings it moves the segment to +0.001 and tries again. Returns the count, or 0 below two |
| `mapProbeSegmentEndpoints(points, centre, angle)` | The two points 1000 units from `centre` along `(sin angle, cos angle)` in both directions |
| `mapProbeSegmentTest(out, id, radius, segment, origin, angle)` | -2 without a mesh, -1 without crossings. Otherwise it lets the point helpers of `src/main/xglPointSegment.c` pick a point from the crossings, which lie in the scratchpad: 2 when the segment's sphere test hits (`xglSegmentSphereHit`), 1 for a point at the right distance (`xglPointListFindDistance`) or the extreme point along the axis (`xglPointListFindAxisExtreme`), -1 for none |
| `mapProbeNearestPoint(out, id, centre, angle)` | The vertex of the mesh closest to the line through `centre` at `angle`, measured as an X offset |
| `mapProbeSpanHit(out, id, origin, span, radius)` | Tests the long line through `origin` at the span's angle (`+0x04` of the span). On -1 it takes the nearest vertex instead and retries along the Z axis from it, with the radius scaled by the cosine of the angle and the origin moved along the axis (`gMapProbeForwardAxis` = (0, 0, 1, 1)). Returns 1 when a test picked a point (or when the mesh is missing), 0 otherwise |

The only caller of `mapProbeSpanHit` is `objectAdvanceToTarget` in
`src/main/cameraTrack.c`. It moves a target point by its velocity and asks for
a point on the guide mesh near it, with the keep id taken from the object's
`recordId`. When the probe fails it prints the debug text "ID見失った"
("lost the ID") on the screen. The guide meshes therefore hold the paths along
which a camera object may travel. The camera objects themselves are the
subject of [Cameras](cameras.md).

`src/main/mapProbe.c` also holds `cameraAnglesWrapPi`, which brings the X
and Y angles of a vector into the range from -π to π by steps of 2π (with the
constants 3.1415904 and 6.2831807). The camera code of `cameraWave.c`,
`cameraTrack.c`, `cameraViewFit.c` and `battleCamShotState.c` calls it.

### Segment tests

`src/main/mapCollision.c` holds the line tests that the guide probe uses.

- `mapCollisionSegmentIntersectXZ(a0, a1, b0, b1, hit)` crosses the segment
  `a0` to `a1` with the edge `b0` to `b1` in the XZ plane. It returns 1 when
  both fractions lie between 0 and 1, with `hit` on the first segment in X and
  Z and the height interpolated along the edge.
- `mapCollisionGroupAllEdgeHits(start, end, object, hits, max)` tests all three
  edges of every triangle of the object's mesh and stores up to `max` hits.
- `mapCollisionGroupOpenEdgeHits` does the same for open edges only, and
  `mapCollisionTriangleCorners` copies the corners of the first triangle. Both
  have no caller.

## Initialising the collision state

`mapCollisionInit(block)` (at 0x002A6F60) is called by `stageSetup` with the
collision entry of the new map and by `stateBlockReset` with 0. It passes the
block on to `mapFixupBlockRelocate` and resets every piece of dynamic state.

1. `mapFixupBlockRelocate(block)`: the current block, the group tables, the
   grid index.
2. `keepOffSetAll`: the 32 keep-off flags (`gKeepOffFlags` at
   0x008E5D10) become 1.
3. `slopeResetAll`: the 16 slopes become (0, 0, 0, 1) with no flag.
4. `elevatorTableReset`: the eight elevators are free.
5. `cameraAreaMaskSetAll`: the camera area mask `gCameraAreaMask` becomes all
   ones.
6. `mapFloorLightInit`: the floor light object, bound to the first 0xA00
   mesh.
7. `mapSoundAreaInit`: the sound area object, bound to the first
   0x700 mesh.

The per-actor collision objects are not touched. They are reset when an actor
is allocated (`XenoActorAlloc` calls `mapCollisionObjectInit`) or when a map
object binds its own mesh.

```mermaid
sequenceDiagram
    participant Stage as stageSetup
    participant Init as mapCollisionInit
    participant Fix as mapFixupBlockRelocate
    participant Flags as flags and slopes
    participant Elv as elevator table
    participant Obj as area objects
    Stage->>Init: collision entry
    Init->>Fix: block (fix up once)
    Init->>Flags: keepOffSetAll, slopeResetAll
    Init->>Elv: elevatorTableReset
    Init->>Flags: cameraAreaMaskSetAll
    Init->>Obj: mapFloorLightInit (0x0A00)
    Init->>Obj: mapSoundAreaInit (0x700)
    Stage->>Stage: mapRecordGroupFind(0x300, -1): markers
```

## The id natives

The place script controls the dynamic parts of the collision through the
`id` module, registered by `sbRegisterIdNatives` with the table
`idNativeTable` (`src/main/idModule.c`). The method names are strings kept in
`src/main/undulate.c`, together with the module name `gIdModuleName`. The full
argument rules are listed in [Natives](../scripting/natives.md). The table
below says what each one changes on this page.

| Native | C function | Effect |
| --- | --- | --- |
| `elvActive(id, on)` | `elevatorSetActive` | Elevator flag 0x01: boarding allowed |
| `elvNoOut(id, on)` | `elevatorSetExitOpen` | Elevator flag 0x02: leaving allowed |
| `elvMove(id, x, y, z, frames)` | `elevatorStartMove` | Starts a move, see [Moving](#moving) |
| `elvSetBox(id, a, b)` | `elevatorSetBox` | Open side now and after the next move, see [The box](#the-box) |
| `slopeSet(n, angle, speed, weight)` | `slopeSetSpeedMode` | Slope record in speed mode |
| `slopeSpeed(n, angle, speed, weight)` | `slopeSetConstantMode` | Slope record in constant mode |
| `slopeoff(n, value)` | `slopeSetStreamActors` | Bit 2 of the slope: set by 0, cleared by any other value |
| `keepoff(n, value)` | `keepOffSet` | Keep-off flag `n - 1` (1 to 32) gets the low byte of the value |
| `camxid(n, value)` | `cameraAreaMaskSetBit` | Camera area mask bit `n - 1` |
| `seid(n)` | `mapSoundAreaSelect` | Binds the sound area mesh with keep id `n` |

The elevator natives look up the elevator by its id with `elevatorFindById`,
which returns the first of the eight records whose id matches, or -1. The id is
the resource id of the map object that was bound to it.

## One frame on the map

The pieces of this page run in a fixed order in a field frame. The frame loop
is described in [Field](field.md).

1. The script threads run. Natives may move elevators, change slopes or switch
   areas.
2. `elevatorStepAll` moves the elevators by one step.
3. The update callbacks of the map objects and the actors run. The player and
   the other actors transform their movement by the floor kind
   (`floorKindMoveAlways`, `floorKindMoveStream`) and call `UnduCheck`. Riders of a
   moving platform are carried and get its height.
4. Sound and camera code probe their area meshes (`mapSoundAreaProbe`,
   `cameraEntryProbe`), and the map objects read the floor light.

```mermaid
flowchart LR
    A["sbRunThreads<br/>id natives"] --> B["elevatorStepAll<br/>elevators"]
    B --> C["slot and actor updates<br/>floorKindMove,<br/>UnduCheck"]
    C --> D["camera: cameraEntryProbe<br/>sound: mapSoundAreaProbe<br/>light: mapFloorLightColourAt"]
```

### Who probes the map

| Caller | Probe |
| --- | --- |
| Player movement (`src/main/playerController.c`) | `floorKindMoveAlways`, then `UnduCheck` with the movement |
| Stream-driven actors (`src/main/fieldAiSlots.c`) | `floorKindMoveStream`, then `UnduCheck` |
| Field enemies and their paths (`src/main/enepcNatives.c`, `src/main/walkMesh.c`) | `UnduCheck` along a path |
| Point segments and stream records (`src/main/pathAgent.c`, `src/main/slotBehaviours.c`) | `UnduCheck` for the ground height, `elevatorBoxPush` on platforms |
| Map objects and spawners (`src/main/trap.c`, `src/main/breakablePart.c`, `src/main/playerSpawner.c`) | `UnduCheck` to place an object on the floor |
| The field camera (`src/main/game_camera.c`) | `UnduCheck` with camera area bits |
| Camera objects (`src/main/cameraTrack.c`) | `mapProbeSpanHit` on a guide mesh |
| Sound cues and footsteps (`src/main/soundCue.c`, `src/main/sc_get.c`, `src/main/sbSoundNatives.c`) | `mapSoundAreaProbe` |
| Map object lighting (`src/main/mapUnitHelpers.c`) | `mapFloorLightColourAt` |
| The test program `src/main/Gtest.c` | `UnduCheck` (see [Debug tools](debug-tools.md)) |

## Geometry helpers

These small functions are used across the files of this page.

| Function | File | What it computes |
| --- | --- | --- |
| `mapEdgeClosestPoint(a, b, p, out)` | `src/main/undulate.c` | Squared XZ distance from `p` to the segment `a` to `b`. `out` gets the offset from the nearest point, with `w` 0 inside the segment, 1 past `b`, 2 before `a` |
| `mapSegmentDistanceSq` | `src/main/elevator.c` | The same as `mapEdgeClosestPoint` |
| `mapSegmentDistanceXZ(a, b, p)` | `src/main/undulate.c` | XZ distance from `p` to the segment, the projection clamped |
| `mapRaySegmentXZ` | `src/main/undulate.c` | Crossing of two segments in XZ, the hit put at 80% of the way from the second end to the crossing |
| `mapCollisionSegmentIntersectXZ` | `src/main/mapCollision.c` | Crossing of two segments in XZ, with the height from the second |
| `mapSegmentProjectRatio(a, b, p)` | `src/main/mapProbeCollision.c` | The projection ratio of `p` on `a` to `b`, clamped to 0 to 1 |
| `mapPointStepOut(direction, position, d2, target)` | `src/main/elevator.c` | Normalises the XZ direction and moves the position by `target - sqrt(d2) + 0.0001` along it |
| `mapPlaneDistance`, `mapRecordPlaneDistance`, `UnduCheckSub` | `src/main/undulate.c` | Plane heights, see [The triangle tests](#the-triangle-tests) |
| `mapTriangleEdgePlanes`, `mapStoreEdgePlanes`, `mapPointOutsideTriangle` | `src/main/undulate.c` | The VU0 edge tests |
