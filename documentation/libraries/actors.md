# Actors

A `XenoActor` is the engine's record for one animated 3D object. The party
member walking on the field, the people and enemies around it, the doors and
props that move, the map model itself, the characters of a real-time event,
the units of a battle and their weapons, the E.S. and their weapons, the model
of the title screen, the pieces of the minigame board and the model shown in
the database viewer are all actors. One record joins a transform (position,
rotation, scale), the addresses of the loaded files (model, texture,
hierarchy, motion tables, node points, object animation), a motion package
with two animation channels, the joint matrices of the current frame, a light
set, a collision block and the switches that decide how the model is drawn.

All actors live in one pool of 128 records. The `XenoActor*` functions of
`src/main/xenoActor.c` manage that pool. They hand out and take back records,
allocate the joint matrix buffers, choose motions, link actors into parent
and child trees and run two passes every frame: `XenoActorDoit` animates every
actor and `XenoActorDisp` draws every actor. The record does not solve the
skeleton or build the draw packets itself. The skeleton and motion code is the
`Ti` library, explained on the [animation page](animation.md), and the model
is drawn by the model library, explained on the [pxy page](pxy.md).

Next to the core, this page covers the light sets that the event files give
to actors (`src/main/xenoActorLight.c`), the ground shadows drawn after the
models (`src/main/actorGroundShadow.c` and `src/main/actorShadow.c`), the
object animation that drives a model without a skeleton, and two small
tables that the battle uses to follow its actors (`src/main/battleActorSlots.c` and
`src/main/battleMarkerData.c`).

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `include/main/xenoActor.h` | The `XenoActor` record (0x6D0 bytes), its helper structures (`XenoMatrix`, `XenoJointRecord`, `XenoMotionState`, `XenoLight`, `XenoHrc`, `XenoTransform`, `XenoJointKeyTable`) and the resource index `enum XActRsrc` |
| `include/main/xeno_actor_motion.h` | The motion calls that the battle overlay shares: `XenoActorRebuildBuffers`, `XenoActorSetMode`, `XenoActorSetModeInSlot`, `XenoActorGetSlotRange` and the channel setters |
| `src/main/xenoActor.c` | The pool and its matrix heap, `XenoActorInit`, `XenoActorAlloc`, `XenoActorRelease`, the matrix buffers (`XenoActorRebuildBuffers`), parent and child links, motion channels and modes, the object animation of models without a skeleton, the per-frame update (`XenoActorDoit`, `XenoActorUpdateTree`), the clip sweep, the three distance fades, the draw (`XenoActorDisp`, `XenoActorDrawMotion`), part visibility and the joint shift helpers |
| `src/main/xeno_actor_set.c` | Three small helpers: `xenoActorSetFocusDirection` with its table `gFocusDirectionOffsets`, `xenoActorTransformPoint` and `xenoActorSetMotionStateBit80` |
| `src/main/xenoActorState.c` | Three more helpers: `xenoActorTransformJointPoint` (world position of a joint), `xenoActorFreezeAll` (freeze every actor) and `xenoActorResetParts` (reset the parts states) |
| `src/main/xenoActorLight.c` | The actor light bank (assert file name `"xenoActorLight.euc.c"`): the light sets that the event player loads every frame, the binding of a light set to an actor, the point lights set by scripts, the nearest point light of a field object and an unused reader for `.xst` light clusters. It also holds the quad index tables of the drop shadows |
| `src/main/actorGroundShadow.c` | The four ground shadows (circle, "Zelda", drop circle, drop shadow) with their GIF packets, `ACT_DrawShadowBegin` and `ACT_DrawShadowEnd`, and `itemLinksLoadFromChr`, which fills an actor from a `.chr` file (assert file name `"XenoActorUnpack.euc.c"`) |
| `src/main/actorShadow.c` | `actorDrawShadowByType`, the dispatcher that picks the ground shadow of an actor by its shadow type, and an empty function |
| `src/main/xrgObjectParts.c` | Five wrappers that reach the parts animation states of an actor's motion package, a test of the hierarchy's joint count, and `xenoActorApplyXstVisuals`, which applies the visual curves of the object animation to the actor |
| `src/main/battleActorSlots.c`, `include/main/battleActorSlots.h` | The table of eight battle actor slots that the battle cameras and battle text read: the actor, its position, three tracked points, a radius, a level and an extent |
| `src/main/battleMarkerData.c` | Data only: the five marker slots and five auxiliary slots that the battle screen keeps for actors, a small origin table and three buffers of the plane slot code |

## What an actor is

The engine has one pipeline for everything that is drawn as a 3D model. A
model file (`.pxy`) holds the meshes, a texture file (`.txy`) their images, a
hierarchy file (`.xhr`) the tree of joints, a motion table (`.xap`) the
animation curves of the body, a face table (`.fap`) the animation of the
face, a node file (`.epf`) numbered points on the skeleton, and an object
animation file (`.xst`) baked values that move a whole object (no such file
is on the discs, where the same records come inside the event files). An actor is the
object that owns one such set and the state needed to show it: where it
stands, which motion it plays and at which frame, the matrices produced this
frame, how it is lit and how it is drawn. A model without a hierarchy is also
a valid actor. It is then a rigid object that is only placed and drawn, or an
object whose parts are moved by the object animation.

The actor library contains no game rules. It has no notion of a player, an
enemy, a door or a battle unit. Each game system keeps its own record with the
rules it needs and stores a pointer to the actor that shows it. The field
keeps display model slots (`RgDispModel` records), the battle keeps
`BattleUnit` objects, the event player keeps a table of registered entries,
the title screen keeps `gTitleState.actor`. Those owners move the actor by
writing `position` and `rotation`, choose its motion with `XenoActorSetMode`,
and leave the animation and the drawing to the two frame passes.

The table below lists the kinds of actors the game creates. Each row is
explained in [Who creates actors](#who-creates-actors).

| Kind of actor | Created by | Owner record |
| --- | --- | --- |
| The party member the player controls | `src/main/playerSpawner.c` (the slot whose update is `playerFrameUpdate`) | a display model slot |
| People, enemies and moving map objects | `src/main/playerSpawner.c`, `src/main/doorSpawner.c`, `src/main/breakablePart.c`, `src/main/treasureBoxSpawn.c`, `src/main/pickupCreate.c`, `src/main/actorChild.c`, `src/main/trap.c`, `src/main/playerController.c` | display model slots |
| The map model | `stageSetup` in `src/main/stageState.c` | `gGameStateBlock.stageModel` |
| Real-time event actors | `eventActorRegister` (`src/main/eventClusterRecords.c`), filled by `src/main/XenoActorEvent_ReadItem.c` | the entry table of the event player |
| Battle units and their weapons | `src/ov02/unit_cmd.c`, `src/ov02/battle_model_load.c`, `src/ov02/actionSession.c` | `BattleUnit` |
| Battle model slots | `src/ov02/battleMapRecord.c` | `BattleMapRecord` |
| E.S. and their weapons | `src/ov02/robo.c` | the E.S. battle actor and its `members[]` |
| Title screen model | `Title` in `src/ov01/title.c` | `gTitleState.actor` |
| Minigame pieces | `src/ov04/actor.c` | the minigame actor records |
| Database model viewer | `src/main/modelViewer.c` | `gModelViewerState.modelActor` |
| Developer test scenes | `src/main/Gtest.c`, `src/main/BlendTest.c`, `src/main/CullingTest.c`, `src/main/ScisTest.c`, `src/main/XstAnimTest.c`, `src/main/CFLLightTest.c`, `src/main/TiWater.c`, `src/main/glow.c`, `src/main/MotionViewer.c`, `src/main/motionViewerMenu.c`, `src/main/effectTestPages.c` | local variables |

The diagram shows how the owners sit around the pool and which libraries an
actor uses.

```mermaid
flowchart LR
    subgraph Owners
        FLD["display model slots<br/>player, people, enemies,<br/>doors, props"]
        MAP["stageSetup<br/>map model"]
        EVT["event player<br/>registered entries"]
        BU["BattleUnit<br/>units and weapons"]
        ES["E.S. battle actors"]
        TTL["title screen"]
        MG["OV04 minigame"]
    end
    subgraph Pool["XenoActorPool, 128 records"]
        A["XenoActor"]
    end
    FLD --> A
    MAP --> A
    EVT --> A
    BU --> A
    ES --> A
    TTL --> A
    MG --> A
    A --> TI["Ti library<br/>hierarchy and motion"]
    A --> PXY["pxy / nml<br/>model drawing"]
    A --> LGT["xenoActorLight.c<br/>light bank"]
    A --> SH["actorGroundShadow.c<br/>ground shadows"]
```

## The pool and the matrix heap

The actor records are never allocated one by one. The pool is a static area
of 128 records of `0x6D0` (1744) bytes each, which is 223232 bytes, followed by
the active table of 128 words, which is 512 bytes. `XenoActorPool` points to
the first record, `XenoActorActiveTable` to the active table, and
`XenoActorPoolCount` holds the number of records. Its initial value is
`0x80`, and `XenoActorPoolInitDefault` passes 128 again.

A record is free when bit 0 of its first field, `attr`, is clear. The active
table is a second view of the same pool. It is a list of pointers to the
records in use, with a null word for every empty entry. The two frame passes
walk the active table, not the pool. `XenoActorPoolGet(index)` returns the
record at a pool index, or null when the index is outside the pool, and
`XenoActorGetPoolCount` returns the count. No code of the game calls these
two.

The joint matrices do not fit in the record, because their number depends on
the hierarchy file. They come from a separate heap. `XenoActorInitHeap`
initialises RG heap number 5 over the given memory. `XenoActorPoolInit` passes
`XenoActorHeapMemory` with a size of `0x40000` bytes (262144 bytes). The heap
system itself is explained on the [memory page](../architecture/memory.md).
Every allocation of the actor library comes from heap 5 and is tagged with
the file name `"xenoActor.euc.c"` and a line number.
`XenoActorAllocMatrixBlock(count)` is the general form: it asks heap 5 for
`count` matrices of `0x40` bytes. `XenoActorFreeMatrixBlock` gives such a block
back. The event player uses the first one to keep copies of the part matrices
of its models (`src/main/XenoActorEvent.c`).

`XenoActorPoolInit(memory, count)` builds the whole thing:

1. Store the count and the pool base, and place the active table right after
   the last record.
2. Call `XenoActorInit` on every record.
3. Clear the active table.
4. Initialise heap 5 over `XenoActorHeapMemory` with `0x40000` bytes.
5. Clear the collision counters of the global collision code
   (`tiGlobalCollClearCounters`) and clear the update hold flag.
6. Return the address after the active table.

`XenoActorPoolInitDefault` clears the collision counters, sets the far fade
distance scale to 1.0 (see [Distance fades](#distance-fades)) and calls
`XenoActorPoolInit(XenoActorDefaultPool, 128)`.

```
XenoActorDefaultPool (223232 + 512 bytes)
+------------------------+  <- XenoActorPool
| record 0     (0x6D0)   |
| record 1     (0x6D0)   |
|          ...           |
| record 127   (0x6D0)   |
+------------------------+  <- XenoActorActiveTable (+223232)
| 128 pointers (512 b)   |
+------------------------+

XenoActorHeapMemory -> RG heap 5, 0x40000 bytes
+------------------------+
| pLocalMat   of actor   |  numTransform x 0x40
| pGlobalMat  of actor   |  numTransform x 0x40
| pBlendMat   of actor   |  numTransform x 0x40
| pDynamics   of actor   |  dynamics nodes x 0x40
| pPartsInfo  of actor   |  parts records x 12
| event part matrices    |  XenoActorAllocMatrixBlock
|          ...           |
+------------------------+
```

In the source the pool area is declared as `XenoActorDefaultPool` (60896
bytes) followed by seven static buffers, and the heap as `XenoActorHeapMemory`
(35712 bytes) followed by four static buffers. The sizes add up exactly to
223232 and to 262144 bytes, so each group is one block in memory.

`XenoActorPoolInitDefault` is a full reset. It does not free anything first. It
rebuilds the pool and the heap from nothing, so every older actor pointer is
invalid after the call. These systems call it when they start or end a scene:

| Caller | When |
| --- | --- |
| `gameResetRuntimeState`, `gameInitSceneSubsystems` (`src/main/gameScene.c`) | The field shuts its scene down, and the next scene is set up |
| `battleTestLoop` (`src/ov02/battle_scene.c`) | A battle starts |
| `Title` (`src/ov01/title.c`) | The title screen starts and ends |
| `minigameMainLoop` (`src/ov04/minigame_main.c`) | The minigame starts and ends |
| `eventViewerBoot` (`src/main/EventViewer.c`) | The event viewer starts |
| `motionViewerMenuRun`, `effectTestInit` | Developer movie and channel tests |
| the test programs of `src/main/Gtest.c`, `BlendTest.c`, `CullingTest.c`, `ScisTest.c`, `XstAnimTest.c`, `CFLLightTest.c`, `TiWater.c`, `glow.c`, `src/ov02/test.c` | Each test scene |

The event viewer also moves heap 5. After it has loaded the event file, it
calls `XenoActorInitHeap` again with the rest of its event area as memory, so
the matrices of the event actors live behind the event data
(`src/main/EventViewer.c`).

## The resource set

An actor does not load files. Its owner loads them, or finds them in a data
block that is already in memory, and stores their addresses in the array
`rsrc[12]` at `+0x504`. The actor reads the array when `XenoActorRebuildBuffers`
builds its matrices, when it chooses a motion and when it draws. The indices
have the names of `enum XActRsrc` in `include/main/xenoActor.h`. Seven of the
names are certain, because the game keeps assert texts such as
`"pAct->rsrc[XAct_Rsrc_MDL] != NULL"` (`src/main/Gtest.c`),
`"pAct->rsrc[XAct_Rsrc_EPF]"` and `"pAct->rsrc[XAct_Rsrc_XAP_Ext1]"`
(`src/ov02/robo.c`), `"pKosmos->rsrc[XAct_Rsrc_XAP_Ext2]"`
(`src/main/TiWater.c`) and `"pAct[i]->rsrc[XAct_Rsrc_XST] != NULL"`
(`src/main/XstAnimTest.c`). The file kinds come from the file names that the
test scenes load into each index (for example
`"host0:/home/xeno/work/iwase/E2_MOM04_EVA.pxy"` into the MDL entry).

| Index | Offset | Name | Contents | Used by |
| --- | --- | --- | --- | --- |
| 0 | `+0x504` | `XAct_Rsrc_MDL` | The model pack, a `.pxy` file that starts with the letters "pxy" | the draw, the fades, the part functions, the ground shadows |
| 1 | `+0x508` | `XAct_Rsrc_TEX` | The texture pack, a `.txy` file | `nmlModelSetTexture` in the draw |
| 2 | `+0x50C` | `XAct_Rsrc_XHR` | The hierarchy, an `.xhr` file | `XenoActorRebuildBuffers`, `XenoActorAttachChildToJoint` |
| 3 | `+0x510` | `XAct_Rsrc_3` | The animation data of the body channel | `tiMRPackageSetAnimData` |
| 4 | `+0x514` | `XAct_Rsrc_XAP` | Motion table 0, an `.xap` file | `XenoActorSetMode` |
| 5 | `+0x518` | `XAct_Rsrc_5` (`XAct_Rsrc_XAP_Ext1` in the E.S. asserts) | Motion table 1 | `XenoActorSetModeInSlot` |
| 6 | `+0x51C` | `XAct_Rsrc_XAP_Ext2` | Motion table 2 | `XenoActorSetModeInSlot` |
| 7 | `+0x520` | `XAct_Rsrc_7` | Motion table 3 | `XenoActorSetModeInSlot` |
| 8 | `+0x524` | `XAct_Rsrc_SlotEntry` | The animation data of the face channel | `tiMRPackageSetFaceAnimData` |
| 9 | `+0x528` | `XAct_Rsrc_SlotTableB` | The face table, a `.fap` file such as `"face_all.fap"` | `tiMRPackageSetFaceAnimTable` |
| 10 | `+0x52C` | `XAct_Rsrc_PAM` | The payload header of a `.chr` file, stored by `itemLinksLoadFromChr` | the E.S. and event code |
| 11 | `+0x530` | `XAct_Rsrc_EntryTableC` (`XAct_Rsrc_EPF` in the E.S. asserts) | The node table, an `.epf` section (magic `"EPF "`, version 1.1) of numbered points on the skeleton, each bound to a bone with an offset and a rotation (see [Effect files](../formats/effects.md)) | `tiMRPackageSetNodeTable` |
| (12) | `+0x534` | none | Always 0: cleared by the init, never written afterwards | nothing |
| (13) | `+0x538` | none | Always 0: cleared by the init, never written afterwards | nothing |
| (14) | `+0x53C` | `xstHeader` (`XAct_Rsrc_XST` = 14 in `src/main/XstAnimTest.c`) | The object animation, an `.xst` file | `tiMRPackageSetXstHeader`, `XenoActorApplyClusterEntry`, the light bank |

The array in the record has twelve entries, but the code treats the word at
`+0x53C` as entry 14. `src/main/XstAnimTest.c` even declares
`XAct_Rsrc_XST = 14` and writes the `.xst` file through `rsrc[14]`. The two
words in between are cleared with the rest of the record by `XenoActorInit`.
No code of the executable or the overlays writes or reads them, so they stay 0. The comment of
the enum says that motion table slots 0 to 5 are indices 4 to 9. The code
reads only four motion tables (`XenoActorSetModeInSlot` refuses an index of 4
or more), and indices 8 and 9 are the face channel.

Three loaders fill the array from data in memory. All three go through
`xcLocatePayload`, which finds the section table of a packed file. Packed
files and the archives they come from are explained on the
[files and resources page](../architecture/files-and-resources.md).

- `actorModelLoad(actor, key)` in `src/main/actorChild.c` looks up a
  block of the resource pool by its key (first in pool 1, then in pool 0) and
  stores its four sections in `rsrc[0]`, `rsrc[1]`, `rsrc[2]` and `rsrc[11]`. A
  missing section leaves a null entry. A key of 0 clears the four entries and
  returns 1.
- `actorModelSectionELoad(actor, key, flag)` in the same file looks up a second
  block and stores its first section in `rsrc[4]`, the motion table. With a
  nonzero flag the second section of that block goes to
  `srsStartResourceLoad`, the loader of the SRS effect resources that the
  motions of a character use (see the [effects page](sef.md)).
- `itemLinksLoadFromChr(actor, chr)` in `src/main/actorGroundShadow.c` takes the
  address of a whole `.chr` file, stores its payload header in `rsrc[10]` and
  its four sections in `rsrc[0]`, `rsrc[1]`, `rsrc[2]` and `rsrc[11]`. It asserts
  on a null file with the text `"pChr"` and the file name
  `"XenoActorUnpack.euc.c"`, and returns 0 when the file has no payload. The
  E.S. code (`src/ov02/robo.c`), the event reader
  (`src/main/XenoActorEvent_ReadItem.c`) and the title screen use it.

A `.chr` file is therefore a character bundle: model, texture, hierarchy and
node points in one file. The motions come separately, from an `.xap` file or
from the E section of the same pool key. The field spawners show the usual
pattern. `src/main/playerSpawner.c` loads the player character with the key
`gGameLoopView->unk_10E + 0xCF010100` for the body and `0xCF010300` with flag 1
for the motions, so the key encodes the character and the kind of data.

The diagram shows where each entry ends up.

```mermaid
flowchart LR
    CHR[".chr bundle<br/>itemLinksLoadFromChr"]
    POOL["pool block by key<br/>actorModelLoad"]
    EBLK["pool block by key<br/>actorModelSectionELoad"]
    R0["rsrc[0] .pxy model"]
    R1["rsrc[1] .txy texture"]
    R2["rsrc[2] .xhr hierarchy"]
    R11["rsrc[11] .epf nodes"]
    R10["rsrc[10] payload header"]
    R4["rsrc[4] .xap motion table 0"]
    SRS["srsStartResourceLoad<br/>SRS effect resource"]
    CHR --> R0
    CHR --> R1
    CHR --> R2
    CHR --> R11
    CHR --> R10
    POOL --> R0
    POOL --> R1
    POOL --> R2
    POOL --> R11
    EBLK --> R4
    EBLK -->|"flag set"| SRS
    R2 --> REB["XenoActorRebuildBuffers<br/>matrices and motion package"]
    R4 --> REB
    R0 --> DRW["XenoActorDrawMotion"]
    R1 --> DRW
```

The model pack itself, its sub-pack, its geometry entries and the joint rest
matrices it carries are described on the
[models and textures page](../formats/models-and-textures.md). The hierarchy
and motion files are described on the
[skeletons and motion page](../formats/skeletons-and-motion.md).

## The actor record

The record is `0x6D0` bytes. The table lists every field the code uses. The
names are those of `include/main/xenoActor.h`. Where the header has no name
(`unmodeled_XXX`), the table gives the offset and the meaning the code shows.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| `0x000` | `u16` | `attr` | Bit 0 marks a record in use. Bit 1 draws the joints of the skeleton (`tiDrawJointDrawActor`). Bit 2 adds the debug collision rings of the hierarchy. Bit 3 freezes the actor: `XenoActorDoit` and `XenoActorDisp` skip it |
| `0x004` | `int` | `unmodeled_004` | Body shape, 0 for a round body. The shadow distance fade only runs for 0. The field code writes 1 for a box shaped body |
| `0x010` | `Vector4` | `unmodeled_010` | Body extents. x is the body radius (0.3 after the init), the circle shadow uses it as its radius and the shadow fade multiplies it by 20 |
| `0x020` | `Vector4` | `position` | World position |
| `0x030` | `Vector4` | `previousPosition` | Position of the previous update, for the dynamics push |
| `0x040` | `float[4]` | `angle` | Rotation of the previous update, wrapped into 0 to 2π |
| `0x050` | `Vector4` | `rotation` | Euler angles in radians. y is the facing |
| `0x060` | `Vector4` | `vector60` | Local offset applied after the scale. w is 1 after the init |
| `0x070` | `Vector4` | `vector70` | Root offset. The translation of global joint matrix 1 after each update, or zero |
| `0x080` | `Vector4` | `scale` | Scale, (1, 1, 1, 1) after the init |
| `0x090` | `int` | `drawFlags` | Draw switches, see [Draw flags](#draw-flags) |
| `0x094` | `float` | `alpha` | Opacity used with draw flag `0x10000` |
| `0x098` | `float` | `cameraFalloff` | Second fade factor used with draw flag `0x20000`, 1 after the init |
| `0x09C` | `short` | `shadowKind` | Shadow kind 0 to 9, see [Ground shadows](#ground-shadows) |
| `0x0A0` | `float` | `unmodeled_0a0` | Shadow strength, 0.2 after the init |
| `0x0A4` | `int` | `renderLevel` | Render level passed to `pxyAddRenderLevel` |
| `0x0A8` | `float` | `animTime` | Time passed to the model for texture and vertex animation |
| `0x0AC` | `float` | `unmodeled_0ac` | Step added to `animTime` each update, 1 after the init |
| `0x0B0` | `float[4][4]` | `localMatrix` | The actor matrix built by `XenoActorPushMatrix` |
| `0x0F0` | `float` | `focusX` | Horizontal eye focus offset |
| `0x0F4` | `float` | `focusY` | Vertical eye focus offset |
| `0x0F8` | `float` | `unmodeled_0f8` | Shadow plane height for the model shadow modes and the x of the shadow offset |
| `0x0FC` | `float` | `unmodeled_0fc` | The y of the shadow offset and the sort offset of the model |
| `0x100` | `float` | `sweepPhase` | Progress of the clip sweep, 0 to 1 |
| `0x104` | `float` | `sweepSpeed` | Speed of the clip sweep. The phase grows by its absolute value divided by 30 each update, the sign is the direction |
| `0x108` | `float` | `clipValue` | Second parameter of the clip sweep |
| `0x10C` | `short` | `sweepActive` | Clip sweep mode. 0 means no sweep |
| `0x10E` | `short` | `moveState` | Direction pattern of the clip sweep, 0 to 7 |
| `0x110` | `float` | `clipPlaneScale` | Size of the sweep, the radius of the model sphere |
| `0x114` | `float` | `clipValue3` | Third parameter of the clip sweep |
| `0x118` | `float` | `unmodeled_118` | Height added to the model position |
| `0x11C` | `float` | `shadowPlaneA` | Upper bound of the model shadow, set for all actors by `XenoActorSetShadowPlanes` |
| `0x120` | `float` | `shadowPlaneB` | Lower bound of the model shadow |
| `0x124` | `float` | `unmodeled_124` | Rewritten by every draw with the root height (0.5 after the init) |
| `0x128` | `float` | `unmodeled_128` | Rewritten by every draw with the height of local joint matrix 0 minus 0.5 (-1 after the init) |
| `0x12C` | `float` | `unmodeled_12c` | Scale of the model shadow, 1 after the init |
| `0x134` | `float` | `alphaScale` | Camera fade factor, see [Distance fades](#distance-fades) |
| `0x138` | `float` | `fadeRadius` | Radius of the near camera fade, 0 means the radius of the model sphere |
| `0x13C` | `float` | `unmodeled_13c` | Shadow distance fade, 1 after the init |
| `0x140` | `XenoLight` | `light` | The light set of the actor (0x180 bytes), see [Actor lights](#actor-lights) |
| `0x2C0` | `float[4]` | `fogDistances` | Four fog distances |
| `0x2D0` | `float[3]` | `colorBlock` | Fog colour |
| `0x2E0` | `Vector4` | `localPosition` | World position of the body, the root offset turned into world space |
| `0x2F0` | `u32[8]` | `visibility` | One hide bit per geometry entry of the model pack |
| `0x310` | `u32[8]` | `subVisibility` | One hide bit per geometry entry of the sub-pack |
| `0x330` | `u32[8]` | `geometryMask` | One bit per geometry entry that the clip sweep cuts |
| `0x350` | `u8[256]` | `partAlpha` | Opacity per part of the sub-pack, 255 after the init |
| `0x450` | `u8 *` | `partFlags` | Table of 256 part flags for the part fade |
| `0x454` | `float *` | `partWeights` | Table of 256 part weights for the part fade |
| `0x460` | `Vector4` | `clipPlaneA` | First clip plane (point) |
| `0x470` | `Vector4` | `clipPlaneSecondA` | Point of the second clip pair |
| `0x480` | `Vector4` | `clipPlaneB` | First clip plane (angles) |
| `0x490` | `Vector4` | `clipPlaneSecondB` | Angles of the second clip pair |
| `0x4A0` | `Vector4` | `clipRotation` | Rotation of the clip plane with angle |
| `0x4B0` | `u8[16]` | `sourceBlock` | Colour block passed to `pxySetReceiverPartList` when its first byte is not 0xFF |
| `0x4C0` | `void *` | `overrideMatrix` | A matrix multiplied into the actor matrix, usually a joint matrix of the parent |
| `0x4C4` | `XenoActor *` | `parent` | The parent actor, null for a root |
| `0x4C8` | `short` | `attachSlotIndex` | Slot index of the attachment, -1 after the init |
| `0x4CC` | `XenoActor *[8]` | `children` | Up to eight children |
| `0x4EC` | `u32` | `resetFlags` | Motion switches, see [Motion flags](#motion-flags) |
| `0x4F0` | `float` | `frame` | Current frame of the body channel |
| `0x4F4` | `short` | `currentMotionSlot` | Current motion number |
| `0x4F6` | `short` | `currentMotionTable` | Current motion table, 0 to 3 |
| `0x4F8` | `short` | `requestedMotionSlot` | Motion to start when the current one ends, -1 for none |
| `0x4FC` | `float` | `selectorRangeMin` | Current frame of the face channel |
| `0x500` | `short` | `selectedEntry` | Current face entry |
| `0x504` | `void *[12]` | `rsrc` | The resource set |
| `0x53C` | `int` | `xstHeader` | The object animation (entry 14 of the resource set) |
| `0x540` | `void *` | `pLocalMat` | Local joint matrices, from heap 5 |
| `0x544` | `void *` | `pGlobalMat` | Global joint matrices, from heap 5 |
| `0x548` | `void *` | `pBlendMat` | Blend joint matrices, from heap 5 |
| `0x54C` | `void *` | `partsMatrix` | Part matrices inside the sub-pack of the model |
| `0x550` | `void *` | `pDynamics` | Dynamics nodes (64 bytes each), from heap 5 |
| `0x560` | `TiMRPackage` | `motionPack` and following | The motion package, 0x140 bytes, see below |
| `0x6A0` | `u8[0x30]` | `collision` | Collision object, initialised by `mapCollisionObjectInit` |

The pointer names `pLocalMat`, `pGlobalMat`, `pBlendMat` and `pDynamics` are
original. They appear in the assert texts `"pAct->pLocalMat != NIL"`,
`"pAct->pGlobalMat != NIL"`, `"pAct->pBlendMat != NIL"` and
`"pAct->pDynamics != NIL"` of `XenoActorRebuildBuffers`. The asserts
`"pAct->motionPack.pHrcData"`, `"pAct->motionPack.pGlobalMat"` and
`"pAct->motionPack.pPartsInfo==NULL"` show that the original name of the
package at `+0x560` is `motionPack`.

### The motion package inside the record

From `+0x560` to `+0x6A0` the record holds a `TiMRPackage`, the object that
the Ti library animates. The actor code reaches into it through macros
(`XenoActorPackageB`, `XenoActorStateA`, `XenoActorStateB`) and through header
fields: `motionPack` at the start of the package, the aim vector `aimVector`,
the global matrices `jointMatrices` and the dynamics nodes `jointRecords`. The table gives the
real meaning with the field names of `include/main/TiMRPackage.h`. The
package itself is explained on the [animation page](animation.md).

| Record offset | Package field | Meaning |
| --- | --- | --- |
| `0x560` | `solverPassCount` | Number of passes of the dynamics solver, set by `XenoActorSetSolverPasses` |
| `0x564` | `targetNode` | Node that the aim solver turns toward, set by `XenoActorSetAimTargetNode` |
| `0x570` | `bodyAnimBlend` (state A, 0x50 bytes) | The body channel: flags, speed (`+0x574`), position, blend length, play range |
| `0x590` | aim vector (inside state A) | The point the aim solver looks at, written by `XenoActorSetFocusTarget` |
| `0x5A0`, `0x5B0` | aim bounds and aim rotation | Copied one into the other by `XenoActorSetFocusTarget` |
| `0x5C0` | `faceAnimBlend` (state B, 0x50 bytes) | The face channel |
| `0x610` | `scale[3]` | Scale vector of the package (`XenoActorSetVector`, `XenoActorSetVectorUniform`) |
| `0x620` to `0x62C` | body entry, body table, face entry, face table | The motion entries in use (`motionKeys[0..3]` in the actor header) |
| `0x630` | `hrcData` | The hierarchy |
| `0x634` | `pamData` | The parts animation chunk (`PAM `) of the model file, set by `XenoActorRebuildBuffers` and read by `src/main/TiPartsAnim.c` |
| `0x638` | `nodeTable` | The node table (entry table C) |
| `0x63C` | `xstData` | The object animation of the package |
| `0x640` | `xstRecord` | The selected record of the object animation |
| `0x648` | int | Frame of the object animation record |
| `0x64C` | `localMat` | Local joint matrices |
| `0x650` | `globalMat` | Global joint matrices |
| `0x654` | `blendMat` | Blend joint matrices |
| `0x658` | `partsMatrix` | Part matrices of a model without skeleton |
| `0x65C` | `dynMat` | Dynamics nodes (spring bodies) |
| `0x660` | `currentMatrix` | The actor matrix the package is evaluated against |
| `0x690` | `timeScale` | Time scale |
| `0x694` | `partsStates` | Part states of a model without skeleton (`pPartsInfo` in the asserts) |

```
XenoActor (0x6D0 bytes)
0x000 +------------------------------+
      | attr, body shape and extents |
0x020 | position, previousPosition,  |
      | angle, rotation, vector60,   |
      | vector70, scale              |
0x090 | drawFlags, alpha, shadow,    |
      | renderLevel, animTime        |
0x0B0 | localMatrix (4x4)            |
0x0F0 | focus, shadow offsets, clip  |
      | sweep, shadow planes, fades  |
0x140 | light (XglLightSet, 0x180)   |
0x2C0 | fog distances and colour     |
0x2E0 | localPosition                |
0x2F0 | visibility, subVisibility,   |
      | geometryMask, partAlpha[256] |
0x450 | part fade tables, clip planes|
0x4B0 | colour block, overrideMatrix,|
      | parent, slot, children[8]    |
0x4EC | resetFlags, frame, modes     |
0x504 | rsrc[12], xstHeader          |
0x540 | heap 5 matrix buffers        |
0x560 | motionPack (TiMRPackage)     |
0x6A0 | collision object             |
0x6D0 +------------------------------+
```

## Life of an actor

An actor goes through a short life. The owner takes a record from the pool,
fills its resource set, builds its matrices, sets its first motion, and from
then on only changes its transform and its motion. When the owner is done it
gives the record back.

`XenoActorAlloc` walks the pool from the start and takes the first record
whose `attr` bit 0 is clear. It runs `XenoActorInit` on it, sets `attr` to 1,
stores the record in the first null entry of the active table and sets reset
flag `0x200`, which makes the first update reset the channel flags. When every
record is in use it returns null. The field spawners test the result and give up on the
object when it is null. The developer test scenes assert on it.

`XenoActorInit` puts a record into a known state. It clears the whole record
and then sets these values:

| Field | Value |
| --- | --- |
| `position.w`, `vector60.w`, `alpha`, `+0x098`, `scale` (all four), `+0x0AC`, `alphaScale`, `+0x13C`, `sweepSpeed`, `clipPlaneScale`, `clipValue3`, `+0x12C` | 1.0 |
| shadow strength `+0x0A0` | 0.2 |
| `+0x124` | 0.5 |
| `+0x128` | -1.0 |
| `shadowKind` | 0 |
| `requestedMotionSlot`, `attachSlotIndex` | -1 |
| `sourceBlock` (16 bytes), `geometryMask` (32 bytes), `partAlpha` (256 bytes) | all bytes 0xFF |
| body extents x `+0x010` | 0.3 |
| `+0x004` | 0 |

It also initialises the motion package (`tiMRPackageInit`), clears the
animation data and the object animation of the package, fills the light set
with the defaults of `xglLightSetDefaults` and initialises the collision object
with `mapCollisionObjectInit`. The defaults mean that a fresh actor has a
weak shadow of strength 0.2 but no shadow kind, so nothing is drawn under it
until the owner chooses a kind.

`XenoActorRebuildBuffers` is called after the resource set is filled. It is the
only function that allocates memory for an actor. It runs in two parts.

1. It frees the five heap buffers the actor may already have (`pLocalMat`,
   `pGlobalMat`, `pBlendMat`, `pDynamics`, `pPartsInfo`). An owner can change the
   model and call the function again.
2. With a hierarchy in `rsrc[2]` it allocates three blocks of
   `numTransform × 64` bytes for the local, global and blend matrices, and one
   block of `jointRecordCount × 64` bytes for the dynamics nodes when the
   hierarchy has any. It asserts when an allocation fails.
3. It initialises the motion package and binds the three matrix blocks, the
   hierarchy, the body animation data (`rsrc[3]`), motion table 0 (`rsrc[4]`),
   the face animation data and table (`rsrc[8]`, `rsrc[9]`), the node table
   (`rsrc[11]`), the object animation (`+0x53C`) and the dynamics block.
4. It selects motion 0 of table 0 and face entry 0 and sets reset flag
   `0x200`.
5. With a model pack in `rsrc[0]` it unscrambles the header of the pack and of
   its sub-pack (`pxyUnscrambleHeader`). When the sub-pack has geometry and a
   parts animation block (the word at `+248` of the sub-pack), the actor is a
   model with moving parts and no skeleton. The function stores the part
   matrices of the sub-pack in `partsMatrix`, initialises the package again,
   binds the part matrices and the clamp range of the pack, allocates
   `pPartsInfo` with 12 bytes per part and resets the part states
   (`xrgPartsResetStates`).
6. It returns 1.

The second initialisation in step 5 drops what step 3 bound. In practice an
actor is either a skinned model with a hierarchy or a parts model without
one.

`XenoActorRelease` is the reverse. It frees the five buffers, clears the
actor's entry in the active table, removes the actor from its parent's child
list, clears the parent link of each of its children and runs
`XenoActorInit` again, which also clears `attr` and makes the record free. When
the actor is not in the active table, it asserts. The children themselves
stay allocated. They become roots and the owner must release them on its own.
`XenoActorReleaseAll` releases every actor of the active table, which scenes
call before they reset the pool.

The state diagram shows the life of one record.

```mermaid
stateDiagram-v2
    [*] --> Free: XenoActorPoolInit<br/>XenoActorInit
    Free --> Allocated: XenoActorAlloc<br/>attr = 1, active table entry
    Allocated --> Loaded: owner fills rsrc[]
    Loaded --> Built: XenoActorRebuildBuffers<br/>heap 5 matrices, motion 0
    Built --> Built: XenoActorSetMode<br/>position, rotation
    Built --> Loaded: new rsrc[] and rebuild
    Built --> Free: XenoActorRelease
    Allocated --> Free: XenoActorRelease
    Built --> Free: XenoActorPoolInitDefault<br/>(pool rebuilt)
```

The sequence below is the usual creation of a field character, taken from
the spawners in `src/main/playerSpawner.c` and `src/main/doorSpawner.c`.

```mermaid
sequenceDiagram
    participant S as spawner
    participant A as xenoActor.c
    participant L as actorChild.c
    participant T as Ti library
    S->>A: XenoActorAlloc()
    A-->>S: record (attr 1, active)
    S->>L: actorModelLoad(actor, key)
    L-->>S: rsrc 0, 1, 2, 11
    S->>L: actorModelSectionELoad(actor, motionKey, 1)
    L-->>S: rsrc 4, SRS resource load started
    S->>A: XenoActorRebuildBuffers(actor)
    A->>T: tiMRPackageInit, bind matrices,<br/>hierarchy, tables
    S->>A: shadowKind, extents, drawFlags
    S->>A: XenoActorSetBlendFrames(actor, 12.0)
    S->>A: XenoActorSetMode(actor, motion)
```

## Motion channels and modes

Each actor with a hierarchy plays two animation channels at the same time.
The body channel (state A of the package, at `+0x570`) plays a motion from
one of the four motion tables and moves the whole skeleton. The face channel
(state B, at `+0x5C0`) plays an entry of the face table in `rsrc[9]` and moves
the joints of the face. Each state is a `TiMRState` of 0x50 bytes with flags,
a speed, a play position, a blend length and a play range. The actor keeps
its own copy of each play position: `frame` (`+0x4F0`) for the body and
`selectorRangeMin` (`+0x4FC`) for the face. Every update writes these copies
into the states before the package advances and reads them back after. An
owner can therefore jump to a frame by writing `frame`.

The game calls a motion a "mode" in the function names. A mode is an index
into a motion table. Motion tables are `.xap` files, offset tables whose
entries each hold one motion with its frame range (`rangeMin`, `rangeMax`),
its version and its key tables. The format belongs to the
[skeletons and motion page](../formats/skeletons-and-motion.md).

| Function | What it does |
| --- | --- |
| `XenoActorSetMode(actor, mode)` | Selects motion `mode` of table 0 (`rsrc[4]`). Clears the request, the play range flag and the done bits of both states. Sets `frame` to the first frame of the motion, or to the last when the speed of state A is negative. Starts the blend described below |
| `XenoActorSetModeInSlot(actor, table, mode)` | The same with motion table 0 to 3 (`rsrc[4 + table]`). Does nothing for a table of 4 or more |
| `XenoActorCheckMode(actor, mode)` | Calls `XenoActorSetMode` only when `mode` is not the current motion, so a running motion does not restart |
| `XenoActorRequestMode(actor, mode)` | Stores `mode` in `requestedMotionSlot`. The update starts it when the current motion is done. No caller uses it |
| `XenoActorIsDone(actor)` | Returns 1 when state A has bit 8, which the Ti library sets when a motion that does not loop reaches its end |
| `XenoActorSetPlayRange(actor, start, end)` | Limits the body channel to frames `start` to `end` and moves `frame` inside the range. Sets reset flag `0x40`. No caller uses it |
| `XenoActorGetSlotRange(actor, mode, index, &start, &end)` | Reads the frame range of entry `index` of the table of motion `mode`. Returns 0 when the entry is missing or its range is inverted |
| `XenoActorSlotRangeValid(actor, mode, index)` | The same test without the output |
| `XenoActorRewindToRange(actor)` | Sets `frame` to the start of the play range of state A and converts the source record of the state (`XenoActorConvertSourceRecord`) |
| `XenoActorSetFaceMode(actor, entry)` | Selects face entry `entry`, sets the face frame to its first frame and starts a face blend |
| `XenoActorClearChannel(actor)` | Clears the motion table, the animation data and the object animation of the package |
| `XenoActorSetSolverPasses(actor, n)` | Sets the number of passes of the dynamics solver. The event player sets 30 |
| `XenoActorSetAimTargetNode(actor, node)` | Sets the node that the aim solver turns toward. It is 0x1D after the package init |
| `XenoActorSetFocusTarget(actor, point)` | Gives the aim solver a point to look at and sets bit `0x10` of state A |

The names `XenoActorSetSolverPasses`, `XenoActorRewindToRange` and
`XenoActorSetFaceMode` describe the mechanics of the call. They set the
solver pass count, rewind to the play range and select the face motion.

### Motion blending

A change of motion does not snap. When state A has its blend bit (bit
`0x2`), `XenoActorSetMode` swaps the current local and global joint matrices
into the blend matrices (`tiMtnBlendSwapLocal`, `tiMtnBlendSwapGlobal`) and sets
reset flag `0x10` so that a second change in the same frame does not swap
again. While the new motion plays its first frames, the Ti library mixes the
old pose with the new one. The progress of the mix is the number of frames
played since the start of the range divided by the blend length of the state.
The blend ends when that many frames have passed, or at once when the length
is 0. The blend itself is explained on the [animation page](animation.md).

The blend length is the value that `XenoActorSetBlendFrames` (body) and
`XenoActorSetFaceBlendFrames` (face) store in the state through
`tiMRStateSetValue`. The values used by the game show the scale:

| Caller | Body | Face |
| --- | --- | --- |
| Field characters (`src/main/playerSpawner.c`, `src/main/doorSpawner.c`, `src/main/playerController.c`) | 12 frames | 12 or 1 frames |
| Battle units (`src/ov02/unit_motion.c`) | 0 or a value from the motion command | 7 or 0 frames |
| E.S. (`src/ov02/robo_motion.c`) | a value from the motion data | none |
| Minigame (`src/ov04/transform_pool.c`, `src/ov04/actor.c`) | 5, 4 or 0 frames | 5 frames |
| Enemy and NPC natives (`src/main/enepcNatives.c`) | 0 frames | none |
| Movie menu and test scenes | 12, 10, 20, 8 or 5 frames | none |

Four functions set the blend bits before a change. `XenoActorRequestLocalBlend`
sets bits `0x4` and `0x2` of state A, which asks for a blend of the local
matrices. `XenoActorRequestGlobalBlend` clears `0x4` and sets `0x2`, which asks for a
blend of the global matrices. `XenoActorRequestLocalBlendB` and
`XenoActorRequestGlobalBlendB` do the same on the face channel.
`XenoActorResetChannelFlags` clears the blend bits (`0x2`) and the request bits
(`0x40`) of both states, which cancels any blend. The update calls it once
after reset flag `0x200` is set, so a freshly built actor starts its first
motion without blending from an empty pose.

`XenoActorApplyRequestedMode` runs inside the update. When a motion is
requested and the current one is done, it calls `XenoActorRequestLocalBlend` and
`XenoActorSetMode` with the request, so the requested motion always blends
in. It then copies reset flag `0x4000` into bit `0x400` of state A, and for an
actor with a hierarchy it points the package at `localMatrix` and calls
`tiMRPackageAdvanceFrame`, which evaluates the skeleton at the current frames.
When state A or B has bit `0x20` afterwards, it sets reset flag `0x80`. For a
parts model it calls `xrgPartsAdvance` instead. At the end it clears reset
flag `0x10` and bit `0x10` of state A.

The flowchart shows a change of motion from the call to the blended pose.

```mermaid
flowchart TD
    A["owner calls XenoActorSetMode(actor, m)"] --> B["select entry m of rsrc[4]<br/>clear request, range and done bits"]
    B --> C{"speed of state A < 0"}
    C -->|yes| D["frame = rangeMax"]
    C -->|no| E["frame = rangeMin"]
    D --> F{"state A bit 0x2<br/>and no swap this frame"}
    E --> F
    F -->|yes| G["swap local and global matrices<br/>into the blend matrices<br/>resetFlags |= 0x10"]
    F -->|no| H["no blend"]
    G --> I["each update: Ti mixes old and new pose<br/>progress = frames played / blend length"]
    I --> J{"frames played >= length<br/>or length = 0"}
    J -->|no| I
    J -->|yes| K["blend bits cleared, new motion alone"]
```

### Motion flags

`resetFlags` at `+0x4EC` holds the switches that the update reads. Owners set
some of them, and the actor code sets others for itself.

| Bit | Meaning |
| --- | --- |
| `0x1` | Freeze the body channel. The update does not advance state A |
| `0x2` | Advance the body channel without wrapping at the end of the range (`tiMRPackageAdvanceAnimUnwrapped`) |
| `0x4` | Freeze the face channel |
| `0x8` | Advance the face channel without wrapping |
| `0x10` | A blend swap happened this frame. Cleared at the end of the update |
| `0x40` | A play range is set (`XenoActorSetPlayRange`). Cleared by a change of motion |
| `0x80` | A motion state reported bit `0x20`. The draw then calls `nmlModelSetFlagBit200000` |
| `0x100` | Draw the axes of the aim point at size 1.5 for debugging (`XenoActorSetFocusTarget`) |
| `0x200` | Reset the blend and request bits of both channels in the next update |
| `0x400` | Shift the dynamics nodes by the root offset in the next update (`XenoActorRequestJointShift`) |
| `0x800` | Skip the dynamics push in the next update. Set by `XenoActorWrapRotation` |
| `0x1000` | Skip the dynamics solver for one update (copied into bit `0x100` of state A) |
| `0x2000` | No animation at all. The update only places the actor |
| `0x4000` | Dynamics weight 0 (copied into bit `0x400` of state A) |
| `0x8000` | Skip the update while the model was culled in the last draw |
| `0x10000` | The last draw found the model hidden (set by the draw) |
| `0x20000` | A key of the second key table was reached this update |
| `0x40000` | A key of the third key table was reached this update |

The bits of the motion states that the actor code touches are listed here
for reference. Their effect lies in the Ti library.

| State bit | Meaning |
| --- | --- |
| `0x2` | A blend runs or is asked for |
| `0x4` | The blend works on the local matrices instead of the global ones |
| `0x8` | The motion reached its end |
| `0x10` | The aim solver has a target point |
| `0x40` | An entry is bound to the state, a blend request |
| `0x80` | Ground floor for the dynamics bodies: `tiDynamicsCollSolveNode` keeps every body at least 0.03 above the model origin. Set by `xenoActorSetMotionStateBit80` on the E.S. |
| `0x100` | Skip the dynamics solver |
| `0x200` | Add the root translation to the dynamics bodies once (`XenoActorSetStateBit200`, no caller) |
| `0x400` | Dynamics weight 0 |
| `0x800` | The global blend skips matrix 1 (`XenoActorSetStateBit800`, no caller) |

### Key tables

A motion entry of version 1.6 or later can carry up to three key tables, one
after the other. Each table is a count followed by pairs of a frame and an
integer. A flag word of the entry says which tables are present (bit 1 for
the first, 2 for the second, 4 for the third).

The first table attaches the actor to a joint of its parent. Each key names a
joint id. `XenoActorUpdateJointAttach` finds the last key whose frame is not
after the current frame, detaches the actor and attaches it again at that
joint. A motion can therefore pass a held object from one joint of its
holder to another at a chosen frame. Only actors that already have a parent
are moved.

The second and third tables mark single frames. `XenoActorUpdateResetKeyHits`
looks for a key whose frame lies between `frame` and `frame` plus the speed of
the body channel, which is the stretch of the motion played in this update.
When such a key has a nonzero value, it sets reset flag `0x20000` (second
table) or `0x40000` (third table). The bits are cleared at the start of every
update. `scGroundEffectUpdate` in `src/main/sc_get.c` reads them: the two tables
mark the footfalls of the two feet. When one of the bits is set, the function
asks the map what kind of ground lies under the actor
(`mapSoundAreaProbe`), spawns the ground effect of that kind
(`wordTableGet`) at a point of the actor's point table and plays a footstep
sound. Bit `0x20000` uses point 35 and bit `0x40000` point 36
(`scFootBoneAndCueTable`). In the 181 point tables that have both points, they
hang on the two feet, for example on the toe joints 10 and 6 in
`mdl\chr\pc\C3shion00.chr`.

## Parents, children and attachments

An actor can have one parent and up to eight children. A child has no place
of its own in the world. It is placed relative to its parent, it is updated
by its parent's update and drawn by its parent's draw. The frame passes only
visit roots, actors whose `parent` is null. Weapons in the hands of battle
units, the weapons of the E.S. and the extra pieces of the test scenes are
children.

| Function | What it does |
| --- | --- |
| `XenoActorAttachChild(parent, child)` | Puts the child into the first free of the eight slots and sets its `parent`. Fails when one of the two is not in use, the child already has a parent or the slots are full |
| `XenoActorAppendChildOnJoint(parent, child, matrix)` | The same, and sets `overrideMatrix` of the child to global joint matrix `matrix` of the parent (null for a negative index) |
| `XenoActorAttachChildToJoint(parent, child, jointId)` | Finds the matrix of joint `jointId` and calls `XenoActorAppendChildOnJoint` |
| `XenoActorAttachAtSlot(parent, child, slot)` | Stores `slot` in `attachSlotIndex` of the child and attaches it |
| `XenoActorReleaseChild(parent, child)` | Removes the child from the slots and clears its parent, slot index and override matrix |

`XenoActorAttachChildToJoint` handles two hierarchy versions. For a
hierarchy older than version 2.4 the joint id is a plain index, which must be
less than the joint count. For version 2.4 and later the function searches
the static joint table of the hierarchy (entries of 0x40 bytes with the id at
`+0x38`) for the id. In both cases the matrix index is the sum of the two lead
counts of the hierarchy (`leadCountA`, `leadCountB`), its `focus` count, its
dynamics node count and the found index. The global matrix array holds the
nodes in the order of the solver: the locator and the body joints
(`leadCountA`), the joint2 nodes (`leadCountB`), the joint3 nodes, the face
joints (`focus`), the dynamics nodes and then the static attach points (see
[Animation](animation.md)). The sum leaves out the joint3 count
(`leadCountC`), which is 0 in every hierarchy of the discs, so the index
always lands on the static node that was found. The function
returns 0 when the id is not found. The battle attaches the weapon models of
a unit to the joints listed in its unit data
(`unitChildModelBind` in `src/ov02/battle_model_load.c`).

`XenoActorPushMatrix` builds the actor matrix. It always starts from the
transform of the parent when there is one, otherwise from the actor itself:

1. translate by `position`,
2. rotate about Z, then Y, then X by `rotation`,
3. scale by `scale`,
4. translate by `vector60`,
5. save the result in `localMatrix`,
6. multiply by `overrideMatrix` when it is set,
7. with an attachment slot of 2 or more and a parent with matrices, multiply
   by global matrix `slot` of the parent and by rest matrix `slot - 2` of the
   parent's model, and save again.

A child attached to a joint therefore follows the parent's world transform
and the current pose of that joint. Its own `position` and `rotation` are not
used. `XenoActorTransformOffset` and `XenoActorApplyRootOffset` also use the
function. `XenoActorMulMatrix` and `XenoActorMulVector` ask the package for the
matrix or point of a named node (`tiMRPackageGetNodeMatrix`,
`tiMRPackageGetNodePoint`) and bring it into world space with the override
matrix or `localMatrix`.

```mermaid
flowchart TD
    P["parent actor<br/>position, rotation, scale"] --> PM["PushMatrix of the child<br/>T(position) Rz Ry Rx S T(vector60)<br/>from the parent"]
    PM --> LM["child localMatrix"]
    OV["overrideMatrix<br/>= parent global joint matrix"] --> LM2["localMatrix x overrideMatrix"]
    LM --> LM2
    LM2 --> SLOT{"attachSlotIndex >= 2"}
    SLOT -->|yes| MUL["x parent global matrix[slot]<br/>x parent model rest matrix[slot-2]"]
    SLOT -->|no| DONE["final child matrix"]
    MUL --> DONE
    DONE --> DRAW["child drawn with the parent<br/>child updated with the parent"]
```

## The update each frame

`XenoActorDoit` is the animation pass. It makes two walks over the active
table.

1. For every actor in use without `attr` bit 3 and without draw flag
   `0x400`, it calls `XenoActorUpdateJointAttach`. This walk includes children.
2. Unless the hold flag `XenoActorHoldFlag` is set, it calls
   `XenoActorUpdateTree` for every root with the same two conditions. The
   update of a root updates its children afterwards.

The hold flag freezes every skeleton while the object animation and the
joint attachments still run. `XenoActorSetHoldFlag` and
`XenoActorClearHoldFlag` set and clear it, the event viewer
(`src/main/EventViewer.c`), the movie menu (`src/main/motionViewerMenu.c`) and the
test scenes use it as a pause. `XenoActorPoolInit` clears it.

`attr` bit 3 is the global freeze of all actors. `xenoActorFreezeAll(on)` in
`src/main/xenoActorState.c` sets or clears that bit on every record of the
pool that is in use. `gameActorSetupStep` in `src/main/gameScene.c` sets it
when the field suspends its script threads, stops the vibration and buffers
its effects, and `gameApplyResumeAction` clears it when the threads resume
and the buffered effects are replayed. A frozen actor is neither updated nor drawn.

### Where the two passes run

On the field the two passes are part of the game loop of
`src/main/gameLoop.c`. `gameLoopSceneUpdate` runs the scripts, the map flags
and the slot callbacks (the AI of the field objects), then calls
`XenoActorDoit` between the profile markers `"ActorDoit"`, then updates the
cameras and the effects. `gameLoopSceneDisplay` copies the two shadow plane
values of the scene into every actor with `XenoActorSetShadowPlanes`, sets the
model library state and calls `XenoActorDisp` between the markers
`"ActorDisp"`. The debug profile overlay of the game loop prints the time of
both passes on the lines "actor" and "disp". The frame loop of the
field is explained on the [field page](../game/field.md).

```mermaid
sequenceDiagram
    participant GL as gameLoopSceneUpdate
    participant SB as scripts and slots
    participant XA as XenoActorDoit
    participant CAM as cameras and effects
    participant GD as gameLoopSceneDisplay
    participant XD as XenoActorDisp
    GL->>SB: sbRunThreads, slotRunCallbacks
    SB-->>GL: owners wrote position, rotation, modes
    GL->>XA: XenoActorDoit (timed "ActorDoit")
    XA-->>GL: joint matrices of this frame
    GL->>CAM: cameraUpdateFrame, sefFrameUpdate
    GD->>GD: XenoActorSetShadowPlanes(scene values)
    GD->>XD: XenoActorDisp (timed "ActorDisp")
    XD-->>GD: models, sub packs and ground shadows queued
```

The other scenes call the two passes from their own loops:
`roboBattleMainLoop` (`src/ov02/robo_battle.c`) and `battleSceneLoop`
(`src/ov02/battleMapRecord.c`) in battle, `Title` (`src/ov01/title.c`),
`minigameMainLoop` (`src/ov04/minigame_main.c`), the database viewer
(`modelViewerRefresh` in `src/main/modelViewer.c`), the movie menu and the
test scenes. Some screens only draw: the shop screen (`shopScreenInit` in
`src/main/shopScreen.c`) and the
save screen (`saveScreenSetup` and `saveScreenRun` in
`src/main/saveScreen.c`) call `XenoActorDisp` to keep the scene behind
them on screen.

### XenoActorUpdateTree

`XenoActorUpdateTree` advances one actor and then its children. The steps,
in order:

1. Clear draw flag `0x2000000` and reset flags `0x20000` and `0x40000`.
2. Note whether the model has a parts animation (the word at `+0xF8` of the
   sub-pack). The code calls this `hasSolver`.
3. Add the step `+0x0AC` to `animTime`.
4. Decide whether the skeleton runs. It does not when the actor has no
   local matrices, when reset flag `0x2000` is set, or when reset flag
   `0x8000` is set and the last draw found the model culled (`0x10000`).
5. For a running skeleton:
   1. Build the actor matrix (`XenoActorPushMatrix`).
   2. When the hierarchy has dynamics nodes, copy reset flag `0x1000` into
      state bit `0x100`, clear the reset flag and run the dynamics push
      described below.
   3. Handle reset flag `0x200` (`XenoActorResetChannelFlags`).
   4. Write `frame` and the face frame into the two states.
   5. Run `XenoActorApplyRequestedMode`, which evaluates the skeleton.
   6. Handle reset flag `0x400` (`XenoActorShiftJoints(actor, 1, 1, 1, 1)`).
   7. Copy the translation of global matrix 1 into `vector70`. Matrix 1 is
      the root of the body, so `vector70` is the offset of the body from the
      actor position that the motion produced.
   8. Look for key hits (`XenoActorUpdateResetKeyHits`).
6. For a skeleton that does not run, set `vector70` in one of three ways. A
   parts model still evaluates its parts and gets a zero offset. An actor
   with matrices keeps the root translation of its last pose. Any other actor
   gets a zero offset.
7. Copy `position` into `localPosition`. For an animated actor (a hierarchy
   with a body or face motion, a parts model, or a package with object
   animation data at `+0x63C`) that is not stopped by `0x2000`, replace it by
   the root offset with its height set to 0, divided by `scale.x` and
   transformed by `localMatrix`. `localPosition` is then the point on the
   ground under the body, which the light binding uses.
8. Unless reset flag `0x1` is set, advance the body channel
   (`tiMRPackageAdvanceAnim`, or the variant without wrap for reset flag
   `0x2`) and read the new `frame` back.
9. For a hierarchy with a face motion, unless reset flag `0x4` is set,
   advance the face channel the same way (reset flag `0x8` for no wrap) and
   read the face frame back.
10. Run the clip sweep (`XenoActorUpdateClipSweep`), the camera fade
    (`XenoActorUpdateDistanceFade`), the shadow fade
    (`XenoActorUpdateShadowFade`) and the part fade
    (`XenoActorUpdatePartDistanceFade`).
11. Call `XenoActorUpdateTree` for each of the eight children that is set.

The skeleton is evaluated at the frame reached in the previous update, and
the advance comes after. What is drawn in a frame is therefore the pose of
the frame number stored in `frame` before the update. Code that reads joint
matrices after `XenoActorDoit` sees the same pose that will be drawn.

```mermaid
flowchart TD
    S["XenoActorUpdateTree(actor)"] --> C1["clear 0x2000000, key bits<br/>animTime += step"]
    C1 --> Q{"local matrices, no 0x2000,<br/>not culled with 0x8000"}
    Q -->|yes| P1["PushMatrix"]
    P1 --> P2["dynamics push<br/>(unless 0x800)"]
    P2 --> P3["0x200: reset blend bits"]
    P3 --> P4["frame -> states<br/>ApplyRequestedMode<br/>tiMRPackageAdvanceFrame"]
    P4 --> P5["0x400: ShiftJoints<br/>vector70 = global matrix 1<br/>key hits"]
    Q -->|no| N1["vector70 from parts,<br/>last pose or zero"]
    P5 --> L["localPosition = ground point under the body"]
    N1 --> L
    L --> A1{"reset 0x1"}
    A1 -->|clear| A2["advance body channel<br/>frame = state A position"]
    A1 -->|set| F1
    A2 --> F1{"face motion and no 0x4"}
    F1 -->|yes| F2["advance face channel"]
    F1 -->|no| U
    F2 --> U["clip sweep, camera fade,<br/>shadow fade, part fade"]
    U --> CH["UpdateTree on each child"]
```

### The dynamics push

Hair, cloth and other soft parts of a character are dynamics nodes. The Ti
library moves them as spring bodies (the solver is described on the
[animation page](animation.md)). When the actor moves or turns, the solver
must see the movement, otherwise the soft parts would move rigidly with the
body. The actor code gives them the movement in step 5.2.

The update builds the actor transform from `position`, `rotation` and `scale`,
inverts it and transforms `previousPosition` with the inverse. The result is
where the actor stood one update ago, seen from where it stands now. That
vector, scaled by 0.15, is added to the rest position of every dynamics node.
The rotation is handled the same way. The angles of `rotation` are wrapped
into 0 to 2π, the difference to the stored `angle` is turned into a rotation
matrix (Z, then Y, then X), each node translation is rotated by it, and 0.3
times the difference between the rotated and the original translation is
added to the rest position. Afterwards `previousPosition` and `angle` take the
new values.

The push pulls the soft parts back against the movement, a little for a
step (0.15) and more for a turn (0.3). Reset flag `0x800` skips the push for
one update. `XenoActorWrapRotation` sets it after it copies the current
position and rotation into the "previous" fields, so a teleported actor does
not fling its hair across the room. `XenoActorResetSolverBodies` goes further.
It calls `XenoActorWrapRotation` and puts every solver body back to the rest
position of its dynamics node, with a zero accumulator.

`XenoActorShiftJoints(actor, direction, x, y, z)` adds the root offset
`vector70` to the translation of every dynamics node on the chosen axes, or
subtracts it for a negative direction. `XenoActorRequestJointShift` asks the
next update to add it on all three axes. `XenoActorApplyRootOffset(actor, x,
y, z)` moves the actor to where its body is (the root offset transformed by
the actor matrix) on the chosen axes and subtracts the offset from the
dynamics nodes. `XenoActorTransformOffset(actor, out)` only computes that world
point. These three have no callers in the game, nor has
`XenoActorRequestJointShift`.

### Object animation (.xst)

A model without a hierarchy can still be animated as a whole. An `.xst` file
holds clusters of baked values, one set per frame. The discs hold no `.xst`
file: the event files (`.xev`) carry the same clusters, and their set
placement records (`EMAP`) are what this code reads (see
[Skeletons and motion](../formats/skeletons-and-motion.md)). The word at `+0x53C` points to it, and
two functions apply it.

`XenoActorApplyClusterEntry` runs from `XenoActorUpdateJointAttach`, once per
frame for every actor, but only does something for an actor without a
hierarchy. The file starts with a header of 0x40 bytes and a count, followed
by cluster entries. Each entry is tagged `"CLST"` and holds a start frame, an
end frame, a stride and a type flag. A fixed part of 176 bytes is followed by
`stride` bytes of data. The function looks for the first entry whose frame
range holds `frame`. When the tag of an entry is wrong, it prints
`"*** Cluster is not \"CLST\" %c%c%c%c\n"` and stops. When the found entry
has type 1 (an object cluster), it reads its data at the frame offset `frame -
start`:

1. nine curve values from `+96` of the data: translation, rotation and scale.
   When the first is above -99999, they become `position`, `rotation` and
   `scale` of the actor,
2. the placement list of the cluster through `XenoActorApplyPlacementMatrices`,
   which builds one matrix per part of the sub-pack (translation, rotation
   Z, Y, X, scale) and sets bit 1 of the slot flags, but only when the list
   has exactly as many records as the sub-pack has matrices,
3. when present, fifteen visual curve values. Value 0 becomes `alpha` and
   switches draw flag `0x10000` on below 0.999. Value 1 switches draw flag
   `0x1000` on above 0.99999.

The curves are read with `tiMotionReadAnimatedValues`, the same reader the
skeleton motions use. Clusters of type 1 animate objects. Light clusters use
another type, see [Loading the light bank](#loading-the-light-bank).

`xenoActorApplyXstVisuals` in `src/main/xrgObjectParts.c` is the second reader. It
runs first in `XenoActorUpdateJointAttach` and works on the object animation
record that the package selected (`+0x640`). The record holds a data offset
(`+0x24`), an enable word (`+0x28`) and a selector (`+0x34`). The frame is the
integer at `+0x648`. With the selector at 0 the record holds six curve values,
otherwise fifteen. The values drive the draw state of the actor:

| Value | Effect on the actor |
| --- | --- |
| 0 | `alpha` (`+0x094`). Below 0.999 sets draw flag `0x10000`, otherwise clears it |
| 1 | Above 0.99999 sets draw flag `0x1000`, otherwise clears it |
| 3 | `shadowKind` (`+0x09C`). A negative value becomes 1 |
| 4 | Shadow strength (`+0x0A0`) |
| 6 | Fifteen-value form only. Above 0.99999 sets draw flag `0x2000` |
| 7 | Fifteen-value form only. Sort offset (`+0x0FC`). The six-value form writes 0 |
| 8 | Fifteen-value form only. Above 0.99999 sets draw flag `0x4000000` |

The header of `xrgObjectParts.c` describes the object as a "parts owner" with
"partsFlags", "partsValue", "partsCount" and "partsScale". Those are the draw
flags, the alpha, the shadow kind and the shadow strength of the actor.

### Parts models

The model library supports models whose parts move without a skeleton, such
as doors, machines and the moving pieces of a map. For such a model the
sub-pack has a parts animation block and `XenoActorRebuildBuffers` binds the
part matrices of the sub-pack to the package and allocates the part states
(see [Life of an actor](#life-of-an-actor)). Each update `xrgPartsAdvance`
moves the parts, and the draw uses the part matrices directly.

Five thin wrappers in `src/main/xrgObjectParts.c` reach the part states of an
actor. Each passes its value and the package at `+0x560` to a function of
`src/main/TiPartsAnim.c`.

| Wrapper | Calls |
| --- | --- |
| `xrgObjectSetPartsFlags(actor, mask)` | `XrgPartsSetFlags` |
| `xrgObjectClearPartsFlags(actor, mask)` | `XrgPartsClearFlags` |
| `xrgObjectResetPartsFlags(actor, mask)` | `XrgPartsResetFlags` |
| `xrgObjectSetPartsTime(actor, time)` | `XrgPartsSetTime` |
| `xrgObjectSetPartsWeight(actor, weight)` | `XrgPartsSetWeight` |

The script natives of `src/main/find_native_method.c`
(`sbNativeSetPartsFlags`, `sbNativeSetPartsFirstFraction`,
`sbNativeSetPartsSecondFraction`) call them on the parts object of the script
(`gameState->partsSelf`), so a map script can open a door or start a machine.
The parts animation itself is explained on the
[animation page](animation.md), the natives on the
[natives page](../scripting/natives.md).

`xenoActorResetParts(actor)` in `src/main/xenoActorState.c` calls
`xrgPartsResetStates` on the package, which puts all parts back to their
start. No code calls it.

`xrgObjectHasHumanSkeleton(actor)` reads the hierarchy (`rsrc[2]`, at `+0x50C`) and
returns 1 when the word at `+0x10` of the hierarchy, its joint count, is 30.
`src/main/playerController.c` uses it to tell a full human skeleton from other
models. With 30 joints it aims at global matrix 29, the head. Otherwise it
takes matrix 1 and raises it to 1.7 times its height.

## The clip sweep

The clip sweep makes an actor appear or disappear behind a moving plane. A
battle unit that vanishes breaks up behind a plane that moves through it. Each
update `XenoActorUpdateClipSweep` moves the
plane, and the draw passes it to the model library, whose break-up program makes the
pieces beyond it turn and drift away (see
[pxy: The break-up](pxy.md#the-break-up)).

The sweep is active while `sweepActive` (`+0x10C`) is not 0. Its size is the
radius of the model sphere (1.0 without a pxy model), stored in
`clipPlaneScale`. Each update adds the absolute value of `sweepSpeed` divided
by 30 to `sweepPhase`. With a negative speed the sweep stops itself when the
phase reaches 1, it clears `sweepActive` and the phase. With a positive speed
it stays at the end until the owner clears it. `moveState` chooses the
direction:

| moveState | Plane |
| --- | --- |
| 0 | Horizontal sweep along the facing of the actor, from half the size in front to half the size behind |
| 1 | The same from the other side (facing plus π) |
| 2 | Vertical sweep, plane tilted by -π/2 about X, over twice the size |
| 3 | Vertical sweep in the other direction (+π/2) |
| 4 to 7 | Diagonal sweeps, the plane tilted by ±π/4 or ±3π/4 and turned by ±π/2 |

The plane gets the facing of the actor added to its yaw and is moved to the
body (`vector70`) and to the actor position (translation of `localMatrix`).
The draw calls `pxySetBreakup` with the plane, `sweepActive`,
`clipValue`, `clipPlaneScale`, `clipValue3` and the geometry mask. When the
model pack has flag `0x2000`, the mask holds a bit for each geometry entry
whose flag word has bit `0x100000`, so only those pieces break up.

Two places start a sweep. The battle command `unitCmdVanish`
(`src/ov02/unit_cmd_vanish.c`) sets mode 3, speed 1, phase 0, pattern 2 and
the values 0.5 and 1.0, so the unit breaks up over 30 updates. The effect
sequences of `sdvExecActorSweepSeq` (`src/main/sdv.c`) copy a key row into the
source or target actor of a battle request: speed in tenths, the two values
and the start phase in hundredths, mode and pattern as bytes. Effects are
explained on the [effects page](sef.md).

## Distance fades

Three functions of the update fade actors by their distance to the active
camera (`xglStudioSelectGetActiveCamera(0)`). Only root actors fade. Children
take the fade of their parent in the draw.

`XenoActorUpdateDistanceFade` writes `alphaScale`, which the draw multiplies
into the opacity of the model. It has two independent parts.

- With draw flag `0x8000000` the actor fades out near the camera. The radius
  is `fadeRadius` or, when that is 0, the radius of the model sphere. The
  distance is measured from the camera to the body (`position` plus
  `vector70`). Inside the radius the actor is invisible, from the radius to
  1.6 times it the factor rises linearly to 1. A character that the camera
  passes through does not fill the screen.
- With draw flag `0x8000` the actor fades out far from the camera. The
  factor is 1 up to 25 times `XenoActorFadeDistanceScale` and falls linearly
  to 0 at twice that distance. The scale is set to 1.0 by
  `XenoActorPoolInitDefault` and by `XenoActorSetFadeDistanceScale`, which
  `src/main/stageState.c` and the script natives of
  `src/main/sbRuntimeNatives.c` call.

Both parts only work on a pxy model whose flags have neither `0x1` nor `0x80`
set. The draw tests `alphaScale` when either flag (mask `0x08008000`) is set.

`XenoActorUpdateShadowFade` writes the shadow fade `+0x13C`, which the draw
multiplies into the shadow strength. It runs for a round body (`+0x004` is
0) with draw flag `0x4000` and a pxy model whose flags have neither `0x1` nor
`0x80`. The radius is 20 times the body radius (`+0x010`). Within the radius
the factor is 1, beyond it falls linearly to 0 at twice the radius. With the
default body radius of 0.3 the shadow is gone at 12 units, long before the
far fade of the model starts. The names of
the two functions are swapped in effect. `XenoActorUpdateShadowFade` fades the
shadow, and `XenoActorUpdateDistanceFade` fades the model by the camera.

`XenoActorUpdatePartDistanceFade` fades single parts of a large model. It
runs with draw flag `0x40000000` and a part flag table set by
`XenoActorSetPartFlags`. The parts are those of the sub-pack. First every
part whose flag has bit 0 gets the opacity 255 again. Then, for every flagged
part, it takes the larger of the X and Z extents of its bounding box, places
the box at the part's matrix and measures the horizontal distance from the
camera to the part. Below the weight times the extent the part is invisible.
From there to 1.5 times that distance the opacity rises to 255. The weight
comes from `XenoActorSetPartWeights` (1 without a table). The result only
lowers the stored opacity, so another source of transparency is kept. The
stage model of the field uses this (`stageSetup` in `src/main/stageState.c`
sets flag `0x40000000`), so the pieces of the map that come close to the
camera fade out instead of filling the screen. The draw passes `partAlpha` to the sub-pack with
`nmlModelSetPartStrengths`.

```mermaid
flowchart LR
    CAM["active camera position"] --> D1["distance to body<br/>(position + vector70)"]
    CAM --> D2["distance to position"]
    CAM --> D3["XZ distance to each part"]
    D1 -->|"flag 0x8000000"| N["near fade<br/>0 inside r, 1 at 1.6 r"]
    D2 -->|"flag 0x8000"| F["far fade<br/>1 to 25 s, 0 at 50 s"]
    D2 -->|"flag 0x4000, round body"| SH["shadow fade +0x13C<br/>1 to 20 x radius, 0 at 40 x"]
    D3 -->|"flag 0x40000000"| PA["partAlpha<br/>0 inside w x extent, 255 at 1.5 x"]
    N --> AS["alphaScale"]
    F --> AS
    AS --> DRAW["model opacity"]
    SH --> SHD["shadow strength"]
    PA --> SUB["sub-pack part opacity"]
```

## Drawing

`XenoActorDisp` is the draw pass. It first calls `pxyAbortModel` to drop any
model state left from earlier code. Then it walks the active table and calls
`XenoActorDrawMotion` for every root without `attr` bit 3. While it walks, it
notes whether any drawn root has a visible shadow (shadow strength times
shadow fade above 0) of kind 6 or 7, the two kinds that are drawn as shadow
volumes. When one does, it opens the shadow pass with `ACT_DrawShadowBegin`,
calls `actorDrawShadowByType` for every actor without `attr` bit 3 (children
included) and closes the pass with `ACT_DrawShadowEnd`. The other ground
shadows of kinds 4 and 5 are only drawn in that pass as well, so they need a
shadow of kind 6 or 7 somewhere in the scene. Last, it clears
`gXenoActorSuppressFogFlag`.

`XenoActorDrawMotion` draws one actor and then its children. It does not draw
the model itself. It sets up the state of the model library (the `nml` and
`pxy` functions, explained on the [pxy page](pxy.md)) and hands the model pack
to `pxySubmitModel`, which builds the packets. The steps:

1. Clear draw flag `0x20000000`. When flag `0x2` or `0x4` is set, clear `0x2`
   and return. Flag `0x4` hides the actor and its children. Flag `0x2` skips
   one draw.
2. Build the actor matrix (`XenoActorPushMatrix`).
3. With `attr` bit 1 and joint matrices, draw the skeleton for debugging
   (`tiDrawJointDrawActor`), and with `attr` bit 2 also the collision rings of
   the hierarchy (`XenoActorDrawCollisionRings`).
4. Stop here unless `rsrc[0]` is a pxy model.
5. Set the draw matrix (`localMatrix`), the scale and, when the first byte of
   `sourceBlock` is not 0xFF, the colour block.
6. Lighting. A child takes the model of its parent as its light source
   (`pxySetParentModel`) and the camera fade of its parent. A root with draw flag
   `0x8` binds its light set (`xenoActorLightBindActor`, see
   [Actor lights](#actor-lights)) and passes it to the model. When the light
   set has a point light (the w of the first point position is above 0), the
   draw sets flag `0x20` and calls `nmlModelSetFlagBit40`. A root with flag
   `0x200000` calls `nmlModelSetFlagBit80000`. A root uses its own camera fade.
7. Fog. With draw flag `0x1` and no fog suppression, pass the fog colour
   (`+0x2D0`) and the four fog distances (`+0x2C0`).
8. Opacity. The opacity is the camera fade (flags `0x8000` or `0x8000000`)
   times the second fade (`+0x098`, flag `0x20000`) times `alpha` (flag
   `0x10000`). At 0 or below the model is dropped (`pxyAbortModel`). Below 1
   the draw switches on the stencil and the transparency, and keeps the
   depth write when the camera fade is involved or the range block of the
   pack asks for it.
9. Pass the switches of flags `0x400000` and `0x1000000`, the visibility bits,
   the sort offset (`+0x0FC`) and the model position (the root offset plus the
   height offset `+0x118`). Reset flag `0x80` and draw flag `0x200` add
   `nmlModelSetFlagBit200000` and `pxyHideModel`.
10. Store the root height in `+0x124` and the height of local matrix 0 minus
    0.5 in `+0x128`. They are the default bounds of the model shadow.
11. Choose the model shadow mode, see below.
12. With a hierarchy, build the skinning matrices. For each of the
    `nJointMatrix` joint matrices of the model pack, the draw multiplies
    global joint matrix `i + 2` by rest matrix `i` of the pack into a buffer
    reserved in the packet area (`xglPacketReserve`), and passes the buffer and
    the global matrices to the model library. It asserts that the hierarchy
    has enough transforms (`"pAct->motionPack.pHrcData->numTransform - 1 >=
    pPxyHead->nJointMatrix"`). It updates the part visibility from the motion
    (`tiMotionUpdateVisibility`) and the eye focus, see below.
13. Pass the texture pack (`rsrc[1]`).
14. When one of the flags of mask `0x141801C0` is set or a clip sweep runs,
    pass the shadow offset, the clip planes and the clip sweep (see below).
15. Build the render level. Flag `0x40000` adds 2, flag `0x2000` adds `0x40` and
    calls `pxyStateSetDirty`. Flags `0x800`, `0x1000` and `0x80000000` add their
    switches.
16. Pass `animTime` and the render level and submit the model. When the model
    library reports the model hidden after the submit (culled), set reset flag
    `0x10000`, unless flag `0x80000000` forces visibility. Otherwise clear it.
17. When the pack has a sub-pack, draw it as a second model with the same
    matrix, fog, light set and texture. Its opacity is `alpha` with flag
    `0x10000`, or the per-part opacity `partAlpha` with flag `0x40000000`. It
    uses `subVisibility`.
18. Draw the eight children with `XenoActorDrawMotion`.

```mermaid
flowchart TD
    D["XenoActorDrawMotion(actor)"] --> H{"drawFlags & 0x6"}
    H -->|set| R["clear 0x2, return"]
    H -->|clear| PM["PushMatrix, debug joints"]
    PM --> PX{"rsrc[0] is pxy"}
    PX -->|no| CH
    PX -->|yes| L["matrix, scale, colour block<br/>light: parent model or bound light set"]
    L --> FG["fog, opacity<br/>(camera fade x second fade x alpha)"]
    FG -->|"<= 0"| AB["pxyAbortModel, return"]
    FG --> SM["model shadow mode<br/>skinning matrices<br/>visibility, focus"]
    SM --> CP["shadow offset, clip planes,<br/>clip sweep"]
    CP --> SUB["pxySubmitModel(pack)<br/>hidden -> resetFlags 0x10000"]
    SUB --> SP{"sub-pack"}
    SP -->|yes| S2["second submit with alpha<br/>or partAlpha, subVisibility"]
    SP -->|no| CH
    S2 --> CH["DrawMotion on each child"]
```

### Draw flags

`drawFlags` at `+0x090` holds the switches of the draw. Many of them only
forward a switch to the model library. For those the table names the
function, and the [pxy page](pxy.md) explains what the switch does there.

| Bit | Meaning |
| --- | --- |
| `0x1` | Fog from the actor (`+0x2C0`, `+0x2D0`). Set by the light binding when the light bank has fog |
| `0x2` | Skip the next draw once |
| `0x4` | Hidden, with its children. The battle names it `ACTOR_STATE_HIDDEN` |
| `0x8` | Lit. Bind the light set from the light bank |
| `0x10` | The actor takes its light set from the light bank (required by the binding) |
| `0x20` | The bound light set has point lights (set by the draw) |
| `0x40` | The eye focus came from the hierarchy this frame (set by the draw) |
| `0x80` | Use `+0x0F8` and `+0x0FC` as the shadow offset |
| `0x100` | The eye focus was set by `xenoActorSetFocusDirection` |
| `0x200` | `pxyHideModel` |
| `0x400` | No update. `XenoActorDoit` skips the actor |
| `0x800` | `pxySetStateFlag4`. Set on a battle unit that vanishes |
| `0x1000` | `pxyStateSetFlag3E4Bit3`. Set by the object animation |
| `0x2000` | `pxyStateSetDirty` and render level `0x40`. Set by the object animation |
| `0x4000` | Shadow distance fade. The model shadow also needs the second fade `+0x098` to be at least 0.7 |
| `0x8000` | Far camera fade |
| `0x10000` | Use `alpha` |
| `0x20000` | Use the second fade `+0x098` |
| `0x40000` | Render level `0x2` |
| `0x80000` | One clip plane with a rotation, for one draw (`pxySetClipPlaneWithAngle`, with `alpha` as transparency) |
| `0x100000` | Two clip plane pairs, for one draw (`pxyAddClipPlanePair`) |
| `0x200000` | `nmlModelSetFlagBit80000` |
| `0x400000` | `pxyEnableRenderFlag10000` |
| `0x1000000` | `pxyEnableRenderFlag20000` |
| `0x2000000` | Cleared at the start of every update |
| `0x4000000` | `pxyEnableRenderFlag40000`. Set by the object animation |
| `0x8000000` | Near camera fade |
| `0x10000000` | `pxyRenderStatusSetBit10` |
| `0x20000000` | Cleared at the start of every draw |
| `0x40000000` | Part distance fade and `partAlpha` for the sub-pack |
| `0x80000000` | `pxyForceCameraVisibleSet`. The model counts as visible to the cameras |

No code of the actor library sets `0x2000000` or `0x20000000`. The owners may.
`XenoActorSetFlagAll(mask)` ORs a mask into the draw flags of every actor in
use. It has no caller.

### Model shadows

Besides the ground shadows drawn after all models, the model library can draw
a shadow of the model itself. The draw selects it from `shadowKind` when the
shadow strength (`+0x0A0`) times the shadow fade (`+0x13C`) is above 0, and,
with draw flag `0x4000`, the second fade is at least 0.7. All modes get the
strength times the fade as alpha, `+0x0F8` as plane height and `+0x12C` as
scale (`pxySetShadowMode(mode, alpha, height, scale)`).

| shadowKind | Model shadow | Extra parameters |
| --- | --- | --- |
| 1 | mode 1 | Bounds `shadowPlaneA` and `shadowPlaneB` when either is set, otherwise `+0x124` and `+0x128` (times 5 for a model sphere radius of 3 or more) |
| 2 | mode 2 | none |
| 3 | mode 3 | none |
| 8 | mode 4 | Bounds `shadowPlaneA` and `shadowPlaneB` |
| 9 | mode 5 | none |
| 0, 4 to 7 | none | Kinds 4 to 7 are ground shadows, see [Ground shadows](#ground-shadows) |

The model library marks modes 1, 4 and 5 in its render status (bit `0x2`).
The bounds come from the scene on the field: `gameLoopSceneDisplay` writes two
values of the game loop block into every actor each frame with
`XenoActorSetShadowPlanes`. Field characters use kinds 1 and 3, battle unit
models kind 2 (see [Who creates actors](#who-creates-actors)).

### Eye focus

A hierarchy can include a focus joint (its `focus` count is not 0 and bit
`0x4` of its flags is set). The draw reads the local matrix of that joint,
which follows the lead matrices (index `leadCountA + leadCountB +
leadCountC`), and stores its z and y translation in `focusX` and `focusY`. It
sets draw flag `0x40`. When the actor has draw flag `0x100` instead, the values
were set by hand and the draw leaves them. When either flag is set, the draw
passes the two values to the model library with `pxySetTrackCallerValues`, which
stores them in its render state (`trackCallerA`, `trackCallerB`), and clears
both flags. Draw flag `0x80` passes `+0x0F8` and `+0x0FC` through the same call.
The values come from a joint that the hierarchy calls its focus and the hand
set directions below are small up, down and sideways steps, which suggests
the direction of the eyes. What the model library does with the pair belongs
to the [pxy page](pxy.md).

`xenoActorSetFocusDirection(actor, direction)` in `src/main/xeno_actor_set.c`
sets the focus by hand. It moves `focusX` and `focusY` 10 % of the way toward
an entry of `gFocusDirectionOffsets` each call. It sets flag `0x100` while the
result is not zero and clears it when both values are 0. A direction of 9
or more does nothing. No code calls it.

| Direction | x | y |
| --- | --- | --- |
| 0 | 0 | 0 |
| 1 | 0 | -0.1 |
| 2 | 0 | 0.15 |
| 3 | 0.1 | 0 |
| 4 | -0.1 | 0 |
| 5 | 0.1 | -0.1 |
| 6 | -0.1 | -0.1 |
| 7 | 0.1 | 0.15 |
| 8 | -0.1 | 0.15 |

The table has a tenth entry (0, 0) that the function never reads.

### Hiding parts of a model

A model pack is made of geometry entries of 112 bytes, each starting with
its name. `XenoActorHidePart(actor, name)` sets the hide bit of the first
entry with that name, first in the sub-pack (`subVisibility`), then in the
main pack (`visibility`). `XenoActorShowPart` clears it. Both return 1 when a
part was found. The script natives of `src/ov02/batNativesActor.c` and
`src/main/sbRuntimeNatives.c` call them, so scripts can hide a named piece
of a model. `XenoActorFindPart` returns the index of a named
entry of the main pack and has no caller. The motion can also hide parts
through `tiMotionUpdateVisibility` in the draw.

### Clip planes

Draw flag `0x80000` cuts the model with one plane, given by a point
(`clipPlaneA`), angles (`clipPlaneB`) and a rotation (`clipRotation`), and makes
it transparent with `alpha`. Draw flag `0x100000` cuts the model with two
plane pairs. Both flags last for one draw and are cleared after use. The
clip sweep uses the same planes through a third call, described in
[The clip sweep](#the-clip-sweep).

## Actor lights

Every actor carries a light set of 0x180 bytes at `+0x140`. The model library
reads it when the actor is drawn with draw flag `0x8`. The light set is the
`XglLightSet` of `include/main/sv_get_image_item.h`. The debug dump
`lightSetLogDump` in `src/main/sv_scene_flags.c` prints it with the original
labels `"sDir"`, `"sCol"`, `"sSha"`, `"sPntP"` and `"sPntC"`, in runs of 7, 8, 3, 3
and 3 vectors.

| Offset | Field | Original label | Contents |
| --- | --- | --- | --- |
| `0x000` | `directions[6]` | sDir 0-5 | Directions of up to six directional lights |
| `0x060` | `viewDirection` | sDir 6 | Direction of the view light |
| `0x070` | `colors[6]` | sCol 0-5 | Colours of the directional lights |
| `0x0D0` | `ambientColor` | sCol 6 | First ambient colour |
| `0x0E0` | `ambientColorLower` | sCol 7 | Second ambient colour |
| `0x0F0` | `shadows[3]` | sSha 0-2 | Shadow directions |
| `0x120` | `pointPositions[3]` | sPntP | Positions of up to three point lights. A w above 0 marks a point light as present |
| `0x150` | `pointColors[3]` | sPntC | Colours of the point lights |

`XenoActorInit` fills the set with `xglLightSetDefaults`. Most owners leave it
there or write their own set. The field spawners build a set per object (see
[The nearest point light](#the-nearest-point-light)), the battle sets its
lights through `src/ov02/battleFogLight.c`. The light bank of
`src/main/xenoActorLight.c` is a third source, used by the event player. How light
sets reach the models is explained on the [sv page](sv.md), the light
functions of the system library on the [xgl page](xgl.md).

### The light bank

The bank is one block of 0x3B90 bytes. The source declares it as five
neighbouring symbols, and the code reaches all of it from the first one,
`xenoActorLightLoader`.

```
xenoActorLightLoader (0x3B90 bytes)
0x0000 +-----------------------------------------+
       | loader state (16 bytes)                 |  xenoActorLightLoader
       |   xstHeader, secondaryHeader,           |
       |   flags, requestedCount                 |
0x0010 | global light set (0x180)                |  gXenoActorLightTable (240)
       |                                         |  + gXenoActorLightSetupTable (144)
0x0190 | 33 slot light sets (33 x 0x180)         |  gXenoActorLightSlotSets (12704)
0x3310 | default slot record (0x20)              |  xenoActorLightSlotStates
0x3330 | 33 slot records (33 x 0x20)             |    (67 x 0x20 bytes)
       |   flags, position xyz, radius           |
0x3750 | default fog pair (0x20)                 |
0x3770 | 33 fog pairs (33 x 0x20)                |
       |   4 distances, colour 0-255             |
0x3B90 +-----------------------------------------+
```

Each slot has a light set, a slot record and a fog pair. The slot record
holds a flags word (value 1 for point lights or an enabled script light, 2
for a spot position, 4 for fog) and a position with a radius. The fog pair holds four fog distances and a colour.
The default record and the default fog pair belong to the global light set.

| Function | What it does |
| --- | --- |
| `xenoActorLightStateInit` | Forgets both headers, clears the flags and puts the global set and the 33 slot sets to their defaults. Called by `src/main/eventClusterRecords.c` when the event stream starts |
| `xenoActorLightResetBlocks` | Forgets the primary header, puts the global set to its defaults and zeroes the 33 slot sets and records. Called by `stageSetup` (`src/main/stageState.c`) |
| `xenoActorLightSetDefaults(set)` | All colours 0, directions 0 to 2 set to (0, 0, 1, 1), no point lights |
| `xenoActorLightTableGet` | Returns the global light set, which the event player passes to `xglLightPrepare` and `pxyModelRenderStateLoadLight` |
| `xenoActorLightSlotClear(slot)` | Clears the state word of one slot record |
| `xenoActorLightSetPointLight(slot, block, record)` | Writes a colour into slot set `slot` and copies a slot record |
| `xenoActorLightFlagsClear`, `xenoActorLightFlagIsSet` | Clear and test bit 0 of the loader flags |

### Loading the light bank

The lights of an event are animated. An event file carries light records,
each a light file tagged `"ELGT"` with up to 33 elements, and the event player
loads them every frame at the current event frame.
`xenoActorEventSetupLights` in `src/main/XenoActorEvent.c` clears the loader
flags, prepares the global light set and, for each light record of the
current event item:

1. `xenoActorLightLoadPrimaryFrame(record, frame)` reads the record itself as
   the global light set.
2. `xenoActorLightLoadElement(i, record, element, frame)` reads element `i` (at
   most `0x21`, 33) into slot set `i`, its slot record and its fog pair.

Afterwards it passes the global light set to the model library. Both loaders
read the same element layout. An element holds counts and offsets of seven
blocks of animated curves, each read with `tiMotionReadAnimatedValues` at the
frame. Every light starts with nine values of a transform (position at 0 to
2, rotation at 3 to 5).

| Block | Count used | Values | Result |
| --- | --- | --- | --- |
| Colour scale | 1 | transform, colour (4) | `pxySetColorScale` with the colour |
| Ambient | up to 2 | transform, colour and intensity | `sCol 6` and `sCol 7` = colour × intensity |
| Directional | up to 6 | transform, colour and intensity | direction = rotation (Z, Y, X) applied to (0, 0, 1, 1), colour × intensity |
| Point | up to 3 | transform, colour and intensity | position from the transform, colour × 128 × intensity, slot flag 1 |
| Shadow | up to 3 | transform, 4 values | shadow direction = rotation applied to (0, 0, 1, 1), value 3 into the w of the slot position |
| Spot | up to 3 | transform, 4 values | slot position from the transform, w = 1, slot flag 2 |
| Fog | any | transform, 7 values | fog pair: distances from values 3, 5, 4, 6, colour from values 0 to 2 × 255, slot flag 4 |

A second ambient light, more than three directional lights or any point
light sets bit 0 of the loader flags. The event player then sets bit 0 of its
own flags word (`flags3F50`). `xenoActorLightApplyFlag` would switch the
header scan of the model library off for that case.

The bank can also read lights from an `.xst` file of clusters. No such file
is on the discs, where the light records (`ELGT`) come in the clusters of the
event files.
`xenoActorLightSetPrimaryHeader` stores the file (and prints
`"*** not xst file! %c%c%c%c ***"` when it is not tagged `"XST "`),
`xenoActorLightSetCounter` stores the frame, and `xenoActorLightLoadFrame` finds
the cluster tagged `"CLST"` of kind 1 whose frame range holds the frame and
loads its light file like the event player does. It prints
`"*** xst is not light file!! ***"` for a cluster of another kind and
`"*** Element is not \"ELGT\" %c%c%c%c\n"` for a wrong light file.
`xenoActorLightApplySecondaryFrame` reads 36 curve values from a second `.xst`
file: the clip range of camera 0 (values 0 and 1), the timings of the GIF
state (values 4, 5 × 128 and 6) and, for a file whose scale word is above 1
and value 7 near 1, `pxyEnableFlag400000`. `xenoActorLightResetIfLoaded`
reloads the primary file. None of these functions has a caller in the game,
so this path is unused.

### Binding a light set to an actor

`XenoActorDrawMotion` calls `xenoActorLightBindActor(actor, point)` for a root
actor with draw flag `0x8`, with `localPosition`, the ground point under the
body, as the point. The binding:

1. returns at once when the actor has no model (`rsrc[0]`) or no draw flag
   `0x10`,
2. sets draw flag `0x8`,
3. copies the default fog pair into the fog of the actor and sets draw flag
   `0x1` when the default record has the fog bit,
4. when the actor has object animation data (`+0x53C` or the record at
   `+0x640` or the word at `+0x644`), looks up its light index with
   `xenoActorLightLookupIndex`. The index is the word at `+0x2C` of an entry of
   the object animation, found through the offset at `+0x5C` of the file or
   through the record at `+0x640`.
5. For an index of 0 or more it copies slot set `index` into the actor. When
   the slot has a spot position, it sets the first shadow direction to the
   normalised vector from the spot to the point, with w = 1. When the slot
   has fog, it copies the fog pair and sets draw flag `0x1`.
6. Without an index it copies the global light set and applies the default
   spot and fog in the same way.
7. Without any object animation data it copies the global light set.

The shadow direction step is written for the vector unit: it loads the two
positions, subtracts them and stores the difference, which
`xglVectorNormal` then normalises.

The light index comes from the object animation, so each actor of an event
gets the light that the event data assigns to it. The two Japanese messages
of `xenoActorLightSetPointLight` call these slots "CF lights". The first
reads "CFライトのIDで%d番が指定されました" (CF light ID %d was specified), the
second "CFライトは%d番までしかありません" (there are only CF lights up to
%d). They are printed when a slot index of 33 or more is given.

```mermaid
flowchart TD
    EV["event player, every frame<br/>xenoActorEventSetupLights"] --> PF["LoadPrimaryFrame<br/>global light set + default record, fog"]
    EV --> LE["LoadElement x up to 33<br/>slot sets, records, fog pairs"]
    SC["script natives<br/>sbNativeSetPointLight"] --> SP["SetSlotPosition<br/>slot colour, record position, radius"]
    PF --> BANK["light bank 0x3B90 bytes"]
    LE --> BANK
    SP --> BANK
    BANK --> BIND["xenoActorLightBindActor<br/>(draw flag 0x8 and 0x10)"]
    IDX["light index from the<br/>actor's object animation"] --> BIND
    BIND --> ACT["actor light set +0x140<br/>fog +0x2C0 / +0x2D0"]
    ACT --> MDL["nmlModelSetLight<br/>model drawn lit"]
    BANK --> NEAR["slotLightFindNearest<br/>field objects"]
```

### Script point lights

Two script natives of `src/main/find_native_method.c` write the slot records
directly. `sbNativeSetPointLight` takes eight arguments. Argument 1 is the
slot. Arguments 2 to 4 are a colour from 0 to 255, divided by 255 and
written into `sCol 2` (the third directional colour) of the slot set.
Arguments 5 to 8 are given in hundredths and become the slot record: a
position (5 to 7) and a radius (8), with the record flag set to 1.
`sbNativeLightClear` clears the state word of a slot record. The comment of
the native calls arguments 5 to 8 "scales" and the function
`xenoActorLightSetPointLight` is named after the position, but it writes the
colour into the set and the position only through the record. The natives
are listed on the [natives page](../scripting/natives.md).

### The nearest point light

`slotLightFindNearest(object)` looks through the 33 slot records for the
nearest one that has flag 1, a radius other than 0 and the object within its
radius. For that slot it computes the unit vector from the object to the
light and the colour of the slot (`sCol 2` of the slot set) scaled by
`1 - distance / radius`, and returns them in a static light set
(`sSlotLightOutput`) as direction 2 and colour 2. `src/main/mapUnitHelpers.c`
uses the result when it builds the light set of a field object: it adds the
vertex colour of the map under the object to the first two colours and the
ambient colour, takes direction 2 and colour 2 from the nearest point light
(or clears colour 2 when there is none) and copies the 0x180 bytes into the
model. A point light that a script places with `sbNativeSetPointLight`
therefore lights the field objects near it, fading out at its radius.

## Ground shadows

The ground shadows are drawn after all models, in one pass of
`XenoActorDisp`. `actorDrawShadowByType` in `src/main/actorShadow.c` chooses
the shadow of each actor by `shadowKind`. It does nothing for an actor
without global joint matrices (`+0x650`), so only actors with a hierarchy get
a ground shadow. The four drawing functions and the begin and end packets
are in `src/main/actorGroundShadow.c`.

| shadowKind | Ground shadow | Function |
| --- | --- | --- |
| 0, 1, 2, 3, 8, 9 | none (kinds 1 to 3, 8 and 9 are model shadows) | none |
| 4 and any value above 9 | soft circle | `DrawCircleShadow` |
| 5 | foot contact shadows | `DrawZeldaShadow` |
| 6 | drop circle volume | `DrawDropCircle` |
| 7 | drop shadow (no geometry) | `DrawDropShadow` |

As described in [Drawing](#drawing), the pass only runs when a root actor
with a visible shadow of kind 6 or 7 is in the scene. All four functions
work in screen space. They transform their points with
`xglRotTransPersN` for the first of the two studio cameras that is active,
build GIF packets in the scratchpad and send them with
`nmlModelDirectSend`. A point outside the screen window or behind the camera
cancels the shadow, or for the drop circle marks the point as invalid. The
height of the ground comes from the collision object of the actor: the
float at `+0x6B8` is the height that the map probes found, or -1000 when none
was found, in which case the actor position is used. Every shadow is lifted
0.02 above the ground.

```mermaid
flowchart TD
    DISP["XenoActorDisp"] --> Q{"a drawn root has shadow strength x fade > 0<br/>and kind 6 or 7"}
    Q -->|no| END["no ground shadows this frame"]
    Q -->|yes| B["ACT_DrawShadowBegin"]
    B --> LOOP["for every actor without attr bit 3:<br/>actorDrawShadowByType"]
    LOOP --> K{"shadowKind"}
    K -->|"4 or > 9"| C["DrawCircleShadow"]
    K -->|5| Z["DrawZeldaShadow<br/>joints 9 and 5"]
    K -->|6| DC["DrawDropCircle"]
    K -->|7| DS["DrawDropShadow"]
    K -->|"0-3, 8, 9"| N["nothing"]
    C --> E["ACT_DrawShadowEnd"]
    Z --> E
    DC --> E
    DS --> E
```

### Soft circle

`DrawCircleShadow` builds a flat octagon of radius r (the body radius at
`+0x010`) around the actor on the ground, turned by the facing. Its 16 points
describe the centre and the octagon around it (the diagonal corners at 0.7 r
on both axes), as two strips of eight. A table of point flags gives the
centre the alpha of the shadow strength times 90 and the rim alpha 0, so the
shadow fades out toward its edge. The points go out in two batches of eight between a setup
packet and a restore packet.

### Foot contact shadows

`DrawZeldaShadow` draws two small shadows, one under each of two joints of the
skeleton (global matrices 9 and 5, combined with matrix 1). In the ordinary
character skeleton these are the two ankles: the foot records of 391 of the
393 hierarchies with foot records lie exactly on joints 5 and 9 (see
[Skeletons and motion](../formats/skeletons-and-motion.md)). The shape is a five point fan around the joint: the joint
itself, two points 0.1 to the sides, one 0.15 behind and one at a distance r
in front. The fan is turned toward the light by the angle
`atan2(-x, -z)` of the light direction, which is the first shadow direction of
the actor's light set when its w is not 0, otherwise the first directional
light. The length r is `sqrt(1 - y²) × 0.5` of that direction, at least 0.15,
so a low light gives a long shadow and a light from above a short one.

The alpha depends on how high the joint is above the ground:
`(0.05 - (height - 0.13)) × 20`, clamped to 0 and 1, times 96. A foot on the
ground (up to 0.13 above it) casts a full shadow, a foot lifted 0.18 or more
casts none.

### Drop circle

`DrawDropCircle` draws a shadow volume. It builds a ring of eight points (the
same octagon of radius r) at 0.2 above the ground and another at 0.5 below,
16 points in all, and joins them into 14 quads with the index table
`gDropCircleQuadIndices` (in `src/main/xenoActorLight.c`). When the actor has a
root offset (`vector70` not zero), global matrices and a pxy model, the centre
height is the lowest joint of the model instead of the ground, so a jumping
or lying character keeps its shadow under its body.

The quads are classified by the sign of their projected area into back and
front faces (`DrawDropShadowSubChk`). The volume is drawn in three passes:
the back faces with alpha 0 (`DrawDropShadowSubBack`), a pass switch packet,
the front faces textured with the screen itself at their own screen
positions (`DrawDropShadowSubFront`, texture coordinates from the screen
coordinates minus `0x6FF8` and `0x71F7`, scaled by 1/8192) and the back faces
again with the value 128. The begin packet of the pass
(`ACT_DrawShadowBegin`) turns off Z writes (`ZBUF` with the write mask
set), sets the alpha test to fail every pixel but still write the frame
(`TEST` 0x71001: alpha test "never" with "frame buffer only" on failure, Z
test "greater"), sets the frame buffer with a write mask of `0x00FFFFFF`
(only the alpha channel written) and draws one sprite of 512 by 448 pixels,
the whole screen, with the alpha 0x80. It then sets the frame buffer again
without the mask. The alpha channel of the screen thus starts at 0x80 before
the volume is drawn. Together the passes most likely use that alpha channel
as a mask, so that only the ground pixels inside the volume are darkened. The
registers of the three passes that would prove it are filled at run time and
belong to the rendering code. The shadow strength times 90 is the alpha of the front pass. The
GS details belong to the [rendering page](../architecture/rendering.md).

### Drop shadow

`DrawDropShadow` sends the setup packet with the shadow alpha, builds a
flattening matrix from the light direction (the same choice as the foot
shadows: x and z of the direction shear the y axis) and sends the restore
packet. It draws nothing between the two. The function that would draw the
limb volumes, `DrawDropShadowSub`, walks a list of contact records (a matrix
index and two widths per segment, a terminal record with an offset and an
axis) and builds 16 points per segment with the index table
`gDropShadowSubQuadIndices`. No code calls it, so kind 7 casts no visible
shadow. `ActClampDecrementedFloat` in the same file has no caller either.

The file also holds `itemLinksLoadFromChr` (see [The resource set](#the-resource-set))
and the 112-byte packet `gXglFontStatePacket`, which `src/main/xgl_font.c`
sends at the start of every flush of the text queue.

## Who creates actors

Each system that shows 3D models creates its actors in its own way. The
table above in [What an actor is](#what-an-actor-is) lists them. This section
gives the settings each one chooses, because they explain which of the
switches above the game really uses.

### Field

The field objects are display models, `RgDispModel` records, whose
spawners and slot handlers are explained on the
[map units page](../game/map-units.md). Each one allocates an actor, fills its
resource set through `actorModelLoad` and `actorModelSectionELoad` (pool
keys of the form `0xCF01xxxx` for characters), rebuilds its buffers and sets
its first motion with a blend length of 12 frames.

- `src/main/playerSpawner.c` creates the characters. Its records set draw flags
  `0x20008` (lit, second fade) and `0x4000` (shadow fade) when the record asks
  for it, a body shape and body extents (0.64 wide and 1.5 high for a person,
  4.5 and 8.0 for a large creature), and shadow kind 1 or 3. The opacity of a
  character comes from the state block of the field.
- `src/main/doorSpawner.c` creates the models of the map slots with draw flags
  `0x24008`, plus the far fade (`0x8000`) and `0x4000000` when the model option
  bits of the game loop ask for them.
- `src/main/treasureBoxSpawn.c`, `src/main/trap.c` (flags `0xC`, lit and hidden at
  first), `src/main/breakablePart.c`, `src/main/pickupCreate.c` and
  `src/main/actorChild.c` create the other placed models and their children.
- `src/main/playerController.c` creates helper models next to the player,
  hidden with flag `0x4`, and models with flags `0x24000`.
- `stageSetup` in `src/main/stageState.c` creates the map model itself and
  gives it the part fade (`0x40000000`) with the part tables of the stage. It
  also resets the light bank.

### Real-time events

The event player registers the actors of an event file with
`eventActorRegister` (`src/main/eventClusterRecords.c`) and fills them in
`src/main/XenoActorEvent_ReadItem.c`, through `itemLinksLoadFromChr` for the
character bundles. It sets 30 solver passes, gives the actors their object
animation and their light index, and loads the light bank every frame. Its
own clusters, elements and timing are explained on the
[cutscenes page](../scripting/cutscenes.md).

### Battle

`battleTestLoop` (`src/ov02/battle_scene.c`) rebuilds the pool when a battle
starts, so the field actors are gone during a battle.

- `src/ov02/unit_cmd.c` creates the motion actor of each battle unit with
  shadow kind 2 (a model shadow), shadow strength 0.5 and alpha 0, and one
  child actor per weapon model with alpha 0. The units fade in from there.
  `unitChildModelBind` (`src/ov02/battle_model_load.c`) attaches the weapons
  to the joints listed in the unit data. `src/ov02/actionSession.c` adds a
  fourth child.
- `src/ov02/battleMapRecord.c` creates hidden actors (`ACTOR_STATE_HIDDEN`) for its
  model slots.
- `src/ov02/robo.c` creates the E.S. from `.chr` bundles. It asserts that the
  model, texture, hierarchy, node file and motion table are present, with
  the texts `"pAct->rsrc[XAct_Rsrc_MDL]"` to `"pAct->rsrc[XAct_Rsrc_XAP]"`, sets
  state bit `0x80` with `xenoActorSetMotionStateBit80`, shadow kind 0 and strength
  0.5, attaches the weapons of the E.S. to its joints and fades the E.S. and
  its members with `alpha` and draw flag `0x10000`.
- The battle drop effects call `actorSuppressFogThisFrame`
  (`src/ov02/battle_special_action.c`), which sets `gXenoActorSuppressFogFlag` so
  that no actor gets fog in the next draw.

The battle is explained on the [battle engine page](../game/battle-engine.md)
and the E.S. on the [E.S. battle page](../game/es-battle.md).

### Title, minigame, database and tests

- `Title` in `src/ov01/title.c` builds a pool, loads the bundle
  `"mdl\\obj\\E3obj288.chr"` with the motion table `"mnu\\obj288.xap"` and
  fades the model with the menu (`alpha` = menu alpha / 128 and draw flag
  `0x10000`, named `ACTOR_STATE_FADING`). See the
  [title page](../game/title-and-boot.md).
- `src/ov04/actor.c` creates the pieces of the minigame board with no shadow
  (kind 0, strength 0) and stores its emitter model table in `rsrc[9]`. See the
  [minigame engine page](../game/minigames/hakox-engine.md).
- `src/main/modelViewer.c` shows a model in the model viewer with shadow kind 0
  and draw flags `0x80000008` (lit, always visible to the cameras). See the
  [model viewer](../game/database-viewer.md#the-model-viewer).
- The developer programs (`src/main/Gtest.c`, `BlendTest.c`, `CullingTest.c`,
  `ScisTest.c`, `XstAnimTest.c`, `CFLLightTest.c`, `TiWater.c`, `glow.c`,
  `MotionViewer.c`) load their files from the host disk with paths such as
  `"host0:/home/xeno/work/iwase/xst_test/gaignunH01.xst"` and drive actors
  directly. They are described on the [debug tools page](../game/debug-tools.md).

## Battle actor slots

`src/main/battleActorSlots.c` keeps a small cache for the battle. It has eight
slots of 0x60 bytes (`gActorSlots`), one per battle participant, and each
slot copies a few values of the participant's actor so that the battle
cameras and the battle text can read them without asking the battle for
them every time.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `0x00` | `s8` | `loadedBits` | Bit 0 the slot is loaded, bit 1 the radius was set by hand |
| `0x04` | `XenoActor *` | `actor` | The actor of the participant (`battleSlotMotionActorGet`) |
| `0x10` | `Vector4` | `placement` | A copy of the actor position, taken when the battle mode word 3 is 4 |
| `0x20` | `Vector4[3]` | `vectors` | Three tracked points, for the tags 32, 33 and 34 |
| `0x50` | `float` | `radius` | Radius of the participant (`battleSlotRadiusGet`, or set by hand) |
| `0x54` | `int` | `level` | Result of `battleSlotLevelGet` |
| `0x58` | `int` | `extent` | Result of `battleSlotExtentGet` |

`actorSlotLoad(slot)` fills one slot. It stores the actor, copies the
placement in mode 4, and updates the three tracked points with
`actorSlotClampVector`. That function reads the current point from the battle
(`battleActorMatrixLoad`) and pulls the stored point toward it, so that the
stored point never lags more than 0.2 behind (2.0 when the first battle mode
byte is not 0). While the ready flag is set, the point is copied without
lag. The radius, level and extent are read only once, when the slot is not
loaded yet.

| Function | What it does |
| --- | --- |
| `actorSlotsInit` | Clears all slots and sets the ready flag. Called when the battle state is reset |
| `actorSlotsLoadAll` | Loads every slot, then clears the ready flag |
| `actorSlotsSetReady` | Sets the ready flag, so the next load copies the points directly. Called when the battle phase changes |
| `actorSlotsClearFlags` | Clears the loaded bit of every slot |
| `actorSlotGetActor`, `actorSlotGetRadius`, `actorSlotGetLevel`, `actorSlotGetExtent`, `actorSlotGetVector`, `actorSlotGetPlacement` | Read a slot, loading it first when needed (except the actor) |
| `actorSlotSetRadius` | Sets the radius and marks it as set by hand. The battle camera script (`src/main/bcam.c`) uses it |

The users are the battle mode and text code (`src/main/battleMode.c`,
`src/main/battleCamShot.c`, `src/main/battleCamShotState.c`), the camera waves
(`src/main/cameraWave.c`), the ring source of the Ti library
(`src/main/battleCameraFraming.c`) and the battle camera script (`src/main/bcam.c`).
The slot cache belongs with the battle cameras, explained on the
[cameras page](../game/cameras.md).

```mermaid
flowchart LR
    BAT["battle participants"] -->|battleSlotMotionActorGet| LOAD["actorSlotLoad(slot)"]
    LOAD --> CL["actorSlotClampVector x 3<br/>lag at most 0.2 or 2.0"]
    LOAD --> RAD["radius, level, extent<br/>(once)"]
    CL --> SL["gActorSlots[8]"]
    RAD --> SL
    SL --> BC["bcam.c, cameraWave.c"]
    SL --> BT["battleMode.c, battleCamShot.c"]
    SL --> RS["battleCameraFraming.c"]
```

## Marker data

`src/main/battleMarkerData.c` holds no code. It holds the data of the battle
screen code in `src/main/hudPanels.c` and `src/main/damageNumbers.c`, which is
explained on the [battle HUD page](../game/battle-hud.md).

| Symbol | Size | Use |
| --- | --- | --- |
| `gDamageMarkerTableA[5]` | 5 × 0x40 bytes | Up to five actors that have marker texts over them: the actor, a world point, its screen position, three channel levels that start at 128 and fade by 8 per step, step counts and a channel mask (`damageMarkerARegisterActor`, `damageMarkerATick`, `damageMarkerATexts`) |
| `gDamageMarkerSetB[5]` | 5 × 0x40 bytes | A second table of the same layout for a second kind of marker |
| `gSceneOriginTable[6]` | 6 words | Three screen positions: (80, 30), (42, 30), (14, 30) |
| `gDamageNumberGroupPositionsValue` | 80 bytes | Positions of the plane slot groups (`src/main/damageNumbers.c`) |
| `gDamageNumberGroupActorPointers` | 32 bytes | Actors of the plane slot groups |
| `gMrPackStateBlock[12]` | 48 bytes | A state block whose four tail words `stateTailClear` clears |

When `damageMarkerARegisterActor` registers an actor, it takes the height of joint
1 of the actor (`xenoActorJointPointTransform` in `src/main/hudPanels.c`, which
calls `xenoActorTransformJointPoint`) at the x and z of the actor position as
the point of the markers. `gDamageMarkerSetB` takes node 2 of the actor through
`XenoActorMulVector`.

## Small helpers

Three more helpers sit in `src/main/xeno_actor_set.c` and
`src/main/xenoActorState.c`:

- `xenoActorTransformJointPoint(actor, joint, out)` multiplies `localMatrix` by
  global joint matrix `joint` and transforms the point (0, 0, 0, 1) with the
  product. The result is the world position of the joint. The battle screen
  code (`src/main/hudPanels.c`) uses it.
- `xenoActorTransformPoint(actor, out)` builds the transform stored in the
  hierarchy (translation, rotation Z, Y, X, scale) and applies it to the
  point stored with it. It returns 0 for an actor without a hierarchy. No
  code calls it.
- `xenoActorSetMotionStateBit80(actor)` sets bit `0x80` of state A. The E.S. code
  calls it after it rebuilds an E.S. In the Ti library the bit makes `tiDynamicsCollSolveNode`
  call `tiDynamicsCollClampHeightFloor` for every dynamics body, which lifts a body
  that sinks below 0.03 in the model space of the actor back to 0.03 and
  pushes it upward by 0.7 times its depth. The physics parts of the E.S. thus
  never sink below the ground the machine stands on.

`XenoActorMulMatrix`, `XenoActorMulVector` and the three `XenoActorSetVector`
functions are covered in [Parents, children and attachments](#parents-children-and-attachments)
and [Motion channels and modes](#motion-channels-and-modes).

The source file of the actor library also holds nine short strings in its
small data, `"han"`, `"xx"`, `"bg"`, `"col"`, `"ry"`, `"rx"`, `"az"`, `"ay"` and
`"ax"`. They read like the labels of a debug display of an actor's
transform. The debug font code (`src/main/xgl_font.c`) refers to the first of
them through `gXenoActorShortNameHan`.

### Functions without callers

The library contains functions that no code of the game calls. They work and
show what the library offers.

| Function | File |
| --- | --- |
| `XenoActorPoolGet`, `XenoActorGetPoolCount` | `src/main/xenoActor.c` |
| `XenoActorSetFlagAll` | `src/main/xenoActor.c` |
| `XenoActorRequestMode` (its request is still honoured by the update) | `src/main/xenoActor.c` |
| `XenoActorSetPlayRange` | `src/main/xenoActor.c` |
| `XenoActorSetStateBit800`, `XenoActorSetStateBit200` | `src/main/xenoActor.c` |
| `XenoActorMulMatrix`, `XenoActorSetVector`, `XenoActorSetVectorUniform` | `src/main/xenoActor.c` |
| `XenoActorRequestJointShift`, `XenoActorApplyRootOffset`, `XenoActorTransformOffset` | `src/main/xenoActor.c` |
| `XenoActorFindPart` | `src/main/xenoActor.c` |
| `XenoActorAttachAtSlot`, and `XenoActorAttachChild`, which only `XenoActorAttachAtSlot` calls | `src/main/xenoActor.c` |
| `xenoActorSetFocusDirection`, `xenoActorTransformPoint` | `src/main/xeno_actor_set.c` |
| `xenoActorResetParts` | `src/main/xenoActorState.c` |
| the `.xst` light path (`xenoActorLightSetPrimaryHeader`, `xenoActorLightSetCounter`, `xenoActorLightLoadFrame`, `xenoActorLightSetSecondaryHeader`, `xenoActorLightApplySecondaryFrame`, `xenoActorLightResetIfLoaded`, `xenoActorLightStateClear`, `xenoActorLightHasHeader`, `xenoActorLightScratchGet`) | `src/main/xenoActorLight.c` |
| `DrawDropShadowSub`, `ActClampDecrementedFloat` | `src/main/actorGroundShadow.c` |
| `actorShadowEmpty` (an empty function) | `src/main/actorShadow.c` |
