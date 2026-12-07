# Skeletons and motion

Xenosaga Episode III animates its characters, E.S., monsters and props with two families of files. The first family is the skeleton and its motions: a hierarchy (`XHR `) describes the joints of a model, motion packs (`XAP `) hold curve-keyed body motions, and face packs (`FAP `) hold the motions of the face joints. These live as loose `.xhr`, `.xap` and `.fap` files, as sections of the `Xc` containers `.chr`, `.wpn` and `.sme`, and inside the event packs `.xep`. The second family is the event stream (`XEV `): every real-time cutscene is a `.xev` file of time slices called clusters, which carry the camera, lights, actors, effects and screen filters of the scene as baked per-frame values, together with a resource pack `.xep` that holds every model the scene needs. This page describes the byte layout of all of these files, checked against every copy on both discs, and how the game reads them.

[← Back to the overview](../README.md) · [Files and resources](../architecture/files-and-resources.md)

## Contents

- [Files at a glance](#files-at-a-glance)
- [Conventions](#conventions)
- [How the files fit together](#how-the-files-fit-together)
- [Hierarchies (XHR)](#hierarchies-xhr)
- [Motion packs (XAP) and motion entries (XAC)](#motion-packs-xap-and-motion-entries-xac)
- [Curves and keys](#curves-and-keys)
- [Face packs (FAP)](#face-packs-fap)
- [Motion packs in containers (.sme and .wpn)](#motion-packs-in-containers-sme-and-wpn)
- [Event streams (XEV)](#event-streams-xev)
- [Event resource packs (.xep)](#event-resource-packs-xep)
- [Baked animation outside events (XST)](#baked-animation-outside-events-xst)
- [Statistics](#statistics)
- [Unknowns](#unknowns)
- [Source files](#source-files)

## Files at a glance

All counts in this table come from a parser that read every copy of each format on both discs. Group 00 is the same on both discs and is counted once. The event files of group 10 are on disc 1 and those of group 20 on disc 2.

| Format | Magic | Where | Files or sections parsed | Bytes | Role |
| --- | --- | --- | --- | --- | --- |
| Hierarchy | `XHR `, version 3.0 | 2 loose `.xhr`, section 3 of 919 `.chr` and 134 `.wpn`, 24 containers inside `mdl\pac\items.chp`, 749 links inside the 72 `.xep` | 1,767 hierarchies (882 `.chr`, 133 `.wpn`, 2 loose, 1 in `items.chp`, 749 in `.xep`). 37 `.chr`, 1 `.wpn` and 23 `items.chp` sections are empty | 272 to 34,016 per hierarchy | The skeleton: joints, face joints, hair and cloth joints, attach points, foot records and collision shapes |
| Motion pack | `XAP `, version 1.2 | 29 loose `.xap`, section 1 of 699 `.sme`, section 5 of 134 `.wpn` | 694 packs (29 loose, 583 `.sme`, 82 `.wpn`). 116 `.sme` and 52 `.wpn` sections are empty | 112 to 802,432 per pack | An offset table of body motions |
| Motion entry | `XAC `, versions 1.4, 1.6, 1.7 | inside the packs | 8,496 entries, 5,005 with data and 3,491 empty placeholders | 236 to 132,156 per entry with data, 16 per empty entry | One body motion: a frame range and curve streams per joint |
| Face pack | `FAP `, version 1.2 | `mot\face_all.fap` and 20 `jpg\C3_*.fap` | 21 files, 34 entries | 1,612 to 29,612 | An offset table of face motions |
| Face entry | `FAC `, version 1.4 | inside the face packs | 34 entries | 1,328 to 12,736 | One face motion |
| Motion container | `Xc` with sections `xap`, `esp`, `dat`, `dap` | `pac\cf\`, `pac\bat\`, `mg1\com\Motion\` | 699 files | 256 to 1,427,200 | The motions of one character or monster, with its effect and sound data |
| Event stream | `XEV `, version 1.5 | `evt\*.xev` in groups 10 and 20 | 71 files, 5,991 clusters | 47,104 to 16,904,192 | One cutscene: header, element list, cut list and clusters of baked values |
| Event resource pack | `Xc` version 0x0301 (lz16) | `evt\*.xep` in groups 10 and 20 | 72 files, 1,857 records | 716,128 to 16,635,840 unpacked | Every model, texture, skeleton and effect file a cutscene uses |
| Baked animation file | `XST ` | none on either disc | 0 | | Read by test and engine code only, see [XST](#baked-animation-outside-events-xst) |

The `.sme` sizes are those of the container. The effect, sound and data sections inside it belong to the [effects](effects.md) and [sound](sound.md) pages. The `Xc` container itself is described on the [scripts and archives](scripts-and-archives.md) page, and the model and texture sections of `.chr` and `.wpn` on the [models and textures](models-and-textures.md) page.

## Conventions

All numbers are little-endian. Offsets are written in hexadecimal with a `+` sign and count from the start of the structure being described, which is not always the start of the file. A float is a 32-bit IEEE single. Angles are radians. Frames are counted at 30 per second. The type `u32` is an unsigned 32-bit word, `s32` a signed one, `u16` and `s16` halfwords. A field whose meaning is not known is listed as unknown with the values seen on the disc.

Several formats carry a version float in their second word. All hierarchies on the disc are version 3.0, all packs 1.2 and all event streams 1.5, so the code paths for older versions are never taken by the shipped data.

A number of header fields hold bytes that do not belong to any table. They look like the remains of memory the export tool did not clear: fragments of ASCII text such as `|m:h` or `_AD_`, float bit patterns and stale pointers. These bytes are called leftover bytes below. The game never reads them as data except in one case, described in [Hierarchy flags](#hierarchy-flags).

## How the files fit together

A character in the field or in battle is built from a `.chr` container: its model, its textures, its hierarchy and its node points (`epf`). The motions come from a `.sme` container of the same name in `pac\cf\` (field) or `pac\bat\` (battle), whose first section is a motion pack. A weapon (`.wpn`) carries its own hierarchy and, in 82 of 134 files, its own motion pack. The face motions of the main cast are in `mot\face_all.fap`, and 20 `jpg\C3_*.fap` files hold one face motion each, named after the `H` models of the cast (`C3_ziggyH.fap`, `C3_shion00.fap`). The 28 `jpg\mv_*.xap` files hold one motion each for single objects and characters, and `mnu\obj288.xap` animates the title screen object (`gTitleMotionPath` in `src/ov01/title.c`).

A cutscene works differently. The scene `evt\NAME.xev` lists its resources by name in its header, and `evt\NAME.xep` holds those resources, unpacked into memory before the scene starts. During play, each cluster of the `.xev` supplies the pose of every joint of every character as baked per-frame values, so the motion packs are not used. The skeleton still comes from the hierarchy inside the `.xep`.

The following diagram shows which files and sections feed an actor, and which code reads them.

```mermaid
flowchart LR
    CHR[".chr (Xc)<br/>pxy, txy, xhr, epf"] --> HRC["hierarchy<br/>rsrc[2]"]
    WPN[".wpn (Xc)<br/>pxy, txy, xhr, epf, xap"] --> HRC
    SME[".sme (Xc)<br/>xap, esp, dat, dap"] --> XAP["motion pack<br/>rsrc[4..7]"]
    WPN --> XAP
    LXAP["loose .xap<br/>jpg, mnu"] --> XAP
    FAP["face_all.fap<br/>C3_*.fap"] --> FACE["face pack<br/>rsrc[9]"]
    XEP[".xep (Xc lz16)<br/>pxy, txy, XHR, EPF"] --> HRC
    XEV[".xev<br/>clusters"] --> POSE["ECHR pose<br/>actor +0x640"]
    HRC --> PKG["TiMRPackage<br/>tiMRPackageAdvanceFrame"]
    XAP --> PKG
    FACE --> PKG
    POSE --> PKG
    PKG --> MAT["local and global<br/>joint matrices"]
```

The actor resource slots are described on the [actors page](../libraries/actors.md), the motion package and the solver on the [animation page](../libraries/animation.md), and the event player on the [cutscenes page](../scripting/cutscenes.md).

## Hierarchies (XHR)

### Purpose

A hierarchy is the skeleton of a model. It lists every transform the solver computes, grouped by kind: one locator at the root, the body joints, two optional extra joint groups, the face joints, the hair and cloth joints that follow physics, and static attach points. Each transform gets one 64-byte matrix in each of the local, global and blend matrix arrays of the motion package. Behind the transforms the hierarchy holds the collision shapes of the hair and cloth simulation, the table of links between physics joints and two foot records used to keep the feet on the ground.

The hierarchy is bound to a package by `tiMRPackageSetHrcData` in `src/main/TiMRPackage.c`. `tiMRPackageAdvanceFrame` checks the version every frame with the assert `"pMRPackage->pHrcData->fileVersion >= CURRENT_XHR_VERSION && \"illegal xhr version\""`, which fires below version 2.3. `XenoActorRebuildBuffers` in `src/main/xenoActor.c` allocates the matrix arrays from `transformCount`. The solver in `src/main/TiMotionSolver.c` and the physics in `src/main/ti_dynamics_node.c` and `src/main/TiDynamicsColl.c` read the records.

### Where hierarchies are found

| Place | Count | Notes |
| --- | --- | --- |
| `mdl\chr\npc\C3virhelm00.xhr`, `mdl\obj\E3obj042.xhr` | 2 loose files | The only loose hierarchies on the disc |
| Section 3 (`xhr`) of `.chr` | 882 of 919 | 37 containers have an empty `xhr` section |
| Section 3 (`xhr`) of `.wpn` | 133 of 134 | One `.wpn` has empty model, texture and hierarchy sections |
| `xhr` sections of the 24 containers inside `mdl\pac\items.chp` | 1 of 24 | 23 sections are empty |
| Third link of the kind 2 records of `.xep` | 749 | One per character or object resource of a cutscene |

The layout below was checked on all 1,767 hierarchies: every count, every offset and every table was walked, and the tables tile the hierarchy without gaps from the end of the face joints to the size in the header. The hierarchies in the `.xep` packs follow the same layout and end exactly where the next resource starts.

### Layout

The file is one header of 0x70 bytes, the node records in a fixed order and the tables behind them. The order of the node records is also the order of the matrix slots.

| Offset | Size | Content |
| --- | --- | --- |
| +0x00 | 0x70 | Header |
| +0x70 | 0x40 | The locator, node 0 |
| +0xB0 | 0x60 × (`jointCount` − 1) | Body joints, nodes 1 to `jointCount` − 1 |
| `joint2Offset` | 0x60 × `joint2Count` | Second joint group |
| `joint3Offset` | 0x60 × `joint3Count` | Third joint group (empty in every file) |
| `skipOffset` | 0x70 × `skipCount` | Face joints |
| `dynamicsOffset` | 0xD0 + 0x10 × entries, per node | Hair and cloth joints, each followed by its collision entries |
| `sphereOffset` | 0x30 × `sphereCount` | Collision spheres |
| `matrixOffset` | 0xD0 × `matrixCount` | Collision planes |
| `capsuleOffset` | 0xE0 × `capsuleCount` | Collision capsules |
| `linkCellOffset` | variable | Link table of the physics joints |
| `staticOffset` | 0x40 × `staticCount` | Static attach points |
| `footOffset` | 0x40 × `footCount` | Foot records |

The tail tables always appear in this order when present, and an empty table has its offset set to the position where it would start, never to 0. 606 hierarchies have no tail table at all, 202 have only the foot records, and the largest combination, seen in 8 files, has every table.

The following diagram shows the layout of `C3virhelm00.xhr`, the loose hierarchy of a non-player character.

```mermaid
flowchart TB
    H["header 0x70<br/>transformCount 47"] --> L["locator 0x40<br/>node 0 at 0x70"]
    L --> J["29 joints × 0x60<br/>0xB0 to 0xB90"]
    J --> J2["2 joint2 × 0x60<br/>0xB90 to 0xC50"]
    J2 --> F["13 face joints × 0x70<br/>0xC50 to 0x1200"]
    F --> D["2 dynamics nodes<br/>0x1200 to 0x13C0"]
    D --> C["1 capsule × 0xE0<br/>0x13C0 to 0x14A0"]
    C --> FT["2 foot records × 0x40<br/>0x14A0 to 0x1520"]
```

### Header

Checked on 1,767 hierarchies.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | char[4] | magic | `XHR ` |
| +0x04 | 4 | float | version | 3.0 in every file |
| +0x08 | 4 | u32 | size | Size of the hierarchy in bytes. It equals the end of the last table in every file |
| +0x0C | 4 | u32 | transformCount | Number of matrix slots. Always the sum of the six node counts below |
| +0x10 | 4 | u32 | jointCount | Locator plus body joints. The body joints are `jointCount` − 1 |
| +0x14 | 4 | u32 | joint2Count | Second joint group |
| +0x18 | 4 | u32 | joint3Count | Third joint group, 0 in every file |
| +0x1C | 4 | u32 | skipCount | Face joints. 0, 13 or 26 in every file |
| +0x20 | 4 | u32 | dynamicsCount | Hair and cloth joints |
| +0x24 | 4 | u32 | staticCount | Static attach points |
| +0x28 | 4 | u32 | joint2Offset | Always `0xB0 + 0x60 × (jointCount − 1)` |
| +0x2C | 4 | u32 | joint3Offset | Always `joint2Offset + 0x60 × joint2Count` |
| +0x30 | 4 | u32 | skipOffset | Always `joint3Offset + 0x60 × joint3Count` |
| +0x34 | 4 | u32 | dynamicsOffset | Always `skipOffset + 0x70 × skipCount` |
| +0x38 | 4 | u32 | staticOffset | Static attach points |
| +0x3C | 4 | u32 | sphereCount | Collision spheres |
| +0x40 | 4 | u32 | matrixCount | Collision planes |
| +0x44 | 4 | u32 | capsuleCount | Collision capsules |
| +0x48 | 4 | u32 | linkCellCount | Cells of the link table |
| +0x4C | 4 | u32 | sphereOffset | |
| +0x50 | 4 | u32 | matrixOffset | |
| +0x54 | 4 | u32 | capsuleOffset | |
| +0x58 | 4 | u32 | linkCellOffset | |
| +0x5C | 4 | u32 | flags | See [Hierarchy flags](#hierarchy-flags) |
| +0x60 | 4 | u32 | footCount | Foot records, 0 or 2 |
| +0x64 | 4 | u32 | footOffset | Foot records |
| +0x68 | 4 | u32 | unused | 0 in 938 of 1,018 container and loose hierarchies, leftover bytes in the others. No code reads it |
| +0x6C | 4 | u32 | unused | 0 in 925 of 1,018, leftover bytes in the others. No code reads it |

The code names +0x60 and +0x64 `curveCount` and `curveOffset` in `TiHrcData`. The bytes show that the field counts 0x40-byte records, not curves. The records are described in [Foot records](#foot-records).

The actor code reads the same header through a second structure, `XenoHrc` in `include/main/xenoActor.h`, with other names: `leadCountA`, `leadCountB` and `leadCountC` for the three joint counts, `focus` for the face joint count at +0x1C and `jointRecordCount` for the dynamics count at +0x20.

### Node order and matrix slots

The solver computes the nodes in the order of the records, and node n uses slot n of each matrix array. The first body joint is node 1 and sits at +0xB0, right behind the locator, because the solver takes the joints as `&locators[1]` (`tiMotionSolveLocalMatrices`). Every parent index points to an earlier node, so the global matrices can be built in one pass. The root locator has parent −1 in every file. Two weapon hierarchies, `mdl\wpn\zebulun_fun01.wpn` and `zebulun_fun01_t.wpn`, have a second root: node 2 also has parent −1.

```mermaid
flowchart LR
    S0["slot 0<br/>locator"] --> S1["slots 1 .. J−1<br/>body joints"]
    S1 --> S2["J .. J+J2−1<br/>joint2"]
    S2 --> S3["face joints<br/>13 or 26"]
    S3 --> S4["dynamics<br/>hair and cloth"]
    S4 --> S5["statics<br/>attach points"]
```

The diagram reads left to right as the slot index grows. The joint3 group would sit between joint2 and the face joints, but no file uses it.

### Locator

The locator is node 0, 0x40 bytes at +0x70. Checked on 1,767 hierarchies.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | s32 | parent | −1 in every file |
| +0x04 | 12 | float[3] | translationDefault | Rest position |
| +0x10 | 12 | float[3] | rotationDefault | Rest rotation |
| +0x1C | 12 | float[3] | scaleDefault | (1, 1, 1) in 1,016 hierarchies, (0.5, 0.5, 0.5) in 2 |
| +0x28 | 12 | float[3] | scale | Filled at run time |
| +0x34 | 4 | u32 | flags | Only bit 0x2 is used, and the motion stream rewrites it every frame (see [Node blocks](#node-blocks)). The locator has no parent, so the bit has no effect |
| +0x38 | 8 | | unused | Words +0x34 to +0x3F are 0 in 895 of 1,018 container and loose hierarchies and leftover bytes in the others. No code reads +0x38 to +0x3F |

### Joints

Body joints, joint2 and joint3 share one record of 0x60 bytes (`TiHrcJoint`). Checked on all 25,106 joint records of the 1,018 container and loose hierarchies.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | s32 | parent | Index of the parent node |
| +0x04 | 12 | float[3] | translationDefault | Rest offset from the parent |
| +0x10 | 12 | float[3] | orient | Fixed rotation applied before the animated rotation. Non-zero in 7,481 joints |
| +0x1C | 12 | float[3] | rotationDefault | Rest rotation |
| +0x28 | 12 | float[3] | scaleDefault | Rest scale, (1, 1, 1) in all but 9 joints |
| +0x34 | 12 | float[3] | scale | Filled at run time by the solver |
| +0x40 | 4 | float | rotationScale | 1.0 in every joint |
| +0x44 | 4 | u32 | flags | Bit 0x2 makes the joint undo the scale of its parent. 0 in 19,156 joints. The rest hold small values (16 in 322, 96 in 497, 112 in 37, 208 in 59) or leftover bytes. Only bit 0x2 is ever tested, and `xacEvalTransJoint` rewrites it every frame from the mode bit of the joint's block in the motion stream (and clears it when the joint has no block), so the stored value has no effect |
| +0x48 | 4 | float | length | The length of `translationDefault`, true in all 25,106 joints |
| +0x4C | 20 | | unused | 0 in 15,424 joints, leftover bytes in the others. No code reads it |

The length at +0x48 is the distance from the parent, which the bytes confirm in every joint. The code calls the field `unmodeled_48` and the aim solver reads `translationDefault` instead.

### Face joints

The face joints (`TiHrcSkip`, 0x70 bytes) move the eyes, brows, mouth and jaw. A hierarchy has 0, 13 or 26 of them. 13 is the face of an ordinary character, 26 appears in 42 player models of `mdl\chr\pc`, 21 of `mdl\chr\npc` and 2 monsters. Checked on 4,329 face joints.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | s32 | parent | Index of the parent node |
| +0x04 | 4 | u32 | limitFlags | Bits 0x1 to 0x20 clamp rotation X, Y and Z to the limits. 0 in 4,297 records, 32 in 28, 16 in 4 |
| +0x08 | 4 | u32 | flags | Bit 0x2 makes the face joint undo the scale of its parent. `xacEvalTransFace` rewrites it every frame from the face stream, as for the body joints. No other bit is read |
| +0x0C | 12 | float[3] | translationDefault | Rest offset from the parent |
| +0x18 | 12 | float[3] | orient | Fixed rotation applied before the animated rotation |
| +0x24 | 12 | float[3] | rotationDefault | Rest rotation |
| +0x30 | 12 | float[3] | scaleDefault | Rest scale |
| +0x3C | 12 | float[3] | scale | Filled at run time |
| +0x48 | 4 | | unused | Not read |
| +0x4C | 24 | float[6] | limit | Lower and upper rotation limits for X, Y and Z. ±2π in 4,297 records. The 28 records with limit flag 32 limit Z to the range 0 to 0.524 (30 degrees) |
| +0x64 | 12 | | unused | Not read |

`tiMotionSolveFaceNodes` evaluates them from the face stream of a `FAC ` entry, and the event solver from the face values of an `ECHR` element.

### Dynamics nodes

A dynamics node is one joint of hair, cloth, a tail or another loose part. It follows its parent, swings under gravity and wind, and is pushed out of the collision shapes listed behind it. The record (`TiHrcDynamics`) is 0xD0 bytes, followed by 16 bytes for each collision entry. The next node starts after the entries. 254 hierarchies have dynamics nodes, 2,583 nodes in total. Checked on every node.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | s32 | parent | Index of the parent node |
| +0x04 | 4 | u32 | solverFlags | Angle limits of the node, see below. 0 in 975 nodes, 1008 (0x3F0) in 1,190, 512 in 211 |
| +0x08 | 4 | float | normalScale | |
| +0x0C | 4 | float | biasY | Gravity, subtracted from the vertical speed each step |
| +0x10 | 4 | float | damping | |
| +0x14 | 4 | float | pullScale | |
| +0x18 | 4 | float | timeStep | Multiplies the wind push |
| +0x1C | 4 | u32 | sphereCount | Collision entries of the node that name spheres |
| +0x20 | 4 | u32 | matrixCount | Entries that name planes |
| +0x24 | 4 | u32 | capsuleCount | Entries that name capsules |
| +0x28 | 4 | u32 | flags | Only bit 0x2 is ever touched: `xacEvalTransDynamics` rewrites it from the motion stream, and no code reads it |
| +0x2C | 4 | float | weight | Written by the motion each frame |
| +0x30 | 16 | float[4] | translationDefault | Rest offset from the parent |
| +0x40 | 12 | float[3] | orient | Fixed rotation |
| +0x4C | 4 | float | unused | 1.0 in every node, the w of the orient vector. Not read |
| +0x50 | 12 | float[3] | rotationDefault | Rest rotation |
| +0x5C | 4 | float | unused | 1.0 in every node. Not read |
| +0x60 | 12 | float[3] | scaleDefault | Rest scale |
| +0x6C | 4 | float | unused | 1.0 in every node. Not read |
| +0x70 | 12 | float[3] | scale | Filled at run time |
| +0x7C | 20 | | unused | Not read |
| +0x90 | 16 | float[4] | bodyPosition | Rest position of the simulated point. W is 1.0 in every node |
| +0xA0 | 16 | float[4] | unused | (0, 0, 0, 1) in every node. Not read |
| +0xB0 | 24 | float[6] | limits | Lower and upper angle for X, Y and Z, in radians |
| +0xC8 | 8 | | unused | 0 in 1,611 nodes, 1.0 or leftover bytes in the others. Not read |
| +0xD0 | 16 × n | entries | collision entries | Sphere entries first, then plane entries, then capsule entries |

The three vectors from +0x40 are stored as four floats each, and the fourth float is 1.0 in all 2,583 nodes.

`solverFlags` is read only by `tiDynamicsNodeApplyLimits` in `src/main/ti_dynamics_node.c`, which keeps the swing of a node inside angle limits. The function runs when any bit of the mask 0x3F0 (`tiDynamicsNodeLimitFlagMask`) is set. It turns the simulated position into Euler angles relative to the rest rotation of the parent joint, changes each angle as the bits say, and turns the result back into a position.

| Bit | Effect |
| --- | --- |
| 0x1, 0x2, 0x4 | Hold the X, Y or Z angle at the rest rotation of the node |
| 0x10, 0x20 | Lower and upper limit of the X angle |
| 0x40, 0x80 | Lower and upper limit of the Y angle |
| 0x100, 0x200 | Lower and upper limit of the Z angle |

The limits are the six floats at +0xB0. 1,598 of the 2,583 nodes have at least one limit bit. In 890 nodes all six limits are ±2π, which never clamps. In `C3shion00.chr` the hair and cloth nodes have limits such as −0.524 to 0 on X and ±0.175 on Y.

A collision entry is 16 bytes: an `s32` index into the sphere, plane or capsule table of the hierarchy, then 12 bytes the code does not read. All 2,583 nodes were checked: every index lies inside its table.

```mermaid
flowchart LR
    N["dynamics node<br/>0xD0 bytes"] --> E1["sphere entries<br/>16 bytes each"]
    E1 --> E2["plane entries"]
    E2 --> E3["capsule entries"]
    E3 --> N2["next dynamics node"]
    E1 -.->|index| ST["sphere table"]
    E2 -.->|index| PT["plane table"]
    E3 -.->|index| CT["capsule table"]
```

### Collision shapes

The shapes belong to the body, not to a node: each one names the matrix slot that carries it. Spheres were checked on 254 records, planes on 85, capsules on 574.

Sphere, 0x30 bytes (`TiCollSphere` in `src/main/TiDynamicsColl.c`):

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | s32 | matrixIndex | Slot whose global matrix carries the sphere. Inside `transformCount` in every record |
| +0x04 | 4 | float | radius | Positive in every record |
| +0x08 | 4 | u32 | disableBits | Bit 0x1 disables the sphere |
| +0x0C | 4 | | unused | Not read |
| +0x10 | 16 | float[4] | localCenter | Centre in the space of the matrix |
| +0x20 | 16 | float[4] | worldCenter | Written at run time. Never zero in the files |

Plane, 0xD0 bytes (`TiCollMatrix`): an `s32` placed matrix index at +0x00, `disableBits` at +0x04 and matrices behind them, the last one an inverse global matrix written at run time. All 85 indexes are real slots, none is −1.

Capsule, 0xE0 bytes (`TiCollCapsule`):

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | s32 | placedMatrixIndex | Slot that carries the capsule. −1 would mean the identity, which no file uses |
| +0x04 | 4 | u32 | disableBits | Bit 0x1 disables the capsule |
| +0x08 | 8 | | unused | Not read |
| +0x10 | 4 | float | radius | Positive in every record |
| +0x14 | 4 | float | height | Zero or positive in every record |
| +0x18 | 8 | | unused | Not read |
| +0x20 | 64 | Matrix4 | matrix20 | Local placement |
| +0x60 | 64 | Matrix4 | matrix60 | |
| +0xA0 | 64 | Matrix4 | inverseGlobal | Written at run time |

The `disableBits` word of all three shapes has bit 0x1 clear in every record on the disc. Its other bits are 0 in 164 of 254 spheres, 51 of 85 planes and 349 of 574 capsules, and leftover bytes with the lowest bit cleared in the others. One example is 0x3DCCCCCC, which is the float 0.1 (0x3DCCCCCD) with its lowest bit cleared. The export tool apparently wrote only bit 0 into memory it had not cleared.

### Link table

The link table ties physics joints together with rest lengths, so that a skirt or a cape keeps its shape. It is a list of cells. A cell is a 16-byte header (`TiLinkCell` in `src/main/ti_dynamics_node.c`): `firstNodeId` at +0x00, `linkedNodeCount` at +0x04 and 8 unread bytes. Its links follow, 16 bytes each (`TiDynamicsLink`): `restLength` (float) at +0x00, `otherNodeId` at +0x04 and 8 unread bytes. The next cell follows the last link. 81 hierarchies have a link table, with 4 to 42 cells, 797 cells and 855 links in total. In every cell and link both node ids are dynamics nodes and every rest length is positive.

`tiDynamicsSolveCellPairs` pulls the first node of each cell toward the rest length of each link (90 % of the error per step) and then resolves sphere, plane and capsule contacts between the pair.

### Static attach points

A static node is a fixed transform at the end of the node list. The record is 0x40 bytes: the parent, translation, rotation and scale of a `TiMotionTransform` and an `s32` id at +0x38. 118 `.chr` hierarchies have statics, 312 records in total. The id is 0 in 106 records, 1 in 91, 2 in 59, 3 in 51 and 4 in 5.

`XenoActorAttachChildToJoint` in `src/main/xenoActor.c` looks the id up in this table and attaches a child actor (a weapon, a held object) to the matrix of the static node it finds. For a hierarchy older than version 2.4 it would use the id as a plain joint number, but no file on the disc is older than 3.0.

### Foot records

393 hierarchies have two foot records. Every record has parent −1, a translation (the rest position of one foot), rotation 0 and scale 1, and a float at +0x3C. In 694 of 786 records the value at +0x3C equals the Y translation, the rest height of the foot above the ground. In `C3virhelm00.xhr` the two records are (0.0782, 0.1043, −0.0578) and (−0.0782, 0.1043, −0.0578), mirror images, with +0x3C = 0.1043.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | s32 | parent | −1 in all 786 records |
| +0x04 | 12 | float[3] | translation | Rest position of the foot |
| +0x10 | 12 | float[3] | rotation | |
| +0x1C | 12 | float[3] | scale | |
| +0x28 | 20 | | unused | Not read |
| +0x3C | 4 | float | restHeight | Equal to the Y translation in 694 of 786 records |

`tiMotionApplyCopyHeight` in `src/main/TiMotionSolver.c` uses these records with the two foot curves of a motion entry. The foot curves are described in [Foot curves](#foot-curves).

### Hierarchy flags

The flags word at +0x5C holds 0 in 673 of the 1,018 container and loose hierarchies, 4 in 220, 37 (0x25) in 38 and 33 (0x21) in 6. The other 81 hold leftover bytes, for example 0x684A7C6D in `C3kosmosH06.chr` or 0x3F800004 (1.0 with bit 0x4) in `C3kosmosH12.chr`.

| Bit | Reader | Effect |
| --- | --- | --- |
| 0x4 | the actor draw in `src/main/xenoActor.c` | When the hierarchy has face joints, the eye focus of the actor is read from the global matrix of the first face joint. 222 of the 258 clean hierarchies with this bit have face joints |
| 0x8 | `tiMotionFindJointRecord`, `tiMotionFindParentScale` | Treat only node 0 as a locator. Without the bit these functions treat nodes 0 and 1 as two locators |
| 0x1, 0x20 | none | Set together with 0x4 in the 38 hierarchies with value 37. No code tests them. Only bits 0x4 and 0x8 of the word are ever read |

No clean flags value has bit 0x8. It is set in 25 hierarchies, all of them with leftover bytes in this word, for example `C3kosmosH06.chr`, `C3kosmosH09.chr` and `C3nephilimH01.chr`. So for almost every model the two lookup functions treat the first body joint as a second locator: `tiMotionFindJointRecord` returns no joint record for node 1 (which never matters, because no dynamics node on the disc has node 1 as its parent), and `tiMotionFindParentScale` returns for node 1 the `scale` field of a locator record at +0xB0, which is the `scaleDefault` of joint 1. That field is (1, 1, 1) in all but 9 joints, so the parent scale lookup gives the right result for almost every model, while the run-time scale of joint 1 is ignored. Every hierarchy on the disc has exactly one locator, which the joint2 offset proves in all 1,767 files.

### Example: C3virhelm00.xhr

`mdl\chr\npc\C3virhelm00.xhr` is 5,408 bytes. Its header reads:

| Field | Value |
| --- | --- |
| version | 3.0 |
| size | 5408 |
| transformCount | 47 = 30 + 2 + 0 + 13 + 2 + 0 |
| jointCount, joint2Count, joint3Count | 30, 2, 0 |
| skipCount, dynamicsCount, staticCount | 13, 2, 0 |
| joint2Offset, joint3Offset, skipOffset, dynamicsOffset | 0xB90, 0xC50, 0xC50, 0x1200 |
| staticOffset | 0x14A0 (empty) |
| sphere, plane, capsule, link counts | 0, 0, 1, 0 |
| capsuleOffset | 0x13C0 |
| flags | 4 |
| footCount, footOffset | 2, 0x14A0 |

The joint2 offset is 0xB0 + 29 × 0x60 = 0xB90. Node 1, the hip, has parent 0 and translation (0, 1.0639, −0.0195), so the hips stand 1.06 units above the root, and its length at +0x48 is 1.0641. Node 2 has orient (−π/2, 0, −π/2), the usual turn of a spine chain. Node 3 has translation (0.1807, 0, 0.0782) and length 0.1969. The first face joint (node 32) has parent 29, translation (0.3, 0, 0) and orient (−π, −π/2, 0), and all six of its limits are ±2π. The first dynamics node (node 45) has parent 30, normalScale 0.117, biasY 0.01, damping 0.3, pullScale 0.05 and one capsule entry, and its body point is (0.058, 1.588, 0.024). The capsule hangs on slot 29.

`mdl\obj\E3obj042.xhr` (848 bytes) is the smallest kind: 8 nodes, all of them locator and body joints, and every tail offset equal to the size 0x350.

## Motion packs (XAP) and motion entries (XAC)

### Purpose

A motion pack is a table of motions for one character, E.S., monster, weapon or prop. The actor selects a motion by its number in the pack: motion slot n of a pack is entry n of its offset table. The actor keeps up to four packs in its resource slots `XAct_Rsrc_XAP` to `XAct_Rsrc_XAP` + 3 and selects an entry with `XenoActorSetMode` or `XenoActorSetModeInSlot` in `src/main/xenoActor.c`, which bind it through `tiMRPackageSetAnimTableAndEntry`. `tiMRPackageSetAnimData` in `src/main/TiMRPackage.c` ignores an entry whose first frame lies after its last frame.

`tiMRPackageAdvanceFrame` asserts that an entry has version 1.2 or later (`"illegal xac version"`) and solves the body from the curves only when the version is 1.4 or later (`tiMotionSolveLocalMatrices`). Every entry with data on the disc is version 1.4, 1.6 or 1.7, so every motion is solved.

### Pack header

The pack is an offset table. Checked on 694 `XAP ` packs and 21 `FAP ` packs.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | char[4] | magic | `XAP ` for body packs, `FAP ` for face packs |
| +0x04 | 4 | float | version | 1.2 in every pack |
| +0x08 | 4 | u32 | count | Number of entries. 1 to 37 |
| +0x0C | 4 × count | u32[] | entryOffsets | Offset of each entry from the start of the pack |

The first entry always starts right after the offset table, at `0x0C + 4 × count`, and each entry starts where the previous one ends. The last entry ends at the end of the pack in every pack.

### Entry header

An entry (`TiOffsetEntry`) is one motion. Its header is 0x50 bytes and the curve streams follow it. Checked on 8,530 entries (8,496 `XAC ` and 34 `FAC `).

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | char[4] | magic | `XAC ` for body motions, `FAC ` for face motions |
| +0x04 | 4 | float | version | 1.4, 1.6 or 1.7 |
| +0x08 | 4 | float | rangeMin | First frame |
| +0x0C | 4 | float | rangeMax | Last frame. An empty entry has rangeMin 100 and rangeMax −100 |
| +0x10 | 4 | u32 | jointCount | Blocks in the joint stream, the locator included |
| +0x14 | 4 | u32 | joint2Count | Blocks in the joint2 stream |
| +0x18 | 4 | u32 | skipCount | Blocks in the face stream. 0 in every `XAC `, 13 or 26 in `FAC ` |
| +0x1C | 4 | u32 | dynamicsCount | Blocks in the dynamics stream |
| +0x20 | 4 | u32 | visibilityCount | Visibility tables. 0 in every entry on the disc |
| +0x24 | 4 | u32 | joint3Count | Blocks in the joint3 stream. 0 in every entry |
| +0x28 | 4 | u32 | footCurveCount | 2 when the entry has foot curves, else 0. Leftover bytes in 48 entries of version 1.4 |
| +0x2C | 4 | u32 | keyFlags | Key tables present, version 1.6 and later. Leftover bytes in some entries of version 1.4 |
| +0x30 | 4 | u32 | jointOffset | 0x50 in every entry |
| +0x34 | 4 | u32 | joint2Offset | |
| +0x38 | 4 | u32 | skipOffset | Face stream |
| +0x3C | 4 | u32 | dynamicsOffset | |
| +0x40 | 4 | u32 | visibilityOffset | |
| +0x44 | 4 | u32 | joint3Offset | |
| +0x48 | 4 | u32 | footCurveOffset | |
| +0x4C | 4 | u32 | keyTableOffset | |

All offsets count from the start of the entry. The streams follow each other in the order joints, joint2, dynamics, foot curves and key tables, and an empty stream has its offset set to the position where it would start. In the `FAC ` entries the visibility offset is 0. In 1,229 entries of version 1.6 and 1.7 without key tables the key table offset is also 0, in 2,078 it points at the end of the entry and in 935 it points elsewhere, which does no harm because no table is read when `keyFlags` is 0. The streams end exactly at the end of the entry in all 5,039 entries with data.

The field at +0x28 is named `skipOffset` in `TiXacTables2` and +0x38 is unnamed there. The bytes show that +0x28 is the foot curve count and +0x38 the face stream offset.

### Empty entries

3,491 entries have rangeMin 100.0 and rangeMax −100.0 and are exactly 16 bytes long: the magic, the version and the two frames. They keep the slot numbers of a pack stable when a character lacks a motion. Battle packs have the most: 1,911 of the 4,265 entries in `pac\bat\` are empty. 1,516 of the 2,158 weapon entries are empty too. 195 packs end with an empty entry.

### Node blocks

Each stream is a sequence of blocks, one per node in node order. A block of a joint, joint2, joint3 or face node is a 4-byte header followed by the curves of its channels. Checked on every block of the 5,039 entries with data.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 2 | u16 | channelMask | Bits 0x1 to 0x100: translate X, Y, Z, rotate X, Y, Z, scale X, Y, Z. The upper 7 bits are 0 in every block |
| +0x02 | 2 | u16 | mode | Bit 0x1 sets bit 0x2 of the node flags, so the node undoes the scale of its parent |
| +0x04 | | curves | | One curve per set bit, in bit order |

A dynamics block has an 8-byte header: the same two halfwords, then a float weight at +0x04. `xacEvalTransDynamics` writes the weight into the node. The weight is 0.0 in 16,128 dynamics blocks, 1.0 in 331 and 0.5 in 250.

A channel without a curve keeps the rest value of the hierarchy. The joint stream starts with the block of node 0, the locator, so `jointCount` counts the locator too. When the entry has fewer blocks than the hierarchy has nodes, the cursor is cleared after the last block and the remaining nodes stay in their rest pose.

The most common channel masks of body blocks are 0x38 (rotation only, 69,468 blocks), 0x20 (rotate Z, 14,144), 0x08 (rotate X, 12,818), 0x3F (translation and rotation, 6,131) and 0x00 (no curve, 820). Mode bit 0x1 is set in 27,208 of 159,719 joint blocks.

### Foot curves

When `footCurveCount` is 2, two blocks follow at `footCurveOffset`. Each is a 4-byte header, whose first word is 3 in all 4,862 blocks on the disc, and two curves. 2,431 entries have foot curves: 1,290 of version 1.7, 995 of 1.6 and 146 of 1.4.

`tiMotionApplyCopyHeight` in `src/main/TiMotionSolver.c` reads them through `xacReadJointValueAndStart` when the hierarchy has foot records. Curve 0 of each block is a foot value that goes to the package at +0x114 and +0x124. The rest height at +0x3C of the first foot record minus curve 1 goes to +0x11C and +0x12C (both blocks are measured against the first record). The solver then compares the heights with the global matrices of the two feet (slots 5 and 9 of the body, the two ankles of the ordinary character skeleton) and shifts the whole skeleton so that the lower foot stays on the ground. The value at +0x11C is added to that shift as a lift of the whole body. The value at +0x12C is only tested: the correction is skipped when both are 0.

### Key tables

Entries of version 1.6 and later can carry up to three small tables at `keyTableOffset`. Bit n of `keyFlags` says whether table n is present, and the tables follow each other in bit order. Each table is a count followed by pairs of a float frame and an `s32` value.

| Bit | Reader | Meaning | Seen in |
| --- | --- | --- | --- |
| 0x1 | `XenoActorUpdateJointAttach` | At each key frame the actor is detached from its parent and attached again to the static node whose id is the value | 92 weapon entries, 5 battle entries, 4 field entries. Values 0 to 3 |
| 0x2 | `XenoActorUpdateResetKeyHits` | A key inside the current frame step with a non-zero value sets reset flag 0x20000 of the actor | 45 field entries with 0x2 alone and 343 with 0x2 and 0x4 |
| 0x4 | `XenoActorUpdateResetKeyHits` | The same for reset flag 0x40000 | 14 field entries with 0x4 alone and the 343 above |

The tables of bits 0x2 and 0x4 usually hold 5 keys with values 0 and 1. They mark the footfalls of a walk or run loop. `scGroundEffectUpdate` in `src/main/sc_get.c` reads the reset flags of the actor: at a footfall it asks the map for the kind of ground under the actor, spawns the matching ground effect at a point of the actor's `epf` point table and plays a footstep sound. Flag 0x20000 (table 0x2) uses point 35 and flag 0x40000 (table 0x4) point 36. In the 181 point tables that hold both points they hang on the feet, on the toe joints 10 and 6 in `C3shion00.chr` (see [Effect files](effects.md#the-epf-section-of-chr-and-wpn-containers)).

`XenoActorUpdateJointAttach` reads the first table as a joint attach table whenever `keyFlags` is not 0, without testing bit 0x1. The 402 entries that have only tables 0x2 and 0x4 would therefore move a child actor to the static node named by their 0 and 1 values. All of them are in field and minigame packs (`pac\cf\` and `mg1\com\Motion\`), which belong to characters without a parent actor, so the attach code does not run for them.

### Layout of an entry

The following diagram shows the streams of a typical field motion of version 1.7 with joint2 nodes, dynamics, foot curves and key tables.

```mermaid
flowchart TB
    H["entry header 0x50<br/>XAC 1.7, range, counts, offsets"] --> J["joint stream<br/>locator + body joints<br/>4-byte header + curves each"]
    J --> J2["joint2 stream"]
    J2 --> DY["dynamics stream<br/>8-byte header with weight"]
    DY --> FT["2 foot blocks<br/>header 3 + 2 curves each"]
    FT --> KT["key tables<br/>count + (frame, value) pairs"]
```

The stream orders seen on the disc are joints alone (2,300 entries), joints, joint2, dynamics and feet (1,008), joints and feet (959), the same with key tables behind them, and the face stream alone in the 34 `FAC ` entries.

### Example: mv_E3obj131.xap

`jpg\mv_E3obj131.xap` is 1,840 bytes. The pack header holds `XAP `, 1.2, one entry at 0x10. The entry is `XAC ` version 1.7 with range 0 to 1, `jointCount` 30 and every other count 0, `jointOffset` 0x50, and all other offsets 0x720, the end of the entry. Its first block at entry offset 0x50 has channel mask 0x1FF (all nine channels) and mode 0, and its first curves are single END keys of type 0: `00 40 00 00 00 00 00 00` is typeFlags 0x4000, origin 0 and value 0.0. A one-key curve is a constant. This pack is a pose of 30 joints held for one frame.

`mnu\obj288.xap` (4,024 bytes) is the title screen object: one `XAC ` 1.7 entry with range 0 to 1,080 and 7 joint blocks. Block 4 animates rotate Z with six keys, shown in the next section.

## Curves and keys

### Keys

A curve is a list of keys ending with a key that has the END flag. Every key starts with a `u16` typeFlags (type in the low 12 bits, END 0x4000, LINEAR 0x8000) and an `s16` origin, the frame of the key. The key layouts come from `src/main/TiXacAnimCurve.c`.

| Type | Size | +0x04 | +0x06 | +0x08 | +0x0C | Keys on the disc |
| --- | --- | --- | --- | --- | --- | --- |
| 0 | 8 | float value | | | | 814,643 |
| 1 | 8 | float value | | | | 2,183,821 |
| 2 | 12 | float tangent angle | | float value | | 2,178,029 |
| 3 | 12 | u16 in angle × 0.0001 | u16 out angle × 0.0001 | float value | | 2,763 |
| 4 | | refused with `"XacKeyType_Hermite"` | | | | 0 |
| 5 | 16 | float in angle | | float out angle | float value | 0 |
| 6 | 8 | s16 tangent angle, 4.12 fixed point | s16 value, 4.12 fixed point | | | 0 |

All 5,179,256 keys of the 780,482 curves on the disc were walked: every curve in the 5,039 entries with data ends on an END key exactly where the next curve or block begins. Only types 0 to 3 occur. Type 5 and the compact type 6 are supported by the code but no file uses them, so the disagreement between `xacGetKeyValue` and `xacEvalCurve` about the scale of a type 6 END key never shows in the game. Bits 0x1000 and 0x2000 of typeFlags are 0 in every key. The END key is of type 0 in 496,268 curves and of type 2 in 284,214.

| Flag | Keys |
| --- | --- |
| LINEAR on type 0 | 36,466 |
| LINEAR on type 2 | 413,592 |
| LINEAR on type 3 | 134 |
| END | 780,482, one per curve |

### Segments

`xacEvalCurve` treats the segment from a key to the next one as linear when the first key is of type 1, or when the first key has the LINEAR flag and the typeFlags halfword of the next key is exactly 1. Every other segment is a cubic built from the two values and the two tangent angles (`xacBuildCubicSegment` in `src/main/xac_eval.c`). Counted over all curves:

| Segment | Count |
| --- | --- |
| linear, first key of type 1 | 2,183,821 |
| linear, LINEAR flag and plain type 1 next | 330,193 |
| cubic | 1,884,760 |

Linear segments are the majority. Type 1 keys are the sampled keys of baked motion, one per frame, which explains their count.

### Curve lengths

65 % of all curves are a single END key, a constant: 506,595 curves. 140,154 curves have ten keys or more. The first key of a curve has origin 0 in 772,545 curves and another frame in 7,937.

```mermaid
flowchart LR
    K0["key<br/>u16 typeFlags, s16 origin"] --> T{"type"}
    T -->|0, 1| A["value at +4<br/>8 bytes"]
    T -->|2| B["tangent at +4<br/>value at +8<br/>12 bytes"]
    T -->|3| C["u16 in, out at +4, +6<br/>value at +8<br/>12 bytes"]
    A --> N{"END 0x4000?"}
    B --> N
    C --> N
    N -->|no| K0
    N -->|yes| NX["next curve"]
```

### Example: the title object spin

Block 4 of `mnu\obj288.xap` at entry offset 0x140 has channel mask 0x20, one curve for rotate Z. Its six keys are:

| Key | typeFlags | origin | Contents |
| --- | --- | --- | --- |
| 1 | 0x0000 | 0 | value 0.0873 |
| 2 | 0x0000 | 90 | value 0.0873 |
| 3 | 0x0002 | 390 | tangent 0.7457, value 6.2832 (2π) |
| 4 | 0x0002 | 990 | tangent 0.0835, value 18.8496 (6π) |
| 5 | 0x0000 | 1050 | value 18.9368 |
| 6 | 0x4002 | 1080 | tangent 0.0, value 18.9368, END |

The object rests at 5 degrees for three seconds, then turns three full times between frames 90 and 1050 on cubic segments, and holds its angle until frame 1080. Block 5 of the same entry shows a LINEAR key: a type 2 key with typeFlags 0x8002 at frame 389 is followed by a plain type 1 key at frame 390, so the segment between them is linear.

### Visibility tables

An entry can list visibility tables at `visibilityOffset`: a count and (frame, value) float pairs, searched by `xacFindCurveKey` for `tiMotionUpdateVisibility`. `visibilityCount` is 0 in every entry on the disc, so this feature is unused in the shipped motions.

## Face packs (FAP)

A face pack has the layout of a motion pack with the magic `FAP `, and its entries have the magic `FAC ` and the layout of an `XAC ` entry. Only the face stream is used: `skipCount` is 13 or 26, `skipOffset` is 0x50, every other count is 0 and the visibility offset is 0. Every block has mode 1, and its channel mask is 0x1FF (448 blocks), 0x38 (201) or 0 (53). Checked on all 21 files and 34 entries.

| File | Entries | Face joints | Range |
| --- | --- | --- | --- |
| `mot\face_all.fap` | 14 | 13 | 1 to 120 in entry 0, up to 119 frames each |
| 20 files `jpg\C3_*.fap` | 1 each | 26 | |

The actor keeps the face pack in resource slot 9 and the selected entry in slot 8 (`tiMRPackageSetFaceAnimTable` and `tiMRPackageSetFaceAnimData` in `src/main/TiMRPackage.c`). The face channel plays independently of the body channel and `tiMotionSolveFaceNodes` applies it to the face joints of the hierarchy. The 13 and 26 face joints of the hierarchies match the 13 and 26 face blocks of the entries.

`mot\face_all.fap` (29,612 bytes) begins with `FAP `, 1.2 and 14 entry offsets. Entry 0 is `FAC ` version 1.4, range 1 to 120, `skipCount` 13 at offset 0x50, and its face stream ends at entry offset 0x5D0.

## Motion packs in containers (.sme and .wpn)

### The .sme container

A `.sme` file is a stored `Xc` container (version 0x0001, no packing) with one to three sections behind the motion pack. Checked on all 699 files.

| Sections | Files | Directories |
| --- | --- | --- |
| `xap`, `esp`, `dat` | 315 | field and battle characters |
| `xap` | 183 | |
| `xap`, `esp` | 166 | |
| `xap`, `esp`, `dap` | 35 | |

The `xap` section is a motion pack as described above. It is empty (size 0) in 116 files. The `esp` section holds effect data (188 of 516 are empty), the `dat` section starts with the text `ps2_` in all 308 non-empty copies, and the 15 non-empty `dap` sections start with the word 8. These three sections are described on the [effects](effects.md) and [sound](sound.md) pages.

| Directory | Files | Files with a pack | Entries | Empty entries | Largest pack |
| --- | --- | --- | --- | --- | --- |
| `pac\cf\` (field) | 363 | 363 | 1,984 | 64 | 234,260 bytes |
| `pac\bat\` (battle) | 316 | 200 | 4,265 | 1,911 | 802,432 bytes |
| `mg1\com\Motion\` (minigame) | 20 | 20 | 60 | 0 | 30,164 bytes |

The name of a `.sme` usually matches the `.chr` it animates, for example `pac\cf\C3shion00.sme` for `mdl\chr\pc\C3shion00.chr`. The [files and resources](../architecture/files-and-resources.md) page lists the archive keys of these directories.

```mermaid
flowchart LR
    X["Xc header 0x40<br/>sections xap, esp, dat"] --> T["section table<br/>(offset, size) pairs"]
    T --> A["xap: XAP pack<br/>XAC entries"]
    T --> E["esp: effect data"]
    T --> D["dat: 'ps2_' data"]
```

### Weapons

A `.wpn` is a stored `Xc` with the sections `pxy`, `txy`, `xhr`, `epf` and `xap`. The hierarchy of a weapon has 3 nodes in the usual case and 12 at most. 82 weapons carry a motion pack with 5 to 27 entries, 2,158 entries in total of which 1,516 are empty. The 92 weapon entries with key table 0x1 attach the weapon to another static node of its owner at fixed frames.

## Event streams (XEV)

### Purpose

Every real-time cutscene of the game is one `.xev` file in the `evt` directory, named after its scene number (`s000100.xev` to `s094010.xev`). 42 files are in group 10 on disc 1 and 29 in group 20 on disc 2. The file is a stream that the game reads from the disc while the scene plays: a header of 0x1800 bytes and a chain of clusters, each covering about one second. A cluster holds every animated thing of its span as baked values, one value per frame or one constant per channel: the camera, the lights, the pose of every joint of every character, the placement of the sets, the effects, the render settings and the screen filters. No curves are involved, so a cluster can be played without the ones before it.

`xenoActorEventPrefetchBlock` in `src/main/XenoActorEvent.c` reads the header. `xenoActorEventReadNextChunk` and the ring of `src/main/xglCdReadRing.c` read the clusters into four buffers of 256 KB, and `xenoActorEventAdvanceRing` moves to the next cluster when the frame has passed the span of the current one. `xenoActorEventFrameUpdate` applies one frame. The [cutscenes page](../scripting/cutscenes.md) describes the player, its ring and its frame step in full.

All 71 files were parsed completely: the header, the element list, the cut list, every cluster and every element record of every cluster. The layout below holds for all of them.

```mermaid
flowchart LR
    H["header 0x1000<br/>counts + element list"] --> C["cut list<br/>0x1000 to 0x1800"]
    C --> K1["cluster 1<br/>CLST, frames 1..30"]
    K1 --> K2["cluster 2"]
    K2 --> KN["... cluster n<br/>ends at end of file"]
```

### Header

Checked on 71 files.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | char[4] | magic | `XEV ` |
| +0x04 | 4 | float | version | 1.5 in every file |
| +0x08 | 4 | u32 | clusterCount | Number of clusters. Equal to the clusters in the file in all 71 |
| +0x0C | 4 | s32 | firstFrame | 0 in every file |
| +0x10 | 4 | u32 | frameCount | Number of frames of the scene. Equal to the sum of the cluster spans in all 71 |
| +0x14 | 4 | u32 | clusterBytes | Size of the cluster stream, the file size minus 0x1800, in all 71 |
| +0x18 | 56 | | zero | 0 in every file |
| +0x50 | 4 | u32 | elementCount | Entries of the element list, 8 to 60 |
| +0x54 | 12 | | zero | 0 in every file |
| +0x60 | 0x24 × n | records | elements | The element list |
| | | | | 0 up to +0x1000 |
| +0x1000 | 4 | u32 | cutCount | Number of shots, 1 to 83 |
| +0x1004 | 4 × n | u32[] | cutFrames | First frame of each shot, rising, the first one 0 |
| | | | | 0 up to +0x1800 |

The `.xev` header does not carry a cluster size or an alignment field, but every cluster on the disc is a multiple of 0x800 bytes, one disc sector, so the ring can read a cluster with whole sectors.

### Element list

An element is one named participant of the scene: the camera, a light group, a model, an effect. The record is 0x24 bytes. Checked on 1,817 records.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 32 | char[32] | name | Resource name, zero-padded |
| +0x20 | 4 | u32 | count | Number of instances that share the resource. 1 in 1,480 records, up to 23 |

| Name | Records | Kind in the `.xep` |
| --- | --- | --- |
| `CM_camera` | 71, one per file | 4 (nothing to load) |
| `PS2LightGroup`, `PS2RenderGlobal`, `PS2PostEffect`, `PS2WindGroup`, `PS2CollisionGroup` | 71 each | 4 |
| `mdl/chr/pc/...`, `mdl/chr/npc/...`, `mdl/chr/cfn/...` | 250, 95, 26 | 2 |
| `mdl/obj/...` | 245 | 2 |
| `mdl/rob/pcr/...`, `mdl/rob/npr/...` | 57, 19 | 2 |
| `mdl/ene/...`, `mdl/wpn/...` | 22, 21 | 2 |
| `mdl/map/cf/...`, `mdl/map/ev/...`, `mdl/map/bat/...` | 59, 51, 1 | 1 |
| effect names such as `ee120_004` | 545 | 3 |

The models with a count above 1 are repeated extras: in `s000100.xev` the monster `mdl/ene/mon019` appears 4 times and the effect `ee120_004` 10 times.

The element list defines the actor numbers that the clusters use. The game registers one actor per instance of every model resource (kinds 1 and 2), in list order, and an element of a cluster names its actor by this number. Checked on all 24,474 character records and 6,521 set records of the disc: the actor number of a character record always lands on a model of `mdl/chr`, `mdl/obj`, `mdl/rob`, `mdl/ene` or `mdl/wpn`, and that of a set record always on a `mdl/map` model.

### Cut list

The cut list names the frames where a new shot begins. Each of the 1,203 cuts of the disc falls exactly on the first frame of a cluster, so a cluster never spans two shots. `xevHandleCut` compares the cut frames with the scene frame and resets the effects and the physics of the actors at each cut.

The frame numbers inside the clusters restart at most cuts: the first cluster of a shot starts at frame 1, or at the frame of the shot where the scene picks it up, such as 31 or 256. 1,063 of the 1,132 cuts after the first restart the numbering. The other 69 continue it, and no restart happens anywhere but at a cut.

### Clusters

A cluster is a header of 0xB0 bytes and a data part of `dataSize` bytes. The next cluster follows directly. Checked on all 5,991 clusters.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | char[4] | magic | `CLST` |
| +0x04 | 4 | s32 | startFrame | First frame of the cluster, numbered inside its shot |
| +0x08 | 4 | s32 | endFrame | Last frame, inclusive |
| +0x0C | 4 | u32 | dataSize | Size of the data part. `dataSize + 0xB0` is a multiple of 0x800 in every cluster |
| +0x10 | 8 | u32, s32 | camera | Count and offset of the `ECAM` records |
| +0x18 | 8 | u32, s32 | characters | `ECHR` records |
| +0x20 | 8 | u32, s32 | lights | `ELGT` records |
| +0x28 | 8 | u32, s32 | unknown | Count 0 in every cluster |
| +0x30 | 8 | u32, s32 | effects | `EEFF` records |
| +0x38 | 8 | u32, s32 | sets | `EMAP` records |
| +0x40 | 8 | u32, s32 | render globals | `ERGL` records |
| +0x48 | 8 | u32, s32 | screen filters | `EPEF` records |
| +0x50 | 8 | u32, s32 | wind | Count 0 in every cluster |
| +0x58 | 8 | u32, s32 | collision | `ECOL` records |
| +0x60 | 0x50 | | zero | 0 in every cluster |
| +0xB0 | dataSize | | records | The element records, then zero padding |

Each pair is a count and the offset of the first record from the start of the cluster. An empty list has count 0 and offset 0. A cluster holds `endFrame − startFrame + 1` frames: 30 frames (one second) in 5,297 clusters, 15 in 231, and other spans at the ends of shots. The tables of per-frame values in the records have exactly this many entries.

The records follow the header in a fixed order of kinds: camera, lights, render globals, screen filters, collision, characters, sets and effects (3,674 clusters have all of them except collision). The space after the last record is zero up to the sector boundary. The largest cluster on the disc is 204,800 bytes (0x32000, in `s021200.xev`), below the 256 KB of one ring buffer.

```mermaid
flowchart TB
    CH["CLST header 0xB0<br/>frames, dataSize,<br/>10 (count, offset) pairs"] --> CAM["ECAM camera"]
    CAM --> LGT["ELGT lights"]
    LGT --> RGL["ERGL render globals"]
    RGL --> PEF["EPEF screen filters"]
    PEF --> COL["ECOL collision<br/>(15 clusters)"]
    COL --> CHR["ECHR characters<br/>one per visible actor"]
    CHR --> MAP["EMAP sets"]
    MAP --> EFF["EEFF effects"]
    EFF --> PAD["zero padding to 0x800"]
```

### Element records

Every record has a fixed part with a 4-byte tag and a variable part of animated values. The size of the variable part is a word of the fixed part, and record n is reached by stepping over the records before it (the walkers of `src/main/eventClusterRecords.c` and `src/main/XenoActorEvent_Effect.c`). Checked on every record of every cluster.

| List | Tag | Fixed part | Variable size at | Walker | Clusters | Records | Values |
| --- | --- | --- | --- | --- | --- | --- | --- |
| camera | `ECAM` | 0x20 | +0x10 | `tiSlotTableEnd` | 5,991 | 5,991 | 7 |
| characters | `ECHR` | 0x80 | +0x1C | `xenoActorCountedEntryAt128` | 5,859 | 24,474 | 9 per node, 7 per dynamics node, 15 more when +0x28 is 1 |
| lights | `ELGT` | 0x118 | +0x54 | `xevResourceAt` | 5,990 | 5,990 | sub-elements |
| effects | `EEFF` | 0x60 | +0x14 | `xenoActorEventTableGetEntry` | 3,760 | 14,885 | 15 |
| sets | `EMAP` | 0x60 | +0x10 | `xenoActorCountedEntryAt96` | 5,986 | 6,521 | 9 + 9 per placement |
| render globals | `ERGL` | 0x60 | +0x10 | `xenoActorEntryAt96` | 5,991 | 5,991 | 36 |
| screen filters | `EPEF` | 0xD4 | +0x90 | `actorRecordsEnd` | 5,975 | 5,975 | per entry |
| collision | `ECOL` | 0x150 | +0x110 | `xenoActorEntryAt336` | 15 | 15 | |
| wind | | 0x90 | +0x50 | `eventRecordAt144` | 0 | 0 | |

The wind list and the list at +0x28 are empty in every cluster on the disc, and collision helpers appear in only 15 clusters.

### Animated values

The variable part is a sequence of values read by `tiMotionReadAnimatedValues` in `src/main/TiMotionSolver.c`. Each value starts with a mode word.

| Mode | Following data | Value at frame f |
| --- | --- | --- |
| 0 | nothing | −99999, meaning no value (the reader leaves the target alone) |
| 1 | one float | the constant |
| n ≥ 2 | n floats | entry `f` of the table, `f` counted from the first frame of the cluster |

Over the camera, character, set, render and effect records of the disc there are 9,600,889 constants, 822,199 tables and 434,133 empty values. Every table has exactly as many entries as its cluster has frames.

```mermaid
flowchart LR
    M["mode word"] -->|0| N["no value<br/>-99999"]
    M -->|1| C["1 float<br/>constant"]
    M -->|"n = frames"| T["n floats<br/>one per frame"]
    N --> NX["next value"]
    C --> NX
    T --> NX
```

### Character records (ECHR)

A character record holds the pose of one actor for the span of the cluster: one block of values per node of its hierarchy. `xenoActorEventLinkSlots` hands the record to the actor (actor +0x640). The layout is field for field the `TiXstElement` that `tiMotionSolvePoseRecord` in `src/main/TiMotionSolver.c` reads. Actor +0x640 is the `xstRecord` field (+0xE0) of the actor's motion package, which starts at actor +0x560. The package update (`src/main/TiMRPackage.c`) calls `tiMotionSolvePoseRecord` with that field instead of solving the motion whenever it is not null. Without an XST file the field is never cleared by the package, so the event player alone decides which record poses the actor. Checked on 24,474 records.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | char[4] | tag | `ECHR` |
| +0x04 | 8 | | unknown | 0 in every record |
| +0x0C | 4 | u32 | locatorCount | Locator plus body joints. Must equal `jointCount` of the hierarchy, or the body takes its rest pose |
| +0x10 | 4 | s32 | locatorCursorOffset | 0x80 in every record |
| +0x14 | 4 | u32 | dynamicsCount | |
| +0x18 | 4 | s32 | dynamicsCursorOffset | |
| +0x1C | 4 | u32 | variableSize | Size of the values |
| +0x20 | 4 | s32 | actorIndex | Actor number from the element list |
| +0x24 | 4 | s32 | extraOffset | Offset of 15 extra values |
| +0x28 | 4 | u32 | extraCount | 1 in 22,026 records, 0 in 2,448 |
| +0x2C | 4 | s32 | unknown | −1 or a small number |
| +0x30 | 4 | s32 | unknown | A small number, 0 to 8 in the most common records |
| +0x34 | 4 | u32 | unknown | 1 in every record |
| +0x38 | 4 | u32 | joint2Count | |
| +0x3C | 4 | s32 | joint2CursorOffset | |
| +0x40 | 4 | u32 | joint3Count | |
| +0x44 | 4 | s32 | joint3CursorOffset | |
| +0x48 | 4 | u32 | skipCount | Face joints |
| +0x4C | 4 | s32 | skipCursorOffset | |
| +0x50 | 48 | | zero | 0 in every record |
| +0x80 | | values | | Body, joint2, joint3, face and dynamics values, then the extra values |

Each locator, joint and face joint takes 9 values (translation, rotation, scale) and each dynamics node 7 (translation, rotation, weight). When `joint2Count` is 0 the solver reads all nodes from one cursor at +0x80, which gives the same values because the groups are stored one after the other. In every record the number of values is exactly `9 × (locatorCount + joint2Count + joint3Count + skipCount) + 7 × dynamicsCount + 15 × extraCount`, the node groups follow each other from +0x80 at the offsets in the header, and the extra values start at `extraOffset`. The locator count is 30 in 10,642 records, the size of an ordinary character skeleton, and 3 in 3,013 (props). No reader of the 15 extra values was found in the event code.

### Set records (EMAP)

A set record places one map model and the nodes of its sub-pack. `xenoActorEventUpdateSlots` reads 9 values from +0x60 (position, rotation, scale of the actor) and `xenoActorSubPackApplyPlacements` reads 9 more for each node. Checked on 6,521 records.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | char[4] | tag | `EMAP` |
| +0x0C | 4 | s32 | actorIndex | Always a `mdl/map` model |
| +0x10 | 4 | u32 | variableSize | |
| +0x14 | 4 | u32 | placementCount | 0 in 1,529 records, up to 120 |
| +0x18 | 4 | s32 | placementOffset | Values of the node placements |
| +0x1C | 4 | u32 | extraFlag | 0 in every record |
| +0x20 | 4 | s32 | extraOffset | 15 extra values when +0x1C is not 0 |
| +0x60 | | values | | 9 values, then 9 per placement |

### Effect records (EEFF)

An effect record drives one effect group. `xenoActorEventSpawnEffects` in `src/main/XenoActorEvent_Effect.c` reads 15 values from +0x60. The group number is at +0x20 and the part number at +0x24, so (120, 48) names the effect `ee120_048`. The actor index at +0x18 is −1 in 12,479 of 14,885 records. All 14,885 records hold exactly 15 values.

### Other records

The camera record (`ECAM`) has 7 values: position, rotation and field of view (`xenoActorEventApplyCamera`). The render global record (`ERGL`) has 36 values, of which the player uses 7. The screen-filter record (`EPEF`) has 1 to 5 entries (2 in 3,304 records), and its entry kinds are 0x30 (5,789 entries), 0x2A (3,476), 0x29 (1,123), 0x2F (475), 0x2D (369) and 0x2B (311). Kinds 0x2C and 0x2E do not occur. A light record (`ELGT`) has 0 to 5 light sub-elements, 1 in 2,918 records. These records are described on the [cutscenes page](../scripting/cutscenes.md).

A collision record (`ECOL`, 0x150 bytes plus its values) places obstacles for the hair and cloth of the event characters. `xevApplyCollision` in `src/main/XenoActorEvent.c` hands every collision record of the current cluster to `tiGlobalCollBuildTables` in `src/main/TiGlobalColl.c`, which fills the global collision tables that `tiGlobalCollSolveBody` tests every dynamics body against. The record holds an entry count at +0x0C, up to 32 entry kinds from +0x10 and the matching value offsets, counted from the start of the record, from +0x90. The size of the values is at +0x110.

| Kind | Shape | Values | Reader |
| --- | --- | --- | --- |
| 54 | Sphere | 4: radius, then the centre x, y, z | `tiGlobalCollSampleSphere` |
| 55 | Plane | 6: translation, then the rotations X, Y, Z of the plane's matrix | `tiGlobalCollSamplePlane` |
| 56 | Cylinder | 9: scale x, scale z, a blend value, translation, rotations X, Y, Z. The y scale is fixed at 1 | `tiTransformCellBuild` |

All 15 records of the disc hold one entry each, and their values are all constants: 7 spheres in `s080600.xev` (32 bytes of values), 3 planes in `s021900.xev` (48 bytes) and 5 cylinders in `s040110.xev` and `s080820.xev` (72 bytes).

### Example: s020350.xev

`evt\s020350.xev` on disc 1 is a 10-second scene of 67,584 bytes.

| Field | Value |
| --- | --- |
| version | 1.5 |
| clusterCount | 10 |
| frameCount | 300 |
| clusterBytes | 0xF000 |
| elementCount | 10 |
| cutCount, cutFrames | 1, (0) |

Its element list is `CM_camera`, `PS2LightGroup`, `PS2RenderGlobal`, `PS2PostEffect`, `PS2WindGroup`, `PS2CollisionGroup`, `mdl/obj/E3obj016`, `mdl/obj/E3obj017`, `mdl/obj/E3obj018` and `mdl/map/ev/E3_EVE07`, each with count 1. The three objects are actors 0 to 2 and the map is actor 3.

The first cluster at 0x1800 covers frames 1 to 30 with `dataSize` 0x1750, so the whole cluster is 0x1800 bytes. Its pairs are camera (1, 0xB0), characters (3, 0x8AC), lights (1, 0x2D8), sets (1, 0x1060), render globals (1, 0x5D8) and screen filters (1, 0x758). The first `ECHR` at cluster offset 0x8AC has `locatorCount` 3, `variableSize` 0x238, actor index 0, `extraOffset` 0x240 and `extraCount` 1. Its first value is a table of 30 floats starting at 1.578 and falling by about 0.004 per frame, the slow move of a prop. Its 15 extra values are all constants.

## Event resource packs (.xep)

### Purpose

The pack `evt\NAME.xep` holds every file the scene `NAME.xev` needs: the models, textures, skeletons and node files of its characters and sets, and the data of its effects. The game reads and unpacks the pack before the scene starts, in `xevResourceStreamLoad` in `src/main/XenoActorEvent_ReadItem.c`. The unpacker is `xevResourceLzssUnpack` in the same file, and `xevResourceIndexResolve` walks the records and registers the actors and effects. The [cutscenes page](../scripting/cutscenes.md) describes the loading steps and the costume swap of kind 2 records.

72 packs exist: 43 in group 10 and 29 in group 20. 71 belong to an `.xev` of the same name. `evt\s000300.xep` has no `.xev` on either disc.

### Container

The pack is an `Xc` file of version 0x0301 (lz16 packing) with a 16-byte header and no section names. Checked on 72 files.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 2 | char[2] | magic | `Xc` |
| +0x02 | 2 | u16 | version | 0x0301 |
| +0x04 | 4 | u32 | unpackedSize | Size of the unpacked payload, equal in all 72 |
| +0x08 | 4 | u32 | storedSize | File size minus 16 in all 72 |
| +0x0C | 4 | u32 | count | 1 |
| +0x10 | | | payload | The packed payload |

Unpacked, the payloads are 716,128 to 16,635,840 bytes, 553 MB for all 72. The packed files total 296 MB. 9 payloads are larger than the 12 MB block the loader asks for first, so the loader asks again for a larger block.

### Records

The unpacked payload starts with a count and records of 0x14 bytes. The count equals the `elementCount` of the `.xev` in all 71 pairs, which the loader asserts with `"アイテム数が一致しません"` ("the item count does not match"), and record n belongs to element n.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | s32 | kind | 1 set model, 2 character or object, 3 effect, 4 nothing |
| +0x04 | 4 | s32 | link0 | Offset of the `pxy` model, or of the effect data for kind 3 |
| +0x08 | 4 | s32 | link1 | Offset of the `txy` textures |
| +0x0C | 4 | s32 | link2 | Offset of the `XHR ` hierarchy |
| +0x10 | 4 | s32 | link3 | Offset of the `EPF ` node file |

The offsets count from the start of the payload, and 0 means no link. The first resource starts at the first multiple of 128 after the record table, and the resources follow in record order. Checked on 1,857 records:

| Kind | Records | Links present | Elements |
| --- | --- | --- | --- |
| 1 | 114 | `pxy`, `txy` | `mdl/map/...` |
| 2 | 749 | `pxy`, `txy`, `XHR ` in all, `EPF ` in 401 | `mdl/chr`, `mdl/obj`, `mdl/rob`, `mdl/ene`, `mdl/wpn` |
| 3 | 562 | effect data only | effect names |
| 4 | 432 | none | `CM_camera` and the `PS2...` groups |

No record has kind 0, which the loader would refuse. All 749 hierarchies parse as described in [Hierarchies](#hierarchies-xhr) and end exactly where the next resource begins.

```mermaid
flowchart LR
    XEV["s020350.xev<br/>element list, 10 entries"] -->|"element n"| REC["s020350.xep record n<br/>kind + 4 links"]
    REC -->|kind 4| NONE["CM_camera, PS2 groups<br/>no data"]
    REC -->|kind 2| OBJ["pxy, txy, XHR<br/>E3obj016..018"]
    REC -->|kind 1| MAP["pxy, txy<br/>E3_EVE07"]
    OBJ --> ACT["actors 0, 1, 2"]
    MAP --> ACT3["actor 3"]
```

### Example: s020350.xep

The unpacked payload of `evt\s020350.xep` is 2,716,528 bytes with 10 records.

| Record | Element | Kind | Links |
| --- | --- | --- | --- |
| 0 to 5 | `CM_camera` and the five `PS2` groups | 4 | none |
| 6 | `mdl/obj/E3obj016` | 2 | `pxy` at 256, `txy` at 168,864, `XHR ` at 236,688 |
| 7 | `mdl/obj/E3obj017` | 2 | 237,056, 326,192, 395,168 |
| 8 | `mdl/obj/E3obj018` | 2 | 395,536, 484,944, 541,536 |
| 9 | `mdl/map/ev/E3_EVE07` | 1 | `pxy` at 541,904, `txy` at 1,870,752 |

The record table ends at 204, so the first model starts at 256.

## Baked animation outside events (XST)

The engine can also read baked values from a separate file tagged `XST `. No such file exists on either disc, and no file contains the tag. The readers stay in the code: `tiMRPackageSelectXstElement` and `tiMotionSolvePoseRecord` for character poses (`src/main/TiMRPackage.c`, `src/main/TiMotionSolver.c`), `tiCameraReadXstTrack` for a camera track (`src/main/TiCameraSolver.c`), `XenoActorApplyClusterEntry` for object placements (`src/main/xenoActor.c`) and the light functions of `src/main/xenoActorLight.c`. `src/main/XstAnimTest.c` loads `.xst` files from `host0:/home/xeno/work/iwase/xst_test/`.

The code shows the layout. An XST file has a header of 0x40 bytes with `XST ` at +0x00, the cluster count at +0x08 and a frame range at +0x0C and +0x10, which `tiMRPackageSetXstHeader` copies into the range of the body clock. The clusters start at +0x40. A cluster has the `CLST` header of the event streams, with the start and end frames at +0x04 and +0x08 and the data size at +0x0C, and the next cluster follows `dataSize + 0xB0` bytes later. `tiMRPackageSelectXstElement` requires the character count at +0x18 of the cluster to be 1 (`"*** Xst has illegal character %d\n"`) and takes the character record from the offset at +0x1C, which must point at an `ECHR` record. `tiCameraReadXstTrack` uses the pair at +0x10 and +0x14, the `ECAM` list of the event streams, through the constant `TI_CAMERA_TAG_ECAM`. The offsets of an XST cluster count from the start of the XST header, while those of an event cluster count from the start of the cluster.

The element records are the same as in the event streams. The baked animation of the game therefore ships only inside the `.xev` clusters.

## How the game uses the data

### A character in the field or in battle

The field and battle code load a `.chr` and a `.sme` of the same name. `XenoActorRebuildBuffers` in `src/main/xenoActor.c` binds the hierarchy (resource slot 2), allocates the local, global and blend matrix arrays from `transformCount`, binds motion pack 0 (slot 4) and the face pack (slot 9), and selects motion 0. Each frame `tiMRPackageAdvanceFrame` in `src/main/TiMRPackage.c` advances the body and face clocks, evaluates the curves of the current entries with `tiMotionSolveLocalMatrices` and `tiMotionSolveFaceNodes`, chains the global matrices, runs the hair and cloth physics over the dynamics nodes and applies the foot correction. The animation library is described on the [animation page](../libraries/animation.md) and the actor on the [actors page](../libraries/actors.md).

```mermaid
sequenceDiagram
    participant G as field or battle code
    participant A as actor (xenoActor.c)
    participant P as TiMRPackage
    participant S as solver
    G->>A: load .chr (pxy, txy, xhr, epf) and .sme (xap)
    A->>P: XenoActorRebuildBuffers: hierarchy, pack 0, face pack
    A->>P: XenoActorSetMode(n): entry n of pack 0
    loop every frame
        A->>P: tiMRPackageAdvanceFrame
        P->>S: body curves of the XAC entry
        P->>S: face curves of the FAC entry
        S->>S: global chain, dynamics, foot correction
        A->>A: key tables: joint attach, reset flags
    end
```

The foot correction only runs when the hierarchy has its two foot records and the entry has its two foot curves. 393 of the 1,018 container and loose hierarchies have foot records, all of them characters and monsters except 4 objects, and 2,431 of the 5,005 body entries have foot curves.

```mermaid
flowchart TD
    A{"hierarchy footCount != 0<br/>and entry footCurveCount == 2?"} -->|no| Z["no correction"]
    A -->|yes| B["read 2 foot blocks<br/>xacReadJointValueAndStart"]
    B --> C["curve 0 per foot<br/>to package +0x114 / +0x124"]
    B --> D["restHeight of foot record<br/>minus curve 1<br/>to +0x11C / +0x12C"]
    C --> E["tiMotionApplyCopyHeight<br/>compare with global matrices 5 and 9"]
    D --> E
    E --> F["shift the skeleton height"]
```

### A cutscene

The event player opens `evt\NAME.xev`, derives `evt\NAME.xep` by replacing the last letter of the path with `p`, unpacks the pack and registers one actor per instance of each model resource. During play it reads the clusters through the ring and, every frame, applies the camera, the lights, the set placements, the character poses, the effects and the screen filters of the current cluster. A character linked to an `ECHR` record takes its pose from the record instead of from its motion pack. Its hierarchy still comes from the pack and must match the record group by group: `tiMotionSolvePoseRecord` puts a node group in its rest pose when its count differs from the hierarchy.

```mermaid
sequenceDiagram
    participant V as event player
    participant D as disc
    participant R as ring buffers
    participant A as actors
    V->>D: evt\NAME.xep (Xc lz16)
    V->>V: xevResourceLzssUnpack, xevResourceIndexResolve
    V->>A: one actor per model instance
    V->>D: header, first 0x1800 bytes of NAME.xev
    loop every cluster
        D->>R: CLST cluster, dataSize + 0xB0 bytes
        loop every frame of the cluster
            R->>A: ECAM, ELGT, ERGL, EPEF
            R->>A: EMAP placements, ECHR poses, EEFF effects
        end
    end
```

## Statistics

### Hierarchies by directory

Counted on the 1,018 container and loose hierarchies. The 749 hierarchies of the `.xep` packs are copies of these models.

| Directory | Hierarchies | Size (min, median, max) | Nodes (min, median, max) | 13 face joints | 26 face joints | With dynamics | With foot records |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `mdl\chr\pc` | 95 | 3,408, 12,928, 34,016 | 35, 81, 207 | 46 | 42 | 82 | 95 |
| `mdl\chr\npc` | 92 | 4,544, 8,624, 20,624 | 43, 59, 133 | 67 | 21 | 62 | 92 |
| `mdl\chr\cit` | 91 | 560, 3,088, 5,872 | 5, 30, 44 | 0 | 0 | 10 | 79 |
| `mdl\chr\cfn` | 73 | 3,088, 4,544, 7,536 | 30, 43, 59 | 60 | 0 | 14 | 73 |
| `mdl\ene` | 149 | 560, 3,920, 28,096 | 5, 39, 169 | 30 | 2 | 13 | 50 |
| `mdl\rob\pcr` | 12 | 3,792, 5,424, 6,288 | 40, 57, 64 | 0 | 0 | 2 | 0 |
| `mdl\rob\npr` | 29 | 2,000, 5,648, 15,248 | 20, 58, 158 | 0 | 0 | 0 | 0 |
| `mdl\obj` | 339 | 272, 368, 7,472 | 2, 3, 77 | 0 | 0 | 2 | 4 |
| `mdl\wpn` | 133 | 368, 368, 1,232 | 3, 3, 12 | 0 | 0 | 0 | 0 |
| `mdl\etc` | 4 | 4,016 | 41 | 0 | 0 | 0 | 0 |
| `mdl\pac\items.chp` | 1 | 464 | 4 | 0 | 0 | 0 | 0 |

The largest skeleton is `mdl\chr\pc\C3kosmosH03.chr` with 207 nodes: 30 body joints, 61 joint2 nodes, 26 face joints, 54 dynamics nodes and 4 statics. The E.S. and robot models of `mdl\rob` have no foot records and no face joints.

### Motion entries by directory

| Directory | Packs | Entries | Empty | Versions (1.4, 1.6, 1.7) | Frames (sum, longest) | Bytes |
| --- | --- | --- | --- | --- | --- | --- |
| `pac\cf\` | 363 | 1,984 | 64 | 51, 766, 1,103 | 130,727, 1,200 | 18,715,928 |
| `pac\bat\` | 200 | 4,265 | 1,911 | 181, 1,185, 988 | 129,341, 605 | 31,558,176 |
| `mg1\com\Motion\` | 20 | 60 | 0 | 0, 15, 45 | 2,771, 85 | 478,544 |
| `mdl\wpn\` | 82 | 2,158 | 1,516 | 28, 265, 349 | 40,017, 265 | 398,408 |
| `jpg\` (`.xap` and `.fap`) | 48 | 48 | 0 | 20, 0, 28 | 8,725, 599 | 351,908 |
| `mot\face_all.fap` | 1 | 14 | 0 | 14, 0, 0 | 1,246, 119 | 29,612 |
| `mnu\obj288.xap` | 1 | 1 | 0 | 0, 0, 1 | 1,080, 1,080 | 4,024 |

The frames column adds `rangeMax − rangeMin` over the entries with data. The `jpg` row counts 28 `XAC ` entries of version 1.7 and 20 `FAC ` entries of version 1.4.

### Event streams

| Measure | Value |
| --- | --- |
| Files | 71 (42 on disc 1, 29 on disc 2) |
| Total size | 201,635,840 bytes |
| Size (min, median, max) | 47,104, 1,642,496, 16,904,192 |
| Frames (min, median, max) | 225, 1,552, 13,857 |
| Total frames | 172,665, about 96 minutes at 30 frames per second |
| Clusters | 5,991 |
| Elements per file | 8 to 60 |
| Cuts per file | 1 to 83, 1,203 in total |
| Longest scene | `s094010.xev`, 13,857 frames in 482 clusters, 16.9 MB |

## Unknowns

The meaning of the fields below is not known. The fields of the hierarchies that the game never reads are marked as unused in the tables above.

| Format | Field | Observed values |
| --- | --- | --- |
| XEV | cluster pair +0x28 | Count 0 in every cluster. No list walker of the event player exists for it |
| XEV | element +0x04 and +0x08 | 0 in every `ECAM`, `ECHR` and `ELGT` record. In the `EEFF`, `EMAP`, `ERGL`, `EPEF` and `ECOL` records they hold a frame range as long as the cluster (`+0x08 − +0x04 = endFrame − startFrame` in every record). It equals `startFrame − 1` to `endFrame − 1` in 7,173 of 14,885 effect records and 2,704 of 6,521 set records, and is shifted by a constant in the others |
| XEV | ECHR +0x2C, +0x30, +0x34 and the 15 extra values | +0x34 is 1 in every record. `tiMotionSolvePoseRecord` does not read them, and no other reader of 15 values from a character record exists |
| XEP | the 3 kind 1 records of `s000300.xep` | The pack has no `.xev` on either disc, so the player never opens it |

## Source files

| File | What it reads |
| --- | --- |
| `src/main/TiMRPackage.c` | Binding of the hierarchy, the motion and face packs and their entries, the version asserts, the frame advance, the selection of an XST character element |
| `include/main/TiMRPackage.h` | `TiHrcData`, `TiHrcJoint`, `TiHrcLocator`, `TiHrcDynamics`, `OffsetTable` |
| `src/main/TiMotionSolver.c` | Local and face solvers, `tiMotionFindJointRecord`, `tiMotionFindParentScale`, the foot correction `tiMotionApplyCopyHeight`, `tiMotionReadAnimatedValues` for baked values, `tiMotionSolvePoseRecord` for `ECHR` records |
| `src/main/TiXacAnimCurve.c`, `include/main/TiXacAnimCurve.h` | Key layouts, `xacEvalCurve`, the transform readers, `xacReadJointValueAndStart`, `xacFindCurveKey`, `TiHrcSkip` |
| `src/main/xac_eval.c` | `xacBuildCubicSegment` |
| `src/main/ti_dynamics_node.c` | The dynamics step and the link table (`TiLinkCell`, `TiDynamicsLink`) |
| `src/main/TiDynamicsColl.c`, `include/main/TiDynamicsColl.h` | Sphere, plane and capsule records, `TiCollEntry` |
| `src/main/xenoActor.c`, `include/main/xenoActor.h` | `XenoActorRebuildBuffers`, `XenoActorSetMode`, `XenoActorAttachChildToJoint` (static nodes), `XenoActorUpdateJointAttach` and `XenoActorUpdateResetKeyHits` (key tables), `XenoActorApplyClusterEntry`, `XenoHrc` |
| `src/main/XenoActorEvent.c` | `.xev` header and clusters, the camera, light, set, character and screen-filter steps, `xenoActorSubPackApplyPlacements` |
| `src/main/eventClusterRecords.c` | The record walkers of the cluster lists |
| `src/main/XenoActorEvent_Effect.c` | `EEFF` records, `xenoActorEventTableGetEntry`, `xenoActorEventSpawnEffects` |
| `src/main/XenoActorEvent_ReadItem.c` | `.xep` loading, `xevResourceLzssUnpack`, `xevResourceIndexResolve`, `xevResourceAt` |
| `src/main/TiCameraSolver.c` | `tiCameraReadXstTrack` |
| `src/main/xenoActorLight.c` | `ELGT` sub-elements and the XST light path |
| `src/main/XstAnimTest.c`, `src/main/MotionViewer.c` | Developer viewers that load `.xst`, `.xhr` and `.xap` files from a host machine |
