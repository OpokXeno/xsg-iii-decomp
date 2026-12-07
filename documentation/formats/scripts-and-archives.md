# Scripts and archives

Everything Xenosaga Episode III reads from its two DVDs, except the executable,
its three overlays and the IOP modules, sits inside the `X3.nn` archive files.
An archive group is one directory file followed by data pieces of 1 GiB each.
The game finds a file by hashing the directory part of its path and walking a
compact list of front-coded names. The reader hands the bytes over exactly as
they lie on the disc. Nothing in the archive layer decompresses anything.

Packing lives one level down, inside the files. 2,300 files start with a 64-byte
or 16-byte `Xc` header that names the sections of the file and says how the
payload is stored. Character models, weapons, effect sets and the battle maps
are stored plain behind that header. The 404 field maps use a byte-oriented LZ
scheme with two copy forms, and the 72 event packs (`.xep`) use a simpler LZ
scheme that a streaming reader unpacks one megabyte at a time.

The third format of this page is the script image (magic `SB  `). 647 place
scripts (`cf\us\NNNN.sb`) set up the places of the field, play their events and
react to the player, and 68 battle scripts (`bat\us\XXX_Bnn.sb`) drive the
battles. Both kinds are bytecode for the SB virtual machine described on
[The SB virtual machine](../scripting/sb-vm.md). This page shows the file
layout, a disassembly of real files and statistics of every opcode and every
native over all 715 images.

All layouts below hold for every file of their kind on both North American
discs. The three directory files (four on the two discs, `X3.00` being the same
on both) were walked record by record, all 2,300 `Xc` files and the 24 `Xc`
blocks embedded in `mdl\pac\items.chp` were parsed and every LZ stream was
walked token by token, and all 715 script images were parsed section by section
and disassembled instruction by instruction.

[← Back to the overview](../README.md) · [Files and resources](../architecture/files-and-resources.md)

## Contents

- [Files at a glance](#files-at-a-glance)
- [How the files fit together](#how-the-files-fit-together)
- [The X3.nn archive groups](#the-x3nn-archive-groups)
- [The Xc container](#the-xc-container)
- [Event packs (.xep)](#event-packs-xep)
- [SB script images](#sb-script-images)
- [The bytecode as the scripts use it](#the-bytecode-as-the-scripts-use-it)
- [The place scripts](#the-place-scripts)
- [The battle scripts](#the-battle-scripts)
- [Natives in the scripts](#natives-in-the-scripts)
- [Leftovers and oddities](#leftovers-and-oddities)
- [Unknowns](#unknowns)
- [Source files](#source-files)

## Files at a glance

| Format | Where | Files | Magic | Read by | Checked on |
| --- | --- | ---: | --- | --- | --- |
| Directory file | `X3.00`, `X3.10`, `X3.20` on the disc root | 3 (`X3.00` on both discs) | none, byte 0 is the sector count | `xglCdArcInit`, `xglCdArcFileFind` | all 3, every record |
| Data piece | `X3.01` to `X3.02`, `X3.11` to `X3.13`, `X3.21` to `X3.23` | 8 | none | `xglCdReadFilePart` | all 15,225 files of the three groups |
| `Xc` container, stored | `.chr`, `.sme`, `.wpn`, battle `.map`, two `.bin` | 1,824 | `Xc`, version 0x0001 | the model, effect and map loaders | all 1,824, plus 24 blocks inside `items.chp` |
| `Xc` container, LZ with two copy forms | field `.map` in `mdl\map\cf\` | 404 | `Xc`, version 0x0401 | `xcBlockDecode` | all 404, every token |
| Event pack | `evt\sNNNNNN.xep` in the story groups | 72 | `Xc`, version 0x0301 | `xevResourceStreamLoad` | all 72, every token |
| Place script | `cf\us\NNNN.sb` | 647 | `SB  ` | `sbPlaceScriptLoad`, the VM | all 647, every instruction |
| Battle script | `bat\us\XXX_Bnn.sb` | 68 | `SB  ` | `sbBattleScriptLoad`, the VM | all 68, every instruction |

The counts of `Xc` files by extension and version are in
[Where Xc is used](#where-xc-is-used), the counts of script images by kind in
[Two kinds of images](#two-kinds-of-images).

## How the files fit together

A file path such as `mdl\map\cf\E3_ZCF01.map` or `cf\us\7130.sb` first goes to
the archive layer. The layer strips a leading `data\`, turns every `/` into
`\` and asks each archive slot for the path in turn. The answer is a disc
sector and a size, and the reader fetches whole 2048-byte sectors from there.
What the caller does with the bytes depends on the file. Script images go
straight to the VM, which links their imports against the native registry and
starts a thread at the entry named `main`. `Xc` files are taken apart by the
code that loads them: a stored payload is used where it lies, a packed field map
is unpacked into a second pool block, and an event pack is unpacked while it is
still being read.

The diagram follows one file of each kind from the disc to the code that uses
it.

```mermaid
flowchart TD
    path["path from the code<br/>or from a resource key"] --> norm["drop the data\ prefix,<br/>turn / into a backslash"]
    norm --> slots{"slot 0: X3.00<br/>slot 1: X3.10 or X3.20<br/>slot 3: d.00 (absent)"}
    slots --> rec["file record:<br/>sector, stored size"]
    rec --> read["read whole sectors<br/>from the group"]
    read --> kind{"what is it?"}
    kind -->|"SB  "| vm["SB virtual machine:<br/>link imports, start main"]
    kind -->|"Xc 0x0001"| plain["sections used in place"]
    kind -->|"Xc 0x0401"| lz2["xcBlockDecode into<br/>a second pool block"]
    kind -->|"Xc 0x0301 (.xep)"| xep["streaming LZ reader,<br/>1 MiB chunks"]
    kind -->|"anything else"| other["read by its own loader"]
```

## The X3.nn archive groups

### Groups and pieces

The disc root holds `SYSTEM.CNF`, the executable, the overlays `OV01.OVL`,
`OV02.OVL` and `OV04.OVL`, an `IOP` directory, and the archive files. Those
form groups. `X3.n0` is the directory of group `n0`, and the data pieces
`X3.n1`, `X3.n2` and so on follow it. Group 00 holds the common data and is the
same on both discs, byte for byte. Group 10 holds the first half of the story
and exists only on disc 1, group 20 holds the second half and exists only on
disc 2. The executable is `SLUS_213.89` on disc 1 and `SLUS_214.17` on disc 2,
and the two files are identical.

| File | Disc 1 LBN | Disc 2 LBN | Size in bytes | Contents |
| --- | ---: | ---: | ---: | --- |
| `SYSTEM.CNF` | 291 | 291 | 57 | boot file |
| `SLUS_213.89` / `SLUS_214.17` | 292 | 292 | 4,513,232 | executable |
| `OV01.OVL` | 2,496 | 2,496 | 26,120 | overlay |
| `OV02.OVL` | 2,509 | 2,509 | 303,468 | battle overlay |
| `OV04.OVL` | 2,658 | 2,658 | 263,996 | overlay |
| `X3.00` | 3,114 | 3,114 | 112,640 | directory of group 00 |
| `X3.01` | 3,169 | 3,169 | 1,073,741,824 | data |
| `X3.02` | 527,457 | 527,457 | 573,351,936 | data |
| `X3.10` / `X3.20` | 807,414 | 807,414 | 53,248 / 26,624 | directory of the story group |
| `X3.11` / `X3.21` | 807,440 | 807,427 | 1,073,741,824 | data |
| `X3.12` / `X3.22` | 1,331,728 | 1,331,715 | 1,073,741,824 | data |
| `X3.13` / `X3.23` | 1,856,016 | 1,856,003 | 101,689,344 / 693,860,352 | data |

Each piece starts at the LBN where the one before it ends, on both discs and in
both groups. The game relies on that. It looks up only the LBN of the directory
file and adds the sector number of a file record to it, so a group behaves like
one long run of sectors that starts with its directory file. Every piece except
the last of its group is exactly 1 GiB (524,288 sectors). Five files cross from
one piece into the next: `snd\dat\me_061500.dap` (`X3.01` to `X3.02`),
`mov\s020000.sfd` (`X3.11` to `X3.12`), `mov\s073300.sfd` (`X3.12` to
`X3.13`), `mov\s093600.sfd` (`X3.21` to `X3.22`) and `mov\s100120.sfd`
(`X3.22` to `X3.23`). They read correctly because the reader never sees the
piece boundaries.

| Group | Sectors in all | Directory sectors | Directory records | Files | Disc |
| --- | ---: | ---: | ---: | ---: | --- |
| 00 | 804,300 | 55 | 82 | 9,867 | both |
| 10 | 1,098,255 | 26 | 8 | 3,649 | 1 |
| 20 | 1,387,388 | 13 | 8 | 1,709 | 2 |

A player with disc 1 in the drive sees 13,516 files, one with disc 2 sees
11,576. No path exists in two groups of the same disc.

The picture shows the layout of disc 1. Disc 2 is the same up to the end of
`X3.02` and then holds group 20.

```mermaid
flowchart LR
    subgraph disc1["Disc 1, 2048-byte sectors"]
        direction LR
        boot["LBN 291 to 2,657<br/>SYSTEM.CNF, SLUS_213.89,<br/>OV01, OV02, OV04"]
        g00["LBN 3,114<br/>X3.00 directory<br/>55 sectors"]
        p01["X3.01<br/>1 GiB"]
        p02["X3.02<br/>547 MiB"]
        g10["LBN 807,414<br/>X3.10 directory<br/>26 sectors"]
        p11["X3.11<br/>1 GiB"]
        p12["X3.12<br/>1 GiB"]
        p13["X3.13<br/>97 MiB"]
        boot --> g00 --> p01 --> p02 --> g10 --> p11 --> p12 --> p13
    end
```

### Archive slots

At boot, `xglCdArcInit` fills the archive slots. `x3.00` goes into slot 0.
`x3.10` goes into slot 1, or `x3.20` when `x3.10` is missing. `d.00` goes into
slot 3. No disc has a `d.00`, so slot 3 stays unused, and slot 2 is never
filled. Each directory file is read whole into one buffer that runs from
0x867580 to 0x897580 in the executable, 196,608 bytes. `X3.00` starts at byte
0. The next directory starts at the first 64-byte boundary after the last
record of the one before it, so `X3.10` or `X3.20` starts at byte 111,232,
over the unused slack of `X3.00`. `X3.10` ends at byte 164,479 and `X3.20` at
137,855. The buffer is declared in `src/main/xgl_cd.c` as
`xglCdDirectoryBuffer[37504]` followed by other labels, which would not even
hold `X3.00`. The addresses decide here.

`xglCdDiskCheck` uses the directory files to tell the discs apart. A disc is
accepted as disc 1 when `x3.10` exists with a size of at most 0x10000 bytes and
as disc 2 when the same holds for `x3.20`. The real sizes are 53,248 and 26,624
bytes, well inside the limit.

```mermaid
flowchart TD
    init["xglCdArcInit"] --> s0["slot 0 = x3.00<br/>buffer bytes 0 to 112,639"]
    s0 --> q10{"x3.10 on the disc?"}
    q10 -->|yes| s1a["slot 1 = x3.10<br/>buffer from byte 111,232"]
    q10 -->|no| q20{"x3.20 on the disc?"}
    q20 -->|yes| s1b["slot 1 = x3.20<br/>buffer from byte 111,232"]
    q20 -->|no| s1c["slot 1 unused"]
    s1a --> s3["slot 3 = d.00<br/>never present"]
    s1b --> s3
    s1c --> s3
```

### The directory file

A directory file is a list of records preceded by one byte. The layout below
holds for all three directory files.

| Offset | Size | Field |
| --- | --- | --- |
| 0 | 1 | Number of 2048-byte sectors of the directory file (55, 26, 13) |
| 1 | varies | Records, back to back, without alignment |
| after the records | 1 | 0, the end of the list |
| after that | to the end of the file | The 32-byte text `MONOLITHSOFT Xenosaga Episode.2` with its NUL, repeated |

| Directory | File size | Record bytes | Slack after the end byte | Directory records | File records |
| --- | ---: | ---: | ---: | ---: | ---: |
| `X3.00` | 112,640 | 111,169 | 1,469 | 82 | 9,867 |
| `X3.10` | 53,248 | 52,453 | 793 | 8 | 3,649 |
| `X3.20` | 26,624 | 24,814 | 1,808 | 8 | 1,709 |

The slack text is cut so that its phase matches the offset in the group: the
byte at group offset `o` is byte `o mod 32` of the text. The same text, with the
same rule, fills the unused end of the last sector of every file (see
[File data, order and padding](#file-data-order-and-padding)). It names
Episode 2, so the tool that built the discs is the one of the previous game.
Nothing reads it.

Every record starts with a flags byte.

| Bits | Meaning |
| --- | --- |
| bit 7 (0x80) | Directory record |
| bit 6 (0x40) | File record with an extra 3-byte unpacked size. Set in no record of the three directories |
| bits 0 to 5 | Length `L` |

A directory record is `L` bytes long.

| Offset | Size | Field |
| --- | --- | --- |
| +0 | 1 | Flags, bit 7 set |
| +1 | 1 | `levels_up`: how many directory levels to leave before this directory is entered |
| +2 | `L` - 2 | Name record |

A file record is `L` + 7 bytes long, or `L` + 10 with bit 6.

| Offset | Size | Field |
| --- | --- | --- |
| +0 | 1 | Flags, bit 7 clear |
| +1 | `L` - 1 | Name record |
| +`L` | 3 | Sector, little endian, counted from the first sector of the directory file |
| +`L` + 3 | 4 | Stored size in bytes, little endian |
| +`L` + 7 | 3 | Unpacked size, only with bit 6 |

These record layouts were checked on all 15,323 records of the three
directories (98 directory records and 15,225 file records).

The packed-file bit is a leftover of the archive format of the previous game.
The reader still keeps the extra field apart when it is present, but no record
on either disc has it, and the executable has no decoder for whole packed files.
Packing in this game sits inside the files, in the `Xc` container.

File records are short. The most common record has `L` = 3 and is 10 bytes
long: flags, a two-byte name record, the sector and the size.

| Directory | Mean file record | 10-byte records | Longest record |
| --- | ---: | ---: | ---: |
| `X3.00` | 11.21 bytes | 6,654 of 9,867 | 29 bytes |
| `X3.10` | 14.36 bytes | 1,219 of 3,649 | 31 bytes |
| `X3.20` | 14.49 bytes | 564 of 1,709 | 29 bytes |

### Front-coded names

A name record either replaces the name that was last written at its place or
edits it. Its first byte decides.

| First byte | Meaning |
| --- | --- |
| 0 | A NUL-terminated name follows and replaces the old one |
| `n` ≠ 0 | The low nibble `c` is the number of bytes that follow. The high nibble `b` says where they go: they are written over the old name from `b` + 1 characters before its end. The characters before that point stay, and so do the characters after the written bytes. When `c` > `b` + 1 the bytes include a new NUL and the name grows or shrinks |

Files of one directory are sorted by name, and their names usually differ in a
digit or two near the end, so most records carry one byte of name. In group 00,
5,170 of the 9,867 file records write one byte five characters before the end
(the count byte 0x41), which is the case of names like `1010.sb`, `1020.sb` and
so on. In the story groups the common form writes one byte eight characters
before the end (0x71), the place of the changing digit in event names like
`s010100.xep`.

| Directory | File names written in full | Most common edit | Second | Third |
| --- | ---: | --- | --- | --- |
| `X3.00` | 122 | 1 byte, 5 back: 5,170 | 2 bytes, 6 back: 874 | 1 byte, 4 back: 498 |
| `X3.10` | 30 | 1 byte, 8 back: 1,095 | 4 bytes, 8 back: 615 | 9 bytes, 10 back: 434 |
| `X3.20` | 15 | 1 byte, 8 back: 457 | 4 bytes, 8 back: 229 | 9 bytes, 10 back: 153 |

The first file record after a directory record always carries a full name (82
of 82 in group 00, 8 of 8 in the story groups), because the lookup expands file
names into a fresh buffer that starts empty at each directory. Directory names
are front-coded against the directory name last written at the same depth. In
group 00, 22 directory records carry a full name and 60 edit the old one.

This is the start of `X3.10`, the directory of the first story group.

```
offset  bytes                                         meaning
000000  1a                                            26 directory sectors
000001  87 00 00 65 76 74 00                          dir, L=7, levels_up 0, full name "evt"
                                                      -> evt\
000008  0e 00 73 30 30 30 31 30 30 2e 78 65 70 00     file, L=14, full name "s000100.xep"
        41 00 00                                      sector 65
        ab 7d 3d 00                                   4,029,867 bytes
00001d  03 61 33                                      file, L=3, 1 byte "3" written 7 back
                                                      -> s000300.xep
        f1 07 00  cf 45 6e 00                         sector 2,033, 7,226,831 bytes
000027  03 61 35  ba 15 00  8e f0 1d 00               s000500.xep, sector 5,562, 1,962,126 bytes
000031  03 61 37  79 19 00  32 35 22 00               s000700.xep, sector 6,521, 2,241,842 bytes
00003b  05 83 31 30 31                                file, L=5, "101" written 9 back
                                                      -> s010100.xep
        c0 1d 00  11 85 67 00                         sector 7,616, 6,784,273 bytes
000047  03 61 32  b1 2a 00  d4 f6 5c 00               s010200.xep, sector 10,929, 6,092,500 bytes
000051  06 84 32 30 30 31                             file, L=6, "2001" written 9 back
                                                      -> s020010.xep
        50 36 00  9e 45 4e 00                         sector 13,904, 5,129,630 bytes
```

The first file sits at sector 65 of the group: the directory takes 26 sectors,
and the 39 sectors in between belong to files listed further down. The edit
`83 31 30 31` turns `s000700.xep` into `s010100.xep`: three bytes go in nine
characters before the end, over `007`, and the tail `00.xep` stays.

The place scripts look the same in group 00, at offset 0x11969 of `X3.00`.

```
011969  86 00 00 75 73 00                             dir, levels_up 0, "us" -> cf\us\
01196f  0a 00 31 30 31 30 2e 73 62 00                 file, full name "1010.sb"
        f6 67 00  18 48 00 00                         sector 26,614, 18,456 bytes
011980  03 41 32  00 68 00  ac 6e 00 00               "2" written 5 back -> 1020.sb
                                                      sector 26,624, 28,332 bytes
01198a  03 41 33  0e 68 00  b8 6a 00 00               1030.sb, sector 26,638, 27,320 bytes
011994  03 41 34  1c 68 00  a8 48 00 00               1040.sb, sector 26,652, 18,600 bytes
```

### Walking the tree

The records are a depth-first walk of the directory tree. A directory record
first leaves `levels_up` levels, which cuts the name buffer at the start of the
level it returns to. Then it expands its name record at that position, appends
`\` and goes one level down. A file record expands its name record at the
position of the current level. The root has no name and holds no file, so every
path has at least one directory (`mg1\us\Message.Dat`, `evt\s000100.xep`). The
deepest level is 4 in group 00 and 3 in the story groups. In group 00 the
`levels_up` values are 0 in 22 records, 1 in 44, 2 in 12, 3 in 3 and 4 in 1.

```mermaid
flowchart TD
    start["position 1, depth 0,<br/>name buffer empty"] --> flags{"flags byte"}
    flags -->|"0"| stop["end of the list"]
    flags -->|"bit 7 set"| up["depth -= levels_up,<br/>cut the name there"]
    up --> dname["expand the name record<br/>at the start of this depth"]
    dname --> down["append a backslash, depth += 1,<br/>remember where the level starts"]
    down --> next["skip L bytes"]
    flags -->|"bit 7 clear"| fname["expand the name record<br/>at the start of the current depth"]
    fname --> fields["read sector (3 bytes)<br/>and size (4 bytes)"]
    fields --> next2["skip L + 7 bytes"]
    next --> flags
    next2 --> flags
```

### Lookup

`xglCdGetFilePos` in `src/main/xgl_cd.c` turns a path into a disc position.

1. A path that starts with `data\` loses that prefix.
2. Unless the path starts with `\`, which marks a host file, every `/` becomes
   `\`.
3. The slots are searched in the order 0, 1, 3, and the first match wins.
4. A match gives the LBN (slot LBN plus record sector) and the stored size. A
   path that no slot holds is looked up as a plain ISO 9660 file, but only
   while the archive set-up runs. At any other time the path is reported
   missing.

`xglCdArcFileFind` searches one slot.

1. The path is split at its last `\` into a directory part and a file name.
2. The directory part is hashed. The hash starts at 0x6F6E6558, the bytes of
   `Xeno` read as a little-endian word, and takes in each byte `c` with
   `h = (h << 13) + h + (h << 7) + c` modulo 2³².
3. Each slot remembers one directory hash and the position of its first file
   record. An equal hash reuses the position. Otherwise
   `xglCdArcDirectoryWalk` walks the records from byte 1 and returns the record
   that follows the matching directory record. The cache that
   `xglCdDirectoryCacheInit` sets up holds one entry for slot 0 and none for the
   other slots, which the search treats the same way.
4. The file records that follow are expanded one by one and compared with the
   file name, length first, then byte by byte. The scan stops at the next
   directory record or at the end of the list.

That puts four demands on a directory, and all three directories meet them.
Every file sits in a directory. The files of a directory come before its
subdirectories. The first file record after a directory record has a full name.
No two directory paths of one group share a hash (82, 8 and 8 paths, no
collision). The comparison is exact and case sensitive. A model of this lookup
finds all 15,225 paths of the three groups at their own record.

```mermaid
sequenceDiagram
    participant C as caller
    participant P as xglCdGetFilePos
    participant F as xglCdArcFileFind
    participant W as xglCdArcDirectoryWalk
    C->>P: data\cf\us\7130.sb
    P->>P: drop the data\ prefix, turn / into a backslash
    P->>F: slot 0, cf\us\7130.sb
    F->>F: hash cf\us\ with the seed Xeno
    alt hash equals the cached one
        F->>F: reuse the cached record position
    else
        F->>W: walk from byte 1 to the cf\us\ record
        W-->>F: first file record of cf\us\ 
    end
    F->>F: expand names until 7130.sb or the next directory
    F-->>P: record: sector, size
    P-->>C: LBN = slot LBN + sector, size
```

### File data, order and padding

Every file starts on a sector boundary. In each group the files cover every
sector after the directory exactly once, with no gap, no overlap and nothing
after the last file. The order on the disc is close to the directory order but
not equal: 25 file records of group 00 and 2 of each story group point to a
lower sector than the record before them.

The reader always fetches whole sectors, so a caller's buffer also receives the
end of the last sector. That end is filled with the 32-byte text of the
directory slack, with the phase tied to the offset in the group. All 14,833
files that do not end on a sector boundary have exactly this filler.

| Group | Files | Files with filler | Filler is the text | Files ending on a sector boundary |
| --- | ---: | ---: | ---: | ---: |
| 00 | 9,867 | 9,591 | 9,591 | 276 |
| 10 | 3,649 | 3,583 | 3,583 | 66 |
| 20 | 1,709 | 1,659 | 1,659 | 50 |

A host-file read, for a path that starts with `\`, pads the last sector with
the count of missing bytes instead.

## The Xc container

### Where Xc is used

2,300 files of group 00 and the story groups begin with the two bytes `Xc`. The
version halfword at +0x02 says how the payload is stored. Two of the five
versions that the decoder knows are used by no file.

| Extension | Where | Version | Storage | Files | Stored bytes | Unpacked bytes | Sections |
| --- | --- | --- | --- | ---: | ---: | ---: | --- |
| `.chr` | `mdl\obj\` (374), `mdl\ene\` (149), `mdl\chr\`, `mdl\rob\`, `mdl\etc\` | 0x0001 | stored | 919 | 287,249,984 | 287,191,168 | `pxy txy xhr epf` |
| `.sme` | `pac\cf\` (363), `pac\bat\` (316), `mg1\com\Motion\` (20) | 0x0001 | stored | 699 | 134,891,328 | 134,846,592 | `xap`, `xap esp`, `xap esp dat`, `xap esp dap` |
| `.wpn` | `mdl\wpn\` | 0x0001 | stored | 134 | 6,016,896 | 6,008,320 | `pxy txy xhr epf xap` |
| `.map` | `mdl\map\bat\` | 0x0001 | stored | 70 | 56,736,832 | 56,732,352 | `pxy txy id dat` (68), `pxy txy id` (2) |
| `.bin` | `mnu\umn.bin`, `mnu\skillbg.bin` | 0x0001 | stored | 2 | 78,016 | 77,888 | `pxy txy` |
| `.map` | `mdl\map\cf\` | 0x0401 | LZ, two copy forms | 404 | 297,695,709 | 648,337,344 | `pxy txy id` |
| `.xep` | `evt\` | 0x0301 | LZ, 16-bit distance | 72 | 296,385,372 | 553,525,280 | no names |
| | | 0x0101, 0x0201 | LZ, 12-bit distance | 0 | | | |

The `.sme` files split into 183 with `xap` alone, 166 with `xap esp`, 315 with
`xap esp dat` and 35 with `xap esp dap`. Inside `mdl\pac\items.chp` lie 24 more
stored `Xc` blocks with the sections `pxy txy xhr epf`, 232,000 bytes in all.
They follow the same rules as the stand-alone files.

### Header

The header is little endian. Files with section names (the tag `Xp` at +0x0E)
have a 64-byte header. The event packs have a 16-byte header without names.

| Offset | Size | Field | Notes |
| --- | --- | --- | --- |
| 0x00 | 2 | Magic | `58 63`, the text `Xc` |
| 0x02 | 2 | Version | 0x0001 stored, 0x0101 or 0x0201 LZ with 12-bit distances, 0x0301 LZ with 16-bit distances, 0x0401 LZ with both copy forms |
| 0x04 | 4 | Unpacked size | Size of the payload after unpacking |
| 0x08 | 4 | Stored size | Size of the payload in the file |
| 0x0C | 2 | Section count | Signed halfword. 1 to 5 in the `Xp` files, 1 in the event packs |
| 0x0E | 2 | Name tag | `58 70` (`Xp`) when names follow, 0 in the event packs |
| 0x10 | 0x30 | Section names | NUL-terminated names packed one after the other, the rest zero. Only with `Xp` |
| 0x40 or 0x10 | stored size | Payload | 0x40 with `Xp`, 0x10 without |

These rules hold in all 2,300 files and in the 24 embedded blocks:

- Header size plus stored size equals the file size.
- In a stored file the unpacked size equals the stored size.
- The number of names in the name area equals the section count, and every
  byte after the last name is zero.
- Each LZ stream unpacks to exactly the unpacked size, and its end code is its
  last byte. No stream is followed by padding.

The halfword at +0x0C is the number of sections and the one at +0x0E is the
tag that announces the names. Every stored file has the 64-byte header, so the short form with the payload at 0x10 occurs only in the
event packs.

This is the whole header and section table of `mnu\umn.bin`, the smaller of
the two `.bin` files, 34,688 bytes.

```
000000  58 63 01 00 40 87 00 00 40 87 00 00 02 00 58 70  Xc..@...@.....Xp
000010  70 78 79 00 74 78 79 00 00 00 00 00 00 00 00 00  pxy.txy.........
000020  00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00  ................
000030  00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00  ................
000040  40 00 00 00 60 63 00 00 c0 63 00 00 50 23 00 00  @...`c...c..P#..
```

Version 0x0001, unpacked and stored size 0x8740 (34,624), two sections named
`pxy` and `txy`. The payload at 0x40 begins with the section table: `pxy` at
payload offset 0x40 with 0x6360 bytes, `txy` at 0x63C0 with 0x2350 bytes. The
second section ends at 0x8710, and the payload runs on to the next multiple of
64, 0x8740.

The smallest stored file of all is `pac\cf\C3_kitten.sme`, 256 bytes, with one
section `xap` of 0x70 bytes at payload offset 0x40.

```
000000  58 63 01 00 c0 00 00 00 c0 00 00 00 01 00 58 70  Xc............Xp
000010  78 61 70 00 00 00 00 00 00 00 00 00 00 00 00 00  xap.............
000040  40 00 00 00 70 00 00 00 00 00 00 00 00 00 00 00  @...p...........
```

```mermaid
flowchart LR
    subgraph file["Xc file with names (2,252 files and blocks)"]
        direction LR
        h["0x00 to 0x0F<br/>Xc, version,<br/>sizes, count, Xp"]
        n["0x10 to 0x3F<br/>section names"]
        p["0x40<br/>payload<br/>(stored or packed)"]
        h --> n --> p
    end
    subgraph xepf["Event pack (72 files)"]
        direction LR
        h2["0x00 to 0x0F<br/>Xc, 0x0301,<br/>sizes, count 1, 0"]
        p2["0x10<br/>LZ stream"]
        h2 --> p2
    end
```

### Section table

The unpacked payload of every file with names begins with a table of one pair
of words per section, in the order of the names.

| Offset in the payload | Size | Field |
| --- | --- | --- |
| 8 × `i` | 4 | Offset of section `i`, counted from the start of the payload |
| 8 × `i` + 4 | 4 | Size of section `i` in bytes, 0 when the section is empty |

The table was checked on all 2,252 files and blocks with names, after
unpacking where needed.

- In 19 field maps every section is empty: each pair is (0x40, 0) and the
  payload is 64 bytes of table and zeros. These are the 76-byte maps
  `E3_ZCF01`, `E3_ZCF02`, `E3_ZCF09` to `E3_ZCF11`, `E3_CIT11`, `E3_DOU10` to
  `E3_DOU12`, `E3_ELS10`, `E3_MOR10` to `E3_MOR13`, `E3_MUJ02`, `E3_MUJ03`,
  `E3_SYU13`, `E3_UMD09` and `E3_UMD10`.
- In the other 2,233 the first section starts at 0x40 and every further
  section starts at the first multiple of 64 after the end of the one before.
  The table area is always rounded up to 64 bytes.
- An empty section keeps an offset, the position where it would start. 1,370
  empty sections in all, most of them `epf` (728), `id` (195), `esp` (188) and
  `xap` (168).
- No section reaches past the payload. The payload ends exactly at the end of
  the last section in 567 files and at the next multiple of 64 in the other
  1,666.

The first bytes of a section show what it holds. The formats of the sections
themselves are described on [Models and textures](models-and-textures.md) and
[Maps and field data](maps-and-field-data.md).

| Section | Non-empty | Smallest | Largest | First four bytes |
| --- | ---: | ---: | ---: | --- |
| `pxy` | 1,533 | 2,272 | 3,409,168 | `pxy\0` in all |
| `txy` | 1,533 | 144 | 2,205,040 | `txy\0` in all |
| `xhr` | 1,016 | 272 | 34,016 | `XHR ` in all |
| `xap` | 665 | 112 | 802,432 | `XAP ` in all |
| `dat` | 375 | 2,048 | 327,680 | `ps2_` in all |
| `epf` | 349 | 80 | 1,360 | `EPF ` in all |
| `esp` | 328 | 3,072 | 358,848 | The size of the section, the first word of an effect chunk header |
| `id` | 260 | 412 | 439,296 | The flags byte 3, the group count and a halfword: `03 08 14 00` in 52, `03 09 14 00` in 13, others |
| `dap` | 15 | 6,208 | 49,216 | `08 00 00 00` in all |

The model files `.chr` have the four sections `pxy`, `txy`, `xhr` and `epf` in
this order, the weapons add an `xap`. `mdl\obj\item005.chr`, 6,272 bytes, shows
the empty sections with offsets:

```
000040  40 00 00 00 40 0d 00 00 80 0d 00 00 90 0a 00 00  pxy at 0x40, 0xD40 bytes
                                                         txy at 0xD80, 0xA90 bytes
000050  40 18 00 00 00 00 00 00 40 18 00 00 00 00 00 00  xhr at 0x1840, empty
                                                         epf at 0x1840, empty
```

### The flag byte

The three LZ schemes share one way of mixing literal bytes and copies. A flag
byte comes first, and its bits are read from bit 7 down to bit 0. A set bit
means that one literal byte follows and goes to the output. A clear bit means
that a copy follows: bytes are taken from the output already written, a
distance back, for a length. When all eight bits are used up, the next byte of
the stream is the next flag byte. Copies may overlap their own output (the
distance can be smaller than the length), which repeats a short pattern. The
decoders copy byte by byte, so an overlapping copy works as intended.

### Stored payload (0x0001)

1,824 files and the 24 embedded blocks store their payload as it is. The
loaders read the sections where they lie. `itemLinksLoadFromChr` in
`src/main/actorGroundShadow.c` calls `xcLocatePayload` on a loaded `.chr`,
which gives the payload address and returns 1 only for version 0x0001. It then
turns the first four pairs of the section table into pointers, payload address
plus offset, for each section whose size is not zero, and leaves a null
pointer for an empty one. `modelViewerResourcesLink` in `src/main/modelViewer.c`
takes the same four sections without the size test. When a stored block goes
through `xcBlockDecode` instead, `xcStreamCopy` copies the payload to the
target.

### LZ with 12-bit distances (0x0101 and 0x0201)

No file uses these two versions. Both reach the same decoder,
`xcDecodeLzShortStream`, version 0x0201 through a wrapper that only calls it.
The decoder reads two bytes per copy.

| Bits | Field |
| --- | --- |
| first byte, high nibble | `L`: length `L` + 3, so 3 to 18 bytes |
| first byte, low nibble, then second byte | `D`: distance, 12 bits, 1 to 4,095 |

A distance of 0 ends the stream.

### LZ with 16-bit distances (0x0301)

The event packs use this form. A copy takes three bytes.

| Byte | Field |
| --- | --- |
| +0 | `n`: length `n` + 1, so 2 to 256 bytes. `n` = 0 ends the stream |
| +1, +2 | `d`, little endian: distance `d` + 1, so 1 to 65,536 |

Over the 72 event packs the streams hold 189,297,745 literals and 26,695,727
copies. 1,144,232 copies overlap themselves, and the longest distance used is
65,536, the largest the form can express. The most common copy lengths are 4
(6,979,831 copies), 16 (3,176,342), 5 (3,026,768) and 12 (2,371,034). A pack file is 42 % to 61 % of the unpacked size.

### LZ with two copy forms (0x0401)

The field maps use this form. A clear flag bit announces a copy, and the next
bit of the same flag byte gives its type.

| Type bit | Bytes | Length | Distance |
| --- | --- | --- | --- |
| 1, short copy | 2: `LLLLDDDD DDDDDDDD` | `L` + 3, 3 to 18 | `D` + 1, 1 to 4,096 |
| 0, long copy | 3: `n`, then `d` little endian | `n` + 1, 2 to 256 | `d` + 1, 1 to 65,536 |
| 0 with `n` = 0 | 1 | | end of the stream |

The short form is the 12-bit form of the versions 0x0101 and 0x0201 with the
distance moved up by one, and the long form is the form of the event packs.
Over the 404 maps the streams hold 169,660,121 literals and 41,911,207 copies,
29,409,850 of them short and 12,501,357 long. 1,825,186 copies overlap
themselves and the longest distance used is 65,536. The most common copy
lengths are 4 (9,446,644), 3 (9,094,114), 5 (3,981,315), 8 (2,915,708) and 16
(2,407,948). A map file is between 12 % and 119 % of the unpacked size.
The 19 empty maps are the ones that grow, from 64 to 76 bytes.

```mermaid
flowchart TD
    f["read a flag byte,<br/>8 bits to go"] --> b{"next bit"}
    b -->|"1"| lit["copy one literal byte"]
    b -->|"0"| t{"next bit of the<br/>same flag byte"}
    t -->|"1"| sh["2 bytes: length L+3,<br/>distance D+1"]
    t -->|"0"| lg{"length byte n"}
    lg -->|"0"| e["end of the stream"]
    lg -->|"not 0"| lo["2 more bytes:<br/>length n+1, distance d+1"]
    lit --> more{"bits left?"}
    sh --> more
    lo --> more
    more -->|yes| b
    more -->|no| f
```

The type bit is taken from the same flag byte, so a copy uses two bits of it. A
copy announced by bit 0 has no bit left for its type. The decoder
`xcDecodeLzTwoBitStream` counts the bits with a counter that starts at 7 and
reloads the flag byte when the counter reaches -1. A copy on bit 0 takes the
counter to -1 inside the copy and then lowers it once more, to -2, so the test
never matches again and the decoder goes on shifting zero bits out of the old
flag byte. Every bit after that would read as a long copy, and the stream would
fall apart. No map has that case. In all 404 streams no copy starts on bit 0.
In 30 maps the end code starts on bit 0, which is safe, because the decoder
returns before the counter matters. The tool that packed the maps must
therefore have placed a literal, or moved on to a new flag byte, whenever a copy
would have landed on bit 0.

```mermaid
stateDiagram-v2
    direction LR
    [*] --> Bit7: flag byte read, counter 7
    Bit7 --> Lower: literal or copy,<br/>counter - 1 (or - 2 for a copy)
    Lower --> Bit7: counter = -1,<br/>read the next flag byte
    Lower --> Lower: counter >= 0
    Lower --> Broken: copy on bit 0,<br/>counter skips -1
    Broken --> Broken: zero bits read as long copies
```

The smallest map, `mdl\map\cf\E3_ZCF01.map`, is one of the empty ones. Its
whole stream is 12 bytes and unpacks to the 64-byte section table.

```
000040  d4                flag byte 1101 0100
        40                bit 7 = 1: literal 40           out 0
        00                bit 6 = 1: literal 00           out 1
        30 00             bit 5 = 0 copy, bit 4 = 1 short:
                          length 3+3 = 6, distance 0+1 = 1 -> six 00 bytes, out 2 to 7
        d0 07             bit 3 = 0 copy, bit 2 = 1 short:
                          length 13+3 = 16, distance 7+1 = 8 -> two more (40, 0) pairs, out 8 to 23
        27 00 00          bit 1 = 0 copy, bit 0 = 0 long:
                          length 0x27+1 = 40, distance 0+1 = 1 -> zeros, out 24 to 63
00004a  00                flag byte 0000 0000
        00                bit 7 = 0 copy, bit 6 = 0 long, length byte 0: end
```

The result is three pairs (0x40, 0) and 40 zero bytes. The copy on bit 1 takes
its type from bit 0, so it is allowed.

`mdl\map\cf\brok_Ts02.map` (752 bytes stored, 4,160 unpacked) is a small map
with real sections. The first tokens of its stream rebuild the section table
and the start of the `pxy` section.

```
000040  fd                flag byte 1111 1101
        40 00 00 00 c0 0a bits 7 to 2: six literals         out 0 to 5
        00 04             bit 1 copy, bit 0 type 1: length 3, distance 5   out 6 to 8
000049  ff                flag byte 1111 1111
        0b 00 00 30 05 00 00 40
                          eight literals                    out 9 to 16
000052  a7                flag byte 1010 0111
        10                bit 7 literal                     out 17
        00 0b             bit 6 copy, bit 5 type 1: length 3, distance 12  out 18 to 20
        2a 00 00          bit 4 copy, bit 3 type 0: length 43, distance 1  out 21 to 63
        70 78 79          bits 2 to 0: literals "pxy"       out 64 to 66
```

The unpacked table reads `pxy` at 0x40 with 0xAC0 bytes, `txy` at 0xB00 with
0x530 bytes and `id` at 0x1040, empty. The section `pxy` starts with its own
tag `pxy\0`.

### How the game unpacks a map

`xcBlockDecode` in `src/main/xc_decode.c` takes an `Xc` block and a target. It
chooses the decoder by the version and finds the payload with
`xcLocatePayload`. Its only caller in the executable is `slotZeroLoadDecode`
in `src/main/stageState.c`. It takes the field map that was read into the pool
block tagged 0xCF010000, finds the block tagged 0xCF080000 or allocates it with
the unpacked size from the header (word 1, +0x04), and unpacks into it.

`xcLocatePayload` returns 0x40 when the halfword at +0x0C is not zero and 0x10
otherwise. That is right for every file with names, because their section
count is at least 1. It would be wrong for an event pack, whose count is also
1 but whose payload starts at 0x10. The event packs never pass through it.

```mermaid
sequenceDiagram
    participant S as slotZeroLoadDecode
    participant Pool as pool
    participant X as xcBlockDecode
    S->>Pool: find the block tagged 0xCF010000
    Pool-->>S: packed map, read earlier
    S->>Pool: find the block tagged 0xCF080000
    opt not there yet
        S->>Pool: allocate unpacked size (+0x04), tag 0xCF080000
    end
    S->>X: decode 0xCF010000 into 0xCF080000
    X->>X: version 0x0401: two-form LZ from +0x40
    X-->>S: section table and sections
```

## Event packs (.xep)

### The files

The 72 event packs `evt\sNNNNNN.xep` hold the data of the cutscenes played by
the event viewer, 43 in group 10 on disc 1 and 29 in group 20 on disc 2. All
72 have the 16-byte header and one LZ stream of version 0x0301. They are the largest packed files of the
game: from 410,790 bytes (`s080300.xep`, 716,128 unpacked) to 9,893,005 bytes
(`s071800.xep`, 16,635,840 unpacked). The unpacked content is described on
[Cutscenes, movies and narrated events](../scripting/cutscenes.md).

The start of `evt\s080300.xep`:

```
000000  58 63 01 03 60 ed 0a 00 96 44 06 00 01 00 00 00  Xc..`.......D.....
000010  fc 08 00 00 00 04 00 11 00 00 63 13 00 bf 02 03
```

| Field | Bytes | Value |
| --- | --- | --- |
| Magic | `58 63` | `Xc` |
| Version | `01 03` | 0x0301 |
| Unpacked size | `60 ed 0a 00` | 716,128 |
| Stored size | `96 44 06 00` | 410,774, the file size minus 16 |
| Section count | `01 00` | 1 |
| Name tag | `00 00` | none |

```
000010  fc                flag byte 1111 1100
        08 00 00 00 04 00 bits 7 to 2: six literals            out 0 to 5
        11 00 00          bit 1 copy: length 0x11+1 = 18, distance 1    out 6 to 23
        63 13 00          bit 0 copy: length 0x63+1 = 100, distance 0x13+1 = 20
                                                               out 24 to 123
00001d  bf                flag byte 1011 1111
        02                bit 7 literal                        out 124
        03 04 00          bit 6 copy: length 4, distance 5     out 125 to 128
```

The stream fills 124 bytes with its first 13 bytes. A distance of 1 with a
length of 18 repeats the zero before it, and the copy of 100 bytes from 20 back
repeats a 20-byte record five times. In this form a copy on bit 0 is ordinary.

### The streaming reader

The event packs do not go through `xcBlockDecode`. When an event starts,
`xenoActorEventOpenFile` in `src/main/XenoActorEvent.c` builds the path
`evt\NAME.xev` and keeps a copy with the last letter turned into `p`, which
names the pack. `xevResourceStreamLoad` in
`src/main/XenoActorEvent_ReadItem.c` then reads and unpacks it.

1. It asks for a stream pool of at least 0xC00000 bytes (12 MiB).
   `xenoActorEventAllocStreamPool` in `src/main/EventViewer.c` hands out
   the whole largest free block of the memory pool, after releasing blocks of
   a fixed tag list one by one when no free block is large enough.
2. It reads the first chunk, the first 4 MiB of the file or the whole file
   when it is smaller, to the end of the first 12 MiB of the pool: the chunk
   lies at pool + 0xC00000 minus its size rounded up to whole sectors.
3. It takes the unpacked size from word 1 of the header (+0x04) and computes
   the end of the output region, unpacked size plus 0x80000.
4. When that end lies past 12 MiB, it frees the pool and allocates one of the
   needed size.
5. It sets up a decoder state with the output at pool + 0x80000 and the
   unpacked size as the bytes still wanted, and feeds the first chunk from
   offset 16, the end of the header.
6. While bytes of the file are left, it reads the next 1 MiB to the fixed
   address 0x980000 and feeds that chunk to the same decoder.
7. It returns the pool. The unpacked pack starts at pool + 0x80000.

The decoder `xevResourceLzssUnpack` is a second copy of the 16-bit form that can
stop at the end of any chunk and go on with the next. It keeps the current flag
byte, the bits left and a copy in progress in its state. It stops when the
wanted bytes reach zero or at the end code. It does not look at the magic or the
version, and it never reads the stored size at +0x08.

```mermaid
sequenceDiagram
    participant E as event start
    participant L as xevResourceStreamLoad
    participant P as pool
    participant CD as reader
    participant U as xevResourceLzssUnpack
    E->>L: evt\NAME.xep (from NAME.xev)
    L->>P: allocate 0xC00000
    L->>CD: first min(4 MiB, size) bytes to the pool end
    L->>L: unpacked = word at +0x04
    opt unpacked + 0x80000 > 0xC00000
        L->>P: free, allocate unpacked + 0x80000
    end
    L->>U: chunk from +16, output at pool + 0x80000
    loop while bytes are left
        L->>CD: next 1 MiB to 0x980000
        L->>U: go on with this chunk
    end
    L-->>E: pool, data from pool + 0x80000
```

The first chunk is unpacked in place: the input lies at the end of the pool and
the output grows from 0x80000 towards it. Output must never overtake the input
not yet read. For all 72 packs the smallest distance between the read position
and the write position during the first chunk is 2,952,899 bytes
(`s021800.xep`), so the margin is wide.

```mermaid
flowchart LR
    subgraph pool["stream pool, 0xC00000 bytes"]
        direction LR
        a["0 to 0x7FFFF<br/>unused by the pack"]
        b["0x80000<br/>output grows →"]
        c["free"]
        d["← first chunk<br/>(up to 4 MiB)<br/>ends at 0xC00000"]
        a --> b --> c --> d
    end
```

Nine packs need more than the 12 MiB pool: `s000300` (16,312,288 bytes
unpacked), `s010100`, `s031200`, `s061700`, `s071800` (16,635,840, the
largest), `s080600`, `s081500`, `s090200` and `s094010`. For them the reader
frees the pool after the first chunk has been read into it and allocates a
larger one, but it keeps the old address of the chunk. The unpacking works
when the new block still holds the chunk. A freed block merges with free
neighbours, and the allocator again hands out the whole largest free block,
so when the old block alone is large enough, the new block is the old block
and the chunk has not moved. When it is not, the allocator releases tagged
blocks until a large enough free block exists, and that block can start
somewhere else. The reader does not check that case.

The later chunks go to the fixed address 0x980000, 1 MiB at most. That
address lies outside the memory pool: the game sets up the pool from
0xE00000 with a size of 0x1200000 bytes (`poolInit` in
`gameRuntimeFullReset`, `src/main/gameLoop.c`), and the area between the
end of the executable's `.bss` at 0x9109C8 and 0xE00000 belongs to no pool
block. The chunks at 0x980000 therefore never overlap the stream pool, for
any of the 72 packs.

## SB script images

### Two kinds of images

All script images of the game are in group 00. They come in two kinds that
share one file format.

| Kind | Path | Files | Bytes in all | Smallest | Largest | Code bytes | Instructions |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Place script | `cf\us\NNNN.sb` | 647 | 10,850,780 | 11,800 (`7130.sb`) | 50,560 | 6,224,744 | 3,185,536 |
| Battle script | `bat\us\XXX_Bnn.sb`, `bat\us\batle_bg.sb` | 68 | 145,196 | 584 (`HOS_B05.sb`) | 8,560 (`MIK_B12.sb`) | 69,597 | 40,170 |

The number of a place script is the number of the place, the same number that
names its scene file `cf\NNNN.t` (see [Events, places and field messages](../scripting/events.md)).
The three letters of a battle script name an area, the same letters as in the
map names `E3_XXXnn`: `HAK` and `MIK` have 13 battle scripts each, `HOS` 8,
`ZDA` 5, `RAV` and `UMD` 4. The place script is loaded into
`gSbPlaceScriptBuffer` (0x14000 bytes) and the battle script of the place into
`gSbBattleScriptArea` (0x10000 bytes). Both hold the largest file of their
kind with room to spare. The battle script is chosen by a key of class
0x06010000, whose name list holds the 68 battle scripts and `batdat.bin` (see
[Where scripts come from](../scripting/sb-vm.md#where-scripts-come-from)).

The directory `us\` below `cf\` and `bat\` is the language directory of the
North American release. The images hold English dialogue next to Japanese
labels. There are no `SBL` library files on either disc.

### Header

The header is 64 bytes, little endian. It was checked on all 715 images.

| Offset | Size | Field | Value in the files |
| --- | --- | --- | --- |
| 0x00 | 4 | Magic | `53 42 20 20`, the text `SB  ` |
| 0x04 | 4 | Flags | 0x00010001 in all 715. The VM sets bit 31 when it links the image |
| 0x08 | 4 | Offset of the code table | 0x40 in all 715 |
| 0x0C | 4 | Offset of the global section | varies |
| 0x10 | 4 | Offset of the string table | varies |
| 0x14 | 4 | Offset of the name table | varies |
| 0x18 | 4 | Offset of the import section | varies |
| 0x1C | 4 | Offset of the keyed records | varies |
| 0x20 | 0x20 | Unused | zero in all 715 |

The VM keeps the address of an attached library at +0x20 when one is linked.
Nothing links one, so the word stays zero.

In every file the sections follow each other in the order of the header fields,
with no gap other than the alignment of the global section, and the keyed
records end at the end of the file.

```mermaid
flowchart TD
    h["header, 64 bytes<br/>SB, flags, six offsets"] --> ct["code table, 12 bytes<br/>12, entry, end of code"]
    ct --> code["code stream<br/>opcode + big-endian operands"]
    code --> pad["0 to 3 zero bytes"]
    pad --> g["global section<br/>8, count, initial values"]
    g --> s["string table<br/>8, count, offsets, texts"]
    s --> n["name table<br/>8, count, (name, position) pairs, names"]
    n --> i["import section<br/>8, count, import words, names"]
    i --> k["keyed records<br/>key 1: source name, then key 0"]
```

### Code table and code

| Offset | Size | Field | Value in the files |
| --- | --- | --- | --- |
| +0 | 4 | Offset of the code stream from the code table | 12 in all 715 |
| +4 | 4 | Position of the first thread | the position of `main` in all 715 |
| +8 | 4 | Highest position a thread may reach | the length of the code stream in all 715 |

The code stream follows at 0x4C. The third word equals the exact end of the
last instruction, so the stream has no trailing bytes. Then 0 to 3 zero bytes
align the global section to a word: 169 place scripts need none, 133 need one,
144 two and 201 three. Each position in the code, such as a jump target or a
thread entry, counts from the first byte of the stream.

### Global section

| Offset | Size | Field |
| --- | --- | --- |
| +0 | 4 | Offset of the values from the start of the section, 8 in all 715 |
| +4 | 4 | Number of global words |
| +8 | 4 × count | Initial values |

The globals are part of the image and start with the values in the file. A
place script has 437 to 1,744 globals (median 448), a battle script 12 to 149
(median 12). Most initial values are zero, but every place script sets 424 to
830 of them. Some of them are the positions of message buffers: a thread that
waits for messages pushes a global that holds the index of its buffer, and the
VM copies a four-word message to the globals from that index on. Others are
tables that the routines index, such as the map jump table that `EVjump` reaches
through globals 14 and up (see [The common routines](#the-common-routines)).

### String table

| Offset | Size | Field |
| --- | --- | --- |
| +0 | 4 | Offset of the index array from the start of the section, 8 in all 715 |
| +4 | 4 | Number of strings |
| +8 | 4 × count | Offset of each string from the end of the index array |
| after the array | varies | The strings, NUL-terminated, back to back, padded with zeros to a word |

A place script has 112 to 312 strings (median 131, 89,644 in all), a battle
script 5 to 58 (936 in all). The strings are of three kinds:

- Labels for the debug print `deb.put`, mostly Japanese, such as `＊BGM設定＊`
  ("BGM setting") or `曲目：日常` ("track: daily life"), and rows of asterisks
  that frame them.
- Lines of dialogue for the talk natives, in English with control tags, such as
  `[Shion]<l6>Let's see.<w15>`. Accented letters such as `é` and `ö` are single
  Latin-1 bytes.
- Names of events, files and objects, such as `s040110` (an event of
  `7130.sb`) or the battle names `B01`.

The Japanese labels are not in one encoding. They are Shift-JIS in 420 place
scripts, EUC-JP in 204 and a mix of the two in 23, so every place script has
some. Of the battle scripts, 44 have no Japanese labels and 24 have Shift-JIS
labels. The EUC pairs that battle scripts contain are symbols of their
English help text (Σ, ■ and the button marks), not labels. 21,417 of the 89,644 strings of the place scripts
are plain ASCII. The labels only go to the debug print, so the mix never shows
in the game.

### Name table

| Offset | Size | Field |
| --- | --- | --- |
| +0 | 4 | Offset of the entries, 8 in all 715 |
| +4 | 4 | Number of entries |
| +8 | 8 × count | Pairs of (name offset counted from the first entry, code position) |
| after the entries | varies | Names, NUL-terminated, padded to a word |

Every image has an entry named `main`, and the first thread starts there. The
entries are sorted by code position in all 715 images, so the name table also
splits the code into routines. A place script has 10 to 118 names (median 18),
a battle script 6 to 46 (median 6). `main` is the last routine in 107 place
scripts and in no battle script. In the other place scripts `main` is followed
by further routines, most often `locater`, `kowaremono` and `getItem` (242
files each), `EOB` (276) and `evt01` (262).

### Import section

| Offset | Size | Field |
| --- | --- | --- |
| +0 | 4 | Offset of the import words, 8 in all 715 |
| +4 | 4 | Number of imports |
| +8 | 4 × count | Import words: owner name offset `<< 16`, method name offset in the low half |
| after the words | varies | Owner and method names, NUL-terminated, each name once |

The name offsets count from the first byte after the import words. An owner
name is stored once even when many methods of it are imported. The linker
replaces each word with a native id at load time. A place script imports 47 to
122 natives (median 80), a battle script 4 to 40 (median 7). Every import of
every image resolves against the native tables of the executable and its battle
overlay, and every import is called at least once by its image.

### Keyed records

The section is a list of records of a key word, a size word and `size` bytes,
ended by a key word 0. Every image has exactly one record, key 1, with the name
of the script as it was before it was built into an image: `US\7130` in
`cf\us\7130.sb` and `HOS_B01` in `bat\us\HOS_B01.sb`. The size is 8 bytes in
714 files and 12 in `batle_bg.sb`. The name is stored with its zero byte and
padded with zeros to a multiple of four bytes, in all 715 images:
`HOS_B01` takes 8 bytes and `batle_bg`, one letter longer, 12. `sbStartImage` looks the record up and does
nothing with it.

### A whole file

`bat\us\HOS_B01.sb` is a battle script of 612 bytes. All of it is shown here.

```
00000000: 5342 2020 0100 0100 4000 0000 f400 0000  SB  ....@.......
00000010: 2c01 0000 9001 0000 fc01 0000 5002 0000  ,...........P...
00000020: 0000 0000 0000 0000 0000 0000 0000 0000  ................
00000030: 0000 0000 0000 0000 0000 0000 0000 0000  ................
00000040: 0c00 0000 0000 0000 a700 0000 2600 184a  ............&..J
00000050: 0023 014c 2303 4c26 0118 4a01 1714 5a19  .#.L#.L&..J...Z.
00000060: 4a02 2300 4d32 0023 015d 4200 0f20 0001  J.#.M2.#.]B.. ..
00000070: 4f1a 0b42 0006 4446 0259 2602 184a 001a  O..B..DF.Y&..J..
00000080: 1507 d015 1b58 1c14 2214 5514 481c 1f4a  .....X..".U.H..J
00000090: 0347 3205 2303 5d42 0045 2000 084f 1500  .G2.#.]B.E ..O..
000000a0: ff08 210a 3d2e 0a14 0c19 4a04 4b21 0b3d  ..!.=.....J.K!.=
000000b0: 2000 064f 180b 4200 262e 0b41 0013 442e   ..O..B.&..A..D.
000000c0: 0a46 0541 0019 442e 0a46 0441 0011 6201  .F.A..D..F.A..b.
000000d0: ffff fff8 0000 0014 ffff fff0 5926 0318  ............Y&..
000000e0: 4a00 3800 184a 0547 2604 184a 0038 0018  J.8..J.G&..J.8..
000000f0: 4a05 4700 0800 0000 0c00 0000 0100 0000  J.G.............
00000100: 0000 0000 0000 0000 0000 0000 0000 0000  ................
00000110: 0600 0000 0000 0000 0000 0000 0000 0000  ................
00000120: 0000 0000 0000 0000 0000 0000 0800 0000  ................
00000130: 0500 0000 0000 0000 0d00 0000 1100 0000  ................
00000140: 2600 0000 3600 0000 2d2d 2d20 6d61 696e  &...6...--- main
00000150: 202d 2d2d 0042 3031 002d 2d2d 2042 6174   ---.B01.--- Bat
00000160: 746c 6520 5374 6172 7420 2d2d 2d00 2d2d  tle Start ---.--
00000170: 2d20 6465 6661 756c 7420 2d2d 2d00 2d2d  - default ---.--
00000180: 2d20 736f 6c30 3033 202d 2d2d 0000 0000  - sol003 ---....
00000190: 0800 0000 0600 0000 3000 0000 0000 0000  ........0.......
000001a0: 3500 0000 1900 0000 3e00 0000 2e00 0000  5.......>.......
000001b0: 4a00 0000 4600 0000 5000 0000 9100 0000  J...F...P.......
000001c0: 5d00 0000 9c00 0000 6d61 696e 006d 6169  ].......main.mai
000001d0: 6e4c 6f6f 7000 6261 7474 6c65 5374 6172  nLoop.battleStar
000001e0: 7400 7468 696e 6b00 6465 6661 756c 7454  t.think.defaultT
000001f0: 6869 6e6b 0073 6f6c 3030 3300 0800 0000  hink.sol003.....
00000200: 0600 0000 0800 0000 0c00 0400 1000 0400  ................
00000210: 1900 0400 2000 0400 2c00 0400 6465 6200  .... ...,...deb.
00000220: 6261 7400 7075 7400 6267 6d00 6d61 7041  bat.put.bgm.mapA
00000230: 6e67 6c65 0073 6574 466f 6700 756e 6974  ngle.setFog.unit
00000240: 5061 7261 4765 7400 7468 696e 6b47 0000  ParaGet.thinkG..
00000250: 0100 0000 0800 0000 484f 535f 4230 3100  ........HOS_B01.
00000260: 0000 0000                                ....
```

| Bytes | Section | Contents |
| --- | --- | --- |
| 0x000 to 0x03F | header | offsets 0x40, 0xF4, 0x12C, 0x190, 0x1FC, 0x250 |
| 0x040 to 0x04B | code table | stream at +12, entry 0, end 0xA7 |
| 0x04C to 0x0F2 | code | 167 bytes, 90 instructions |
| 0x0F3 | alignment | one zero byte |
| 0x0F4 to 0x12B | globals | 8, count 12, then g0 = 1, g5 = 6, the rest 0 |
| 0x12C to 0x18F | strings | 8, count 5, offsets 0, 0x0D, 0x11, 0x26, 0x36, the five texts, 3 zero bytes |
| 0x190 to 0x1FB | names | 8, count 6, pairs (0x30, 0), (0x35, 0x19), (0x3E, 0x2E), (0x4A, 0x46), (0x50, 0x91), (0x5D, 0x9C), the six names |
| 0x1FC to 0x24F | imports | 8, count 6, words 0x00000008, 0x0004000C, 0x00040010, 0x00040019, 0x00040020, 0x0004002C, the names |
| 0x250 to 0x263 | keyed records | key 1, size 8, `HOS_B01`, key 0 |

The import word 0x0004000C reads: owner at offset 4 (`bat`), method at offset
0x0C (`bgm`). The six imports are `deb.put`, `bat.bgm`, `bat.mapAngle`,
`bat.setFog`, `bat.unitParaGet` and `bat.thinkG`.

This is the disassembly of the code. Positions are offsets in the code stream,
the mnemonics are the ones used on this page (see the opcode table in
[Opcode use](#opcode-use)), and the comments give the strings.

```
main:
  0000  26 00              push.str     0          ; "--- main ---"
  0002  18                 push.1
  0003  4a 00              native       deb.put
  0005  23 01              push.entry   mainLoop
  0007  4c                 spawn
  0008  23 03              push.entry   think
  000A  4c                 spawn
  000B  26 01              push.str     1          ; "B01"
  000D  18                 push.1
  000E  4a 01              native       bat.bgm
  0010  17                 push.0
  0011  14 5a              push.i8      90
  0013  19                 push.2
  0014  4a 02              native       bat.mapAngle
  0016  23 00              push.entry   main
  0018  4d                 kill
mainLoop:
  0019  32 00              load.g.t5    g0
  001B  23 01              push.entry   mainLoop
  001D  5d                 recv
  001E  42 00 0f           jz           L002D
  0021  20 00 01           push.u16     1
  0024  4f                 load.gi.t1
  0025  1a                 push.3
  0026  0b                 eq
  0027  42 00 06           jz           L002D
  002A  44                 frame
  002B  46 02              call         battleStart
L002D:
  002D  59                 rewind
battleStart:
  002E  26 02              push.str     2          ; "--- Battle Start ---"
  0030  18                 push.1
  0031  4a 00              native       deb.put
  0033  1a                 push.3
  0034  15 07 d0           push.i16     2000
  0037  15 1b 58           push.i16     7000
  003A  1c                 push.5
  003B  14 22              push.i8      34
  003D  14 55              push.i8      85
  003F  14 48              push.i8      72
  0041  1c                 push.5
  0042  1f                 push.8
  0043  4a 03              native       bat.setFog
  0045  47                 ret
think:
  0046  32 05              load.g.t5    g5
  0048  23 03              push.entry   think
  004A  5d                 recv
  004B  42 00 45           jz           L0090
  004E  20 00 08           push.u16     8
  0051  4f                 load.gi.t1
  0052  15 00 ff           push.i16     255
  0055  08                 and
  0056  21 0a              push.u8      10
  0058  3d                 store.g
  0059  2e 0a              load.g.t1    g10
  005B  14 0c              push.i8      12
  005D  19                 push.2
  005E  4a 04              native       bat.unitParaGet
  0060  4b                 push.result
  0061  21 0b              push.u8      11
  0063  3d                 store.g
  0064  20 00 06           push.u16     6
  0067  4f                 load.gi.t1
  0068  18                 push.1
  0069  0b                 eq
  006A  42 00 26           jz           L0090
  006D  2e 0b              load.g.t1    g11
  006F  41 00 13           jmp          L0082
L0072:
  0072  44                 frame
  0073  2e 0a              load.g.t1    g10
  0075  46 05              call         sol003
  0077  41 00 19           jmp          L0090
L007A:
  007A  44                 frame
  007B  2e 0a              load.g.t1    g10
  007D  46 04              call         defaultThink
  007F  41 00 11           jmp          L0090
L0082:
  0082  62 01 ff ff ff f8  switch       1 case, default L007A
        00 00 00 14 ff ff ff f0         case 20: L0072
L0090:
  0090  59                 rewind
defaultThink:
  0091  26 03              push.str     3          ; "--- default ---"
  0093  18                 push.1
  0094  4a 00              native       deb.put
  0096  38 00              load.l.t1    l0
  0098  18                 push.1
  0099  4a 05              native       bat.thinkG
  009B  47                 ret
sol003:
  009C  26 04              push.str     4          ; "--- sol003 ---"
  009E  18                 push.1
  009F  4a 00              native       deb.put
  00A1  38 00              load.l.t1    l0
  00A3  18                 push.1
  00A4  4a 05              native       bat.thinkG
  00A6  47                 ret
```

The script reads like this. `main` prints a label, starts the threads
`mainLoop` and `think`, sets the battle music `B01` and the map angle (0, 90),
and ends its own thread. `mainLoop` asks for a message into its buffer, whose
index is the initial value of g0 (1). With no message it jumps straight to the
`rewind`, which ends the thread's frame and starts it again at its entry the
next frame. With a message whose first word (global 1) is 3, it calls
`battleStart`, which sets the fog. `think` has its buffer at global 6 (the
initial value of g5). It takes the low byte of global 8 as a unit number,
asks `bat.unitParaGet(unit, 12)` for a value, and when global 6 is 1 it
switches on that value: 20 calls `sol003`, anything else `defaultThink`. Both
hand the unit to `bat.thinkG`. The battle code reaches the two threads by name,
which is why every battle script has a `mainLoop` and a `think`.

```mermaid
flowchart TD
    m["main"] -->|spawn| ml["mainLoop<br/>(message buffer g1)"]
    m -->|spawn| th["think<br/>(message buffer g6)"]
    m --> bgm["bat.bgm B01, bat.mapAngle"]
    m -->|kill main| endm["main ends"]
    ml -->|"message, g1 = 3"| bs["battleStart: bat.setFog"]
    ml -->|"every frame"| ml
    th -->|"message, g6 = 1"| sw{"switch on<br/>unitParaGet(low byte of g8, 12)"}
    sw -->|"20"| sol["sol003: bat.thinkG"]
    sw -->|"other"| def["defaultThink: bat.thinkG"]
    th -->|"every frame"| th
```

## The bytecode as the scripts use it

### Instruction format

An instruction is an opcode byte followed by its operands. The length is fixed
by the opcode, except for the switch. Operands are big-endian, while every
table of the image is little endian. One- and two-byte operands are indices or
numbers, four-byte operands are full words. `push.i8` and `push.i16` extend
their sign, all other operands are unsigned. Jumps and the switch count their
displacement from their own opcode byte. The execution of each opcode is
explained on [The SB virtual machine](../scripting/sb-vm.md#the-opcodes).

All 715 code streams were disassembled from position 0 to the end. Every
stream decodes into whole instructions that end exactly at the third word of
the code table, all 283,444 jump and switch targets fall on the first byte of
an instruction, and every routine of the name table starts on one. The 715 images
hold 3,225,706 instructions, 3,185,536 in the place scripts and 40,170 in the
battle scripts.

### Opcode use

The mnemonics in this table are the ones used on this page. The two
conditional jumps are named after what they do: `jz` jumps when the popped
word is 0 and `jnz` when it is not. Of the 99 opcodes, 65 occur in the files,
62 in the place scripts and 56 in the battle scripts.

| Opcode | Mnemonic | Bytes | Effect | Place scripts: uses | files | Battle scripts: uses | files |
| --- | --- | ---: | --- | ---: | ---: | ---: | ---: |
| 0x00 | `nop` | 1 | nothing | 0 |  | 0 |  |
| 0x01 | `neg` | 1 | negate the top word | 106 | 30 | 0 |  |
| 0x02 | `add` | 1 | left + right | 17,445 | 647 | 320 | 24 |
| 0x03 | `sub` | 1 | left - right | 9,179 | 171 | 10 | 7 |
| 0x04 | `mul` | 1 | left × right | 12,887 | 647 | 62 | 28 |
| 0x05 | `div` | 1 | left / right | 13,388 | 647 | 69 | 28 |
| 0x06 | `mod` | 1 | left mod right | 8 | 3 | 27 | 10 |
| 0x07 | `or` | 1 | bitwise or | 3 | 3 | 0 |  |
| 0x08 | `and` | 1 | bitwise and | 15 | 12 | 159 | 68 |
| 0x09 | `shr` | 1 | arithmetic shift right | 0 |  | 33 | 14 |
| 0x0A | `shl` | 1 | shift left | 0 |  | 0 |  |
| 0x0B | `eq` | 1 | equal | 35,606 | 647 | 568 | 68 |
| 0x0C | `gt` | 1 | greater | 450 | 99 | 155 | 22 |
| 0x0D | `lt` | 1 | less | 6,428 | 647 | 476 | 27 |
| 0x0E | `ge` | 1 | greater or equal | 2,254 | 647 | 91 | 16 |
| 0x0F | `le` | 1 | less or equal | 72,092 | 647 | 95 | 23 |
| 0x10 | `ne` | 1 | not equal | 1,620 | 647 | 103 | 24 |
| 0x11 | `lor` | 1 | either not 0 | 2,157 | 647 | 13 | 8 |
| 0x12 | `land` | 1 | both not 0 | 48,997 | 647 | 137 | 25 |
| 0x13 | `push.i32` | 5 | push a 32-bit number | 63,370 | 647 | 53 | 26 |
| 0x14 | `push.i8` | 2 | push a signed byte | 156,611 | 647 | 2,904 | 68 |
| 0x15 | `push.i16` | 3 | push a signed halfword | 203,897 | 647 | 1,175 | 68 |
| 0x16 | `push.m1` | 1 | push -1 | 4,525 | 647 | 191 | 25 |
| 0x17 | `push.0` | 1 | push 0 | 237,747 | 647 | 3,175 | 64 |
| 0x18 | `push.1` | 1 | push 1 | 349,592 | 647 | 2,610 | 68 |
| 0x19 | `push.2` | 1 | push 2 | 158,900 | 647 | 2,484 | 68 |
| 0x1A | `push.3` | 1 | push 3 | 67,683 | 647 | 711 | 68 |
| 0x1B | `push.4` | 1 | push 4 | 24,645 | 647 | 854 | 29 |
| 0x1C | `push.5` | 1 | push 5 | 35,634 | 647 | 160 | 33 |
| 0x1D | `push.6` | 1 | push 6 | 28,535 | 647 | 86 | 26 |
| 0x1E | `push.7` | 1 | push 7 | 10,835 | 647 | 114 | 24 |
| 0x1F | `push.8` | 1 | push 8 | 15,737 | 647 | 137 | 65 |
| 0x20 | `push.u16` | 3 | push an unsigned halfword | 47,977 | 647 | 491 | 68 |
| 0x21 | `push.u8` | 2 | push an unsigned byte | 45,084 | 647 | 1,534 | 68 |
| 0x22 | `push.entry` | 3 | push the position of a named routine, 16-bit index | 0 |  | 0 |  |
| 0x23 | `push.entry` | 2 | same, 8-bit index | 20,044 | 647 | 374 | 68 |
| 0x24 | `push.null` | 1 | push an empty value (tag 0) | 45,625 | 647 | 0 |  |
| 0x25 | `push.str` | 3 | push a string number, 16-bit | 190 | 8 | 0 |  |
| 0x26 | `push.str` | 2 | same, 8-bit | 244,845 | 647 | 974 | 68 |
| 0x27 | `push.t3` | 3 | push a number with tag 3, 16-bit | 0 |  | 0 |  |
| 0x28 | `push.t3` | 2 | same, 8-bit | 0 |  | 0 |  |
| 0x29 | `load.g.t1` | 3 | push global, 16-bit index, tag 1 | 67,460 | 647 | 0 |  |
| 0x2A | `load.g.t2` | 3 | push global, 16-bit index, tag 2 | 0 |  | 0 |  |
| 0x2B | `load.g.t3` | 3 | push global, 16-bit index, tag 3 | 0 |  | 0 |  |
| 0x2C | `load.g.t4` | 3 | push global, 16-bit index, tag 4 | 0 |  | 0 |  |
| 0x2D | `load.g.t5` | 3 | push global, 16-bit index, tag 5 | 9,007 | 345 | 0 |  |
| 0x2E | `load.g.t1` | 2 | push global, 8-bit index, tag 1 | 39,695 | 647 | 2,086 | 68 |
| 0x2F | `load.g.t2` | 2 | push global, 8-bit index, tag 2 | 647 | 647 | 0 |  |
| 0x30 | `load.g.t3` | 2 | push global, 8-bit index, tag 3 | 0 |  | 0 |  |
| 0x31 | `load.g.t4` | 2 | push global, 8-bit index, tag 4 | 0 |  | 0 |  |
| 0x32 | `load.g.t5` | 2 | push global, 8-bit index, tag 5 | 647 | 647 | 136 | 68 |
| 0x33 | `load.l.t1` | 3 | push local, 16-bit index, tag 1 | 0 |  | 0 |  |
| 0x34 | `load.l.t2` | 3 | push local, 16-bit index, tag 2 | 0 |  | 0 |  |
| 0x35 | `load.l.t3` | 3 | push local, 16-bit index, tag 3 | 0 |  | 0 |  |
| 0x36 | `load.l.t4` | 3 | push local, 16-bit index, tag 4 | 0 |  | 0 |  |
| 0x37 | `load.l.t5` | 3 | push local, 16-bit index, tag 5 | 0 |  | 0 |  |
| 0x38 | `load.l.t1` | 2 | push local, 8-bit index, tag 1 | 64,897 | 647 | 2,580 | 68 |
| 0x39 | `load.l.t2` | 2 | push local, 8-bit index, tag 2 | 0 |  | 0 |  |
| 0x3A | `load.l.t3` | 2 | push local, 8-bit index, tag 3 | 0 |  | 0 |  |
| 0x3B | `load.l.t4` | 2 | push local, 8-bit index, tag 4 | 0 |  | 0 |  |
| 0x3C | `load.l.t5` | 2 | push local, 8-bit index, tag 5 | 0 |  | 0 |  |
| 0x3D | `store.g` | 1 | global[i] = v | 75,693 | 647 | 1,428 | 68 |
| 0x3E | `store.l` | 1 | local[i] = v | 4 | 2 | 5 | 3 |
| 0x3F | `store.g.keep` | 1 | global[i] = v, v stays | 0 |  | 0 |  |
| 0x40 | `store.l.keep` | 1 | local[i] = v, v stays | 0 |  | 0 |  |
| 0x41 | `jmp` | 3 | jump | 134,194 | 647 | 1,375 | 68 |
| 0x42 | `jz` | 3 | pop, jump when 0 | 69,044 | 647 | 1,561 | 68 |
| 0x43 | `jnz` | 3 | pop, jump when not 0 | 0 |  | 0 |  |
| 0x44 | `frame` | 1 | start a call frame | 6,761 | 647 | 721 | 68 |
| 0x45 | `call` | 3 | call a named routine, 16-bit index | 0 |  | 0 |  |
| 0x46 | `call` | 2 | same, 8-bit index | 6,761 | 647 | 721 | 68 |
| 0x47 | `ret` | 1 | return | 9,052 | 647 | 621 | 68 |
| 0x48 | `retv` | 1 | return a value | 5,517 | 647 | 25 | 9 |
| 0x49 | `native` | 3 | call a native, 16-bit import index | 0 |  | 0 |  |
| 0x4A | `native` | 2 | same, 8-bit index | 544,869 | 647 | 5,489 | 68 |
| 0x4B | `push.result` | 1 | push the result of the last native | 96,531 | 647 | 1,260 | 68 |
| 0x4C | `spawn` | 1 | start a thread at an entry | 5,049 | 540 | 154 | 68 |
| 0x4D | `kill` | 1 | end the thread of an entry | 4,308 | 647 | 84 | 68 |
| 0x4E | `drop` | 1 | remove the top word | 582 | 116 | 0 |  |
| 0x4F | `load.gi.t1` | 1 | push the global whose index is on the stack, tag 1 | 20,121 | 647 | 595 | 68 |
| 0x50 | `load.gi.t2` | 1 | push the global whose index is on the stack, tag 2 | 653 | 647 | 3 | 2 |
| 0x51 | `load.gi.t3` | 1 | push the global whose index is on the stack, tag 3 | 0 |  | 0 |  |
| 0x52 | `load.gi.t4` | 1 | push the global whose index is on the stack, tag 4 | 0 |  | 0 |  |
| 0x53 | `load.gi.t5` | 1 | push the global whose index is on the stack, tag 5 | 0 |  | 0 |  |
| 0x54 | `load.li` | 1 | push the local whose index is on the stack, tag 1 | 0 |  | 0 |  |
| 0x55 | `load.li` | 1 | push the local whose index is on the stack, tag 1 | 0 |  | 0 |  |
| 0x56 | `load.li` | 1 | push the local whose index is on the stack, tag 1 | 0 |  | 0 |  |
| 0x57 | `load.li` | 1 | push the local whose index is on the stack, tag 1 | 0 |  | 0 |  |
| 0x58 | `load.li` | 1 | push the local whose index is on the stack, tag 1 | 0 |  | 0 |  |
| 0x59 | `rewind` | 1 | end the frame, restart at the thread entry | 5,317 | 647 | 154 | 68 |
| 0x5A | `yield` | 1 | end the frame | 0 |  | 12 | 9 |
| 0x5B | `wait` | 1 | wait n frames | 17,971 | 647 | 396 | 30 |
| 0x5C | `send` | 1 | send a message | 3,830 | 169 | 0 |  |
| 0x5D | `recv` | 1 | take a message, push found | 5,824 | 647 | 136 | 68 |
| 0x5E | `inc.g` | 1 | global[i] += 1 | 1,525 | 647 | 115 | 26 |
| 0x5F | `inc.l` | 1 | local[i] += 1 | 0 |  | 0 |  |
| 0x60 | `dec.g` | 1 | global[i] -= 1 | 0 |  | 15 | 7 |
| 0x61 | `dec.l` | 1 | local[i] -= 1 | 0 |  | 0 |  |
| 0x62 | `switch` | 8 × count + 6 | jump by a sorted table | 5,466 | 647 | 153 | 68 |

The 34 opcodes that no script uses are 0x00, 0x0A, 0x22, 0x27, 0x28, 0x2A to
0x2C, 0x30, 0x31, 0x33 to 0x37, 0x39 to 0x3C, 0x3F, 0x40, 0x43, 0x45, 0x49,
0x51 to 0x58, 0x5F and 0x61. They fall into a few groups:

- The long forms of `push.entry`, `call` and `native` (0x22, 0x45, 0x49). No
  script has more than 255 routines or imports, so the short forms always do.
- All loads of locals except `load.l.t1` with a byte index, and all loads of
  locals by a computed index (0x54 to 0x58). Locals are the arguments of a
  routine, at most six of them (index 0 to 5), and they are only read as plain
  numbers. Four stores to a local in two place scripts and five in three battle
  scripts are the only writes.
- The tag-3 pushes 0x27 and 0x28. Globals are read with a fixed index
  (`load.g.tN`) or with a computed one (`load.gi.tN`), and written only with a
  computed one: the scripts push the index as a plain number (`push.u8` or
  `push.u16`) and use `store.g`, `inc.g` or `dec.g`. 75,655 of the 75,693
  `store.g` of the place scripts follow a `push.u8` (45,075) or a `push.u16`
  (30,580).
- The stores that keep their value (0x3F, 0x40), the shift left, the no-op and
  `jnz`. Every condition is written as "jump over the block when false", which
  needs only `jz`.

The most frequent instructions of the place scripts are `native` (544,869,
17 % of all instructions), `push.1` (349,592), `push.str` (244,845),
`push.0` (237,747) and `push.i16` (203,897). The many `push.1` and
`push.str` come from the debug print: a string and the argument count 1 precede
168,363 native calls.

### Tags in the code

Each pushed word carries a tag (see
[Tags](../scripting/sb-vm.md#tags)). The scripts use the tags in a fixed way.

| Tag | How the scripts produce it | What it marks |
| --- | --- | --- |
| 0 | `push.null` (45,625 times, place scripts only) | an empty argument |
| 1 | numbers, `push.result`, `load.g.t1`, `load.l.t1`, `load.gi.t1` | a plain number |
| 2 | `push.str`, `load.g.t2` (647, once per place script), `load.gi.t2` (653 in place scripts, 3 in battle scripts) | a string number |
| 4 | `push.entry` | the position of a routine, for `spawn`, `kill`, `send` and `recv` |
| 5 | `load.g.t5` | the index of a message buffer |

The tag-5 loads match the message instructions one for one. The place scripts
have 9,654 `load.g.t5` (9,007 with a 16-bit index, 647 with a byte index) and
9,654 `send` and `recv` (3,830 and 5,824). The battle scripts have 136 of each,
all `recv`.

### The shape of a native call

A native call pushes the arguments from left to right, then the argument count,
then calls the import.

```
  26 70              push.str     112          ; argument 1: "s040110"
  18                 push.1                    ; argument count
  4a 2e              native       runtime.event
```

The count is one of the one-byte pushes `push.0` to `push.8`, or `push.i8` for
the three natives that take more than eight arguments: `runtime.setLocator`
(11 arguments), `sound.sePos` (up to 9) and `sound.seLine` (up to 12). The
counts used in the place scripts are 1 (270,715 calls), 2 (127,341), 3
(47,087), 0 (39,246), 5 (26,517), 4 (14,883), 6 (12,183), 7 (3,574) and 8
(2,341). No call passes fewer arguments than the native's table asks for.

When the script wants the result, `push.result` follows the call at once. That
is the case for 96,531 of the 544,869 calls of the place scripts and 1,260 of
the 5,489 calls of the battle scripts. Most results go straight into a
comparison (`le` 36,300 times, `push.i16` then a comparison 37,691 times).

```mermaid
flowchart LR
    a["push the arguments<br/>left to right"] --> c["push the count<br/>push.0 to push.8<br/>or push.i8"]
    c --> n["native k<br/>(import k)"]
    n --> r{"result wanted?"}
    r -->|"yes, 18 %"| pr["push.result"]
    r -->|"no, 82 %"| next["next statement"]
    pr --> next
```

### Calls of routines

A call of a routine of the same image is always `frame`, then the arguments,
then `call`. The place scripts have 6,761 of each, the battle scripts 721, and the
arguments become the locals of the routine. 9,052 `ret` and 5,517 `retv` end
the routines of the place scripts.

### Conditions and loops

Conditions are always `jz` over the conditional block, loops are a `jz` at
the top and a backward `jmp` at the bottom. The operators `land` (48,997) and
`lor` (2,157) join conditions without short circuit. `le` is the most used
comparison (72,092) because many conditions test a range of the scene flag,
such as `71 <= getSceneFlag(0) && getSceneFlag(0) <= 72`. `div` occurs 13,388
times, in every place script.

### The switch

The switch is the only instruction of variable length: the opcode, a count
byte, a 32-bit default displacement, then a pair of 32-bit value and 32-bit
displacement per case, all displacements from the opcode. The VM searches the
cases with a binary search, so they must be in rising order.

| Cases | Place script switches | Battle script switches |
| ---: | ---: | ---: |
| 1 | 2,578 | 83 |
| 2 | 690 | 25 |
| 3 | 300 | 21 |
| 4 | 303 | 17 |
| 5 to 7 | 85 | 7 |
| 8 | 170 | |
| 9 to 32 | 46 | |
| 33 | 647 | |
| 37, 43 | 2 | |
| 64 | 647 | |

The switches of 33 and 64 cases are in two of the common routines, one each in
every place script (see [The common routines](#the-common-routines)).

The cases are in rising order in all switches but two. In `cf\us\2950.sb` the
switch at code position 0x2FB4 has the values 800, 801, 801, 802 and on, and in
`cf\us\4400.sb` the switch at 0x3605 has 200, 200, 202. The binary search still
finds a case for every value, but only one of each pair is ever reached: the
first 801 in `2950.sb` and the second 200 in `4400.sb`. The other target of
each pair is dead code.

### Threads

| Instruction | Place scripts | Battle scripts |
| --- | --- | --- |
| `spawn` | 5,049 in 540 files | 154, in all 68 |
| `kill` | 4,308, in all 647 | 84, in all 68 |
| `recv` | 5,824, in all 647 | 136, two per file |
| `send` | 3,830 in 169 files | none |
| `rewind` | 5,317, in all 647 | 154, in all 68 |
| `yield` | none | 12 in 9 files |
| `wait` | 17,971, in all 647 | 396 in 30 files |

Each `spawn`, `kill`, `send` and `recv` comes right after a `push.entry` that
names the thread by its routine. A `main` that has done its work ends itself with `push.entry main` and `kill`,
as in `7130.sb` and `HOS_B01.sb`. A thread that serves messages is a routine that
starts with `recv` and ends with `rewind`, so it runs once per frame from its
entry, as `mainLoop` and `think` do in [A whole file](#a-whole-file).

```mermaid
stateDiagram-v2
    direction LR
    [*] --> Entry: spawn (push.entry R)
    Entry --> Body: recv into the buffer
    Body --> Rewind: no message, jz
    Body --> Work: message found
    Work --> Rewind: done
    Rewind --> Entry: next frame
    Entry --> [*]: kill (push.entry R)
```

## The place scripts

### Shape of a place script

A place script is a set of routines followed or preceded by `main`. The engine
starts a thread at `main` when the place is set up, and posts messages to
handler threads while the player moves around (see
[Events, places and field messages](../scripting/events.md)). The smallest place script,
`cf\us\7130.sb` (11,800 bytes, 6,628 bytes of code, 437 globals, 113 strings,
10 routines, 47 imports), has nothing but the common routines and a `main` of
22 bytes:

```
main:
  19CE  26 70              push.str     112          ; "s040110"
  19D0  18                 push.1
  19D1  4a 2e              native       runtime.event
  19D3  44                 frame
  19D4  14 75              push.i8      117
  19D6  15 20 c1           push.i16     8385
  19D9  16                 push.m1
  19DA  13 00 01 86 9f     push.i32     99999
  19DF  46 07              call         RtEv_M_setUp
  19E1  23 09              push.entry   main
  19E3  4d                 kill
```

It starts the event `s040110`, calls `RtEv_M_setUp` with four numbers and
ends. 99999 is the value that the common routines read as "none".

### The common routines

The first nine routines of every place script have the same names, in the same
order, at the start of the code.

| Routine | Bytes | Variants | Natives it calls (in `7130.sb`) |
| --- | ---: | ---: | --- |
| `runtime_M_setDoorAttr` | 101 | 1 | `runtime.setDoorParam`, `runtime.setDoorAttr`, `seg.getAddrOn`, `runtime.setNumber` |
| `runtime_M_SikomiEncount` | 116 | 1 | `runtime.exist`, `objx.setAttr`, `objx.scale`, `enepc.setAlgoType`, `enepc.setParams`, `runtime.clearTrap`, `runtime.encount` |
| `LocaTelop` | 50 | 5 | `objx.setAttr`, `runtime.setNumber`, with a `wait` of 90 frames between |
| `seg_M_doorTalk` | 150 | 5 | `seg.addrOn`, `seg.getAddrOn`, `runtime.getItem`, `runtime.setDoorAttr`, `objx.setAttr` |
| `objx_M_ptChMode` | 385 | 5 | `talk.Msg`, `talk.Sel`, `talk.SelResult`, `fade.Out`, `fade.In`, `mm.ptGetMode`, `mm.ptChangeMode_Load`, `runtime.setPos`, `runtime.setPcSpeed`, `cam.MovSignal` and others |
| `sound_M_setBGM` | 2,954 | 5 | `runtime.getSysParam` (84 calls), `runtime.getSceneFlag` (38), `deb.put` (108), `sound.setBGM` |
| `pt_change` | 2,639 | 1 | `mm.ptIn`, `mm.ptOut`, `mm.ptSetGuest`, `mm.ptChangeMode`, `runtime.kisekae`, `runtime.setFlag`, `runtime.setIntermis`, `deb.put` (231) and others |
| `RtEv_M_setUp` | 78 | 5 | `runtime.setSceneFlag`, `runtime.getSysParam`, `runtime.mapJump`, and calls of `pt_change` and `EVjump` |
| `EVjump` | 133 to 163 | 6 | `runtime.getSysParam`, `runtime.setNextMap`, `runtime.mapJump`, `deb.put` |

The table counts the different byte strings of each routine over the 647
files. The variants of one routine have the same opcodes in the same order and
differ only in the index operands, because the order of strings and imports
differs between files. `EVjump` comes in two opcode sequences of different
length.

`sound_M_setBGM` reads `runtime.getSysParam(3)` into global 12, then tests
the scene flag `runtime.getSceneFlag(0)` and further system parameters
against a long chain of ranges. Each
range sets global 11 to a music key, such as 0x05100073, and prints a
Japanese label for the debug print. A switch of 33 cases on global 11 then
prints the name of the track (`曲目：U.M.N.空間`, "track: U.M.N. space") and
`sound.setBGM(g11)` plays it. The 32 music keys run from 0x05100019 to
0x051000A2, the 33rd case is 0. The switch only feeds the debug print, the
music itself comes from the chain of ranges.

`pt_change` switches with 64 cases on its argument, a story point. Each case
prints a label such as `パーティ変更処理` ("party change") or `着せ替え処理`
("costume change"), and calls `mm.ptInit`, `mm.ptIn` and `runtime.kisekae`
with character keys such as 0x02000006, or `runtime.setIntermis` for a save
between chapters (`章またぎセーブ`). The routine is byte-identical in all 647
files.

`EVjump` reads `runtime.getSysParam(0)` into global 436 and walks a table.
Global 435 counts the entries, and entry `i` is a pair of globals whose index
is held in global 14 + `i`. A pair whose first value is 9999 ends the table,
and the routine returns 1. A pair whose first value equals the system parameter
makes it jump to the map in its second value, through `runtime.setNextMap` when
the parameter is 8000 or more and through `runtime.mapJump` below that, and the
routine returns 0. `RtEv_M_setUp` stores the result in
global 434 and does its own `mapJump` when no pair matched.

```mermaid
flowchart TD
    m["main"] --> ev["runtime.event(name)"]
    ev --> su["RtEv_M_setUp(a, b, c, d)"]
    su --> f{"a = 99999?"}
    f -->|no| sf["runtime.setSceneFlag(a)"]
    f -->|yes| pt["pt_change(a)"]
    sf --> pt
    pt --> sp{"getSysParam(4) = 0?"}
    sp -->|yes| mj1["mapJump when b is not 99999"]
    sp -->|no| ej["EVjump: search the table<br/>for getSysParam(0)"]
    ej --> hit{"found?"}
    hit -->|"yes"| jump["setNextMap or mapJump"]
    hit -->|"no (9999 reached)"| mj2["mapJump(b, c)"]
```

## The battle scripts

Every battle script has a `main`, a `mainLoop`, a `battleStart` and a
`think`, as in [A whole file](#a-whole-file). `main` starts the two message
threads, and the battle code posts to them by name. The other routines are thinking routines that `think` picks by a unit
value, such as `sol003` and `defaultThink` in `HOS_B01.sb`. `batle_bg.sb` is the one battle script
that is not tied to an area.

The battle scripts import from four owners besides `deb`. The E.S. battles are
the ones that import `robo`.

| Owners imported | Battle scripts |
| --- | ---: |
| `bat`, `deb` | 39 |
| `bat`, `bcam`, `deb` | 13 |
| `bat`, `bcam`, `deb`, `math`, `robo` | 14 |
| `bat`, `deb`, `robo` | 2 |

The most called natives of the battle scripts are `deb.put` (566 calls),
`robo.addCmd` (458 in 14 files), `bat.unitParaGet` (285, in all 68),
`bat.thinkSet` (226), `bcam.Look` and `bcam.Pos` (196 each), `math.random`
(179) and `robo.search` (172).

The battle scripts use `yield`, `dec.g` (15) and `shr` (33), which no place
script uses, and none of `push.null`, `send` or the loads of globals with a
16-bit index.

## Natives in the scripts

### Imports against the tables

The native tables of the executable and of the battle overlay register 22
owners with 327 named methods. The table of `mm` in the executable has 22
methods and no end entry. The 12 bytes after it are the start of the next
variable, whose first word is 0x00010204. The registration takes them as a 23rd
method with the name pointer 0x00010204, an address in low memory outside the
executable, and a null function, and stops at the record after it, whose first
word is 0. The registry therefore holds 328 entries. Every `mm` import of the scripts names one of the 22 real methods, which come
before it.

Every import of the 715 images names a registered method. 290 of the 327 named
methods are called by at least one script, 37 by none.

| Owner | Code | Methods registered | Methods called | Place script calls | Battle script calls | Methods never called |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| `deb` | main | 1 | 1 | 224,499 | 566 |  |
| `runtime` | main | 52 | 49 | 145,667 |  | `loadEnemy`, `openingNarr`, `chgTarget` |
| `objx` | main | 24 | 23 | 30,671 |  | `setFootID` |
| `cfmap` | main | 14 | 11 | 6,294 |  | `setFloorLightRatio`, `setFootEffect`, `setAnimFlg` |
| `math` | main | 4 | 4 | 1,624 | 183 |  |
| `sound` | main | 16 | 14 | 7,092 |  | `sePan`, `roboFoot` |
| `inv` | main | 1 | 1 | 3 |  |  |
| `cam` | main | 26 | 24 | 22,583 |  | `AngYZ`, `MovBlur` |
| `effcam` | main | 7 | 7 | 5,997 |  |  |
| `bcam` | main | 11 | 11 |  | 923 |  |
| `extalk` | main | 7 | 7 | 7,592 |  |  |
| `talk` | main | 11 | 8 | 11,665 |  | `PosReserve`, `EvtScr`, `DebSlot` |
| `id` | main | 10 | 8 | 1,775 |  | `elvSetBox`, `slopeSet` |
| `enepc` | main | 12 | 12 | 21,442 |  |  |
| `mm` | main | 22 (+1 stray) | 19 | 48,260 |  | `ptSetAtk`, `ptInTo_Load`, `ptSetAtk_Load` |
| `seg` | main | 3 | 3 | 3,892 |  |  |
| `database` | main | 2 | 2 | 2,752 |  |  |
| `modelviewer` | main | 1 | 0 |  |  | `setFlag` |
| `fade` | main | 5 | 3 | 3,025 |  | `Wipe`, `Cross` |
| `filter` | main | 7 | 3 | 24 |  | `Negaposi`, `Correct`, `Gradation`, `GradFrame` |
| `bat` | OV02 | 60 | 51 | 12 | 2,452 | `partyParaSet`, `thinkChk`, `boostChk`, `msgOn`, `msgOff`, `batInitLight`, `setLight`, `motSet`, `liveGet` |
| `robo` | OV02 | 31 | 29 |  | 1,365 | `setTargetBIC`, `getInstance` |

`deb.put`, the debug print, is the most called native by far: 224,499 calls in
the place scripts and 566 in the battle scripts, from 4 calls in a battle script to 380 in one place script. It takes a string
and up to seven more values. 157,051 calls pass one argument, 66,097 two and
1,917 more than two.
After it come `runtime.getSysParam` (56,522 calls), `runtime.getSceneFlag`
(25,244), `mm.ptSetGuest` (15,528), `objx.setAttr` (14,453),
`runtime.setFlag` (9,187), `mm.ptIn` and `mm.ptOut` (9,061 each).

Twelve place scripts call a native of the battle owner `bat`, which is
registered at every place set-up as well: `bat.learnElset` in `1140`,
`1490`, `3570` and `3850`, `bat.learnSPset` in `3620`, `4070`, `4110`,
`4150`, `4190`, `4400` and `4470`, and `bat.spAdd` in `1250`. The owners
`bcam` and `robo` are only called by battle scripts, all others except `bat`,
`deb` and `math` only by place scripts.

```mermaid
flowchart LR
    subgraph place["647 place scripts"]
        cf["544,869 native calls"]
    end
    subgraph battle["68 battle scripts"]
        bt["5,489 native calls"]
    end
    cf --> mainowners["deb, runtime, objx, cfmap, math,<br/>sound, inv, cam, effcam, extalk, talk,<br/>id, enepc, mm, seg, database, fade, filter"]
    cf -->|"12 calls"| batown["bat"]
    bt --> batown
    bt --> bo["bcam, robo, math, deb"]
```

### Call sites of every native

The table lists every native that a script calls, with the minimum number of
arguments from its table entry, the number of calls and of files in each kind
of script, and the argument counts that occur at the call sites. The owners are
in the order of registration.

| Native | Minimum arguments | Place script calls | Place script files | Battle script calls | Battle script files | Argument counts seen |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `deb.put` | 1 | 224,499 | 647 | 566 | 68 | 1 to 8 |
| `runtime.setNumber` | 2 | 8,717 | 647 |  |  | 3 to 4 |
| `runtime.setPos` | 1 | 5,816 | 647 |  |  | 5 |
| `runtime.setLocator` | 8 | 843 | 192 |  |  | 11 |
| `runtime.setPcSpeed` | 1 | 2,667 | 647 |  |  | 1 |
| `runtime.setFog` | 8 | 503 | 439 |  |  | 8 |
| `runtime.setColorFilter` | 1 | 10 | 10 |  |  | 6 |
| `runtime.setMapAlphaInvert` | 1 | 1 | 1 |  |  | 1 |
| `runtime.setMapColor` | 3 | 87 | 74 |  |  | 3 |
| `runtime.setFadeColor` | 3 | 16 | 13 |  |  | 3 |
| `runtime.setBattleMap` | 1 | 146 | 141 |  |  | 1 |
| `runtime.setDoorAttr` | 3 | 2,769 | 647 |  |  | 3 |
| `runtime.setDoorParam` | 2 | 3,919 | 647 |  |  | 3 to 5 |
| `runtime.openDoor` | 1 | 270 | 118 |  |  | 1 to 2 |
| `runtime.closeDoor` | 1 | 146 | 78 |  |  | 1 |
| `runtime.encount` | 1 | 665 | 647 |  |  | 1 to 2 |
| `runtime.encountBoss` | 1 | 29 | 29 |  |  | 1 to 4 |
| `runtime.message` | 2 | 1,033 | 276 |  |  | 2 |
| `runtime.jumpPos` | 3 | 627 | 225 |  |  | 3 to 6 |
| `runtime.jumpLocator` | 1 | 30 | 26 |  |  | 1 |
| `runtime.mapPreload` | 1 | 1,168 | 469 |  |  | 1 |
| `runtime.mapJump` | 1 | 2,297 | 647 |  |  | 2 to 3 |
| `runtime.getSceneFlag` | 0 | 25,244 | 647 |  |  | 0 |
| `runtime.setSceneFlag` | 1 | 919 | 647 |  |  | 1 |
| `runtime.getFlag` | 1 | 2,231 | 191 |  |  | 1 |
| `runtime.setFlag` | 2 | 9,187 | 647 |  |  | 2 |
| `runtime.getSysParam` | 1 | 56,522 | 647 |  |  | 1 |
| `runtime.setSysParam` | 2 | 53 | 46 |  |  | 2 |
| `runtime.event` | 1 | 67 | 67 |  |  | 1 |
| `runtime.mpeg2` | 1 | 36 | 36 |  |  | 1 |
| `runtime.padRead` | 1 | 12 | 12 |  |  | 1 |
| `runtime.analogRead` | 1 | 16 | 5 |  |  | 1 |
| `runtime.setNextMap` | 1 | 1,174 | 647 |  |  | 2 |
| `runtime.jumpToNext` | 0 | 256 | 256 |  |  | 0 |
| `runtime.getItem` | 2 | 705 | 647 |  |  | 2 |
| `runtime.setItem` | 3 | 70 | 36 |  |  | 3 to 4 |
| `runtime.kisekae` | 2 | 8,411 | 647 |  |  | 2 |
| `runtime.setTrap` | 3 | 1 | 1 |  |  | 3 |
| `runtime.shootTrap` | 0 | 1 | 1 |  |  | 0 |
| `runtime.clearTrap` | 0 | 659 | 647 |  |  | 0 |
| `runtime.minigame` | 0 | 4 | 4 |  |  | 0 |
| `runtime.setIntermis` | 1 | 6,470 | 647 |  |  | 1 to 2 |
| `runtime.vibration` | 0 | 30 | 8 |  |  | 4 |
| `runtime.abort` | 0 | 1 | 1 |  |  | 0 |
| `runtime.exist` | 0 | 668 | 647 |  |  | 1 |
| `runtime.shadowRange` | 2 | 488 | 426 |  |  | 2 |
| `runtime.setKonishi` | 0 | 27 | 27 |  |  | 2 to 7 |
| `runtime.dynamaki` | 0 | 1 | 1 |  |  | 1 |
| `runtime.warningOff` | 0 | 647 | 647 |  |  | 1 |
| `runtime.waitRead` | 0 | 8 | 8 |  |  | 0 |
| `objx.setSize` | 1 | 398 | 130 |  |  | 4 to 5 |
| `objx.setOffsetPivot` | 1 | 25 | 7 |  |  | 4 |
| `objx.setAttr` | 2 | 14,453 | 647 |  |  | 3 |
| `objx.setAttr2` | 2 | 22 | 8 |  |  | 3 |
| `objx.setUnduID` | 1 | 21 | 12 |  |  | 2 |
| `objx.setParent` | 2 | 242 | 46 |  |  | 2 |
| `objx.setCollision` | 2 | 102 | 44 |  |  | 2 |
| `objx.getParam` | 2 | 3,071 | 205 |  |  | 2 |
| `objx.setParam` | 3 | 2,510 | 401 |  |  | 3 |
| `objx.setRGB` | 4 | 2 | 1 |  |  | 4 |
| `objx.delete` | 1 | 1,937 | 647 |  |  | 1 to 2 |
| `objx.move` | 2 | 1,489 | 178 |  |  | 5 |
| `objx.moveOffset` | 2 | 134 | 26 |  |  | 5 |
| `objx.rotate` | 2 | 1,413 | 259 |  |  | 4 to 5 |
| `objx.scale` | 2 | 1,906 | 647 |  |  | 5 |
| `objx.transparent` | 3 | 1,982 | 218 |  |  | 3 |
| `objx.progress` | 2 | 24 | 18 |  |  | 3 |
| `objx.pause` | 2 | 88 | 15 |  |  | 2 |
| `objx.isModelPC` | 1 | 433 | 110 |  |  | 1 |
| `objx.setTargetOffset` | 1 | 137 | 36 |  |  | 4 |
| `objx.sendSignal` | 2 | 57 | 15 |  |  | 2 |
| `objx.trapEffect` | 1 | 2 | 1 |  |  | 1 |
| `objx.sikomi` | 2 | 223 | 82 |  |  | 2 to 3 |
| `cfmap.setGravity` | 0 | 4 | 4 |  |  | 2 |
| `cfmap.setFloorLightID` | 0 | 503 | 431 |  |  | 1 |
| `cfmap.setFloorLightRatio2` | 2 | 841 | 432 |  |  | 5 |
| `cfmap.setLight` | 1 | 2,277 | 505 |  |  | 7 |
| `cfmap.setPointLight` | 8 | 143 | 30 |  |  | 8 |
| `cfmap.unsetPointLight` | 1 | 12 | 1 |  |  | 1 |
| `cfmap.setAnimFrame` | 2 | 1,001 | 34 |  |  | 2 |
| `cfmap.setAnimSpeed` | 2 | 1,227 | 25 |  |  | 2 |
| `cfmap.visibleMapParts` | 2 | 39 | 8 |  |  | 2 |
| `cfmap.transparentMapParts` | 2 | 239 | 38 |  |  | 2 to 3 |
| `cfmap.setShootParams` | 0 | 8 | 8 |  |  | 2 |
| `math.atan` | 2 | 7 | 7 |  |  | 2 |
| `math.cos` | 1 | 799 | 647 |  |  | 1 |
| `math.sin` | 1 | 803 | 647 | 4 | 2 | 1 |
| `math.random` | 2 | 15 | 6 | 179 | 14 | 2 |
| `sound.setBGM` | 1 | 909 | 647 |  |  | 1 |
| `sound.changeBGM` | 1 | 47 | 42 |  |  | 1 to 3 |
| `sound.se` | 1 | 3,631 | 647 |  |  | 1 to 4 |
| `sound.seStop` | 1 | 265 | 91 |  |  | 1 to 4 |
| `sound.seFade` | 3 | 34 | 9 |  |  | 3 to 5 |
| `sound.sePos` | 5 | 654 | 266 |  |  | 5 to 9 |
| `sound.seLine` | 8 | 138 | 35 |  |  | 8 to 12 |
| `sound.seID` | 2 | 152 | 47 |  |  | 6 |
| `sound.adxLoad` | 1 | 194 | 64 |  |  | 1 to 2 |
| `sound.adxPlay` | 0 | 194 | 64 |  |  | 0 to 2 |
| `sound.adxFade` | 2 | 56 | 18 |  |  | 2 to 3 |
| `sound.panMode` | 1 | 270 | 265 |  |  | 1 |
| `sound.panPos` | 1 | 293 | 265 |  |  | 2 to 5 |
| `sound.fx` | 1 | 255 | 251 |  |  | 1 |
| `inv.Rat` | 2 | 3 | 3 |  |  | 2 |
| `cam.DefMov` | 2 | 411 | 411 |  |  | 2 |
| `cam.Mov` | 4 | 505 | 229 |  |  | 4 |
| `cam.Start` | 2 | 2,213 | 474 |  |  | 2 |
| `cam.Exit` | 0 | 2,213 | 474 |  |  | 0 |
| `cam.Line` | 1 | 847 | 365 |  |  | 1 |
| `cam.CamID` | 1 | 505 | 297 |  |  | 1 |
| `cam.Pos` | 3 | 444 | 223 |  |  | 3 |
| `cam.AngXYZ` | 3 | 1,201 | 414 |  |  | 3 |
| `cam.Len` | 1 | 922 | 402 |  |  | 1 |
| `cam.LockX` | 1 | 93 | 64 |  |  | 1 |
| `cam.LockY` | 1 | 50 | 35 |  |  | 1 |
| `cam.LockZ` | 1 | 40 | 23 |  |  | 1 |
| `cam.Act` | 3 | 1,939 | 474 |  |  | 3 |
| `cam.Limit` | 4 | 1,938 | 474 |  |  | 4 |
| `cam.Pers` | 1 | 2,213 | 474 |  |  | 1 |
| `cam.Front` | 1 | 2,147 | 447 |  |  | 1 |
| `cam.Mode` | 1 | 811 | 346 |  |  | 1 |
| `cam.FocusA` | 5 | 54 | 12 |  |  | 5 |
| `cam.FocusB` | 5 | 54 | 12 |  |  | 5 |
| `cam.Chgid` | 1 | 12 | 5 |  |  | 1 |
| `cam.RotZ` | 1 | 1 | 1 |  |  | 1 |
| `cam.Cfcam` | 0 | 2,566 | 428 |  |  | 1 to 3 |
| `cam.MovSignal` | 0 | 1,347 | 647 |  |  | 0 |
| `cam.Focus` | 0 | 57 | 33 |  |  | 2 |
| `effcam.Look` | 5 | 103 | 96 |  |  | 5 |
| `effcam.LookAct` | 3 | 540 | 67 |  |  | 3 |
| `effcam.AngXY` | 4 | 2,289 | 390 |  |  | 4 to 5 |
| `effcam.AngZ` | 3 | 5 | 2 |  |  | 3 |
| `effcam.Pos` | 5 | 2,356 | 390 |  |  | 5 |
| `effcam.PosCircle` | 5 | 18 | 16 |  |  | 5 |
| `effcam.Pers` | 3 | 686 | 217 |  |  | 3 |
| `bcam.AB` | 2 |  |  | 102 | 24 | 2 |
| `bcam.Start` | 1 |  |  | 102 | 24 | 1 |
| `bcam.Pos` | 4 |  |  | 196 | 24 | 4 |
| `bcam.Look` | 4 |  |  | 196 | 24 | 4 |
| `bcam.Cvr` | 2 |  |  | 95 | 24 | 2 |
| `bcam.RotZ` | 1 |  |  | 113 | 16 | 1 |
| `bcam.Wait` | 1 |  |  | 41 | 14 | 1 |
| `bcam.Over` | 6 |  |  | 13 | 13 | 6 |
| `bcam.Overcam` | 0 |  |  | 59 | 10 | 0 |
| `bcam.Def` | 2 |  |  | 3 | 3 | 2 |
| `bcam.SoroMode` | 0 |  |  | 3 | 3 | 0 |
| `extalk.Msg` | 0 | 2,214 | 91 |  |  | 2 to 3 |
| `extalk.Exit` | 1 | 215 | 35 |  |  | 1 |
| `extalk.MsgWait` | 1 | 1,536 | 80 |  |  | 1 |
| `extalk.KeyWait` | 1 | 576 | 58 |  |  | 1 |
| `extalk.NpclenGet` | 1 | 622 | 70 |  |  | 1 |
| `extalk.HearReserve` | 1 | 227 | 29 |  |  | 1 |
| `extalk.ScaleReserve` | 1 | 2,202 | 89 |  |  | 1 |
| `talk.Msg` | 0 | 2,405 | 647 |  |  | 2 to 3 |
| `talk.Think` | 0 | 28 | 4 |  |  | 2 |
| `talk.Sys` | 0 | 11 | 7 |  |  | 1 to 2 |
| `talk.Sel` | 1 | 1,697 | 647 |  |  | 1 |
| `talk.SelResult` | 0 | 1,696 | 647 |  |  | 0 |
| `talk.EvtMsg` | 0 | 4,766 | 246 |  |  | 6 |
| `talk.EvtEnd` | 0 | 1,059 | 256 |  |  | 0 |
| `talk.Slot` | 1 | 3 | 3 |  |  | 1 |
| `id.elvActive` | 0 | 191 | 56 |  |  | 2 |
| `id.elvNoOut` | 0 | 319 | 56 |  |  | 2 |
| `id.elvMove` | 0 | 717 | 88 |  |  | 5 |
| `id.slopeSpeed` | 0 | 63 | 21 |  |  | 4 |
| `id.slopeoff` | 0 | 1 | 1 |  |  | 2 |
| `id.keepoff` | 0 | 356 | 55 |  |  | 2 |
| `id.camxid` | 0 | 95 | 22 |  |  | 2 |
| `id.seid` | 0 | 33 | 14 |  |  | 1 |
| `enepc.setAlgoType` | 0 | 3,061 | 647 |  |  | 3 |
| `enepc.setParams` | 0 | 3,354 | 647 |  |  | 4 to 8 |
| `enepc.talkAlgoType` | 0 | 588 | 70 |  |  | 2 |
| `enepc.talkStart` | 0 | 653 | 60 |  |  | 1 |
| `enepc.talkEnd` | 0 | 670 | 58 |  |  | 1 |
| `enepc.pause` | 0 | 1,685 | 339 |  |  | 1 |
| `enepc.action` | 0 | 150 | 81 |  |  | 1 |
| `enepc.motion` | 0 | 4,104 | 261 |  |  | 6 |
| `enepc.ExMotion` | 0 | 1,043 | 257 |  |  | 2 |
| `enepc.defaultMotion` | 0 | 1,524 | 255 |  |  | 3 |
| `enepc.lookat` | 0 | 3,116 | 259 |  |  | 5 |
| `enepc.move` | 0 | 1,494 | 254 |  |  | 8 |
| `mm.ptInit` | 0 | 647 | 647 |  |  | 0 |
| `mm.ptIn` | 1 | 9,061 | 647 |  |  | 1 to 7 |
| `mm.ptInTo` | 2 | 2,588 | 647 |  |  | 2 |
| `mm.ptOut` | 0 | 9,061 | 647 |  |  | 0 to 4 |
| `mm.ptSetLeader` | 1 | 1,944 | 647 |  |  | 1 |
| `mm.ptGetLeader` | 0 | 199 | 48 |  |  | 1 |
| `mm.ptChangeMode` | 0 | 5,854 | 647 |  |  | 1 |
| `mm.ptGetNum` | 0 | 15 | 4 |  |  | 0 to 1 |
| `mm.ptGetMember` | 1 | 32 | 4 |  |  | 2 |
| `mm.ptGetMode` | 0 | 704 | 647 |  |  | 0 |
| `mm.ptIn_Load` | 1 | 656 | 647 |  |  | 3 to 7 |
| `mm.ptOut_Load` | 0 | 9 | 3 |  |  | 0 |
| `mm.ptSetLeader_Load` | 1 | 9 | 3 |  |  | 1 |
| `mm.ptChangeMode_Load` | 0 | 1,941 | 647 |  |  | 1 |
| `mm.ptSaveUMNParty` | 0 | 2 | 2 |  |  | 0 |
| `mm.ptSetGuest` | 2 | 15,528 | 647 |  |  | 2 |
| `mm.EnSeg` | 0 | 1 | 1 |  |  | 0 |
| `mm.OpenMenu` | 0 | 4 | 4 |  |  | 1 |
| `mm.OpenShop` | 1 | 5 | 4 |  |  | 1 |
| `seg.addrOn` | 2 | 1,941 | 647 |  |  | 2 |
| `seg.getAddrOn` | 1 | 1,950 | 647 |  |  | 1 |
| `seg.getComplete` | 0 | 1 | 1 |  |  | 0 |
| `database.setFlag` | 2 | 2,750 | 25 |  |  | 2 |
| `database.getComplete` | 0 | 2 | 1 |  |  | 0 |
| `fade.In` | 4 | 1,513 | 647 |  |  | 5 |
| `fade.Out` | 4 | 1,509 | 647 |  |  | 5 |
| `fade.Clear` | 0 | 3 | 3 |  |  | 0 |
| `filter.Monochrome` | 5 | 6 | 6 |  |  | 5 |
| `filter.Fog` | 4 | 11 | 6 |  |  | 4 |
| `filter.Clear` | 0 | 7 | 7 |  |  | 0 |
| `bat.thinkG` | 1 |  |  | 108 | 68 | 1 |
| `bat.thinkDmgG` | 1 |  |  | 1 | 1 | 1 |
| `bat.thinkSet` | 4 |  |  | 226 | 14 | 4 |
| `bat.tgtGet` | 2 |  |  | 125 | 14 | 2 |
| `bat.tgtBicGet` | 3 |  |  | 53 | 9 | 3 |
| `bat.tgtBicOnlyChk` | 2 |  |  | 1 | 1 | 2 |
| `bat.unitParaGet` | 2 |  |  | 285 | 68 | 2 |
| `bat.unitParaSet` | 3 |  |  | 122 | 14 | 3 |
| `bat.tecParaGet` | 2 |  |  | 11 | 8 | 2 |
| `bat.partyParaGet` | 2 |  |  | 36 | 10 | 2 |
| `bat.statGet` | 2 |  |  | 52 | 18 | 2 |
| `bat.statSet` | 3 |  |  | 11 | 8 | 3 |
| `bat.statClr` | 3 |  |  | 5 | 2 | 3 |
| `bat.boost` | 2 |  |  | 42 | 13 | 2 |
| `bat.boostAct` | 1 |  |  | 12 | 7 | 1 |
| `bat.statBadProtect` | 3 |  |  | 2 | 1 | 3 |
| `bat.spAdd` | 2 | 1 | 1 |  |  | 2 |
| `bat.rnd` | 1 |  |  | 143 | 14 | 1 |
| `bat.VPadEnable` | 0 |  |  | 111 | 15 | 0 |
| `bat.VPadDisable` | 0 |  |  | 113 | 15 | 0 |
| `bat.VPadSet` | 1 |  |  | 14 | 1 | 1 |
| `bat.msgOpen` | 3 |  |  | 139 | 15 | 3 |
| `bat.msgWait` | 0 |  |  | 34 | 4 | 0 |
| `bat.msgClose` | 0 |  |  | 139 | 15 | 0 |
| `bat.tutorial` | 0 |  |  | 2 | 2 | 0 |
| `bat.showCursor` | 2 |  |  | 5 | 3 | 2 |
| `bat.hideCursor` | 0 |  |  | 5 | 3 | 0 |
| `bat.setFog` | 8 |  |  | 63 | 63 | 8 |
| `bat.mapAngle` | 2 |  |  | 68 | 66 | 2 |
| `bat.mapColor` | 3 |  |  | 7 | 7 | 3 |
| `bat.learnSPset` | 1 | 7 | 7 |  |  | 1 |
| `bat.learnElset` | 1 | 4 | 4 |  |  | 1 |
| `bat.mapFieldType` | 1 |  |  | 14 | 14 | 1 |
| `bat.sndMode` | 1 |  |  | 32 | 31 | 1 |
| `bat.bgm` | 1 |  |  | 73 | 67 | 1 |
| `bat.adxPlay` | 1 |  |  | 2 | 1 | 1 |
| `bat.adxWait` | 0 |  |  | 2 | 1 | 0 |
| `bat.caption` | 1 |  |  | 60 | 10 | 1 |
| `bat.captionWait` | 0 |  |  | 60 | 10 | 0 |
| `bat.scale` | 2 |  |  | 3 | 3 | 2 |
| `bat.rainLoad` | 0 |  |  | 5 | 1 | 0 |
| `bat.rainLoadWait` | 0 |  |  | 5 | 1 | 0 |
| `bat.rain` | 0 |  |  | 9 | 4 | 0 |
| `bat.rainOff` | 0 |  |  | 5 | 1 | 0 |
| `bat.faceSet` | 2 |  |  | 74 | 9 | 2 |
| `bat.eneSet` | 0 |  |  | 12 | 6 | 0 |
| `bat.partsHide` | 2 |  |  | 5 | 1 | 2 |
| `bat.partsShow` | 2 |  |  | 5 | 1 | 2 |
| `bat.cinemaOn` | 0 |  |  | 77 | 10 | 0 |
| `bat.cinemaOff` | 0 |  |  | 62 | 10 | 0 |
| `bat.motGet` | 1 |  |  | 12 | 9 | 1 |
| `robo.addCmd` | 2 |  |  | 458 | 14 | 2 |
| `robo.terminateCmd` | 1 |  |  | 100 | 14 | 1 |
| `robo.dispTecList` | 1 |  |  | 2 | 2 | 1 |
| `robo.setTarget` | 2 |  |  | 154 | 14 | 2 |
| `robo.addAnimaPoint` | 2 |  |  | 8 | 6 | 2 |
| `robo.eventStart` | 1 |  |  | 54 | 13 | 1 |
| `robo.eventEnd` | 0 |  |  | 54 | 13 | 0 |
| `robo.kaoOpen` | 4 |  |  | 7 | 3 | 4 |
| `robo.kaoOpen2` | 4 |  |  | 29 | 6 | 4 |
| `robo.kaoWait` | 0 |  |  | 29 | 6 | 0 |
| `robo.searchBIC` | 2 |  |  | 14 | 5 | 2 |
| `robo.search` | 2 |  |  | 172 | 14 | 2 |
| `robo.checkAnima` | 2 |  |  | 22 | 8 | 2 |
| `robo.checkSpecial` | 2 |  |  | 35 | 6 | 2 |
| `robo.flagOn` | 2 |  |  | 25 | 12 | 2 |
| `robo.dispSkillName` | 1 |  |  | 46 | 14 | 2 |
| `robo.msgOpen` | 4 |  |  | 48 | 13 | 4 |
| `robo.msgWait` | 0 |  |  | 25 | 3 | 0 |
| `robo.msgClose` | 0 |  |  | 47 | 13 | 0 |
| `robo.checkLeader` | 0 |  |  | 1 | 1 | 1 |
| `robo.menuCtrl` | 2 |  |  | 5 | 1 | 2 |
| `robo.tutorial` | 0 |  |  | 3 | 2 | 0 |
| `robo.showCursor` | 2 |  |  | 7 | 1 | 2 |
| `robo.hideCursor` | 0 |  |  | 3 | 1 | 0 |
| `robo.mapRotXY` | 2 |  |  | 2 | 2 | 2 |
| `robo.specialFlag` | 1 |  |  | 6 | 6 | 1 |
| `robo.isManual` | 1 |  |  | 1 | 1 | 1 |
| `robo.setAlpha` | 2 |  |  | 4 | 4 | 2 |
| `robo.damageKind` | 0 |  |  | 4 | 4 | 0 |

## Leftovers and oddities

- The directory slack and the padding of every file hold the text
  `MONOLITHSOFT Xenosaga Episode.2`. The discs were built with the tool of
  the previous game.
- The directory records still know a packed-file bit with an extra size field.
  No record uses it, and packing moved into the `Xc` container.
- Five files cross from one 1 GiB piece into the next. That is harmless,
  because the reader treats a group as one run of sectors.
- The directory buffer is declared with 37,504 bytes, but the directories fill
  up to 164,480 bytes of the 196,608 bytes between its address and the next
  variable.
- 25 file records of group 00 and 2 of each story group point to a lower sector
  than the record before them, so the disc order differs a little from the
  directory order.
- The versions 0x0101 and 0x0201 of `Xc` are used by no file. 0x0201 reaches
  the decoder of 0x0101 through a wrapper.
- `xcLocatePayload` would give a wrong payload position for the event packs,
  which have a section count of 1 and the payload at 0x10. The event packs use
  their own reader, so it never matters.
- The decoder of version 0x0401 loses its place when a copy starts on bit 0 of
  a flag byte. No map has such a copy, and 30 maps have the end code there,
  which is safe.
- 19 field maps are empty shells of 76 bytes whose sections are all empty.
- The reader of the event packs keeps the old address of the first chunk when
  it has to replace its pool for nine large packs.
- The `mm` native table has no end entry, which adds a 23rd method with a
  name pointer into low memory and a null function to the registry.
- The labels of the place scripts are in Shift-JIS in some files and EUC-JP in
  others, sometimes both in one file.
- `sound_M_setBGM` has a switch of 33 cases that only prints the track name,
  in every place script.
- Two switches have duplicate case values (`2950.sb` and `4400.sb`), which
  leaves one target of each pair unreachable.
- Every image carries its source name in a keyed record that the game looks up
  and ignores.
- The conditional jump 0x43 is never used, and with it 33 more of the 99
  opcodes.
- 37 natives are registered but called by no script, among them four of the
  seven `filter` natives (`Negaposi`, `Correct`, `Gradation`, `GradFrame`,
  while `Monochrome`, `Fog` and `Clear` are called), the wipe and cross fades
  `fade.Wipe` and `fade.Cross`, the only native of `modelviewer` and nine
  natives of the battle owner `bat`.

## Unknowns

- How the tool that packed the field maps avoided copies on bit 0. All 404
  maps behave as if it never placed one there, but no file shows the rule.
- What the flags word 0x00010001 of the script images means. It is the same
  in all 715 images. The VM reads only bit 31 (`sbImageLinkImports` in
  `src/main/sb_vm.c`), which it sets itself when it links the image.
- Why the event packs carry a section count of 1 with no section table. No
  code reads the count of an event pack: `xevResourceStreamLoad` reads only
  the unpacked size at +0x04 of the header.

The keyed record of `batle_bg.sb`, the address 0x980000 of the event pack
reader and the first bytes of the `id` and `esp` sections are settled above.

## Source files

| File | What it holds for these formats |
| --- | --- |
| `src/main/xgl_cd.c` | The archive slots, `xglCdArcInit`, `xglCdArcFileFind`, `xglCdArcDirectoryWalk`, `xglCdArcNameExpand`, `xglCdGetFilePos`, `xglCdReadFilePart`, `xglCdDiskCheck` and the directory buffer |
| `src/main/xc_decode.c` | `xcBlockDecode`, `xcLocatePayload`, `xcStreamCopy`, the three LZ decoders and the resource keys |
| `include/main/xc_decode.h` | The declarations of the `Xc` code |
| `src/main/stageState.c` | `slotZeroLoadDecode`, the only caller of `xcBlockDecode` |
| `src/main/actorGroundShadow.c`, `src/main/modelViewer.c` | `itemLinksLoadFromChr` and `modelViewerResourcesLink`, which read the sections of stored files in place |
| `src/main/XenoActorEvent.c` | `xenoActorEventOpenFile`, which names the event pack |
| `src/main/XenoActorEvent_ReadItem.c` | `xevResourceStreamLoad` and `xevResourceLzssUnpack`, the reader of the event packs |
| `src/main/EventViewer.c` | The event viewer that plays the packs |
| `src/main/sb_vm.c`, `include/main/sb_vm.h` | The script image header, the section accessors, `sbStartImage`, `sbImageLinkImports`, the opcode handlers and `sbOpLengthTable` |
| `src/main/sb_natives.c` | `vmStringGet` (the string table) and the `fade` and `filter` natives |
| `src/main/sbNativeOwners.c` | `sbPlaceScriptLoad` and `sbBattleScriptLoad` with the buffers of the place and battle scripts |
| `src/main/gameScene.c` | The place set-up that registers the native owners and starts the place script |
| `src/main/partyNatives.c` | The `mm` native table without an end entry |
| `src/ov02/formation_records.c`, `src/ov02/robo_think.c` | The `bat` and `robo` native tables of the battle overlay |
