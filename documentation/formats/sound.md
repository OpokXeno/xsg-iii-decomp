# Sound files

The sound data of Xenosaga Episode III comes in two families, one for each of
the two sound systems of the game. The SNDF sound driver (`SNDFI.IRX` on the
IOP, which names itself "SNDF Driver Ver 2.27k") plays everything that is
built from short samples: menu sounds, footsteps, the sounds of maps, the
sounds of battle units and the sounds of the minigame. Its data is
the *DTPK bank*, one block (magic `ps2_DTPK`) that holds the tables of the
sounds and their SPU2 ADPCM samples together. Banks are stored alone, as
`.dat` files and in the `dat` section of battle `.sme` packs, or several in
one *bank list*, the `.dap` files and the `dap` section of field `.sme`
packs.

The second family is recorded audio. All music, the voiced lines of battles,
the voices of map scenes and the sound tracks of real-time events are CRI ADX
streams (`.adx`), read from the disc and decoded while they play.

SNDF is a driver module of its own, so the layouts of its banks are read from
the bytes of the files. Every structural statement below was checked by a
parser on all banks of the discs: 1,460 banks in 950 files and pack sections.
The meaning of a field comes from the values it holds, from the way the game
code installs a bank and numbers its sounds, and from the slots the banks are
installed in. Where a meaning is only a likely reading, the text says so. How
the game loads and plays the data is described in
[Audio](../architecture/audio.md).

[← Back to the overview](../README.md) · [Files and resources](../architecture/files-and-resources.md)

## Contents

- [Files at a glance](#files-at-a-glance)
- [How the files work together](#how-the-files-work-together)
- [Bank lists](#bank-lists)
- [DTPK banks](#dtpk-banks)
- [The table directory](#the-table-directory)
- [The cue table](#the-cue-table)
- [Tone cues and sequence cues](#tone-cues-and-sequence-cues)
- [Tones, key records and the other tables](#tones-key-records-and-the-other-tables)
- [Samples](#samples)
- [Bank families and bank slots](#bank-families-and-bank-slots)
- [Bank ids](#bank-ids)
- [Banks inside .sme packs](#banks-inside-sme-packs)
- [The minigame banks](#the-minigame-banks)
- [ADX streams](#adx-streams)
- [Unused, missing and duplicate files](#unused-missing-and-duplicate-files)
- [Source files](#source-files)

## Files at a glance

All sound files sit in the archives as plain files, and none of them is
packed (the archives are described in
[Files and resources](../architecture/files-and-resources.md) and
[Scripts and archives](scripts-and-archives.md)). The banks and most ADX
streams are in archive group 00, the common data that both discs carry. The
voices of map scenes and the sound tracks of events are in the story group of
each disc, group 10 on disc 1 and group 20 on disc 2.

| Kind | Where | Files | Bytes | Magic | Read by | Checked |
| --- | --- | --- | --- | --- | --- | --- |
| Bank list | `snd\dat\*.dap` | 606 | 69,099,392 | none, an offset table | `seBankInstall` (`src/main/sound_driver.c`) | all 606 (1,097 banks) |
| Bank list | `mg1\com\Sound\system\MINI_SYS.dap` | 1 | 337,984 | none, an offset table | `soundBankLoad` (`src/ov04/minigame_main.c`) | 1 (5 banks) |
| Single bank | `mg1\com\Sound\voice\MINI_*.dat` | 20 | 2,646,016 | `ps2_DTPK` | `soundBankLoad` | all 20 |
| Bank list in a pack | `dap` section of `pac\cf\*.sme` | 15 | | none, an offset table | `streamInstallPoll` (`src/main/gameLoopRuntime.c`) | all 15 (30 banks) |
| Single bank in a pack | `dat` section of `pac\bat\*.sme` | 308 | | `ps2_DTPK` | `soundSlotLoadNext` (`src/ov02/battle_sound_slots.c`) | all 308 |
| ADX stream | `snd\adx\` and its directories `bat_voice`, `sys`, `mev`, `evt` | 5,593 | 844,886,422 | `80 00` ... `(c)CRI` | the CRI ADX library through the sound slots | all 5,592 that are not empty |

Another 27 pack sections are named `dap` or `dat` but have a length of 0:
the `dap` sections of the 20 minigame packs in `mg1\com\Motion\` and the
`dat` sections of `pac\bat\E3eru01.sme` to `E3eru04.sme` and
`etl086.sme` to `etl088.sme`.

The banks hold 10,552 samples with 7,107 seconds of sound in all, about two
hours. The ADX streams hold 9.65 hours.

## How the files work together

A bank is useless until it is installed in a *bank slot* of SNDF. The game
keeps 48 bank slots. Each slot has a fixed first *sound number*, and
installing a bank gives its sounds the numbers that follow (see
[Audio: Sound numbers and bank slots](../architecture/audio.md#6-sound-numbers-and-bank-slots)).
A bank list fills consecutive slots, one slot per entry, starting with the
slot the caller names. That is how one file can bring the sounds of a whole
map, or the steps of one character on all grounds of an area.

The game reads every bank file into EE memory with its own file code and
passes the address to `seBankInstall`, which hands each bank to SNDF and then
reads the bank's cue table to assign the sound numbers. The samples end up
in the sound memory of the SPU2, which plays them. A bank without samples of its own names a
bank whose samples it plays (the link field of the header).

ADX streams take another path. The game builds a *location key* for the file
(its first sector and length) and gives it to one of four ADX players, the
*sound slots*. The player reads the sectors as it plays.

The diagram shows which code reads which file and where the result goes.

```mermaid
flowchart LR
    subgraph disc["Disc"]
        M["snd\dat\Master.dap"]
        A["snd\dat\AREA.dap<br/>AREAnn.dap, me_NNNNNN.dap"]
        F["snd\dat\fs_who_AREA.dap"]
        S1["pac\cf\*.sme<br/>dap section"]
        S2["pac\bat\*.sme<br/>dat section"]
        G["mg1\com\Sound\...<br/>MINI_SYS.dap, MINI_*.dat"]
        X["snd\adx\...\*.adx"]
    end
    subgraph ee["EE memory"]
        I["seBankInstall<br/>seBankRegister"]
        K["location key<br/>first sector + length"]
    end
    subgraph iop["IOP"]
        SN["SNDF<br/>48 bank slots"]
        AD["CRI ADX<br/>4 sound slots"]
    end
    M -->|"slots 0-3"| I
    A -->|"slots 16-17 or 20-21"| I
    F -->|"slots 7-13"| I
    S1 -->|"slots 14-15"| I
    S2 -->|"battle slots"| I
    G -->|"minigame slots"| I
    I --> SN
    X --> K --> AD
```

The game never asks SNDF to read a bank by itself. `seBankLoadNumbered` in
`src/main/sound_driver.c` would build `snd\dat\<number>.dat` and let the
driver load it, but nothing calls the function and the directory holds no
`.dat` file.

## Bank lists

A bank list is a small offset table followed by banks. It has no magic. A
file whose first word is the text "ps2_" (`0x5F327370`) is a single bank, any
other first word starts a list, and that is the test `seBankInstall` makes.

### Layout

The list is little endian. Checked on all 622 lists: the 606 files of
`snd\dat\`, `MINI_SYS.dap` and the 15 `dap` sections of `.sme` packs.

| Offset | Size | Field | Notes |
| --- | --- | --- | --- |
| 0x00 | 4 | Table size | The size in bytes of the end offsets that follow, 4 per entry. Seen: 0x08 to 0x1C, so 2 to 7 entries |
| 0x04 | 4 × n | End offsets | The end of each bank, counted from the data start. An entry equal to the one before it marks an empty slot |
| ... | | Padding | Zero bytes up to the data start |
| 0x40 | | Banks | The data start is the first 64-byte boundary after the table, 0x40 in every file. The first bank starts there, and each further bank starts at the end of the one before |

The checks that held on all 622 lists:

- every end offset is a multiple of 0x800, so every bank starts 0x40 bytes
  past a 2048-byte boundary of the file,
- the end offsets never decrease,
- the last end offset plus 0x40 is the size of the file, so no list has
  trailing bytes,
- the bytes between the table and the data start are zero.

Entry `i` of a list goes to bank slot `first + i`, where `first` is the slot
the caller names. An empty entry skips its slot without touching it. The map
lists use that to reach slot 20 from slot 16 (see
[Bank families and bank slots](#bank-families-and-bank-slots)).

```mermaid
flowchart TB
    H["0x00 table size n × 4"] --> T["0x04 end offsets<br/>e0, e1, ... e(n-1)"]
    T --> Z["zero padding<br/>up to 0x40"]
    Z --> B0["bank 0<br/>0x40 to 0x40 + e0"]
    B0 --> B1["bank 1<br/>0x40 + e0 to 0x40 + e1"]
    B1 --> BN["...<br/>last bank ends at the end of the file"]
```

Over the 622 lists, the entries form eight patterns. In the table, "x" is an
entry with a bank and "." an empty entry, read from the first slot on.

| Pattern | Lists | Who has it |
| --- | --- | --- |
| `....x` | 439 | map lists that only fill slot 20 |
| `xx` | 66 | area lists (slots 16, 17), footstep lists of 34 walkers and areas, and the 15 pack lists |
| `xxxx` | 36 | `Master.dap` and 35 footstep lists |
| `xxxxx` | 29 | 28 footstep lists and `MINI_SYS.dap` |
| `xxxxxxx` | 21 | footstep lists |
| `xxxxxx` | 14 | footstep lists |
| `....xx` | 10 | map lists that fill slots 20 and 21 |
| `xxx` | 7 | footstep lists |

### Example: Master.dap

`snd\dat\Master.dap` is 395,328 bytes long. Its first 32 bytes:

```
00000000: 1000 0000 0070 0500 00a8 0500 00e8 0500
00000010: 0008 0600 0000 0000 0000 0000 0000 0000
```

The table size is 0x10, so four entries follow: 0x57000, 0x5A800, 0x5E800
and 0x60800. The four banks therefore sit at 0x40, 0x57040, 0x5A840 and
0x5E840, with sizes 0x57000, 0x3800, 0x4000 and 0x2000, and the file ends at
0x60840. `seLoadMasterBank` installs the list at slot 0, so the banks fill
slots 0 to 3.

## DTPK banks

A DTPK bank is one block that SNDF takes as it is. It begins with two
headers, the bank header (magic `ps2_DTPK`) and the table header (magic
`ps2_TBLD`), then the tables of the bank, and, when the bank has samples of
its own, a sample area (magic `ps2_VAGD`) with the SPU2 ADPCM data.

### Layout

Everything in a bank is little endian, and every offset inside a bank counts
from the bank's first byte. Checked on all 1,460 banks: 1,097 in the lists of
`snd\dat\`, 5 in `MINI_SYS.dap`, the 20 minigame `.dat` files, 30 in the 15
`dap` sections and the 308 `dat` sections of `.sme` packs.

```mermaid
flowchart TB
    H["0x00 bank header<br/>'ps2_DTPK', sizes, link"]
    T["0x60 table header<br/>'ps2_TBLD', bank id,<br/>pointers T0 to T9"]
    TB["0xC0 tables T0 to T9<br/>up to the table size"]
    P1["zero padding<br/>up to the table area"]
    V["sample area<br/>'ps2_VAGD' chunk, then samples"]
    P2["zero padding<br/>up to the bank size"]
    H --> T --> TB --> P1 --> V --> P2
```

### Bank header

| Offset | Size | Field | Notes |
| --- | --- | --- | --- |
| 0x00 | 8 | Magic | `ps2_DTPK` |
| 0x08 | 4 | Version | 0x4C02 in all 1,460 banks |
| 0x0C | 4 | Bank size | The bytes up to the next bank of the list, or to the end of the file. A multiple of 0x800 |
| 0x10 | 4 | Table size | The end of the last table, counted from the bank start |
| 0x14 | 4 | | 0 in all banks |
| 0x18 | 4 | Sample area size | The size of the sample area, 0 when the bank has no samples |
| 0x1C | 4 | Table area | The next multiple of 0x800 above the table size. The sample area starts here |
| 0x20 | 4 | Link | 0 when the bank has samples. In a bank without samples either 0 or `0x80000000` plus the id of the bank whose samples it plays |
| 0x24 | 60 | | 0 in all banks |
| 0x60 | 8 | Magic | `ps2_TBLD` |
| 0x68 | 4 | Version | 0x4C02 in all banks |
| 0x6C | 4 | | With samples: the offset of table T9 minus 0x80. Without samples: 0 |
| 0x70 | 20 | | 0 in all banks |
| 0x84 | 4 | Bank id | A number unique to the content of the bank (see [Bank ids](#bank-ids)) |
| 0x88 | 4 | | Bytes `00 n 20 00` with `n` from 1 to 16. Meaning unknown |
| 0x8C | 4 | | 0xFFFF in 1,458 banks, 0x6FF and 0x2FF once each |
| 0x90 | 4 | | 0x6FE0 in 1,459 banks, 0 once |
| 0x94 | 4 | | 0x6FE0 in 1,413 banks, 0x80 in 46, 0 once |
| 0x98 | 40 | Table pointers | Ten words, the offsets of the tables T0 to T9. 0 marks a table the bank does not have |
| 0xC0 | | Tables | T0 always starts here |

The sizes always agree with each other. A bank without samples is exactly
as long as its table area. A bank with samples is as long as the next
multiple of 0x800 above the table area plus the sample area. Both roundings
go to the next multiple above, so a table size of exactly 0x800 would still
get a table area of 0x1000. No bank has trailing bytes beyond its size, and
the padding after the table size is zero in all 1,460 banks.

Of the 1,460 banks, 1,378 have samples. The other 82 split into three groups:

- 49 banks have a link. They play the samples of another bank that must
  already be installed. Their link always names a bank that has samples.
- 33 banks have neither samples nor a link. Each is 2,048 bytes long and
  none of its tones points to a sample, so its sounds are silent. They are
  placeholders (see [Bank families and bank slots](#bank-families-and-bank-slots)).

### Example: the first bank of Master.dap

The first bank of `Master.dap` starts at 0x40 of the file. Its headers:

```
00000040: 7073 325f 4454 504b 024c 0000 0070 0500  ps2_DTPK.L...p..
00000050: c047 0000 0000 0000 0023 0500 0048 0000  .G.......#...H..
000000a0: 7073 325f 5442 4c44 024c 0000 2447 0000  ps2_TBLD.L..$G..
000000c0: 0000 0000 0000 0000 000e 2000 ff06 0000  .......... .....
000000d0: e06f 0000 e06f 0000 c000 0000 b801 0000  .o...o..........
000000e0: b013 0000 b414 0000 0000 0000 0000 0000  ................
000000f0: f843 0000 2c44 0000 3044 0000 a447 0000  .C..,D..0D...G..
```

The bank is 0x57000 bytes long, its tables end at 0x47C0, and its samples
take 0x52300 bytes. The table area is 0x4800, and 0x4800 + 0x52300 rounded
up to the next multiple of 0x800 gives the bank size 0x57000. The link is 0.
The bank id at +0x84 is 0. The word at +0x8C is 0x6FF, the only bank with
that value. The ten pointers are 0xC0, 0x1B8, 0x13B0, 0x14B4, 0, 0, 0x43F8,
0x442C, 0x4430 and 0x47A4. The three other banks of the file have no samples
and the link `0x80000000`, so they play the samples of bank 0.

## The table directory

The ten pointers at +0x98 name the tables of a bank. Their offsets rise in
the order T0 to T9 and all of them lie inside the table size, so a table ends
where the next present one begins, and the last one ends at the table size.
They are called T0 to T9 here after their position, because the bytes give
no names.

| Table | Present in | Contents |
| --- | --- | --- |
| T0 | all 1,460 banks | Groups of 16-byte records, meaning unknown ([below](#t0-record-groups)) |
| T1 | all 1,460 banks | The tones, records of 0x50 bytes ([below](#t1-tones)) |
| T2 | all 1,460 banks | A table of 260 bytes in 1,459 banks: the word 1 and 256 bytes that are the same in every bank. One bank has 388 bytes starting with the word 2 |
| T3 | 1,458 banks | The cue table, the only table the game reads ([The cue table](#the-cue-table)) |
| T4 | 932 banks | The key records of tone cues ([below](#t4-key-records)) |
| T5 | no bank | |
| T6 | 2 banks | 0x34 bytes in the first bank of `Master.dap`, 0x94 bytes in the fourth bank of `fs_cha_HAK.dap` (id 365). Meaning unknown |
| T7 | 1,458 banks | Four zero bytes |
| T8 | 1,378 banks | The sample table, present exactly when the bank has samples ([Samples](#samples)) |
| T9 | all 1,460 banks | A zero tail of 8 to 36 bytes that ends at the table size |

Six presence patterns occur. In the table, "x" marks a present table and "."
an absent one, from T0 to T9.

| Pattern | Banks | Which banks |
| --- | --- | --- |
| `xxxxx..xxx` | 931 | banks with samples and tone cues |
| `xxxx...xxx` | 445 | banks with samples and sequence cues only |
| `xxxx...x.x` | 80 | banks without samples |
| `xxx......x` | 2 | the slot-20 banks of `MOR02.dap` and `MOR07.dap`, which have no cue table and no T7 |
| `xxxx..xxxx` | 1 | the first bank of `Master.dap` |
| `xxxxx.xxxx` | 1 | the fourth bank of `fs_cha_HAK.dap` |

The diagram shows how the tables refer to each other, as far as the indexes
in the bytes show. The dashed link is a likely reading: the event streams of
sequence cues carry program changes, and the tones are the only records that
could be the programs.

```mermaid
flowchart LR
    T3["T3 cue table"] -->|"sequence cue"| SEQ["event stream<br/>inside T3"]
    T3 -->|"tone cue layer"| T4["T4 key record"]
    SEQ -.->|"likely"| T1["T1 tone"]
    T4 -->|"sample index"| T8["T8 sample record"]
    T1 -->|"sample index"| T8
    T8 -->|"offset, size, rate"| V["VAGD sample data"]
```

## The cue table

T3 is the only table that the game reads itself. `seBankRegister` in
`src/main/sound_driver.c` takes its offset from the word at +0xA4 of the
bank (the pointer of T3) and gives every cue of the bank a sound number (see
[Audio: Registering a bank](../architecture/audio.md#registering-a-bank)).
SNDF reads the same table when the game starts a sound.

### Layout

The table holds *entries*, and each entry a list of *items*. One item is one
sound, so one item takes one sound number. Checked on the 1,458 banks that
have a T3.

| Offset (from T3) | Size | Field | Notes |
| --- | --- | --- | --- |
| 0x00 | 1 | Last entry | The number of entries minus one |
| 0x01 | 3 | | 0 in all 1,458 tables |
| 4 × i | 2 | List offset | For entry `i` from 1 to the count: the offset of its item list, from T3 |
| 4 × i + 2 | 1 | Group | Copied by the game into bits 8 to 15 of each sound number word. Values 0 to 87 occur, small values far more often than large ones. Meaning unknown |
| 4 × i + 3 | 1 | Flags | 0xA8 or 0xA9. The low nibble is the kind, 8 or 9, which the game stores in bits 16 to 23 of the number word |
| list + 0x00 | 4 | Last item | The number of items minus one |
| list + 0x04 | 4 × n | Item offsets | The offset of each item, from T3 |

The first item list follows directly after the last entry. Every list offset
and every item offset lies inside T3 in all 1,458 tables. The 1,458 tables
hold 1,894 entries: 1,022 tables have one entry and 436 have two. 847 entries
are of kind 8 and 1,047 of kind 9.

The game numbers the entries from the last one down: the entry with the
highest index takes the first numbers of the bank slot, and each further
entry continues where the one before stopped. A bank with a kind-8 entry 1
and a kind-9 entry 2 therefore gives its tone cues the lower numbers.

```mermaid
flowchart TB
    H["T3 + 0: last entry"] --> E1["T3 + 4: entry 1<br/>list offset, group, flags"]
    E1 --> E2["T3 + 8: entry 2"]
    E2 --> L1["list of entry 1<br/>last item, item offsets"]
    L1 --> L2["list of entry 2"]
    L2 --> I["items<br/>one sound each"]
```

### Example: fs_cha_CIT.dap

The first bank of `snd\dat\fs_cha_CIT.dap` starts at 0x40 of the file, and
its T3 pointer is 0x238, so T3 sits at 0x278:

```
00000278: 0000 0000 0800 07a9 0100 0000 1400 0000
00000288: 1a00 0000 c0df 0023 80ff c0df 012d 80ff
```

The first byte is 0, so the table has one entry. The entry has the list
offset 8, the group 7 and the flags 0xA9, a tone cue. The list at T3 + 8
says "last item 1" and gives two item offsets, 0x14 and 0x1A. The two items
are `c0 df 00 23 80 ff` and `c0 df 01 2d 80 ff` (see the next section). The
footstep list is installed at bank slot 7, whose first number in the field is
64, so the two items become sound numbers 64 and 65.

## Tone cues and sequence cues

The two kinds of entry hold two kinds of items.

### Tone cues (kind 9)

A kind-9 item plays one or more tones at once. Checked on all 9,274 kind-9
items.

| Bytes | Meaning |
| --- | --- |
| `c0` | Start of the item |
| `df TT LL XX` | One layer: `TT` is the index of a key record in T4, `LL` a level from 15 to 127, `XX` is 0x80 in 3,752 layers and 0 in 68 |
| `a0 00 80` | A silent item, in place of all layers |
| `ff` | End of the item |

5,978 items are silent, 2,772 have one layer and 456 have two. The other 68
have more layers, or one or two extra bytes between the layers. The 3,820 layers
all point to a key record that exists, and the banks hold exactly 3,820 key
records in all. Kind-9 cues only appear in banks of `snd\dat\`: the
footstep lists and the slot-20 banks of maps and map events. No `.sme` or
minigame bank has them.

### Sequence cues (kind 8)

A kind-8 item starts a short event stream, the way a song plays notes. The
item itself is a list of four-byte words. Checked on the 5,368 kind-8 items
of `snd\dat\` and the minigame. The `.sme` banks hold kind-8 cues only.

| Offset (from the item) | Size | Field | Notes |
| --- | --- | --- | --- |
| 0x00 | 4 | Head | `40 00 01 00` in all 5,368 items |
| 0x04 | 4 × k | Words | One word in 4,755 items, two to four in the others. Often `00 19 a0 80` |
| 0x04 + 4 × k | 4 | Stream | The last word, marked by a top byte of 0x91 (5,122 items) or 0x90 (246). Its low half is the offset of the event stream, from the item start. 0 means the item has no stream |

3,335 of the 5,368 items have no stream and stay silent, the same placeholder
role that `a0 00 80` plays in tone cues. The 2,033 streams all lie inside the
table area and all end with the bytes `ff 2f 00`, the end-of-track event of a
Standard MIDI File. 1,810 of them start with a byte from 0xB0 to 0xBE, a
control change, and the other 223 with a multiple of 4
below 0xB0 or above 0xBF.

The streams look like MIDI with a compact timing. This is a likely reading
of the bytes, not a checked one. Status bytes from 0x80 to 0xEF carry a
channel in their low nibble, a data byte with its top bit set is the last
data byte of an event with no wait after it, and a data byte without the top
bit is followed by a wait. Running status repeats the last status. The start
of the first item of `snd\dat\CIT.dap`:

```
00000354: b065 8064 8006 9826 80b1 6580 6480 0698
00000364: 2680 b265 8064 8006 9826 80c0 1700 b007
00000374: de0b ffe0 4000 9039 e4c1 0f00 b107 a30b
```

Read that way, the stream sets the pitch bend range of channels 0, 1 and 2 to
24 semitones (controllers 0x65, 0x64, 0x06 and 0x26 with the values 0, 0, 24
and 0), selects program 0x17 on channel 0, sets the volume to 0x5E and the
expression to 0x7F, centres the pitch bend and plays note 0x39 at velocity
0x64.

### Example: CIT.dap

The first bank of `snd\dat\CIT.dap` (id 6101) has no samples and links to
bank 0, the first bank of `Master.dap`. Its T3 at 0x2E4 of the file:

```
000002e4: 0000 0000 0800 01a8 0500 0000 2400 0000
000002f4: 3000 0000 3c00 0000 4800 0000 5400 0000
00000304: 6000 0000 4000 0100 0019 a080 4c00 0091
```

One entry of kind 8 with six items at 0x24, 0x30, 0x3C, 0x48, 0x54 and 0x60.
The first item is `40 00 01 00`, `00 19 a0 80` and `4c 00 00 91`: its stream
starts 0x4C bytes after the item, at 0x354 of the file, the stream shown
above. The list is installed at slot 16, the first number of which is 96 in
the field, so the six sequences become numbers 96 to 101.

## Tones, key records and the other tables

These tables are read by SNDF alone. Their record sizes and the indexes that
point into other tables are checked on all banks, the meaning of most other
fields is not.

### T1 tones

T1 is a list of lists. The outer list has one entry in all 1,460 banks, and
that entry is an inner list of tone records of 0x50 bytes.

| Offset | Size | Field | Notes |
| --- | --- | --- | --- |
| 0x00 | 2 | Last | The number of lists minus one, 0 in all banks |
| 0x02 | 2 | List offset | The offset of the inner list, from T1 |
| inner + 0x00 | 2 | Last tone | The number of tones minus one |
| inner + 0x02 | 2 × n | Tone offsets | The offset of each tone, from the inner list |
| tone + 0x32 | 1 | Sample | The index of the sample this tone plays |
| tone + 0x33 | 1 | In use | 1 for 7,902 tones, 0 for 1,460, exactly one per bank |
| tone + 0x3A | 2 | | A signed value, likely a tuning |
| tone + 0x3E | 2 | | 0x80FF in 6,939 used tones. Likely the first envelope word of an SPU2 voice (ADSR1) |
| tone + 0x40 | 2 | | 0x5FC6 in most used tones. Likely the second envelope word (ADSR2) |

The tone records follow the inner list directly, 0x50 bytes apart, and fill
T1 up to at most four bytes of padding in all 1,460 banks. Every tone in use
names a sample that exists, in its own bank or in the linked bank. The 33
placeholder banks have no tone in use.

### T4 key records

T4 exists only in the 932 banks that have tone cues and samples.

| Offset | Size | Field | Notes |
| --- | --- | --- | --- |
| 0x00 | 4 | | 2 in all 932 tables |
| 0x10 | 1 | Last record | The number of key records minus one |
| 0x30 | 0x20 × n | Records | The key records |
| record + 0x00 | 1 | Index | The index of the record itself, in all 3,820 records |
| record + 0x01 | 1 | | 0x80 in 3,686 records, 0 in 134 |
| record + 0x02 | 1 | Sample | The index of the sample, always one that exists |
| record + 0x03 | 1 | | 1 in all records |
| record + 0x0A | 2 | | A signed value, likely a tuning |
| record + 0x0E | 2 | | 0x80FF in most records, likely ADSR1 |
| record + 0x10 | 2 | | 0x5FC6, 0x4EC6, 0x4E06 and others, likely ADSR2 |

The length of T4 is always 0x30 + 0x20 × n. The two records of the first
bank of `fs_cha_CIT.dap`:

```
000002cc: 0080 0001 0000 0080 80ff ccf7 7f00 ffa2
000002dc: c64c 007f 8100 0002 00ff 0000 0000 0000
000002ec: 0180 0101 0000 0080 80ff 30f8 7f00 ff80
000002fc: c64c 007f 8100 0002 00ff 0000 0000 0000
```

Record 0 plays sample 0, record 1 plays sample 1. The tone cues of the
example in [The cue table](#example-fs_cha_citdap) play key record 0 at level
0x23 and key record 1 at level 0x2D.

### T0 record groups

T0 begins with a two-byte count minus one and two-byte offsets of groups,
counted from T0. A group is an 8-byte head and 16-byte records, the first
head byte being the number of records minus one. An offset of 0 marks a
missing group, which happens 22 times. The other 2,322 groups follow each
other in offset order and fill T0 in all 1,460 banks, and all their heads
read `7f 00 ff ff 00 00 00` after the count byte. 578 banks have one group
offset, 880 two and 2 three. The records look like
`83 0f 00 37 00 7f 7f 00 40 03 ...`, and their meaning is unknown. The T0 of
the first bank of `Master.dap`:

```
00000100: 0100 0800 2000 0000 007f 00ff ff00 0000
00000110: 830f 0037 007f 7f00 4003 0000 0000 0000
00000120: 0c7f 00ff ff00 0000 8000 0037 007f 7f00
```

Two groups at 0x08 and 0x20: the first has one record, the second 13.

### T2, T6, T7 and T9

T2 holds the word 1 and 256 bytes that are identical in 1,459 banks. The
bytes are two rising curves of 128 steps each, both from 1 to 255: the first
rises slowly at the start (23 at step 32, 82 at step 64), the second more
evenly (46 at step 32, 98 at step 64). The driver reads them on the IOP, so their use
(volume or velocity scaling) is not visible in the game code. One bank has a T2 of 388 bytes that starts with the
word 2. T6 appears in two banks only and its bytes are not understood. T7 is
four zero bytes. T9 is a zero tail of 8 to 36 bytes.

## Samples

### The sample table

T8 lists the samples of a bank. Checked on the 1,378 banks with samples,
10,552 samples.

| Offset | Size | Field | Notes |
| --- | --- | --- | --- |
| 0x00 | 4 | Last sample | The number of samples minus one |
| 0x04 + 16 × i | 4 | Offset | From the start of the sample area. The first sample starts at 0x10, every further one right after the one before |
| +0x04 | 4 | | 0 for all samples |
| +0x08 | 2 | Loop | 0 for a one-shot (6,735 samples), 4 for a looping sample (3,817) |
| +0x0A | 2 | Rate | The sample rate in Hz |
| +0x0C | 4 | Size | The size of the ADPCM data in bytes, a multiple of 16 |

The table is always 4 + 16 × n bytes long, and T9 follows it.

### The sample area

The sample area starts at the table area offset (+0x1C of the bank header)
with a 16-byte chunk header:

| Offset | Size | Field | Notes |
| --- | --- | --- | --- |
| 0x00 | 8 | Magic | `ps2_VAGD` |
| 0x08 | 4 | Version | 0x4C02 |
| 0x0C | 4 | Size | The sample area size, the same as +0x18 of the bank header |

The ADPCM data of the samples follows from 0x10 on, without gaps. The area
ends at the end of the last sample rounded up to 64 bytes, and the padding is
zero. All 1,378 areas follow these rules.

```mermaid
flowchart LR
    T8["T8 record i<br/>offset, loop, rate, size"] --> A["sample area<br/>bank + table area"]
    A --> V["0x00 'ps2_VAGD'<br/>0x08 version<br/>0x0C size"]
    V --> S0["0x10 sample 0"]
    S0 --> S1["sample 1"]
    S1 --> SN["... last sample,<br/>zero to 64 bytes"]
```

### SPU2 ADPCM

The samples are SPU2 ADPCM, the format of the PS2 sound processor. The data
is a run of 16-byte blocks, each holding 28 samples. The first byte of a
block holds the filter (high nibble) and the shift (low nibble), the second
byte the flags, and the other 14 bytes the 4-bit samples. Over all 10,552
samples:

- the first block is all zero, as the SPU2 expects,
- no block has a filter above 4 or a shift above 12,
- a one-shot ends with a block whose flags are 1 (end), followed by the block
  `00 07 77 77 ... 77`, a silent block with the flags 7 that loops on itself,
- a looping sample has exactly one block with the loop-start bit (4) in its
  flags, never the first block, and ends with a block whose flags are 3 (end
  and repeat, a jump back to the loop start). Its second block has the flags
  2 in all 3,817 looping samples. The loop word 4 of the sample table marks
  exactly these samples.

A sample of `n` bytes plays `n / 16 × 28` samples, so its length in seconds
is that number divided by the rate.

### Rates and lengths

Most samples are recorded at one of a few rates, but many have rates tuned to
a pitch. The common rates over the 10,552 samples:

| Rate (Hz) | Samples |
| --- | --- |
| 24,000 | 4,186 |
| 44,100 | 1,268 |
| 37,800 | 776 |
| 22,050 | 694 |
| 26,000 | 669 |
| 48,000 | 404 |
| 41,000 | 370 |
| 30,000 | 368 |
| 29,949 | 226 |
| other | 1,591, at rates from 11,012 to 47,972 Hz |

The longest samples are four copies of a 20.6-second one-shot at 11,025 Hz in
`me_022700.dap`, `me_030800.dap`, `me_080200.dap` and `me_092700.dap`,
followed by a 12-second one in `CIT01.dap`.

### Example: the samples of fs_cha_CIT.dap

The sample table of the first bank of `fs_cha_CIT.dap` sits at 0x310 of the
file:

```
00000310: 0100 0000 1000 0000 0000 0000 0000 c05d
00000320: 600a 0000 700a 0000 0000 0000 0000 c05d
00000330: 200f 0000
```

Two samples. Sample 0 starts at 0x10 of the sample area, is a one-shot at
0x5DC0 (24,000) Hz and has 0xA60 bytes, 4,648 sample points or 0.19
seconds. Sample 1 starts right after it at 0xA70 and has 0xF20 bytes. The
sample area of this bank begins at its table area, 0x800 into the bank.

## Bank families and bank slots

The bank files fall into families by their name, and each family goes to its
own bank slots. The first numbers of the slots come from the boundary table
of `soundChannelAssign` in `src/main/sound_driver.c`, which has one row for
the field, one for battles and one for the minigame (see
[Audio: Sound numbers and bank slots](../architecture/audio.md#6-sound-numbers-and-bank-slots)).
Laying the cue counts of the banks over those rows shows that the banks are
cut to the slots: for every one of the 1,460 banks, the number of items in
its cue table fits the room between the first number of its slot and the
first number of the next, and in most families it fills that room exactly.

| Family | Names | Files | Banks | Samples | Slots | Installed by |
| --- | --- | --- | --- | --- | --- | --- |
| Master | `snd\dat\Master.dap` | 1 | 4 | 55 | 0 to 3 | `seLoadMasterBank` at boot |
| Footsteps | `snd\dat\fs_<who>_<AREA>.dap` | 139 | 600 | 1,765 | 7 to 13 | the field loader, from the leader and the area |
| Area | `snd\dat\<AREA>.dap` | 17 | 34 | 208 | 16, 17 | the script command `mapse C <AREA>` |
| Map | `snd\dat\<AREA><nn>.dap` | 202 | 212 | 1,955 | 20, 21 | the script command `mapse L <AREA><nn>` |
| Map event | `snd\dat\me_<NNNNNN>.dap` | 247 | 247 | 2,254 | 20 | the script command `mapse L me_<NNNNNN>` |
| Character | `dap` section of `pac\cf\C3*.sme`, `M3*.sme` | 15 | 30 | 44 | 14, 15 | the roster cursor payload |
| Battle unit | `dat` section of `pac\bat\*.sme` | 308 | 308 | 4,037 | battle slots 4 to 6 and 8 to 11 | `soundSlotLoadNext` |
| Minigame system | `mg1\com\Sound\system\MINI_SYS.dap` | 1 | 5 | 31 | minigame slots 4 to 8 | `soundBankLoad` |
| Minigame voice | `mg1\com\Sound\voice\MINI_*.dat` | 20 | 20 | 203 | minigame slots 10 to 13 | `soundBankLoad` |

The 17 area codes are CIT, DOU, DYU, ELS, HAK, HOS, KYM, KYO, MER, MIK, MOR,
MUJ, RAV, REN, SYU, UMD and ZDA.

### The field row

The field row in slot order, with the banks that fill each slot. The room is
the distance to the next higher first number of the row.

| Slot | First number | Room | Bank on the disc | Items |
| --- | --- | --- | --- | --- |
| 0 | 1 | 18 | `Master.dap` bank 0 | 18 |
| 1 | 19 | 13 | `Master.dap` bank 1 | 13 |
| 2 | 32 | 11 | `Master.dap` bank 2 | 11 |
| 3 | 43 | 21 | `Master.dap` bank 3 | 8 (43 to 50) |
| 4 to 6 | `0x100`, `0x118`, `0x130` | | battle unit banks, kept from the last battle | |
| 7 | 64 | 2 | footstep list, bank 0 | 2 |
| 8 to 13 | 66, 70, 74, 78, 82, 86 | 4 each | footstep list, banks 1 to 6 | 4 each |
| 14 | 90 | 4 | character pack list, bank 0 | 4 |
| 15 | 94 | 2 | character pack list, bank 1 | 2 |
| 16 | 96 | 32 | area list, bank 0 | 3 to 9 sequences |
| 17 | 128 | 32 | area list, bank 1 | 3 to 9 sequences |
| 18, 19 | 160, 175 | | no file on the disc fills them | |
| 20 | 185 | 51 | map or map event bank | 16 tone cues and up to 32 sequences |
| 21 | 236 | 19 | the second map bank of 10 map lists | |

The four banks of `Master.dap` give exactly the numbers 1 to 50. The first
three fill their slots to the last number, and the fourth stops at 50. This
is why no code installs slots 1 to 3 by number: the master list fills them
together with slot 0.

```mermaid
flowchart LR
    subgraph master["Master.dap at slot 0"]
        M0["bank 0, id 0<br/>55 samples<br/>numbers 1-18"]
        M1["bank 1, id 1<br/>numbers 19-31"]
        M2["bank 2, id 2<br/>numbers 32-42"]
        M3["bank 3, id 3<br/>numbers 43-50"]
    end
    M1 -.->|"link 0x80000000"| M0
    M2 -.->|"link 0x80000000"| M0
    M3 -.->|"link 0x80000000"| M0
```

### Footstep lists

A footstep list belongs to one walker and one area: `fs_cha_CIT.dap` holds
the steps of chaos in the areas of CIT. `gameLoopLoadStreams` in
`src/main/gameLoopRuntime.c` builds the name with the format `"fs_%s_%s"`
from a short name of the leading character and the area code and reads the
file. `streamInstallPoll` then passes it to `soundBankTagsSet` in
`src/main/soundCue.c`, which installs it at slot 7 and, from the area code,
copies the six ground group tags of the area out of `gSoundBankNameTable`. The short
names are the 14 strings `shi`, `jin`, `mom`, `zig`, `kos`, `cha`, `jrr`,
`miy`, `can`, `all`, `ash`, `zeb`, `din` and `reu` of
`src/main/messageRuntime.c`, picked through the table `gCharacterCodes`.

Bank 0 of every list has one tone cue with two items, the numbers 64 and 65.
Each further bank has one tone cue with four items, the four step sounds of
one ground group. The lists have as many banks as the area has ground groups
plus one:

| Area | Banks per list | Walkers |
| --- | --- | --- |
| UMD, MER | 2 | 7 |
| DYU | 3 | 7 |
| ELS, HOS, SYU | 4 | 7 |
| DOU, KYM, ZDA | 5 | 7 |
| CIT, MOR | 6 | 7 |
| KYO, MUJ | 7 | 7 |
| RAV, REN | 4 for 7 walkers, 2 for 4 | 11 |
| HAK | 5 for 7 walkers, 2 for 4 | 11 |
| MIK | 7 for 7 walkers, 2 for 4 | 11 |

The seven main walkers `cha`, `jin`, `jrr`, `kos`, `mom`, `shi` and `zig`
have a list for each of the 17 areas. The four walkers `ash`, `din`, `reu`
and `zeb` have lists for HAK, MER, MIK, RAV and REN only. Each of these 20
lists has two banks, and its bank 0, the one for slot 7, is a placeholder of
2,048 bytes without samples.
Many footstep banks are shared: the 600 banks carry only 134 different ids
(see [Bank ids](#bank-ids)).

### Area and map lists

The field scripts in `cf\*.t` name the banks of a map with the command
`mapse`. `mapse C <AREA>` loads `snd\dat\<AREA>.dap`, and `mapse L <name>`
loads `snd\dat\<name>.dap` (see [Audio: Field banks and the scene resource list](../architecture/audio.md#10-field-banks-and-the-scene-resource-list)).
Both are installed at slot 16, with the id `0x110`.

- An area list has two banks and fills slots 16 and 17. Bank 0 has no
  samples and links to bank 0 of `Master.dap`, so its sequences play the
  master samples. Bank 1 has the samples of the area. Both have one entry of
  sequence cues.
- A map list (`<AREA><nn>.dap` or `me_<NNNNNN>.dap`) starts with four empty
  entries, so its first bank lands in slot 20. Its last entry is the tone cue
  with 16 items: the steps of other units on the map, four ground groups of
  four steps. The sequences of the map take the numbers after them. Ten map
  lists have a second bank for slot 21, without samples and linked to the
  slot-20 bank by its id.

Because the field layout releases slots by groups, an area list at slot 16
clears slots 16 and 17, and a map list, whose first real entry is slot 20,
clears slots 18 to 21. A map list leaves the area banks alone.

```mermaid
flowchart TB
    subgraph scr["cf\*.t scene script"]
        C["mapse C CIT"]
        L["mapse L CIT01"]
    end
    C --> CF["snd\dat\CIT.dap<br/>2 entries"]
    L --> LF["snd\dat\CIT01.dap<br/>. . . . x"]
    CF -->|"entry 0"| S16["slot 16, first number 96<br/>sequences, link to Master"]
    CF -->|"entry 1"| S17["slot 17, first number 128<br/>samples of the area"]
    LF -->|"entries 0-3 empty"| SK["slots 16-19 untouched"]
    LF -->|"entry 4"| S20["slot 20, first number 185<br/>16 step sounds + map sequences"]
```

### Battle and minigame rows

The battle row keeps the first four slots of the field and gives slots 4 to 6
(numbers 96, 120 and 144) and 8 to 10 (168, 192 and 216) 24 numbers each, and
slot 11 (240) 15. The 147 banks with 17 sequence items are party characters
and enemies and fit the slots of 24. The 160 banks with 8 items (special
attacks, ether and items) and the one ether bank with 9 also fit slot 11.

The minigame row gives slots 4 to 8 the first numbers 64, 76, 96, 102 and
112, and slots 10 to 13 the numbers 192, 208, 224 and 240. `MINI_SYS.dap`
fills slots 4 to 8 with 12, 20, 6, 10 and 8 items, which is exactly the room
of slots 4 to 7. The voice banks have 10 items each and go to the slots of
16.

## Bank ids

The word at +0x84 of every bank is an id. Banks with the same content share
an id: the 1,460 banks carry 938 different ids, and 115 ids appear more than
once. Banks without samples link to the id of the bank whose samples they
use. The ids form ranges by family:

| Ids | Family |
| --- | --- |
| 0 to 3 | `Master.dap` |
| 16 to 458 | footstep banks |
| 500 to 523 | character pack lists (`dap` sections) |
| 1000 to 1013 | party battle banks (`C3*`, `M3*`) |
| 1087 to 1932 | enemy battle banks: `rob` 1087 to 1815, `sol` 1500 to 1511, `mon` 1600 to 1625, `mac` 1701 to 1723, `top` 1900 to 1932 |
| 2000 to 2083 | ether battle banks (`etl`) |
| 2063 to 3023 | item battle banks (`itm`), a range that overlaps the ether range |
| 4000 to 4305 | special attack battle banks (`*_sp*`) |
| 5000 to 6734 | area and map banks, 100 per area: UMD 5000, MUJ 5100, SYU 5200, ELS 5300, ZDA 5500, REN 5600, KYM 5700, MOR 5800, KYO 5900, DOU 6000, CIT 6100, HOS 6200, RAV 6300, MER 6400, DYU 6500, HAK 6600, MIK 6700 |
| 7000 to 8000 | map event banks |
| 9000 to 9120 | minigame banks |

## Banks inside .sme packs

Character and unit packs (`.sme`, an Xc container described in
[Scripts and archives: The Xc container](scripts-and-archives.md#the-xc-container))
can carry a bank in a section named `dap` or `dat`. The section holds the
same bytes a file would.

- The `dap` section is a bank list of two banks. It exists in 15 packs of
  `pac\cf\` (11 `C3*` and 4 `M3*` packs) and, empty, in the 20 minigame packs
  of `mg1\com\Motion\`. `streamInstallPoll` in `src/main/gameLoopRuntime.c` finds
  the section through the roster cursor payload (pool tag `0xCF010300`) and
  installs it with `soundBankTagsSet` at slot 14, waiting on
  `seBankBusy(0xE)`. Bank 0 has 4 sequence items and the samples, bank 1
  has 2 items and links to `Master.dap` bank 0. The four packs `M3asher00`,
  `M3dinah00`, `M3reuben00` and `M3zebulun00` have a placeholder bank 0.
- The `dat` section is a single bank. It exists in 308 packs of `pac\bat\`
  and is empty in 7 more. The battle code claims a battle slot for each unit
  (`soundSlotClaim`) and installs the bank from the loaded pack
  (`soundSlotLoadNext`). `top019.sme` has a placeholder bank.

| Battle pack names | Packs | Items | Ids |
| --- | --- | --- | --- |
| `C3*`, `M3*` (party) | 14 | 17 | 1000 to 1013 |
| `sol*`, `mon*`, `mac*`, `rob*`, `top*` (enemies) | 133 | 17 | 1087 to 1932 |
| `etl*` (ether) | 84 | 8, one with 9 | 2000 to 2083 |
| `itm*` (items) | 29 | 8 | 2063 to 3023 |
| `*_sp*` (special attacks of party and enemies) | 48 | 8 | 4000 to 4305 |

## The minigame banks

The minigame of overlay 4 has its own files in `mg1\com\Sound\`.
`soundBankLoad` in `src/ov04/minigame_main.c` reads them by the list
`gSoundFilePaths` and installs each with the id of its bank slot plus
`0x100`.

- `system\MINI_SYS.dap` is a bank list of five banks with the ids 9000 to
  9003 and 9120. Banks 1 to 4 have no samples and link to bank 0 (id 9000).
- `voice\MINI_<who>.dat` are 20 single banks, one per character (ids 9100 to
  9119). Each starts with the text `ps2_` and is a plain DTPK bank. Each has
  one sequence cue of 10 items and 10 samples (one bank has 13). None of the
203 samples loops.

The list `gSoundFilePaths` holds 22 paths: `MINI_SYS.dap` and 21 voice
banks, with `MINI_kos.dat` at two places (entries 7 and 8), so every one of
the 20 voice files is named.

## ADX streams

All recorded audio is CRI ADX, a 4-bit ADPCM format with a big-endian
header. The game never parses the header itself. It builds a location key
for the file and hands it to the CRI library through one of its four sound
slots (see [Audio: ADX sound slots](../architecture/audio.md#14-adx-sound-slots)).

### Header

Big endian. Checked on all 5,592 streams that are not empty, in archive groups
00, 10 and 20.

| Offset | Size | Field | Values on the disc |
| --- | --- | --- | --- |
| 0x00 | 2 | Signature | 0x8000 in all streams |
| 0x02 | 2 | Data offset | The audio data starts 4 bytes after this value. 0x24 in 5,478 streams, 0x48 to 0x7F0 in the 114 looping ones |
| 0x04 | 1 | Encoding | 3, the standard ADX ADPCM, in all streams |
| 0x05 | 1 | Block size | 18 bytes in all streams |
| 0x06 | 1 | Bits per sample | 4 in all streams |
| 0x07 | 1 | Channels | 1 in 5,402 streams, 2 in 190 |
| 0x08 | 4 | Sample rate | 24,000 Hz in 5,517 streams, 48,000 Hz in 75 |
| 0x0C | 4 | Sample count | Samples per channel |
| 0x10 | 2 | High-pass cutoff | 500 in all streams |
| 0x12 | 1 | Version | 4 in all streams |
| 0x13 | 1 | Flags | 0 in all streams |
| 0x14 | 4 | | 0 in all streams |
| 0x18 | 4 × channels | History | Two 16-bit values per channel, likely the decoder's starting history. Not zero in 3,827 of the 5,478 streams without a loop, zero in 109 of the 114 with one |
| ... | | | Zero up to the copyright text |
| data − 6 | 6 | Copyright | `(c)CRI` in all streams |

The 114 looping streams carry a loop block after the history:

| Offset | Size | Field | Values on the disc |
| --- | --- | --- | --- |
| 0x20 | 2 | Alignment samples | 0 to 31 |
| 0x22 | 2 | Loop count | 1 in all 114 |
| 0x24 | 4 | Loop type | 1 in all 114 |
| 0x28 | 4 | Loop start sample | |
| 0x2C | 4 | Loop start byte | The file offset of the frame that holds the loop start |
| 0x30 | 4 | Loop end sample | Never past the sample count |
| 0x34 | 4 | Loop end byte | The file offset just after the frame that holds the loop end |

In all 114 looping streams, the loop start byte equals the data start plus
18 × channels × (loop start sample / 32), and it falls on a 2048-byte
boundary. The header is padded to the length that puts it there, which is
why the data offsets of the looping streams vary. The loop end byte equals
the data start plus 18 × channels × the loop end sample divided by 32 and
rounded up.

### Audio data and end mark

The data is a run of frames. A frame is 18 bytes per channel: a 16-bit scale
and 32 samples of 4 bits. In a stereo stream the frames of the two channels
alternate. After the last frame comes an end mark, the bytes `80 01` and a
16-bit length, followed by that many bytes of filler. In all 5,592 streams
the file ends exactly with the end mark:

```
file size = data offset + 4 + 18 × channels × (sample count / 32, rounded up) + 4 + end mark length
```

The end mark length is 14 in the 5,478 streams without a loop, so the mark
fills one 18-byte frame. In the looping streams the mark pads the file to a
multiple of 2048 bytes. The header and the end mark together put a looping
stream on whole sectors, so the player can jump back to the loop start with a
sector read.

```mermaid
flowchart LR
    H["header<br/>0x00 to data offset + 4"] --> C["'(c)CRI'<br/>last 6 header bytes"]
    C --> F["frames<br/>18 bytes × channels<br/>per 32 samples"]
    F --> E["end mark<br/>80 01, length, filler"]
    F -.->|"loop end byte"| LS["loop start byte<br/>on a 2048-byte boundary"]
```

### Example: M01.adx and a battle voice

The header of `snd\adx\M01.adx` (2,185,216 bytes):

```
00000000: 8000 0104 0312 0402 0000 5dc0 001d a000
00000010: 01f4 0400 0000 0000 0000 0000 0000 0000
00000020: 0000 0001 0000 0001 0003 e9c0 0004 6800
00000030: 001c a3fb 0020 3988 0000 0000 0000 0000
000000f8: 0000 0000 0000 0000 0000 2863 2943 5249
```

The data offset is 0x104, so the audio starts at 0x108 right after
`(c)CRI`. Two channels at 24,000 Hz, 1,941,504 samples or 80.9 seconds. The
loop runs from sample 256,448 (10.69 s, byte 0x46800) to sample 1,876,987
(78.21 s, byte 0x203988). 0x108 + 36 × 256,448 / 32 = 0x46800, a multiple of
2048, and the file size is 1,067 sectors.

`snd\adx\bat_voice\CHRV_EVE0000.adx` is a short mono line: data offset
0x24, 71,667 samples at 24,000 Hz (2.99 s), 2,240 frames of 18 bytes from
0x28 on, then the end mark `80 01 00 0e` and 14 zero bytes, 40,378 bytes in
all.

### The streams on the disc

| Directory | Group | Files | Channels | Rates | Loops | Minutes | Played by |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `snd\adx\` | 00 | 120 | 2 | 24,000 (76), 48,000 (44) | 114 | 198.6 | music: `musicQueuePlay` and `soundSlotStartNumbered` on slot 0 |
| `snd\adx\bat_voice\` | 00 | 289 | 1 | 24,000 | 0 | 9.6 | battle lines and face cut-ins on slot 1 |
| `snd\adx\sys\` | 00 | 12 | 1 | 24,000 | 0 | 0.2 | short system sounds, such as those of the intermission screen (`src/main/game_movie.c`) |
| `snd\adx\mev\` | 00 | 77 | 1 | 24,000 | 0 | 5.5 | the script native `adxLoad` |
| `snd\adx\mev\` | 10 | 3,457 (one empty) | 1 | 24,000, 48,000 (17) | 0 | 175.4 | the script native `adxLoad` |
| `snd\adx\mev\` | 20 | 1,568 | 1 | 24,000, 48,000 (11) | 0 | 94.7 | the script native `adxLoad` |
| `snd\adx\evt\` | 10 | 41 | 2 | 24,000, 48,000 (1) | 0 | 59.9 | real-time events, `xenoActorPlayAdxSound` on slot 1 |
| `snd\adx\evt\` | 20 | 29 | 2 | 24,000, 48,000 (2) | 0 | 35.4 | real-time events |

All music is stereo, all voices are mono, and the event tracks are stereo.
Only music loops. The longest stream is `evt\s094010.adx` on disc 2, 7.8
minutes. The shortest is `bat_voice\canan_itm1.adx`, 0.16 seconds.

### Names

**Music** in `snd\adx\` has short names of a letter and a number: `A01`,
`B01` to `B19` (17 files), `C01` to `C24` with nine `B` variants, 53
`E` tracks (such as `E03`, `E17-1`, `E48-2B`), `M01`, `M02`, `M09`, `M11`,
`M32`, `M55`, `M55B`, `M56`, `M57`, `M78`, and the six `S01`, `S02`,
`S04`, `S05A`, `S05B` and `S05C`. The six `S` tracks are the only music
without a loop, between 7 and 32 seconds long. The music is played by
resource key: the key table `gXcSndAdxNames` (key `0x05100000`, see
[Files and resources](../architecture/files-and-resources.md)) names 165
tracks. The title plays `M78` (`src/ov01/title.c`), the minigame `M55` and
`M09` (`src/ov04/text_util.c`).

**Battle voices** in `bat_voice\` are named after the speaker and the
moment:

| Form | Files | Meaning |
| --- | --- | --- |
| `<chr>_bst1` to `_bst3`, `_bed1`, `_bed2`, `_etl1` to `_etl5`, `_itm1`, `_itm2`, `_dead`, `_rec` | 142 | lines of the 11 party voices `shion`, `jin`, `momo`, `ziggy`, `kosmos1`, `kosmos2`, `chaos`, `jr`, `allen`, `canan` and `miyuki`, named after the command or event (`etl` ether, `itm` item, `dead`, `rec`) |
| `<chr>_sp01a` to `_sp03a` | 23 | special attacks of the party |
| `topNNN_sp01a` | 8 | special attacks of bosses |
| `asher`, `dinah1`, `dinah2`, `reuben`, `zebulun` with `_cmb1`, `_cmb2`, `_dead1`, `_dead2`, `_ope` | 25 | the guest units, five lines each |
| `CHRV_EVEnnnn` | 63 | voices of battle events |
| `KAOV_EVEnnnn` | 28 | voices of the face cut-ins (`src/ov02/kaogura.c`) |

The battle code builds the names from the prefix `bat_voice\` and the kind
strings of `src/ov02/battle_sound_slots.c`, and the key table
`gXcSndAdxBatVoiceNames` lists 38 special attack lines.

**Map scene voices** in `mev\` are named `s<scene>_<line>[_<take>]<who>`: a
six-digit scene number, a two-digit line number, an optional take and a
short speaker code. The most common speakers are `shi`
(988 files), `jr` (386), `all` (386), `jin` (197) and `jul` (178). Disc 1
holds 170 scenes from `s000200` to `s073700`, disc 2 76 scenes from
`s080020` to `s100110`. Group 00 adds 77 voices that both discs need:
`cf_gNN` (33), `umdNN_NN` (11), `ga_NN` (7), `bat_eldNN` (4) and 22 in the
scene form. `adxLoad` (`src/main/sbSoundNatives.c`) writes `mev/<name>` into
the path of a slot and starts `snd\adx\mev\<name>.adx`.

**Event tracks** in `evt\` are named `s<scene>` like the event packs
`evt\s<scene>.xep` on the same disc (see
[Scripts and archives: Event packs](scripts-and-archives.md#event-packs-xep)).
40 of the 41 tracks of disc 1 and 28 of the 29 of disc 2 have an event pack
of the same name. `xenoActorPlayAdxSound` in `src/main/xenoActorAdxSound.c`
builds `snd/adx/<name>.adx` from the name of the event and runs the event
silent when the file does not exist.

## Unused, missing and duplicate files

### Duplicates

Among the 5,592 ADX streams, one pair is byte-identical: `snd\adx\B08.adx` and
`snd\adx\C17.adx`, a looping track of 107.4 seconds (checked by size and
SHA-1 over all streams).

Banks are shared by id. 115 ids appear in more than one place, mostly the
footstep banks that several lists of one walker repeat. 105 of them are
byte-identical everywhere they appear. 10 ids name banks with different
bytes: `me_000200.dap` and `me_020050.dap` (id 7000), the `dap` sections of
`C3jr00` and `C3jr99` (508, 509) and of `C3shion00`, `C3shion01` and
`C3shion99` (500, 501), three pairs of item banks (3001 to 3003) and two
groups of `sol` banks (1501, 1503). A bank that links to one of these ids
plays whichever version is installed.

The same 20.6-second one-shot sample is stored in four map event banks,
`me_022700.dap`, `me_030800.dap`, `me_080200.dap` and `me_092700.dap`.

### Names without a file

- The field scripts name six banks that the disc does not have.
  `cf\8880.t` and `cf\8885.t` say `mapse C MEV`, but there is no
  `snd\dat\MEV.dap`. `cf\2760.t` and `cf\2790.t` load `DOU06`, `cf\2150.t`
  `REN05`, `cf\8785.t` `me_080060` and `cf\8957.t` `me_024300`, none of
  which exists.
- The footstep loader knows 14 walker names, but `miy`, `can` and `all` have
  no `fs_` file in any area.
- `seBankLoadNumbered` would read `snd\dat\<number>.dat`, and no such file
  exists. Nothing calls the function.
- The music key table `gXcSndAdxNames` has 165 names, and 47 of them have no
  file: `E01`, `E02`, `E17-2`, `E21B`, `E24A`, `E24B`, `E27`, `E27B`,
  `E29-1`, `E29-2`, `E36A`, `E37`, `E37B`, `E40-2`, `E41-3`, `E43`,
  `E46-2`, `E47`, `E47B`, `E50`, `E51-1`, `E51-1B`, `E51-2A`, `E51-2B`,
  `E52`, `E53`, `E54`, `E55-1`, `E55-2`, `E55-EndingFullsize`, `B01B`,
  `B01C`, `B07`, `B18`, `B20`, `B21`, `B22`, `C04C` to `C04F`, `M-08`,
  `M-11`, `M-13`, `M-14`, `M-24` and `M-30`.
- The battle voice key table `gXcSndAdxBatVoiceNames` has 38 names, and 7
  have no file: `kosmos1_sp03a`, `top006_sp01a`, `top013_sp01a`,
  `top018_sp01a`, `top027_sp01a`, `top029_sp01a` and `top032_sp01a`.

### Files nobody names

- Four map event banks are not named by any `mapse` line of the field
  scripts: `me_001100.dap`, `me_051230.dap`, `me_080065.dap` and
  `me_083420.dap`.
- Two music tracks are not in the key table: `M01.adx` and `E36.adx` (the
  table has `E36A` instead).
- Two event tracks have no event pack of the same name:
  `snd\adx\evt\s072900.adx` on disc 1 and `s080350.adx` on disc 2.

### Leftovers inside the files

- `snd\adx\mev\s050200_02_2shi.adx` on disc 1 is empty, 0 bytes.
- The slot-20 banks of `MOR02.dap` and `MOR07.dap` have no cue table, so
  installing them gives no sound numbers.
- 33 banks are placeholders of 2,048 bytes without samples: bank 0 of the 20
  footstep lists of `ash`, `din`, `reu` and `zeb`, bank 0 of the `dap`
  sections of `M3asher00`, `M3dinah00`, `M3reuben00` and `M3zebulun00`, the
  battle bank of `top019.sme`, and the slot-20 banks of `MIK03.dap`,
  `MIK22.dap`, `MOR02.dap`, `MOR07.dap`, `REN10.dap`, `REN18.dap`,
  `me_030710.dap` and `me_050050.dap`.
- 27 `.sme` packs have a `dap` or `dat` section of length 0 (see
  [Files at a glance](#files-at-a-glance)).
- 5,978 tone cue items and 3,335 sequence items in `snd\dat\` and the
  minigame are silent placeholders. They take a sound number but play
  nothing.

## Source files

SNDF, which interprets the banks, is a driver module of its own, and the ADX
decoder is CRI's library. Neither is game code. The game code that names,
loads and installs the files:

| File | Role for these formats |
| --- | --- |
| `src/main/sound_driver.c` | `seBankInstall` (single bank or bank list), `seBankRegister` (reads the cue table at +0xA4 and numbers the items), `soundChannelAssign` (boundary rows of the bank slots), `seLoadMasterBank` (`Master.dap` at slot 0), `seBankLoadNumbered` (unused `.dat` path), `soundFileKeyBuild` (location keys), `soundSlotStartNumbered` (`snd\adx\<name>.adx`) |
| `src/main/gameLoopRuntime.c` | `gameLoopLoadStreams` (reads the area list and builds and reads the footstep list `fs_%s_%s`), `gameLoopLoadFirstStream` (installs the area list with the id `0x110`), `gameLoopLoadSoundStream` (reads and installs the map list with the id `0x110`), `streamInstallPoll` (footstep list at slot 7, `dap` section of the roster cursor payload at slot 14), the table `gCharacterCodes` |
| `src/main/messageRuntime.c` | The 14 walker short names of the footstep lists |
| `src/main/soundCue.c` | `soundBankTagsSet`: installs at slots 7 and 14 and copies the ground group tags of the area |
| `src/main/sceneResourceList.c` | The script command `mapse` |
| `src/main/soundCommand.c` | `musicQueuePlay`, the music queue on ADX slot 0 |
| `src/main/sbSoundNatives.c` | `adxLoad` and `adxPlay` for `snd\adx\mev\` |
| `src/main/xenoActorAdxSound.c` | `xenoActorPlayAdxSound` for `snd\adx\evt\` |
| `src/main/game_movie.c` | The intermission sounds `sys\system08` and `sys\system09` |
| `src/ov01/title.c` | Starts `M78` |
| `src/ov02/battle_sound_slots.c` | `soundSlotClaim`, `soundSlotLoadNext` (`dat` sections of battle packs), the prefix `bat_voice\` and the kind strings of battle lines |
| `src/ov02/kaogura.c` | The face cut-in voices `KAOV_EVEnnnn` |
| `src/ov04/minigame_main.c` | `gSoundFilePaths` and `soundBankLoad` for `MINI_SYS.dap` and `MINI_*.dat` |
| `src/ov04/text_util.c` | `musicPlay`, the tracks `M55` and `M09` |
