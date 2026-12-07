# Map units

A map of Xenosaga Episode III is more than its ground and walls. Everything that stands on the map and can change during play is a **map unit**: the player's character, the people standing around, the field enemies, doors, crates that break, treasure boxes, items lying on the ground, save points, area triggers, visual effects placed by the place script, traps set by the player, and the loose parts of the map model itself. Each of them lives in one record of a single table of 255 records, the display model table `gMapUnitTable`. The source calls such a record an `RgDispModel`, a display model slot.

A place script creates units with the `runtime` native `setNumber`, gives each one a number (its **key**) and then talks to it by that key through the `objx` natives: it moves units, turns them, fades them, parents one to another, binds them to the ground, opens doors and breaks things. Every frame the field updates all units in a fixed order, runs the handler of each unit kind, applies the timed moves that scripts started, keeps units on the ground, lights them and draws a marker over the unit that the player can examine. When something happens to a unit (a crate breaks, an item is picked up, a door is operated, a trap stuns an enemy), the unit posts an event to the place script.

This page explains the table, the record, the frame, the timed moves, the ground binding and every kind of unit with its handler. The map model and its collision are on [Maps and collision](maps-and-collision.md), the script side of the natives on [Natives](../scripting/natives.md), and the event slots and the examine list on [Events, places and field messages](../scripting/events.md).

[← Back to the overview](../README.md)

## Source files

| File | Contents |
| --- | --- |
| `src/main/rg_dispmodel.c` | The unit table: allocation by key, search by key, by actor and by kind, reset, release, the frame update of every slot, the effects and blink pass, the timed moves, the previous-frame latch and the debug labels |
| `src/main/rgDispModelRecord.c` | Small accessors of the player slot (its actor, the target fields at +0x210 and +0x214, the turn toward a target), the per-character trap shot table and the angle table read by `crateEffectNumberGet` |
| `src/main/pickupHandlers.c` | Item pickups: the four pickup handlers, the collection of an item and the caption it shows, the shared ground follow and bounce (`mapUnitFollowGround`), and the creation of a pickup from a scan entry |
| `src/main/actorChild.c` | The invisible actor unit (kind 0x80), its ground binders, and the loader of the four model sections of an actor from the resource pool |
| `src/main/pickupCreate.c` | The item pickup creator (`pickupCreate`), its ground binder, the reset of a pickup to the plain pickup handler and the lookups of the item name, model class and label |
| `src/main/spawnSlotSetters.c` | The setters that write a unit's position, rotation and scale and forward them to the actor, the effect or the linked object of each kind |
| `src/main/stepMove.c` | The starters of the timed moves (position, rotation, scale, transparency) and the dispatcher of ground binding by kind (`mapUnitBindGround`) |
| `src/main/mapUnitHelpers.c` | Shared unit helpers: the light set of a unit, the top point of a unit, the box sector test, the debris count, the state edge flags, the collision child state, the blink setter and the player shot helpers |
| `src/main/doorSpawner.c` | Doors (kind 0x100) with their pad trigger, opening and closing motions, script effects (kind 0x4000), map parts on a map flag (kind 0x2000), and the character unit created from the cast table (kind 4) with its appearance effect |
| `src/main/breakablePart.c` | Breakable map parts (kind 0x10) and locators (kind 0x1000) with their update handlers, and the removal of a breakable that hides an opened treasure box |
| `src/main/playerSpawner.c` | The player unit (kind 1), people from a model key (kind 2), breakable model units (kind 0x40), the trap aiming of the player, and the ground binders of the player and people |
| `src/main/treasureBoxSpawn.c` | Child map parts (kind 0x20000) and their link to a breakable part, the treasure box creator (kind 0x200), its ground binder and its reset |
| `src/main/treasureBoxHandlers.c` | The treasure box handlers (kind 0x200): wait, open and the switch of the box model |
| `src/main/trap.c` | Traps (kind 0x10000): creation, the stages of a trap, the stun of nearby enemies and the clean-up of all traps |
| `src/main/skillBoardFade.c` | A small colour fader used by the main menu. It has nothing to do with map units |

## How the parts fit together

The unit system has three layers. At the top, the place script creates and drives units through natives. In the middle, one creator function per kind fills a slot of the table, creates the actor or effect that shows the unit, picks the update handler of the kind and binds the unit to the ground. At the bottom, the frame code of the field walks the table, runs the handlers and the shared steps, and frees units that were released.

A unit is mostly a container. What the player sees is usually an actor (see [Actors](../libraries/actors.md)): a model with motions, drawn by the actor library. Some kinds show a visual effect of the [sef](../libraries/sef.md) library instead, and some kinds have no own picture at all and drive a part of the map model through a matrix. The slot keeps the position, rotation and scale of the unit, copies them from or to its actor, and holds the per-kind state that the handler needs.

The player's own unit has key 0, and much of the system is built around it. Doors, boxes, pickups, save points and locators all ask for the player unit each frame (`RgDispModelFindByKey(0)`, called from 44 places in the source) and test its distance, its facing and its flags.

The diagram shows the path from a script call to the frame.

```mermaid
flowchart TD
    S["Place script"] -->|"runtime.setNumber(key, kind, a3, a4)"| C["Creator of the kind<br/>personCreate, doorLeafCreate, ..."]
    S -->|"objx natives by key"| N["Moves, flags, parents,<br/>ground binding"]
    C --> A["RgDispModelAlloc(key)<br/>slot in gMapUnitTable"]
    C --> R["Actor, effect or<br/>map part matrix"]
    C --> H["update and release<br/>handlers of the kind"]
    N --> A
    A --> F["Frame of the field<br/>RgDispModelUpdate on every slot"]
    H --> F
    F --> E["Effects pass<br/>markers, blink, freeing"]
    F -->|"sbEventMessagePost"| S
```

## The unit table

### Slots and keys

`gMapUnitTable` (0x0055E5C0) is an array of 255 slots of 0x230 bytes each (`RG_DISPMODEL_SLOT_COUNT`). Directly after it lies `gLightSetBuffer` (0x00581390), the 0x180-byte work buffer of the unit lighting, which the table code also uses as the end mark of the table when it walks the slots with a pointer. The number of live slots is kept in `gMapUnitCount`.

Every slot is addressed by a **key**, a number chosen by whoever creates the unit. Place scripts pass the key as the first argument of `setNumber` and of every `objx` native. Keys of units that the engine creates itself are fixed: the player has key 0 (`playerSlotCreate` allocates it with `RgDispModelAlloc(0)`, so it sits in slot 0), traps get keys from `mapUnitNextKey`, and item pickups that a treasure box creates get a key derived from the scan entry. The key is stored in the slot field `lookupKey` (+0x28).

The table is a hash table with open addressing. `RgDispModelAlloc(key)` works in these steps.

1. A key above 0xFFFFFF is cut to its low 24 bits.
2. The first slot to look at is `key % 255`.
3. When that slot is free (bit 0x1 of `modelFlags` clear), it is taken. Otherwise the search steps two slots further, modulo 255, and tries again, at most 255 times.
4. The slot that is taken increments `gMapUnitCount`, is cleared by `RgDispModelReset` and receives the key.
5. When no free slot is found, the function returns 0 and the creator gives up.

Because 255 is odd, a step of two visits every slot once before it comes back to the start, so a full table is the only reason the allocation can fail.

`RgDispModelFindByKey(key)` searches the same sequence of slots and returns the first live slot with that key. Two special cases matter. Key 0 is never searched: it returns the pointer at +0x100 of the game loop block (0x003E47B0, the block itself starts at `gGameLoopRuntimeStorage`, 0x003E46B0). `gameSetupSceneNatives` in `src/main/gameScene.c` stores the player unit there right after `playerSlotCreate`, and `gameLoadMapStep` clears it before a new map loads. The player is therefore found without a search, and a lookup of key 0 returns 0 while no player exists. The source reaches this one word under three names: `gMapUnitPlayerPointers[0]` in `src/main/rg_dispmodel.c`, `scaleObject` in `include/main/gameLoop.h` and `camera` in the `BcfState` view of `src/main/gameScene.c`. A slot that is found but already released (bit 4 of `modelFlags`) is reported as missing, which makes every native return 0 for a unit that is about to disappear.

```mermaid
flowchart TD
    K["key"] --> M{"key above 0xFFFFFF?"}
    M -->|yes| L["keep the low 24 bits"]
    M -->|no| I
    L --> I["index = key % 255"]
    I --> T{"slot live?"}
    T -->|"no (alloc)"| U["take it: count++,<br/>reset, store key"]
    T -->|"yes"| Q{"find: same key?"}
    Q -->|yes| F["found<br/>(missing when released)"]
    Q -->|no| N["index = (index + 2) % 255"]
    N --> T
```

The other searches walk the table in order.

| Function | What it returns |
| --- | --- |
| `RgDispModelFindByKey(key)` | The live, unreleased slot with the key. Key 0 returns the player slot directly |
| `RgDispModelFindByActor(actor)` | The live slot whose `actor` is the given actor, by a linear search. The actor library uses it to get from an actor back to its unit |
| `RgDispModelNextByKind(mask, previous)` | The next live, unreleased slot after `previous` (or from the start when `previous` is 0) whose `spawnKind` shares a bit with the mask. Every "for all units of kind X" loop of the game is a `while` loop over this function |
| `mapUnitNextKey()` | Not a search: increments the counter `rgDispModelIdCounter` (0x005509B4) and returns `((counter + 1) & 0xFFFF) | 0x10000`. Traps use it for their keys, which therefore never collide with the small keys that scripts use |

`mapUnitTableClear` empties the unit table: it sets `gMapUnitCount` to 0 and clears all 255 slots. It is called when the field starts (`src/main/gameLoop.c`) and when a scene is set up or left (`src/main/gameScene.c`), so units never survive a change of place.

### The slot record

A slot is 0x230 bytes. The common part is described by `RgDispModel` in `include/main/rg_dispmodel.h`. The space from +0x170 to the end belongs to the kind: each creator lays its own block over it, and the same offsets mean different things in different kinds. The per-kind blocks are described with each kind below.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `s32` | `modelFlags` | Flags of the slot (table below) |
| +0x04 | `s32` | `previousModelFlags` | `modelFlags` of the previous frame |
| +0x08 | `s32` | `stateBits` | State bits of the kind. Bit 0x100000 wraps the actor rotation each frame. Bits 0x10000, 0x40000 and 0x80000 are a level and its two edges (see [Small helpers](#small-helpers)) |
| +0x0C | `s32` | `previousStateBits` | `stateBits` of the previous frame |
| +0x10 | `u32` | `spawnKind` | The kind of the unit, one bit (kind table below) |
| +0x14 | pointer | `ownerModel` | The parent unit. The unit follows it at `linkedOffset` |
| +0x18 | pointer | `partnerModel` | The partner unit. Doors use it for their second leaf |
| +0x1C | function | `update` | Handler of the kind, called once per frame |
| +0x20 | function | `release` | Called when the slot is freed |
| +0x24 | pointer | `actor` | The actor that shows the unit, or 0 |
| +0x28 | `s32` | `lookupKey` | The key |
| +0x2C | `s32` | `id` | The keep id of the ground mesh that the unit is bound to (see [Ground binding](#ground-binding)), -1 after the reset |
| +0x30 | `s32` | `modelId` | The channel of the actor in the stream binding table (`slotBindingClaim`), through which the field enemy code and the scripts move the actor. Released by `slotReleaseBinding`, -1 when unused |
| +0x34 | `s32` | (not named) | A linked unit. Breakables keep here the hidden unit that they reveal when they break (`drawHandle` in the kind blocks) |
| +0x40 | vector | `position` | Position |
| +0x50 | vector | `prevPosition` | Position of the previous frame. The position setter also writes it, so a unit moved by a setter has no motion from one frame to the next |
| +0x60 | vector | `rotation` | Rotation in radians (X, Y, Z) |
| +0x70 | vector | `prevRotation` | Rotation of the previous frame |
| +0x80 | vector | `scale` | Scale |
| +0x90 | vector | `prevScale` | Scale of the previous frame |
| +0xA0 | vector | `linkedOffset` | Offset from the parent unit, in the parent's frame |
| +0xB0 | vector | `vectorB0` | The point that the examine list measures for kind 2 units with flag 0x04000000 |
| +0xC0 | vector | `effectOffset` | Offset of the marker effect from the top of the unit. Also the target offset of the `setTargetOffset` native |
| +0xD0 | `RgDispModelState` | `moveState` | The four timed moves (see [Timed moves](#timed-moves)) |
| +0x120 | `s32` | `effectHandle` | The marker effect, freed with the slot |
| +0x124 | `s32` | `auxEffectHandle` | A second effect, freed with the slot |
| +0x128 | `float` | `alpha` | Transparency of the unit, 1.0 opaque |
| +0x12C | `float` | (not named) | Vertical velocity of a falling unit (`bounceVelocity` in `src/main/mapUnitHelpers.c`) |
| +0x130 | `float` | `unk_130` | Damping of the bounce when a falling unit lands (`bounceDamping` in `src/main/mapUnitHelpers.c`). Set at the reset from float 526 of the game state block (`+0x838`), the second value of the `cfmap` native `setGravity`, 0.5 by default |
| +0x134 | `float` | `halfScale0` | The range of the unit: the reach of the examine test, the pickup radius, the door reach, the save point radius. The reset sets 3.0 (float 527 of the game state block, `+0x83C`) times the scale of the game loop block (`+0x16C`) |
| +0x138 | `float` | `halfScale1` | The height band of the examine test. The reset sets 10000.0 (float 528, `+0x840`) times the same scale |
| +0x13C | `s32` | `unk_13C` | The sector mask of the examine test, four bits per sector. The reset value 0x11111111 allows all eight sectors |
| +0x140 | `s16` | `effectFramesLeft` | Frames left of the blink |
| +0x142 | `s16` | `blinkFramesLeft` | Frames to the next dim frame of the blink |
| +0x146 | `s16` | `unk_146` | Set to -1 at the reset (`RgDispModelReset`). No code reads or writes it afterwards |
| +0x150 | `RgDispPlayback` | `playback` | The map part handle (+0x150) and the part matrix or effect (+0x158) of the kinds that drive the map model |
| +0x160 | matrix | `modelAngles` | For the map part kinds 0x10 and 0x20000, the base matrix of the part (64 bytes, to +0x19F), which the unit rotation turns. The header names it `modelAngles` and declares only a vector |
| +0x170 | | | Start of the kind block for the other kinds |

The flags of `modelFlags` that the shared code uses:

| Bit | Meaning |
| --- | --- |
| 0x1 | The slot is live |
| 0x2 | The slot was updated this frame. Set by `RgDispModelUpdate` and cleared by the latch, so a unit that is updated early as the parent of another is not updated twice |
| 0x4 | The slot is released and will be freed by the effects pass |
| 0x8 | The unit is dormant: it is skipped and its actor hidden until bit 0x40 is set |
| 0x20 | Kind-specific. A countdown runs (breakables, traps, units that can be examined) |
| 0x40 | Wakes a dormant unit |
| 0x80, 0x100 | Size class of a character: 0x100 is a unit of E.S. size (five times larger), 0x80 the normal size |
| 0x200 | The blink runs |
| 0x400 | Kind-specific. For the examine test, the line of sight is not checked |
| 0x800 | Kind-specific. The unit posts no event to the script (breakables, doors, locators) |
| 0x10000, 0x20000, 0x1000 | Ground following (see [Following the ground](#following-the-ground)) |
| 0x200000 | The unit can be examined |
| 0x400000 | Only on the player: the player has control |
| 0x800000 | A breakable that only shakes when struck |
| 0x01000000 | The unit is in the examine list this frame |
| 0x02000000 | The unit is the chosen examine target |
| 0x04000000 | A kind 2 unit that the talk system may choose as a partner |
| 0x08000000 | A kind 2 unit that is the chosen talk target |

The latch at the start of every frame clears bits 0x2, 0x01000000, 0x02000000 and 0x08000000 (the mask 0xF4FFFFFD), so these bits are rebuilt every frame by the update and the examine list.

The layout of the common part, in memory:

```text
+0x000  modelFlags  previousModelFlags  stateBits  previousStateBits
+0x010  spawnKind   ownerModel          partnerModel  update
+0x020  release     actor               lookupKey     id (ground)
+0x030  modelId (channel)  linked unit  (8 bytes)
+0x040  position                         +0x050  prevPosition
+0x060  rotation                         +0x070  prevRotation
+0x080  scale                            +0x090  prevScale
+0x0A0  linkedOffset                     +0x0B0  vectorB0
+0x0C0  effectOffset
+0x0D0  moveState: flags, framesLeft[4], position, rotation and scale steps,
        alpha step, alpha target (0x50 bytes)
+0x120  effectHandle  auxEffectHandle  alpha  bounce velocity
+0x130  bounce damping  halfScale0 (range)  halfScale1 (height)  unk_13C (sectors)
+0x140  effectFramesLeft  blinkFramesLeft  unk_146
+0x150  playback: part handle, matrix or effect
+0x160  modelAngles (base matrix of a map part, to +0x19F)
+0x170  ............ kind block .............................. +0x22F
```

### The reset

`RgDispModelReset` prepares a slot for a new unit. It clears all 0x230 bytes, sets `modelFlags` to 1 (live), `id` (no ground mesh) and `modelId` (no channel) to -1, position, rotation and the link offsets to zero, scale and previous scale to 1.0, `alpha` to 1.0, `unk_146` to -1 and the sector mask to 0x11111111. The range `halfScale0` and the height band `halfScale1` come from floats 527 and 528 of the stage state, each multiplied by the game scale at +0x16C of the game loop block, and the bounce damping `unk_130` comes from float 526. These floats belong to the stage state block described on [Maps and collision](maps-and-collision.md#the-game-state-block).

When the game scale changes because the player boards or leaves an E.S., `playerRebuild` rebuilds the player unit and the game loop code in `src/main/gameLoopRuntime.c` multiplies the range and the height band of every unit of kind 0x50 (kinds 0x10 and 0x40, the breakables) by the ratio of the new scale to the old one, where the E.S. scale is 5.0 and the normal one 1.0.

### Releasing a unit

A unit is released in two steps. The first step marks it, the second frees it at the end of the frame, so that nothing in the middle of a frame meets a freed slot.

`mapUnitRelease(slot)` is the first step. It calls `mapUnitReleaseLinked`, which sets bit 4 (released) in `modelFlags`, unlinks the partner and releases it too, and then releases every slot whose `ownerModel` is this slot, recursively. A door therefore releases both leaves, and a parent releases its children. Kind handlers call `mapUnitRelease` when a unit is used up (a broken crate, a collected item, a spent trap), and the `objx` native `delete` calls it for the script.

During the update a released unit is skipped. Its actor gets bit 8 of `attr` (no update), bit 0x2000 of its reset flags and draw flag 4 (hidden), so it disappears at once.

The second step is the effects pass of the frame, `mapUnitEffectsPass`. It calls `RgDispModelRelease` on every released slot and decrements `gMapUnitCount`. `RgDispModelRelease` calls the `release` handler of the kind, clears the live bit, frees `effectHandle` and `auxEffectHandle` through the effect library, frees the binding `modelId` with `slotReleaseBinding` when it is not -1, and releases the actor with `XenoActorRelease`.

The life of a slot as a state diagram:

```mermaid
stateDiagram-v2
    [*] --> Free
    Free --> Live: RgDispModelAlloc<br/>(reset, key)
    Live --> Dormant: flag 0x8 set
    Dormant --> Live: flag 0x40 set
    Live --> Released: mapUnitRelease<br/>(flag 0x4, partner and children too)
    Dormant --> Released: mapUnitRelease
    Released --> Free: effects pass<br/>RgDispModelRelease
    Live --> Free: mapUnitTableClear
```

## Kinds of unit

The field `spawnKind` (+0x10) holds the kind of a unit as one bit, so that a search can ask for several kinds at once with a mask (`RgDispModelNextByKind(0x10052, ...)` finds the kinds 0x2, 0x10, 0x40 and 0x10000 in one pass). The kinds that exist, what each one is in the game and the function that creates it:

| Kind | What the unit is | Creator | File |
| --- | --- | --- | --- |
| 0x1 | The player's character. Key 0 | `playerSlotCreate` | `src/main/playerSpawner.c` |
| 0x2 | A person or object shown by a model chosen by a model key | `personCreate` | `src/main/playerSpawner.c` |
| 0x4 | A character from the cast table. The field enemies are units of this kind | `castCharacterCreate` | `src/main/doorSpawner.c` |
| 0x8 | Not a kind of its own: the `setNumber` selector 8 creates a kind 4 unit from an encounter code | `slotCreateKindFourByCode` | `src/main/find_native_method.c` |
| 0x10 | A breakable part of the map model | `breakablePartCreate` | `src/main/breakablePart.c` |
| 0x40 | A breakable object with its own model | `breakableObjectCreate` | `src/main/playerSpawner.c` |
| 0x80 | An invisible actor that only collides | `invisibleActorCreate` | `src/main/actorChild.c` |
| 0x100 | One leaf of a door | `doorLeafCreate` | `src/main/doorSpawner.c` |
| 0x200 | A treasure box | `treasureBoxCreate` | `src/main/treasureBoxSpawn.c` |
| 0x400 | An item lying on the ground (a pickup) | `pickupCreate` | `src/main/pickupCreate.c` |
| 0x1000 | A locator: an invisible trigger line | `locatorCreate` | `src/main/breakablePart.c` |
| 0x2000 | A part of the map model moved by one of the eight map flag slots | `elevatorPartCreate` | `src/main/doorSpawner.c` |
| 0x4000 | A visual effect placed by the script | `effectSlotCreate` | `src/main/doorSpawner.c` |
| 0x8000 | A save point, or one of the three other service points of the same family | `servicePointCreate` | `src/main/playerController.c` |
| 0x10000 | A trap set by the player | `trapCreate` | `src/main/trap.c` |
| 0x20000 | A child part of the map model, attached to a breakable part | `childPartCreate` | `src/main/treasureBoxSpawn.c` |

The kinds 0x20, 0x800 and 0x40000 and above are not used.

Some masks appear again and again in the code and are worth knowing by heart.

| Mask | Kinds | Used for |
| --- | --- | --- |
| 0x7, 0x6 | Player, people and cast characters, or only people and cast characters | The characters that a locator (0x7) or a trap (0x6) reacts to |
| 0x50 | 0x10, 0x40 | The breakables, rescaled when the game scale changes |
| 0xD0 | 0x10, 0x40, 0x80 | The units that block the line of sight of the examine test |
| 0x10052 | 0x2, 0x10, 0x40, 0x10000 | The units that can be examined |
| 0x10017 | 0x1, 0x2, 0x4, 0x10, 0x10000 | The units that the `objx` natives `setUnduID` binds all at once |

## Creating units

### From the place script

The place script creates almost every unit with the `runtime` native `setNumber(key, kind, a3, a4)`, whose dispatcher is `slotCreateBySelector` in `src/main/find_native_method.c`. The second argument is the kind bit, and the dispatcher calls the creator of that kind with the key and the two optional values. A value may be a number or a string of the script, and a string is turned into a pointer to its text. The table of [Natives: Creating slots](../scripting/natives.md#creating-slots) lists the exact arguments that reach each creator. On this page the values are explained with each kind.

Three kinds are created outside `setNumber`:

- The player (kind 1) is created by `gameSetupSceneNatives` when a scene starts.
- Locators (kind 0x1000) are created by the native `setLocator` (`scriptMovingActorCreate` in `src/main/slotObjectNatives.c`), which takes 8 to 11 arguments.
- Traps (kind 0x10000) are created by the player's trap action, which the native `setTrap` starts.

A creator always follows the same pattern.

1. `RgDispModelAlloc(key)` takes a slot. When the table is full the creator returns 0 and the native fails.
2. The kind, the flags, the `update` handler and the `release` handler are stored.
3. An actor is allocated (`XenoActorAlloc`), its collision extents (a cylinder of radius and height) and draw flags are set, and its model is loaded from the resource pool with `actorModelLoad`. Effect kinds create an effect instead, and map part kinds take a part of the stage model.
4. The unit is bound to the ground or to the collision of the map (see [Ground binding](#ground-binding)).
5. The kind block at +0x150 onwards is filled.

When the actor cannot be allocated, the creator releases the slot again with `mapUnitRelease` and returns 0.

```mermaid
flowchart LR
    A["RgDispModelAlloc(key)"] -->|"0: table full"| X["return 0"]
    A --> B["kind, flags,<br/>update, release"]
    B --> C{"what shows it?"}
    C -->|"actor"| D["XenoActorAlloc<br/>extents, draw flags<br/>actorModelLoad"]
    C -->|"effect"| E["sef effect"]
    C -->|"map part"| F["part matrix of<br/>the stage model"]
    D -->|"no actor"| R["mapUnitRelease<br/>return 0"]
    D --> G["ground binder<br/>of the kind"]
    E --> H["kind block"]
    F --> H
    G --> H
```

### Loading the model of an actor

`actorModelLoad(actor, key)`, in `src/main/actorChild.c`, gives an actor its model. It looks up the resource by its key among the blocks of the resource pool, first among blocks with tag 1 and then among blocks with tag 0, and stores four sections of the resource in the actor (at +0x504, +0x508, +0x50C and +0x530): the model, its motion data and its auxiliary tables. `actorModelSectionELoad` adds a further section (+0x514) from a second resource, and with its flag set also starts the loading of the textures that section 2 of the resource needs (`srsStartResourceLoad`). `actorModelLocate` only finds the resource without storing it. Resource keys of the form 0xCF01xxxx are character resources, 0x0204xxxx are object models of the system resources, and the pool itself is explained on [Files and resources](../architecture/files-and-resources.md).

## The frame

### Where units are updated

The field frame, `gameLoop` in `src/main/gameLoop.c`, updates the units in the middle of a fixed sequence. When the start menu is open and no single-step frame was requested, the whole frame is skipped, so every unit stands still while the menu is shown. Otherwise the frame runs these steps in order.

1. The camera aim point and the view matrices are computed into the game loop block, and `RgDispModelLatchPrevious` latches the state of every unit.
2. When the loop flag `LOOP_FLAG_RUN_SCRIPTS` is set, the script threads run (`sbRunThreads`). Scripts therefore see the units as they were at the end of the last frame, and the moves they start are applied in the same frame.
3. `elevatorStepAll` steps the eight map flag slots, which move parts of the map (see [Map parts on a map flag](#map-parts-on-a-map-flag-kind-0x2000)).
4. `slotRunCallbacks` runs the field enemy logic, timed under the profile label "ai". It is described on [Field enemies](field-enemies.md).
5. `mapUnitUpdateAll` calls `RgDispModelUpdate` on every slot, timed under the label "obj". It releases nothing.
6. `XenoActorDoit` updates all actors: motions, the actor tree and the dynamics.
7. `cameraUpdateFrame` moves the field camera, which follows the player unit (see [Cameras](cameras.md)).
8. `interactTargetFrameDriver` rebuilds the list of units that the player can examine and marks the chosen one.
9. `mapUnitEffectsPass` frees the released units, places the markers and runs the blink.
10. `sefFrameUpdate` updates all effects.

The latch of step 1 copies `modelFlags`, `stateBits`, the position, the rotation and the scale of every live unit to their "previous" fields, and then clears the per-frame flags with the mask 0xF4FFFFFD: bit 0x2 (updated this frame), 0x01000000 (in the examine list), 0x02000000 (chosen target) and 0x08000000 (chosen talk target).

```mermaid
flowchart TD
    M{"start menu open<br/>and no step frame?"} -->|yes| Z["skip the frame"]
    M -->|no| L["camera aim<br/>RgDispModelLatchPrevious"]
    L --> S["sbRunThreads<br/>(scripts)"]
    S --> F["elevatorStepAll<br/>(moving map parts)"]
    F --> AI["slotRunCallbacks<br/>(enemy logic, 'ai')"]
    AI --> O["mapUnitUpdateAll<br/>RgDispModelUpdate x 255 ('obj')"]
    O --> A["XenoActorDoit<br/>(actors)"]
    A --> C["cameraUpdateFrame"]
    C --> D["interactTargetFrameDriver<br/>(examine target)"]
    D --> E["mapUnitEffectsPass<br/>(free, markers, blink)"]
    E --> X["sefFrameUpdate<br/>(effects)"]
```

### Updating one unit

`RgDispModelUpdate(model)` is the core of the system. It works in these steps.

1. A slot that is not live, or that was already updated this frame (bit 0x2), is left alone. Otherwise bit 0x2 is set.
2. A released unit (bit 0x4) hides its actor (`attr` bit 8, reset flag 0x2000, draw flag 4) and stops.
3. The actor's `attr` bit 8 is cleared, so the actor runs again.
4. A dormant unit (bit 0x8 without the wake bit 0x40) sets `attr` bit 8 of its actor and stops. A dormant unit keeps its slot but its actor neither moves nor shows.
5. With state bit 0x100000, the actor rotation is wrapped into one turn (`XenoActorWrapRotation`).
6. When the unit has a parent (`ownerModel`), the parent is updated first, by a recursive call. Thanks to bit 0x2 this does not update it twice.
7. The `update` handler of the kind runs.
8. `RgDispModelAdvanceMoves` applies one frame of the timed moves.
9. When the unit has an actor, the actor's position, rotation and scale are copied back into the slot, and `mapUnitLightBuild` computes the light of the unit.
10. When the unit has a parent, its position is computed from the parent: the rotation matrix of the parent (Y, X and Z angles), with the parent's position as translation, is applied to `linkedOffset`, and the result goes through `mapUnitSetPosition`. A child therefore keeps its place relative to the parent, including the parent's turn.
11. For a breakable map part (kind 0x10), the matrix of the part is rebuilt: the base matrix at +0x160 rotated by the unit rotation (Y, X, Z), scaled by the unit scale, and translated to the unit position plus the offset `vector60` of the actor. The matrix written is the one at +0x158, which points into the matrix table of the stage model, so the map model draws its part where the unit is. Child map parts (kind 0x20000) build the same matrix without the actor offset.

The order matters. The kind handler sees the actor where the last frame left it, the moves that the script started are added after the handler, and the slot fields are refreshed from the actor before the children use them.

```mermaid
flowchart TD
    A{"live and<br/>not yet updated?"} -->|no| Z["return"]
    A -->|yes| B["set bit 0x2"]
    B --> C{"released (0x4)?"}
    C -->|yes| H["hide the actor<br/>return"]
    C -->|no| D{"dormant<br/>0x8 without 0x40?"}
    D -->|yes| S["stop the actor<br/>return"]
    D -->|no| P["update the parent first"]
    P --> U["update handler of the kind"]
    U --> M["RgDispModelAdvanceMoves"]
    M --> Q["copy the actor pose<br/>mapUnitLightBuild"]
    Q --> L["place at parent<br/>+ linkedOffset"]
    L --> K{"kind 0x10 or 0x20000?"}
    K -->|yes| X["base matrix x rotation,<br/>scale, translation<br/>into the stage model"]
```

### Markers, blinking and freeing

`mapUnitEffectsPass` runs after the camera and the examine list. For each live slot it does three things.

The first is freeing. A released slot is handed to `RgDispModelRelease` and the count of units drops by one. Nothing else is done with it.

The second is the **marker**, the small effect that floats over a unit that the player can examine. The examine list of `src/main/interactTargets.c` sets flag 0x01000000 on every unit in reach and flag 0x02000000 on the chosen one (see [Events: The interaction target list](../scripting/events.md#the-interaction-target-list)). When these two bits differ from the last frame, the old marker effect is released, and when one of them is set a new one is spawned at the unit's position with the game scale: effect 0x1006401E for the chosen target and 0x1006401F for a unit that is only in reach. Every frame the live marker is moved to the top point of the unit (`mapUnitTopPointGet`: the position raised by half the height of the actor's extents) plus `effectOffset`. A unit that leaves the reach of the player loses its bit and its marker in the same frame.

The third is the **blink**. While flag 0x200 is set and the unit has an actor, the unit flickers between full and half transparency.

1. `effectFramesLeft` is decremented. When it reaches 0, flag 0x200 and draw flag 0x10000 are cleared and the alpha goes back to 1.0. The blink is over.
2. Otherwise `blinkFramesLeft` is decremented. When it reaches 0, the actor is drawn at alpha 0.5 for this frame and `blinkFramesLeft` restarts. While more than 45 frames remain it restarts at 2, so the unit blinks every second frame. In the last 45 frames it restarts at `(45 - framesLeft) / 4 + 2`, so the gaps between the dim frames grow from 2 to 13 frames and the blink slows down before it stops.
3. On all other frames the alpha is 1.0.

`mapUnitModeSet(unit, frames)` in `src/main/mapUnitHelpers.c` starts the blink: it sets flag 0x200, the frame count and draw flag 0x10000 of the actor (which makes the actor library draw it with its alpha). A count of 0 or less stops the blink at once. The only caller is `gameApplyResumeAction` in `src/main/gameScene.c`, which makes the player's unit blink for 90 frames when the field resumes after a battle. The same function also cuts short the traps and the stun timers of the enemies (see [Traps](#traps-kind-0x10000)), so the return to the field starts with a short, visible pause in the danger around the player.

```mermaid
stateDiagram-v2
    [*] --> Solid
    Solid --> Blinking: mapUnitModeSet(player, 90)<br/>flag 0x200
    Blinking --> Dim: blinkFramesLeft reaches 0
    Dim --> Blinking: next frame<br/>(alpha 1.0)
    Blinking --> Solid: effectFramesLeft reaches 0<br/>alpha 1.0, flag cleared
    note right of Dim
        gap 2 frames while more than 45 frames remain
        then (45 - left) / 4 + 2
    end note
```

## Timed moves

### The move block

A script often wants a unit to glide to a place, turn slowly, grow or fade. The `objx` natives `move`, `moveOffset`, `rotate`, `scale` and `transparent` start such **timed moves**, and the unit carries them out by itself, one step per frame. The state of the moves is the block `moveState` at +0xD0 of the slot (`RgDispModelState`):

| Offset in slot | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0xD0 | `u32` | `moveFlags` | Bit 0x1 position, 0x4 rotation, 0x10 scale, 0x40 transparency |
| +0xD4 | `u16[4]` | `framesLeft` | Frames left of each of the four moves |
| +0xE0 | vector | `offsetPosition` | Position step per frame |
| +0xF0 | vector | `offsetRotation` | Rotation step per frame |
| +0x100 | vector | `offsetScale` | Scale step per frame |
| +0x110 | `float` | `alphaStep` | Alpha step per frame |
| +0x114 | `float` | `alphaTarget` | Final alpha |

The four moves are independent. A unit can move, turn and fade at the same time, each over its own number of frames. A new move of one kind replaces the old one of the same kind.

### Starting a move

The starters are in `src/main/stepMove.c`. Each takes a unit, a target and a number of frames, where a count of 0 or less counts as one frame (the move then happens in a single step).

| Function | Native | What it computes |
| --- | --- | --- |
| `mapUnitMoveStart` | `move`, `moveOffset` | Step = (target − present position) / frames, where the present position is `position` of the slot |
| `mapUnitRotateStart` | `rotate` | For each axis, the angle difference to the target is first brought into the shortest turn with `MMathCalcRotNear`, so a unit never turns the long way round. Step = difference / frames |
| `mapUnitScaleStart` | `scale` | Step = (target − present scale) / frames |
| `mapUnitFadeStart` | `transparent` | The target alpha is clamped to 0..1. Step = (target − present alpha) / frames |

The game code uses the same starters. A pickup fades out with `mapUnitFadeStart(unit, 0, 9)` when it is collected, for example.

### Advancing the moves

`RgDispModelAdvanceMoves` runs in every update after the kind handler.

1. With bit 0x1, the position step is added to the actor's position (or the slot's when there is no actor), and the sum is written with `mapUnitSetPosition`.
2. With bit 0x4, the rotation step is added in the same way and written with `mapUnitSetRotation`.
3. With bit 0x10, the scale step is added and written with `mapUnitSetScale`.
4. With bit 0x40, the alpha step is added to `alpha`. On the last frame the alpha is set to the target exactly, so rounding never leaves a unit slightly transparent.

Each move counts its frames down and clears its bit at 0.

The alpha goes to whatever shows the unit:

- an effect unit (kind 0x4000) passes it to its effect with `sefHandleSetAlpha`
- the map part kinds (0x10, 0x100, 0x2000, 0x20000) pass it to the part of the stage model with `stagePartAlphaSet`
- every other unit sets it on its actor, and sets the actor's draw flag 0x10000 (draw with alpha) while the alpha is below 0.999, clearing it again once the unit is opaque

```mermaid
flowchart TD
    N["objx.move / rotate /<br/>scale / transparent"] --> S["mapUnitMoveStart<br/>mapUnitRotateStart<br/>mapUnitScaleStart<br/>mapUnitFadeStart"]
    S --> B["moveState at +0xD0<br/>flag bit, framesLeft, step"]
    B --> A["RgDispModelAdvanceMoves<br/>each frame"]
    A --> P["mapUnitSetPosition<br/>mapUnitSetRotation<br/>mapUnitSetScale"]
    A --> AL{"alpha: kind?"}
    AL -->|"0x4000"| E["sefHandleSetAlpha"]
    AL -->|"map parts"| M["stagePartAlphaSet"]
    AL -->|"others"| AC["actor alpha<br/>draw flag 0x10000"]
```

## Writing a position, a rotation or a scale

A unit and the thing that shows it each have their own position. The setters of `src/main/spawnSlotSetters.c` keep them together: everything that places a unit (the scripts, the moves, the parent link, the kind handlers) goes through them.

`mapUnitSetPosition(unit, position)` writes the position into `position` and also into `prevPosition`, so the unit does not look as if it had moved during the frame. Then it forwards the position by kind.

| Kinds | Where the position also goes |
| --- | --- |
| 0x1, 0x2, 0x4 | The two words at +0x6A0 and +0x6A4 of the actor, the head of its ground probe, are cleared (the probe must search again from the new place), then the actor position |
| 0x10, 0x40, 0x80, 0x200, 0x400, 0x8000, 0x10000, 0x20000 | The actor position. Any other kind keeps the position in the slot only |
| 0x100, 0x2000 | The actor position, and the translation row (+0x30) of the part matrix at +0x158, with w set to 1. Doors and map flag parts move a piece of the map model this way |
| 0x1000 | `locatorRecordSetPoints` with the position and the position plus `effectOffset`: the two ends of the locator line are moved |
| 0x4000 | `sefHandleSetPosition`: the effect is moved |

`mapUnitSetRotation` and `mapUnitSetScale` write the slot field and forward it to the effect for kind 0x4000, and to the actor (rotation at +0x50, scale at +0x80 of the actor) for the kinds 0x1, 0x2, 0x4, 0x10, 0x40, 0x80, 0x200, 0x400, 0x8000, 0x10000 and 0x20000. The other kinds keep the value in the slot only.

## Ground binding

Units with an actor walk on, stand on or fall onto the collision meshes of the map. Each such actor owns a 48-byte collision object at +0x6A0 (the object and its probe are described on [Maps and collision: The collision object](maps-and-collision.md#the-collision-object)). Binding a unit to the ground means filling that object: the behaviour bits of the probe, the class of the owner, the ground mesh to probe and the radius of the owner.

The `objx` native `setUnduID(key, id)` binds a unit to the ground mesh with keep id `id` of collision group 0x100 (a negative key binds every unit of the kinds 0x10017 at once). It goes through `mapUnitBindGround` in `src/main/stepMove.c`, which calls the binder of the unit's kind. The creators call the same binders when they create a unit, usually with the id -1.

All binders do the same four things. `mapCollisionObjectInit` writes the defaults of the object. The behaviour bits go to the halfword at +0x0A of the object (+0x6AA of the actor) and the class to the byte at +0x13 (+0x6B3). `mapRecordGroupFind(0x100, id)` selects the mesh, stored at +0x1C (+0x6BC). The radius of the actor's extents (the X extent for the characters and traps, the W extent for the others) is copied to +0x2C (+0x6CC).

| Kind | Binder | File | Bits | Class | Notes |
| --- | --- | --- | --- | --- | --- |
| 0x1 | `playerBindGround` | `src/main/playerSpawner.c` | 0x2132 | 1 | The player |
| 0x2 | `personBindGround` | `src/main/playerSpawner.c` | 0x2112 | 2 | People |
| 0x4 | `castCharacterBindGround` | `src/main/doorSpawner.c` | 0x2112 | 2 | Cast characters and field enemies |
| 0x10 | `breakablePartBindGround` | `src/main/breakablePart.c` | 0 | 3 | Probes once on the spot (`UnduCheck` with the delta (0, 0, 0, 1)) |
| 0x40 | `breakableObjectBindGround` | `src/main/playerSpawner.c` | 0 | 3 | Probes once on the spot |
| 0x80 | `invisibleActorBindGround` | `src/main/actorChild.c` | 0x103 | 3 | Invisible actors |
| 0x100 | `doorBindGround` | `src/main/doorSpawner.c` | 0 | 3 | Doors |
| 0x200 | `treasureBoxBindGround` | `src/main/treasureBoxSpawn.c` | 0 | 3 | Treasure boxes |
| 0x400 | `pickupBindGround` | `src/main/pickupCreate.c` | 0 | 3 | Pickups |
| 0x8000 | `terminalRestartEffect` | `src/main/terminalObject.c` | 0 | 3 | Save points |
| 0x10000 | `trapBindGround` | `src/main/trap.c` | 0x102 | 3 | Traps |

The class byte is what class walls of the collision mesh test (see [Maps and collision: What stops a step](maps-and-collision.md#what-stops-a-step)), so a wall can stop the player (class 1) and let people through, or the reverse. The meaning of each behaviour bit is listed in [Behaviour bits](maps-and-collision.md#behaviour-bits). The characters all get slide mode 2 (they slide along walls), bit 0x10 (the steepness of a step weighs the movement), bit 0x100 (they are pushed out of walls closer than their radius) and bit 0x2000 (the moving floors of the elevators are tested first). The player alone also gets bit 0x20, the second search near triangle edges: when the full search finds no triangle under the player, a triangle whose edge lies within 0.02 of the point is taken instead, so a player standing exactly on the seam between two triangles is still on the ground. Invisible actors and traps get slide mode 3 or 2 with the push out of walls. Objects that never move get no bits at all.

```mermaid
flowchart TD
    N["objx.setUnduID(key, id)<br/>or a creator"] --> D["mapUnitBindGround<br/>by spawnKind"]
    D --> B1["player: 0x2132, class 1"]
    D --> B2["people, cast: 0x2112, class 2"]
    D --> B3["objects: 0 or 0x102/0x103, class 3"]
    B1 --> O["collision object at actor +0x6A0<br/>bits, class, mesh, radius"]
    B2 --> O
    B3 --> O
    O --> G["mapRecordGroupFind(0x100, id)<br/>ground mesh by keep id"]
    O -->|"breakables only"| U["UnduCheck on the spot"]
```

## Following the ground

Pickups, treasure boxes, breakables, traps and characters keep their feet on the ground through `mapUnitFollowGround(unit, groundY)` in `src/main/mapUnitHelpers.c`, which is called from eight files. The handler of the kind first asks for the ground height under the actor of the unit (`standingHeightGet`), then passes it here. The function moves the actor's height towards the ground and returns 1 while the unit is still moving, in which case the handler writes the new position with `mapUnitSetPosition`.

Three flags of `modelFlags` control it.

| Flag | Meaning |
| --- | --- |
| 0x10000 | The unit follows the ground at all. Without it only the ground height is stored |
| 0x20000 | Snap: the unit is put on the ground at once |
| 0x1000 | The unit is falling or bouncing |

The steps are these.

1. A ground height of -1000.0 means the probe found no ground. The unit keeps its height. With debug flag 8 (`gDebugFlagWords[0]`) the present height is stored as the ground height.
2. The ground height is stored in the actor.
3. Without flag 0x10000 nothing else happens.
4. With flag 0x20000 the unit is put on the ground.
5. With flag 0x1000 the unit falls. The gravity of the stage, the float at +0x834 of the stage state (named `scale834` in one view and `gravity` in `include/main/stageState.h`), is added to the vertical velocity, five times stronger for a unit of E.S. size (flag 0x100). The velocity is added to the height. When the unit passes below the ground, it is put on the ground and the velocity is reversed and multiplied by the damping of the unit, so it bounces. When the bounce is smaller than half a gravity step, the fall ends and flag 0x1000 is cleared.
6. Otherwise, a character (kinds 1, 2 and 4) that is less than 0.2 units above the ground (1.0 for E.S. size) is put on the ground, which lets characters walk down small steps without falling. Any other unit that is not exactly on the ground starts to fall: velocity 0, flag 0x1000.

A unit lifted above the ground (an item thrown out of a box, a trap placed by the player) therefore drops down by itself and bounces a few times before it rests.

```mermaid
stateDiagram-v2
    [*] --> Resting
    Resting --> Falling: height differs from the ground<br/>velocity 0, flag 0x1000
    Falling --> Falling: velocity += gravity<br/>height += velocity
    Falling --> Bounce: below the ground
    Bounce --> Falling: velocity = -velocity x damping
    Bounce --> Resting: bounce below half a gravity step
    Resting --> Resting: character within 0.2 of the ground<br/>snapped
```

## The light of a unit

Every unit with an actor gets its own light set each frame from `mapUnitLightBuild` in `src/main/mapUnitHelpers.c`, called by `RgDispModelUpdate`. The light set is the 0x180-byte block that the actor library uses to light a model: three directional lights with their colours and an ambient colour (see [Actors: Actor lights](../libraries/actors.md#actor-lights)).

1. The light set of the stage (+0x860 of the stage state) is copied into the work buffer `gLightSetBuffer`.
2. `mapFloorLightColourAt` reads the colour of the ground under the unit from the vertex colours of the floor light mesh (group 0xA00, see [Maps and collision: The floor light mesh](maps-and-collision.md#the-floor-light-mesh-0xa00)). It returns a key, and `floorLightRatioFind(key)` looks up the point slot of the stage state with that key, which holds three weights.
3. When a point slot exists, the ground colour times the first weight is added to light colour 0, times the second weight to light colour 1, and times the third weight to the ambient colour. Each sum is clamped to 0..1.
4. `slotLightFindNearest` finds the nearest point light of the actor library. When there is one, its direction and colour become the third light. Otherwise the third light colour is zero.
5. The result is copied into the actor.

A unit that walks from a bright floor into a dark corner therefore changes its colour with the floor under it, and a lamp placed by the script lights the units that come near it.

```mermaid
flowchart LR
    S["stage light set<br/>state +0x860"] --> W["gLightSetBuffer"]
    G["floor colour under the unit<br/>mapFloorLightColourAt"] --> P["floorLightRatioFind(key)<br/>three weights"]
    P -->|"x weight 0"| C0["light colour 0"]
    P -->|"x weight 1"| C1["light colour 1"]
    P -->|"x weight 2"| AM["ambient colour"]
    C0 --> W
    C1 --> W
    AM --> W
    L["nearest point light<br/>slotLightFindNearest"] -->|"third light"| W
    W --> A["actor light set"]
```

## Small helpers

`src/main/mapUnitHelpers.c` holds a few helpers that several kinds share.

`mapUnitTopPointGet(out, unit)` returns the top of a unit: its actor position raised by half the height of the actor's extents. The markers sit there.

`mapUnitSectorClassify(box, point)` says on which side of a unit another unit stands. The first unit is taken as a square in the X/Z plane, centred on its position, with the half size taken from the W extent of its actor (0.5 without an actor). The rotation of the unit plays no part: the sectors follow the world axes. The examine test uses the result to select a bit of the sector mask at +0x13C, so a unit can be examined from chosen sides only.

```text
            -X side        inside X        +X side
   +Z     sector 7        sector 0        sector 1
          sector 6     0 (z >= centre)    sector 2
                       4 (z <  centre)
   -Z     sector 5        sector 4        sector 3
```

Inside the square, the half with a Z at or above the centre counts as sector 0 and the other half as sector 4. The mask has four bits per sector and the examine test uses the lowest bit of each group, which is why the reset value 0x11111111 allows all sides.

`breakableDebrisCount(out, unit)` computes the size of the debris cloud of a breakable. It takes the extents of the actor (a cylinder uses X twice, a box uses X, Y and Z), returns them enlarged by 1.1 in `out` and returns a count of debris pieces: the volume divided by `gEffectScaleConstant[0]` (at 0x003E481C), plus 3, clamped to 4..12. A unit without an actor gets one piece.

`mapUnitStateEdgeUpdate(unit)` compares bit 0x10000 of `stateBits` with the previous frame. When it has just been set, bit 0x40000 is set, and when it has just been cleared, bit 0x80000. Handlers use the two bits to react once to a change instead of every frame.

`mapUnitCollisionSet(unit, mode)` is the handler of the native `setCollision`. For the kinds 0x2, 0x4, 0x10, 0x40, 0x100 and 0x200 it switches the collision child of the unit: a non-zero mode calls `slotReclaimObstacle` on its handle, zero calls `slotMarkPending`. Other kinds return 0.

`breakableShakeClassGet`, `breakableShakeClassSet`, `breakableEffectSet` and `breakableVoiceSet` read and write the first three values of a breakable's kind block (the shake class, the break effect and the voice, see [Breakable parts and objects](#breakable-parts-and-objects-kinds-0x10-and-0x40)). The `objx` native `setParam` selectors 3, 4 and 5 call them, so a script can change how a breakable breaks. `breakableCountdownStart(unit, value)` writes the fourth value, a countdown, and sets flag 0x20, which starts the countdown. It works for kinds 0x10, 0x40 and 0x10000.

## The player (kind 0x1)

The player's unit is created by `playerSlotCreate` in `src/main/playerSpawner.c` when a scene starts. Its key is 0, and the scene code stores the pointer in the game loop block so that `RgDispModelFindByKey(0)` finds it at once. What the player does each frame (walking, the action button, the camera target) is the `update` handler `playerFrameUpdate`, described on [Field](field.md) and [Field movement](field-movement.md). This section covers the unit itself.

The creation runs in these steps.

1. The slot gets flags 0x410000: 0x400000 (the player has control) and 0x10000 (it follows the ground). When the leading character of the party (the cast id at +0x10C of the game loop block) is an E.S. (`characterInfoHasFlag800`), flag 0x100 marks the unit as E.S. size. Loop flag 0x20 adds flag 0x100000, which allows the player to set traps: `playerTrapAimUpdate` in `src/main/playerController.c` aims and sets a trap only while the player has it. Scripts set and clear loop flag 0x20 and this flag together with the `setSysParam(0, on)` native (`scriptSysParamSet`, see [Events](../scripting/events.md)).
2. The `update` handler is `playerFrameUpdate` and the `release` handler `playerRelease`, which frees the three extra actors and the effect of the player.
3. An actor is allocated with draw flag 8, the alpha of the stage (+0xC74 of the stage state) and a cylinder of radius 0.64 and height 1.5, or 4.5 and 8.0 for an E.S.
4. When loop flag 1 is set, the unit is made dormant (flag 8) without control or ground following and returned without a model. This is the player of a scene that does not show one.
5. Otherwise the model is loaded from the character bank `0xCF010100 + n` (n at +0x10E of the game loop block, one of the three character banks) and the shared motion bank `0xCF010300`. The motion channels are set up, and `playerBindGround` binds the player to the ground with class 1.
6. The kind block gets the cast id, a resource word from the cast table (`characterResourceGet`), and the game scale divided by six.
7. `playerHeldModelsAttach` attaches the held models of the character: for cast ids below 13, two child actors on joints 0 and 1 of the skeleton, or for cast id 5 a single child on joint 3. The resource keys of these models come from the record of the character.
8. A third actor is created by `trapAimMarkerCreate` from system payload 0x16, hidden (draw flag 4) and scaled by `gEffectScaleConstant[0]`. System payload 0x16 is also the model of a trap, and this actor is the aim marker of a trap. `playerTrapAimUpdate` hides it every frame and shows it at the point found by `playerProbeForwardPoint` while the player may set traps (flag 0x100000), no trap is on the map, the inventory holds item 0x38 of category 0 and pad bit 0x2 is held. Pad bit 0x80 then sets the trap at that point (see [Setting a trap](#setting-a-trap)).

When the leader of the party changes on the field (between a character and an E.S., for example), `playerRebuild` rebuilds the unit in place instead of creating a new one. It frees the held models and the effect, reloads the model from the bank of the new leader, updates the E.S. flag, and when the size class changed, sets the game scale of the game loop block to 5.0 or 1.0 and the cylinder to 4.5 × 8.0 or 0.64 × 1.5. It then binds the unit to the ground again and attaches the new held models. Its caller in `src/main/gameLoopRuntime.c` rescales the range and height band of the breakables afterwards (see [The reset](#the-reset)).

| Offset | Meaning |
| --- | --- |
| +0x150 | Cast id of the leading character |
| +0x154 | Resource word from the cast table |
| +0x158 | A word cleared at creation. A locator ignores the player while it is non-zero |
| +0x160 | The effect of the player, freed by the release handler |
| +0x168 | The game scale divided by six |
| +0x1E4, +0x1E8, +0x1EC | The three extra actors: the two held models and the trap model |
| +0x210 | Key of the chosen examine or talk target (see [Events: The interaction target list](../scripting/events.md#the-interaction-target-list)). The native `chgTarget` writes it |
| +0x214 | A countdown of 300 frames set by `rgDispModelSetTurnToward` |

`src/main/rgDispModelRecord.c` holds four small accessors of these fields.

- `rgDispModelGetActorId(key)` returns the actor of the unit with the key. The camera natives and the movie runtime use it to find the actor of the player (key 0) or of another unit.
- `rgDispModelSetBalloonAnchor(key, point)` sets flag 0x04000000 on a unit and stores the point in its `vectorB0`, or clears the flag when the point is 0. `src/main/keywordLabel.c` uses it to mark people that the talk system may choose and the point where their balloon is anchored.
- `rgDispModelTalkPartnerKey` returns the key of the chosen talk partner: the target at +0x210 when it carries bit 0x20000000 and is still in the examine list. It returns -1 without a player, without such a target, or while loop flag 0x20 and bit 2 of the movie auto-select flags are set.
- `rgDispModelSetTurnToward(enable, key)` sets loop flag 0x800, turns the player's actor toward the unit with the key and starts the countdown at +0x214. With `enable` 0 it only clears loop flag 0x800. Loop flag 0x800 also stops the locators (see [Locators](#locators-kind-0x1000)).

## People and cast characters (kinds 0x2, 0x4 and 0x8)

### People from a model key (kind 0x2)

`personCreate` in `src/main/playerSpawner.c` creates a person or an object that moves like one, from a model key given as argument 3 of `setNumber`.

1. While the 64-bit flag word `flags64` of the game loop block has one of the bits 0x0400000001000000 set, the model key is first replaced through `resourceKeyReplace`, which lets the game swap a model for another in some situations.
2. The slot gets flag 0x10000 (ground following). Model keys of the types 0x02060000 and 0x02070000 (the key masked with 0x7FFF0000) are E.S. models and get flag 0x100. All others get flag 0x80.
3. The update handler is `personUpdate`, the release handler `personRelease`.
4. The actor gets draw flags 0x20008, plus 0x4000 unless bit 0x10 of the option word at +0x1F0 of the game loop block is set. Its cylinder is 0.25 × 1.5, or 4.5 × 8.0 for an E.S.
5. The model is loaded from the model key, together with a second resource whose key `motionPackKeyFieldGet` derives from it.
6. `personBindGround` binds the unit to the ground with class 2.
7. The actor is given a character slot (`slotBindingClaimFirst`). The creator writes a stand-still movement request (record 1) into section 0 of the slot and the default behaviour (record 40) into section 7, and starts the slot (`slotSetValueSelector`, `slotApplyPendingFlags`). The slot runs the person's movement and behaviour each frame, and the `enepc` natives of the place script change them. The slots are described on [Field enemies](field-enemies.md#characters-with-a-slot).

Each frame `personUpdate` keeps the person on the ground (`mapUnitFollowGround` with the height that the stream channel reports), runs the stun of a trap (flag 0x2000, see [Traps](#traps-kind-0x10000)) and updates the state edge flags and the sound cues of the unit (`scGroundEffectUpdate`).

### Characters from the cast table (kind 0x4)

`castCharacterCreate` in `src/main/doorSpawner.c` creates a character from its cast id. The cast table, `characterResourceGet` in `src/main/characterResourceTable.c`, gives the resource word of the model of each cast member. The field enemies are units of this kind.

1. A request with a source id (an encounter code, see below) first checks whether the enemy was already beaten. `saveWordTestBit(sourceId, half)` tests the defeat bit of the encounter, where `half` is bit 21 of the loop flags. When the bit is set, the respawn flags of the encounter decide: bit 1 allows a new creation in the first half, bit 2 in the second. Without the allowing bit nothing is created, and the native still reports success.
2. The slot gets flags 0x10020 (ground following and bit 0x20, which marks the units that a trap can stun) and 0x100 for an E.S. or 0x80 otherwise. The bounce damping is 0.
3. The update handler is `castCharacterUpdate` and the release handler `castCharacterRelease`, which frees the stun effect.
4. The three resources come from the cast table: the model word, a second resource derived from it, and a third one. A cast id that is not in the table falls back to the resources of the character banks `0xCF010100`, `0xCF010300` and `0xCF020000`.
5. The actor gets draw flags 0x24008, plus 0x8000 and 0x4000000 when bits 0x2 and 0x4 of the option word at +0x1F0 of the game loop block are set. Its cylinder is 0.64 × 1.5 or 4.5 × 8.0.
6. `castCharacterBindGround` binds the unit to the ground with class 2, and the actor is registered in the stream binding table with the same two stream records as a person.

Each frame `castCharacterUpdate` checks for the wake bit 0x40. When a script sets it, the bits 0x48 are cleared, the collision child is switched on (`mapUnitCollisionSet(unit, 1)`) and `castCharacterAppearEffect` plays the appearance effect at the unit: 0x1006401D for an E.S., 0x1006401C otherwise. Then the handler keeps the character on the ground, runs the stun countdown and updates the edge flags and sound cues, like the handler of a person.

### Field enemies (selector 0x8)

The `setNumber` selector 8 creates a field enemy from an **encounter code**. `slotCreateKindFourByCode` looks the code up in `gEncounterCodeTable` (in `src/main/mapUnitTables.c`), a table of 434 rows of six bytes that ends with a negative code. Each row holds the encounter code, the cast id of the enemy model and the respawn flags. The codes run from 101 to 1664 and use 91 different cast ids. Rows with the respawn flags 3 are enemies that come back in both halves, and rows with 0 are enemies that never come back once beaten. The native then calls `castCharacterCreate` with the encounter code as source id, the key of the script and the cast id.

| Codes | Rows |
| --- | --- |
| 101 to 199 | 14 |
| 200 to 299 | 2 |
| 300 to 399 | 1 |
| 400 to 499 | 35 |
| 500 to 599 | 51 |
| 600 to 699 | 22 |
| 700 to 799 | 9 |
| 800 to 899 | 1 |
| 900 to 999 | 50 |
| 1000 to 1008 | 8 |

When the field resumes after a battle that the player won (`gameApplyResumeAction` in `src/main/gameScene.c`, resume action 1), the game sets the defeat bit of the encounter in the save words with `saveWordSetBit` and releases the enemy unit. The next time the place is loaded, step 1 above skips the enemy unless its respawn flags allow it. How enemies move, chase and start battles belongs to [Field enemies](field-enemies.md).

```mermaid
flowchart TD
    N["setNumber(key, 8, code)"] --> T["gEncounterCodeTable<br/>code -> cast id, respawn flags"]
    T --> K["castCharacterCreate<br/>source = code"]
    K --> D{"defeat bit of code set?<br/>saveWordTestBit"}
    D -->|no| C["create the enemy unit"]
    D -->|yes| R{"respawn flag of<br/>this half set?"}
    R -->|yes| C
    R -->|no| S["create nothing"]
    C --> B["battle won"]
    B --> W["saveWordSetBit(code)<br/>mapUnitRelease"]
```

## Invisible actors (kind 0x80)

`invisibleActorCreate` in `src/main/actorChild.c` creates a unit with an actor but no model: a cylinder of 0.64 × 1.5, the size of a character, at the origin. The update handler `invisibleActorUpdate` does nothing. `invisibleActorBindGround` binds it to the ground with bits 0x103 and class 3, and the actor is registered in the stream binding table, so scripts can move it along paths like a person. The unit is invisible but takes part in collisions and in the line of sight of the examine test (kind mask 0xD0), so it serves as an invisible obstacle or stand-in. The source stores the kind through a field named `childAllocSize`, which only makes sense as the kind value 0x80.

## Doors (kind 0x100)

### Creating a door

A door is a part of the map model. The stage state keeps a table of named parts: their number at +0xC94, the 112-byte records that start with the part name at +0xC98, and a header with the part matrices at +0xC9C (see [Maps and collision: The game state block](maps-and-collision.md#the-game-state-block)). The same table serves the breakable parts and the parts on a map flag.

`doorLeafCreate` in `src/main/doorSpawner.c` creates one leaf of a door from the part index given as argument 3 of `setNumber`. When the script also gives argument 4, the native creates a second leaf with the key + 1 from that part index and links the two with `RgDispModelLink`: a double door. Each leaf works on its own, and the links make them open, close and release together.

1. The part index must be smaller than the number of parts.
2. The slot gets kind 0x100, the update handler `doorUpdate` and a reach (`halfScale0`) of 1.5.
3. The kind block points at the part name and the part matrix, and keeps a copy of the matrix.
4. The door gets its default parameters: extents (1.5, 2.25, 0.25), radius 0.75, a closing distance of three times the reach, an amount of 1.5 for the motion, and 20 frames for the motion.
5. Parts whose names start with "door_c" are normal doors: sounds 0x60 and 0x61 and the trigger mask 0x100. All other parts are E.S. doors: the reach, the extents, the closing distance and the amount are multiplied by 5, the slot gets flag 0x100, the trigger mask is 0x200 and the sounds are 0x62 and 0x63.
6. An actor is created as a box (shape 1) with the extents of the door. Its position is the translation of the part matrix and its rotation comes from the matrix. The Y and X rotations are then removed from the copied matrix, which keeps the door's local frame for the motions.
7. `doorBindGround` binds the door to the ground with class 3 and no bits, and the actor is registered in the stream binding table.

The door's kind block:

| Offset | Type | Meaning |
| --- | --- | --- |
| +0x150 | `s32` | Index of the part |
| +0x154 | pointer | Name of the part |
| +0x158 | pointer | The part matrix in the stage model, which the door moves |
| +0x160 | matrix | Copy of the part matrix without its Y and X rotation |
| +0x1A0 | `s32` | Door flags (table below) |
| +0x1A4 | `s32` | Motion mode: 0 slide along the local X axis, 1 turn around the Y axis, 2 slide along the Y axis |
| +0x1B0 | vector | Extents of the door |
| +0x1C0 | `float` | Closing distance |
| +0x1C4 | `float` | Amount of the motion: a distance for the slides, an angle in radians for the turn |
| +0x1C8 | `s32` | Frames of the motion |
| +0x1CC | `s32` | Sound played when the door opens |
| +0x1D0 | `s32` | Sound played when the door closes |
| +0x1D4 | `s32` | Frames left of the running motion |
| +0x1D8 | `float` | Step of the motion per frame |

| Door flag | Meaning |
| --- | --- |
| 0x1 | The door is open |
| 0x2 | The door does not open or close by itself. It still reports the action button to the script |
| 0x4 | The door acts as if the action button were pressed whenever the player is in reach |
| 0x8 | A motion is running |
| 0x100 | The door answers a player of normal size |
| 0x200 | The door answers a player of E.S. size |

### Script control of doors

The `runtime` natives `setDoorAttr` and `setDoorParam` (`src/main/slotObjectNatives.c`) change these fields on a door and on its partner leaf. `setDoorAttr(key, mask, set)` sets or clears door flags. `setDoorParam(key, what, ...)` changes one parameter:

| Selector | Parameter |
| --- | --- |
| 0 | The motion mode. Modes 0 and 2 make the door actor a box (shape 1), mode 1 a cylinder (shape 0) |
| 1 | The size (x, y and an optional z, in hundredths). In modes 0 and 2 the extents of the box follow, with the radius set to half the XZ length, and the amount of the motion becomes the width x (mode 0) or the height y (mode 2), so a sliding door moves by its own size. In mode 1 x becomes the radius and y the height of the cylinder |
| 2 | The motion frames (when non-zero) and the amount (when non-zero). The amount is a distance in hundredths in modes 0 and 2, and an angle in hundredths of a degree in mode 1. In mode 1 the partner leaf gets the angle negated, so the two leaves of a double door turn in opposite directions |
| 3 | The reach. The closing distance becomes three times the reach |
| 4 | The closing distance alone |
| 5 | The two sounds (defaults 96 and 97, which are 0x60 and 0x61) |

The natives `openDoor(key[, now])` and `closeDoor(key)` (`src/main/scriptCommandNatives.c`) open and close both leaves. With `now` set, `doorMotionFinish` puts both leaves in their open position at once, which is how a place starts with a door already open.

### The door frame

`doorUpdate` runs every frame.

1. While a motion runs, `doorMotionStep` moves the door one step and nothing else happens.
2. The player must exist and its size must match the trigger mask of the door: a normal door ignores a player of E.S. size and the other way round.
3. `doorPadEventPost` tests whether the player operates the door. The door must be closed and still, the action button (bit 0x20 of the pad, CIRCLE) pressed or door flag 4 set, the distance from the door to the player minus the player's radius within the reach, the player facing the door within 1.04719758 radians (60 degrees), and slot flag 0x800 clear. Then event 6 goes to the place script with the smaller key of the two leaves.
4. With door flag 2 the door stops here: it is controlled by the script alone.
5. An open door calls `doorCloseWhenFar`: when the player is farther than the closing distance from both leaves, both start to close.
6. A closed door calls `doorOpenOnPad`: the same button, reach and facing test as step 3 (without the flag 0x800 test) opens both leaves.

So a plain door opens when the player presses the button in front of it and closes when the player walks away, and the script learns of every press through event 6.

`doorMotionStart(door, mode, sound)` starts a motion. Mode 0 opens a closed door: flags open and moving, the step is the amount divided by the frames. Mode 1 closes an open door with the negated step and switches the collision child of a turning door on again. The sound is played only for the leaf that started the motion, so a double door plays it once. `doorMotionStep` then applies one step per frame:

- mode 0 moves the door to the point (step, 0, 0) of its part matrix, so the door slides along its own X axis
- mode 1 turns the part matrix around Y by the step, and when the turn is over and the door is open, switches its collision child off so that the player can pass
- mode 2 moves the door to the point (0, step, 0), a door that rises or falls

The moved position goes through `mapUnitSetPosition`, which also writes the translation of the part matrix (see [Writing a position](#writing-a-position-a-rotation-or-a-scale)), so the map model draws the door where the unit is. `doorMotionFinish` applies the whole amount at once.

```mermaid
stateDiagram-v2
    [*] --> Closed
    Closed --> Opening: button in reach and facing<br/>or flag 4 (doorOpenOnPad)<br/>or openDoor
    Opening --> Open: frames run out
    Open --> Closing: player beyond the closing<br/>distance of both leaves<br/>or closeDoor
    Closing --> Closed: frames run out
    Closed --> Open: openDoor(key, 1)<br/>doorMotionFinish
    note right of Closed
        each button press in reach
        also posts event 6
    end note
```

## Breakable parts and objects (kinds 0x10 and 0x40)

### Two kinds of breakable

Crates, barrels and similar objects that the player can smash come in two kinds. A **breakable part** (kind 0x10) is a named part of the map model: the map draws it, and the unit only moves its matrix and hides it when it breaks. A **breakable object** (kind 0x40) has its own model. Both kinds share the break sequence and the per-kind values.

`breakablePartCreate` in `src/main/breakablePart.c` creates a breakable part from the part index of argument 3:

1. The index must be within the part table of the stage state (+0xC94).
2. The slot gets kind 0x10, flags 0x210000 (it can be examined, it follows the ground), the update handler `breakablePartUpdate` and the release handler `breakablePartRelease`.
3. The kind block points at the 112-byte record of the part and at its matrix in the stage model, and keeps a copy of the matrix.
4. `actorExtentShapeFromName` decodes the shape and the break values from the part name (next section). A part whose name does not start with "ck_" or "rk_" loses the flags 0x210000 and its collision child is switched off: it is a plain moving part that can be neither examined nor broken by the player.
5. An actor is created with the decoded shape and extents, the position of the part matrix and its rotation. The Y and X rotations are removed from the copied matrix, which becomes the base matrix at +0x160.
6. The bit of the part in the second visibility mask of the map model (+0x310 of the map actor, 256 bits) is cleared, so the part is drawn.
7. `breakablePartBindGround` binds the unit to the ground with class 3 and probes once on the spot, and the actor is registered in the stream binding table.

`breakableObjectCreate` in `src/main/playerSpawner.c` creates a breakable object from a model key. It decodes a null name, which gives a box of 1 × 1 × 1 with the default break values, loads the model, binds it with `breakableObjectBindGround` (class 3, one probe on the spot) and registers it in the stream binding table. Its update handler is `breakableObjectUpdate`.

| Offset | Kind 0x10 | Kind 0x40 |
| --- | --- | --- |
| +0x150 | Index of the part | Model key |
| +0x154 | Record of the part | 0 |
| +0x158 | Matrix of the part in the stage model | Shake class |
| +0x15C | | Break effect |
| +0x160 | Base matrix of the part | Voice |
| +0x164 | | Countdown |
| +0x1A0 | Shake class | |
| +0x1A4 | Break effect | |
| +0x1A8 | Voice | |
| +0x1AC | Countdown | |

### The name code

The name of a breakable part encodes its size, shape and material. `actorExtentShapeFromName` in `src/main/mapUnitTables.c` compares the first seven characters of the name with the 383 records of `gShapeNameRecordTable`. A name that begins with "r" is an E.S.-size object and all its sizes are multiplied by 5. Names that begin with "ck_" or "rk_" keep the flags that make the object breakable. The table has 193 "ck_" records and 190 "rk_" records.

Each record holds the name, a shape number, the height, the shake class (3 or 4), the index of the break effect and the voice.

| Shape number | Shape | Size from |
| --- | --- | --- |
| 0 to 9 | Box with a square base | `gShapeSquareExtentTable`: 0.3, 0.5, 0.8, 1.5, 1.5, 1.0, 2.0, 3.0, 4.0, 5.0 |
| 10 to 17 | Cylinder | `gShapeCircleRadiusTable` (radius): 0.15, 0.25, 0.4, 0.5, 1.0, 1.5, 2.0, 2.5 |
| 18 to 24 | Box with a rectangular base | `gShapeRectExtentTable` (x, z): (2.0, 0.5), (2.0, 1.0), (3.0, 1.5), (4.0, 2.5), (1.5, 0.5), (5.0, 2.0), (1.5, 0.25) |
| 25 | None. The function returns 0 and the default box stays | |

The fourth character is the shape letter ("s" square, "c" circle, "r" rectangle), the next characters give the size and the height, and the last character the material:

| Last letter | Break effect | Voice | Records |
| --- | --- | --- | --- |
| m | 0x10064004 | 16 | 117 |
| g | 0x10064006 | 17 | 117 |
| r | 0x10064007 | 15 | 119 |

The three effect numbers are `gCrateEffectNumberTable`. `crateEffectNumberGet` in `src/main/rgDispModelRecord.c` reads it. Besides the crates there are two door records, "ck_door" and "rk_door" (shape 24, the thin rectangle 1.5 × 0.25), and 30 records "ck_sp01" to "rk_sp15" with shape 25, which decode to nothing. Their last character is a digit, and their effect and voice columns hold the "m" or "g" values. The meaning of the materials is not stated in the code. The shake class follows the size: the small sizes have class 3 and most of the large ones class 4.

A name without a record keeps the defaults: a box of 1 × 1 × 1, no effect, and the default codes `SHAPE_ANGLE_CODE_DEFAULT` for the class and `SHAPE_ANGLE_CODE_NONE` for the voice. Breakable objects (kind 0x40) always use these defaults, and a script sets their values with `objx.setParam` selectors 3, 4 and 5 (`breakableShakeClassSet` and its siblings).

### Breaking

A breakable breaks after a countdown. `breakableCountdownStart(unit, frames)` starts it by writing the countdown and setting flag 0x20. Three things start it:

- The player's action on the examine target (`playerTargetActionUpdate` in `src/main/playerController.c`): 10 frames for a target of class 3 (15 for an E.S.), 50 frames for others. The player turns to the target, a cry is played (`playerVoicePlay`) and the strike effect of the leading character starts (see [Traps](#traps-kind-0x10000) for the effect table).
- The `objx` native `sendSignal(key, 0)`, which also clears flag 0x800000 and sets flag 0x800, with a countdown of 1.
- `trapShootAim` for a trap.

Each frame `breakablePartUpdate` (kind 0x10) and `breakableObjectUpdate` (kind 0x40) work in these steps.

1. A unit with a parent does nothing. Otherwise it follows the ground.
2. Without flag 0x20 nothing else happens.
3. The countdown decreases. While it is above 0 the frame ends.
4. Unless flag 0x800 is set, event 0 goes to the place script with the key of the unit. This is the same event that talking to a person sends, so the script can react to the strike.
5. With flag 0x800000 the object is unbreakable: flag 0x20 is cleared and the pad vibrates (class 3 latches the vibration value 12, class 4 latches 6 and starts a strong vibration of 255 fading to 0 over 30 frames, `breakableVibrationSet`), unless bit 0 of the state bits is set. The object stays.
6. Otherwise the object breaks. Flag 0x200000 is cleared (it can no longer be examined). When it has a break effect, `breakableDebrisStart` throws a cloud of debris pieces of that effect: `breakableDebrisCount` gives 4 to 12 pieces by volume, and a random number of up to half as many again is added. The voice plays and the pad vibrates as in step 5.
7. A breakable part that hides another unit (its word +0x34 holds that unit's key) wakes that unit with flag 0x40 and moves it to the place of the broken object. This is how an item or a treasure box appears out of a smashed crate.
8. The unit is released. The release handler of a breakable part sets its bit in the visibility mask, so the part disappears from the map model.

```mermaid
flowchart TD
    A["player action, sendSignal<br/>or shootTrap"] --> B["breakableCountdownStart<br/>countdown, flag 0x20"]
    B --> C{"countdown<br/>reaches 0?"}
    C -->|no| C
    C -->|yes| D{"flag 0x800?"}
    D -->|no| E["event 0 to the script"]
    D -->|yes| F
    E --> F{"flag 0x800000?"}
    F -->|yes| G["shake only<br/>vibration"]
    F -->|no| H["debris, voice,<br/>vibration"]
    H --> I["wake the hidden unit (+0x34)<br/>at this place"]
    I --> J["release: the part<br/>disappears from the map"]
```

### Hiding something inside a breakable

The `objx` native `sikomi(key, hidden[, mode])` links a breakable to the unit that it hides: it stores the key of the hidden unit at +0x34 of the breakable and moves the hidden unit to the position of the breakable. The hidden unit is normally created dormant (a pickup in mode 2, a box with handler 1 or 2), so it is neither drawn nor active until the crate breaks. A hidden character (kind 4) is made dormant by the native itself, with its collision off, so an enemy can wait inside a crate. A key of 0 removes the link.

With mode 1, `breakableDetachOpenBox` in `src/main/breakablePart.c` runs as well: when the hidden unit is a treasure box that is already open (bit 0x10 of its box flags), the breakable is released at once and the box is reset to its waiting handler (`treasureBoxReset`). A place that is entered again after the player opened the box therefore shows the opened box without the crate around it.

## Child parts of the map model (kind 0x20000)

`childPartCreate` in `src/main/treasureBoxSpawn.c` creates a unit for another named part of the map model, which belongs to a breakable part. Its record and matrix come from the same tables as a breakable part. The unit gets a 1 × 1 × 1 box actor at the position and rotation of the part matrix and the empty update handler `childPartUpdate`.

The new unit must find its parent: `childPartAttachFind` walks the breakable parts (kind 0x10) and links the child, through `RgDispModelSetOwner`, to the first one whose name is a prefix of the child's name. Without such a parent the unit is released again and the native fails. From then on the child follows its parent (see [Updating one unit](#updating-one-unit)), and because releasing a parent releases its children, the child part disappears with the crate. The release handler `childPartRelease` sets the bit of the part in the visibility mask. The source calls this kind `SLOT_KIND_CHILD_TABLE`.

## Map parts on a map flag (kind 0x2000)

`elevatorPartCreate` in `src/main/doorSpawner.c` creates a unit for a part of the map model that moves as an elevator or a platform. It takes the part index (argument 3) and the number of a map flag slot (argument 4). The unit gets a 1 × 1 × 1 box actor at the part matrix, the empty update handler `elevatorPartUpdate` and a copy of the part matrix. `elevatorBind` then binds it to map flag slot n (1 to 8), which moves it: the eight map flag slots are stepped by `elevatorStepAll` early in every frame. The binding and the movement are described on [Maps and collision: Map flags](maps-and-collision.md#map-flags-elevators-and-moving-floors). The setters forward the position of this kind into the translation of the part matrix, so the map model draws the part where the unit is.

## Treasure boxes (kind 0x200)

### Creating a box

`treasureBoxCreate` in `src/main/treasureBoxSpawn.c` creates a treasure box. Argument 3 of `setNumber` is the key of the item in the scan table (see [The item table](#the-item-table)), and argument 4 chooses the handler (0 to 2) from `gTreasureBoxHandlers`.

1. The item row is found with `pickupEntryFind`. Bit 0 of its flags makes the box E.S. size (scale 5) and sets flag 0x100.
2. The box gets kind 0x200, a reach (`halfScale0`) of 1.5 × scale and the handler.
3. The kind block keeps the handler index, the item key, the item row, two model keys and the scale.
4. The actor is a cube of 0.7 × scale, scaled by the scale. Bit 1 of the item flags selects the model: with it, the object model 0x02040188 is loaded from the pool, and without it, system payload 0x17 is used (the model key 0x02040187 is stored but not loaded). When the model was found, the actor also receives the fixed 192-byte block `gTreasureBoxOpenMotion` of `src/main/treasureBoxSpawn.c` as the animation data of its body channel (`rsrc[3]`, see [Actors](../libraries/actors.md#the-resource-set)). The block is a motion entry (`XAC ` version 1.7, frames 0 to 37.5, four joint blocks, see [Skeletons and motion](../formats/skeletons-and-motion.md#motion-packs-xap-and-motion-entries-xac)), the opening motion of the box.
5. Bits 0x1 and 0x2 of the motion flags of the actor (`resetFlags`, +0x4EC) are set, which freeze the body motion and keep it from wrapping at its end, `treasureBoxBindGround` binds the box to the ground with class 3, and the actor is registered in the stream binding table.
6. Handlers 1 and 2 make the box dormant (flag 8) with its collision off.
7. `treasureBoxItemCreate` creates the item inside the box (next section).

| Handler | Function | Box |
| --- | --- | --- |
| 0 | `treasureBoxUpdateStanding` | A box standing in the field, ready to be opened |
| 1 | `treasureBoxArmPopUp` | A box that appears when woken (flag 0x40): it is lifted by 0.2 × scale, gets a vertical velocity of 0.27 × scale, a bounce damping of 0.5 and ground following, so it pops up and bounces, and after 30 frames (`treasureBoxUpdatePopUp`) it can be opened |
| 2 | `treasureBoxArmAppear` | A box that appears when woken without a jump. It then uses `treasureBoxUpdateAppear`, which follows the ground only when flag 0x10000 is set |

The functions of `src/main/treasureBoxHandlers.c` named `XenoActor...` belong to the treasure box, not to the actor library.

### The item inside

`treasureBoxItemCreate(box)` asks `pickupCreate` for a pickup with the key of the box plus 1, the item key of the box and mode 1. The pickup is created dormant. Its key is remembered in the box (+0x34). When the item was already collected in an earlier visit (its bit in the pickup bitmap is set), no pickup is made, and the box fires its trigger silently (`treasureBoxOpen(box, 1)`), so it is shown opened from the start.

### Opening

All three handlers end in the same test, `treasureBoxCanOpen`, which passes when:

- the player exists
- the box is not waiting for its opening motion (box flag 0x40)
- the action button (pad bit 0x20, CIRCLE) is newly pressed
- the player is within the reach of the box
- the box faces the player within 0.5235988 radians (30 degrees)
- the player faces the box within 0.78539819 radians (45 degrees)

The box therefore opens only from the front. `treasureBoxOpen(box, silent)` then sets box flags 0x50 (opened, waiting for the motion) and clears bit 0x1 of the motion flags of the actor. The body channel then advances through the opening motion of `gTreasureBoxOpenMotion` once, since bit 0x2 keeps it from wrapping. The handler waits until the motion is over (`XenoActorIsDone`) and clears flag 0x40. A box with flag 0x10 never opens again. Unless the trigger is silent:

1. Effect 0x10064023 starts at the box, oriented by the box rotation and scaled by the box scale.
2. Sound 0x18 plays.
3. The pickup inside gets the wake flag 0x40 and is moved to the position and rotation of the box. As a mode 1 pickup it rises out of the box and is collected by itself (see below).
4. Event 2 goes to the place script with the key of the box.

`treasureBoxReset` in `src/main/treasureBoxSpawn.c` resets a box to the waiting handler, with ground following and its collision on.

```mermaid
sequenceDiagram
    participant S as place script
    participant B as box (kind 0x200)
    participant I as pickup (key + 1)
    participant P as player
    S->>B: setNumber(key, 0x200, item, handler)
    B->>I: treasureBoxItemCreate<br/>mode 1, dormant
    P->>B: CIRCLE in reach, facing
    B->>B: treasureBoxOpen<br/>effect 0x10064023, sound 0x18
    B->>I: flag 0x40, box position
    B->>S: event 2 (box key)
    I->>I: rises, collected at frame 48
    I->>S: event 2 (item key, pickup bit)
```

## Item pickups (kind 0x400)

### The item table

Items lying in the field, and the contents of treasure boxes, are rows of `gActorScanTable` in `src/main/mapUnitTables.c`, found by key with `pickupEntryFind`. The table has 289 rows, with the keys 0 to 288. Each row has these fields:

| Field | Type | Meaning |
| --- | --- | --- |
| key | `s16` | The item key used by `setNumber` and the pickup bitmap |
| flags | `u8` | Bit 0: E.S. size (scale 5). Bit 1: a box of the alternative model |
| category | `s8` | Item category. 10 is money |
| item | `s16` | Item number within the category |
| quantity | `u16` | Quantity added. For money, the amount |

54 rows are E.S. size and 15 rows have the alternative box model. The categories are the item groups of the inventory (`itemCountSet`).

| Category | Rows |
| --- | --- |
| 0 | 158 |
| 1 | 7 |
| 2 | 12 |
| 3 | 22 |
| 4 | 3 |
| 5 | 5 |
| 6 | 3 |
| 7 | 9 |
| 8 | 33 |
| 10 (money) | 36 |

The money rows carry the amounts 1, 50, 100, 200, 300, 500, 1000, 2000, 3000 and 5000. The other rows carry the quantities 0, 1 or 5.

### Creating a pickup

`pickupCreate` in `src/main/pickupCreate.c` creates a pickup. The key comes from argument 1 of `setNumber`, the item key from argument 3 and the mode (0 to 3) from argument 4.

1. A mode above 3 or an unknown item key fails.
2. When the bit of the item key is set in the pickup bitmap (`bitmapSecondTestBit`), the item was collected before. No unit is made and the request reports "not found", which a treasure box uses.
3. The slot gets kind 0x400, the handler of the mode, a reach of 0.5 × scale and flag 0x100 for an E.S.-size item.
4. The kind block (table below) receives the item fields and three derived values: the name of the item (`pickupNameGet`, the text "GOLD" for money), the model class (`pickupModelClassGet`, 0x11 for money), the label text (message 0x4C + class, `pickupLabelGet`) and the model, which is the system payload of that class number (`residentFilePartGet`).
5. Modes 1 to 3 make the pickup dormant (flag 8).
6. A small actor (0.5 × scale) shows the model, and `pickupBindGround` binds it to the ground with class 3.

| Offset | Field | Meaning |
| --- | --- | --- |
| +0x150 | flags | Item flags |
| +0x154 | mode | Pickup mode 0 to 3 |
| +0x158 | key | Item key, the bit of the pickup bitmap (`itemKey`) |
| +0x15C | entry | The row of the item table |
| +0x160 | category | Item category (`category` in `include/main/pickupHandlers.h`) |
| +0x164 | item | Item number (`itemNumber`) |
| +0x168 | quantity | Quantity (`quantity`) |
| +0x16C | name | Name text |
| +0x170 | class | Model class |
| +0x174 | label | Label text (`labelText`) |
| +0x178 | model | System payload of the model |
| +0x17C | scale | 1 or 5 |

In `include/main/pickupHandlers.h` the name text at +0x16C is the field `nameText`.

### The four modes

| Mode | Handler | Behaviour |
| --- | --- | --- |
| 0 | `pickupUpdateLying` | The item lies in the field. It is collected when the player comes within its reach (3D distance) |
| 1 | `pickupArmFloat` | The item in a treasure box. Dormant until the box wakes it. Then it floats up and is collected by itself |
| 2 | `pickupArmBounce` | An item hidden in a crate. Dormant until the crate breaks. Then it pops out and must be picked up |
| 3 | `pickupArmWake` | Dormant until woken, then like mode 0 (`pickupUpdateLyingWoken`) |

Mode 1 in detail: when the wake flag 0x40 is seen, the handler becomes `pickupUpdateFloat` with a counter of 75 frames and a lift of 0.08 × scale. Each frame the counter decreases. Below 56 the actor's height offset grows by the lift and the lift shrinks by a factor of 0.9, so the item floats up and slows down. At 48 the item is collected. At 10 a fade to transparent over 9 frames starts (`mapUnitFadeStart`), and below 0 the unit is released.

Mode 2 in detail: when woken, the item is lifted by 0.2 × scale, gets a vertical velocity of 0.27 × scale, a bounce damping of 0.5 and ground following, so it jumps out of the crate and bounces. Its handler becomes `pickupUpdateBounce`. After 5 frames it is collected when the player is within the reach in the horizontal plane and the item is between 0.5 × scale below and 2 × scale above the player. These two fields at +0x12C and +0x130 are named `effectScale` and `effectAlpha` in `include/main/pickupHandlers.h`, but they are the velocity and the damping of the bounce.

Every handler also copies the yaw of the active camera into the yaw of the actor each frame (`pickupCopyCameraYaw`). `gRgSceneRoot[0]` is the camera pointer at +0x28 of the game loop block, its float at +0xA4 is `travel.rotation.y` of the camera (see [xgl](../libraries/xgl.md#the-travel-block)), and the actor word at +0x54 is `rotation.y`. A pickup therefore always shows the same side to the camera.

```mermaid
stateDiagram-v2
    [*] --> Lying: mode 0
    [*] --> Dormant: modes 1, 2, 3
    Dormant --> Floating: flag 0x40, mode 1<br/>(box opened)
    Dormant --> Bouncing: flag 0x40, mode 2<br/>(crate broken)
    Dormant --> Lying: flag 0x40, mode 3
    Floating --> Collected: counter reaches 48
    Collected --> Faded: counter 10<br/>fade over 9 frames
    Faded --> [*]: released
    Bouncing --> Collected2: after 5 frames,<br/>player in reach
    Lying --> Collected2: player in reach
    Collected2 --> [*]: released
```

### Collecting an item

`pickupCollect` in `src/main/pickupHandlers.c` collects an item.

1. The quantity is added to the inventory count of the item (`itemCountSet` with the category and the item number).
2. The bit of the item key is set in the pickup bitmap (`bitmapSecondSetBit`), so the item never appears again.
3. A notice is shown in the top-left corner of the screen. For money (category 10) `moneyNotice` builds the amount text with the "G" sign. For other items `itemNotice` builds the name and the count from message texts 20 to 22. Both functions show the text in the notice window and start nothing else, as [Events: Item notices](../scripting/events.md#item-notices) explains.
4. Event 2 goes to the place script with the key of the unit and the item key.
5. Sound 12 plays.

The `runtime` native `setItem(category, item, quantity[, notice])` in `src/main/sbRuntimeNatives.c` adds the quantity to the inventory and, unless argument 4 is 0, shows the same notice and plays sound 12. It sets no pickup bit and posts no event.

## Locators (kind 0x1000)

A **locator** is an invisible area trigger. The place script creates it with the `runtime` native `setLocator` (`scriptMovingActorCreate` in `src/main/slotObjectNatives.c`), which takes 8 to 11 arguments:

| Argument | Meaning |
| --- | --- |
| 1 | The key of the locator |
| 2 | The probe type, 0 to 12 |
| 3 to 5 | The first point (x, y, z in hundredths) |
| 6 to 8 | The second point (x, y, z in hundredths) |
| 9 | A width or scale in hundredths, 1.0 when omitted |
| 10, 11 | Two angles in hundredths of a degree, 0 when omitted |

`locatorCreate` in `src/main/breakablePart.c` turns the request into a unit of kind 0x1000 with no actor. Its position is the first point. The kind block holds a 0x40-byte motion probe record, filled by the probe helpers of `src/main/locatorTrigger.c`: the two points (`locatorRecordSetPoints`), the probe type, flag 0x20, the angle, its sine and cosine and the width. The source names this creator after a "motion actor", but nothing moves.

Each frame `locatorUpdate` makes the record the current probe (`locatorFrameSet`) and returns at once while loop flag 0x800 or slot flag 0x800 is set. Otherwise it walks all characters (kind mask 0x7) and tests each one with `locatorTriggerTest(actor, previousPosition, scale)`, where the scale is 5 for a character of E.S. size. The probe types (lines that are crossed, zones that are entered, areas in front of a character and others) are explained with the probe code on [Field enemies](field-enemies.md). The player counts only while it has control (flag 0x400000) and while the word at +0x158 of its kind block is 0. A character that matches the probe sends event 1 to the place script with its own key and the key of the locator, and the player also gets state bit 0x2.

A locator never releases itself. It reports every frame in which the probe matches, so the place script usually deletes it or sets its flag 0x800 when it has reacted. The setters move the two points of a locator together when a script moves it.

## Script effects (kind 0x4000)

`effectSlotCreate` in `src/main/doorSpawner.c` places a visual effect of the [sef](../libraries/sef.md) library as a unit, so that the `objx` natives can move, turn, scale, colour, advance and pause it. Argument 3 of `setNumber` is the name of an effect file, turned into an effect number by `srsParseEffectFileName`, and argument 4 the key of another unit. When that unit exists, the effect is started on its actor, so the effect follows a character. Otherwise it starts on its own. When the effect cannot be started, the slot is released and the native fails.

The update handler `scriptEffectUpdate` releases the unit as soon as the effect has ended (`sefEffectIsAlive` returns 0), and the release handler `scriptEffectRelease` frees the effect. The setters forward position, rotation and scale to the effect (`sefHandleSetPosition` and its siblings), and the transparency move uses `sefHandleSetAlpha`. The natives `setRGB`, `progress` and `pause` of the `objx` module act only on this kind, as described on [Natives: The objx module](../scripting/natives.md#the-objx-module).

## Save points and service points (kind 0x8000)

`servicePointCreate` in `src/main/playerController.c` creates one of four service points. Argument 3 of `setNumber` is the index (0 to 3) and argument 4 an argument passed on to the screen that the point opens.

| Index | Model key | What the point opens |
| --- | --- | --- |
| 0 | 0x02040189 | The save screen (`saveScreenRun(0)`) |
| 1 | 0x0204018A | The scene list (`sceneListRun`) |
| 2 | 0x0204018B | Nothing. The point reacts to the player but has no action |
| 3 | 0x0204018C | The shop, with argument 4 as the shop number |

1. The unit gets kind 0x8000, flag 0x100 when the player is of E.S. size, and a reach of half the game scale.
2. The kind block gets the index, the argument, the model key from `gSavePointModelIds`, a wait of 75 frames, the game scale and a turning speed.
3. The actor has draw flags 0x24000, a cube of half the game scale and the game scale as scale. Its model is loaded from the model key, and `pickupBindGround` binds it to the ground.

The update handler `terminalUpdate` in `src/main/terminalObject.c` greets the player when it comes into reach (sound 0x19, a spin that slows down from 36 to 6 degrees per frame, an effect every 30 frames) and opens its screen when the action button (CIRCLE) is pressed in reach, while the player has control and the loop flags 0x04000800 are clear. The full description, with the camera and sound changes around the save screen and the shop, is on [The shop screen](shop.md#the-field-object).

## Traps (kind 0x10000)

### Setting a trap

A **trap** is an object that the player puts on the ground. It explodes when struck or shot and stuns the enemies around it, so the player can pass them or attack them with an advantage. The place script runs the trap actions through three `runtime` natives (see [Natives: Input, vibration and traps](../scripting/natives.md#input-vibration-and-traps)).

`setTrap(x, y, z)` calls `trapSetStart` in `src/main/playerSpawner.c` with the point in hundredths:

1. The player's action state at +0x150 of its kind block becomes 7 with a limit of 4. These values drive the player's motion of setting the trap, described on [Field](field.md).
2. The player turns toward the point.
3. `trapCreate` creates the trap with a request that holds the point, a start delay of 10 frames and the ground mesh id of the player (+0x2C). The source names the delay field `kind` and the ground id `ownerModel`.
4. One item of category 0, number 0x38, the trap item, is taken from the inventory.

`trapCreate` in `src/main/trap.c` creates the trap unit:

1. The key comes from `mapUnitNextKey`, so it is 0x10000 or more and never collides with a script key.
2. The unit gets kind 0x10000, a reach (`halfScale0`) of 3.2 times the unit scale of the game loop block, the first-stage handler `trapStageStart` and the start delay.
3. The actor is hidden (draw flags 0xC) and is a flat cylinder of radius 0.5 × unit scale and height 0.15, scaled by the unit scale, with the model of system payload 0x16.
4. `trapBindGround` binds it to the ground mesh of the player with bits 0x102 and class 3.
5. The trap count at +0x170 of the game loop block increases.

### The stages of a trap

A trap moves through three handlers, each of which installs the next.

1. **`trapStageStart`**: counts the start delay down. At 0 it sets flag 0x200000 (the trap can now be struck by the player's action), shows the actor, plays sound 0x12, starts the one-shot effect 0x10064027 and the lasting effect 0x1006402C at the trap, and installs the second stage.
2. **`trapStageFuse`**: each frame probes the ground under the trap (`floorKindMoveAlways` and `UnduCheck`) and keeps the lasting effect on the ground point. When flag 0x20 is set, by a strike (`breakableCountdownStart`) or by `shootTrap`, flag 0x200000 is cleared and the fuse at +0x154 counts down one per frame. At 0 the lasting effect is replaced by the explosion effect 0x10064028, sound 0x13 plays, the pad vibrates (mode 1), the trigger radius becomes four times `gEffectScaleConstant[0]`, the actor is hidden, the timer is set to 300 frames and the final stage is installed.
3. **`trapStageStun`**: each frame the timer counts down. While the trap has not been cut short (flag 0x400000 clear), every character of kinds 2 and 4 with flag 0x20 and without flag 0x2000 that stands within the trigger radius is stunned: `characterStunStart(unit, 0)` starts effect 0x10064029 on it for 300 frames, sets flag 0x2000 and stops its path (`slotArmResetPath`), and event 5 goes to the place script with the key of the stunned unit. At 0 the trap count decreases and the trap is released.

The stun runs in the handler of the stunned unit. Each frame it moves the stun effect with the unit and counts the 300 frames down. At 0 the effect is freed, flag 0x2000 is cleared and the path of the unit resumes (`slotClearResetPath`). The `objx` native `trapEffect(key)` starts the same stun on any character with a duration of 0x7FFFFFFF frames, which never ends by itself.

| Offset | Meaning |
| --- | --- |
| +0x150 | Start delay |
| +0x154 | Fuse (frames after the strike or shot) |
| +0x158 | Timer of the final stage |
| +0x15C | The lasting effect, then the explosion effect |

### Shooting and clearing

`shootTrap()` calls `trapShootAim`: the first trap of the table (`RgDispModelNextByKind(0x10000, 0)`) is the target. The player's action state becomes 3 with a limit of 5, the player turns toward the trap, and the fuse of the trap is set to 15 frames for a player of E.S. size or 10 otherwise. `playerActionEffectStart` starts the shot effect of the leading character between the player and the trap. The effect comes from the two tables of `src/main/rgDispModelRecord.c`, chosen by the player's action mode: mode 3 reads `gKeyedWordTablePrimary`, the other modes `gKeyedWordTableSecondary` (`trapShotTableFind`). The same tables give the strike effect when the player strikes an object.

| Cast id | Mode 3 | Other modes |
| --- | --- | --- |
| 1 | 0x10140001 | 0x10140002 |
| 2 | 0x10145001 | 0x10145002 |
| 3 | 0x10144001 | 0x10144002 |
| 4 | 0x10141001 | 0x10141002 |
| 5 | 0x10142001 | 0x10142002 |
| 6 | 0x10146001 | 0x10146002 |
| 7 | 0x10143001 | 0x10143002 |
| 13 | 0x1014D001 | 0x1014D002 |
| 14 | 0x1014B001 | 0x1014B002 |
| 15 | 0x1014A001 | 0x1014A002 |
| 16 | 0x1014C001 | 0x1014C002 |

Cast ids 8 to 12 and those above 16 have no effect.

`clearTrap()` calls `trapClearAll`, which sets flag 0x100000 on every trap in the final stage. On its next frame such a trap cuts its timer to 30 frames (`sefRunEffectFrames` fast-forwards the explosion effect to match) and sets flag 0x400000, so it stuns nobody more. The field calls `trapClearAll` itself when it resumes after a battle, together with `castCharacterStunsCut`, which cuts every stun of a cast character that has at most 300 frames left down to 2 frames. Enemies stunned before a battle therefore wake up when the player returns, while the endless stuns of `trapEffect` stay.

```mermaid
stateDiagram-v2
    [*] --> Waiting: setTrap<br/>trapCreate (delay 10)
    Waiting --> Armed: delay over<br/>sound 0x12, effects 0x10064027, 0x1006402C
    Armed --> Fuse: strike or shootTrap<br/>flag 0x20
    Fuse --> Exploding: fuse over<br/>effect 0x10064028, sound 0x13
    Exploding --> Exploding: stun kinds 2 and 4 in radius<br/>event 5
    Exploding --> CutShort: clearTrap or battle return<br/>timer 30, flag 0x400000
    Exploding --> [*]: 300 frames over
    CutShort --> [*]: timer over
```

## What units tell the place script

Units report to the place script through the seven event slots of the script (`sbEventMessagePost(kind, first, second)` in `src/main/sbNativeOwners.c`). A script installs a handler per event kind with the native `message`, and every post starts that handler as a new script thread. The slots, the posting and the other senders are described on [Events: Events sent to scripts](../scripting/events.md#events-sent-to-scripts). The unit system posts five of the seven kinds.

| Kind | Sender | When | First word | Second word |
| --- | --- | --- | --- | --- |
| 0 | `breakablePartUpdate`, `breakableObjectUpdate` | The countdown of a breakable (or another target of the player's action) ran out, without flag 0x800 | Key of the unit | 0 |
| 1 | `locatorUpdate` | A character matches the probe of a locator | Key of the character | Key of the locator |
| 2 | `treasureBoxOpen` | A treasure box opens | Key of the box | 0 |
| 2 | `pickupCollect` | An item is collected | Key of the pickup | Item key |
| 5 | `trapStageStun` | A trap stuns a character | Key of the character | 0 |
| 6 | `doorPadEventPost` | The player presses the action button at a door | Smaller key of the two leaves | 0 |

Kind 3 (a battle ended) is posted by the scene code, and kind 4 has no sender.

```mermaid
flowchart LR
    BR["breakables<br/>kinds 0x10, 0x40"] -->|"0: struck"| S["place script<br/>handlers set by message()"]
    LO["locators<br/>kind 0x1000"] -->|"1: probe matched"| S
    BX["treasure boxes<br/>kind 0x200"] -->|"2: opened"| S
    PI["pickups<br/>kind 0x400"] -->|"2: collected"| S
    TR["traps<br/>kind 0x10000"] -->|"5: stun"| S
    DO["doors<br/>kind 0x100"] -->|"6: button"| S
    S -->|"setNumber, objx natives"| U["units"]
```

## The examine list and the markers

Which unit the player can examine, talk to or strike is decided outside the unit files, by the examine list of `src/main/interactTargets.c`. It runs as `interactTargetFrameDriver` in step 8 of the frame and is described on [Events: The interaction target list](../scripting/events.md#the-interaction-target-list). The unit fields it reads are those of this page:

- the kind mask 0x10052 (people, breakables, traps) and flag 0x200000 select the candidates
- `halfScale0` (+0x134) is the reach, `halfScale1` (+0x138) the height band and `unk_13C` (+0x13C) the sector mask, tested with `mapUnitSectorClassify`
- the kinds 0x10, 0x40 and 0x80 block the line of sight unless the candidate has flag 0x400
- kind 2 units with flag 0x04000000 (set by `rgDispModelSetBalloonAnchor`) are talk partners measured at `vectorB0`

The list marks the units in reach with flag 0x01000000 and the chosen one with 0x02000000 (0x08000000 for a talk partner). The effects pass of this page turns the first two into the marker effects 0x1006401F and 0x1006401E (see [Markers, blinking and freeing](#markers-blinking-and-freeing)). The `objx` native `setParam` changes the reach (selector 0), the sector mask (selector 1, which refuses any bit of 0xEEEEEEEE, so only the lowest bit of each sector can be set) and the height band (selector 8).

## Debug labels

`RgDispModelDrawDebugLabels(unit)` in `src/main/rg_dispmodel.c` writes debug text over a unit. It returns when the unit is behind the camera: the dot product of the view direction (+0x30 of the game loop block) and the direction from the camera to the unit, plus the field of view of the camera times 0.15915495 (1 / 2π), must be at least 1. It projects the unit position to the screen (`MMathRotTransPersClip`), divides the screen coordinates by 32 and moves them to the text grid. With bit 0x10000 of the label flags (+0x04 of the game loop block) it prints the key as "%03d", and with bit 0x20000 the state bits as "%08X" one line lower, through `xglFontDebugPrintf`. No direct caller exists in the C source. The debug menus that set the label flags are described on [Debug tools](debug-tools.md).

## The main menu fader

`src/main/skillBoardFade.c` has nothing to do with map units. Its only user is the main menu, `src/main/mainMenu.c` (see [Main menu](main-menu.md)), which uses it to fade the colour of the environment.

| Function | What it does |
| --- | --- |
| `skillBoardFadeIn(object)` | Sets the target of the value at +0x54 of the object to 0x80 (`setSteppedTarget`) |
| `skillBoardFadeOut(object)` | Sets the target to 0 and clears the first word of studio camera 2 (`xglStudioGetCamera2(1)`) |
| `skillBoardFadeUpdate(object)` | Steps the value toward its target (`stepValueTowardTarget`) and sets the environment colour: red and green to value × 0x17 >> 6, blue to value × 0x13 >> 6. At the full value 0x80 this gives (46, 46, 38), a dim warm grey |
| `skillBoardDrawModel(object)` | Steps a second value at +0x58 and calls `skillBgDraw` |

