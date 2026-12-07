# The SB virtual machine

Most of the event logic of Xenosaga Episode III is written as scripts, not as C.
Every place of the field has a script that places characters and objects,
reacts to the player, opens message windows, moves the camera and starts
cutscenes and battles. Every battle has a script too, which drives the enemy
side and answers the events of the fight. These scripts are files with the
extension `.sb`. They hold a compact bytecode for a stack machine, and the main
executable contains a small virtual machine (VM) that runs it. The source calls
everything that belongs to this machine `sb`, after the magic letters `SB` at
the start of each script image.

A script is one **image** in memory: a header and six sections, among them a
byte-coded code stream, a table of 32-bit global words, a table of strings, a
table of named entry points and a table of imported natives. The image runs as
one or more **threads**. A thread is a program counter, a stack of 128 words
with one tag byte per word, eight jump slots and a queue of sixteen messages.
All threads run once per game frame, one after the other, each until it waits,
yields or ends. A script reaches the engine only through **natives**: C
functions that the engine registers under an owner name and a method name, and
that the script imports by those names.

The whole machine is in the main executable, in `src/main/sb_vm.c`, with its
argument readers in `src/main/sb_natives.c`. Two script images can be resident
at the same time, one for the place and one for the battle, and both share one
thread table and one native registry. The catalogue of the natives has its own
page, [Native functions](natives.md). What place scripts do with the machine is
described on [Places, events and scripts](events.md).

[← Back to the overview](../README.md)

## Source files

| File | Contents |
| --- | --- |
| `src/main/sb_vm.c` | The whole VM: the thread table and the thread ring, image section accessors, the native registry (`sbNativeOwnerAdd`, `sbFindNative`), the linker `sbImageLinkImports` and `sbLibraryLink`, thread services, message queues, jump slots, `sbRunThreads`, `sbRunThread` and `sbRunOpcode`, the stack, locals and globals, the 39 opcode handler functions and the tables `sbOpLengthTable` and `sbOpHandlers`. The file also holds `battleRequestRun`, which runs a whole battle, and `moveScriptBufferGet` |
| `src/main/sb_natives.c` | The argument readers that every native uses (`VM_PLUGIN_CNT_GET`, `vmArgGet`, `vmArgFloatGet`, `vmArgTagGet`, `vmArgTagIsZero`, `vmArgGetOrDefault`, `vmArgFloatGetOrDefault`), the data readers `vmStringGet`, `sbLibraryEntryGet`, `sbGlobalEntryGet` and `sbGlobalSectionWordAddress`, the empty error report `sbFatalReport`, three studio camera helpers, and the natives of the owners `fade` and `filter` with `sbNativeOwnersRegister` |
| `src/main/sbNativeOwners.c` | The two script buffers `gSbPlaceScriptBuffer` and `gSbBattleScriptArea` and their loaders `sbPlaceScriptLoad` and `sbBattleScriptLoad`, the registration of the six base owners (`sbNativeOwnersInit`), the VM reset `sbNativeOwnersReset`, and the table of engine event handlers with `sbEventHandlerSet` and `sbEventMessagePost` |
| `src/main/battleRequest.c` | The single variable `gBattleRequest`, the request for the next battle |
| `src/main/gameRoutineStack.c` | The routine stack that drives the main loop of the game (`gameRoutineStackReset`, `gameRoutineReplace`, `gameRoutineStackPush`, `gameRoutineStackPop` and `gameRoutineStackRun`). It is not part of the VM |
| `include/main/sb_vm.h` | `SbImageHeader`, `SbMessage`, `SbNativeMethod`, `SbQueue`, `SbSlot`, `SbThread`, `SbNativeOwner` and the prototype of `sbNativeOwnerAdd` |
| `include/main/battle_shared.h` | `BattleRequest`, `SbThreadEntry` and `SbThreadEntryTable`, the layout of the battle request |

Several other files take part and are named where they matter:
`src/main/gameScene.c` (loading, linking and starting the place script,
suspending it around a battle, and most of the main loop routines),
`src/main/gameLoop.c` (`Game`, the main loop, and the frame update that runs
the threads), `src/ov02/scene_load.c` and `src/ov02/battleMapRecord.c` (the battle
side), `src/ov02/battle_think.c` (messages to the battle script),
`src/ov02/robo_script.c` and `src/ov02/robo_state.c` (the E.S. battle side),
`src/main/scriptCommandNatives.c` and `src/main/sbRuntimeNatives.c` (the native
`runtime.message`), and `src/main/xc_decode.c` (the file names of scripts).

## The parts of the machine

The machine has four kinds of state. The first is the **native registry**: two
arrays that hold every owner name and every method that the engine has
registered. The second is the **image**: a script file as it was read from the
disc, patched once by the linker. The third is the **thread table**: 32 records,
each with its own stack, tag bytes, slot table and message queue, plus a ring
of 32 pointers that fixes the order in which the threads run. The fourth is a
single state word, `sbVmStateWord`.

The image is passive. It holds code and data but no run state, except the
global words and the import words, which the code reads and writes in place.
All run state is in the threads. A thread refers to its image by address, and
that address is also the **key** by which the engine names the threads of one
script. Every function that suspends, resumes, releases or sends a message to
threads takes the image address as its first argument.

Two buffers of the main executable hold the images. `gSbPlaceScriptBuffer`
holds the script of the current place and `gSbBattleScriptArea` the script of
the battle that the place can start. `sbNativeBufferGet(0)` and
`sbNativeBufferGet(1)` return their addresses, and these two addresses are the
keys that the rest of the game uses for "the place script" and "the battle
script".

The drawing shows how the parts refer to each other.

```mermaid
flowchart LR
    subgraph Registry["Native registry"]
        owners["sbNativeOwners<br/>128 owners"]
        methods["sbNativeMethodTable<br/>1024 methods"]
        owners --> methods
    end
    subgraph Image["Script image (.sb)"]
        header["SbImageHeader"]
        code["code table and<br/>byte code"]
        globals["global words"]
        strings["string table"]
        names["name table"]
        imports["import section"]
    end
    subgraph Threads["gSbThreadTable, 32 records"]
        thread["SbThread"]
        stack["stack, 128 words<br/>+ 128 tag bytes"]
        slots["8 jump slots"]
        queue["queue, 16 messages"]
        thread --> stack
        thread --> slots
        thread --> queue
    end
    ring["sbThreadRing<br/>run order"] --> thread
    thread -- "image (key)" --> header
    code -- "call operand:<br/>import index" --> imports
    imports -- "native id" --> owners
    methods -- "C function" --> engine["Engine"]
```


## Memory used by the VM

All VM state is static data of the main executable. Nothing is allocated from a
heap. The limits are fixed by the constants at the top of `src/main/sb_vm.c`
(`SB_THREAD_COUNT` 32, `SB_STACK_WORDS` `0x80`, `SB_SLOT_COUNT` 8,
`SB_QUEUE_LAST` `0xF`) and by the bounds in `sbNativeOwnerAdd` (128 owners,
1024 methods). The addresses come from `config/symbols/main.txt`.

| Variable | Address | Element | Count | Bytes |
| --- | --- | --- | ---: | ---: |
| `sbVmStateWord` | `0x00551500` | `int` | 1 | 4 |
| `sbNativeOwnerCount` | `0x00551504` | `int` | 1 | 4 |
| `sbNativeMethodCount` | `0x00551508` | `int` | 1 | 4 |
| `sbThreadRing` | `0x0060E0C0` | `SbThread *` | 32 | `0x80` |
| `gSbThreadTable` | `0x0060E140` | `SbThread` (`0x48`) | 32 | `0x900` |
| `sbStacks` | `0x0060EA40` | `int[0x80]` | 32 | `0x4000` |
| `sbThreadTagBytes` | `0x00612A40` | `unsigned char[0x80]` | 32 | `0x1000` |
| `sbThreadSlotTables` | `0x00613A40` | `SbSlot[8]` | 32 | `0x1000` |
| `sbChains` | `0x00614A40` | `SbQueue` (`0x114`) | 32 | `0x2280` |
| `sbNativeOwners` | `0x00616CC0` | `SbNativeOwner` (12 bytes) | 128 | `0x600` |
| `sbNativeMethodTable` | `0x006172C0` | `SbNativeMethod` (12 bytes) | 1024 | `0x3000` |
| `sbOpLengthTable` | `0x00407B08` | `signed char` | 104 | `0x68` |
| `sbOpHandlers` | `0x00407B70` | handler pointer | 100 | `0x190` |

The tables from `sbThreadRing` to `sbNativeMethodTable` lie back to back and
take 49,664 bytes, about 48.5 KiB. Thread number `i` always uses stack `i`,
tag row `i`, slot table `i` and queue `i`. `sbThreadStart` stores the four
addresses in the thread record when it starts a thread, through the small
accessors `sbStackGet`, `sbTagsGet`, `sbThreadSlotsGet` and `sbQueueGet`.
`sbTagsGet(i)` computes `sbThreadTagBytes + (i << 7)`, so each thread has 128
tag bytes, one for each stack word. The label `gSbNativeMethodLists`
(`0x00616CC4`) is the same memory as the `methods` column of
`sbNativeOwners`, seen as rows of three words: `sbFindNative` reads the method
array of an owner through it.

```
0x0060E0C0  sbThreadRing         32 pointers, the run order
0x0060E140  gSbThreadTable       32 x SbThread (0x48 bytes)
0x0060EA40  sbStacks             32 x 128 words
0x00612A40  sbThreadTagBytes     32 x 128 tag bytes
0x00613A40  sbThreadSlotTables   32 x 8 SbSlot
0x00614A40  sbChains             32 x SbQueue (0x114 bytes)
0x00616CC0  sbNativeOwners       128 x SbNativeOwner
0x006172C0  sbNativeMethodTable  1024 x SbNativeMethod
0x0061A2C0  (end)
```

The images are not part of this memory. They live in two buffers declared in
`src/main/sbNativeOwners.c`.

| Variable | Address | Bytes | Holds |
| --- | --- | ---: | --- |
| `gSbPlaceScriptBuffer` | `0x005815C0` | `0x14000` (80 KiB) | The script of the current place, read by `sbPlaceScriptLoad` |
| `gSbBattleScriptArea` | `0x005955C0` | `0x10000` (64 KiB) | The script of the battle, read by `sbBattleScriptLoad` |
| `gSbLoadedFiles` | `0x005A55C0` | 8 | Word 0: the number of the place file in buffer 0. Word 1: the key of the battle file in buffer 1. 0 when the buffer holds nothing |
| `gSbEventHandlers` | `0x005A55C8` | `0x1C` | Seven entry positions of place script handlers, one for each kind of engine event |

`sbLoadedFileGet(i)` reads word `i` of `gSbLoadedFiles`. The two words are
the identities of the loaded script files. `sbNativeBufferGet(i)` returns the first buffer for 0, the
second for 1 and 0 for anything else. The section
[Where scripts come from](#where-scripts-come-from) explains how the buffers
are filled.

### Resetting the machine

`sbClearVmTables` puts the machine in its empty state. It clears
`sbVmStateWord`, marks all 32 thread records as free by setting their `image`
field to 0, fills the ring, the stacks, the tag bytes, the slot tables and the
queues with zero bytes, and calls `sbNativeTablesReset`, which sets both
registry counters to 0. Three functions of `src/main/sbNativeOwners.c` wrap it.

- `sbNativeOwnersReset` also clears both words of `gSbLoadedFiles` and the
  seven handler words (`sbEventHandlersClear`). It is part of
  `gameRuntimeFullReset` in `src/main/gameLoop.c`, the reset that runs when the
  game starts and after a soft reset. Both buffers count as empty after it.
- `sbNativeOwnersInit` clears the handler words and the VM tables, then
  registers the six base owners `deb`, `runtime`, `objx`, `cfmap`, `math` and
  `sound`. It runs each time a place is set up (see
  [Scripts of a place](#scripts-of-a-place)). The loaded file numbers survive,
  so the scripts in the buffers can be linked again.
- `sbNativeOwnersAddExtra` registers `deb` and `sound` once more, without any
  clearing. Only `battleTestLoop` in `src/ov02/battle_scene.c` calls it.

The battle overlay calls `sbClearVmTables` directly in two places: `battleInit`
(`src/ov02/scene_load.c`) and the end of `battleTestLoop`. Both belong to the
stand-alone battle start of a test module (see
[A battle without a place](#a-battle-without-a-place)).


## The image

An image is a file read into memory without any conversion. All offsets in its
header count from the first byte of the header, so the image can sit at any
address. Most sections start with a small table of their own, whose offsets
count from the start of that section. The header is the struct `SbImageHeader`
of `include/main/sb_vm.h`. The table gives the meaning that the
accessors in `src/main/sb_vm.c` and `src/main/sb_natives.c` show, with the name
of the field next to it.

| Offset | Type | Field in the struct | Meaning (from the code) |
| --- | --- | --- | --- |
| `+0x00` | `int` | `magic` | `0x20204253`, the bytes `"SB  "`, for a script (`SB_IMAGE_MAGIC`). `0x204C4253`, the bytes `"SBL "`, for a library (`SBL_IMAGE_MAGIC`) |
| `+0x04` | `int` | `flags` | Bit 31 (`SB_IMAGE_LINKED`, `0x80000000`) is set by the linker. The other bits are not read |
| `+0x08` | `int` | `codeTableOffset` | Offset of the **code table** |
| `+0x0C` | `int` | `globalSection` | Offset of the **global section** |
| `+0x10` | `int` | `stringTable` | Offset of the **string table**. `sbStringTableGet` returns it |
| `+0x14` | `int` | `name_table` | Offset of the **name table** |
| `+0x18` | 4 bytes | `importSection` | Offset of the **import section**. `sbImportSectionGet` returns it |
| `+0x1C` | `int` | `keyed_table` | Offset of the **keyed record table** |
| `+0x20` | pointer | `library` | Address of an attached library image. Written only by `sbLibraryLink` |
| `+0x24` | 8 bytes | `unmodeled_24` | Not read by the code |

Each offset accessor (`sbImageCodeTableGet`, `sbGlobalSection`, `sbStringTableGet`,
`sbNameTable`, `sbImportSectionGet`) returns 0 when the offset in the header is
0, so a section can be absent. The users of the results do not test for 0,
except `sbImageKeyedEntryFind`. Two functions test the magic. `sbIsSbImage`
returns 1 when the header address is not null and the magic is `"SB  "`.
`sbIsSblImage` does the same for `"SBL "`. Both letter groups end in spaces,
so the magic is always four bytes.

### The code table and the byte code

The code table is three 32-bit words.

| Word | Meaning |
| ---: | --- |
| 0 | Offset of the code stream, counted from the start of the code table |
| 1 | Code position where the first thread starts (`sbStartImage`) |
| 2 | Highest code position a thread may reach. `sbRunThread` calls `sbFatal` when the program counter of a thread is larger |

The **code stream** is a sequence of bytes. Every position in the code, such as
a program counter, a jump target or a thread entry, is a byte offset into this
stream. An instruction is one opcode byte, followed by its operand bytes.
`sbImageByteAt(thread, position)` reads one byte, and
`sbCodeReadUnsigned(thread, position, width)` reads `width` bytes as one
unsigned number with the **first byte as the most significant** one. The
operands of the code are therefore big-endian, while every table of the image
is read as native little-endian words of the PlayStation 2. The details of the
instruction format are in [The opcodes](#the-opcodes).

### The global section

The global section starts with two words: the offset of the global values
counted from the start of the section (always 8 in the files of the discs)
and the number of globals, which the code does not read. The values follow as
32-bit words.
`sbGlobalVariableGet(thread, id)` returns word `id` of these values and
`sbGlobalVariableSet(thread, id, value)` writes it in place. All threads of an
image share the globals, and because they are part of the image buffer, a
freshly loaded image starts with the values that are in the file.

The same area also holds the constant data of the script, such as message
records. `sbGlobalEntryGet(thread, id)` returns the address of global word
`id`. The send and receive instructions use it to copy whole four-word
messages to and from the globals, so a message lives in four consecutive
global words. `sbGlobalSectionWordAddress(thread, word, entry)` in
`src/main/sb_natives.c` reads the global `word + entry` as a word offset and
returns the address of the global at that offset. This is a reader for nested
tables, where a global holds the position of another table. No code in the C
source calls it.

### The string table

The string table holds the texts of the script: lines of dialogue, names of
events and movies, names of files. It starts with two words, the offset of an
index array (counted from the start of the table) and the number of strings.
The index array holds one 32-bit offset for each string, and the string data
follows directly after the last index word. `vmStringGet(thread, key)` in
`src/main/sb_natives.c` reads it.

1. If `key` is not below the number of strings, the result is 0.
2. Otherwise the result is the address
   `indexArray + count * 4 + indexArray[key]`.

A string in a script is therefore not a pointer. It is a small number that the
script passes to a native, and it becomes an address only when the native asks
for it. The script marks such numbers with the tag 2 (see
[Tags](#tags)). Natives such as `mpeg2` and `event` of
`src/main/scriptCommandNatives.c` refuse an argument whose tag is not 2. The
strings are in the image itself, so every script carries its texts, and a
script can only read strings from its own image. Besides the texts that the
natives use, the string tables of the place scripts carry Japanese debug
labels, in Shift-JIS or in EUC-JP depending on the script.

### The name table

The name table names the entry points of the script. It starts with two words,
the offset of the entries (counted from the start of the table) and the number
of entries. Each entry is the struct `SbNameEntry`, eight bytes.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `int` | `name_offset` | Offset of a NUL-terminated name, counted from the first entry |
| `+0x04` | `int` | `entryPc` | Code position of the routine with this name |

`sbNameTableFind(image, name)` returns the code position of a name, or -1.
`sbNameTableNameOf(image, position)` does the reverse and returns the name of a
code position, or null. The table has three users. The call instructions take
an index into this table instead of a code position (see
[Locals and frames](#locals-and-frames)). The push instructions `0x22` and
`0x23` push the code position of an entry, which is how a script names a thread
it wants to start or talk to. And `sbThreadEnqueueByName` sends a message to
the thread whose entry has a given name, which is how the battle code reaches
the threads `"mainLoop"` and `"think"` of a battle script (see
[Messages from the engine](#messages-from-the-engine)).

### The import section

The import section lists the natives that the script calls. It starts with two
words, the offset of the import words (counted from the start of the section)
and the number of imports. There is one 32-bit import word per native, and the
name strings follow directly after the last import word. Each import word
holds two offsets into that block of strings: the owner name in the high 16
bits and the method name in the low 16 bits. The linker replaces every import
word with a native id, as described in [Linking](#linking). From then on the
section is a table of native ids, which the call instruction reads at every
call.

`sbImportSectionGet` returns this section, and two inline helpers of the
linker cast it to `struct SbImportSection`. It is part of the image, not a
separate library.

### The keyed record table

The keyed record table is a list of variable-sized records. Each record is a
key word, a size word and then `size` bytes of data. A key of 0 ends the list.
`sbImageKeyedEntryFind(image, key)` walks the list and returns the address of
the record with the given key, or 0 when the table is absent or the key is not
in it. The only caller is `sbStartImage`, which looks up key 1 and does not use
the result. The code does not show what the records hold, but the files do:
every script image of the discs has exactly one record, with key 1, that holds
the name of its source (for example `US\7130` or `HOS_B01`), and then the
closing key 0 at the very end of the file.

### The attached library

The VM still knows a second kind of image, the library with the magic
`"SBL "`. `sbLibraryLink(image, library)` links an image, checks the magic of
the library, hangs in an endless loop when it is wrong, and stores the library
address in the `keys` field of the image. `sbLibraryEntryGet(thread, index)` in
`src/main/sb_natives.c` reads entry `index` of the attached library: the
number of entries is the word at `+0x08` of the library, the index array is at
the offset in `+0x14` and the data at the offset in `+0x18`. No code of the
game calls `sbLibraryLink` or `sbLibraryEntryGet`, and neither disc holds a
library file. Every script is linked with `sbImageLinkImports` alone and reads
its strings from its own string table.

### Layout of an image

The drawing shows the order of the sections in the order of the header fields.
The code does not fix the order in the file, because each section is found
through its own offset. All 715 script images of the discs have their
sections in this order, one right after the other, with the code table at
`0x40` (the byte layout and the statistics of the files are on
[Scripts and archives](../formats/scripts-and-archives.md)).

```
SbImageHeader ("SB  ")
+0x00 +----------------------------------+
      | magic, flags, 6 section offsets, |
      | keys, 8 unused bytes             |
      +----------------------------------+  <- header +0x08
      | code table: stream offset,       |
      |   entry position, last position  |
      | code stream: bytes               |
      |   opcode, big-endian operands    |
      +----------------------------------+  <- header +0x0C
      | values offset                    |
      | globals: 32-bit words            |
      +----------------------------------+  <- header +0x10
      | index offset, string count       |
      | int index[count]                 |
      | string data                      |
      +----------------------------------+  <- header +0x14
      | entries offset, entry count      |
      | SbNameEntry[count]               |
      |   { name_offset, entryPc }       |
      | names                            |
      +----------------------------------+  <- header +0x18
      | imports offset, import count     |
      | int imports[count]               |
      |   owner << 16 | method           |
      | owner and method names           |
      +----------------------------------+  <- header +0x1C
      | { key, size, data[size] } ...    |
      | key 0                            |
      +----------------------------------+
```

The files are described byte by byte in
[Scripts and archives](../formats/scripts-and-archives.md).


## Where scripts come from

The game keeps at most two script images in memory. Both are loaded by
functions of `src/main/sbNativeOwners.c` and both are found again by the
number of their buffer.

**The place script.** `sbPlaceScriptLoad(number, channel)` formats the number
with `"%04d"` and asks `xcKeyBuildNamedPath` (`src/main/xc_decode.c`) for the
path of key class `0x06000000`. The record of that class in `gXcKeyRecords`
gives the prefix `cf\`, adds the two letters of the language code and a
backslash (`xcLanguageFolder` formats them from `xglGetLanguageCode`), then
the number, then the suffix `.sb`. A place script is therefore the file
`cf\xx\NNNN.sb`, where `xx` is the language code and `NNNN` the place number.
The function queues a read of that file into `gSbPlaceScriptBuffer` on the given
read channel (`xglCdReadRecordPrepare`), stores the number in word 0 of
`gSbLoadedFiles` and returns 1. When the request is refused, it clears the
word and returns 0. The read itself runs in the background, as described on
[Files and resources](../architecture/files-and-resources.md).

`gameSetupSceneMemory` in `src/main/gameScene.c` calls it as
`sbPlaceScriptLoad((s16) gGameLoopRuntime.placeWord, 0)` each time a place is
set up. The low half of the field `placeWord` of the game loop block is the
number of the place to enter (the default set in `src/main/gameScene.c` is
7000).

**The battle script.** `sbBattleScriptLoad(key, channel)` fills an
`XcLoadCommand` with the key, the channel and the address of
`gSbBattleScriptArea`, and hands it to `xcLoadFile`. It stores the key in word
1 of `gSbLoadedFiles` on success and clears it on failure. The key comes
from the native `runtime.setBattleMap` (`scriptBattleMapSet` in
`src/main/slotObjectNatives.c`). That native keeps its argument as
`gGameLoopRuntime.activeHandle` and stores `(argument & 0xFFFF) | 0x06010000`
as `gGameLoopRuntime.pendingHandle`. Key class `0x06010000` belongs to the
record of `gXcKeyRecords` whose name list is `gXcBatNames`: the prefix `bat\`
(with the language folder added), then one of 68 script names such as
`batle_bg.sb`, `UMD_B01.sb` or `HAK_B13.sb`, and as last entry `batdat.bin`. A
battle script is therefore one of the files `bat\xx\NAME.sb`, chosen by its
index in that list. `gameStartPlaceMusic` in `src/main/gameScene.c` loads it
with `sbBattleScriptLoad(gGameLoopRuntime.pendingHandle, 1)` when the pending
key is not 0.

The order of these steps follows from the routines of the main loop (see
[The routine stack of the main loop](#the-routine-stack-of-the-main-loop)).
The place script is read first. Its first thread runs in the first frame
update after it was started, and a call of `setBattleMap` in that frame sets
the pending key. Two routines later, `gameStartPlaceMusic` reads the battle
script. This reading of the order is likely but depends on scripts that the
code does not show.

The two images never share code. They share the native registry, the thread
table and the 32 records, and they are told apart only by the image address
stored in each thread.

```mermaid
flowchart TD
    place["place number<br/>(gGameLoopRuntime.placeWord)"] --> fileload["sbPlaceScriptLoad(number, 0)"]
    fileload --> cf["cf\xx\NNNN.sb"]
    cf --> buf0["gSbPlaceScriptBuffer<br/>0x14000 bytes"]
    buf0 --> start0["link and start<br/>(gameStartSbImage)"]
    start0 --> run0["first frame of the place script"]
    run0 -- "runtime.setBattleMap(n)" --> pending["pendingHandle =<br/>0x06010000 | n"]
    pending --> blockload["sbBattleScriptLoad(pendingHandle, 1)<br/>(gameStartPlaceMusic)"]
    blockload --> bat["bat\xx\NAME.sb"]
    bat --> buf1["gSbBattleScriptArea<br/>0x10000 bytes"]
    buf1 --> start1["linked and started<br/>when a battle begins"]
```

## Linking

A script image must be linked before it can run. Linking resolves every import
word of the image to a native id. Unlike the code of a call, which stays as it
is in the file, the import words are overwritten in place.

`sbImageLinkImports(image, library)` does the work. Its second parameter is
not read, and every caller passes the image alone.

1. If the image fails `sbIsSbImage`, the function never returns. It enters an
   endless loop.
2. If `SB_IMAGE_LINKED` is already set in `flags` (the test is `flags < 0`), it
   returns 1 at once. An image is linked only one time.
3. It sets `SB_IMAGE_LINKED`.
4. For each import word it splits the two name offsets, calls
   `sbFindNative(ownerName, methodName)` and stores the result back into the
   import word. The result is the **native id**.
5. If a native is not found, the result depends on bit 0 of the VM state word
   (`sbStateWordGet`). With the bit set, the id becomes -1 and linking goes on.
   Without it, the function returns 0.
6. After the last import it returns 1.

`sbVmStateBitsSet` and `sbVmStateBitsClear` change the state word and
`sbStateWordGet` reads it. No code in the game calls the two setters, and
`sbClearVmTables` clears the word, so in this build a missing native always
makes the link fail. The callers react in three ways.
`battleStepSceneScript` (`src/ov02/scene_load.c`) loops forever.
`roboScriptStart` (`src/ov02/robo_script.c`) reports an assert with the text
`"bSuccess"` and the file name `"robo_script.euc.c"`. `gameStartSbImage` and
`gameStartSbImageClearColor` (`src/main/gameScene.c`) ignore the result.

The linker does not walk the code. The call instruction keeps the index of the
import in its operand and looks the id up in the import words at every call
(see [The call](#the-call)). A native id that is -1 is not checked at the
call.

`sbLibraryLink(image, library)` is the variant that also attaches a library
image (see [The attached library](#the-attached-library)). It has no caller.

```mermaid
flowchart TD
    start(["sbImageLinkImports(image)"]) --> magic{"sbIsSbImage(image)?"}
    magic -- no --> hang["endless loop"]
    magic -- yes --> linked{"flags < 0<br/>(SB_IMAGE_LINKED)?"}
    linked -- yes --> ok(["return 1"])
    linked -- no --> setflag["flags |= SB_IMAGE_LINKED"]
    setflag --> each["for each import word:<br/>owner = word >> 16<br/>method = word & 0xFFFF"]
    each --> find["sbFindNative(names + owner,<br/>names + method)"]
    find --> found{"id >= 0?"}
    found -- yes --> store["import word = id"]
    found -- no --> allow{"bit 0 of sbVmStateWord?"}
    allow -- no --> fail(["return 0"])
    allow -- yes --> minus["import word = -1"]
    store --> more{"more imports?"}
    minus --> more
    more -- yes --> each
    more -- no --> ok
```

The native id is `(owner index << 16) + method index`. Both indices are
positions in the registry at the moment of linking, so a linked image is only
valid as long as the registry holds the same owners in the same order. The
link flag stays set in the image buffer until the file is read again, so an
image that stays in memory keeps its ids even when the registry is rebuilt.
The section [Scripts of a place](#scripts-of-a-place) shows why this is safe in
practice.

The flag is set before the imports are resolved. If a link fails on a missing
native, a second call for the same image returns 1 without doing anything, and
the import words after the failing one keep their name offsets. The callers in
`src/main/gameScene.c` ignore the first result and start the image anyway.


## Natives

A native is a C function with a name that scripts can use. Scripts do not
know C symbols. They know an **owner**, which is a module name such as `cam`,
`talk` or `enepc`, and a **method** name inside that owner, such as `EvtEnd`.
The import word of a script names both.

### The registry

A table of natives is an array of 12-byte records that ends with a record
whose name is null. `include/main/sb_vm.h` gives the record as
`SbNativeMethod`, and several native files declare their own struct of the
same size (`RuntimeNativeMethod`, `NativeMethod`, `EffcamNative`,
`TalkNativeRow`, `SoundNativeRecord`).

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `const char *` | `name` | Method name as scripts write it. Null ends the table |
| `+0x04` | function pointer | `func` | The C function. It is called with the running thread and the address of a status word |
| `+0x08` | `int` | `unmodeled_08` | The smallest number of arguments the method accepts. The call instruction compares the argument count with it |

The third word is written as a small number in every table, for example
`{ "message", scriptEventHandlerSet, 2 }` in `src/main/sbRuntimeNatives.c` or
`{ gSbMethodNameWipe, vmFadeWipe, { 2, 0, 0, 0 } }` in
`src/main/sb_natives.c`. Its use as a minimum follows from
`sbOpCallNative`.

`sbNativeOwnerAdd(name, methods)` in `src/main/sb_vm.c` registers such a table
under an owner name.

1. It refuses and returns 0 when `sbNativeOwnerCount` has reached 128.
2. It writes the name into the next `SbNativeOwner` record and points the
   record's `methods` field at the next free entry of `sbNativeMethodTable`.
3. It copies the method records one by one to the end of that shared table. If
   the table reaches 1024 methods during the copy, it returns 0 and the owner
   is not counted.
4. It stores the number of copied methods in the record's `count` field,
   counts the owner and returns 1.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `const char *` | `name` | Owner name |
| `+0x04` | `SbNativeMethod *` | `methods` | First method of the owner in `sbNativeMethodTable` |
| `+0x08` | `int` | `count` | Number of methods |

The registry never removes a single owner. `sbNativeTablesReset` (through
`sbClearVmTables`) empties it completely, and the engine then registers
everything again.

`sbFindNative(ownerName, methodName)` is the lookup. It compares the owner
name with `strcmp` against each registered owner in order, and inside a
matching owner compares the method name against each method. It returns
`(owner << 16) + method`, or -1. When two owners have the same name, the search
continues into the second one if the method is not in the first.

### Who registers what

The registry is rebuilt each time a place is set up, by
`gameSetupSceneNatives` in `src/main/gameScene.c`. It first calls
`sbNativeOwnersInit`, which clears the VM and adds the six base owners, then
nine more registration functions. The last two of them are called by address
(`func_A8E148` and `func_AB3218` in the source). They are `batNativesRegister` and
`sbRegisterNativeOwner` of the battle overlay OV02, at those addresses in
`config/symbols/ov02.txt`. The order gives every owner a fixed id.

| Id | Owner | Registered by | File of the table | Reached from |
| ---: | --- | --- | --- | --- |
| 0 | `deb` | `sbNativeOwnersInit` | `src/main/find_native_method.c` | `gameSetupSceneNatives` |
| 1 | `runtime` | `sbNativeOwnersInit` | `src/main/sbRuntimeNatives.c` | same |
| 2 | `objx` | `sbNativeOwnersInit` | `src/main/find_native_method.c` | same |
| 3 | `cfmap` | `sbNativeOwnersInit` | `src/main/find_native_method.c` | same |
| 4 | `math` | `sbNativeOwnersInit` | `src/main/find_native_method.c` | same |
| 5 | `sound` | `sbNativeOwnersInit` | `src/main/sbSoundNatives.c` | same |
| 6 | `inv` | `cameraNativesRegister` (`src/main/cameraModule.c`) | `src/main/segmentSpline.c` | `cameraInitModule` |
| 7 | `cam` | `cameraRegisterNativeOwner` | `src/main/cameraScriptNatives.c` | `cameraInit` (`src/main/game_camera.c`) |
| 8 | `effcam` | `cameraRegisterEffcamNatives` | `src/main/cameraView.c` | `cameraInit` |
| 9 | `bcam` | `cameraRegisterBcamNatives` | `src/main/bcam.c` | `cameraInit` |
| 10 | `extalk` | `messageNativesRegister` | `src/main/messageRuntime.c` | `messageSystemInit` (`src/main/messageControl.c`) |
| 11 | `talk` | `messageNativesRegister` | `src/main/messageRuntime.c` | `messageSystemInit` |
| 12 | `id` | `sbRegisterIdNatives` | `src/main/idModule.c` | `gameSetupSceneNatives` |
| 13 | `enepc` | `enepcRegisterNatives` | `src/main/enepcNatives.c` | same |
| 14 | `mm` | `addDefaultNativeOwner` | `src/main/partyNatives.c` | same |
| 15 | `seg` | `scriptRegisterNatives` | `src/main/segmentFile.c` | same |
| 16 | `database` | `scriptRegisterNatives` | `src/main/segmentFile.c` | same |
| 17 | `modelviewer` | `scriptRegisterNatives` | `src/main/segmentFile.c` | same |
| 18 | `fade` | `sbNativeOwnersRegister` | `src/main/sb_natives.c` | same |
| 19 | `filter` | `sbNativeOwnersRegister` | `src/main/sb_natives.c` | same |
| 20 | `bat` | `batNativesInit` through `batNativesRegister` | `src/ov02/formation_records.c` | same, by address |
| 21 | `robo` | `sbRegisterNativeOwner` | `src/ov02/robo_think.c` | same, by address |

That makes 22 owners with the ids 0 to 21, far below the limit of 128. The
owner names sit in several places. `"inv"` is the array `gInvNativeOwnerText`
of `src/main/balloonCompositor.c`, `"id"` is `gIdModuleName` of
`src/main/undulate.c`, `"talk"` is the first word of `gTalkOwnerBlock` in
`src/main/messageRuntime.c`, and `"bat"` is `gBatModuleName` of
`src/ov02/formation_records.c`. The table of `bat` is `gBatNativeTable`, which
holds the natives of the battle scripts and not only music. The names of the
tables in `src/main/segmentFile.c` are shifted against their owners: the owner
`seg` gets `segmentFileNativeTable`, `database` gets `databaseNativeTable` and
`modelviewer` gets `modelViewerNativeTable`.

Because the place set-up registers the battle owners as well, both scripts of
a place, the place script and the battle script, link against the same
registry. The battle does not change the registry, so the ids patched into the
place script stay valid while a battle runs and after it.

A few other calls of `sbNativeOwnerAdd` exist outside this path.
`messageSystemBegin` (`src/main/messageControl.c`) calls `messageSystemInit` again, which adds a
second `extalk` and a second `talk` at the end of the registry. Its caller is
the minigame of OV04 (`src/ov04/minigame_main.c`). The lookup finds the first
pair, so the duplicates change nothing for scripts. The battle test paths
register their own sets, as described in
[A battle without a place](#a-battle-without-a-place). What each native does
is listed on [Native functions](natives.md).

### Arguments

A script passes arguments on its stack, **one word per argument**, from the
first to the last. After the last argument it pushes one more word, the
**argument count**. The call instruction follows. Every stack word has a tag
byte beside it (see [Tags](#tags)), so each argument also has a tag. When the
native runs, the stack of the thread ends like this, for a call with `n`
arguments:

```
stack index      stack word             tag byte
sp - 1           argument count n       (tag of the count)
sp - 2           argument n             tag of argument n
sp - 3           argument n-1           tag of argument n-1
...
sp - 1 - n       argument 1             tag of argument 1
```

The argument readers in `src/main/sb_natives.c` hide this layout. Arguments
are numbered from 1.

| Function | Result |
| --- | --- |
| `VM_PLUGIN_CNT_GET(thread)` | The argument count, `stack[sp - 1]` |
| `vmArgGet(thread, k)` | The word of argument `k`, `stack[sp - 2 - (n - k)]` |
| `vmArgFloatGet(thread, k)` | The word of argument `k` converted to a float and multiplied by `0.01f` |
| `vmArgTagGet(thread, k)` | The tag byte of argument `k`, sign-extended |
| `vmArgTagIsZero(thread, k)` | 1 when the tag of argument `k` is 0, and also 1 when `k` is larger than the count |
| `vmArgGetOrDefault(thread, k, d)` | The word of argument `k`, or `d` when `vmArgTagIsZero` says 1 |
| `vmArgFloatGetOrDefault(thread, k, d)` | The scaled float of argument `k`, or `d` when `vmArgTagIsZero` says 1 |

`vmArgGet` and `vmArgTagGet` call `sbFatal` when `k` is 0 or larger than the
count. `vmArgTagIsZero` calls `sbFatal` only for `k` equal to 0. For an index
past the count it answers 1, which lets a native ask about an optional
argument without checking the count first. The two "or default" readers build
on that.

The VM has no floating-point type. A script that passes a fraction writes it
in hundredths, and `vmArgFloatGet` turns `150` into `1.5f`. The natives of the
sound (`src/main/sbSoundNatives.c`) and of the battle fog
(`src/ov02/battleFogLight.c`) use it.

### Tags

Every stack word has a tag byte in the thread's row of `sbThreadTagBytes`.
`sbStackPush(thread, value, tag)` writes the tag and the word together, at the
same index. The tag is not kept in variables: a store instruction keeps only
the word, and each load instruction gives the loaded word the tag that is part
of its opcode. The tag thus records what kind of value the tool that built the scripts
meant, and it reaches natives through `vmArgTagGet` and `vmArgTagIsZero`.

| Tag | Pushed by | Meaning |
| ---: | --- | --- |
| 0 | Opcode `0x24` (`sbOpPushNull`) | An empty value. Natives treat an argument with tag 0 as left out and use a default |
| 1 | Constants, arithmetic, comparisons, the native result (`0x4B`), loads with tag 1, every load by computed local index (`0x54` to `0x58`) | A plain number |
| 2 | Opcodes `0x25` and `0x26` (`sbOpPushString`), loads with tag 2 | A string: an index into the string table. Natives test `(tag & 0xFF) == 2` before they call `vmStringGet` |
| 3 | Opcodes `0x27` and `0x28` (`sbOpPushUntypedOperand`), loads with tag 3 | Not tested by any native, and no script of the discs uses these opcodes: the scripts index their globals with plain tag 1 numbers |
| 4 | Opcodes `0x22` and `0x23` (`sbOpPushNameEntryPc`), loads with tag 4 | The code position of a named entry: a routine or a thread |
| 5 | Loads with tag 5 only | Not shown by the code. In the scripts of the discs a tag 5 load comes only right before a send or a receive instruction, one for one, so it is the index of the message buffer in the globals |

Natives use the tags in two ways. Most only ask whether an argument is empty.
`slotCreateBySelector` in `src/main/find_native_method.c` and the natives
`event` and `mpeg2` of `src/main/scriptCommandNatives.c` also ask for tag 2,
so that one argument can be either a number or a string. The natives of
`src/main/enepcNatives.c` and `src/main/idModule.c` test `vmArgTagGet(...) != 0`
to see which optional arguments were given.

### The call

Opcodes `0x49` and `0x4A` call a native. Their handler `sbOpCallNative` works
in six steps.

1. It reads the operand, two bytes for `0x49` and one byte for `0x4A`. The
   operand is the index of an import of the image.
2. It reads the native id from the import words of the image (the section at
   `+0x18` of the header), which the linker filled.
3. It compares the argument count on top of the stack with the minimum of the
   method record, `sbNativeOwners[id >> 16].methods[id & 0xFFFF]`. When the
   count is lower, it requests the error jump 2 (`sbSlotJumpRequest`). The
   call still takes place.
4. It clears a local status word and calls the method's function with the
   thread and the address of the status word.
5. When the native set the status to 1, the handler returns 1 without touching
   the stack or the program counter. The thread stops for this frame, and the
   same call runs again in the next frame with the same arguments.
6. Otherwise it stores the return value of the native in the thread's result
   word (`+0x0C` of the record), removes `count + 1` words (all arguments and
   the count), moves the program counter past the instruction and returns 0.

The call does not push the result. A script that needs it follows the call
with opcode `0x4B` (`sbOpPushNativeResult`), which pushes the result word with
tag 1. A call whose result is not used leaves the stack clean. Most natives
return 1 for success.

The status word is the only waiting mechanism for natives. A native that waits
for something checks a condition and sets the status while the condition is
not met yet. In `src/main/messageRuntime.c`, the method `EvtEnd` of `talk`
(`sbNativeEventEnd`) sets it while `eventMessagesEnd` returns 0, and `SelResult`
(`sbNativeSelectResult`) while `selectBoxChoicePoll` returns 0. In
`src/ov02/robo_script.c`, `roboScriptNativeFaceCutInsWait` sets it while a face cut-in is still
in use and `roboScriptNativeEventEndWait` while the after-action phases of the battle flow are not done. The
script calls the native once, and the call takes as many frames as it needs.
The status parameter of several of these functions is named `done` or
`doneFlag` in the source, although 1 means "not done yet".

```mermaid
sequenceDiagram
    participant S as Script thread
    participant V as sbOpCallNative
    participant N as Native (C)
    S->>V: push argument words, push count<br/>opcode 0x49 or 0x4A, import index
    V->>V: id = imports[index]
    V->>V: count < minimum? request error jump 2
    V->>N: func(thread, address of status)
    N->>N: vmArgGet(thread, 1) ...
    alt still busy
        N-->>V: status = 1
        V-->>S: return 1, pc and stack unchanged
        Note over S,V: the thread stops for this frame<br/>and repeats the call next frame
    else finished
        N-->>V: return value
        V->>V: result word = value<br/>sp -= count + 1, pc += length
        V-->>S: return 0, next instruction
    end
    S->>S: optional opcode 0x4B:<br/>push result word (tag 1)
```

### Checking the argument count

The VM checks only the minimum. Natives that need an exact count or a range
check it themselves. The common pattern is: if `VM_PLUGIN_CNT_GET(thread)` is
outside the expected range, call `sbSlotJumpRequest(thread, 2)` and return 0.
`scriptEventHandlerSet` (the method `message` of `runtime`) wants exactly two
arguments, and `scriptEventPlay` (the method `event`) at most one.
Both paths raise the same error jump, which the VM handles before the next
instruction. In this build that error stops the game, as
[Jump slots and errors](#jump-slots-and-errors) explains.


## Threads

A thread is one `SbThread` record of `gSbThreadTable`, `0x48` bytes.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `int` | `pc` | Program counter, a byte position in the code stream of the image |
| `+0x04` | `int` | `sp` | Number of stack words in use |
| `+0x08` | `int` | `frame` | Stack index of local 0 of the current routine. 3 at start |
| `+0x0C` | `int` | `unmodeled_0C` | The result word: the return value of the last native call that finished. Opcode `0x4B` pushes it |
| `+0x10` | `int` | `jumpKey` | Key of a pending error jump, 0 for none |
| `+0x14` | `int` | `jumpPosition` | Program counter at the moment the jump was requested |
| `+0x18` | `SbImageHeader *` | `image` | The image the thread runs. 0 marks a free record |
| `+0x1C` | `int` | `entryPc` | The code position the thread started at. Together with `image` it names the thread |
| `+0x20` | `int *` | `stack` | The thread's stack, 128 words of `sbStacks` |
| `+0x24` | `unsigned char *` | `tags` | The thread's 128 tag bytes in `sbThreadTagBytes` |
| `+0x28` | `int` | `stackLimit` | `SB_STACK_WORDS`, `0x80` |
| `+0x2C` | `SbSlot *` | `slots` | The thread's eight jump slots |
| `+0x30` | `SbQueue *` | `queue` | The thread's message queue |
| `+0x34` | `int` | `status` | 1 while an instruction is waiting, 0 otherwise. Bit 31 (`0x80000000`) marks a suspended thread |
| `+0x38` | `int[4]` | `wait` | `wait[0]` is the frame counter of opcode `0x5B`. The other three words are cleared and not used |

The suspended bit and the link flag of an image are the same constant in the
source, `SB_IMAGE_LINKED`. The comment above its definition already calls it
"the suspended bit of a thread's status word". It is used for both.

### Identity

A thread has no number and no handle. It is named by the pair of its image and
the code position it started at, which the source keeps in `entryPc`.
`sbFindThread(key, entryPc)` searches the table from record 0 and returns the
first record with that pair, or null. All thread services are built on it:
`sbThreadRelease`, `sbThreadSuspend`, `sbThreadResume`, `sbThreadEnqueue` and
`sbThreadDequeue`.

This makes the entry position the name of a thread inside a script. A script
that wants to talk to a handler pushes the code position of that handler with
opcode `0x22` or `0x23`, which read it from the name table. The engine does the
same from C in two ways: it keeps code positions that the script handed over
earlier (see [Messages from the engine](#messages-from-the-engine)), or it
looks a name up in the name table of the image (`sbThreadEnqueueByName`). Two
threads started at the same entry cannot be told apart, and the services
always reach the one in the lower record.

### Starting and ending

`sbThreadStart(image, entryPc)` takes the first free record of
`gSbThreadTable`.

1. It stores the record's address in the first empty word of `sbThreadRing`.
   When the ring has no empty word, the record is not stored there.
2. It clears the four wait words.
3. It sets `pc` and `entryPc` to the entry, `frame` to 3, `sp` to 0, the image,
   and clears the pending jump.
4. It attaches the stack, the tag bytes, the slot table and the queue of that
   record number and sets `stackLimit` to `0x80`.
5. It clears the slot table, resets the queue with `sbQueueReset` and sets
   `status` to 0.

It returns 1, or 0 when all 32 records are in use. It does not check whether
a thread with the same image and entry already runs.

`sbStartImage(image)` starts the first thread of a script. It checks the magic
with `sbIsSbImage`, hangs in an endless loop if the check fails, and calls
`sbThreadStart(image, sbImageCodeTableGet(image)[1])`, where word 1 of the code
table is the entry word. It then looks up record 1 of the keyed record table and drops
the result. Every other thread is started by the script itself with opcode
`0x4C`.

A thread ends when its record is released. `sbThreadRelease(key, entryPc)`
sets the `image` field to 0 and returns 1, or returns 0 when there is no such
thread. `sbThreadsRelease(key)` releases every thread of one image. A script
releases a thread with opcode `0x4D`. The ring keeps its pointer to a released
record until the next rebuild (see [Once per frame](#once-per-frame)).

`sbThreadSuspend` and `sbThreadResume` set and clear the suspended bit in the
status of one thread, and `sbThreadsSuspend(key)` and `sbThreadsResume(key)`
do it for every thread of an image. A suspended thread keeps all its state. It
is not run. The game suspends the place script while a battle runs (see
[A battle from a place](#a-battle-from-a-place)). `sbThreadTableGet` returns
the address of the table and has no caller.

```mermaid
stateDiagram-v2
    [*] --> Free
    Free --> Running: sbThreadStart, from sbStartImage or opcode 0x4C
    Running --> Waiting: a native call or opcode 0x5B returns 1
    Waiting --> Running: same instruction succeeds in a later frame
    Running --> Yielded: opcode 0x5A
    Yielded --> Running: next frame
    Running --> Rewound: opcode 0x59, or 0x4C or 0x4D failing
    Rewound --> Running: next frame, from the entry
    Running --> Suspended: sbThreadsSuspend
    Waiting --> Suspended: sbThreadsSuspend
    Suspended --> Running: sbThreadsResume
    Running --> Free: opcode 0x4D or sbThreadsRelease
    Suspended --> Free: sbThreadsRelease
```

## Running

### Once per frame

`sbRunThreads` is the only entry point for running scripts. It first calls
`sbThreadRingRebuild`, which clears `sbThreadRing` and fills it with the
addresses of all records that have an image, in table order. Then it walks the
32 words of the ring and calls `sbRunThread` for every word that is not null,
whose record has an image and whose suspended bit is clear. It does not look at
which image a thread belongs to, so every thread in the table runs, the place
script and the battle script alike, unless it is suspended.

Three loops call `sbRunThreads` once per frame.

| Caller | File | When |
| --- | --- | --- |
| `gameLoopSceneUpdate` | `src/main/gameLoop.c` | Each frame of a place, while `LOOP_FLAG_RUN_SCRIPTS` (`0x10`) is set in the loop flags. It runs after the view set-up and before the map flags, the slot callbacks, the objects, the actors, the camera and the effects |
| `battleSceneLoop` | `src/ov02/battleMapRecord.c` | Each frame of a normal battle, as the first update of the frame |
| `roboScriptRunThreads` | `src/ov02/robo_script.c` | Each frame of an E.S. battle, from `roboBattleFlowStep` in `src/ov02/robo_state.c`, and once right after the E.S. battle script is started |

The threads are cooperative. `sbRunThread` keeps executing instructions of one
thread until an instruction asks to stop, and only then does `sbRunThreads` go
to the next ring word. There is no time slice and no instruction limit. A
script that loops without a wait, a yield or an end stops the whole game.

A thread started during the walk is put into the first empty ring word, which
lies after all threads that were active at the start of the frame. It
therefore runs for the first time in the same frame, after the others. A ring
word whose record was released during the walk is skipped, because the record
no longer has an image. When a released record is taken again by a new thread
in the same frame, the old ring word and the new one point to the same record,
and the new thread can run twice in that frame if the old word has not been
passed yet.

### One thread

`sbRunThread(thread)` reads the highest valid code position from word 2 of the
code table. Then it repeats three steps:

1. If the program counter is larger than that position, call `sbFatal`.
2. Call `sbSlotJump`, which performs a pending error jump if there is one.
3. Call `sbRunOpcode`. Continue while it returns 0.

`sbRunOpcode(thread)` executes one instruction. It reads the opcode byte at
`pc` with `sbImageByteAt`. An opcode of 99 (`SB_OPCODE_COUNT`, `0x63`) or more
is fatal. Otherwise it remembers `pc`, calls `sbOpHandlers[opcode](thread,
opcode)` and acts on the result of the handler.

| Handler result | Effect in `sbRunOpcode` | Effect in `sbRunThread` |
| ---: | --- | --- |
| 0 | `status = 0` | Next instruction |
| 1 | `status = 1`, `pc` is set back to the start of the instruction | The thread stops for this frame and repeats the instruction next frame |
| 2 | `status = 0`, `pc = entryPc` | The thread stops for this frame and starts again from its entry next frame |
| 3 | `status = 0`, `pc` stays where the handler put it | The thread stops for this frame and goes on behind the instruction next frame |

Result 1 is the wait. The handler may have moved `pc`, but `sbRunOpcode`
restores it, so the instruction is retried. The `status` field is what lets
the retried instruction know that this is not its first run: opcode `0x5B`
uses it.

Result 2 comes from opcode `0x59`, from opcode `0x4D` when a thread released
itself or named a thread that does not exist, and from opcode `0x4C` when no
free record was left. The rewind to the entry does not release the thread and
does not reset its stack. A thread that reaches `0x59` runs its body again in
the next frame. This fits the way the engine talks to scripts: a handler
thread can check its message queue, act on a message if there is one, and
end, once per frame. The scripts themselves are not part of the code, so this
use is a likely reading of the mechanism.

Result 3 comes from opcode `0x5A`, the plain yield.

```mermaid
flowchart TD
    all(["sbRunThreads, once per frame"]) --> rebuild["sbThreadRingRebuild:<br/>active records in table order"]
    rebuild --> next{"next ring word 0..31"}
    next -- "null, free or suspended" --> next
    next -- "active" --> bound{"pc > last position?"}
    bound -- yes --> fatal["sbFatal: endless loop"]
    bound -- no --> jump["sbSlotJump:<br/>pending error jump"]
    jump --> fetch["sbRunOpcode: opcode = code[pc]"]
    fetch --> range{"opcode < 99?"}
    range -- no --> fatal
    range -- yes --> handler["sbOpHandlers[opcode](thread, opcode)"]
    handler --> result{"result"}
    result -- "0" --> bound
    result -- "1: wait" --> r1["status = 1<br/>pc back to the instruction"]
    result -- "2: end" --> r2["pc = entryPc"]
    result -- "3: yield" --> r3["pc stays advanced"]
    r1 --> next
    r2 --> next
    r3 --> next
    next -- "ring done" --> done(["return to the frame loop"])
```


## The stack, locals and globals

### The stack

Each thread has 128 words of stack and 128 tag bytes. `sp` counts the words in
use, so the top of the stack is `stack[sp - 1]`. `sbStackPush(thread, value,
tag)` calls `sbFatal` when `sp` has reached `stackLimit`, then stores the tag
in `tags[sp]`, stores the value in `stack[sp]` and increments `sp`.
`sbStackPop` calls `sbFatal` when `sp` is 0 or less, then decrements `sp` and
returns the word. The tag of a popped word is not returned. All values are
32-bit integers.

The stack holds three things at once: the operands of the current expression,
the local variables of every active routine, and the frame headers that link
those routines.

### Locals and frames

The locals of the current routine are the stack words from index `frame`
upward. `sbLocalVariableGet(thread, i)` reads `stack[frame + i]` and
`sbLocalVariableSet` writes it. Negative indices reach the frame header, which
lies directly below the locals.

A call between routines of a script takes three steps.

**Opcode `0x44`, enter frame.** It pushes three words with tag 1: 0, the
current `frame` value, and 0. Then it writes the new `sp` into local -1 of the
*current* frame, that is `stack[frame - 1]`. This word now holds the stack
index where the locals of the callee will start. The three pushed words are
the header of the new frame.

**Argument pushes.** The caller then pushes the arguments of the call. They
land directly above the header, which is where the callee's locals start. The
arguments are therefore the first locals of the callee.

**Opcode `0x45` or `0x46`, call.** The handler `sbOpCallNamed` loads `frame`
from local -1 of the current frame, which switches to the new frame. It stores
the position of the next instruction (`pc + width + 1`, where `width` is 2 for
`0x45` and 1 for `0x46`) into local -3 of the new frame, the return slot. Then
it reads its operand, an index into the name table of the image, and jumps to
the code position of that entry. A script therefore calls a routine through
its name entry, not through a code position written in the instruction.

The header of a frame with base `F` looks like this:

```
stack[F - 3]   return slot: position after the call instruction
stack[F - 2]   saved frame of the caller
stack[F - 1]   frame base of the next callee (written by opcode 0x44 in this routine)
stack[F + 0]   local 0 (first argument)
stack[F + 1]   local 1
...
```

**Opcode `0x47`, return.** It calls `sbFatal` when the stack is empty. It sets
`sp` to `frame`, which drops all locals and operands of the callee. It pops
three words: the first is discarded, the second becomes `frame`, the third
becomes `pc`. The caller goes on at the instruction behind the call.

**Opcode `0x48`, return a value.** It first reads a tag byte and pops the
return value, then calls `sbFatal` when the stack is now empty, then does the
same as `0x47`, then pushes the value with the tag it read. The caller finds
the value on top of its own stack. The tag byte it reads is `tags[sp]`, taken
before the pop, which is the position just above the top word. The tag that
comes back is therefore whatever was last stored in that position, not the tag
of the returned word.

A new thread starts with `sp` 0 and `frame` 3. The value 3 is the size of one
header. When the entry code of a thread runs its first opcode `0x44`, the
three header words go to `stack[0]`, `stack[1]` and `stack[2]`, and the new
frame base written to `stack[frame - 1]` is 3 again. The first call of a
thread therefore builds a regular frame at the bottom of the stack. Locals
that are not arguments have no instruction that reserves them. A likely
reading is that the tool that built the scripts pushes a value for each of them at the
start of a routine, because a local above `sp` would be overwritten by the
next push.

```mermaid
sequenceDiagram
    participant C as Caller (frame F)
    participant St as Stack
    participant Cal as Callee (frame G)
    C->>St: 0x44: push 0, push F, push 0 (tag 1)
    C->>St: stack[F-1] = sp (this is G)
    C->>St: push arguments (locals 0.. of the callee)
    C->>St: 0x45 / 0x46 name index:<br/>frame = stack[F-1] = G<br/>stack[G-3] = next pc<br/>pc = names[index].entryPc
    St->>Cal: runs with locals at stack[G+i]
    Cal->>St: 0x48: pop return value<br/>sp = G, pop, frame = pop (F), pc = pop
    St->>C: push return value, continue after the call
```

### Globals

`sbGlobalVariableGet(thread, id)` and `sbGlobalVariableSet(thread, id, value)`
read and write global word `id` of the thread's image, described in
[The global section](#the-global-section). All threads of an image share
them, and the place script and the battle script each have their own.

The instructions for variables come in families. Some take the variable index
as an operand of one or two bytes. Others pop it from the stack, which allows
indexed access: the script computes an index and then loads or stores through
it, which is how arrays work in this machine. Each load family has five
opcodes, one for each tag from 1 to 5, so a load also says what kind of value
it produces.

The store instructions take the index from the stack. They pop the index first
and the value second, so the script pushes the value and then the index. The
two "keep" forms pop both words and then raise `sp` by one again. The value
word is still in that stack position, so it becomes the top of the stack
again. This is the form for an assignment used as an expression.


## The opcodes

### Instruction format

An instruction is an opcode byte followed by zero to four operand bytes, or
more for the switch. The length of each instruction is fixed by its opcode and
comes from `sbOpLength(opcode, count)`: for opcode `0x62`, the switch, it is
`count * 8 + 6`, and for every other opcode it is the entry of the table
`sbOpLengthTable`. The table has 104 entries. The entries for `0x62` and for
the five numbers after the last opcode are 0. Most handlers move the program
counter forward by this length when they are done.

Operands are read with `sbCodeReadUnsigned`, which joins the bytes with the
first byte as the most significant one. An operand of one or two bytes is an
index or a small number, an operand of four bytes is a full 32-bit number. Two push
instructions sign-extend their operand (`0x14` and `0x15`), the 32-bit push
(`0x13`) takes its four bytes as they are, and all other operands are taken as
unsigned. Many instructions exist in a long
form with a 2-byte operand and a short form with a 1-byte operand, so that the
common small indices take only two bytes.

Jumps are relative. The jump instructions and the switch add a signed
displacement to the position of their own opcode byte.

### Instruction set

The table lists all 99 opcodes with their handler in `sbOpHandlers`, their
length in bytes from `sbOpLengthTable`, and their effect on the stack. In the
stack column the top of the stack is on the right. Where a row covers a range
of opcodes, the handler tells the members apart by the opcode it receives.

| Opcode | Bytes | Handler | Operand | Stack | Meaning |
| --- | ---: | --- | --- | --- | --- |
| `0x00` | 1 | `sbOpSkipInstruction` | | no change | No operation |
| `0x01` | 1 | `sbOpNegate` | | `v → -v` | Negate (tag 1) |
| `0x02` to `0x12` | 1 | `sbOpBinary` | | `a b → r` | Arithmetic, comparison or logic, chosen by the opcode. See the operator table |
| `0x13` | 5 | `sbOpPushSmallConstant` | 32-bit value | `→ imm` | Push a full word (tag 1) |
| `0x14` | 2 | `sbOpPushSmallConstant` | signed byte | `→ imm` | Push a sign-extended byte (tag 1) |
| `0x15` | 3 | `sbOpPushSmallConstant` | signed 16-bit | `→ imm` | Push a sign-extended half word (tag 1) |
| `0x16` | 1 | `sbOpPushSmallConstant` | | `→ -1` | Push -1 (tag 1) |
| `0x17` to `0x1F` | 1 | `sbOpPushSmallConstant` | | `→ k` | Push `opcode - 0x17`, the numbers 0 to 8 (tag 1) |
| `0x20` | 3 | `sbOpPushImmediate` | unsigned 16-bit | `→ imm` | Push a number (tag 1) |
| `0x21` | 2 | `sbOpPushImmediate` | unsigned byte | `→ imm` | Push a number (tag 1) |
| `0x22` | 3 | `sbOpPushNameEntryPc` | name index, 16-bit | `→ entry` | Push the code position of a name table entry (tag 4) |
| `0x23` | 2 | `sbOpPushNameEntryPc` | name index, byte | `→ entry` | Same with a short index |
| `0x24` | 1 | `sbOpPushNull` | | `→ 0` | Push an empty value (tag 0) |
| `0x25` | 3 | `sbOpPushString` | string index, 16-bit | `→ s` | Push a string index (tag 2) |
| `0x26` | 2 | `sbOpPushString` | string index, byte | `→ s` | Same with a short index |
| `0x27` | 3 | `sbOpPushUntypedOperand` | unsigned 16-bit | `→ imm` | Push a number with tag 3 |
| `0x28` | 2 | `sbOpPushUntypedOperand` | unsigned byte | `→ imm` | Same with a short operand |
| `0x29` to `0x2D` | 3 | `sbOpPushGlobalVariable` | global id, 16-bit | `→ v` | Push a global, with tag 1 to 5 by opcode |
| `0x2E` to `0x32` | 2 | `sbOpPushGlobalVariable` | global id, byte | `→ v` | Same with a short id |
| `0x33` to `0x37` | 3 | `sbOpPushLocalVariable` | local id, 16-bit | `→ v` | Push a local, with tag 1 to 5 by opcode |
| `0x38` to `0x3C` | 2 | `sbOpPushLocalVariable` | local id, byte | `→ v` | Same with a short id |
| `0x3D` | 1 | `sbOpAssignGlobal` | | `v i →` | Global `i` = `v` |
| `0x3E` | 1 | `sbOpAssignLocal` | | `v i →` | Local `i` = `v` |
| `0x3F` | 1 | `sbOpStoreGlobalKeep` | | `v i → v` | Global `i` = `v`, the value stays on the stack |
| `0x40` | 1 | `sbOpStoreLocalKeep` | | `v i → v` | Local `i` = `v`, the value stays on the stack |
| `0x41` | 3 | `sbOpJump` | signed 16-bit displacement | no change | `pc += d` |
| `0x42` | 3 | `sbOpBranchIfZero` | signed 16-bit displacement | `v →` | `pc += d` when `v` is 0, otherwise go on |
| `0x43` | 3 | `sbOpBranchIfNotZero` | signed 16-bit displacement | `v →` | `pc += d` when `v` is not 0, otherwise go on |
| `0x44` | 1 | `sbOpEnterFrame` | | `→ 0 frame 0` | Build the header of a new frame |
| `0x45` | 3 | `sbOpCallNamed` | name index, 16-bit | no change | Switch to the new frame, store the return slot, jump to the entry |
| `0x46` | 2 | `sbOpCallNamed` | name index, byte | no change | Same with a short index |
| `0x47` | 1 | `sbOpReturn` | | frame dropped | Return to the caller |
| `0x48` | 1 | `sbOpReturnValue` | | frame dropped, `→ v` | Return to the caller with a value |
| `0x49` | 3 | `sbOpCallNative` | import index, 16-bit | `args n →` | Call a native. May wait |
| `0x4A` | 2 | `sbOpCallNative` | import index, byte | `args n →` | Same with a short index |
| `0x4B` | 1 | `sbOpPushNativeResult` | | `→ r` | Push the result word of the last native call (tag 1) |
| `0x4C` | 1 | `sbOpSpawn` | | `entry →` | Start a thread of the same image at `entry` |
| `0x4D` | 1 | `sbOpKillThread` | | `entry →` | Release the thread of the same image that started at `entry` |
| `0x4E` | 1 | `sbOpDrop` | | `v →` | Remove the top word |
| `0x4F` to `0x53` | 1 | `sbOpPushGlobalFromStack` | | `i → v` | Push global `i`, with tag 1 to 5 by opcode |
| `0x54` to `0x58` | 1 | `sbOpPushLocalFromStack` | | `i → v` | Push local `i`, always with tag 1 |
| `0x59` | 1 | `sbOpRewindToEntry` | | no change | Stop for this frame and rewind to the thread entry |
| `0x5A` | 1 | `sbOpYield` | | no change | Stop for this frame |
| `0x5B` | 1 | `sbOpWaitFrames` | | `n →` | Wait `n` frames |
| `0x5C` | 1 | `sbOpSend` | | `g entry →` | Send the message at global `g` to thread `entry` |
| `0x5D` | 1 | `sbOpReceive` | | `g entry → found` | Take the next message of thread `entry` into global `g` |
| `0x5E` | 1 | `sbOpIncGlobal` | | `i →` | Global `i` += 1 |
| `0x5F` | 1 | `sbOpIncLocal` | | `i →` | Local `i` += 1 |
| `0x60` | 1 | `sbOpDecGlobal` | | `i →` | Global `i` -= 1 |
| `0x61` | 1 | `sbOpDecLocal` | | `i →` | Local `i` -= 1 |
| `0x62` | `8 * count + 6` | `sbOpSwitch` | count, default, pairs | `v →` | Jump by a sorted table |

The handler table `sbOpHandlers` has 100 entries. The last one is null and is
never reached, because `sbRunOpcode` refuses opcodes from 99 on.

Some details of single instructions matter for anyone who reads script code.

- The names of the two conditional jumps are the wrong way round.
  `sbOpBranchIfZero` (`0x42`) jumps when the popped word is 0, and
  `sbOpBranchIfNotZero` (`0x43`) jumps when it is not 0. The table above gives what
  they do.
- `sbOpDrop` lowers `sp` without the underflow check that `sbStackPop` has.
- The loads by computed local index (`0x54` to `0x58`) all push with tag 1,
  while the loads by computed global index (`0x4F` to `0x53`) give each opcode
  its own tag. `sbOpPushLocalFromStack` checks that the opcode lies in its
  range and calls `sbFatal` otherwise.
- The push families with a range of tags call `sbFatal` for an opcode outside
  their range. That cannot happen through the handler table.
- `0x27` and `0x28` push their operand as a number with tag 3. Their handler
  is `sbOpPushUntypedOperand`. The code does nothing else with the number.
- The scripts of the discs use 65 of the 99 opcodes. The 34 that never occur
  (among them `0x22`, `0x27`, `0x28`, `0x43`, `0x45`, `0x49` and all local
  loads but `0x38`) are listed on [Scripts and archives](../formats/scripts-and-archives.md).

### Operators

`sbOpBinary` uses the opcode itself as the operator. It always pops the right
operand first and the left operand second. The negation has its own opcode,
`0x01`, and pops one word.

| Opcode | Result |
| --- | --- |
| `0x02` | `left + right` |
| `0x03` | `left - right` |
| `0x04` | `left * right` |
| `0x05` | `left / right`. With `right` 0: result 0 and an error jump request with key 1 |
| `0x06` | `left % right`. With `right` 0: result 0 and an error jump request with key 1 |
| `0x07` | `left \| right` |
| `0x08` | `left & right` |
| `0x09` | `left >> right`, arithmetic |
| `0x0A` | `left << right` |
| `0x0B` | `left == right` |
| `0x0C` | `left > right` |
| `0x0D` | `left < right` |
| `0x0E` | `left >= right` |
| `0x0F` | `left <= right` |
| `0x10` | `left != right` |
| `0x11` | `left != 0 \|\| right != 0` |
| `0x12` | `left != 0 && right != 0` |

All operations are on signed 32-bit integers, and the result is pushed with
tag 1. Comparisons and the two logical operators give 1 or 0. Both operands of
a logical operator are always evaluated, because they are already on the
stack. A script that needs short-circuit behaviour must build it from
conditional jumps.

### The switch

Opcode `0x62` is the only instruction with a variable length. Its layout in
bytes, counted from the opcode, is:

```
+0          opcode 0x62
+1          count                 (1 byte)
+2 .. +5    default displacement  (32 bits)
+6 .. +9    value 0               (32 bits)
+10 .. +13  displacement 0        (32 bits)
+14 .. +17  value 1
+18 .. +21  displacement 1
...                               8 bytes per pair
```

`sbOpSwitch` pops the key and searches the pairs with a binary search, so the
values must be sorted in rising order. Two scripts of the discs repeat a value
(`cf\us\2950.sb` has 800, 801, 801, 802 and `cf\us\4400.sb` has 200, 200,
202), so one case of each pair can never be reached. A match adds the displacement of that
pair to `pc`. Without a match `pc` moves by the default displacement. All
displacements count from the opcode byte of the switch. Because the count is
one byte, a switch has at most 255 cases.


## Waiting

A thread can stop in four ways.

**A waiting native.** The native sets its status word to 1. The call is
repeated each frame until the native leaves the status at 0. This is how a
script waits for the engine: the end of a movie, a choice of the player, a
voice, a load. See [The call](#the-call).

**A frame count.** Opcode `0x5B` waits for a number of frames. The first time
it runs, `status` is 0. It pops the count into `wait[0]` and returns 1. From
then on `sbRunOpcode` has set `status` to 1, so each later run takes the other
branch: it decrements `wait[0]` and returns 1 while the counter is above 0.
When the counter reaches 0 or less it moves `pc` forward and returns 0, and
the thread continues in that same frame. A wait of `n` thus resumes `n` frames
after the frame in which it started. A wait of 0 or 1 still costs one frame.

**A yield.** Opcode `0x5A` stops the thread for the rest of the frame and lets
it continue behind the instruction in the next frame. A loop that polls
something each frame uses it.

**An end.** Opcode `0x59` stops the thread for the frame and moves it back to
its entry. See [One thread](#one-thread).

The status flag that `0x5B` relies on belongs to the thread, not to the
instruction. A native call that waited sets it as well, and a waiting native
that finishes clears it. Two waiting instructions directly after each other
therefore work as expected, because the first one leaves `status` at 0 when it
completes.

```mermaid
sequenceDiagram
    participant F as Frame loop
    participant T as Thread
    Note over T: script: push 2, opcode 0x5B
    F->>T: frame 1, sbRunThread
    T->>T: status 0: wait[0] = 2, return 1
    T-->>F: stop, status = 1, pc unchanged
    F->>T: frame 2, sbRunThread
    T->>T: status 1: wait[0] = 1, return 1
    T-->>F: stop
    F->>T: frame 3, sbRunThread
    T->>T: status 1: wait[0] = 0, pc += 1, return 0
    T->>T: next instructions run in this frame
```

## Messages

Threads talk to each other, and the engine talks to threads, through
messages. A message is the struct `SbMessage`, sixteen bytes.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `int` | `kind` | What happened. The meaning belongs to the sender |
| `+0x04` | `int` | `sender` | Entry position of the sending thread, or -1 when the engine sent it |
| `+0x08` | `int[2]` | `args` | Two free words |

Each thread has a queue of the type `SbQueue`, a ring of sixteen messages, in
`sbChains`.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `int` | `ringFirstIndex` | Lowest ring index, 0 |
| `+0x04` | `int` | `ringLastIndex` | Highest ring index, 15 (`SB_QUEUE_LAST`) |
| `+0x08` | `int` | `head` | Index of the message read last |
| `+0x0C` | `int` | `tail` | Index of the message written last |
| `+0x10` | `int` | `used` | Number of waiting messages |
| `+0x14` | `SbMessage[16]` | `messages` | The ring |

`sbQueueReset` sets the first index to 0, the last index to 15 and the other
three fields to 0. `sbQueuePush` returns -1 when `used` has reached
`last - first + 1`. Otherwise it increments `used`, advances `tail` with a
wrap from the last index to the first, and returns the new `tail`.
`sbQueuePop` does the same with `head` and returns -1 when the queue is empty.
Both indices advance before use, so the first message of a fresh queue goes to
ring index 1. `sbQueueCountGet` returns `used` and `sbQueueEntryGet` the
address of a ring entry.

`sbThreadEnqueue(key, entryPc, message, sender)` is the sending side. It finds
the thread with `sbFindThread`, takes a ring index, copies the whole message
there and overwrites the `sender` field: with `sender->entryPc` when a sending
thread is given, with -1 otherwise. It returns 0 when the thread does not
exist or its queue is full, so a message to a missing thread is lost without
an error. `sbThreadEnqueueByName(image, name, message)` first translates a
name to an entry position with the name table of the image, returns 0 when the
name is not there, and sends the message without a sender.

`sbThreadDequeue(key, entryPc)` is the receiving side. It returns the address
of the next message in the ring, or null when the thread does not exist or its
queue is empty.

Scripts use two opcodes. `0x5C` pops the entry of the target thread and then a
global index, copies the four words at that global as a message, and sends it
with the running thread as sender. `0x5D` pops an entry and a global index,
takes the next message from the queue of the thread with that entry, copies it
to the four global words and pushes 1. With an empty queue it pushes 0. A
thread normally passes its own entry to read its own queue, but the
instruction can read the queue of any thread of the same image. Both
instructions name threads of the running thread's own image only.

### Messages from the engine

The engine sends messages from three places. In each case the target is a
thread whose entry position the engine knows, either because the script
handed it over or because the engine looks up a fixed name.

**The place script and its handler table.** The native `message` of the owner
`runtime` (`scriptEventHandlerSet` in `src/main/scriptCommandNatives.c`) takes
two arguments, a kind and a code position, and stores the position in word
`kind` of `gSbEventHandlers` through `sbEventHandlerSet`. The table has seven
words, cleared by `sbEventHandlersClear` each time a place is set up.
`sbEventMessagePost(kind, first, second)` in `src/main/sbNativeOwners.c`
reads the word, returns 0 when it is 0, and otherwise sends the message
`{kind, -1, first, second}` to the thread of the place script
(`gSbPlaceScriptBuffer`) that started at that position. The script therefore
subscribes to an event kind by naming the thread that will handle it.
`sbEventHandlerSet` does not check the index, so a kind of 7 or more would write
past the table.

| Kind | Sent by | File | Words |
| ---: | --- | --- | --- |
| 0 | `breakableObjectUpdate` and `breakablePartUpdate` | `src/main/playerSpawner.c`, `src/main/breakablePart.c` | The key of a spawned actor, 0 |
| 1 | `spawnActor` code | `src/main/breakablePart.c` | A word of the display model, the key of the actor |
| 2 | display model update and the mode slot handlers | `src/main/pickupHandlers.c`, `src/main/treasureBoxHandlers.c` | A word of the model or the last scanned index, a picture number or 0 |
| 3 | `gameResetSlotAndResume` | `src/main/gameScene.c` | The resume action of the battle request, then a word from the game loop block or from the enemy record |
| 4 | no sender in the source | | |
| 5 | the flat slot code | `src/main/trap.c` | An id of the entry, 0 |
| 6 | the slot spawner | `src/main/doorSpawner.c` | A slot limit, 0 |

What the events mean is described with their senders on
[Map units](../game/map-units.md) and [Places, events and scripts](events.md).
Kind 3 is the end of a battle, described in
[A battle from a place](#a-battle-from-a-place).

**The normal battle script.** `src/ov02/battle_think.c` sends by name.
`sbThreadPostValue(value, unused)` sends a message whose `kind` is the value to
the thread `"mainLoop"` of the battle script (`sbScriptImageGet`, which
returns buffer 1). `unitScriptEventSend(kind, event)` sends to the thread
`"think"`, but only for a unit whose `targetingFlags` has bit 2 (`4`) set.

| Kind | Target | Sent by | Words |
| ---: | --- | --- | --- |
| 3 | `mainLoop` | `battleStepPlaceUnits` in `src/ov02/scene_load.c`, after the units are placed | none |
| 4 | `think` | `advanceNextUnit` in `src/ov02/battle_advance.c`, when the turn of a unit begins | `args[0]` = table slot of the unit |
| 1 | `think` | `advanceScriptWait` in `src/ov02/battle_advance.c`, when a scripted unit must choose its action | `args[0]` = table slot of the unit |
| 2 | `think` | `src/ov02/actionSession.c`, when an attack has hit the unit | `args[0]` = slot of the unit, slot of the attacker in bits 8 to 15, command id in bits 16 to 23. `args[1]` = the command |

For kind 1 the battle waits for an answer. `advanceScriptWait` clears
`gSbLastResult` with `sbLastResultClear`, sends the message, and then polls
`sbLastResultGet` each frame. The script answers by calling a native that ends
in `thinkSendEnd` (`src/ov02/battle_think.c`), which queues the end command of
the unit and sets `gSbLastResult` to 1. The rules of this exchange are part of
[Battle rules and flow](../game/battle.md).

**The E.S. battle script.** `roboScriptEnqueueRequest(name, mode, actor,
extraByte, extraWord)` in `src/ov02/robo_script.c` builds a message with
`kind` = mode, `args[0]` = the unit table index of the actor (0 without one)
and, for mode 2, the extra byte in bits 8 to 15 and the extra word in
`args[1]`. It sends it by name to buffer 1.

| Mode | Target | Sent from |
| ---: | --- | --- |
| 1 | `think` | `src/ov02/robo_menu.c` |
| 2 | `think` | `src/ov02/robo_attackseq_state.c`, with a table row and the tech of an attack sequence |
| 3 | `mainLoop` | `src/ov02/robo_battle.c`, right after the script is started |
| 4 | `think` | `src/ov02/robo_battle.c` |
| 5 | `think` | `src/ov02/robo_deadseq.c` |

The meaning of the modes belongs to
[E.S. battles, part two](../game/es-battle-commands.md).

```mermaid
sequenceDiagram
    participant Sc as Place script (main thread)
    participant N as runtime.message
    participant E as Engine (place)
    participant H as Handler thread
    Sc->>N: message(kind, handler entry)
    N->>E: gSbEventHandlers[kind] = handler entry
    Sc->>H: opcode 0x4C: start thread at handler entry
    Note over E: later, a spawner, a model or the battle end
    E->>H: sbEventMessagePost(kind, a, b)<br/>= sbThreadEnqueue(buffer 0, entry,<br/>{kind, -1, a, b}, no sender)
    H->>H: opcode 0x5D: receive into globals, pushes 1
    H->>E: natives act on the event
```

## Jump slots and errors

### Slots

Each thread has a table of eight `SbSlot` records.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `int` | `key` | Kind of error the slot handles. 0 marks a free slot |
| `+0x04` | `int` | `target` | Code position to jump to |
| `+0x08` | `int` | `low` | Lowest code position the slot covers |
| `+0x0C` | `int` | `high` | Highest code position the slot covers |

A slot is a handler for an error inside a range of code: "if an error with
this key is raised while the program counter is between `low` and `high`,
continue at `target`". `sbThreadSlotFind` returns the slot with a given key.
`sbThreadSlotStore` copies a slot record into the slot that already has its
key, or into the first free slot, and returns 0 when all eight are taken.
`sbThreadSlotRemove` frees the slot with a key.

An error is raised with `sbSlotJumpRequest(thread, key)`. It only records the
key in `jumpKey` and the current program counter in `jumpPosition`. The jump
itself is done by `sbSlotJump`, which `sbRunThread` calls before every
instruction:

1. With no pending key it returns at once.
2. It looks for the slot with the pending key.
3. If the slot exists, it clears the request. When the recorded position lies
   between `low` and `high`, it sets `pc` to `target`. When the position is
   outside the range, the request is dropped and the thread goes on.
4. If no slot exists, it sets `pc` back to the recorded position, calls
   `sbSlotJumpUnhandledKey` for keys below 3, and then `sbFatal`.

`sbSlotJumpUnhandledKey` does nothing for key 1. For key 2 it reads the opcode
at the recorded position, its length and its operand, and reads the image's
import section twice, without using any of the results. Whatever it was meant
to do, it has no effect in this build, and `sbFatal` follows in both cases.

Two keys are defined.

| Key | Name | Raised by |
| ---: | --- | --- |
| 1 | `SB_SLOT_KEY_ZERO_DIVIDE` | `sbOpBinary`, on a division or remainder by zero |
| 2 | `SB_SLOT_KEY_SKIP_OPERATION` | `sbOpCallNative` when the argument count is below the minimum, and natives that check their own count |

The mechanism is complete on the reading side, but nothing in the game fills
it. `sbThreadSlotStore` and `sbThreadSlotRemove` have no callers, and no
opcode writes a slot. `sbThreadStart` clears the table. In this build every
thread therefore has eight free slots, and each raised error takes the path of
step 4. A division by zero or a native call with too few arguments stops the
game. The slots look like the remains of an error handling feature of the
script language that the released scripts do not use.

### Fatal errors

`sbFatal(thread)` is the single error exit of the VM. It calls
`sbFatalReport(thread, thread->pc)` and then loops forever. `sbFatalReport` in
`src/main/sb_natives.c` is an empty function. Its parameters, the thread and
the program counter, show what a development build probably printed there.

| Cause | Detected in |
| --- | --- |
| Program counter beyond the last position of the code table | `sbRunThread` |
| Opcode 99 (`0x63`) or higher | `sbRunOpcode` |
| Push on a full stack (128 words) | `sbStackPush` |
| Pop from an empty stack | `sbStackPop` |
| Return with an empty stack | `sbOpReturn`, `sbOpReturnValue` |
| Error jump without a matching slot (division by zero, too few arguments) | `sbSlotJump` |
| Argument number 0 or above the count | `vmArgGet`, `vmArgTagGet` (and `vmArgTagIsZero` for 0) |
| Opcode outside the range of a handler family | the push and load handlers |

Other errors stop the game in their own way. `sbIsSbImage` failing in
`sbImageLinkImports` or `sbStartImage`, and `sbIsSblImage` failing in
`sbLibraryLink`, each lead to an endless loop without a report.


## Scripts of a place

### Setting up a place

Entering a place is a chain of routines of the main loop in
`src/main/gameScene.c` (the mechanism of the chain is described in
[The routine stack of the main loop](#the-routine-stack-of-the-main-loop)).
The parts that concern the VM are these.

1. `gameSetupSceneMemory` prepares the memory banks of the place and calls
   `sbPlaceScriptLoad` with the place number. The read of `cf\xx\NNNN.sb` into
   `gSbPlaceScriptBuffer` starts.
2. `gameInitSceneSubsystems` resets the cameras, the actor pool, the map flags
   and the slot memory, and clears `activeHandle` and `pendingHandle` of the
   game loop block. No battle script is pending at this point.
3. `gameSetupSceneNatives` rebuilds the native registry. `sbNativeOwnersInit`
   clears the VM (all threads of the previous place are gone) and registers the
   six base owners. The other sixteen owners follow, as listed in
   [Who registers what](#who-registers-what). The function also creates the
   player's slot and places the camera, then picks the next routine:
   `gameStartSbImageClearColor` for scene state 6, `gameStartSbImage`
   otherwise.
4. `gameStartSbImage` waits until a slot counter reports no difference
   (`slotTransitionFramesLeft`), or until bit `0x10000000` of the loop flags is
   set. Then, when word 0 of `gSbLoadedFiles` is not 0, it takes buffer 0,
   sets `LOOP_FLAG_RUN_SCRIPTS` in the loop flags, links the image with
   `sbImageLinkImports` and starts its first thread with `sbStartImage`.
   `gameStartSbImageClearColor` does the same after the read queue of channel
   0 is empty, and also clears the scene colour.
5. `gameSendSceneColor` sends the stored scene colour and enables the scene
   update (`LOOP_FLAG_SCENE_ENABLED`).
6. `gameStartPlaceMusic` starts the music of the place, loads the battle script
   into buffer 1 when `pendingHandle` is set, and requests the scene slot of
   `activeHandle`. Then `gameMainPlayStep` becomes the routine of every frame.

The first thread of the place script is the set-up code of the place. It
typically runs natives that place objects and characters, registers its event
handlers with `runtime.message`, chooses the battle script with
`runtime.setBattleMap` and starts further threads. The page
[Places, events and scripts](events.md) describes what place scripts do with
these tools.

```mermaid
sequenceDiagram
    participant R as Main loop routines
    participant B as sbNativeOwners.c
    participant V as SB VM
    participant CD as Disc
    R->>B: gameSetupSceneMemory: sbPlaceScriptLoad(place, 0)
    B->>CD: read cf\xx\NNNN.sb into buffer 0
    R->>R: gameInitSceneSubsystems: pendingHandle = 0
    R->>V: gameSetupSceneNatives: sbNativeOwnersInit<br/>(sbClearVmTables + 6 owners)
    R->>V: 16 more owners, ids 6 to 21
    R->>V: gameStartSbImage: sbImageLinkImports(buffer 0)
    R->>V: sbStartImage(buffer 0)
    V->>V: sbThreadStart(image, entry word)
    loop every frame of the place
        R->>V: gameLoopSceneUpdate: sbRunThreads()
    end
    R->>B: gameStartPlaceMusic: sbBattleScriptLoad(pendingHandle, 1)
    B->>CD: read bat\xx\NAME.sb into buffer 1
```

### The frame of a place

`gameLoopSceneUpdate` in `src/main/gameLoop.c` is the update of a place frame.
It starts with the vibration, the view of the active camera and the draw
state. Then, while `LOOP_FLAG_RUN_SCRIPTS` is set, it calls `sbRunThreads`.
After that come the map flags, the slot callbacks, the display models, the
actors, the camera, the distance models and the effects. Everything a script
does in a frame is therefore visible to the actors and the camera in the same
frame. The loop itself is described on [The field](../game/field.md).

### Leaving a place

Leaving a place does not release the threads one by one. The next place
set-up calls `sbNativeOwnersInit`, whose `sbClearVmTables` marks all 32
records as free. The place script of the old place stays in buffer 0 until the
next read overwrites it.

## A battle from a place

### The battle request

A battle starts from the routine of the place frame, `gameMainPlayStep`. When
`playerEnemyContact` reports state 4 for the player's slot, which a likely
reading takes as contact with a field enemy, it pushes
`gameRequestContactBattle`. When a script asked for a battle, it pushes
`gameRequestScriptedBattle`. A script asks with the natives
`runtime.encount` and `runtime.encountBoss` (`src/main/scriptCommandNatives.c`),
which call `battleRequestSet` in `src/main/gameLoop.c`. That function stores the parameters of the battle in the game loop block (the
key of an object on the map for `encount`, up to three enemy ids for
`encountBoss`) and sets loop flag `0x10000`. Both fill the
battle request `gBattleRequest` and continue with `gameSuspendPlaceScript`.

`gBattleRequest` is the only variable of `src/main/battleRequest.c`. Its
type is `BattleRequest` in `include/main/battle_shared.h`. The fields, as far
as the code shows them:

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `+0x00` | `int` | `unk_00` | The lead enemy: the key that `formationPickEntry` (`src/ov02/formation_records.c`) matches against the first id of each formation |
| `+0x04` | `int` | `unk_04` | Number of enemy ids in `unk_08` |
| `+0x08` | `int[4]` | `unk_08` | Enemy ids copied from the game loop block. A formation is chosen only when all its ids are listed here |
| `+0x18` | `int` | `battleFlags` | Battle flags. Bit 0: an E.S. battle. Bits 1, 2, 3 and 4: options read by the battle code (for example bit 1 in `src/ov02/data_vpad.c` and bit 3 in `src/ov02/battle_turn_order.c`). Bit 5 (`BATTLE_REQUEST_SLOT_SAVED`): `enemySlot` is valid |
| `+0x1C` | `int` | `resumeAction` | What to do after the battle, read by `gameApplyResumeAction`. `battleResultRunOnce` skips its run when it is 2 |
| `+0x20` | `int` | `battleMode` | 0, 2 or 3, from the signs of two floats of the player's status record. Read by the turn order code |
| `+0x24` | `int` | `enemySlot` | A slot number of the enemy record, or -1 |
| `+0x28` | `SbThreadEntryTable *` | `enemyRecord` | The enemy record that started the battle, or 0 |

The rules behind these fields belong to [Battle rules and flow](../game/battle.md)
and [The field](../game/field.md).

### Around the battle

The place script must survive the battle, and it shares the thread table with
the battle script. The game handles this with suspension.

1. `gameSuspendPlaceScript` marks the slot of the enemy record when it has
   one, then calls `sbThreadsSuspend(sbNativeBufferGet(0))`. Every thread of
   the place script gets the suspended bit. It also stops the music and saves
   the sound cues.
2. `gameActorSetupStep` stops the actor sound, releases the scene effect, sets
   an attribute bit of the actors, buffers the effects they own and sets the
   effect scene mode to 0.
3. `gameRunBattle` waits until the read queue of channel 3 is empty and
   then calls `battleRequestRun` in `src/main/sb_vm.c`. This function runs the
   whole battle (see
   [The battle runner](#the-battle-runner)). It returns when the battle is
   over.
4. `gameResetSlotAndResume` resets the player's slot, calls
   `sbThreadsResume(sbNativeBufferGet(0))` and posts the handler message of
   kind 3 with the resume action and a result word.
5. `gameApplyResumeAction` acts on the resume action, and the routine stack
   returns to `gameMainPlayStep`.

During the battle `sbRunThreads` still walks the whole table, but it skips the
suspended threads, so only the battle script runs. The registry is not
changed, so the native ids patched into the place script stay valid, and the
place script is not linked again.

```mermaid
sequenceDiagram
    participant G as gameMainPlayStep
    participant R as Routines
    participant V as SB VM
    participant B as Battle (OV02)
    Note over V: threads: place script (buffer 0)<br/>registry: 22 owners
    G->>R: push gameRequestContactBattle<br/>or gameRequestScriptedBattle
    R->>R: fill gBattleRequest
    R->>V: gameSuspendPlaceScript:<br/>sbThreadsSuspend(buffer 0)
    R->>B: gameRunBattle: battleRequestRun()
    B->>V: link + start battle script (buffer 1)
    loop battle frames
        B->>V: sbRunThreads(): place threads skipped
    end
    B->>V: sbThreadsRelease(buffer 1)
    B-->>R: battle over
    R->>V: gameResetSlotAndResume:<br/>sbThreadsResume(buffer 0)
    R->>V: sbEventMessagePost(3, resumeAction, word)
    Note over V: the place script handles kind 3
    R->>G: pop, back to the place frame
```

### The battle runner

`battleRequestRun` is a plain C function with no VM code in it. It clears the
frame, enables culling and resets sound slot 1, calls the overlay functions
`battleMapStateReset` (`func_A8E160`) and `seNoOpCallback` (`func_AB1A38`), and
clears `gSoftResetPressed`. Then it runs one of two battle kinds. The
addresses that the source calls are OV02 functions, named here after
`config/symbols/ov02.txt`.

| Bit 0 of `battleFlags` | Calls, in order | Kind of battle |
| --- | --- | --- |
| set | `roboBattleStateReset`, `roboBattleStartup`, `roboBattleMainLoop`, `battleShutdown` | E.S. battle, see [E.S. battles](../game/es-battle.md) |
| clear | `battleSceneInit`, `formationPickEntry`, `sceneStartSubsystem`, `battleSceneTeardown` | Normal battle, see [The battle engine](../game/battle-engine.md) |

After the battle it calls `battleCountersAddBattle` (`func_A96EA8`) with the
kind (1 for E.S., 0 for normal), stops sound slot 1, calls
`soundDriverSetEnable(0, 0)`, calls `battleSpoilsSpinWait` (`func_A85C68`) and clears the first word of
`gRoboSceneHookTable`. Unless `gSoftResetPressed` was set during the battle,
it then calls `battleResultRunOnce` (`src/main/battleResultScreen.c`) with an
option word built from bits 0 and 4 of `battleFlags`. That function skips its
run when the resume action is 2, and otherwise runs `battleResultRunAfterIdle`
with its own memory pool. What it shows is described with the battle results
on [Battle rules and flow](../game/battle.md). The function ends by disabling
culling.

## Scripts in battle

### The normal battle

The battle script lies in buffer 1 when the battle starts.
`battleSceneInit` (`src/ov02/scene_load.c`) resets the battle subsystems,
calls `sbScriptImageInit` (`src/ov02/battle_model_load.c`), which caches
`sbNativeBufferGet(1)` as the battle image, and starts the chain of battle
steps. The first step, `battleStepSceneScript`, does three things for the VM.

1. It resets and initialises the sound slots and installs
   `faceCutInsDraw` as the scene script handler.
2. It links the battle image with `sbImageLinkImports`. A failure is an
   endless loop.
3. It starts the first thread with `sbStartImage` and hands over to
   `battleStepBuildFormation`.

`battleSceneLoop` in `src/ov02/battleMapRecord.c` is the frame loop of the battle. It
calls `sbRunThreads` as the first update of each frame, before the battle
units (`battleRunUpdateAll`), the actors, the effects and the scene. It ends when
`battleSceneIsDone` reports the end, or when the player presses the soft reset
combination (`battleSoftResetPressed`). `battleSceneTeardown` then calls
`sbThreadsRelease(sbScriptImageGet())`, which frees every thread of the battle
script and no other.

During the battle the engine talks to the script through the threads named
`mainLoop` and `think`, as listed in
[Messages from the engine](#messages-from-the-engine).

### The E.S. battle

The E.S. battle uses the same buffer. `roboScriptLoadImage` in
`src/ov02/robo_script.c` returns `sbNativeBufferGet(1)`.

1. `roboBattleStartup` (`src/ov02/robo_battle.c`) prepares the units and then
   calls `roboScriptStart`. That function links the image (an assert on
   failure), starts it with `sbStartImage` and runs the threads once at once
   with `sbRunThreads`.
2. `roboBattleStartup` then sends the request of mode 3 to the thread
   `"mainLoop"` and runs the threads a second time (`roboScriptRunThreads`).
3. `roboBattleMainLoop` runs the frames. Its flow step, `roboBattleFlowStep` in
   `src/ov02/robo_state.c`, calls `roboScriptRunThreads` once per frame.
4. `battleShutdown` (`src/ov02/battle_state.c`) calls
   `roboScriptReleaseThreads`, which releases all threads of the image.

The natives of the owner `robo` (`gRoboNativeMethods` in
`src/ov02/robo_think.c`) and of `bat` are available in both kinds of battle,
because the place set-up registered them. Their catalogue is on
[E.S. battles, part two](../game/es-battle-commands.md) and
[The battle engine](../game/battle-engine.md).

```mermaid
flowchart TD
    run["battleRequestRun"] --> kind{"battleFlags bit 0"}
    kind -- "0: normal" --> init["battleSceneInit<br/>sbScriptImageInit = buffer 1"]
    init --> step["battleStepSceneScript:<br/>sbImageLinkImports, sbStartImage"]
    step --> loop["battleSceneLoop:<br/>sbRunThreads each frame"]
    loop --> tear["battleSceneTeardown:<br/>sbThreadsRelease(buffer 1)"]
    kind -- "1: E.S." --> rstart["roboBattleStartup:<br/>roboScriptStart (link, start, run)<br/>request mode 3 to mainLoop"]
    rstart --> rloop["roboBattleMainLoop:<br/>roboBattleFlowStep runs threads"]
    rloop --> rend["battleShutdown:<br/>roboScriptReleaseThreads"]
    tear --> after["battleCountersAddBattle, results"]
    rend --> after
```

### A battle without a place

Two development paths start a battle without a place. Both build their own
registry.

`battleTestLoop` in `src/ov02/battle_scene.c` is reached from the entry of
the test module `MatuzawaTest` in `src/main/mmathMatrixBetweenVectors.c`, which calls it by
address (`func_A949B0`). It calls `battleInit` (`src/ov02/scene_load.c`), which
clears the VM tables and registers `bat` through `batNativesRegister`, then
`sbNativeOwnersAddExtra` (`deb` and `sound`) and `cameraRegisterBcamNatives`
(`bcam`). That gives four owners with the ids 0 to 3. It then runs battles in a
loop and finally clears the VM tables again.

The battle test of `src/ov02/test.c` calls `battleInit`, then
`sbNativeOwnersInit` (which clears the VM again and registers the six base
owners), `cameraInit` (`cam`, `effcam`, `bcam`), `batNativesRegister` (`bat`) and
`sbRegisterNativeOwner` (`robo`). These tools are described on
[Debug tools](../game/debug-tools.md).


## The routine stack of the main loop

`src/main/gameRoutineStack.c` holds five functions that do not touch the VM.
They are the small scheduler that drives the
main loop of the whole game: a stack of up to eight **routines**, each with a
16-byte work frame. The current routine is called once per frame. It can
replace itself with the next routine, push a sub-routine that returns to it
later, or pop itself. Most of the steps described on this page, from the
place set-up to the battle, are such routines.

| Variable | Address | Contents |
| --- | --- | --- |
| `gGameRoutines` | `0x00581510` | 8 routine pointers |
| `gGameRoutineFrameTable` | `0x00581530` | 9 work frames of 16 bytes (`GameRoutineFrame`). Frames 0 to 7 are used |
| `gGameRoutineTop` | `0x00551404` | Index of the current routine, 0 to 7 |
| `gGameRoutineRepeatRequest` | `0x00551408` | 1 when the current routine wants the next one to run in the same frame |

| Function | Effect |
| --- | --- |
| `gameRoutineStackReset()` | Index 0, no repeat request, all eight routine words cleared. The frames keep their bytes |
| `gameRoutineReplace(routine, repeat)` | Replaces the current routine and sets the repeat request |
| `gameRoutineStackPush(routine, repeat)` | Returns 0 when the index is already 7. Otherwise copies the current frame to the next one, moves the index up, stores the routine there, sets the repeat request and returns 1 |
| `gameRoutineStackPop(repeat)` | Sets the repeat request. Above index 0 it moves the index down and returns 1. At index 0 it clears routine 0 and returns 1, or returns 0 when routine 0 was already clear |
| `gameRoutineStackRun()` | Returns 0 when the current routine word is 0. Otherwise it clears the repeat request and calls the current routine with the address of its frame, again and again while the routine sets the repeat request. Then it returns 1 |

`Game` in `src/main/gameLoop.c` uses the stack as its loop. It resets it, sets
`gameRuntimeFullReset` as the first routine, and then repeats
`xglSleep()` followed by `gameRoutineStackRun()` until the run returns 0.
After each run, the body of the loop updates the sound driver and the sound
cues when `LOOP_FLAG_FRAME_ENABLED` is set, and the start menu, the scene
update (which runs the script threads) and the scene display when
`LOOP_FLAG_SCENE_ENABLED` is set too. The game loop ends when the last routine
pops itself at index 0.

A routine passes control with a repeat request of 1 when the next routine
should run in the same frame, and 0 when it should run in the next frame.
`gameSetupSceneMemory` for example sets `gameInitSceneSubsystems` with 1, so
both run in one frame. A pushed routine gets a copy of the frame of the
routine below it, and uses its 16 bytes for its own state.
`gamePartySwitchStart` keeps a saved vector there, `gameLoadMapStep` the number
of the place to load. Popping above index 0 leaves the old routine word in
place, so it can still be seen in memory.

The chain of a place, as far as it concerns the scripts, looks like this.

```mermaid
flowchart TD
    reset["gameRuntimeFullReset<br/>sbNativeOwnersReset"] --> startmap["gameStartDefaultMap /<br/>gameStartSavedPlacement /<br/>gameStartRequestedMap"]
    startmap --> load["gameLoadMapStep"]
    load --> wait["gameWaitSceneLoad"]
    wait --> mem["gameSetupSceneMemory<br/>sbPlaceScriptLoad"]
    mem --> sub["gameInitSceneSubsystems"]
    sub --> rec["sceneRecordUpdate"]
    rec --> nat["gameSetupSceneNatives<br/>22 owners"]
    nat --> img["gameStartSbImage<br/>link + start buffer 0"]
    img --> col["gameSendSceneColor"]
    col --> pad["gameStartPlaceMusic<br/>sbBattleScriptLoad"]
    pad --> play["gameMainPlayStep<br/>(every frame of the place)"]
    play -- "push" --> fill["gameRequestContactBattle /<br/>gameRequestScriptedBattle"]
    fill --> susp["gameSuspendPlaceScript<br/>sbThreadsSuspend"]
    susp --> act["gameActorSetupStep"]
    act --> battle["gameRunBattle<br/>battleRequestRun (whole battle)"]
    battle --> resume["gameResetSlotAndResume<br/>sbThreadsResume, message kind 3"]
    resume --> apply["gameApplyResumeAction"]
    apply --> waitf["gameStartWaitFrames"]
    waitf -- "pop" --> play
    play -- "place change" --> endenv["gameSceneEndEnvironment"]
    endenv --> adv["gameResetFlagsAndAdvance"]
    adv --> load
```

The routines themselves belong to [The field](../game/field.md) and
[Title and boot](../game/title-and-boot.md). `placeChangeRequest` and
`placeChangeToPosition` in `src/main/gameLoop.c` request a change of place.

## Other contents of the VM files

### The fade and filter natives

`src/main/sb_natives.c` defines two owners that scripts use for full-screen
effects, registered together by `sbNativeOwnersRegister`. Each native copies
its arguments into the first words of the scratchpad (`0x70000000`) and hands
that block to one of the scratchpad command senders (`filterWipeStart`,
`filterCrossFadeStart`, `filterPrevFadeInStart`, `filterPrevFadeOutStart` and
`slotPoolSendKeep`). Those senders have no C source and belong to the
full-screen effect system described on
[Full-screen effects](../libraries/screen-effects.md). All of these natives
return 1.

| Owner | Method | Function | Min. args | What it sends |
| --- | --- | --- | ---: | --- |
| `fade` | `Wipe` | `vmFadeWipe` | 2 | Words 0 and 2 from arguments 1 and 2, word 1 = 2, through `filterWipeStart` |
| `fade` | `Cross` | `vmFadeCross` | 1 | Word 0 from argument 1, word 1 = 2, through `filterCrossFadeStart` |
| `fade` | `In` | `vmFadeIn` | 4 | Words 0 to 4 from arguments 1 to 5, through `filterPrevFadeInStart` |
| `fade` | `Out` | `vmFadeOut` | 4 | Words 0 to 4 from arguments 1 to 5, through `filterPrevFadeOutStart` |
| `fade` | `Clear` | `vmFadeClear` | 0 | No block. Releases the fixed slots and sets the global fade value to 0 |
| `filter` | `Monochrome` | `vmFilterMonochrome` | 5 | Words 0 to 4 from arguments 1 to 5, command `0x49` with sub-id 9 |
| `filter` | `Negaposi` | `vmFilterNegaposi` | 3 | Word 0 = `0xFFFFFF`, words 1 and 2 the centre and words 3 and 4 the size of the active camera window, words 5 to 7 from arguments 1 to 3, command `0x46` with sub-id 6 |
| `filter` | `Correct` | `vmFilterCorrect` | 4 | Words 0 to 4 from arguments 1 to 5, command `0x5D` with sub-id `0x1D` |
| `filter` | `Gradation` | `vmFilterGradation` | 6 | Words 0 to 5 from arguments 1 to 6, words 6 to 8 zero, command `0x60` with sub-id `0x20` |
| `filter` | `GradFrame` | `vmFilterGradFrame` | 9 | Words 0 to 8 from arguments 1 to 9, with 8 added to word 4, half the window width to word 5 and half the window height to word 6, command `0x60` with sub-id `0x20` |
| `filter` | `Fog` | `vmFilterFog` | 4 | Words 0 to 3 from arguments 1 to 4, command `0x64` with sub-id `0x24` |
| `filter` | `Clear` | `vmFilterClear` | 0 | No block. Releases the pool hooks of the 8-record slot pool |

Several of these natives read more arguments than their minimum: `In` and
`Out` read five with a minimum of four, `Correct` reads five with a minimum of
four. A call with exactly the minimum therefore makes `vmArgGet` call
`sbFatal`. A likely reading is that scripts always pass all arguments.

The owner name `"filter"` is the start of an 800-byte array,
`gScreenFilterNames`. Behind the name, in 16-byte steps, the array holds
the names of the screen filters: `BLUR` at offset `0x50`, then `MOSAIC`,
`NEGAPOSI`, `MONOTONE`, `CROSS FADE`, `SWELL2`, `WAVY BLUR`, `TORUS`, `DIR BLUR`,
`RIPPLE`, `RIPPLE2`, `DISTORT`, `SWELL`, `DOF`, `NOISE`, `NOISE2`, `SPECULER`,
`SHIMMER`, `REFRACT`, `CORRECT`, `SOFTFOCUS`, `WIPE`, `GRADATION`, `SCR BLUR`,
`COLOR`, `GLOBAL FADE`, `PLANE`, `DOF2`, `WAVY BLUR2`, `PREV FADE`, `POST FADE`,
`CUT IN` and `TEST` to `TEST7`, with empty slots between some of them. The slot
number of a name (its offset divided by 16) is likely the number of the
filter. The VM only uses the first word.

### The studio camera helpers

Three functions in `src/main/sb_natives.c` work on camera 0 of the studio and
on the 64-bit flag word at `+0x10` of `gSbStudioBlock`. They are not natives.

- `sbStudioCameraReset` sets the state of studio camera 0 to 4, resets the
  camera tables, the camera slots and the pending camera state, and clears bit
  0 of the flag word. `src/main/sdv.c` calls it.
- `sbStudioCameraResetIfFlagged` resets the camera tables, slots and pending
  state when the battle phase byte `gBattlePhase[0]` is 1. `src/main/seft.c`
  calls it.
- `sbStudioCameraStep` chooses between a held camera and a stepped one by bit 5
  of the flag word. With the bit clear it sets the camera state to 2 and, when
  the state was not 2 before, zeroes the four travel vectors, the field of view
  velocity and the scale. With the bit set it runs `battleCameraUpdate`, with the
  camera state set to 4 around the call when bit 6 is set. No C code calls it.

The cameras are described on [Cameras](../game/cameras.md).

### The move script buffer

`moveScriptBufferGet` in `src/main/sb_vm.c` returns the address of
`sbBaseBlockStorage` (`0x008E6000`, defined in `src/main/undulate.c` as 1,296
64-bit words, 10,368 bytes). `battleSendCommandAndWait` in
`src/ov02/battle_state.c` loads the file of key `0x06020001` into it, which is
`bat\robo_mvs.bin` by the name table `gXcBatRoboNames` (this key record adds no
language directory), and waits for the
read. The only caller of that loader in the source is the battle test of
`src/ov02/test.c`. `src/ov02/movescript.c` takes the same address as the base
of the move scripts it runs. These move scripts are a separate format with
their own interpreter, described on [The battle engine](../game/battle-engine.md).
They do not run on the SB VM.


## Limits and quirks

- **32 threads for everything.** The place script and the battle script share
  the table. `sbThreadStart` returns 0 when it is full, and opcode `0x4C` then
  rewinds the starting thread to its entry.
- **128 stack words per thread.** Locals, frame headers, operands and native
  arguments all come out of this. A native call with `n` arguments needs `n + 1`
  words on top of everything else. Overflow is fatal.
- **16 messages per queue.** A seventeenth message is dropped and the sender
  gets 0. A message to a thread that does not exist is dropped the same way.
- **128 owners and 1024 methods.** A place registers 22 owners, so the owner
  table is far larger than needed.
- **Integers only.** The VM has no floating-point type. Fractions travel as
  hundredths and natives turn them into floats with `vmArgFloatGet`.
- **Threads are named by their entry.** Two threads with the same entry cannot
  be addressed separately. The services reach the one in the lower record.
- **An ended thread is not released.** Opcode `0x59` rewinds it. Only opcode
  `0x4D`, `sbThreadsRelease` and a full reset free a record.
- **Releasing a missing thread rewinds the caller.** Opcode `0x4D` returns 2
  when the named thread does not exist, so the thread that asked stops and
  starts again from its entry in the next frame.
- **Native ids depend on registration order.** A linked image must always meet
  the registry it was linked against. The place set-up registers the same 22
  owners in the same order every time, so an image that stays in its buffer
  across set-ups keeps valid ids.
- **The link flag is set before the imports are resolved.** If a link fails on
  a missing native, a second call for the same image returns 1 without doing
  anything. The place set-up ignores the result of the link, so a place script
  with a missing native would start with unresolved import words.
- **The error slots are never filled.** A division by zero and a native call
  with too few arguments are fatal in this build.
- **A returned value takes a stale tag.** Opcode `0x48` reads the tag byte one
  position above the top of the stack instead of the tag of the returned word.
- **No protection between scripts and data.** Globals and constant tables
  share one area. The global index of a load, a store, a send or a receive is
  not checked, and `vmStringGet` only checks that a string index is below
  the count, so a negative index reads before the index array.
- **The handler table has no bound.** `sbEventHandlerSet` writes any index it
  gets into the seven-word table `gSbEventHandlers`.
