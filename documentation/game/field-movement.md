# Field navigation and NPC behaviours

The people and the visible enemies that walk around a field map of Xenosaga
Episode III move on their own. A woman strolls inside a small circle in a
plaza, a guard walks back and forth between a few points, a child runs up to
the player and follows them around, two passers-by stop to chat, and an
enemy that sees the player runs after them and gives up when the player gets
far enough away. None of this is scripted step by step. The event script
gives each character a behaviour number and a few parameters, and the code
on this page does the rest.

The page covers three layers that work together. The lowest layer is a
navigation system: up to 32 **path agents** that find a way across the
collision triangles of the map, cut corners, keep checking that the way is
still open, and steer around other walkers. The middle layer is the body
collision between characters and objects: who pushes whom and by how much,
how a character slides along a wall, and on which object a character stands.
The top layer is the set of **behaviour programs**, eleven small state
machines that decide where a character goes next and what it does when it
notices the player. A behaviour does not move the body itself. It writes
**command records** into the command sections of its actor slot, and the
handlers of those sections move, turn and animate the character.

The actor slot system that owns the command sections, the script natives of
the `enepc` module and the line-of-sight grid are described in
[Field enemies and NPCs](field-enemies.md). The collision mesh and the probe
`UnduCheck` are described in [Maps and collision](maps-and-collision.md).
The objects placed on a map, which use the ground height and the body tests
of this page, are described in [Map units](map-units.md). Actors, motions and
the actor record are described in [Actors](../libraries/actors.md).

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/main/pathAgent.c` | The path agents and the obstacle channels: the tables and their set-up (`pathAgentSystemInitBuffer`, `pathAgentAllocate`, `pathAgentSetGoal`, `obstacleClaim`), the per-frame driver `pathAgentsTick`, the path search `pathAgentFindPath`, the walk tests `probeSegmentBlocked` and `probeCrossesEdgeXZ`, the shortcut and validity checks (`pathAgentShortcutTick`, `pathAgentValidityCheck`), the steering (`pathAgentSteer`, `pathAgentWaypointStep`), the avoidance of other walkers (`pathAgentAvoid`, `pathAgentSidestepStep`, `pathAgentDetourWallNear`) and the small accessors that the command handlers call |
| `include/main/pathAgent.h` | The obstacle channel entry `ObstacleEntry`, the owner view `TrackOwnerFull` and the prototypes that other files use |
| `src/main/slotBehaviours.c` | The body tests between slots (`actorSlideMove`, `slideSweepSlotPush`, `slideDisplacementGet`, `behaviourClampToArea`, `bodyPositionClear`, `standingHeightGet`), the builder of the handler table `slotBuildSectionHandlers`, the record writers (`behaviourWriteRandomPointStep`, `behaviourWriteArcStep` and eight more), the eleven behaviour programs and their installer `slotInstallBehaviour` |
| `include/main/actorMotionLength.h` | Prototype of `actorMotionLength`, the only header `slotBehaviours.c` includes besides the common ones. The file has no header of its own: its callers declare its functions themselves |

Code in other files takes part. `slotRunCallbacks` in
`src/main/fieldAiSlots.c` runs the whole system once per frame from the
field loop `gameLoopSceneUpdate` (see [The field game](field.md)). The same
file holds the slot tables, the record writer primitives
(`slotRecordOpen`, `slotRecordPutFloat` and the others), the handlers of
command sections 0 to 6 and the claim functions. `slotSetBehaviour`
and `slotSetBehaviourParams` in `src/main/npcBehaviourSetup.c` give a slot its
behaviour and its parameters. The natives in `src/main/enepcNatives.c` are
what event scripts call. `walkMeshSegmentClear`, `walkMeshFindHidingCentroid`
and `vectorRandomOffsetXZ` in `src/main/walkMesh.c`, and the ellipse and
sampling helpers in `src/main/locatorTrigger.c`, are used by the behaviours.
All of those files are described in [Field enemies and NPCs](field-enemies.md).

## How the parts work together

A character that can think is an **actor slot with a runtime**. The slot
table has 128 bindings, and the first 20 of them get a runtime: a 0x60-byte
block with a callback table and a 1280-byte command buffer. `gameScene.c`
asks for exactly 20 when a scene starts (`slotMemoryLayoutInit(20)`). Every
slot with a runtime also gets its own path agent. The other bindings are
plain bodies: objects and simple characters that others must walk around.

Each frame the field loop calls `slotRunCallbacks`. That function first
updates the stream writer (`fieldAiFrameUpdate`), then runs the whole
navigation system through `fieldAiBindWorkBlock`, which calls
`pathAgentsTick`. After that it walks the active slots and runs, for each
one, the handlers of its command sections. The handlers of the movement
section read the steering direction that the path agent has just computed
and move the body with collision. The behaviour handler runs last and may
write new command records. When it does, it marks the slot, and the end of
`slotRunCallbacks` rebuilds the handler table of that slot from the new
records, so the new commands take effect on the next frame.

```mermaid
flowchart TD
    A["gameLoopSceneUpdate"] --> B["slotRunCallbacks"]
    B --> C["fieldAiFrameUpdate<br/>channel of the player, countdowns"]
    C --> D["fieldAiBindWorkBlock"]
    D --> E["pathAgentsTick<br/>all path agents"]
    E --> F["for each slot with a runtime"]
    F --> G["slotCacheFill<br/>section pointers into the scratchpad"]
    G --> H["section 0 handler<br/>navigation goal"]
    H --> I["handlers of sections 1 to 6<br/>move, motion, turn, focus,<br/>sight, proximity"]
    I --> J["section 7 handler<br/>behaviour program"]
    J --> F
    F --> K["slotEndSelectorUpdate<br/>rebuild handlers of marked slots"]
```

The three layers meet in a few places. A behaviour writes a section 0 record
to give the path agent a goal (a point, the player, another slot), and a
section 1 record that tells the movement handler whether to follow the agent,
walk straight to a point, or stand. The movement handler reads the agent's
steering direction, adds the pushes of other bodies (`slideSweepSlotPush`),
keeps the step inside the character's area (`behaviourClampToArea`) and
moves the body with the map probe. The agent in turn reads the body's
position and ground triangle at the start of the next frame.

## The navigation mesh

The path agents do not have a navigation mesh of their own. They walk on the
collision triangles of the map, the same records that `UnduCheck` uses to
keep characters on the ground (see [Maps and collision](maps-and-collision.md)).
The mesh is one **record group** of the map collision data, a
`MapRecordGroup` in `include/main/undulate.h`:

```
MapRecordGroup
+0x00  u16        recordCount      number of triangles
+0x02  u16        keepId
+0x04  Vector4 *  vertices
+0x08  Vector4 *  planes
+0x0C  void *     kindTable
+0x10  MapRecord  records[recordCount]

MapRecord (16 bytes)
+0x00  u16  kind
+0x02  s16  neighbour[3]     triangle across edge 0, 1, 2, or -1 for a wall
+0x08  u16  vertexIndex[3]
+0x0E  u16  planeIndex
```

Edge 0 of a triangle runs from vertex 0 to vertex 1, edge 1 from vertex 1 to
vertex 2 and edge 2 from vertex 2 back to vertex 0. An edge whose neighbour
is -1 borders nothing, so it is a **wall** for the path agents: a line that
crosses it leaves the walkable area. An edge with a neighbour is a
**portal** to the next triangle. The path code reads these records through
several local views (`PathTriangle`, `ProbeTriangle`, `PathSysHeader`,
`SysBlock`) which all describe the same 16-byte layout.

The group in use is kept in `gSysHandle[0]`. `gSysHandle` sits at
`0x005C11DC`, which is offset `+0x1C` inside the collision object
`sPathCollision` at `0x005C11C0`, so `gSysHandle[0]` is the `block` field of
that object. `fieldAiBindWorkBlock` sets it every frame through
`sysHandleSetOrCreate`: it takes the block of the player's collision object
(the word at `+0x6BC` of the player actor, which is `+0x1C` of the collision
object at `+0x6A0`), so the agents always search the triangle group the
player is standing on. When that word is 0 it falls back to the first group
of type `0x100` (`mapRecordGroupFind(0x100, -1)`).

A triangle is named in three ways in this code. The collision probe returns
a **pointer** to its record. The path search works with **indices**, and an
index is `(pointer - (block + 0x10)) >> 4`. The search and probe lists in
the scratchpad hold indices as 16-bit values.

## Memory

### The slot memory block

All the tables of this page live in one static block, `gSlotMemoryBlock` at
`0x005A81C0`, which `auxBufferGet` returns. `slotMemoryLayoutInit` in
`src/main/fieldAiSlots.c` lays it out when a scene starts. It refuses a
slot count above 32. For the count of 20 that the field uses, the layout is:

| Offset | Size | Contents |
| --- | --- | --- |
| `+0x00000` | `0x1600` | 32 path agents of `0xB0` bytes (`gPathAgentTable`) |
| `+0x01600` | `0x2000` | 128 obstacle channels of `0x40` bytes (`gObstacleTable`) |
| `+0x03600` | `0x200` | 128 pointers to slot bindings |
| `+0x03800` | `0x800` | 128 slot bindings of 16 bytes |
| `+0x04000` | `0x780` | 20 slot runtimes of `0x60` bytes |
| `+0x04780` | `0xB400` | 20 path buffers of `0x900` bytes, one per slot with a runtime |
| `+0x0FB80` | `0x900` | The path buffer of the stream writer's own agent |
| `+0x10480` | 128 | A work area kept in `gFieldAiWork` (`unk_20`) |
| `+0x10500` | 32 | An index table filled with 0 to 31 |
| `+0x10520` | `0x6400` | 20 command buffers of 1280 bytes |

The whole layout ends at `+0x16920`, and the code stores that size in
`gFieldAiWork.memorySize`. `pathAgentSystemInitBuffer` does the first
two rows: it points `gPathAgentTable` at the block and
`gObstacleTable` `0x1600` bytes further, clears the 32 agents and the
128 channels, and prepares the collision object `sPathCollision` (described
below). `slotMemoryLayoutInit` then gives every slot with a runtime a path
agent with `pathAgentAllocate(buffer, 128)`, and one more agent for the
stream writer, whose index is kept in `gFieldAiWork.subRecordIndex`.

`pathAgentSystemInit` is a second version of the set-up. It takes the
block from `auxBufferGet` and prepares only 32 channels. No caller of it was
found.

### The path buffer

`pathAgentAllocate(buffer, 128)` takes the first free agent (its
`agentBits` word is 0) and ties it to a `0x900`-byte buffer. The second
argument is the number of points the buffer holds. The agent keeps three
pointers into the buffer and one count derived from 128:

```
path buffer (0x900 bytes)
+0x000  Vector4 points[128]          the path, read through agent +0x4C
          ...
+0x760  avoidance block (0x50 bytes) agent +0x54, inside points[118..122]
+0x800  s16 triangles[128]           triangle index of each point, agent +0x50
+0x8EC  s16 contact[2]               agent +0x58, inside triangles[118..119]
```

The agent field `+0x6C` receives `128 - 20 = 108`. A path is accepted only
when it has at most `108 - 2 = 106` points, so the path never reaches the
area at `+0x760` that the avoidance code uses. The field `+0x68` receives the
agent number plus one.

### The obstacle channels

`gObstacleTable` holds 128 **channels** of `0x40` bytes. A channel is
something the walkers must keep away from: a body that does not think. The
first 32 agents look at every active channel each frame. The channel count
sits in word 15 of `sPathCollision` (128 after `pathAgentSystemInitBuffer`).
The layout is in [Obstacle channels](#obstacle-channels).

### The scratchpad work area

The path search and the walk tests need lists of triangle indices, a depth
per triangle and a visited mark per triangle. They keep all of it in the
scratchpad at `0x70000000`. `pathScratchSetup` writes the table of
pointers at the start of the scratchpad once per frame, using the triangle
count `n` of the current group:

| Scratchpad | Value | Use |
| --- | --- | --- |
| `+0x00` | `0x70000058` | Frontier list A (300 entries of 16 bits) |
| `+0x04` | `0x700002B0` | Frontier list B (300 entries) |
| `+0x08` | `0x70000508` | Depth of each triangle during a search (n entries) |
| `+0x0C` | `0x70000508 + 2n` | Two frontier sizes |
| `+0x10` | `0x7000050C + 2n` | Visited bits of each triangle (n bytes) |
| `+0x14` | `(0x7000051B + 2n) & ~15` | Points of the path being built |
| `+0x18` | `(n + 15) & ~15` | Size of the visited area |
| `+0x1E` | `0xFF` | Visit generation, set so that the first walk test clears the marks |
| `+0x50`, `+0x54` | words 14 and 15 of `sPathCollision` | 32 and the channel count |

The visited area and the path area overlap. That is safe because the walk
tests use only the visited bits and the path search uses only the depths and
the path points, and a new path is copied out of the scratchpad before the
next walk test runs.

The visited bits are reused across walk tests without clearing. Each walk
test takes the next bit of a generation counter (bit 0 to bit 7) as its mark,
and only when the eight bits are used up does it clear the area with
`memset` and start again at bit 0. A triangle counts as visited when its
byte has the current bit.

The path points run up to the end of the 16 KB scratchpad: the search stops
with a failure when its depth passes `((0x70004000 - path) >> 4) - 2`.

`pathScratchSetup` returns 0 when no triangle group is set, and then
`pathAgentsTick` does nothing at all that frame. It also advances the
**search counter** (word 12 of `sPathCollision`), described in
[Spreading the searches](#spreading-the-searches).

## Path agents

### The agent record

A **path agent** is one `0xB0`-byte record of `gPathAgentTable`. The
source reads the same record through more than a dozen local views
(`PathAgent`, `PathAgentFull`, `PathAgentPathView`, `PathAgentSteerView`,
`PathAgentReplanView`, `PathAgentAvoidView` and others), each of which names a
few fields. The table below puts the views together. Where two views give a
field different names, the name of the main view `PathAgent` comes first.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `Vector4` | `pendingVector` / `origin` | A point target stored inside the agent. For a point goal it holds the goal itself. With the pending bit `0x400` it is an offset that is added to the source of the goal |
| `+0x0C` | `f32` | `radiusCopy` | Copy of the radius, written by the obstacle sync |
| `+0x10` | 12 bytes | `point` | The goal point of an offset goal. With the pending bit `0x400`, `pathAgentGoalUpdate` copies the source of the goal here and moves it by the offset at `+0x00` over the collision mesh with `UnduCheck`, which gives the triangle of the goal at `+0x3C`. For goal kind `0x40` the `y` also receives the ground height. Only the view `PathAgentGoalView` names it |
| `+0x1C` | `f32` | `radiusSquared` | Used by the obstacle sync |
| `+0x20` | `Vector4` | `heading` / `anchor` | The current walking **heading**, a unit vector in XZ. `pathAgentAllocate` sets it to (0, 0, 1, 0). The steering blends it toward the wanted direction and the avoidance compares the headings of two agents |
| `+0x30` | pointer | `owner` | The actor that walks, a `XenoActor` |
| `+0x34` | pointer | `link` | The actor that is followed, for goal kind `0x20` |
| `+0x38` | `s32` | `walkerTriangle` | The collision triangle under the walker (a record pointer) |
| `+0x3C` | `s32` | `goalTriangle` | The collision triangle under the goal |
| `+0x40` | pointer | `fromPoint` | Position of the walker, which points into the owner actor at `+0x20` |
| `+0x44` | pointer | `toPoint` | Position of the goal |
| `+0x48` | pointer | `pendingToPoint` | The goal that the pending bit `0x400` will use |
| `+0x4C` | pointer | `linkedSegment` | The path points, at the start of the path buffer |
| `+0x50` | pointer | `pathTriangles` / `keyIndices` | The triangle index of each path point, buffer `+0x800` |
| `+0x54` | pointer | `avoidBlock` | The avoidance block, buffer `+0x760`. Its first vector is the detour point |
| `+0x58` | pointer | `detourTriangles` | Two 16-bit triangle indices, buffer `+0x8EC`: the triangle of the detour point and the triangle of the obstacle |
| `+0x5C` | `f32` | `rangeSquared` | Square of the walker's body radius. A waypoint closer than this counts as reached |
| `+0x60` | `f32` | `radius` | The walker's body radius (`+0x6CC` of the owner) |
| `+0x64` | `f32` | `radiusSquared` / `threshold` | Square of the arrival distance passed to `pathAgentSetGoal` |
| `+0x68` | `s16` | `limit` | Agent number plus one |
| `+0x6A` | `s16` | `steerFrames` | Frames spent steering to waypoints, capped at 1000 |
| `+0x6C` | `s16` | `pointCapacityLess20` / `maxNodes` | Point capacity of the buffer minus 20, so 108 |
| `+0x6E` | `s16` | `pointsAhead` | Number of path points still ahead, 0 when the agent walks straight to the goal |
| `+0x70` | `s16` | `nextWaypoint` | The waypoint the agent walks to now |
| `+0x72` | `s16` | `lastWaypoint` | The last waypoint of the path |
| `+0x74` | `s16` | `framesSinceSearch` | Frames since the last path search, counted up to 31. The shortcut check starts when it reaches 31 |
| `+0x76` | `s16` | `sideSign` | The side (+1 or -1) on which the next detour is tried. `pathAgentReset` sets it to 1 |
| `+0x78` | `s32` | `avoidWord` | The **avoidance word**, see [The avoidance word](#the-avoidance-word) |
| `+0x7C` | `f32` | `scale` | Width factor of the probes, and blend factor of the heading. 0.5 by default |
| `+0x80` | `s32` | `agentBits` | The **agent bits**, see [The agent bits](#the-agent-bits) |
| `+0x84` | `s16` | `forwardCheckIndex` | The waypoint the forward shortcut check tests next |
| `+0x86` | `s16` | `backwardCheckIndex` | The waypoint the backward shortcut check tests next |
| `+0x88` | 8 bytes | unknown | Not read in these files |
| `+0x90` | `Vector4` | `steerOutput` | The **steering output**: the unit direction in which the walker should move this frame. `pathAgentSteerOutput` returns its address |
| `+0xA0` | pointer | `selectedVector` | The point the steering aimed at this frame |
| `+0xA4` | `s32` | `steerFlags` | The **steering flags**, see [Steering output](#steering-output) |
| `+0xA8` | 8 bytes | unknown | Not read in these files |

The first `0x30` bytes of an agent have the same layout as an obstacle
channel (a position, a direction, a triangle word, two pointers and a flag
word). The obstacle sync `obstacleSync` is written against that
shape, and the avoidance code treats agents and channels alike.

### Creating an agent

There are three entry points. `pathAgentAllocate` was described above:
it hands out the record with its buffer once per scene. `pathAgentReset`
is called by `slotBindingClaimFirst` in `src/main/fieldAiSlots.c` when a
character is bound to a slot. It clears the cursors and sets the agent bits
to `0x20002` (in use, needs a path), the side sign to 1 and the scale to 0.5.

`pathAgentSetGoal(index, owner, linkArg, kind, radius)` gives the agent its
walker and its goal. The request handlers of section 0 call it, and the
enemy natives call it for scripted walks (see
[Who sets a goal](#who-sets-a-goal)). It always copies the walker's
position pointer, its triangle and its body radius from the owner actor.
The high nibble of the low byte of `kind` selects how `linkArg` is read:

| `kind & 0xF0` | Goal | What `pathAgentSetGoal` stores |
| --- | --- | --- |
| `0x10` | A fixed point | The point is copied to `+0x00` and `toPoint` points at it. `UnduCheck` finds the triangle under it |
| `0x20` | Another actor | `link` and `toPoint` point at that actor, which may be absent. Then the agent has no goal |
| `0x30` | A point with a known triangle | `linkArg` holds two words: a pointer to the goal point and the goal's triangle record |
| `0x40` | Another path agent | `linkArg` holds an agent number. The goal is that agent's walker |
| `0x50` | An obstacle channel | `linkArg` holds a channel number. The goal is that channel's position |

The new agent bits are `kind | 0x20002`, so every new goal starts with a
path search. The function also sets bit `0x4000` of the steering flags and
the scale 0.5. `radius` is the arrival distance: the agent stops when it is
closer than that to the goal.

### The agent bits

The word at `+0x80` holds the goal kind in bits 4 to 7 and a set of
switches. The callers pass the switches as part of `kind`.

| Bit | Meaning |
| --- | --- |
| `0x1` | Active. Only agents with bits `1` and `2` set are updated |
| `0x2` | In use |
| `0x4` | The last path search failed |
| `0x10`..`0x50` | Goal kind, see the table above |
| `0x400` | A pending goal offset is to be applied (`pathAgentQueueOffset`) |
| `0x800` | Turn the pending offset by the facing of the goal (`pathAgentSetOffsetTurns`) |
| `0x1000` | Take part in avoidance. Only agents with this bit avoid others and are avoided |
| `0x4000` | Blend the heading instead of turning at once |
| `0x20000` | A new path is needed |
| `0x40000` | Overshoot test armed, set after the first frame of walking straight at the goal |
| `0x100000` | Run the shortcut check `pathAgentShortcutTick` |
| `0x200000`, `0x400000` | The forward and backward halves of the shortcut check |
| `0x10000000` | Run the validity check `pathAgentValidityCheck` |
| `0x20000000`, `0x40000000` | The two alternating halves of the validity check |

The callers use a handful of fixed combinations. All of them are visible in
`src/main/fieldAiSlots.c` and `src/main/enepcNatives.c`:

| `kind` | Goal | Switches | Used by |
| --- | --- | --- | --- |
| `0x1021` | An actor, here none | Avoidance | The section 0 requests 1, 2 and 3, which make the character stand and only be avoided |
| `0x10105011` | A point | Avoidance, blend, shortcuts, validity | Section 0 request 4 |
| `0x10105041` | Another agent | Avoidance, blend, shortcuts, validity | Section 0 request 5, to walk to another slot |
| `0x10105021` | An actor | Avoidance, blend, shortcuts, validity | Section 0 requests 6 and 7, to walk to the player or to an actor named by the command |
| `0x10000011` | A point | Validity only | `npcScriptedMoveUpdate` in `src/main/enepcNatives.c`, the scripted walk of `enepc.move`, with an arrival distance of 0.001 |

A scripted walk has no avoidance and no shortcut check. It follows the
pulled path exactly and only re-plans when the way becomes blocked.

### The per-frame update

`pathAgentsTick` runs the agents. It starts with `pathScratchSetup`,
which prepares the scratchpad (see [Memory](#memory)) and stops the whole
update when there is no triangle group. Then it brings every obstacle
channel up to date with `obstacleSync`. After that it walks the
32 agents in two passes.

The first pass handles each agent that is in use and active:

1. `pathAgentGoalUpdate` refreshes the goal: the radius, the walker's
   triangle, the goal position and the goal's triangle.
2. When the walker or the goal has no triangle (it stands outside the
   mesh), the agent is skipped for this frame.
3. When the agent needs a path (bit `0x20000`), it runs the search
   `pathAgentReplan` if the search counter allows it. Otherwise it sets
   steering flag `0x4000` and waits for a later frame.
4. When it has a path, it runs the validity check `pathAgentValidityCheck`
   if bit `0x10000000` is set, and the shortcut check `pathAgentShortcutTick` if
   bit `0x100000` is set.
5. `pathAgentDetourCheck` runs the room check that the avoidance may
   have asked for.
6. When the avoidance gave up (bit `0x100000` of the avoidance word), the
   word is cut to its low 16 bits and the agent is marked as needing a path.
7. The agent is added to a local live list.

The second pass handles the live list. For each agent it runs the
avoidance `pathAgentAvoid`, the steering `pathAgentSteer` and the
waypoint step `pathAgentWaypointStep`. The avoidance therefore always
sees the positions and paths that all agents have after the first pass.

```mermaid
flowchart TD
    A["pathAgentsTick"] --> B{"pathScratchSetup<br/>triangle group set?"}
    B -- no --> Z["nothing this frame"]
    B -- yes --> C["obstacleSync<br/>for every channel"]
    C --> D["for each of the 32 agents<br/>in use and active"]
    D --> E["pathAgentGoalUpdate<br/>goal and triangles"]
    E --> F{"both triangles known?"}
    F -- no --> D
    F -- yes --> G{"needs a path?"}
    G -- yes --> H{"search counter<br/>allows it?"}
    H -- yes --> I["pathAgentReplan"]
    H -- no --> J["steering flag 0x4000<br/>wait"]
    J --> D
    G -- no --> K["pathAgentValidityCheck<br/>pathAgentShortcutTick"]
    I --> L["pathAgentDetourCheck"]
    K --> L
    L --> M["add to the live list"]
    M --> D
    D --> N["for each live agent"]
    N --> O["pathAgentAvoid"]
    O --> P["pathAgentSteer"]
    P --> Q["pathAgentWaypointStep"]
```

### Spreading the searches

A path search is the most expensive step, so the agents take turns. Word 12
of `sPathCollision` is a **search counter**. `pathAgentSystemInitBuffer`
sets it to -1. Every frame `pathScratchSetup` adds 1 and wraps it into
the range 0 to 31 (the field `searchCounter` of the `PathCollisionBlock`
view). Agent `i` may search only when the counter is at least `i`, and a
search adds 32 to the counter. After one search the counter is above 31
for the rest of the frame, so no other agent can search. With the wrap at
the next frame, at most one agent searches per frame, and an agent with a
high number may wait up to 32 frames when many agents want a new path at
once.

### Following the goal

`pathAgentGoalUpdate` is the first step of each agent and keeps the goal
in sync with the world. It copies the walker's body radius from the owner
actor (`+0x6CC`) into `radius` and `rangeSquared`, and the walker's current
collision record (`+0x6A0` of the actor, the triangle the actor stands on)
into `valueA`. Then it reads the goal according to its kind:

- A fixed point (`0x10`) keeps its triangle, which was found once by
  `pathAgentSetGoal`.
- An actor goal (`0x20`) copies the followed actor's current record into
  `valueB`. Without a followed actor `valueB` becomes 0, and the agent is
  skipped by the update.
- A point goal with a known triangle (`0x30`) finds both triangles again
  with `UnduCheck`, the walker's from its position and the goal's from
  the goal point.
- An agent goal (`0x40`) copies the other agent's walker triangle and
  points `toPoint` at the other walker.
- A channel goal (`0x50`) copies the channel's triangle word while the
  channel is active, and 0 otherwise.

The update does not decide by itself that a new path is needed. It only
keeps the two triangles current. The re-planning comes from the validity
check, from the avoidance and from the callers (see
[Re-planning](#re-planning)). At the end the update clears the steering
flags at `+0xA4`, so every flag described in
[Steering output](#steering-output) is valid for one frame only.

The pending bits move a goal away from the thing it follows. They apply to
the goal kinds `0x20`, `0x40` and `0x50`.
`pathAgentQueueOffset` stores an offset vector in `+0x00`, makes
the goal point the agent record itself and sets the bits `0x20C00`, which
include a request for a new path. From then on, each update copies the
position of the followed thing and moves it by the offset with `UnduCheck`.
The collision probe stops the move at walls, so the goal never lands
inside a wall, and it returns the triangle where the move ended. With bit
`0x800` the offset is first turned by the yaw of the followed actor (`+0x54`
of the actor) through `xglMatrixStackRotY`, so the goal keeps its place
relative to where that actor faces. `pathAgentSetOffsetTurns` sets or clears
that bit, and `pathAgentStoreOffset` replaces the offset without
asking for a new path.

The orbit requests 8 and 9 of section 0 (`npcRequestCircleSlot` and
`npcRequestCirclePlayer` in `src/main/fieldAiSlots.c`) are built on
this. The first call sets the goal to a slot or to the player, then queues
an offset of length `+0x2C` of the command turned by the command's angle.
Later calls add the angle step to the angle, wrap it at 3600 (the angle is
in tenths of a degree) and store the new offset. The character therefore
walks around the followed character on a circle.

### Who sets a goal

The goal comes from the section 0 record of the slot, which the behaviour
programs write. `slotSetValueSelector` in `src/main/fieldAiSlots.c`
reads the `bindState` of that record and installs one of nine **request
handlers** as the primary handler of the slot (`slotSelectMovementRequest`):

| `bindState` | Handler | What the agent does |
| --- | --- | --- |
| 1, 2, 3 | `npcRequestStand`, `...Secondary`, `...Tertiary` | No goal. `pathAgentSetGoal` with `0x1021`. The character stands and is avoided by others |
| 4 | `npcRequestGoToPoint` | Walk to a point, `0x10105011` |
| 5 | `npcRequestFollowSlot` | Walk to another slot, `0x10105041` |
| 6 | `npcRequestFollowPlayer` | Walk to the player, `0x10105021` |
| 7 | `npcRequestFollowTarget` | Walk to an actor named by the command, `0x10105021` |
| 8 | `npcRequestCircleSlot` | Circle around a slot, with a rotating offset |
| 9 | `npcRequestCirclePlayer` | Circle around the player |

The orbit requests keep an angle in tenths of a degree that wraps at 3600.
The request handlers belong to the slot system and are described with it
in [Field enemies and NPCs](field-enemies.md).

## Path search

### Breadth-first search over triangles

`pathAgentReplan` runs when the agent needs a path. It calls
`pathAgentFindPath`, which searches from the walker's triangle (`valueA`) to
the goal's triangle (`valueB`). The search is a plain **breadth-first
search** over the triangle graph: every triangle starts with the depth 1000,
which stands for "not reached". The start gets depth 0 and goes into
frontier list A. Each round walks the current frontier, looks at the three
neighbours of every triangle and gives each neighbour that has a larger
depth the current depth, adding it to the next frontier. The two frontier
lists swap roles every round.

The search ends when the goal triangle enters a frontier, or when a round
adds nothing (the goal cannot be reached from the start). It also ends with
a failure when the depth passes the limit given by the free scratchpad
space. A search does not weigh distances. It finds the path with the
fewest triangles, which is not always the shortest one in units.

### Building the path

After a successful search, the path is built backwards from the goal. The
code starts at the goal triangle with the final depth and looks, among its
three neighbours, for one with a smaller depth. That neighbour is the
previous triangle on the path. The waypoint between the two is the
**midpoint of their shared edge**, and its `w` is set to 0.5. The walker's
position becomes the first point and the goal's position the last, both
with `w` 1.0. The edge number of each crossing is kept in list B for the
next step.

```
path after the search, before pulling

  point 0      point 1        point 2        ...   point n
  walker   ->  midpoint of -> midpoint of -> ... -> goal
  w = 1.0      portal 1       portal 2              w = 1.0
               w = 0.5        w = 0.5
```

### String pulling

A path through edge midpoints zig-zags. The code then removes the
waypoints that are not needed, a technique usually called **string
pulling**. It works from the end of the path. Starting from the last point,
it looks for the earliest point that can be reached in a straight line: a
line from the current end point to a candidate is good when it crosses
every portal in between. The test is `probeCrossesEdgeXZ` with the
parameter window set to 0.2 to 0.8 by `pointScratchSet`. The line must
cross each portal edge inside its middle 60 percent, so the straight lines
keep a margin of a fifth of the edge length from the corners.

When the line from the end point to a candidate misses a portal, the point
just after the candidate is kept, it becomes the new end point, and the
search continues toward the start. The kept points are written backwards in
front of the end of the list, together with the triangle index of each
one. At the end the walker's position and triangle are put first.

```mermaid
flowchart TD
    A["pathAgentFindPath"] --> B{"start triangle<br/>= goal triangle?"}
    B -- yes --> C["path = walker, goal"]
    B -- no --> D["breadth-first search<br/>depth per triangle"]
    D --> E{"goal reached?"}
    E -- no --> F["return -1"]
    E -- yes --> G["walk back from the goal<br/>midpoints of shared edges"]
    G --> H{"3 points or more?"}
    H -- no --> I["path = walker, goal"]
    H -- yes --> J["string pulling<br/>window 0.2 to 0.8"]
    J --> K["walker first,<br/>kept corners, goal last"]
    K --> L{"count > maxNodes - 2?"}
    C --> L
    I --> L
    L -- yes --> F
    L -- no --> M["return point count"]
```

`pathAgentFindPath` returns pointers to the first kept point and its triangle
index, and the number of points. It returns -1 when the goal could not be
reached, when the scratchpad ran out, or when the path has more than
`maxNodes - 2` points, which is 106 with the buffers of the slot system.

### After the search

`pathAgentReplan` copies the path points into the agent's buffer
(`+0x4C`) and the triangle indices into `+0x50`. It clears the low half of
the avoidance word and the bit `0x20000`, sets the waypoint cursor to 0, the
last waypoint to `count - 1` and the path length `cursorB` to `count`. It
then calls `pathAgentShortcutReset`, which drops the path at once when the
goal can be reached in a straight line. It also calls `pathAgentShortcutTick` six
times. Since the search cleared `framesSinceSearch`, those calls only advance the
wait counter, and the first shortcut test comes 25 frames later. Bit `0x4`
is cleared.

When the search fails, the agent keeps no path: bit `0x4` is set, the bits
`0xE0000` are cleared (so it does not search again by itself), the cursors
and the avoidance word are cleared, and steering flag `0x800` is set. The
movement handler of section 1 reads that flag and stops the character or
re-plans (see [The steering flags](#the-steering-flags)).

## Walk tests

### The edge test

`probeCrossesEdgeXZ(probeStart, probeEnd, edgeStart, edgeEnd)` is the basic
test of the whole module. It works in the XZ plane only. It computes where
the line of the probe meets the line of the edge, as a fraction along each
segment. It returns 1 when the probe fraction lies between 0 and 1 and the
edge fraction lies inside the window set by `pointScratchSet`
(`gPointScratchX` and `gPointScratchY`). The window is 0 to 1 for the walk
tests and the avoidance, and 0.2 to 0.8 during string pulling.

`segmentPointDistanceSquaredXZ(start, end, point, closest)` is the second
basic test. It returns the squared XZ distance from a point to a segment and
writes the offset from the point to the closest point of the segment. The
avoidance and the room check use it.

### Is the way blocked

`probeSegmentBlocked(agent, probeFlags)` answers whether a straight walk
between two points stays on the walkable mesh. It runs the same kind of
breadth-first walk as the path search, but only through the triangles that
the probe line passes. It starts at a triangle chosen by the flags, follows
the neighbour of every edge that the probe crosses, and stops at the target
triangle. When the probe crosses a wall edge (one without a neighbour), the
way is blocked and the function returns 1.

The flags select the two end points:

| `probeFlags` | From | To |
| --- | --- | --- |
| `0x1000000` | Path point at the cursor | The walker |
| `0x2000000` | The last path point | The goal |
| `0x4000000 \| i` | Path point `i` | The walker |
| `0x8000000 \| i` | Path point `i` | The goal |
| `0x10000000 \| i` | Path point at the cursor | Path point `i` |
| `0x20000000` | The goal | The walker |
| anything else | The walker | The goal |

With the sign bit `0x80000000` the probe is run once, along the centre
line. Without it the probe is run twice, shifted to the left and to the
right of the centre line by the walker's radius times `scale`. The probe
then behaves like a corridor, so a gap that the centre line passes but the
body does not is reported as blocked. The scale is 0.5 after
`pathAgentSetGoal`, but every request handler of section 0 and the scripted
walk of `enepcNatives.c` call `pathAgentSetScale(slot, 0.2)` right after
it. In practice the corridor is the centre line plus and minus a fifth of
the body radius.

The visited marks of the walk use the generation bits described in
[The scratchpad work area](#the-scratchpad-work-area). The walk only needs
to know whether it has met a triangle before, so it never has to clear the
whole array between two calls.

### The validity check

When bit `0x10000000` is set, `pathAgentValidityCheck` checks once per
frame that the current way is still open. It alternates between two halves.
In the first half it probes from the current waypoint back to the walker,
or from the walker to the goal when there is no path. In the second half it
probes from the last waypoint to the goal, or from the goal to the walker.
Both use one centre line probe. When a probe is blocked, for example
because the goal moved behind a wall, the agent is marked as needing a new
path.

```mermaid
stateDiagram-v2
    [*] --> PhaseA: first frame
    PhaseA --> PhaseB: probe cursor point to walker<br/>or walker to goal
    PhaseB --> PhaseA: probe last point to goal<br/>or goal to walker
    PhaseA --> NeedsPath: blocked
    PhaseB --> NeedsPath: blocked
    NeedsPath --> [*]: bit 0x20000
```

### The shortcut check

When bit `0x100000` is set, `pathAgentShortcutTick` looks for waypoints that can
be skipped. The string pulling already removed the waypoints that the
search could see were unneeded, but the walker moves and other agents push
it aside, so a waypoint that was needed at the start may become
unnecessary on the way.

The check first waits: `framesSinceSearch` counts up to 31 after each path search.
From then on it tests one waypoint per frame, alternating between two
halves:

- The forward half (bit `0x200000`, `pathAgentShortcutForward`) walks a
  test index through the remaining waypoints and probes the corridor from
  the walker to that waypoint (flag `0x4000000 | i`). When the way is
  clear, the waypoints before it are dropped and the walker heads straight
  for it.
- The backward half (bit `0x400000`, `pathAgentShortcutBackward`) walks a
  second test index backwards from the end and probes from that waypoint to
  the goal (flag `0x8000000 | i`). When the way is clear, the waypoints
  after it are dropped.
- When only one waypoint is left, both halves test the corridor between
  the walker and the goal, and drop the path when it is clear.

After each step, `pathAgentShortcutReset` tests the corridor from the
walker straight to the goal and drops the whole path when it is clear.

A waypoint takes part only when its height lies inside a band around the
walker: its `y` must lie within the value at `+0x24` of the owner actor
plus or minus the value at `+0x14`. The source names them `center` and
`radius`. `+0x24` is the `y` of the actor's position and `+0x14` the
height of its body (see [Body shapes](#body-shapes)): 1.5 for a person and
8.0 for an E.S. A walker therefore only cuts across to waypoints that lie
less than one body height above or below its feet, which keeps it from
taking a shortcut to a waypoint on another floor of a stair or a ramp.

## Avoiding other walkers

### Obstacles that can be met

A path agent avoids two kinds of things: other path agents with the
avoidance bit `0x1000`, and **obstacle channels**. The slot system claims a
channel for every actor it binds (`obstacleClaim(actor, 0x3260)` in
`src/main/fieldAiSlots.c`), and one more for the player actor that the
stream writer follows (`gFieldAiWork.playerActor`, set by `fieldAiSetPlayerActor`
in `src/main/gameScene.c` with the actor that the camera is made to follow). The player and
every bound character are therefore obstacles, whether they think or not.

### Obstacle channels

A channel is a `0x40`-byte record. `ObstacleEntryView` gives its layout:

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `ObstacleVec` | `position` | Own copy of the position. `w` holds the radius |
| `+0x10` | `ObstacleVec` | `direction` | Own copy of a direction. `w` holds the squared radius |
| `+0x20` | `s32` | `syncedValue` | The collision triangle the obstacle stands on |
| `+0x24` | pointer | `positionRef` | The position that is really used, often inside the owner actor |
| `+0x28` | pointer | `directionRef` | The direction that is really used |
| `+0x2C` | `s32` | `active` | The claim flags. 0 marks a free channel |
| `+0x30` | pointer | `owner` | The owner actor, for the flag `0x200` |
| `+0x34` | 12 bytes | unknown | Not read in these files |

`obstacleClaim(source, flags)` takes the first channel with `active`
0, stores the flags in `active` and fills the rest from the source. The
kind in bits 4 to 7 and two switches decide how:

| Flags | Source | What is stored |
| --- | --- | --- |
| `0x70` with `0x100` | A link block of four pointers | A moving obstacle: position and direction pointers from the link, the triangle from its third word, the length of the direction as radius |
| `0x70` | A point and a direction | A moving obstacle with its own copies, triangle found with `UnduCheck` |
| `0x60` with `0x100` | A link block | A round obstacle: pointers from the link, the radius from `w` of the fourth vector |
| `0x60` with `0x200` | An actor | A round obstacle that follows the actor: position `+0x20`, the vector at `+0x50`, the triangle `+0x6A0` and the radius `+0x6CC` |
| `0x60` | A point | A fixed round obstacle with its own copy |

The flags `0x3260` that the slot system uses are a round obstacle that
follows an actor (`0x60 | 0x200`), with the avoidance bit `0x1000` and a
bit `0x2000` whose reader was not found. Each frame,
`obstacleSync` refreshes the channels: with `0x200` it copies
the owner's triangle and radius again, and with `0x100` it finds the
triangle with `UnduCheck`. `obstacleRelease` frees a channel by
clearing `active`. The slot system calls it before it claims a new one
for a binding.

### Finding the nearest contact

`pathAgentAvoid` runs for every live agent with the avoidance bit, unless
its avoidance word has the give-up bit `0x100000`. When the word has bit
`0x40000` (the last detour candidate was rejected), it skips the search and
goes straight to the next candidate. Otherwise it looks at the other 31
agents and at every active channel with the avoidance bit, and skips the
agent itself and the thing it walks to. For each one it measures:

- The height difference. An agent is skipped when the two walkers are
  further apart in height than the sum of the radii of their owners. The
  channels have no height test.
- The plane distance. Anything 8 units away or more (a squared distance of
  64) is skipped.
- The headings. Another agent is skipped when the dot product of the two
  headings is above 0. Only walkers that do not move roughly the same way
  count, so two walkers in a row do not block each other.
- The distance between the obstacle and the line the walker is about to
  walk: from the walker to the detour point (bit `0x10000`), to the current
  waypoint, or to the goal. The obstacle counts when it is closer to that
  line than the sum of the two radii.

Every obstacle that passes the tests is a **contact**. The nearest one by
plane distance becomes the obstacle to avoid, unless a detour is already
being tried. The function then writes the avoidance block (`+0x54`, inside
the path buffer):

| Offset | Contents |
| --- | --- |
| `+0x00` | The detour point, filled by the sidestep search |
| `+0x10` | The contact: the position of the obstacle |
| `+0x20` | Unit direction from the walker's line toward the obstacle, or the perpendicular of the direction to the obstacle when it stands right on the line. Its `w` is set to 1.0, which starts the sidestep search in mode 1 |
| `+0x30` | That direction times 1.2 times the walker's radius. Its `w` holds the side sign, which flips at each contact |
| `+0x40` | The obstacle's position again, with `w` 6.0, the start value of the step counter |

The second 16-bit word of `+0x58` receives the obstacle's triangle index.
For an agent it is computed from its triangle pointer. For a channel the
code writes 30000, a value no triangle has, when the channel stands on a
triangle.

### The sidestep search

`pathAgentSidestepStep` looks for a point beside the obstacle that the walker
can reach. The source reads the avoidance block through a second view,
`SidestepMotion`, in which the `w` of `+0x20` is the **mode** of the search,
`+0x30` is the step direction, the `w` of `+0x30` the side sign and `+0x40`
the moving candidate, with its `w` as step counter. Each call tests one
candidate:

1. The candidate moves sideways along the step direction. The sign flips
   at every call, so the candidates swing from one side to the other, and
   the swing grows with the counter. Mode 1 starts at the obstacle and
   swings with steps of `2 * (7 - counter)`. Mode 2 starts again at the
   contact point and swings with steps of `counter`. Mode 3 starts 5 steps
   behind the walker, away from the obstacle, and swings with steps of
   `16 - counter`.
2. The collision probe `UnduCheck` moves a point from the walker's position
   to the candidate, using `sPathCollision` as collision object with the
   attribute mask `0x4001` and the walker's triangle. It returns the ground
   height at the end, or -1000 when the move left the ground.
3. When there is ground, the candidate gets that height and is copied into
   the detour point. Its triangle index goes into the first word of
   `+0x58`, and bit `0x10000` is set while bit `0x40000` is cleared. When
   there is no ground, bit `0x40000` is set.
4. In mode 2 a successful candidate also sets bit `0x40000000` for an odd
   counter and bit `0x80000000` for an even one. Each bit is set only once:
   the step tests it before it sets it. No other code reads the two bits,
   so they have no effect on the walk.
5. The counter goes up by one. Past 10, mode 1 goes to mode 2, mode 2 goes
   to mode 3 and adds one to the **round counter** in the low 12 bits of
   the avoidance word, and mode 3 sets bit `0x200000`.

```mermaid
stateDiagram-v2
    [*] --> Mode1: new contact<br/>counter 6
    Mode1 --> Mode1: swing around<br/>the obstacle
    Mode1 --> Mode2: counter past 10<br/>restart at the contact, counter 1
    Mode2 --> Mode2: wider swing
    Mode2 --> Mode3: counter past 10<br/>start behind the walker,<br/>round counter + 1
    Mode3 --> Mode3: swing back
    Mode3 --> Exhausted: counter past 10<br/>bit 0x200000
    Exhausted --> [*]
```

### The room check

A candidate with ground is not yet a detour. On the next frame
`pathAgentAvoid` measures the obstacles against the line from the walker
to the candidate. When the line still meets an obstacle, the search goes on
with the next candidate. When it meets none, the probe sets bit `0x80000`
to ask for a room check.

`pathAgentDetourCheck` runs that check through `pathAgentDetourWallNear`.
It floods the triangles breadth-first from the walker's triangle until it
reaches the candidate's triangle, and for every wall edge and every corner
it meets it measures the distance to the line from the current waypoint to
the detour point (`segmentPointDistanceSquaredXZ`). When a wall comes
closer than the walker's body radius (`rangeSquared`), the function returns
1.0 and the candidate is rejected with bit `0x40000`. Otherwise it returns
0.0 and the detour is accepted: bit `0x20000` is set and `0x10000` cleared.

### The avoidance word

All this state lives in the word at `+0x78`:

| Bits | Meaning |
| --- | --- |
| `0xFFF` | Round counter of the sidestep search |
| `0x10000` | A candidate with ground was found and is being checked |
| `0x20000` | A detour is in use. The steering aims at the detour point |
| `0x40000` | The last candidate was rejected, try the next one |
| `0x80000` | A room check is requested |
| `0x100000` | Give up. The agent will plan a new path |
| `0x200000` | The candidates of all three modes are used up |
| `0x40000000`, `0x80000000` | A candidate was found on the odd or even side in mode 2 |

At the end of each call the probe tidies the word. When nothing was met
and no detour is in use, the low bits are cleared. When nothing was met and
a detour is in use, the detour is dropped. When the round counter has
reached 2 while any high bit is set, the probe gives up with bit
`0x100000`. Bit `0x200000` clears every high bit, so the next contact
starts a new search with the round counter kept.

The detour ends in `pathAgentWaypointStep`: when half the distance from
the walker to the detour point is less than the body radius, the high half
of the word is cleared and the walker turns back to its path.

```mermaid
flowchart TD
    A["contact on the line<br/>to the waypoint"] --> B["pathAgentSidestepStep<br/>next candidate"]
    B --> C{"ground at<br/>the candidate?"}
    C -- no --> B
    C -- yes --> D["0x10000<br/>measure the line<br/>to the candidate"]
    D --> E{"obstacle on it?"}
    E -- yes --> B
    E -- no --> F["0x80000<br/>room check"]
    F --> G{"wall within<br/>one radius?"}
    G -- yes --> B
    G -- no --> H["0x20000<br/>walk to the detour point"]
    H --> I{"detour point<br/>reached?"}
    I -- yes --> J["back to the path"]
    I -- no --> H
    B --> K{"two rounds<br/>without success?"}
    K -- yes --> L["0x100000 give up<br/>plan a new path"]
```

## Steering output

### The waypoint cursor

`pathAgentWaypointStep` moves along the path. While a detour is in use it
only waits for the detour point, as described above. Otherwise, when the
agent has a path, it measures the plane distance from the walker to the
current waypoint. Closer than the body radius, the cursor moves to the
next waypoint, and at the last waypoint the path is dropped (`cursorB`
becomes 0) so that the walker goes straight to the goal. The waypoint
index wraps at `+0x6C` (108), the capacity of the buffer.

### The heading

`pathAgentSteer` turns all of this into one direction:

1. It counts the frame in `cursorA`. At 1000 frames it stops counting and
   sets steering flag `0x1000`.
2. When bit `0x4` of the avoidance word is set, the heading and the
   output are zeroed and nothing else happens. That bit lies inside the
   round counter of the sidestep search, and no other writer of it was
   found.
3. With a detour in use, the wanted direction points to the detour point.
4. Without a path, it points straight to the goal. `cursorA` is reset,
   since walking straight to the goal is not lost time. When the squared
   distance is less than the arrival distance squared (`+0x64`), the
   direction is zero and steering flag `0x200` is set. On the first frame
   the agent bit `0x40000` is set. On the later frames, when the wanted
   direction points against the current heading (negative dot product),
   the walker has passed the goal: the heading is zeroed and steering flag
   `0x2000` is set.
5. With a path, it points to the current waypoint.
6. The direction is normalised in XZ. With the agent bit `0x4000` the
   heading (`+0x20`) moves toward it by `scale` (0.2 with the request
   handlers) and is normalised again. Without it the heading is the
   direction. The heading is copied to the output at `+0x90`.

The heading at `+0x20` keeps the last direction between frames. With the
blend, a walker that must turn sharply turns over several frames, and the
avoidance can compare the headings of two walkers.

### The steering flags

The word at `+0xA4` reports to the movement handlers. It is cleared by
`pathAgentGoalUpdate` at the start of every update, so each flag
describes the current frame:

| Bit | Set by | Meaning |
| --- | --- | --- |
| `0x200` | `pathAgentSteer` | The walker has arrived at the goal |
| `0x800` | `pathAgentReplan` | No path to the goal exists |
| `0x1000` | `pathAgentSteer` | The walker has spent 1000 frames on path waypoints |
| `0x2000` | `pathAgentSteer` | The walker went past the goal |
| `0x4000` | `pathAgentsTick`, `pathAgentSetGoal` | The walker waits for its turn to search a path |

`pathAgentSteerOutput` returns the address of `+0x90`. `slotCacheFill`
stores it in the slot cache every frame, and the movement handlers of
section 1 read the direction and the flags from there. The follow handler
`npcSteerAlongPath` (kind 24) stops the walker when any of the
flags `0x4A00` is set, and asks for a new path with `pathAgentRequestReplan`
when it sees `0x800`.

### Re-planning

An agent plans a new path when bit `0x20000` of its agent bits is set.
Five things set it:

- `pathAgentReset` and `pathAgentSetGoal`, for a new walker or goal.
- `pathAgentQueueOffset`, for a new goal offset.
- The validity check, when the way to the waypoint or the goal is blocked.
- The avoidance, when it gave up.
- `pathAgentRequestReplan`, called by the follow handlers of
  `src/main/fieldAiSlots.c` after a failed search, and by
  `xenoActorClearResetFlags` in `src/main/enepcNatives.c`.

## Lengths

`pathAgentRemainingLength(index)` returns the length of the way that is left.
With a path it adds the distance from the walker to the current waypoint,
the lengths between the remaining waypoints and the distance from the last
waypoint to the goal. The count of remaining waypoints wraps around the end
of the point array, like the cursor. Without a path it is the straight
distance from the walker to the goal. The scripted walk of `enepc.move`
reads it to know how far the actor still has to go.

`pathAgentGoalDistance(index)` always returns the straight distance from the
walker to the goal. The follow handler that keeps a distance (kind 25)
compares it with its two thresholds. Both functions return 0 for an agent
that is not in use and active.

## Agent functions

The small functions at the end of `src/main/pathAgent.c` are the
interface of the agents to the rest of the game. All of them take an agent
number, which the slot system keeps in `channelHandle` of each binding.

| Function | What it does | Callers |
| --- | --- | --- |
| `pathAgentSystemInitBuffer(buffer)` | Sets up the 32 agents and 128 channels in a buffer, returns the end of the tables | `slotMemoryLayoutInit` |
| `pathAgentSystemInit()` | The same with `auxBufferGet` and 32 channels | none found |
| `pathAgentAllocate(buffer, count)` | Takes a free agent and ties it to a path buffer | `slotMemoryLayoutInit` |
| `pathAgentReset(index)` | Clears the cursors, sets `0x20002` | `slotBindingClaimFirst` |
| `pathAgentSetGoal(index, owner, link, kind, radius)` | Sets walker and goal | the section 0 requests, `npcScriptedMoveUpdate` |
| `pathAgentSteerOutput(index)` | Address of the steering output | `slotCacheFill` |
| `pathAgentQueueOffset(index, offset)` | Starts a goal offset | the orbit requests |
| `pathAgentStoreOffset(index, offset)` | Replaces the goal offset | the orbit requests |
| `pathAgentSetOffsetTurns(index, on)` | Turns the offset with the goal's facing, or not | the orbit requests |
| `pathAgentEndOffset(index)` | Ends a goal offset and makes the saved goal current again | none found |
| `pathAgentRequestReplan(index)` | Asks for a new path | the follow handlers, `xenoActorClearResetFlags` |
| `pathAgentSetScale(index, scale)` | Sets the probe width and blend factor | the section 0 requests, `npcScriptedMoveUpdate` |
| `pathAgentSetLimit(index, limit)` | Writes `+0x68` | none found |
| `pathAgentRemainingLength(index)` | Length of the way left | `npcScriptedMoveUpdate` |
| `pathAgentGoalDistance(index)` | Straight distance to the goal | the follow handlers |
| `pointSegmentGetLinkedSegment(index)` | Address of the path buffer | none found outside the file |
| `obstacleClaim(source, flags)` | Claims an obstacle channel | the slot system |
| `obstacleRelease(channel)` | Frees an obstacle channel | the slot system |

## Command sections

### Sections and records

The behaviour of a character with a runtime is written down as **command
records** in its 1280-byte command buffer. The buffer is divided into ten
**sections**. Section `n` starts at the sum of the first `n` bytes of
`gSectionOffsetBytes` (`accumulateTableBytes` in
`src/main/fieldAiSlots.c`), which holds the sizes 64, 80, 64, 64, 64,
64, 64, 112 and 64. `slotSectionGet(slot, 0, n)` returns the record of
section `n`. Every record has a 16-byte head whose halfword at `+0x0C`
is the **record kind** and whose halfword at `+0x0E` is a done flag that
the handlers set and the behaviours test.

| Section | Offset | Size | Contents | Record kinds |
| --- | --- | --- | --- | --- |
| 0 | 0 | 64 | The goal of the path agent | 1 to 9, see [Who sets a goal](#who-sets-a-goal) |
| 1 | 64 | 80 | How the body moves | 22 to 28 |
| 2 | 144 | 64 | Which motion plays | 19, 20, 21 |
| 3 | 208 | 64 | How the body turns | 14 to 17 |
| 4 | 272 | 64 | Where the eyes look | 11, 12 |
| 5 | 336 | 64 | Noticing the player | 18 |
| 6 | 400 | 64 | Contact actions with other slots | 29 |
| 7 | 464 | 112 | The behaviour program and its parameters | 30 to 40 |
| 8 | 576 | 64 | The order of the script-controlled mode: a scripted move, or the talk counters | not a command |
| 9 | 640 | rest | The waypoints of a patrol | not a command |

The records are written with a small set of primitives in
`src/main/fieldAiSlots.c`: `slotRecordOpen(slot, 0, section, kind)`
starts the record of section 0 (the first call of a set), and
`slotRecordOpenAt` starts one of another section. `slotRecordAppendSubBlock`
copies a 16-byte vector (or zeros for a null pointer), and `slotRecordPutFloat`,
`slotRecordPutWord` and `slotRecordPutHalfword` append values. `slotRecordFlushNoop`
ends a record and does nothing else. A behaviour always rewrites sections 0
to 6 together, so that the character never mixes the movement of one plan
with the motion of another.

### Building the handlers

Writing the records has no effect by itself. The behaviour marks the slot
by setting bit 1 of the halfword at `+0x0E` of its binding (the field
`doneFlag` of the `BindingFlagsBlock` view). At the end of
`slotRunCallbacks`, `slotEndSelectorUpdate` sees the mark and calls
`slotSetValueSelector`, which clears the handler table, installs the
request handler of section 0 (`slotSelectMovementRequest`) and calls
`slotBuildSectionHandlers`.

`slotBuildSectionHandlers(binding)` walks sections 1 to 9 and installs a
handler and its record for each section into the runtime table at `+0x18`
(eight pairs of handler and argument):

| Kind | Handler | Section | What it does |
| --- | --- | --- | --- |
| 11 | `npcHeadLookAtPoint` | 4 | Look at the point of the record |
| 12 | `npcHeadLookAtSlot` | 4 | Look at a slot, or at the player for 1000 |
| 13 | `npcTurnWithSpeed` | 3 | Turn toward a heading at a rate from the record |
| 14 | `npcTurnThreeTimesSpeed` | 3 | Turn toward the walking direction, at a rate from the speed |
| 15 | `npcTurnTowardSlot` | 3 | Turn toward a slot, or the player for 1000 |
| 16 | `npcTurnTowardTarget` | 3 | Turn with the speed, or toward the target when standing |
| 17 | `npcTurnToFixedAngle` | 3 | Turn toward a fixed angle |
| 18 | `npcSenseCheck` | 5 | Test whether the character notices the player |
| 19 | `npcMotionBySpeed` | 2 | Stand, walk or run motion from the speed |
| 20 | `npcMotionForFrames` | 2 | Play one motion for a number of frames |
| 21 | `npcMotionForFramesBySpeed` | 2 | Like 19, with the motion numbers of the record |
| 22 | `npcSteerStand` | 1 | Stop |
| 23 | `npcSteerStep` | 1 | Move along the facing direction |
| 24 | `npcSteerAlongPath` | 1 | Follow the path agent's steering output |
| 25 | `npcSteerAlongPathSlowing` | 1 | Follow the path agent and keep a distance |
| 26 | `npcSteerStraightToPoint` | 1 | Walk straight to a point |
| 27 | `npcSteerToTarget` | 1 | Walk straight to a point, done when close |
| 28 | `npcSteerAroundEllipse` | 1 | Move along an arc around a centre |
| 29 | `npcReactionRuleCheck` | 6 | Act when another slot comes close |

A kind outside this list leaves the entry empty. For section 7 the function
calls `slotInstallBehaviour` instead, which installs the behaviour
program into the last entry of the table (`+0x50` of the runtime), so the
behaviour runs after every other handler of the slot. The call passes only
the binding, and the program record that `slotInstallBehaviour` reads
as its second argument is whatever the caller left in the second argument
register. The handlers themselves live in `src/main/fieldAiSlots.c` and
are described in [Field enemies and NPCs](field-enemies.md). The summary in
the table is what this page needs to read the behaviours.

```mermaid
sequenceDiagram
    participant B as Behaviour program
    participant S as Command buffer
    participant E as slotEndSelectorUpdate
    participant H as Handler table
    participant A as Path agent
    B->>S: write sections 0 to 6
    B->>S: set doneFlag of the binding
    E->>S: read section 0
    E->>H: request handler (unk_10)
    E->>H: slotBuildSectionHandlers
    Note over H: next frame
    H->>A: request handler calls pathAgentSetGoal
    A->>H: steering output at +0x90
    H->>H: movement, motion, turning
    H->>B: behaviour program runs last
```

### Noticing the player

Section 5 decides whether the character has seen the player. Its record
(kind 18) holds three floats: an angle, a radius and a limit. Each frame
`npcSenseCheck` clears the record's done flag and sets it again when
the player stands in the same height range as the character and either:

- is within the radius, inside a cone of the given half-angle in front of
  the character, and visible in a straight line according to the line test
  `walkMeshSegmentClear`, or
- the slot has the bit `0x02000000`, the distance value is within the limit
  and the scene model has the flag `0x8000`.

A last test clears the result when the character's display model and the
scene model disagree on the flag `0x100`. Nobody notices the player while
the pending count `gWarningOffFrames[0]` is not 0 (`warningOffFramesGet`).
The script native `warningOff` (`scriptWarningOff` in
`src/main/sbRuntimeNatives.c`) sets that count, and so does
`playerRebuild` in `src/main/playerSpawner.c` with the value 3.

`fieldAiFrameUpdate` counts the pending count down by one each frame
(it is the word at `+0x38` of `gFieldAiWork`), so a script gives the
player a grace time of a number of frames. [Field enemies and
NPCs](field-enemies.md) calls it the warning counter.

The behaviours read the result through `npcNoticeState`, which
reports this noticing state. With the slot bit
`0x02000000` it returns 2 when the player is noticed and 1 when not, or 0
when the section has no record. Without that bit it returns 4 and 3. Each
behaviour reacts to the value 2 with a chase, and only the patrol reacts to
the value 4. The bit comes from bit 0 of the emit flags of
`slotSetBehaviour`, which `enepc.setAlgoType` sets when the scene
model has kind 4.

### Waiting for the handlers

Two more helpers read the done flags. `npcMotionDone` returns 1
when the motion of section 2 has finished. The record of section 1 sets its
done flag when the body has arrived, and the behaviours read it directly
through the runtime view (`steeringRecord` and `senseRecord` of
`SlotBehaviourView`, both pointers into the command buffer). `npcChaseShouldEnd`
returns 1 when the player is further than the behaviour's leash radius
(`+0x2C`) from the character in 3D, or when the pending count is not 0. It
is the "give up the chase" test of every behaviour.

`npcRaiseWarning` sets bit 2 of `gFieldAiWork.frameRequests`, which
`fieldAiFrameUpdate` turns into the value 8 of `gFieldAiWork.flags`
on the next frame and then clears. Every behaviour calls it on each frame
of a chase. `warningEffectUpdate` in `src/main/gameLoop.c` reads it
through `fieldAiWarningOn` and keeps the screen effect `0x10064024` alive while
it is set, which is the warning that an enemy is chasing the player. The
warning is described in [Field enemies and NPCs](field-enemies.md).

## The behaviour record

Section 7 holds the behaviour. `slotSetBehaviour(slot, kind, percent,
flags)` in `src/main/npcBehaviourSetup.c` writes it when a script gives a
character a behaviour (`enepc.setAlgoType`). It writes a standing request
into section 0, and into section 7 the behaviour kind, the actor's current
position as home, its yaw and `percent / 100` as area radius. Then
`slotBehaviourParamsReset` fills in the defaults. The script native
`enepc.setParams` changes them afterwards through `slotSetBehaviourParams`.
The source reads this record through the view `BehaviourRecord`:

| Offset | Type | Name | Default | Meaning |
| --- | --- | --- | --- | --- |
| `+0x04` | `s32` | `variant` | | Switch of some programs: patrol back and forth, orbit instead of follow, return home |
| `+0x0C` | `u16` | kind | | The behaviour kind, 30 to 40 |
| `+0x0E` | `u16` | `state` | 0 | State of the program |
| `+0x10` | `Vector4` | `vector10` | actor position | Home point |
| `+0x20` | `f32` | `homeFacing` | actor yaw | Home facing |
| `+0x24` | `f32` | `territoryRadius` | `percent / 100` | Area radius |
| `+0x28` | `f32` | unknown | 6.0 | Not read by the programs of this page |
| `+0x2C` | `f32` | `giveUpDistance` | 10.0 | Leash radius of a chase |
| `+0x30` | `f32` | `walkSpeed` | 0.02 | Walking speed |
| `+0x34` | `f32` | `runSpeed` | 0.11 | Running speed |
| `+0x38` | `f32[3]` | `senseValues` | 0.785, 5.0, 8.0 | Noticing parameters: half-angle of the cone (pi/4), radius, limit |
| `+0x44` | `s16` | `firstPause` | 30 | Frames of the idle motion 0 |
| `+0x46` | `s16` | `legsPerPause` | 2 | Moves before an idle pause |
| `+0x48` | `s16` | `secondPause` | 100 | Frames of the idle motion 4 |
| `+0x4C` | `s16` | `stepCount` | 0 | Moves since the last pause |
| `+0x50` | 16 bytes | `subBlock` | | Program data: ellipse centre and shape, patrol index and count, guard target |
| `+0x60` | `f32` | `value60` | | Program data: ellipse angle, arc speed |
| `+0x64` | `s32` | `value64` | | Program data |

The idle frame counts become the end
of the motion range. A value of -1 means "the whole motion", resolved by
`actorMotionLength`.

The emitter maps the script's behaviour number to the record kind:

| Script kind | Record kind | Program | Notes |
| --- | --- | --- | --- |
| 1 | 30 (`0x1E`) | `npcBehaviourWander` | Wander |
| 2, 3 | 32 (`0x20`) | `npcBehaviourStand` | Stand. Kind 2 sets the preset flag B |
| 4, 5 | 33 (`0x21`) | `npcBehaviourPatrol` | Patrol. Kind 5 sets the preset flag B |
| 6 | 31 (`0x1F`) | `npcBehaviourEllipse` | Walk around an ellipse |
| 7 | 34 (`0x22`) | `npcBehaviourPoseRoute` | Move through a list of entries |
| 8, 9 | 35 (`0x23`) | `npcBehaviourFollowLeader` | Stay near the player or a slot. Kind 9 sets flag B |
| 10 | 36 (`0x24`) | `slotBehaviourNoop` | Nothing |
| 11 | 37 (`0x25`) | `npcBehaviourHide` | Keep out of sight of the player |
| 12 | 38 (`0x26`) | `slotBehaviourNoopSecond` | Nothing |
| 13 | 39 (`0x27`) | `npcBehaviourVisitOthers` | Go and talk to other characters |
| 14 | 40 (`0x28`) | `npcBehaviourRoundTrip` | Not written by the emitter. The spawners write it as the default |

Script kind 0 writes nothing and kind 14 is accepted but writes no record.
Kind 40 comes from the spawners, see [Round trip (40)](#round-trip-40).

## The record writers

Every behaviour step writes a full set of sections through one of ten
writers in `src/main/slotBehaviours.c`. They read the behaviour
record and a few working fields of the runtime (the **subject**, the
`BehaviourWork` view of the scratchpad runtime): `value5C` is the speed,
`rangeStart` and `rangeEnd` the motion and its frame count, `recordFormat`
a selector, `value50` and `value60` an angle and a rate, and the vector at
`+0x00` a target point. The table lists what each writer puts in sections
0 to 6. "Noticing" means section 5 gets a kind 18 record with the three
noticing parameters when the slot has bit `0x02000000`, and an empty record
otherwise.

| Writer | 0 Goal | 1 Movement | 2 Motion | 3 Turning | 4 Eyes | 5 | 6 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `behaviourWriteRandomPointStep` | 2 none | 26 to a random point at `value5C` | 19 by speed | 14 | none | noticing | 29 |
| `behaviourWriteArcStep` | 2 none | 28 arc around `subBlock`, speed, `value60`, `value64` | 19 | 14 | none | noticing | 29 |
| `behaviourWriteGoToPointStep` | 2 none | 27 to the point at `+0x00` | 19 | 14 | none | noticing (always) | 29 |
| `behaviourWriteFollowAgentStep` | 4 to the point at `+0x00` | 24 follow the agent | 19 | 14 | 11 look at the point | noticing | 29 |
| `behaviourWriteFollowSlotStep` | 6 to the player (`recordFormat` 1000) or 5 to a slot | 24 follow the agent | 19 | 14 | 12 look at the same | none | 29 |
| `behaviourWriteFollowAtDistanceStep` | 6 to the player or 5 to a slot (`value58`) | 25 follow at a distance | 19 | 16 | 12 look at the same | none | 29 |
| `behaviourWriteOrbitStep` | 9 orbit the player or 8 orbit a slot | 25 follow at a distance | 19 | 14 | 12 look at the same | none | 29 |
| `behaviourWriteStandRangeStep` | 1 stand | 22 stop | 20 motion `rangeStart` for `rangeEnd` frames | none | none | noticing | 29 |
| `behaviourWriteStandFaceStep` | 1 stand | 22 stop | 20 motion `rangeStart` for `rangeEnd` frames | 15 face the player or 17 face `value50` | none | noticing | 29 |
| `behaviourWriteStepToPointStep` | 1 stand | 23 at `value5C` | 21 with the range | 14 | none | noticing | 29 |

The goal records of kinds 4, 5 and 6 carry the character's own body radius
(`value10` of the actor) as arrival distance, so the agent stops when the
bodies are about to touch. The writers that start a move set bit 30 of the
binding flags and clear bit 31. The range and mode writers clear both and
then refresh the character's ground triangle with `UnduCheck`.
`behaviourWriteOrbitStep` sets both bits and writes one plus the number
of the slot it orbits into bits 8 to 15, or 0 when it orbits the player
(`value58` 1000). Bit 30 is the moving bit, and bit 31 says that bits 8 to 15 name a
slot that this character does not push, as described in
[Push kinds](#push-kinds).

`behaviourWriteRandomPointStep` is the wander step. It picks a random point
within `(area radius - body radius) * 0.99` of the home point with
`vectorRandomOffsetXZ`, moves a probe from the home point to it with
`UnduCheck` to put it on the ground, and checks with `bodyPositionClear`
that no body stands there. It tries up to ten times and keeps the last
point. The walk itself goes straight, without the path agent.

## Bodies and pushes

### Body shapes

Besides the path agents, `src/main/slotBehaviours.c` holds the body
tests between the characters and objects of the slot table. A slot binding
whose `bindingBits` have `0x10000000` (in use) and the low nibble 1, and not
`0x10000`, has a **body**. The word at `+0x04` of the binding points to the
actor, and the source reads the actor's shape through the views
`ScanEntry` and `RadiusEntry`:

| Actor offset | Name | Meaning |
| --- | --- | --- |
| `+0x04` | `kind` | Shape: 0 is an upright cylinder, 1 a box turned around the vertical axis |
| `+0x10` | `radius` | Radius of the cylinder, or half width of the box |
| `+0x14` | `value14` | Height of the body above its base |
| `+0x18` | `value18` | Half depth of the box |
| `+0x1C` | `value1C` / `altRadius` | A margin added to the box, and the radius used for a box in the clear test |
| `+0x20` | `center` | Base point of the body, which is the actor's position |
| `+0x54` | `value54` | Yaw of the box |

Two bodies can touch only when their height ranges overlap: from the base
point to the base point plus the height.

### Push kinds

`slotBodyScanNext(cursor, kind)` walks the 128 bindings from a cursor and
returns the next body together with its **push kind**, which says how a
moving body reacts when it runs into it:

| Binding bits | Push kind | Meaning |
| --- | --- | --- |
| `0x20000000` or `0x500000` | 0 | Solid. The mover slides along it |
| `0x40000000` without `0x80000000` | 1 | A moving character. Both bodies are pushed |
| `0x40000000` and `0x80000000`, bits 8 to 15 not 0 | 1 | The same |
| `0x40000000` and `0x80000000`, bits 8 to 15 zero | 3 | A moving character that gives way completely |
| none of these | 2 | A standing character. The mover slides along it |

Bit 30 (`0x40000000`) is the **moving bit**. The record writers that start
a move set it and the writers that make the character stand clear it, so a
walking character is pushed aside while a standing one is an obstacle.
With bit 31, bits 8 to 15 hold one plus the number of a slot whose body
this character does not push. `behaviourWriteOrbitStep` puts the slot it
orbits there, so a character circling another does not shove it.

The binding bit `0x100000` marks a slot whose runtime callback has been
replaced (`slotArmTalkHandler`, `slotInstanceInit` and
`slotArmReactionHandler` in `src/main/fieldAiSlots.c`, used for talking
and for contact actions), and `0x400000` a slot paused by `enepc.pause`
(`slotBeginScriptControl`). Such a slot counts as solid, so a character
that talks or is paused cannot be pushed away. The bit `0x200000` marks a
character stunned by a trap. When `characterStunStart` starts the stun,
`slotArmResetPath` in `src/main/fieldAiSlots.c` sets the bit (unless
`0x100000` is already set) and installs the callback
`slotRecordClearVector`, which clears the movement vector of the slot every
frame, so the character stands still. When the 300 frames of the stun are
over, `slotClearResetPath` removes the callback and the bit (see
[Field: Traps](field.md#traps)). `slideSweepSlotPush` tests it together
with `0x100000`: a moving slot with a lower number than the mover is
skipped unless it has one of the bits `0x100000`, `0x200000` and
`0x400000`.

### Characters pushing each other

`slideSweepSlotPush(out, subject, dir)` is called by the movement handlers
of section 1 with the step of the frame. It does nothing unless the slot
itself is moving (bit 30 set, `0x10000` clear). It adds the step to the
position and tests every other body: a cylinder with
`xzSegmentRangeTest` (the two radii added), a box with `xzBoxSegmentPush`.
Both return the vector that moves the body out of the other shape. For
each hit it records the slot in `hitSlot` of the runtime and then:

- Against a solid or standing body, the whole push goes to the mover.
- Against a moving body that is not a special slot, the push is shared.
  The mover takes the push times the scale of its type (`+0x1C` of its
  type information) and the other character's target position is moved
  the other way by the push times its own weight (`w` of its push vector).
  The other character's owner remembers who pushed it in `hitHandle`.
- A moving body whose slot number is below the value kept in `gFieldAiLastMover`
  is skipped unless it has one of the bits `0x100000`, `0x200000` or
  `0x400000`. At the end of the test `gFieldAiLastMover` receives the current slot
  number. The effect is that a pair of walkers that was already resolved
  this frame is not pushed a second time.

When anything was hit, `out` becomes the step plus all pushes. The handler
then calls `behaviourClampToArea`, which keeps the result inside the
behaviour's area. Its block reads the behaviour record at `+0x80` of the
runtime (home point `+0x10`, area radius `+0x24`) and the actor at `+0xA0`
(body radius `+0x10`, position `+0x20`). When the new position (actor
position plus step) is further than the area radius minus the body radius
from the home point, it is pulled back onto that circle. The maths runs on
the vector unit and amounts to a normalise and a scale of the offset from
the home point. When the area is smaller than the body, the step is taken
as it is.

### The player's slide

`actorSlideMove(out, actor, dir, hit)` does the same work for the player.
The player's walk modes call it every frame in `src/main/playerController.c`
(`playerWalkModeUpdate`, `playerModeOneUpdate`), after the map probe and
before `UnduCheck` puts the player on the ground. It walks the bodies with
`slotBodyScanNext` and treats each push kind differently:

- Kind 0 (solid) and kind 2 (standing character): the player slides. The
  push is added to a slide sum and to the test position.
- Kind 3: the player walks on and the character is pushed out of the way
  completely.
- Kind 1: the character's push weight `w` decides. The player is pushed
  back by `w` times the push (unless bit 1 of the scene bits is set, then
  not at all), and the character by `1 - w` times the push. The
  character's owner gets `hitHandle` 1000, which stands for "the player".

The first body hit that is not solid is stored in `hit`, with the hit point
turned into the player's local frame (by the player's yaw) and into the
body's frame (by the body's yaw). The callers use it to know who the
player bumped into.

At the end, when the pushes point against the step (negative dot product)
the step gets both the pushes and the slides, otherwise only the slides.
The result is never longer than the step itself. When the player stands in
a map flag area of type `0x200` with bit 3 set, `elevatorBoxPush` adjusts
the step as well (see [Maps and collision](maps-and-collision.md)). The
function returns 1 when anything was hit.

When the player has a **guide segment** (a pair of point indices in
`slideSegments` of the player state, into the points of `colliderTable`),
the slides are bent. `slideDisplacementGet` takes the direction from
the closest point of the segment to the player, and when a push points
against it, the push is scaled by the size of the dot product minus 0.2,
clamped to the range 0.2 to 0.8. The player is then pushed along rather
than across the guide.

```mermaid
flowchart TD
    A["actorSlideMove(out, actor, dir, hit)"] --> B["position + dir"]
    B --> C["slotBodyScanNext"]
    C --> D{"heights overlap and<br/>shapes touch?"}
    D -- no --> C
    D -- yes --> E{"push kind"}
    E -- "0 or 2" --> F["slide sum += push"]
    E -- 3 --> G["push the character away"]
    E -- 1 --> H["player += w * push<br/>character -= (1 - w) * push"]
    F --> C
    G --> C
    H --> C
    C -- "no more bodies" --> I["out = dir + slides (+ pushes)<br/>no longer than dir"]
    I --> J{"map flag area 0x200?"}
    J -- yes --> K["elevatorBoxPush"]
    J -- no --> L["return hit"]
    K --> L
```

### Ground height and free spots

`standingHeightGet(probe)` answers on which height an actor stands. It
looks for a body under the probe actor: a cylinder whose radius times 0.9
(plus 0.9 times the probe's own radius) covers the probe, or a turned box
that contains it (`isOtherCenterInRotatedBox`), and whose top lies above
the probe's base while its base lies below. The first one found gives the
height of its top (base plus height). A cylinder with radius 0 does not
count. Without such a body the height comes from `UnduCheck` on the map,
and when the map probe misses (-1000) the probe's own height is kept. The
callers are the objects placed on a map: `breakablePart.c`,
`treasureBoxHandlers.c`, `pickupHandlers.c` and `playerSpawner.c` use it so
that a character or an object can stand on a crate, a table or another
object (see [Map units](map-units.md)).

`bodyPositionClear(position, subject)` checks that a point is free. It
returns 0 when the point lies within the radius of the player (the first
entry of its block, `+0x9C` of the runtime, is the target actor), or within
the radius of any body in the slot table (the cylinder radius for kind 0,
`altRadius` for kind 1). The wander uses it so that it never picks a point
where somebody stands.

## The behaviour programs

### Shared pattern

All programs are small state machines on the `state` field of the
behaviour record. They run once per frame as the last handler of the slot,
find their runtime with `fieldAiWorkBlockGet` and switch on the state. A state
either waits (for an arrival, for the end of a motion, for the player) or
writes a new set of records with one of the writers, marks the slot for a
handler rebuild and moves to the next state.

Most programs share the same **reaction to the player**. While the
character goes about its business, a noticing record in section 5 watches
the player. When it reports the player (`npcNoticeState` returns
2), the program writes a mode record that stops the character, turns it to
face the player and plays motion 3, the "noticed" motion, for its full
length. When that motion is over, a state record sends the character
running to the player at running speed through the path agent, and looks
at the player. Each frame of this chase calls `npcRaiseWarning`, which
keeps the chase warning on screen. When the
player gets further away than the leash radius (`npcChaseShouldEnd`), a
range record makes the character stand and play the idle motion 0 for
`value44` frames, and then the program goes back to its normal work.

```mermaid
stateDiagram-v2
    Work --> Noticed: player noticed<br/>mode record, motion 3
    Noticed --> Chase: motion over<br/>state record, run to the player
    Chase --> Pause: player beyond the leash radius<br/>range record, idle motion 0
    Pause --> Work: idle over
```

### Wander (30)

`npcBehaviourWander` makes a character stroll around its home point.

| State | Waits for | Then |
| --- | --- | --- |
| 0 | nothing | Picks a free random point in the area and walks there at walking speed (`behaviourWriteRandomPointStep`). Goes to 1 |
| 1 | the player, or the arrival | Noticed: motion 3 facing the player, goes to 2. Arrived: counts the move. After `stepLimit` moves it picks an idle (`npcPickPauseFrames`) and writes a simple record, goes to 4. Otherwise it picks the next point and stays |
| 2 | end of motion 3 | Runs to the player, goes to 3 |
| 3 | the player leaving the leash | Stands with idle motion 0 for `value44` frames, goes to 4 |
| 4 | end of the motion | Back to 0 |

The idle pick depends on the slot bit `0x02000000`. With it, a coin flip
chooses motion 4 for `value48` frames or motion 0 for `value44` frames.
Without it the idle is always motion 0 for `value48` frames.

```mermaid
stateDiagram-v2
    [*] --> S0
    S0 --> S1: walk to a random point
    S1 --> S1: arrived, next point
    S1 --> S4: stepLimit moves<br/>idle motion
    S1 --> S2: noticed<br/>motion 3
    S2 --> S3: run to the player
    S3 --> S4: player gone<br/>idle motion 0
    S4 --> S0: motion over
```

### Walk around an ellipse (31)

`npcBehaviourEllipse` moves the character along an arc. The sub-block
of the behaviour record (`+0x50`) holds the centre and the shape of an
ellipse, and `value60` its turn. State 0 writes a block record, whose
movement kind 28 (`npcSteerAroundEllipse`) moves the body around the centre at
walking speed. State 1 only waits for the player. After a chase (states 2
and 3) and its pause, state 4 computes with `positionOnRotatedEllipse` the
point of the ellipse in the direction of the character, and walks there
through the path agent with a value record. State 5 returns to state 0 as
soon as the character is inside the ellipse again
(`isPointInsideRotatedEllipse`) or has arrived. The ellipse helpers live in
`src/main/locatorTrigger.c` (see [Field enemies and NPCs](field-enemies.md)).

### Stand (32)

`npcBehaviourStand` keeps a character at its post. State 0 plays the
idle motion 0 and state 1 waits for the player. The switch `value04` of
the record decides what happens then.

With `value04` set, the character is a **guard**. It plays motion 3 (state
12), runs after the player (state 2) and, once the player is beyond the
leash, pauses (state 3) and walks home through the path agent with a value
record whose target is the home point (state 4). When it is back within its
body radius of home, it turns to the home facing (`value20`) and returns to
state 1. Noticing the player on the way home starts a new chase.

With `value04` clear, the character only **turns to watch**. When it
notices the player it turns to face them and plays the idle motion (state
5). When the player is no longer noticed, it plays the idle (state 6), then
turns back to its home facing and returns to state 1. States 7 and 8 do the
same turn back from outside, and no transition inside the program leads to
them.

```mermaid
stateDiagram-v2
    [*] --> S0
    S0 --> S1: idle motion 0
    S1 --> S12: value04 set, noticed<br/>motion 3
    S12 --> S2: run to the player
    S2 --> S3: player gone, idle
    S3 --> S4: walk home
    S4 --> S12: noticed
    S4 --> S1: home, face value20
    S1 --> S5: value04 clear, noticed<br/>face the player
    S5 --> S6: no longer noticed, idle
    S6 --> S5: noticed again
    S6 --> S1: idle over, face value20
```

### Patrol (33)

`npcBehaviourPatrol` walks the character from waypoint to waypoint. The
waypoints sit in section 9 (`records`, `+0xB4` of the runtime). Setup kind 5
of `slotSetBehaviourParams` writes them, and the count sits in the sub-block
(`limit`). With fewer than two waypoints the program does nothing.

The walk between waypoints uses minimal records: the character walks
straight to the waypoint (movement kind 27) without the path agent. When
it arrives, the index moves on. With `value04` clear the patrol is a loop.
With `value04` set it goes back and forth: an index above 1000 means
"walking backwards", the waypoint being the index minus 1000, and the walk
turns around at each end of the list. After `stepLimit` waypoints the
character pauses with an idle (state 2).

This program has the only reaction to the value 4 of
`npcNoticeState`, which slots without the bit `0x02000000` report
when they notice the player. The character then stops, turns toward its
current waypoint, plays the idle motion 0 and keeps watching (state 6).
When the player is no longer noticed (value 3) it resumes the walk. With
the value 2 it chases as usual (states 13, 3 and 4), and afterwards walks
back to its current waypoint through the path agent (state 5) before it
resumes the patrol.

```mermaid
stateDiagram-v2
    [*] --> S0
    S0 --> S1: walk to waypoint 0
    S1 --> S1: arrived, next waypoint
    S1 --> S2: stepLimit waypoints<br/>idle
    S2 --> S1: idle over
    S1 --> S6: noticed (4)<br/>stop and watch
    S6 --> S1: not noticed (3)
    S1 --> S13: noticed (2)<br/>motion 3
    S2 --> S13: noticed (2)
    S13 --> S3: run to the player
    S3 --> S4: player gone, idle
    S4 --> S5: walk back to the waypoint
    S5 --> S1: arrived
    S5 --> S13: noticed (2)
```

### Entries (34)

`npcBehaviourPoseRoute` goes through a list of **entries** in section 9. Each
entry is 32 bytes: a point, a frame count (`+0x10`), a motion number
(`+0x14`) and a facing (`+0x18`). Setup kind 6 of `slotSetBehaviourParams`
writes the point of entry `n` and setup kind 7 its frame count, motion and
facing, the facing given in hundredths of a degree and wrapped into the
range of minus pi to pi. The program walks to the
point of the current entry through the path agent (value record, state 0
and 1). On arrival, when the entry has a motion length, it stops, turns to
the entry's facing at twice the walking speed and plays the motion (state
2). Then it moves on to the next entry, wrapping at the end of the list
(state 3). The usual chase interrupts it at any time (states 14, 4 and 5).

### Stay near (35)

`npcBehaviourFollowLeader` keeps a character near another one. The other one is
the player when `value58` of the behaviour record is 1000, or the slot with
that number. Setup kind 8 sets it: 0 selects the player, any other value is
a model key that is turned into the slot of that model. When no slot
belongs to the key, `slotSetBehaviourParams` enters an endless loop and the
game hangs. The same setup sets the two follow distances `value50` and
`value54` in hundredths of a unit. While the followed character is outside the area, the program
wanders like the wander program. As soon as the followed character comes
within the area radius minus its body radius of the home point, the
program follows it at running speed:

- With `value04` clear it writes a header record: walk to the followed
  character and keep a distance between `value50` and `value54` (movement
  kind 25), with a gentle turn (kind 16 with the rate 0.1).
- With `value04` set it writes a counted record: circle the followed
  character with the orbit requests 8 or 9 of section 0, using the angle,
  step and distance at `+0x5C` to `+0x64` of the behaviour record.

When the followed character leaves the area, the program goes back to
wandering (state 0). The usual chase of the player also works here.

### Keep out of sight (37)

`npcBehaviourHide` makes a character avoid the player's eyes. State 0 makes
it stand. State 1 waits until `walkMeshSegmentClear` reports that the
straight line between the player and the character is clear, which means
the player can see it. State 2 then asks `walkMeshFindHidingCentroid` for the
centre of a border triangle further than 2.0 away from the player, in the
direction from the player through the character, and runs there with a
value record. State 3 waits until the character is within 1.4 times its
body radius of that point, makes it stand and returns to state 1. The line
and exit helpers live in `src/main/walkMesh.c` (see
[Field enemies and NPCs](field-enemies.md)).

### Meet other characters (39)

`npcBehaviourVisitOthers` makes two characters meet. State 0 plays the idle.
State 1 scans the bodies with `slotBodyScanNext`, skipping itself and
the last partner. When it finds a character within its area radius it
runs to it through the path agent with a state record (state 2). When the
two bodies are within 1.1 times the sum of their radii, it stops, faces
the other character and plays the idle motion, and it arms the other slot
with `slotInstanceInit(other, self)`. That gives the other slot the
callback `npcTalkUpdate` and the bit `0x100000`, so the partner
stops too and the two stand together. When the partner leaves the area on
the way, the program pauses instead. State 3 waits for the end of the
motion, releases the partner with `slotDisarmTalkHandler` and scans again.

### Round trip (40)

`npcBehaviourRoundTrip` is the default behaviour. `slotSetBehaviour` never
writes kind 40, but the spawners do: `src/main/doorSpawner.c` and
`src/main/playerSpawner.c` write a section 7 record of kind 40 when they
create a character, so this program runs until a script gives the
character another behaviour. It keeps its state in the halfword at `+0x0E`
of its own record and ignores the player's sight.

State 0 picks a random triangle of the actor's ground group (`+0x6BC` of
the actor) with `walkMeshRandomTriangleCentroid`, which returns the centre of the
triangle. Without a group the point stays at (-18.71, 0, 0.29). The
character walks there through the path agent with an arrival distance of
1.8 and a speed of 0.03, looking at the point. State 1 waits for the
arrival. State 2 walks back to the player the same way, looking at the
player, and state 3 waits again before it starts over.

### No action (36, 38)

`slotBehaviourNoop` and `slotBehaviourNoopSecond` are empty. A character with these kinds
keeps whatever records it has, which is a standing request after
`slotSetBehaviour`.

## The script interface

Event scripts reach this page through the `enepc` natives in
`src/main/enepcNatives.c` (see [Natives](../scripting/natives.md) for the
calling rules and [Field enemies and NPCs](field-enemies.md) for the whole
module). Each native looks up the model by its key, finds the actor with
`rgDispModelGetActorId` and the slot of that actor with
`slotFindActorBinding`. A failed lookup sends jump request 2 to the
script thread.

| Native | Function | Effect on this page |
| --- | --- | --- |
| `setAlgoType(model, kind, percent)` | `enepcSetAlgoType` | Writes the behaviour record (`slotSetBehaviour`) and starts its handlers at once (`slotSetValueSelector`) |
| `setParams(model, setup, ...)` | `enepcSetParams` | Changes the behaviour parameters (`slotSetBehaviourParams`), with an argument count checked against `slotBehaviourParamsArgCount` |
| `move(model, x, y, z, ...)` | `enepcMove` | Writes a move order into section 8 (`npcScriptMoveFromSpec`), with the coordinates in hundredths of a unit. A paused character carries it out with `npcScriptedMoveUpdate`, which walks along a path agent with `0x10000011` when its move flag 4 is set |
| `pause(model)` | `enepcPause` | Takes the character away from its behaviour: `slotBeginScriptControl` installs `npcScriptedMoveUpdate` as the runtime callback, which replaces every handler of the slot, and sets the bit `0x400000`. Key 0 suspends the player's obstacle channel with `playerScriptControlBegin` |
| `action(model)` | `enepcAction` | Gives the character back to its behaviour (`slotEndScriptControl`). Key 0 claims the player's channel again with `playerScriptControlEnd` |
| `talkStart(model)` | `enepcTalkStart` | Arms the slot with `slotArmTalkHandler` and turns the model to the speaker |
| `talkEnd(model)` | `enepcTalkEnd` | Releases the slot with `slotDisarmTalkHandler` |

`setAlgoType` derives the emit flags from the scene model of the key: bit
0 when the model kind is 4, which gives the slot `0x02000000` and with it
the chase of the player, and bit 1 when the model flags have `0x100`,
which gives `0x04000000` and with it the higher run threshold of the motion
choice (0.2 instead of 0.06).

The setup kinds that this page reads are:

| Setup | Arguments | Fields |
| --- | --- | --- |
| 3 | angle (degrees), radius and limit (hundredths) | Noticing parameters `+0x38` to `+0x40`. The angle is halved |
| 4 | frame counts | `value44`, `stepLimit`, `value48`. A missing first or third argument gives -1, the whole motion |
| 5 | index, x, y, z (hundredths) | Patrol waypoint `index - 1` in section 9, the count raised when needed |
| 6 | index, x, y, z (hundredths) | Point of entry `index - 1` |
| 7 | index, frames, motion, facing | Motion and facing of entry `index - 1` |
| 8 | model key, two distances | The followed character and the follow distances |

The other setup kinds (1, 2, 9 to 12) set fields that the programs of
`src/main/fieldAiSlots.c` and `src/main/npcBehaviourSetup.c` read. They are
listed in [Field enemies and NPCs](field-enemies.md).

## Summary of the constants

| Value | Meaning | Where |
| --- | --- | --- |
| 32 | Path agents | `pathAgentAllocate`, `pathAgentsTick` |
| `0xB0` | Size of a path agent | `PathAgent` |
| 128 | Obstacle channels (32 with `pathAgentSystemInit`) | `pathAgentSystemInitBuffer` |
| `0x40` | Size of an obstacle channel | `ObstacleEntry` |
| `0x900` | Path buffer per agent, 128 points | `slotMemoryLayoutInit` |
| 106 | Most points in a path (`108 - 2`) | `pathAgentFindPath` |
| 1000 | Depth that marks an unreached triangle | `pathAgentFindPath` |
| 0.5 | Weight of an edge midpoint, default scale | `pathAgentFindPath`, `pathAgentSetGoal` |
| 0.2, 0.8 | Window of the portal test during string pulling | `pathAgentFindPath` |
| 0.2 | Probe width and blend factor set by the requests | `pathAgentSetScale` callers |
| 8 | Bits of visit generation before the marks are cleared | `probeSegmentBlocked`, `pathAgentDetourWallNear` |
| `0x70000000` to `0x70004000` | Scratchpad work area of the searches | `pathScratchSetup` |
| 31 | Frames before the shortcut check starts | `pathAgentShortcutTick` |
| 1000 | Frames of waypoint steering before flag `0x1000` | `pathAgentSteer` |
| 64 | Squared distance (8 units) of the avoidance search | `pathAgentAvoid` |
| 1.2 | Detour offset per unit of body radius | `pathAgentAvoid` |
| 10 | Last step of each sidestep mode | `pathAgentSidestepStep` |
| 2 | Rounds of sidestep search before giving up | `pathAgentAvoid` |
| -1000 | "No ground" answer of the collision probe | `pathAgentSidestepStep`, `standingHeightGet` |
| 30000 | Triangle index written for a channel contact | `pathAgentAvoid` |
| 0.9 | Share of a cylinder radius that carries an actor | `standingHeightGet` |
| 0.99, 10 | Margin and tries of the wander point | `behaviourWriteRandomPointStep` |
| 6.0, 10.0, 0.02, 0.11 | Default unknown field, leash radius, walking and running speed | `slotBehaviourParamsReset` |
| 0.785, 5.0, 8.0 | Default noticing angle, radius and limit | `slotBehaviourParamsReset` |
| 30, 2, 100 | Default idle frames, moves before a pause, second idle frames | `slotBehaviourParamsReset` |
| 3 | The "noticed" motion | every program |
| 1.1 | Meeting distance per unit of the two radii | `npcBehaviourVisitOthers` |
| 2.0, 1.4 | Exit distance and arrival factor of the hiding program | `npcBehaviourHide` |
| 1.8, 0.03 | Arrival distance and speed of the round trip | `npcBehaviourRoundTrip` |
| 3600 | Wrap of the orbit angle (tenths of a degree) | orbit requests |
