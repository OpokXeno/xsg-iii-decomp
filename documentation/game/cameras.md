# The cameras

Every picture of the 3D world is drawn through camera 0 of the current studio of the xgl library. The code on this page decides where that camera stands, where it looks and how wide its lens is. It holds the field camera that follows the player through the maps, the camera that scripts and effect sequences steer during scenes, the shakes laid on top of both, the depth of field, the fading of actors that come between the camera and the player, and the camera of the battle. All of these write the same three values, the position, the rotation and the field of view of the studio camera, and they run in a fixed order once per frame.

The field camera is chosen by the ground under the player. A camera mesh of the map carries a number on each triangle, and the number under the player is the index of one of 40 camera entries. An entry holds one of five motion kinds: the camera rides a path, rides a guide mesh, keeps a fixed offset around the player, stands still and turns toward the player, or holds a fixed shot. The map scripts write the entries with the 26 natives of the owner `cam`. When the player crosses into the zone of another entry, the pose of the old camera is blended into the pose of the new one, with a curve and a length that the script chooses for each pair of cameras.

Scenes take the camera over through five timed channels, which the 7 natives of the owner `effcam` and the camera tracks of the effect sequences drive. Six wave slots add shakes, two focus bands of the camera entry ask the screen effects for a depth of field, and the owner `inv` sets how actors near the lens fade out. The battle uses the same slots and channels, directed by shots that are streams of floats. Scripts write such a shot with the 11 natives of the owner `bcam`.

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/main/game_camera.c` | Start-up of the camera system (`cameraInit`), the three camera slots and their fallbacks (`cameraSlotsSelect`), the camera mode and the frame (`cameraUpdateFrame`, `cameraUpdateMode`, `cameraUpdateAll`), the zone change (`cameraTransitionUpdate`, `cameraEntryProbe`), the table of 40 camera entries, the fallback entry, the table of camera pairs, the capture and restore of the slots, `cameraOrbitPosition` and `cameraAnglesBetween` |
| `src/main/cameraBlend.c` | The blend between two cameras (`cameraBlendStart`, `cameraBlendUpdate`), the progress curves (`cameraCurveProgress` and the two Bezier curves `cameraCurveQuickSlowQuick` and `cameraCurveSmoothStep`), the lerp helpers (`vector3fLerp`, `cameraAnglesLerp`, `floatLerp`) and `floatClamp` |
| `src/main/cameraView.c` | The 7 natives of the owner `effcam` and their table, the distance limiter of the view point (`cameraViewClampDistance`, `cameraDistanceSmooth`, `cameraUpdateRefDistance`), the view direction of a 4:3 picture (`cameraViewportDirection`) and a corner table builder that nothing calls |
| `src/main/cameraTrack.c` | The five timed channels (`cameraTracksUpdate` and the six setters), the indexed setters of the effect sequences, the aim and the axis locks of an entry, motion kind 2, the focus bands (`cameraSourcesRecordDepth`, `cameraSourceSlotsEmit`) and a screen fade helper (`globalFadeStart`) |
| `src/main/cameraModule.c` | The registration of the owner `inv`, the fade of actors near the lens (`cameraActorFalloffUpdate`), the pending save of the slots, motion kinds 1, 3 and 4, the path blocks, the smoothing of the view point and the easing of the path key |
| `src/main/cameraWave.c` | The six camera wave slots (the shakes), the pair view of the battle (`cameraAnimUpdate`) and three functions that map screen points into the space of a scratch window and belong to the window code |
| `src/main/cameraScript.c` | The native `Rat` of the owner `inv`, which sets the two fade distances |
| `src/main/cameraScriptNatives.c` | The 26 natives of the owner `cam`, their table and the registration of the owner |
| `src/main/scriptedCamera.c` | The functions behind the `cam` natives that fill the camera entry a script is editing, and the writers of the pair table |
| `src/main/cameraViewFit.c` | The fit of a set of points into the view (`cameraViewFitMoveBack`) for the battle shots and the closing view of a battle, its helpers, the screen margins (`cameraViewFitSetMargins`) and the angle box of the closing view (`cameraAngleBoxGrow`) |
| `src/main/cameraActor.c` | The camera of the skill board of the main menu: the position of a board cell (`skillBoardCellPosition`) and `skillBoardCameraAttach`, plus two small colour and icon tables of the status windows |
| `src/main/segmentSpline.c` | The path tables of motion kind 1: selecting and compacting a table, sampling it with a Catmull-Rom spline, finding the key of a point, plus the native table of the owner `inv` |
| `src/main/bcam.c` | The battle camera script: the 11 natives of the owner `bcam`, the record buffer and its cursor, and the single-entry shot list that points at the buffer |

### Names in these files

A few names in these files describe something else than the code does. The page uses the names of the source so that a reader can find them, and says what they are.

| Name in the source | What it is |
| --- | --- |
| `gCameraProbeMeshSelector` | The mesh field of the camera probe object (+0x1C). It selects the camera mesh |
| `globalFadeStart(fadeFrames)` as declared in `include/main/cameraTrack.h` | A GLOBAL FADE request. The parameter is the fade length in frames |

## How the parts fit together

Five drivers can move the camera. The field camera works from the camera entries and the zone under the player. The timed channels move single values from a start to an end over a number of frames, for scenes, effect sequences and battle shots. The camera blend moves the whole pose from the old camera to the new one when the field camera changes zone. The waves add a shake on top of whatever the others produced. The battle director adds two views of its own, the pair view and the closing view. A camera mode decides which drivers run in the field, and the battle runs its own update in its place.

All drivers end in the same place. They write through the three pointers of `gCameraSlotPointers`, and at the end of the frame `cameraSyncMove` hands camera 0 of the studio to `xglCameraMove`, which builds the view matrix, the frustum and the clip planes that the drawing code uses (see [Cameras on the xgl page](../libraries/xgl.md#cameras)).

```mermaid
flowchart LR
    subgraph Drivers
        FIELD["field camera<br/>40 entries, 5 motion kinds"]
        BLK["camera blend<br/>between two cameras"]
        TRK["timed channels<br/>effcam, effect tracks, battle shots"]
        WAVE["camera waves<br/>6 shake slots"]
        BAT["battle views<br/>pair view, closing view"]
    end
    FIELD --> SLOTS["camera slots<br/>gCameraSlotPointers<br/>position, rotation, fov"]
    BLK --> SLOTS
    TRK --> SLOTS
    WAVE --> SLOTS
    BAT --> SLOTS
    SLOTS -->|"state 4"| STUDIO["studio camera 0"]
    SLOTS -->|"other states"| FALL["private fallbacks"]
    STUDIO --> MOVE["cameraSyncMove<br/>xglCameraMove"]
    MOVE --> DRAW["models, effects, culling"]
    STUDIO --> FOC["focus bands<br/>DOF filters"]
    STUDIO --> FADE["actor falloff<br/>actors near the lens"]
```

## The three camera slots

Everything that moves the camera writes three values through the table `gCameraSlotPointers` (three pointers at 0x3E3350). In the source the slots are the fields `position`, `angles` and `fovSlot` of `CameraSlotPointers`. They are the position, the rotation and the field of view of a studio camera.

| Slot | Pointer | Field of the studio camera | Contents |
| --- | --- | --- | --- |
| 0 | `gCameraSlotPointers[0]` | `travel.position` at +0xD0 | The camera position (x, y, z, w) |
| 1 | `gCameraSlotPointers[1]`, also `gCameraAnglePointers[0]` | `travel.rotation` at +0xA0 | Pitch (x), yaw (y) and roll (z) in radians. Code that aims the camera with `cameraAnglesBetween` also leaves the distance to the target in w |
| 2 | `gCameraSlotPointers[2]`, also `gCameraLerpTargets[0]` | `travel.fov` at +0x94 | The vertical field of view in radians. The default is 0.6981312 (40 degrees) |

The offsets are those of the camera record of xgl, whose travel block starts at +0x90 (see [The travel block](../libraries/xgl.md#the-travel-block)). The second and third pointers carry their own names in the source because the three names share the same twelve bytes.

`cameraSlotsSelect` sets the three pointers. It runs at the start of `cameraUpdateFrame`, at the start of the battle update and when the battle state is reset. When camera 0 of the studio is in state 4, the state of a camera that the game drives, the pointers lead into the studio camera. In any other state they lead into private fallbacks: the 16-byte `gCameraFallbackPos` (0x557A60), the 16-byte `gCameraFallbackAngles` (0x557A70) and the float `gCameraDefaultFov` (0x550810, value 0.6981312). Every camera function therefore keeps working while a debug camera or a test program owns the studio camera, but its output lands in the private copies and does not reach the picture. The states of a camera are listed in [Camera states](../libraries/xgl.md#camera-states).

`cameraSetStudioState(0)` puts camera 0 into state 4. A nonzero argument puts it into state 2, the free camera on the controller. Only `cameraInit` calls it, with 0. Two other places force state 4 directly: `sbStudioCameraReset` in `src/main/sb_natives.c` and the battle reset `battleResetState` in `src/main/battleMode.c`.

```mermaid
flowchart TD
    A["cameraSlotsSelect"] --> B{"studio camera 0<br/>cameraState == 4?"}
    B -- yes --> C["slot 0 = camera +0xD0 position<br/>slot 1 = camera +0xA0 rotation<br/>slot 2 = camera +0x94 fov"]
    B -- no --> D["slot 0 = gCameraFallbackPos<br/>slot 1 = gCameraFallbackAngles<br/>slot 2 = gCameraDefaultFov"]
    C --> E["camera code writes the picture camera"]
    D --> F["camera code writes private copies<br/>the picture does not change"]
```

## Start-up

A field scene registers its natives in `gameSetupSceneNatives` (`src/main/gameScene.c`, see [Events](../scripting/events.md)). The order there is `sbNativeOwnersInit`, `cameraInitModule`, `cameraInit`, then the movie, the `id` natives and the rest. Right after the registrations the scene creates the player slot and passes its actor to `cameraSetCurrent`, so the field camera follows the player actor and no other. The battle test of the battle overlay (`src/ov02/test.c`) calls `cameraInit` too, and the native owners of a battle scene include `bcam` (see [Registration in the battle](../scripting/natives.md#registration-in-the-battle)).

`cameraInitModule` sets the two fade fractions to 0.31 and 0.62 (`cameraFalloffFractionsSet`), resets the fade value of the actors of the display models of kind 0x8006 to 1.0 (`cameraActorFalloffReset`) and registers the owner `inv` with its single native `Rat` (see [Actors in front of the camera](#actors-in-front-of-the-camera)).

`cameraInit` resets everything else, in this order.

1. It clears the 0x30-byte mode block `gCameraModeState`, then sets the previous camera index to -1 and the mode to 1, the field camera.
2. It clears 0x2D10 bytes from `gCameraBlock`. That covers the 40 camera entries (0x2080 bytes) and the 3216-byte pair table `gCameraSlotPairs` right behind them, including the roll offset of `RotZ` in its last word.
3. It forgets the current camera actor (`cameraSetCurrent` is called again by the scene).
4. It initialises the 0x30-byte probe object `gCameraProbe` with `mapCollisionObjectInit`, clears its two triangle pointers and sets its behaviour bits to 0x4C00.
5. `cameraMeshSelect(-1)` looks for the first record group of type 0x600 of the map. When the map has one, its address goes into the mesh field of the probe object. That is the camera mesh (see [Camera zones](#camera-zones)).
6. It sets the studio camera to state 4 and selects the slots.
7. It registers the three owners `cam`, `effcam` and `bcam` (`cameraRegisterNativeOwner`, `cameraRegisterEffcamNatives`, `cameraRegisterBcamNatives`).
8. `cameraPathBlocksSelect` keeps the first record group of type 0xC00 in `gCameraPathBlocks`. It is the list of path blocks of motion kind 1.
9. `cameraAuxReset` resets the guide probe object (`mapProbeObjectReset`), `cameraBlendClear` ends any blend, `cameraPendingClear` forgets a saved pose, `cameraTablesClear` stops the timed channels and `cameraWaveSlotsClear` stops the camera waves.
10. It writes the default pair of the pair table: curve 6 and 0 frames, an immediate cut.

`mapRecordGroupFind(type, id)` (see [Group types](maps-and-collision.md#group-types)) finds an entry of a record group of the current map block. An id of -1 takes the first one. It allocates nothing.

```mermaid
sequenceDiagram
    participant S as gameSetupSceneNatives
    participant M as cameraInitModule
    participant I as cameraInit
    participant MAP as map record groups
    participant VM as native registry
    S->>M: fade fractions 0.31 and 0.62
    M->>VM: owner inv (Rat)
    S->>I: reset
    I->>I: mode 1, previous index -1, clear entries and pairs
    I->>MAP: mapRecordGroupFind(0x600, -1)
    MAP-->>I: camera mesh for the probe
    I->>VM: owners cam, effcam, bcam
    I->>MAP: mapRecordGroupFind(0xC00, -1)
    MAP-->>I: path block list
    I->>I: clear blend, pending save, channels, waves
    I->>I: default pair = curve 6, 0 frames
    S->>I: cameraSetCurrent(player actor)
```

### The memory of the camera system

The camera code keeps its state in fixed globals. The table lists them by address.

| Address | Name | Size | Contents |
| --- | --- | --- | --- |
| 0x3E30F8 | `gBattleRecordBuffer` | 0x180 | The shot recorded by the `bcam` natives |
| 0x3E3278 | `gBattleRecordBufferBaseStorage` | 8 | The shot record that points at the buffer: its base and its name |
| 0x3E3280 | `gBattleTextCandidateIds` | 8 | The shot list with that single shot |
| 0x3E3288 | `gBattleRecordPayloadWords` | 8 words | Payload sizes of the record types |
| 0x3E32A8 | `gBcamNativeMethods` | 12 rows | The `bcam` native table |
| 0x3E3350 | `gCameraSlotPointers` | 3 pointers | The three camera slots |
| 0x3E3360 | `gCameraFallbackEntry` | 0xD0 | The entry used when a zone has no entry |
| 0x3E3430 | `gCameraModeState` | 0x30 | Mode, current and previous camera index |
| 0x3E3460 | `gEffcamNativeTable` | 8 rows | The `effcam` native table |
| 0x3E34C0 | `gCameraCornerTables` | 0x100 | Output of the unused corner table builder |
| 0x3E35C0 | `gCameraNativeMethods` | 28 rows | The `cam` native table |
| 0x3E3710 | `cameraTable` | 0xC0 | The state of the timed channels |
| 0x3E37D0 | `cameraStagingVector` | 0x10 | The point the look-at channel aims at, also the pivot of the orbit |
| 0x3E37E0 | `gCameraCurveKinds` | 6 words | Curve kinds of the effect sequence keys |
| 0x3E37F8 | `gGlobalFadeCmd` | 6 words | The GLOBAL FADE payload of `globalFadeStart` |
| 0x3E3810 | `gCameraOrbitPivot` | 0x10 | The point (0, 0, 0, 1) used to build the view direction |
| 0x3E3820 | `gCameraFalloffFractions` | 2 floats used | The near and far fade fractions |
| 0x3E3E50 | `gSegmentKeySearchRecord` | 0x50 and more | The search record of the path key |
| 0x3E3F00 | `gCameraOffsetNativeMethods` | 2 rows | The `inv` native table |
| 0x550810 | `gCameraDefaultFov` | 4 | The fallback field of view |
| 0x550844 | `gEditedCameraEntry` | pointer | The camera entry that a script is editing |
| 0x550848 | `cameraPendingFlag` | word | 1 while a saved pose waits for its restore |
| 0x55084C | `gCameraPathBlocks` | pointer | The list of path blocks (group 0xC00) |
| 0x550850 | `gCameraViewFitMarginX`, `gCameraViewFitMarginY` | 2 floats | The screen margins of the framing fit |
| 0x550858 | `gCameraLastLookAtActorSlot` | word | The look-at actor of the last pair view |
| 0x55138C | `gBattleRecordCursor` | pointer | The write cursor of the shot buffer |
| 0x551390 | `gCameraSavedFloat` | 4 | Saved field of view of the slot capture |
| 0x551394 | `gCurrentCameraSlot` | pointer | The actor the field camera follows |
| 0x551398 | `gCameraTargetFloat` | 4 | The start field of view of a blend |
| 0x55139C | `gCameraSmoothedDistance` | 4 | The smoothed lead distance |
| 0x5513A0 | `gCameraRefDistance`, `gCameraRefScale` | 2 floats | Distance from the view point to the camera and field of view of the last frame |
| 0x5513B8 | `sCameraPendingFloat` | 4 | Saved field of view of the pending save |
| 0x5513BC | `sCameraEaseLast` | 4 | The eased path key of the last frame |
| 0x5513D4 | `gSegmentPointTable` | pointer | The selected path table |
| 0x557A60 | `gCameraFallbackPos`, `gCameraFallbackAngles` | 16 each | The private slots used outside state 4 |
| 0x557A80 | `gCameraSavedPos`, `gCameraSavedAngles` | 16 each | The slot capture around other screens |
| 0x557AA0 | `gCameraBlock` | 0x2080 | The 40 camera entries |
| 0x559B20 | `gCameraSlotPairs` | 3216 | The pair table, the pair of the last blend and the `RotZ` roll offset |
| 0x55A7B0 | `gCameraProbe` | 0x30 | The probe object of the field camera. Its field +0x1C is also named `gCameraProbeMeshSelector` |
| 0x55A810 | `gCameraBlendState` | 8 used | The blend that is running |
| 0x55A820 | `gCameraBlendStartPosition`, `gCameraBlendStartAngles` | 16 each | The start position and rotation of the blend |
| 0x55A840 | `gCameraPendingView` | 16 | The stored point of the view point limiter |
| 0x55A860 | `gCameraPendingPosition`, `gCameraPendingAngles` | 16 each | The clean pose of the pending save |
| 0x55A880 | `gCameraSmoothPosition` | 16 | The smoothed view point of the last frame |
| 0x55A8A0 | `gCameraWaveSlotArray` | 0x240 | The six camera wave slots |

## Camera modes and the frame

### The mode block

`gCameraModeState` (0x3E3430, 0x30 bytes) holds three signed bytes. The rest of the block is never used.

| Offset | Source name | Meaning |
| --- | --- | --- |
| +0x00 | `modeId` | The camera mode (see below) |
| +0x01 | `cameraIndex` | The index of the camera entry in use this frame, the camera number found under the player |
| +0x02 | `previousCameraIndex`, also `gCameraPreviousIndex` (0x3E3432) | The index used in the previous frame, or -1 after a cut |

The previous index has a second job. Several functions read -1 there as "the camera was just cut": the blend between cameras does not start, the view point limiter and the smoothing restart from the current position, and the path key restarts without easing. It becomes -1 in three ways: `cameraInit`, the native `Cfcam` with mode 1, and the native `MovSignal`. At the end of every field frame `cameraStorePreviousIndex` copies the current index into it again, so a cut lasts exactly one frame.

### The camera modes

The mode is set only by the script native `Cfcam` (`cameraSetMode`).

| Mode | Name used here | Per-frame work |
| --- | --- | --- |
| 0 | Off | None. The camera keeps the pose it has, and the slots are still selected |
| 1, and any value other than 0 and -1 | Field camera | `cameraUpdateMode` |
| -1 | Track camera | `cameraUpdateAll`. Only the timed channels, the waves and a running blend move the camera |

The mode starts at 1 after `cameraInit`. Mode -1 is the mode of scenes that place the camera themselves with the `effcam` natives, and `Cfcam` with mode -1 also clears the timed channels so the scene starts from a clean state. In mode -1 the actor falloff is switched off too (see [Actors in front of the camera](#actors-in-front-of-the-camera)).

```mermaid
stateDiagram-v2
    [*] --> Field: cameraInit (mode 1)
    Field --> Track: Cfcam(-1)<br/>channels cleared
    Track --> Field: Cfcam(1)<br/>previous index -1
    Field --> Off: Cfcam(0)
    Off --> Field: Cfcam(1)
    Track --> Off: Cfcam(0)
    Off --> Track: Cfcam(-1)
    Field --> Field: MovSignal<br/>one-frame cut
```

`cameraUpdateFrame` runs once per frame inside `gameLoopSceneUpdate` (`src/main/gameLoop.c`), after the actors have moved (`XenoActorDoit`) and before the effects (`sefFrameUpdate`). It is timed as the camera entry of the profile (see [The scene update](field.md#the-scene-update)). It always selects the slots. When the mode is 0 or no current actor is set it stops there. Otherwise it runs the update of the mode and calls `cameraSyncMove`.

### The field frame

In mode 1 `cameraUpdateMode` runs these steps.

1. `cameraCurrentFlagged` tests bit 0x100 of the word at +0x6C4 of the current actor. When it is set, nothing else runs and the camera keeps its pose for this frame (see [Freezing the camera](#freezing-the-camera)).
2. `cameraTransitionUpdate` probes the camera mesh under the player, chooses the camera entry, copies the player position into it and starts a blend when the entry changed (see [Camera zones](#camera-zones) and [Changing cameras](#changing-cameras)).
3. `cameraPendingRestore` removes the shake of the last frame.
4. `cameraObjectUpdate` runs the entry: the view point limiter, the smoothing, the motion kind and the distance for the next frame (see [One frame of an entry](#one-frame-of-an-entry)).
5. `cameraPendingSave` stores the clean pose.
6. `cameraWaveSlotsUpdate` steps the camera waves and adds their offsets.
7. When the roll offset set by the native `RotZ` is not 0, it is added to the roll.
8. `cameraBlendUpdate` continues a blend between two cameras.
9. `cameraStorePreviousIndex` stores the current index as the previous index.
10. When the centre of one of the two focus bands of the entry is not 0, `cameraSourcesRecordDepth` requests the depth of field filters (see [Focus](#focus)).

`cameraUpdateFrame` then calls `cameraSyncMove`. Because the blend of step 8 runs after the waves, a shake is blended like the rest of the pose while a change of camera is running.

```mermaid
sequenceDiagram
    participant L as gameLoopSceneUpdate
    participant F as cameraUpdateFrame
    participant T as cameraTransitionUpdate
    participant O as cameraObjectUpdate
    participant W as cameraWaveSlotsUpdate
    participant B as cameraBlendUpdate
    participant X as xglCameraMove
    L->>F: after XenoActorDoit
    F->>F: cameraSlotsSelect
    F->>F: frozen? (actor +0x6C4 bit 0x100)
    F->>T: probe the camera mesh under the player
    T-->>F: entry index, blend started on a change
    F->>F: cameraPendingRestore
    F->>O: run the entry of the index
    F->>F: cameraPendingSave
    F->>W: add the waves
    F->>F: add the RotZ roll offset
    F->>B: continue the blend
    F->>F: previous index = current index
    F->>F: focus bands to DOF filters
    F->>X: cameraSyncMove
```

### The track frame

In mode -1 `cameraUpdateAll` is shorter: restore, `cameraTracksUpdate` (see [The timed channels](#the-timed-channels)), save, waves and the blend update. It does not probe the camera mesh, does not touch the camera entries and does not copy the camera index, so the previous index keeps the value it had when the track camera started. The blend update matters in this mode for the blend that `Cfcam` can start (see [A blend started by Cfcam](#a-blend-started-by-cfcam)).

### The pending save

A shake must not accumulate from frame to frame, so the camera system keeps a clean pose and puts the shake on top of it for one frame only.

- `cameraPendingSave` copies the position and the rotation into `gCameraPendingPosition` and `gCameraPendingAngles` and the field of view into `sCameraPendingFloat`, and sets `cameraPendingFlag`. It does nothing while a save is already pending.
- `cameraPendingRestore` copies the saved values back into the slots and clears the flag. It does nothing when no save is pending.
- `cameraPendingClear` clears the flag without restoring, which drops the saved pose.

Each frame therefore removes the shake of the last frame, moves the clean pose, saves it and lets the waves change the slots. `cameraWaveSlotsUpdate` calls `cameraPendingSave` again before each active wave, which does nothing when the frame already saved. The setters of the timed channels (`cameraRotationSet`, `cameraPositionSet`, `cameraFovSet`, `cameraRollSet`) and the battle update start with a restore too, so that a value a script reads or blends from is the clean value and not the shaken one. The resets of the scene (`sbStudioCameraReset`) and of the battle (`battleResetState`) drop the saved pose with `cameraPendingClear`.

```mermaid
flowchart LR
    A["slots hold<br/>clean pose + last shake"] --> R["cameraPendingRestore<br/>slots = clean pose"]
    R --> M["drivers move the pose"]
    M --> S["cameraPendingSave<br/>store the clean pose"]
    S --> W["waves add the shake"]
    W --> D["picture uses<br/>clean pose + shake"]
    D --> A
```

### Saving the camera around other screens

`cameraCaptureOrRestoreSlots(1)` copies the three slots into `gCameraSavedPos`, `gCameraSavedAngles` and `gCameraSavedFloat`. The same function with 0 writes them back. The game wraps every screen that uses the studio camera for itself between these two calls, so the field camera comes back exactly where it was.

| Caller | Screen in between |
| --- | --- |
| `src/main/gameScene.c`, TRIANGLE in the field | The main menu (`mainMenuRun`, see [Main menu](main-menu.md)) |
| `scriptOpenMenu` in `src/main/partyNatives.c` | The main menu opened by a script |
| `scriptOpenShop` in `src/main/partyNatives.c`, the native `OpenShop` | The shop (`shopOpenGuarded`, see [Shop](shop.md)) |
| `src/main/terminalObject.c`, a save point or a shop point | The save screen (`saveScreenRun`) or the shop |

`cameraStepPending` is the same capture and restore under another name. `gameRunBattle` in `src/main/gameScene.c` uses it around `battleRequestRun`, the restart of the scripts after a soft reset.

## Camera zones

The field camera needs to know which of its 40 entries to use. It asks the map with a probe, the same collision probe that keeps actors on the ground (see [The probe](maps-and-collision.md#the-probe-unducheck)), run on a collision object of its own.

### The camera probe

`gCameraProbe` (0x55A7B0) is a full 0x30-byte collision object. The source declares its first 28 bytes as `gCameraProbe` and the last 20 as `gCameraProbeMeshSelector`, so the word that `cameraMeshSelect` writes at 0x55A7CC is the field +0x1C of the object, the mesh to probe (see [The collision object](maps-and-collision.md#the-collision-object)). Its behaviour bits are 0x4C00.

| Bit | Effect on the camera probe |
| --- | --- |
| 0x4000 | Every probe is a full search of the mesh. The probe never walks from the triangle of the last frame |
| 0x0800 | Class walls and keep-off blocks are ignored |
| 0x0400 | After the search, the kind is taken from the camera area meshes |

The mesh of the probe is the first record group of type 0x600 of the map when the map has one, and the main floor (the first mesh of group 0x100) when it has none, because a mesh field of 0 means the main floor. The native `Chgid(id)` calls `cameraMeshSelect(id)` again and switches the probe to the 0x600 group with that keep id. When no group has that id, the field keeps its old value. These meshes are the **camera meshes**: walkable copies of the ground whose triangles carry camera numbers instead of floor kinds.

The camera area meshes (record groups 0x04xx) are tested after the search (see [Camera areas](maps-and-collision.md#camera-areas-0x400)). Each one has a box, and for every area mesh whose bit is set in the mask of the map, the probe looks for a triangle of that mesh that contains the point. The kind of the last such triangle replaces the kind of the camera mesh. The native `camxid(n, value)` of the `id` owner sets or clears bit n - 1 of that mask, so a script can switch whole camera areas off and on, for example to give a room another camera after an event (see [The id natives](maps-and-collision.md#the-id-natives)).

### From the probe to an entry

`cameraEntryProbe` runs the probe (`UnduCheck` with no movement) at the position of the player actor, the 16 bytes at +0x20 of the actor, and returns the low byte of the kind (+0x24 of the probe object). That byte is the **camera number**. `cameraTransitionUpdate` then works as follows.

1. The camera number becomes the current index of the mode block.
2. `cameraGetEntry` returns entry n of `gCameraBlock` for 0 to 39 and null for any other number. When there is no entry or the entry is empty (motion kind 0), `gCameraFallbackEntry` takes its place.
3. The player position is copied twice into the chosen entry, as the view point at +0x40 and as the track point at +0xA0. This happens every frame, so both points always start from the current player position.
4. When the previous index is not -1 and differs from the current one, a blend between the two cameras is started (see [Changing cameras](#changing-cameras)).

`cameraPendingEntry`, used by `cameraUpdateMode` right after, returns the same entry: the entry of the current index, or the fallback entry when its first byte is 0. It does not test for a missing entry, so a camera number of 40 or more in the map data would make it read the byte at address 0.

```mermaid
flowchart TD
    A["player actor +0x20 position"] --> B["UnduCheck with gCameraProbe<br/>full search, bits 0x4C00"]
    B --> C["camera mesh<br/>first group 0x600, or the main floor"]
    C --> D["kind of the triangle under the point"]
    D --> E{"enabled camera area mesh<br/>(group 0x04xx, camxid mask)<br/>contains the point?"}
    E -- yes --> F["kind = kind of the area triangle"]
    E -- no --> G["kind of the camera mesh stays"]
    F --> H["camera number = low byte of kind"]
    G --> H
    H --> I{"entry 0..39 with<br/>motion kind not 0?"}
    I -- yes --> J["use entry n"]
    I -- no --> K["use gCameraFallbackEntry"]
```

### Freezing the camera

The first test of the field frame reads bit 0x100 of the word at +0x6C4 of the player actor. The collision object of an actor sits at +0x6A0 of its record, so this word is the kind (+0x24) of the player's own collision object: the kind code of the floor triangle the player stands on after the last movement probe. A floor triangle whose kind code has bit 0x100 set therefore freezes the field camera while the player stands on it. Nothing runs in that frame, not even the probe of the camera mesh or the copy of the camera index, and the camera keeps its last pose. Which floors of the game use the bit is a question of the map data (see [Kind codes](maps-and-collision.md#kind-codes)).

## Camera entries

A camera entry is a record of 0xD0 bytes that describes one field camera. The 40 entries lie in `gCameraBlock` (0x557AA0). The map scripts create them with the natives of the owner `cam` when the place starts, and the camera mesh decides which one is in use.

### Editing an entry from a script

The natives of `cam` do not take an entry number, except the first one. A script opens an entry, writes its fields and closes it.

1. `Start(n, kind)` calls `cameraEntryOpen(n - 1, kind)`. Entry n - 1 becomes the edited entry (`gEditedCameraEntry`), `scriptedCameraSetupInit` fills it with its defaults, and when kind is 1 to 5 it becomes the motion kind. Any other kind leaves the motion kind at 0, which leaves the entry empty. A number outside 1 to 40 gives no entry, and the natives after it do nothing.
2. The natives that follow write the fields of the edited entry (see [The cam natives](#the-cam-natives)). All of them except `Line` test first that an entry is being edited.
3. `Exit()` forgets the edited entry.

The entries are read by the field camera in the next frames. A script can rewrite an entry at any time, for example to move a fixed camera during an event. The previous contents of the entry are lost with each `Start`, because the defaults are written first.

```mermaid
sequenceDiagram
    participant S as place script
    participant N as cam natives
    participant E as camera entry n-1
    S->>N: Start(n, kind)
    N->>E: scriptedCameraSetupInit (defaults)
    N->>E: motion kind = kind (1 to 5)
    S->>N: Pos, AngXYZ, Pers, Len, Act, Limit, Lock*, Front, Mode, Line, FocusA, FocusB
    N->>E: write fields (values / 100, angles to radians)
    S->>N: Exit()
    N->>N: edited entry = none
    Note over E: read every frame while<br/>the player is in zone n-1
```

### The entry layout

The source describes the entry with three overlapping structures, a camera object (`CameraObject`), a scripted camera (`ScriptedCamera`) and an object transform (`ObjectTransform`) that starts at +0x10. The table combines them with offsets from the start of the entry. The native column names the `cam` native that writes the field.

| Offset | Type | Field | Native | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | s8 | motion kind | `Start` | 0 for an empty entry, 1 to 5 select the motion |
| +0x04 | f32 | lead distance (`leadDistance`, `distance`) | `Front` | The lead or trail of the view point (see [The view point](#the-view-point)) |
| +0x10 | Vector4 | camera position | `Pos` | The fixed position of kinds 4 and 5. Kinds 1 to 3 compute it each frame |
| +0x20 | f32 | pitch | `AngXYZ`, `AngYZ` | The rotation about x. Kinds 1 to 4 compute it each frame |
| +0x24 | f32 | yaw | `AngXYZ`, `AngYZ` | The rotation about y. Kinds 1 to 4 compute it each frame |
| +0x28 | f32 | roll | `AngXYZ`, `AngYZ` | The rotation about z. Kinds 1 and 4 keep it, kinds 2 and 3 copy it from +0x88 each frame |
| +0x2C | f32 | | | Set to 1.0 each time the aim is computed |
| +0x30 | f32 | field of view | `Pers` | In radians. The default is 0.6981312 (40 degrees) |
| +0x40 | Vector4 | view point | | The point the camera aims at. Starts each frame as the player position |
| +0x50 | f32 x2 | pitch limits | `Limit` | Minimum and maximum pitch of the aim |
| +0x58 | f32 x2 | yaw limits | `Limit` | Minimum and maximum yaw of the aim |
| +0x60 | u8 x3 | axis lock flags | `LockX`, `LockY`, `LockZ` | Set to 1 by the native |
| +0x64 | f32 x3 | locked values | `LockX`, `LockY`, `LockZ` | The fixed x, y and z of the camera position |
| +0x70 | Vector4 | look-at offset (`lookAtOffset`) | `Act` | Added to the view point by kinds 1 to 4 |
| +0x80 | f32 x2 | fixed pitch and yaw | `AngXYZ` | The direction of the offset of kind 3 and of the guide line of kind 2 |
| +0x88 | f32 | fixed roll | `AngXYZ` | The roll that kinds 2 and 3 copy to +0x28 |
| +0x8C | f32 | | `AngXYZ` | The w of the copied angle block, not read |
| +0x90 | f32 | offset length (`offsetLength`) | `Len` | The distance of kind 3 and the radius of kind 2 |
| +0x94 | s16 | record id (`recordId`) | `Line`, `CamID` | The path block of kind 1 or the guide mesh of kind 2. 9999 means none |
| +0x96 | u8 | flags (`flags`) | `Mode` | Bit 0 makes kind 1 aim along the first path |
| +0xA0 | Vector4 | track point | | A copy of the player position. Kind 1 looks up its path key here and the focus bands start here |
| +0xB0 | 12 bytes | focus slot 0 | `FocusA` | The band in front of the focus centre (see [Focus](#focus)) |
| +0xBC | 12 bytes | focus slot 1 | `FocusB` | The band behind the focus centre |

`AngYZ` writes 0 into the pitch and stores the yaw and the roll. `AngXYZ` stores all three and copies the whole 16-byte block from +0x20 to +0x80. Kinds 2 and 3 read their fixed direction from +0x80, so for them only `AngXYZ` sets the direction. All angles are given to the natives in hundredths of a degree and stored in radians (a factor of 0.017453279 after the division by 100).

### The defaults of a new entry

`scriptedCameraSetupInit` (in `src/main/gs_packet_setup.c`) clears the 0xD0 bytes and writes these values. The two focus lengths depend on bit 0x100 of the flag word of the display model with key 0, the player model (`rgDispModelHasFlag100`). The display model with key 0 is the player slot itself, and `playerSlotCreate` in `src/main/playerSpawner.c` sets its flag 0x100 when the leader has character flag 0x800, that is when the leader is an E.S. The ten times longer bands are therefore those of an E.S., which is about five times as large as a person (see [The E.S. and the scale](field.md#the-es-and-the-scale)).

| Field | Default |
| --- | --- |
| Pitch and yaw limits | -3.1415904 to 3.1415904 for both |
| Field of view | 0.6981312 (40 degrees) |
| Record id | 9999 (none) |
| Focus slot 0 | Centre 0, alpha byte 0xC0 (-64 as a signed byte), 1 pass, 2 filters, length 0.3 (3.0 with the model flag) |
| Focus slot 1 | Centre 0, alpha byte 95, 1 pass, 2 filters, length 1.0 (10.0 with the model flag) |
| Everything else | 0: position, angles, view offset, axis locks, lead distance, offset length, flags |

### The fallback entry

When the camera number has no entry, `gCameraFallbackEntry` (0x3E3360) is used. It is a full entry in initialised data.

| Field | Value |
| --- | --- |
| Motion kind | 3, a fixed offset around the view point |
| Pitch | -0.4363 (-25 degrees), overwritten by the aim each frame |
| Field of view | 0.6981 (40 degrees) |
| Pitch and yaw limits | -565.49 to 565.49 (180 times pi), so the aim is never clamped |
| Look-at offset | (0, 1, 0, 0): the aim point is 1 unit above the player position |
| Fixed pitch and yaw | -0.4363 and 0 |
| Fixed roll | 0 |
| Offset length | 10.0 |
| Record id | 0 |
| Focus slots | All zero, so no depth of field |

The camera therefore stands 10 units from a point 1 unit above the player, in the direction of +z turned by -25 degrees about the x axis. With the rotation convention of the math helpers (see [Axes, headings and pitch](../libraries/math.md#axes-headings-and-pitch)) that is about 4.2 units higher and 9.1 units farther along +z. The camera keeps this world direction whatever the player does, and it is the camera of every place whose script defines no entry for the zone the player is in.

### One frame of an entry

`cameraObjectUpdate` runs the same steps on the chosen entry every field frame.

1. `cameraViewClampDistance` applies the lead distance to the view point (see [The view point](#the-view-point)).
2. `cameraPositionSmooth` moves the view point 25 percent of the way from its smoothed position of the last frame.
3. The motion of the entry kind runs (see [Motion kinds](#motion-kinds)). All five end with `cameraSourcesCopyFromObject`, which copies the camera position (+0x10), the rotation block (+0x20) and the field of view (+0x30) of the entry into the three slots.
4. `cameraUpdateRefDistance` stores the distance between the view point and the new camera position in `gCameraRefDistance` and the field of view in `gCameraRefScale`, for the lead distance of the next frame.

### The view point

The view point (+0x40) is the point the camera aims at. It starts every frame as the player position, so everything done to it is recomputed from the player each frame. Three things change it before the aim is computed: the lead distance, the smoothing and the look-at offset.

#### The lead distance

The native `Front` sets the lead distance at +0x04. `cameraViewClampDistance(view, distance)` keeps a stored point in `gCameraPendingView` and works as follows.

1. When the previous index is -1 (a cut), the stored point becomes the view point.
2. When the distance is 0, nothing else happens.
3. Otherwise `cameraDistanceSmooth` turns the distance into a world length s (below), and the function builds the direction from the view point to the stored point and its length.
4. When the stored point is farther than s, it is pulled to the point at distance s on that line, and the length becomes s. So the stored point trails the player on a leash of length s, and stays still while the player moves inside the leash.
5. A positive distance moves the view point by that length away from the stored point, which puts it ahead of the player in the direction of the movement. A negative distance replaces the view point with the stored point, which makes the camera aim at a point that trails the player.

`cameraDistanceSmooth(distance)` scales the distance by the size of the picture. It builds the direction of the corner of a 4:3 view with the field of view of the last frame (`cameraViewportDirection`: x = 4/3, y = 1, z = -1/tan(fov/2), normalised). The target length is |distance| times x times the distance of the last frame divided by -z, which is |distance| times the half width of the picture at the distance of the view point. So a lead distance of 0.5 means half of the half width of the picture. The returned length moves half of the way to that target in each frame (`gCameraSmoothedDistance`), and a cut resets it to 0, so the lead grows in over a few frames.

#### The smoothing

`cameraPositionSmooth` keeps the smoothed point of the last frame in `gCameraSmoothPosition`. After a cut it starts from the view point. Then the view point becomes the point 25 percent of the way from the stored one to the new one, and is stored again. The aim therefore follows the player with a short lag.

#### The look-at offset

The native `Act` writes a vector at +0x70 that the source calls a velocity. Motion kinds 2, 3 and 4 add it to the view point at the start of their step, and kind 1 adds it when it has no aim path. Because the view point is a fresh copy of the player position every frame, the vector is a fixed offset of the aim point, for example (0, 1, 0) to aim at the chest instead of the feet, as the fallback entry does.

#### The view point at a glance

The three changes run in this order before the aim of every motion kind except 5.

```mermaid
flowchart TD
    P["player position<br/>copied to +0x40"] --> C{"lead distance 0?"}
    C -- yes --> S
    C -- no --> L["stored point on a leash<br/>of length s (smoothed, scaled<br/>by the picture width)"]
    L --> D{"distance > 0?"}
    D -- yes --> LEAD["view point moved ahead,<br/>away from the stored point"]
    D -- no --> TRAIL["view point = stored point"]
    LEAD --> S["smoothing: 25 percent<br/>of the way per frame"]
    TRAIL --> S
    S --> O["motion kind adds the<br/>look-at offset (+0x70)"]
    O --> AIM["aim at the view point"]
```

## Motion kinds

The five kinds differ in how the camera position is found and whether the camera aims at the view point.

| Kind | Function | File | Position | Rotation |
| --- | --- | --- | --- | --- |
| 1 | `objectAdvanceAlongPath` | `src/main/cameraModule.c` | Sampled on the second path of a path block, at the key of the player | Aimed at the view point, which may come from the first or third path |
| 2 | `objectAdvanceToTarget` | `src/main/cameraTrack.c` | Picked on a guide mesh along a fixed direction from the view point | Aimed at the view point, roll from +0x88 |
| 3 | `objectAdvanceRotated` | `src/main/cameraModule.c` | The view point plus a fixed rotated offset | Aimed at the view point, roll from +0x88 |
| 4 | `objectAdvanceAndAim` | `src/main/cameraModule.c` | The fixed position of the entry | Aimed at the view point, roll kept |
| 5 | `cameraSourcesCopyFromObject` | `src/main/cameraTrack.c` | The fixed position of the entry | The fixed rotation of the entry |

The look-at offset is added with a VU0 vector add in kinds 2, 3 and 4. Kinds 2 and 3 end with `objectApplyAxisFlags`, which also applies the axis locks. Kinds 1 and 4 call the aim directly. Kind 5 only copies.

```mermaid
flowchart TD
    E["cameraObjectUpdate(entry)"] --> K{"motion kind"}
    K -- 1 --> K1["path block +0x94<br/>key of the track point<br/>position on path 2"]
    K -- 2 --> K2["view point + offset<br/>guide mesh +0x94<br/>picked point"]
    K -- 3 --> K3["view point + offset<br/>+ rotated (0, 0, length)"]
    K -- 4 --> K4["view point + offset<br/>position stays"]
    K -- 5 --> K5["nothing computed"]
    K2 --> AX["roll from +0x88<br/>axis locks"]
    K3 --> AX
    K1 --> AIM["objectUpdateAngles<br/>aim, limits, wrap"]
    AX --> AIM
    K4 --> AIM
    AIM --> CP["cameraSourcesCopyFromObject"]
    K5 --> CP
    CP --> SL["slots: position, rotation, fov"]
```

### The aim

`objectUpdateAngles` turns the camera toward the view point. `xglVectorToAngles(angles, target, base, pitchLimits, yawLimits)` (see [Aim angles](../libraries/xgl.md#aim-angles)) normalises the direction from the camera position to the view point, takes the yaw as `xglAtan2(-dx, -dz)` (the camera looks along its negative z axis), clamps it to the yaw limits, turns the direction back by the clamped yaw and takes the pitch from the turned vector, clamped to the pitch limits. It writes the pitch to +0x20, the yaw to +0x24 and 1.0 to +0x2C. `cameraAnglesWrapPi` (in `src/main/mapProbe.c`) then brings both angles into the range from -pi to pi in steps of 2 pi, and the entry is copied to the slots.

The limits clamp before the wrap, so a limit pair of -pi to pi (the default) has no effect, and the limits matter only when a script narrows them with `Limit`. A clamped aim no longer points at the player: the camera turns as far as it may and stops there.

### Axis locks and the roll

`objectApplyAxisFlags` runs for kinds 2 and 3. For each of x, y and z whose lock flag (+0x60, +0x61, +0x62) is set, it copies the locked value (+0x64, +0x68, +0x6C) into the camera position. Then it computes the aim. A lock keeps the camera on a plane or a line while the rest of the motion still follows the player: `LockY` holds the camera at one height, for example. Before that, kinds 2 and 3 copy the fixed roll from +0x88 into the roll at +0x28. Kinds 1 and 4 keep the roll that `AngYZ` or `AngXYZ` wrote at +0x28.

### Motion kind 1: the path

A path camera slides along a curve that the map designer drew, at the place of the curve that corresponds to where the player is. The map holds the curves in its record group of type 0xC00, and the record id of the entry (+0x94, native `Line` or `CamID`) selects the path block.

#### The path data

The group of type 0xC00 is a list of blocks, and each block is a list of path tables. Both lists have the same form: a count, then one offset per element, counted from the start of the list.

```
group 0xC00 (gCameraPathBlocks)
+0x00  count of blocks
+0x04  offset of block 0
+0x08  offset of block 1
...

path block
+0x00  number of tables (0 = empty block, 2 or 3 in use)
+0x04  offset of table 1, the key path
+0x08  offset of table 2, the camera path
+0x0C  offset of table 3, the aim path (only with 3 tables)
```

`offsetBlockGetIndexed` returns block n, or null when the list is missing or empty, when n is outside it or when the block is empty. `blockGetFirstEntry`, `blockGetSecondEntry` and `offsetBlockGetThirdPath` return the tables. The third exists only when the block has 3 or more tables.

| Offset | Type | Contents of a path table |
| --- | --- | --- |
| +0x00 | s32 | Number of points |
| +0x04 | s32 | State. 2 means the table is compacted on its first selection, 131 marks a compacted table |
| +0x08 | f32 | The lowest key |
| +0x0C | f32 | The highest key |
| +0x10 | s32 | Row step used by the compaction |
| +0x14 | s8 | Kind. 0 is decided at the first selection, 1 is an open path and 2 a closed loop |
| +0x20 | Vector4[] | The points. Each holds x, y and z and the key of the point in w |

`segmentTableSelect` makes a table the current one (`gSegmentPointTable`). On the first selection of a table in state 2 it compacts it in place: for each row r from 1 to the highest key it copies point r × (row step - 1) to row r, then sets the number of points to the last row plus one and the state to 131. Whenever a table in state 131 is selected, the function prints the debug text "Dmy3" at (420, 350) through the debug print queue, which marks a compacted table on the screen of a development build. A table of kind 0 becomes closed (2) when its first and last points have the same x, y and z, and open (1) otherwise.

#### Following the path

`objectAdvanceAlongPath` needs the block list and a record id other than 9999. When the id gives no block, the camera does not move. Otherwise it works as follows.

1. It selects the first table, the key path, and looks for the key of the track point on it (`segmentFindKeyOfPoint`). When the point has no key, it prints the debug text カメラ座標を見失いました。 ("Lost track of the camera position") at (50, 50) and the camera does not move in this frame.
2. `cameraKeyEase` eases the key (see [Easing the key](#easing-the-key)).
3. It selects the second table, the camera path, and samples it at the key. The result is the camera position.
4. With bit 0 of the flags (+0x96, native `Mode`), the view point becomes the key path sampled at the key, so the camera looks at the point of the key path the player is near. Without the bit, the view point becomes the aim path sampled at the key when the block has one, and otherwise the look-at offset is added to the view point.
5. The aim is computed.

So the three paths of a block share their keys. The key path maps the player position to a key, the camera path says where the camera stands for that key, and the optional aim path says where it looks.

```mermaid
flowchart TD
    A["track point +0xA0<br/>(player position)"] --> B["select the key path<br/>segmentFindKeyOfPoint"]
    B --> C{"key found?"}
    C -- no --> D["debug text<br/>camera does not move"]
    C -- yes --> E["cameraKeyEase<br/>20 percent per frame"]
    E --> F["select the camera path<br/>sample at the key<br/>= camera position"]
    F --> G{"flags bit 0?"}
    G -- set --> H["key path at the key<br/>= view point"]
    G -- clear --> I{"aim path?"}
    I -- yes --> J["aim path at the key<br/>= view point"]
    I -- no --> K["view point + look-at offset"]
    H --> L["objectUpdateAngles"]
    J --> L
    K --> L
```

#### Sampling a path

`segmentSplineSample(out, key)` clamps the key to the lowest and highest key of the table and finds the pair of neighbouring points whose keys bracket it. A key equal to the key of a point returns that point. Otherwise it computes the fraction t of the key between the two keys and a cubic Hermite point (`segmentHermitePoint`) with the weights

```
h00 = (2t + 1)(1 - t)²      weight of the first point
h10 = t(1 - t)²             weight of the first tangent
h11 = -t²(1 - t)            weight of the second tangent
h01 = t²(3 - 2t)            weight of the second point
```

The tangent at a point is half the sum of the vectors to its two neighbours, which makes the curve a Catmull-Rom spline through all points. At the ends of an open table the missing neighbour is replaced by the segment itself. At the ends of a closed table the code takes the segment on the other side of the loop. The keys of the points need not be evenly spaced, the fraction always runs from 0 to 1 between two points.

#### Finding the key of a point

`segmentFindKeyOfPoint(out, point)` turns a position near the key path into a key. All tests are made in the horizontal plane, so the height of the player does not matter. It uses the search record `gSegmentKeySearchRecord`.

| Offset | Contents of the search record |
| --- | --- |
| +0x00 | The point |
| +0x10 | The point flattened to the ground plane (x, 0, z, 1) |
| +0x24, +0x26 | The rows of the nearest and the second nearest segment, -1 at the start |
| +0x28, +0x2C | Their distances, 9999 at the start |
| +0x30, +0x40 | The nearest points on these two segments |
| +0x50, +0x60 | The ends of the segment under test, flattened |
| +0x70, +0x80 | The normals at those ends |
| +0x90, +0xA0 | Work points of the projection |

1. `segmentRecordSetPoint` resets the record around the point.
2. For each segment of the table it computes the nearest point on the segment (`xglPointClampToSegment`) and its distance, and `segmentKeepTwoNearest` keeps the two nearest segments.
3. `segmentEndpointKey` tries the nearest segment, then the second nearest, and as the last resort the nearest one again with the ends allowed.

`segmentEndpointKey` needs a ratio along the segment. At each end of the segment it builds a normal from the directions to the two neighbouring points (`segmentVertexNormal`), which is the bisector of the corner. Where there is no corner (the end of an open path, or a straight run whose two directions cancel to less than 0.0125), it uses the perpendicular of the segment (`segmentPlanarNormalXZ`). When neither end has a real corner, the ratio is the distance from the first end to the nearest point divided by the length of the segment (`segmentRatioToEnd`). Otherwise `segmentSolveOffsetPoint` intersects lines through the point along the corner normals with the segment, and the point counts only when its projection lies between the two ends on the wider of the x and z axes. When it does not and the ends are not allowed, the segment is rejected. The key is the blend of the keys of the two ends by the ratio, clamped to them.

The corner normals make the key change smoothly when the player walks around the outside of a bend, where a plain nearest-segment test would jump from one segment to the next.

#### Easing the key

`cameraKeyEase(key, closed, low, high)` keeps the key of the last frame in `sCameraEaseLast` and moves 20 percent of the way from it to the new key in each frame. When `cameraEntryChanged` reports a change, the easing starts from the new key, so there is no slide across the path after a change of camera. `cameraEntryChanged` reports a change when the previous index is -1, or when the entries of the previous and the current index differ in motion kind or in record id.

On a closed path (the key path has kind 2) a step of more than half the key span is taken the other way round the loop: the key moves 20 percent of the short way, and the result is wrapped back into the range from the lowest to the highest key. A player who walks across the seam of a looped path therefore does not send the camera round the whole loop.

### Motion kind 2: the guide mesh

A guide camera stands on a guide mesh of the map, a group of type 0x200 whose keep id is the record id of the entry (+0x94). The camera is placed where a horizontal line through the view point crosses the edges of that mesh, at about the wanted distance from the view point. The map designer draws the mesh as the band of places where the camera may stand, and the entry gives the direction of the line and the distance. The probe functions are in `src/main/mapProbe.c` and are described in [Guide meshes of camera objects (0x200)](maps-and-collision.md#guide-meshes-of-camera-objects-0x200). This section describes how the camera uses them.

`objectAdvanceToTarget` adds the look-at offset to the view point, then calls `mapProbeSpanHit(position, record id, view point, fixed angles, offset length)`.

| Argument | Field of the entry | Use |
| --- | --- | --- |
| position | +0x10 | Receives the picked point. It also serves as the centre of the second test |
| record id | +0x94 | The keep id of the guide mesh, group 0x200 |
| view point | +0x40 | The point the probe line passes through |
| fixed angles | +0x80 | Only the yaw at +0x84 is used, as the direction of the line |
| offset length | +0x90 | The wanted distance between the camera and the view point |

The steps are these.

1. `mapProbeSegmentEndpoints` builds a horizontal line 2000 units long, from the view point 1000 units along (sin yaw, 0, cos yaw) and 1000 units the other way, at the height of the view point.
2. `mapProbeSegmentTest` finds the guide mesh (no mesh with that id returns at once and the camera does not move), collects up to 80 crossings of the line with the edges of the mesh (`mapProbeSegmentHits`) and picks one of them. It tries a crossing at the offset length from the view point (`xglSegmentSphereHit`), then the crossing whose distance comes closest to it (`xglPointListFindDistance`), then the crossing at the end of the line along its main axis (`xglPointListFindAxisExtreme`). Each of these writes the camera position.
3. When the sphere test hit, the position is final. When nothing was picked (no crossing at all), `mapProbeNearestPoint` takes the vertex of the mesh that lies nearest to the line, measured along x, as the position. When the mesh has no vertex, the function fails.
4. A second test runs a line along the z axis through the position found, with the offset length multiplied by cos(yaw) and the view point moved onto that line (`xglPointProjectOnLine` with the axis (0, 0, 1)). It may correct the position again.
5. When neither test picked a point, the native returns 0 and the camera code prints the debug text ID見失った ("lost the ID") at (40, 50). The camera keeps its last position in that case.

After the probe the fixed roll (+0x88) is copied to +0x28 and `objectApplyAxisFlags` applies the axis locks and aims at the view point. So a guide camera slides along its mesh as the player walks, keeps the wanted distance where the mesh allows it and always turns toward the player.

```mermaid
flowchart TD
    A["view point + look-at offset"] --> B["line of 2000 units<br/>through the view point<br/>direction (sin yaw, 0, cos yaw)"]
    B --> C{"guide mesh 0x200<br/>with keep id +0x94?"}
    C -- no --> Z["return, camera does not move"]
    C -- yes --> D["crossings of the line<br/>with the mesh edges (up to 80)"]
    D --> E{"crossing at the<br/>offset length?"}
    E -- yes --> OK["camera position = crossing"]
    E -- no --> F{"crossing near the length,<br/>or at the end of the line?"}
    F -- yes --> G["camera position = that crossing"]
    F -- no --> H["nearest vertex of the mesh"]
    G --> I["second test along z<br/>length × cos(yaw)"]
    H --> I
    I --> J{"any test picked?"}
    J -- no --> K["debug text ID見失った"]
    J -- yes --> OK
    OK --> L["roll from +0x88<br/>axis locks, aim"]
    K --> L
```

### Motion kind 3: the fixed offset

`objectAdvanceRotated` adds the look-at offset to the view point, then places the camera with `xglPointAddRotatedOffset(position, view point, fixed angles, offset length)`: the vector (0, 0, length) is turned by the fixed pitch (+0x80) about x and then by the fixed yaw (+0x84) about y, and added to the view point. Then it copies the fixed roll and calls `objectApplyAxisFlags`, which applies the locks and aims back at the view point.

The camera therefore keeps a fixed direction and distance from the player in world space. It does not turn behind the player when the player turns. With a pitch of -25 degrees and a length of 10, as in the fallback entry, it stands above and behind the player along +z. A lock on one axis makes the camera follow the player on the other two only, for example to track the player along a corridor while staying on the corridor's centre line.

### Motion kind 4: the fixed position

`objectAdvanceAndAim` adds the look-at offset to the view point and aims at it from the fixed position (+0x10, native `Pos`). There are no locks and the roll at +0x28 stays as `AngYZ` or `AngXYZ` wrote it. This is a camera on a tripod that turns to follow the player. With narrow `Limit` values it turns only within a sector and stops at its edges.

### Motion kind 5: the fixed shot

Kind 5 only copies the entry to the slots: the position from `Pos`, the angles from `AngYZ` or `AngXYZ` and the field of view from `Pers`. The view point, the look-at offset, the limits and the locks have no effect. The lead distance and the smoothing still run on the view point, but nothing reads it. A kind 5 entry is a still shot that does not follow the player at all.

The difference between the five kinds at a glance:

| Kind | Position follows the player | Aims at the player | Uses the record id | Uses the locks | Uses +0x80 |
| --- | --- | --- | --- | --- | --- |
| 1 | Along a path | Yes, or at a path | Path block | No | No |
| 2 | Along a guide mesh | Yes | Guide mesh | Yes | Yaw only |
| 3 | At a fixed offset | Yes | No | Yes | Pitch and yaw |
| 4 | No | Yes | No | No | No |
| 5 | No | No | No | No | No |

## Changing cameras

When the camera number under the player changes, the field camera does not jump. It blends the pose it had into the pose of the new entry, with a curve and a length chosen per pair of cameras.

### The pair table

The pair table `gCameraSlotPairs` (0x559B20) follows the 40 entries directly. It holds 2-byte records.

| Offset in the table | Offset from `gCameraBlock` | Contents |
| --- | --- | --- |
| +0x000 | +0x2080 | The default pair: curve, frames |
| 2 + 2 × (40a + b) | +0x2082 + ... | The pair of cameras a and b, for a < b |
| +0xC64 | +0x2D04 | `savedFirst`, the older camera of the last blend |
| +0xC68 | +0x2D08 | `savedSecond`, the newer camera of the last blend |
| +0xC6C | +0x2D0C | `gCameraRollOffset`, the roll offset of `RotZ` |

`cameraPairRecord(a, b)` returns the record of a pair, or null when a equals b. It swaps the two numbers when a is greater, so a pair has one record for both directions. Only the records with a < b are used, so about half of the 3200 bytes stay unused.

| Byte | Contents |
| --- | --- |
| 0 | The curve kind (see [Curves](#curves)). 0 in a pair record means "use the default pair" |
| 1 | The length in frames |

The natives that write the table:

- `DefMov(curve, frames)` writes the default pair (`cameraBlendDefaultSet`).
- `Mov(a, b, curve, frames)` writes the record of cameras a and b, counted from 1 (`cameraBlendPairSet`).

Both accept a curve from 0 to 8 only and ignore the call otherwise. The frames are stored in one byte, so a blend lasts at most 255 frames. `cameraGetSavedPair` returns the two numbers of the last blend and `cameraBlendPairRecord` the address of the default pair. Neither has a caller.

### Starting a blend

`cameraTransitionUpdate` starts the blend in the frame in which the camera number changes, when the previous index is not -1.

1. It looks up the record of the old and the new camera. When the record exists and its curve is not 0, it stores the two numbers in `savedFirst` and `savedSecond`. Otherwise it takes the default pair and stores 0 in both.
2. `cameraBlendStart(record)` stores a pointer to the 2-byte record and resets the frame counter. It copies the current position and rotation into `gCameraBlendStartPosition` and `gCameraBlendStartAngles` and the current field of view into `gCameraTargetFloat`.

At that point the slots still hold the pose of the last frame, so the sources are the last pose of the old camera. The blend state `gCameraBlendState` (0x55A810) is two words, the pointer to the record and the frame counter. A pointer of 0 means that no blend runs. Because the record is read through its pointer, a `Mov` or `DefMov` during a blend changes the running blend.

### Running a blend

`cameraBlendUpdate` runs late in the frame, after the new entry has placed the camera and the waves have been added.

1. It counts the frame. When the count reaches the length, the blend ends.
2. `cameraCurveProgress(curve, count, length)` gives the progress t. When t is 1 or more, the blend ends.
3. The position becomes the lerp from the stored position to the current one by t (`vector3fLerp`, x, y and z only).
4. The angles are blended by `cameraAnglesLerp`. For each of the three angles it takes the difference to the stored angle, and when the difference is 3.14159 or more in either direction it adds or subtracts 2 pi first, so the camera turns the short way.
5. The field of view becomes the lerp of the stored and the current value (`floatLerp`).
6. With curve 8 it also sends a BLUR request to fixed slot 32 of the screen effects (`slotSetupMode1(32, 4, values)`) whose first value is sin(3.14 × t) × 75. The blur rises to its peak at the middle of the blend and falls back to 0 at the end (see [BLUR (4)](../libraries/screen-effects.md#blur-4) and [The fixed-slot commands](../libraries/screen-effects.md#the-fixed-slot-commands)).

The blend runs from a frozen old pose to the live new camera. The new camera keeps following the player during the blend, so the blend ends on the right pose even when the player moves on. Since the count starts at 1, a length of 0 or 1 ends the blend at once, which is a cut.

```mermaid
sequenceDiagram
    participant T as cameraTransitionUpdate
    participant P as pair table
    participant B as camera blend
    participant O as new entry
    participant S as slots
    T->>P: record of (old, new)
    P-->>T: curve and frames, or the default pair
    T->>B: cameraBlendStart(record)
    B->>S: copy the last pose as the source
    loop every frame until count = frames or t = 1
        O->>S: place the camera of the new entry
        B->>B: count + 1, t = cameraCurveProgress
        B->>S: lerp position, angles (short way), fov
        B-->>B: curve 8: BLUR sin(3.14 t) × 75
    end
```

### Curves

`cameraCurveProgress(kind, elapsed, length)` turns the frame count into a progress from 0 to 1. It returns 1 when the length is 0. Otherwise it converts elapsed / length into the fixed point Q15 (elapsed × 32768 / length) and picks the curve by its kind (see [Progress curves](../libraries/math.md#progress-curves) for the two curves of `src/main/progressCurve.c`). The values in the table are computed from the formulas of the code.

| Kind | Function | Shape | 10 % | 25 % | 50 % | 75 % | 90 % |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 0, 1 and every kind not listed | `fixedQ15ToFloat` | Linear | 0.10 | 0.25 | 0.50 | 0.75 | 0.90 |
| 2 | `cameraCurveQuickSlowQuick` | Quick start, slow middle, quick end | 0.17 | 0.34 | 0.50 | 0.66 | 0.83 |
| 3 | `cameraCurveSmoothStep` | Slow start and end | 0.04 | 0.13 | 0.50 | 0.87 | 0.96 |
| 4 | `progressCurveQ15A` | Fast start, slow end | 0.28 | 0.58 | 0.88 | 0.98 | 0.99 |
| 5 | `progressCurveQ15B` | Slow start, fast end | 0.01 | 0.04 | 0.16 | 0.44 | 0.74 |
| 6 | none | A cut: the progress is 1 at once | 1 | 1 | 1 | 1 | 1 |
| 7 | `filterCrossFadeStart` | A cross fade (below) | | | | | |
| 8 | `cameraCurveSmoothStep` | Like 3, with a blur | 0.04 | 0.13 | 0.50 | 0.87 | 0.96 |

`cameraCurveQuickSlowQuick` and `cameraCurveSmoothStep` are built like the two curves of `src/main/progressCurve.c`: three points that move with the progress n, interpolated in three levels with integer arithmetic. For `cameraCurveQuickSlowQuick` the points are 0.65 × t, 0.65 - 0.30 × t and 0.65 × t + 0.35. The curve rises fast at the start, flattens around the middle and rises fast again at the end, so the name "ease out" does not fit it. `cameraCurveSmoothStep` evaluates a similar curve (points 0.75 × t, 0.75 - 0.5 × t and 0.75 × t + 0.25) on the progress shifted by one half and shifts the result back by one half. That turns the quick-slow-quick shape inside out into the usual smooth start and stop.

Curve 7 is a cross fade. On the first frame of the blend (count 1) it sends the CROSS FADE command of the screen effects with the payload {length, 2}, which captures the current picture and fades it out over the length of the blend (see [CROSS FADE (10)](../libraries/screen-effects.md#cross-fade-10)), and returns 0. On every later frame it returns 1, which ends the blend. The new camera therefore cuts in under a fading copy of the old picture. Because the first frame must come before the end of the blend, curve 7 needs a length of at least 2 frames.

```mermaid
flowchart TD
    A["cameraCurveProgress(kind, elapsed, length)"] --> B{"length 0?"}
    B -- yes --> ONE["1"]
    B -- no --> C["q = elapsed × 32768 / length"]
    C --> D{"kind"}
    D -- "2" --> E2["cameraCurveQuickSlowQuick<br/>quick, slow, quick"]
    D -- "3 or 8" --> E3["cameraCurveSmoothStep<br/>smooth start and stop"]
    D -- "4" --> E4["progressCurveQ15A"]
    D -- "5" --> E5["progressCurveQ15B"]
    D -- "6" --> ONE
    D -- "7" --> E7{"elapsed ≤ 1?"}
    E7 -- yes --> CF["send CROSS FADE {length, 2}<br/>return 0"]
    E7 -- no --> ONE
    D -- "other" --> LIN["q / 32768"]
```

### A blend started by Cfcam

The native `Cfcam(mode, frames, curve)` takes one to three arguments. A call with no argument or with four or more returns 0 and does nothing.

1. It sets the camera mode (see [The camera modes](#the-camera-modes)).
2. Mode -1 clears the timed channels.
3. It fills its own static 2-byte record `sCameraModeFlags`: the curve is the third argument when there is one and 0 otherwise. The frames are the second argument when the curve is not 0, and 0 otherwise.
4. It always calls `cameraBlendStart` with that record.

A blend started this way runs in the track frame and in the field frame. With a curve of 0 and 0 frames it ends in its first update, so `Cfcam(mode)` alone switches the mode with a cut. `Cfcam(1, 30, 3)` switches back to the field camera and blends from the scene camera into it over 30 frames with the smooth curve. Mode 1 also sets the previous index to -1, so the zone change of the next frame cannot start a second blend on top of it.

## The timed channels

Scenes, effect sequences and the battle move the camera with five timed channels. Each channel moves one value from a start to an end over a length in frames, along one of the curves of [Curves](#curves). The channels write the slots directly. `cameraTracksUpdate`, which steps them, runs only in the track frame (camera mode -1, see [The track frame](#the-track-frame)) and in phases 1 and 2 of the battle update. In the field mode the setters still write a length-0 target into the slots, but the field camera overwrites it in the same frame.

### The channel table

`cameraTable` (0x3E3710, 0xC0 bytes) holds the state of all channels. `cameraStagingVector` (0x3E37D0) is the point of the look-at channel.

| Offset | Contents |
| --- | --- |
| +0x00 | Flags. Bit 0 makes the position channel orbit, bit 1 makes the camera aim at the staging point |
| +0x01 | Curve of the aim channel |
| +0x02 | Curve of the position channel |
| +0x03 | Curve of the field of view channel |
| +0x04 | Curve of the roll channel |
| +0x10 | Aim channel: start (a point or the angles) |
| +0x20 | Aim channel: end |
| +0x30, +0x34 | Aim channel: length, timer |
| +0x40 | Position channel: start position |
| +0x50 | Position channel: end position |
| +0x60, +0x64 | Position channel: length, timer |
| +0x70 | Orbit: the pivot, a copy of the staging point |
| +0x80 | Orbit: start angles, with the start distance in w |
| +0x90 | Orbit: end angles, with the end distance in w |
| +0xA0, +0xA4 | Field of view channel: start, end |
| +0xA8, +0xAC | Field of view channel: length, timer |
| +0xB0, +0xB4 | Roll channel: start, end |
| +0xB8, +0xBC | Roll channel: length, timer |

A channel runs while its length is not 0. `cameraTablesClear` clears the table and the staging point, which stops every channel and switches off the aim. It runs in `cameraInit`, in `Cfcam(-1)`, in `sbStudioCameraReset` and when the battle text commands start.

### The setters

Each channel has a setter with the same pattern: a target value, a length in frames and a curve kind. The source calls the length `mode` or `flag` and the curve `slotIndex` or `index`.

| Setter | Channel | Start value | Effect on the flags |
| --- | --- | --- | --- |
| `cameraLookAtSet(point, length, curve)` | Aim, as a look-at point | The current staging point | Sets bit 1 |
| `cameraRotationSet(angles, length, curve)` | Aim, as angles | The current rotation | Clears bit 1 |
| `cameraPositionSet(position, length, curve)` | Position, straight | The current position | Clears bit 0 |
| `cameraOrbitSet(position, length, curve)` | Position, around the staging point | The current position | Sets bit 0 |
| `cameraFovSet(length, curve, fov)` | Field of view | The current field of view | None |
| `cameraRollSet(length, curve, roll)` | Roll | The current roll | None |

The steps of a setter are these.

1. Most setters first restore the pending save (see [The pending save](#the-pending-save)), so that they start from the clean pose. `cameraLookAtSet` does not, because it reads only the staging point.
2. When the length is 0, the target is written at once (into the slot, or into the staging point for `cameraLookAtSet`) and the length becomes 1.
3. The current value is stored as the start and the target as the end. The timer is cleared and the length and the curve are stored.

So a length of 0 gives a one-frame channel whose start and end are both the target. A script uses it to place the camera at once and to switch the aim on or off.

`cameraOrbitSet` first does all of `cameraPositionSet`. Then it sets the orbit bit, copies the staging point as the pivot and computes with `cameraAnglesBetween` the angles and the distance from the pivot to the start position and to the end position.

`cameraLookAtRetarget(point)` replaces the end of the aim channel without restarting it. When the aim channel is not running it also moves the staging point at once. The battle text commands use it to keep the aim on a moving target (see [The battle](#the-battle)).

### One frame of the channels

`cameraTracksUpdate` steps the channels in a fixed order. The timers grow by the frame step of studio camera 0 (the float at +0x5F4 of the camera, `defaultScale`), so the channels run in frames of the studio clock. A timer stops at its length. After a channel has written its value for a timer that reached the length, its length is cleared, which ends the channel.

1. Field of view: the slot becomes the lerp of start and end by the progress.
2. Roll: the roll (z of the rotation slot) becomes the lerp of start and end.
3. Aim channel: with bit 1, the staging point is moved from start to end. Without it, the rotation is blended from start to end with the short-way rule of `cameraAnglesLerp`, and the roll is kept as it was.
4. Position channel: with bit 0, the angles and the distance are blended from the start to the end orbit, and `cameraOrbitPosition` places the camera at that angle and distance from the pivot. Without it, the position is a straight lerp.
5. Aim: while bit 1 is set, `cameraAnglesBetween(rotation, staging point, position)` turns the camera toward the staging point. It writes the pitch and the yaw and leaves the roll. This runs every frame while the bit is set, also after the look-at channel has ended, so the camera keeps aiming at the point while the position channel moves it.
6. Blur: when the aim or the position channel uses curve 8, the progress of the last of them is used for a BLUR request to fixed slot 32, with the value sin(3.14 × t) × 75, as in the blend between cameras.

`cameraAnglesBetween(out, A, B)` gives the angles of a camera at B that looks at A: with d = A - B, the yaw is atan2(dx, dz) + pi and the pitch is atan2(dy, length of d in the ground plane). The length of d goes into w. `cameraOrbitPosition(out, pivot, angles)` does the reverse: it builds the matrix of a translation to the pivot, a turn by the yaw about y, a turn by the pitch about x and a move of (0, 0, distance), and returns its translation. An orbit is therefore an arc around the staging point, with the angle and the distance blended separately.

```mermaid
flowchart TD
    A["cameraTracksUpdate<br/>timers += studio frame step"] --> F["fov channel<br/>lerp +0xA0 to +0xA4"]
    F --> R["roll channel<br/>lerp +0xB0 to +0xB4"]
    R --> G{"flags bit 1?"}
    G -- yes --> G1["move the staging point<br/>+0x10 to +0x20"]
    G -- no --> G2["blend the rotation<br/>roll kept"]
    G1 --> P{"flags bit 0?"}
    G2 --> P
    P -- yes --> P1["orbit around the pivot +0x70<br/>angles and distance +0x80 to +0x90"]
    P -- no --> P2["lerp the position<br/>+0x40 to +0x50"]
    P1 --> L{"flags bit 1?"}
    P2 --> L
    L -- yes --> L1["aim at the staging point<br/>every frame, even after the end"]
    L -- no --> B
    L1 --> B{"curve 8 on aim or position?"}
    B -- yes --> B1["BLUR request<br/>sin(3.14 t) × 75"]
```

### The effcam natives

The owner `effcam` gives scripts direct access to the setters. Its 7 natives are in `gEffcamNativeTable` (`src/main/cameraView.c`). Their last two arguments are always the length in frames and the curve kind, passed on unchanged. Distances are in hundredths of a unit.

| Native | Arguments | Setter | Target |
| --- | --- | --- | --- |
| `Look` | 5: x, y, z, length, curve | `cameraLookAtSet` | The point (x, y, z) / 100. Switches the aim on |
| `LookAct` | 3: model key, length, curve | `cameraLookAtSet` | The position of the actor of that display model, raised by the float at +0x14 of the actor. Switches the aim on |
| `AngXY` | 4: pitch, yaw, length, curve | `cameraRotationSet` | The angles in hundredths of a degree, with the roll 0. Switches the aim off |
| `AngZ` | 3: roll, length, curve | `cameraRollSet` | The roll in hundredths of a degree |
| `Pos` | 5: x, y, z, length, curve | `cameraPositionSet` | The position (x, y, z) / 100 on a straight line |
| `PosCircle` | 5: x, y, z, length, curve | `cameraOrbitSet` | The position (x, y, z) / 100 on an arc around the look-at point |
| `Pers` | 3: fov, length, curve | `cameraFovSet` | The field of view in whole degrees (a factor of 0.0174533) |

`Pers` is the only native of the camera modules that takes whole degrees. The function behind it is called `effcamNativePers`. `AngXY` with a length of 0 writes the whole angle block at once, roll 0 included, while a longer move keeps the roll.

A typical scene places the camera in the track mode like this:

```
Cfcam(-1)                         track mode, channels cleared
Look(0, 150, 0, 0, 0)             aim at once at (0, 1.5, 0)
Pos(0, 300, 1000, 0, 0)           camera at once at (0, 3, 10)
PosCircle(1000, 300, 0, 90, 3)    swing round the point to (10, 3, 0) in 90 frames
Pers(30, 90, 3)                   narrow the lens to 30 degrees at the same time
Cfcam(1, 30, 3)                   back to the field camera with a 30-frame blend
```

```mermaid
sequenceDiagram
    participant S as scene script
    participant E as effcam natives
    participant C as channel table
    participant K as camera slots
    S->>E: Look(x, y, z, 0, 0)
    E->>C: staging point = target, aim bit on
    S->>E: PosCircle(x, y, z, 90, 3)
    E->>C: pivot, start and end orbit, length 90
    loop 90 frames
        C->>K: orbit position around the pivot
        C->>K: aim at the staging point
    end
    Note over C: aim bit stays on<br/>until AngXY or a clear
```

### The indexed forms

The effect sequences of sdv drive the channels through six wrappers in `src/main/cameraTrack.c`: `cameraIndexedLookAt`, `cameraIndexedRotation`, `cameraIndexedPosition`, `cameraIndexedOrbit`, `cameraIndexedFov` and `cameraIndexedRoll`. Each one calls the setter of the same row of the setter table, but its last argument is an index into `gCameraCurveKinds` (0x3E37E0) instead of a curve kind.

| Index | 0 | 1 | 2 | 3 | 4 | 5 |
| --- | --- | --- | --- | --- | --- | --- |
| Curve kind | 1, linear | 3, smooth | 5, slow start | 4, fast start | 0, linear | 0, linear |

Index 2 is the curve that starts slowly and index 3 the one that starts fast. Indexes 4 and 5 give curve kind 0, which `cameraCurveProgress` treats as linear.

The camera schedule of an effect sequence (see [The camera schedule](../libraries/sdv.md#the-camera-schedule)) feeds these wrappers from four tracks of keys (`sdvCameraChannelPlay` in `src/main/sdv.c`). The first halfword of a key is its frame. On the first key of a track the value of the key is written at once (length 0). Then a move toward the value of the next key starts, with the number of frames between the two keys as the length and the low byte of the second halfword as the index into the table above. The points of tracks 0 and 1 are given in hundredths of a unit (or tenths, with bit 1 of the key's flags) relative to a part of the battle actors chosen by the key, and `sefGetPosition` turns them into world points.

| Track | Key size | Wrapper | Target |
| --- | --- | --- | --- |
| 0 | 8 halfwords | `cameraIndexedPosition`, or `cameraIndexedOrbit` when bit 0x100 of the key is set | The camera position |
| 1 | 8 halfwords | `cameraIndexedLookAt` | The look-at point |
| 2 | 4 halfwords | `cameraIndexedFov` and `cameraIndexedRoll` | The field of view (halfword 2) and the roll (halfword 3), in whole degrees |
| 3 | 16 halfwords | `cameraWaveSlotStart` | Up to three camera waves (see [Wave keys of the effect sequences](#wave-keys-of-the-effect-sequences)) |

At frame 0 of the schedule sdv calls `sbStudioCameraReset`, which puts studio camera 0 into state 4 and clears the channels, the waves and the pending save, so each sequence starts from a clean camera.

```mermaid
flowchart LR
    K0["track 0 key"] -->|"bit 0x100"| SA["cameraIndexedOrbit<br/>orbit"]
    K0 -->|"else"| UP["cameraIndexedPosition<br/>straight"]
    K1["track 1 key"] --> AP["cameraIndexedLookAt<br/>look-at point"]
    K2["track 2 key"] --> BL["cameraIndexedFov<br/>fov"]
    K2 --> FA["cameraIndexedRoll<br/>roll"]
    K3["track 3 key"] --> WV["cameraWaveSlotStart<br/>up to 3 waves"]
    SA --> T["gCameraCurveKinds<br/>type → curve"]
    UP --> T
    AP --> T
    BL --> T
    FA --> T
    T --> CH["timed channels"]
```

## Camera waves

A camera wave is a shake or a sway laid on top of the camera for a number of frames. There are six wave slots in `gCameraWaveSlotArray` (0x55A8A0, 6 × 0x60 bytes). The source calls them camera slots, but they hold waves only. The effect sequences start them from the wave track of their camera schedule (see [Wave keys of the effect sequences](#wave-keys-of-the-effect-sequences)), and they run in the field frame, in the track frame and in the battle update.

### The wave slot

| Offset | Type | Contents |
| --- | --- | --- |
| +0x00 | s8 | Mode, 0 for a free slot (see below) |
| +0x04 | f32 | Cycle, the period of one wave in frames |
| +0x08 | f32 | Duration in frames |
| +0x0C | f32 | Phase offset, carried over by `cameraWaveSlotUpdate` |
| +0x10 | f32 | Elapsed frames |
| +0x14 | f32 | Random weight of the last frame, 9999 at the start |
| +0x18 | 8 bytes | Not used |
| +0x20 | Vector4 | Amplitude at the start |
| +0x30 | Vector4 | Amplitude at the end |
| +0x40 | Vector4 | Random target of the last cycle |
| +0x50 | Vector4 | Random target of this cycle |

### Modes

The mode combines a target and a wave form.

| Mode | Target | Wave form |
| --- | --- | --- |
| 1 | Rotation | Full sine |
| 2 | Position | Full sine |
| 3 | Position, in camera space | Full sine |
| 4 | Rotation | Half sine |
| 5 | Position | Half sine |
| 6 | Position, in camera space | Half sine |
| 7 to 10 | None | The slot ends in its first step without effect |
| 11 | Rotation | Random |
| 12 | Position | Random |
| 13 | Position, in camera space | Random |

### Starting and changing a wave

`cameraWaveSlotStart(slot, mode, start amplitude, end amplitude, cycle, duration)` fills a slot. It refuses a slot outside 0 to 5, a mode outside 0 to 13 and a cycle or a duration that is not positive. It writes the mode, the amplitudes, the cycle and the duration, clears the phase and the elapsed time, sets the random weight to 9999 and clears the last random target. The source calls the cycle and the duration "width" and "height".

`cameraWaveSlotUpdate` takes the same arguments and the same tests, but keeps the wave going: it adds the elapsed time to the phase offset and wraps the sum into one cycle (`floatWrapToPeriod`, which subtracts the period until the value is below it), and then restarts the elapsed time with the new values. The new wave therefore continues at the phase where the old one stopped, without a jump. The random state is kept too.

`cameraWaveSlotsClear` (and `cameraWaveSlotsReset`, which only calls it) clears all six slots. It runs in `cameraInit`, in `sbStudioCameraReset` and in the battle reset.

### One step of a wave

`cameraWaveSlotsUpdate` steps every slot with a mode that is not 0. Before each step it calls `cameraPendingSave`, so the clean pose is saved before the first wave changes it (see [The pending save](#the-pending-save)). `cameraWaveSlotStep` then works as follows.

1. The elapsed time grows by the frame step of studio camera 0.
2. The amplitude is the lerp of the start and the end amplitude by elapsed / duration, for x, y and z separately.
3. The wave value depends on the form:
   - Full sine (modes below 4): sin(2 pi × p), with p the position in the cycle, (elapsed + phase offset) wrapped to the cycle and divided by it. The value swings both ways once per cycle.
   - Half sine (modes 4 to 6): sin(pi × p). The value rises from 0 to 1 and falls back once per cycle, always in the same direction, which gives a bounce.
   - Random (modes 7 and above): the weight w = (1 - cos(3.14 × p)) / 2 eases from 0 to 1 over one cycle, with p taken from the time of the last frame. When w is not greater than the weight of the last frame, a new cycle has begun: the random target of this cycle becomes the old one, and a new target is drawn with each axis ((rand % 200) - 100) × 0.01, from -1 to 0.99. In the last cycle of the duration the new target is 0, so the shake settles. The value is the lerp from the old to the new target by w.
4. The amplitude times the value, axis by axis, is added to the target:
   - Rotation (modes 1, 4, 11): added to the pitch, yaw and roll.
   - Position (modes 2, 5, 12): added to the position in world axes.
   - Camera space (modes 3, 6, 13): turned into world space with the axes of studio camera 0 (`xglStudioCameraVectorFromScale`, see [Offsets in the camera plane](../libraries/xgl.md#offsets-in-the-camera-plane)) and added to the position. An x amplitude moves the camera sideways on the screen and a y amplitude up and down, whatever the direction of the camera.
5. The slot ends when the elapsed time reaches the duration. Modes 7 to 10 end at once.

The full sine and half sine are the same in the three axes, so a wave with an amplitude in x and y at once moves diagonally. The random form draws each axis on its own and gives a rough shake.

```mermaid
flowchart TD
    A["slot with mode not 0"] --> S["cameraPendingSave"]
    S --> E["elapsed += studio frame step<br/>amplitude = lerp(start, end, elapsed / duration)"]
    E --> F{"mode"}
    F -- "1 to 3" --> W1["sin(2π p)"]
    F -- "4 to 6" --> W2["sin(π p)"]
    F -- "7 to 13" --> W3["eased lerp between<br/>random targets per cycle"]
    W1 --> T{"target"}
    W2 --> T
    W3 --> T
    T -- "1, 4, 11" --> R["rotation += amplitude × value"]
    T -- "2, 5, 12" --> P["position += amplitude × value"]
    T -- "3, 6, 13" --> C["position += camera axes ×<br/>(amplitude × value)"]
    T -- "7 to 10" --> X["slot ends"]
    R --> D{"elapsed ≥ duration?"}
    P --> D
    C --> D
    D -- yes --> X
```

### Wave keys of the effect sequences

Track 3 of the camera schedule of sdv starts the waves. A key of 16 halfwords holds up to three wave entries of 5 halfwords each, from halfword 1 on: a code, the three start amplitudes and the cycle in frames. The end amplitudes are the three values at the same place in the next key, and the duration is the number of frames between the two keys. Entry i goes to wave slot i, so an effect sequence uses only slots 0 to 2. The first key starts the waves with `cameraWaveSlotStart` and later keys change them with `cameraWaveSlotUpdate`. A code of 0 ends the list.

The code is a set of bits.

| Bit | Value | Meaning |
| --- | --- | --- |
| 1 | 2 | Rotation. The amplitudes are in hundredths of a degree |
| 2 | 4 | Position. The amplitudes are in hundredths of a unit |
| 3 | 8 | Position in camera space |
| 4 | 16 | Random form |
| 5 | 32 | Half sine form |

The codes the table knows and their modes:

| Code | 2 | 4 | 8 | 18 | 20 | 24 | 34 | 36 | 40 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Mode | 1 | 2 | 3 | 11 | 12 | 13 | 4 | 5 | 6 |

Any other code gives mode 0, which `cameraWaveSlotStart` accepts. A slot with mode 0 counts as free, so such an entry has no effect.

## Focus

A camera entry can ask for a depth of field: everything beyond a depth around the player is blurred. The two focus slots of the entry (+0xB0 and +0xBC) each describe a band of depth along the view direction, measured from the player.

### The focus slot

| Offset | Type | Contents | Argument of `FocusA` and `FocusB` |
| --- | --- | --- | --- |
| +0x00 | f32 | Centre: the distance from the player along the view direction | 1, in hundredths of a unit |
| +0x04 | u8 | Alpha of the blur | 2 |
| +0x05 | u8 | Passes of the blur, at most 10 for the DOF filter | 3 |
| +0x06 | u8 | Number of DOF filters spread across the band | 5 |
| +0x08 | f32 | Length of the band | 4, in hundredths of a unit |

`FocusA` writes slot 0 and `FocusB` slot 1, through `cameraEntrySetFocusBand`. The centre is always written. The three bytes and the length are written only when the argument is not 0, so a 0 keeps the default of the entry (see [The defaults of a new entry](#the-defaults-of-a-new-entry)). A centre of 0 (or closer to 0 than 0.05) switches the slot off.

### Sending the bands

At the end of the field frame, when the first word of either slot is not 0, `cameraSourcesRecordDepth(track point, slot 0, slot 1)` runs.

1. It builds the unit view direction: `cameraOrbitPosition` with the pivot `gCameraOrbitPivot` (0, 0, 0, 1), the current rotation and a distance of -1 gives the point one unit in front of the camera, seen from the origin.
2. It makes the matrices of the active studio camera current (`xglStudioSetActiveCameraMatrices`).
3. Slot 0: when |centre| > 0.05, it takes the points at centre - length and at centre along the view direction from the player, and projects both with `_CurRotTransPersClipScreen`. When both lie inside the clip volume, it sends DOF filters over the band from the depth of the near point to the depth of the centre, with the enabled flag 1.
4. Slot 1: the same with the points at centre and at centre + length, so the band lies behind the centre, with the enabled flag 0.

`cameraSourceSlotsEmit(from, to, slot, flag)` sends one DOF request (filter 21) per filter count of the slot, with `slotSetupMode1` into the slots 33, 34 and so on for slot 0 and 43, 44 and so on for slot 1. Filter i of n gets the depth to + (from - to) × i / (n - 1), so the filters are spread evenly over the band. A count of 1 gets the depth "from", which is the centre. Every filter gets the passes and the alpha of the slot and the flag. The DOF filter blurs what lies at or behind its depth, so several filters at growing depths make the blur grow with the distance (see [DOF (21)](../libraries/screen-effects.md#dof-21)).

With the defaults the band of slot 0 is 0.3 long and has 2 filters, at the near point and at the centre, and the band of slot 1 is 1.0 long and also has 2 filters. Since the centre of both slots is 0, nothing is sent until a script sets one.

```mermaid
flowchart LR
    PL["player position<br/>track point +0xA0"] --> N["near point<br/>centre - length"]
    N --> C["focus centre<br/>(slot 0 band ends here)"]
    C --> F["far point<br/>centre + length"]
    N -.->|"slot 0: DOF slots 33..<br/>flag 1"| D0["filters spread from<br/>near to centre"]
    C -.->|"slot 1: DOF slots 43..<br/>flag 0"| D1["filters spread from<br/>centre to far"]
```

The two bands are sent only by the field frame. In the track mode and in the battle the camera code sends no depth of field. The effect sequences and the event player send their own DOF requests.

## Actors in front of the camera

When the camera passes close to an actor, the actor would fill the picture and hide the player. The owner `inv` sets how such actors fade out. The fade applies only to the actors of the display models that `RgDispModelNextByKind(0x8006, ...)` returns, and among them only to actors whose draw flags have bit 0x20000 set.

### The fade value

`cameraActorFalloffUpdate` runs once per frame in `gameLoopSceneDisplay` (`src/main/gameLoop.c`), right after `messageSystemStep`, and in `cameraActorFalloffStep` of the game over screen. It does nothing in the camera mode -1 or when there is no actor of the display model with key 0, the player.

1. The reference is the distance from the camera position to the player position.
2. The near distance is the reference × the first fraction (`gCameraFalloffFractions`[0], 0.31 by default) and the far distance the reference × the second fraction (`gCameraFalloffFractions`[1], 0.62).
3. For each actor of those display models with bit 0x20000, `cameraActorFalloff` computes the value from the distance d between the camera and the actor: 0 when d is 0 or the near and far distances are equal, 0 when d is at or inside the near distance, 1 when d is at or beyond the far distance, and (d - near) / (far - near) between them.
4. The value is stored at +0x98 of the actor (a field the source leaves unnamed, `unmodeled_098`).

So with the default fractions an actor that stands in the first 31 percent of the way from the camera to the player is invisible, one beyond 62 percent is drawn normally, and the alpha grows linearly between them.

| Camera to actor, as a fraction of camera to player | 0 to 0.31 | 0.40 | 0.465 | 0.55 | 0.62 and beyond |
| --- | --- | --- | --- | --- | --- |
| Fade value | 0 | 0.29 | 0.5 | 0.77 | 1 |

### How the actor draw uses it

`src/main/xenoActor.c` multiplies the draw alpha of the actor by the value. When the alpha is 0 or less, the model is not drawn at all. The shadow of the actor is drawn only when bit 0x4000 of its draw flags is clear or the value is at least 0.7, so the shadow disappears before the model does. `cameraActorFalloffReset` sets the value of every actor of those display models back to 1.0, whatever its draw flags. It runs in `cameraInitModule` and when a scene starts (`src/main/gameScene.c`). The values keep their last level in the camera mode -1, because the update stops there.

### The inv natives

The owner `inv` has one native, in the table `gCameraOffsetNativeMethods` (0x3E3F00, in `src/main/segmentSpline.c`). The names "inv" and "Rat" are strings of `src/main/balloonCompositor.c`.

| Native | Arguments | Effect |
| --- | --- | --- |
| `Rat(near, far)` | 2 | Sets the two fractions to near / 100 and far / 100 (`cameraFalloffFractionsSet`) |

`Rat(31, 62)` restores the defaults. `Rat(0, 0)` makes the near and far distance equal, which gives every actor of the class the value 0, so all of them vanish.

```mermaid
flowchart LR
    CAM["camera position"] --- A1["actor at d"]
    A1 --- PL["player"]
    CAM -->|"reference r = distance to the player"| R["near = r × 0.31<br/>far = r × 0.62"]
    R --> V{"d"}
    V -- "d ≤ near" --> Z["value 0: model hidden"]
    V -- "near < d < far" --> M["value (d - near) / (far - near)<br/>shadow only from 0.7"]
    V -- "d ≥ far" --> O["value 1: drawn normally"]
```

## The cam natives

The owner `cam` has 26 natives in `gCameraNativeMethods` (`src/main/cameraScriptNatives.c`, 28 rows with the two empty rows at the end). A place script uses them to build its camera entries and its pair table, and to switch the camera mode. The functions behind them are in `src/main/scriptedCamera.c`, `src/main/game_camera.c` and `src/main/cameraModule.c`. Distances are given in hundredths of a unit and angles in hundredths of a degree. The natives divide by 100 and turn degrees into radians with the factor 0.017453279. All of them return 1, except `Cfcam` with a wrong number of arguments and `RotZ`, which returns nothing.

| Native | Arguments | Writes | Effect |
| --- | --- | --- | --- |
| `DefMov` | 2: curve, frames | Default pair | The blend used between cameras that have no pair record. Curve 0 to 8 only |
| `Mov` | 4: a, b, curve, frames | Pair record | The blend between cameras a and b, counted from 1, in both directions. Curve 0 to 8 only |
| `Start` | 2: n, kind | Edited entry | Opens entry n (1 to 40), resets it to the defaults and sets its motion kind when kind is 1 to 5 |
| `Exit` | 0 | Edited entry | Closes the edit |
| `Line` | 1: n | +0x94 | The record id n - 1, for n from 1 to 31. Other values are ignored. It does not test that an entry is open |
| `CamID` | 1: id | +0x94 | The record id as given, when it is positive |
| `Pos` | 3: x, y, z | +0x10 | The camera position |
| `AngYZ` | 2: yaw, roll | +0x20 | The pitch becomes 0 |
| `AngXYZ` | 3: pitch, yaw, roll | +0x20, +0x80 | The angles, also copied as the fixed direction |
| `Len` | 1: length | +0x90 | The offset length of kind 3 and the distance of kind 2 |
| `LockX`, `LockY`, `LockZ` | 1 each: value | +0x60 to +0x6C | Locks one axis of the camera position (kinds 2 and 3) |
| `Act` | 3: x, y, z | +0x70 | The look-at offset |
| `Limit` | 4: pitch min, pitch max, yaw min, yaw max | +0x50 | The limits of the aim |
| `Pers` | 1: fov | +0x30 | The field of view, in hundredths of a degree |
| `Front` | 1: distance | +0x04 | The lead distance of the view point |
| `Mode` | 1: flags | +0x96 | Bit 0: kind 1 aims along its key path |
| `FocusA`, `FocusB` | 5 each: centre, alpha, passes, length, count | +0xB0, +0xBC | The focus bands (see [Focus](#focus)) |
| `Chgid` | 1: id | Probe object | Switches the camera mesh to the 0x600 group with that keep id |
| `RotZ` | 1: roll | Pair table +0xC6C | The roll offset added in every field frame, in hundredths of a degree |
| `Cfcam` | 1 to 3: mode, frames, curve | Mode block | The camera mode, with an optional blend (see [A blend started by Cfcam](#a-blend-started-by-cfcam)) |
| `MovSignal` | 0 | Mode block | Sets the previous index to -1, a one-frame cut (`cameraMarkCut`) |
| `MovBlur` | 2 | Nothing | Returns 1 at once |
| `Focus` | 0 | Nothing | Returns 1 at once |

`Line` and `CamID` write the same field in two ways. `Line(1)` and `CamID(0)` would both mean id 0, but `CamID` refuses 0, so a script that needs block 0 uses `Line`. The source functions are `cameraEntrySetRecordId` and `cameraEntrySetRecordIdPositive`.

`RotZ` works outside the entries. Its offset stays until it is changed, applies to every entry and is cleared only by `cameraInit`. It is added after the waves, so it tilts the whole picture, shake included.

`MovSignal` cuts the camera without a blend in the next zone change and restarts the lead distance, the smoothing and the path easing from the current state. A script can use it before it moves the player far across the map, so the camera does not blend across the whole distance.

The 26 natives of `cam`, the 7 of `effcam`, the 11 of `bcam` and the one of `inv` make 45 camera natives. See [The camera modules](../scripting/natives.md#the-camera-modules) for the registration and the calling convention.

```mermaid
flowchart LR
    subgraph cam
        E1["Start / Exit"] --> ENT["camera entry"]
        E2["Pos, Ang*, Pers, Len, Act,<br/>Limit, Lock*, Front, Mode,<br/>Line, CamID, FocusA/B"] --> ENT
        P1["DefMov, Mov"] --> PAIR["pair table"]
        M1["Cfcam, MovSignal"] --> MODE["mode block"]
        R1["RotZ"] --> ROLL["roll offset"]
        C1["Chgid"] --> PROBE["camera probe mesh"]
    end
    subgraph effcam
        F1["Look, LookAct, AngXY, AngZ,<br/>Pos, PosCircle, Pers"] --> CH["timed channels"]
    end
    subgraph inv
        I1["Rat"] --> FR["fade fractions"]
    end
    subgraph bcam
        B1["AB, Start, Pos, Look,<br/>Cvr, RotZ, Wait"] --> BUF["shot buffer"]
        B2["Over, Overcam, Def, SoroMode"] --> DIR["battle director"]
    end
```

## The battle

The battle does not use the field camera. The camera director of the battle (see [The battle camera director](battle-engine.md#the-battle-camera-director)) works with the same three slots, the timed channels and the waves, plus two views of its own: the look-at phase for a pair of actors and the closing view at the end of a scene. This section describes the camera side of it. The shots, their lists and the flags of their command stream are on the battle engine page.

### The battle update

`battleResetState` in `src/main/battleMode.c` prepares the camera for a battle: it sets the phase copy (`syncMode`) to -1, puts studio camera 0 into state 4, selects the slots, clears the waves, forgets the last actor of the look-at phase (`cameraForgetLookAtActor`), drops the pending save and resets the battle record and the actor slots.

`battleCameraUpdate` replaces `cameraUpdateFrame` in the battle. It runs once per frame unless the director is suspended.

1. `cameraSlotsSelect` and `cameraPendingRestore`.
2. `actorSlotsLoadAll` reads the positions and radii of the eight actor slots.
3. `camShotResume` runs the command stream of the current shot and `camShotUpdate` turns the shot points into channel targets.
4. `battlePhaseDispatch` runs the phase: 1 and 2 step the timed channels (`cameraTracksUpdate`), 3 runs the look-at phase (`cameraAnimUpdate`) and 4 the closing view (`battleCameraFramingUpdate`).
5. `cameraWaveSlotsUpdate` adds the waves.
6. The phase is copied into `syncMode`, and `cameraSyncMove` moves the camera.

The battle frame has no camera blend update and no focus. The field of view of a shot is set at once to 0.6981312 when a shot starts (`camShotBegin` calls `cameraTablesClear` and `cameraFovSet(0, 0, 0.6981312)`).

```mermaid
flowchart TD
    A["battleCameraUpdate"] --> B["select slots<br/>restore the pending save"]
    B --> C["load the 8 actor slots"]
    C --> D["run the shot commands<br/>update the shot points"]
    D --> E{"phase"}
    E -- "1, 2" --> F["cameraTracksUpdate"]
    E -- "3" --> G["cameraAnimUpdate<br/>look-at phase"]
    E -- "4" --> H["battleCameraFramingUpdate<br/>closing view"]
    E -- "0" --> I["nothing"]
    F --> W["cameraWaveSlotsUpdate (waves)"]
    G --> W
    H --> W
    I --> W
    W --> S["syncMode = phase<br/>cameraSyncMove"]
```

### Shots on the channels

A shot is a stream of commands (see [Shots and their command stream](battle-engine.md#shots-and-their-command-stream)). On the camera side the commands become channel setters.

| Command | Camera effect |
| --- | --- |
| 2, start | `cameraTablesClear` and a field of view of 40 degrees at once |
| 3, look-at point | `cameraLookAtSet`: the staging point, so the camera aims at it |
| 4, eye point | `cameraPositionSet`, or `cameraOrbitSet` (an orbit around the look-at point) with shot flag 0x200 |
| 5, move | Its two numbers are the curve kind and the length in frames of the points that follow |
| 6, angle | `cameraRollSet`: the roll channel, with the length and curve of the last move |

`camShotUpdate` places the points between the two actors of the shot and passes them on. Points before the first move are written at once (length 0, curve 0). The points after a command 5 start channels with the curve and the length of that command. With shot flag 0x1 the points are refreshed in every frame, and `cameraLookAtRetarget` moves the end of the look-at channel along with the actors. With the fit flags of the shot the eye point is first moved back with `cameraViewFitMoveBack` until the chosen actors fit into the picture (see [Fitting points into the view](#fitting-points-into-the-view)).

### Fixed views of phase 1

Two functions of `src/main/battleCamShot.c` set a fixed view with the channels and enter phase 1, where only the channels run.

| Function | Position | Rotation | Field of view |
| --- | --- | --- | --- |
| `battleCameraResetFacing` | (2.99, 2.3, 8.56) at once, then a 20-frame channel to the same point | (-0.2487, 0.4267, 0) at once, then a 20-frame channel to the same angles | Unchanged |
| `battleCameraSetupSpecialMove` | (0, 1, 1.7) at once, then a 30-frame channel with curve 5 to the same point | Pitch 0.2705 and yaw -3.14159 at once, then pitch 0.8805 over 30 frames with curve 5 | 1.134463 (65 degrees), at once |

`battleCameraResetFacing` mirrors the view when the sine of the current yaw is negative: the x of the position and the yaw change sign, so the camera stays on the side it was on. The 20-frame channels lead to the same values they start from, so the view stands still. They only keep the channels busy. `battleCameraSetupSpecialMove` tilts the camera down from about 15.5 to about 50.5 degrees of pitch over 30 frames, with the slow-start curve, from a fixed point just behind the origin of the battle.

### The look-at phase

`camShotSetupPair(A, B)` (`src/main/battleCamShot.c`) prepares the record `gBattleRecord` (0x5578D0) for a view over actor slot A toward actor slot B and enters phase 3. In this phase `cameraAnimUpdate(record)` (`src/main/cameraWave.c`) places the camera every frame. The record is shared with the closing view, and the source names its fields after other uses.

| Offset | Source name | Contents in phase 3 |
| --- | --- | --- |
| +0x00 | | The camera position |
| +0x10 | `position` | The blended angles |
| +0x20 | | Field of view, 0.6981312 |
| +0x24 | `lookAtActorSlot` | Actor slot A, the actor the camera stands behind |
| +0x28 | `cameraActorSlot` | Actor slot B, the actor the camera looks toward |
| +0x2C | `radiusBase` | Base distance, 13.0 |
| +0x30 | `endAngles` | End angles |
| +0x40 | `startAngles` | Start angles |
| +0x50 | `transitionStep` | The step of the turn, 0 to 15, then 9999 |
| +0x54 | `started` | 0 before the first frame |

`cameraAnimUpdate` works as follows.

1. The target point is the vector of actor A of kind 0, raised by 2 (`actorSlotGetVector`). It is read on every frame.
2. On the first frame of the record only:
   - The subject point is the vector of actor B of kind 1, lowered by 10.
   - The end angles are the angles of a camera at the target point that looks at the subject point (`cameraAnglesBetween`), wrapped into the range from -pi to pi.
   - The start angles are the current camera angles, wrapped the same way.
   - The step starts at 0 only when the phase of the last frame was 3 as well and actor A is the actor of the last look-at phase (`gCameraLastLookAtActorSlot`, 0x550858). Otherwise it starts at 15, which is a cut.
3. While the step is below 15 it grows by 1.
4. While the step is 15 or less, the angles become the short-way blend from the start to the end angles with the weight `progressCurveQ15A(step / 15)`, the curve with the fast start. The camera is placed at the target point plus the vector (0, 0, 13 + the radius of actor A) turned by these angles (`pointPlaceAtAngles` and `pointRotateAtAngles` in `src/main/buttonPicture.c`). It therefore stands behind actor A and looks over it toward actor B.
5. When the step is 15 it becomes 9999. From then on the position and the angles are no longer computed.
6. The stored position, angles and field of view are copied to the slots, and actor A becomes the last look-at actor.

So a new pair view cuts in, and a new pair with the same actor A swings the camera around that actor in 15 frames. Once the view is reached, the camera stands still for the rest of the phase, even when the actors move. `cameraForgetLookAtActor` forgets the last actor, so the next look-at phase cuts in.

```mermaid
sequenceDiagram
    participant D as director
    participant R as gBattleRecord
    participant A as cameraAnimUpdate
    participant K as slots
    D->>R: camShotSetupPair(A, B): fov 0.698, distance 13, phase 3
    A->>A: first frame: end angles = camera at A + 2 up<br/>looking at B - 10 down
    A->>A: step = 0 if last phase 3 and same actor A, else 15
    loop every frame of phase 3
        A->>A: step < 15: step + 1
        A->>R: step ≤ 15: blend angles with curve A(step / 15)<br/>position = A + 2 up + turned (0, 0, 13 + radius A)
        A->>A: step 15 becomes 9999
        A->>K: stored position, angles and fov
    end
```

### The closing view

At the end of a scene `camShotEnd` clears the actor slots and enters phase 4, where `battleCameraFramingUpdate` (`src/main/battleCameraFraming.c`) uses the same record in another layout.

| Offset | Contents in phase 4 |
| --- | --- |
| +0x00 | The final camera position, fitted or given |
| +0x10 | Pitch and yaw of the view, and the start distance 5.0 in w |
| +0x20 | Field of view |
| +0x30 | The start position |
| +0x40 | The position of the last frame |
| +0x50 | Length in frames, 45 after `battleCameraRecordReset` |
| +0x52 | Frame count |
| +0x54 | Stage, 0 before the first frame |
| +0x56 | Mode: 0 fits the view to the actors |

1. On the first frame with mode 0, `battleCameraFramingMeanCentre` makes a ring of 8 points at the radius of each actor slot, around its vectors of kind 1 and kind 0 (`battleCameraRingEmitOffsetA`). `cameraAngleBoxGrow` collects for each point the pitch and the yaw of a camera at the point that looks at the record position, and keeps the smallest and the largest of each. The view angles become the middle of that box. Then `battleCameraFramingDraw` fits the camera position so that all ring points fit into the picture, with the screen margins 0.85 and 0.625, and keeps the height at 0.4 or more. This is done twice.
2. The start position is the final position moved 5 units back along the view (`cameraOrbitPosition`), no lower than 0.4.
3. With mode 0 the fit runs again on every frame, so the view follows the actors.
4. The frame count grows up to the length, and the camera moves from the start position to the final one with the weight `progressCurveQ15A(count / length)`. From the second frame on the result also moves only 25 percent of the way from the position of the last frame.
5. The position, the angles and the field of view are copied to the slots.

So the scene ends with the camera pushing in toward a view of the whole battle over about 45 frames. A record with a mode other than 0 skips the fit and uses the position and angles that `battleCameraRecordSetScale` stored, which is what the overlay (`camShotFinishScene`) and the native `Over` do.

```mermaid
flowchart TD
    A["phase 4, first frame"] --> M{"mode 0?"}
    M -- yes --> R["ring of 8 points<br/>around every actor slot"]
    R --> B["angle box of the points<br/>view angles = its middle"]
    B --> F["fit the position<br/>margins 0.85 × 0.625"]
    F --> S["start = 5 units back<br/>along the view"]
    M -- no --> S
    S --> L["each frame: count + 1<br/>weight = curve A(count / length)"]
    L --> P["position = lerp(start, final, weight)<br/>then 25 % from the last frame"]
    P --> K["copy to the slots"]
```

### The battle camera script

Scripts of the battle can write a shot of their own with the 11 natives of the owner `bcam` (`src/main/bcam.c`). They build the shot in the 384-byte buffer `gBattleRecordBuffer` (0x3E30F8) in the same float format as the shot tables, so the director runs it like any other shot. The buffer is the stream of the shot record `gBattleRecordBufferBaseStorage` (0x3E3278), whose name is スクリCam, most likely short for "script camera" (スクリプト). The one-entry list `gBattleTextCandidateIds` (0x3E3280) holds that shot.

| Native | Arguments | Record written | Effect |
| --- | --- | --- | --- |
| `AB` | 2: slot A, slot B | none | Sets the two actor slots of the shot (`battleSetActorSlots`) |
| `Start` | 1: flags | Type 2, flags | Submits the script shot for the two actor slots, clears the buffer, suspends other shot requests and writes the start command with the shot flags |
| `Pos` | 4: blend, x, y, z | Type 4 | The eye point. All four values / 100. The blend 0 is actor A, 100 actor B |
| `Look` | 4: blend, x, y, z | Type 3 | The look-at point, / 100 like `Pos` |
| `Cvr` | 2: curve, frames | Type 5 | A move. The numbers are stored as given |
| `RotZ` | 1: roll | Type 6 | The roll, hundredths of a degree to radians |
| `Wait` | 1: frames | Type 1 | Wait that many frames, stored as given |
| `Over` | 6: pitch, yaw, x, y, z, mode | none | Fills the closing view record: the angles in hundredths of a degree, the position / 100 and the mode (`battleCameraRecordSetScale`) |
| `Overcam` | 0 | none | Ends the scene and enters the closing view (`camShotEnd`) |
| `Def` | 2: slot, radius | none | Sets the radius of actor slot 0 to 7 to radius / 100 (`actorSlotSetRadius`). Another slot returns 0 |
| `SoroMode` | 0 | none | Lets the index shots play for enemy slots (`camShotIndexEnable`). The function is named `bcamSoroMode` |

The record writers share a cursor, `gBattleRecordCursor`. Each writes the type as a float, then its payload, and advances the cursor by the number of payload words of the type plus 1 (`battleRecordAdvance` with `gBattleRecordPayloadWords` {0, 1, 1, 4, 4, 2, 1, 0}). When the cursor has reached 0x16C bytes from the start, the buffer counts as full and the writers do nothing. A record has at most 5 floats, so the last one still fits into the 0x180 bytes. The rest of the buffer stays 0, which is the end command of a shot. `battleRecordAdvance` accepts types from 1 to 9, although the payload table has only 8 entries.

`Start` submits the shot before it writes the stream. `camShotSubmitRandom` picks the only entry of the list and makes the buffer the current shot, the buffer is cleared, and further submissions from the battle code are suspended (`camShotSuspend`) so the script shot is not replaced. The director reads the buffer as the current shot from the next frame on, so the commands that the script writes after `Start` are run as the stream reaches them. `bcamShotBufferBase` returns the start of the buffer and has no caller.

A short script shot looks like this:

```
AB(0, 3)                   party slot 0 and enemy slot 3
Start(0)                   start the shot, no flags
Look(0, 0, 100, 0)         look at actor A, 1 unit up
Pos(0, 200, 150, -300)     eye beside actor A
Wait(20)
Cvr(3, 30)                 smooth move over 30 frames
Look(100, 0, 100, 0)       look at actor B
Pos(100, -200, 150, -300)  eye beside actor B
Wait(30)
Overcam()                  closing view
```

```mermaid
sequenceDiagram
    participant S as battle script
    participant B as bcam natives
    participant F as shot buffer
    participant D as director
    S->>B: AB(a, b)
    B->>D: actor slots
    S->>B: Start(flags)
    B->>D: submit the script shot, suspend other shots
    B->>F: clear, write 2 flags
    S->>B: Look, Pos, Wait, Cvr, RotZ
    B->>F: append commands
    D->>F: run commands each frame until a wait or the end
    S->>B: Overcam()
    B->>D: phase 4, closing view
```

### Fitting points into the view

`cameraViewFitMoveBack(position, angles, points, count, firstPass, fov)` (`src/main/cameraViewFit.c`) moves a camera back along its view direction until a set of points fits into the picture. The points are 16 bytes each. The battle uses it for the shot flags 0x4 to 0x4000 (`battleCameraAnglesEmit` in `src/main/battleCamShotState.c`) and for the closing view (`battleCameraFramingDraw`).

1. `xglMatrixStackRotateVector` turns (0, 0, 1) by the yaw about y and the pitch about x. The result is the backward direction of a camera with these angles.
2. Up to 50 passes run:
   - `xglMatrixStackSetCameraView(position, angles)` builds the view matrix of the camera (in `src/main/battleCamShot.c`, it keeps the matrix in a static that the source calls `gCameraViewBuffer`).
   - `cameraViewFitExtremes` transforms every point by that matrix (`cameraViewFitProjectPoint`), divides x and y by the depth z, and picks the points with the smallest and the largest x and y on the screen.
   - `cameraViewFitPointDepth` measures for each of these four points how far the camera must move back so that the point lies on the edge of the picture. The edge comes from the 4:3 view direction of the field of view (`cameraViewportDirection`), scaled by the margins `gCameraViewFitMarginX` and `gCameraViewFitMarginY`. The distance is the depth of the closest point between the line of the camera axis, from (0, 0, 0) to (0, 0, -1), and the line from the point along the edge direction (`xglPointOffsetAlongDirection`). The largest of the four is kept.
   - When this is not the first pass of a call with `firstPass` set and the largest distance is below 0.1, the loop ends. Otherwise the position moves back along the backward direction by that distance. On the first pass of a call with `firstPass` set, the distance can be negative, so the camera may also move closer when the points have room.
3. The height of the result is kept at 0.1 or more.

The margins are set by `cameraViewFitSetMargins`. A margin below 1 keeps the points inside a smaller part of the picture.

| Caller | Margins x and y |
| --- | --- |
| `camShotSubmitRandom`, every battle shot | 0.7 and 0.55 |
| `battleCameraFramingDraw`, the closing view | 0.85 and 0.625 |
| `camShotSubmitScaled` | 0.95 and 0.95 |

`cameraAngleBoxGrow(min, max, point, camera)` (same file) is the helper of the closing view: it computes the angles of a camera at the camera position that looks at the point, wraps them into the range from -pi to pi, and grows the box of the smallest and largest pitch and yaw. The first point of a box (w of the maximum still 0) sets both corners.

```mermaid
flowchart TD
    A["back = (0, 0, 1) turned by yaw and pitch"] --> B["view matrix of the camera"]
    B --> C["screen x / z and y / z of every point<br/>pick min x, max x, min y, max y"]
    C --> D["for each of the four: distance back<br/>until it sits on the edge<br/>(fov, margins)"]
    D --> E{"largest < 0.1 and<br/>not a forced first pass?"}
    E -- yes --> G["height ≥ 0.1, done"]
    E -- no --> F["position += back × distance"]
    F --> H{"50 passes?"}
    H -- no --> B
    H -- yes --> G
```

## The skill board camera

The skill board page of the main menu draws its cells as 3D objects and looks at them with studio camera 1 (see [The skill board page](main-menu.md#the-skill-board-page) and [The skill board](../libraries/fonts-and-text.md#the-skill-board)). `src/main/cameraActor.c` holds the two functions that place that camera.

`skillBoardCellPosition(position, page, row)` gives the position of a board cell. The source calls the parameters "row" and "slot", but the first selects a page of four and the second a row.

| Value | Formula |
| --- | --- |
| x | row × 4 |
| y | `gSkillBoardPageY`[page & 3], the table {2, -2, 6, -6}. Page 2 subtracts `gSkillBoardRowOffset`[row] and page 3 adds it. Row 0 is 2 lower |
| z | 0 |
| w | 1 |

`gSkillBoardRowOffset` is {0, 1.5, 0.5, 0, 0, 0.5, 1.5, 0} for rows 0 to 7, so the outer pages bend toward the middle at the ends.

`skillBoardCameraAttach(actor, character, page, row)` sets up the board actor and moves the camera to a cell.

1. It sets the two stepped values of the actor (`setSteppedValue`) to 0 and 0x1000, stores the character, the page and the row, clears the hidden flag of the node list and lights the cursor.
2. When `skillBoardRowVisible` rejects that page and row for the character, the actor gets page 0 and row 0. The camera still uses the page and row of the arguments.
3. It computes the cell position with `skillBoardCellPosition`.
4. It sets studio camera 1 to mode 4 with the position (x, y - 1, 16), the rotation (0, 0, 0) and the field of view 0.69813174 (40 degrees).
5. It copies the position and the rotation into the actor, as the current and the previous pose, and switches the camera on.

The camera therefore always looks straight along -z from 16 units in front of the board, one unit below the cell. The callers are the menu code of `src/main/mainMenu.c`, and `src/main/skillBoardDraw.c`, which uses `skillBoardCellPosition` to draw the cells.

The same file holds two small tables of the status windows, `gCellColourRows` and `gCaptionIconCells` {0, 13, 12, 14, 15, 0, 0, 0}, which `src/main/menuStatusWindows.c` reads, and `skillBoardFadeClear`.

## Other functions of the camera files

| Function | File | Use |
| --- | --- | --- |
| `cameraSetPosition`, `cameraComputeAngles` | `src/main/game_camera.c` | The first stores a point in studio camera 0. The second sets the angles of studio camera 0 to those of a camera at that stored point that looks at the given point. Used by the actors of the minigame overlay (`src/ov04/actor.c`) |
| `globalFadeStart(n)` | `src/main/cameraTrack.c` | Sends GLOBAL FADE (command 0x23, mode 0) with the payload (n, 0, 0, 0, 128): a black fade at alpha 128 that clears over n frames (see [GLOBAL FADE](../libraries/screen-effects.md#global-fade-35-prev-fade-39-and-post-fade-40)). `src/ov04/minigame_main.c` calls it with 0 |
| `cameraCaptureOrRestoreSlots`, `cameraStepPending` | `src/main/game_camera.c` | The slot capture (see [Saving the camera around other screens](#saving-the-camera-around-other-screens)) |
| `cameraViewportDirection(out, fov)` | `src/main/cameraView.c` | The normalised direction (4/3, 1, -1/tan(fov / 2)) to the corner of a 4:3 view |
| `scratchWindowMapSet`, `scratchWindowScreenToLocal`, `scratchWindowLocalToScreen` | `src/main/cameraWave.c` | Map screen points into the space of a scratch window and back. They belong to the window code and are used by `src/main/balloonCompositor.c` and `src/main/windowFrame.c` (see [UI windows](../libraries/ui-windows.md)) |
| `cameraAnglesWrapPi` | `src/main/mapProbe.c` | Brings two angles into the range from -pi to pi |

### Code without callers

| Function or data | File | What it would do |
| --- | --- | --- |
| `cameraViewportCornerTablesBuild`, `gCameraCornerTables` (0x3E34C0) | `src/main/cameraView.c` | Fills a block of 16 rows of `gCameraCornerTables` with the corner directions of a 4:3 view, in pairs that outline the view |
| `cameraGetSavedPair` | `src/main/game_camera.c` | Returns the two cameras of the last blend |
| `cameraBlendPairRecord` | `src/main/game_camera.c` | Returns the address of the default pair |
| `bcamShotBufferBase` | `src/main/bcam.c` | Returns the start of the script shot buffer |
| natives `MovBlur` and `Focus` | `src/main/cameraScriptNatives.c` | Nothing, they return 1 |
