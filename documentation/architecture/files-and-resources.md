# Files and resources

Almost all game data of Xenosaga Episode III is stored in a few very large
archive files on the two DVDs, `X3.00` to `X3.23`. Each archive group starts
with a directory of path names, and the file library in `src/main/xgl_cd.c`
finds a file by its path, for example `mdl\chr\pc\C3shion00.chr`. The same
library reads the system file of the disc, loads the overlays and the IOP
modules, reads the real-time clock and tells the game which of the two discs
is in the drive.

The game itself seldom writes a path. It names a file with a 32-bit
*resource key*: the high half selects one of 38 name tables, and the low half
selects an entry in that table. `src/main/xc_decode.c` turns a key into a path
such as `pac\cf\C3shion00.sme` or `cf\us\0123.t`, queues the read on one of
three read channels, and tags the memory block that receives the file with the
key. Later code finds a loaded file by asking the memory pool for the block
that carries its key. The same source file holds the decoders of the packed
*XC blocks*, the container format of the game's data files, with one plain
copy and three LZ variants.

On top of this sits the loading of a place. A short text file per place, the
*scene resource list*, names the map, the characters, the motion packs, the
effects and the event of the place. The game reads that list ahead of time
when the player comes near an exit, or when a script asks for it, starts the
map load in the background, and loads the rest when the place is entered.
Name maps translate model names into the names of the motion packs they use,
and a large table in `src/main/characterResourceTable.c` gives the model, the battle
motion pack and the field motion pack of every playable character, E.S. and
enemy, together with the costume each party member wears.

[← Back to the overview](../README.md)

## Source files

| File | Contents |
| --- | --- |
| `src/main/xgl_cd.c` | The file library: start-up (`xglCdInitial`), the archive slots and their directories (`xglCdArcInit`, `xglCdArcFileFind`, `xglCdArcDirectoryWalk`, `xglCdArcNameExpand`), path lookup (`xglCdGetFilePos`), file reads (`xglCdReadFilePart`, `xglCdReadFile`), the low-level request queue and the per-frame service (`xglCdControlThread`, `xglCdServiceRead`), cancelling, disc identification (`xglCdDiskCheck`), overlay and IOP module loading, and the real-time clock (`xglClock*`) |
| `include/main/xgl_cd.h` | `CdFilePosition`, the clock record `XglClock`, the callback type, the `CD_NOTIFY_*` selectors and the `CD_READ_*` options |
| `src/main/xglCdReadQueue.c` | The read queue with three channels of 64 requests each (`gXglCdReadQueue`): adding, starting, completing, dropping and waiting for requests |
| `include/main/xglCdReadQueue.h` | The 0x74-byte request `CdFileRequest` and the prototypes of the queue |
| `src/main/xglCdReadRing.c` | The four-buffer read ring that streams the blocks of a real-time event file (`xglCdSetReadBuffers`, `xglCdIssueSlotRead`, `xglCdPollRead`, `xglCdServiceSlotRead`) |
| `src/main/xc_decode.c` | Resource keys: the 38 key records `gXcKeyRecords` with their name tables, key to path (`xcKeyBuildFilePath`, `xcKeyBuildNamedPath`), path to key (`xcKeyFindByName`), loading by key (`xcLoadFile`, `xcLoadToPool`), and the XC block decoders (`xcLocatePayload`, `xcBlockDecode` and the three LZ decoders) |
| `include/main/xc_decode.h` | The load command `XcLoadCommand`, the section table `XcPayloadLinks` and the prototypes of the key functions |
| `src/main/menuBackground.c` | The resident buffer `gMenuBgFile` that holds `mnu\umn.bin` and the two section pointers taken from it, plus a text helper that writes a number into placeholder bytes (`fontFormatPlaceholderNumber`) |
| `include/main/menuBackground.h` | The prototype of `fontFormatPlaceholderNumber` |
| `src/main/skillBoardBackground.c` | The resident buffer `gSkillBgFile` that holds `mnu\skillbg.bin`, its model and texture pointers, and the function that draws that model |
| `include/main/skillBoardBackground.h` | Its prototypes |
| `src/main/nameMap.c` | The name map `gNameMapTable` (433 pairs) from a model name to the name of its motion pack, and two lookups from a model key to a motion pack key |
| `src/main/xglDebugFile.c` | Stubs of the host file functions (`xglDebFileSize`, `xglDebFileRead`, `xglDebFileWrite`), the language code (`xglGetLanguageCode`) and two EE timer 0 helpers |
| `include/main/xglDebugFile.h` | The prototype of `xglGetLanguageCode` |
| `src/main/controllerScreen.c` | A background preload of the picture `mnu\ctrl.xtx` and a screen that draws it with eleven captioned cards, which by its content is a controller guide |
| `src/main/characterResourceTable.c` | The character resource table `gCharacterResourceTable` (194 entries), the costume record of the 16 party slots, the weapon model table, and the string pool of every name table that `src/main/xc_decode.c` uses |
| `include/main/characterResourceTable.h` | `CharacterResourceEntry` and the prototypes of the table functions |

Several files of other pages are needed to follow a load from start to end.
The memory pool and its tag words are in `src/main/poolBlock.c`, the
completion flags that many loaders use are in `src/main/memPool.c`, the parser
of the scene resource lists is in `src/main/sceneResourceList.c`, the slots and the
decoding of the map are in `src/main/stageState.c`, the boot order is in
`src/main/control_entry.c` and the disc change screen is in
`src/main/game_movie.c`. The [memory page](memory.md) describes the pool, and
the [overview](../README.md) describes where these steps sit in the frame.

## The discs

The game is shipped on two DVDs. The root of each disc holds the boot
configuration `SYSTEM.CNF`, the main executable, the three overlays
`OV01.OVL`, `OV02.OVL` and `OV04.OVL`, an `IOP` folder, and the archive
files. There is no `OV03.OVL`. The executable, the overlays and the IOP files
are loose ISO 9660 files that the Sony loaders read. Everything else is
inside an archive.

Disc 1 boots `SLUS_213.89` and disc 2 boots `SLUS_214.17`. The two executables
are byte for byte the same file. So are the three overlays, the `IOP` folder
and the directory `X3.00` of the shared group. The two discs differ in the
second archive group: disc 1 holds `X3.10` to `X3.13` and disc 2 holds
`X3.20` to `X3.23`. These facts come from the comparison of the two discs
recorded in `docs/x3-target.md`.

| File | Disc 1 | Disc 2 | Size in bytes |
| --- | --- | --- | --- |
| `SYSTEM.CNF` | `BOOT2 = cdrom0:\SLUS_213.89;1` | boots `SLUS_214.17` | 57 |
| Executable | `SLUS_213.89` | `SLUS_214.17` | 4,513,232 |
| `OV01.OVL` | yes | yes | 26,120 |
| `OV02.OVL` | yes | yes | 303,468 |
| `OV04.OVL` | yes | yes | 263,996 |
| `X3.00` | yes | yes | directory of the shared group |
| `X3.01`, `X3.02` | yes | yes | data of the shared group |
| `X3.10` | yes | | directory of the disc 1 group |
| `X3.11` to `X3.13` | yes | | data of the disc 1 group |
| `X3.20` | | yes | directory of the disc 2 group |
| `X3.21` to `X3.23` | | yes | data of the disc 2 group |

The code opens only the first file of a group by name. `xglCdArcInit` looks
up `x3.00`, then `x3.10` or `x3.20`, and keeps the disc sector of that file.
Every file position in the directory is a sector offset that is added to that
sector, so all pieces of a group are treated as one continuous run of
2048-byte sectors that starts at the directory file. The data pieces `.01`,
`.02` and so on are never named by the code. This works because the pieces
lie one after another on the disc: on both discs every piece starts at the
sector where the one before it ends (`X3.00` at sector 3114 for 55 sectors,
`X3.01` at 3169, `X3.02` at 527457, and the same for `X3.10` to `X3.13` and
`X3.20` to `X3.23`). Every piece but the last of a group is exactly 1 GiB
(1,073,741,824 bytes), so the groups are one run of data cut into files of
1 GiB.

The shared group `X3.00` holds what every part of the game needs. The groups
`X3.10` and `X3.20` hold the two halves of the story, one per disc. The code
never names a group when it asks for a file. It searches the directories it
has in memory, and a file of the other half is not found until the player
changes the disc.

`xglCdDiskCheck` also uses the size of the directory files. A disc counts as
disc 1 when `x3.10` exists with a size of at most `0x10000` bytes, and as
disc 2 when the same is true of `x3.20` (see
[Disc identification and disc change](#disc-identification-and-disc-change)).

The `IOP` folder holds the IOP kernel image `IOPRP300.IMG` and the modules
`CRI_ADXI`, `IOPSUB`, `LIBSD`, `MCMAN`, `MCSERV`, `PADMAN`, `SDRDRV`,
`SIO2MAN` and `SNDFI` (all `.IRX`). Their loading is described in
[Overlays and IOP modules](#overlays-and-iop-modules), and the modules
themselves in [runtime-libraries.md](runtime-libraries.md) and
[audio.md](audio.md). The diagram shows what is on each disc.

```mermaid
flowchart LR
    subgraph D1["Disc 1"]
        S1["SYSTEM.CNF, SLUS_213.89<br/>OV01.OVL, OV02.OVL, OV04.OVL<br/>IOP folder"]
        A00a["X3.00 directory<br/>X3.01, X3.02 data<br/>shared data"]
        A10["X3.10 directory<br/>X3.11 to X3.13 data<br/>first half of the story"]
    end
    subgraph D2["Disc 2"]
        S2["SYSTEM.CNF, SLUS_214.17<br/>OV01.OVL, OV02.OVL, OV04.OVL<br/>IOP folder"]
        A00b["X3.00 directory<br/>X3.01, X3.02 data<br/>shared data"]
        A20["X3.20 directory<br/>X3.21 to X3.23 data<br/>second half of the story"]
    end
    S1 -. "same executable bytes" .- S2
    A00a -. "same directory" .- A00b
```

## Starting the file library

The file library has no thread and no task of its own. It is started once by
`InitializeSystem` in `src/main/control_entry.c`, which first reboots the IOP
with `cdrom0:\IOP\IOPRP300.IMG;1`, loads the IOP modules with
`xglCdSifLoadModule` and then calls `xglCdInitial`. `xglCdInitial` does the
following steps in order.

1. It clears the device handle `xglCdDeviceHandle` and the drive fields of the
   driver state `LW`: the spindle setting, the search layer, the dual-layer
   flag, the power-off flag, the queued read delay, the disc state and the
   disc flags. It sets `LW.archive_init_active` to 1, which allows the lookup
   of loose ISO files (see [From a path to a position](#from-a-path-to-a-position)).
2. It starts the drive with `sceCdInit(0)` and selects DVD media with
   `sceCdMmode(2)`.
3. It allocates `0x20080` bytes on the IOP side with `xglCdIopBufferAlloc`,
   rounds the address up to a 128-byte boundary, and passes it with the counts
   `0x40` and `0x10` to `xglCdInitIopBufferPool`. Both routines belong to the
   Sony library zone. The size is exactly 64 sectors plus 128 bytes, and the
   arguments are those of the Sony stream reader set-up (64 sectors in
   16 banks): `xglCdInitIopBufferPool` is `sceCdStInit`, which sends them
   with the stream request, function 9 of the CD command server.
4. `xglCdReset` empties the low-level request queue and the stream list, sets
   the stream turn period to `0x40` ticks, makes `xglCdDefaultCallback` the
   current callback, pauses the drive and waits for it.
5. The number of the loaded overlay, `xglCdLoadedOverlay`, is set to 1. The
   overlay `OV01` is also linked into the executable, so it is in place from
   the start (see [Overlays and IOP modules](#overlays-and-iop-modules)).
6. The four archive slots are marked unused (`CD_SOURCE_UNUSED`, `0xFF`).
7. `system.cnf` is read into the directory buffer `xglCdDirectoryBuffer`, and
   its first 80 bytes are copied to the start of `xglCdSystemCnfAndMcFolders`.
8. `xglCdArcInit` loads the archive directories.

The copy of `SYSTEM.CNF` sits in front of four memory card folder names in
the same 168-byte block `xglCdSystemCnfAndMcFolders`. The memory card code of
`src/main/xgl_mc_request.c` points `gXglMcSearchFolderPaths` at those four
names: `/BISLPS-29002Xeno`, `/BISLPS-29005Xeno`, `/BISLPS-25353` and
`/BASLUS-20892Xeno2`. The last one is the save folder of the North American
Xenosaga Episode II (`SLUS-20892`). The other three carry Japanese product
codes. How the game uses saves of earlier games is described in
[save-data.md](save-data.md).

After `InitializeSystem` returns, `gameBootAndScreenLoop` calls
`xglCdOpenDevice`. It clears the busy byte `xglCdServiceActive` and opens the
disc through the CRI file layer with `ADXF_Open("CDV:DVD-ROM", 0)`, storing
the handle in `xglCdDeviceHandle`. From then on every disc read of the
library goes through the CRI calls (seek, start a read, ask for the number of
sectors read and for the status) in place of `sceCdRead`. The archive
directories are read before that, with `sceCdRead`. One CRI handle lets file
reads and ADX audio streams share the drive through one scheduler, which is
the likely reason for the switch.

```mermaid
sequenceDiagram
    participant Boot as gameBootAndScreenLoop
    participant Init as InitializeSystem
    participant CD as xgl_cd
    participant IOP
    Boot->>Init: InitializeSystem()
    Init->>IOP: reboot with IOPRP300.IMG
    Init->>CD: xglCdSifLoadModule, nine modules
    CD->>IOP: load cdrom0:\IOP\NAME.IRX;1
    Init->>CD: xglCdInitial()
    CD->>CD: sceCdInit, DVD mode, IOP buffer
    CD->>CD: xglCdReset
    CD->>CD: read system.cnf, keep 80 bytes
    CD->>CD: xglCdArcInit: x3.00, x3.10 or x3.20, d.00
    Init-->>Boot: system ready
    Boot->>CD: xglCdOpenDevice()
    CD->>CD: ADXF_Open("CDV:DVD-ROM")
    Boot->>CD: xglCdLoadOverlay(1), already in place
```

`xglCdArcReset` marks the four slots unused and runs `xglCdArcInit` again. The
disc change screen of `src/main/game_movie.c` and the screen of
`src/main/dataMode.c` call it after a new disc has been accepted, which
replaces the directory of slot 1 with the one of the other story group.

`xglCdInitHookNoop` is an empty function that `InitializeSystem` calls before
the first module load. `xglCdGetHddPathHead` returns the empty string
`gXglCdHddPathHeadText`, and `xglCdGetHddPathTail` returns the address of a
zero word. No code calls these two.

## The archive directories

### Archive slots

The library keeps four archive slots in `xglCdArchiveSlots` (four entries of
`0x20` bytes at `0x89B5E0`). Each slot describes one archive group whose
directory is in memory. A lookup writes the position of the found file into
the slot, and `xglCdGetFilePos` copies it from there.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `0x00` | `unsigned char` | `readMedium` | Where the group is read from: 0 for the disc, or `CD_SOURCE_UNUSED` (`0xFF`) for an empty slot |
| `0x02` | `unsigned char` | `packed` | Set by a lookup: the found file record has the packed bit |
| `0x04` | `unsigned char *` | `archiveHeader` | Address of the directory in `xglCdDirectoryBuffer` |
| `0x08` | `int` | `lbn` | Disc sector of the directory file (`X3.00`, `X3.10` or `X3.20`) |
| `0x0C` | `int` | `file_lbn_offset` | Set by a lookup: sector offset of the found file from `lbn` |
| `0x10` | `int` | `stored_bytes` | Set by a lookup: bytes of the file on the disc |
| `0x14` | `int` | `file_size` | Set by a lookup: the unpacked size of a packed record, else the stored size |
| `0x18` | `unsigned char` | `directoryCacheCount` | Number of usable entries of the directory cache |
| `0x19` | `unsigned char` | `directoryCacheNext` | The cache entry that the next miss replaces |
| `0x1C` | `CdDirectoryCacheEntry *` | `directoryCache` | This slot's part of `xglCdDirectoryCache` |

The bytes `0x01`, `0x03` and `0x1A` to `0x1B` are never used. The slots are
filled as follows.

| Slot | File | Searched by `xglCdGetFilePos` | Contents |
| --- | --- | --- | --- |
| 0 | `x3.00` | first | The shared group |
| 1 (`gXglCdArchiveSlotOne`) | `x3.10`, else `x3.20` | second | The story group of the disc in the drive |
| 2 | none | never | Never filled |
| 3 (`gXglCdArchiveSlotThree`) | `d.00` | third | An extra group that the released discs do not have |

The released discs hold no file `d.00` (`docs/x3-target.md` lists every file of
the disc root), so slot 3 is always unused in the shipped game. Its place
after the two real groups in the search order means that a `d.00` group would
only supply files that neither `x3.00` nor the story group has. A
development disc with additional test data is a likely use.

### Loading the directories

`xglCdArcInit` reads the directory of each group into the buffer
`xglCdDirectoryBuffer` (196,608 bytes from `0x867580` to `0x897580`, of which
the directories of one disc fill up to 164,480, the one of `X3.00` alone
112,640) and keeps it there for
the whole run. It sets `LW.archive_init_active` while it works, clears the
directory cache with `xglCdDirectoryCacheInit`, and then loads the groups in
this order.

1. `xglCdArcInitSub1(slot 0, "x3.00", start of the buffer)`. When `x3.00` is
   missing, nothing else happens and `LW.archive_init_active` stays set.
2. `xglCdArcInitSub2` finds the end of the directory just read and returns the
   next 64-byte boundary after it, where it writes a two-byte zero terminator.
3. Slot 1 gets `x3.10` at that address. When that file is missing it tries
   `x3.20`. When neither exists, slot 1 is marked unused and gets an empty
   directory (two zero bytes).
4. `xglCdArcInitSub2` moves past the second directory in the same way.
5. Slot 3 gets `d.00`, or an empty directory and the unused mark.
6. A last `xglCdArcInitSub2` terminates the table and the flag is cleared.

`xglCdArcInitSub1(slot, path, buffer)` loads one directory. It looks the path
up with `xglCdGetFilePos`, which finds the loose ISO file because
`LW.archive_init_active` is set. It stores the buffer address and the disc
sector in the slot, sets the medium to the disc, and reads the first sector
with `xglCdArcInitSub0`. The first byte of that sector is the number of
directory sectors. When it is 2 or more, the remaining sectors are read right
behind the first. The function returns that count plus one, or 0 when the
file is missing. `xglCdArcInitSub0` is a plain synchronous `sceCdRead` with
spindle setting 1, which waits with `sceCdSync(1)` until the drive is done.

The directories are packed tightly, each on a 64-byte boundary.

```
xglCdDirectoryBuffer (0x867580, 196,608 bytes) after xglCdArcInit

0x867580  +--------------------------------------+  slot 0 archiveHeader
          | directory of x3.00                   |
          |   byte 0: number of sectors           |
          |   records ... 0x00 end byte           |
          +--------------------------------------+  next 64-byte boundary
          | 00 00 terminator, then                |  slot 1 archiveHeader
          | directory of x3.10 or x3.20          |
          +--------------------------------------+  next 64-byte boundary
          | 00 00 terminator, then                |  slot 3 archiveHeader
          | directory of d.00 (empty on retail)  |
          +--------------------------------------+
          | 00 00 terminator                      |
          | rest of the buffer unused             |
          +--------------------------------------+
```

At start-up the same buffer first receives `system.cnf`, whose first 80 bytes
are copied out before the directories overwrite it.

```mermaid
flowchart TD
    A["xglCdArcInit"] --> B["archive_init_active = 1<br/>clear directory cache"]
    B --> C{"x3.00 found?"}
    C -->|no| X["stop, flag stays set"]
    C -->|yes| D["slot 0 = x3.00<br/>skip to next 64-byte boundary"]
    D --> E{"x3.10 found?"}
    E -->|yes| F["slot 1 = x3.10"]
    E -->|no| G{"x3.20 found?"}
    G -->|yes| H["slot 1 = x3.20"]
    G -->|no| I["slot 1 unused, empty table"]
    F --> J["skip to next boundary"]
    H --> J
    I --> J
    J --> K{"d.00 found?"}
    K -->|yes| L["slot 3 = d.00"]
    K -->|no| M["slot 3 unused, empty table"]
    L --> N["terminate, archive_init_active = 0"]
    M --> N
```

### The record format

A directory starts with its sector count byte. The records follow at offset 1
and the list ends with a zero byte. Every record starts with one flag byte.

| Bits of the flag byte | Name in the source | Meaning |
| --- | --- | --- |
| `0x80` | `ARC_RECORD_EXTENDED` | The record names a directory |
| `0x40` | `ARC_RECORD_TYPE_EXTENDED` | The file is stored packed, and its record carries the unpacked size |
| `0x3F` | `ARC_RECORD_LENGTH_MASK` | The length of the record's first part, the flag byte included |

A *directory record* has this layout. Its length is the low six bits of the
flag byte.

| Offset | Size | Contents |
| --- | --- | --- |
| 0 | 1 | Flag byte with `0x80` set |
| 1 | 1 | How many levels to go up before this directory, 0 for a child of the current directory |
| 2 | rest | The compressed name (see below) |

A *file record* has the compressed name in its first part and a fixed tail
after it.

| Offset | Size | Contents |
| --- | --- | --- |
| 0 | 1 | Flag byte without `0x80` |
| 1 | length - 1 | The compressed name |
| length | 3 | Sector offset of the file from the start of the group, little-endian |
| length + 3 | 4 | Stored size in bytes, little-endian |
| length + 7 | 3 | Only when `0x40` is set: the unpacked size, little-endian |

A file record is therefore `length + 7` bytes long, or `length + 10` bytes
for a packed file. The 24-bit sector offset reaches 32 GiB, more than any DVD
holds, and the 24-bit unpacked size limits a packed file to 16 MiB.

The list is a walk of the directory tree in order. A directory record opens a
directory and the file records after it belong to it. The next directory
record either opens a child of that directory (its byte 1 is 0) or first
climbs the given number of levels and then opens a directory there. A small
example of the order:

```
[dir  up=0 "mdl"]            depth 0 -> enters mdl\
  [dir up=0 "chr"]           enters mdl\chr\
    [dir up=0 "pc"]          enters mdl\chr\pc\
      [file "C3shion00.chr"  sector, size]
      [file "C3shion01.chr"  sector, size]
    [dir up=1 "npc"]         climbs to mdl\chr\, enters mdl\chr\npc\
      [file ...]
[dir up=3 "pac"]             climbs to the root, enters pac\
...
00                           end of the list
```

Names are delta coded. `xglCdArcNameExpand(name, record)` applies one
compressed name to the name that the same buffer already holds.

- A count byte of 0 means that a complete name follows, ended by a zero byte.
  It replaces the old name.
- Any other count byte keeps the old name and overwrites part of it. The low
  four bits give the number of new characters, and the high four bits plus one
  give how many characters before the end of the old name the new characters
  start. Characters of the old name after the overwritten ones stay.

File names are coded against the previous file name of the same directory,
and directory names against the previous directory name at the same depth.
Names that differ in a few digits, such as `E3_CIT01.map` and `E3_CIT02.map`,
cost a count byte and one or two characters.

### Finding a file

`xglCdArcFileFind(slot, path)` looks a backslash-separated path up in one
slot.

1. It copies the path and cuts it at the last backslash into a directory part
   and a file name.
2. It hashes the directory part. The hash starts at `0x6F6E6558` (the bytes
   spell `Xeno`), and every character does `hash = hash * 8321 + c` (the code
   writes it as `(hash << 13) + hash + (hash << 7) + c`).
3. It looks for the hash in the slot's directory cache. On a hit, the cached
   offset into `xglCdDirectoryBuffer` is where the file records of that
   directory start.
4. On a miss it takes the next cache entry in turn, walks the directory list
   with `xglCdArcDirectoryWalk` and stores the offset it finds. When the walk
   fails, the file is not there.
5. It expands the file names of that directory one by one and compares each
   with the wanted name, length first. It stops at the next directory record
   or at the end of the list.
6. On a match it stores the sector offset, the stored size, the packed bit
   and the size in the slot and returns 1.

`xglCdArcDirectoryWalk(records, path)` counts the components of the path and
then follows the records. It keeps the names of all open directories in one
256-byte buffer, one start pointer per depth (up to 16 levels), and compares
the path with them component by component. When a branch of the tree no
longer matches, it skips that branch until a record climbs back to the matched
depth, and when a record climbs above the matched depth the search ends with
nothing found. When the whole directory part matches, it returns the record
after the matching directory record, which is the first file record of that
directory.

```mermaid
flowchart TD
    A["xglCdArcFileFind(slot, path)"] --> B["split at last backslash<br/>hash the directory part"]
    B --> C{"hash in the slot's<br/>directory cache?"}
    C -->|yes| D["start at cached offset"]
    C -->|no| E["xglCdArcDirectoryWalk"]
    E --> F{"directory found?"}
    F -->|no| Z["return 0"]
    F -->|yes| G["store offset in a cache entry"]
    G --> D
    D --> H["expand next file name"]
    H --> I{"same length and text?"}
    I -->|yes| J["store sector, sizes, packed bit<br/>return 1"]
    I -->|no| K{"next record is a file?"}
    K -->|yes| H
    K -->|no| Z
```

The cache `xglCdDirectoryCache` has room for 68 entries of 8 bytes (a hash
and an offset), and `xglCdDirectoryCacheInit` clears the first 64 of them.
It points slot 0 at entry 0, slots 1 and 2 at entry 50 and slot 3 at entry 63,
which suggests a plan of 50, 13 and 1 entries. It sets the usable count of
slot 0 to 1 and leaves the counts of the other slots at 0. With a count of 1
or 0, the lookup always tests and replaces the first entry of the slot, so in
this build each slot remembers only the directory it searched last. That still
helps, because loads tend to come in runs from the same directory, such as
all the motion packs of a place.

## From a path to a position

`xglCdGetFilePos(position, name, notify)` turns a path into a filled
`CdFilePosition` record. Every read and every size query goes through it.

1. A path that starts with `data\` loses those five characters. The function
   prints `**** replace path [old]->[new]` on the debug output when it does
   this, so the prefix is a left-over form of path that still works.
2. Unless the path starts with a backslash, every forward slash in it is
   changed into a backslash, in place.
3. The archive slots are searched in the order 0, 1, 3. On a hit, the path is
   replaced by the file name of that slot (`x3.00`, `x3.10` or `d.00`) and the
   medium of the slot is taken over. Slot 1 always gives `x3.10`, even when it
   holds `x3.20`, because that name only matters for host reads.
4. A path that starts with a backslash is a host path. The backslash is
   dropped and the medium becomes `CD_SOURCE_HOST` (1).
5. Otherwise a device path is built. For the disc it is a backslash, the
   name in capital letters and `;1`, the ISO 9660 form. For the host or the
   hard disk it is the head `gXglCdHddPathHeadText` (empty) and the name with
   forward slashes.
6. The callback is called with event 0, the original path and the current read
   tag, which lets a caller print or log the lookup.
7. The position is filled according to the medium.

| Medium | What happens |
| --- | --- |
| Disc, found in a slot | `lbn` is the sector of the group plus the file's sector offset. The stored size, the packed bit and the size come from the slot |
| Disc, not in a slot | Only while `LW.archive_init_active` is set: the drive is synchronised and `xglCdDiscFileLocate` (a Sony library routine) searches the ISO file system for the device path. The packed byte is set to 1 and the size is the stored size. At any other time the lookup fails |
| Host | `sceOpen(path, 1)` opens the file. Its size comes from `sceLseek` to the end, and the descriptor is kept in the record |
| Hard disk | The lookup always fails |

So in normal play the game can read only archive files and host files. The
loose files of the disc (`system.cnf` and the directory files) are reachable
only during the archive set-up and the disc check, which set
`LW.archive_init_active` around their reads. The overlays and the IOP modules
are loaded by the Sony loaders with their own paths.

The record `CdFilePosition` is `0x30` bytes.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `0x00` | `unsigned int` | `lbn` | First disc sector of the file |
| `0x04` | `unsigned int` | `stored_bytes` | Bytes on the medium |
| `0x08` | 28 bytes | | Not used by this code. The disc search `xglCdDiscFileLocate` is `sceCdSearchFile`, so the first `0x24` bytes are its file record `sceCdlFILE`: sector, size, a name of 16 bytes, a date of 8 bytes and a flag word |
| `0x24` | `unsigned char` | `readMedium` | 0 disc, 1 host, 2 hard disk |
| `0x26` | `unsigned char` | `packed` | Copy of the packed bit. No part of the read path tests it |
| `0x28` | `int` | `fileDescriptor` | Descriptor of an open host file |
| `0x2C` | `int` | `file_size` | The size the callers use |

Two small helpers sit on top. `xglCdCheckFile(path, record)` fills a record
with the dummy callback, closes the descriptor of a host file and returns 0,
or -1 when the file is missing. `xglCdGetFileSize(path)` returns the size or
-1. In `src/main/xglCdReadQueue.c`, `xglCdGetFileSizeForward` passes the call
on, and `xglCdGetAlignedFileSize` rounds the size up to whole sectors
(`0x800` bytes). The loaders use the aligned size to allocate a buffer before
they queue a read.

```mermaid
flowchart TD
    A["xglCdGetFilePos(position, name, notify)"] --> B{"starts with data\ ?"}
    B -->|yes| B2["drop the prefix, print replace path"]
    B -->|no| C
    B2 --> C["slashes to backslashes"]
    C --> D{"found in slot 0, 1 or 3?"}
    D -->|yes| E["medium of the slot<br/>name = archive file name"]
    D -->|no| F["medium = disc"]
    E --> G{"name starts with backslash?"}
    F --> G
    G -->|yes| H["host path, medium = host"]
    G -->|no| I["build ISO name or host name"]
    H --> J["notify(0, path, tag)"]
    I --> J
    J --> K{"medium"}
    K -->|"disc, in archive"| L["lbn = group sector + offset<br/>sizes from the slot"]
    K -->|"disc, loose file"| M{"archive_init_active?"}
    M -->|yes| N["search the ISO file system"]
    M -->|no| Z["return 0"]
    K -->|host| O["sceOpen, size from sceLseek"]
    K -->|"hard disk"| Z
    L --> Y["return position"]
    N --> Y
    O --> Y
```

## Reading a file

`xglCdReadFilePart(name, buffer, options, notify, offset, length)` is the only
read function of the library. `xglCdReadFile(name, buffer, options, notify)`
calls it with offset 0 and length -1, which means the whole file.

The fourth argument is a callback, or one of three selectors.

| Value | Name | Callback used |
| --- | --- | --- |
| 0 | `CD_NOTIFY_CURRENT` | The current callback `xglCdNotifyCallback`, set with `xglCdSetCallback` |
| 1 | `CD_NOTIFY_DUMMY` | `xglCdDummyCallback`, which ignores every event |
| 2 | `CD_NOTIFY_DEFAULT` | `xglCdDefaultCallback`, which also ignores every event |
| other | | The given function |

`xglCdSetCallback(value)` uses the same codes (0 default, 1 dummy, -1 keep, any
other value an address) and returns the old callback. Nothing in the game
calls it, so the current callback is always the default one.

The options are bit flags.

| Bit | Name | Meaning |
| --- | --- | --- |
| 1 | `CD_READ_ASYNC` | Start the read and return. When a read is already running or a queued read is being delayed, store the request in the low-level queue |
| 2 | `CD_READ_NO_EXTRACT` | Skip the final `extract` step |
| 4 | `CD_READ_WHILE_BUSY` | As the only option: read even though the library is busy |

A callback has the form `notify(event, value, tag)`. The third argument is the
read tag that was current when the read began.

| Event | Name | Value |
| --- | --- | --- |
| 0 | | The path, at lookup time |
| 1 | `CD_EVENT_SIZE` | The number of bytes that will be read, rounded up to sectors |
| 2 | `CD_EVENT_PROGRESS` | Bytes read so far, during a synchronous read |
| 3 | `CD_EVENT_PROGRESS_ASYNC` | Bytes read so far, during an asynchronous read |
| 4 | `CD_EVENT_DONE` | 0, or the number of queued requests still waiting |
| -2 | `CD_EVENT_READ_ERROR` | The error code of the drive or of the CRI layer |

The function works like this.

1. It resolves the callback selector.
2. An asynchronous request while a read is running, or while
   `LW.queuedReadDelay` is positive, is copied into the low-level queue with
   the current read tag. The function returns 0.
3. When the library is busy and the options are not exactly
   `CD_READ_WHILE_BUSY`, it returns `CD_READ_BUSY` (-3).
4. It looks the file up. A missing file returns -1.
5. The offset is added in whole sectors (`offset >> 11`). Any part of the
   offset below 2048 bytes is dropped, so callers pass sector-aligned offsets.
   A positive length replaces the stored size.
6. It sends `CD_EVENT_SIZE` and fills the driver state: callback, tag, the
   byte count rounded up to sectors, the buffer, the medium.
7. A disc read starts through the CRI handle (seek to the sector, start
   reading the sector count) or, before the handle exists, with `sceCdRead`.
   An asynchronous read sets the state to `CD_STATE_ASYNC_READ` and returns the
   file size. A synchronous read sets `CD_STATE_SYNC_READ`, waits while it
   reports progress (with the CRI handle it also runs `ADXM_ExecMain` in the
   loop to keep audio going), and on a read error sends event -2 and starts
   the read again.
8. A host read seeks to the start sector in steps of at most `0x40000000`
   bytes, because `sceLseek` takes a 32-bit offset. An asynchronous host read
   returns there. A synchronous one reads chunks of 64 KiB
   (`CD_FILE_CHUNK_BYTES`) and starts the whole request again when a chunk
   fails. After the last chunk the rest of the last sector is padded and the
   file is closed.
9. Unless `CD_READ_NO_EXTRACT` is given, `extract` runs. It sends
   `CD_EVENT_DONE`, sets the state to idle and returns the file size rounded
   up to whole sectors.

The padding of a host file fills the bytes after the end of the data up to
the next sector boundary with falling values: the first padding byte holds the
number of padding bytes, the next one that number minus one, down to 1. The
data in the buffer then always ends on a sector boundary, as it would for a
disc read.

`extract(destination, source, count)` copies words from the source to the
destination, but only when the two addresses differ. Both are set to the
caller's buffer, so the step does nothing in this game. Files are not
unpacked by the read path. Packed data is unpacked later by the code that
needs it, through the XC decoders (see [Packed XC blocks](#packed-xc-blocks)).

| Result | Meaning |
| --- | --- |
| A positive multiple of 2048 | A synchronous read finished, this is the file size rounded up to sectors |
| The file size | An asynchronous read was started |
| 0 | The request was queued |
| -1 | The file was not found |
| -3 | The library was busy |

```mermaid
sequenceDiagram
    participant Caller
    participant Read as xglCdReadFilePart
    participant Pos as xglCdGetFilePos
    participant Drive as CRI handle or sceCdRead
    Caller->>Read: name, buffer, options, notify
    alt async and library busy
        Read->>Read: copy into LW.readQueue
        Read-->>Caller: 0
    else busy and not WHILE_BUSY
        Read-->>Caller: -3
    else
        Read->>Pos: look the path up
        Pos-->>Read: sector, sizes, medium
        Read->>Caller: notify(1, size)
        Read->>Drive: start the read
        alt async
            Read-->>Caller: file size
        else sync
            loop until done
                Read->>Caller: notify(2, bytes)
            end
            Read->>Caller: notify(4, 0)
            Read-->>Caller: size in whole sectors
        end
    end
```

## The driver state and the per-frame service

All state of the library lives in `LW` (type `CdDriverState`, `0x4040` bytes at
`0x897588`). One function, `xglCdControlThread`, advances it once per frame.
`xglSleep` in `src/main/control_entry.c` is the frame wait of the whole game,
and it calls `xglRenderFrame`, `xglCdControlThread` and `xglStudioUpdate` in
this order.

| Offset | Field | Meaning |
| --- | --- | --- |
| `0x00` | `active_file_descriptor` | Descriptor of the host file being read, -1 when none |
| `0x04` | `write_cursor` | Where the next host chunk goes |
| `0x08` | `remaining_bytes` | Host bytes still to read |
| `0x0C` | `read_poll_mode` | Medium of the active read |
| `0x10` | `completion_callback` | Callback of the active read |
| `0x14` | `callback_argument` | Read tag of the active read |
| `0x1C` | `disk_state` | Disc identification state |
| `0x1D` | `disk_flags` | Which story groups the disc holds |
| `0x20` | `extract_source` | The buffer |
| `0x24` | `extract_destination` | The buffer again |
| `0x28` | `extract_byte_count` | Bytes to read, rounded up to sectors |
| `0x30` | `threadActivity` | What the library is doing, see below |
| `0x31` | `spindle_control` | Spindle setting passed to `sceCdRead` (0) |
| `0x32` | `search_layer` | Cleared at start-up and not used otherwise |
| `0x33` | `dual_layer_disc` | Cleared at start-up and not used otherwise |
| `0x34` | `power_off_pending` | Cleared at start-up and not used otherwise |
| `0x35` | `archive_init_active` | 1 while loose ISO files may be looked up |
| `0x36` | `queuedReadDelay` | Frames until queued reads may start again |
| `0x3E` | `queue_cursor` | Index of the next queued request |
| `0x3F` | `queue_tail` | Index where the next request is stored |
| `0x40` | `readQueue[32]` | The low-level queue, `0x80` bytes per request |
| `0x1040` | | `0x3000` bytes that this code does not use |

The fields `search_layer`, `dual_layer_disc` and `power_off_pending` are
written at start-up only and nothing reads them. Their roles are therefore
not known from this game. The names describe a dual-layer and power-off
handling that the library does not contain.

The byte `threadActivity` has four values. The source reaches the same byte a
second time under the name `xglCdStreamsActive` (its address is `LW + 0x30`),
so `xglCdGetServicePending` returns this state and `xglCdServiceIfPending`
tests it.

| Value | Name | Meaning |
| --- | --- | --- |
| 0 | idle | Nothing is active |
| 1 | `CD_STATE_SYNC_READ` | A synchronous read runs inside `xglCdReadFilePart` |
| 2 | `CD_STATE_ASYNC_READ` | An asynchronous read is running and is advanced by `xglCdServiceRead` |
| 3 | `CD_STATE_STREAM` | Defined, but nothing in this game sets it. `xglCdControlThread` turns any such value back to idle |

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> SyncRead: xglCdReadFilePart without ASYNC
    SyncRead --> Idle: CD_EVENT_DONE
    Idle --> AsyncRead: xglCdReadFilePart with ASYNC
    AsyncRead --> AsyncRead: done, next low-level request starts
    AsyncRead --> Idle: done, low-level queue empty
    SyncRead --> Idle: xglCdReadCancel
    AsyncRead --> Idle: xglCdReadCancel
```

### The low-level queue

When an asynchronous read is asked for while the library is busy,
`xglCdReadFilePart` stores it in `LW.readQueue` and returns 0. A request keeps
the buffer, the offset, the length, the callback, the read tag of that moment
and a copy of the path.

| Offset | Field | Meaning |
| --- | --- | --- |
| `0x00` | `transferBuffer` | Destination |
| `0x04` | `file_offset` | Byte offset in the file |
| `0x08` | `length` | Byte count, or -1 for the whole file |
| `0x0C` | `completion_callback` | Callback of this request |
| `0x10` | `tag` | Read tag to restore when the request starts |
| `0x14` | `name` | Path, up to `0x6C` bytes with its terminator |

`LW` has room for 32 requests (`CD_QUEUE_SIZE`). The two indices are wrapped
with the mask `0x7F`, as if there were 128, so more than 32 waiting requests
would write past the queue into the unused part of `LW`. In practice the
channel queue described below feeds the library one request at a time, and
this queue only catches the overlap of two readers.

`xglCdStartQueuedRead` starts the oldest waiting request: it restores the tag
and calls `xglCdReadFilePart` in asynchronous mode. `queue_next` ends one
asynchronous read. It calls the callback of the finished read with
`CD_EVENT_DONE` and the number of requests still waiting, sets the state to
idle and starts the next one.

### One step of the service

`xglCdControlThread` does four things on every frame.

1. It counts down `xglClockRefreshCountdown`, which limits how often the
   real-time clock is read (see [The real-time clock](#the-real-time-clock)).
2. When `LW.queuedReadDelay` is positive, it counts it down, and when it
   reaches zero it starts the oldest waiting low-level request.
3. In `CD_STATE_ASYNC_READ` it calls `xglCdServiceRead`. Idle and synchronous
   states need nothing. Any other value is reset to idle.
4. It clears the byte `xglCdServiceActive`.

`xglCdServiceRead` advances the active asynchronous read by one step. For a
disc read it reports the position with event 3, and when the CRI layer (or
the drive, before the handle exists) is done, it runs `extract` and
`queue_next`. With the CRI handle it also calls `ADXM_ExecMain` on every
step. When `queue_next` finds nothing to start after a plain `sceCdRead`, the
drive is paused. For a host file one chunk of at most 64 KiB is read per step.
After the last chunk the sector is padded, the file is closed and
`queue_next` runs. A failed chunk only moves the cursor of the low-level
queue one place back, and the read state stays as it is.

The byte `xglCdServiceActive` limits the progress event to one per frame.
`xglCdServiceRead` sets it when it returns and skips the progress callback
while it is set. Many places in the game wait with a tight loop of the form
`while (xglCdServiceIfPending() != 0) {}` (26 such loops in the source), and
`xglCdServiceIfPending` calls `xglCdServiceRead` as long as a read is active.
Thanks to the byte, the callback sees one progress event per frame, while the
loop still runs every waiting request to its end.

```mermaid
flowchart TD
    A["xglCdControlThread, once per frame"] --> B["count down the clock refresh"]
    B --> C{"queuedReadDelay > 0?"}
    C -->|yes| D["count down<br/>at zero start the oldest queued read"]
    C -->|no| E{"threadActivity"}
    D --> E
    E -->|"async read"| F["xglCdServiceRead"]
    F --> G{"medium"}
    G -->|disc| H{"CRI or drive done?"}
    H -->|no| Z["clear xglCdServiceActive"]
    H -->|yes| I["extract, queue_next"]
    G -->|host| J["sceRead one chunk of up to 64 KiB"]
    J --> K{"file complete?"}
    K -->|no| Z
    K -->|yes| I
    I --> Z
    E -->|"idle or sync"| Z
    E -->|other| R["reset to idle"]
    R --> Z
```

### The read delay

`LW.queuedReadDelay` holds back queued reads for a number of frames. While it
is positive, every asynchronous request goes to the low-level queue even when
the drive is free, and `xglCdControlThread` releases the queue when the count
runs out. `xglCdSetReadDelay(frames)` raises the delay to the given value when
it is larger. The script native `waitRead` (in `src/main/scriptStoredValue.c`,
listed in the native table of `src/main/sbRuntimeNatives.c`) calls it with its
first argument, 30 frames by default, so a script can keep the drive quiet
for that many frames. The
script natives are described in [natives.md](../scripting/natives.md).

### Cancelling

`xglCdReadCancel(immediate)` drops all requests of the low-level queue and
stops the active read. A disc read is stopped with `ADXF_StopNw` (when
`immediate` is set) or `ADXF_Stop` when the CRI handle is open, and with
`sceCdBreak` and `sceCdPause` otherwise. A synchronous host read has its
remaining count cleared, and an asynchronous one has its descriptor closed.
The state then becomes idle. Its only caller is `xglCdReadQueueDrop` (see
below).

## The channel read queue

The game seldom calls `xglCdReadFile` directly. Most loads go through the
queue of `src/main/xglCdReadQueue.c`, which has three channels with room for
64 requests each (`CD_READ_QUEUE_SIZE`). The queue lets many parts of the game
ask for files in the same frame, gives the channels a fixed priority, and
tells each requester when its own file has arrived. It runs on top of the
library: it starts one asynchronous read at a time and starts the next one
from the completion callback of the previous one.

A request is a `CdFileRequest` of `0x74` bytes, defined in
`include/main/xglCdReadQueue.h`.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `0x00` | `int` | `channel` | Channel 0, 1 or 2 |
| `0x04` | `const char *` | `path` | Path of the file, only read while the request is added |
| `0x08` | `void *` | `fileBuffer` | Destination |
| `0x0C` | function pointer | `callback` | Called with the request when the file has arrived |
| `0x10` | `int` | `callbackParam` | A free word for the requester |
| `0x14` | `int` | `requestFlags` | Copy of the load flags of the key loader |
| `0x18` | `int` | `requestKey` | Resource key of the file, 0 for a plain path |
| `0x1C` | `int` | `ownerBuffer` | The destination again, set by the key loaders |
| `0x20` | function pointer | `completionCallback` | The requester's own callback, called by the key loaders' handlers |
| `0x24` | `char[80]` | `name` | Copy of the path |

The queue proper is `gXglCdReadQueue[3][64]` (at `0x552118`), with a head, a
tail and a count per channel in three small arrays. The count of a channel
includes the request that is being read, which stays in the queue until its
completion has been handled.

### Adding a request

A requester clears a `CdFileRequest` on its stack with
`xglCdFileRequestClear`, fills the fields it needs and calls
`xglCdReadRecordPrepare`. That function copies the path into `name` (at most
79 characters and a terminator), asks for the file size, and returns 0 when
the file does not exist. Otherwise it passes the request to
`xglCdReadQueueAdd`, which does the following.

1. It refuses the request (returns 0) when the channel already holds 64.
2. It copies the whole request into the tail entry of the channel, so the
   caller's copy can go away, and advances the tail with a wrap at 64.
3. When the three channels together now hold fewer than two requests, the
   queue was empty before, so it calls `xglCdReadQueueService` to start the
   read at once.
4. It returns 1.

`xglCdReadRecordAllocate` is the variant that also provides the buffer. It
takes the file size rounded up to sectors, allocates a block of that size
from the memory pool with `poolBlockAlloc`, queues the read into it and
returns the block. When the queue refuses the request, the block is freed
again and the result is 0.

### Starting and finishing reads

`xglCdReadQueueService` starts the next read. It looks at the channels in the
order 2, 0, 1 and starts the first one that has a waiting request with
`xglCdReadChannelNext`. That function sets the library's read tag to
`channel << 16 | slot`, calls `xglCdReadFile(name, buffer, CD_READ_ASYNC,
xglCdReadQueueComplete)` and advances the head of the channel.

`xglCdReadQueueComplete` is the callback for all queue reads. It ignores
every event below 4. On `CD_EVENT_DONE` it splits the tag back into the
channel and the slot, calls the `callback` of that request with the address of
the queued copy, lowers the count of the channel by one, and calls
`xglCdReadQueueService` to start the next read. Because the head is advanced
when a read starts and the count is lowered when it ends, the requests of a
channel that are still waiting are the ones from the head on, after the one
that is being read.

The channels are used by the game as follows. The table lists the callers
that this page traced.

| Channel | Priority | Used for |
| --- | --- | --- |
| 2 | first | Sound streams and banks loaded by `src/main/gameLoopRuntime.c` (for example the `snd\dat\*.dap` files), the scene resource lists (`cf\NNNN.t`), the resident files loaded at boot by `src/ov01/logo.c`, and the reads of `src/main/optionsSceneReturn.c` |
| 0 | second | General loads: the map of a place, the models and motion packs of a scene, effects, menu files |
| 1 | last | Reads of `src/main/messageRuntime.c` whose script asks for channel 1 (its natives take channel 0 or 1 from an argument), and the reload of slot 1 by `gameStartPlaceMusic` |

The order of the service means that a sound file or a scene list is never
held up behind a run of model loads, and reads on channel 1 only use the drive
when nothing else waits.

```mermaid
sequenceDiagram
    participant Req as Requester
    participant Q as gXglCdReadQueue
    participant Lib as xglCdReadFile
    participant Svc as xglCdControlThread
    Req->>Q: xglCdReadRecordPrepare(request)
    Q->>Q: copy into channel tail, count + 1
    alt queue was empty
        Q->>Lib: xglCdReadChannelNext: tag = channel, slot
        Lib-->>Q: read started, async
    end
    loop every frame
        Svc->>Lib: xglCdServiceRead
    end
    Lib->>Q: xglCdReadQueueComplete(4, value, tag)
    Q->>Req: request.callback(request)
    Q->>Q: count - 1
    Q->>Lib: start next: channel 2, then 0, then 1
```

### Asking, waiting and dropping

`xglCdReadQueuedCount(channel)` returns the count of one channel for the values
0 to 2, and the sum of all three for any other value. Callers use 3 for "all
channels".

`xglCdReadQueueContains(channel, key)` returns 1 when a waiting request of the
channel (or of any channel, for 3) carries the given non-zero key. The request
that is being read is not looked at. The scene loaders use it to avoid asking
twice for the same file.

`xglCdWaitQueueDrain(channel, debugPrint, callback)` waits until the channel
(or all channels, for 3) is empty. On every turn it calls the callback with
the remaining count when one is given. With `debugPrint` set it prints the
count with `xglFontDebugPrintf(0xF0, 0x20, "%2d")` and waits a whole frame
with `xglSleep`, so the screen keeps being drawn. Without it, it only calls
`xglCdControlThread` in a tight loop. The scene entry waits for channel 0 with
the frame wait, the boot code of `src/ov01/logo.c` waits for all channels, and
many menus and screens wait for channel 0 in a tight loop after they have
queued their files.

`xglCdReadQueueDrop(channel)` throws away the waiting requests of one channel
(0 to 2) or of all three (3) by setting the head to the tail and the count to
0, then cancels the active read with `xglCdReadCancel(1)`. It returns the
number of dropped requests. The end of a scene in `src/main/gameScene.c`
drops all channels this way. A dropped request never calls its callback.

`xglCdReadQueueClear` clears the queue and the three index arrays completely.
The game reset in `src/main/gameLoop.c`, the boot screens, the battle and
minigame set-up, `src/main/dataMode.c` and the test screens call it.

## The event read ring

`src/main/xglCdReadRing.c` streams the blocks of a real-time event file
through four buffers. Its state lives in the block-stream object
`gXevDesc` (at `0x3E7300`), which belongs to the event
player described in [cutscenes.md](../scripting/cutscenes.md). Only the
fields this file uses are listed here.

| Offset | Field | Meaning |
| --- | --- | --- |
| `0x1800` | `slotBuffers[4]` | The four ring buffers |
| `0x1810` | `fileName` | Path of the event file |
| `0x18D0` | `stream` | The loaded header of the event file. Its word at `+0x14` (`readRingSize`) is the size of the block area |
| `0x18D4` | `currentActorRecord` | The ring only reads ahead while this is set |
| `0x3F00` | `readSlotNumber` | The buffer read last, 0 to 3 |
| `0x3F04` | `lastPolledSlot` | The buffer the event player has reached |
| `0x3F08` | `readStage` | 0 idle, 1 block head being read, 2 next read requested |
| `0x3F18` | `readPosition` | File offset of the next block |

The event viewer of `src/main/EventViewer.c` gives the ring the four fixed
buffers `0x980000`, `0x9C0000`, `0xA00000` and `0xA40000` with
`xglCdSetReadBuffers`, 256 KiB apart. The event player in
`src/main/XenoActorEvent.c` calls `xglCdServiceSlotRead` and
`xglCdPollRead` once per frame.

The event file starts with a header of `0x1800` bytes and continues with a run
of blocks. Every block starts with a small header whose word at `+0x0C` is a
length, and the whole block is that length plus `0xB0` bytes. A block is
read in two steps.

1. `xglCdPollRead` notices that the next buffer is free (the player has not
   reached it yet) and that the library is idle, and sets `readStage` to 2
   through `xglCdQueueSlotRead` (the symbol `xglCdPendingReadStage` is the
   address of that field).
2. `xglCdServiceSlotRead` sees stage 2 and calls `xglCdIssueSlotRead`. It moves
   to the next buffer and reads the first 2048 bytes at `readPosition`, which
   bring in the block header. The stage becomes 1.
3. On a later frame, when the library is idle again, `xglCdServiceSlotRead`
   reads the whole block (length plus `0xB0` bytes) into the same buffer,
   moves `readPosition` past it and sets the stage to 0.
4. When `readPosition` passes `0x1800 + readRingSize` it wraps back to
   `0x1800`, so the blocks of an event file are read in a loop.

All ring reads are asynchronous, use the callback `xglCdRingReadNoNotify`
and bypass the channel queue. Offsets that are not multiples of 2048 lose
their low bits in `xglCdReadFilePart`, so the block sizes of an event file
are expected to keep every block on a sector boundary.

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Requested: xglCdPollRead, next buffer free
    Requested --> HeadRead: xglCdIssueSlotRead<br/>read 2048 bytes
    HeadRead --> Idle: library idle<br/>read length + 0xB0 bytes<br/>advance readPosition
    Idle --> Idle: readPosition past the end<br/>wrap to 0x1800
```

## Disc identification and disc change

`xglCdDiskCheck` tells the game which disc is in the drive. It keeps its
state in `LW.disk_state` (0 unknown, 1 identified, 2 tray changed) and its
result in `LW.disk_flags`.

| Result | Name | Meaning |
| --- | --- | --- |
| 1 | `CD_DISC_FLAG_ARC10` | Disc 1: `x3.10` is present |
| 2 | `CD_DISC_FLAG_ARC20` | Disc 2: `x3.20` is present |
| 0 | | No disc |
| -1 | `CD_CHECK_UNSUPPORTED` | A disc that is not this game |
| -2 | `CD_CHECK_SHELL_OPEN` | The lid is open, or the disc was changed |
| -3 | `CD_CHECK_NOT_READY` | The drive is still busy |

While the disc is not identified, every call does the following.

1. When the tray status is "open", the state is cleared and the result is -2.
2. `sceCdDiskReady(1)` must report 2 (ready). Otherwise the result is -2 when
   the state was "tray changed" or the drive reports 6 with a closed lid, and
   -3 in the other cases.
3. The disc type must be 20, a PlayStation 2 DVD. Type 0 (no disc) gives 0.
   Other types give -3 while the drive is still detecting (below 5) and -1
   after that.
4. With `LW.archive_init_active` set, it asks for the sizes of `x3.10` and
   `x3.20`. A size between 1 and `0x10000` sets flag 1 or flag 2. No flag means
   -1.
5. It waits for the library, reads the first sector of `system.cnf` to
   `0x00A7F800` (just below the overlay area), finds the first backslash and
   checks that the third character after it is `U`. That is the `U` of
   `SLUS`, so only the North American discs are accepted. Otherwise the result
   is -1.
6. The state becomes "identified" and the flags are returned.

Once the disc is identified, a call only checks the tray. When
`xglCdTrayCheck(2)` (a Sony library routine) fails or reports that the tray
moved, the state becomes "tray changed" and the result is -2. When the lid is
open, the state is cleared and the result is -2. Otherwise the stored flags
are returned again.

```mermaid
stateDiagram-v2
    [*] --> Unknown
    Unknown --> Unknown: lid open, not ready,<br/>wrong disc type or region
    Unknown --> Identified: DVD, x3.10 or x3.20 found,<br/>SYSTEM.CNF names SLUS
    Identified --> Identified: tray unchanged,<br/>returns the flags
    Identified --> TrayChanged: tray moved
    Identified --> Unknown: lid open
    TrayChanged --> Unknown: next check with<br/>the lid open
    TrayChanged --> Identified: disc checked again
```

The title screen (`src/ov01/title.c`) calls `xglCdDiskCheck` until it sees
disc 1 or disc 2. The disc change screen in `src/main/game_movie.c` runs when
the story moves to the other disc. It shows the picture loaded from
`mnu\diskchg.bin`, calls the check every frame, and when the expected disc is
in place it runs `xglCdArcReset`, which reloads the directories so that slot 1
now holds the other story group. `src/main/dataMode.c` does the same for
its own disc request. The screens themselves are described in
[cutscenes.md](../scripting/cutscenes.md) and
[title-and-boot.md](../game/title-and-boot.md).

## Overlays and IOP modules

### Overlays

The executable loads one of three overlays at `0x00A80000`. `OV01` holds the
logo and title screens, `OV02` the battle system, `OV04` a minigame. `OV01`
is also linked into the executable at the same address (its section of
`0x5570` bytes is part of the main file), so the game can show the logo
before any overlay has been read.

`xglCdLoadOverlay(n)` loads overlay `n`.

1. When `n` is the overlay already loaded (`xglCdLoadedOverlay`), it returns.
2. It builds the path from `cdrom0:\` and `OV00.OVL;1` and writes the two
   digits of `n` over the `00`.
3. It clears the `0x80000` bytes from `0xA80000`, flushes the data cache and
   the instruction cache (`FlushCache(0)` and `FlushCache(2)`), loads the ELF
   file with `xglCdSifLoadOverlayElf` (a Sony library routine) until that
   returns 0, and flushes the caches again.

`gameBootAndScreenLoop` in `src/main/control_entry.c` shows how the overlays
are used. After the boot it loads overlay 1 and runs the logo. Then it loops:
it loads overlay 1 and calls `Title`. `Title` returns an address whose top
byte names an overlay. The loop loads that overlay and calls the address in
the low 24 bits. The title returns only two such addresses: `Game`, which
starts a session, and the Data mode of its third entry (see
[Title and boot](../game/title-and-boot.md)). The minigame is started from
inside a session. `minigameRun` in `src/main/gameLoop.c` loads overlay 4, calls one
function inside it at `0xAA0C30`, and then loads overlay 2 again, and the battle test screen in `src/main/Gtest.c` loads overlay 2.
The overlays themselves are described in [title-and-boot.md](../game/title-and-boot.md)
and on the battle pages.

### IOP modules

`xglCdSifLoadModule(name, arguments)` loads one IOP module from the disc. It
builds `cdrom0:\IOP\`, the name in capital letters and `.IRX;1`, measures the
argument list (a list of strings that ends with two zero bytes), and calls the
Sony loader. `InitializeSystem` loads the modules in this order.

| Order | Module | Arguments | Role |
| --- | --- | --- | --- |
| 1 | `sio2man` | none | Serial bus of the pads and memory cards |
| 2 | `mcman` | none | Memory card manager |
| 3 | `mcserv` | none | Memory card server |
| 4 | `padman` | none | Pad manager |
| 5 | `libsd` | none | Sound processor library |
| 6 | `sdrdrv` | none | Sound RPC driver |
| 7 | `cri_adxi` | `sdinit=0`, `spucore=2` | CRI ADX streaming on the IOP |
| 8 | `sndfi` | none | The game's sound driver |
| 9 | `iopsub` | none | A game module on the IOP |

Between `sdrdrv` and `cri_adxi` the sound client is started
(`soundIopDriverStart`, then `soundIopParam(1, 0x8000, 0)`). The roles in the
table follow from the module names and from how the game talks to them, which
[runtime-libraries.md](runtime-libraries.md) and [audio.md](audio.md)
describe.

## The real-time clock

The clock functions of `src/main/xgl_cd.c` read the date and time of the
console. They are kept with the file library because the Sony drive library
provides the clock. `xglClockReadBcd(clock)` reads the 8-byte BCD record with
the drive library's clock call when `xglClockRefreshCountdown` has run out,
and after a good read sets the countdown to 10. `xglCdControlThread` lowers
the countdown once per frame, so the clock is read at most every ten frames
and the cached record is used in between. The record is converted into the
`XglClock` fields: the year (BCD plus 2000), month, day, hour, minute and
second.

`xglClockRead` tries up to 20 times and waits for a vertical blank between
tries. `xglClockDayTime2UInt` turns a date into the number of seconds since
2000-01-01 00:00:00 with a table of month offsets (`monthday`) and a leap year
count, and `xglClockUInt2DayTime` turns such a number back into a date. The game
measures play time with these numbers: it keeps the start time of the game
in seconds and shows the current time minus that value as the play time.
The memory card code also stamps its records with them. See
[save-data.md](save-data.md).

## Packed XC blocks

About one file in seven of the discs (2,300 of 15,225: every `.chr`, `.sme`,
`.wpn`, `.map` and `.xep` file and two `.bin` files) starts with a small
envelope that the code calls an XC block (the assert text of the file names it
`xc_decode.euc.c`). The byte layout of the container, with the counts of every
file kind, is on [Scripts and archives](../formats/scripts-and-archives.md). The
envelope tells where the useful data starts and whether that data is stored
as it is or packed with one of the LZ codings of
`src/main/xc_decode.c`. Many loaders open their files through it: the
character and model loaders, the stage loader, the battle model loader of
`OV02`, the minigame actor loader of `OV04`, the menu background and the
skill board background described below.

The envelope header has this layout (`XcBlockEnvelope` in
`src/main/xc_decode.c`).

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `0x00` | `u16` | `magic` | `0x6358`, the characters `Xc` in memory order |
| `0x02` | `u16` | `version` | The coding, see the table below |
| `0x04` | `s32` | `copyLength` | Size of the unpacked data |
| `0x08` | 4 bytes | | The stored size of the data (the header size plus this value is the file size). Not used by this code |
| `0x0C` | `s16` | `useLongForm` | The number of sections of the file, 1 to 5, or 0. The code only tests it: non-zero means the data starts at `0x40`, zero that it starts at `0x10` |
| `0x0E` | 2 bytes | | The tag `Xp` (`0x7058`) when section names follow. Not used by this code |
| `0x10` | | | Data of the short form, or the names of the sections (`pxy`, `txy` and so on, each ended by a zero byte) in the `0x30` more header bytes of the long form |
| `0x40` | | | Data of the long form |

Every stored file of the discs has the long form with the 64-byte header. Only
the 72 event packs (`.xep`) have the 16-byte header, and they are not read
through this code at all (see [Unpacking](#unpacking)).

| Version | Name in the source | Coding |
| --- | --- | --- |
| `0x0001` | `XC_VERSION_COPY` | Stored. The data is copied as it is |
| `0x0101` | `XC_VERSION_LZ_12BIT` | LZ with 12-bit distances |
| `0x0201` | `XC_VERSION_LZ_12BIT_B` | The same LZ with 12-bit distances |
| `0x0301` | `XC_VERSION_LZ_16BIT` | LZ with 16-bit distances |
| `0x0401` | `XC_VERSION_LZ_TWO_BIT` | Both forms mixed, chosen by a second flag bit |

`xcLocatePayload(&payload, block)` is the common way in. It asserts when the
block address is 0, sets `payload` to 0 and returns 0 when the magic is
wrong, and otherwise sets `payload` to the start of the short or long form
data. It returns 1 only for version 1, which means "the data can be used in
place". Most loaders give up when the result is 0, so the files they open
this way are stored files. The two menu backgrounds below do not test the
result.

The stored data of most files starts with a table of section offsets. Each
section has a pair of words: an offset from the start of the data, and the
size of the section in bytes. The loaders only test the second word: zero
means the section is absent (an empty section still has an offset). `XcPayloadLinks` in
`include/main/xc_decode.h` gives five such pairs, and each loader reads as
many as its file kind has. The two menu background files, for example, have a
model in the first section and its texture in the second.

```
XC block with a stored payload (version 1, long form)

+0x00  63 58            magic "Xc"
+0x02  01 00            version 0x0001
+0x04  nn nn nn nn      copyLength
+0x08  nn nn nn nn      stored size
+0x0C  02 00            useLongForm = section count (here 2)
+0x0E  58 70            "Xp"
+0x10  "pxy\0txy\0" ...   section names, zero filled up to 0x40
+0x40  +--------------------------------------+  payload (what xcLocatePayload returns)
       | firstOffset   | firstSize            |
       | secondOffset  | secondSize           |
       | ... up to five pairs                  |
       +--------------------------------------+
       | section data at payload + offset      |
       +--------------------------------------+
```

### Unpacking

`xcBlockDecode(request)` unpacks a whole block. The request is an
`XcStream`: source address, length, destination address, an extra word that
is passed through without use (`unk_0C`), and the count of bytes written,
which the function fills in. It checks the magic (0 on a mismatch), finds the
data with `xcLocatePayload`, takes the unpacked size from the header, and
calls the decoder of the version. An unknown version returns 0. The only
caller is `slotZeroLoadDecode` in `src/main/stageState.c`, which unpacks the
map of a place (see [Loading a place](#loading-a-place)).

The event packs do not come this way although they carry the same magic and
the 16-bit coding. `xevResourceStreamLoad` in
`src/main/XenoActorEvent_ReadItem.c` unpacks them with a decoder of its own
(`xevResourceLzssUnpack`), which starts at offset 16 of the file and can stop
and resume, so that a pack is read and unpacked in chunks (see
[Cutscenes](../scripting/cutscenes.md) and [Scripts and archives](../formats/scripts-and-archives.md)).

All three LZ decoders read a flag byte and use its eight bits from the
highest down. A set bit means "copy the next source byte". A clear bit starts
a copy of earlier output. The decoders run until they meet the end code and
then store the number of bytes they wrote. They do not check the length from
the header.

| Coding | Copy item | Length | Distance back | End code |
| --- | --- | --- | --- | --- |
| 12-bit | 2 bytes: `LLLLDDDD DDDDDDDD` | `L + 3` (3 to 18) | `D` (1 to 4095) | `D = 0` |
| 16-bit | 3 bytes: count, then distance low and high | `count + 1` (2 to 256) | `D + 1` (1 to 65536) | `count = 0` |
| Two-bit, type bit set | 2 bytes as in the 12-bit coding | `L + 3` | `D + 1` (1 to 4096) | none |
| Two-bit, type bit clear | 3 bytes as in the 16-bit coding | `count + 1` | `D + 1` | `count = 0` |

In the two-bit coding a clear flag bit is followed by a type bit from the
same flag byte. A set type bit selects the short form, a clear one the long
form. The decoder takes the type bit by shifting the flag byte and lowering
the bit counter once more. When the copy marker is the last bit of a flag
byte, the counter steps past its end value, so a correct stream never puts a
copy marker in that position. None of the 404 packed maps of the discs does.
Thirty of them have their end code there, which the decoder handles. The copy loops go byte by byte from the
output, so a distance shorter than the length repeats the last bytes, the
usual way of coding runs in LZ.

```mermaid
flowchart TD
    A["read flag byte"] --> B{"next bit set?"}
    B -->|yes| C["copy one source byte"]
    B -->|no| D{"coding"}
    D -->|"12-bit"| E["read 2 bytes<br/>length = L + 3, distance = D"]
    D -->|"16-bit"| F["read count, 16-bit distance<br/>length = count + 1, distance + 1"]
    D -->|"two-bit"| G{"type bit set?"}
    G -->|yes| E2["2-byte form, distance + 1"]
    G -->|no| F
    E --> H{"end code?"}
    F --> H
    E2 --> I["copy length bytes<br/>from output - distance"]
    H -->|yes| Z["store bytes written, return 1"]
    H -->|no| I
    C --> J{"eight bits used?"}
    I --> J
    J -->|no| B
    J -->|yes| A
```

## Resource keys

### Keys and key records

A resource key is a 32-bit number that names one file. The bits
`0x7FFF0000` select a key record and the low 16 bits select an entry of the
record's name table. The record `0x02000000` is the table of the playable
character models in `mdl\chr\pc\`, for example, and the key `0x02000001` is
its first entry, `C3shion00`. A key of 0 means "no file" everywhere.

`src/main/xc_decode.c` holds the 38 key records (`XC_KEY_RECORD_COUNT`) in
`gXcKeyRecords` at `0x3DFE78`.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `0x00` | `u32` | `key` | The table id, high 16 bits only |
| `0x04` | `const char **` | `indexedTable` | Name table. Entry 0 is the folder of the record, entries from 1 on are file names |
| `0x08` | `const char *` | `suffix` | Extension added after the name, often empty |
| `0x0C` | `s16` | `maxIndex` | Highest index accepted |
| `0x0E` | 2 bytes | | Not used |
| `0x10` | `s32` | `appendText` | Non-zero: the language folder is inserted after the record's folder |

The name tables are arrays of string pointers in `src/main/xc_decode.c`. The
strings themselves sit in the large string pool of
`src/main/characterResourceTable.c` (and two of them, `cf\` and `.sb`, in
`src/main/poolBlock.c`).

### From a key to a path

`xcKeyBuildFilePath(buffer, key)` finds the record of the key, refuses an
index above `maxIndex`, and builds the path from four parts.

1. The record's folder, entry 0 of the name table.
2. The language folder, only when `appendText` is set (see
   [Language folders](#language-folders)).
3. The name at the key's index.
4. The record's suffix.

So the key `0x02000001` becomes `mdl\chr\pc\C3shion00.chr` and the key
`0x09000004` becomes `mnu\us\menutext.txd`. It returns the buffer, or 0 for a
key of 0, an unknown table or an index out of range.

`xcKeyBuildNamedPath(buffer, key, name)` does the same with a name that the
caller gives in place of the table entry. Only the table bits of the key
matter. This is how the game reaches files that are numbered rather than
listed: the scene resource lists are read as
`xcKeyBuildNamedPath(path, 0x01020000, "0123")`, which gives
`cf\us\0123.t`, and the script of a place comes from the record
`0x06000000` as `cf\us\0123.sb`.

The other functions of the key table are small.

| Function | What it does |
| --- | --- |
| `xcKeyRecordName(key)` | Returns the table entry of the key (the bare name, without folder and suffix), or 0 |
| `xcKeyRecordSuffix(key)` | Returns the suffix of the record, or 0 |
| `xcKeyFindByName(name, table)` | Searches entries 1 up to `maxIndex - 1` of one record (or of all records when `table` is 0) for an exact name and returns its key. The name `NULL`, in any case, gives 0 |
| `xcKeyRecordBaseName(key)` | Returns the folder of the record, with the language folder when the record has one. Nothing calls it |
| `xcFormatKeyLabel(key)` | Formats `$KEY[name.suffix]` in yellow terminal colours for a debug print, with `Unknown` for a missing name. Nothing calls it |
| `xcLoadTablesReset()` | Copies the 283 map names of the record `0x01000000` into the tables of the records `0x01100000` and `0x01110000` |

The last function fills two tables whose pointers are empty in the
executable. The boot code of `src/ov01/logo.c` calls it once, just before it
loads the resident menu files. The records `0x01100000` and `0x01110000` point at the folders
`mdl\map\cf\tst\` and `mdl\map\cf\chk\`, so after the copy every map name can
also be loaded from a test folder and a check folder. These look like
development copies of the maps.

```mermaid
flowchart LR
    K["key 0x02000001"] --> S["table id 0x02000000<br/>index 1"]
    S --> R["key record:<br/>folder mdl\chr\pc\<br/>suffix .chr<br/>maxIndex 73"]
    R --> L{"appendText?"}
    L -->|no| P["mdl\chr\pc\ + C3shion00 + .chr"]
    L -->|yes| P2["folder + us\ + name + suffix"]
    P --> F["xglCdGetFilePos<br/>finds the file in an archive"]
    P2 --> F
```

### The key table

The table lists all 38 records in the order of `gXcKeyRecords`. "Lang" marks
the records whose path gets the language folder. "Entries" is `maxIndex`,
the highest index accepted, and the examples are taken from the name tables.

| Key | Folder | Suffix | Entries | Lang | Contents and examples |
| --- | --- | --- | --- | --- | --- |
| `0x01000000` | `mdl\map\cf\` | `.map` | 284 | | Field maps, `E3_CIT01` to `E3_MEV23` in 19 groups of place codes. The count includes the directory at entry 0, so there are 283 names |
| `0x01010000` | `mdl\map\bat\` | `.map` | 70 | | Battle maps, `batle_bg`, then `UMD_B01` to `BSP_B01` (69 names and the directory) |
| `0x01020000` | `cf\` | `.t` | 1 | yes | Scene resource lists, used with a numbered name |
| `0x01030000` | `cf\` | `.t` | 1 | | The same without the language folder, the fallback |
| `0x01100000` | `mdl\map\cf\tst\` | `.map` | 284 | | Test copies of the field maps. The folder does not exist on the discs |
| `0x01110000` | `mdl\map\cf\chk\` | `.map` | 284 | | Check copies of the field maps. The folder does not exist on the discs |
| `0x02000000` | `mdl\chr\pc\` | `.chr` | 73 | | Party character models, `C3shion00` and on |
| `0x02010000` | `mdl\chr\npc\` | `.chr` | 84 | | Story characters |
| `0x02020000` | `mdl\chr\cfn\` | `.chr` | 70 | | More characters of the field |
| `0x02030000` | `mdl\chr\cit\` | `.chr` | 88 | | Townspeople |
| `0x02040000` | `mdl\obj\` | `.chr` | 397 | | Field objects `E3obj000` to `E3obj350`, then `Tra001`, `Tre001`, `Tre002`, `Save_P`, `Evs_P`, `Ret_P`, `Shop_P` |
| `0x02050000` | `mdl\ene\` | `.chr` | 159 | | Enemies in five families: `sol001` to `sol034`, `mon001` to `mon034`, `mac001` to `mac034`, `rob001` to `rob021`, `top001` to `top035` |
| `0x02060000` | `mdl\rob\pcr\` | `.chr` | 7 | | The party's E.S.: `M3dinah01`, `M3asher01`, `M3asher05`, `M3zebulun01`, `M3reuben01`, `M3reubenH01` |
| `0x02070000` | `mdl\rob\npr\` | `.chr` | 7 | | Other robot models, `M3npcr12` and on |
| `0x02080000` | `mdl\etc\` | `.chr` | 7 | | `E3eru01` to `E3eru04`, `elsa`, `durandal` |
| `0x02090000` | `mdl\wpn\` | `.wpn` | 134 | | Weapons, `shion_box01` to `reuben_sp03a` |
| `0x020B0000` | `mdl\pac\` | none | 2 | | `items.chp`, a pack of 24 XC blocks (the item models) |
| `0x020A0000` | `kao\` | `.xtx` | 351 | | Face pictures, `shion01_nol` and on (350 names and the directory) |
| `0x03000000` | `pac\cf\` | `.sme` | 568 | | Field motion packs, see [The name map](#the-name-map) |
| `0x03010000` | `pac\bat\` | `.sme` | 362 | | Battle motion packs |
| `0x03100000` | `mot\` | none | 2 | | `face_all.fap` |
| `0x04000000` | `ef\esp\` | none | 3 | yes | `default.esp`, `cfdef.esp` |
| `0x04030000` | `ef\map\` | `.esp` | 1 | | Map effects, used with a name |
| `0x05000000` | `snd\dat\` | `.dat` | 1 | | Sound data, used with a name |
| `0x05010000` | `snd\dat\` | `.dap` | 1 | | Sound data, used with a name |
| `0x05100000` | `snd\adx\` | `.adx` | 166 | | ADX streams, `E01` to `B01C`, among them `E55-EndingFullsize` |
| `0x05200000` | `snd\adx\bat_voice\` | `.adx` | 39 | | Battle voices, `shion_sp01a` and on |
| `0x06000000` | `cf\` | `.sb` | 1 | yes | Scripts of the places, used with a number |
| `0x06010000` | `bat\` | none | 70 | yes | Battle scripts `batle_bg.sb` to `MIK_B13.sb` (indices 1 to 68) and `batdat.bin` (index 69). Index 0 is not a file |
| `0x06020000` | `bat\` | none | 2 | | `robo_mvs.bin` |
| `0x07000000` | `evt\` | none | 1 | yes | Events, used with a name |
| `0x08000000` | `mov\` | none | 1 | yes | Movies, used with a name |
| `0x09000000` | `mnu\` | none | 13 | yes | Language-bound menu files: `window0.xtx` to `window2.xtx`, `menutext.txd`, `njBtlText.bin`, `njDBcommon.bin`, `DBC.bin`, `DBC2.bin`, `SegmentFileData.bin`, `njDataText.bin`, `MVtext.bin`, `wall.jpg` |
| `0x09010000` | `mnu\` | none | 8 | | Other menu files: `umn.pxy`, `umn.txy`, `skillbg.bin`, `umn.bin`, `ctrl.xtx`, `itemcap.xtx`, `segcap.xtx` |
| `0x0A000000` | `jpg\` | none | 45 | | `mv_*.xap` and `C3_*.fap` files |
| `0x10000000` | `mg1\` | none | 1 | yes | Minigame files, used with a name |
| `0x10010000` | `mg1\com\` | none | 20 | | 19 minigame motion files `Motion\MG*.sme` |
| `0x7F000000` | `_prog\` | none | 1 | | A program folder, used with a name |

The records with a single entry have only their folder in the table. They
are used with `xcKeyBuildNamedPath` and a name or a number that the caller
supplies. The field map names follow one pattern: `E3_`, a three-letter code
of the place and a two-digit number. The battle maps use the same place codes
with a `_B` number.

### Language folders

Eight records insert a language folder between their folder and the file name.
`xcLanguageFolder` makes that folder: it takes the two-letter code from `xglGetLanguageCode(0)` and
formats it as `%c%c\` into an 8-byte buffer.

`xglGetLanguageCode(bytes)` lives in `src/main/xglDebugFile.c`. It reads the
setting byte `xglLanguageSetting`, uses index 2 when the byte is 0, and takes
the code from a table of ten two-letter codes.

| Index | Code |
| --- | --- |
| 0 | `jp` |
| 1 | `jp` |
| 2 | `us` |
| 3 | `en` |
| 4 | `de` |
| 5 | `fr` |
| 6 | `it` |
| 7 | `es` |
| 8 | `zh` |
| 9 | `ko` |

Nothing in the game writes `xglLanguageSetting` (it sits in
`src/main/xgl_mc_request.c` and stays 0), so this release always uses `us\`.
The code of the scene lists shows how the folder is used: `gameIdFileLoad`
first tries the record `0x01020000` (`cf\us\0123.t`) and, when the queue
refuses it because the file does not exist, the record `0x01030000`
(`cf\0123.t`). A file that is the same for every language can therefore stay
outside the language folder.

## Loading by key

### The load command

Code that loads a file by key fills an `XcLoadCommand` (`0x18` bytes, cleared
with `xcBlockClear`) and passes it to `xcLoadFile` or `xcLoadToPool`.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| `0x00` | `int` | `channel` | Read channel 0, 1 or 2 |
| `0x04` | `int` | `key` | Resource key of the file |
| `0x08` | `void *` | `buffer` | Destination, for `xcLoadFile` only |
| `0x0C` | function pointer | `completionCallback` | Called when the file has arrived |
| `0x10` | `int` | `callbackParam` | Copied into the request, free for the caller |
| `0x14` | `int` | `flags` | The value 2 (`XC_LOAD_FLAG_TAG_BLOCK`) asks for the destination block to be tagged with the key |

`xcLoadFile(command)` builds the path of the key, fills a `CdFileRequest` with
the channel, the path, the buffer, the parameter, the flags, the key, the
buffer again as `ownerBuffer` and the caller's callback, and queues it with
`xglCdReadRecordPrepare`. The request's own `callback` is one of two handlers
of `src/main/xc_decode.c`.

- `xcTagBlockAndNotify`, when the flag value 2 is set. It writes the key
  into tag word 0 of the memory pool block at `ownerBuffer` and then calls the
  caller's callback with the request.
- `xcRunCompletionCallback` otherwise. It calls the caller's callback without
  arguments.

`xcLoadToPool(command)` allocates the destination itself. It builds the path,
takes the file size rounded up to sectors, allocates a pool block of that
size with `poolBlockAlloc`, queues the read into it, and always uses
`xcTagBlockAndNotify`. It returns the block, or 0 (and frees the block)
when any step fails.

The key in tag word 0 is how a loaded file is found later. The memory pool
of `src/main/poolBlock.c` puts a `0x40`-byte header in front of every block,
with a magic of `0xAAAA` for a live block and `0x1111` for a free one, and
a few tag words. Word 0 holds the resource key of the file in the block, word
1 the role of the block, a value of the form `0xCFxxxxxx`.
`poolBlockFindByTag(0, 0, key, -1)` finds the block that holds a given file,
and `poolBlockFindByTag(0, 1, role, -1)` finds a block by its role. The
[memory page](memory.md) describes the pool in full. The pool's report
function `poolBlockWalkReport` walks the blocks by these roles. It prints
nothing in this build, but the executable still holds the labels of the
report: `<available>`, `<stream buffer>`, `<map data>`, `<effect pack>` and
`<unknown>`.

```mermaid
sequenceDiagram
    participant Caller
    participant XC as xcLoadToPool
    participant Pool as poolBlock
    participant Q as read queue
    participant Notify as xcTagBlockAndNotify
    Caller->>XC: command: channel, key, callback
    XC->>XC: xcKeyBuildFilePath(key)
    XC->>Pool: poolBlockAlloc(size rounded to sectors)
    Pool-->>XC: block
    XC->>Q: xglCdReadRecordPrepare(request)
    XC-->>Caller: block address
    Q->>Notify: file arrived
    Notify->>Pool: tag word 0 = key
    Notify->>Caller: completionCallback(request)
    Caller->>Pool: later: poolBlockFindByTag(0, 0, key, -1)
```

### Completion flags

A second, simpler pattern lives in `src/main/memPool.c`.
`completionRequestStart(buffer, key, doneFlag)` loads a key into a buffer with
`xcLoadFile` (no tagging) and, when the request was accepted, sets
`doneFlag` in the bit set `completionDoneFlags`. Its callback
`completionRequestClearFlag` clears that bit again when the file has arrived.
The bit is the `callbackParam` of the request. A caller polls the bit with
`completionFlagsTest(mask)` and knows that its file is in place when the bit
is clear. `completionFlagsAny` tells whether any such load is still running.

### The memory banks of a scene

Large files go into pool blocks that are reserved in advance for one role.
`memoryBanksReserve(mask)` in `src/main/stageState.c` reserves the blocks of each
selected bank with `poolBlockAcquireByTag(size, role)`, and
`memoryBanksReset(mask)` releases them. The scene set-up
(`gameSetupSceneMemory` in `src/main/gameScene.c`) chooses the banks by the
kind of scene.

| Mask bit | Roles | Block sizes |
| --- | --- | --- |
| 1 | `0xCF800000`, `0xCF801000` | `0x100000`, `0x39800` |
| 2 | `0xCF010000` (map slot 0), `0xCF010001`, `0xCF0101xx`, `0xCF0102xx`, `0xCF010300` | 2 MiB, `0x120080`, `0x70880` each, `0x10080` each, `0x4E080` |
| 4 | `0xCF020000` to `0xCF020002` | `0xA3880` each |
| 8 | `0xCF040000` to `0xCF040003`, `0xCF040100` to `0xCF040103`, `0xCF040200` to `0xCF040203` | `0x64080`, `0x85080` and `0x1C080` each |

The role `0xCF010000` is the bank of map slot 0, 2 MiB, which receives the
packed map file of a place. The decoded map goes into a block with the role
`0xCF080000` (see below). The other roles belong to the subjects of other
pages: characters, enemies, effects and sound.

## Loading a place

### The scene resource list

Every place has a short text file `cf\NNNN.t` (the number with four digits)
that lists what the place needs. `sceneListParse` in
`src/main/sceneResourceList.c` reads it into an `SceneResourceList` record (`0x304`
bytes) of the game state block. Despite the file name of the parser, the
list is a resource list. Its lines end at a carriage return, a line feed or
the end of the text. A `#` starts a comment and `$` ends the list.

| Command | Arguments | What it records |
| --- | --- | --- |
| `map` | mode character, name | The map key (searched in the record `0x01000000`) and the kind of scene. The mode is one of the letters `TDBERMG` or a digit from 0 to 6 |
| `act` | model names | Up to 32 pairs of a model key (records `0x0200` to `0x0208`) and its motion pack key, found through the name map |
| `ene` | enemy names | Up to 4 triples of an enemy model key (`0x02050000`) and its field and battle motion packs |
| `mdl` | model names | More model keys (`0x02040000`, `0x02080000`, `0x020B0000`) |
| `mot` | pack names | More motion pack keys (`0x03000000`, `0x03010000`) |
| `effect` | file names | Effect files, handed to the effect loader |
| `event` | name | The event of the place |
| `mapse` | kind letter `C` or `L`, name | A sound bank of the place. `C` names the zone, whose bank is `snd\dat\<zone>.dap` (plus the footstep bank `fs_<leader>_<zone>.dap`), `L` names a stream bank `snd\dat\<name>.dap` |

The model names of an `act` line can be remapped before the lookup by the
random roll of `resourceKeyReplace` when the loop flag
`LOOP_FLAG_RANDOM_ROLL` or the sub-flag `LOOP_SUBFLAG_ROLL_BYPASS` is set.
The details of the list format and of each command belong to
[maps-and-field-data.md](../formats/maps-and-field-data.md) and
[effects.md](../formats/effects.md).

### Reading the list ahead of time

`gameIdFileLoad(id, isPositive)` in `src/main/stageState.c` starts the read of
a list.

1. An id of 0 clears the loaded id and returns 1. An id that is already
   pending returns 1.
2. It queues `cf\us\NNNN.t` on channel 2 into the fixed buffer (a file that
   no place of the discs has, so this read always fails)
   `gGameIdFileBuffer`, with `stateBlockCdReadDone` as the callback and the id
   as the request parameter. The id is stored negative when `isPositive` is 0.
3. When that file does not exist it tries `cf\NNNN.t`, where all 647 lists
   are.
4. It records the id as pending, or clears it and the pending lists when
   neither file exists.

`stateBlockCdReadDone` runs when the file has arrived. It drops the result
when another id has been asked for in the meantime. Otherwise it parses the
list into the pending lists of the state block, and when the id was positive
it calls `sceneSlotLoadRequest(mapKey, 0, 0)` at once, which starts the
read of the packed map on channel 0.

`sceneSlotLoadRequest(key, slot, channel)` does nothing when the slot already
holds the key. Otherwise it finds the bank of the slot (role
`0xCF010000 + slot`) and queues the file into it with `xcLoadFile`. Its
callback `slotLoadDone` tags the block with the key and marks the slot as
loaded, but only when the slot still waits for that key. `slotLoadedId(slot)`
reports -1 for an empty slot, 0 while the file is on its way, and the key
once it has arrived.

Two places in the game read lists ahead of time with `isPositive` set.

- `jumpPointPreload` in `src/main/gameLoop.c`, which
  preloads the next place. The play step of the field (`gameMainPlayStep`) calls it. Unless the
  loop flag `0x400000` is set, it finds the player, asks
  `jumpPointNearest` for the nearest of the up to 16 tracked points of the
  place (within 14 units of the world scale, with a bonus of 3 units for
  points bound to the current map), and calls `gameIdFileLoad` with the
  point's id. The tracked points therefore carry the ids of the neighbouring
  places, and as the player walks toward one, its list and its map are read in
  the background.
- The script native `mapPreload` (`scriptMapPreload` in
  `src/main/scriptCommandNatives.c`). With a
  non-negative argument it sets the loop flag `0x400000`, which stops the
  automatic preload, and calls `gameIdFileLoad(argument, 1)`. A negative
  argument clears the flag. An event script uses it to name the next place
  itself.

Because only the id that was asked for last is kept, walking back and forth
between two exits simply restarts the read of the other list. The map file
that arrives sits in the bank of slot 0 and stays unused until the place is
entered.

### Entering the place

The change of place runs as a chain of steps of the script runtime, one step
per frame, in `src/main/gameScene.c`.

1. `gameLoadMapStep` calls `gameIdFileLoad(id, 0)` for the new place (no map
   preload) and moves on to `gameWaitSceneLoad`. When the list cannot be
   found, it prints `NO MAP [id]` on the debug output and waits for a button.
2. `gameWaitSceneLoad` returns until channel 2 is empty, which means the list
   has arrived and has been parsed. It then copies the pending lists into the
   committed lists with `stateBlockCommit`.
3. `gameSetupSceneMemory` releases the old pool blocks, reserves the banks of
   the new kind of scene, and calls `sceneSlotLoadRequest(mapKey, 0, 0)`.
   When the map was preloaded, the slot already holds the key and nothing is
   read.
4. `gameInitSceneSubsystems` resets the camera, the actor pool and the map
   flags.
5. `sceneRecordUpdate` waits until slot 0 reports the map as loaded. Then it
   calls `slotZeroLoadDecode`, `stageSetup`, `gameLoopLoadStreams` and (except
   in scene kind 4) `sceneListSubmitKeys`, and waits for channel 0 with
   `xglCdWaitQueueDrain(0, 1, 0)`, which keeps drawing frames.

`slotZeroLoadDecode` finds the packed map in the block `0xCF010000`, takes or
allocates a block with the role `0xCF080000` of the size given in the second
word of the map file (the unpacked size), and unpacks the map into it with
`xcBlockDecode`. `stageSetup` reads the unpacked map as an archive of
entries with offsets and sizes and takes entry 0 (the scene data), entry 1
(more data for the stage model) and entry 2 (collision). This separation is
what makes the preload possible: the decoded map of the current place lives
in its own block, so the bank of slot 0 is free to receive the next packed
map while the player is still walking. The map format is described in
[maps-and-collision.md](../game/maps-and-collision.md).

`sceneListSubmitKeys` queues every key of the committed lists with
`xcLoadToPool` on channel 0. It skips a key that is already waiting in the
queue (`xglCdReadQueueContains`) or whose block already exists in the pool,
so models and motion packs shared by two neighbouring places stay loaded.
New blocks get the roles `0xCF100000` or `0xCF101000`, and the enemy triples
get `0xCF040000` plus their index. Effects are loaded by the effect loader of
`src/main/srs.c`, described in [sef.md](../libraries/sef.md).

```mermaid
sequenceDiagram
    participant Field as field update
    participant Stage as stageState
    participant Q as read queue
    participant Scene as gameScene steps
    Field->>Stage: jumpPointPreload: nearest point id
    Stage->>Q: gameIdFileLoad(id, 1): cf\NNNN.t on channel 2
    Q-->>Stage: stateBlockCdReadDone: parse list
    Stage->>Q: sceneSlotLoadRequest(map, 0, 0): packed map on channel 0
    Q-->>Stage: slotLoadDone: slot 0 loaded
    Note over Field,Scene: the player takes the exit
    Scene->>Stage: gameLoadMapStep: gameIdFileLoad(id, 0)
    Scene->>Scene: gameWaitSceneLoad: channel 2 empty, commit
    Scene->>Stage: gameSetupSceneMemory: banks, map already in slot 0
    Scene->>Stage: sceneRecordUpdate: slotZeroLoadDecode, stageSetup
    Scene->>Q: sceneListSubmitKeys: models, packs on channel 0
    Scene->>Q: xglCdWaitQueueDrain(0, 1, 0)
```

A second slot exists. `gameStartPlaceMusic` in `src/main/gameScene.c` asks for
the active handle in slot 1 on channel 1, and the scene set-up empties slot 1
for some kinds of scene. Its use is part of the field page,
[field.md](../game/field.md).

## The name map

A field model and the motion pack it moves with often have different names.
Many costumes of one character share the motion pack of the base costume, and
most townspeople share a few generic packs. `src/main/nameMap.c` holds that
relation in `gNameMapTable`, an array of 433 pairs of string pointers (a
model name and a pack name) that ends with a null pair.

| Model names | Pack name | Examples from the table |
| --- | --- | --- |
| Party costumes | The base pack of the character | `C3shion01` to `C3shion08` map to `C3shion00` or `C3shion01`, `C3kosmos01` to `C3kosmos07` to `C3kosmos00` |
| Child forms | A pack of their own | `C3shion09` and `C3shion10` map to `C3_childshion` |
| Story characters | `C3_name` packs | `C3kebin00` maps to `C3_albelt`, `C3kebin02` to `C3_kebin`, `C3voyager00` to `C3_voyager` |
| Townspeople | Generic packs | `C3_boy`, `C3_girl`, `C3_soldm` and similar |
| Enemies | Their own name | `sol`, `mon`, `mac`, `rob` and `top` models map to themselves |
| E.S. and objects | A pack per model | `M3dinah01` maps to `M3dinah00`, some `E3obj` models have packs |

`nameMapLookup(name)` scans the table for the model name and returns the pack
name, or 0 when the model has no entry. It has one exception. When bit
`0x02000000` of the loop flags or bit `0x08000000` of the loop sub-flags is
set (the code tests both words as one 64-bit value with the mask
`0x0800000002000000`), every model of the first 264 rows answers with the
same pack, the name of the key `0x0300001B`, which is `C3_hakase`. Those
rows hold the `C3` models from `C3shion00` to `C3saru00`, animals included.
The next row (`C3egirl00`) and the enemies, E.S. and objects after it keep
their own packs. The loop
flag `0x02000000` is set by `gameStartRequestedMap` in `src/main/gameScene.c`
when the value 2 is set in a map request word, so a special way of starting a map makes
almost every character model of the field move with one shared set of
motions.

Two functions turn a model key into a motion pack key.
`motionPackKeyFieldGet(key)` takes the model name of the key with
`xcKeyRecordName`, maps it, and looks the pack name up in the field packs
(`xcKeyFindByName(pack, 0x03000000)`). `motionPackKeyBattleGet`
does the same in the battle packs (`0x03010000`). Both names describe paths,
but both functions return keys. The callers are the parser of the scene
lists (for `act` and `ene` lines) and the two spawners
`src/main/doorSpawner.c` and `src/main/playerSpawner.c`, described in
[map-units.md](../game/map-units.md).

```mermaid
flowchart LR
    A["model key<br/>0x02000004"] --> B["xcKeyRecordName<br/>C3ziggy00"]
    B --> C["nameMapLookup<br/>gNameMapTable"]
    C --> D{"loop bits 0x02000000<br/>or sub-flag 0x08000000,<br/>row below 264?"}
    D -->|no| E["C3ziggy00"]
    D -->|yes| F["C3_hakase"]
    E --> G["xcKeyFindByName<br/>in 0x03000000 or 0x03010000"]
    F --> G
    G --> H["motion pack key"]
```

## The character resource table

### What the file holds

`src/main/characterResourceTable.c` holds four things.

1. The string pool of the key tables: every folder, suffix and file name
   that the name tables of `src/main/xc_decode.c` point at (2,558
   strings such as `mdl\map\cf\`, `.map` and `E3_CIT01`).
2. The character resource table `gCharacterResourceTable` with 194 entries.
3. The costume record `gPartyCostumes` of the 16 party slots, with its
   start values and its fallback values.
4. The weapon model table `gWeaponModelKeys` with 174 keys.

It also contains three small functions of other subjects. `characterInfoHasFlag800(id)`
tests bit `0x800` of the flags of a character record, and the scene set-up
uses it to give the world a scale of 5.0 in place of 1.0.
`cameraActorFalloffStep` calls `cameraActorFalloffUpdate` and
`cameraActorFalloffReset`. The constant `XenoActorPoolCount` (`0x80`) sits in
the same data.

### The table

Each entry of `gCharacterResourceTable` (at `0x319990`) has three keys, and the
entry for a character id `n` is entry `n - 1`.

| Offset | Field | Meaning |
| --- | --- | --- |
| `0x00` | `key` | The model, a key of `0x0200`, `0x0205`, `0x0206` or `0x0208` |
| `0x04` | `secondRecordKey` | The battle motion pack, a key of `0x03010000` |
| `0x08` | `fieldMotionPackKey` | The field motion pack, a key of `0x03000000`, or 0 |

| Ids | Contents |
| --- | --- |
| 1 to 10 | The party: Shion, Jin, MOMO, Ziggy, KOS-MOS, chaos, Jr., Miyuki, Canaan, Allen (models `C3shion00` to `C3allen00`) |
| 11, 12 | Empty |
| 13 to 16 | The E.S.: `M3asher01`, `M3zebulun01`, `M3dinah01`, `M3reuben01`, with the `M3*00` packs |
| 17 | Empty |
| 18 to 51 | Enemies `sol001` to `sol034` |
| 52 to 62 | Empty |
| 63 to 186 | Enemies of the `mon`, `mac`, `rob` and `top` families |
| 187 to 190 | `E3eru01` to `E3eru04` of `mdl\etc\`, with a battle pack only |
| 191 to 194 | Empty |

`characterResourceGet(id)` returns the entry, or 0 for an id outside 1 to 194.
For the ids below 13 it returns a copy in a scratch entry whose model key is
replaced by the current costume of the slot. `characterIdFindByModelKey(key)`
returns the id of the entry whose model key is the given one, or 0. These two
are used wherever a character is put into the world: the spawners of the
field (`src/main/doorSpawner.c`, `src/main/playerSpawner.c`), the party code of
`src/main/gameLoopRuntime.c`, the battle model loader of `OV02`
(`src/ov02/battle_model_load.c`, `src/ov02/robo.c`) and a script native of
`src/main/find_native_method.c`.

### Costumes

`gPartyCostumes` holds 17 words, of which words 0 to 15 are the model
keys of slots 1 to 16. These are the costumes: slot 1 holds the model that
Shion wears, slot 13 the model of the E.S. Asher, and so on. The full reset
of the game copies the start values `gPartyCostumeDefaults` into it with
`partyCostumesReset`, and the save code copies the whole `0x44` bytes into
the tail of the save image and back (`src/main/gameLoopRuntime.c`), so a
costume change is kept in the save file.

| Slot | Start value | Fallback value |
| --- | --- | --- |
| 1 | `C3shion00` | `C3shion06` |
| 2 | `C3jin00` | `C3jin02` |
| 3 | `C3momo00` | `C3momo01` |
| 4 | `C3ziggy00` | `C3ziggy01` |
| 5 | `C3kosmos00` | `C3kosmos07` |
| 6 | `C3chaos00` | `C3chaos01` |
| 7 | `C3jr00` | `C3jr02` |
| 8 | `C3miyuki00` | `C3miyuki00` |
| 9 | `C3canan00` | `C3canan00` |
| 10 | `C3allen00` | `C3allen00` |
| 11, 12 | 0 | 0 |
| 13 to 16 | `M3asher01`, `M3zebulun01`, `M3dinah01`, `M3reuben01` | the same |

`partyCostumeSet(slot, key)` stores a costume. It is called by the
script native `kisekae` (Japanese for "change of clothes"), whose handler is
`scriptKisekae` in `src/main/sbRuntimeNatives.c`.
`partyCostumeGet(slot)` decides which model a slot shows.

1. When the loop flag `LOOP_FLAG_RANDOM_ROLL` is set and `itemHeldOrWornTest(slot)`
   says so, it returns the fallback value.
2. When an overlay function at `0xA86A18` returns non-zero for the slot, it
   returns the fallback value.
3. When an overlay function at `0xA86B08` returns a non-zero key for the
   slot, it returns that key.
4. Otherwise it returns the stored costume.

Both functions accept slot 0, which passes their range check and reaches the
word before the record. The two overlay functions are called at their
overlay addresses, so their meaning depends on the overlay that is loaded.
The random roll flag comes from the value 1 of the same map request word whose
value 2 sets the `C3_hakase` mode of the name map. The fallback values are a second set of
costumes (`C3shion06`, `C3jin02`, `C3kosmos07` and so on) that the game shows
in those cases.

The data right after the fallback values holds the coloured labels of the
pool report (`<available>`, `<stream buffer>`, `<map data>`, `<effect pack>`,
`<unknown>`), written as terminal colour codes.

### Weapons

`gWeaponModelKeys` is a list of 174 keys of the weapon record `0x02090000`,
from `shion_box01` and `shion_box01_t` on. `weaponModelKeyAt(n)` returns the
address of entry `n - 1`. The field spawner looks the weapon key up in the
pool to attach the weapon model, the party code of `src/main/gameLoopRuntime.c`
selects weapons by number, and the battle model loader picks the weapon of an
action by its template.

## Resident menu files

The boot code of `src/ov01/logo.c` loads a set of files that stay in memory
for the whole game, on channel 2, after the opening credits. Several of them
go into fixed buffers of the main executable.

| Key | File | Destination |
| --- | --- | --- |
| `0x03100001` | `mot\face_all.fap` | `gCharacterFaceTable`, which receives the facial motion file |
| `0x09000001` | `mnu\us\window0.xtx` | `gMenuAtlasBuffer`, the menu atlas (frames, icons, letters and digits of the menus) |
| `0x04000002` | `ef\esp\us\cfdef.esp` | `gFieldEffectPackage`, effect definitions of the field |
| `0x04000001` | `ef\esp\us\default.esp` | `gSceneMode0File`, the default effect definitions |
| `0x09000004` | `mnu\us\menutext.txd` | `gSystemMessageTable`, the menu texts |
| `0x09010004` | `mnu\umn.bin` | `gMenuBgFile` |
| `0x09010003` | `mnu\skillbg.bin` | `gSkillBgFile` |

The last two belong to this page's files.

### The menu background

`gMenuBgFile` in `src/main/menuBackground.c` is a 40,960-byte buffer
(at `0x3C75C0`) for `mnu\umn.bin`. `menuBgLoadSections` opens it as an XC
block and points `gMenuBgModel` at its first section and
`gMenuBgTexture` at its second, or sets them to 0 when a section is
missing. It returns the offset of the second section. The first section is a
model and the second its texture. `src/main/shardField.c` draws that model as
the scrolling background of the main menu, in four copies 16 units apart.
`menuBgClearSections` sets both pointers to 0. The main menu
(`src/main/mainMenu.c`), the background code itself and
`src/main/dataMode.c` call it when they leave. The menu is described in
[main-menu.md](../game/main-menu.md).

The same file holds `fontFormatPlaceholderNumber(text, number, placeholder)`,
a text helper with no relation to the buffer. It copies a text of at most 255
characters into `gFontEscapeBuffer` and replaces each placeholder byte with
the next digit of the number, from the highest digit down. Placeholders left
over after the last digit become the control byte 7. Bytes with the high bit
set start a two-byte character and are copied together with the next byte.
The status windows of `src/main/menuStatusWindows.c` use it to put numbers
into fixed-width text, see [fonts-and-text.md](../libraries/fonts-and-text.md).

### The skill board background

`gSkillBgFile` in `src/main/skillBoardBackground.c` is a 45,056-byte buffer
(at `0x3D15C0`) for `mnu\skillbg.bin`. When the main menu opens,
`skillBgLoadSections` opens it as an XC block, points
`gSkillBgModel` at the first section (a model) and
`gSkillBgTexture` at the second (its texture), and sets the state to
3. `skillBgIsReady` reports whether the state is at least 3.
`skillBgClearEmpty` and `skillBgFlushEmpty` are empty functions.

`skillBgDraw` draws the model when the state is 3. It builds a matrix
from a translation and a rotation about the x axis by -0.62831855 radians
(-36 degrees, a fifth of a half turn), sets stencil 1 and a transparency
that follows the menu fade (the font alpha times 1/128), binds the texture,
submits the model and flushes the model queue. In every case it then queues a
black sprite with `fontQueueSpriteBlack`. The translation is
`gOptionalBlocksDrawOffset`, stored as two 64-bit words, which read as the
vector (0.0, -1.0, 16.0, 1.0). The draw function is called from
`skillBoardDrawModel`, which the main menu calls while the level of its
sub-screen fade is above 0. The menu background of `mnu\umn.bin` is drawn on
top with the opposite fade, so the two backgrounds cross-fade when a
sub-screen of the menu opens. The file name `skillbg` suggests that this
model is the background of the skill screens. The skill screens are
described in [party-and-growth.md](../game/party-and-growth.md).

```
gOptionalBlocksDrawOffset (16 bytes, two 64-bit words)

first word  0xBF80000000000000, second word 0x3F80000041800000
as four 32-bit floats, low half first:

+0x0  0x00000000   x =  0.0
+0x4  0xBF800000   y = -1.0
+0x8  0x41800000   z = 16.0
+0xC  0x3F800000   w =  1.0
```

## The controller screen

`src/main/controllerScreen.c` holds a background load of one picture and a
screen that draws it. By its content the screen is a controller guide, not a
loading screen.

The load uses the completion flags of `src/main/memPool.c` with the flag
`0x1000` and the state byte `gControllerPictureState`.

| Function | What it does |
| --- | --- |
| `controllerPictureLoadStart` | When the state is 0 or below, builds the path of the key `0x09010005` (`mnu\ctrl.xtx`), allocates a buffer of its size with `memPoolAlloc`, starts the load with `completionRequestStart(buffer, 0x09010005, 0x1000)` and sets the state to 1 |
| `controllerPictureLoadPoll` | In state 1, moves to state 2 and returns 1 once the flag has cleared, else returns 0. In other states returns whether the state is at least 2 |
| `controllerPictureLoadRelease` | Waits for the flag while the state is 1 (running `menuFrameStep`), frees the buffer and sets the state to 0 |

`controllerScreenDraw` draws only when the picture is in place (state 2) or the
font fade is not zero. It binds the picture as a texture, draws it in a frame
at GS position (`0x78A8`, `0x7A18`) with the size values `0x1000`, `0xBB0` and
`0x308`, then draws eight L-shaped leader lines in the colour `0x80EC9B9A`
with `xglDrawCornerLines` (a horizontal line, then a vertical one). Then it
draws eleven captioned cards with `controllerCardDraw`, five in a column at x
`0x70F8` and six in a column at x `0x8758`. The positions are GS screen
coordinates with four fraction bits, around the GS screen origin.

| Column | Title text | Subtitle text | Icon |
| --- | --- | --- | --- |
| left | `0x173` | `0x23` | |
| left | `0x172` | `0x22` | |
| left | `0x176` | `0x27` | |
| left | `0x177` | `0x27` | |
| left | `0x178` | `0x28` | |
| right | `0x175` | `0x23` | |
| right | `0x174` | `0x22` | |
| right | `0x179` | `0x1E` | `0x20` |
| right | `0x179` | `0x1F` | `0x40` |
| right | `0x179` | `0x20` | `0x10` |
| right | `0x179` | `0x29` | `0x80` |

The texts come from the message table through `messageTextGet`. A card is a
box of 1952 by 752 units in colour `0x73221E1D` with a title bar in
`0x733A2827`, the title in the colour (52, 89, 84) and the subtitle in (98,
98, 98), both centred with the measured width of the text. The last four
cards share one title and pass the values `0x20`, `0x40`, `0x10` and `0x80`
as their icon. In the pad record of the game (`include/main/xgl_pad.h`) these
are the bits of circle, cross, triangle and square. `controllerCardDraw` hands
the value to `xglFontQueueFlaggedRow`, which draws the button glyph of the
first matching bit from the font texture (the same call draws the button
glyphs inside message texts), so each of these cards shows the symbol of one
face button next to its title. The leader lines run from the cards to the picture,
which fits a labelled picture of the controller.

No function or table in the source calls `controllerPictureLoadStart` or
`controllerScreenDraw`, and no pointer to them was found. The screen may be
reached through a table that is not yet resolved, or it may be unused in this
release.

## Debug file stubs and timer helpers

`src/main/xglDebugFile.c` holds the host file functions of a development
build in a disabled form. `xglDebFileSize`, `xglDebFileRead` and
`xglDebFileWrite` each print a message of the form `Don't use xglDebFileSize()`,
stop at a debug break and return -1. `xglDebFileEmpty` is empty. A few test
and viewer screens still call them (`src/main/test.c`,
`src/main/CFLLightTest.c`, `src/main/MotionViewer.c` and the effect loader
of `src/main/srs.c`), which shows that those screens once read files from the
host PC. In this release those calls stop at the break. The debug screens are
described in [debug-tools.md](../game/debug-tools.md).

The file also holds the language code (see
[Language folders](#language-folders)) and two helpers for the EE timer 0.
`xglTimer0Reset(mode)` writes 0 to the counter register `T0_COUNT`
(`0x10000000`) and `mode + 0x80` to the mode register `T0_MODE`
(`0x10000010`). The value `0x80` is the count-enable bit of the timer mode.
`xglTimer0Get` returns the low 16 bits of the counter. Nothing calls either
of them.
