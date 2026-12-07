# sdv: the effect sequence driver

An effect in Xenosaga Episode III is more than a cloud of particles. A special attack can also move the battle camera, shake the screen, draw a ribbon behind a sword, slice a character with a moving cutting plane, bend hair and cloth with a gust of wind, start a full-screen filter and put a lens flare over the picture. `sdv` is the layer of the effect system that runs these timed parts. Each effect of [sef](sef.md) has a table with six small timelines next to its particle lines. Once per effect step `sdv` advances each timeline and turns the rows it reaches into actions in other systems.

The timelines are **key sequences**: tables of 16-bit rows whose first value is the frame at which the row fires. `sdv` owns the reader of these tables, the rule that lets a row wait for the **hit signal** of an attack, and one executor for each kind of row: the actor sweep, wind, the camera schedule, the special slot effects, the ribbon trails (the source calls them alters) and the lens flares. It also owns the projection of effect points to screen coordinates that the special effects and the particle drawing of [screen effects](screen-effects.md) share.

`sdvExecActorSweepSeq` sets up a clip plane that sweeps through an actor. The `sdvFlare` functions and the table `gSdvFlareTable` implement a lens flare, which the effect record marks with `hasFlares` and `flareOwner`. The "special" records drive the slot effects of the screen filter system. The "alters" are ribbon trails. Each section below says what the part is and then uses the name of the source.

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/main/sdv.c` | The sequence reader (`sdvCheckSeqKey`, `sdvStepSequence`, `sdvProgressKey`), the actor sweep executor `sdvExecActorSweepSeq`, the wind slots and wind keys (`sdvWindAcquireSlot`, `sdvWindUpdateKeys` and the rest), the camera selection and the camera schedule (`sdvSelectCamera`, `sdvCameraScheduleUpdate`), the point projection `sdvProjectEffectPoint`, the special records and their tracks, the slot event decoder `sdvApplySlotEvent`, the alter trails (spawn, step, draw, reset) and the constant tables of these parts |
| `src/main/sdvFlareTable.c` | The lens flare table: allocation and release of flare heads and image records, the per-frame update `sdvFlareUpdateOwner` that follows the flare keys, the encoder of image pairs into GS TEX0 words, and `sefPacketFlush` |
| `src/main/sdvFlareAccess.c` | The two checked accessors of the flare table (`sdvFlareHeadGet`, `sdvFlareImageGet`) and three stub functions that return 0 |
| `src/main/sdvFlare.c` | The drawing of the lens flares: `sdvFlareBlockDraw`, `sdvFlareQueueDraw`, the five ghost sprite sets `gSdvFlareSprites` and `sdvReleaseFlareBlock` |
| `include/main/sdv.h` | `SdvSequence`, `SdvScheduleChannel`, `SdvCameraSchedule`, `CameraPadOverride` and `sdvSpecialBuf` |
| `src/main/xgl_camera.c` | Starts with three helpers that carry the name of sdv: `sdvStoreValue`, `sdvInitSpecialWork` and `sdvSetCameraPadOverride`. They belong to the camera pad code, see [the sdv camera helpers](#the-sdv-helpers-of-the-camera-code) |
| `src/main/seft.c` | The caller of every executor: `sefScheduleEffectRecord` binds the tables of an effect and `sefRunEffectRecords` steps them. The file belongs to [sef](sef.md) and [sef drawing](sef-drawing.md) |
| `src/main/sv_get_image_item.c` | The scene draw `svDrawScene`, which calls `sdvDrawAlters`, `sdvAlterDrawOwned` and `sdvFlareBlockDraw`. It belongs to [sv](sv.md) |
| `src/main/filter.c` | The slot system (`slotSetupMode0`, `slotUpdateMode1`, `slotReleaseChecked`) that the special effects drive. It belongs to [screen effects](screen-effects.md) |

## How the parts fit together

An **effect record** is one running effect. The sef core creates it from an effect table, loads up to 32 particle slots into it and advances its clock. When `sefScheduleEffectRecord` creates a record it reads six table addresses from the head of the effect table and binds them to six blocks of the record. From then on `sefRunEffectRecords` calls one `sdv` executor for each block in every effect step.

Each executor reads its own row format and talks to a different system. The actor sweep writes the sweep fields of the source or target actor. The wind sequence drives the directional and point wind sources of the animation library. The camera schedule feeds key points to the studio camera. The special sequence starts slot effects of the screen filter system. The alter sequence creates ribbon trails that `sdv` samples and draws itself. The packet sequence creates lens flares that `sdvFlareBlockDraw` draws at the end of the scene.

All executors resolve actors and positions through the **battle request**, the block that names who performs the effect and who receives it. The sef core copies the request words of the record into a global block before it calls the executors, and `sefGetRequestKeys` returns that block as `SefLinkedContext`. Its first two fields are the source actor and the target actor of the effect. The byte at `+0x20` is `waitHit`, which the key reader tests.

```mermaid
flowchart TD
    REC["Effect record<br/>(one running effect)"]
    REC --> SLOTS["32 particle slots<br/>(sef core)"]
    REC --> SQ1["sweep sequence<br/>sdvExecActorSweepSeq"]
    REC --> SQ2["wind sequence<br/>sdvWindUpdateKeys"]
    REC --> SQ3["camera schedule<br/>sdvCameraScheduleUpdate"]
    REC --> SQ4["special sequence<br/>sdvFeedOwnerSpecials<br/>sdvStartSlotEvents"]
    REC --> SQ5["alter sequence<br/>sdvStartSequenceAlters"]
    REC --> SQ6["flare sequence<br/>sdvFlareUpdateOwner"]
    SQ1 --> ACT["XenoActor<br/>sweep and clip plane fields"]
    SQ2 --> WIND["Ti wind sources<br/>4 slots"]
    SQ3 --> CAM["studio camera<br/>cameraIndexed* and camera waves"]
    SQ4 --> SLOT["slot system of filter.c<br/>32 special records"]
    SQ5 --> TRAIL["49 alter records<br/>sdvExecAlters, sdvDrawAlters"]
    SQ6 --> FLARE["16 flare heads<br/>64 image records<br/>sdvFlareBlockDraw"]
    SLOTS -. "raises" .-> HIT["gSdvHitReceived"]
    HIT -. "releases waiting rows" .-> SQ1
    HIT -. "releases waiting rows" .-> SQ5
```

The six blocks have different owners in memory. The wind, camera, special, alter, sweep and flare blocks are all fields of the same effect record, and the record array has 40 entries by default (`sefEffectRecordCount`). The records that hold the alters, the special tracks, the wind slots and the flares are not part of the effect records. They are global tables with their own limits: 49 alters, 32 special records, 4 wind slots, 16 flare heads and 64 flare image records. The wind slots, the special records, the alters and the packet table (heads and image records) sit next to each other in memory, see [Memory layout](#memory-layout-and-constants).

## The effect table header

An effect table is a block of 16-bit values. Every reference inside it is an offset counted in halfwords from the load tag of the effect script. `scGetImmAdrImmIdx2(loadTag, table, index)` turns entry `index` of a table into an address, and an absent entry gives the address 0. `sefScheduleEffectRecord` reads the first entries around the start of the table of an effect and passes the result to the record.

```text
 table[-1]   sweep sequence          -> record.effectSeq   stride 10 halfwords
 table[0]    wind sequence           -> record.wind        stride 11
 table[1]    camera table            -> sdvSelectCamera    (five script/weight pairs)
 table[2]    special sequence        -> record.special     stride 2
 table[3]    alter sequence          -> record.alter       stride 32
 table[4]    not read by sefScheduleEffectRecord
 table[5]    flare sequence          -> record.tail        stride 0 (rows of two halfwords)
 table[6..]  the particle slots of the effect (sefSpawnRecordItems)
```

`sefScheduleEffectRecord` clears the blocks of the record and then binds each address with the row size of its kind. The byte at `+0x08` of every sequence block is the current row, and the byte at `+0x09` is the row size in halfwords, which the source calls the stride. The camera block is cleared with 44 bytes and the flare block with 16 bytes.

| Block of the record | Offset in the run record | Type | Stride | Run by |
| --- | --- | --- | --- | --- |
| `effectSeq` | `+0x7C` | `SdvSequence` | 10 | `sdvExecActorSweepSeq` |
| `alter` | `+0x88` | `SdvSequence` | 32 | `sdvStartSequenceAlters` |
| `camera` | `+0x94` | `SdvCameraSchedule` (0x2C bytes) | none | `sdvCameraScheduleUpdate` |
| `special` | `+0xC0` | special owner (0x18 bytes) | 2 | `sdvFeedOwnerSpecials`, `sdvStartSlotEvents` |
| `wind` | `+0xD8` | `SdvSequence` | 11 | `sdvWindUpdateKeys` |
| `tail` | `+0xE4` | flare owner (0x10 bytes) | 0 (not read, the rows are two halfwords) | `sdvFlareUpdateOwner`, `sdvFlareBlockDraw` |

The source names the block at `+0x7C` `effectSeq` and its executor `sdvExecActorSweepSeq`. The rows really carry actor sweep values, see [the actor sweep](#the-actor-sweep-sequence). The record also remembers three values that the executors take as arguments: the effect key at `+0x70`, the sub key at `+0x13C` and the **entry id**, which `sefScheduleEffectRecord` stores in the field `entryId` after `svFindEffectMapperIndex`. The entry id selects the image list from which the flare and trail images are taken, see [sv](sv.md).

When an effect record is released, `sefReleaseEffectRecord` calls `sdvReleaseOwnerSpecials`, `sdvDestroyOwnerAlters` and `sdvReleaseFlareBlock` so that every global entry that the record owned goes back to its table. The wind slots are released separately by `sdvWindReleaseSlots`, which `sefRunEffectRecords` calls when the record has no active particle slot left.

## Key sequences

### The sequence block

`SdvSequence` (`include/main/sdv.h`) is the common head of five of the six blocks.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `float` | `elapsed` | Frames since the sequence started |
| `+0x04` | `short *` | `keys` | The first row, or 0 when the effect has no such table |
| `+0x08` | `signed char` | `position` | The next row to fire |
| `+0x09` | `signed char` | `stride` | Halfwords per row |

The first halfword of each row is its frame. The value `0x1000` (`SDV_KEY_END`) marks the end of a table. A row can also have bit `0x4000` (`SDV_KEY_WAIT_HIT`) set in its frame, in which case it waits for the hit signal and the frame is the low 14 bits (`SDV_KEY_FRAME_MASK`, `0x3FFF`).

### Stepping a sequence

`sdvStepSequence` adds one step to `elapsed` and returns the row that the new time reaches. If the current row is the end marker it returns `0x1000` at once. Otherwise it adds `gSdvFrameDelta[0]` and `0.0001` to the time, multiplies by 1000, truncates and divides by 1000 again. The time therefore keeps three decimals. It never rises above 4095. The function then calls `sdvCheckSeqKey`, which returns the row index when the current row is due and advances `position`, or `-1` when no row is due.

One call fires at most one row. Executors that must not lose rows call `sdvCheckSeqKey` again in a loop until it returns a value of `0x1000` or more or a negative number. `sdvStartSequenceAlters` and `sdvFeedOwnerSpecials` do this. `sdvExecActorSweepSeq` and `sdvWindUpdateKeys` take one row per step.

`gSdvFrameDelta[0]` is the third word of `sefKeyframeStepBlock` and holds the step of the current effect record in frames. `sefRunEffectRecords` computes it for each record: the frame step of the camera (`+4` of the block) multiplied by the speed factor of the record, rounded to a whole thousandth. `sdvStepAlter` sets it again from the owner record of an alter, so that a trail runs at the speed of its owner.

### The hit signal

An attack effect can hold rows back until the attack connects. Slot scripts of the effect raise the signal: when `sefRunEffectSlotScript` finds flag bit 0 (the value 1) in the flags of a slot and the byte `waitHit` of the battle request (offset `+0x20`) is not 0, it stores 1 in `gSdvHitReceived`. If that byte is 0, the same code releases the slot instead. The byte is part of the request of the record that is running, and the signal is a single global word, so a record whose own request has `waitHit` 0 can still see a signal that another record raised in the same step. `sefRunEffectStep` clears `gSdvHitReceived` at the end of every effect step, so the signal lasts for one step.

`sdvCheckSeqKey` reads the first halfword of the current row as `key`.

1. When bit `0x4000` of `key` is set, `gSdvHitReceived` is not 0 and `elapsed` has reached the frame (`key & 0x3FFF`), the row is decided at once. If the request byte `waitHit` of the running record is 0 the row is skipped: `position` advances and the result is `-1`. If `waitHit` is not 0 the row fires.
2. Otherwise the row fires when `elapsed >= key`. A row with bit `0x4000` has a value of at least `0x4000` here, which `elapsed` can never reach, so such a row waits until the signal arrives.

```mermaid
flowchart TD
    A["row key = keys[position * stride]"] --> B{"bit 0x4000 set<br/>and hit signal<br/>and elapsed >= frame?"}
    B -- yes --> C{"request.waitHit == 0?"}
    C -- yes --> D["skip the row<br/>position++<br/>result -1"]
    C -- no --> E["fire the row<br/>result = old position"]
    B -- no --> F{"elapsed >= key?"}
    F -- yes --> E
    F -- no --> G["not due<br/>result -1"]
```

The camera channels use a second reader, `sdvProgressKey(keys, &position, stride, elapsed)`, which takes the position and the time as arguments. It masks bit `0x4000` off the frame first and returns `0x1000` for the end marker. A due row with the wait bit set fires when the hit signal has arrived or when `waitHit` is set, and is skipped when neither is true. The decision is made at the moment the frame is reached. The row does not wait.

## The frame order of the executors

Each effect step the sef core runs `sefRunEffectRecords` for every live record. The record is skipped while its start delay counts down. For a running record the core latches the effect key in `gSefRecordKeyLatch`, fills the battle request block, builds the effect matrix and steps the particle slots. Then it calls the executors of `sdv` in a fixed order.

```mermaid
sequenceDiagram
    participant R as sefRunEffectRecords
    participant C as sdvCameraScheduleUpdate
    participant S as sdvExecActorSweepSeq
    participant W as sdvWindUpdateKeys
    participant P as sdvFeedOwnerSpecials
    participant A as sdvStartSequenceAlters
    participant F as sdvFlareUpdateOwner
    participant E as sdvStartSlotEvents
    R->>R: run the 32 particle slots
    alt record flag 0x40 clear
        R->>C: camera schedule at time t
        C-->>R: 1 while a channel plays
    end
    alt record flag 2 clear
        R->>S: sweep sequence
        R->>W: wind sequence with effect key and sub key
    end
    R->>P: special sequence, start rows and step tracks
    R->>A: alter sequence, start trails
    R->>F: flare sequence at time t
    opt halfword +0x0A of the record is not 0
        R->>E: start the slot effects of the special records
    end
    R->>R: no active slot left? release the wind slots, then release or restart the record
```

Two more calls belong to the step of the whole system. `sefRunEffectStep` calls `sdvExecAlters` once per step, before `sefUpdateAllEffectGroups`, so every alter advances exactly once per step whatever its owner does. The preview runner `sefRunEffectFrames` calls `sdvExecOwnerAlters` for the alters of one effect object instead. Drawing happens later in `svDrawScene`, see [Who uses sdv](#who-uses-sdv).

A record whose flag `0x400000` is set skips most of this work. It runs only the slot tallies and, when its halfword at `+0x0A` is not 0, `sdvStartSlotEvents`. Its clock, its particle slots and its sequences do not advance, and `sdvStepAlter` leaves the alters of such an owner where they are. The record is frozen, and only its slot effects are sent again each step. `sdvApplySlotEvent` copies the same flag into the studio block before it sends a slot effect (see [Sending a special to the slot system](#sending-a-special-to-the-slot-system)).

The halfword at `+0x0A` of the record decides two things on this page. `sefRunEffectRecords` calls `sdvStartSlotEvents` only when it is not 0, and `sdvDrawAlters` draws the alters of the record only when it is not 0. Its full meaning belongs to [sef](sef.md).

## The actor sweep sequence

The block at `+0x7C` of the record is the actor sweep sequence, and its executor is `sdvExecActorSweepSeq`. Its rows set the fields of an actor that make the actor model be cut by a moving clip plane. The part of the model on one side of the plane is treated differently from the rest. The battle command `unitCmdVanish` (`src/ov02/unit_cmd_vanish.c`) uses the same actor fields to cut a unit away over 30 updates (see [actors](actors.md)), and the model library treats the marked pieces as a break-up in which they drift away from the plane (see [pxy](pxy.md)). The fields of the actor are named `sweepPhase`, `sweepSpeed`, `clipValue`, `sweepActive`, `clipValue3` and `moveState` in `include/main/xenoActor.h` and are described in [actors](actors.md).

Each step `sdvExecActorSweepSeq` calls `sdvStepSequence`. When a row is reached, it reads the row as `SdvSweepKey` (ten halfwords, the stride of the sequence).

| Offset | Type | Field | Use |
| --- | --- | --- | --- |
| `+0x00` | `short` | frame | Frame of the row, `0x1000` ends the table |
| `+0x02` | `short` | `actorFlags` | Bit `0x200` selects the target actor of the request, else bit `0x100` selects the source actor. With neither bit the row does nothing |
| `+0x04` | `signed char` | `sweepActive` | Stored in the actor as the sweep state. The value 0 turns the sweep off |
| `+0x05` | `signed char` | `moveState` | Pattern of the cutting plane, 0 to 7 |
| `+0x06` | `short` | `velocity` | In tenths. The actor field `sweepSpeed` is this value times 0.1 |
| `+0x08` | `short` | `clipValue` | In hundredths, stored in the actor field `clipValue` |
| `+0x0A` | `short` | `angle` | In hundredths, stored as the start value of `sweepPhase` |
| `+0x0C` | `short` | `clipValue3` | In hundredths, stored in the actor field `clipValue3` |

The actor init gives `sweepSpeed` and `clipValue3` the value 1.0 and clears the other fields. The actor update `XenoActorUpdateClipSweep` runs while `sweepActive` is not 0. It adds `|sweepSpeed| / 30` to `sweepPhase` every call. A negative speed makes the sweep end by itself: when the phase reaches 1.0 the phase and `sweepActive` are set back to 0. A positive speed has no end, the plane keeps moving until another row stops the sweep. The update builds the two clip plane vectors `clipPlaneA` and `clipPlaneB` of the actor from the phase and the move state. The range of the sweep is the radius of the model sphere when the model has a `pxy` header, else 1.0.

| `moveState` | Plane | Travel |
| --- | --- | --- |
| 0 | Perpendicular to the facing of the actor (turned by its Y rotation) | Along the local Z axis |
| 1 | The same plane turned by half a circle | Along the local Z axis from the other side |
| 2 | Horizontal, angle `-π/2` | Along the height of the model, from the bottom for a negative speed |
| 3 | Horizontal, angle `+π/2` | The same height range in the opposite direction |
| 4 | Diagonal, angles `-π/4` and `-π/2` | Along the height range |
| 5 | Diagonal, angles `+π/4` and `+π/2` | The opposite direction of 4 |
| 6 | Diagonal, angles `-3π/4` and `-π/2` | Along the height range |
| 7 | Diagonal, angles `+π/4` and `-π/2` | The opposite direction of 6 |

The planes are moved to the position of the actor and the Y rotation of the actor is added to the angle. When the actor is drawn, `sweepActive`, `clipValue`, `clipPlaneScale`, `clipValue3`, the two plane vectors and a mask of the geometry parts that carry flag `0x100000` go to `pxySetBreakup`. The meaning of the three scalar values inside that call belongs to [pxy](pxy.md).

```mermaid
flowchart TD
    ROW["row reached by sdvStepSequence"] --> SEL{"actorFlags"}
    SEL -- "0x200" --> TGT["actor = request.target"]
    SEL -- "0x100" --> SRC["actor = request.source"]
    SEL -- "none" --> NONE["no actor, row ignored"]
    TGT --> SET["store phase, speed, count,<br/>value, value3, moveState"]
    SRC --> SET
    SET --> UPD["XenoActorUpdateClipSweep<br/>each actor update"]
    UPD --> PLANES["clipPlaneA and clipPlaneB"]
    PLANES --> DRAW["pxySetBreakup<br/>when the actor is drawn"]
```

## Wind slots and wind keys

An effect can blow wind that moves hair, cloth and water of the actors around it. The wind itself belongs to the animation library, which keeps four directional and four point wind sources (see [animation](animation.md)). `sdv.c` holds the table that ties these sources to the effects that own them and the executor that feeds them from a key sequence.

### Wind slots

`gSdvWindSlotArray` has four entries of eight bytes, the same count as the wind sources of the animation library. The index of a slot is also the index of the wind source it controls.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `int` | `key` | The effect key of the owner. 0 means the slot is free |
| `+0x04` | `unsigned short` | `subkey` | The sub key of the owner, the second part of its identity |
| `+0x06` | `short` | `windKind` | 0 for a directional wind, any other value for a point wind |

| Function | Behaviour |
| --- | --- |
| `sdvWindAcquireSlot(key, subkey, windKind)` | Takes the first free slot, stores the three values and returns the index, or `-1` when all four are used |
| `sdvWindFindSlot(key, subkey)` | Returns the index of the slot with this key and sub key, or `-1` |
| `sdvWindReleaseSlots(key, subkey)` | For every slot owned by the key and sub key, or for every slot when `key` is 0, switches off both the directional and the point source of that index and clears the slot |
| `sdvWindClearFirstSlot` | Clears slot 0 only |
| `sdvWindResetSlots` | Releases all slots, then clears slot 0. The effect reset calls it in `sefResetEffectWorld` and `sefResetSceneEffects` |

### Wind keys

The wind sequence has rows of eleven halfwords (`TiWindKey`). The two halfwords in front of the first row are a header: `keys[-2]` is the speed in hundredths and `keys[-1]` is the wind kind.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `short` | `frame` | Frame of the row, `4096` ends the table |
| `+0x02` | `short` | `positionKind` | Position kind for `sefGetPosition`: which object the offset is relative to |
| `+0x04` | `short[3]` | `positionOffset` | Offset in hundredths from that object |
| `+0x0A` | `short` | `rangeUpper` | Upper phase bound, in hundredths |
| `+0x0C` | `short` | `rangeLower` | Lower phase bound, in hundredths |
| `+0x0E` | `short` | `radius` | In hundredths. A negative value means a global wind. 0 and values from 20000 (`TIWIND_RADIUS_OFF`) switch the wind off |
| `+0x10` | `short[3]` | `direction` | Direction in hundredths. Read by the directional wind only |

`sdvWindUpdateKeys(sequence, effectKey, effectSubkey)` runs once per effect step for records that do not have flag 2.

1. It steps the sequence. When no new row is reached it keeps working on the row before the current position. Once the end row is the current row it returns and leaves the wind as it is.
2. A row is active when `elapsed` has reached its frame. When the next row is the end marker the row is used as it is. When the next row has another frame, the active key is a blend of the two rows. The blend factor is `((elapsed - frame) << 8) / (nextFrame - frame)`, a fixed point value with eight fractional bits, and each field is `current + (((next - current) * factor + 0x80) >> 8)`. The offsets, radius, ranges and direction are blended and the position kind is taken from the current row. Two rows with the same frame produce no active key.
3. The function finds the slot of the effect key and sub key or acquires a new one with the wind kind of the header. When all four are used it stops.
4. It converts the offset to a world position with `sefGetPosition`.
5. For a point wind (kind not 0) it disables the directional source of the slot and sets position, speed, the two range values and the radius of the point source. For a directional wind it disables the point source, sets the position, a normalized direction, speed, range and radius of the directional source.
6. The radius decides. A radius that is not 0 and below `20000` enables the source. A negative radius calls the radius setter with 0 and the global flag, any other value passes `radius * 0.01`. A radius of 0 or from 20000 disables the source and releases the slots of this owner.

```mermaid
flowchart TD
    A["step sequence"] --> B{"current row active<br/>and blend possible?"}
    B -- no --> Z["return"]
    B -- yes --> C["blend current and next row<br/>8-bit fraction"]
    C --> D["find or acquire slot<br/>(key, subkey)"]
    D -- "no free slot" --> Z
    D --> E{"windKind"}
    E -- "not 0" --> F["point wind:<br/>position, speed, range, radius"]
    E -- "0" --> G["directional wind:<br/>position, normalized direction,<br/>speed, range, radius"]
    F --> H{"radius not 0<br/>and below 20000?"}
    G --> H
    H -- yes --> I["enable the source"]
    H -- no --> J["disable the source<br/>and release the slots of the owner"]
```

## The camera schedule

Many attack effects take over the battle camera. The camera block of the record (`SdvCameraSchedule`, 0x2C bytes) holds the camera that was chosen when the effect was created and four key tracks that move it. The tracks are described below. How the studio camera combines them with the battle camera script belongs to [cameras](../game/cameras.md).

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x04` | `int` | `camera` | Address of the chosen camera script, 0 when none |
| `+0x09` | `unsigned char` | `animation` | Cleared when a camera is chosen |
| `+0x0C` | `SdvScheduleChannel[4]` | `channels` | Four tracks of eight bytes each: the current row (short at +0), the row address (pointer at +4) |

### Choosing a camera

`sdvSelectCamera(schedule, scriptBase, cameraEntryTable, request)` runs when `sefScheduleEffectRecord` creates the record. The table of the effect has five entries of two halfwords: a script address and a weight. Entries 0 to 3 are four alternative cameras and entry 4 is the **override camera**.

1. It rolls a random number with `xglRandomNext() % 100`. The roll is made even when the table is absent.
2. It reads the five script addresses and the five weights.
3. The override camera is wanted when bits 8 and 9 of the request word at `+0x28` are not both 0 (the value of `bits & 0x300` is `0x100`, `0x200` or `0x300`).
4. When the camera select flags (`gCameraSelectFlags[0]`) have bit 4 set, the function returns 0 and no camera is chosen.
5. With the override wanted and present, the override camera is taken. Otherwise the four weights are added up one by one and the first camera whose running total is above the roll and whose script exists is taken. When the weights add up to less than 100, the rest of the rolls choose no camera.
6. When a camera was chosen, the four track pointers are read from the first four entries of its script.

The request has a second field at `+0x2C` (`overrideId`). The source compares it with a list that contains only the terminator, so the comparison never selects anything.

```mermaid
flowchart TD
    A["roll = random % 100"] --> B{"table and script base?"}
    B -- no --> N["return 0"]
    B -- yes --> C{"camera select flags<br/>bit 4 set?"}
    C -- yes --> N
    C -- no --> D{"request bits 8 or 9<br/>and override script exists?"}
    D -- yes --> O["camera = entry 4"]
    D -- no --> E["add weights 0..3<br/>first total above roll<br/>with a script"]
    E --> F{"found?"}
    F -- no --> N2["camera = 0"]
    F -- yes --> G["load 4 track pointers<br/>from the camera script"]
    O --> G
    G --> H["schedule.camera = script<br/>animation = 0"]
```

### Running the tracks

`sdvCameraScheduleUpdate(schedule, frame)` runs every step for records without flag `0x40`. It does nothing while the studio block is in mode 2, while the block is not ready, or when the schedule has no camera. When `frame` is exactly 0 it calls `sbStudioCameraReset` first. The four tracks are played with `sdvCameraChannelPlay`, which returns 1 while its track still plays and 0 once the track stands on its end row. The result of the schedule is the OR of the results of tracks 0 to 2, so it is 1 while any of them still plays. Track 3 never contributes to it. When the studio block is enabled and some track has keys, the block is marked as changed. Tracks 0 and 1 run only when track 1 has keys.

`sdvCameraChannelPlay(kind, channel, frame)` has a row size for each kind of track.

| Track | Rows of | Role |
| --- | --- | --- |
| 0 | 8 halfwords | Eye or position points, applied with `cameraIndexedPosition`, or `cameraIndexedOrbit` when bit `0x100` of row halfword 1 is set |
| 1 | 8 halfwords | Look-at points, applied with `cameraIndexedLookAt` |
| 2 | 4 halfwords | Two angles, applied with `cameraIndexedFov` and `cameraIndexedRoll` |
| 3 | 16 halfwords | Up to three wave entries for the camera shake |

The track reads its current row with `sdvProgressKey` and then looks at the next row. It returns 0 (finished) when the current row is the end marker. It returns 1 without doing anything when no row was reached in this step, when the next frame is smaller than the current one, when the next frame is above `0x1000`, or when the next row is the end marker and the current row is not row 0. When the next row is the end marker and the current row is row 0, the span is taken as 0, which makes the track apply only the first point. Otherwise `remaining` is the number of frames to the next row.

For tracks 0 and 1 the row layout is:

| Halfword | Meaning |
| --- | --- |
| 0 | Frame |
| 1 | Low byte: index into `gCameraCurveKinds` {1, 3, 5, 4, 0, 0}, which gives the kind of the progress curve of the move (see [The cameras](../game/cameras.md)). Bit `0x100` (track 0 only) selects sampling |
| 3 | Placement flags. Bit 0 initializes the part transform from the request. Bit 1 means the three values are in tens |
| 4 to 6 | Placement x, y and z |
| 7 | Position kind for `sefGetPosition` |

`sdvBuildCameraPoint(point, positionKind, placement, flags)` turns these values into a point. It clears the point and starts with a scale of 1.0. With flag bit 0 it calls `sefInitPartTransform` for the position kind and the source and target actors of the request, and takes the part scale of `gSdvCameraPartTransform` when that transform is scaled. Each placement value is multiplied by 10 when flag bit 1 is set, then the vector is multiplied by 0.01 and by the part scale, and `sefGetPosition` converts it to a world point. A row at index 0 applies its own point immediately (with 0 frames), and every row applies the point of the next row with `remaining` frames, so the camera value interpolates over that span.

Track 2 applies two angles, row halfwords 2 and 3 in degrees, converted to radians. Row 0 applies them at once and every row also applies the angles of the next row over `remaining` frames.

Track 3 holds the shake. Each row has up to three entries of five halfwords: a code, three values and a cycle count, which is the period of the wave in frames. The code selects the wave kind with a nine-entry table.

| Code | Wave kind passed on | Values read as |
| --- | --- | --- |
| 2, 4, 8 | 1, 2, 3 | Codes with bit 1 set (2) are angles, the others plain values |
| 18, 20, 24 | 11, 12, 13 | 18 is an angle, 20 and 24 are plain values |
| 34, 36, 40 | 4, 5, 6 | 34 is an angle, 36 and 40 are plain values |

Angles are stored in hundredths of a degree and become radians, the plain values are divided by 100. Row 0 calls `cameraWaveSlotStart` and later rows call `cameraWaveSlotUpdate`, both with the amplitude from this row, the end values from the next row, the cycle count of this row and the frame distance to the next row. That distance is taken from the raw frames, so for row 0 followed by the end marker it is `0x1000` minus the frame of row 0. An entry whose code is not in the table passes wave kind 0. The three entries use wave slots 0 to 2. The camera waves themselves are described in [cameras](../game/cameras.md).

```mermaid
flowchart TD
    A["sdvCameraScheduleUpdate"] --> B{"studio ready,<br/>mode not 2,<br/>camera chosen?"}
    B -- no --> X["return 0"]
    B -- yes --> R{"frame == 0?"}
    R -- yes --> RS["sbStudioCameraReset"]
    R -- no --> T
    RS --> T["tracks 0 to 3"]
    T --> C0["track 0 and 1<br/>(only when track 1 has keys)"]
    T --> C2["track 2"]
    T --> C3["track 3<br/>(result ignored)"]
    C0 --> D["result = OR of tracks 0 to 2<br/>(1 while one still plays)"]
    C2 --> D
    D --> M["mark studio block changed"]
    C3 --> M
    M --> Y["return done"]
```

`sefRunEffectRecords` uses the return value to start the battle camera phase: when some track plays and the studio block allows it, it calls `battleCameraSetPhase(1)` once and sets a flag in the studio block.

## The sdv helpers of the camera code

`src/main/xgl_camera.c` begins with three functions that carry the sdv prefix and are not part of the effect sequences. They belong to the camera pad code of [xgl](xgl.md).

| Function | Behaviour |
| --- | --- |
| `sdvStoreValue(value)` | Stores the value in `gSdvCameraHold`. While the value is not 0, `xglCameraTravelFocus` does not step the focus distance with the focus buttons. The test programs of the lighting test (`CFLLightTest.c`), the movie menu (`motionViewerMenu.c`) and the decode viewer (`modelViewer.c`) set it to 1 on entry and the first two set it back to 0 on exit |
| `sdvInitSpecialWork` | Clears `sdvSpecialBuf`. The camera pad update calls it as its last step, so an override lasts for one call |
| `sdvSetCameraPadOverride(held, pressed, repeated, rightX, rightY, leftX, leftY)` | Fills `sdvSpecialBuf`: the three button words and the four stick axes, and sets `active` last |

`sdvSpecialBuf` is a `CameraPadOverride` (0x10 bytes): three halfwords for the buttons held, pressed and repeated, a gap of two bytes, four signed bytes for the right and left sticks, and the `active` word. While `active` is set, the pad updates of the camera modes in `xgl_camera.c` read these values instead of the pad data. The debug camera of the battle overlay (`src/ov02/debug_camera.c`) calls `sdvSetCameraPadOverride` with its own pad copy.

## Projecting effect points

`sdvProjectEffectPoint(vertex, point, positionKind, depth, size, usePartTransform, localMatrix)` converts a point of an effect into a screen position. The special slot events and the particle drawing of `filter.c` use it.

The point is a vector of four integers in hundredths. When `positionKind` is 8 the point is already a screen position: the function copies it, adds the centre of the screen (256 and 224) and sets the depth to `depth << 8`. Otherwise it follows these steps.

1. The integer point is converted to floats and multiplied by 0.01. The camera matrix of the effect system and the view matrix of the active studio camera are multiplied.
2. The point goes to world space through `localMatrix`, when one is given and bit `0x100` of the kind is set, or else through `sefGetPosition` for the kind.
3. When an effect record is running, the point is placed with a part transform when `usePartTransform` is set: `sefInitPartTransform` fills `gSdvCameraPartTransform` for the position kind and the first two words of the battle request, which are the source and target actors. With a `localMatrix` the translation of that matrix becomes the translation of the part. If the transform is scaled, the point is moved relative to the translation of the part, optionally placed by the effect matrix of the record, and the model-view matrix is scaled by the part scale. Without the part transform, and when the record has its effect matrix flag (bit `0x1000000`), the point is moved by the effect offset and the matrix is scaled by the effect scale of the record.
4. The point is projected with `MMathRotTransPersClip`. When it is clipped the function returns 0.
5. The size vector is projected as a second point. The size vector is replaced by the absolute screen distance of the two projections in x and y, shifted down by 4, so the caller learns how large its model-space extent appears on the screen.
6. The screen position is shifted down by 4 and `0x700` and `0x720` are subtracted. These are the offsets of a 512 by 448 picture centred in the GS primitive coordinates (2048 minus 256 and 2048 minus 224), so the result is a pixel position counted from the top left corner of the screen, the same frame as the result of kind 8. A nonzero `depth` is added as `depth << 8` and the result is capped at `0xF00000`.

The helper functions of this routine are small VU0 macros for vector add, subtract, scale and conversion between integer and float vectors.

## Specials: slot effects with key tracks

A **special** is a screen effect of the slot system in [screen effects](screen-effects.md), started and animated by a key table of an effect. The effect table lists, for each special, a frame and the address of a key table. The key table carries the slot kind, a few placement values and a track of key values. While the special plays, `sdv` samples the track and sends the sampled values to the slot system, which draws the effect. The source calls these records specials.

### The special records

`gSdvSpecialRecords` has 32 records of 0x80 bytes (`SDV_SPECIAL_COUNT`). Record 0 is never handed out. An id of 0 or below means "no special" everywhere. `sdvFindFreeSpecialWork` returns the first record from 1 to 31 whose word at `+0x04` is 0, or 0 when all are in use. `sdvClearSpecialRecord(id)` clears a record when `id` is above 0. `sdvResetSpecialWork` clears all 4096 bytes and calls `gifStateClearModeHook`. `src/main/sefRibbon.c` holds one more checked accessor of the table, `sdvGetSpecialRecord(index)`, which returns a record for an index below 32 and 0 otherwise. Nothing calls it.

The same 0x80 bytes are read in four ways, depending on the stage of the special.

| Offset | Size | Use while the special plays |
| --- | --- | --- |
| `+0x00` | 4 | Time of the track in frames, as a float |
| `+0x04` | 4 | Address of the key table. A nonzero value marks the record as used |
| `+0x08` | 32 | The current key: a frame value and fifteen 16-bit components. They are the values sent to the slot |
| `+0x28` | 2 | Index of the key segment the track is in |
| `+0x2A` | 2 | Nonzero when the key table found a placement matrix (`matrixFound`) |
| `+0x30` | 64 | The placement matrix (the unit matrix when none was found) |
| `+0x70` | 16 | An integer offset vector added to the positions of the key components |

### Key tables

A key table starts with twelve bytes of header, followed by 32-byte keys. A key is a frame (`unsigned short`) and fifteen `short` components.

| Offset | Type | Meaning |
| --- | --- | --- |
| `+0x00` | `unsigned short` | Low byte: the slot kind (the opcode, see the table below). High byte (signed): the `usePartTransform` argument of `sdvProjectEffectPoint` |
| `+0x02` | `short` | The position kind. It is also the selector for the placement matrix. The value 8 means that positions are absolute screen coordinates |
| `+0x04` | `short` | Transform of the offset vector. The value `0x16` means no offset |
| `+0x06` | `short[3]` | The offset vector x, y and z |
| `+0x0C` | keys | The keys, ending with a key whose frame is `0x1000` |

Two special values stand in the frame of a key. `0x1000` ends the table. `0x2000` (`SDV_ENTRY_ALWAYS_DUE`) marks a constant key. Such a key is due at once and the time of the track stops advancing while it is the current key. When the next key is the end marker, its components are copied unchanged and the track is never ended by time, so the special stays at these values until its owner releases it.

`sdvSetupEffectEntry(entry)` prepares the placement of a record from the header. It asks `sefResolveKindPoint` for the matrix of the position kind. A matrix that is found is copied to `+0x30` and `matrixFound` is set, otherwise the unit matrix is stored. Unless the transform is `0x16`, the offset vector is converted with `sefGetEmissionOffset` and stored as four integers at `+0x70`.

### Starting and stepping specials

The special sequence has rows of two halfwords: the frame and the offset of a key table. `sdvFeedOwnerSpecials(owner, base)` is the executor. The owner (`+0xC0` of the effect record) has room for six specials.

| Offset | Type | Meaning |
| --- | --- | --- |
| `+0x04` | `short *` | The rows |
| `+0x08` | `signed char` | Row position. It also limits how many owner positions are stepped and released, so it counts the rows taken, including rows that found no free record |
| `+0x09` | `signed char` | Row size, 2 |
| `+0x0C` | `signed char[6]` | The special record id of each started special, 0 for none |
| `+0x12` | `signed char[6]` | The slot id of the slot effect that belongs to each special |

For every row that is due, the executor looks for an owner position with an id of 0 or below, takes a free record, stores the key table address from the row, clears the slot id and runs `sdvSetupEffectEntry`. When the record array is full or the owner has six specials the loop ends and the row is lost. Then every started special is stepped with `sdvStepSpecialTrack(id, slot)`.

`sdvStepSpecialTrack` works on the time and the key index of the record.

1. When the time has reached the frame of the current key and the next key is the end marker, the track is over. The table pointer is cleared, the slot is released with `slotReleaseChecked(slot, 0)`, the record is cleared and the function returns 0.
2. A constant key followed by the end marker is copied as it is, with its frame set to 0.
3. Otherwise, when the two keys have different frames, each of the fifteen components is interpolated linearly with the fraction `(time - frame) / (nextFrame - frame)`. Equal values are not computed.
4. The time advances by `gSdvFrameDelta[0]`, rounded to thousandths, unless it is already 4096 or more or the key is constant. When the time passes the next frame, the key index advances and the end test of step 1 is repeated.

`sdvReleaseOwnerSpecials` gives all of these back when the effect record is released: every special that still plays has its slot released with the force flag and its record cleared.

### Sending a special to the slot system

`sdvStartSlotEvents(list)` is the second executor. `sefRunEffectRecords` calls it every step for a record whose halfword at `+0x0A` is not 0, and it goes through the first six specials of the owner (as many as the row position says). For each one it calls `sdvApplySlotEvent(&slotId, event, 0)`. The owner of an alter calls the same function with `update` set to 1 from the draw code.

`sdvApplySlotEvent(slot, event, update)` reads the track record as an event: the time at `+0x00`, the key table at `+0x04`, the 16 values at `+0x08` (the frame, then the 15 components, called `args[0]` to `args[15]`), the key segment at `+0x28` and the offset vector at `+0x70`.

1. It returns when the record or its table is missing, or when the key at the current segment has a frame above the time of the track, unless its frame is `0x2000`.
2. The opcode is the low byte of the header word and the part transform flag is its signed high byte. The position kind is the second header halfword. When the record found a placement matrix and the running effect key lies in the range `0x1014 0000` to `0x1014 D003` (`sdvEffectKeyInWindow`), the matrix is passed to the projection as the local frame of the effect.
3. A switch on the opcode turns the components into the "setup" words of the slot. Positions that need the screen go through `sdvProjectEffectPoint`. If the point is clipped, nothing is sent. An opcode that is not in the list sends nothing.
4. Bit 22 (`0x400000`) of the flags of the running effect record is copied to bit 32 of the 64-bit word at `+0x28` of the studio block (`gSbStudioBlock[5]`), then the setup words are sent. `update` 0 calls `slotSetupMode0` and 1 calls `slotUpdateMode1`. The slot id that comes back is stored in the owner so the next call reuses the same slot.

The opcodes that the source handles, grouped by the shape of their setup words (`aN` is component `N` counted from 1 and `pos` is `(a2, a3, a4)` plus the offset vector):

| Opcodes | Setup words |
| --- | --- |
| 4, 9, 29 | The components `a1` to `a8` (opcode 4), `a1` to `a5` (9) and `a1` to `a6` (29), copied unchanged |
| 6 | Depth `a1 << 8`, the centre `(a2 + 256, a3 + 224)` of a screen position, then `a4` to `a8` |
| 5 | The same first three words, `a4`, `a5`, then a size taken from `a6` (rounded up to the next value of 1, 3, 7, 15, 31, 63, 127, 255 or 511, and 1 above that) and `a7` to `a11` |
| 11, 24 | Depth `a1 << 8`, then `a2` to `a9` |
| 19, 23 | Depth `a1 << 8`, then `a2` to `a7` |
| 20 | Depth `a1 << 8`, then `a2` to `a8` |
| 21 | Depth `a1 << 8`, then `a2` to `a4` |
| 37 | Depth `a1 << 8`, then `a2` and `a3` |
| 12 | A projected point with a size vector of 5.12 by 4.48, giving depth, x and y, then `a5` to `a8` |
| 13 | A projected point (depth `a1`, `pos`, a size vector of 100 by 100) giving depth, x and y, then `a5`, `a6`, `a7`, `a8`, `a9` and `a10` to `a15`. The four sizes `a5`, `a6`, `a7` and `a9` are multiplied by the projected width divided by 10000 (the scale of one model unit on the screen), unless the position kind is 8, in which case they are used as they are |
| 17, 18 | The same projected point, then `a5` to `a9` scaled in the same way and `a10` to `a12` unchanged |
| 38 | The same projected point, then `a5` and `a7` scaled and `a6` unchanged, then `a8`, `a9` twice, and `a11` to `a13`. Component `a10` is not sent |
| 26 | A projected point with the size vector `(a5, a6) * 0.01`, then the projected width and height of that vector (`a5` and `a6` unchanged for position kind 8) and `a7` to `a10` |
| 22 | A projected point with the size vector `(a6, a7) * 0.01`, then `a8` to `a13`, `a5` and the screen x and y, and the two size values |
| 14 | Depth `a1 << 8`, then a direction: `pos` normalized, scaled by `a5`, placed with `sefGetMatrixPoint` for the position kind and turned into the camera frame with the inverse of the X, Y and Z rotation of the active studio camera. Its x and y follow, two words stay 0, then `a6` to `a8` |
| 25 | Absolute coordinates: `a1` and `a2` plus the offset, depth from `a3` (shifted by 8 for kind 8, else plus the offset), `a4` to `a10`, the four bytes `a11` to `a14` packed into one word, the position kind and the part transform flag packed into one word (`kind | flag << 16`), the address of the running effect record, and `a15` as the last word |
| 27 | The same three first words, `a4` to `a11`, the halfwords `a12` and `a13` packed into one word, `a14`, the packed kind and flag word, and the address of the running effect record |

Which effect each opcode produces is decided by the hook that the slot system keeps for it, see [screen effects](screen-effects.md).

```mermaid
stateDiagram-v2
    [*] --> Free
    Free --> Claimed: sdvFindFreeSpecialWork
    Claimed --> Placed: sdvSetupEffectEntry
    Placed --> Playing: key table address stored
    Playing --> Playing: sdvStepSpecialTrack interpolates the key
    Playing --> Sending: sdvApplySlotEvent
    Sending --> Playing: slot id kept in the owner
    Playing --> Free: last key passed or owner released
```

## Alters: ribbon trails

An **alter** is a ribbon that follows one or two moving points of an effect. A sword swing leaves a bright strip behind the blade, a spell leaves a twisting band behind a moving orb. The effect table lists the trails in the alter sequence. `sdv` samples the positions of the points every step, stores the samples in a ring of 64 entries and draws the ring as a textured triangle strip or a line strip, smoothed with Hermite curves.

### The alter sequence

Rows of the alter sequence have 32 halfwords (`SdvAlterEvent`, 64 bytes). `sdvStartSequenceAlters(sequence, request, layer, owner, scriptBase)` starts all rows that are due. It builds an `SdvAlterRequest` for each of them and calls `sdvAllocAlter`.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `short` | frame | Frame of the row |
| `+0x02` | `short` | `life` | Life in frames. The value 8192 means unlimited |
| `+0x04` | `unsigned short` | `mode` | Low nibble: the draw mode. The rest shifted down by 4: the follow mode |
| `+0x06` | `unsigned short` | `blend` | Index into the blend table, 0 to 3 |
| `+0x08` | `unsigned short[4]` | `rgba` | Colour and alpha |
| `+0x10` | `unsigned short[2]` | `parts` | The two points to follow, as position kinds for `sefGetPosition` |
| `+0x14` | `short` | `maxSamples` | Length of the trail in samples, limited to 64 and to 32 when follow is on |
| `+0x16` | `unsigned short` | `shrink` | Samples that the trail loses per step after its life is over |
| `+0x18` | `short` | `imageFrames` | Frames each image of an animation is shown |
| `+0x1A` | `short` | `length` | Length of the texture along the trail |
| `+0x1C` | `short[2][2]` | `images` | Two pairs of image and palette indices, `-1` for none |
| `+0x24` | `float` | `ringSpacing` | Distance between the initial samples of a follow trail |
| `+0x28` | `float` | `height` | Half of the width of a follow ribbon |
| `+0x2C` | `unsigned short` | `spread` | Angle in degrees spread over the follow samples |
| `+0x2E` | `unsigned short` | `spin` | Rotation of the follow samples per step, in degrees |
| `+0x30` | `unsigned short` | `timeBase` | Start of the radius of the follow samples, in thousandths |
| `+0x32` | `unsigned short` | `timeStep` | Increase of the radius per sample, in thousandths |
| `+0x34` | `short` | `minDelta` | Smallest movement that turns the follow heading, in thousandths |
| `+0x36` | `unsigned short` | drift mode | 0 lets the drift accumulate, other values keep it constant |
| `+0x38` | `float` | drift | Downward drift of every sample per step, multiplied by 0.01 |
| `+0x3C` | `short` | `scriptEntry` | When not negative, the offset of a special key table that plays with the trail |

For each image pair that is present, the function builds a GS TEX0 value from the entry of the image list of `layer` (the base pointer, the buffer width in 64-pixel units, 8-bit or 4-bit storage, the size exponents, and the palette base pointer) and counts the image. The same rule appears in `sefQueueEffectEvents` in `seft.c`, which starts alters from the event lists of the sef core. When its flag bit is set it multiplies the drift by `sefGetEntryScale` of the first or the second request word, chosen by part bit `0x100` or `0x200`, and its multi-trail rule differs from the one below: for a first part of 321 it starts one trail for every part from 257 to 307 that `sefFindSearchKey` finds.

When the first part is 321 or 322 the row starts several trails. Part 321 uses the 28 part ids 260 to 287 of `gSdvLinkedPartsFirst`, part 322 uses the 16 ids of `gSdvLinkedPartsSecond` (262 and 264 to 278). A trail starts for every id whose linked flag (`sefGetLinkedFlag(id - 257)`) is set. These are the linked parts of the model that the effect points at, for example the points on a character that carry a trail.

### Allocating an alter

`sdvAllocAlter(request, specialTag, unused)` takes the first of the 49 records (`SDV_ALTER_COUNT`) whose active word is 0. It increments an 8-bit serial counter, copies the request, sets the active flag and clears the frame count, the ring index and the progress. When `specialTag` is not 0 it takes a free special record, stores the tag in it and runs `sdvSetupEffectEntry`, otherwise the special id is `-1`. The function returns `(serial << 16) | slot`, or `-1` when all records are used.

A follow trail also gets its start state here. The start position comes from the part kind. With an anchor object it is `sefGetPartKindPoint`, and the point then goes through the effect matrix of the owner record when that record has its flag `0x01000000`. Without an anchor it is `sefGetPosition`, with no effect matrix. A noise vector from `sefNoiseNextVector`, scaled by 0.17453292 (ten degrees in radians per unit), gives three rotation angles, and the rotation they make becomes the start orientation. The heading is the direction between two points of the anchor object (points 10 and 11 of its point allocator) when there is an anchor, otherwise the forward axis (0, 0, -1). All 32 history quaternions start as the rotation from the flipped quaternion to that heading. The samples 0 to `maxSamples` get their start values: sample `k` lies at `-k * ringSpacing` on the local z axis, its angle is `spread / maxSamples * k` degrees (the division is an integer division) plus one random start angle between 0 and π, and its radius is one random value up to 0.1, shared by all samples, plus `(timeBase + k * timeStep) * 0.001`.

The third argument of `sdvAllocAlter`, named `unused` in the source, is used. It is stored in the byte at `+0xE60` of the alter and passed as the last argument of `sefGetPartKindPoint`, both here and in every step of a trail that follows an emitter. `sdvStartSequenceAlters` passes 0, and `sefQueueEffectEvents` passes a flag bit of its event list.

### Destroying alters

| Function | Behaviour |
| --- | --- |
| `sdvInitAlters` | Zeroes all 49 records at start-up |
| `sdvInitAlter(alter)` | Zeroes one record (0xE70 bytes) |
| `sdvDestroyAlter(alter)` | Releases the slot the alter owns, clears its special record and zeroes the record |
| `sdvDestroyAlters` | Destroys all 49, used by the effect reset |
| `sdvDestroyOwnerAlters(owner)` | Destroys the active alters whose owner record index matches, when the owner is released |

### Stepping an alter

`sdvExecAlters` calls `sdvStepAlter` for every active alter once per effect step. `sdvExecOwnerAlters(work)` does the same for the alters of one owner whose index is stored at `+0x13E` of the owner work block.

`sdvStepAlter` first looks at the owner record. When the owner has flag `0x400000` or its stop byte is above 0, the alter does not move. When the owner has flag `0x80` the alter is hidden and shrinks. The step size `gSdvFrameDelta[0]` is set from the frame delta of the owner. When the trail follows a particle emitter (the request has an emitter key and a valid life index) and the emitter has no life left, the alter is destroyed.

The rest runs in a loop for every sub step of the frame (`sefKeyframeStepBlock` limit).

1. The special that belongs to the alter advances with `sdvStepSpecialTrack`.
2. The life decreases by the step, unless it is the infinite value 8192.
3. The sample count (`frame` in the record) grows by one up to the smaller of 64 and `maxSamples` while the life lasts, shrinks by `shrink` once the life is over, and shrinks by one while the alter is hidden.
4. With samples present, the request words of the owner are copied into the battle request block so that position lookups use the right actors.
5. A **follow** trail moves its position and builds a local matrix from it. It computes the movement since the last step in the local frame, normalizes it and keeps the old direction when the movement is shorter than `minDelta`. The heading turns towards this direction with a spherical interpolation of strength `parts[1] * 0.01`. The 32 quaternions shift by one and the newest one becomes the rotation between the heading and the forward axis. Every sample angle grows by `-spin` degrees and its offset is recalculated from `sin(angle) * radius`.
6. A trail that does not follow reads the positions of its two points (one point in mode 8) into the current ring entry, through the effect matrix of the emitter when the owner has one.
7. Every live sample drifts downward: its y value decreases by the drift sample value, which accumulates for drift mode 0.
8. Draw modes 3 to 7 advance the texture progress by `length / maxSamples`. Only modes 3 and 4 store the progress before the advance as the phase of the current sample. Mode 3 stores 4.0 instead once the ring has wrapped. Mode 4 wraps the progress and all stored phases when it passes 1. Mode 2 moves the progress backward at half that rate and wraps at `-1`.
9. From two samples on, the direction change between the last three samples sets how finely the draw divides each segment. The dot product of the two normalized directions chooses the count stored for the two older samples: 1 for a straight line (at least 1.0), 3 above 0.95, 6 above 0.85 and 8 for sharper turns. A zero dot product with a zero first direction counts as straight.
10. The ring index advances while the life lasts or while the drift is 0, and stays where it is once the life is over with a nonzero drift. After 64 entries it wraps and the wrapped flag is set. A trail without samples whose life is below 0 is destroyed.

```mermaid
stateDiagram-v2
    [*] --> Free
    Free --> Growing: sdvAllocAlter
    Growing --> Growing: sdvStepAlter adds a sample
    Growing --> Shrinking: life over
    Growing --> Hidden: owner flag 0x80
    Hidden --> Growing: flag cleared
    Shrinking --> Free: no samples left and life below 0
    Growing --> Free: emitter life spent or owner released
```

### Drawing an alter

`sdvDrawAlters(layer)` draws the alters of one image list layer and `sdvAlterDrawOwned(owner)` draws the alters of one effect record. Both run only when the effect scene flag `svEffectSceneFlag` is 0 and the studio block either is not enabled or has its draw bit set. The first alter that is drawn makes them call `svLoadDrawViewMatrix` and `svBuildDrawStatePacket`. `sdvDrawAlters` also requires that the owner record has its draw halfword at `+0x0A` set. The caller `svDrawScene` calls them per layer, see [Who uses sdv](#who-uses-sdv).

`sdvAlterDraw(alter)` draws one record and does nothing with fewer than two samples.

1. It adds up `segmentSubdivisions * 6 + 9` quadwords for every segment and reserves that space in the packet buffer. The data are written through the uncached alias of the buffer.
2. The colour is the request colour multiplied by the four colour scale values of the owner record (`+0x40`) and clamped to 0 to 255. When the drift is not 0 and the life is below 0, nothing is drawn. When the drift is not 0 and the life is below half of `maxSamples`, the alpha fades with `life / (maxSamples / 2)`.
3. A primitive is chosen. A trail with an image is a textured triangle strip, one without an image is a plain strip. A trail with follow mode 2 (flat) or draw mode 8 is a line strip. The image of an animated trail changes every `imageFrames` frames.
4. The GS state block `sdvAlterEnvironment` is filled with the texture of the current image, the clamp value (5 for mode 3, else 4) and the blend value `sdvAlphaBlendTable[blend]`. The block holds a GIF tag and six register writes for TEX0, TEST, TEX1, CLAMP, ZBUF and ALPHA. TEST has the alpha test on, which rejects alpha 0, and the depth test on. ZBUF disables writing to the depth buffer.
5. When the alter owns a special, a short direct packet of GS register writes first clears the alpha channel of the frame with a full-screen sprite written through a colour mask.
6. The state block goes to VU1 as an UNPACK of seven quadwords and the VU1 segment program is started with an MSCAL code.
7. For a follow trail, each of the samples is rotated with its history quaternion into an array of positions. Without follow, the two rings of points are used directly.
8. Each segment between two samples is divided by its stored count into sub steps. Two Hermite tangents are computed from four neighbouring points (`MMathCalcHermitePrm`) and the curve is evaluated at each sub step (`MMathCalcHermite`). A follow ribbon offsets the point by plus and minus `height` in y to make the two edges. A non-follow trail has one curve through each of its two rings.
9. Each sub step writes vertices. A strip vertex is three quadwords (texture coordinate, colour, position) and a line vertex is two (colour, position). The texture coordinate u comes from the stored progress of the sample for draw modes 3 to 7. Otherwise it starts at the tail with the progress of the alter plus `(samples - 1) * length / maxSamples` and decreases by `length / maxSamples` for each segment towards the head. The alpha rises from 0 at the tail to the full value at the head in equal steps.
10. Every segment closes its strip with `sdvSetStripHeader`. It first appends FLUSH and MSCNT to the VIF packet with `sdvPacketFlushMscnt`, so the VU1 program runs once for every segment, and then writes the UNPACK code (`((qwc - 1) << 16) | 0x6C008000`), the primitive count and the strip flag into a header in front of its vertices and sends the block to the packet by physical address.
11. After the last segment, `sdvPacketFlushMscnt` and `sefPacketFlush` end the VIF packet and the special of the alter is updated with `sdvApplySlotEvent` and `update` 1. `sdvPacketFlushMscnt` resets the packet count and appends the VIF codes FLUSH (`0x11000000`) and MSCNT (`0x17000000`). `sefPacketFlush` of `sdvFlareTable.c` resets the count and appends FLUSH only.

```mermaid
flowchart TD
    A["sdvAlterDraw"] --> B{"two samples<br/>or more?"}
    B -- no --> Z["return"]
    B -- yes --> C["reserve packet space<br/>colour, primitive, GS state"]
    C --> D{"owns a special?"}
    D -- yes --> E["alpha clear packet"]
    D -- no --> F
    E --> F["upload state to VU1<br/>start segment program"]
    F --> G{"follow?"}
    G -- yes --> H["rotate samples with<br/>history quaternions"]
    G -- no --> I["two rings of points"]
    H --> J
    I --> J["per segment:<br/>Hermite tangents and curve"]
    J --> K["write strip or line vertices<br/>sdvSetStripHeader"]
    K --> L["flush the VIF packet"]
    L --> M{"special?"}
    M -- yes --> N["sdvApplySlotEvent update 1"]
    M -- no --> Y["done"]
    N --> Y
```

## Lens flares: the flare table and the draw

The flare sequence of the effect (the block at `+0xE4`) puts a lens flare on the screen: a bright glow at the position of a light plus a chain of fainter ghost sprites along the line from the light through the centre of the screen. The code projects a light, takes the vector from the light to the screen centre and places sprites of falling size at fixed percentages along that vector, which is the layout of a lens flare. The flares are used by effects with a strong light, such as the flashes of attacks.

### The tables

`gSdvFlareTable` is one block of 0xF60 bytes. The table is defined in `sdvFlareTable.c` (`SdvFlareTable gSdvFlareTable[1]`). `sdvFlareAccess.c` declares a view of its first 0xF50 bytes, which is all its two accessors need, and the two cursor bytes and the padding after them are known only to `sdvFlareTable.c`.

| Offset | Size | Contents |
| --- | --- | --- |
| `+0x000` | 16 * 0x90 | The **flare heads**, one per flare in progress |
| `+0x900` | 64 * 0x18 | The **image records**, one per sprite picture |
| `+0xF00` | 16 | Claim flag of each head, 1 while in use |
| `+0xF10` | 64 | Claim flag of each image record |
| `+0xF50` | 1 | Cursor of the next head to try |
| `+0xF51` | 1 | Cursor of the next image record to try |

A flare head (`SdvFlareHead`, 0x90 bytes) holds the motion of one flare.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | matrix, 0x40 bytes | placement | The matrix that carries `position` into the world. The unit matrix when the key run has no matrix kind |
| `+0x40` | `Vector4` | `position` | Position of the light in the frame of the matrix |
| `+0x50` | `Vector4` | `heading` | The colour tint (x, y, z) and the alpha (w) of the flare |
| `+0x60` | `float` | `previousScale` | The scale of the flare, used as the scale of the ghost chain |
| `+0x64` | `unsigned short` | `time` | Frames since the head was claimed |
| `+0x66` | `short` | `keyIndex` | The current key, `-1` for a flare that holds its last key |
| `+0x68` | `unsigned short` | `tag` | The tag of the current key, the index of the ghost sprite set |
| `+0x6C` | key pointer | `keys` | The key run |
| `+0x70` | `signed char[16]` | `slotIds` | The image records of the flare, `-1` for none |
| `+0x80` | `unsigned long long` | flags | Bit 0: the matrix follows its source every frame. Bit 1: the ghosts turn towards the screen centre. Bit 2: the last key is held instead of released |

An image record (`SdvFlareImage`, 0x18 bytes) holds one sprite picture: the GS TEX0 word of the first image pair, the TEX0 word of the second pair, a float weight, the kind (1, 2 or 3), the blend (0 to 2) and the width and height of the image.

`sdvFlareAllocHead` and `sdvFlareAllocImage` search for a free head or record from the cursor with wrap around, mark it as claimed, move the cursor behind it and return the index, or `-1` when all 16 or 64 are claimed. The accessors `sdvFlareHeadGet(index)` and `sdvFlareImageGet(index)` return the address of an entry only when the index is in range and the claim flag is 1, otherwise 0. They compare as unsigned numbers, so `-1` is out of range.

Two functions release entries. `sdvFlareImageRelease(index)` releases an image record: it clears its 0x18 bytes, clears the claim flag and sets the cursor to the freed index. `sdvFlareHeadRelease(index)` releases a flare head: it releases all 16 image records of the head, clears the motion block (0x30 bytes from `+0x40`), sets all slot ids to `-1`, clears the claim flag and moves the head cursor to the freed index. `sdvFlareInitTable` clears the whole table and sets the slot ids of every head to `-1`. `sefResetEffectSystem` calls it.

`sdvFlareAccess.c` also contains `sefFlagGetOff`, `sefFlagGetOffB` and `sefFlagGetOffC`. They return 0 and nothing calls them.

### The flare owner and the key runs

The block at `+0xE4` of an effect record (`SdvFlareOwner`, 16 bytes) is the owner of up to four flares.

| Offset | Type | Meaning |
| --- | --- | --- |
| `+0x00` | `float` | Time, advanced by the whole frames of each step |
| `+0x04` | `short *` | The rows, or 0 when the effect has no flares |
| `+0x08` | `signed char` | Row position |
| `+0x0C` | `signed char[4]` | The head index of each flare started, `-1` for none |

A row has two halfwords: the frame and the offset of a **key run**. The run is an array of 0x30-byte keys (`SdvFlareKey`) with five halfwords of header in front of its first key.

| Offset | Meaning |
| --- | --- |
| `-10` | Offset of the table of parts (the sprites) of the flare |
| `-8` | Matrix kind. 0 means the unit matrix, anything else asks `sefGetSourceMatrix` for the matrix of that kind |
| `-6` | Nonzero sets flag bit 0 (follow the source every frame) |
| `-4` | Nonzero sets flag bit 1 (turn the ghosts towards the screen centre) |
| `-2` | The value `0x2000` sets flag bit 2 (hold the last key) |
| `+0x00` | Start vector of the first key: the position of the light and, in w, the scale |
| `+0x10` | End vector of the first key: the tint and alpha |
| `+0x20` | `time`, in frames. A key with a time of `0x1000` or more ends the run |
| `+0x22` | `tag`, the sprite set |

Each part of a flare (`SdvFlarePart`, 0x10 bytes) is a weight (float), a kind (`short`, 1 to 3, the first part with a value of `0x1000` or more ends the list), a blend byte and two pairs of image and palette indices. A flare has up to 16 parts.

### Updating the flares

`sdvFlareUpdateOwner(owner, scriptBase, elapsed)` runs every step for each effect record.

1. For every row whose frame has been reached (and is below `0x1000`) it claims a head. The owner has room for four heads. The test of the row position against 4 is made once before the loop, so when several rows come due in the same step the loop can pass the fourth row, which an effect table with at most four flare rows never does. When no head is free the row is skipped. If the part table of the row is missing, the head is released at once.
2. Each part claims an image record and stores kind, blend and weight. `sdvFlareEncodeImagePair` builds the TEX0 words from the image lists. When the image or the palette index is 0 the word is 0. An image index with bit `0x100` is looked up in list 0, the common list, and the others in the list of the effect (`entryId`). The pixel format is 8-bit when the image has 8 bits per pixel and 4-bit otherwise. The width and height of the first pair are stored in the record.
3. The head is set up: time 0, the key pointer, and the three flag bits from the run header. A run with a single key (the second key already ends the run) takes the vectors of key 0 and sets `keyIndex` to `-1`. The placement matrix comes from `sefGetSourceMatrix` or is the unit matrix.
4. Every step the time of each head grows by the whole frames of the step. With `keyIndex` of 0 or more, it takes the key tag and, when the time has passed the end of the segment, either steps to the next key, holds the last key (flag bit 2) or releases the head. The position, the heading, its alpha and the scale are then interpolated linearly between the two keys with `MMathLerpKeyPoint` and a direct blend for the w values.
5. With flag bit 0, `sefGetSourceMatrix` rebuilds the placement matrix every step.

```mermaid
stateDiagram-v2
    [*] --> Free
    Free --> Claimed: row due, sdvFlareAllocHead
    Claimed --> Free: no part table, sdvFlareHeadRelease
    Claimed --> Moving: parts claimed, keys installed
    Moving --> Moving: key passed, next segment
    Moving --> Held: last key and flag bit 2
    Moving --> Free: last key, sdvFlareHeadRelease
    Held --> Free: owner released, sdvReleaseFlareBlock
    Moving --> Free: owner released
```

### Drawing a flare

`svDrawScene` calls `sdvFlareBlockDraw(block, resourceType)` for every effect record whose `hasFlares` field is set, after everything else of the scene has been drawn. The block is the flare owner and `resourceType` is the image list index of the effect. Nothing is drawn when the owner has no rows.

For each of the four flares of the owner the function does the following.

1. It builds the world position of the light: the matrix of the head applied to `position`, plus the offset of the running effect record when that record has the effect matrix flag.
2. It projects the position with the matrix, scale and translation of the active studio camera. A light that is clipped ends the whole function, including the remaining flares of the owner. The projected position becomes a pixel position and a depth. A light outside the view rectangle of the camera skips only this flare.
3. The vector from the light to the point at half the width and half the height of the view rectangle (the centre of the rectangle when it starts at 0, 0) is stored as `offset`.
4. The image records of the head are collected, up to 16, until a missing one is found. When `resourceType` is 2 or more and its image list has images that are not loaded, the list is loaded.
5. A first small packet is written to the direct queue. It draws one full-screen sprite whose texture is a single texel read from the depth buffer at the pixel of the light, with the frame register set up in the depth format. The function does not read the result back. The frame register of this pass points at the buffer whose address is the halfword at `+0x0E` of `gRenderStateBlock`, and `sdvFlareQueueDraw` later uses the same halfword as the base of the Z buffer of every flare sprite, with the depth test "greater or equal" and the depth of the light as the depth of the sprite. The pass therefore fills that buffer with the scene depth found at the light, and the sprites pass the test only where the light is not behind the scene. This reading as an occlusion test of the light is likely, but the code does not name it.
6. The tint of the head (the heading vector) is copied into the draw state. When flag bit 1 is set, a matrix is built that rotates the sprites by minus the angle of the offset vector (`xglAtan2`), so that the quads point along the line to the centre.
7. The sprite set is chosen. When bit 0 of the 64-bit word at `+0x30` of the studio block (`gSbStudioBlock[6]`) is set, the set is the address in the 32-bit word at `+0x34`, so another part of the game can supply its own set. A set address of 0 ends the function. Otherwise it is `gSdvFlareSprites[tag]` with the tag of the current key.
8. For every image record, in order, the picture textures are copied from the record and the sprites of its kind are drawn with `sdvFlareQueueDraw`.

| Kind | Sprites drawn |
| --- | --- |
| 1 | One sprite at the light itself. Half size `size0 * weight`, offset `size4 / 100 * scale` of the vector to the centre, colour `colour8` |
| 2 | The ghost chain: one sprite for each step of the set (up to 16, ending at a step with size 0). Half size `a * weight`, offset `b / 100 * scale`, colour `c` |
| 3 | One sprite with `size12`, `size16` and `colour20` |

An offset of 100 percent is the screen centre and 0 is the light. The ghost steps use offsets between `-30` and `208` percent, so some ghosts lie behind the light and some beyond the centre.

`sdvFlareQueueDraw(flare)` writes the GS commands of one sprite into the direct queue and submits it.

1. It sets the Z buffer and the Z test (depth test on).
2. It computes the colour. Each of the three colour bytes becomes `(colour >> 1) + tint - 128`, clamped to 0 to 255, so a tint of 128 leaves the half-strength colour of the sprite.
3. It computes the centre of the sprite as `centre + offset * scale`. Without the rotation matrix, the sprite is an axis-aligned square of half size `halfExtent`. With it, the four corners are rotated and the sprite is drawn as a triangle strip.
4. When the image record has a second image pair, a first pass draws that picture through a frame mask that keeps the colour channels, so only the alpha channel of the frame buffer changes. The second image pair is therefore a mask. The main pass then draws the first image pair with the colour of the sprite and the alpha of the head, blending with the destination alpha of that mask.
5. The blend of the record is 1 for additive, 2 for subtractive and anything else for normal alpha blending.

```mermaid
flowchart TD
    A["sdvFlareBlockDraw"] --> B["for each of 4 flares"]
    B --> C["world position of the light"]
    C --> D{"projection clipped?"}
    D -- yes --> X["return"]
    D -- no --> E{"inside the view rectangle?"}
    E -- no --> B
    E -- yes --> F["offset = view centre - light"]
    F --> G["collect image records<br/>load image list if needed"]
    G --> H["depth sample sprite"]
    H --> I["choose sprite set<br/>studio override or tag"]
    I --> J{"kind of the image record"}
    J -- 1 --> K["glow at the light"]
    J -- 2 --> L["ghost chain along the line"]
    J -- 3 --> M["far sprite"]
    K --> N["sdvFlareQueueDraw"]
    L --> N
    M --> N
```

### The ghost sprite sets

`gSdvFlareSprites` has five sets of 0xD8 bytes (`SpriteDef`). Each has six header values and up to 16 ghost steps. The sizes are half sizes in pixels and the offsets are percentages of the vector to the screen centre. The colour words are `0x00RRGGBB` and hold small values because the ghosts are added to the picture.

| Set | Kind 1 size, offset | Kind 3 size, offset | Ghost steps | Ghost offsets |
| --- | --- | --- | --- | --- |
| 0 | 120, 0 | 160, 250 | 12 | -27 to 182 |
| 1 | 120, 0 | 183, 192 | 15 | -27 to 208 |
| 2 | 120, 0 | 160, 250 | 9 | -8 to 182 |
| 3 | 150, 0 | 160, 250 | 10 | 36 to 184 |
| 4 | 120, 0 | 160, 250 | 10 | -30 to 200 |

Sets 0 and 1 share their first ghost (half size 31 at -27 percent), and set 4 is the only set with a ghost that sits at 100 percent.

### Releasing flares

`sdvReleaseFlareBlock(block)` releases every head the owner has started (the four head indices), clears the first 12 bytes of the owner and sets its head indices to `-1`. `sefReleaseEffectRecord` calls it when an effect record is released.

## Memory layout and constants

The first four tables below lie in one block of memory, in this order, from `0x0062F830` to `0x0065DB20`. The other rows are single variables and constant tables at other places. The addresses are those of the North American executable `SLUS_213.89`.

| Address | Size | Name | Contents |
| --- | --- | --- | --- |
| `0x0062F830` | 0x20 | `gSdvWindSlotArray` | 4 wind slots of 8 bytes |
| `0x0062F850` | 0x1000 | `gSdvSpecialRecords` | 32 special records of 0x80 bytes |
| `0x00630850` | 0x2C370 | `gSdvAlters` | 49 alter records of 0xE70 bytes |
| `0x0065CBC0` | 0xF60 | `gSdvFlareTable` | 16 flare heads, 64 image records, flags and cursors |
| `0x008BBFB0` | 0x10 | `sdvSpecialBuf` | The camera pad override |
| `0x00453EB8` | 4 | `gSdvFrameDelta` | The scaled step of the running record, third word of `sefKeyframeStepBlock` |
| `0x004ABFD0` | 0x56 used | `gSdvCameraPartTransform` | The part transform used for camera points and projection |
| `0x005511EC` | 4 | `gSdvCameraHold` | The camera focus hold flag |
| `0x0053EA90` | 5 * 0xD8 | `gSdvFlareSprites` | The five ghost sprite sets |
| `0x00408090` | 24 | `gSdvSizeThresholds` | 1, 3, 7, 15, 31, 63, 127, 255, 511, then zeros |
| `0x004080A8`, `0x004080E8` | 64 and 40 | `gSdvLinkedPartsFirst`, `gSdvLinkedPartsSecond` | The linked part ids of the multi-trail rows |
| `0x00408110` | 7 * 16 | `sdvAlterEnvironment` | The GIF tag and six GS registers of the alter draw |

Fixed vectors of the file: `gSdvOriginPoint` is (0, 0, 0, 1), `gSdvForwardAxis` and `gSdvDefaultDelta` are (0, 0, -1, 1), `gSdvUpAxisVector` is (0, 1, 0, 1) and `gSdvSignFlipVector` is (-1, -1, 1, 1). `gSdvUpAxisVector` is not read by any code of the four files.

| Limit | Value |
| --- | --- |
| Effect records | 40 by default |
| Wind slots | 4 |
| Special records | 32 (record 0 unused), 6 per effect record |
| Alter records | 49 |
| Trail samples | 64 in the ring, 32 for follow trails |
| Flare heads | 16, 4 per effect record |
| Flare image records | 64, 16 per flare |
| Ghost steps per sprite set | 16 |
| Sequence time | at most 4095 frames |

## Who uses sdv

| Caller | What it calls |
| --- | --- |
| `sefScheduleEffectRecord` (`src/main/seft.c`) | Binds the six blocks and calls `sdvSelectCamera` |
| `sefRunEffectRecords` (`src/main/seft.c`) | `sdvStartSlotEvents`, `sdvCameraScheduleUpdate`, `sdvExecActorSweepSeq`, `sdvWindUpdateKeys`, `sdvFeedOwnerSpecials`, `sdvStartSequenceAlters`, `sdvFlareUpdateOwner`, `sdvWindReleaseSlots` |
| `sefRunEffectStep` (`src/main/seft.c`) | `sdvExecAlters` |
| `sefRunEffectFrames` (`src/main/sefEffectRuntime.c`) | `sdvExecOwnerAlters` |
| `sefReleaseEffectRecord` (`src/main/seft.c`) | `sdvReleaseOwnerSpecials`, `sdvDestroyOwnerAlters`, `sdvReleaseFlareBlock` |
| `sefQueueEffectEvents` (`src/main/seft.c`) | `sdvAllocAlter` |
| `sefResetEffectSystem`, `sefResetEffectWorld`, `sefResetSceneEffects` (`src/main/sefSystemReset.c`) | `sdvResetSpecialWork`, `sdvInitAlters`, `sdvFlareInitTable`, `sdvDestroyAlters`, `sdvWindResetSlots` |
| `svDrawScene` (`src/main/sv_get_image_item.c`) | `sdvDrawAlters` (per layer, through `svDrawAlters` in 2D mode), `sdvAlterDrawOwned` (per visible record), `sdvFlareBlockDraw` (every record with `hasFlares` set) |
| `filterShimmerDraw` and `xglMistEmitterDraw` (`src/main/filter.c`) | `sdvProjectEffectPoint` |
| the track cursors of `src/main/sefRibbon.c` (`sefAdvanceKeyframeTrack` and its three siblings) | Read `gSdvFrameDelta` |
| `sefRunEffectSlotScript` (`src/main/seft.c`) | Writes `gSdvHitReceived` and reads `gSdvFrameDelta` |
| camera pad updates (`src/main/xgl_camera.c`), the debug camera (`src/ov02/debug_camera.c`) | `sdvSpecialBuf`, `sdvSetCameraPadOverride` |

In the scene draw the alters are drawn in the layers of the image lists. In the normal path, `svDrawScene` draws the entries of a list, then the alters of that list, then the other effects of the list. In the path with scene flag 1, every visible record draws its own entry and then its own alters. The flares are drawn last, outside of the effect scene, once for each record. See [sv](sv.md) for the draw lists and [rendering](../architecture/rendering.md) for the packet path of VIF1, VU1 and the GIF.
