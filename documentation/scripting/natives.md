# Natives

A **native** is a function of the game executable that a script can call. The script virtual machine ([The SB virtual machine](sb-vm.md)) knows only its own opcodes. Everything that touches the game, such as placing an actor, opening a door, playing a sound, starting a battle command or fading the screen, is a native. Scripts name a native by two strings, the **owner** (the module, for example `runtime` or `bat`) and the **method** (for example `setPos`). The pair is turned into an index when the script is linked, and the call opcodes `0x49` and `0x4A` call the function behind it.

This page lists the natives of every module with their script name, their C function, the least number of arguments and their effect. It also describes how the native tables are registered, how a script is linked to them, and how a native reads its arguments and gives back a result. There are 327 natives in 22 tables.

[← Back to the overview](../README.md)

## Source files

| File | Contents |
| --- | --- |
| `src/main/find_native_method.c` | The tables of the `objx`, `cfmap`, `math` and `deb` owners and their natives, and `slotCreateBySelector` (`runtime.setNumber`) with its helpers |
| `src/main/slotObjectNatives.c` | Natives of `runtime` that place and set up objects: `setPos`, `setLocator`, `setPcSpeed`, `setFog`, the colour and fade natives, `setBattleMap` and the door natives |
| `src/main/scriptCommandNatives.c` | Natives of `runtime` for doors, enemies, encounters, messages, jumps, map changes, scene and event flags, system parameters, events and movies |
| `src/main/sbRuntimeNatives.c` | The `runtime` table `gSbRuntimeNativeTable` and the natives for pad reads, items, traps, minigames, vibration and similar |
| `src/main/scriptStoredValue.c` | Three natives: `waitRead` of `runtime`, which raises the byte limit of the disc reader, and the music natives `setBGM` and `changeBGM` of `sound`, which store the music number in `gScriptBgmNumber` |
| `src/main/idModule.c` | The `id` table with its 10 natives and `sbRegisterIdNatives`. The file also holds a save tier function and two debug print helpers that do not belong to the module |
| `src/main/partyNatives.c` | The `mm` table with its 22 party natives and `addDefaultNativeOwner` |
| `src/main/mapUnitTables.c` | The native method code table (the encounter codes of the field enemies) and the actor scan table (the item pickups) that `runtime.setNumber` reaches, and the footprint shapes of actors |

Other files hold tables or natives of the modules described below. They are named in the section of each module: `src/main/sb_vm.c` (the registry), `src/main/sb_natives.c` (arguments, `fade` and `filter`), `src/main/sbSoundNatives.c` (`sound`), `src/main/enepcNatives.c` (`enepc`), `src/main/messageRuntime.c` (`extalk` and `talk`), `src/main/segmentFile.c` with `src/main/databaseNatives.c` (`seg`, `database`, `modelviewer`), `src/main/cameraScriptNatives.c`, `src/main/bcam.c`, `src/main/cameraView.c` and `src/main/segmentSpline.c` (cameras), `src/ov02/robo_script.c`, `src/ov02/robo_unit_natives.c` and `src/ov02/robo_think.c` (`robo`) and the battle files listed under [The bat module](#the-bat-module).

## Overview

The table lists every owner with the number of natives, the file of its table and the place where it is registered.

| Owner | Natives | Table in | Registered by | Section |
| --- | --- | --- | --- | --- |
| `objx` | 24 | `src/main/find_native_method.c` | `sbNativeOwnersInit` | [objx](#the-objx-module) |
| `cfmap` | 14 | `src/main/find_native_method.c` | `sbNativeOwnersInit` | [cfmap](#the-cfmap-module) |
| `math` | 4 | `src/main/find_native_method.c` | `sbNativeOwnersInit` | [math](#the-math-module) |
| `deb` | 1 | `src/main/find_native_method.c` | `sbNativeOwnersInit` and `sbNativeOwnersAddExtra` | [deb](#the-deb-module) |
| `runtime` | 52 | `src/main/sbRuntimeNatives.c` | `sbNativeOwnersInit` | [runtime](#the-runtime-module) |
| `sound` | 16 | `src/main/sbSoundNatives.c` | `sbNativeOwnersInit` and `sbNativeOwnersAddExtra` | [sound](#the-sound-module) |
| `inv` | 1 | `src/main/cameraScriptNatives.c` | `cameraInitModule` | [camera](#the-camera-modules) |
| `cam` | 26 | `src/main/cameraScriptNatives.c` | `cameraInit` | [camera](#the-camera-modules) |
| `effcam` | 7 | `src/main/cameraView.c` | `cameraInit` | [camera](#the-camera-modules) |
| `bcam` | 11 | `src/main/bcam.c` | `cameraInit` and `cameraRegisterBcamNatives` | [camera](#the-camera-modules) |
| `extalk` | 7 | `src/main/messageRuntime.c` | `messageNativesRegister` | [extalk and talk](#the-extalk-and-talk-modules) |
| `talk` | 11 | `src/main/messageRuntime.c` | `messageNativesRegister` | [extalk and talk](#the-extalk-and-talk-modules) |
| `id` | 10 | `src/main/idModule.c` | `sbRegisterIdNatives` | [id](#the-id-module) |
| `enepc` | 12 | `src/main/enepcNatives.c` | `enepcRegisterNatives` | [enepc](#the-enepc-module) |
| `mm` | 22 | `src/main/partyNatives.c` | `addDefaultNativeOwner` | [mm](#the-mm-module) |
| `seg` | 3 | `src/main/segmentFile.c` | `scriptRegisterNatives` | [seg, database, modelviewer](#the-seg-database-and-modelviewer-modules) |
| `database` | 2 | `src/main/segmentFile.c` | `scriptRegisterNatives` | same |
| `modelviewer` | 1 | `src/main/segmentFile.c` | `scriptRegisterNatives` | same |
| `fade` | 5 | `src/main/sb_natives.c` | `sbNativeOwnersRegister` | [fade and filter](#the-fade-and-filter-modules) |
| `filter` | 7 | `src/main/sb_natives.c` | `sbNativeOwnersRegister` | same |
| `bat` | 60 | `src/ov02/formation_records.c` | `batNativesRegister`, called by address | [bat](#the-bat-module) |
| `robo` | 31 | `src/ov02/robo_think.c` | `sbRegisterNativeOwner`, called by address | [robo](#the-robo-module) |

The place set-up `gameSetupSceneNatives` in `src/main/gameScene.c` registers all 22 owners, the 20 of the main executable and the two battle owners `bat` and `robo` of the overlay OV02, whose registration functions it calls by their addresses. Every place therefore has all 327 natives, and the battle that a place starts runs its script against the same registry. `bat` is the interface of the ordinary battles and `robo` that of the E.S. battles (see [E.S. battle commands](../game/es-battle-commands.md)). Two development paths build smaller registries: `battleTestLoop` with 4 owners and 88 natives, and the battle test of `src/ov02/test.c` with 11 owners, see [Registration in the battle](#registration-in-the-battle).

A few natives do nothing. Examples are `cfmap.setFloorLightRatio` and `robo.dispTecList`. Others read a value and drop it, such as `bat.unitParaGet`. Scripts still call them, so they keep a place in the table.

```mermaid
flowchart LR
  subgraph Place["Place set-up: 22 owners, 327 natives"]
    F1["deb, runtime, objx<br/>cfmap, math, sound"]
    F2["inv, cam, effcam, bcam"]
    F3["extalk, talk, id, enepc"]
    F4["mm, seg, database<br/>modelviewer, fade, filter"]
    F5["bat, robo<br/>(OV02, by address)"]
  end
  subgraph Matuzawa["battleTestLoop: 4 owners"]
    B1["bat"]
    B2["deb, sound, bcam"]
  end
  subgraph Test["src/ov02/test.c: 11 owners"]
    T1["sbNativeOwnersInit owners"]
    T2["cam, effcam, bcam, bat, robo"]
  end
```

## The registry

The registry is in `src/main/sb_vm.c`. It is two global arrays and two counters. The owner array `sbNativeOwners` holds at most 128 records and the method array `sbNativeMethodTable` at most 1024 records. `sbNativeTablesReset` sets both counters to 0 and `sbClearVmTables` calls it. A scene resets the tables before it registers its owners, so that a battle does not see the owners of the field.

| Record | Size | Fields |
| --- | --- | --- |
| `SbNativeOwner` | 12 bytes | The owner name (+0x00), a pointer to its first method in `sbNativeMethodTable` (+0x04), the number of methods (+0x08) |
| `SbNativeMethod` | 12 bytes | The method name (+0x00), the function (+0x04), the **minimum number of arguments** (+0x08) |

The third word of a method record is the least number of arguments that the call must carry. Some tables write it as a plain integer and others as four bytes. The VM checks it before it calls the function, see [Argument errors](#argument-errors).

`sbNativeOwnerAdd` takes the owner name and the table of method records. It returns 0 at once when the owner array already holds 128 records. Otherwise it writes the name and the start position into the next owner record and copies the 12-byte method records one by one into `sbNativeMethodTable` until it reaches a record with a null name. The limit of 1024 methods is tested before each copy. When it is reached in the middle of a table, the function returns 0 and leaves the records copied so far in the method array, but the owner is not counted, so `sbFindNative` never finds it. After the last record it stores the count, counts the owner and returns 1. No registration in the game comes near either limit (see [Counts](#counts)).

A table must end with a record whose name is null. The `mm` table `gPartyNativeMethods` in `src/main/partyNatives.c` is declared with exactly 22 rows and no closing row. The copy of `mm` therefore reads past the table. The data that follows it in memory is `gEquipKindTypes` (bytes 4, 2, 1, 0 and twelve zeros), so the copy takes one stray 23rd record, with the name pointer `0x00010204` and no function, and stops at the record after it, whose first word is zero. No script can call the stray record, because no name matches it.

```mermaid
flowchart TD
  A["sbNativeOwnerAdd(name, methods)"] --> B{"owners >= 128"}
  B -- yes --> C["return 0"]
  B -- no --> D["owner record: name,<br/>start = methods in use"]
  D --> E{"record has a name"}
  E -- yes --> L{"methods >= 1024"}
  L -- yes --> M["return 0<br/>owner not counted"]
  L -- no --> F["copy 12-byte record<br/>into sbNativeMethodTable"]
  F --> E
  E -- no --> G["store the count,<br/>owners + 1"]
  G --> H["return 1"]
```

`sbFindNative` looks up a pair of names. It searches the owners by name, then the owner's methods by name, and returns the number `(owner << 16) + method`, where both indices count in registration order. It returns -1 when the owner or the method is missing. This number is what a linked script stores, so a script is tied to the registration order of its scene.

### Registration in the field

The place set-up (`gameSetupSceneNatives` in `src/main/gameScene.c`) registers the owners in this order. The order gives every owner its id, from 0 for `deb` to 21 for `robo`.

| Step | Function | Owners registered |
| --- | --- | --- |
| 1 | `sbNativeOwnersInit` | `deb`, `runtime`, `objx`, `cfmap`, `math`, `sound`. It first clears the native slots (`sbEventHandlersClear`) and the VM tables (`sbClearVmTables`) |
| 2 | `cameraInitModule` | `inv` with one native, `Rat` |
| 3 | `cameraInit` | `cam`, `effcam`, `bcam` |
| 4 | `messageSystemInit` through `messageNativesRegister` | `extalk`, `talk` |
| 5 | `sbRegisterIdNatives` | `id` |
| 6 | `enepcRegisterNatives` | `enepc` |
| 7 | `addDefaultNativeOwner` | `mm` |
| 8 | `scriptRegisterNatives` | `seg`, `database`, `modelviewer` |
| 9 | `sbNativeOwnersRegister` | `fade`, `filter` |
| 10 | `batNativesRegister` of OV02, called by its address (`func_A8E148` in the source) | `bat` |
| 11 | `sbRegisterNativeOwner` of OV02, called by its address (`func_AB3218` in the source) | `robo` |

### Registration in the battle

An ordinary battle does not touch the registry. The place set-up has already registered `bat` and `robo`, so the battle script of a place links against the same 22 owners as the place script, and the ids stay valid during the battle and after it.

Two development paths start a battle without a place and build their own registry. `battleTestLoop` in `src/ov02/battle_scene.c` is reached only from the test module `MatuzawaTest` (`src/main/mmathMatrixBetweenVectors.c`, by address). It calls `battleInit` in `src/ov02/scene_load.c`, which calls `sbClearVmTables` and then `batNativesRegister`, which registers `bat`. `battleTestLoop` then allocates the script image blocks (`battleModelBlocksAlloc`), calls `sbNativeOwnersAddExtra`, which registers `deb` and `sound`, and `cameraRegisterBcamNatives`, which registers `bcam`. That makes 4 owners with 88 natives. When its battles end it clears the tables again.

The battle test of `src/ov02/test.c` calls `battleInit` (clear, `bat`), then `sbNativeOwnersInit` (clear again, the six base owners), `cameraInit` (`cam`, `effcam`, `bcam`), `batNativesRegister` (`bat`) and `sbRegisterNativeOwner` (`robo`). Its registry has 11 owners with 246 natives.

```mermaid
sequenceDiagram
  participant B as battleTestLoop
  participant S as battleInit
  participant R as registry
  B->>S: battleInit
  S->>R: sbClearVmTables
  S->>R: batNativesRegister registers bat
  B->>R: battleModelBlocksAlloc
  B->>R: sbNativeOwnersAddExtra registers deb and sound
  B->>R: cameraRegisterBcamNatives registers bcam
```

## Linking a script to its natives

A script image (an `SB` file) lists its imports as words. The high 16 bits of an import word are the offset of the owner name in the image's name table and the low 16 bits the offset of the method name. `sbImageLinkImports` turns each word into a native number with `sbFindNative`. An image whose flag word is negative is already linked and is left alone. Otherwise the image receives the flag `SB_IMAGE_LINKED` (0x80000000).

When a native is not found, bit 0 of the VM state word (`sbStateWordGet`) decides. When the bit is set, the import is stored as -1 and linking goes on. When the bit is clear, the function returns 0 and the link fails. The call opcode does not test for -1: a call through such an import would read the owner record before the start of `sbNativeOwners`. No code of the game sets the bit, and `sbClearVmTables` clears the state word, so in this build a missing native always makes the link fail. The `SB_IMAGE_LINKED` flag is set before the imports are resolved, so a second link of an image that failed returns 1 without doing anything. The numbers are stored in the image, so a script must be linked again after the registry changes, which is why each scene clears and rebuilds the tables.

```mermaid
flowchart TD
  A["sbImageLinkImports(image)"] --> B{"flags negative"}
  B -- yes --> Z["return 1"]
  B -- no --> K["set SB_IMAGE_LINKED"]
  K --> C["for each import word"]
  C --> D["owner name = high 16 bits<br/>method name = low 16 bits"]
  D --> E["sbFindNative"]
  E --> F{"found"}
  F -- yes --> G["store (owner << 16) + method"]
  F -- no --> H{"state word bit 0"}
  H -- set --> I["store -1"]
  H -- clear --> J["return 0, link fails"]
  G --> C
  I --> C
  C -- done --> Y["return 1"]
```

## The calling convention

### Opcodes and the stack

The opcodes `0x49` and `0x4A` are the native calls. `0x49` carries a two-byte operand and `0x4A` a one-byte operand. The operand is an index into the table of native ids that the linker filled (the import section, which `sbOpCallNative` reaches through `sbImportSectionGet`). `sbOpCallNative` reads the native number there. The script has pushed its arguments on the thread's operand stack (`thread->stack`, with the stack pointer `thread->sp`) and then the number of arguments. A separate byte array `thread->tags` holds one tag byte for each stack word. Tag 0 marks a value that the script did not supply, tag 1 is a plain value and tag 2 a string or library key.

The stack grows towards higher indices, so the count is the top word and the last argument lies just below it. Argument k sits at index `sp - 2 - (count - k)`, and its tag at the same index of the tag array.

```text
 index                 stack word            tag byte
 sp - 1             +------------------+    +-----+
                    | count            |    |  1  |
 sp - 2             +------------------+    +-----+
                    | argument count   |    | tag |
                    +------------------+    +-----+
                    | ...              |    | ... |
 sp - 1 - count     +------------------+    +-----+
                    | argument 1       |    | tag |
                    +------------------+    +-----+
```

The thread has 0x80 stack words (`SB_STACK_WORDS`). There are 32 threads (`SB_THREAD_COUNT`), 8 jump slots per thread (`SB_SLOT_COUNT`) and a queue of 16 messages.

### Reading arguments

The natives read arguments with the helpers of `src/main/sb_natives.c`. The numbering starts at 1.

| Function | Result |
| --- | --- |
| `vmArgGet`(thread, k) | The value of argument k. It is a fatal error (`sbFatal`) when k is 0 or above the count |
| `vmArgTagGet`(thread, k) | The tag byte of argument k |
| `vmArgTagIsZero`(thread, k) | 1 when k is above the count or the tag is 0, which means the argument was left out |
| `vmArgFloatGet`(thread, k) | Argument k as a float, multiplied by 0.01 |
| `vmArgGetOrDefault`, `vmArgFloatGetOrDefault` | The same, with a default for an omitted argument |
| `vmStringGet`(thread, key) | For an argument that is a library key (tag 2), a pointer to the entry in the linked library, usually a string. Otherwise the value itself |
| `sbLibraryEntryGet`, `sbGlobalEntryGet` | An entry of the library or of the global section |
| `sbGlobalSectionWordAddress` | The address of a word of the global section |

A native that accepts **omitted arguments** tests the count (`VM_PLUGIN_CNT_GET`) or `vmArgTagIsZero`. Values in hundredths come from `vmArgFloatGet` or an explicit division by 100. Angles are in hundredths of a degree, and the natives convert them to radians. Colours are bytes from 0 to 255.

### Argument errors

When the count is below the minimum of the method record, `sbOpCallNative` calls `sbSlotJumpRequest(thread, 2)`, which stores the jump key 2 and the current pc in the thread. The request does not stop the operation: the native function is still called in the same step, with whatever arguments the script pushed, and its result is stored as usual. The pending jump is handled afterwards, when the VM runs `sbSlotJump` for the thread. A thread can hold a jump slot for a key, and then execution continues at the target of that slot. No code in the game stores such a slot (`sbThreadSlotStore` has no caller), so in practice the request is never caught: `sbSlotJump` restores the pc, calls `sbSlotJumpUnhandledKey`, which decodes the failed operation, and ends in `sbFatal`, which reports the thread and loops forever. Key 1 is used for a division by zero (`SB_SLOT_KEY_ZERO_DIVIDE`) and ends the same way. Natives that accept only a range of counts, such as `setNumber` (2 to 4), request key 2 themselves when the count is outside the range. The jump slots are described on the [SB virtual machine page](sb-vm.md).

### Return values

A native returns an integer. The VM does not push it. It stores the value in the thread (offset +0x0C), drops the arguments and the count from the stack, and the next opcode `0x4B` (`sbOpPushNativeResult`) pushes the stored value with tag 1 when the script uses it. The diagram shows the whole call. The minimum test only requests the error jump, and the native is called in both cases. A script that ignores the result never pushes it. For a function declared as returning nothing the stored word is whatever the callee left in the return register.

```mermaid
sequenceDiagram
  participant T as script thread
  participant V as sbOpCallNative
  participant N as native function
  T->>V: opcode 0x49 or 0x4A with import index
  V->>V: native number from the id table
  opt count < minimum
    V->>T: sbSlotJumpRequest(thread, 2)
  end
  V->>N: func(thread, status pointer)
  N-->>V: result, status
  alt status == 1
    V-->>T: return 1, pc and stack unchanged
  else status == 0
    V->>T: result to thread word 0x0C, drop count + 1 words
    T->>T: opcode 0x4B (sbOpPushNativeResult)<br/>pushes the result with tag 1
  end
```

### Natives that wait

Some natives take a second parameter, a pointer to a status word. A native that has to wait (a message window that is open, a face cut-in that is in use, a sound that is busy) writes 1 to the status word. When `sbOpCallNative` sees status 1 it returns 1 without moving the pc or the stack, and the VM calls the native again on the next step. The native is therefore a poll. It returns without writing the status when the wait is over. The names in the C source often describe the poll result (`done`, `busyFlag`) and not the state that is written, so each native is documented here by what it does to the script. The wait natives of `robo` are `eventEnd`, `kaoWait` and `msgWait`, those of `bat` are `msgWait`, `adxWait`, `captionWait` and `rainLoadWait`. The `extalk` natives `MsgWait` and `KeyWait` and the `talk` natives `Msg`, `Think`, `Sys`, `SelResult`, `EvtMsg`, `EvtEnd`, `DebSlot` and `Slot` wait in the same way.

### Handler words and messages

The `runtime.message` native stores an entry point in a table of seven handler words (`gSbEventHandlers`, see the `runtime` section). `sbEventMessagePost`(kind, a, b) posts a message to a new script thread at that entry. The message carries the kind and the two words a and b, and the thread starts in the place script (`gSbPlaceScriptBuffer`). When no entry is stored for the kind, nothing is posted and the function returns 0. The callers use the kinds 0 (`src/main/breakablePart.c` and `src/main/playerSpawner.c`), 1 (`src/main/breakablePart.c`), 2 (`src/main/treasureBoxHandlers.c` and `src/main/pickupHandlers.c`), 3 (`src/main/gameScene.c`), 5 (`src/main/trap.c`) and 6 (`src/main/doorSpawner.c`). No caller posts kind 4.

## The objx module

`objx` works on the **slots** of the map: the display model records that [Map units](../game/map-units.md) describes (`RgDispModel`, kept in a table of 255 records, searched by `RgDispModelFindByKey`). Every `objx` native takes the **key** of a slot as its first argument. A key of 0 returns the table's fallback record, and a key that no live slot carries makes the native return 0 without doing anything. The slot field `kind` tells what the slot holds. The kinds that the natives test are 2 (a model), 4, 7, 16, 512, 1024, 0x4000 (a visual effect, see [sef](../libraries/sef.md)) and 0x10017.

Positions, sizes and scales are passed in hundredths. Angles are hundredths of a degree and are converted to radians by the native. A frame count of 0 or less counts as one frame. An argument that the script leaves out (a zero tag) keeps the present value in most natives. All natives are in `src/main/find_native_method.c`. The table `gSbObjxNativeTable` has 24 rows.

| Script name | C function | Minimum arguments | Returns | What it does |
| --- | --- | --- | --- | --- |
| `setSize` | `sbNativeSetModelSize` | 1 (at most 5) | 1, or 0 | Sets the collision extents of the slot's model. Arguments: key, mode, x, y, z. Mode 0 stores x and y and uses x as the radius. Mode 1 stores x, y and z and takes half of the XZ length as the radius. An omitted value keeps the stored one. Any other mode returns 0 |
| `setOffsetPivot` | `sbNativeSetObjectOffsetPivot` | 1 (at most 4) | 1, or 0 | Adds an offset (x, y, z) to the model position and stores the negated offset in the model's `vector60`, so that the same call without arguments undoes the last shift. Omitted components use the value stored in `vector60` |
| `setAttr` | `sbNativeSetObjectFlags` | 2 (at most 3) | 1, or 0 | Sets or clears the bits of a mask in the slot's `flags`. Arguments: key, mask, enable (default 1). When the mask contains 0x400000 the native also updates a kind 1 slot: its two slot words are always cleared, and when the bits are being cleared (enable 0) bit 0x10000 of `flags0C` is set while the state timer is above 0 and cleared otherwise. It then re-enables the model's actor channel (`XenoActorRequestLocalBlend`, `XenoActorCheckMode`) |
| `setAttr2` | `sbNativeSetObjectStatusBits` | 2 (at most 3) | 1, or 0 | The same for the slot's `statusFlags`: key, mask, set (default 1) |
| `setUnduID` | `sbNativeSetObjectBindMode` | 1 (at most 2) | 1, or 0 | Calls `mapUnitBindGround` on the slot with a mode (default -1). A negative key applies it to every slot of kind 0x10017. The dispatcher picks the binder by the slot's spawn kind (emitters, playback set-up, actor children and so on) |
| `setFootID` | `sbNativeSetObjectShortA` | 2 | 1, or 0 | Stores a value in the halfword `shortA` of the slot. A negative key stores it in every slot of kind 7 |
| `setParent` | `sbNativeSetObjectParent` | 2 | 1, or 0 | Makes the slot of argument 1 a child of the slot of argument 2 with `RgDispModelSetOwner`. A negative second argument removes the owner. A missing target returns 0. The native itself accepts 1 or 2 arguments, but it always reads argument 2 |
| `setCollision` | `sbNativeSetObjectChildState` | 2 | 1, or 0 | Calls `mapUnitCollisionSet`: for slots of kind 2, 4, 16, 64, 256 and 512 a nonzero mode reclaims the child's channel and zero marks it pending |
| `getParam` | `sbNativeGetObjectTransform` | 2 | The value, or 0 | Reads a component of the slot, rounded after multiplying by 100: field 0 to 2 the position, 3 to 5 the rotation (wrapped to one turn) and 6 to 8 the scale |
| `setParam` | `sbNativeSetObjectParam` | 3 | 1, or 0 | Sets a property chosen by argument 2 (table below) to argument 3 |
| `setRGB` | `sbNativeSetEffectVector` | 4 | 1, or 0 | For a slot of kind 0x4000 with a live effect: sets the effect's vector to (x, y, z) in hundredths with the slot's own w (`sefHandleSetColour`) |
| `delete` | `sbNativeDeleteObject` | 1 (at most 2) | 1, or 0 | Frees the slot with `mapUnitRelease`. With mode 1 and a kind 16 slot that links another slot, the linked slot of kind 512 or 1024 is first reset to its defaults |
| `move` | `sbNativeMoveObject` | 2 (at most 5) | 1, or 0 | Starts a linear move: `mapUnitMoveStart` divides the distance to the target by the frame count. Arguments: key, frames, x, y, z. An omitted coordinate keeps the slot's present coordinate |
| `moveOffset` | `sbNativeMoveObjectOffset` | 2 (at most 5) | 1, or 0 | The same, but the arguments are added to the present position, omitted ones count as 0 |
| `rotate` | `sbNativeRotateObject` | 2 (at most 5) | 1, or 0 | Starts a rotation with `mapUnitRotateStart` over the frames. Angles in hundredths of a degree, omitted ones keep the present angle |
| `scale` | `sbNativeScaleObject` | 2 (at most 5) | 1, or 0 | Starts a scale change with `mapUnitScaleStart`. Omitted components keep the present scale |
| `transparent` | `sbNativeTransparentObject` | 3 | 1, or 0 | `mapUnitFadeStart`: moves the slot's ratio (transparency) to argument 3 divided by 100, clamped to 0..1, over the frames of argument 2 |
| `progress` | `sbNativeProgressEffect` | 2 (at most 3) | 1, or 0 | Advances the effect of a kind 0x4000 slot with `sefRunEffectFrames`(handle, x, y). The key may be omitted or negative to act on every effect slot. The third argument defaults to 5 |
| `pause` | `sbNativePauseEffect` | 2 | 1, or 0 | Sets or clears the pause flag of the effect of a kind 0x4000 slot (`sefHandleSetFrozen`) |
| `isModelPC` | `sbNativeIsModelPc` | 1 | 1 or 0 | 1 when the slot is of kind 2 and its state word masked with 0x7FFF0000 equals 0x02000000, which marks the player's model |
| `setTargetOffset` | `sbNativeSetTargetOffset` | 1 (at most 4) | 1, or 0 | Stores x, y, z (hundredths) in the slot's `vectorC0`. Omitted components stay |
| `sendSignal` | `sbNativeEntrySetFlag` | 2 | 1, or 0 | When argument 2 is 0, clears slot flag 0x800000, sets 0x800 and calls `breakableCountdownStart`(slot, 1). Any other value returns 0 |
| `trapEffect` | `sbNativeTrapEffect` | 1 | 1 or 0 | Returns whether `characterStunStart`(slot, 1) started an effect |
| `sikomi` | `sbNativeSikomiObject` | 2 (at most 3) | 1, or 0 | Links the slot of argument 1 to the slot of key 2 through `linkedSlot` and moves the linked slot to the position of the first (`mapUnitSetPosition`). Key 0 removes the link. A linked slot of kind 4 also receives flag 8 and `mapUnitCollisionSet`(slot, 0). Mode 1 as third argument also detaches the first slot's entry (`breakableDetachOpenBox`). Mode 0 or an omitted mode does nothing more, and any other mode returns 0 after the link is made |

`setParam` sets one property of the slot, selected by argument 2:

| Selector | Property | Value of argument 3 |
| --- | --- | --- |
| 0 | `halfScale` | Hundredths |
| 1 | `field13C`, a set of option bits | Bits. Any bit of the mask 0xEEEEEEEE makes the native return 0 |
| 2 | Shadow strength of the actor (+0xA0) | Hundredths, clamped to 0..1 |
| 3 | Primary slot kind setting (`breakableShakeClassSet`) | Passed as is |
| 4 | Secondary slot kind setting (`breakableEffectSet`) | Key of a name in the script's library. It is turned into an effect number by `srsParseEffectFileName` |
| 5 | Tertiary slot kind setting (`breakableVoiceSet`) | Passed as is |
| 6 | Bit 0x80000000 of the model's `flags90` | Nonzero clears it, zero sets it |
| 7 | Bit 0x20000 of the model's `flags90` | Nonzero sets it, zero clears it |
| 8 | `field138` | Hundredths |
| 9 | Emitter scale (`terminalScaleSelect`) | Passed as is |
| 10 | Handle of a kind 4 slot | Passed as is. Other kinds return 0 |
| 11 | `shortB` | A step from -1 to 3. Other values return 0 |
| 12 | Bit 0x100000 of `statusFlags` | Nonzero clears it, zero sets it |

Selectors above 12 make the native return 0.

## The cfmap module

`cfmap` sets up the look and the state of the map itself: gravity-like scale values, floor and point lights, the animation of map parts and their visibility. Its table `gSbCfmapNativeTable` in `src/main/find_native_method.c` has 14 rows. Most of its natives write into the game state block that `stateBlockGet` returns (`gGameStateBlock`, see [Maps and collision](../game/maps-and-collision.md)). The block holds a pointer to the map's own object, `partsSelf` at offset 0x830, and two float tables for the parts of the map.

The script names do not always match what the functions do. `setGravity` stores two scale values, `setFloorLightID` sets a timeout of the map probe, and `setFloorLightRatio` does nothing. The table below describes the functions.

| Script name | C function | Minimum arguments | Returns | What it does |
| --- | --- | --- | --- | --- |
| `setGravity` | `sbNativeSetPartScales` | 0 (at most 2) | 1, or 0 | Stores `partsScaleA` (argument 1 as -value / 100 / 465, default -0.0210752692) and `partsScaleB` (argument 2 / 100, default 0.5) in the state block |
| `setFloorLightID` | `sbNativeSetMapProbeTimeout` | 0 (at most 1) | 1, or 0 | Stores argument 1 (default -1) as the map probe timeout (offset 0x9E0 of the state block) and passes it to `mapFloorLightSelect` |
| `setFloorLightRatio` | `sbNativeReturnZero` | 0 | 0 | Does nothing |
| `setFloorLightRatio2` | `sbNativeSetPointSlotFractions` | 2 (2 to 5) | 1, or 0 | Builds three fractions and passes them with a mode to `floorLightRatioStore`. Argument 2 is the mode. Argument 3 (default 40 percent) is the first fraction. Arguments 4 and 5 default to half of what remains (1 minus the first fraction, halved) |
| `setLight` | `sbNativeSetLight` | 1 (1 to 7) | 1, or 0 | Edits one light of the map's light table. Argument 1 selects it: 0 and 1 are the two directional lights (direction and colour), 2 is the ambient colour, 3 is the fog entry, which receives only the direction, with w set to 1. Other values return 0. Arguments 2 to 4 are red, green and blue from 0 to 255 (green and blue default to red, red defaults to 0). Arguments 5 to 7 are the direction in hundredths, defaulting to the direction of light 0, and the vector is normalized. For light 3 argument 2 is not a colour. It is the shadow strength in hundredths (default 0.2), written to the shadow strength of the place (+0xC74 of the state block, see [Maps and collision](../game/maps-and-collision.md)) and to the shadow strength (+0xA0) of the actor of every unit of the kinds in the mask 7 (the player, people and cast characters, see [Actors](../libraries/actors.md)) |
| `setPointLight` | `sbNativeSetPointLight` | 8 (exactly) | 1, or 0 | Places a point light on an object. Arguments: slot key, red, green, blue (0 to 255), then four hundredths values. The call goes to `xenoActorLightSetPointLight` with flag 1, see [Actors](../libraries/actors.md) |
| `unsetPointLight` | `sbNativeLightClear` | 1 (exactly) | 1, or 0 | Clears the actor light slot of argument 1 (`xenoActorLightSlotClear`) |
| `setFootEffect` | `sbNativeSetFootEffectSlot` | 2 (exactly) | 1, or 0 | Stores an effect number at `slotValue[index]` of the state block (offset 0xAE4, 100 entries). Argument 1 is the index, argument 2 the key of an effect file name in the script's library, parsed by `srsParseEffectFileName`. An index of 100 or more returns 0 |
| `setAnimFlg` | `sbNativeSetPartsFlags` | 2 | 1, or 0 | Edits the animation flags of one part of the map object: argument 1 the part, argument 2 the mode (0 sets, 1 clears, 2 resets), argument 3 the flags. The native requests the jump key 2 and returns 0 when argument 3 is missing, except for part 2, which may be called with two arguments. It has no upper limit on the count. Another mode returns 0. With no state block the native returns 0 at once |
| `setAnimFrame` | `sbNativeSetPartsFirstFraction` | 2 (exactly) | 1, or 0 | Sets the time fraction (argument 2 as a percentage, divided by 100) of the part of argument 1 of the map object (`xrgObjectSetPartsTime`) |
| `setAnimSpeed` | `sbNativeSetPartsSecondFraction` | 2 (exactly) | 1, or 0 | Sets the weight fraction (argument 2 as a percentage, divided by 100) of the part of argument 1 (`xrgObjectSetPartsWeight`) |
| `visibleMapParts` | `sbNativeSetMapPartVisible` | 2 (exactly) | 1 | Argument 1 is a bit number. The native sets or clears that bit in the array of 32-bit words at offset 0x2F0 of the map object. Argument 2 nonzero clears the bit, zero sets it |
| `transparentMapParts` | `sbNativeSetMapPartTransparency` | 2 (2 or 3) | 1, or 0 | For part index 0 to 0x100: sets bit 0 of `partsFlags[index]` from argument 2 and, when argument 3 is present, `partsScales[index]` to argument 3 / 100 |
| `setShootParams` | `sbNativeSetShootScales` | 0 (at most 2) | 1, or 0 | Stores `partsScaleC` (argument 1 / 100, default 3.0) and `partsScaleD` (argument 2 / 100, default 10000.0) |

## The math module

`math` has four natives in `src/main/find_native_method.c`, in the table `gSbMathNativeTable`. Scripts have only integers, so the natives scale: inputs are hundredths and outputs are ten-thousandths. The sine and cosine run on the vector unit VU0, through the micro-programs at 0x20 and 0xE8 (argument in `vf4`, result in `vf1`).

| Script name | C function | Arguments | Returns |
| --- | --- | --- | --- |
| `atan` | `sbNativeAtan2` | Exactly 2: x and y in hundredths | `srsAtan2`(x / 100, y / 100) times 10000, truncated |
| `cos` | `sbNativeCosine` | Exactly 1: an angle in hundredths of a degree | The cosine times 10000, truncated |
| `sin` | `sbNativeSine` | Exactly 1: an angle in hundredths of a degree | The sine times 10000, truncated |
| `random` | `sbNativeRandomRange` | Exactly 2: low and high | A random integer from low to high inclusive: low + `MMathMakeRandomInt`() % (high - low + 1) |

## The deb module

`deb` has one native, `put` (`sbNativeReturnOne`), which does nothing and returns 1. Scripts that print debug text link without an error.

## The runtime module

`runtime` is the largest field module. It creates and moves the objects of the map, controls fog and colours, starts scene changes, reads and writes the flags of the save, reads the pad and gives items. It has 52 natives. The table `gSbRuntimeNativeTable` is in `src/main/sbRuntimeNatives.c` and the functions are spread over `src/main/slotObjectNatives.c`, `src/main/scriptCommandNatives.c`, `src/main/sbRuntimeNatives.c`, `src/main/scriptStoredValue.c` and `src/main/find_native_method.c`. Nearly all of them use the global game loop block `gGameLoopRuntime` (see [Field](../game/field.md)).

The first native, `setNumber`, has a name that does not fit it. The function is `slotCreateBySelector` and it creates a slot of a given kind, so it is described first.

### Creating slots

`setNumber` takes 2 to 4 arguments: the **number** of the new slot (argument 1), a **selector** (argument 2) and up to two more values. The selector is one bit of a mask and says what kind of slot to create. Argument 3 and 4 may be numbers or strings. A string is passed as a library key with the argument tag 2, and the native turns it into a pointer with `vmStringGet`. Only selector 0x4000 uses the pointer of argument 3. For the other selectors a string in argument 3 leaves the value 0. A string in argument 4 is looked up and then dropped, so the value of argument 4 stays -1. The table shows which creation function each selector reaches. All of these functions belong to the map-unit system described on [Map units](../game/map-units.md).

| Selector | Function reached | Values used |
| --- | --- | --- |
| 0x2 | `personCreate` | number, argument 3 |
| 0x4 | `castCharacterCreate` | 0, number, argument 3 |
| 0x8 | `slotCreateKindFourByCode`: looks up a method entry for argument 3 and creates a kind four slot from it | number, argument 3 |
| 0x10 | `breakablePartCreate` | number, argument 3 |
| 0x40 | `breakableObjectCreate` | number, argument 3 |
| 0x80 | `invisibleActorCreate` | number |
| 0x100 | `doorLeafCreate`. When argument 4 is 0 or more it creates a second slot at number + 1 from argument 4 and links the two display models (`RgDispModelLink`), which is how a door gets its pair. The result is then that of the link | number, argument 3, optional argument 4 |
| 0x200 | `treasureBoxCreate` | number, argument 4, argument 3 |
| 0x400 | `pickupCreate` | number, argument 4, argument 3 |
| 0x2000 | `elevatorPartCreate` | number, argument 3, argument 4 |
| 0x4000 | `effectSlotCreate` with the effect number that `srsParseEffectFileName` makes from the string of argument 3. This is the slot of kind 0x4000 that `objx` drives | number, argument 4, effect |
| 0x8000 | `servicePointCreate` | number, argument 3, argument 4 |
| 0x20000 | `childPartCreate` | number, argument 3 |

Argument 4 defaults to -1 and argument 3 to 0. Any other selector returns 0. Selectors 0x8, 0x200 and 0x400 read the tables of `src/main/mapUnitTables.c`, see [The native code tables](#the-native-code-tables).

```mermaid
flowchart TD
  A["setNumber(number, selector, a3, a4)"] --> B{"2 to 4 arguments"}
  B -- no --> C["jump key 2, return 0"]
  B -- yes --> D["a3 = 0, entry = null, a4 = -1"]
  D --> E{"argument 3 given"}
  E -- "tag 2" --> F["entry = vmStringGet"]
  E -- number --> G["a3 = argument 3"]
  E -- no --> H
  F --> H{"argument 4 given"}
  G --> H
  H -- "tag 2" --> I["looked up, dropped"]
  H -- number --> J["a4 = argument 4"]
  H -- no --> K
  I --> K{"selector"}
  J --> K
  K -- "one of the 13 bits" --> L["creation function"]
  K -- other --> M["return 0"]
```

### Objects, doors and the player

| Script name | C function | Minimum arguments | What it does |
| --- | --- | --- | --- |
| `setPos` | `scriptSlotPlace` | 1 (4 or 5) | Places a slot. Arguments: key, x, y, z in hundredths and an optional angle in hundredths of a degree. An omitted value keeps the stored default of the slot. The position goes to `mapUnitSetPosition` and the angle becomes the Y component of the rotation (`mapUnitSetRotation`). The slot's actor receives the first word 30 (`XenoActorSetSolverPasses`) |
| `setLocator` | `scriptMovingActorCreate` | 8 (8 to 11) | Creates a moving actor: builds a set-up request from two words (arguments 1 and 2), a vector (arguments 3 to 5), a second vector (arguments 6 to 8), a scale (argument 9, default 1.0) and two angles (arguments 10 and 11, default 0) and returns the result of `locatorCreate`. Vectors are in hundredths |
| `setPcSpeed` | `scriptPlayerSpeedSet` | 1 (exactly) | Stores argument 1 * 0.01 / 30 (the product with 0.033333) in the `scaledArg` of the slot of key 0, the player's slot |
| `setDoorAttr` | `scriptDoorFlagBitsSet` | 3 (exactly) | Sets or clears a flag mask on a slot and on the object bound to it (`slotModelFlagBitsSet`). Arguments: key, mask, set |
| `setDoorParam` | `scriptDoorParamSet` | 2 | Sets a property of a slot and of its bound object. Argument 2 chooses: 0 the behaviour mode (argument 3), 1 a flag vector (x, y, optional z in hundredths), 2 an angle, where argument 3 is a flag passed with it (default 0) and argument 4 the angle in hundredths (default 0), 3 the scale in hundredths, which also sets the extent of the object to three times the scale, 4 the extent alone in hundredths, 5 a pair of words (defaults 96 and 97). The bound object receives the same value. Other choices do nothing, and the native returns 1 whenever the slot exists |
| `openDoor` | `scriptDoorOpen` | 1 | Starts the entry motion of a slot and of the slot it points to (the pair, at word 6 of the record). With a nonzero argument 2 the motions are finished at once instead (`doorMotionFinish`) |
| `closeDoor` | `scriptDoorClose` | 1 (exactly) | Starts the same entry motions in the closing direction |
| `chgTarget` | `scriptDispModelValueStore` | 1 (exactly) | Stores the key in the record of slot 0 (offset 0x210) when that key names an existing slot. Returns 0 otherwise |
| `exist` | `scriptExist` | 0 | Returns 1 when a slot with the key of argument 1 exists |
| `shadowRange` | `scriptShadowRange` | 2 (exactly) | Stores two percentages (divided by 100) as the two loop scales of the game loop block |
| `setKonishi` | `sbNativeActorPartsHide` | 0 (up to 7) | Each nonzero argument from 1 to 5 sets one bit (0x1 to 0x10) of the part hide flags of the game loop block. The native never clears these bits. A nonzero argument 6 is a percentage passed to `XenoActorSetFadeDistanceScale`. A nonzero argument 7 hides, on the actor of the state block, every part named in the table `gActorHidePartNames`: the seven names `space0000` to `space0006` |
| `dynamaki` | `sbNativeModelsTimeoutSet` | 0 (at most 1) | For every slot of kind 7 that has an actor, sets the actor's first word to argument 1 (default 30) |

### Fog, colour and the battle map

| Script name | C function | Minimum arguments | What it does |
| --- | --- | --- | --- |
| `setFog` | `scriptFogOverrideSet` | 8 (exactly) | Sets fog parameters. Argument 1 is the target: -1 the state block's fog actor, the effect system (`sefSetFogOverride`) and every slot, -2 every slot, any other number one slot. Arguments 2 to 5 are four values in hundredths. Arguments 6 to 8 are the colour (red, green, blue as given) and the alpha is fixed at 128 |
| `setColorFilter` | `scriptColorFilterSet` | 1 (1 or 6) | A nonzero argument 1 followed by five numbers stores the five numbers in the script parameter slots of the game loop block and switches the script parameters on. Argument 1 equal to 0 switches them off |
| `setMapAlphaInvert` | `scriptMapAlphaInvertSet` | 1 | Sets or clears bit 0x2000 of the loop flags |
| `setMapColor` | `scriptMapColorSet` | 3 (exactly) | Stores red, green and blue (0 to 255) divided by 255 in the colour fields of the state block |
| `setFadeColor` | `scriptFadeColorSet` | 3 (exactly) | Stores three bytes in the game loop block. The first two are masked with 0xFF and the third is stored as it is |
| `setBattleMap` | `scriptBattleMapSet` | 1 (exactly) | Stores argument 1 as the active handle and its low 16 bits with 0x06010000 as the pending handle |

### Scene changes, events and messages

| Script name | C function | Minimum arguments | What it does |
| --- | --- | --- | --- |
| `loadEnemy` | `sbNativeNoop` | 1 | Does nothing and returns 0 |
| `encount` | `scriptEncount` | 1 (1 or 2) | Calls `battleRequestSet`(0, argument 1, 0, 0, option) with the option of argument 2 (default 1). The call stores the effect mode and three parameters in the game loop block. An option of 0 makes the effect silent |
| `encountBoss` | `scriptEncountBoss` | 1 (1 to 4) | The same with a mode from 1 to 3: mode 1 uses argument 1 only, mode 2 adds argument 2 when it is nonzero, mode 3 adds argument 3 when that is nonzero. Argument 4 is the option (default 1) |
| `message` | `scriptEventHandlerSet` | 2 (exactly) | Stores argument 2 at index argument 1 of the seven handler words `gSbEventHandlers`. See the paragraph below |
| `jumpPos` | `scriptJumpPos` | 3 (3 to 6) | Adds a tracked point with `jumpPointAdd`(id, slot reference, user value, position). The id is argument 1, the others arguments 2 and 3. When argument 4 is present, arguments 4 to 6 (hundredths) are the position, otherwise the marker position of the id is used |
| `jumpLocator` | `scriptJumpLocator` | 1 (exactly) | Moves slot 0 to the marker position of argument 1 (`markerPositionGet`) and sets the first word of its actor to 0x1E |
| `mapPreload` | `scriptMapPreload` | 1 (exactly) | For a value of 0 or more, sets bit 0x400000 of the game flags and starts reading the record with that id from the disc (`gameIdFileLoad`). A negative value clears the bit |
| `mapJump` | `scriptMapJump` | 1 (1 to 3) | Requests a change to the value slot (scene) of argument 1, with the entry index of argument 2 (default -1), through `placeChangeRequest`. A value of 0 or less returns 0. See [Events](events.md) |
| `setNextMap` | `scriptNextMapSet` | 1 (1 or 2) | Stores the scene number and the entry index (default -1) in the game loop block for a later `jumpToNext` |
| `jumpToNext` | `scriptNextMapJump` | 0 | When the stored scene number is positive, requests the change with `placeChangeRequest` and returns 1, otherwise returns 0 |
| `event` | `scriptEventPlay` | 1 (at most 1) | Argument 1 must be a string (tag 2), otherwise the native returns 0. It looks the string up in the library, calls `xevAddModeBits`(1) and starts the event viewer on the text (`eventViewerRunEvent`). See [Cutscenes](cutscenes.md) |
| `mpeg2` | `scriptMoviePlay` | 1 (at most 1) | Argument 1 must be a string. The text is played as a movie with captions (`moviePlayWithCaptions`) |
| `openingNarr` | `sbNativeAlwaysSucceed` | 0 | Does nothing and returns 1 |
| `abort` | `scriptAbort` | 0 | Sets bit 26 of the loop flags (`gameAbortRequest`), which ends the intermission screen at once |
| `setIntermis` | `scriptIntermisSet` | 1 | Stores argument 1 (default 0) in a halfword. A nonzero argument 2 shows the intermission screen now (`intermissionScreenRun`) |
| `minigame` | `vmMinigame` | 0 | Calls `minigameRun` |
| `warningOff` | `scriptWarningOff` | 0 | Releases the scene effect handle (`warningEffectRelease`). A positive argument 1 is then set as the pending count (`warningOffFramesSet`) |
| `waitRead` | `sbNativeCdUpdateMaxByte` | 0 | Raises the disc reader's maximum byte limit to argument 1 (default 0x1E) with `xglCdSetReadDelay` |

The seven handler words work as follows. `message` stores the entry position of a script routine as handler number 0 to 6. The game code calls `sbEventMessagePost` (in `src/main/sbNativeOwners.c`) with a message kind, and when the word of that kind is not 0 the function posts a message with the two given values to a new script thread that starts at the stored position. The words are cleared when the owners are reset. The kinds are posted by the spawner and slot code: kinds 0 and 1 by the spawner actors, 2 by the display model update and the map scan, 3 by the scene resume, 5 by the flat slots and 6 by the slot spawner. The script thread side of the message is on the [SB virtual machine](sb-vm.md) page.

### Flags, the save and items

| Script name | C function | Minimum arguments | What it does |
| --- | --- | --- | --- |
| `getSceneFlag` | `scriptProgressGet` | 0 | Returns the save state index (`gStoryProgress`), a single number kept in the save data. `storyProgressTierGet` in `src/main/idModule.c` sorts it into four tiers at 116, 347 and 376, so it works as a progress counter |
| `setSceneFlag` | `scriptProgressSet` | 1 | Stores argument 1 as the save state index |
| `getFlag` | `scriptFlagGet` | 1 | Reads a flag. Bit 0x1000 of the argument selects the source: set, the save flag bytes (index masked to 0x1F), clear, the bitmap `gSaveBitmapA` |
| `setFlag` | `scriptFlagSet` | 2 | Writes argument 2 into the same two places. With bit 0x1000 the whole value is stored as a byte, otherwise only its bit 0 is written into the bitmap |
| `getSysParam` | `scriptSysParamGet` | 1 (exactly) | Returns a system value: 0 the first save tag, 1 and 2 two counters, 3 bit 21 of the game flags, 4 1 when the boot mode is 2, anything else 0 |
| `setSysParam` | `scriptSysParamSet` | 2 (exactly) | Sets or clears a game flag. Kind 0 uses 0x20 and also bit 0x100000 of slot 0, kind 1 uses 0x40000 and kind 2 uses 0x80000 |
| `getItem` | `scriptGetItem` | 2 (exactly) | Returns the count of an item. Arguments: category and item id. Category 10 returns the money total |
| `setItem` | `scriptSetItem` | 3 (3 or 4) | Adds argument 3 to the count of the item (category, id) with `itemCountSet`. Unless argument 4 is 0 it then plays voice 12 (`seVoiceStartDefault`) and shows a notice (`moneyNotice` for category 10, `itemNotice` otherwise). Returns the status of `itemCountSet` |
| `kisekae` | `scriptKisekae` | 2 (exactly) | Stores argument 2 in slot argument 1 of the 16 game over slot values (`partyCostumeSet`, slot numbers 1 to 16). Returns 1 on success and 0 for a slot above 16. A slot of 0 is not refused and writes the word before the table |

### Input, vibration and traps

| Script name | C function | Minimum arguments | What it does |
| --- | --- | --- | --- |
| `padRead` | `scriptPadRead` | 1 (exactly) | Reads pad 0: argument 0 returns the held buttons, 1 the pressed buttons, 2 the repeated buttons. Other values return 0 |
| `analogRead` | `scriptAnalogRead` | 1 (exactly) | Returns analog axis 0 to 3 of pad 0 |
| `vibration` | `sbNativeVibrationStart` | 0 | Arguments: pad value, duration in frames, start strength (default 255), end strength (default 0). When the pad value or the duration is nonzero it latches the pad value and starts a strong vibration (`Vibration_Set_Strong`), otherwise it stops the vibration |
| `setTrap` | `scriptSetTrap` | 3 (exactly) | Starts the spawner aiming at the point (x, y, z) in hundredths (`trapSetStart`) |
| `shootTrap` | `vmShootTrap` | 0 | Aims the spawner at the first slot of kind 0x10000 (`trapShootAim`) |
| `clearTrap` | `vmClearTrap` | 0 | Marks the kind 0x10000 slots whose handler is `trapStageStun` (`trapClearAll`) |

[Controllers and vibration](../libraries/xgl.md) explain the pad data.

## The sound module

`sound` starts and controls sound effects, BGM and streamed audio from scripts. It has 16 natives in the table `gSbSoundNativeTable` of `src/main/sbSoundNatives.c`. Two of them are in `src/main/scriptStoredValue.c`. The sound driver and the cue records are described on the [Audio](../architecture/audio.md) page. A sound is a **sound number** (a cue). The natives create records through `soundCueCommand`, whose first argument is the record kind. Volumes and pans use the driver scale 0 to 0x7F with 0x40 as the centre.

Most natives of `sound` return 1, a voice handle or a sound number: `se` returns the voice handle, `seFade` and `sePan` return the sound number of argument 1, `sePos` and `seLine` the voice or the stored id. Seven of them, `seStop`, `seID`, `adxLoad`, `adxFade`, `panMode`, `panPos` and `fx`, have no result, so the result word that the VM stores after them has no defined value. Volume arguments that the script omits default to 0x7F.

| Script name | C function | Minimum arguments | What it does |
| --- | --- | --- | --- |
| `setBGM` | `scriptBgmSet` | 1 | Stores argument 1 in the global `gScriptBgmNumber` and does not start anything |
| `changeBGM` | `scriptBgmChange` | 1 (1 to 3) | Stores argument 1 in `gScriptBgmNumber` and starts it with `musicQueuePlay`(sound, volume, a, a). Argument 3 is the volume (default 0x7F) and argument 2 is used twice (default 2) |
| `se` | `sbNativeSe` | 1 | Starts a sound effect: sound number, volume (default 0x7F), pan (argument 3 plus 0x40, clamped to 0 to 0x7F, left unset when omitted) and an optional track flag in argument 4. With the track flag a sound number below 256 reuses the live channel of that sound when there is one, and the number is stored in a track record. Returns the voice handle |
| `seStop` | `sbNativeSeStop` | 1 | Releases the sound of argument 1 (cue command 1) |
| `seFade` | `sbNativeSeFade` | 3 (3 to 5) | Starts a volume fade (record kind 3) for the sound of argument 1: from the current volume to argument 2 over argument 3 plus 1 ticks. Argument 4 is a delay in ticks and argument 5 stops the sound at the end of the fade |
| `sePan` | `sbNativeSePan` | 3 (3 or 4) | Starts a pan fade (kind 4) with the same arguments, without the stop flag |
| `sePos` | `soundPointSourceCreate` | 5 (5 to 9) | Binds a sound to a point (kind 5). Arguments: sound, x, y, z, radius (all in hundredths, through `vmArgFloatGet`), level (default 0x7F), a second parameter, a direction mode and an enable flag. When the enable flag is nonzero a voice is started at once. The record keeps 256 / radius as a scale. Returns the voice or the stored id |
| `seLine` | `soundLineSourceCreate` | 8 (8 to 12) | Binds a sound to a line (kind 6) from the point (x, y, z) to the end point (arguments 5, 6 and 7). The record stores the normalized direction and the length. Further arguments: radius (8), level (9), a second parameter (10), the enable flag (11) and the direction mode (12) |
| `seID` | `soundAreaAmbientCreate` | 2 (2 to 5) | Creates a zone record (kind 7) that is active at once. Arguments: sound, area id, level (default 0x7F), pan (plus 0x40, clamped) and zone flags (default 3) |
| `adxLoad` | `soundSlotLoadTrack` | 1 (1 or 2) | Builds the path `mev/` followed by the name of argument 1 (a string of the library) for sound slot argument 2 (default 1), pauses the slot, sets its volume to -1 and starts the numbered stream |
| `adxPlay` | `soundSlotPlayTrack` | 0 (0 to 2) | Unpauses slot argument 1 (default 1). With mode 2 in argument 2 the slot's path is attached to a cue record first, modes 1 and 2 clear the slot's loop flag |
| `adxFade` | `sbNativeAdxFade` | 2 (2 or 3) | Sets the volume level (argument 1) and ramp step (argument 2) of slot argument 3 (default 1) |
| `panMode` | `soundListenerModeSet` | 1 | Selects record argument 1 (cue command 9) |
| `panPos` | `soundListenerPlace` | 1 (1 to 5) | Gets a record with cue command 9 and the value -1, fills it with an id (default -3), a scale (default 10.0, hundredths) and a position (x, y, z in hundredths, default 0), then commits it with cue command 0xA |
| `fx` | `soundReverbPresetSelect` | 1 | Applies record argument 1 (cue command 0xB) |
| `roboFoot` | `sbNativeMapProbeRequest` | 1 | Probes the map under the player's slot (`mapSoundAreaProbe`). Mode 0 queues the default request (`scQueueDefaultRequest`). Modes 1 and 2 call `footstepCommand`(0, mode - 1, hit, 0) with the result of the probe. Other modes return 0. A likely reading is a sound chosen by the ground under the player, such as a footstep, but the cue command does not show it. See [Field](../game/field.md) |

## The id module

`id` sets up the map flags (the elevators and moving floors of the map) and the **undulate** data (the slopes, keep-off areas and camera or sound areas of the collision mesh). It has 10 natives, all in `src/main/idModule.c` in the table `idNativeTable`. The owner name `id` is a two-letter string, `gIdModuleName`, which sits in `src/main/undulate.c`. The method names come from strings in the same file. [Maps and collision](../game/maps-and-collision.md) explains the data the natives write.

Each native checks its argument count itself, because every row of the table has a minimum of 0. An error calls `sbSlotJumpRequest`(thread, 2) and returns 0. The first argument of the four elevator natives is an **id value**. `elevatorFindById` searches the eight map flag records for the one whose id word has this value and returns its index. When no record has the id the native raises the argument error.

| Script name | C function | Arguments | What it does |
| --- | --- | --- | --- |
| `elvActive` | `elevatorActiveSetNative` | Exactly 2: id, value | Sets or clears bit 0 of the flag byte of the map flag record |
| `elvNoOut` | `elevatorNoExitSetNative` | Exactly 2: id, value | The same for bit 1 |
| `elvMove` | `elevatorMoveStartNative` | Exactly 5: id, x, y, z, frames | Starts a move of the record's object to (x, y, z) in hundredths. Each of x, y and z is optional and an omitted one keeps the present coordinate. The frame count in argument 5 is required. `elevatorStartMove` computes the step per frame (1 / frames of the distance), and when the count is 0 the object jumps to the target at once. A move sets bit 2 of the flag byte |
| `elvSetBox` | `elevatorBoxSetNative` | Exactly 3: id, a, b | Passes a and b to `elevatorSetBox`. A first value of 0 clears the record's bit counter word and bit 3 of the flag byte, and the map flag mask keeps its value. Otherwise the global mask `gElevatorEdgeMask` becomes 1 shifted by (a - 1), a nonzero b sets bit (b + 3) of the record's counter word, bit 3 of the flag byte is set and any running move of the record stops: its deltas become 0 and its rows take the present position. The mapping of these bits to the collision test belongs to the map code |
| `slopeSet` | `undulateVectorSetInScaleNative` | Exactly 4: n, angle, a, b | Sets undulate point n (1 to 16). The point stores the sine and cosine of the angle (hundredths of a degree) and two values divided by 100. The point's mode becomes 2 |
| `slopeSpeed` | `undulateVectorSetPointScaleNative` | Exactly 4: n, angle, a, b | The same, but the first of the two values (a, argument 3) is also divided by 30 (a per-frame scale) and the point's mode becomes 1 |
| `slopeoff` | `undulateVectorEnableNative` | Exactly 2: n, enable | Enables undulate point n (1 to 16) when the second argument is nonzero, otherwise disables it (bit 2 of its flags) |
| `keepoff` | `undulateFlagSetNative` | Exactly 2: n, value | Stores the low byte of the value in keep-off flag n - 1 (n from 1 to 32) of the collision data. The flag switches the keep-off blocks of the map whose keep id is n: 0 removes their walls, and a value with bit 0 set also pushes the player out of their open edges. 53 maps of the disc have such blocks, 141 in all (see [Maps and collision](../game/maps-and-collision.md#keep-off-blocks-0x0b00)) |
| `camxid` | `undulateMaskBitSetNative` | Exactly 2: n, value | Sets or clears bit n - 1 of the 32-bit flag mask of the collision data. The value only decides between set (nonzero low byte) and clear |
| `seid` | `staticCollisionBindNative` | Exactly 1: group | Binds the static collision object to the record of group 0x700 with the keep id of the argument (`mapSoundAreaSelect`) |

The script names match the parts of the collision that the natives change: **elv** the elevators and their moving floors, **slope** the slope records, **keepoff** the keep-off blocks that close a passage, **camxid** the camera area meshes and **seid** the sound area mesh, whose area number picks the footstep sounds and the area sounds. Each part is described on [Maps and collision](../game/maps-and-collision.md#the-id-natives).

`src/main/idModule.c` also holds code that is not part of the module. `storyProgressTierGet` returns 0 for a save state index below 116, 1 from 116, 2 from 347 up to 375 and 3 from 376. `debugPrintTestBanner` prints the text `KomatsuTest` and calls `battleBenchMainLoop` of `OV02` at 0x00AB7538, the battle test bench of `src/ov02/test.c` (see [Debug tools](../game/debug-tools.md)). `debugPrintf` formats a message of up to 256 bytes and prints it with a newline. The function `sbRegisterIdNatives` registers the table.

## The enepc module

`enepc` controls the field enemies and non-player characters (see [Field enemies](../game/field-enemies.md)). The table `enepcNativeTable` in `src/main/enepcNatives.c` has 12 natives and its rows carry no minimum argument count, so each native checks the count itself. The owner name is the string `enepcModuleName` (`enepc`).

Every native takes a **model key** as argument 1, the key of a map slot as in [the objx module](#the-objx-module). The native finds the actor of that slot (`rgDispModelGetActorId`) and the **instance slot** that is bound to the actor (`slotFindActorBinding`). A model key of 0 stands for the scene model, the record that `RgDispModelFindByKey` returns for key 0 and that the scene state words belong to. A model whose actor id is 0 is skipped and the native returns 1 without doing anything. A model that has an actor but no bound instance slot raises the argument error (`sbSlotJumpRequest`(thread, 2)) and returns 0. Two natives turn these rules around. `motion` raises the argument error for a model without an actor and returns 1 when the instance slot is missing. `ExMotion` raises the error when the instance slot is missing and the key is not 0.

| Script name | C function | Arguments | What it does |
| --- | --- | --- | --- |
| `setAlgoType` | `enepcSetAlgoType` | Exactly 3: model, first, second | Starts the slot stream of the model's instance (`slotSetBehaviour`) with two values. The stream mode has bit 0 set for a model of kind 4 and bit 1 when the model's flag 0x100 is set. Then the value selector is reset to 0 and the pending flags are applied. A failed emit raises the argument error |
| `setParams` | `enepcSetParams` | At least 2: model, set-up size, then the set-up values | Applies a set-up record to the instance (`slotSetBehaviourParams`). The number of values after the first two must match the number that `slotBehaviourParamsArgCount` gives for the set-up size, and each value travels with its type tag. A mismatch raises the argument error |
| `talkAlgoType` | `enepcTalkAlgoType` | Exactly 2: model, value | Writes a 16-bit value into the instance's slot word (`npcSetTalkFlags`) |
| `talkStart` | `enepcTalkStart` | Exactly 1: model | Arms the instance slot (`slotArmTalkHandler`) and turns the model toward the player (`rgDispModelSetTurnToward`(1, model)) |
| `talkEnd` | `enepcTalkEnd` | Exactly 1: model | Clears the instance's arm flag (`slotDisarmTalkHandler`) and ends the turn (`rgDispModelSetTurnToward`(0, model)) |
| `pause` | `enepcPause` | Exactly 1: model | For a nonzero key, activates the instance's channel path (`slotBeginScriptControl`). For key 0 it suspends the stream channel (`playerScriptControlBegin`), sets bit 0x80000 in the model flags of slot 0 and, when its flag 0x100 is set, bit 0x100 in the scene state |
| `action` | `enepcAction` | Exactly 1: model | The reverse of `pause`. For a nonzero key it clears the instance's channel path and clears bit 0x10000 of the model record. For key 0 it clears bits 0x10000 and 0x80000 of slot 0, clears bit 1 of a scene word, resets the motion position and weight of the scene's motion state and resumes the stream channel |
| `motion` | `enepcMotion` | Exactly 6: model, a, b, c, d, e | Starts a motion: builds a five word record (a, b defaulting to 100, c plus 1 or 0, d plus 1 or 0, e) and applies it to the instance's playback state (`actorApplyMotionRequest`) or to the scene's. It then clears bit 0x20 of the state halfword at offset 8. The values after the model key are given as they are by the script |
| `ExMotion` | `enepcExMotion` | Exactly 2: model, payload key | Looks up a data block by its tag in the pool (`poolBlockFindByTag`) and stores the pointer of its first section at offset 1304 of the actor or of the scene's actor. The stored value is 0 when the block has no section |
| `defaultMotion` | `enepcDefaultMotion` | Exactly 3: model, record slot, value | Updates one byte of the playback record (`actorSetMotionTableEntry`) of the instance or of the scene |
| `lookat` | `enepcLookAt` | Exactly 5: model, a, b, c, d | Sends a draw-state record to the instance or scene (`npcScriptMoveFromSpec`) with type 0. Argument 2 defaults to -1 when it is omitted |
| `move` | `enepcMove` | Exactly 8: model, x, y, z, a, b, c, d | The same function with type 1. An omitted x, y or z defaults to the present position of the actor, multiplied by 100 |

Argument 1 is a map slot key. That makes the instance a record of the slot stream described on [Field enemies](../game/field-enemies.md), where the fields, the algorithm types and the motion records are explained.

## The camera modules

Four owners drive the cameras. Their functions are described in detail on [Cameras](../game/cameras.md), and the table gives the arguments and the call that each native makes. All values that scripts pass are integers and each native divides them by 100 (`SCRIPT_CAMERA_SCALE` is 0.01) unless the table says otherwise. A scaled angle is in degrees and the natives that need radians multiply it by pi / 180 as well.

### The cam module

`cam` edits the camera slots and the camera scripts of the field camera. Its table `gCameraNativeMethods` in `src/main/cameraScriptNatives.c` has 26 natives. The registration function `cameraRegisterNativeOwner` is called from the camera initialization in `src/main/game_camera.c`. Where the table says "script entry n", the native subtracts 1 from the script's number, so scripts count camera entries from 1.

| Script name | C function | Arguments | What it does |
| --- | --- | --- | --- |
| `DefMov` | `scriptCameraDefMov` | 2: slot, state | `cameraBlendDefaultSet`(slot, state) |
| `Mov` | `scriptCameraMov` | 4: kind, id, slot, state | `cameraBlendPairSet`(kind - 1, id - 1, slot, state) |
| `Start` | `scriptCameraStart` | 2: entry, mode | Activates a camera script entry (`cameraEntryOpen`(entry - 1, mode)) |
| `Exit` | `scriptCameraExit` | 0 | Clears the camera script state (`cameraEntryClose`) |
| `Line` | `scriptCameraLine` | 1: index | Sets the script index (`cameraEntrySetRecordId`(index - 1)) |
| `CamID` | `scriptCameraCamId` | 1: count | Sets the script count (`cameraEntrySetRecordIdPositive`) |
| `Pos` | `scriptCameraSetPosition` | 3: x, y, z | `cameraEntrySetPosition`(x, y, z), values in hundredths |
| `AngYZ` | `scriptCameraSetAngleYZ` | 2: y, z | `cameraEntrySetAngleYZ` |
| `AngXYZ` | `scriptCameraSetAngleXYZ` | 3: x, y, z | `cameraEntrySetAngles` |
| `Len` | `scriptCameraSetLength` | 1 | `cameraEntrySetOffsetLength` |
| `LockX`, `LockY`, `LockZ` | `scriptCameraLockX`, `scriptCameraLockY`, `scriptCameraLockZ` | 1 each | `cameraEntryLockX`, `cameraEntryLockY` and `cameraEntryLockZ` with the scaled value |
| `Act` | `scriptCameraSetLookAtOffset` | 3: x, y, z | `cameraEntrySetLookAtOffset` |
| `Limit` | `scriptCameraSetLimit` | 4 | `cameraEntrySetAimLimits`(a, b, c, d) |
| `Pers` | `scriptCameraSetFov` | 1 | `cameraEntrySetFov` |
| `Front` | `scriptCameraSetLeadDistance` | 1 | `cameraEntrySetLeadDistance` |
| `Mode` | `scriptCameraSetEntryFlags` | 1 | `cameraEntrySetFlags` (the value is not scaled) |
| `FocusA` | `scriptCameraSetFocusA` | 5: value, byte, byte, extra, byte | `cameraEntrySetFocusBand` with slot 0. Arguments 1 and 4 are scaled, the others are bytes |
| `FocusB` | `scriptCameraSetFocusB` | 5 | The same with slot 1 |
| `Chgid` | `scriptCameraSelectMesh` | 1: id | Loads the camera resource of that id (`cameraMeshSelect`) |
| `RotZ` | `scriptCameraSetRollOffset` | 1 | `cameraSetRollOffset` with the angle in radians. The function returns no value |
| `Cfcam` | `scriptCameraConfig` | 1 to 3 | Sets the camera mode of argument 1 (`cameraSetMode`). The mode -1 also clears the camera tables. Argument 3 (0 when omitted) is stored as a flag, and when it is nonzero argument 2 becomes the mode value, otherwise the mode value is 0. The mode record then goes to `cameraBlendStart`. A count outside 1 to 3 returns 0 without a jump request |
| `MovSignal` | `scriptCameraMovSignal` | 0 | Marks the camera object pending (`cameraMarkCut`) |
| `MovBlur` | `scriptCameraMovBlur` | 2 | Returns 1 and does nothing else |
| `Focus` | `scriptCameraFocus` | 0 | Returns 1 and does nothing else |

### The effcam module

`effcam` is the camera of visual effects. The table `gEffcamNativeTable` in `src/main/cameraView.c` has 7 natives. The registration function is `cameraRegisterEffcamNatives`. Six of the natives take the same last two arguments and pass them on with a vector or an angle: the length of the change in frames (0 applies it at once) and the kind of its progress curve. The C code calls the two "flag" and "index" (the timed channels are described on [The cameras](../game/cameras.md)). `Pers` takes a weight, a handle and a value instead.

| Script name | C function | Arguments | What it does |
| --- | --- | --- | --- |
| `Look` | `effcamNativeLook` | 5: x, y, z, frames, curve | `cameraLookAtSet`(vector, frames, curve) with the vector (x, y, z, 1) in hundredths |
| `LookAct` | `effcamNativeLookAct` | 3: actor, frames, curve | Takes the position of the actor of the given slot key, adds its Y offset and passes it to `cameraLookAtSet` |
| `AngXY` | `effcamNativeAngXY` | 4: x, y, frames, curve | Two angles in radians (z is 0) to `cameraRotationSet` |
| `AngZ` | `effcamNativeAngZ` | 3: z, frames, curve | One angle in radians to `cameraRollSet` |
| `Pos` | `effcamNativePos` | 5: x, y, z, frames, curve | `cameraPositionSet` |
| `PosCircle` | `effcamNativePosCircle` | 5: x, y, z, frames, curve | `cameraOrbitSet` |
| `Pers` | `effcamNativePers` | 3: weight, handle, value | `cameraFovSet`(handle, value, weight). The weight is argument 1 in degrees times pi / 180 without the division by 100 |

### The bcam module

`bcam` writes the script of the battle camera. Its table `gBcamNativeMethods` in `src/main/bcam.c` has 11 natives. Six of them (`Start`, `Pos`, `Look`, `Cvr`, `RotZ` and `Wait`) append one record to the battle record buffer (`gBattleRecordCursor`). The first float of a record is its type and the values follow. When the buffer is full (`battleRecordIsFull`) a native returns 1 and does nothing. Registration is `cameraRegisterBcamNatives`, called from the camera initialization `cameraInit` and, in the development path, from `battleTestLoop`.

| Script name | C function | Arguments | What it does |
| --- | --- | --- | --- |
| `AB` | `bcamSetActorSlots` | 2: slot a, slot b | `battleSetActorSlots`(a, b): the two actors the camera works with |
| `Start` | `bcamStart` | 1: value | Resets the text state, picks a random battle text entry for the two actors (`camShotSubmitRandom`), resets the record buffer, suspends the text state (`camShotSuspend`) and appends record type 2 with the value |
| `Pos` | `bcamPos` | 4 | Record type 4 with four values in hundredths |
| `Look` | `bcamLook` | 4 | Record type 3 with four values in hundredths |
| `Cvr` | `bcamCvr` | 2 | Record type 5 with two values as given |
| `RotZ` | `bcamRotZ` | 1 | Record type 6 with an angle in radians |
| `Wait` | `bcamWait` | 1 | Record type 1 with the value as given |
| `Over` | `bcamOver` | 6 | Five scaled values (the first two as radians) and a mode for `battleCameraRecordSetScale` |
| `Overcam` | `bcamOvercam` | 0 | Ends the text scene (`camShotEnd`) |
| `Def` | `bcamDef` | 2: slot, value | Stores value / 100 as the radius of battle actor slot 0 to 7 (`actorSlotSetRadius`). A slot outside 0 to 7 returns 0 |
| `SoroMode` | `bcamSoroMode` | 0 | Calls `camShotIndexEnable` |

### The inv module

The camera initialization `cameraInitModule` in `src/main/cameraModule.c` registers one more owner, named `inv` by the string `gInvNativeOwnerText`. Its table `gCameraOffsetNativeMethods` in `src/main/segmentSpline.c` has one native, `Rat` (`scriptInvSetFalloffFractions`, defined in `src/main/cameraScript.c`). It takes 2 arguments, scales them by 0.01 and sets the camera offset with `cameraFalloffFractionsSet`. The initialization first sets the offsets 0.31 and 0.62.

## The mm module

`mm` manages the party. Its table `gPartyNativeMethods` is in `src/main/partyNatives.c` and it has 22 natives. The owner is registered by `addDefaultNativeOwner`, and the script names (`pt` followed by a verb) come from the party table of earlier games of the series. The data behind them is the **roster table** `gBattleRosterTable`, described on [Party and growth](../game/party-and-growth.md). It holds two rosters. Roster 0 takes entry ids below 13 and has room for 7 entries. Roster 1 takes the ids 13 to 16 (`BATTLE_ROSTER1_FIRST_ENTRY_ID` is 0xD, `BATTLE_ROSTER1_LAST_ENTRY_ID` is 0x10) and has room for 4. Each roster has a cursor. The first 3 entries of a roster are the ones that the cursor can reach, and in roster 0 only entries with an id below 8 can hold the cursor. The **current roster index** says which of the two rosters the menus show.

Six of the natives are **load variants** of another native, with the suffix `_Load`. They do what the plain native does and then call `partyResourcesUpdate`, which re-caches the roster, rewrites the roster registers, rescales the player's models when the enlarged flag changed and loads streams. A script uses the plain forms while it sets up a party that is not shown yet, and the load forms when the change must take effect on the screen at once.

| Script name | C function | Minimum arguments | What it does |
| --- | --- | --- | --- |
| `ptInit` | `sbNativePartyInit` | 0 | Calls `newGameStateReset`: clears the roster table, the play-state header and the save image regions, stamps the start time and writes the default values of each character, which starts a new game state |
| `ptIn` | `scriptPartyIn` | 1 | Adds every argument (an entry id) to its roster with `battleRosterEntryIdAdd`. An id that is already in the roster, or a roster that is full, is skipped |
| `ptInTo` | `scriptPartyInTo` | 2 (exactly) | Adds entry id 1 and then moves it to the position of argument 2 by swapping it with its predecessor until it is there. A position outside the roster leaves it where it is |
| `ptOut` | `scriptPartyOut` | 0 | Removes every argument entry from its roster (`battleRosterEntryIdRemove`), later entries move down and the cursor follows. Without arguments both rosters are emptied (`battleRosterPairReset`) |
| `ptSetAtk` | `scriptPartySetFront` | 3 (exactly) | Takes three entry ids, 0 meaning none. All nonzero ids must belong to the same roster, otherwise the native returns 0. Each id is added when it is missing and swapped into place 0, 1 or 2 of its roster (`battleUpdateEntryKinds`). This sets the first three members of a roster |
| `ptSetLeader` | `scriptPartySetLeader` | 1 | Puts the cursor of the roster of entry id 1 on that entry. An entry at position 3 or later is first swapped to position 0. Returns 0 without an argument |
| `ptGetLeader` | `scriptPartyGetLeader` | 0 | Gives the entry id under the cursor of a roster. With an argument the roster is 1 when the argument is above 0, otherwise it is roster 0. Without an argument it uses the current roster. The C function is declared without a return value, so the id reaches the script as the last value the call left in the return register |
| `ptChangeMode` | `scriptPartyChangeMode` | 0 | Selects the current roster. With an argument the roster is 1 for a value above 0. Without an argument it toggles between the two |
| `ptGetNum` | `scriptPartyGetCount` | 0 | Gives the number of entries of a roster, chosen like for `ptGetLeader` |
| `ptGetMember` | `scriptPartyGetMember` | 1 | Returns the entry id at index argument 1 of a roster. The roster is the one of argument 2 (1 for a value above 0), or the current one. An index beyond the count returns 0 |
| `ptGetMode` | `scriptPartyGetMode` | 0 | Returns 1 when the current roster index is not 0 |
| `ptIn_Load` | `scriptPartyInLoad` | 1 | `ptIn` followed by `partyResourcesUpdate` when there were arguments |
| `ptInTo_Load` | `scriptPartyInToLoad` | 2 | `ptInTo` and the update |
| `ptOut_Load` | `scriptPartyOutLoad` | 0 | `ptOut` and the update when the current roster still has entries |
| `ptSetAtk_Load` | `scriptPartySetFrontLoad` | 3 | `ptSetAtk` and the update when it succeeded |
| `ptSetLeader_Load` | `scriptPartySetLeaderLoad` | 1 | `ptSetLeader` and the update when it succeeded |
| `ptChangeMode_Load` | `scriptPartyChangeModeLoad` | 0 | `ptChangeMode` and the update |
| `ptSaveUMNParty` | `scriptPartySnapshotSave` | 0 | Copies the roster pair into the save header and sets bit 1 of the header's snapshot flags |
| `ptSetGuest` | `scriptPartySetGuest` | 2 | Stores two guest entry ids (`battleRosterHeaderPairSet`). A lone second guest moves to the first place |
| `EnSeg` | `scriptRosterUnlockSet` | 0 | Sets bit 0 of the roster table's unlock flags for a nonzero argument (default 1) and clears it for 0 |
| `OpenMenu` | `scriptOpenMenu` | 0 | Opens the main menu from a script. It builds menu flags (bit 0 is set when the current roster index is 1, and a nonzero argument 1 adds the bit 1 shifted left by that value) and calls `mainMenuRun` between two calls of `cameraCaptureOrRestoreSlots` that save and restore the camera slots. The function `mainMenuRun` runs the main menu, see [Main menu](../game/main-menu.md) |
| `OpenShop` | `scriptOpenShop` | 1 | Between the same two camera calls it starts the shop of argument 1 (`shopOpenGuarded`) and returns its result, see [The shop screen](../game/shop.md) |

## The extalk and talk modules

The message system registers two owners from `messageNativesRegister` in `src/main/messageRuntime.c`, which `messageSystemInit` calls when a scene starts. The owner names are the string `gOwnerNameExtalk` (`extalk`) and the first bytes of the block `gTalkOwnerBlock` (`talk`). The tables `gExtalkNativeTable` and `gTalkNativeTable` are written with two natives per row. The message system is described on [Events: Talking to the player](events.md#talking-to-the-player). Most of these natives **wait**: they get a second parameter, a pointer to the status word, and write 1 to it when the call has to be repeated on the next frame. The source calls this parameter `waitStatus` in most of them, `channelStarted` in `sbNativeEvtMsgPlay` and `runningFlag` in `sbNativeDebugValueEdit`, and the VM treats a 1 as a request to wait, see [Natives that wait](#natives-that-wait).

### extalk

The `extalk` module has 7 natives. They open balloons over people. A balloon belongs to an **owner** (a number that identifies who opened it, for example one speaker). One native reads distances.

| Script name | C function | Minimum arguments | What it does |
| --- | --- | --- | --- |
| `Msg` | `sbNativeBalloonOpen` | 0 (2 or 3) | Opens a balloon with the text of argument 2 for the owner of argument 1, with the parameter of argument 3 (default 0). When the owner already has an open balloon, its balloons are closed first (`balloonsCloseForOwner`) |
| `Exit` | `sbNativeStopOwnedEntries` | 1 | Closes the balloons of the owner of argument 1 |
| `MsgWait` | `sbNativeQueryOwnedEntry` | 1 | Waits while the owner's balloon is in state 1 |
| `KeyWait` | `sbNativeKeyWait` | 1 | Returns 0 at once when the keyed entry of argument 1 is missing or none of its slots is active. Otherwise it waits while bit 1 of the scene state is set, and when the bit is clear it waits until `talkPartnerAcceptByName` returns nonzero for the entry |
| `NpclenGet` | `sbNativeNpcDistance` | 1 | Returns the distance, times 100, between actor 0 and the actor named by argument 1, or 0 when that actor does not exist |
| `HearReserve` | `sbNativeHearReserve` | 1 | Stores argument 1 / 100 as the hearing range of the next balloon (`nextWindowHearSet`) |
| `ScaleReserve` | `sbNativeScaleReserve` | 1 | Stores argument 1 / 100 as the size of the next balloon (`nextWindowScaleSet`) |

`KeyWait` combines three tests, and the order decides when the script goes on. A keyed entry without an active slot ends the wait at once with the result 0. While bit 1 of the scene state is set the native keeps waiting without asking the owner. Only when the bit is clear does it call `talkPartnerAcceptByName`, and a nonzero answer ends the wait with the result 1.

```mermaid
flowchart TD
  A["KeyWait(entry)"] --> B{"entry found and<br/>a slot of it active"}
  B -- no --> C["return 0, no wait"]
  B -- yes --> D{"scene bit 1 set"}
  D -- yes --> W["status = 1<br/>call again next frame"]
  D -- no --> E{"talkPartnerAcceptByName(entry)"}
  E -- "0" --> W
  E -- nonzero --> F["return 1, script goes on"]
  W --> A
```

### talk

The `talk` module has 11 natives. It opens the talk, thought and system windows, the selection box, the event messages and the event pictures of a conversation.

| Script name | C function | Minimum arguments | What it does |
| --- | --- | --- | --- |
| `Msg` | `sbNativeTalkWindowOpen` | 0 (1 to 3) | Opens the talk window: text (argument 1), text mode (argument 2), and in argument 3 bit 0 is the channel and bit 1 the play parameter (`talkWindowStart`). Waits while the window is open |
| `Think` | `sbNativeThoughtWindowOpen` | 0 (1 or 2) | Opens the thought window with the text of argument 1, play flag 1 (`thoughtWindowStart`) and an optional mode. Waits while it is open |
| `Sys` | `sbNativeSystemWindowOpen` | 0 (1 or 2) | The same with play flag 2 (`systemWindowStart`) |
| `Sel` | `sbNativeSelectBoxOpen` | 1 | Opens the selection box with the text of argument 1 (`selectBoxOpen`) |
| `SelResult` | `sbNativeSelectResult` | 0 | Waits until the choice poll (`selectBoxChoicePoll`) returns nonzero, and returns the poll result |
| `PosReserve` | `vmArgSetFloatPair` | 2 | Stores arguments 1 and 2 as the position of the next talk window (`nextWindowPositionSet`) |
| `EvtMsg` | `sbNativeEvtMsgPlay` | 0 (4 to 6) | Shows an event message (`eventMessageStart`): channel, face key, voice name (none when 0), text, auto-advance switch (default 0) and hold frames (default 0). Waits until the message is done |
| `EvtScr` | `sbNativeEventPictureShow` | 1 | Fades in the full-screen event picture of argument 1 (`eventPictureSet`) |
| `EvtEnd` | `sbNativeEventEnd` | 0 | Calls `eventMessagesEnd` on every frame and waits while it returns 0 |
| `DebSlot` | `sbNativeDebugValueEdit` | 0 | A debug value editor on pad 0 that shows a four-digit number (start value argument 1, default 0). Left and right (0x8000 and 0x2000) move the digit cursor, up and down (0x1000 and 0x4000) add or subtract one unit of the chosen digit, and the value wraps between 0 and 9999. Circle (0x20) ends it and returns the value. See [Debug tools](../game/debug-tools.md) |
| `Slot` | `sbNativeSlotSelect` | 1 | Runs a text selector (`debugTextSelect`) on the keyed entry. It waits while the selector returns -1 and returns any other result of the selector |

## The fade and filter modules

Two owners, registered by `sbNativeOwnersRegister` in `src/main/sb_natives.c`, give scripts the full-screen effects of [Screen effects](../libraries/screen-effects.md). The natives do not call the effect code directly. They write their arguments as words at the start of the scratchpad (address 0x70000000) and send a command packet (`filterWipeStart`, `slotPoolSendKeep` and similar), which the effect code reads. The fade owner is the string `gSbOwnerNameFade` (`fade`). The filter owner name is the first string of the large table `gScreenFilterNames` (`filter`), which is followed in the same data by the names of all filter effects (BLUR, MOSAIC, NEGAPOSI, MONOTONE, CROSS FADE and so on).

| Owner | Script name | C function | Arguments | Packet |
| --- | --- | --- | --- | --- |
| `fade` | `Wipe` | `vmFadeWipe` | 2: words 0 and 2 | Word 1 is 2, command 0x1F |
| `fade` | `Cross` | `vmFadeCross` | 1: word 0 | Word 1 is 2, command 0x0A |
| `fade` | `In` | `vmFadeIn` | 4 (reads 5) | Words 0 to 4, command 0x27 mode 4 |
| `fade` | `Out` | `vmFadeOut` | 4 (reads 5) | Words 0 to 4, command 0x27 mode 5 |
| `fade` | `Clear` | `vmFadeClear` | 0 | Releases the fixed slots (`slotReleaseFixedSlots`) and sets the global fade value to 0 |
| `filter` | `Monochrome` | `vmFilterMonochrome` | 5 | Words 0 to 4, command 0x49 sub 9 |
| `filter` | `Negaposi` | `vmFilterNegaposi` | 3 | Command 0x46 sub 6. Word 0 is 0xFFFFFF, words 1 to 4 describe the active camera's window (centre and size), words 5 to 7 are the arguments |
| `filter` | `Correct` | `vmFilterCorrect` | 4 (reads 5) | Words 0 to 4, command 0x5D sub 0x1D |
| `filter` | `Gradation` | `vmFilterGradation` | 6 | Words 0 to 5, words 6 to 8 zero, command 0x60 sub 0x20 |
| `filter` | `GradFrame` | `vmFilterGradFrame` | 9 | The same command with nine words. Words 4, 5 and 6 are shifted by 8, by half the window width and by half the window height of the active camera |
| `filter` | `Fog` | `vmFilterFog` | 4 | Words 0 to 3, command 0x64 sub 0x24 |
| `filter` | `Clear` | `vmFilterClear` | 0 | Releases the pool of 8 slot records (`slotReleasePoolHooks`) |

All of them return 1. The fade table has 5 natives and the filter table 7, so the two owners add 12 natives.

## The seg, database and modelviewer modules

`scriptRegisterNatives` in `src/main/segmentFile.c` registers three more owners. The names that the code gives them are `seg`, `database` and `modelviewer`. The C tables are called `segmentFileNativeTable`, `databaseNativeTable` and `modelViewerNativeTable`, which is not what the owners are. Their method names come from strings in `src/main/njPlane.c`. The natives are in `src/main/databaseNatives.c` and work on the table of **sound rows** that the database screens use (`gModelViewerSeenFlags`, `gDatabaseEntryFlags`, see [The Database and the Segment File](../game/database-and-segment-file.md#the-script-modules-seg-database-and-modelviewer)).

| Owner | Script name | C function | Minimum arguments | What it does |
| --- | --- | --- | --- | --- |
| `seg` | `addrOn` | `sbNativeSegAddrOn` | 2 | Argument 1 is a row number (counted from 1), argument 2 a kind from 1 to 3. For kinds below 4 the kind is first written into the row's byte. Then the message text 340, 341 or 342 (kind 1, 2, 3) is shown in the talk window with `talkWindowPrintf`. While it is open, the native waits. Kinds 1 and 3 also start voice 12 or 39 when the row held a different kind before |
| `seg` | `getAddrOn` | `sbNativeSegGetAddrOn` | 1 | Reads the row's byte and drops it. The native has no effect |
| `seg` | `getComplete` | `sbNativeSegGetComplete` | 0 | Returns 1 when bit 0x10 of the first script record flag is set |
| `database` | `setFlag` | `sbNativeDatabaseSetFlag` | 2 | Returns `databaseEntrySetStage`(count, index) for a positive count in argument 1, else 0 |
| `database` | `getComplete` | `sbNativeDatabaseGetComplete` | 0 | Returns 2 when bit 0x4 of the first script record flag is set, otherwise 1 when bit 0x2 is set, otherwise 0 |
| `modelviewer` | `setFlag` | `sbNativeModelViewerSetFlag` | 2 | When the script record flag of the row in argument 1 is 0, sets bit 2 in the row's flags. Argument 2 is read and dropped |

## The robo module

The `robo` owner has 31 natives. Its table is in `src/ov02/robo_think.c` and the natives are in `src/ov02/robo_script.c`, `src/ov02/robo_unit_natives.c` and `src/ov02/robo_think.c` (`damageKind`). It is registered by `sbRegisterNativeOwner`, which the place set-up `gameSetupSceneNatives` calls by its address right after the registration of `bat`, so every place script and every battle script can call it. The battle test entry in `src/ov02/test.c` calls it as well. The `robo` natives are the script interface of the E.S. battles, described on [E.S. battle commands](../game/es-battle-commands.md), while `bat` serves the ordinary battles (see [The bat module](#the-bat-module)). The natives work on **battle units** (`BattleActor`), which a script names by a unit number (argument 1 in most of them). `roboCurrentBattleUnitGet` turns the number into a unit. When the unit does not exist, most natives report it through `assertWarnFormatted` with the text `uno:%d` and return 1 without doing anything.

The names in the table do not describe the functions that stand behind them. For example `menuCtrl` runs a menu command on a unit and `tutorial` returns the current thread slot. The table below gives the behaviour of each function, in table order.

| Script name | C function | Minimum arguments | What it does |
| --- | --- | --- | --- |
| `addCmd` | `roboVmObjectSetValue` | 2 | Pushes the value of argument 2 onto the command queue of the unit |
| `terminateCmd` | `roboVmObjectReset` | 1 | Checks that the unit's queue is not empty and flags it |
| `dispTecList` | `roboScriptNativeNoOp` | 1 | Calls `roboNoOp` on the unit, which does nothing |
| `setTarget` | `roboVmUnitStoreResult` | 2 | Stores the battle slot of the unit in argument 2 as the target of the unit in argument 1 (`unitIndex`) |
| `setTargetBIC` | `roboScriptNativeSetUnitIndex` | 2 | Sets `unitIndex` of the unit to the slot (0 to 12) of the first unit whose battle key equals argument 2 |
| `addAnimaPoint` | `roboScriptNativeAddPoints` | 2 | Adds argument 2, clamped to -300..300, to the current points of the unit when its active mode is 0, then publishes the entry records |
| `eventStart` | `roboScriptNativeStopWait` | 1 | Turns the battle flow sound on and calls `entryStopWait` with the inverse of argument 1 |
| `eventEnd` | `roboScriptNativeEventEndWait` | 0 | Waits while `roboFlowPhaseIsIdle` returns 0. When it returns nonzero, the native calls `entryStopWait`(1), turns the battle flow sound off and ends |
| `kaoOpen` | `roboVmDispatchFourArgs` | 4 | Starts a sound slot (`faceCutInStart`) from four arguments. Arguments 2 and 3 are converted by `roboFacePictureGet` and `roboVoiceLineGet` |
| `kaoOpen2` | `roboVmDispatchKeyed` | 4 | The same, with argument 3 read as a library keyed entry |
| `kaoWait` | `roboScriptNativeFaceCutInsWait` | 0 | Waits while `faceCutInsAllFree` returns 0, that is until every face cut-in is free |
| `searchBIC` | `roboScriptNativeFindByKey` | 2 | Returns the unit table index of the first unit whose battle key equals argument 2, searched in the enemy slots 4 to 12 when argument 1 is 1 and in the party slots 0 to 3 otherwise. Returns -1 when none |
| `search` | `roboMethodSearchTarget` | 2 | Picks one living unit of the same slot range by the mode of argument 2 and returns its table index, or -1 when none lives. See the list of modes below |
| `getInstance` | `roboVmUnitGetValue` | 1 | Returns the battle slot of the unit, or -1 with a log line when it does not exist |
| `checkAnima` | `roboScriptNativeCanStartMode` | 2 | Returns 1 when the unit may start the mode of argument 2 (`roboParamCanStartMode`) |
| `checkSpecial` | `roboScriptNativeModeActive` | 2 | Returns 1 when the mode of argument 2 is active for the unit (`roboModeIsActive`) |
| `flagOn` | `roboVmUnitAddFlags` | 2 | ORs argument 2 into the unit's actor flags |
| `dispSkillName` | `roboVmStartEntry` | 1 | Starts the keyed entry of argument 2 (`battleEntryStartWithMode`) for the unit of argument 1, or without a unit when argument 1 is -1 |
| `msgOpen` | `roboVmMessageWindowStart` | 4 | Starts a voice text window (`battleMessageStart`) with arguments 1 and 2 and the keyed entry of argument 3, then enables the voice. Argument 4 is read and ignored |
| `msgWait` | `roboWaitMessageWindowEnabled` | 0 | Waits while the voice is enabled (`battleMessageIsOpen`), that is until the voice window is closed |
| `msgClose` | `roboVmMessageWindowStop` | 0 | Disables the voice |
| `checkLeader` | `roboScriptFirstLivingPartyIndex` | 0 | Returns the table index of the first party unit in slots 0 to 3 that has a handle, hit points above 0 and is active, or -1 |
| `menuCtrl` | `roboScriptNativeMenuCtrl` | 2 | Runs the menu command of argument 2 on the unit (`battleMenuCommandRun`) |
| `tutorial` | `roboScriptNativeTutorial` | 0 | Returns the current script thread slot, or -1 when the slot is not saved |
| `showCursor` | `roboScriptNativeShowCursor` | 2 | Sets the voice window origin to x and y of arguments 1 and 2 and selects voice 1 |
| `hideCursor` | `roboScriptNativeHideCursor` | 0 | Selects voice 0 |
| `mapRotXY` | `roboScriptNativeMapRotXY` | 2 | Sets the rotation of the E.S. battle state: arguments 1 and 2 are the yaw and the pitch in hundredths of a degree |
| `specialFlag` | `roboScriptNativeSpecialFlag` | 1 | Writes argument 1 into the special flag word of the E.S. battle (`roboSpecialFlagsSet`). The battle reads the word as a set of rule bits (see [E.S. battles](../game/es-battle.md#the-special-flag-word)) |
| `isManual` | `roboScriptNativeIsManual` | 1 | Returns 1 when the unit has settled (`roboActorIsManual`) |
| `setAlpha` | `roboScriptNativeSetAlpha` | 2 | Sets the unit's ratio (and its shadow ratio) to argument 2 / 100, when the unit has a handle |
| `damageKind` | `roboScriptNativeDamageKind` | 0 | Calls `roboAttackSeqKindGet` |

The pick modes of `search` (argument 2) are these. All of them work on the living units of the range, sorted with `qsort` by the named comparison. See [E.S. battle commands](../game/es-battle-commands.md) for the units and their values.

| Mode | Result |
| --- | --- |
| 0 | A random living unit |
| 1 and 2 | The unit with the lowest and the unit with the highest HP (the comparator is called `roboActorCompareHp`, but it compares the `hp` fields) |
| 3 and 4 | The first and the last by active mode, which is the running Anima level of the unit |
| 5 and 6 | The first and the last by rank, the `rollBias` field of the unit |
| 7 | A random unit by rank, replaced by the last unit that is free of status bit 256 |
| 8 and 9 | The first and the last by hit rate |
| 10 | The second to last by hit rate, or a random one when only one unit lives |
| 11 and 12 | The first and the last by physical attack |
| 13 | The second to last by physical attack, or a random one when only one unit lives |
| 14, 15, 16, 17 | The unit with the highest HP among those free of status bit 16, 32, 256 or 128 respectively, or a random unit when none is free |

```mermaid
flowchart TD
  A["search(range, mode)"] --> B{"range == 1"}
  B -- yes --> C["slots 4 to 12"]
  B -- no --> D["slots 0 to 3"]
  C --> E["collect living units"]
  D --> E
  E --> F{"any living"}
  F -- no --> G["return -1"]
  F -- yes --> H["sort by mode and pick"]
  H --> I["return unit table index"]
```

## The bat module

The `bat` owner is the script interface of the battle. Its table `gBatNativeTable` is in `src/ov02/formation_records.c` and has 60 natives. The owner name is the string `gBatModuleName` (`bat`), and `batNativesRegister` registers it. The place set-up calls `batNativesRegister` by its address, so the `bat` natives are in the registry of every place and of the battles that a place starts. The natives are in nine overlay files: `src/ov02/batNativesUnit.c` (units, targets, stats), `src/ov02/batNativesVPad.c` (virtual pad), `src/ov02/batNativesMsgOpen.c` and `src/ov02/batNativesMsgWindow.c` (event flags and voice windows), `src/ov02/battleFogLight.c` and `src/ov02/batNativesMapLook.c` (fog, light, colour), `src/ov02/battleSoundNatives.c` (sound and effects), `src/ov02/batNativesRain.c` (the rain effect) and `src/ov02/batNativesActor.c` (unit motion and parts). The battle itself is described on [Battle engine](../game/battle-engine.md) and the units on [Battle](../game/battle.md).

A **unit** argument is an index in the unit table (`unitTblEntryGet`). Several natives call a function and drop its result. Their C function has no return value (`void`), so the script sees whatever the callee left in the return register. This is why the table says "result" for getters such as `unitParaGet` although the C function is declared `void`.

### Units, commands and targets

| Script name | C function | Minimum arguments | What it does |
| --- | --- | --- | --- |
| `thinkG` | `batThinkG` | 1 | Starts the unit's thinking (`unitThinkStart`) |
| `thinkDmgG` | `batThinkDmgG` | 1 | Runs `unitThinkBoost` for the unit |
| `thinkSet` | `batThinkSet` | 4 | Runs a command of the unit. Arguments 2 to 4 are the command kind, argument and target. When the unit has status bit 2 set the command goes to `targetPickLinked`. Otherwise it must pass `unitCommandUsable` and is dispatched by `thinkDispatch`. At the end it sends the end of the thinking. Returns 0 when the command cannot be used |
| `tgtGet` | `batTgtGet` | 2 | Picks a target for the unit by the kind of argument 2 and returns it. See the list below |
| `tgtBicGet` | `batTgtBicGet` | 3 | With a nonzero argument 3 it returns the table slot of the targetable unit whose lookup key equals argument 2. With 0 it returns the slot of a random targetable unit of the side that has another lookup key. Returns -1 when none is found |
| `tgtBicOnlyChk` | `batTgtBicOnlyChk` | 2 | Returns 0 when a targetable unit of the side of argument 2 has another lookup key, otherwise 1 |
| `unitParaGet` | `batUnitParaGet` | 2 | Reads the field of argument 2 of the unit (`unitParaFieldGet`) |
| `unitParaSet` | `batUnitParaSet` | 3 | Writes argument 3 to the field of argument 2 of the unit (`unitParaFieldSet`) |
| `tecParaGet` | `batTecParaGet` | 2 | Reads a field of a command record (`combatCommandFieldSelect`). Argument 1 is a pointer |
| `partyParaGet` | `batPartyParaGet` | 2 | Reads a field of a boost gauge (`boostGaugeGetField`) |
| `partyParaSet` | `batPartyParaSet` | 3 | Writes a field of a boost gauge (`boostGaugeSetField`) |
| `thinkChk` | `batThinkChk` | 3 | Checks whether the command of arguments 2 and 3 can be used by the unit (`unitCommandUsable`) |
| `statGet` | `batStatGet` | 2 | Reads the status mask of a row (`calcStatRowMask`) |
| `statSet` | `batStatSet` | 3 | Sets a status mask on a row (`calcStatSet`) |
| `statClr` | `batStatClr` | 3 | Clears a status mask on a row (`calcStatReset`) |
| `boost` | `batBoost` | 2 | Checks the boost level mode of argument 2 (`calcBoostChk`) and applies it when it is possible (`unitBoostApply`). Returns the check result |
| `boostChk` | `batBoostChk` | 2 | Only the check |
| `boostAct` | `batBoostAct` | 1 | Returns 1 when bit 0x800 of the unit's targeting flags is set |
| `statBadProtect` | `batStatBadProtect` | 3 | Clears the bits of argument 2 in a word of the unit's stats when argument 3 is 0, otherwise sets them |
| `spAdd` | `batSpAdd` | 2 | Adds argument 2 points to the record of argument 1 (`skillPointsAdd`) |
| `rnd` | `batRnd` | 1 | Draws a random number from 0 to argument 1 inclusive with `rnd` (`xglSRand() % (n + 1)`, in `src/ov02/battleMapRecord.c`). The C function has no result, so the drawn number is not returned to the script in a defined way |

The pick kinds of `tgtGet` are named in `src/ov02/batNativesUnit.c`.

| Kind | Choice |
| --- | --- |
| 0 | Random |
| 1 | Highest break value |
| 2 | Highest HP |
| 3 | Lowest HP |
| 4 | Most slots |
| 5 | The unit that was broken last |
| 6 | The last unit at a quarter of its HP |
| 7 | Lowest break value |

Any other kind returns 0.

### Virtual pad, messages and voice

| Script name | C function | Minimum arguments | What it does |
| --- | --- | --- | --- |
| `VPadEnable` | `VPadEnable` | 0 | Turns the virtual pad on (`dataVPadModeSet`(1)) |
| `VPadDisable` | `VPadDisable` | 0 | Turns it off |
| `VPadSet` | `VPadSet` | 1 | Sets the virtual pad state from the low 16 bits of argument 1 |
| `msgOn` | `batMsgOn` | 1 | Sets the battle event flag whose text is the keyed entry of argument 1 (`sceneLayoutTextShow`) |
| `msgOff` | `batMsgOff` | 0 | Resets all event flags |
| `msgOpen` | `batMsgOpen` | 3 | Starts a voice text window at x, y (arguments 1 and 2) for the keyed entry of argument 3 and enables the voice |
| `msgWait` | `batMsgWait` | 0 | Waits while the voice is enabled and the circle button is not pressed |
| `msgClose` | `batMsgClose` | 0 | Disables the voice |
| `tutorial` | `batTutorial` | 0 | Returns the current script thread slot, or -1 when it is not saved |
| `showCursor` | `batShowCursor` | 2 | Sets the voice origin (x and y) and selects voice 1 |
| `hideCursor` | `batHideCursor` | 0 | Selects voice 0 |

### Fog, light and colour

| Script name | C function | Minimum arguments | What it does |
| --- | --- | --- | --- |
| `setFog` | `batSetFog` | 8 | Argument 1 is a mask. Arguments 2 to 5 are a vector with its w, in hundredths, and arguments 6 to 8 a second vector, taken as the script gives them without the division by 100. The mask value 1 (`FOG_TARGET_MONS_ACTOR`) applies the fog to the monster actors (`monsActorSetFog`) and the value 2 (`FOG_TARGET_SIDE_TWO`) to the units of side two (`unitTblBodySetFog`). Both bits may be set together |
| `batInitLight` | `batInitLight` | 0 | Loads the default values into the light block and into the render state |
| `setLight` | `batSetLight` | 1 | Writes one light of the light block. See below |
| `mapAngle` | `batMapAngle` | 2 | Stores a random angle between argument 1 and argument 2 degrees, in radians, in a cached float of the unit table |
| `mapColor` | `batMapColor` | 3 | Stores a colour from three bytes (arguments 1 to 3, scaled to 0..1, alpha 1) for the monster actors (`battleMapColorStore`) |

`setLight` takes the light kind (argument 1), the colour (arguments 2 to 4, bytes 0 to 255) and the direction (arguments 5 to 7, in hundredths). An omitted colour becomes grey 0.5 and an omitted direction (0, 0, 1). The kinds 0 to 2 are the three directional lights (a direction and a colour each). Kind 3 sets the view direction and the ambient colour, kind 4 the lower ambient colour and the kinds 5 to 7 the three shadow directions, whose w is 0 when the colour or the direction was omitted. At the end the block is loaded into the render state and into the units of side two.

### Sound, effects and flow

| Script name | C function | Minimum arguments | What it does |
| --- | --- | --- | --- |
| `learnSPset` | `batLearnSPSet` | 1 | Adds argument 1 to the form action keys (`formActionKeysAdd`) |
| `learnElset` | `batLearnElSet` | 1 | For argument 1 from 1 to 4 sets the flag 0x41 to 0x44 on the slots 1 to 7 (`etherLearn`) |
| `mapFieldType` | `batMapFieldTypeSet` | 1 | Stores argument 1 as the music index `gMapFieldType` |
| `sndMode` | `batSndMode` | 1 | Selects a song (`soundLayoutModeSelect`) |
| `bgm` | `batBgm` | 1 | Starts the keyed entry on sound slot 0 at full volume |
| `adxPlay` | `batAdxPlay` | 1 | Starts the keyed entry on sound slot 1 at full volume |
| `adxWait` | `batAdxWait` | 0 | Waits until sound slot 1 has a status of 5 or 6. Any other status keeps the script waiting |
| `caption` | `batCaption` | 1 | Clears the scene mask and starts the keyed entry on sound slot 0, which plays the caption |
| `captionWait` | `batCaptionWait` | 0 | Updates the caption slots on every frame (`faceCutInsUpdate`) and waits while `faceCutInsAllFree` returns 0. When all slots are free it sets the scene mask again and ends |
| `scale` | `batScale` | 2 | Scales the unit's motion actor on x, y and z to argument 2 percent |
| `rainLoad` | `batRainLoad` | 0 | Starts the read of the rain effect resource. It acts only in the save states 0xDA to 0xE5 |
| `rainLoadWait` | `batRainLoadWait` | 0 | Waits while CD channel 3 has queued reads |
| `rain` | `batRain` | 0 | Loads the resource and spawns its effect group, only in the same save states |
| `rainOff` | `batRainOff` | 0 | Releases the effect records of the resource |
| `faceSet` | `batFaceSet` | 2 | Sets up the phase of the unit actor (`unitSetupPhaseActor`) |
| `eneSet` | `batEneSet` | 0 | Returns the field `blockEntryNumber` of the advance block of the battle (`advanceBlockGet`), the entry number of the formation that was chosen |
| `partsHide` | `partsHide` | 2 | Hides the part named by the keyed entry of argument 2 on the unit's actor |
| `partsShow` | `partsShow` | 2 | Shows it |
| `cinemaOn` | `batCinemaOn` | 0 | Clears the scene mask and calls `letterboxOn`, which narrows the window of the active camera to a band (`cameraWindowSetBand`(1)) and clears the flag `gLetterboxFlag`. The band runs from y 0x45 to 0x17B of the 512 by 448 frame. It is the letterbox of the battle, the same band that the face cut-ins use ([Battle engine: Face cut-ins](../game/battle-engine.md#face-cut-ins)) |
| `cinemaOff` | `batCinemaOff` | 0 | Calls `letterboxOff`, which gives the active camera its full window again (`cameraWindowSetFull`(1)) and sets `gLetterboxFlag`, then sets the scene mask. The two helpers of `src/ov02/kaogura.c` change the camera window, and `gLetterboxFlag` only decides whether later window calls with a zero argument take effect |
| `motSet` | `batMotSet` | 2 | Sets the motion phase of the unit (`unitSetMotionPhase`) |
| `motGet` | `batMotGet` | 1 | Advances the actor key of the unit (`unitActorKeyNext`) |
| `liveGet` | `batLiveGet` | 1 | Reads the live number of the unit (`unitLiveNumGet`) |

As in the `robo` table, many script names do not describe the function that stands behind them. The natives `rain`, `rainLoad`, `rainLoadWait` and `rainOff` drive one effect resource and act only when the save state index is one of the 12 values 0xDA to 0xE5, which suggests a fixed set of scenes.

## The native code tables

The file `src/main/mapUnitTables.c` holds data of the map-unit system that natives reach. It has five parts.

| Part | Contents |
| --- | --- |
| `gEncounterCodeTable` | 434 rows of 3 halfwords (`EncounterCodeEntry`), a closing row with code -1 and one more row of zeros after it. `encounterCodeFind` searches it by the native code and stops at the first negative code |
| `gActorScanTable` | 289 rows of 8 bytes (`ActorScanEntry`, keys 0 to 288) and a closing row with key -1. `pickupEntryFind` searches it by key |
| `gShapeNameRecordTable` | 383 records of a name, a shape kind, a height and three angle values, closed by a record with a null name. Only the first 7 characters of a name are compared |
| `gShapeSquareExtentTable`, `gShapeCircleRadiusTable`, `gShapeRectExtentTable`, `gCrateEffectNumberTable` | The footprint sizes (10 squares, 8 circles, 7 rectangles) and 4 angle words that the name records refer to |
| `actorExtentShapeFromName` | Fills the footprint of an actor from its name |

**Native method codes.** A row of `gEncounterCodeTable` has the code (101 to 1664), a **method slot** (18 to 185) and a small third value that is 0 in 308 rows and 3 in 126 rows. The codes are grouped by hundreds: 101 to 114, 201 and 202, 301, 401 to 435, 501 to 551, 601 to 622, 701 to 709, 801, 901 to 950, 1001 to 1015, 1101 and 1102, 1201 to 1250, 1301 to 1320, 1401 to 1424, 1501 to 1577 and 1601 to 1664. The script reaches the table through `runtime.setNumber` with selector 0x8. `slotCreateKindFourByCode` finds the row for argument 3 and creates a kind four slot (`castCharacterCreate`) from a request of three words: the code, the slot number (argument 1) and the method slot. When that works it calls `characterResourceGet` with the method slot. No row matches a code that is not in the table, and the native then returns 0.

`castCharacterCreate` in `src/main/doorSpawner.c` uses the code a second time. It tests bit number `code` of the save word table `gSaveWordTable` (`saveWordTestBit`), in the first or the second half of the table as bit 21 of the game loop flags selects. When that bit is set, it looks the row up again and tests the third value with `pickFlagBit`: bit 1 of the value when the second half was used, bit 0 when the first half was used. When that bit of the value is clear, the slot is not created and the request reports success with an empty result. A third value of 3 therefore creates the slot in every case, and a third value of 0 skips it once its save bit is set. The codes are the **encounter codes** of the field enemies. `castCharacterCreate` creates an enemy unit, and the method slot is the character id of its model (91 different ids appear), which `castCharacterCreate` passes to `characterInfoHasFlag800` and `characterResourceGet`. After a battle that the player won, `gameApplyResumeAction` in `src/main/gameScene.c` sets the save bit of the code with `saveWordSetBit`, in the half that bit 21 of the loop flags selects. A third value of 3 therefore lets a beaten enemy come back, and a third value of 0 removes it for good. The source name of the field, `methodSlot`, says nothing about this use. [Map units](../game/map-units.md) describes the enemy units.

```mermaid
flowchart TD
  A["setNumber(number, 0x8, code)"] --> B["encounterCodeFind(code)"]
  B --> C{"row found"}
  C -- no --> D["return 0"]
  C -- yes --> E["castCharacterCreate(code, number, method slot)"]
  E --> F{"save bit of code set"}
  F -- no --> H["create the slot and its model"]
  F -- yes --> G{"third value allows it<br/>(bit 0 or bit 1)"}
  G -- no --> I["no slot, result 0, return 1"]
  G -- yes --> H
  H --> J{"created"}
  J -- yes --> K["characterResourceGet(method slot)"]
  J -- no --> L["return 0"]
```

**Actor scan rows.** A row of `gActorScanTable` is read by `src/main/pickupCreate.c` as a key (halfword), a flags byte, a **table index** byte, a step (halfword) and a fourth value (unsigned halfword). In the source of `src/main/mapUnitTables.c` the flags byte and the table index are written together as one halfword, so a value of 2560 (0xA00) means table index 10 with flags 0, and 2561 table index 10 with flag bit 0. The rows are used by `pickupCreate` (selector 0x400 of `setNumber`) and by `treasureBoxCreate` in `src/main/treasureBoxSpawn.c` (selector 0x200).

| Field | Values in the table | What the code does with it |
| --- | --- | --- |
| Key | 0 to 288 | The search key, compared with the request. `pickupCreate` also tests bit `key` of the second save bitmap (`bitmapSecondTestBit`). When it is set, the native creates nothing, reports `found` = 0 and returns 1 |
| Flags | 0, 1 or 2 | Bit 0 scales the slot by 5.0 instead of 1.0 and sets flag 0x100 of the slot. Bit 1 is not read by `pickupCreate`. [Map units](../game/map-units.md) reads it as the alternative model of a treasure box |
| Table index | 0 to 8 and 10 | Passed with the step to `pickupNameGet` and `pickupModelClassGet`. Index 10 is `INDEXED_TABLE_GOLD`, for which `pickupNameGet` gives the text `GOLD` and `pickupModelClassGet` the count 0x11 |
| Step | 0 to 124 | The entry within the table of the index |
| Fourth value | 1 in 252 rows, 50 to 50000 in 34 of the 37 rows of table 10, 5 in two rows and 0 in one | Copied into the scan block of the actor (`word6`) |

The rows of table index 10 carry the amounts 50, 100, 200, 300, 500, 1000, 2000, 3000, 5000 and 50000 in their fourth value, and the rows of the other indices mostly the value 1. The rows are the **item pickups** of the places, the items that lie in the field and the contents of the treasure boxes: the key is the pickup, its bit in the second save bitmap says that it was collected, the table index is the item category and the step the item within it, and the fourth value is the quantity, an amount of money for the `GOLD` rows. [Map units](../game/map-units.md) describes how a pickup is created and collected.

**Shape names.** `actorExtentShapeFromName` is called by `src/main/breakablePart.c` and `src/main/playerSpawner.c` when they set up an actor from its model name. `playerSpawner.c` passes no name and only takes the default footprint. It sets a default footprint (1 by 1 by 1, drawn) and then looks the name up in `gShapeNameRecordTable`, comparing the first 7 characters. The record's shape kind selects the table: below 10 it is a square (side from `gShapeSquareExtentTable`), 10 to 17 a circle (radius from `gShapeCircleRadiusTable`, not drawn) and 18 to 24 a rectangle (`gShapeRectExtentTable`). A name that starts with r scales the footprint by 5. The record gives the height of the extent and its angle values. Names that start with ck_ or rk_ set the last word of the output. When that word is 0, `breakablePart.c` clears the bits 0x210000 of the slot's flags, so only these models keep them. A name that has _sp from its third character on (such as ck_sp.. or rk_sp..) clears two of the angle values. Records of shape kind 25 and above make the function return 0. The last records of the table, such as `rk_sp15`, have kind 25, so their names are found and still give no footprint. A name that matches no record also returns 0 with the default footprint in place. The names (ck_sf3m, ck_sa1m, rk_sp10 and so on) are those of map models, and their role is read from the code only as far as the footprint goes.

## Counts

| Group | Owners | Natives |
| --- | --- | --- |
| Registered by `sbNativeOwnersInit` | `deb` 1, `runtime` 52, `objx` 24, `cfmap` 14, `math` 4, `sound` 16 | 111 |
| Cameras | `inv` 1, `cam` 26, `effcam` 7, `bcam` 11 | 45 |
| Messages | `extalk` 7, `talk` 11 | 18 |
| Other field owners | `id` 10, `enepc` 12, `mm` 22, `seg` 3, `database` 2, `modelviewer` 1, `fade` 5, `filter` 7 | 62 |
| Battle owners of OV02 | `bat` 60, `robo` 31 | 91 |
| Total | 22 | 327 |

The scripts of the discs call 290 of the 327 natives, and 37 are never called (the list is on [Scripts and archives](../formats/scripts-and-archives.md)). A place registers all 22 owners and all 327 natives, 236 of them in the 20 owners of the main executable and 91 in the two owners of OV02. The development path `battleTestLoop` registers 88 natives in the owners `bat`, `deb`, `sound` and `bcam`, and the battle test of `src/ov02/test.c` 246 natives in 11 owners. The registry limits (128 owners, 1024 methods) are far above all three.
