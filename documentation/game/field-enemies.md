# Field enemies and NPCs

The people who walk around the towns of Xenosaga Episode III and the enemies
that roam the dungeons are driven by one small artificial intelligence. Every
such character owns a **slot**: a block of memory that says how it behaves
(wander inside a territory, walk a route, stand guard, follow someone, hide),
how it moves, which motion it plays, where it looks and what it does when it
sees the player. Once per frame the slot system runs every active slot, and
the scripts of the map change a slot through the natives of the script module
`enepc` ("enemy" and "NPC").

Enemies and townspeople use the same code. A character that belongs to the
display-model kind 4 (the kind of the field enemies, see
[Characters with a slot](#characters-with-a-slot)) gets a sight test and a
hearing test, plays a surprise motion when it notices the player, chases the
player, raises the warning effect around the player and gives up when the
player gets away. Every other character keeps its behaviour and only reacts
through talks and scripted moves. Scripts can also take a character out of
its behaviour at any time to move it, to make it look at something or to play
a motion, and the same natives move the player character when they are given
the key 0.

The objects of a map that own these characters are described in
[Map units](map-units.md). How the characters follow tracks, avoid each other
and slide along walls is described in [Field movement](field-movement.md).
The field loop, the player and the start of a battle are described in
[The field game](field.md). Actors and motions are described in
[Actors](../libraries/actors.md) and [Animation](../libraries/animation.md).

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/main/enepcNatives.c` | The twelve natives of the `enepc` script module and their table `enepcNativeTable`, the registration `enepcRegisterNatives`, the script-control handlers `npcScriptedMoveUpdate` (a character) and `playerScriptedMoveUpdate` (the player), the talk handler `npcTalkUpdate`, the reaction-rule handler `npcReactionRuleUpdate` and a few actor channel helpers |
| `src/main/fieldAiSlots.c` | The slot system itself: the memory layout of the slots (`slotMemoryLayoutInit`), claiming and releasing slots, the per-frame pass `slotRunCallbacks`, the record writer that fills the sections of a slot (`slotRecordOpen`, `slotRecordPutFloat` and the rest), the switches between behaviour and script control, the movement request handlers of section 0, the steering, turning, look-at, motion and sight handlers of sections 1 to 6, and the control block `gFieldAiWork`. The file holds no data stream: "stream" in its identifiers means the record writer |
| `src/main/npcBehaviourSetup.c` | The two setters of a slot's behaviour: `slotSetBehaviour` (behind `enepc.setAlgoType`) and `slotSetBehaviourParams` (behind `enepc.setParams`) with the argument counts `slotBehaviourParamsArgCount` and the defaults `slotBehaviourParamsReset`, plus three motion helpers used by the natives (`actorApplyMotionRequest`, `actorSetMotionTableEntry`, `npcScriptMoveFromSpec`) |
| `src/main/actorMotionLength.c` | Three questions asked of an actor's motion data: the length of a motion (`actorMotionLength`), a blend time derived from it (`actorMotionBlendTime`) and the world position of a joint (`actorJointPosition`) |
| `src/main/walkMesh.c` | Angle helpers (`angleTurnTowardHeading`, `angleStepTowardTarget`), random points (`vectorRandomOffsetXZ`, `walkMeshRandomCentroid`) and two searches over the walkable triangle mesh of the map: the line-of-sight walk `walkMeshSegmentClear` and the hiding-place search `walkMeshFindHidingCentroid` |
| `src/main/locatorTrigger.c` | The tests of the locator triggers that scripts place with `runtime.setLocator` (`locatorTriggerTest` and its record setters), and the 2D geometry helpers that the slot handlers share: segment crossing, distance to a segment, circles, rotated ellipses and boxes |
| `src/main/xzSegmentBox.c` | `XenoActorSetMotion` and `XenoActorIsMotion`, which decode the motion numbers of the field (below 50 the actor's own motions, from 50 the extra set), and the two push tests `xzSegmentRangeTest` (circle) and `xzBoxSegmentPush` (rotated box) used when characters bump into each other |
| `include/main/npcBehaviourSetup.h`, `include/main/actorMotionLength.h`, `include/main/xzSegmentBox.h` | Prototypes of the files above. The structures of the slot system are declared inside the C files |

Code in other files takes part too. The record handlers that run each
behaviour type, the collision between characters and the slide along walls
are in `src/main/slotBehaviours.c`, and the path-following movement is
in `src/main/pathAgent.c` (both on [Field movement](field-movement.md)).
The spawners in `src/main/doorSpawner.c`, `src/main/playerSpawner.c` and
`src/main/breakablePart.c` create the characters and claim their slots (see
[Map units](map-units.md)). `gameInitSceneSubsystems` and
`gameSetupSceneNatives` in `src/main/gameScene.c` prepare the slots and
register the natives, and the frame loop in `src/main/gameLoop.c` runs them.
The player's own movement is in `src/main/playerController.c` (see
[The field game](field.md)).

## Overview

A character on the field is made of three things that live in different
places.

- The **display model** (`RgDispModel`, a map unit) is the object the map and
  the scripts know. Scripts address it by its key, a number they choose when
  they create it. Key 0 is always the player character. See
  [Map units](map-units.md).
- The **actor** (`XenoActor`) is the animated model: position, rotation,
  motions, head target. See [Actors](../libraries/actors.md).
- The **slot** is the behaviour of the character. It holds the parameters,
  the current state of the behaviour, the motion table, the talk settings and
  the route, as records in a buffer of 1280 bytes, and a table of handler
  functions that read those records.

The `enepc` natives connect the three. Each of them takes a model key, finds
the actor of that display model with `rgDispModelGetActorId`, and finds the
slot whose actor is that actor with `slotFindActorBinding`.

```mermaid
flowchart LR
    S["field script<br/>enepc.setAlgoType,<br/>enepc.setParams, ..."] --> N["enepc natives<br/>src/main/enepcNatives.c"]
    N -->|"model key"| M["display model<br/>RgDispModel"]
    M -->|"rgDispModelGetActorId"| A["actor<br/>XenoActor"]
    A -->|"slotFindActorBinding"| B["slot binding<br/>one of 128"]
    B --> R["slot runtime<br/>handler table"]
    B --> U["slot buffer<br/>1280 bytes, ten sections"]
    L["frame loop<br/>slotRunCallbacks"] --> R
    R -->|"reads and rewrites"| U
    R -->|"moves, turns, animates"| A
```

The diagram leaves out the player. The player is not a slot: its data sits
in the control block `gFieldAiWork` (see
[The control block](#the-control-block-gfieldaiwork)), and the natives
handle the key 0 with separate code.

## Characters with a slot

Slots are claimed by the spawners that create characters on the map, never
by the `enepc` natives. `castCharacterCreate` in `src/main/doorSpawner.c` and
one character creator of `src/main/playerSpawner.c` create the actor, claim a
slot with `slotBindingClaimFirst`, write a stand-still movement request
(record 1) into section 0 and the default behaviour record 40 into section
7, and start the slot with `slotSetValueSelector` and
`slotApplyPendingFlags`. A second creator in `src/main/playerSpawner.c`
claims a slot and installs its empty records without starting it. The other
spawners (`src/main/treasureBoxSpawn.c`, `src/main/doorSpawner.c` for its other
objects, `src/main/breakablePart.c`, `src/main/actorChild.c`) claim light
bindings with `slotBindingClaim`. A light binding has no behaviour. It only
gives the moving characters a shape to avoid and to stand on (see
[Bumping into each other](#bumping-into-each-other)).

The display model of a character decides two flags of its slot when a script
gives it a behaviour with `enepc.setAlgoType`.

| Display model property | Slot flag | Effect |
| --- | --- | --- |
| `modelKind` (word `+0x10` of the display model) is 4 | `0x02000000`, otherwise `0x01000000` | Only a slot with `0x02000000` hears the player, reacts to being seen with surprise and chase, and raises the warning. Its behaviours always write the sight record. Such a character also never turns its head toward a look-at point (`npcHeadLookAtPoint`) and, when it pauses, picks at random between the two idle motions |
| `modelFlags` bit `0x100` | `0x04000000` | The character is of E.S. size. The speed under which it counts as walking rather than running is 0.2 instead of 0.06 |

The display-model kind 4 is the kind that `castCharacterCreate` gives to the
objects it creates. Because only these characters chase the player and raise
the warning, kind 4 reads as the field enemy. `castCharacterCreate` also
skips the creation when a save bit named by the request
(`request->sourceId`) is set and a flag of the corresponding script entry agrees,
so an enemy can stay away for good. The flag `0x100` marks a large
character in the whole field code: the spawners give such a character a
radius of 4.5 and a height of 8.0 instead of 0.64 (0.25 in one creator of
`src/main/playerSpawner.c`) and 1.5, and the locator
triggers reach five times farther in front of it. It is read here as the
E.S. (see [E.S. battles](es-battle.md) for the machines themselves).

An enemy and the player only notice each other when both carry the same
value of `0x100`: an enemy on foot ignores the player in an E.S., and an
E.S. enemy ignores the player on foot (see
[Sight and hearing](#sight-and-hearing)).

## The slot table

The slot system lives in one static block, `gSlotMemoryBlock` (address
`0x005A81C0`, 32918 bytes declared, followed by the further work areas of
the same region). `gameInitSceneSubsystems` in `src/main/gameScene.c` calls
`slotMemoryLayoutInit(20)` each time a scene starts, so the field has 20
slots with a behaviour. The function accepts at most 32 (it does nothing for
33 or more).

`slotMemoryLayoutInit(count)` first lets the point-segment system take its
part of the block (`pathAgentSystemInitBuffer`, see
[Field movement](field-movement.md)) and then lays out the rest in this
order.

| Part | Size | Contents |
| --- | --- | --- |
| Binding table | 128 pointers, 512 bytes | `gSlotBindingTable` points here. Entry `i` points to binding record `i` |
| Binding records | 128 records of 16 bytes | `bindingBits`, the actor, the runtime pointer and a 16-bit channel handle |
| Runtime records | `count` records of `0x60` bytes | The handler table of each slot with a behaviour. Bindings from `count` to 127 get no runtime |
| Track areas | `count` areas of `0x900` bytes, 16-byte aligned | One point-segment track of 128 points per slot (`pathAgentAllocate`), its handle goes to the binding's channel handle |
| Player track | `0x900` bytes | The player's point-segment track, handle in `gFieldAiWork.subRecordIndex` |
| Player look and move block | 128 bytes | The player's equivalent of section 8 (`gFieldAiWork` word `+0x20`) |
| Player motion table | 32 bytes | Filled with 0 to 31 (`gFieldAiWork` word `+0x24`) |
| Slot buffers | `count` buffers of 1280 bytes, 16-byte aligned | The ten sections of each slot, see [The ten sections of a slot](#the-ten-sections-of-a-slot) |

For 20 slots the parts after the point-segment area take 78,624 bytes. The
total size from the start of `gSlotMemoryBlock` is stored in
`gFieldAiWork.memorySize`. `auxBufferGet` returns the start of the block to
`src/main/pathAgent.c`.

```
gSlotMemoryBlock (0x005A81C0)
+-------------------------------+
| point-segment system part     |  pathAgentSystemInitBuffer
+-------------------------------+
| binding table   128 x 4       |  gSlotBindingTable
| binding records 128 x 16      |
| runtimes        20 x 0x60     |
+-------------------------------+  (16-byte aligned)
| tracks          20 x 0x900    |  one per slot with a behaviour
| player track         0x900    |
| player look block    128      |
| player motion table  32       |
+-------------------------------+  (16-byte aligned)
| slot buffers    20 x 1280     |  sections 0 to 9 of each slot
+-------------------------------+
```

### Binding records

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x0` | `s32` | `bindingBits` | State and flags, see below. 0 means free |
| `+0x4` | pointer | `actorSlot` (also seen as `channelId` or `actorId`) | The actor of the character. `slotFindActorBinding` compares this word |
| `+0x8` | pointer | `runtime` | The runtime record, 0 for a light binding |
| `+0xC` | `s16` | `channelHandle` | Handle of the point-segment track, or of a stream channel for a light binding, -1 when none |
| `+0xE` | `u16` | `stateFlags` | Bit 1 asks `slotEndSelectorUpdate` to restart the behaviour at the end of the frame |

The bits of `bindingBits`:

| Bits | Meaning |
| --- | --- |
| `0x0000000F` | Run state. 1 = running (`slotApplyPendingFlags`), 2 = held (`slotStateSetReady`, `slotMarkPendingReady`). Only state 1 runs and takes part in the collision of characters |
| `0x0000FF00` | A slot number plus one, written by the follow behaviour (`behaviourWriteOrbitStep`). The collision test ignores the slot it names, so a follower does not push its leader |
| `0x00010000` | Hidden. Set by `slotMarkPending` and cleared by `slotReclaimObstacle` (both called by `src/main/mapUnitHelpers.c`). A hidden slot takes no part in collisions or scans |
| `0x00100000` | The talk handler or the reaction-rule handler is installed |
| `0x00200000` | The reset handler `slotRecordClearVector` is installed (`slotArmResetPath`) |
| `0x00400000` | The character is under script control and follows `enepc.move` and `enepc.lookat` (`slotBeginScriptControl`) |
| `0x01000000` | Behaviour given to a character that is not of kind 4 |
| `0x02000000` | Behaviour given to a character of kind 4: sight, hearing, chase |
| `0x04000000` | E.S.-sized character |
| `0x10000000` | The binding has a behaviour (claimed with `slotBindingClaimFirst`) |
| `0x20000000` | Light binding with a stream channel instead of a track (claimed with `slotBindingClaim`, which writes `0x30000000`) |
| `0x40000000` | Set by the record writers while the character moves on its own. Such a slot takes part in the push between characters |
| `0x80000000` | Set with `0x40000000` by the follow behaviour, see the counter in bits `0xFF00` |

### Claiming and releasing

- `slotBindingClaimFirst(actor)` searches the bindings below the slot count
  for a free one, resets its track, marks it `0x10000000`, stores the actor,
  clears its runtime (`slotStateReset`) and its sections
  (`slotSectionRecordsReset`), and returns its index, or -1 when all 20 are in
  use.
- `slotBindingClaim(actor)` searches from the slot count up to 127 first and
  then from 0, marks the binding `0x30000000` and clears its sections. Its
  channel is claimed later by `slotApplyPendingFlags` with
  `obstacleClaim(actor, 0x3260)`.
- `slotReleaseBinding(index)` gives the channel back (light binding) or
  resets the track (slot with behaviour) and sets `bindingBits` to 0. The
  display models call it when they are released (`src/main/rg_dispmodel.c`)
  and so does `src/main/breakablePart.c`.
- `slotFlagsNotify(index)` keeps only `0x10000000` and resets the track, the
  runtime and the sections, which wipes a behaviour without freeing the slot.

`slotSectionRecordsReset` clears the record number and the done flag of every
section from 1 to 9, writes the identity table 0 to 31 into the motion table
of section 2, and clears the selector and the hit word of the runtime.
`slotStateReset` clears the installed handlers.

### The runtime record

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `s32` | buffer size | 1280 |
| `+0x04` | pointer | buffer start | Start of the slot buffer |
| `+0x08` | pointer | table value 0 | Base of the sections. `SLOT_TABLE_VALUE(runtime, 0)` reads it, and every section address is this value plus the section offset |
| `+0x0C` | function | `callback` | Override handler. When it is set it runs alone, see [The frame](#the-frame) |
| `+0x10` | function | primary handler | Handler of the movement request in section 0 |
| `+0x14` | pointer | primary argument | The section 0 record |
| `+0x18` | 8 pairs | `savedValues` | Handler function and record of sections 1 to 6 (pairs 0 to 5) and of the behaviour in section 7 (pair 7). Pair 6 stays empty |
| `+0x58` | `s32` | `valueSelector` | Always 0 in practice. It selects the table value at `+0x08` |
| `+0x5C` | `s32` | hit word | Slot number plus one of the last character this one bumped into, 1000 for the player. The steering handlers read it and clear it each frame |

## The control block gFieldAiWork

`gFieldAiWork` (address `0x005A8180`) is the global block of the slot
system. Several other names of the source are labels of words inside it, and
the word after its end is the warning counter.

| Offset | Address | Field (other label) | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `0x005A8180` | `memoryBase` | Start of the slot layout |
| `+0x04` | `0x005A8184` | `currentRecord` (`gFieldAiCurrentRecord`) | The record of the handler that runs now. `fieldAiCurrentRecordGet` returns it |
| `+0x08` | `0x005A8188` | `memorySize` | Size of the layout |
| `+0x0C` | `0x005A818C` | `slotCount` | Number of slots with a behaviour, 20 on the field |
| `+0x10` | `0x005A8190` | `cursor` | Write position inside the open section |
| `+0x14` | `0x005A8194` | `sectionBuffer` | Start of the open section |
| `+0x18` | `0x005A8198` | `playerActor` (`gFieldAiPlayerActor`) | The player's actor. `playerActorGet` returns it |
| `+0x1C` | `0x005A819C` | `channelHandle` | The player's channel handle |
| `+0x1E` | `0x005A819E` | `subRecordIndex` | The player's track handle |
| `+0x20` | `0x005A81A0` | (`gFieldAiPlayerLookBlock`) | The player's look and move block (128 bytes). `playerLookBlockGet` returns it |
| `+0x24` | `0x005A81A4` | `playerMotionTable` (`gFieldAiPlayerMotionTable`) | The player's motion table (32 bytes). `playerMotionTableGet` returns it |
| `+0x28` | `0x005A81A8` | `frameRequests` | Requests for this frame: bit 1 = claim the player's channel again, bit 2 = an enemy is chasing. Cleared every frame |
| `+0x2C` | `0x005A81AC` | `workBlock` (`gFieldAiWorkBlock`) | The work block in the scratchpad, `0x70003F10`. `fieldAiWorkBlockGet` returns it |
| `+0x30` | `0x005A81B0` | `lastMover` (`gFieldAiLastMover`) | Index of the slot whose collision test ran last (`lastMoverSet`) |
| `+0x34` | `0x005A81B4` | `flags` (`gFieldAiFlags`) | Bit 1 = a talk is running, bit 2 = the player is under script control, bit 8 = the warning is on |
| `+0x38` | `0x005A81B8` | `gWarningOffFrames` | The warning counter, see [The warning](#the-warning) |

`gameSetupSceneNatives` creates the player and passes its actor to
`fieldAiSetPlayerActor`, which stores it at `+0x18` and asks for a channel. The
player therefore always is the target that the enemies look for. Inside the
slot records the number 1000 stands for the player wherever a slot number is
expected, and the natives turn the model key 0 into 1000.

`fieldAiTalkRunning` returns bit 1 of `flags34`, `fieldAiWarningOn` bit 8.
`warningEffectUpdate` in `src/main/gameLoop.c` watches bit 8. While it
is set it keeps the effect `0x10064024` alive and releases it when the bit
clears.

## The ten sections of a slot

The 1280-byte buffer of a slot is cut into ten sections. The sizes come from
the table `gSectionOffsetBytes` (address `0x003EC1E0`):
`{64, 80, 64, 64, 64, 64, 64, 112, 64, 0}`. `accumulateTableBytes(n)` adds
the first `n` sizes, so section `n` starts at that sum, and
`slotSectionGet(slot, 0, n)` returns the address of section `n` of a slot.

| Section | Offset | Size | Record kinds | Contents |
| --- | --- | --- | --- | --- |
| 0 | `0x000` | 64 | 1 to 9 | The movement request (stand, walk to a point, chase, follow, circle around) |
| 1 | `0x040` | 80 | 22 to 28 | The steering, which changes the position each frame |
| 2 | `0x090` | 64 | 19 to 21 | The motion choice. Bytes 24 to 55 are the motion table |
| 3 | `0x0D0` | 64 | 13 to 17 | The turning of the body |
| 4 | `0x110` | 64 | 11, 12 | The head target |
| 5 | `0x150` | 64 | 18 | Sight and hearing |
| 6 | `0x190` | 64 | 29 | The reaction rules written by `enepc.setParams` kinds 11 and 12 |
| 7 | `0x1D0` | 112 | 30 to 40 | The behaviour type and all its parameters |
| 8 | `0x240` | 64 | none | The talk settings and the scripted look and move |
| 9 | `0x280` | 640 | none | The route points |

Sections 0 to 7 each start with a 16-byte record header. The handler of the
section is chosen from the record number in that header, and the done flag
in the header is how a handler tells the behaviour that its work is finished.

| Offset | Type | Meaning |
| --- | --- | --- |
| `+0x04` | `s32` | Cleared by the writer |
| `+0x0C` | `u16` | Record number (the "kind" of the record) |
| `+0x0E` | `u16` | Done flag. 0 while the work runs, 1 when it is finished (a walk arrived, a motion played to the end, the player was seen) |
| `+0x10` | ... | The body of the record |

```
slot buffer (1280 bytes)
0x000 +----------------------+  section 0  movement request   (1-9)
0x040 +----------------------+  section 1  steering           (22-28)
0x090 +----------------------+  section 2  motion choice      (19-21)
      |   +0x18 motion table |             32 bytes, 0..31 at reset
0x0D0 +----------------------+  section 3  turning            (13-17)
0x110 +----------------------+  section 4  head target        (11-12)
0x150 +----------------------+  section 5  sight and hearing  (18)
0x190 +----------------------+  section 6  reaction rules     (29)
0x1D0 +----------------------+  section 7  behaviour          (30-40)
0x240 +----------------------+  section 8  talk, script moves
0x280 +----------------------+  section 9  route points
0x500 +----------------------+
```

### Writing records

The behaviours never write fields one by one. They rewrite whole sections
with a small writer that keeps its position in `gFieldAiWork`.

| Function | Effect |
| --- | --- |
| `slotRecordOpenSection(binding, 0, n)` | Opens section `n` of a slot and sets the cursor to 0 |
| `slotRecordOpen(slot, 0, n, kind)`, `slotRecordOpenAt(...)` | Open section `n` and write a record header with the record number `kind` (the two functions are identical) |
| `slotRecordAppendHeader(header)` | Copies a 16-byte header at the cursor |
| `slotRecordPutByte`, `slotRecordPutHalfword`, `slotRecordPutWord`, `slotRecordPutFloat` | Write one value and advance the cursor |
| `slotRecordAppendSubBlock(data)` | Copies 16 bytes (a vector) when `data` is not 0, and advances the cursor by 16 in every case |
| `slotRecordFlushNoop` | Does nothing. The writers call it after each record |

A record with the number 0 has no handler, so writing an empty header is how
a behaviour switches a section off.

When the records are written, `slotSetValueSelector(slot, 0)` makes them
active: it clears the handler pairs (`slotSavedValuesClear`), installs the
handler of section 0 (`slotSelectMovementRequest`) and the handlers of sections
1 to 7 (`slotBuildSectionHandlers` in `src/main/slotBehaviours.c`).
`slotSelectMovementRequest` also clears the done flag of section 0. The
behaviours rewrite their sections while the slot runs and set bit 1 of the
binding's `stateFlags`. At the end of the frame `slotEndSelectorUpdate` sees
that bit and calls `slotSetValueSelector` and `slotApplyPendingFlags` again,
so the new records take effect on the next frame.

### Section 7: the behaviour parameters

Section 7 holds the behaviour number and every parameter that
`enepc.setAlgoType` and `enepc.setParams` give. `slotSetBehaviour`
writes its head, `slotBehaviourParamsReset` writes the defaults, and the
behaviour handlers read it (as `BehaviourRecord` in
`src/main/slotBehaviours.c`, as `BehaviourParams` in
`src/main/npcBehaviourSetup.c`).

| Offset | Type | Field | Default | Set by | Meaning |
| --- | --- | --- | --- | --- | --- |
| `+0x0C` | `u16` | record number | | `setAlgoType` | Behaviour number 30 to 40 |
| `+0x0E` | `u16` | `state` | 0 | | State of the behaviour's state machine |
| `+0x10` | `Vector4` | home | actor position | `setAlgoType` | Where the character stood when it got the behaviour. The centre of its territory and the point it returns to |
| `+0x20` | `f32` | home facing | actor rotation y | `setAlgoType` | The direction it turns back to at home |
| `+0x24` | `f32` | territory radius | | `setAlgoType` third argument / 100 | Radius of the area the character never leaves, also the wander radius, the follow distance and the scan radius |
| `+0x28` | `f32` | `extentX` | 6.0 | `setParams` 2, first value / 100 | No handler reads it |
| `+0x2C` | `f32` | give-up distance | 10.0 | `setParams` 2, second value / 100 | A chase ends when the player is farther away than this (3D distance) |
| `+0x30` | `f32` | walk speed | 0.02 | `setParams` 2, third value / 100 / 30 | Step per frame when the character walks |
| `+0x34` | `f32` | run speed | 0.11 | `setParams` 2, fourth value / 100 / 30 | Step per frame when it chases or hurries |
| `+0x38` | `f32` | sight half-angle | 0.7853982 (45 degrees) | `setParams` 3, first value | Given as the full opening in degrees, stored as half of it in radians |
| `+0x3C` | `f32` | sight distance | 5.0 | `setParams` 3, second value / 100 | |
| `+0x40` | `f32` | hearing value | 8.0 | `setParams` 3, third value / 100 | Compared with a squared distance, see [Sight and hearing](#sight-and-hearing) |
| `+0x44` | `s16` | first pause | 30 | `setParams` 4, first value (-1 when not given) | Frames of the standing motion 0 in a pause, -1 for its whole length |
| `+0x46` | `s16` | legs per pause | 2 | `setParams` 4, second value | How many walks come before a pause |
| `+0x48` | `s16` | second pause | 100 | `setParams` 4, third value (-1 when not given) | Frames of the other pause, see [Pauses](#pauses-and-the-two-idle-motions) |
| `+0x4C` | `s16` | step counter | | | Walks since the last pause |
| `+0x50` | 16 bytes | kind data | `+0x50` = -1 | `setParams` 5 to 10 | Depends on the behaviour, see below |
| `+0x60` | `f32` or `s16` | kind data | | `setParams` 9, 10 | |
| `+0x64` | `s32` or `f32` | kind data | | `setParams` 9, 10 | |
| `+0x04` | `s32` | variant | 0 or 1 | `setAlgoType` | 1 for the types 2, 5 and 9, see [The behaviour types](#the-behaviour-types) |

The kind data at `+0x50`:

| Offset | `setParams` kind | Meaning |
| --- | --- | --- |
| `+0x50` (`s16`) | 5, 6 | Number of route points: the highest point number given so far. -1 after `setAlgoType` |
| `+0x50`, `+0x54` (`f32`) | 8 | Two distances given / 100. The follow behaviour reads them as a pair of radii of the circle around its leader |
| `+0x58` (`s32`) | 8 | Slot number of the leader, 1000 for the player |
| `+0x50` to `+0x60` | 9 | The ellipse (centre x and z, radius, ratio of the two radii, turn angle) |
| `+0x64` (`s32`) | 9 | Direction of travel round the ellipse: 0 adds 0.1 radian per step, any other value subtracts it |
| `+0x5C`, `+0x5E`, `+0x60` (`s16`), `+0x64` (`f32`) | 10 | Two values / 10, one value as given and one value / 100. The follow behaviour of type 9 copies them into its circling request (section 0 record 8 or 9) |

### Section 2: the motion table

Bytes 24 to 55 of section 2 are the **motion table** of the character: 32
bytes that map a role to a motion number of the actor. `slotSectionRecordsReset`
fills them with 0 to 31, so by default role `n` plays motion `n`. The code
gives these roles to the first entries.

| Entry | Role |
| --- | --- |
| 0 | Standing. Also the first pause motion |
| 1 | Walking |
| 2 | Running |
| 3 | The surprise when an enemy notices the player |
| 4 | The second pause motion of an enemy |

`enepc.defaultMotion(key, entry, motion)` changes one entry. The player has
its own table of the same form, the 32 bytes at `gFieldAiWork` `+0x24`.

### Section 8: talk settings and scripted moves

Section 8 has no handler of its own. Three users read it: the talk handler,
the script-control handler and the natives that fill it.

| Offset | Type | Meaning |
| --- | --- | --- |
| `+0x00` | `u16` | Talk flags, written by `enepc.talkAlgoType`. See [Talks](#talks) |
| `+0x02` | `s16` | Talk partner, 1000 for the player (written by `talkStart`), otherwise the slot whose talk handler was started by the slot scanner of type 13 |
| `+0x04` | `u16` | One-shot phase of the talk |
| `+0x06` | `s16` | Countdown of the talk motion, -1 when stopped |
| `+0x08` | `u16` | Scripted move flags, see [Scripted control](#scripted-control) |
| `+0x0A` | `s16` | Look-at target: slot number, 1000 for the player, -1 for none |
| `+0x0C` | `u16` | Number of frames of the scripted move |
| `+0x0E` | `u16` | Frames already done |
| `+0x10` | `Vector4` | Look-at offset (x, y, z / 100) |
| `+0x20` | `Vector4` | Target of the scripted move (x, y, z / 100) |

The player's block at `gFieldAiWork` `+0x20` has the same layout.

### Section 9: the route points

Section 9 (640 bytes) holds the points that `enepc.setParams` kinds 5, 6 and
7 write. Kind 5 stores plain points of 16 bytes (up to 40). Kinds 6 and 7
store pairs of 32 bytes (up to 20): a point, the frames and the motion of a
pose at that point, and an angle. Point numbers start at 1. See
[Routes](#routes-types-4-5-and-7).

## The frame

The frame loop of the field (`src/main/gameLoop.c`) calls `slotRunCallbacks`
once per frame, after the script threads (`sbRunThreads`) and the map flags
(`elevatorStepAll`) and before the display models and the actors
(`mapUnitUpdateAll`, `XenoActorDoit`). The time it takes is measured
under the profile label `"AI"` (`gProfileLabelAi`), which names the whole
system.

`slotRunCallbacks` does the following.

1. `fieldAiFrameUpdate` claims the player's channel again when bit
   `0x1` of `frameRequests` is set, copies bit `0x2` of `frameRequests` (an enemy
   chased this frame) into bit `0x8` of `flags34`, counts the warning counter
   down by one when it is not 0, and clears `frameRequests` and `gFieldAiLastMover`.
2. `fieldAiBindWorkBlock` sets `gSysHandle` from the player's map record
   (`sysHandleSetOrCreate`), advances all point-segment tracks
   (`pathAgentsTick`), stores the player's actor in the work block and
   prepares its collision object with the probe flags 2051 (`0x803`).
3. For every binding below the slot count that has `0x10000000`, has not
   `0x20000000` and is in run state 1:
   - `slotCacheFill` copies the slot's addresses into the work block,
   - when the runtime has an override handler, that handler runs alone,
   - otherwise the handler of section 0 runs, then the handlers of sections
     1 to 6, then the behaviour of section 7. Before each call the handler's
     record is stored in `gFieldAiWork` `+0x04`, where `fieldAiCurrentRecordGet`
     finds it.
4. For every binding with `0x10000000`, `slotEndSelectorUpdate` installs the
   rewritten records (see [Writing records](#writing-records)).
5. `fieldAiPlayerScriptedMove` runs the player's scripted move
   (`playerScriptedMoveUpdate`) while the player is under script control.

```mermaid
flowchart TD
    A["slotRunCallbacks"] --> B["fieldAiFrameUpdate<br/>warning bit, counter, channel"]
    B --> C["fieldAiBindWorkBlock<br/>player actor, pathAgentsTick"]
    C --> D{"next slot below 20:<br/>0x10000000, not 0x20000000,<br/>run state 1?"}
    D -->|no more| H["slotEndSelectorUpdate<br/>for every slot"]
    D -->|yes| E["slotCacheFill"]
    E --> F{"override handler<br/>installed?"}
    F -->|yes| G1["talk, script control,<br/>reaction rule or reset"]
    F -->|no| G2["section 0 request,<br/>sections 1 to 6,<br/>section 7 behaviour"]
    G1 --> D
    G2 --> D
    H --> I["fieldAiPlayerScriptedMove<br/>player under script control"]
```

The order inside one slot matters. The movement request and the steering
move the character first, the motion and the turning follow the new speed,
the sight test sees the new position, and the behaviour decides last and
rewrites the sections for the next frame.

### The work block

All handlers work on one block in the scratchpad, at `0x70003F10`
(`gFieldAiWork.workBlock`). `slotCacheFill` refills it for each slot.
The handlers are written without arguments and read everything from here
through `fieldAiWorkBlockGet`.

| Offset | Meaning |
| --- | --- |
| `+0x00` | The step of this frame |
| `+0x10` | The position before the step |
| `+0x20` | Direction and distance values of the running handler |
| `+0x30` | The step the handler wants, corrected by the slide along other characters |
| `+0x50`, `+0x54` | Speed and its threshold, or other values of the handler |
| `+0x58` | Turn rate |
| `+0x60` | 0.1, set by `slotCacheFill` |
| `+0x7C` | Section 0 of the slot |
| `+0x80` | Section 7 |
| `+0x88` | The record of the running handler |
| `+0x90` | The steering record (section 1) |
| `+0x98` | Section 2 |
| `+0x9C` | The player's actor |
| `+0xA0` | The slot's actor |
| `+0xA4` | The track record of the slot (`pathAgentSteerOutput`) |
| `+0xA8` | The binding |
| `+0xAC` | The runtime |
| `+0xB0` | The slot number |
| `+0xB4` | Section 9 |
| `+0xB8` | Section 8 |
| `+0xC0` | A collision object prepared each frame by `fieldAiBindWorkBlock` (probe flags 2051) |

`slotCacheFill` also sets the float at `+0x30` of section 0 to -1000.0, the
value the ground probe `UnduCheck` returns for "no ground found". The
steering handlers store the ground height they find in that float.

## The enepc natives

Field scripts reach the slot system through the script module `"enepc"`.
`enepcRegisterNatives` adds the table `enepcNativeTable` (address
`0x003EC1F0`, twelve entries and an empty end marker) under that module name
with `sbNativeOwnerAdd`. `gameSetupSceneNatives` in `src/main/gameScene.c`
calls it each time a field scene is set up, together with the other script
modules of the field. How native tables are looked up and how a native reads
its arguments is described in [Script natives](../scripting/natives.md).

| Name | Function | Arguments | Effect |
| --- | --- | --- | --- |
| `setAlgoType` | `enepcSetAlgoType` | key, type, radius | Gives the character a behaviour type and a territory, see [The behaviour types](#the-behaviour-types) |
| `setParams` | `enepcSetParams` | key, kind, values | Sets one group of behaviour parameters, see [Behaviour parameters](#behaviour-parameters) |
| `talkAlgoType` | `enepcTalkAlgoType` | key, flags | Chooses how the character behaves while it is talked to |
| `talkStart` | `enepcTalkStart` | key | Starts a talk with the player |
| `talkEnd` | `enepcTalkEnd` | key | Ends it |
| `pause` | `enepcPause` | key | Takes the character (or the player, key 0) out of its behaviour and under script control |
| `action` | `enepcAction` | key | Gives it back to its behaviour |
| `motion` | `enepcMotion` | key, motion, speed, start, end, blend | Plays a motion |
| `ExMotion` | `enepcExMotion` | key, resource | Gives the actor a set of extra motions |
| `defaultMotion` | `enepcDefaultMotion` | key, entry, motion | Changes one entry of the motion table |
| `lookat` | `enepcLookAt` | key, target, x, y, z | Makes the head follow a point or a character |
| `move` | `enepcMove` | key, x, y, z, frames, turn, way, gait | Moves the character to a point in a number of frames |

All of them follow the same pattern. They check the number of arguments
first and, when it is wrong, send the jump request 2 to the calling thread
(`sbSlotJumpRequest(vm, 2)`) and return 0. The first argument is the key of a
display model. The native looks up the actor of that model with
`rgDispModelGetActorId` and the slot of that actor with
`slotFindActorBinding`. When the model has no actor the native does nothing
and returns 1, so a script can talk to a character that is not on the map at
the moment. When the actor has no slot, most natives fail with the jump
request 2. `motion`, `lookat`, `move`, `ExMotion` and `defaultMotion`
accept the key 0 and then work on the player's data in `gFieldAiWork`
instead of a slot. Coordinates are given in hundredths (centimetres in the
scale of the map) and divided by 100.

### setAlgoType

`enepcSetAlgoType(key, type, radius)` needs three arguments. It reads two
properties of the display model and passes them as a mode to
`slotSetBehaviour(slot, type, radius, mode)`: bit 1 when `modelKind` is
4, bit 2 when `modelFlags` has `0x100`. When `slotSetBehaviour`
reports success, the native installs the records with
`slotSetValueSelector(slot, 0)` and starts the slot with
`slotApplyPendingFlags`.

`slotSetBehaviour` in `src/main/npcBehaviourSetup.c` does the real work.

1. It clears the installed handlers of the slot (`slotStateReset`) and the
   records of sections 1 to 9 (`slotSectionRecordsReset`), which also puts
   the motion table back to 0 to 31.
2. It sets `0x02000000` on the binding when mode bit 1 is set, otherwise
   `0x01000000`, and `0x04000000` when mode bit 2 is set. The bits are only
   added, never removed.
3. It turns the type into a behaviour number (table in
   [The behaviour types](#the-behaviour-types)). Type 0 returns 1 at this
   point, so `setAlgoType(key, 0, 0)` leaves the character without any
   behaviour: it stands still. Types above 14 return 0 and make the native
   fail.
4. It writes section 0 as a stand-still request (record 1) and section 7 as
   the behaviour record: the actor's position (word `+0x20` of the actor) as
   home, the actor's rotation y (word `+0x54`) as home facing and
   `radius * 0.01` as the territory radius.
5. It resets the parameters to their defaults with
   `slotBehaviourParamsReset`, sets the route count at `+0x50` to -1 and
   writes the variant flag (1 for types 2, 5 and 9) to `+0x04`.
6. It clears the reaction rules of section 6 (the action at `+0x14` and the
   entry counts at `+0x31` and `+0x32`) and sets bit 1 of the binding's
   `stateFlags`.

Because the motion table is reset, a script calls `defaultMotion` after
`setAlgoType`, never before. Type 14 is a special case. The switch gives it
the behaviour 40, the default that the spawners install, but does not mark
a record to be written, so the function writes nothing after the reset and
returns 0. The native then fails with the jump request 2 and the character
is left without behaviour.

### setParams

`enepcSetParams(key, kind, ...)` needs at least two arguments. It asks
`slotBehaviourParamsArgCount(0, kind)` how many arguments the kind needs and fails
when the count differs.

| Kinds | Arguments in total |
| --- | --- |
| 1, 11, 12 | 4 |
| 3, 4, 8 | 5 |
| 2, 5, 6, 7, 10 | 6 |
| 9 | 8 |

It copies the values and their type tags (a tag of 0 means the argument was
left out) into two arrays and calls `slotSetBehaviourParams(slot, kind, values,
tags)`. The kinds are listed in
[Behaviour parameters](#behaviour-parameters). Kind 1 is accepted but writes
nothing.

### talkAlgoType, talkStart and talkEnd

`enepcTalkAlgoType(key, flags)` stores the flags in the first halfword of
section 8 through `npcSetTalkFlags`. The name of that helper hides
what it does: it writes the talk flags of a slot.

`enepcTalkStart(key)` arms the talk handler of the character
(`slotArmTalkHandler`) and calls `rgDispModelSetTurnToward(1, key)`,
which sets the flag `0x800` of the game loop, turns the player's actor to face
the character (`MMathCalcDir` from the player to the character) and starts a
countdown of 300 frames on the player's display model.
`enepcTalkEnd(key)` disarms it (`slotDisarmTalkHandler`) and calls
`rgDispModelSetTurnToward(0, key)`, which clears the flag `0x800` again. See
[Talks](#talks).

### pause and action

`enepcPause(key)` with a key other than 0 calls `slotBeginScriptControl`:
the override handler of the slot becomes `npcScriptedMoveUpdate`, the binding gets
`0x00400000`, the scripted move flags and target of section 8 are cleared
the first time (the talk phase at `+0x04` and the flags at `+0x08` of section
8), and `xenoActorActivateChannel` prepares the actor. From then
on the behaviour no longer runs and the character only does what `move` and
`lookat` tell it.

With the key 0 the native pauses the player. `playerScriptControlBegin` sets
bit 2 of `flags34` and releases the player's channel, and the player's
display model gets the flag `0x80000`. When the player's display model has
the flag `0x100` (the player is in an E.S.), the half word at `+0x08` of the
player's look and move block also gets `0x100`.

`enepcAction(key)` undoes it. For a character it calls
`slotEndScriptControl` (override handler cleared, `0x00400000` cleared, the
actor's reset flags cleared by `xenoActorClearResetFlags`, which also sets
the channel value 10) and clears bit `0x10000` of the display model's word
`+0x08`. For the key 0 it clears `0x10000` and `0x80000` of the player's
display model, clears bit 2 of the player actor's `resetFlags`, puts its
motion back to frame 0 at rate 1.0 and calls `playerScriptControlEnd`, which
clears bit 2 of `flags34`, resets the player's track and claims a new
channel with `obstacleClaim(player, 0x3260)`.

### motion, ExMotion and defaultMotion

`enepcMotion(key, motion, speed, start, end, blend)` needs six arguments.
The speed defaults to 100 (per cent) and the start and end frames to "not
given". Given frames are stored plus one, so 0 can mean "not given". The
native calls `actorApplyMotionRequest` with the actor and its motion table
(the player's table for key 0) and then clears the bit `0x20` of the scripted
move flags in section 8, so that a running scripted move stops choosing the
walking motions by itself.

`actorApplyMotionRequest(actor, table, record)` does the following.

1. When the sixth argument is not 0, the blend time is the length of the
   motion (`actorMotionLength`), at most 10 frames. Otherwise it is 0 and
   the motion starts at once.
2. A motion number of 50 or more is played directly from the extra set. A
   lower number is looked up in the motion table first. `XenoActorSetMotion`
   starts it.
3. The play rate (actor `+0x574`) becomes `speed * 0.01`.
4. A start frame sets the play position (`tiMRStateSetPosition` and the
   cached frame at `+0x4F0`) and is kept at `+0x580`. An end frame is kept at
   `+0x584`.
5. Bit 1 of the actor's `resetFlags` is cleared. Bit 2 is cleared when the
   sixth argument is not 0 and set when it is 0.

`enepcExMotion(key, resource)` finds a loaded resource block by its tag
(`poolBlockFindByTag(0, 0, resource, -1)`), locates its payload
(`xcLocatePayload`) and stores the address of its first section in word
`+0x518` of the actor (`0` when the section is empty). That word is the
second motion table of the actor: every motion number from 50 up refers to
it. See [Motions](#motions).

`enepcDefaultMotion(key, entry, motion)` calls
`actorSetMotionTableEntry`, which writes `motion` into entry `entry` of
the motion table (entries 0 to 31, larger ones are ignored). When the actor
is playing the old motion of that entry right now, it switches to the new one
at once with no blend.

### lookat and move

`enepcLookAt(key, target, x, y, z)` needs five arguments. It builds a spec
of kind 0 for `npcScriptMoveFromSpec`, which sets bit 1 of the scripted
move flags in section 8 (or in the player's block for key 0) and stores the
target and an offset.

| Target argument | Stored target | Point looked at |
| --- | --- | --- |
| left out | -1 | The offset itself, as a position in the map |
| 0 | 1000 | The player's head (its position plus its height) plus the offset |
| another key | the slot of that model | That character's head plus the offset |

`enepcMove(key, x, y, z, frames, turn, way, gait)` needs eight arguments.
Missing coordinates are taken from the current position of the actor, so a
script can move a character along one axis only. It builds a spec of kind 1:
the target point goes to section 8 `+0x20`, the frame count to `+0x0C`, the
frames done to 0, and the flags are rebuilt from the last three arguments.
Because the flags are rebuilt, a `move` ends a `lookat`.

| Argument | Value | Flag | Effect in `npcScriptedMoveUpdate` |
| --- | --- | --- | --- |
| `turn` | 1 | `0x10` | The body turns toward the direction of the step, at most 0.23 radian a frame |
| `way` | 0 | `0x02` | Straight line, in equal steps, with the ground height from the collision mesh (`UnduCheck`) |
| `way` | 1 | `0x04` | Along a point-segment path to the target (`pathAgentSetGoal` with the mode `0x10000011` and scale 0.2), the track's length cut into equal steps |
| `way` | 2 | `0x08` | Straight line without any ground test, the position is moved directly |
| `gait` | 1 | `0x20` | Choose the motion from the step length: the standing entry 0 of the motion table (step at most 0.002), the walking entry 1 (at most 0.06, or 0.2 for an E.S.) or the running entry 2 |
| `gait` | 2 | `0x60` | As 1, but never run |
| `gait` | 3 | `0xA0` | As 1, but always run once moving |

`npcScriptedMoveUpdate` reads these entries as the bytes 24, 25 and 26 of
section 2, which are the first three bytes of the motion table. For the
player, `playerScriptedMoveUpdate` reads the bytes 0, 1 and 2 of the
player's motion table.

## Scripted control

`npcScriptedMoveUpdate` is the override handler that runs a paused character. It
reads the scripted move flags in section 8 each frame.

1. With flag 1 it computes the look-at point (the stored offset alone, the
   player's head plus the offset, or the head of the slot plus the offset)
   and passes it to `XenoActorSetFocusTarget`, unless the character is a
   kind 4 character (`0x02000000`).
2. With flag 2, 4 or 8 and frames left, it moves the character one step. The
   step is the remaining distance divided by the frames left, and the last
   frame lands exactly on the target. It counts the frames done.
3. With none of them it keeps the character on the ground (`UnduCheck` at
   the current position).
4. With flag `0x20` it picks the standing, walking or running motion from the
   step length (blend 10 frames) and sets or clears the moving flag
   `0x10000` of the display model. On arrival it clears `0x20` so that a
   motion set afterwards is kept.
5. With flag `0x10` and a step taken, it turns the body toward the step.

`playerScriptedMoveUpdate` is the same handler for the player. It is run by
`fieldAiPlayerScriptedMove` at the end of the frame while bit 2 of
`flags34` is set, reads the player's look and move block and the player's
motion table, and has no slot target in its look-at part.

```mermaid
stateDiagram-v2
    [*] --> Behaviour
    Behaviour --> Script: "enepc.pause(key)<br/>slotBeginScriptControl"
    Script --> Script: "enepc.move / enepc.lookat<br/>rewrite section 8"
    Script --> Behaviour: "enepc.action(key)<br/>slotEndScriptControl"
    Behaviour --> Talk: "enepc.talkStart(key)"
    Talk --> Behaviour: "enepc.talkEnd(key)"
    Behaviour: behaviour of section 7<br/>and handlers of sections 0 to 6
    Script: override handler npcScriptedMoveUpdate<br/>bit 0x00400000
    Talk: override handler npcTalkUpdate<br/>bit 0x00100000
```

A script pauses a character, moves it with `move`, waits the number of frames
it gave, plays a motion with `motion`, and gives the character back with
`action`. The behaviour then continues from the state it was in, because
pausing leaves the sections 0 to 7 untouched. The behaviours that walk to a
point or along a route therefore walk back to where they were going.

## The behaviour types

The second argument of `enepc.setAlgoType` chooses one of thirteen
behaviours. They are built from eleven behaviour programs (the behaviour
numbers 30 to 40), whose states are followed step by step on
[Field navigation and NPC behaviours](field-movement.md). Each behaviour is a handler of section 7, installed by
`slotBuildSectionHandlers` through `slotInstallBehaviour` in
`src/main/slotBehaviours.c`. The handler is a small state machine:
its state is the half word `+0x0E` of section 7, and each state either waits
for the done flag of a section or rewrites the sections 0 to 6 to start the
next step.

| Type | Behaviour number | Variant flag | Handler | Behaviour |
| --- | --- | --- | --- | --- |
| 0 | none | | | No behaviour. The character stands still |
| 1 | 30 | 0 | `npcBehaviourWander` | Wanders to random points of its territory and pauses now and then |
| 2 | 32 | 1 | `npcBehaviourStand` | Stand guard. An enemy that sees the player chases it, then walks home |
| 3 | 32 | 0 | `npcBehaviourStand` | Stand. An enemy that sees the player turns to watch it while it stays in sight |
| 4 | 33 | 0 | `npcBehaviourPatrol` | Walk a route of points in a loop |
| 5 | 33 | 1 | `npcBehaviourPatrol` | Walk a route of points back and forth |
| 6 | 31 | 0 | `npcBehaviourEllipse` | Walk round an ellipse |
| 7 | 34 | 0 | `npcBehaviourPoseRoute` | Walk a route and hold a pose at each point |
| 8 | 35 | 0 | `npcBehaviourFollowLeader` | Wander, and follow a leader while the leader is inside the territory |
| 9 | 35 | 1 | `npcBehaviourFollowLeader` | The same, but keep circling the leader |
| 10 | 36 | 0 | `slotBehaviourNoop` | No action. The character stands as its records left it |
| 11 | 37 | 0 | `npcBehaviourHide` | Hide from the player behind the edge of the walkable area |
| 12 | 38 | 0 | `slotBehaviourNoopSecond` | Nothing, like type 10 |
| 13 | 39 | 0 | `npcBehaviourVisitOthers` | Go to other characters in the territory and talk to them |
| 14 | (40) | | | Refused, see [setAlgoType](#setalgotype) |

The behaviour 40 has no type of its own. It is `npcBehaviourRoundTrip`, the
default that the spawners write when they create a character with a slot
(see [The default behaviour](#the-default-behaviour-40)).

### The common reaction of enemies

All the moving behaviours share the same reaction to the player. It only
happens for a character with `0x02000000` (kind 4). The behaviours ask
`npcNoticeState`, which for such a character answers 2 when the done
flag of section 5 is set (the player was seen or heard, see
[Sight and hearing](#sight-and-hearing)) and 1 otherwise, and always 1 while
the warning counter runs. For any other character it answers 4 when the
flag is set and 3 when it is not, so the enemy reaction never starts.

The reaction has four steps.

1. The character stops (section 0 record 1), turns to face the
   player (section 3 record 15 with the target 1000) and plays the motion
   entry 3 once, for its whole length (`actorMotionLength`).
2. When that motion has ended, the character runs after the
   player: section 0 record 6 (follow the player's track), section 1
   record 24 at the run speed, section 3 record 14 (face the way it moves),
   section 4 record 12 (look at the player's head), section 2 record 19
   (walk or run motion from the speed). Each frame of the chase the
   behaviour calls `npcRaiseWarning`, which sets bit 2 of `frameRequests`. The
   next frame turns that bit into the warning bit 8 of `flags34`.
3. `npcChaseShouldEnd` ends the chase when the player is
   farther from the character than the give-up distance (section 7 `+0x2C`,
   a 3D distance) or the warning counter runs. The character stops and
   plays the standing motion entry 0 for the first pause length (`+0x44`).
4. The behaviour goes back to its normal work. Each behaviour
   returns in its own way: the wanderers pick a new point in their territory
   around their home, the guards walk home, the route walkers walk to the
   point they were heading for, the ellipse walker walks to the nearest point
   of its ellipse.

```mermaid
stateDiagram-v2
    [*] --> Normal
    Normal --> Surprise: "section 5 done<br/>(seen or heard)"
    Surprise --> Chase: "motion entry 3 ended"
    Chase --> Chase: "npcRaiseWarning<br/>warning bit on"
    Chase --> GiveUp: "player beyond +0x2C<br/>or warning counter > 0"
    GiveUp --> Return: "pause ended"
    Return --> Normal: "back on its way"
    Return --> Surprise: "seen again"
    Normal: normal work of the behaviour
    Surprise: stop, face the player,<br/>play motion entry 3
    Chase: follow the player at the run speed,<br/>look at the player
    GiveUp: stand with motion entry 0<br/>for +0x44 frames
    Return: walk back at the walk speed
```

The chase itself never touches the player. When the two characters meet, the
slide test between characters records the contact in the runtime's hit word
and pushes them apart (see [Bumping into each other](#bumping-into-each-other)).
What happens next, a battle or a talk, is decided by the scripts, see
[Starting a battle or a talk](#starting-a-battle-or-a-talk).

### Wander (type 1)

`npcBehaviourWander` keeps the character inside its territory.

1. State 0 picks a destination with `behaviourWriteRandomPointStep` and walks
   there at the walk speed. The destination is a random point at a distance
   of up to `(territory radius - own radius) * 0.99` from home
   (`vectorRandomOffsetXZ`). The function tries up to ten random points and
   takes the first one that `bodyPositionClear` accepts: the point must be
   outside the own radius of the player plus the walker, and outside every
   other running character. The walk is section 0 record 2, section 1
   record 26 (straight walk to the point), section 3 record 14, section 2
   record 19, section 6 record 29, and section 5 record 18 for an enemy.
2. State 1 waits. When the walk is done it counts one leg. After the number
   of legs given at `+0x46` it pauses (state 4), otherwise it picks the next
   point.
3. The pause comes from `npcPickPauseFrames`. An enemy chooses at random
   between the motion entry 0 for the first pause length (`+0x44`) and the
   motion entry 4 for the second pause length (`+0x48`). Any other character
   plays the motion entry 0 for the second pause length. A length of -1 means
   the whole motion.
4. States 2 and 3 are the chase of the common reaction. Their end goes to
   state 4, and state 4 goes back to state 0 when the pause is over.

```mermaid
stateDiagram-v2
    [*] --> Pick
    Pick --> Walking: "random point near home<br/>behaviourWriteRandomPointStep"
    Walking --> Pick: "arrived, legs < +0x46"
    Walking --> Pause: "arrived, legs = +0x46"
    Walking --> Surprise: "enemy saw the player"
    Pause --> Pick: "pause motion ended"
    Surprise --> Chase: "state 2"
    Chase --> Pause: "state 3 ends"
    Pick: state 0
    Walking: state 1
    Pause: state 4<br/>motion entry 0 or 4
    Chase: state 3
```

### Pauses and the two idle motions

The pauses use the motion choice record 20 or 21 in section 2: the record
names an entry of the motion table and a number of frames, and its handler
(`npcMotionForFrames` and `npcMotionForFramesBySpeed`) plays that motion
for that many frames, then sets the done flag. The two pause lengths of
`setParams` kind 4 and the random choice between the motion entries 0 and 4
give enemies two idle animations. Townspeople only ever use the entry 0.
Which actual motions these are is decided by the motion table, which a
script can change with `enepc.defaultMotion`.

### Stand and guard (types 2 and 3)

`npcBehaviourStand` starts by standing with the motion entry 0
(state 0, then state 1).

With the variant flag (type 2) an enemy that sees the player goes through
the full reaction: surprise (state 12), chase (state 2), give up (state 3),
then walk home at the walk speed (state 4, section 0 record 4 to the home
point). When it is back within its own radius of home, it turns to the home
facing (section 3 record 17) and stands again.

Without the variant flag (type 3) an enemy that sees the player only turns
to face it and keeps standing with the motion entry 0 (state 5). When the
player is out of sight again it stands a moment (state 6) and turns back to
the home facing. If it sees the player again in the meantime it turns back
to the player. This is a watcher: it follows the player with its eyes and
never leaves its place.

```mermaid
stateDiagram-v2
    [*] --> Standing
    Standing --> Surprise: "seen, variant 1"
    Standing --> Watching: "seen, variant 0"
    Surprise --> Chase
    Chase --> Stop: "give up"
    Stop --> WalkHome: "pause ended"
    WalkHome --> Standing: "home reached,<br/>turn to home facing"
    WalkHome --> Surprise: "seen again"
    Watching --> Settle: "out of sight"
    Settle --> Standing: "turn to home facing"
    Settle --> Watching: "seen again"
    Standing: states 0 and 1<br/>motion entry 0
    Watching: state 5<br/>turned toward the player
    Settle: state 6
    Surprise: state 12
    Chase: state 2
    Stop: state 3
    WalkHome: state 4
```

### Routes (types 4, 5 and 7)

A route is a list of points in section 9, written one by one with
`setParams` kind 5 (types 4 and 5) or kinds 6 and 7 (type 7). The number of
points is the highest point number written, kept in the half word `+0x50` of
section 7.

`npcBehaviourPatrol` (types 4 and 5) does nothing while the route has
fewer than two points. It walks from point to point at the walk speed. Each
leg is section 0 record 2 and section 1 record 27 (`npcSteerToTarget`,
which steers to the point), always with the sight record in section 5, so
every route walker can see the player.

- Type 4 goes from the last point back to the first one and loops.
- Type 5 turns round at the ends. The index of the current point gets 1000
  added on the way back, so the walk goes 1, 2, ..., n, n-1, ..., 1 and then
  forward again.
- After the number of legs given at `+0x46` the walker pauses as described in
  [Pauses](#pauses-and-the-two-idle-motions).

An enemy that sees the player goes through the common reaction and then
walks to the point it was heading for. A character that is not an enemy
stops when it sees the player, stands with the motion entry 0 facing the
point it was walking to (state 6), and walks on when the player is out of
its sight. People on a route therefore wait for the player instead of
walking through him.

```mermaid
flowchart TD
    A["state 0<br/>index 0, walk to point 1"] --> B{"state 1<br/>leg done?"}
    B -->|"enemy saw the player"| R["surprise, chase, give up<br/>states 13, 3, 4"]
    R --> S["state 5<br/>walk to the current point"]
    S --> B
    B -->|"other character<br/>saw the player"| W["state 6<br/>stand facing the next point"]
    W -->|"player out of sight"| B
    B -->|"yes"| N["next point:<br/>loop (type 4) or<br/>back and forth (type 5)"]
    N --> C{"legs = +0x46?"}
    C -->|"no"| B
    C -->|"yes"| P["state 2<br/>pause"]
    P --> B
```

`npcBehaviourPoseRoute` (type 7) uses a richer route. Each point is a 32-byte
entry: the point (from `setParams` kind 6), then a number of frames, a
motion entry and a facing (from `setParams` kind 7). The character walks to
the point at the walk speed (section 0 record 4). When the entry has a
number of frames, it turns to the facing at twice the walk speed (section 3
record 17) and plays the motion entry for that many frames. Then it walks to
the next entry, and after the last one it starts again at the first. An
enemy reacts to the player like the other types and then walks to the point
it was heading for. This is how a character that sweeps a floor, looks at a
shop window or stops at a counter is set up.

### Ellipse (type 6)

`npcBehaviourEllipse` walks the character round an ellipse given with
`setParams` kind 9: a centre (x, z), a radius, the ratio between the two
radii, an angle that turns the ellipse, and the direction. The steering is
section 1 record 28 (`npcSteerAroundEllipse`), which advances the angle on the
ellipse by 0.1 radian a step and walks to the new point at the walk speed.

After a chase, the character computes the nearest point of the ellipse
(`positionOnRotatedEllipse`) and walks there with section 0 record 4 (state
4). It goes back to walking the ellipse when it reaches that point or when
it is already inside the ellipse (`isPointInsideRotatedEllipse`), and reacts
again when it sees the player on the way.

### Follow (types 8 and 9)

`npcBehaviourFollowLeader` wanders like type 1. Its leader is the slot named by
`setParams` kind 8 (1000 for the player). While the leader is outside the
territory (farther from home than the territory radius minus the leader's
radius), the character wanders. When the leader enters the territory, the
character follows it at the run speed, looks at it (section 4 record 12) and
switches its sight off (section 5 record 0). The steering is section 1
record 25, which slows the follower down between the two distances given
with `setParams` kind 8, so that it keeps a distance from its leader.

- Type 8 writes a follow request: section 0 record 5 for a slot, record 6 for
  the player, and turns toward the leader (section 3 record 16).
- Type 9 writes a circling request: section 0 record 8 around a slot, record
  9 around the player, with the values of `setParams` kind 10, and faces the
  way it moves (section 3 record 14). When the leader is a slot, the binding
  gets `0xC0000000` and the leader's slot number plus one in the bits
  `0xFF00`, so that the follower never pushes its leader.

When the leader leaves the territory, the follower goes back to wandering.
An enemy that sees the player while it wanders reacts as usual.

### Hide (type 11)

`npcBehaviourHide` is a character that hides from the player. It does not
use the sight record and reacts the same way whether it is an enemy or not.

1. State 0 stands facing the player (section 3 record 15) with the motion
   entry 0.
2. State 1 waits until the player can reach it in a straight line over the
   walkable area (`walkMeshSegmentClear` from the player to the character).
3. State 2 searches a hiding place with
   `walkMeshFindHidingCentroid(subject, player, self, mesh, 2.0)` (see
   [The walk mesh](#the-walk-mesh)) and runs there at the run speed with
   section 0 record 4.
4. State 3 waits until the character is within 1.4 times its own radius of
   the hiding place, then stands facing the player again and goes back to
   state 1.

```mermaid
stateDiagram-v2
    [*] --> Watch
    Watch --> Search: "ground line to the<br/>player is clear"
    Search --> Run: "walkMeshFindHidingCentroid<br/>found a place"
    Search --> Search: "nothing found yet"
    Run --> Watch: "within radius x 1.4<br/>of the hiding place"
    Watch: states 0 and 1<br/>face the player
    Search: state 2
    Run: state 3<br/>run speed
```

### Talk to others (type 13)

`npcBehaviourVisitOthers` makes a character visit the other characters near it.

1. State 0 stands with the motion entry 0 and clears its cursor.
2. State 1 looks at one binding per frame with `slotBodyScanNext`. It
   skips light bindings, characters that are talking or under script
   control (`0x00500000`), itself, the one it visited last, and every
   character farther away than the territory radius. When it finds one, it
   walks to it at the run speed (section 0 record 5, section 4 record 12 at
   that slot).
3. State 2 waits until the two are within 1.1 times the sum of their radii.
   Then it turns to face the other character, stands with the motion entry 0
   for the first pause length and starts the talk handler of the other
   character with itself as the partner (`slotInstanceInit(other, self)`).
   If the other character leaves the territory first, it only stands.
4. State 3 waits until the stand is over, ends the other character's talk
   (`slotDisarmTalkHandler`) and goes back to scanning.

`slotDisarmTalkHandler` also clears bit 1 of `flags34`, the bit that marks a
talk with the player. A visit that ends during a talk with the player
clears that bit too.

### The default behaviour (40)

`npcBehaviourRoundTrip` is what a character does before a script gives it a
type. It ignores the sight record.

1. State 0 picks a random point of the walk mesh with
   `walkMeshRandomTriangleCentroid` (the centre of a random triangle, or the point
   (-18.71, 0, 0.29) when the character has no mesh) and walks to it at 0.03
   per frame, looking at it (section 0 record 4 with a radius of 1.8,
   section 1 record 24, section 4 record 11).
2. State 1 waits for the arrival.
3. State 2 walks to the player at the same speed, looking at the player
   (section 0 record 6, section 4 record 12 with the target 1000).
4. State 3 waits until it is close and starts again at state 0.

## Behaviour parameters

`enepc.setParams(key, kind, ...)` writes one group of parameters through
`slotSetBehaviourParams` in `src/main/npcBehaviourSetup.c`. The values after the
kind are listed here as `v0`, `v1` and so on. Distances are given in
hundredths and angles in degrees or hundredths of a degree, as the table
says. The defaults written by `setAlgoType` are listed in
[Section 7](#section-7-the-behaviour-parameters).

| Kind | Values | Stored | Meaning |
| --- | --- | --- | --- |
| 1 | `v0` | nothing | Accepted and ignored |
| 2 | `v0` to `v3` | section 7 `+0x28` to `+0x34` | `v0 / 100` to `+0x28` (not read by any handler), `v1 / 100` the give-up distance, `v2 / 100 / 30` the walk speed, `v3 / 100 / 30` the run speed. The speeds are given in hundredths per second and stored per frame at 30 frames a second |
| 3 | `v0` to `v2` | `+0x38` to `+0x40` | `v0` the full opening of the sight cone in degrees (stored as half of it in radians), `v1 / 100` the sight distance, `v2 / 100` the hearing value |
| 4 | `v0` to `v2` | `+0x44` to `+0x48` | `v0` the first pause length in frames, `v1` the number of legs between pauses, `v2` the second pause length. A left-out pause length becomes -1, the whole motion |
| 5 | `v0` to `v3` | section 9, 16 bytes per point | Point number `v0` (from 1) at `(v1, v2, v3) / 100`. Raises the point count at `+0x50` when needed |
| 6 | `v0` to `v3` | section 9, 32 bytes per entry | Entry number `v0` (from 1) at `(v1, v2, v3) / 100`, its pose words cleared. Raises the count |
| 7 | `v0` to `v3` | section 9, second half of an entry | Entry `v0`: `v1` the frames of the pose, `v2` the motion entry, `v3` the facing in hundredths of a degree, stored in radians between -π and π |
| 8 | `v0` to `v2` | `+0x50` to `+0x58` | `v0` the key of the leader (0 for the player, stored as 1000), `v1 / 100` and `v2 / 100` the near and far distances of the follow |
| 9 | `v0` to `v5` | `+0x50` to `+0x64` | The ellipse, with the centre `(v0, v1) / 100`, the two radii `v2 / 100` and `v3 / 100` (stored as the second radius and the ratio of the first to the second), the turn of the ellipse `v4` in hundredths of a degree, the direction `v5` |
| 10 | `v0` to `v3` | `+0x5C` to `+0x64` | `v0 * 0.1` and `v1 * 0.1` as half words, `v2` as a half word, `v3 / 100` as a float. Used by the circling request of type 9 |
| 11 | `v0`, `v1` | section 6 `+0x10`, `+0x14` | The range `v0 / 100` and the action `v1` of the reaction rules. Clears the list of rules |
| 12 | `v0`, `v1` | section 6 `+0x27`, `+0x2C` | Adds a rule with `v0` a slot number (0 for the player) and `v1` the motion to play, 255 when left out. Up to five rules, a sixth overwrites the last one |

The leader of kind 8 is given as a model key and turned into a slot number
with `rgDispModelGetActorId` and `slotFindActorBinding`. When that model has
no slot, `slotSetBehaviourParams` enters an endless loop and the game hangs,
so a script must create the leader first. The rules of kind 12 take a raw
slot number instead, not a key.

The range of the reaction rules (kind 11) is compared directly with a
squared distance (`MMathCalcDistSquared`). A value of 400 (4.0 after the
division) therefore means a range of 2.0.

The hearing value (kind 3) is compared with a value that is not a plain
distance, see [Sight and hearing](#sight-and-hearing).

## Sight and hearing

Section 5 holds the senses of a character. A behaviour switches them on by
writing record 18 with three floats copied from section 7: the half-angle of
the sight cone, the sight distance and the hearing value. The record body is
read by `npcSenseCheck` as `facingAngle` (`+0x10`), `radius`
(`+0x14`) and `limit` (`+0x18`). The handler runs every frame and sets the
done flag of section 5 when the player is noticed.

1. While the warning counter runs, it returns at once and leaves the flag as
   it is.
2. It clears the flag.
3. It compares heights. The player and the character must overlap
   vertically: the character's feet must not be above the top of the player
   (position plus height) and its top must not be below the player's feet.
4. It computes the squared distance on the ground between the two. When the
   squared distance is at most the sight distance squared, it normalises the
   direction to the player, builds the facing direction from the
   character's rotation (sine and cosine of the angle) and asks
   `xzDotWithinLimit` whether the angle between them is within the
   half-angle (`cos(half-angle) + 1` is the limit of `dot + 1`). When it is,
   it asks `walkMeshSegmentClear` whether the ground between the player and
   the character is one walkable area. When that is true too, the player is
   seen.
5. A kind 4 character (`0x02000000`) also hears. When the player's display
   model has the flag `0x8000` and the distance value is at most the hearing
   value, the player is heard.
6. Finally the flag is cleared again when exactly one of the two, the player
   or the character, has the E.S. flag `0x100` on its display model.

The player's display model gets the flag `0x8000` from the player's movement
code in `src/main/playerController.c` when the stick is pushed at least half
way, that is while the player runs. Walking slowly is silent.

The value compared with the hearing value is the variable that step 4 left
behind. Outside the sight distance it is the squared distance. Inside the
sight distance step 4 replaced it with the inverse of the distance. With the
default values (sight 5.0, hearing 8.0) the player is never heard outside
the sight distance, because the squared distance is then above 25, and
always heard inside it, behind the character too, except closer than 0.125.
A hearing value above the sight distance squared lets the character hear
further than it sees.

```mermaid
flowchart TD
    A["npcSenseCheck"] --> W{"warning counter<br/>running?"}
    W -->|yes| Z["return, flag unchanged"]
    W -->|no| B["done flag = 0"]
    B --> H{"heights overlap?"}
    H -->|no| Z2["return, not noticed"]
    H -->|yes| D{"d² <= sight distance²?"}
    D -->|yes| C{"inside the cone<br/>xzDotWithinLimit?"}
    C -->|yes| G{"walkMeshSegmentClear<br/>player to character?"}
    G -->|yes| S["seen: flag = 1"]
    D -->|no| E
    C -->|no| E
    G -->|no| E
    S --> E{"kind 4, player flag 0x8000,<br/>value <= hearing?"}
    E -->|yes| HE["heard: flag = 1"]
    E -->|no| F
    HE --> F{"flag set and E.S. flag 0x100<br/>differs between the two?"}
    F -->|yes| X["flag = 0"]
    F -->|no| Y["keep flag"]
```

Only the player is ever noticed: the target of the sight test is the actor
in the work block at `+0x9C`, which `fieldAiBindWorkBlock` sets to the
player for every slot. Two characters never see each other.

`walkMeshSegmentClear` is what makes walls and gaps block the sight. It does
not test the collision walls of the map. It walks over the triangles of the
walk mesh from the player's triangle toward the character and fails as soon
as the line leaves the mesh. A player standing behind a wall, on a ledge or
across a gap is therefore not seen even when close, as long as the walls are
borders of the mesh. See [The walk mesh](#the-walk-mesh).

## The handlers of sections 0 to 6

The behaviours describe what to do in terms of record numbers. This section
lists what each record does. The handlers are in
`src/main/fieldAiSlots.c` and `src/main/enepcNatives.c`. How the moving
handlers follow tracks, slide along walls and keep on the ground is
described in [Field movement](field-movement.md).

### Section 0: the movement request

`slotSelectMovementRequest` installs the handler of section 0 from its record
number. A section 0 handler acts once, the first frame after its record was
written (it marks bit 1 of the done word as "issued"): it starts the
character's point-segment track with `pathAgentSetGoal` and a mode, a target
and the arrival radius at `+0x20` of the record. The track then plans the
way and moves its target point each frame. Every request with a target also
sets the scale of the track to 0.2 (`pathAgentSetScale`).

| Record | Handler | Request |
| --- | --- | --- |
| 1, 2, 3 | `npcRequestStand`, `npcRequestStandSecond`, `npcRequestStandThird` | Stop. The track gets the mode `0x1021` and no target. The three handlers are identical. The behaviours write 1 when the character stands and 2 when the steering of section 1 walks to a point by itself |
| 4 | `npcRequestGoToPoint` | Go to the point in the record with the track mode `0x10105011` |
| 5 | `npcRequestFollowSlot` | Follow a slot with the track mode `0x10105041` with the track of that slot as the target |
| 6 | `npcRequestFollowPlayer` | Follow the player with the track mode `0x10105021` with the player's actor as the target |
| 7 | `npcRequestFollowTarget` | Track mode `0x10105021` with the target word at `+0x24` of the record |
| 8 | `npcRequestCircleSlot` | Circle round a slot, following a point at a distance from the slot whose angle (in tenths of a degree) is stepped each frame |
| 9 | `npcRequestCirclePlayer` | Circle round the player in the same way, the angle wrapped at 3600 |

The handlers of records 4 to 9 give a target to the character's track. The
track modes and the path planning are described in
[Field movement](field-movement.md).

### Section 1: the steering

| Record | Handler | Movement |
| --- | --- | --- |
| 22 | `npcSteerStand` | Stand. Clears the step, keeps the character on the ground (`UnduCheck`) and lets the speed factor recover |
| 23 | `npcSteerStep` | Move by the step in the record, slide along other characters (`slideSweepSlotPush`, `behaviourClampToArea`) and keep on the ground |
| 24 | `npcSteerAlongPath` | Walk along the track of section 0 at the speed in the record |
| 25 | `npcSteerAlongPathSlowing` | The same, slowing down between a near and a far distance from the target |
| 26 | `npcSteerStraightToPoint` | Walk straight to a point. Done when within half the own radius of it, when it cannot move, or when it bumps into its target |
| 27 | `npcSteerToTarget` | Steer to the target of the record and mark it done when close |
| 28 | `npcSteerAroundEllipse` | Walk round the ellipse of section 7, advancing 0.1 radian a step in the given direction |

All moving handlers multiply the speed by a factor kept in the record. The
factor climbs to 0.9 in steps of 0.02 per frame, and while the runtime's hit
word says that the character bumped into something it falls toward 0.4 by
the same steps (`speedFactorStepDownUp`, `speedFactorStepUp`). A crowd therefore
slows down where it meets and speeds up again when it is free.

### Section 2: the motion choice

| Record | Handler | Motion |
| --- | --- | --- |
| 19 | `npcMotionBySpeed` | Picks the motion from the speed of this frame: the motion table entry 0 at a speed of 0.002 or less, entry 1 up to 0.06 (0.2 for an E.S.-sized character), entry 2 above. Sets the display model flag `0x10000` while the character moves. The blend time is the length of the motion, at most 10 |
| 20 | `npcMotionForFrames` | Plays one motion table entry for a number of frames, then sets the done flag |
| 21 | `npcMotionForFramesBySpeed` | The same, but keeps choosing between the entries 0, 1 and 2 by speed while it counts |

### Section 3: turning

| Record | Handler | Turn |
| --- | --- | --- |
| 13 | `npcTurnWithSpeed` | Turns toward the direction of the step, at a rate derived from the speed |
| 14 | `npcTurnThreeTimesSpeed` | Turns toward the direction of the step at a rate of three times the speed, between 0.15 and 0.35 radian per frame. No turn below a speed of 0.0001 |
| 15 | `npcTurnTowardSlot` | Turns toward a slot or, for 1000, the player |
| 16 | `npcTurnTowardTarget` | Turns toward the target while moving, toward the slot or the player while standing |
| 17 | `npcTurnToFixedAngle` | Turns to a fixed angle with `angleStepTowardTarget` |

### Section 4: the head

| Record | Handler | Look |
| --- | --- | --- |
| 11 | `npcHeadLookAtPoint` | Looks at the point in the record. Kind 4 characters (`0x02000000`) skip it |
| 12 | `npcHeadLookAtSlot` | Looks at the head of a slot or, for 1000, of the player (position plus height) |

Both pass the point to `XenoActorSetFocusTarget`, which turns the actor's
head (see [Actors](../libraries/actors.md)).

### Sections 5 and 6

Section 5 has only the record 18, `npcSenseCheck`, described in
[Sight and hearing](#sight-and-hearing). Section 6 has only the record 29,
`npcReactionRuleCheck`, described in [Reaction rules](#reaction-rules).

## Motions

The field code names motions by small numbers. `XenoActorSetMotion(actor,
blend, motion)` and `XenoActorIsMotion(actor, motion)` in
`src/main/xzSegmentBox.c` decode them.

- A number below 50 is motion `n` of the actor's own motion set: table 0,
  slot `n`.
- A number of 50 or more is motion `n - 50` of the extra set: table 1, slot
  `n - 50`. The extra set is the one a script installs with
  `enepc.ExMotion`.

`XenoActorSetMotion` only acts when the actor is not already playing that
motion (its `currentMotionSlot` and `currentMotionTable` differ). It then
sets the blend time with `XenoActorSetBlendFrames`, enables the motion
channel and starts the motion with `XenoActorSetModeInSlot`. Calling it every
frame with the same motion, as the motion choice handlers do, therefore
costs nothing and does not restart the motion. `XenoActorIsMotion` answers
whether the actor plays a given number now.

The behaviours never use motion numbers directly. They use entries of the
motion table of section 2, so the same behaviour plays the right motions for
each kind of character, and a script adapts a character with
`enepc.defaultMotion`. The roles of the first entries are listed in
[Section 2: the motion table](#section-2-the-motion-table). The talk handler
also uses the entries 3 and 5, and `npcScriptedMoveUpdate` uses the entries 0, 1
and 2 for its walking motions.

### Motion lengths

The two motion sets of an actor are referenced at `+0x514` (own set) and
`+0x518` (extra set) of the actor (two entries of its resource list). A set
starts with a count at `+0x08` and a table of offsets from `+0x0C`, each
pointing at an entry whose float at `+0x0C` is the length of the motion in
frames. `src/main/actorMotionLength.c` reads them.

| Function | Result |
| --- | --- |
| `actorMotionLength(actor, motion)` | The length of the motion minus 3, as a whole number. 0 when the set is missing or the motion number is beyond its count |
| `actorMotionBlendTime(actor, motion)` | Half the playing time of the motion: its length divided by the actor's play rate (`+0x574`) and the default scale of camera 0 (`xglStudioGetCamera2(0)`), times 0.5, at most 10.0. 10.0 when the motion is missing or the rate is 0 |
| `actorJointPosition(position, actor, joint)` | The world position of a joint: the actor's local matrix (`+0xB0`) times the matrix of joint `joint + 1` in the global matrix table (`+0x544`), translation part, w = 1 |

The motion length is used wherever a behaviour plays a motion "once" (the
surprise motion entry 3, pause lengths of -1, talk greetings). The blend time
is used by the talk handler. No code in the source calls
`actorJointPosition`. The
structure `ActorMotionView` declared in the file is a partial view of
`XenoActor` (see [Actors](../libraries/actors.md)).

### Motion speed and frames

`enepc.motion` also sets the play rate (`speed / 100` at `+0x574`) and can
start the motion at a given frame or keep an end frame. The rate stays as
set until another `enepc.motion` or `enepc.action` with the key 0 resets it.
How the actor uses the end frame and the bits 1 and 2 of `resetFlags` is
described in [Actors](../libraries/actors.md).

## Talks

A talk with a character is started by the script of that character (usually
when the player presses the button next to it, see
[Locator triggers](#locator-triggers) and [Events](../scripting/events.md))
with `enepc.talkStart(key)` and ended with `enepc.talkEnd(key)`.

`talkStart` does three things.

1. `slotArmTalkHandler` sets bit 1 of `flags34` (a talk is running),
   installs `npcTalkUpdate` as the override handler of the slot,
   sets `0x00100000` on the binding, and writes the partner 1000 (the
   player), the phase 0 and the countdown 0 into section 8.
2. `rgDispModelSetTurnToward(1, key)` sets the game loop flag `0x800`, turns
   the player's actor to face the character and starts a countdown of 300
   frames on the player's display model.
3. The behaviour stops at once, because the override handler runs instead of
   all section handlers.

The game loop flag `0x800` is the same flag that `locatorUpdate`
tests to skip the locator triggers (see
[Locator triggers](#locator-triggers)), so no trigger fires while the talk
runs.

`npcTalkUpdate` reads the talk flags written by
`enepc.talkAlgoType` each frame.

| Flag | Effect |
| --- | --- |
| `0x04` | Once at the start of the talk: when the behaviour is the stand type (record 32), the character's current facing is saved at `+0x50` of section 7 and the behaviour state is set to 7, which turns the character back to its home facing when the talk ends |
| `0x10` | A greeting. While the countdown is 0, plays the motion entry 5 with a blend of `actorMotionBlendTime` and sets the countdown to its length. The handler then does nothing else until the countdown has run out |
| `0x01` | During the talk, plays the motion entry 3 (blend 10). Without this flag, the motion entry 0 |
| `0x02` | Turns the body toward the partner, at most 0.1 radian a frame |
| `0x08` | Looks at the partner's head (its position plus its height). Kind 4 characters skip it |

With all flags clear the character simply stands in its motion entry 0
facing wherever it faced. `talkEnd` calls `slotDisarmTalkHandler` (clears
`0x00100000`, the override handler and bit 1 of `flags34`) and
`rgDispModelSetTurnToward(0, key)` (clears the game loop flag `0x800`). The
behaviour then continues where it stopped.

```mermaid
sequenceDiagram
    participant S as field script
    participant N as enepc natives
    participant T as talk handler<br/>npcTalkUpdate
    participant B as behaviour
    participant P as player model
    S->>N: talkAlgoType(key, flags)
    N->>T: section 8 +0x00 = flags
    S->>N: talkStart(key)
    N->>T: override handler, partner 1000
    N->>P: face the character, loop flag 0x800
    Note over B: sections 0 to 7 not run
    loop every frame
        T->>T: greeting (0x10), talk motion (0x01),<br/>turn (0x02), look (0x08)
    end
    S->>N: talkEnd(key)
    N->>T: override handler removed
    N->>P: loop flag 0x800 cleared
    B->>B: resumes in its state
```

The same handler runs when the slot scanner of type 13 starts a talk between
two characters (`slotInstanceInit(other, self)`). The partner is then the
scanning slot and the countdown starts at -1, so the greeting is skipped.
That talk does not set bit 1 of `flags34`, but its end clears it.

## Reaction rules

Section 6 holds up to five rules that make a character react to the player
or to other characters that come near, independent of its behaviour. They
are written with `enepc.setParams` kinds 11 and 12.

| Offset | Type | Meaning |
| --- | --- | --- |
| `+0x0C` | `u16` | Record number 29 when a behaviour runs |
| `+0x10` | `f32` | The range, compared with squared distances |
| `+0x14` | `s32` | The action (0 none, 1 look, 2 react) |
| `+0x18` | `s16` x 5 | Per-rule counters, cleared |
| `+0x22` | `u8` x 5 | Per-rule bytes, cleared |
| `+0x27` | `u8` x 5 | Motion of each rule, 255 for "the standing motion" |
| `+0x2C` | `u8` x 5 | Slot number of each rule, 0 for the player |
| `+0x31` | `u8` | Number of rules |

`npcReactionRuleCheck` (record 29) checks the rules every frame, in order,
and acts on the first one whose slot is within the range.

- Action 1 makes the character look at the head of that slot. It keeps
  doing its behaviour meanwhile.
- Action 2 arms the override handler `npcReactionRuleUpdate`
  (`slotArmReactionHandler`, binding bit `0x00100000`). The behaviour stops.

`npcReactionRuleUpdate` then runs instead of the behaviour. Each frame it
looks for the first rule whose slot is within the range. For that rule it
plays the motion of the rule (255 plays the motion table entry 0, 50 and up
an extra motion, any other value the entry of the motion table), looks at
the head of the slot, and turns toward it at 0.1 radian a frame when it is
more than 60 degrees (`cos(1.0471976)`) away from where the character
faces. When no rule matches any more, it disarms itself (`slotDisarm`) and,
for a character of the stand type, sets the behaviour state 7 so that it
turns back to its home facing. The behaviour then continues.

`npcReactionRuleUpdate` never chases. It makes a character
stop and watch, for example a shopkeeper who turns to the player and plays a
greeting motion as long as the player is in front of the counter.

```mermaid
flowchart LR
    A["section 6 record 29<br/>npcReactionRuleCheck"] --> B{"first rule slot<br/>within range?"}
    B -->|no| A
    B -->|"yes, action 1"| C["look at its head<br/>behaviour goes on"]
    B -->|"yes, action 2"| D["override handler<br/>npcReactionRuleUpdate"]
    D --> E{"a rule slot<br/>within range?"}
    E -->|yes| F["play rule motion,<br/>look, turn if > 60 degrees"]
    F --> E
    E -->|no| G["slotDisarm,<br/>stand type: state 7"]
    G --> A
```

## The warning

When an enemy chases the player, the game shows a warning effect. The
mechanism is spread over three places.

1. Each frame of a chase, the behaviour calls `npcRaiseWarning`, which sets
   bit 2 of `gFieldAiWork.frameRequests`.
2. At the start of the next frame, `fieldAiFrameUpdate` copies that bit
   into bit 8 of `flags34` (set when any enemy chased, cleared when none did)
   and clears `frameRequests`.
3. `warningEffectUpdate` in `src/main/gameLoop.c` reads bit 8 through
   `fieldAiWarningOn`. While it is set, the loop holds the effect `0x10064024`
   (started with `sefSpawnEffectFromRequest`) and when it clears, the effect
   is released.

The word after `gFieldAiWork` is the **warning counter**, labelled
`gWarningOffFrames` in the source and read with `warningOffFramesGet`. It has
nothing to do with loading. While it is not 0:

- `npcSenseCheck` does not run, so no character notices the player,
- `npcNoticeState` answers "not seen" for every enemy,
- `npcChaseShouldEnd` ends every chase at once.

`fieldAiFrameUpdate` counts it down by one each frame. Two places set
it.

| Caller | Value | When |
| --- | --- | --- |
| Native `warningOff` (`scriptWarningOff` in `src/main/sbRuntimeNatives.c`, module `runtime`) | The first argument, when above 0 | A script calls it, for example after a cut scene or before a talk. It also releases the warning effect at once (`warningEffectRelease`) |
| `playerRebuild` in `src/main/playerSpawner.c` | 3 | The player character is rebuilt (`partyResourcesUpdate` in `src/main/gameLoopRuntime.c`, used when the party changes) |

A script therefore gives the player a grace time of a given number of
frames in which enemies ignore him and stop chasing.

```mermaid
sequenceDiagram
    participant E as enemy behaviour
    participant W as gFieldAiWork
    participant L as warningEffectUpdate
    participant R as runtime.warningOff
    E->>W: npcRaiseWarning: frameRequests |= 2
    Note over W: next frame
    W->>W: fieldAiFrameUpdate:<br/>flags34 bit 8 = frameRequests bit 2
    L->>W: fieldAiWarningOn
    L->>L: hold effect 0x10064024
    R->>W: warning counter = n
    R->>L: warningEffectRelease
    W->>E: counter > 0: no sight,<br/>chase ends
    W->>W: counter - 1 each frame
```

## The walk mesh

Every map has a mesh of triangles that marks where characters can walk. It
belongs to the map's collision data (see
[Maps and collision](maps-and-collision.md)). Each actor carries a
collision object at `+0x6A0` that knows the mesh and the triangle the actor
stands on, updated by the ground probe `UnduCheck`. `src/main/walkMesh.c`
reads the mesh through its own views.

| Structure | Offset | Type | Meaning |
| --- | --- | --- | --- |
| `WalkMesh` | `+0x00` | `u16` | Number of triangles |
| | `+0x04` | pointer | Vertex table, 16 bytes per vertex |
| | `+0x10` | `WalkTriangle[]` | The triangles |
| `WalkTriangle` (16 bytes) | `+0x00` | `u16` | Flags |
| | `+0x02` | `s16[3]` | The neighbour across each edge, -1 when the edge is a border of the mesh |
| | `+0x08` | `u16[3]` | The three vertex indexes. Edge 0 joins vertices 0 and 1, edge 1 joins 1 and 2, edge 2 joins 0 and 2 |
| `MeshCollisionObject` | `+0x00` | pointer | The triangle the actor stands on, 0 when unknown |
| | `+0x0A` | `u16` | A probe setting that `walkMeshSegmentClear` clears while it locates the triangle |
| | `+0x1C` | pointer | The mesh |

`WalkMesh` is a triangle mesh with neighbour links.

### Line of sight on the mesh

`walkMeshSegmentClear(from, to, walker, cursor)` answers whether the ground
line between two points stays on the walkable area. The sight test passes
the player as `from` with the player's collision object, and the character
as `to` with its collision object.

1. When the player's triangle is unknown, it is located with `UnduCheck`.
   Without a triangle the answer is "no".
2. When both stand on the same triangle, the answer is "yes".
3. Otherwise the walk starts at the character's triangle. For each edge
   except the one it came through, it tests whether the segment between the
   two points crosses that edge (`segmentsCrossXZ`). A crossed border edge
   means the line leaves the mesh: the answer is "no". A crossed edge leading
   to the player's triangle means "yes". Otherwise the walk moves into the
   neighbour and goes on.
4. A walk that finds no crossed edge to follow ends with "yes".

The visited triangles are kept as bits in the scratchpad at `0x70000000`, one
bit per triangle, so the walk never loops.

```mermaid
flowchart TD
    A["walkMeshSegmentClear"] --> B{"player triangle<br/>known?"}
    B -->|"no, after UnduCheck"| N["0: not clear"]
    B -->|yes| C{"same triangle as<br/>the character?"}
    C -->|yes| Y["1: clear"]
    C -->|no| D["current = character triangle"]
    D --> E{"an edge of current<br/>crossed by the segment?"}
    E -->|none| Y
    E -->|"border edge (-1)"| N
    E -->|"edge to the<br/>player triangle"| Y
    E -->|"edge to a<br/>visited triangle"| E
    E -->|"edge to another<br/>triangle"| F["mark visited,<br/>current = neighbour"]
    F --> E
```

`src/main/interactTargets.c` uses the same test for its occlusion check of
display models (`interactTargetOcclusionClear`).

### Hiding places

`walkMeshFindHidingCentroid(out, player, self, walker, radius)` looks for a
place where a character is out of the player's line of sight. It runs a
breadth-first search over the mesh from the character's triangle, level by
level, with its queue, the edge each triangle was entered through and the
visited bits in the scratchpad from `0x700000F0`. For every border edge it
meets, it takes the centre of that triangle (the mean of its three vertices)
and accepts it when three conditions hold.

1. The centre is farther than `radius` (2.0 for the hide behaviour) from the
   player on the ground.
2. The centre is not on the player's side of the character: the vector from
   the character to the centre points away from the player, or across.
3. The segment from the player to the centre crosses the border edge of that
   triangle, so a wall or a drop stands between the player and the centre.

The first triangle that passes is the hiding place. Because the search goes
level by level, it is the nearest one in steps of triangles.

### Angles and random points

The other functions of `src/main/walkMesh.c` are small helpers used by all
the slot handlers.

| Function | Result |
| --- | --- |
| `angleTurnTowardHeading(dx, dz, angle, step)` | Turns `angle` toward the heading of the vector (`atan2f(dx, dz)`) by at most `step`, the short way round the circle, and returns the heading itself when one step reaches it. A zero vector leaves the angle unchanged |
| `angleStepTowardTarget(from, to, step)` | The same between two angles |
| `vectorRandomOffsetXZ(out, centre, radius)` | A point at `radius` from `centre` in a random whole-degree direction (`xglSRand() % 360`) |
| `walkMeshRandomCentroid(out, centre, mesh, radius)` | The centre of a random triangle of a mesh within `radius` of a point, trying each triangle once. No caller exists outside the file |

Angles in the field are measured from the z axis toward the x axis (the
facing vector of an angle a is (sin a, 0, cos a)).

## Locator triggers

Scripts place invisible triggers on a map with the native
`runtime.setLocator` (`scriptMovingActorCreate` in
`src/main/slotObjectNatives.c`). It reads 8 to 11 arguments: a key, the
kind of trigger, two points A and B in hundredths, then optionally a half
height (default 1.0), a fan angle in degrees and a facing angle in degrees.
`locatorCreate` in `src/main/breakablePart.c` creates a display model
of kind `0x1000` that holds the trigger record and runs
`locatorUpdate` each frame. The tests themselves are in
`src/main/locatorTrigger.c`, which also holds the geometry helpers of the
field.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `Vector4` | | Point A. Its y (`center_y`, `+0x04`) is the height of the trigger |
| `+0x10` | `Vector4` | | Point B |
| `+0x20` | `f32` | `half_angle_weight` | `cos(angle / 2) + 1`, the limit for `xzDotWithinLimit` |
| `+0x24` | `f32` | `angle` | The fan angle |
| `+0x28`, `+0x2C` | `f32` | `sin_value`, `cos_value` | The facing direction of the trigger |
| `+0x30` | `f32` | `extent` | Half height. A character only counts when its y is within A.y plus or minus this |
| `+0x34` | `s32` | `buttonMask` | `0x20`, the button mask |
| `+0x38` | `s32` | `triggerKind` | The kind of trigger |

Each frame `locatorUpdate` does the following.

1. It stores the trigger record and the talk bit (bit 1 of `flags34`) in
   `gLocatorFrame` (`locatorFrameSet`). While a talk runs, every test
   answers "no".
2. It stops when the game loop flag `0x800` is set (a talk started with
   `enepc.talkStart`) or the trigger's own flag `0x800` is set.
3. It tests every display model of kind 7 with
   `locatorTriggerTest(model, previous position, scale)`. The player's model
   counts only with its flag `0x400000` set and while the word `unk_08` of
   its tail block is 0. The scale is 5.0 for a model with the E.S. flag `0x100` and
   1.0 otherwise.
4. On a hit it posts message 1 to the script of that model with the key of
   the trigger (`sbEventMessagePost(1, model script, key)`, see
   [Events](../scripting/events.md)). A hit by the player also sets bit 2 of
   the word `unk_08` of the player's display model.

The "button" kinds test `gPad0RepeatedButtons` (`0x004B349C`) against the mask
`0x20` of the record. The address is `PadData` (`0x004B3470`) plus `0x2C`,
so the label names the field `repeated` of pad port 0: the buttons pressed
this frame or repeated by the auto-repeat ([xgl](../libraries/xgl.md)). In
the button layout of the PS2 pad library `0x20` is the circle button, and
the movie menu reads the same word for `0x2000` and `0x8000` (right and
left in that layout).

| Kind | Test |
| --- | --- |
| 0 | Never |
| 1 | The step from the previous position to the current one crosses the line A-B, and the direction of the step is within the fan of the trigger's facing |
| 2 | The button is pressed and a segment from the character to a point `scale` ahead of it crosses the line A-B, and the character faces within the fan of the trigger's facing |
| 3 | The character entered the circle with centre A and radius `|AB|` (inside now, outside before) |
| 4 | Button while inside the circle |
| 5 | Button while inside the circle and facing A within the fan |
| 6 | Inside the circle |
| 7 | The character entered the square centred on A, turned to the direction of B, with a half side of `|AB|` |
| 8 | Button while inside the square and facing within the fan of the trigger's facing |
| 9 | Inside the square |
| 10 | The character left the circle |
| 11 | The character left the square |
| 12 | The character stepped into the strip along the line A-B (closer than its own radius, not closer before) while facing within the fan |

All kinds except 0 first check the height. Kinds 1, 3, 7, 10, 11 and 12
compare the current position with the previous one, so they fire once when
the character crosses, and kinds 4, 5, 6, 8 and 9 fire every frame the
condition holds. The square of kinds 7, 8, 9 and 11 is built by
`isPointNearMirroredSegment`: the segment from B mirrored about A to B, and
every point that projects onto it and is closer to it than `|AB|`.

```mermaid
flowchart TD
    U["locatorUpdate<br/>(each trigger, each frame)"] --> P["gLocatorFrame = record, talk bit"]
    P --> Q{"loop flag 0x800 or<br/>trigger flag 0x800?"}
    Q -->|yes| X["stop"]
    Q -->|no| M["next display model of kind 7"]
    M --> T{"locatorTriggerTest<br/>kind 0 to 12"}
    T -->|no| M
    T -->|yes| H["sbEventMessagePost(1,<br/>model script, trigger key)"]
    H --> M
```

The geometry helpers of `src/main/locatorTrigger.c` serve the slot handlers as
well.

| Function | Result |
| --- | --- |
| `segmentsCrossXZ(a, b, c, d)` | 1 when the ground segments a-b and c-d cross, both crossing parameters in [0, 1] |
| `locatorLineCrossed` | A wrapper of `segmentsCrossXZ` used by the trigger kinds 1 and 2 |
| `isPointNearSegmentXZ(a, b, p, r)` | 1 when p is closer than r to the segment a-b on the ground |
| `projectPointOntoSegment` | The point of a segment nearest to a given point |
| `isOutsideRadiusXZ(a, b, r)`, `isOutsideRadius3D(a, b, r)` | 1 when the two points are farther apart than r, on the ground or in space |
| `isPointInsideRotatedEllipse(p, ellipse, angle)` | 1 when p is inside the turned ellipse of the ellipse behaviour |
| `positionOnRotatedEllipse` | The point of that ellipse nearest to a position, the target for the return of the ellipse walker |
| `isOtherCenterInRotatedBox` | 1 when a centre lies in a turned box, used for box-shaped characters by the ground height search |
| `walkMeshRandomTriangleCentroid(out, mesh)` | The centre of a random triangle of a mesh, used by the default behaviour |
| `vecDiffAngleXZ` | Computes the heading between two points and throws the result away |

## Bumping into each other

Every character with a binding in run state 1 has a shape for the others.
The shape lives in the actor: a kind at `+0x04` (0 a circle, 1 a box), a
radius at `+0x10`, a height at `+0x14`, the box depth and an extra radius at
`+0x18` and `+0x1C`, and the position at `+0x20`. The spawners set it when
they create the character (a radius of 0.64 or 0.25 and a height of 1.5 for a
person, 4.5 and 8.0 for an E.S.-sized character, see [Map units](map-units.md)).

When a character steps (section 1 records 23 to 25), `slideSweepSlotPush` in
`src/main/slotBehaviours.c` tests the step against every other shape
that overlaps it in height. `src/main/xzSegmentBox.c` provides the two tests.

- `xzSegmentRangeTest(range, direction, from, to)` for a circle. `range.z`
  holds the sum of the two radii. The function computes the squared ground
  distance between the two centres and compares it with the squared sum.
  When the centres are closer, it writes the unit direction from the other
  centre to the walker and, in `range`, the push vector: that direction
  times the overlap (sum of radii minus distance). It returns 0 when they do
  not touch.
- `xzBoxSegmentPush(push, direction, box, from, to, radius)` for a box. It
  first rejects boxes whose bounding radius (`box.w`) is farther than the
  distance. It then turns the offset between the two centres into the box's
  own frame (a rotation by minus the box angle `box.y` with the matrix stack
  of `xgl`), clamps it to the half sizes of the box, and finds the push. A
  centre outside the box is pushed away from the nearest point of the box by
  the circle test. A centre inside the box is pushed out through the nearer
  side, by the penetration plus the radius. The push is turned back into the
  world frame (rotation by `box.y`).

`slideSweepSlotPush` adds the pushes of all shapes to the step, so a
character slides round the others instead of stopping. It also records the
contact: the walker's runtime hit word gets the slot number plus one of the
shape it touched. A character that moves on its own (`0x40000000`) and has
no override handler is pushed back too, by a share kept in its own push
vector, and records the walker in its own hit word. A follower of type 9
pushes its leader without being pushed back. The steering handlers read the
hit word to slow down (see [Section 1](#section-1-the-steering)), and the
straight walk of record 26 ends when the hit word names its target.

`xzNoopCallback` is an empty function of the same file.

## Starting a battle or a talk

The slot system itself calls no battle code. Neither the behaviours nor the
natives of `enepc` start a battle, and the contact of a chase is only
recorded in the hit words of the slots, which no code outside the steering
handlers reads.

A battle on the field starts in one of two ways, and both are described in
[Events: battles started from the field](../scripting/events.md#battles-started-from-the-field).

The first way is contact, and it is decided on the player's side. Every frame
the main play step of the field (`gameMainPlayStep` in
`src/main/gameScene.c`) calls `playerEnemyContact` of
`src/main/gameLoop.c`. That function takes the record of the player
(`RgDispModelFindByKey(0)`), returns 0 when the record carries flag 0x200,
and otherwise looks up the display model the player's record points at and
tests whether its kind is 4, the enemy kind of this page. When it is, the
step pushes `gameRequestContactBattle`, which fills the battle request
from the record of the touched enemy and hands over to the battle. An enemy
therefore does not need to "catch" the player in its own code: its chase
brings it close, and the touch itself is seen from the player's record.

The second way is a script. The natives `encount` and `encountBoss` of the
`runtime` module (table in `src/main/sbRuntimeNatives.c`, implemented in
`src/main/scriptCommandNatives.c`) request a battle with a named enemy or
with up to three formation numbers. The script native `loadEnemy` of the
same module does nothing. How the request reaches the battle overlay is
described in [Battle](battle.md). The debug flag menu of
`src/main/debugMenus.c` lists a loop flag named `NOENCOUNT`.

A script learns that something happened near a character through messages
to its thread:

- the locator triggers post message 1 with the trigger key when a character
  of kind 7 meets the trigger condition,
- other map objects post other message kinds (message 0 from the spawned
  actors of `src/main/breakablePart.c` and `src/main/playerSpawner.c`, message 2
  from the display models of `src/main/pickupHandlers.c` and
  `src/main/treasureBoxHandlers.c`, message 6 from `src/main/doorSpawner.c`,
  see [Map units](map-units.md)).

The slot system sends no message when a chase reaches the player. A script
that wants to react to a character coming close has to find out by itself,
with a trigger or with a distance native such as `NpclenGet`
(`sbNativeNpcDistance` in `src/main/messageRuntime.c`), which returns the
ground distance between the player and a character times 100.

A talk follows the same path. The script of the person receives a message
(for example from a button trigger of kind 2, 4, 5 or 8 placed at the
person), calls `enepc.talkStart` with the person's key, shows its text (see
[Events](../scripting/events.md)), and calls `enepc.talkEnd`. During the
talk the person runs its talk handler, the triggers are off, and bit 1 of
`flags34` is set.

```mermaid
sequenceDiagram
    participant P as player
    participant L as locator trigger<br/>locatorUpdate
    participant S as script of the character
    participant N as enepc natives
    participant C as character slot
    participant R as runtime natives
    P->>L: meets the trigger condition
    L->>S: message 1 with the trigger key
    alt talk
        S->>N: talkStart(key)
        N->>C: talk handler, partner 1000
        S->>S: show the text
        S->>N: talkEnd(key)
        N->>C: behaviour resumes
    else scripted battle
        S->>R: encount / encountBoss
    end
```
