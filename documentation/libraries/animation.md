# Animation: the Ti library and XAC curves

Every character, E.S. and animated object of Xenosaga Episode III is moved by one library, the `Ti` animation library. Its assert texts name its original files (`"TiMRPackage.euc.c"`, `"TiMotionSolver.euc.c"`, `"TiXacAnimCurve.euc.c"`, `"TiMtnBlend.euc.c"`, `"TiPartsAnim.euc.c"`, `"TiDynamicsColl.euc.c"`, `"TiGlobalColl.euc.c"`, `"TiWindBase.euc.c"`, `"TiWindAnim.euc.c"`, `"TiCameraSolver.euc.c"`, `"TiDrawJoint.euc.c"`, `"TiDrawCollision.euc.c"`, `"TiWater.euc.c"` and `"TiWatSim.euc.c"`). The library takes a skeleton (the hierarchy, an `.xhr` file), animation curves (XAC motion data) and, new in this episode, baked animation streams (XST files), and turns them every frame into one 4x4 matrix per bone. The model renderer then skins the mesh with those matrices.

On top of the skeleton animation the library runs a small physics model for hair, cloth and other loose parts. Those "dynamics" bones swing under gravity, follow their parent bone, collide with spheres, planes and capsules on the body and with shapes placed in the scene, and are pushed by wind sources. The same library also animates the parts of map models (parts animation), plays camera tracks, simulates small water surfaces with a height-field wave equation, and draws debug views of bones and collision shapes.

The library is driven by the actor layer. Each actor of [XenoActor](actors.md) owns one motion package, chooses motions on it, advances its clocks once per frame and asks it to rebuild the bone matrices. Game code almost never calls the library directly.

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/main/TiXacAnimCurve.c` | XAC key reading, curve evaluation (cubic and linear segments), the transform readers that turn a curve stream into translation, rotation and scale, the fixed-count readers for wind, collision and parts data, and the visibility key search. |
| `src/main/xac_eval.c` | The cubic segment helpers: building a cubic from two keys and their tangent angles, evaluating it, and the linear segment. |
| `src/main/TiMRPackage.c` | The motion package (`TiMRPackage`): initialization, binding of hierarchy, motion entries, matrices and parts data, the two motion clocks, entry selection, binding of the dynamics bodies, the XST element search and the per-frame update `tiMRPackageAdvanceFrame`. |
| `src/main/TiMotionSolver.c` | The solver: local matrices, face (skip) nodes, the global chain, dynamics chaining, the copy-height foot correction, aim control, visibility, the XST pose reader and the value-stream reader `tiMotionReadAnimatedValues`. |
| `src/main/TiMtnBlend.c` | Motion blending: the swaps that freeze the current pose into the blend buffer and the blends of local and global matrices with slerp. |
| `src/main/TiPartsAnim.c` | Parts animation of model sub-parts (PAM data), the per-part states, and the `Xrg` vector and quaternion helpers. |
| `src/main/ti_dynamics_node.c` | One step of a dynamics body: pull to the rest pose, wind, gravity, integration, rotation limits, length constraint and the rotation written back into the bone. Also the link solver between bodies. |
| `src/main/TiDynamicsColl.c` | Body collision shapes (spheres, planes, capsules) attached to bones, the shape transforms, the per-node collision pass, the collision handle and the height floor. |
| `src/main/TiGlobalColl.c` | Scene collision: spheres, planes and cylinders built from event data into a static table, the push-out functions, and the node-table lookups `tiMRPackageGetNodeMatrix` and `tiMRPackageGetNodePoint`. |
| `src/main/TiWindBase.c` | Four directional and four point wind sources, their setters, oscillation and the push they give to a dynamics body. |
| `src/main/TiWindAnim.c` | Wind sources read from animated set data (event scenes). |
| `src/main/TiCameraSolver.c` | Camera records and XST camera tracks (pose and field of view), the field-of-view formula. |
| `src/main/TiDrawJoint.c` | Debug drawing of the skeleton: a small mesh per bone and coordinate axes. |
| `src/main/TiDrawCollision.c` | Debug drawing of a collision ring that faces the camera. |
| `src/main/TiWater.c` | Water objects of models: registration of water tables, drawing setup with GS registers and VU1 programs, the debug parameter panel and the water test scene. |
| `src/main/TiWatSim.c` | The water height-field simulation helpers: rain, disturbances, random initial heights, normals and the source positions. |
| `src/main/ti_wat_sim_update.c` | The wave step of a water table (`tiWatSimAdvance`, `tiWatSimUpdate`). |
| `src/main/battleCameraFraming.c` | Battle camera framing around the combatants, part of the battle camera (see [Battle camera framing](#battle-camera-framing-battlecameraframingc)). |
| `include/main/TiMRPackage.h` | The package, motion state, hierarchy, entry and solver body types. |
| `include/main/TiXacAnimCurve.h` | Key and curve types and the reader prototypes. |
| `include/main/TiMotionSolver.h` | One solver prototype. |
| `include/main/TiDynamicsColl.h` | Body collision shape types. |
| `include/main/TiGlobalColl.h` | Scene collision set and table types. |
| `include/main/TiWatSim.h` | Water table and water item types. |

## From motion data to a drawn model

An animated character on screen is the end of a short chain. The actor holds the resources of the character: the model pack (`.pxy`), the hierarchy (`.xhr`), up to four motion tables (`.xap`), a face table, a node table and sometimes an XST file. When the actor is built, `src/main/xenoActor.c` allocates three matrix buffers from RG heap 5, each with one 64-byte matrix per hierarchy transform (`numTransform << 6` bytes), plus one 64-byte solver body per dynamics node. It then binds all of them to the package of the actor with the `tiMRPackageSet*` functions and `tiMRPackageBindDynamics`.

Each frame the actor first writes the play positions of its two motion states into the package (`tiMRStateSetPosition`), and `XenoActorApplyRequestedMode` calls `tiMRPackageAdvanceFrame`. That function reads the curves at the current positions and builds the local matrix of every bone, chains them into global matrices, blends them with a frozen pose when a blend is running, runs the dynamics simulation and lifts the skeleton so that the feet stay on the ground. After the update, the actor calls `xrgPartsAdvance` for model parts, and then advances the clocks (`tiMRPackageAdvanceAnim` and `tiMRPackageAdvanceFaceAnim` or their unwrapped variants) so that the next frame reads the next position.

When the actor is drawn, `XenoActorDrawMotion` multiplies the global matrix of each bone by the inverse bind matrix stored in the model pack (`xglMatrixMul(packet + i, jointMatrices + i + 2, srcMatrices + i)`) and hands the result to the model renderer with `pxySetJointMatrices` and `pxySetMotionGlobalMatrices`. The first two matrices of the global array (the locator and the root joint) are not skinning matrices. The renderer side is described on [The PXY model renderer](pxy.md).

The diagram shows the whole flow of one frame for one actor.

```mermaid
flowchart TD
    A["XenoActorUpdateTree<br/>(xenoActor.c)"] --> B["tiMRStateSetPosition<br/>state A and state B"]
    B --> C["XenoActorApplyRequestedMode"]
    C --> D["tiMRPackageAdvanceFrame"]
    D --> E["tiMRPackageSelectXstElement"]
    E -->|XST element found| F["tiMotionSolvePoseRecord"]
    E -->|no XST| G["tiMotionSolveLocalMatrices<br/>tiMotionSolveFaceNodes"]
    G --> H["tiMtnBlendUpdateLocal"]
    F --> I["tiMotionSolveGlobalMatrices"]
    H --> I
    I --> J["tiMtnBlendUpdateGlobal"]
    J --> K["dynamics: pull, wind, gravity,<br/>limits, collision, links"]
    K --> L["tiMotionApplyCopyHeight"]
    C --> M["xrgPartsAdvance<br/>(model parts)"]
    L --> N["tiMRPackageAdvanceAnim<br/>tiMRPackageAdvanceFaceAnim"]
    N --> O["XenoActorDrawMotion<br/>global x inverse bind"]
    O --> P["pxySetJointMatrices"]
```

## The hierarchy data

The hierarchy is the skeleton of a model. It is loaded from an `.xhr` file, bound with `tiMRPackageSetHrcData` and read through the type `TiHrcData` of `include/main/TiMRPackage.h`. The package checks its version every frame: the assert `"pMRPackage->pHrcData->fileVersion >= CURRENT_XHR_VERSION && \"illegal xhr version\""` fires when the version word at +4 is below 2.3.

A hierarchy describes a number of transforms (`transformCount` at +0xC). Each transform gets one slot in each of the local, global and blend matrix arrays. The transforms are grouped by kind, and every group has a count and an offset to its records. The solver walks the groups in a fixed order, so the position of a group in the matrix arrays follows from the counts before it.

### Node groups

| Order | Group | Record | Size | Role |
| --- | --- | --- | --- | --- |
| 1 | locator | `TiHrcLocator` | 0x40 | The root placement of the model. Matrix slot 0. |
| 2 | joints | `TiHrcJoint` | 0x60 | The body skeleton, animated by the body motion. |
| 3 | joint2 | `TiHrcJoint` | 0x60 | A second joint group, animated from its own stream. |
| 4 | joint3 | `TiHrcJoint` | 0x60 | A third joint group with its own stream. |
| 5 | skip (face) nodes | `TiHrcSkip` | 0x70 | Nodes with angle limits, animated by the face motion. |
| 6 | dynamics nodes | `TiHrcDynamics` | 0xD0 plus 16 bytes per collision shape | Hair and cloth bones driven by physics. |
| 7 | statics | `TiHrcStatic` | 0x40 | Fixed extra transforms, chained after the dynamics. |

The first joint record lies directly behind the locator: the solver treats node 0 as the locator at +0x70 and nodes 1 to `jointCount` − 1 as joint records of 0x60 bytes starting at +0xB0 (the address of a second locator slot). The header also declares a locator array of two entries and a joint array at +0x110, and two functions (`tiMotionFindParentScale` and `tiMotionFindJointRecord`, which the dynamics chain calls) index joints from +0x110 and test flag 0x8 of the hierarchy flags ("one locator"). Since `joints[n − 2]` from +0x110 is the same address as node n counted from +0xB0, both readings give the same record for node 2 and every later node. They differ only for node 1, as described in [Open points of the hierarchy](#open-points-of-the-hierarchy).

### The hierarchy header

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x04 | float | `version` | File version, at least 2.3. |
| +0x0C | u32 | `transformCount` | Number of matrix slots (the actor allocates `transformCount × 64` bytes per array). |
| +0x10 to +0x24 | u32 | group counts | Joints, joint2, joint3, skip, dynamics and statics. |
| +0x28 to +0x38 | u32 | group offsets | Byte offsets of joint2, joint3, skip, dynamics and statics from the start of the file. The first joint group has no offset field because it sits at a fixed place behind the locator. |
| +0x3C, +0x40, +0x44 | u32 | shape counts | Counts of collision spheres, matrices (planes) and capsules of the whole body. |
| +0x48 | u32 | `linkCellCount` | Number of link cells between dynamics nodes. |
| +0x4C to +0x58 | u32 | shape and link offsets | Offsets of the shape and link tables. |
| +0x5C | u32 | `flags` | Bit 0x8 marks a hierarchy with one locator for `tiMotionFindJointRecord`. Bit 0x4 enables the eye focus from the first face joint. In the files of the discs the word is 0, 4, 33 or 37, or leftover bytes of the export tool. Bit 0x8 is set only in 25 words of leftover bytes. |
| +0x60 | u32 | `curveCount` | Number of foot records, 0 or 2 in the files of the discs. A foot record is 0x40 bytes and feeds the copy-height foot correction. |
| +0x64 | u32 | `curveOffset` | Offset of the foot records. |
| +0x70 | `TiHrcLocator` | `locators` | The locator record. |
| +0xB0 | `TiHrcJoint[]` | joints | The joint records as the solver reads them. |

### Node records

A joint record holds the rest pose of a bone. The animation curves give values for the animated channels, and every channel that is not animated falls back to the default of the record.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | s32 | `parent` | Index of the parent transform. |
| +0x04 | float[3] | `translationDefault` | Rest translation from the parent. It is also the bone direction used by the debug drawing. |
| +0x10 | float[3] | `orient` | Fixed orientation applied before the animated rotation (Z, then Y, then X). |
| +0x1C | float[3] | `rotationDefault` | Rest rotation. |
| +0x28 | float[3] | `scaleDefault` | Rest scale. |
| +0x34 | float[3] | `scale` | Stored scale, read by children that compensate the parent scale. |
| +0x40 | float | `rotationScale` | A factor that the solver of this episode does not read. |
| +0x44 | u32 | `flags` | Bit 0x2 makes the node undo the scale of its parent. |

A locator record (0x40 bytes) has the same parent, translation, rotation and scale fields in a shorter form, with its flags at +0x34. A skip record (0x70 bytes) adds limits: `limitFlags` at +4, flags at +8, the defaults from +0xC, and six limit values at +0x4C (lower and upper angle for X, Y and Z). A static record (0x40 bytes) is a plain `TiMotionTransform`: parent, translation, rotation and scale. The dynamics record is the largest and is described in [What a dynamics node is](#what-a-dynamics-node-is).

The order of the matrix slots is the order of the groups. The following diagram shows how the slots of one matrix array are laid out for a hierarchy with `J` joints, `J2` and `J3` extra joints, `S` skip nodes, `D` dynamics nodes and `T` statics.

```
matrix slot   0        1 .. J-1        J .. J+J2-1     ..+J3        ..+S         ..+D          ..+T
            +--------+---------------+---------------+------------+------------+-------------+--------+
            |locator | joints        | joint2        | joint3     | skip/face  | dynamics    | statics|
            +--------+---------------+---------------+------------+------------+-------------+--------+
              64 bytes each, in pLocalMat, pGlobalMat and pBlendMat
```

### Open points of the hierarchy

Two layouts are visible in the code. The local, global and drawing code read the joints as `&locators[1]`, so a file has exactly one locator in front of the joints. `tiMotionFindParentScale` and `tiMotionFindJointRecord` read `joints[n − 2]` from +0x110, which is the same record for every node from 2 on, but they count node 1 as a second locator unless hierarchy flag 0x8 is set. All 1,767 hierarchies of the discs have exactly one locator and their joints at +0xB0. No clean flags word has bit 0x8. The bit is set only in 25 hierarchies whose flags word holds leftover bytes of the export tool (see [Hierarchy flags](../formats/skeletons-and-motion.md#hierarchy-flags)), and for those the functions read node 1 as the joint it is. For every other hierarchy both functions treat node 1 as a locator, with these effects:

- `tiMotionFindParentScale(1)` returns the `scale` field of the second locator. That field lies at +0xB0 + 0x28, which is the `scaleDefault` of joint 1. A child of node 1 that undoes the scale of its parent (bit 0x2 of its flags, which the motion stream sets, see [Motion data](#motion-data)) therefore undoes the rest scale of node 1 and not its animated scale. The two only differ when a motion animates the scale of node 1. Node 1 is the parent of 1,782 joints and 2 joint2 nodes in the hierarchies of the discs. In the ordinary 30-joint character skeleton node 1 is the hip root, and the pelvis (node 2) and the lower spine (node 11) hang on it.
- `tiMotionFindJointRecord(1)` returns no record. The function is only called for the parent of a dynamics node, and no dynamics node on the discs has node 1 as its parent, so this case never happens.

The byte layout of the hierarchy and the counts are on [Skeletons and motion](../formats/skeletons-and-motion.md).

## Motion data

### Motion tables and entries

Motions are stored in offset tables. An `OffsetTable` has its entry count at +8 and a table of byte offsets at +0xC, each offset counted from the start of the table. The actor keeps up to four body motion tables in its resource slots `XAct_Rsrc_XAP` to `XAct_Rsrc_XAP + 3` (the `.xap` files) and one face table. Selecting motion slot `n` of a table means taking entry `n` of the offset table and binding it to the package.

An entry (`TiOffsetEntry`) is one motion. Its header gives the file version and the frame range, and a block of counts and offsets at +0x10 locates the curve streams of each node group.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x04 | float | `version` | Entry version. The package asserts a version of at least 1.2 (`"illegal xac version"` for the body entry, `"illegal fac version"` for the face entry). The solver only reads entries of version 1.4 or later. |
| +0x08 | float | `rangeMin` | First frame of the motion. |
| +0x0C | float | `rangeMax` | Last frame of the motion. An entry with `rangeMin > rangeMax` is treated as invalid. |
| +0x10 | u32 | `jointCount` | Number of joint streams. |
| +0x14 | u32 | `joint2Count` | Number of joint2 streams. |
| +0x18 | u32 | `skipCount` | Number of face (skip) streams. |
| +0x1C | u32 | `dynamicsCount` | Number of dynamics streams. |
| +0x20 | u32 | `visibilityCount` | Number of visibility tables. |
| +0x24 | u32 | `joint3Count` | Number of joint3 streams. |
| +0x28 | u32 | curve count | Number of extra curves. Must be 2 for the copy-height correction. The header names this field `skipOffset`. |
| +0x2C | u32 | `flags` | Entry flags. In entries of version 1.6 and later they say which key tables follow at +0x4C: bit 1 joint attach, bit 2 and bit 4 two tables of reset keys. |
| +0x30 | u32 | `jointOffset` | Offset of the joint streams. |
| +0x34 | u32 | `joint2Offset` | Offset of the joint2 streams. |
| +0x38 | u32 | face offset | Offset of the face streams (an unnamed field in the header). |
| +0x3C | u32 | `dynamicsOffset` | Offset of the dynamics streams. |
| +0x40 | u32 | `visibilityOffset` | Offset of the visibility tables. |
| +0x44 | u32 | `joint3Offset` | Offset of the joint3 streams. |
| +0x48 | u32 | `curveOffset` | Offset of the two extra curves. |
| +0x4C | u32 | `keyTableOffset` | Offset of up to three key tables, in the order of the flag bits. Each is a count followed by pairs of a float frame and an integer value. |

The entry holds one stream per animated node. A stream starts with a small header that says which channels are animated, followed by one curve for each animated channel. The solver reads the streams one after the other with a cursor. When the number of streams in the entry is smaller than the number of nodes in the group, the cursor becomes null after the last stream and the remaining nodes take their rest pose.

### Curve streams and transform headers

A transform stream of a joint, locator or face node starts with a 4-byte header. The first halfword is a channel mask of nine bits, one per channel in the order translate X, Y, Z, rotate X, Y, Z, scale X, Y, Z (bits 0x1 to 0x100). The second halfword holds transform mode flags. Bit 0x1 of it sets bit 0x2 in the flags of the record that receives the values, which makes the node compensate the scale of its parent. The curves of the set channels follow the header directly.

| Reader | Header | What it writes |
| --- | --- | --- |
| `xacEvalTransJoint` | 4 bytes | Translation, rotation and scale of a joint. Missing channels come from the joint defaults. |
| `xacEvalTransLocator` | 4 bytes | The same for the locator. |
| `xacEvalTransFace` | 4 bytes | The same for a skip node. |
| `xacEvalTransDynamics` | 8 bytes | The same for a dynamics node, plus the weight stored at +4 of the header, written into the node. |
| `xacEvalTransDynamicsUnweighted` | 8 bytes | The same with a weight of 0. |
| `xacEvalTransform` | none | A bare transform with defaults 0 for translation and rotation and 1 for scale. |

A null cursor means that the motion has no stream for this node. The readers then return the rest pose, clear bit 0x2 of the record flags, and the dynamics variant sets the weight to 0.

### Keys

A curve is a list of keys. Every key starts with a 16-bit word whose low 12 bits give the key type, and two flag bits: 0x4000 marks the last key of the curve (END) and 0x8000 marks a key whose segment is linear (LINEAR). A signed halfword after it holds the frame number of the key (`origin`). The rest of the key depends on its type.

| Type | Size | Value | Tangents |
| --- | --- | --- | --- |
| 0 | 8 bytes | float at +4 | Both tangent angles are zero (a flat key). |
| 1 | 8 bytes | float at +4 | None. The segment after the key is always linear. |
| 2 | 12 bytes | float at +8 | One float angle at +4, used as in and out tangent. |
| 3 | 12 bytes | float at +8 | A halfword in-angle at +4 and a halfword out-angle at +6, each multiplied by 0.0001 (`gXacInTangentScale` and `gXacOutTangentScale`, stored as 9.99999975e-05). |
| 5 | 16 bytes | float at +0xC | In angle as a float at +4, out angle as a float at +8. |
| 6 | 8 bytes | signed halfword at +6 in 4.12 fixed point | One signed 4.12 angle at +4, used as in and out tangent. |

Type 6 is a compact key in fixed point: a value of 4096 means 1.0. Type 4 is refused with the assert text `"XacKeyType_Hermite"`, and any other type with `"IllegalCurveType"`. The tangent readers are `xacGetKeyOutTangentAngle` and `xacGetKeyInTangentAngle`, and the value reader is `xacGetKeyValue`.

The value of a type 6 key is read in two places, and the two do not agree. `xacGetKeyValue` divides the halfword by 4096. When `xacEvalCurve` reaches a type 6 key with the END flag and the frame lies at or past it, it returns the raw halfword as a float without the division. A curve ending on a type 6 key would therefore hold its last value 4096 times too large. The game data never gets there: the 780,482 curves of the discs use only the key types 0 to 3, and no key of type 5 or 6 exists.

### Evaluating a curve

`xacEvalCurve` takes the address of a cursor and a frame number. It returns the value of the curve at that frame and moves the cursor past the END key of the curve, so that the next call reads the next curve of the stream. The walk is always complete, even when the value was found early, because the cursor must land behind the curve.

1. A frame before the first key is clamped to the first key's frame.
2. The function walks the keys until it finds the pair whose frames enclose the frame. A frame past the last key gives the value of the last key.
3. The segment between the two keys is linear when the first key has the LINEAR flag and the type word of the next key is exactly 1, and always when the first key is of type 1. Otherwise the segment is a cubic.
4. A linear segment interpolates the two values by `(frame − origin) / 30` divided by `span / 30`. A span of zero frames is counted as one frame.
5. A cubic segment is built from the two keys (see below) and evaluated at `s = (frame − origin) / 30`.
6. The walk continues to the END key and stores the cursor behind it.

Times inside a segment are in seconds at 30 frames per second (`gXacFrameTimeScale`, 0.0333333351). A third constant, `gXacTangentThirdScale` (0.333333343), is defined but no reader uses it.

The cubic is built by `xacBuildCubicSegment` in `src/main/xac_eval.c`. The tangents are given as angles, not as slopes. For the start key at time `t0` with value `v0` and out-angle `a0`, the helper point is `(t0 + cos a0, v0 + sin a0)`. For the end key at `t1`, `v1` with in-angle `a1` it is `(t1 − cos a1, v1 − sin a1)`. The slope of each tangent is the rise of its helper segment over its run. A run of zero gives the slope 5729578.0, a very steep but finite value. With the span `h = t1 − t0`, the difference `d = v1 − v0` and the slopes `m0` and `m1`, the four coefficients are:

```
c0 = ((h·m0 + h·m1) − 2·d) / h³
c1 = (3·d − 2·h·m0 − h·m1) / h²
c2 = m0
c3 = v0
value(s) = ((c0·s + c1)·s + c2)·s + c3
```

This is the ordinary Hermite cubic written in power form. The following diagram shows the decisions of one evaluation.

```mermaid
flowchart TD
    A["xacEvalCurve(cursor, frame)"] --> B{"frame before<br/>first key?"}
    B -->|yes| C["clamp frame to<br/>first key origin"]
    B -->|no| D["walk keys"]
    C --> D
    D --> E{"pair of keys<br/>around frame?"}
    E -->|no, past the end| F["value of last key"]
    E -->|yes| G{"type 1, or LINEAR flag<br/>and next type word is 1?"}
    G -->|yes| H["linear: lerp of values<br/>by elapsed / span"]
    G -->|no| I["xacBuildCubicSegment<br/>from values and angles"]
    I --> J["Horner evaluation<br/>at s = elapsed / 30"]
    F --> K["continue to END key<br/>store cursor behind it"]
    H --> K
    J --> K
```

### Fixed-count readers

Several readers do not use a channel mask. They skip a 4-byte header and read a fixed number of curves in a row, all at the same frame. They serve the parts animation, the wind data, the collision tables and the copy-height curves.

| Reader | Curves | Used for |
| --- | --- | --- |
| `xacEvalJointPose` | 6 | A pose of translation and rotation. |
| `xacEvalJointValue` | 1 | A single value. |
| `xacReadJointValueAndStart` | 2 | One value and the start of its curve block, used for the two copy-height curves. |
| `xacEvalJointTransformCurves` | 9 | Translation, rotation and scale. |
| `xacReadJointCurvesPadded` | 12 | Twelve values followed by three values of 1.0. |
| `xacReadJointCurves15` | 15 | Fifteen values. |
| `xacReadJointCurves24` | 24 | One parts animation record. |
| `xacReadWindDirCurves` | 12 | A directional wind source. |
| `xacReadWindPointCurves` | 12 | A point wind source. |

The two wind readers stop after the first curve when the value of that curve (the enable value) is zero. The cursor is then left where it was, so the caller cannot use it for the next record. The callers in `src/main/TiWindAnim.c` reach every wind record through its own offset and pass a local copy of that address, so the stopped cursor does no harm there.

### Visibility tables

Visibility is not stored as curves. A visibility table is a count followed by pairs of a frame and a value. `xacFindCurveKey` searches the pair for the current frame and writes a 1 to its output when the value is not 0.0. It uses the first pair when the frame lies before all pairs, the pair that covers the frame inside the table, and the last pair when the frame lies past all pairs. It returns the address behind the table, so a cursor can walk from one table to the next. The use of these tables is described in [Visibility](#visibility).

## Baked animation: XST files

Episode III adds a second source of animation beside the XAC curves. An XST file holds baked values: for each frame the value of each channel is stored directly, or a channel is constant, or it is absent. The format was made for event scenes, but no `.xst` file exists on the discs: the event scenes carry the same clusters and element records inside their event files (`.xev`, see [Cutscenes](../scripting/cutscenes.md) and [Skeletons and motion](../formats/skeletons-and-motion.md)), where the offsets count from the cluster and not from the file. The readers of this section are the ones the event player uses on those clusters. A separate file is bound to the package with `tiMRPackageSetXstHeader`, which stores it at +0xDC and copies the integer frame range at +0xC and +0x10 of the file into the range of motion state A.

### File layout

| Offset | Type | Meaning |
| --- | --- | --- |
| +0x00 | char[4] | Tag `"XST "` (0x20545358). |
| +0x08 | u32 | Number of clusters. |
| +0x0C | s32 | First frame of the whole file. |
| +0x10 | s32 | Last frame of the whole file. |
| +0x40 | clusters | The first cluster. |

A cluster covers a range of frames. Clusters follow each other: the next cluster begins `size + 0xB0` bytes after the start of the current one, so a cluster has a fixed part of 0xB0 bytes followed by `size` bytes of payload.

| Offset | Type | Meaning |
| --- | --- | --- |
| +0x00 | char[4] | Tag `"CLST"` (0x54534C43). |
| +0x04 | s32 | First frame of the cluster. |
| +0x08 | s32 | Last frame of the cluster. |
| +0x0C | u32 | Payload size. |
| +0x10 | s32 | Camera flag, must be 1 for the camera reader. |
| +0x14 | u32 | Offset of the camera element from the file start. |
| +0x18 | s32 | Character flag, must be 1 for the character reader. |
| +0x1C | u32 | Offset of the character element (tag `"ECHR"`), 0 when there is none. |
| +0x38 | s32 | Object flag, must be 1 for the object reader of `src/main/xenoActor.c`. |
| +0x3C | u32 | Offset of the object placement block. |

The fixed part is the `CLST` header of the event streams: ten pairs of a count and an offset from +0x10 to +0x5F, one pair per kind of element (camera, characters, lights, an unused list, effects, sets, render globals, screen filters, wind and collision), then zero bytes up to +0xB0. The "flags" above are the counts, and a reader that wants exactly one element requires the count to be 1. The XST readers use five of the pairs: the camera pair at +0x10 (`tiCameraReadXstTrack`), the character pair at +0x18 (`tiMRPackageSelectXstElement`), the light pair at +0x20 (`xenoActorLightLoadFrame`, which expects an `ELGT` record), the set pair at +0x38 (`XenoActorApplyClusterEntry`) and the render-globals pair at +0x40 (`xenoActorLightApplySecondaryFrame`, which reads 36 values from it). The event player reads the other pairs from its streams. The full table of the pairs is on [Skeletons and motion](../formats/skeletons-and-motion.md).

### Selecting the element

`tiMRPackageSelectXstElement` runs at the start of every package update. It clears `xstRecord` (+0xE0), checks the file tag, and walks the clusters until it finds one whose range contains the position of state A. Each failed check prints a message with `printf` and stops the walk:

| Message | Cause |
| --- | --- |
| `"*** Xst is not \"XST \"\n"` | The file tag is wrong. |
| `"*** Cluster is not \"CLST\"\n"` | A cluster tag is wrong. |
| `"*** Xst has illegal character %d\n"` | The character flag of a cluster is not 1. |
| `"*** Element is not \"ECHR\" %c%c%c%c\n"` | The element has the wrong tag. The record is cleared again. |

When the right cluster has an element, the element becomes `xstRecord`, and the position of state A minus the first frame of the cluster, converted to an integer, is stored at +0xE8 as the frame inside the cluster.

### The XST element and value streams

The element (`TiXstElement` in `src/main/TiMotionSolver.c`) starts with its tag and holds a count and a stream offset per node group:

| Offset | Meaning |
| --- | --- |
| +0x0C | Locator and joint count. It must equal the joint count of the hierarchy. |
| +0x10 | Offset of the joint stream. |
| +0x14 | Dynamics count. |
| +0x18 | Offset of the dynamics stream. |
| +0x38 | Joint2 count. |
| +0x3C | Offset of the joint2 stream. |
| +0x40 | Joint3 count. |
| +0x44 | Offset of the joint3 stream. |
| +0x48 | Skip (face) count. |
| +0x4C | Offset of the skip stream. |
| +0x80 | A single stream used for all nodes when the joint2 count is 0. |

Each stream is read by `tiMotionReadAnimatedValues(out, &cursor, frameIndex, count)`. It reads `count` values. For each value a mode word comes first:

| Mode | Data | Result |
| --- | --- | --- |
| 0 | none | The value is -99999, the marker for "no value". |
| 1 | one float | The value is that float for every frame. |
| n ≥ 2 | n floats | The value is the float at index `frameIndex`. |

The cursor advances by `4 + mode · 4` bytes per value. A reader of a pose checks the first value against -99999 and keeps the rest pose when it is absent. The same reader serves the camera tracks (6 values and 1 value), the placement of objects (9 values) and the visual parameters of an object (15 values).

### Solving a pose from an XST element

`tiMotionSolvePoseRecord` replaces the curve solver when an element is bound. For every group it checks that the count of the element matches the count of the hierarchy. A group with a matching count reads its values from its own stream and builds the local matrices with the same order of operations as the curve solver. A group whose count does not match keeps its rest pose. Two details differ from the curve path. On face nodes the angle clamp is applied before the rotation is multiplied in, so the limits do take effect here. Dynamics nodes get unit scale, and their weight is 0 while bit 0x400 of state A is set, otherwise it is the value at index 6 of the node's values. The actor sets and clears bit 0x400 with its reset flag 0x4000 in `XenoActorApplyRequestedMode`.

### Objects without a skeleton

An actor that has an XST file but no hierarchy uses the object pair of the cluster instead. `XenoActorApplyClusterEntry` in `src/main/xenoActor.c` finds the cluster of the actor frame, reads nine values (position, rotation, scale) from offset 96 of the placement block into the actor, stores a matrix per model sub-object with `XenoActorApplyPlacementMatrices`, and reads fifteen visual parameters. The first parameter is the alpha (below 0.999 sets draw flag 0x10000) and the second sets draw flag 0x1000 when it is above 0.99999. This path is part of [the actor library](actors.md).

The diagram shows how one XST file serves the three kinds of readers.

```mermaid
flowchart LR
    X["XST file<br/>tag XST, cluster count"] --> C1["cluster 1<br/>frames a..b"]
    X --> C2["cluster 2<br/>frames b+1..c"]
    C2 --> P1["flag +0x10, offset +0x14<br/>camera element"]
    C2 --> P2["flag +0x18, offset +0x1C<br/>ECHR character element"]
    C2 --> P3["flag +0x38, offset +0x3C<br/>object placement"]
    P1 --> R1["tiCameraReadXstTrack"]
    P2 --> R2["tiMRPackageSelectXstElement<br/>tiMotionSolvePoseRecord"]
    P3 --> R3["XenoActorApplyClusterEntry"]
```

## The motion package

The motion package (`TiMRPackage`, 0x140 bytes) is the object that ties all of this together. Each actor embeds one at +0x560 of its record (`XenoActorPackageB` in `src/main/xenoActor.c`), so the motion states of the actor are at +0x570 and +0x5C0. `tiMRPackageInit` clears the whole 0x140 bytes, sets the speed of both states to 1.0 and their position and blend length to 0.0, sets the solver pass count to 1, the scale vector to (1, 1, 1), all pointers to null and the aim target node to 0x1D (29).

### Layout

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x000 | s32 | `solverPassCount` | Number of dynamics passes for the next update. Set to 1 at init and again at the end of every update. The setter is called `tiMRPackageSetSolverPassCount`. |
| +0x004 | s32 | `targetNode` | Node that the aim solver turns. 0x1D by default, changed by `XenoActorSetAimTargetNode`. |
| +0x010 | `TiMRState` | `bodyAnimBlend` | State A, the body motion. |
| +0x060 | `TiMRState` | `faceAnimBlend` | State B, the face motion. |
| +0x0B0 | float[3] | `scale` | Package scale. Multiplies the translation of matrix 1, the root joint. Set by `tiMRPackageSetVector` and `tiMRPackageSetVectorUniform`. |
| +0x0C0 | `TiOffsetEntry *` | `bodyAnimEntry` | The bound body motion. |
| +0x0C4 | `OffsetTable *` | `entryTableA` | The body motion table. |
| +0x0C8 | `TiOffsetEntry *` | `faceAnimEntry` | The bound face motion. |
| +0x0CC | `OffsetTable *` | `entryTableB` | The face motion table. |
| +0x0D0 | `TiHrcData *` | `hrcData` | The hierarchy. |
| +0x0D4 | `TiPamData *` | `pamData` | The parts animation data. The setter is called `tiMRPackageSetPartsAnimData`. |
| +0x0D8 | `TiNodeTable *` | `nodeTable` | The node table for attach points. The setter is called `tiMRPackageSetNodeTable`. |
| +0x0DC | pointer | `xstData` | The XST file. |
| +0x0E0 | pointer | `xstRecord` | The XST element for the current frame. |
| +0x0E8 | s32 | frame in cluster | Position of state A minus the first frame of the cluster. |
| +0x0EC | `Matrix4 *` | `localMat` | Local matrices, one per transform. |
| +0x0F0 | `Matrix4 *` | `globalMat` | Global matrices. |
| +0x0F4 | `Matrix4 *` | `blendMat` | The frozen pose of a blend. |
| +0x0F8 | pointer | `partsMatrix` | Matrices of the model parts. |
| +0x0FC | `TiSolverState *` | `dynMat` | Solver bodies, one per dynamics node (64 bytes each). |
| +0x100 | pointer | place matrix | Read by the aim solver. |
| +0x110 to +0x12F | two curve results | copy-height curves | Two sampled curves: value at +0x114 and +0x124, duration at +0x11C and +0x12C, copies of the values at +0x110 and +0x120. |
| +0x130 | float | `timeScale` | Time step of the dynamics, set to 1.0 by the dynamics step. |
| +0x134 | pointer | `partsStates` | Per-part animation states. |

Several setters carry names or comments that do not match what they store. `tiMRPackageSetPartsAnimData` stores the parts animation data, `tiMRPackageSetNodeTable` stores the node table and `tiMRPackageSetSolverPassCount` stores the solver pass count. The comment of `tiMRPackageSetLocalMat` calls the local matrix array a "dynamics table pointer" and the comment of `tiMRPackageSetGlobalMat` calls the global array a "place matrix".

### The motion state

A motion state (`TiMRState`, 0x50 bytes) is a clock plus the control word of a blend and the aim values.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | u32 | `motionFlags` | Control bits, see below. |
| +0x04 | float | `speed` | Frames added per update. Negative values play backwards. |
| +0x08 | float | `position` | Current frame. |
| +0x0C | float | `channelValue` | Length of a blend in frames. |
| +0x10 | s32 | `rangeMin` | First frame of the bound motion. |
| +0x14 | s32 | `rangeMax` | Last frame of the bound motion. |
| +0x20 | float[4] | `aimVector` | Aim target point. |
| +0x30 | float[4] | `aimBounds` | The aim angles of the previous frame, used for smoothing. |
| +0x40 | float | `aimRotateX` | Aim angle around X. |
| +0x44 | float | `aimAngle` | Aim angle around Y. |
| +0x48 | float | `aimRotateZ` | Aim angle around Z. |

The flag word controls blends, the end of a motion and several solver options. Most bits are set by the actor library.

| Bit | Meaning |
| --- | --- |
| 0x002 | A blend is running. |
| 0x004 | The blend works on local matrices (clear: on global matrices). |
| 0x008 | The clock has passed an end of its range in the last advance. |
| 0x010 | An aim target is set for this frame. |
| 0x020 | A scale other than 1 was used by the solver in this frame. |
| 0x040 | A motion entry was just bound. A blend only runs while this bit is set. |
| 0x080 | Height floor for dynamics bodies (`tiDynamicsCollClampHeightFloor`). |
| 0x100 | Skip the dynamics entirely. |
| 0x200 | Add the x and z translation of global matrix 1 to every dynamics body, then clear the bit. |
| 0x400 | XST dynamics weight 0. |
| 0x800 | The blend leaves matrix 1 (the root joint) alone. |

The range is set from the entry by `tiMRPackageSetAnimData` (state A) and `tiMRPackageSetFaceAnimData` (state B). These setters only accept entries whose `rangeMin` is not above `rangeMax`. The float range of the entry is stored into the integer fields, so a fractional range is cut to whole frames. `XenoActorSetPlayRange` can narrow the range of state A to a part of the motion with `tiMRStateSetRange`.

### Binding data

The actor binds data in a fixed order when it is built (`src/main/xenoActor.c`, near the allocation of the three matrix arrays):

1. `tiMRPackageInit`.
2. `tiMRPackageSetLocalMat`, `tiMRPackageSetGlobalMat` and `tiMRPackageSetBlendMat` with the three arrays from heap 5.
3. `tiMRPackageSetHrcData` with the hierarchy resource.
4. `tiMRPackageSetAnimData` and `tiMRPackageSetAnimTable` with the body entry and the first motion table.
5. `tiMRPackageSetFaceAnimData` and `tiMRPackageSetFaceAnimTable` with the face entry and table.
6. `tiMRPackageSetNodeTable` with the node table resource.
7. `tiMRPackageSetXstHeader` with the XST file of the actor, if any.
8. `tiMRPackageBindDynamics` with the solver bodies.

When the model pack contains parts animation data, the actor calls `tiMRPackageInit` once more on the same package, binds the parts matrices with `tiMRPackageSetPartsMat` and the PAM data with `tiMRPackageSetPartsAnimData`, allocates 12 bytes per animated part and resets the part states with `xrgPartsResetStates`. The second `tiMRPackageInit` clears every binding made before it, so one package serves either a skeleton or parts animation. A model whose pack has parts data is animated through its parts, and a model with a skeleton has no parts data.

`tiMRPackageBindDynamics` walks the dynamics records of the hierarchy and prepares one solver body per record. The body takes the start position stored in the record (+0x90), a pointer back to the record and a gust factor of 1.0. The walk steps over the variable collision shape list behind each record: the next record starts `(sphereCount + matrixCount + capsuleCount) × 16` bytes after +0xD0.

## The motion clock

### Advancing

The clocks are advanced by four functions. Each adds `speed × advanceScale` to the position, where `advanceScale` is the float at +0x5F4 of camera 0 (`xglStudioGetCamera2(0)`, set to 1.0 by `xglCameraInit`). A different value there speeds up or slows down every animation in the game at once.

| Function | State | End of range |
| --- | --- | --- |
| `tiMRPackageAdvanceAnim` | A | Wraps. A position at or past `rangeMax` goes back to `rangeMin`, a position below `rangeMin` goes to `rangeMax`. Sets 0x8 and clears 0x2. |
| `tiMRPackageAdvanceAnimUnwrapped` | A | Holds. Sets 0x8 outside the range, clears 0x2 when it was set, clears 0x8 inside. |
| `tiMRPackageAdvanceFaceAnim` | B | Wraps like the body. |
| `tiMRPackageAdvanceFaceAnimUnwrapped` | B | Holds like the body. |

The wrapping body clock checks the range three times, in this order: against the XST range when an XST file is bound, against the motion range when a motion entry is bound, and against the PAM limits (signed halfwords at +8 and +0xA of the parts data) when parts animation is bound. The PAM wrap sets bit 0x8 but leaves bit 0x2 alone. The unwrapped body clock has no XST check, so an XST animation always loops when it is played by the wrapping clock and simply runs on otherwise.

The following state diagram shows the life of the end flag for a forward motion.

```mermaid
stateDiagram-v2
    [*] --> Playing: entry bound,<br/>position = rangeMin
    Playing --> Playing: position += speed x advanceScale<br/>inside the range, bit 0x8 cleared
    Playing --> Wrapped: wrapping clock,<br/>position at or past rangeMax
    Wrapped --> Playing: position = rangeMin,<br/>bit 0x8 set, bit 0x2 cleared
    Playing --> Held: unwrapped clock,<br/>position at or past rangeMax
    Held --> Held: bit 0x8 stays set
    Held --> Playing: new entry or<br/>new position
```

### How the actor drives the clocks

The actor owns its play positions. Before every update it writes its frame into state A and its face frame into state B with `tiMRStateSetPosition`. After the update it advances the clocks and reads the new positions back. Four reset flags of the actor choose the clock functions:

| Actor flag | Effect |
| --- | --- |
| 0x1 | The body clock is not advanced. |
| 0x2 | The body clock uses `tiMRPackageAdvanceAnimUnwrapped`. |
| 0x4 | The face clock is not advanced. |
| 0x8 | The face clock uses `tiMRPackageAdvanceFaceAnimUnwrapped`. |

Other game code writes positions directly too. `tiMRStateSetPosition` is also called from `src/main/npcBehaviourSetup.c`, `src/main/enepcNatives.c`, `src/ov02/robo.c` and `src/ov02/unit_motion.c`, so battle units and script commands can jump a motion to a given frame. The end flag 0x8 is what the actor tests in `XenoActorIsDone` before it switches to a requested motion.

## Choosing a motion and blending

### Selecting an entry

Three functions bind an entry of a motion table by index. All of them ignore an index beyond the count of the table and set bit 0x40 of their state.

| Function | Table | Notes |
| --- | --- | --- |
| `tiMRPackageSelectEntryA` | `entryTableA` | Binds to state A. No caller in the game. |
| `tiMRPackageSetAnimTableAndEntry` | the table passed in | Stores the table as `entryTableA` first. Used by `XenoActorSetMode` and `XenoActorSetModeInSlot`. |
| `tiMRPackageSelectEntryB` | `entryTableB` | Binds to state B. Used by `XenoActorSetFaceMode`. |

`tiMRPackageIsAnimEntryValid` tests whether an entry of table A exists and has a valid range. It has no caller. The actor has its own test, `XenoActorSlotRangeValid`.

### How a blend is prepared

A blend hides the jump between two motions. The game asks for one before it switches: `XenoActorRequestLocalBlend` sets bits 0x4 and 0x2 of state A (a local blend), `XenoActorRequestGlobalBlend` sets only bit 0x2 (a global blend), and `XenoActorSetBlendFrames` sets the blend length in frames. The B variants do the same for the face state.

When the actor then binds a new motion with `XenoActorSetMode`, it resets its frame to the start of the motion (to the end when the speed is negative) and, if bit 0x2 is set, freezes the current pose. It calls `tiMtnBlendSwapLocal` and `tiMtnBlendSwapGlobal`. Only one of the two acts: with bit 0x4 set the local and blend arrays exchange their pointers, with bit 0x4 clear the global and blend arrays do. The array that held the last pose becomes the blend array, and the solver writes the new motion into the other one. Both swaps also copy the two copy-height values (+0x114 to +0x110 and +0x124 to +0x120) so that the foot correction can blend too. The actor sets its reset flag 0x10 so that the swap happens only once per frame, even when both states switch.

### The blend itself

`tiMtnBlendUpdateLocal` runs before the global chain and `tiMtnBlendUpdateGlobal` runs after it. Both follow the same rules for each state:

1. Without bit 0x40 (no new entry), bit 0x2 is cleared and nothing is blended.
2. The bits 0x2 and 0x4 must match the function: 0x2 and 0x4 for the local blend, 0x2 without 0x4 for the global blend.
3. `remaining = position − rangeMin`. When the blend length is 0, or `remaining` has reached the length, or `remaining` is negative, the blend ends: bits 0x2 and 0x40 are cleared and the function returns. When this happens to the body state, the face state is not processed in this frame.
4. `progress = remaining / length`, clamped to 0..1.
5. Each matrix of the group is blended from the frozen matrix (progress 0) to the new matrix (progress 1).

The local body blend eases the progress with `sin(progress · π / 2)`, so it starts fast and settles gently. The global blend uses the plain progress. The body loops cover the joints, joint2 and joint3, and then `dynamicsCount` more matrices directly after joint3. Those slots belong to the skip nodes when the hierarchy has any, so the dynamics count really selects how many skip slots are blended. Bit 0x800 leaves matrix 1 out of both blends. The face loop of each blend covers the skip nodes.

The local body blend treats the matrices with index 3, 7, 16 and 23 differently from all others. Instead of a quaternion blend they are blended cell by cell (`tiMtnBlendLerpMatrix`) and the first three rows are normalized afterwards (`tiMtnBlendNormalizeRows`). Normalizing rows removes the scale from those bones. The indices are fixed in the code and do not come from the data. In the ordinary character skeleton, which 389 of the 393 hierarchies with 30 locator and body joints share, they are the two thigh joints at the hips (3 and 7) and the two elbows (16 and 23). In `mdl\chr\pc\C3shion00.chr` joints 3 and 7 sit at the hips, 0.98 above the ground, with the knees (4 and 8) 0.385 below them, and joints 16 and 23 sit 0.247 below the shoulders (15 and 22), with the wrists (17 and 24) after them.

`tiMtnBlendMatrix` blends the translation linearly and the rotation with a quaternion slerp:

1. The translation row is `start × (1 − t) + end × t`.
2. When one of the three rotation rows of the start matrix has an absolute sum below 1e-5, the function returns without writing, so a degenerate frozen matrix leaves the new matrix as it is.
3. Both matrices are turned into quaternions (`XrgMatrixToQuaternion`), slerped (`XrgQuaternionSlerp`) and turned back (`XrgQuaternionToMatrix`). The blended translation is written into the result.

The sequence below shows one complete blend from the request to its end.

```mermaid
sequenceDiagram
    participant G as Game code
    participant A as XenoActor
    participant P as TiMRPackage
    participant B as TiMtnBlend
    G->>A: XenoActorSetBlendFrames(len)
    G->>A: XenoActorRequestLocalBlend (bits 0x4, 0x2)
    G->>A: XenoActorSetMode(slot)
    A->>P: tiMRPackageSetAnimTableAndEntry (bit 0x40)
    A->>B: tiMtnBlendSwapLocal (local and blend arrays swap)
    loop every frame while remaining is below len
        A->>P: tiMRPackageAdvanceFrame
        P->>B: tiMtnBlendUpdateLocal, progress = sin(remaining / len x pi/2)
        B->>P: local = slerp(frozen, new, progress)
    end
    B->>P: clear bits 0x2 and 0x40
```

## The per-frame update

### tiMRPackageAdvanceFrame

`tiMRPackageAdvanceFrame` is the update of one package for one frame. The actor calls it from `XenoActorApplyRequestedMode` when the actor has a hierarchy. The steps are:

1. Assert that the package, its global array and its local array exist (`"pMRPackage->pGlobalMat"`, `"pMRPackage->pLocalMat"`).
2. Clear bit 0x20 (scale used) in both states.
3. Check the hierarchy version (at least 2.3) and the versions of the bound body and face entries (at least 1.2).
4. Run `tiMRPackageSelectXstElement`.
5. With an XST element: `tiMotionSolvePoseRecord` builds all local matrices from the baked values.
6. Without one: `tiMotionSolveLocalMatrices` runs when there is no body entry or the entry has version 1.4 or later. `tiMotionSolveFaceNodes` runs on the same condition for the face entry. An entry older than 1.4 is not solved at all and the local matrices of the last frame stay.
7. Without an XST element, `tiMtnBlendUpdateLocal` blends the local matrices.
8. `tiMotionSolveGlobalMatrices` chains, blends globally, runs the dynamics and the copy-height correction.
9. The solver pass count is set back to 1.

After the call the actor sets its reset flag 0x80 when bit 0x20 is set in either state, so that later code knows that a bone of the actor is scaled.

The diagram shows the branches of the update and the order of the global steps.

```mermaid
flowchart TD
    S["tiMRPackageAdvanceFrame"] --> V["asserts, version checks<br/>clear bit 0x20"]
    V --> X["tiMRPackageSelectXstElement"]
    X --> Q{"xstRecord?"}
    Q -->|yes| PR["tiMotionSolvePoseRecord"]
    Q -->|no| L["tiMotionSolveLocalMatrices<br/>if entry version >= 1.4"]
    L --> FN["tiMotionSolveFaceNodes<br/>if face entry version >= 1.4"]
    FN --> BL["tiMtnBlendUpdateLocal"]
    PR --> G
    BL --> G["chain locator, joints (aim),<br/>joint2, joint3, skip, statics"]
    G --> BG["tiMtnBlendUpdateGlobal"]
    BG --> CS["collision shapes to world<br/>and inverse matrices"]
    CS --> F{"bit 0x100?"}
    F -->|clear| RT["tiMotionApplyRootTranslation<br/>dynamics passes"]
    F -->|set| CH
    RT --> CH["tiMotionApplyCopyHeight"]
    CH --> E["solverPassCount = 1"]
```

### Local matrices

`tiMotionSolveLocalMatrices` walks the node groups in matrix order and builds one local matrix per node with the matrix stack of the [math library](math.md) (`tiVu0LoadIdentityMatrix`, `xglCurMul*`, `xglCurMatrixGet`). The cursor starts at the joint streams of the body entry and runs through the locator and the joints. For each joint node the steps are:

1. Read nine values with `xacEvalTransJoint` at the position of state A.
2. Load the identity.
3. Multiply by the translation when it is not zero.
4. When bit 0x2 of the node flags is set, multiply by the inverse of the parent's stored scale. The parent scale is found by `tiMotionFindParentScale`, which asserts `"can not found parent scale"` for an index outside all groups.
5. Multiply by the fixed orientation (Z, Y, X).
6. Multiply by the animated rotation (Z, Y, X).
7. When the scale lies outside [0.999, 1.001), set bit 0x20 of state A and multiply by the scale.
8. Store the scale into the node record, where children read it.
9. Save the matrix.

The locator is solved the same way. After it, the translation of matrix 1 (the root joint) is multiplied by the package scale. The joint2 and joint3 groups use their own streams. The local solver skips the slots of the skip nodes, which belong to the face solver, and continues with the dynamics nodes. A dynamics node uses `xacEvalTransDynamics`, has no parent scale compensation and tests the scale for exact inequality with 1. The statics take their fixed transform (translation, rotation Z, Y, X and a scale that is not 1) through `tiMotionApplyTransform`.

In each group, the cursor becomes null once the entry has no more streams for that group, and the remaining nodes of the group are solved from their rest pose. The joint count of the entry includes the locator, so the joint loop stops reading after `jointCount − 1` streams.

At the end the solver samples the two copy-height curves. This happens only when the body entry has exactly two extra curves and the hierarchy has a curve block (count at +0x60, offset at +0x64). For each curve, `xacReadJointValueAndStart` gives a value and a start time. The value goes to +0x114 (first curve) or +0x124 (second curve), and the end time of the hierarchy curve block (+0x3C of the block) minus the start time goes to +0x11C or +0x12C.

### Face nodes

`tiMotionSolveFaceNodes` solves the skip nodes with the face entry and the position of state B. Its first matrix slot is `jointCount + joint2Count + joint3Count`. Each node reads its values with `xacEvalTransFace`, applies the translation only when the default translation of the record is not zero, then the orientation and the rotation. The record carries limit bits (`limitFlags` 0x1 to 0x20, one lower and one upper bit per axis) and six limit angles. The solver clamps the animated angles to those limits, but it does so after the rotation has already been multiplied into the matrix, so the clamp has no effect on the result. In the XST path the clamp comes first and works.

### Global matrices

`tiMotionSolveGlobalMatrices` turns local matrices into model-space matrices. Each node is chained with its parent (`tiMotionChainNode`: global = parent global × local) in the order locator, joints, joint2, joint3, skip nodes and statics. The dynamics slots are skipped here because the dynamics pass writes them itself. While the joints are chained, the node whose index equals `targetNode` gets the aim rotation (see [Aim control](#aim-control)).

After the chain:

1. `tiMtnBlendUpdateGlobal` blends the global matrices when a global blend is running.
2. `tiDynamicsCollTransformVectors` moves the body collision spheres to model space, `tiDynamicsCollBuildInverseMatrices` and `tiDynamicsCollBuildWideInverseMatrices` prepare the plane and capsule shapes.
3. When bit 0x100 of state A is clear, `tiMotionApplyRootTranslation` adds the x and z translation of global matrix 1 to every dynamics body if bit 0x200 is set (and clears the bit). The actor would set the bit with `XenoActorSetStateBit200`, but no code calls that function, so in the game this step never does anything. When a character is placed somewhere else, the game settles its hair and cloth with extra solver passes instead (see [Several passes](#several-passes)).
4. The dynamics passes run. With a solver pass count of 2 or more, every pass but the last runs `tiMotionSolveDynamicsChain` and the last runs `tiMotionChainDynamics`. With a count of 1, `tiMotionChainDynamics` runs once.
5. `tiMotionApplyCopyHeight` lifts the skeleton.

The actor sets bit 0x100 from its reset flag 0x1000 before the update, so game code can switch the physics of an actor off for one frame.

### The copy-height correction

`tiMotionApplyCopyHeight` moves the whole skeleton up or down after everything else. It only runs when a body entry is bound, the hierarchy has a curve block, the entry has extra curves, and at least one of the floats at +0x11C and +0x12C is not zero.

1. Without a blend, `heightA = value at +0x114 − y of global matrix 5` and `heightB = value at +0x124 − y of global matrix 9`.
2. During a blend, the frozen values (+0x110, +0x120) and the new values are mixed with the weight `sin(progress · π / 2)` before the subtraction.
3. The offset is taken from the joint that is lower: `heightA` when matrix 5 is lower than matrix 9, `heightB` otherwise.
4. The float at +0x11C is added to the offset.
5. Every global matrix of the hierarchy (`transformCount` of them) is raised by the offset.

Matrices 5 and 9 are fixed indices. In the ordinary character skeleton they are the two ankles: the two foot records of a hierarchy hold exactly the rest positions of joints 5 and 9 in 391 of the 393 hierarchies that have foot records (in `C3shion00.chr` both sit 0.178 above the ground, at x = ±0.064). The curves give a target height for each ankle, so the correction keeps the lower foot at the height given by the motion, and a motion keeps its contact with the ground after blending and after the physics. The float added in step 4 is written by the same sampling as the targets: the second curve of the first foot block is read at the current frame and subtracted from the rest height at +0x3C of the first foot record (the source calls the pair "start time" and "end time", but both are heights). So the motion can raise or lower the whole body by the difference between the rest height of the ankle and its second curve. The float of the second foot (+0x12C) is only tested, never added.

### Unused solver helpers

A group of solver functions in `src/main/TiMotionSolver.c` is never called: `tiMotionSampleJoint`, `tiMotionSampleCurve`, `tiMotionSolveLocatorFromCursor`, `tiMotionSolveJointFromCursor`, `tiMotionSolveFaceFromAnimation`, `tiMotionSlotToMatrix`, `tiMotionTransformToMatrix`, `tiMotionSolveFaceValues`, `tiMotionSolveDynamicsValues`, `tiMotionSolveDynamicsWorld`, `tiMotionSolveDynamicNodes` and `tiMotionAddNodeOffset`. They are single-node versions of the solver steps. `tiMotionAddNodeOffset` adds a vector to a node and all its ancestors through a node table whose parent indices are stored plus one, with 0 ending the chain.

## Aim control

### Setting a target

A character can turn one bone towards a point, usually the head towards something it looks at. The target bone is `targetNode` of the package (29 by default, set with `XenoActorSetAimTargetNode`). The target point is set each frame with `XenoActorSetFocusTarget` in `src/main/xenoActor.c`, which sets bit 0x10 of state A, copies the point into `aimVector` (+0x20 of the state, +0x590 of the actor) and copies the angles of the last solve (+0x40 to +0x48) into `aimBounds` (+0x30). When reset flag 0x100 of the actor is set, it also draws the target with `tiDrawJointDrawAxes` at size 1.5. The actor clears bit 0x10 at the end of every update, so the aim stops as soon as the game stops setting a target.

### tiMotionSolveAim

`tiMotionSolveAim(nodeMatrix, placeMat, state, range)` runs on the target bone during the global chain. It needs the place matrix pointer at +0x100 of the package and does nothing without it. The `range` argument is the default translation of the joint, and comparing its y with its x chooses between two conventions:

1. The target is brought into the space of the bone: the place matrix is multiplied with the node matrix, inverted, and applied to `aimVector`.
2. When the y of the range is larger than the x (a bone that points up, like a neck), the yaw is `π/2 − atan2(x, z) + 2π` and the pitch is `2π − atan2(z, y)`, around X. Otherwise the roll is `atan2(x, y)` around Z and the yaw is `2π − atan2(x, z)`.
3. The angles are wrapped to at most π.
4. The yaw is clamped to ±0.9 radians (about 52 degrees), the pitch or roll to ±0.4 radians (about 23 degrees).
5. Each angle moves 15 percent of the way from its previous value: `angle = (angle − previous) × 0.15 + previous`.
6. Without a target (bit 0x10 clear) the angles decay by a factor 0.8 per frame, and the function returns as soon as their sum is 0.
7. The rotation `RotateY(yaw)` followed by `RotateX(pitch)` or `RotateZ(roll)` is multiplied into the node matrix.

The smoothing gives a head turn that eases in over a few frames, and the decay lets the head return to the animated pose when the target is released.

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Tracking: XenoActorSetFocusTarget<br/>bit 0x10 set
    Tracking --> Tracking: angles from target,<br/>clamped, 15 percent step
    Tracking --> Decaying: no target this frame<br/>bit 0x10 cleared
    Decaying --> Decaying: angles x 0.8
    Decaying --> Idle: sum of angles is 0
    Decaying --> Tracking: new target
```

## Visibility

Motions can hide and show parts of a model. The body entry may hold visibility tables (count at +0x20 of the entry, offset at +0x40), one per model part. `tiMotionUpdateVisibility(package, bits)` asserts `"pMRPack"` and `"pVisible"`, and does nothing for an entry older than 1.4. For each table it searches the value at the position of state A with `xacFindCurveKey`. A value other than 0.0 clears the bit of that part, a value of 0.0 sets it. The bits are the part mask of the actor (`actor->visibility`), where a set bit hides a part, the same mask that `XenoActorHidePart` and `XenoActorShowPart` change by part name.

The actor calls the function in `XenoActorDrawMotion` after it has sent the joint matrices, and the model renderer reads the mask through `nmlModelSetHideMask`. The renderer side is on [The PXY model renderer](pxy.md).

## Dynamics: hair and cloth

### What a dynamics node is

A dynamics node is a bone whose tip is simulated instead of animated. Hair strands, coat tails, ribbons and similar loose parts are built from chains of such nodes. Each node has a record in the hierarchy (`TiHrcDynamics`, 0xD0 bytes followed by a list of collision entries) and a solver body in the package (`TiSolverState`, 64 bytes).

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | s32 | `parent` | The bone that the node hangs from. |
| +0x04 | u32 | `solverFlags` | Rotation locks and limits, see [Rotation limits](#rotation-limits). |
| +0x08 | float | `normalScale` | Length of the bone. The tip is always kept at this distance from the parent. |
| +0x0C | float | `biasY` | Gravity, subtracted from the y of the accumulator every step. |
| +0x10 | float | `damping` | Share of the last movement that is kept as momentum. |
| +0x14 | float | `pullScale` | Strength of the pull back to the rest pose. |
| +0x18 | float | `timeStep` | Multiplier of the wind push. |
| +0x1C | u32 | `sphereCount` | Number of sphere entries. |
| +0x20 | u32 | `matrixCount` | Number of plane entries. |
| +0x24 | u32 | `capsuleCount` | Number of capsule entries. |
| +0x28 | u32 | `flags` | Node flags. |
| +0x2C | float | `weight` | Mix between physics (0) and animation (1). Written by the motion each frame. |
| +0x30 | float[4] | `translationDefault` | Rest offset from the parent, and the rest direction of the bone. |
| +0x40 | float[3] | `orient` | Fixed orientation. |
| +0x50 | float[3] | `rotationDefault` | Rest rotation, also the value of a locked axis. |
| +0x60 | float[3] | `scaleDefault` | Rest scale. |
| +0x70 | float[3] | `scale` | Stored scale. |
| +0x90 | float[4] | `bodyPosition` | Start position of the solver body. |
| +0xB0 | float[3][2] | limit pairs | Lower and upper angle for X, Y and Z. |
| +0xD0 | `TiCollEntry[]` | `entries` | 16 bytes each: the index of a sphere, plane or capsule of the hierarchy's shape tables. Spheres first, then planes, then capsules. |

The solver body is the moving point:

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | float[4] | previous position | Position of the last step. |
| +0x10 | float[4] | `position` | Current position of the tip in model space. |
| +0x20 | float[4] | `accumulator` | Force and momentum gathered for the next step. |
| +0x30 | pointer | `node` | The hierarchy record. |
| +0x34 | float | `gust` | Current wind gust factor, starts at 1.0. |

The physics model is a simple position-based one. The accumulator gathers every push of the frame (pull, wind, gravity, collision responses, links), the integration turns it into a capped velocity, and constraints then move the position directly. The bone itself is never simulated as a rigid body. Only its tip moves, and the bone is rotated afterwards so that it points at the tip.

### One step of one node

`tiMotionChainDynamics` walks the dynamics nodes in order and calls `tiDynamicsNodeSolveStep` for each one, then chains its global matrix from its parent. Because a node is chained right after it is solved, a child node sees the new matrix of its parent in the same pass. The step is:

1. `timeScale` (+0x130 of the package) is set to 1.0.
2. `tiDynamicsNodePullToTarget` computes where the tip would be in the rest pose (the parent's global matrix applied to `translationDefault`) and adds `(target − position) × pullScale` to the accumulator.
3. `tiDynamicsNodeStep` adds the wind (`tiWindApplyAll`, see [Wind](#wind)), subtracts `biasY` from the y of the accumulator (gravity), and integrates.
4. `tiDynamicsNodeIntegrate` adds `(position − previous) × damping` to the accumulator as momentum, stores the position as the previous position, takes the accumulator as velocity, shortens it to length 0.6 when its squared length is 0.36 or more, multiplies it by the time scale and adds it to the position. The accumulator is then multiplied by 0.4, so 40 percent of the push carries into the next frame.
5. `tiDynamicsNodeApplyLimits` keeps the bone inside its allowed angles.
6. `tiDynamicsCollSolveNode` pushes the tip out of the body shapes and the scene shapes.
7. `tiDynamicsNodeConstrainNormal` puts the tip back at distance `normalScale` from the parent's origin, along the current direction. The velocity is not changed.
8. `tiDynamicsNodeSolvePalette` rotates the parent's global matrix so that the bone points at the tip.

The code wraps steps 2 to 7 in a loop that runs exactly once. `tiDynamicsNodeSolveNext` (wind, gravity and integration only) and `tiDynamicsNodeSolveNoStep` (pull, length and turning only) are partial versions of the step. `tiDynamicsNodeParentIndex` and `tiDynamicsNodeOrientation` are helpers with no caller.

The diagram shows the order of one step and what each part changes.

```mermaid
flowchart TD
    A["PullToTarget<br/>accumulator += (rest tip - pos) x pullScale"] --> B["tiWindApplyAll<br/>accumulator += wind"]
    B --> C["SubtractBias<br/>accumulator.y -= biasY"]
    C --> D["Integrate<br/>velocity = capped accumulator<br/>pos += velocity, accumulator x 0.4"]
    D --> E["ApplyLimits<br/>clamp angles, move pos"]
    E --> F["tiDynamicsCollSolveNode<br/>push out of shapes"]
    F --> G["ConstrainNormal<br/>pos at normalScale from parent"]
    G --> H["SolvePalette<br/>rotate parent towards pos"]
    H --> I["chain: global = parent global x local"]
```

### Rotation limits

`tiDynamicsNodeApplyLimits` runs only when one of the bits in the mask `tiDynamicsNodeLimitFlagMask` (1008, that is 0x3F0) is set in `solverFlags`. A second constant, `tiDynamicsNodeLimitFlagMaskExtended` (1015, the mask plus the three lock bits), is defined but not used.

1. The tip is brought into the space of the parent's global matrix and normalized. The rest direction (`translationDefault`) is normalized too.
2. `XrgQuaternionFromVectors` builds the rotation that turns the rest direction onto the tip direction.
3. When the parent has a rest rotation (`tiDynamicsNodeRestRotation` returns one for joints, joint2 nodes and dynamics nodes, and none for the locator and the skip range), the quaternion is converted to Euler angles and the rest rotation is added. Then each axis is locked or clamped:

| Bit | Effect |
| --- | --- |
| 0x001 | Lock X to `rotationDefault[0]`. |
| 0x002 | Lock Y to `rotationDefault[1]`. |
| 0x004 | Lock Z to `rotationDefault[2]`. |
| 0x010 | Clamp X to its lower limit. |
| 0x020 | Clamp X to its upper limit. |
| 0x040 | Clamp Y to its lower limit. |
| 0x080 | Clamp Y to its upper limit. |
| 0x100 | Clamp Z to its lower limit. |
| 0x200 | Clamp Z to its upper limit. |

4. The rest rotation is subtracted again and the quaternion is rebuilt. Without a parent rest rotation the quaternion is used as it is, without clamping.
5. The new tip position is the translation of `parent global × rotation × own local matrix`.

A lock bit only works together with at least one limit bit, because the function does not run otherwise. The comment on `solverFlags` in `include/main/TiMRPackage.h` says that bits 0x2 and 0x4 zero the local z and y of the position in the palette step. The code of this episode uses them as axis locks in the limit step, and the palette step does not read them.

### Turning the parent

`tiDynamicsNodeSolvePalette` writes the physics result into the skeleton. It does nothing when the weight of the node is 1 or more, so a fully animated node keeps its animated pose. Otherwise:

1. The tip is brought into the space of the parent's global matrix and normalized.
2. A quaternion turns the rest direction onto it and is converted to a rotation matrix.
3. With a weight of 0 the parent's global matrix becomes `parent × rotation`.
4. With a weight between 0 and 1 the matrix becomes a cell-by-cell mix of `parent × rotation` and `parent`, weighted by the node weight, and `tiMatrixNormalizeRows` normalizes its first three rows again (a zero row length is replaced by 1e-7).

The node's own global matrix is chained afterwards from this rotated parent, so the node origin lands on the simulated tip. The weight comes from the motion: `xacEvalTransDynamics` reads it from the stream header of the node, a node without a stream gets 0, and the XST path gives 0 or the sixth baked value. A motion can thus fade hair from simulated to animated and back.

### Several passes

The solver pass count at +0 of the package is normally 1. When game code sets it higher with `tiMRPackageSetSolverPassCount`, every pass but the last runs `tiMotionSolveDynamicsChain`. That variant solves and chains every node like the normal one, copies the resulting global translation back into the solver body, and then rebuilds the parent's global matrix from its own parent and local matrix, which undoes the turn of the parent for the next pass. Only the last pass keeps the turned parents. The count falls back to 1 after every update, so extra passes must be requested every frame. The game asks for 30 passes, through `XenoActorSetSolverPasses` in `src/main/xenoActor.c`, in three places: the event player at every cut of a cutscene for every actor with a character record (`xevHandleCut` in `src/main/XenoActorEvent.c`), the script native `setPos` after it moves a model (`scriptSlotPlace` in `src/main/slotObjectNatives.c`), and the script native `dynamaki`, which sets a count given by the script (30 by default) on every display model of kind 7 (`sbNativeModelsTimeoutSet` in `src/main/sbRuntimeNatives.c`). In each case the character has jumped to a new pose or place, and the 30 passes let its hair and cloth settle in that one frame.

### Links between nodes

Hair and cloth are more than independent strands. The hierarchy can link nodes to each other (`linkCellCount` at +0x48, table offset at +0x58). `tiDynamicsSolveCellPairs` runs at the end of every dynamics pass. The link table is a list of cells. A cell header of 16 bytes names its first node and the number of links, and each following 16-byte link names the other node and the rest length.

For each link:

1. `tiDynamicsSolveLink` takes the vector `dir` from the node's tip to the origin of the other node's global matrix. The correction is `(restLength − |dir|) × 0.9`. The accumulator loses `dir × correction` and the position loses `dir × correction × 0.1`. The vector is not normalized, so the correction grows with the distance itself.
2. `tiDynamicsCollSolveSpherePair`, `tiDynamicsCollSolveMatrixPair` and `tiDynamicsCollSolveCapsulePair` take the midpoint of the two tips and push it out of the sphere, plane and capsule entries of the first node. Every correction of the midpoint is added to the positions and accumulators of both bodies.

The second step keeps the cloth between two strands from passing through the body even when both tips lie outside.

```mermaid
flowchart LR
    C["link cell<br/>firstNodeId, linkCount"] --> L1["link 1<br/>restLength, otherNodeId"]
    C --> L2["link 2"]
    L1 --> S["tiDynamicsSolveLink<br/>length correction x 0.9"]
    S --> M["midpoint of both tips"]
    M --> P1["sphere pair"]
    M --> P2["plane pair"]
    M --> P3["capsule pair"]
    P1 --> B["both bodies:<br/>position and accumulator"]
    P2 --> B
    P3 --> B
```

## Collision shapes of the body

### The shape tables

The hierarchy carries three shape tables shared by all dynamics nodes of the model (counts at +0x3C, +0x40 and +0x44, offsets at +0x4C, +0x50 and +0x54). A dynamics node lists the indices of the shapes it collides with. Each record has a bit 0x1 in its disable word that switches it off.

| Shape | Record | Size | Fields |
| --- | --- | --- | --- |
| sphere | `TiCollSphere` | 0x30 | `matrixIndex` (bone), `radius` (+4), `disableBits` (+8), local centre (+0x10), world centre (+0x20). |
| plane | `TiCollMatrix` | 0xD0 | placed matrix index (+0, -1 for none), `disableBits` (+4), two matrices at +0x10 and +0x50, the inverse of the placed bone matrix at +0x90. |
| capsule | `TiCollCapsule` | 0xE0 | placed matrix index (+0), `disableBits` (+4), `radius` (+0x10), `height` (+0x14), two matrices at +0x20 and +0x60, the inverse of the placed bone matrix at +0xA0. |

Before the dynamics run, the shapes are moved with the skeleton. `tiDynamicsCollTransformVectors` multiplies the local centre of each sphere by the global matrix of its bone. Its loop advances to the next record only when the current one has a bone index other than -1. A sphere with index -1 therefore stops the update of every sphere after it, because the loop keeps looking at the same record. `tiDynamicsCollBuildInverseMatrices` and `tiDynamicsCollBuildWideInverseMatrices` store the inverse of the bone matrix of each plane and capsule, or the identity for index -1.

### Pushing a tip out

`tiDynamicsCollSolveNode` handles one node: its sphere entries, then its plane entries, then its capsule entries, then the scene shapes (`tiGlobalCollSolveBody`), and finally, when bit 0x80 of state A is set, the height floor.

| Function | Shape | Response |
| --- | --- | --- |
| `tiDynamicsCollPushOutSphere` | sphere | When the offset from the centre is below the radius on each axis and in length, the tip moves to the surface. The accumulator gains 0.7 times the movement. |
| `tiDynamicsCollClampAbovePlane` | plane | The tip goes into plane space (inverse bone matrix, then the matrix at +0x50). Below y = 0 it is set to y = 0 and brought back (matrix at +0x10, then the bone matrix). The accumulator gains 0.7 times the movement. |
| `tiDynamicsCollPushOutCapsule` | capsule | The tip goes into capsule space. It is pushed out of the two end spheres at ±height (`tiDynamicsCollPushPointOutOfSphere`), then, when its height lies within ±height, pushed out radially to the radius. The accumulator gains 0.7 times the movement. |
| `tiDynamicsCollClampHeightFloor` | floor | A tip below y = 0.03 is set to 0.03, and the accumulator y loses 0.7 times the old height. |

The axis test in front of the sphere push compares the signed offsets with the radius, so it only rejects points far on the positive side of an axis. The distance test that follows does the real work. The comment of `tiDynamicsCollClampAbovePlane` gives 0.2 as the share of the movement added to the accumulator, but the code uses 0.7 like the other shapes. A plane with bone index -1 is brought back through `globalMat[-1]`, the memory in front of the global array, although its inverse matrix is the identity.

`tiDynamicsCollClampHeightFloor` is a height floor at 0.03.

## The scene collision set

Besides the shapes of its own body, a dynamics node collides with shapes placed in the scene. They come from two places, the set named by the collision handle and a static table built from event data.

### The handle and its set

The handle is a pointer kept in `tiGlobalCollHandle`. `tiGlobalCollSetHandle` sets it, `tiGlobalCollGetHandle` reads it and `tiGlobalCollClearHandle` sets it to zero. The handle functions live in `src/main/TiDynamicsColl.c`. The handle is cleared by `src/main/gameScene.c` and twice by `src/ov04/minigame_main.c`. No code in the source calls `tiGlobalCollSetHandle` with a set, so the handle is always zero and the set part of the scene collision never runs in the shipped game.

A set (`TiGlobalCollSet`) would hold offsets to four directional and four point wind headers (+0x10, +0x20), a count of spheres, planes and cylinders (+0x30 to +0x38) and the offsets of their arrays (+0x3C to +0x44).

### The static tables

The static tables live in `gTiGlobalCollState`, an array of 836 words:

| Words | Contents |
| --- | --- |
| 0, 1, 2 | Counts of spheres, planes and cylinders. |
| 4 to 83 | 10 spheres of 0x20 bytes: radius and centre. |
| 84 to 403 | 10 planes of 0x80 bytes: the matrix into world space and the matrix into plane space. |
| 404 to 835 | 12 cylinders of 0x90 bytes: radius, half height, the matrix into world space and the matrix into cylinder space. |

`tiGlobalCollClearCounters` sets the three counts to zero. The actor library calls it when the actor pool is set up (`src/main/xenoActor.c`).

`tiGlobalCollBuildTables(record, frame)` fills the tables from a collision record of an event:

1. Reset the three counts.
2. Read the entry count at +0xC of the record. The entry kinds are words at +0x10 (up to 32 of them) and the entry offsets are words at +0x90.
3. Kind 54 adds a sphere: `tiGlobalCollSampleSphere` reads four values (radius and centre) from the value stream of the entry at the given frame.
4. Kind 55 adds a plane: `tiGlobalCollSamplePlane` reads six values (translation, rotation), builds `translate × rotateZ × rotateY × rotateX` and stores the matrix and its inverse.
5. Kind 56 adds a cylinder: nine values, the scale in x and z, a half height, the translation and the rotation. The matrix is built with the scale, so the cylinder of radius 1.0 becomes an ellipse with the radii given by the scale.

There is no check of the capacity, so a record with more than 10 spheres, 10 planes or 12 cylinders writes past the end of its table.

The caller is `xevApplyCollision` in `src/main/XenoActorEvent.c`. It calls `tiGlobalCollBuildTables(0, 0)` to clear the tables and then once for every collision record of the current event, with a frame value from the CD stream state (`gXglCdBlockStreamAlt.unk_3F20`). Because every call starts by resetting the counts, only the shapes of the last record survive. A missing record triggers the assert `"pColl"` of `"XenoActorEvent.euc.c"`.

### The push-out functions

`tiGlobalCollSolveBody` (assert `"pNode"`) runs the three kinds in turn. Each kind first walks the shapes of the handle's set (never, as seen above) and then the static table.

| Shape | Response |
| --- | --- |
| sphere | A tip inside the sphere moves to the surface along the direction from the centre. The accumulator gains the direction times the radius times the depth of penetration. |
| plane | The tip goes into plane space. Below y = 0 it is set to y = 0, and when x and z are both 0 the x becomes 0.0001. The point goes back to world space. Only the position changes. |
| cylinder | The tip goes into cylinder space. Within the half height and inside the radius, its horizontal distance is pulled out to the radius (a zero distance becomes 1e-7). The point goes back. Only the position changes. |

`tiGlobalCollEvalSubobject` takes an object with a level at +4 and a sub-object at +0x50 and chooses one of two routines by comparing the level with 1.5. It has no caller.

```mermaid
flowchart TD
    E["event collision records<br/>(XenoActorEvent.c)"] --> R["xevApplyCollision"]
    R --> BT["tiGlobalCollBuildTables(record, frame)<br/>kind 54 sphere, 55 plane, 56 cylinder"]
    BT --> ST["gTiGlobalCollState<br/>10 spheres, 10 planes, 12 cylinders"]
    H["tiGlobalCollHandle<br/>(always zero)"] -.-> SB
    ST --> SB["tiGlobalCollSolveBody"]
    SB --> N["solver body of a dynamics node"]
```

## Wind

### Wind sources

`src/main/TiWindBase.c` keeps two tables of wind sources, `tiWindDirTable` with four directional winds (`DIR_WIND_MAX`) and `tiWindPointTable` with four point winds (`POINT_WIND_MAX`). Each source has a flag word with bit 0x1 (enabled) and bit 0x2 (global, no distance limit).

| Directional wind (0x60 bytes) | Meaning |
| --- | --- |
| flags (+0x00) | Enabled and global bits. |
| direction (+0x10) | Normalized blowing direction. |
| velocity (+0x20) | `direction × oscillation × 0.1`, recomputed by the advance. |
| position (+0x30) | Source position for a wind with a radius. |
| oscillation (+0x40) | Current phase. |
| oscillation direction | +1 or -1. |
| speed | Phase step. |
| upper (+0x4C) | Smaller phase bound. |
| lower (+0x50) | Larger phase bound. |
| radius (+0x54) | Reach of a non-global wind. |

A point wind (0x40 bytes) has flags, a position (+0x10), the wave value (+0x24, the phase times 0.1), the oscillation (+0x28), a direction sign, a speed range of three floats (speed, upper, lower) and a radius (+0x3C).

The setters (`tiWindDirSetEnabled`, `tiWindDirSetDirection`, `tiWindDirSetPosition`, `tiWindDirSetSpeed`, `tiWindDirSetRange`, `tiWindDirSetRadius` and the same for point winds) assert `"num < DIR_WIND_MAX"` or `"num < POINT_WIND_MAX"` on a bad index. Setting the direction normalizes it and resets the velocity to zero. Setting a speed that differs from the current one resets the phase direction to +1. `tiWindClearTables` clears both tables, `tiWindDisableAll` only clears the enabled bits, and `tiWindDirGet` and `tiWindPointGet` return an entry.

### Oscillation

`tiWindDirAdvance` and `tiWindPointAdvance` move the phase between its bounds:

1. With equal bounds or a speed of 0 the phase stays at the bound called `lower`.
2. Otherwise `next = phase + speed × (lower − upper) × direction`.
3. A value at or below `upper` becomes `upper` with direction +1. A value at or above `lower` becomes `lower` with direction -1.
4. The directional wind sets `velocity = direction × phase × 0.1`, the point wind sets `wave = phase × 0.1`.

The names of the bounds are inverted: `upper` is the smaller value and `lower` the larger one. The phase swings back and forth between them like a pendulum.

The only function that calls the two advance functions is `tiWindAdvanceAll`, and nothing in the source calls `tiWindAdvanceAll`. Without an advance the velocity of a directional wind stays at the zero set by `tiWindDirSetDirection`, and the wave of a point wind stays at the zero it has after loading or after `tiWindClearTables`. As far as the source shows, the wind sources are set up but give no push. The phase stays at its start value too, so the gust is only redrawn when the `upper` bound happens to equal that value.

### The push on a body

`tiWindApplyAll` applies every enabled source to a solver body during the dynamics step. The push is added to the accumulator, so it acts like a force.

- When the phase of a source equals its `upper` bound, the gust of the body is redrawn: `g = (rand % 50) × 0.01 + 0.1` and `gust = g²`, which lies between 0.01 and about 0.348.
- A global directional wind adds `accumulator += velocity × timeStep × gust`, where `timeStep` is the wind factor of the node.
- A directional wind with a radius pushes only within the radius of the source position, and multiplied by `distance / radius`.
- A global point wind pushes along the unit vector from the source to the tip, times `wave × timeStep × gust`, on all three axes.
- A point wind with a radius does the same within the radius, multiplied by `distance / radius`, and only on x and z.

The distance factor makes the push grow towards the edge of the radius and vanish at the source itself. This is the opposite of a usual falloff, but it is what the code computes.

### Who sets the wind

Three paths write the wind tables:

| Path | Source | Notes |
| --- | --- | --- |
| `sdvWindUpdateKeys` in `src/main/sdv.c` | effect sequences | Called from `src/main/seft.c`. It takes one of four wind slots (`sdvWindAcquireSlot`), interpolates the keyframes of the effect and calls the setters with values divided by 100. `sdvWindReleaseSlots` and `sdvWindResetSlots` (also from `src/main/sefSystemReset.c`) disable them again. See [Screen effects](screen-effects.md) and [SDV effects](sdv.md). |
| `tiWindApplySetEntries` in `src/main/TiWindAnim.c` | event wind records | Called by `xevApplyWind` in `src/main/XenoActorEvent.c` for every wind record of the current event. |
| `tiWindAnimUpdate` in `src/main/TiWindAnim.c` | the handle's set | Reads 12 XAC curves per source. No caller. |

`tiWindApplySetEntries(record, frame)` first disables every wind with `tiWindDisableAll`. It then reads the entry count at +0xC, up to eight kinds at +0x10 and eight offsets at +0x30. Kind 51 is a directional wind: `tiWindDirReadAndApply` reads twelve baked values with `tiMotionReadAnimatedValues` (enabled, speed, upper, lower, global, radius, position x, y, z, rotation X, Y, Z), sets the source and turns the unit vector (0, 0, 1) by the rotation (Z, then Y, then X) to get the direction. Kind 52 is a point wind with the first nine of those values. The walk stops when four sources of one kind are used. Because every call starts with `tiWindDisableAll`, only the winds of the last record of an event stay active, the same pattern as the collision records.

`tiWindAnimUpdate(time)` reads the same fields from XAC curves through `xacReadWindDirCurves` and `xacReadWindPointCurves`, in another order (enabled, position 1 to 3, rotation X, Y, Z 4 to 6, speed 7, upper 8, lower 9, global 10, radius 11). A zero enable value disables the source and skips the rest.

```mermaid
flowchart LR
    SEFT["seft.c effect run"] --> UK["sdvWindUpdateKeys<br/>(sdv.c)"]
    EV["XenoActorEvent.c<br/>wind records"] --> AS["tiWindApplySetEntries"]
    AS --> DR["tiWindDirReadAndApply<br/>tiWindPointReadAndApply"]
    UK --> T["tiWindDirTable[4]<br/>tiWindPointTable[4]"]
    DR --> T
    AA["tiWindAdvanceAll<br/>(no caller)"] -.-> T
    T --> AP["tiWindApplyAll<br/>during each dynamics step"]
    AP --> ACC["accumulator of the solver body"]
```

## Parts animation

Map objects and other models without a skeleton animate their sub-parts with parts animation (PAM data). The data sits in the model pack: when the model sub-pack has geometry and a non-zero parts word at +248, the actor binds the parts matrices of the sub-pack with `tiMRPackageSetPartsMat` and the PAM data with `tiMRPackageSetPartsAnimData`. It allocates 12 bytes per animated part as the part states (`pPartsInfo` of the actor, which is +0x134 of the package) and resets them with `xrgPartsResetStates`.

### PAM data

| Offset | Type | Meaning |
| --- | --- | --- |
| +0x08 | s16 | Lower frame limit, used by `tiMRPackageAdvanceAnim`. |
| +0x0A | s16 | Upper frame limit. |
| +0x0C | u32 | `animPartCount`, the number of records. |
| +0x10 | records | One record per animated part. |

A record starts with the id of the part (the index of its matrix), a start time and an end time, followed by a 4-byte curve header and 24 XAC curves. The records have no size field, so every walk over them reads all 24 curves of a record to find the next one (`xacReadJointCurves24` advances the cursor).

### Part states

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x0 | s32 | `flagBits` | Bit 0x1 holds the part at its end time instead of looping. |
| +0x4 | float | `time` | Current time of the part. |
| +0x8 | float | `weight` | Time added per frame (a playback speed). Starts at 1.0. |

`xrgPartsFindState` finds the state of a part by its id and prints `"not found parts anim id %d\n"` when there is none. The setters `XrgPartsSetFlags`, `XrgPartsClearFlags`, `XrgPartsResetFlags`, `XrgPartsSetWeight` and `XrgPartsSetTime` use it and are called from `src/main/xrgObjectParts.c`, where object scripts control the parts of their model through the package at +0x560 of their actor. `xrgPartsResetStates` (called from `src/main/xenoActor.c` and `src/main/xenoActorState.c`) clears the flags, sets each time to the start time of its record and each weight to 1.0.

### xrgPartsAdvance

The actor calls `xrgPartsAdvance(partsMatrices, package)` every frame when the actor has parts data. For each record:

1. The record id selects the matrix `partsMatrices[id]`.
2. The 24 values are read at the time of the part.
3. The matrix is rebuilt only when bit 0 of the word at [3][3] of the matrix is clear. `XenoActorApplyPlacementMatrices` sets that bit when an XST object placement writes a matrix, so a placed matrix wins over the parts animation.
4. The time advances by the weight. At or past the end time it is held at the end (flag 0x1) or set back to the start time.

The 24 values form a transform in the style of a 3D modelling package, with pivots for rotation and scale:

| Values | Use |
| --- | --- |
| 0 to 2 | Translation, applied when not zero. |
| 3 to 5 | Rotation X, Y, Z, applied in the order Z, Y, X, each when not zero. |
| 6 to 8 | Rotation pivot. |
| 9 to 11 | Rotation pivot translation. |
| 12 to 14 | Scale, applied when not (1, 1, 1). |
| 15 to 17 | Scale pivot. |
| 18 to 20 | Scale pivot translation. |
| 21 to 23 | Shear, applied when their sum is not zero. |

The matrix is `T(0..2) × T(9..11) × T(pivot) × R × T(18..20) × T(scale pivot) × Shear × S × T(−scale pivot)`. When the rotation pivot is zero the pivot translation is left out. The rotation pivot is not subtracted again after the rotation, unlike the scale pivot. An exporter can fold that missing term into the scale pivot translation (values 18 to 20), which is a likely reason for the asymmetry. The shear is applied by `tiVu0CurMatrixMulShear` in `src/main/TiVu0.c`, which writes the three values into the cells [1][0], [2][0] and [2][1] of an identity matrix and multiplies the current matrix by it. Its comment calls those cells a translation column, which they are not.

The diagram shows the order of the matrix build of one part.

```mermaid
flowchart LR
    I["identity"] --> T0["translate 0..2"]
    T0 --> T9["translate 9..11"]
    T9 --> P{"pivot 6..8<br/>not zero?"}
    P -->|yes| TP["translate pivot"] --> R1["rotate Z, Y, X"]
    P -->|no| R2["rotate Z, Y, X"]
    R1 --> T18["translate 18..20"]
    R2 --> T18
    T18 --> SP{"scale pivot 15..17<br/>not zero?"}
    SP -->|yes| A["translate pivot<br/>shear, scale<br/>translate -pivot"]
    SP -->|no| B["shear, scale"]
    A --> M["store matrix"]
    B --> M
```

`xrgPartsBuildMatrix` and `XrgReadJointCurves` are single-record versions of the same work and have no caller.

## Node tables and attach points

A model can name points on its skeleton: where a weapon is held, where an effect starts, where a voice comes from. These points are kept in the node table bound with `tiMRPackageSetNodeTable` (the `XAct_Rsrc_EntryTableC` resource of the actor). The table has a format number at +4, a count at +8 and entries from +0x10.

| Format | Entry | Lookup |
| --- | --- | --- |
| below 1.1 | `TiNodeSlot`, 0x1C bytes: matrix index, offset[3], rotation[3] | The key is the index of the entry. |
| 1.1 or above | `TiNodeKey`, 0x20 bytes: id, matrix index, offset, rotation | The first entry with the key as id. |

The source calls the format field `threshold`, but it behaves like a file version that switches between an indexed and a keyed table.

- `tiMRPackageGetNodeMatrix(package, key, out, useGlobal)` builds `global matrix of the bone (or the identity) × translate(offset) × rotate Z, Y, X` and returns 1, or 0 when the key does not exist.
- `tiMRPackageGetNodePoint(package, key, out, useGlobal)` writes the offset with w = 1 and, with `useGlobal`, transforms it by the bone's global matrix.

The actor wraps them in `XenoActorMulMatrix` and `XenoActorMulVector`, which also apply the actor's own matrix. Many systems use these points: effects in `src/main/seft.c` and `src/main/sc_get.c`, scene markers in `src/main/hudPanels.c` and `src/main/sceneStateLayout.c`, plane slots in `src/main/damageNumbers.c`, voice positions in `src/main/battleHudWidgets.c` and battle units in `src/ov02/battle_unit_slots.c`. Keys 0, 2 and 3 appear as constants in those callers.

## Animated cameras

`src/main/TiCameraSolver.c` plays camera animation into the travel block of an `XglCamera` (see [XGL graphics library](xgl.md) for the camera itself).

- `tiCameraReadPose` reads six values with `xacEvalJointPose` (position, then a rotation) and converts the rotation into the Euler angles of the camera with `xglEulerFromRotation`. It asserts `"pData"` and `"pCam"`.
- `tiCameraReadScalar` reads one curve into the field of view and clears the two words after it (`fov_velocity` and `scale`).
- `tiCameraReadAngle` does the same with a value in degrees, converted to radians.
- `tiCameraReadRecord` plays a camera record: a version at +4 (pose and scalar below 1.1, pose and angle from 1.1), a 16-bit frame range at +8 and +0xA and curves from +0xC. No code in the source calls it.
- `tiCameraReadXstTrack` plays the camera element of an XST file. It walks the clusters like `tiMRPackageSelectXstElement`, requires the camera flag (+0x10) to be 1 and the element tag 0x4D414345 (`"ECAM"` in memory order), reads six pose values and one field-of-view value with `tiMotionReadAnimatedValues` from element +0x20, and writes them into the camera. Its error message says `"ECHR"` although the tested tag is `"ECAM"`. No code in the source calls it either.
- `tiCameraFovDegrees(focal, frame)` computes a field of view in degrees from a focal length in millimetres and a frame size in inches: `2 × atan((frame / 2) / (focal × 0.03937)) × 57.29578`. It has no caller.
- `actorShadowEmpty` is empty.

The camera readers of this file are complete but unused by the game code in the source. Camera control in event scenes is described on [Cutscenes](../scripting/cutscenes.md).

## Quaternions

The library has its own small set of vector and quaternion helpers with the prefix `Xrg`. Most live in `src/main/TiPartsAnim.c`, two in `src/main/xgl_cur_matrix.c`. Quaternions are stored as (x, y, z, w).

| Function | What it does |
| --- | --- |
| `XrgScaleVector`, `XrgMultiplyVector`, `XrgAccumulateVector` | Scale, component product and sum of 3D vectors. |
| `XrgInnerVector`, `XrgOuterVector` | Dot and cross product. |
| `XrgQuaternionNormalize` | Normalizes, with 1e-8 as the smallest length. |
| `XrgEulerToQuaternion` | Euler angles to a quaternion. |
| `XrgQuaternionToEuler` | Quaternion to Euler angles, with a 1e-5 guard near the poles. |
| `XrgQuaternionToAxisAngle` | Axis and angle, with a 1e-6 guard for a zero rotation. |
| `XrgAxisAngleToQuaternion` | Axis and angle to a quaternion. |
| `XrgQuaternionCombine`, `XrgQuaternionMultiply` | Products of two rotations. |
| `XrgQuaternionSlerp` | Spherical interpolation. Normalizes both inputs in place. A dot product above 0.99999 returns the start. A dot product below -0.2 negates the start quaternion before interpolating. |
| `XrgQuaternionLerpNormalized` | Linear interpolation followed by a normalization. |
| `XrgQuaternionToMatrix` | Rotation matrix of a quaternion. |
| `XrgMatrixToQuaternion` | Quaternion of a rotation matrix (`src/main/xgl_cur_matrix.c`). |
| `XrgQuaternionFromVectors` | The rotation that turns one unit vector onto another (`src/main/xgl_cur_matrix.c`). Used by the dynamics and the debug bone mesh. |

The slerp takes the shorter path only for a dot product below -0.2. Between -0.2 and 0 it interpolates along the longer arc, which can make a blend between two very different poses swing around the long way. It also changes its inputs, so a caller that passes stored quaternions gets them back normalized.

## Water

Some models carry small water surfaces that ripple. The water code simulates a height field per surface with a discrete wave equation and draws it with VU1 programs.

### Water tables

A model pack has a word `waterFlag` at +0xC0 of its header. When it is not zero, the model drawing code (`src/main/nml_model_set.c`) calls `tiWaterObjectUpdate(header, isPaused)`, and the word is used as the offset of a water table (`TiWaterSub`) from the header. The table starts with the tag `"WAT "` (0x20544157), holds the number of items at +8 and the items from +0x10.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | u32 | `flags` | 0x2 depth pass, 0x4 surface pass, 0x100 set up. |
| +0x04 | s32 | `cell_count` | Cells of the grid. |
| +0x08 | s32 | `cols` | Grid columns. |
| +0x0C | s32 | `rows` | Grid rows. |
| +0x10 | float[4] | `translate` | Position of the surface. |
| +0x24 | float | `rotateY` | Turn of the surface. |
| +0x30 | float[4] | `scale` | Scale of the surface. |
| +0x40 | float | `grid_origin_x` | Grid origin in surface space. |
| +0x48 | float | `grid_origin_z` | |
| +0x50 | float | `cell_spacing` | Distance between cells. |
| +0x54 | float | `wave_speed` | Wave speed. |
| +0x58 | float | `drop_amount` | Depth of a drop. |
| +0x60 | float[2] | `drawPair` | Two values sent to the VU1 program. |
| +0x68, +0x6C | float * | height buffers A and B | Resolved at set-up. |
| +0x70, +0x74 | u32 | height offsets | Offsets of the buffers from the table. |
| +0x78 | u32 | `mask_offset` | Offset of the mask (one float per cell). |
| +0x7C | u32 | `normals_offset` | Offset of the normals (one vector per cell). |
| +0x84 | u8 * | `block` | The table itself. |
| +0x90 | matrix | `transform` | translate × rotate Y × scale. |
| +0xD0 | matrix | `matrix` | The inverse of the transform. |

An item is 0x110 bytes. `tiWaterObjectUpdate` does this every frame for a model with water:

1. `tiWaterRegisterSub` adds the table to `tiWaterSubList` (at most 64 tables per frame, and only tables with the right tag and at least one item). An item that has not been set up gets its buffer pointers, its transform and inverse, and random start heights in range 30 (`tiWatSimRandomizeItem`). Bit 0x100 marks it as set up.
2. When the game is not paused (`gPxyModelRenderStateStorage.pendingFlag` clear), `tiWaterStepSub` runs the rain and one wave step for every item.
3. `pxyRequestTextureCopyPass` asks the renderer for a copy of the frame, which the water uses as its texture.
4. `pxySetDrawCallback(tiWaterDrawAll)` installs the drawing.

### The wave step

`tiWatSimAdvance` in `src/main/ti_wat_sim_update.c` is a two-buffer wave equation. Buffer A holds the current heights and buffer B the previous ones. For each interior cell:

```
c      = wave_speed × 0.111
next   = c² × (up + down + left + right of A) + (2 − 4c²) × A[cell] − B[cell]
B[cell] = next × mask[cell]     (0 where the mask is 0)
```

Right after the new height of a cell, its normal is computed from buffer B: `x = B[left] − B[right]`, `z = B[up] − B[down]`, `y = cell_spacing × 2.25`, each divided by the squared length of the vector. Dividing by the squared length instead of the length makes the normals shorter than 1 on flat water. The neighbours to the right and below are not yet updated when the normal is computed, so the normals mix the new and the old step. After the loop the buffer pointers are swapped (`tiWatSimSwapWords`). The time step argument (1.0 from `tiWaterStepSub`) is not read, so the waves move one step per frame.

A mask value between 0 and 1 damps the waves of a cell, and a mask of 0 keeps the cell flat, so the mask gives the surface its shape. `tiWatSimComputeNormals` in `src/main/TiWatSim.c` is a second normal builder with `y = 2 × cell_spacing`. It has no caller.

### Disturbances

| Function | Effect |
| --- | --- |
| `tiWatSimStepRain` | A shared countdown. At zero, one random interior cell loses `drop_amount × 4` and the countdown restarts at `rand % 20 + 10` updates. The countdown is shared by every item. The initial value is 0, and a second variable `tiWatSimRainInitialCountdown` (17) is not used. |
| `tiWatSimDisturbAt` | Brings a position into grid space (inverse transform, grid origin, cell spacing, with z counted downwards) and, for an interior cell with a non-zero mask, lowers it by `drop_amount` and its four neighbours by half of it. Asserts `"pWater"` and `"pPos"` (`"TiWatSim.euc.c"`). |
| `tiWatSimDisturbAll` | `tiWatSimDisturbAt` on every item of a table. |
| `tiWatSimRandomizeItem` | Each masked cell gets `(rand % range) × 0.01 − range × 0.005` and buffer B is cleared. |
| `tiWatSimRandomizeAll` | The same on every item. |
| `tiWatSimDropAtCursor` | A debug cursor: while L2 (0x100) is held, a random cell is picked on the press and the d-pad moves it, and the cell sinks by `drop_amount` each frame. No caller. |

`tiWatSimStoreSourcePos` and `tiWatSimStoreSecondSourcePos` keep two source positions (`tiWatSimSourcePos`, initially (0, 0, 0, 1), and `tiWatSimSecondSourcePos`). `tiWatSimDefaultSourcePos` is (5, 0, 5, 1). The packet code in `src/main/waterPacketSend.c` reads the source position when it sends the water data.

### Drawing

`tiWaterDrawAll` is the draw callback. In render pass 0 it sends CLAMP_1 and the state template (`tiWaterSendStateTemplate`: the FRAME and TEX0 registers taken from the render state, two window edges in 12.4 fixed point computed as `(centre − span / 2) × 16 − 8` with centres 1824 and 2048, and scissor rectangles of 0..512 by 0..448 and of the camera window), then `tiWaterDrawItem` for each item. Afterwards it empties the table list and resets the packet mode and the texture, matrix and model caches.

`tiWaterDrawItem` sends the frame of the item, its two draw values and its direction (`tiWaterSendFrame`, `tiWaterSendItemPair`, `tiWaterSendDirection`), then one or two passes:

| Pass | Flag | GS state | VU1 program |
| --- | --- | --- | --- |
| surface | 0x4 | CLAMP region 256..510 by 0..222, ALPHA (0, 1, 2, 1, 0x4F), TEX0 of 512 × 512 texels without texture alpha, Z buffer write off | `D_688` with `tiWaterSurfaceGridHeader` |
| depth | 0x2 | CLAMP region 0..254, ALPHA (0, 2, 2, 1, 0x40), TEX0 of 256 × 256 with texture alpha, Z buffer write on | `D_7F0` when `tiWaterDepthProgramSelect` is set, `D_9F0` otherwise (the select is 0) |

The texture of both passes is the copied frame, so the water distorts and tints the picture behind it. The send functions (`tiWaterSendFrame`, `tiWaterSendGrid` and the others) are in `src/main/waterPacketSend.c` and described on [Rendering](../architecture/rendering.md). The VU1 programs are covered on [The PXY model renderer](pxy.md).

The flow of one frame of water is shown below.

```mermaid
sequenceDiagram
    participant M as nml_model_set.c
    participant W as TiWater.c
    participant S as TiWatSim / ti_wat_sim_update
    participant P as pxy renderer
    M->>W: tiWaterObjectUpdate(header, isPaused)
    W->>W: tiWaterRegisterSub (first time: set up, random heights)
    alt not paused
        W->>S: tiWatSimStepRain, tiWatSimUpdate(1.0)
        S->>S: wave equation A,B to B, normals, swap
    end
    W->>P: pxyRequestTextureCopyPass
    W->>P: pxySetDrawCallback(tiWaterDrawAll)
    P->>W: tiWaterDrawAll (pass 0)
    W->>P: state template, then per item: surface and depth passes with VU1 programs
```

### The water test scene

`tiWaterSceneLoop` is the WATER entry of the debug test menu (`src/main/debugTestMenu.c`, see [Debug tools](../game/debug-tools.md)). It loads a landscape (`host0:/home/xeno/work/iwase/E2_MOM04_EVA.pxy` and `.txy`) and an actor into memory from 0xE00000. The actor variable is called `pKosmos`, and the files are `nep.pxy`, `nep.txy`, `nep.xhr` and `kosmos00.xap`, the last one loaded twice (as `XAct_Rsrc_XAP` and `XAct_Rsrc_XAP_Ext2`). The actor gets draw flag 0x01000000, a blend length of 8 and motion 0.

Each frame the scene draws, steers the actor and runs a panel of twelve parameters that L2 switches on and off:

| Index | Label variable | Start value | Step |
| --- | --- | --- | --- |
| 0 | EffectNum | 0 | 1 |
| 1 | Cx | 256 | 1 |
| 2 | Cy | 224 | 1 |
| 3 | AlphaType | 0 | 1 |
| 4 | Alpha | 63 | 1 |
| 5 | Fbp | 0 | 1 |
| 6 | Blur | 10 | 1 |
| 7 | Decrease | 0.01334 | 0.01 |
| 8 to 11 | IntVals | 0, 0, 50, 100 | 1 |

Up and down choose a parameter (the panel shows three lines), triangle adds the step and cross subtracts it, with auto-repeat, or continuously while select is held. The values go to the [screen effect](screen-effects.md) state (`gifStateSetCenter`, `gifStateSetEffectAlpha`, `gifStateSetDecrease`, `gifStateSetFbp`, `gifStateSetBlur`) and the four integer values switch the model sub-windows (`gifStateSetModeParam`), so the panel tunes the glow and blur effect of the scene rather than the water. `tiWaterUpdateSource` moves the actor with the left stick (times 0.001), turns it towards the stick direction (`tiWaterVectorAngle`), disturbs every water table at its position while the stick moves and stores the position as the water source. Cross starts a blend on the actor. Select and start together leave the scene. The model is drawn with the multiply colour (1, 0, 0, 1).

## Debug drawing

### The skeleton

`tiDrawJointDrawActor(actor, globalMatrices, currentMatrix)` draws the skeleton of an actor. `XenoActorDrawMotion` calls it when bit 0x2 of the actor attributes is set. It sets up the GS through the GIF state (TEXFLUSH, ZBUF 0x31000000, TEST 0x30000, and FRAME on `gRenderDisplayBufferBase | 0x80000`), draws the axes of the locator and then a small mesh for every joint, joint2, joint3, skip, dynamics and static node.

The mesh has 16 points. Its corners lie at `±pointExtent` (+0xFA0 of `gTiDrawJointGlobals`), and `tiDrawJointOrientMesh` stretches it along the default translation of the node and turns it with `XrgQuaternionFromVectors` from the axis (1, 0, 0), so each bone is drawn as a spike from its parent towards the node. Joints use the colours (0x60, 0x60, 0xAA) and (0xCC, 0xAA, 0xFF), dynamics nodes (0xAA, 0x60, 0x60) and (0xFF, 0xCC, 0xAA), all with alpha 0xFF. When `pointValue` (+0xFA4) is not zero, every node also gets its axes.

`tiDrawJointDrawAxes(matrix, length)` draws three axes in red (X), green (Y) and blue (Z). `XenoActorSetFocusTarget` uses it at length 1.5 to show the aim target.

The points are transformed (`tiDrawJointTransformPoints`), projected with the camera (`tiDrawJointScreenPoints`, through `xglMatrixStackRTPS`) and handed to `tiDrawJointPackPoints`. That function asserts `"pSrc"` and `"pCol"` and then only counts through the points two at a time. It writes nothing into the packet, so the GS setup is sent but no line reaches the screen. The skeleton view is a debug feature whose drawing core is empty in this build.

### Collision rings

`tiDrawCollisionDrawObjectRing(radius, data, label)` draws a ring that faces the camera: `tiDrawCollisionBuildRing` puts 48 points (24 segments, a step of 0.2618 radians, which is 2π / 24) on a circle in the rotated frame of the active camera, and `tiDrawCollisionDrawRing` transforms, projects and packs them like the skeleton. The actor draws one ring per 0x30-byte item of its hierarchy table when bit 0x4 of its attributes is set (`XenoActorDrawCollisionRings`). The same empty `tiDrawJointPackPoints` packs the ring, so nothing becomes visible. `tiDrawCollisionDummy`, an empty function, lives in `src/main/TiDrawJoint.c` rather than in the collision drawing file.

## Battle camera framing (battleCameraFraming.c)

`src/main/battleCameraFraming.c` belongs to the battle camera. It frames the combatants of a battle:

1. For each of up to eight actor slots, `battleCameraRingEmitOffsetA` (or `battleCameraRingEmitOffsetB`) emits eight vertices on a circle around the slot's offset vector, with the radius of the slot (`actorSlotGetRadius`) and 45-degree steps, into the scratchpad at 0x70000000. Mode 1 uses the offset vectors of kind 1, then kind 0. Mode 2 uses kind 2, then kind 0.
2. `battleCameraFramingMeanCentre` folds all vertices into a box with `cameraAngleBoxGrow` and takes the centre `(accum + sum) × 0.5`.
3. On its first frame, `battleCameraFramingUpdate` places the source on the camera orbit around that centre (`cameraOrbitPosition` with w = 5.0), keeps it above the floor height 0.4, sets the view scale (`cameraViewFitSetMargins(0.85, 0.625)`) and fits the name offset (`cameraViewFitMoveBack`).
4. Every frame it steps a slot index, mixes the header vector with a second vector by `progressCurveQ15A(slotIndex / slotCount × 32768)` with `vector3fLerp`, moves 25 percent of the way after the first frame, and copies the result to the camera sources (`cameraSourcesCopyFromObject`).

`battleCameraFramingUpdate` is called from `src/main/battleMode.c` and `battleCameraRingEmitOffsetB` from `src/main/battleCamShotState.c`. The battle side is described on [Battle engine](../game/battle-engine.md) and the cameras on [XGL graphics library](xgl.md).

## Unused functions

The library contains a number of functions that nothing in the source calls. They show features that were written but not used in this game:

| Function | File |
| --- | --- |
| `tiMRPackageSelectEntryA`, `tiMRPackageIsAnimEntryValid` | `src/main/TiMRPackage.c` |
| `tiMotionSampleJoint`, `tiMotionSampleCurve`, `tiMotionSolveLocatorFromCursor`, `tiMotionSolveJointFromCursor`, `tiMotionSolveFaceFromAnimation`, `tiMotionSlotToMatrix`, `tiMotionTransformToMatrix`, `tiMotionSolveFaceValues`, `tiMotionSolveDynamicsValues`, `tiMotionSolveDynamicsWorld`, `tiMotionSolveDynamicNodes`, `tiMotionAddNodeOffset` | `src/main/TiMotionSolver.c` |
| `tiDynamicsNodeParentIndex`, `tiDynamicsNodeOrientation` | `src/main/ti_dynamics_node.c` |
| `tiGlobalCollSetHandle` (with a set), `tiGlobalCollEvalSubobject` | `src/main/TiDynamicsColl.c` |
| `tiWindAdvanceAll`, `tiWindDirGet`, `tiWindPointGet`, `tiWindClearTables` | `src/main/TiWindBase.c` |
| `tiWindAnimUpdate` | `src/main/TiWindAnim.c` |
| `tiCameraReadRecord`, `tiCameraReadXstTrack`, `tiCameraFovDegrees` | `src/main/TiCameraSolver.c` |
| `xrgPartsBuildMatrix`, `XrgReadJointCurves` | `src/main/TiPartsAnim.c` |
| `tiWatSimComputeNormals`, `tiWatSimDropAtCursor` | `src/main/TiWatSim.c` |

The baked XST format itself is exercised by the XST ANIM entry of the test menu (`XstAnimTestMain` in `src/main/XstAnimTest.c`), which loads `gaignunH01` and `jrH01` models, hierarchies and `.xst` files from the developer host and puts the `.xst` into resource slot 14 of the actor, the word at +0x53C that the actor passes to `tiMRPackageSetXstHeader`.
