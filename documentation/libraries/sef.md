# sef, the visual effect system

`sef` is the visual effect system of the game. It plays the attack and ether
effects of a battle, the auras that show the status of a unit, splashes and
dust under the feet of characters, debris when an object breaks, the effects
that cutscenes place in a scene, and a few full-screen effects. An effect is a
small particle system. Its timing, shapes, textures and motion come from effect
files on the disc. The code finds the file of an effect number, finds the
script of the effect inside the file, creates the objects that play it, runs
them once per frame and hands the result to the drawing code.

The system has three layers. The `srs` layer turns an effect number into a file
name and a disc path, and it keeps the loaded effect files registered in the
image lists of the `sv` layer. The `sc` layer finds the script of one effect
inside a registered file and reads the offsets of the script. The `sef` layer
owns the running effects. It has two kinds of running objects: **effect
records**, which carry the full effect machinery with slots, lines, points and
the sequences of `sdv`, and **effect groups**, a lighter object made of
emitters and particle records that is used for linked parts, debris bursts and
effects that must survive a battle. This page describes the numbers, the files,
the scripts, the objects and their life. How the objects are stepped and drawn
is described in [sef drawing](sef-drawing.md).

Two neighbouring systems work with `sef`. The effect sequence driver `sdv` plays
the shadow, wind, camera, special, alter and flare sequences that belong to an
effect record. It is described in [sdv](sdv.md). The image lists that hold the
loaded files belong to [sv](sv.md). One file of the system also holds the
screen shatter transition that opens a battle, which is described near the end
of this page.

[← Back to the overview](../README.md)

## Files

All files are in `src/main/`. The source names its own subsystem in an assert
text of `src/main/seft.c`, `"seft.euc.c"`, and in two developer messages there
that mention the functions `sefInitEffectCf`, `sefDestroyEffectCf`,
`ymInitTypeEffect(YMINIT_CF_TYPE)` and `ymDestroyEffect`.

| File | Contents |
| --- | --- |
| `src/main/srs.c` | Effect numbers: stems, names and parsing, key classes, disc paths of effect files, variant keys. Registering loaded effect files in the image lists, the two fixed load buffers, releasing and counting files. The script lookup helpers `svFindEffectMapperIndex` and `svFindEffectEntryByStem`. Three small developer file helpers (`xglDebFileNameSet`, `xglDebFileReadSize`, `srsFileBufferName`) and a loader for the two effect packages |
| `src/main/sc_get.c` | Script lookup `scScriptLookup` and its outputs, offset helpers, the step counter `sefAdvanceStepCounter`. Ground effects under actors (`scGroundEffectUpdate`) and the water crossing key table (`scWaterCrossingSample`) |
| `src/main/sefEffectRuntime.c` | The request block and `sefSpawnEffectFromRequest`, the per-frame entry point `sefFrameUpdate`, running effects ahead of time, releasing effects by key, owner or handle, the entry flag query used by battle, effect handle queries |
| `src/main/sefEffectTable.c` | The group table `gSefEffectTable`: groups, emitters, emissions and particle records, their allocators, building a group from a script, debris bursts, compaction of groups before a battle, the setters that a group receives from a linked record. Also holds the studio block `gSbStudioBlock` |
| `src/main/sefLinkedObject.c` | Setters that work on a record or a group (position, rotation, scale, colour, speed, visibility, freeze), selection of records by key or by actor, the screen rectangle effect, saving and replaying owned effects across a battle, the screen shatter transition |
| `src/main/sefSystemReset.c` | Start-up and reset of the whole system, the record pools, scene modes and the effect package of a scene, the fog override |
| `include/main/sefEffectRuntime.h` | `SefSpawnRequest`, the actor entry table types `SefEntry` and `SefEntryTable`, `gGameLoopRuntimeStorage` |
| `include/main/srs.h` | `srsEffectPrepare` |
| `include/main/sefLinkedObject.h` | `sefReplayBufferedEffects` |
| `include/main/sefSystemReset.h` | `sefSetFogOverride` |

Other files take part in the system and are described on their own pages.
`src/main/seft.c`, `src/main/sefGeometry.c` and `src/main/sefRibbon.c` hold
the record machinery, the per-frame step, the group stepping and all drawing
([sef drawing](sef-drawing.md)). `src/main/sdv.c` and its companions hold the
sequences ([sdv](sdv.md)). `src/main/sv_get_image_item.c` holds the image lists
`svResourceTypeLists`, the registration of files and the drawing of effect
items ([sv](sv.md)).

## How the parts fit together

Game code names an effect by a 32-bit **effect key**, for example `0x00136014`.
The text form of a key is its **stem**, for example `pe310_020`. Before an
effect can play, the file that holds it must be loaded and registered as an
image list. The list of the current scene package is always present. Other
files are read on demand by the callers and registered with
`srsStartResourceLoad`.

To start an effect, game code fills a **request block** and calls
`sefSpawnEffectFromRequest`. The function asks `scScriptLookup` for the script of
the key. The script kind decides what is created: one effect record, a record
plus a linked group, or a shared record for several targets plus one record
per target. Every created object takes one reference on the image list of its
file, so the file stays loaded while the effect plays.

Each frame `sefFrameUpdate` runs one effect step (`sefRunEffectStep` in
`src/main/seft.c`). The step advances the step counter, runs the alter
sequences of `sdv` and updates all records and groups. It then installs the
draw callbacks that the render code calls later in the frame.

```mermaid
flowchart TD
    GAME["game code<br/>battle, field, cutscenes, map units"] --> REQ["request block<br/>SefSpawnRequest"]
    REQ --> SPAWN["sefSpawnEffectFromRequest"]
    SPAWN --> SC["sc: scScriptLookup<br/>script of the key"]
    SC --> MAP["srs: svFindEffectMapperIndex<br/>image list of the file"]
    LOAD["srsStartResourceLoad<br/>sefSetSceneMode"] --> LISTS["image lists<br/>svResourceTypeLists, 44"]
    MAP --> LISTS
    SPAWN --> REC["effect records<br/>40 x 0x150 bytes"]
    SPAWN --> GRP["effect groups<br/>40 in gSefEffectTable"]
    REC --> SDV["sdv sequences<br/>camera, special, alter, wind, flare"]
    REC --> LINES["slots, lines, points"]
    GRP --> EMIT["emitters, emissions,<br/>particle records"]
    FRAME["sefFrameUpdate<br/>once per frame"] --> STEP["sefRunEffectStep"]
    STEP --> REC
    STEP --> GRP
    FRAME --> DRAW["draw callbacks<br/>sef drawing"]
```

## Effect keys

### Layout of a key

An effect key packs a kind, an index and a sub number into one word. Every
function of the system takes a key apart with the same shifts, and
`sefMakeEffectHandle` in `src/main/seft.c` builds one from the three parts.

```
 31 30 29 28 27      22 21            12 11 10 9             0
+-----+-----+----------+----------------+-----+---------------+
|  0  |kind |  unused  |     index      |  0  |  sub number   |
+-----+-----+----------+----------------+-----+---------------+
       2 bits               10 bits                10 bits
```

| Field | Bits | Meaning |
| --- | --- | --- |
| kind | 28 to 29 | Family of the effect. It selects the two-letter prefix of the file name |
| index | 12 to 21 | Number of the effect file or effect category, 0 to 1023. Battle code calls it the category |
| sub number | 0 to 9 | Effect inside the file, 0 to 1023. Battle code calls it the event |

A key of kind 3 is different. `sefMakeEffectHandle(3, index, tag)` returns
`index | 0x30000000`, so the low 28 bits hold a plain four-digit number and
there is no sub number. A negative key is invalid, and a key of 0 means no
effect everywhere.

### Kinds and prefixes

The kind selects a prefix from the four-entry table `srsEffectKindPrefix` in
`src/main/srs.c`.

| Kind | Prefix | Used for |
| --- | --- | --- |
| 0 | `pe` | Battle effects. Battle code builds the key as `(category << 12) \| event` (`SEF_GROUP_SHIFT` is 12 in `src/ov02/battle_sef.c`). The category of a unit is its sequence index. Category 0x136 (`ROBO_EFFECT_CATEGORY` in `include/ov02/robo.h`, decimal 310) holds the shared battle effects such as status auras and water splashes |
| 1 | `ce` | Common effects outside the battle rules: the effect that the battle natives load at `0xA7C000` (`ce050_010`), the screen rectangle effect (`ce100_042`), effects named in map and slot scripts |
| 2 | `ee` | Event effects. The cutscene player builds these keys as `(group << 12) \| part \| 0x20000000` in `src/main/XenoActorEvent_Effect.c` |
| 3 | `ef` | Map effect files. `src/main/sceneResourceList.c` adds `0x30000000` to a number to name one (it calls the constant `SRS_EFFECT_KEY_MAP_FILE`) |

Some keys that appear as constants in the code:

| Key | Stem | Where | Role |
| --- | --- | --- | --- |
| `0x00136014`, `0x00136015` | `pe310_020`, `pe310_021` | `sefKeptEffectKeys` | The two effects that survive `sefReleaseUnlistedEffects` in an E.S. battle |
| `0x0013601F` | `pe310_031` | `scWaterCrossingSample` | Splash when an actor crosses the water surface (mode 0) |
| `0x00136020` | `pe310_032` | `scWaterCrossingSample` | Splash when an actor crosses the water surface (mode 3) |
| `0x1003200A` | `ce050_010` | `src/ov02/batNativesRain.c` | Effect file that two battle script natives load to `0xA7C000` and spawn. The battle teardown releases it |
| `0x1006402A` | `ce100_042` | `src/main/sefLinkedObject.c`, `src/main/sv_get_image_item.c` | The screen rectangle effect. It is also the only owner key that `sefDraw3DForced` lets through in the draw code |

### Stems and names

The **stem** of a key is its text form. `srsFormatEffectStem(key, buffer,
withSubNo)` writes it into a buffer.

- A negative key gives the text `bad effect no:%d`.
- A kind 3 key gives the prefix and the low 28 bits as four digits, for example
  `ef0012`. The sub number flag is ignored.
- Other keys give the prefix and the index as three digits, for example `pe310`.
  With `withSubNo` set an underscore and the sub number as three digits follow,
  for example `pe310_020`.

`srsEffectNameGet(key)` returns the file name of a key in the static 24-byte
buffer `gSrsEffectNameBuffer`. It writes the long stem and appends `.esp` for a
kind 3 key and `.esd` for every other key. A key that is not positive gives 0.
So `0x1003200A` gives `ce050_010.esd` and `0x30000012` gives `ef0018.esp`.

`srsParseEffectFileName(name)` goes the other way. It reads the name from its
end, so a path with directories in front works too.

1. A null or empty name gives 0.
2. When the fourth character from the end is a dot, the name has an extension.
   The extension `esp` means a name without sub number, any other extension a
   name with sub number. Without a dot, a name whose fourth character from the
   end is not an underscore has no sub number.
3. The stem start is found from the length: 9 or 13 characters before the end
   for names with extension, 5 or 9 without.
4. The first two characters at the stem start give the kind: `pe` is 0, `ce`
   is 1, `ee` is 2. When none matches, the function looks one character
   earlier for `ef`, which is kind 3 with its four digits. Anything else is
   kind 0.
5. Three digits give the index and, when there is one, three digits after a
   separator give the sub number. The separator is not checked. Kind 3 reads
   four digits and no sub number.
6. `sefMakeEffectHandle` builds the key.

Script natives use the parser to turn effect names into keys
(`sbNativeSetFootEffectSlot` and two slot natives in
`src/main/find_native_method.c`), the effect lists of `src/main/sceneResourceList.c`
read names from text lines with it, and `srsStartResourceLoad` uses it on the
name stored inside a loaded file.

### Key classes

`srsClassifyEffectKey(key)` sorts a key into one of four classes from its kind
and index. The class decides whether an effect has a file of its own.

| Kind | Index | Class | Meaning |
| --- | --- | --- | --- |
| 2 (`ee`) | any | 0 | Own `.esd` file |
| 3 (`ef`) | any | 3 | Map effect file |
| 1 (`ce`) | 100 | 1 | Inside the scene package |
| 1 (`ce`) | 320 to 326, 330 to 334 | 2 | Shared file of the index |
| 1 (`ce`) | other | 0 | Own `.esd` file |
| 0 (`pe`) | 300 to 399 | 1 | Inside the scene package |
| 0 (`pe`) | 1 to 10, 101 to 104, 500 to 800 | 2 | Shared file of the index |
| 0 (`pe`) | other | 0 | Own `.esd` file |

Class 1 matches the test of `svFindEffectMapperIndex`, which sends exactly the
`pe300` to `pe399` and the `ce100` keys to image list 0, the scene package.
Class 0 is the only class that `srsStartEffectLoad` accepts and the only class
that `srsEffectPrepare` builds an `ef\esd` path for. The code of this page does
not give class 2 a loader of its own. Its files are reached through the same
registration as any other file.

```mermaid
flowchart TD
    K["effect key"] --> C{"srsClassifyEffectKey"}
    C -->|"0"| E0["own file<br/>ef\esd\pe100\pe123_004.esd"]
    C -->|"1"| E1["scene package<br/>image list 0"]
    C -->|"2"| E2["shared file of the index<br/>ef\esp\..."]
    C -->|"3"| E3["map effect file<br/>ef\map\(language)\ef0012.esp"]
    E0 --> REG["srsStartResourceLoad<br/>image lists 4 to 43"]
    E2 --> REG
    E3 --> REG
```

### Variant keys

The battle effects `pe300` to `pe340` come in variants. Sixteen neighbouring
sub numbers share one script, and the script picks the variant.

- `srsNormalizeEffectKey(key)` moves a kind 0 key with index 300 to 340 to the
  first key of its group of sixteen, `((key - 1) & ~0xF) + 1`. Other keys are
  returned unchanged. `scScriptLookup` searches the script under this key.
- `srsGetEffectSlot(key)` returns the variant number `(key - 1) & 0xF` for the
  same range, and 100 for every other key. A script of kind 0x3F uses the
  variant number to pick one of its tables (see
  [Script kinds](#script-kinds)).

So `pe310_001` to `pe310_016` all use the script of `pe310_001`, and
`pe310_005` selects variant 4.

## Effect files

### The image lists

A loaded effect file is registered as one or more **image lists** in
`svResourceTypeLists`, the table of 44 lists of 5,084 bytes that the
[sv](sv.md) layer owns. A list knows the textures, palettes, models and scripts
of its file. The effect code uses the lists in four fixed ranges.

```
svResourceTypeLists (44 lists of 0x13DC bytes)
+------------------+  list 0       the effect package of the scene
| package          |               default.esp or cfdef.esp (sefSetSceneMode)
+------------------+  list 1       not used by the effect code
| (other)          |
+------------------+  lists 2..3   the two fixed load buffers
| fixed buffers    |               0xA1C000 and 0xA4E000 (srsStartEffectLoad)
+------------------+  lists 4..43  forty lists for loaded files
| loaded files     |               srsStartResourceLoad, and the parts
|                  |               of a map effect file
+------------------+
```

The effect code reads five fields of a list. Their names in the header are
older guesses, and the table gives what the effect code does with them.

| Offset | Type | Name | Meaning for effects |
| --- | --- | --- | --- |
| 0x00 | `int` | `used` | Address of the file buffer. 0 means the list is free |
| 0x10 | `char[20]` | `fileName` | Name of the file, copied at registration |
| 0x24 | `int` | `pendingCount` | Effect key of the file |
| 0x28 | `short` | `entryCount` | Number of effect records and groups that use the list. The effect code reaches the same word as `sefReferenceCounts` (one word into the list table) and `gSrsPackageUserCount` (list 0) |
| 0x2A | `signed char` | `typeKind` | Release flag. When it is set, the file is released as soon as the last user ends |
| 0x2C | `SvTypeListEntry[140]` | `entries` | Items of the file. Script items have resource kind 5 and a name |

The table `gSefModelTable` is the same list table seen four bytes later, so its
`key` field is the file key at 0x24. `sefApplyLinkedFlagsByKey` reads it to
find the records of one file.

### The effect packages

Two effect files are loaded once at start-up and stay in memory. The logo
overlay (`src/ov01/logo.c`) and the option cycle of `src/main/optionsSceneReturn.c`
read them with `xcLoadFile` into two static buffers of 196,608 bytes each.

| Archive key | Name in `gXcEfEspNames` | Buffer | Scene mode |
| --- | --- | --- | --- |
| `0x04000001` | `default.esp` | `gSceneMode0File` | 0, battle |
| `0x04000002` | `cfdef.esp` | `gFieldEffectPackage` | 1, field |

Entry 0 of `gXcEfEspNames` is the directory `ef\esp\` with the language
flag set, so the files are `ef\esp\us\default.esp` and
`ef\esp\us\cfdef.esp` in the archives (see [Effect files](../formats/effects.md) for their layout and
[Files and resources](../architecture/files-and-resources.md) for archive keys).
`sefSetSceneMode` registers the package of the scene as list 0, see
[Scene modes](#scene-modes).

`xglCdSetupControlRecords` in `src/main/srs.c` is a second loader of the same
two files. It sends two load commands with `xcLoadToPool`, keys `0x04000001` and
`0x04000002`, each only while its flag (`gCdPrimaryCommandSent`,
`gCdSecondaryCommandSent`) is 0, and waits with `xglCdWaitControl`. The
completion callback `srsFixedReadComplete` stores the pool block of
callback parameter 0 in `gCdPrimaryCommandSent` and the one of parameter 1 in
`gCdSecondaryCommandSent`. No function of the game calls
`xglCdSetupControlRecords` by name, and the packages are read with
`xcLoadFile` instead.

### Disc paths

`srsEffectPrepare(key)` returns the disc path of the file of an effect key, or 0
when the key has no name. It takes the file name from `srsEffectNameGet` and
asks `srsClassifyEffectKey` whether the key has a file of its own (class 0).
`srsBuildAssetName(name, ownFile)` then writes the path into the static 64-byte
buffer `gSrsAssetNameBuffer`.

| Case | Format | Example |
| --- | --- | --- |
| Own file, a `ce` name whose sub number is `999` | `ef\esd\%c%c\%s` with the two letters of the language code | `ef\esd\(language)\ce123_999.esd` |
| Own file, any other name | `ef\esd\%c%c%c00\%s` with the first three characters of the name | `ef\esd\pe100\pe123_004.esd` |
| No own file, an `ef` name | `ef\map\%c%c\%s` with the language code, or `ef\map\%s` when that file does not exist | `ef\map\(language)\ef0012.esp` |
| No own file, any other name | `ef\esp\%s` | `ef\esp\pe005_000.esd` |

The effect files with their own number are therefore filed in directories of
one hundred indexes each. Effects whose sub number is 999 exist once per
language, and so do map effect files when the language directory has them. The
language code is the two-letter code that `xglGetLanguageCode` returns for the
language setting. The existence test of the map path uses `xglCdGetFileSize`.
The fourth case gives a name with a sub number and the `.esd` extension inside
`ef\esp`, which is what the code builds for class 1 and class 2 keys.

The callers read the file themselves and then register it.

| Caller | What it loads |
| --- | --- |
| `sceneListQueueEffectParamRead`, `sceneListQueueEffectRead` in `src/main/sceneResourceList.c` | An effect by key, and a map effect file (the key with `0x30000000` added). The completion functions call `srsStartResourceLoad` and tag the pool block, so `src/main/poolBlock.c` can print the name later |
| `batRainLoad`, `batRain` in `src/ov02/batNativesRain.c` | `ce050_010` into `0xA7C000` while the save state index is 0xDA to 0xE5, then registration and spawning of the effect. `batRainOff` there releases it |
| `src/main/XenoActorEvent_Effect.c` | Event effects (`ee`) of a cutscene, registered with `srsRegisterFileResult` |
| `src/ov02/robo_res.c`, `src/ov02/battle_model_load.c`, `src/main/actorChild.c` | Effect sections inside E.S., unit and child model files, registered by their address |
| `src/main/modelViewer.c` | The effect of a database entry |

### Registering a loaded file

An effect file in memory carries its own name in a string at offset 0x14.
`srsFileBufferName(buffer)` returns that name, or 0 when it is empty.

`srsStartResourceLoad(buffer, releaseFlag)` registers a loaded file.

1. A null buffer or a buffer without a name gives 0.
2. The key is parsed from the name with `srsParseEffectFileName`.
3. Lists 4 to 43 are searched for a list in use with the same key. When that
   list holds the same buffer, the file is already registered and the function
   returns 1. When it holds another buffer, the old list is destroyed with
   `svImageListRelease` (which only calls `svImageListDestroy` for the list).
4. The first free list from 4 to 43 receives the file through
   `svRegisterResourceFile(list, {buffer, name, key, releaseFlag})`. The
   function returns 1. When no list is free it returns 0.

`svRegisterResourceFile` treats a file whose key has kind 3 as a pack of several
lists. Every part of kind 5 or 10 in it takes the next free list from 4 on, so
one map effect file can occupy several lists that all carry the key of the
file. See [sv](sv.md) for the chunk format.

`srsRegisterFileResult(buffer, unused, releaseFlag)` and
`srsRegisterFile` are thin wrappers that pass the first and third
argument to `srsStartResourceLoad`. The cutscene code passes the effect key as
the second argument, but the key is taken from the name inside the file.

```mermaid
sequenceDiagram
    participant G as caller
    participant P as srsEffectPrepare
    participant CD as read queue
    participant R as srsStartResourceLoad
    participant SV as svRegisterResourceFile
    G->>P: effect key
    P-->>G: ef\esd\pe100\pe123_004.esd
    G->>CD: read file into a buffer
    CD-->>G: completion callback
    G->>R: buffer, release flag
    R->>R: name at buffer + 0x14, key from the name
    R->>R: same key already in lists 4..43?
    R->>SV: first free list, buffer, name, key, flag
    SV-->>R: textures, models and scripts listed
    R-->>G: 1 when registered
```

### The two fixed buffers

A second loader reads effect files into two fixed memory blocks and registers
them as lists 2 and 3. Its state is the two-record table
`gSrsFixedFileRecords` in `src/main/srs.c`.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `int` | `fileLoadAddress` | The fixed buffer, `0xA1C000` for record 0 and `0xA4E000` for record 1 |
| 0x04 | `int` | `effectKey` | Key of the file in the buffer |
| 0x08 | `char[20]` | `name` | Name of the file |
| 0x1C | `int` | `fileSize` | Size of the file in bytes, rounded up to whole CD sectors by `xglCdGetAlignedFileSize` |
| 0x20 | `int` | `inUse` | 1 while the record holds a file |
| 0x24 | `int` | `loadedState` | 0 while the read runs, 1 once the file is registered |

`srsStartEffectLoad(name, wait)` loads one file.

1. The key of the name must have class 0. Otherwise the function returns 0.
2. When a record already holds the key, it returns 1.
3. It builds the path with `srsBuildAssetName` and walks the two records from
   `gSrsNextFixedRecord`. A record is taken when it is free or when its list
   has no users.
4. It queues a read into the fixed buffer with callback
   `srsFixedReadComplete` and callback parameter list number (2 or 3), fills
   the record and marks it in use. With `wait` set it waits with
   `xglCdWaitControl`, which runs `xglCdControlThread` while queue 3 has
   requests.
5. The next record becomes the start record for the next call.

When the read completes, `srsFixedReadComplete` destroys the old list,
registers the buffer as list 2 or 3 with name and key, and sets `loadedState`.
The structure it passes holds only buffer, name and key, so the release flag
that `svRegisterResourceFile` reads as a fourth word is whatever lies after
it on the stack.

`srsLoadEffectByKey(key, wait)` loads by key, `srsGetEffectLoadState(key)`
and `srsGetEffectLoadStateByName(name)` return `loadedState` of the record that
holds a key, or 0. `srsFixedRecordClear` clears one record.
`srsResetLoaders` clears both records, sets their buffer addresses, restarts at
record 0 and releases everything (see [Resets](#resets)). No function of the
game calls `srsLoadEffectByKey`, `srsStartEffectLoad` or the load state
queries by name, so lists 2 and 3 stay empty in normal play.

### Releasing files

A file stays registered while effects use it. Its list counts every record and
group that was created from it. When the count falls to 0 and the release flag
of the list is set, `sefEffectInstanceRelease` (the end of a group) calls
`srsReleaseEffectRecordsByResource(buffer, 1)` itself.
`sefReleaseEffectRecord` (the end of a record) does the same, but only in scene
mode 0. So files that were registered with flag 1 unload on their own when
their last effect ends.

Three functions release or count files. They share one pattern. The second
argument 1 releases, any other value counts.

| Function | Lists | Selection |
| --- | --- | --- |
| `srsReleaseEffectRecordsByKey(key, mode)` | 4 to 43 | A negative key selects every list. Otherwise the list whose key is the key. When the key is not of kind 3, a list of a map effect file (kind 3) also matches when it holds a script for the stem of the key |
| `srsReleaseEffectRecordsByResource(buffer, mode)` | 4 to 43 | Buffer 0 selects every list. Otherwise the list of that buffer |
| `srsReleaseFixedFiles(key, mode)` | 2 and 3 | Like the first, and the fixed buffer record is cleared too |

For each selected list:

- When the list has users and the mode is 1, the effects are released with
  `sefReleaseOwnerEffects` (with the key, or with the key of the list for the
  buffer form) and the list is destroyed.
- When the list has users and the mode is not 1, the count of users is added
  to the result. The single-key forms return the count of the first match at
  once.
- When the list has no users, it is destroyed in either mode.

So a counting call also frees lists that nobody uses. `srsReleaseFileByName(name,
mode)` and `srsReleaseFixedFileByName(name, mode)` are the name forms of the key
functions for lists 4 to 43 and for lists 2 and 3. A null name means every
list, and the resets call both with `(0, 1)`. Battle code releases single files:
`src/ov02/unit_cmd.c` releases the file of a unit category
(`sequenceIndex << 12`), and `battleSceneTeardown` in `src/ov02/scene_load.c`
releases `ce050_010`.

```mermaid
stateDiagram-v2
    [*] --> Read: caller reads the file
    Read --> Registered: srsStartResourceLoad
    Registered --> InUse: a record or group is created<br/>(reference + 1)
    InUse --> InUse: more effects
    InUse --> Registered: last effect ends<br/>(release flag 0)
    InUse --> [*]: last effect ends<br/>(release flag 1)
    Registered --> [*]: srsRelease... in any mode
    InUse --> [*]: srsRelease... mode 1<br/>effects released first
```

## Effect scripts (`sc`)

The data that describes one effect is its **script**. It is a block of tables
whose entries point at each other with 16-bit offsets. A script lives as an
item of resource kind 5 in the image list of its file, and the name of the
item starts with the stem of the effect. `src/main/sc_get.c` finds the script of
a key and reads its first words.

### Finding the script of a key

Two functions of `src/main/srs.c` do the search.

- `svFindEffectMapperIndex(key)` returns the list that holds the effect. It
  returns 0 for the package keys (`pe300` to `pe399` and `ce100`). For any other
  key it walks lists 2 to 43 and returns the first list in use that has a
  script for the key, or -1.
- `svFindEffectEntryByStem(list, key, flagOut)` writes the long stem of the key
  and walks the 140 items of the list. It returns the first item that is in
  use, has resource kind 5 and a name, and whose name starts with the stem.
  When `flagOut` is given it receives the release flag of the list
  (`typeKind`).

The search compares only the start of the name, so one script item can serve
an effect whose stem is a prefix of the item name.

### Offsets and addresses

All offsets inside a script count 16-bit words from the start of the script.

- `scGetImmAdrImmIdx2(base, table, index)` reads `table[index]` and returns
  `base + offset * 2`. The values 0 and 0xFFFF (`SCRIPT_ADDRESS_NONE`) mean
  "nothing here" and give the address 0.
- `scGetImmNumIdx(table, index)` returns `table[index]` as a signed number.
- `scOfsToAdr(offset)` only turns 0xFFFF into 0 and returns other offsets
  unchanged. Despite its name it adds no base.

The record machinery of `src/main/seft.c` keeps the base of the script it is
reading in `sLineScriptBase` and passes it to these helpers.

### The script header

The item data of a script starts with a header that the lookup reads.

| Offset | Type | Meaning |
| --- | --- | --- |
| 0x00 | 16 bytes | Not read by the lookup |
| 0x10 | `short` | Script kind |
| 0x12 | `unsigned short[]` | Words whose meaning depends on the kind: offsets, counts and the owner group delay |

A word of 0xFFFF reads as 0 everywhere (`SC_READ_INDEX` in `src/main/sc_get.c`).

### Script kinds

`scScriptLookup(key, offsetOut, selector, flagOut)` returns the script of a key
and the offset of the table that the caller should start. It also sets three
globals that the spawn code reads right after the call.

| Global | Meaning |
| --- | --- |
| `sefScriptKind` | The script kind |
| `sefOwnerGroupDelay` | Delay between the targets of an owner group effect, in frames (see [Owner group effects](#owner-group-effects)) |
| `sefSpecListAddress` | Address of the **spec list** of a linked group, or 0 |

The kind decides how the words are read. `selector` is 1 when the caller wants
the per-target table and 0 for the shared table of an owner group effect.

| Kind | Name used here | Words | Offset returned | Link |
| --- | --- | --- | --- | --- |
| 0x3C | Plain | `[0]` record table | `[0]` | none |
| 0x3D | Plain, flagged | `[0]` record table | `[0]`. The spawn code sets record flag 0x800000 | none |
| 0x3E | Owner group | `[0]` delay, `[1]` shared table, `[2]` per-target table | `[selector + 1]` | none |
| 0x3F | Variant | `[0]` variant count, `[1..]` one table per variant | `[variant + 1]` when the variant from `srsGetEffectSlot` is below the count | none |
| 0x40 | Record and group | `[0]` record table, `[1]` spec list | `[0]` (may be 0) | `[1]` when not 0 |
| 0x41 | Owner group, flagged | as 0x3E | `[selector + 1]` | none |
| 0x42 | Owner group and group | as 0x3E, `[3]` spec list | `[selector + 1]` (may be 0) | `[3]` when not 0 |
| 0x49 | Group only | the spec list starts at `[0]` | 0 | address of `[0]` |

For the owner group kinds the delay word is masked with 0x3FFF unless its bit
0x4000 is set, in which case the whole signed word is kept. The function
returns 0 when the list or the script is missing. For kinds 0x3C to 0x3F and
0x41 it also returns 0 when the chosen offset is empty, and for any other
kind. Kinds 0x40, 0x42 and 0x49 return the script even without an offset,
because their group part can play alone.

```mermaid
flowchart TD
    A["scScriptLookup(key, out, selector, flag)"] --> B["svFindEffectMapperIndex(key)"]
    B -->|"-1"| Z["return 0"]
    B --> C["svFindEffectEntryByStem<br/>(normalized key)"]
    C -->|"none"| Z
    C --> D{"script kind"}
    D -->|"0x3C, 0x3D"| E["offset = words[0]"]
    D -->|"0x3E, 0x41"| F["delay = words[0]<br/>offset = words[selector + 1]"]
    D -->|"0x3F"| G["variant = srsGetEffectSlot(key)<br/>offset = words[variant + 1]"]
    D -->|"0x40"| H["offset = words[0]<br/>link = words[1]"]
    D -->|"0x42"| I["delay = words[0]<br/>offset = words[selector + 1]<br/>link = words[3]"]
    D -->|"0x49"| J["link = address of words[0]"]
    D -->|"other"| Z
    E --> K{"offset 0?"}
    F --> K
    G --> K
    K -->|"yes"| Z
    K -->|"no"| R["return script"]
    H --> R
    I --> R
    J --> R
```

### Record tables and spec lists

The offset that the lookup returns points at a **record table**. Its words 0, 1,
2, 3 and 5 are the offsets of the wind, camera, special, alter and tail
sequences, the word just before the table is the offset of the effect
sequence, and the slot list of the record starts at word 6. The
record machinery reads it, see [sef drawing](sef-drawing.md) and [sdv](sdv.md).

A **spec list** describes a linked group. It is a list of 10-byte entries that
ends at an entry whose first word is 0x1000 or more, or after 32 entries. The
signed word just before the list is a header word.

| Offset | Type | Meaning |
| --- | --- | --- |
| 0x00 | `unsigned short` | First frame of the emitter, relative to the start frame of the group |
| 0x02 | `unsigned short` | Last frame of the emitter, or 0x2000 for no end |
| 0x04 | `unsigned short` | Emission period in frames |
| 0x06 | `unsigned short` | Offset of the emitter table |
| 0x08 | `unsigned char` | Kind of the emitter. The sum of the kinds of a list decides the draw order flag of the group |
| 0x09 | 1 byte | Not read |

The emitter table holds seven offsets, read with `scGetImmAdrImmIdx2`.

| Index | Stored at emitter offset | Contents |
| --- | --- | --- |
| 0 | 0x40 | Main key table. The word before it is the number of particles per emission, the word two before it is the matrix source, and the float four words before it is copied to emitter offset 0x30 |
| 1 | 0x38 | Position curve of a particle (`sefGetEmissionOffset`) |
| 2 | 0x3C | Second curve of a particle, read into the colour part of its particle record |
| 3 | 0x44 | Rotation track. The float before it is the random rotation range in degrees |
| 4 | none | Texture information: texture item at word 2, palette item at word 3, two floats before it, a byte flag |
| 5 | 0x48 | A further track |
| 6 | 0x4C | Scale track. The two floats before it are the base scale and the random part |

The formats of the tracks are described in [sef drawing](sef-drawing.md).

The code reads every record table in this one layout. The effect files of the
discs also hold 153 scripts whose record tables have one of three older
layouts, with smaller slots and events and an end time of 0x400 instead of
0x1000. The game would read those tables wrongly. They sit mostly in the
directories `ef\esd\ce000`, `ee100` and `ce300` and are described on
[Effect files](../formats/effects.md).

## The effect objects

### Records and groups

A running effect is made of objects from fixed tables, so effects do not
allocate memory while they play. There are two families.

1. An **effect record** is one full effect. It has a position, rotation, scale
   and colour, up to six actors it is attached to, a time, a speed, the `sdv`
   sequences, and 32 slot indices. Its slots start **lines**, and lines emit
   **points**. There are 40 records.
2. An **effect group** is a lighter object in the table `gSefEffectTable`. It
   has a transform record, up to 32 **emitters**, and each emitter adds
   **emissions** that hold a run of **particle records**. There are 40 groups.
   A group can stand alone (script kind 0x49, debris bursts, effects kept over a
   battle) or be linked to a record, in which case it follows the record.

Both families are **effect handles**. A handle is the address of a record or of
a group. Word 0 tells them apart. The group claim functions set it to 1, and
every function that takes a handle treats a handle whose word 0 is 0 as a
record and any other handle as a group.

```mermaid
flowchart LR
    subgraph REC["effect record, 0x150 bytes (40)"]
        direction TB
        RH["position, rotation, scale, colour<br/>actors, key, speed, time"]
        RS["slot indices [32]"]
        RQ["sdv sequences"]
    end
    subgraph GRP["effect group, 0x64 bytes (40)"]
        direction TB
        GH["actors, key, speed, time, flags"]
        GE["emitter indices [32]"]
        GT["transform index"]
    end
    RS --> SL["record slots<br/>250 x 0x6C"]
    SL --> LN["lines<br/>170 x 0x8B0"]
    LN --> PT["points<br/>1100 x 0x270"]
    REC -.->|"linked: group key = record index"| GRP
    GE --> EM["emitters<br/>400 x 0x70"]
    EM --> NO["emissions<br/>900 x 0x60"]
    NO --> PK["particle records<br/>5000 x 0x20"]
    GT --> TR["transforms<br/>40 x 0x40"]
```

### The record pools

The record side uses four counts. The globals are initialised in
`src/main/seft.c` and `sefResetEffectSystem` writes the same values again.

| Global | Value | Object | Size |
| --- | --- | --- | --- |
| `sefEffectRecordCount` | 40 | Effect records (`gSefEffectRecordPool`) | 0x150 bytes |
| `sefEffectSlotCount` | 250 | Record slots (`sefEffectSlots`) | 0x6C bytes |
| `sefLineDataCount` | 170 | Lines (`sefLineDataBlock`) | 0x8B0 bytes |
| `sefPtAllocCount` | 1100 | Points (`gSefPtAllocatorPool`, with a 16-byte head) | 0x270 bytes |

The pointers `sefEffectRecords`, `sefLineDataRecords` and `sefPtAllocatorState`
point at the static pools. `sefInitRecordPools(memory)` in
`src/main/sefSystemReset.c` can move three of the pools into a caller's block:
it resets the system, sets scene mode 2 in the studio block, writes the three
counts again, and carves the block.

```
memory passed to sefInitRecordPools (0x107340 bytes, the return value)
+0x000000  point pool        0xA7960 bytes   sefPtAllocatorState
+0x0A7960  line pool         0x5C4E0 bytes   sefLineDataRecords   (170 x 0x8B0)
+0x103E40  record pool       0x03480 bytes   sefEffectRecords     (40 x 0x150)
+0x107340  end
```

No function of the game calls `sefInitRecordPools` by name, so the static pools
are the ones in use.

### Effect records

An effect record is 0x150 bytes. The fields that the files of this page read
or write are listed here. The record machinery and its other fields are
described in [sef drawing](sef-drawing.md).

| Offset | Type | Meaning |
| --- | --- | --- |
| 0x00 | `int` | 0 in a record. Handle functions read it as the handle class |
| 0x04 | `unsigned int` | Record flags, see below |
| 0x08 | `short` | Image list of the script file. The record holds one reference on it |
| 0x0C | `int` | Time since the start, in milliseconds |
| 0x10 | `Vector4` | Position |
| 0x20 | `Vector4` | Rotation |
| 0x30 | `Vector4` | Scale |
| 0x40 | `Vector4` | Colour. The w component is the alpha |
| 0x50 | pointer | Slot list of the script. Not 0 while the record is in use |
| 0x54 | pointer | Base address of the script |
| 0x58 | `int[6]` | Actors of the effect: 0x58 the source, 0x5C the target, then up to four more (children of a large unit) |
| 0x70 | `int` | Effect key |
| 0x74 | `float` | Speed. A request speed of 0 becomes 1.0 |
| 0x7C to 0xEF | | The `sdv` sequences: effect 0x7C, alter 0x88, camera 0x94, special 0xC0, wind 0xD8, tail 0xE4 |
| 0xF8 | `float` | Cull radius |
| 0xFC | `short[32]` | Indices of the record slots, -1 for none |
| 0x13C | `unsigned short` | Value of the step counter `gSefExecSteps` when the record was created |
| 0x13E | `short` | Index of the record itself. Linked groups carry it as their key |
| 0x140 | `unsigned short` | 16-bit value from offset 0x38 of the request |
| 0x142 | `signed char` | Frames left before the record starts |
| 0x14A | `unsigned char` | Count of live slots. `sefEffectLiveSlotCount` returns it |

The source names the fields at 0x58 and 0x70 `groupKey` and `ownerKey`. Their
values are an actor and an effect key, and the release and query functions
compare them as such.

Record flags that the files of this page set or test:

| Flag | Meaning |
| --- | --- |
| 0x10 | Set by `sefSpawnLinkedEffect` for the screen rectangle |
| 0x12 | Set together when the request gives its own position, rotation, scale and colour (play state 1 or 2) |
| 0x400 | The actors of the record are not added to the actor entry table |
| 0x2000, 0x4000 | Set on the shared (0x2000) and per-target (0x4000) records of a kind 0x41 effect, together with 0x800000 |
| 0x400000 | Frozen. The record step does not advance a record with this flag. Set and cleared through `sefHandleSetFrozen` |
| 0x800000 | Set for kind 0x3D scripts and for the records of a kind 0x41 effect |
| 0x2000000 | Set on the shared record of an owner group effect when it has slots that carry slot flag 2. When another target joins, `sefClearOwnerGroupFlags` clears this bit on the other records of the same effect and step |
| 0x4000000 | Kept by `sefReleaseUnflaggedRecords`. A saved copy of the record is replayed with fixed timing |
| 0x8000000 | Shared record of an owner group effect. It is not counted as a target |

### The group table

`gSefEffectTable` is one block of 0x494C0 bytes at `0x4081F0` in
`src/main/sefEffectTable.c`. The code views it through several structures
(`SefEffectTable`, `Tab`, `EffectTableView`, `SefSlotTableFull`,
`SefSlotTableKeyed`) that agree on this layout.

```
gSefEffectTable (0x494C0 bytes)
+0x00000  particle records   5000 x 0x20   positions, rotation, colour, scale
+0x27100  emitters            400 x 0x70   (pool entries)
+0x32000  emissions           900 x 0x60   (nodes)      = gSefEffectNodeTable
+0x47180  groups               40 x 0x64
+0x48120  particle record use flags, 5000 bytes         = gSefKeyUsed
+0x494A8  short  first free particle record (ring start)
+0x494AA  short  particle records in use
+0x494AC  short  emitter cursor
+0x494AE  short  emission cursor
+0x494B0  short  emissions in use
+0x494B2  short  groups in use
+0x494B4  short  3D draw override  (gSefDraw3DOverrides)
+0x494B6  short  2D draw override  (gSefDraw2DOverrides)
```

Three more tables follow it in memory.

| Table | Address | Contents |
| --- | --- | --- |
| `gSefEffectTransforms` | `0x4516B0` | 40 transform records of 0x40 bytes, one per group |
| `gEffectTable` | `0x4520B0` | Compacted copies of the groups, 40 entries of 0x50 bytes (cleared as 0xC80 bytes) |
| `gSbStudioBlock` | `0x452D40` | The studio block, 64 bytes |

Several functions address `gSefEffectTransforms` through labels of the form
`D_004516B0_...` (`sefEffectTransformClaim`, `sefSpawnBurst`, the slot record
setters). They all name the same table.

### Groups

A group is 0x64 bytes. Its claim functions mark word 0 with 1, set the speed to
1.0 and the visible flag, store the key and the effect key, claim a transform
record and look up the image list of the effect.

| Offset | Type | Meaning |
| --- | --- | --- |
| 0x00 | `int` | 1 in a group. Handle functions read it as the handle class |
| 0x04 | `int` | Source actor |
| 0x08 | `int` | Target actor |
| 0x0C | `int` | Time since the start, in milliseconds |
| 0x10 | `float` | Speed, 1.0 when claimed |
| 0x14 | `int` | Effect key |
| 0x18 | `short[32]` | Emitter indices, -1 for none |
| 0x58 | `short` | Key: the index of the record the group is linked to, or -1 |
| 0x5A | `short` | Index of the group itself |
| 0x5C | `short` | Index of its transform record |
| 0x5E | `signed char` | Number of live emitters. A group is in use while it is not 0 |
| 0x5F | `signed char` | Image list of the effect. The group holds one reference on it |
| 0x60 | `int` | Group flags, see below |

| Group flag bits | Meaning |
| --- | --- |
| 0 to 7 | Kind byte of the object the group was spawned for (offset 0x16 of the object) |
| 8 (0x100) | Visible. Set when claimed, changed with `sefHandleSetVisible`. Only visible groups are counted and drawn |
| 9 (0x200) | Frozen. The group step only counts its emitters |
| 10 and 11 (0xC00) | Draw order: 0 draws the emitters in their order, 0x400 sorts them, 0x800 sorts them in draw mode 0 only. `sefBuildSpecEntries` sets 0x800 when the spec list header word is set and the group is linked, otherwise 0x400 when any emitter has a kind |

The search functions of the group setters (`findSlotByKey` and its copies) only
run when the count of groups in use is not 0, and they return the first group
whose key matches and whose emitter count is not 0. `sefFindEffectById` in
`src/main/sefRibbon.c` does the same.

### Emitters, emissions and particle records

An **emitter** (pool entry, 0x70 bytes, 400 of them) is one entry of a spec
list in a running group. `sefBuildSpecEntries` fills it.

| Offset | Type | Meaning |
| --- | --- | --- |
| 0x00 | `Vector4` | Rotation as a quaternion, from the matrix source |
| 0x10 | `Vector4` | Translation, from the matrix source |
| 0x20 | `u64` | GS `TEX0` register value of its texture and palette |
| 0x28, 0x2C | `float` | Two floats of the texture information |
| 0x30 | `float` | Float from the main key table |
| 0x34 | `float` | Minus the emission period |
| 0x38 to 0x4C | pointers | Curves and tracks of the emitter table (see [Record tables and spec lists](#record-tables-and-spec-lists)) |
| 0x50 | `short` | Particles per emission. At least 1 |
| 0x52 | `short` | First frame (spec value plus the start frame of the group) |
| 0x54 | `short` | Last frame, or 0x2000 for no end |
| 0x56 | `short` | Emission period |
| 0x58 | `short` | Index of the group |
| 0x5B, 0x5C | `unsigned char` | Width and height of the texture |
| 0x5E | `unsigned char` | Emitter kind from the spec entry |
| 0x58 bits 16 to 20 | flags | 0x10000 from a texture flag bit. 0x20000, 0x40000, 0x80000 and 0x100000 when the main key table, the rotation track, the fifth table and the scale track have the end mark 0x1000 at word 14, 6, 24 and 6 |
| 0x60 | pointer | First emission of the emitter |

The **matrix source** in the main key table picks the frame of the emitter.

| Source | Frame |
| --- | --- |
| 4, 5 | The effect camera matrix `sefCameraMatrixBlock` (rotation and position) |
| 6 | The active studio camera |
| 57, 58, 59, 60 | The matrix of the source actor of the group |
| 324 | The rotation of the source actor and the battle point 3 of `sefGetBattlePoint` on the ground (y = 0) |
| other | Zero rotation and translation |

When the source actor is missing, rotation and translation stay zero.

An **emission** (node, 0x60 bytes, 900 of them) is one burst of particles.
`sefEffectPoolAddNode(emitter)` claims one with `sefEffectNodeClaim`, pushes it
on the list of the emitter, takes the float at emitter offset 0x30 as its
scale, and sets its frame. Sources 5, 6, 0x3A, 0x3C and 0x144 are read again at
that time, and every other source copies the rotation and translation of the
emitter. It marks the cursors of the tracks that have no keys to follow with -1
and takes its particle records with `sefTakeKeys`.

A **particle record** (key, 32 bytes, 5000 of them) holds the random start
values of one particle: a position offset from the position curve, a second
vector from the second curve, a random rotation (range in degrees, converted
with π/180) and a random scale (`base * (1 - noise * random part)`).
`sefTakeKeys` takes a run of free records from the ring start, up to the
particles per emission. It stops early at the first used record after the run
began. The emission keeps the first record and the count.

The emitter and emission allocators are ring searches. `sefEffectPoolClaim`
starts at the emitter cursor and `sefEffectNodeClaim` at the emission cursor
(and only while fewer than 900 emissions are in use). A release moves the
cursor back to the freed object, so the next claim finds it first.
`sefReleaseKeys(start, count)` clears the use flags of a run, wrapping at 5000,
and moves the ring start back to it.

### The transform records

Each group owns one record of `gSefEffectTransforms`, claimed with
`sefEffectTransformClaim` (the first record whose position w is 0, which the
claim sets to 1.0) and cleared with `sefEffectTransformClear`. `sefGetEffectTransform(index)`
in `src/main/sefRibbon.c` returns a record whose position w is set.

| Offset | Type | Meaning |
| --- | --- | --- |
| 0x00 | `Vector4` | Position. w is 1.0 while the record is in use |
| 0x10 | `Vector4` | Scale |
| 0x20 | `Vector4` | Colour. The w component (0x2C) is the alpha |
| 0x30 | `float` | Particle count scale used when the group is built again from a saved copy. The debris burst sets 1.0 |
| 0x34 | `int` | Start frame offset of the spec list. The debris burst stores its group number here |
| 0x38 | `int` | Effect key |

### The actor entry table

`sefEffectEntryTable` (`0x4541A0`, 0x20720 bytes) lists up to 24 actors that
live effects refer to. Each frame the record step rebuilds it from the actors
of the records without flag 0x400 and from the actors of the groups (see
[sef drawing](sef-drawing.md)). An entry is 0x15A0 bytes and holds the actor
address at 0x1550 and a flag word at 0x1554. Effects write flags into the entry
of their actors while they play.

`sefActorFlagsGet(actor)` returns the flag word of the entry of an actor, or 0.
The battle overlay reads it to learn what an effect did to a unit:
`src/ov02/actionSession.c` tests bits 0x1, 0x8000000 and 0x10000000, and
`src/ov02/robo_attackseq_state.c` tests bit 0x2 and bit 6, which it calls a
super knockback. See [Battle engine](../game/battle-engine.md) and
[E.S. battles](../game/es-battle-commands.md).

## The life of an effect

### The request block

Every caller describes the effect it wants with a **request block** of 0x80
bytes (`SefSpawnRequest` in `include/main/sefEffectRuntime.h`). Three functions
of `src/main/sefEffectRuntime.c` prepare a block. Each clears the first 0x80
bytes, writes the defaults below, and stores a play state at offset 0x24:
`sefRequestInitAttached` stores 0, `sefRequestInitPlaced` stores 1 and
`sefRequestInitPlacedStop` stores 2. The names come from the source. The spawn code
only tests whether the value is 0, so states 1 and 2 behave the same there.

| Offset | Type | Default | Meaning |
| --- | --- | --- | --- |
| 0x00 | `int` | 0 | Source actor |
| 0x04 | `int` | 0 | Target actor |
| 0x08 | `int[3]` | 0 | Three more actors. Battle code passes children 0, 1 and 3 of the unit |
| 0x14 | `int` | 0 | A further word, copied to the record at 0x6C |
| 0x18, 0x1C, 0x20 | `int` | 0 | Three words copied into the key block. Battle code passes the motion flags of source and target (masked with 0x300) and a lookup key of the target |
| 0x24 | `int` | state | Play state. 0 attaches the effect to its actors. Any other value places it with the vectors below |
| 0x28 | `char *` | 0 | Name of the effect. When it is set, the key is parsed from it |
| 0x2C | `int` | 0 | Effect key |
| 0x30 | `float` | 1.0 | Speed |
| 0x34 | `int` | -1 | Record to reuse, or -1 for a new one |
| 0x38 | `unsigned short` | 0 | Copied to record offset 0x140. The record code reads it in hundredths, as a scale (0 keeps the scale of the script) and as the amplitude of a random jitter. Battle code passes a percentage from the stats of the target |
| 0x3A, 0x3C | `unsigned short` | 0 | Two values for the key block. Battle code passes the kind word of the target and an element number |
| 0x40 | `Vector4` | (0, 0, 0, 1) | Position |
| 0x50 | `Vector4` | (0, 0, 0, 1) | Rotation |
| 0x60 | `Vector4` | (1, 1, 1, 1) | Scale |
| 0x70 | `Vector4` | (1, 1, 1, 1) | Colour, alpha in w |

The defaults are written with the vector unit: `sqc2` of `vf0`, which always
holds (0, 0, 0, 1), and `vmaxw` of `vf0` with its own w, which gives (1, 1, 1,
1).

### Spawning

`sefSpawnEffectFromRequest(request)` creates the objects of an effect and
returns the main one: the record, or the group when there is no record, or 0.

1. The key is parsed from the name at 0x28 when it is set, otherwise taken from
   0x2C.
2. A request with a play state other than 0 for a key with index 200 is
   refused.
3. `scScriptLookup(key, &offset, 1, &releaseFlag)` finds the script. Without a
   script the function returns 0.
4. A **key block** of 0x30 bytes is built from the request: the six actor
   words, the key, the speed and the words from 0x18, 0x1C, 0x20, 0x3A and 0x3C.
   The record machinery copies it into the new record.
5. Bit 0x10 of the studio word is cleared.
6. The script kind (`sefScriptKind`) selects one of three paths, described below.
7. Every created record and group takes one reference on its image list.
8. The record gets the value from request offset 0x38 at its offset 0x140.
9. With play state 0 the key block is also stored in `sefRequestKeyBlock`,
   which the record machinery reads as the current request (see
   [sef drawing](sef-drawing.md)). With any other play state the four vectors
   of the request are copied into the record (position, rotation, scale,
   colour) and record flags 0x12 are set.

```mermaid
flowchart TD
    A["sefSpawnEffectFromRequest(request)"] --> B["key from name or 0x2C"]
    B --> C["scScriptLookup(key, selector 1)"]
    C -->|"none"| Z["return 0"]
    C --> D{"sefScriptKind"}
    D -->|"0x40"| E["record from words[0]<br/>dropped when no slot starts"]
    E --> L["linked group from the spec list"]
    D -->|"0x3E, 0x41, 0x42"| F["owner group path"]
    D -->|"other kinds"| G["one record<br/>0x3D sets flag 0x800000"]
    F --> F1{"first target<br/>in this step?"}
    F1 -->|"yes"| F2["shared record<br/>from the selector 0 table"]
    F1 -->|"no"| F3["clear flag 0x2000000<br/>on the other records"]
    F2 --> F4["per-target record<br/>delayed by delay x targets"]
    F3 --> F4
    F2 -->|"0x42"| L
    F4 --> F5["sefRegisterGroupCenter"]
    G --> R["references, offset 0x140,<br/>key block or vectors"]
    L --> R
    F5 --> R
    R --> Y["return record, or group"]
```

### Plain effects

For kinds 0x3C, 0x3D and 0x3F (and any kind without a path of its own)
`sefCreateScheduler(script + offset, keyBlock, 0, script, reuse)` in
`src/main/seft.c` creates one record. It is a wrapper of
`sefScheduleEffectRecord` with no delay. A kind 0x3D record gets flag 0x800000.

### Records with a linked group

For kind 0x40 the record is created first when the script has a record table.
When none of its 32 slots started anything, the record is dropped at once
(it takes and gives back its reference). Then, when the script has a spec
list, a linked group is built:

1. `sefGroupSpawn(specList, script, recordIndex, key, keyBlock)` claims a
   group with `sefGroupClaim(recordIndex, key)`. Its key is the record
   index, or -1 when the record was dropped.
2. The low byte of the group flags is taken from byte 0x16 of the script, the
   source actor and the target actor from the key block.
3. `sefBuildSpecEntries` builds the emitters (see
   [Building a group](#building-a-group)). When it fails, the group is released
   again.
4. The transform record of the group receives the position, scale and colour
   of the request and the key.

A group that was built returns as the result when no record exists. The group
of a kind 0x42 owner group effect is built the same way.

### Owner group effects

An owner group effect is one effect that hits several targets in the same step,
such as an attack on a whole party. The battle code sends one request per
target (`src/ov02/battle_sef.c` loops over the targets of a command). The
records of one owner group share the effect key and the value of the step
counter `gSefExecSteps`, which `sefAdvanceStepCounter` in `src/main/sc_get.c`
adds 1 to at the start of every effect step.

1. `sefCountOwnerGroupRecords(key, step)` counts the records of the key and
   step that are not shared records (flag 0x8000000).
2. Kind 0x41 sets scene flag 1 with `svSceneFlagsSet`.
3. For the first target (count 0) the script is looked up again with selector
   0 and a **shared record** is created from that table. It gets flag 0x8000000,
   and also 0x2000000 when it has slots with slot flag 2
   (`sefCountFlaggedEffects` in `src/main/vu0_vector.c`). Kind 0x41 adds
   0x802000. Kind 0x42 also builds its linked group here.
4. For a later target `sefClearOwnerGroupFlags(key, step, 0x2000000)` clears that
   bit on the other records, and bit 0x10 of the studio word is set.
5. The **per-target record** is created with `sefScheduleEffectRecord` and a
   delay of `sefOwnerGroupDelay` times the count, so the first target starts at
   once, the second after one delay, and so on. Kind 0x41 adds 0x804000. When
   the release flag of the file is set, the first slot of the record gets slot
   flag 0x20000000.
6. `sefRegisterGroupCenter(key, step)` in `src/main/sefGeometry.c` averages the
   positions of the targets and stores the centre in one of the eight entries
   of `sefGroupTimers` with a timer of 600 frames.

```mermaid
sequenceDiagram
    participant B as battle (battle_sef.c)
    participant S as sefSpawnEffectFromRequest
    participant G as sefGeometry.c
    participant K as sefScheduleEffectRecord
    B->>S: request, target 1
    S->>G: sefCountOwnerGroupRecords = 0
    S->>K: shared record (selector 0 table)
    S->>K: per-target record, delay 0
    S->>G: sefRegisterGroupCenter
    B->>S: request, target 2
    S->>G: sefCountOwnerGroupRecords = 1
    S->>G: sefClearOwnerGroupFlags(0x2000000)
    S->>K: per-target record, delay 1 x scale
    S->>G: sefRegisterGroupCenter
    B->>S: request, target 3
    S->>K: per-target record, delay 2 x scale
```

### Building a group

`sefGroupClaim(key, effectKey)` takes the first group whose emitter count is
0, and `sefGroupClaimAt(index, key, effectKey)` takes one given group when it is
free. Both mark the group (word 0 set to 1, speed 1.0, visible flag), store the
key, the effect key and the group index, claim a transform record with
`sefEffectTransformClaim`, store the image list from
`svFindEffectMapperIndex`, count the group as in use and set all 32 emitter
indices to -1.

`sefBuildSpecEntries(group, groupIndex, specList, script, unused, startFrame,
scale)` then walks the spec list. For each entry, up to 32:

1. An emitter is claimed with `sefEffectPoolClaim` and its index stored in the
   group. When none is free, the function stops and returns 0.
2. The seven offsets of the emitter table are resolved against the script base,
   and the first frame, last frame (0x2000 stays 0x2000) and period are copied.
   The start frame argument is added to both frames.
3. The emitter kind is stored and added to a sum, and the group index is
   stored in the emitter flags.
4. The particles per emission are the count before the main key table times the
   scale argument (the count itself when it is 1), at least 1.
5. When the texture information exists, its texture and palette items are
   looked up in the image list of the group with `svGetImageListItem` and the
   GS `TEX0` value is built (8-bit textures use `GS_PSMT8`, others `GS_PSMT4`).
6. The track flags and the frame of the matrix source are set.
7. The emitter count of the group goes up by one.

After the list the draw order bits are set and the group is returned, or 0 when
no emitter was built. The callers release a group that comes back as 0.

### Callers

| Caller | Effects |
| --- | --- |
| `src/ov02/battle_sef.c` | Command effects per target, unit effects (`unitSpawnSef`, `unitReleaseSef`), status effects of category 0x136, restarting the action effects of a unit |
| `src/ov02/robo.c`, `src/ov02/robo_attackseq_state.c` | Effects of E.S. battles ([E.S. battles](../game/es-battle.md)) |
| `src/ov02/batNativesRain.c` | `ce050_010` through two script natives |
| `src/main/XenoActorEvent_Effect.c` | Effects of cutscenes, placed with play state 2 ([Cutscenes](../scripting/cutscenes.md)) |
| `src/main/rg_dispmodel.c`, `src/main/doorSpawner.c`, `src/main/treasureBoxHandlers.c`, `src/main/terminalObject.c` | Effects of map units, slots and emitters ([Map units](../game/map-units.md)) |
| `src/main/gameLoop.c`, `src/main/playerController.c` | Effects of the field loop and of the player actor ([Field](../game/field.md)) |
| `src/main/modelViewer.c` | The 3D model viewer of the Data mode, which can play effects on the model it shows ([The model viewer](../game/database-viewer.md#the-model-viewer)) |
| `src/main/sc_get.c`, `src/main/sefLinkedObject.c` | Ground effects, water splashes, the screen rectangle, replayed effects (this page) |

### Running effects ahead of time

`sefRunEffectFrames(handle, frames, step)` runs an effect for a number of frames
at once. Callers use it to show an effect that is already under way.

1. A step of 0 or less does nothing.
2. The keyframe step `sefKeyframeStepBlock[0]`, which holds the length of one
   step in thousandths of a frame (1000 normally), is saved and set to
   `(step + 0.0001) * 1000`.
3. Without a handle the whole system runs `sefRunEffectStep` until `frames` is
   reached, adding `step` each time.
4. With a record, the effect tallies are cleared and each step runs
   `sefRunEffectRecords(record)` for this record only, `sdvExecOwnerAlters` for
   its alters, and `sefEffectGroupStep` for its linked group.
5. With a group, each step runs `sefEffectGroupStep`.
6. The keyframe step is restored.

So the call with 120 frames and a step of 20 that `unitRestartAttackSefs` uses
runs six steps of 20 frames. `sefRunGroupEffectFrames(actor, key, frames,
step)` applies `sefRunEffectFrames` to every record and group of a source actor
and key (any key when the key is negative). `sefEffectStartScaled(handle, n)`
runs `n` steps of one frame. The cutscene player runs new effects ahead with a
step of 4.

### The per-frame update

`sefFrameUpdate` is the entry point that the frame loops call: the field loop in
`src/main/gameLoop.c`, the battle slot update in `src/ov02/battleMapRecord.c`, the E.S.
battle loop in `src/ov02/robo_battle.c` and the two viewers.

1. When flag 0x400 of `gGameLoopRuntimeStorage` is set, `sefResetDrawState`
   clears the four draw callbacks and nothing else happens.
2. When bit 1 of `sefEffectFlags` is clear, `sefRunEffectStep` runs one step:
   it clears the tallies, calls `sefAdvanceStepCounter` (step counter + 1 and
   `sefRunEffectRecords(0)` for all records), runs `sdvExecAlters` and
   `sefUpdateAllEffectGroups`, and sums the tallies.
3. `sefInstallDrawCallbacks` stores the 2D, 3D, 3D list and flagged 3D draw
   callbacks in the draw state block.

Bit 1 of `sefEffectFlags` therefore pauses all effects while they are still
drawn. Its setters are in `src/main/sefGeometry.c`.

```mermaid
flowchart TD
    A["sefFrameUpdate"] --> B{"gGameLoopRuntimeStorage<br/>flag 0x400?"}
    B -->|"yes"| C["sefResetDrawState<br/>no effects drawn"]
    B -->|"no"| D{"sefEffectFlags bit 1?"}
    D -->|"clear"| E["sefRunEffectStep"]
    D -->|"set"| F["paused"]
    E --> E1["sefAdvanceStepCounter<br/>gSefExecSteps + 1"]
    E1 --> E2["sefRunEffectRecords(0)"]
    E2 --> E3["sdvExecAlters"]
    E3 --> E4["sefUpdateAllEffectGroups"]
    E4 --> G["sefInstallDrawCallbacks"]
    F --> G
```

### Ending effects

An effect ends on its own when its record or group runs out (see
[sef drawing](sef-drawing.md)), or when game code releases it.

| Function | What it releases |
| --- | --- |
| `sefEffectHandleRelease(handle)` | One record (with its linked groups) or one group |
| `sefReleaseOwnerEffects(key)` | All records and groups of an effect key. -1 releases everything and resets the record and slot cursors. A key of kind 3, or a key whose sub number is 0, names a file and goes to `sefReleaseFileEffects` |
| `sefReleaseFileEffects(fileKey)` | All records and groups whose image list carries the file key, or all of them for a negative key |
| `sefReleaseGroupMatches(actor, key)` | Records and groups of one source actor and key |
| `sefReleaseUnflaggedRecords()` | Records without flag 0x4000000. Used when a battle ends or a unit leaves |
| `sefReleaseUnlistedEffects()` | Records whose key is not `pe310_020` or `pe310_021` (`sefKeptEffectKeys`, ended by -1). Used by `roboEffectsCleanup` in E.S. battles |
| `sefReleaseSlotsByKey(record, force)` | The groups linked to a record |

A record always ends through `sefReleaseEffectRecord` in `src/main/seft.c`,
which frees its slots, alters, flare block and entry slots and drops its
reference. Released records take their linked groups with them only when the
caller forces it. `sefReleaseSlotsByKey` releases a linked group when the force
argument is set or when the low byte of the group flags is 56. Otherwise it
sets the value 1 in bits 10 and 11 of the group flags and leaves the group
running. `sefReleaseEffectRecord` calls it without force, so particles of a
group can outlive the record that started them.

A group ends through `sefEffectInstanceRelease(group)`:

1. Every emitter is freed with `sefEffectPoolRelease`, which frees the emissions
   of the emitter with `sefEffectNodeRelease`, which frees their particle
   records with `sefReleaseKeys`.
2. The transform record is cleared.
3. The reference on the image list is dropped. At 0 the file is released when
   its release flag is set.
4. The group is cleared and the count of groups in use goes down.

```mermaid
stateDiagram-v2
    [*] --> Free
    Free --> Claimed: sefGroupClaim / sefGroupClaimAt
    Claimed --> Free: sefBuildSpecEntries fails
    Claimed --> Playing: emitters built
    Playing --> Playing: sefEffectGroupStep<br/>emitters add emissions
    Playing --> Frozen: flag 0x200 set
    Frozen --> Playing: flag 0x200 cleared
    Playing --> Free: all emitters done
    Playing --> Free: sefEffectInstanceRelease
    Frozen --> Free: sefEffectInstanceRelease
```

### Queries

| Function | Result |
| --- | --- |
| `sefEffectIsAlive(handle)` | Not 0 while the effect still plays: for a record when it is in use or its linked group still has emitters, for a group when it has emitters. The cutscene player, map slots and the E.S. death sequence release handles that return 0 |
| `sefEffectLiveSlotCount(handle)` | Byte 0x14A of a record (its count of live slots), 0 for a group |
| `sefKeyedSlotIsFlagged(record)` | Whether the group linked to a record still has emitters |
| `sefGroupIsAlive(group)` | Whether a group has emitters (its byte 0x5E) |
| `sefGroupHasMatch(actor, key)` | 1 when a record or group of the source actor and key exists. Battle code spawns a status effect only when it is not there yet |
| `sefActorFlagsGet(actor)` | Flag word of the actor entry, see [The actor entry table](#the-actor-entry-table) |

## Linked objects

### Setters on a handle

`src/main/sefLinkedObject.c` holds the functions that change a running effect
through its handle. Each one tests word 0 of the handle and writes into the
record, or into the group and its transform record. The source calls the
handle a "linked object", and the names of the functions are labels that do
not always say what they set. The table gives what each one writes.

| Function | Value | Record | Group |
| --- | --- | --- | --- |
| `sefHandleSetSource(handle, actor)` | Source actor | 0x58 | 0x04 |
| `sefHandleSetTarget(handle, actor)` | Target actor | 0x5C | 0x08 |
| `sefHandleSetSpeed(handle, speed)` | Speed | 0x74 | 0x10 |
| `sefHandleSetPosition(handle, vector)` | Position | 0x10 | Transform 0x00 |
| `sefHandleSetRotation(handle, vector)` | Rotation | 0x20 | Not stored |
| `sefHandleSetScale(handle, vector)` | Scale | 0x30 | Transform 0x10 |
| `sefHandleSetColour(handle, vector)` | Colour | 0x40 | Transform 0x20 |
| `sefHandleSetAlpha(handle, alpha)` | Alpha | 0x4C | Transform 0x2C |
| `sefHandleSetVisible(handle, visible)` | Visibility | Applied to its linked group | Group flag 0x100 |
| `sefHandleSetFrozen(handle, frozen)` | Freeze | Record flag 0x400000 | Group flag 0x200 |

`sefEffectTable.c` holds a second family that works on the group linked to a
record, found by the record index: `sefSetSlotValueByKey` (target actor),
`sefSetEntryValueById` (source actor), `sefSetEntryWeightById` (speed),
`sefSetSlotRecordPos`, `sefSetSlotRecordVectorQ`, `sefSetSlotRecordVectorR` and
`sefSetSlotRecordVectorRW` (position, scale, colour and alpha of the transform),
`sefSetSlotLinkedValueByKey` (visible bit) and `sefSetSlotLinkedFlagByKey`
(frozen bit). The record setters call them, so a change to a record reaches its
linked group too.

The cutscene player (`src/main/XenoActorEvent_Effect.c`) uses these setters to
move, turn and scale an effect each frame, to set its colour, to show or hide
it and to change its speed ([Cutscenes](../scripting/cutscenes.md)). Map slots
and spawned actors (`src/main/doorSpawner.c`, `src/main/playerSpawner.c`,
`src/main/spawnSlotSetters.c`, `src/main/trap.c`) keep an effect at the
position of their object, `src/main/rg_dispmodel.c` and
`src/main/playerController.c` fade an effect with `sefHandleSetAlpha`, and two
script natives in `src/main/find_native_method.c` set the colour and the freeze
of the effect of a slot. `sefHandleSetPendingFlags(handle, flags,
value)` stores a pending flag word and value in a handle that is not delegated
to another object. The code that reads them is in the record machinery.

### Visibility and freeze by key

`sefHandleApplyFlags(handle, mask, value)` applies two changes selected by a
mask. Mask bit 0x400000 freezes the handle when the value is 0 and lets it run
otherwise. Mask bit 0x200000 sets the visibility to the value.
`sefApplyLinkedFlagsByKey(key, mask, value)` applies it to every record and
group of an effect key, to every record and group when the key is negative, and
for a key of kind 3 to every record whose file has that key.
`sefApplyLinkedFlagsByGroup` does the same for one actor and key. The helper
functions `objectApplyLinkedValue`, `objectApplyLinkedValueIndexed`,
`objectApplyLinkedFlag` and `objectApplyLinkedFlagIndexed` are fixed forms of the
two masks.

`src/ov02/actionSession.c` calls these functions with key -1. With value 0 it
freezes and hides every effect, and with value 1 it shows them and lets them
run again. The battle uses this pair while its menus and special scenes stop
the action ([Battle engine](../game/battle-engine.md)).

### The screen rectangle effect

`sefSpawnLinkedEffect(rectangle, scale)` plays the effect `ce100_042.esd` over a
screen rectangle given as four words (left, top, width, height) in pixels of
the 512 by 448 screen. The request is placed with play state 1.

- x is `left - 256 + width / 2`, the centre of the rectangle from the centre of
  the screen.
- y is `-(top - 224 + height / 2) * 0.875`, upwards and scaled by 0.875.
- The scale is `width / 32` and `height / 32`, so the effect is authored for a
  rectangle of 32 by 32 pixels.
- The scale argument goes to the last word of the request.

The record runs once at once, gets record flag 0x10, and the function returns
its record index, or -1. `sefSetRecordRect(rectangle, recordIndex, scale)` moves
an existing record to a new rectangle with the same formulas and runs it again.
`sefRectEffectRelease(value)` releases all `ce100_042` effects when the value is
negative, and otherwise calls `sefReleaseEffectRecord` with no record. The
draw code lets this one key through in its forced 3D pass (see
[sef drawing](sef-drawing.md)). No caller of `sefSpawnLinkedEffect` or
`sefSetRecordRect` was found outside the file, so the menus that use the
rectangle reach it in another way or not at all.

## Keeping effects across a battle

When a battle starts from the field, the field effects that are playing must
survive the battle. Two functions save them and play them again when the
field returns. `gameActorSetupStep` in `src/main/gameScene.c` calls
`sefBufferOwnedEffects` before it sets scene mode 0, and the return path of
the same file calls `sefSetSceneMode(1)` and then `sefReplayBufferedEffects`.

`sefBufferOwnedEffects` clears the buffer and the compacted group table with
`sefEffectBufferClear`, then copies every record in use whose key is greater
than 0 into `gEffectBuffer`, 40 entries of 0x60 bytes.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `Vector4[4]` | `vectors` | Position, rotation, scale and colour of the record |
| 0x40 | pointer | `sourceActor` | Source actor |
| 0x44 | pointer | `targetActor` | Target actor |
| 0x48 | `int` | `effectKey` | Effect key. 0 ends the list |
| 0x4C | `int` | `reuseRecord` | Index of the record |
| 0x50 | `int` | `frames` | Time of the record in milliseconds |
| 0x54 | `unsigned char` | `fixedTimingFlag` | Record flag 0x4000000 |

It then calls `sefCompactActiveEffectRecords`, which copies the transform of
every group in use into `gEffectTable`: the position, scale and colour, the
particle count scale, the start frame offset, the effect key, the group index
and the time of the group.

`sefReplayBufferedEffects` walks the buffer until the first entry without a
key. It builds a request with play state 1 from each entry, with the four
vectors, the two actors, the key and the record index as record to reuse, and
spawns it. When the saved flag is set, the new record runs 20 frames at a step
of 10 (`sefRunEffectFrames(record, 20, 10)`). Otherwise it runs its saved time
in frames, one frame per step. Then `sefRunCompactedEffects` rebuilds every saved
group in the same group slot from the script of its key (`sefGroupClaimAt` and
`sefBuildSpecEntries` with the saved start frame and scale), restores its
transform, takes a reference and runs its saved time. The first group without a
transform ends the list, and a failure stops it.

So the effects of the field continue after the battle in the state they had,
instead of starting again from their first frame.

```mermaid
sequenceDiagram
    participant F as field loop
    participant GS as gameScene.c
    participant S as sef
    F->>GS: random battle starts
    GS->>S: sefBufferOwnedEffects
    S->>S: records with a key -> gEffectBuffer
    S->>S: groups -> gEffectTable
    GS->>S: sefSetSceneMode(0)
    Note over S: battle effects play
    GS->>S: sefSetSceneMode(1)
    GS->>S: sefReplayBufferedEffects
    S->>S: respawn each record, run its saved time
    S->>S: sefRunCompactedEffects, rebuild groups
```

## Debris bursts

A spawned map actor can end by breaking into pieces. When its countdown runs
out, `src/main/breakablePart.c` and `src/main/playerSpawner.c` call
`breakableDebrisStart` in `src/main/mapUnitHelpers.c` with the effect key of the
actor. That function measures the model of the actor with
`breakableDebrisCount`, prepares a request with `sefBurstRequestInit`,
fills it and calls `sefSpawnDebris`, which passes the request on to
`sefSpawnBurst`.
`sefBurstRequestInit` is the initialiser of this request and
`sefSpawnDebris` is a plain wrapper of `sefSpawnBurst`.

The request block (`SefBurstRequest`):

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| 0x00 | `int` | `resourceId` | Effect key of the debris effect |
| 0x04 | `int` | `spawnCount` | Number of pieces |
| 0x08 | `int` | `groupCount` | Number of piece groups of the effect |
| 0x0C | `float` | `yaw` | Rotation of the object around the y axis |
| 0x10 | `Vector4` | `position` | Position of the object |
| 0x20 | `Vector4` | `direction` | Base scale of the pieces. The initialiser sets (1, 1, 1, 1) |
| 0x30 | `Vector4` | `volumeSize` | Size of the object along x, y and z |

`sefBurstRequestInit` writes the words (0, 1, 1, 0), the vector (0, 0, 0, 1)
as position, (1, 1, 1, 1) as scale and (0, 0, 0, 1) as size. The slot code then
stores the slot rotation, the piece count and a total of the count plus a
random part of up to half the count as group count, the slot position and the
measured extents. `breakableDebrisCount` takes the size of the model (a box,
or a cylinder whose depth is its width), enlarges it by 1.1, and returns the
volume divided by the constant `gEffectScaleConstant[0]` plus 3, clamped to 4
to 12.

`sefSpawnBurst(request)`:

1. The script of the key is looked up with selector 0. Without a script it
   returns -1.
2. When the script has a record table, one record is started with the
   position and the scale vector of the request. When the script has no spec
   list, the function ends there.
3. The piece scale is derived from the size: the mean of the three sides
   divided by 2.5 when the mean is between 1 and 6, otherwise the smallest
   side when it is smaller than the piece count, otherwise half the piece
   count. The result is clamped to 0.9 to 8.
4. For an effect with index 100 (`pe100` or `ce100`) the pieces are spread over
   the groups: each group gets one, and the rest are added to random groups
   (or taken from random groups when there are fewer pieces than groups). The
   function logs `"Block size scale %f"` in Japanese for these. Any other
   effect has one group with one piece.
5. Each piece claims a group and builds it with its group number as start
   frame offset, so the emitters of different groups start at different
   frames. Its speed is a random value from 0.9 to 1.0.
6. The first piece is placed at the position, raised by half the height of
   the object. Later pieces draw up to five random points in a grid of 3 by 3
   by 3 cells over the volume and take the first point whose cell is free.
   The point is scaled by the size, rotated by the yaw and added to the
   position.
7. The transform scale is the scale vector times the piece scale times a random
   factor from 0.6 to 1.0. The colour is (1, 1, 1, 1).
8. Each piece takes a reference on the file. A piece that fails releases its
   group and ends its run of pieces.

The piece count above 40 is cut to 40 for the scale formula, and no burst can
have more pieces than there are free groups.

```mermaid
flowchart TD
    A["breakableDebrisStart<br/>mapUnitHelpers.c"] --> B["sefBurstRequestInit<br/>request defaults"]
    B --> C["sefSpawnDebris"]
    C --> D["sefSpawnBurst"]
    D --> E{"script found?"}
    E -->|"no"| F["return -1"]
    E -->|"yes"| G["record at the position<br/>when the script has one"]
    G --> H["piece scale from the size<br/>0.9 to 8"]
    H --> I{"index 100?"}
    I -->|"yes"| J["pieces spread over the groups"]
    I -->|"no"| K["one group, one piece"]
    J --> L["per piece: claim a group,<br/>build it, scatter in the 3x3x3 grid"]
    K --> L
```

## Ground effects under actors

### Footsteps

`scGroundEffectUpdate(object)` in `src/main/sc_get.c` spawns the small effects
and plays the sounds that an actor makes when its feet touch the ground: dust,
splashes and footstep sounds. It is called from the per-frame update of map
slots (`src/main/doorSpawner.c`), of the player actor
(`src/main/playerController.c`) and of spawned actors
(`src/main/playerSpawner.c`). The source groups it with the script helpers, but
it is ground and footstep logic.

1. The ground under the actor is probed with `mapSoundAreaProbe`. The probe
   returns a surface code and the distance to the ground. The distance is kept
   only for codes 71 to 76.
2. The surface code selects the effect key in the 100-word table
   `gEffectWordTable` of `src/main/stageState.c`, read with `wordTableGet`. A
   word of 0 means no effect on that surface. The script native
   `sbNativeSetFootEffectSlot` fills this table from effect names.
3. The state bits of the object (1, 2 and 4) and its flags (0x100, 0x2000 and
   0x8000) choose the case. With flag 0x100 and state 1, an effect is spawned
   on every fourth call while the time of the object is not 0. Without flag
   0x100, the source flags 0x20000 and 0x40000 at offset 0x4EC of the actor
   select the left or right foot.
4. The bone position comes from `XenoActorMulVector` with bone 35 or 36 (the
   first two entries of `scFootBoneAndCueTable` = {35, 36, 36, 35, 2, 3, 0, 1}).
5. The effect is spawned with play state 1 and the actor as source. Its
   position is `(vector × 1.8 + offsetA + offsetB) × 0.5` from three vectors of
   the actor. When the ground distance is known, a height field of the record
   receives the distance minus the bone height.
6. A sound cue goes to `footstepCommand` with the surface code. The last four
   entries of the table (2, 3, 0, 1) select the cue for the foot and for flag
   0x8000. Option bits 0x40000 and 0x80000 select cues 4 and 5.

`scQueueDefaultRequest` sends sound command -3 with no arguments. It is called
by a sound native in `src/main/sbSoundNatives.c` and by `gameScene.c`. See
[Audio](../architecture/audio.md) for the commands.

```mermaid
flowchart TD
    A["scGroundEffectUpdate(object)"] --> B["mapSoundAreaProbe<br/>surface code, distance"]
    B --> C{"object flag 0x100?"}
    C -->|"yes, state 1"| D["every 4th call"]
    C -->|"no"| E{"foot flag<br/>0x20000 / 0x40000"}
    E -->|"none"| S["sound cue only"]
    D --> F["key = gEffectWordTable[surface]"]
    E -->|"left or right"| F
    F --> G["bone 35 or 36<br/>XenoActorMulVector"]
    G --> H["sefSpawnEffectFromRequest<br/>play state 1"]
    H --> I["position and ground height"]
    I --> S2["footstepCommand<br/>footstep cue"]
```

### Crossing the water surface in E.S. battles

The E.S. battle stages can have water. `scWaterCrossingSample(actor)` spawns a splash
when a foot of a unit crosses the water level at y = 0. It is called every
frame for each unit by `src/ov02/robo.c` and `src/ov02/unit_cmd.c` (the callers
pass a second argument that the function does not read).

The state is a table `gScWaterCrossingActors` of 18 entries of 48 bytes, one per actor,
each with the actor and two sampled points. `scWaterCrossingRecordGet(actor)` returns the
entry of an actor or claims a free one (the last free one in the table), and
returns 0 when the table is full.

1. Sampling runs only while bit 0 of `scCrossingSampleEnabled` is set.
   `scSampleEnableSet` and `scSampleEnableClear` toggle it from
   `src/ov02/robo_attackseq_state.c`, `src/ov02/robo_attackseq.c` and
   `src/ov02/robo_battle.c`.
2. The crossing mode `scCrossingEffectMode` selects the effect: mode 0 uses
   `pe310_031` (`0x13601F`), mode 3 uses `pe310_032` (`0x136020`). Other modes
   spawn nothing.
3. For the two probe points 35 and 36 of the actor, read with
   `sefReadProbePoint`, the new position is compared with the stored one.
4. Mode 0 fires when the point moves from above 0 to 0 or below, or moves more
   than 0.5 horizontally while below 0. Mode 3 also fires when the point rises
   from below to above.
5. A stored y of 10000.0 means "no sample yet" and never fires.
6. When any point fired, one effect is spawned with play state 0 and the actor
   as source, so it follows the actor.

`scWaterCrossingTableReset(mode)` clears the table, sets every stored y to 10000.0, stores
the mode and clears the sample bit. `scWaterCrossingReset(actor)` forgets the samples
of one actor, used by `src/ov02/robo_attackseq.c` when a unit moves.
`sefSetFieldType(mode)` in `src/main/sefEffectRuntime.c` calls the reset and
sets the three words of `gSefFieldTypeFlags` (all 0 for mode 1, 1, 1, 0 for mode
2, all 1 otherwise). `src/main/seft.c` reads words 0 and 1: word 0 lets line
effects keep their gravity and word 1 their bounce (see
[sef drawing](sef-drawing.md)). Word 2 is not read. The E.S. battle sets
the mode from `batMapFieldTypeGet` of `src/ov02/battleSoundNatives.c` and passes the
same value to `roboMapSetFieldType` for the stage, so the value is a stage setting
that a battle script native stores.
`sefSetSceneMode` and `sefResetEffectSystem` set mode 0.

```mermaid
stateDiagram-v2
    [*] --> NoSample: scWaterCrossingTableReset<br/>y = 10000
    NoSample --> Above: first sample, y > 0
    NoSample --> Below: first sample, y <= 0
    Above --> Below: y falls to 0 or below<br/>splash (modes 0 and 3)
    Below --> Below: moved > 0.5 horizontally<br/>splash (modes 0 and 3)
    Below --> Above: y rises above 0<br/>splash (mode 3)
    Above --> Above: no splash
    Below --> NoSample: scWaterCrossingReset
    Above --> NoSample: scWaterCrossingReset
```

## The screen shatter transition

When a battle starts, the picture of the field breaks into glass shards that
spin, fly apart and fade, with a glowing outline around each shard. The
code of this transition sits in `src/main/sefLinkedObject.c`. It does not use
effect records or groups. It draws its own packets directly to the graphics
synthesizer.

`shatterTransitionStart` starts it. It sets `gShatterState` to 0, releases the
fixed map slots with `slotReleaseFixedSlots` and installs
`sceneShatterTransitionUpdate` as the frame hook of the render state
(`gStateFrameCallbacks[0]`, which the render code calls once per frame and
which state 3 clears again as `gRenderStateBlock.frameHook`). Two
paths call it: `gameSuspendPlaceScript` in `src/main/gameScene.c`, the first
step of the move from the field to a battle, and `effectTestUpdate` of
`src/main/effectTestPages.c`, the filter test bench, when the test is left
(see [The channel test program](../game/test-menu.md)). `shatterTransitionDone` returns 1 once
`gShatterState` is 3. The battle start in `src/ov02/scene_load.c` and a
filter in `src/main/filter.c` wait for it before they go on.

The screen is cut into a grid of `SHATTER_ROWS` = 29 by `SHATTER_COLUMNS` = 14
hexagonal shards. The source calls the first index the row, but it runs across
the screen: shard (i, j) has its centre at x = 18 i pixels, moved by half a
step (9 pixels) on odd j, and y = 36 j pixels. Each shard of `gShatterShards`
holds four vectors.

| Vector | Meaning |
| --- | --- |
| position | Distance travelled. w is the alpha, 128 at the start |
| velocity | Speed per frame. w is a delay in frames before the shard moves |
| angle | Current rotation angles |
| spin | Rotation per frame, three random angles of -5 to 5 degrees |

The states of `gShatterState`:

1. **State 0** copies the current screen page into a 256 by 256 texture page
   (a scaled sprite of the 512 by 448 picture). Every shard gets a velocity of
   10 units along -z turned by a random angle around y, plus 10 times its
   offset from the centre of the screen (in screen units from -0.5 to 0.5), so
   shards spread outwards. Its delay in frames is the horizontal length of 20
   times that offset plus 1, so shards far from the centre start later. The state then moves to 1.
2. **State 1** draws the copied picture as one sprite with a frame line for two
   frames, so the screen looks still.
3. **State 2** draws every shard. The delay of a shard counts down to 0 and
   then to -2. After that the shard turns by its spin and moves by its velocity
   each frame. Once the delay has run out, its alpha falls by 10 per frame. The
   shard is drawn as a triangle fan of seven points in camera space, textured
   from the copied picture, with alpha `(1 - sin(90° + alpha / 128 × 90°)) ×
   128`. The outline is a line strip whose colour goes from light green
   (32, 255, 160) at full alpha towards blue (0, 128, 255) as the alpha falls. While any shard is still active the state
   stays 2.
4. **State 3** removes the frame hook and the transition ends.

The glow of state 2 is drawn with page copies. The outline page is reduced
into the glow page, then copied four times with offsets of one to five pixels
and falling alpha in five passes, and the result is added to the screen page.
The vector maths of the shards (adding the spin, scaling by the step, moving
by the velocity) are small vector helpers of the file.

```mermaid
stateDiagram-v2
    [*] --> S0: shatterTransitionStart<br/>frame hook installed
    S0: State 0<br/>copy screen, seed shards
    S1: State 1<br/>still picture, 2 frames
    S2: State 2<br/>shards fly, fade, glow
    S3: State 3<br/>hook removed
    S0 --> S1
    S1 --> S2: after 2 frames
    S2 --> S2: shards still visible
    S2 --> S3: all shards done
    S3 --> [*]: shatterTransitionDone returns 1
```

## Resets

### Starting and resetting the system

`sefResetEffectSystem` in `src/main/sefSystemReset.c` brings the whole effect
system to its starting state. It is called when the field loop starts
(`src/main/gameLoop.c`), when the battle overlay sets up and closes
(`src/ov02/battle_scene.c`), by the movie code, by the two viewers and by the
battle test overlay.

1. The keyframe step is set to 1000 and the counts to 40 records, 170 lines and
   1,100 points.
2. `srsResetLoaders` clears the fixed buffer records and releases every
   registered file.
3. `svInitImageMapper` clears the 44 image lists.
4. The special work, the alters, the point allocator, the record tails, the
   lines and their block, and the sdv packet table are cleared (see
   [sdv](sdv.md) and [sef drawing](sef-drawing.md)).
5. The request key block (0x2E0 bytes), the actor entry table (0x20720 bytes)
   and the owner group centres (0x100 bytes) are cleared, and so are the
   tallies and the group table.
6. Scene flag 1 and the effect flags are cleared, the noise table and the map
   slot system are set up, the entry table is cleared, the crossing mode is
   set to 0 and drawing is enabled.

`sefResetEffectWorld` ends every effect without touching the registered files
of lists 4 to 43. It releases all effects (`sefReleaseOwnerEffects(-1)`),
releases the map slot pools, releases the files of the two fixed buffers,
clears the same tables as above, destroys the alters, resets the wind slots of
`Ti` and sets both camera matrices of `sefCameraMatrixBlock` to the unit matrix.
`sefResetSceneEffects` is the same reset without the slot pool release, called
by `gameResetFlagsAndAdvance` in `src/main/gameScene.c` and by
`src/main/optionsSceneReturn.c` before it reloads the packages.
`sefResetWorldAndPackages` resets the world, resets the package state and
releases every file of lists 4 to 43. `gameResetRuntimeState` in
`src/main/gameScene.c` calls it.

`sefResetWorldAndFiles` in `src/main/sefLinkedObject.c` resets the world and
releases every file of lists 4 to 43, the same as `sefResetWorldAndPackages`
without the package reset.

### Scene modes

`sefSetSceneMode(mode)` prepares the effect system for a kind of scene.

| Mode | Scene | Package in list 0 | Scene flag 1 |
| --- | --- | --- | --- |
| 0 | Battle | `default.esp` (`gSceneMode0File`) | Cleared |
| 1 | Field | `cfdef.esp` (`gFieldEffectPackage`) | Set |
| 2 | Viewers | none | Set |

The steps:

1. The crossing mode is set to 0, the record and slot cursors to 0, the world
   is reset, the entry table is cleared and the fog override is removed.
2. In the studio block, bit 0x40 is cleared, the mode is stored in bits 2 and
   3, bit 1 is set and word 6 is cleared.
3. List 0 is destroyed with `svImageListRelease(0)`.
4. For mode 0 and 1 the package is registered as list 0 with its buffer, the
   name stored inside it, key 0 and release flag 0.

Mode 0 is set by `gameActorSetupStep` before a battle, by `src/ov02/scene_load.c`
and by `src/ov02/robo_battle.c`. Mode 1 is set by `gameInitSceneSubsystems` and
`gameApplyResumeAction` in `src/main/gameScene.c` and by
`sefFlushPendingEffectSetup` in `src/main/seft.c`. Mode 2 is set by the event
viewer (`src/main/EventViewer.c`) and the database viewer
(`src/main/modelViewer.c`).

The scene flag 1 of `svSceneFlagsSet` tells the image list code that a field
scene is active, see [sv](sv.md). Kind 0x41 owner group effects set it too.

### Package reset

`srsResetLoaders` in `src/main/srs.c` clears the two fixed buffer records,
sets their buffers to `0xA1C000` and `0xA4E000`, restarts at record 0, calls
`srsResetPackage` and releases the files of all lists with `srsReleaseFileByName(0,
1)` and `srsReleaseFixedFileByName(0, 1)`. `srsResetPackage` releases all effects
when list 0 has users, destroys list 0 and clears the two flags of the package
loader (`gCdPrimaryCommandSent`, `gCdSecondaryCommandSent`). Despite the
"battle win" names, these functions reset the effect package and the file
lists.

### The fog override

`sefSetFogOverride(parameters, colour)` stores two vectors and a flag. A null
vector is stored as (0, 0, 0, 1), and the flag is set when either vector is
given. The first vector holds four fog distances and the second the fog
colour. The image list code in `src/main/sv_get_image_item.c` reads them
through `sefGetFogOverrideBlock` when it draws a model item of an effect: when
the flag is set and the item has no draw flag 0x40, it passes the colour to
`nmlModelSetFogCol` and the distances to `nmlModelSetFogDist`. `gameApplyResumeAction` in `src/main/gameScene.c` sets them from the
fog block of the scene state after a battle (the vectors at offsets 704 and
720 of that block). `sefSetSceneMode` and `battleSceneTeardown` in
`src/ov02/scene_load.c` remove the override. See [sv](sv.md) for how the fog is
applied.

## Small helpers

| Function | File | What it does |
| --- | --- | --- |
| `sefEffectTablesClear` | `src/main/sefEffectTable.c` | Clears the group table (0x494C0 bytes, the two draw overrides included) and the 40 transforms (0xA00 bytes) |
| `sefGetDraw3DOverride`, `sefGetDraw2DOverride` | `src/main/sefEffectTable.c` | Return the two override words at the end of the group table |
| `clearEffectTable` | `src/main/sefEffectTable.c` | Clears the compacted group table `gEffectTable` |
| `sefActorFlagsGet` | `src/main/sefEffectRuntime.c` | Flag word of the actor entry of an actor |
| `sefAdvanceStepCounter` | `src/main/sc_get.c` | Adds 1 to `gSefExecSteps` and runs all records |
| `scGetImmAdrImmIdx2`, `scGetImmNumIdx`, `scOfsToAdr` | `src/main/sc_get.c` | Script offset helpers |
| `xglDebFileNameSet` | `src/main/srs.c` | Copies a name into the 256-byte buffer `xglDebFileNameBuffer` |
| `xglDebFileReadSize` | `src/main/srs.c` | Reads a developer file into a buffer with `xglDebFileRead` and returns its size, or -1 |
| `xglCdEmptyCallback` | `src/main/srs.c` | Empty completion callback |

## Boundary with the other effect pages

This page describes how effects are named, loaded, created, changed and ended.
Two neighbouring pages describe what happens in between.

[sef drawing](sef-drawing.md) owns `src/main/seft.c`, `src/main/sefGeometry.c`
and `src/main/sefRibbon.c`. The life of an effect on this page needs from
it: `sefScheduleEffectRecord` and `sefCreateScheduler` (how a record is set up
from its record table and key block), `sefRunEffectRecords` and
`sefRunEffectStep` (the record step, slots, lines and points),
`sefEffectGroupStep` and `sefUpdateAllEffectGroups` (how emitters add emissions
and particles move), `sefReleaseEffectRecord`, the owner group helpers
`sefCountOwnerGroupRecords`, `sefClearOwnerGroupFlags` and
`sefRegisterGroupCenter`, the rebuilding of the actor entry table, and the four
draw callbacks that `sefInstallDrawCallbacks` installs.

[sdv](sdv.md) owns the six sequences that a record carries: the actor sweep
(shadow), wind, camera, special, alter and the lens flare. This page needs from it the meaning of
the six sequence offsets of a record table, `sdvExecAlters` and
`sdvExecOwnerAlters` (run in each step), `sdvInitAlters`, `sdvDestroyAlters`,
`sdvResetSpecialWork` and `sdvFlareInitTable` (used by the resets).

The image lists, their items and textures, and the drawing of effect items
belong to [sv](sv.md).
