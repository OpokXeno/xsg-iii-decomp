# Game data tables

Xenosaga Episode III keeps its game rules in a handful of small binary tables. The battle data file holds every unit, command, item, piece of equipment, status, formation and growth curve of the game in one 125,764-byte file. The E.S. move scripts sit in a separate 1,190-byte file. Twenty-five shop tables list what each shop sells. Seven menu files hold the texts and records of the Database, the Segment File screen, the Data menu of the title screen and the battle HUD. Four picture packs carry the credits, the disc change screen, the screen adjustment picture and the memory card icon. The HaKox minigame has its own text table, world table and one hundred stage files that are Windows bitmaps with a board appended.

All these files are in the shared group 00 of the disc. The disc groups 10 and 20 hold only the directories `evt`, `mov` and `snd`, so disc 1 and disc 2 read the same copy and every count and every check on this page covers both discs. Each layout below was checked by a Python parser that reads every file of the format and tests every structural statement of the section, and each section says how many files that was.

The tables were written by tools on a little-endian machine. All multi-byte values are little-endian, offsets are byte offsets unless a section says otherwise, and the texts are EUC-JP (plain ASCII for the English strings, two-byte codes for symbols such as Ω, α, β and Σ). Many strings carry the text commands of the font system, for example `$zoom13,16;` or `$col284680;`, which are explained on [Text and fonts](../libraries/nj.md).

[← Back to the overview](../README.md) · [Files and resources](../architecture/files-and-resources.md)

## Contents

- [Files at a glance](#files-at-a-glance)
- [Common building blocks](#common-building-blocks)
- [The battle data file batdat.bin](#the-battle-data-file-batdatbin)
- [The E.S. move scripts robo_mvs.bin](#the-es-move-scripts-robo_mvsbin)
- [Shop tables](#shop-tables)
- [Menu table containers](#menu-table-containers)
- [Picture packs](#picture-packs)
- [The HaKox minigame data](#the-hakox-minigame-data)
- [Which menu file is which](#which-menu-file-is-which)

## Files at a glance

The table lists every file this page describes. The sizes are the sizes on the disc. The last column names the loader key or the path the code reads.

| Directory | Files | Size in bytes | How the code reaches it |
| --- | --- | --- | --- |
| `bat\us\` | `batdat.bin` | 125,764 | Key `0x06010045`, index 69 of the battle name table |
| `bat\` | `robo_mvs.bin` | 1,190 | Key `0x06020001` |
| `mnu\shop\` | `01.shp` to `25.shp`, 25 files | 532 each, 14 different contents | Path `"mnu\\shop\\%02d.shp"` |
| `mnu\us\` | `njBtlText.bin` | 530 | Key `0x09000005` |
| `mnu\us\` | `njDBcommon.bin` | 661 | Key `0x09000006` |
| `mnu\us\` | `DBC.bin` | 510,999 | Key `0x09000007` |
| `mnu\us\` | `DBC2.bin` | 511,239 | Key `0x09000008` |
| `mnu\us\` | `SegmentFileData.bin` | 3,710 | Key `0x09000009` |
| `mnu\us\` | `njDataText.bin` | 20,119 | Key `0x0900000A` |
| `mnu\us\` | `MVtext.bin` | 14,788 | Key `0x0900000B` |
| `mnu\` | `credit.bin` | 72,064 | Path `mnu\credit.bin` |
| `mnu\` | `diskchg.bin` | 234,176 | Path `mnu\diskchg.bin` |
| `mnu\` | `monitor.bin` | 9,728 | Path `mnu\monitor.bin` |
| `mnu\us\` | `icon.bin` | 13,056 | Path `mnu\xx\icon.bin` with the language code |
| `mnu\` | `umn.bin`, `skillbg.bin` | 34,688 and 43,328 | Keys `0x09010004` and `0x09010003` (model pairs, see [Which menu file is which](#which-menu-file-is-which)) |
| `mg1\us\` | `Message.Dat` | 44,133 | Path `mg1\xx\Message.Dat` |
| `mg1\com\Stage\` | `World.Dat` | 1,656 | Path `mg1\com\Stage\World.Dat` |
| `mg1\com\Stage\` | `Stage.Dat` | 2,608 | Not read by the game |
| `mg1\com\Stage\` | `Stage_0000.BMP` to `Stage_0909.BMP`, 100 files | 97 files of 13,054 and 3 of 13,062 | Path built from `mg1\com\Stage\Stage_0000.BMP` |
| `mg1\com\ModelExt\` | 55 `.pxy` and `.txy` pairs, 110 files | 2,096 to 1,650,960 | `gResourcePaths` (52 pairs listed) |
| `mg1\com\Motion\` | 20 `.sme` files | | Key base `0x10010000` (19 names) |
| `mg1\com\Sound\` | `MINI_SYS.dap` and 20 `MINI_xxx.dat` | | `gSoundFilePaths` |

The fonts `font0.bin` and `font1.bin`, the texture `mg1\us\Picture.xtx`, the `.xtx` and `.txd` files of `mnu\` and the sound files are formats of their own and are described on their pages. This page lists them only where they share a directory with a table and the reader needs to know which file is which.

## Common building blocks

Three conventions come back in almost every file of this page. Knowing them makes the individual layouts short.

**Offset tables.** A table of 16-bit or 32-bit offsets is followed by the data the offsets point at. The offsets count from the start of the table or block that contains them, not from the start of the file. In the battle data file the text offsets are signed 16-bit values counted from the start of the section. In the menu files they are 32-bit words counted from the start of the block.

**Text areas.** A run of records is followed directly by the strings their offsets name. The strings are packed in the order the records name them, each with its zero terminator, and the area ends with the last terminator, padded with at most three zero bytes. The parsers check this order on every table, so a text that is not referenced by any record does not exist in these files. Two records may share one string. This happens in `njDBcommon.bin`, in the text block of `njDataText.bin` and for one place name of `SegmentFileData.bin`.

**Fill bytes.** The menu files fill unused bytes with `0x90`. The move script file fills them with `0xCD`, the pattern a debug memory allocator writes into fresh memory, which shows that the tool wrote the buffer as it was in memory. The battle data file and the shop tables use zero.

The following diagram shows how the three conventions combine in a typical menu block.

```mermaid
flowchart LR
    subgraph BLOCK["One block of a menu file"]
        R0["record 0<br/>tag and words"] --> F0["0x90 fill<br/>to the record size"]
        F0 --> R1["record 1"]
        R1 --> RN["last record<br/>no fill"]
        RN --> T["text area<br/>strings in record order"]
    end
    R0 -. "word = offset from block start" .-> T
    R1 -. "offset" .-> T
```

## The battle data file batdat.bin

`bat\us\batdat.bin` is the single source of every number the battle system and the menus use for units, commands and items. It is the last entry (index 69, key `0x06010045`) of the battle name table, whose first 68 entries are the battle scripts `batle_bg.sb` and `UMD_B01.sb` to `MIK_B13.sb`. The file is 125,764 bytes long and appears once in group 00, so both discs use the same copy. One parser (`batdat.py`) reads all 28 tables and checks 9,134 structural and cross-table statements, and a second one (`batdat_equip.py`) compares 4,129 equipment values with their help texts. None fails.

The battle overlay loads the whole file into `battleDataSectionTable`, a buffer of 0x20000 bytes at 0x004CC8C0, and keeps it there. Every getter goes through `battleDataSectionGet(id)`, which reads the 32-bit word at byte `id` of the buffer and adds it to the buffer address. The ids are therefore byte offsets into the header, from 0x08 to 0x74 in steps of four. The getters are in `src/ov02/battle_data_records.c` and `src/ov02/battle_text.c`, and the menus of the main program reach the item tables through `itemDataGet` and `itemTextGet` (see [Party and growth](../game/party-and-growth.md)). The battle side is described on [Battle engine](../game/battle-engine.md#the-battle-data-file).

### Header

The header is two words and a table of 28 section offsets.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| 0x00 | 4 | u32 | count | Number of sections, 28 |
| 0x04 | 4 | u32 | size | File size, 0x1EB44 (125,764) |
| 0x08 | 112 | u32[28] | offsets | Offset of each section from the start of the file. The byte position of an entry is the section id |

The first section starts at 0x78, right after the table, and each section ends where the next begins. All offsets are multiples of four and ascend.

The file is read once when the battle overlay starts and stays in memory while the game runs, so the menus of the main program can ask the overlay getters for item names and prices at any time. The sequence below shows a menu asking for the price of an item.

```mermaid
sequenceDiagram
    participant M as Menu (main program)
    participant E as itemDataGet / itemPriceGet
    participant G as battleItemRecordGet (overlay)
    participant B as battleDataSectionTable
    M->>E: category 0, item 1
    E->>G: battleItemRecordGet(1)
    G->>B: word at byte 0x2C
    B-->>G: 0xFE28
    G-->>E: address of record 0
    E-->>M: price word at +0x20 = 100
```

The next diagram shows how a getter reaches a record.

```mermaid
flowchart LR
    G["getter, for example<br/>battleItemRecordGet(n)"] --> S["battleDataSectionGet(0x2C)"]
    S --> W["word at byte 0x2C<br/>of the header = 0xFE28"]
    W --> T["section start<br/>0x4CC8C0 + 0xFE28"]
    T --> R["record n - 1<br/>start + (n - 1) * 0x28"]
    R --> N["name: start + s16 at +0x00<br/>help: start + s16 at +0x02"]
```

### Sections

Every section is a run of fixed-size records, sometimes followed by a text area. The record counts below are measured on the file: for a section with text they are the offset of the first string divided by the record size, for the others the section size divided by the record size, which leaves no remainder. Unless a line says otherwise, record numbers count from 1, so the getter for number `n` reads record `n - 1`.

| Id | Offset | Size | Record | Records | Contents | Code getter |
| --- | --- | --- | --- | --- | --- | --- |
| 0x08 | 0x00078 | 1,064 | 0x38 | 17 | Party units (characters and E.S.) with their names | `batUnitRecordGet`, `batUnitNameGet` |
| 0x0C | 0x004A0 | 11,564 | 0x38 | 177 | Enemy units with their names | the same two |
| 0x10 | 0x031CC | 340 | 0x14 | 17 | Starting equipment of the party units | `battleStartEquipmentGet` |
| 0x14 | 0x03320 | 2,716 | 0x0E | 194 | Command list of every unit, seven command numbers | `unitCommandListGet` |
| 0x18 | 0x03DBC | 5,072 | 0x20 | 98 | Commands 1 to 98 | `battleCommandEntryGet` |
| 0x1C | 0x0518C | 24,544 | 0x20 | 612 | Commands 99 to 710 (enemy attacks) | `battleCommandEntryGet` |
| 0x20 | 0x0B16C | 6,788 | 0x20 | 88 | Ethers | `battleEtherEntryGet` |
| 0x24 | 0x0CBF0 | 8,824 | 0x28 | 88 | Tech attacks | `battleArtsEntryGet` |
| 0x28 | 0x0EE68 | 4,032 | 0x28 | 54 | Special attacks | `battleSpecialEntryGet` |
| 0x2C | 0x0FE28 | 5,036 | 0x28 | 64 | Consumable items, inventory category 0 | `battleItemRecordGet` |
| 0x30 | 0x111D4 | 1,044 | 0x08 | 16 | Bad statuses, counted from 0 | `battlePairEntryGet(0, n)` |
| 0x34 | 0x115E8 | 1,220 | 0x08 | 32 | Good statuses, counted from 0 | `battlePairEntryGet(1, n)` |
| 0x38 | 0x11AAC | 6,920 | 0x14 | 120 | Skills (passive abilities) | `battleSkillEntryGet` |
| 0x3C | 0x135B4 | 6,432 | 0x14 | 128 | Accessories, category 3 | `battleAccessoryEntryGet` |
| 0x40 | 0x14ED4 | 11,912 | 0x1C | 174 | Weapons, category 1 | `battleWeaponEntryGet` |
| 0x44 | 0x17D5C | 5,812 | 0x18 | 80 | Armour, category 2 | `battleArmorEntryGet` |
| 0x48 | 0x19410 | 1,516 | 0x14 | 32 | E.S. frames, category 4 | `battleEsFrameEntryGet` |
| 0x4C | 0x199FC | 628 | 0x14 | 16 | E.S. generators, category 5 | `battleEsGeneratorEntryGet` |
| 0x50 | 0x19C70 | 624 | 0x14 | 16 | E.S. CPUs, category 6 | `battleEsCpuEntryGet` |
| 0x54 | 0x19EE0 | 3,280 | 0x18 | 46 | E.S. disks (unit skills), category 7 | `battleEsDiskEntryGet` |
| 0x58 | 0x1ABB0 | 3,380 | 0x14 | 169 | Rewards of the enemies | `battleDropRecordGet` |
| 0x5C | 0x1B8E4 | 748 | 0x2C | 17 | Growth of the party units | `battleGrowthEntryGet` |
| 0x60 | 0x1BBD0 | 396 | 0x04 | 99 | Experience needed for each level | `battleExpNeededGet` |
| 0x64 | 0x1BD5C | 1,772 | 0x02 | 110 | Battle message strings | `stringTableGet` |
| 0x68 | 0x1C448 | 1,980 | 0x14 | 99 | What each level teaches | `battleLevelLearnEntryGet` |
| 0x6C | 0x1CC04 | 340 | 0x02 | 170 | Behaviour flags of the enemies | `battleEnemyFlagsGet` |
| 0x70 | 0x1CD58 | 3,200 | 0x08 | 400 | Enemy formations | `battleFormationEntryGet` |
| 0x74 | 0x1D9D8 | 4,460 | 0x08 | 59 | Key items, category 8 | `battleKeyItemEntryGet`, `battleKeyItemTextGet` |

The 28 sections fall into five groups.

```mermaid
flowchart TB
    H["header<br/>28 offsets"] --> U["units<br/>0x08 party, 0x0C enemies<br/>0x10 start equipment<br/>0x14 command lists"]
    H --> C["commands<br/>0x18, 0x1C commands<br/>0x20 ethers, 0x24 tech<br/>0x28 special attacks"]
    H --> I["items<br/>0x2C consumables, 0x3C to 0x54 equipment<br/>0x74 key items, 0x38 skills"]
    H --> P["progress<br/>0x58 rewards, 0x5C growth<br/>0x60 experience, 0x68 learning"]
    H --> E["battle rules<br/>0x30, 0x34 statuses, 0x64 strings<br/>0x6C AI flags, 0x70 formations"]
```

### Unit numbers

A unit is named by its key. Keys 1 to 17 are the records of section 0x08 and keys 18 and up the records of section 0x0C, so enemy key `k` is record `k - 17` there. Section 0x14 continues the numbering over both lists (194 command lists for 17 + 177 units), while the reward table (0x58) and the AI flags (0x6C) count enemies only and start with key 18.

| Key | Name in the file | Key | Name in the file |
| --- | --- | --- | --- |
| 1 | Shion | 10 | Allen |
| 2 | Jin | 11 | - |
| 3 | MOMO | 12 | - |
| 4 | Ziggy | 13 | E.S. Asher |
| 5 | KOS-MOS | 14 | E.S. Zebulun |
| 6 | chaos | 15 | E.S. Dinah |
| 7 | Jr. | 16 | E.S. Reuben |
| 8 | Miyuki | 17 | - |
| 9 | Canaan | | |

Keys 11, 12 and 17 are empty records named "-" with all values 0. The battle code limits enemy keys with `UNIT_RECORD_END` (0xBB), so the keys 18 to 186 are valid. That is 169 enemies, exactly the length of the reward table and of the AI flag table (169 values and one zero pad). The enemy section holds 177 records. The last eight (keys 187 to 194) are placeholders with 100 hit points, 66 ether points, 50 in every attack and defence value and empty names, and no formation uses them. The highest key any formation uses is 185.

### Unit record (sections 0x08 and 0x0C)

A unit record is 0x38 bytes. In memory it is the first 0x38 bytes of the `BattleStats` block of a unit (`include/main/battle_stats.h`), so the field names below come from that structure. The value columns are measured over the 17 party records and the 177 enemy records.

| Offset | Size | Type | Name | Meaning and observed values |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | s32 | maxHp | Maximum HP. Party 0 to 12,000 (the E.S. have 12,000), enemies 80 to 999,999 |
| +0x04 | 2 | s16 | maxEp | Maximum EP. Party 26 to 999, enemies 0 to 999 |
| +0x06 | 2 | s16 | physAttack | STR. Party 14 to 200, enemies 22 to 999 |
| +0x08 | 2 | s16 | physDefence | VIT. Party up to 100, enemies 6 to 480 |
| +0x0A | 2 | s16 | magAttack | EATK. Party up to 200, enemies 3 to 860 |
| +0x0C | 2 | s16 | magDefence | EDEF. Party up to 100, enemies 5 to 480 |
| +0x0E | 2 | s16 | maxBreak | Break limit (BL). Party 88 to 999, enemies 30 to 999 |
| +0x10 | 1 | s8 | hitRate | DEX. Party 10 to 28, enemies 5 to 80 |
| +0x11 | 1 | s8 | evadeRate | EVA. Party 11 to 29, enemies 4 to 75 |
| +0x12 | 1 | s8 | rollBias | AGI. Party 10 to 28, enemies 1 to 99 |
| +0x13 | 1 | s8 | critRate | LUCK. Party 7 to 13, enemies 3 to 25 |
| +0x14 | 1 | s8 | expLevel | Level. Party 1 to 21 (Shion 4, Jin 7), enemies 1 to 99 |
| +0x15 | 1 | s8 | unk_15 | Resistance to Provoke (status 2 of row 0). `calcStatAtk` (`src/ov02/battle_scene.c`) subtracts it from the chance of that status. 0 for the party, 0, 10, 20, 30 or 50 for enemies (122 enemies have 0, 25 have 10, 23 have 20, 6 have 30, one has 50) |
| +0x16 | 2 | s16 | nameOffset | Offset of the name from the start of the section |
| +0x18 | 2 | s16 | percent | A percentage. Party 0 to 125, enemies 20 to 1,000 (60 for 42 enemies) |
| +0x1A | 2 | u16 | motionFlags | Flags. Party 0x10 for keys 1 to 10, 0x822 for the E.S., 0 for the empty records. Enemies 39 different values |
| +0x1C | 2 | s16 | sequenceIndex | Party: the key for keys 1 to 12, 101 to 104 for the four E.S., 0 for key 17. Enemies 0 to 733 |
| +0x1E | 6 | s8[6] | resist | Resistance per element, 0 to 4. Always 0 for the party and in the sixth byte |
| +0x24 | 4 | u32 | immuneMask | Status immunity bits. 126 enemies 0, 41 enemies 0x4, one enemy 0xFFFFFFFE |
| +0x28 | 4 | u32 | resistMask | Status resistance bits. 166 enemies 0 |
| +0x2C | 3 | u8[3] | extra | Enemy only, three values from 0 to 81 |
| +0x2F | 5 | u8[5] | ether | Party: start values 0 to 70. Enemies: five values 0 to 85 |
| +0x34 | 1 | u8 | startSpecial | Party: 0 to 31 in steps of three (1, 4, 7 and so on), enemies 0 or 34 to 48 |
| +0x35 | 3 | u8[3] | pad | Always 0 |

The text area of section 0x08 starts at 0x3B8 (17 × 0x38) and that of section 0x0C at 0x26B8 (177 × 0x38). Every name follows the previous one without a gap.

**Worked example.** The first record of section 0x08 (file offset 0x78) is Shion: maximum HP 297, EP 29, STR 15, VIT 7, EATK 15, EDEF 7, break limit 89, DEX 11, EVA 12, AGI 11, LUCK 11, level 4, name offset 0x3B8 ("Shion"), flags 0x10. These are also the first eleven values of her growth record (see [Growth](#growth-section-0x5c)).

### Starting equipment (section 0x10)

Seventeen records of 0x14 bytes, one per party key. The code type is `BattleRecord14` (`src/ov02/calc.c`).

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 6 | u16[3] | weapons | Weapon numbers (category 1). The third is 0 in all 17 records |
| +0x06 | 2 | u16 | armor | Armour number (category 2) |
| +0x08 | 6 | u16[3] | accessories | Accessory numbers (category 3), 0 in all records |
| +0x0E | 2 | u16 | frame | E.S. frame (category 4) |
| +0x10 | 2 | u16 | generator | E.S. generator (category 5) |
| +0x12 | 2 | u16 | cpu | E.S. CPU (category 6) |

Shion starts with weapon 1 (White Silver) and armour 31 (Pearl Wear). Jin has the weapons 24 and 12, and the four E.S. have the frames 1, 9, 17 and 25 with generator 1 and CPU 1. The weapon pairs of the E.S. ({108, 110}, {128, 126}, {143, 142}, {159, 158}) are not the pairs that `newGameStateReset` writes into the save ({0x6E, 0x6C}, {0x7E, 0x80}, {0x8E, 0x8F}, {0x9E, 0}), so the new game state does not come from this table.

### Command lists (section 0x14)

194 records of seven signed 16-bit command numbers, one record for every unit key from 1 to 194. Unused slots are 0. Shion's list is 1 to 7, Jin's 8 to 14, and every party character owns a block of seven. The first enemy (key 18) has the commands 99 and 100. A command number from 1 to 98 is record `n - 1` of section 0x18, a number from 99 up is record `n - 99` of section 0x1C. The highest number in the file is 704, inside the 710 numbers the two sections hold. The getter of this section is called `unitCommandListGet` in the code, a name that does not fit: the table covers every unit, not only the E.S.

### Command records (sections 0x18 to 0x2C)

Five sections share one record type, `CombatCommand` (`include/ov02/calc_hit.h`). The commands (0x18, 0x1C) and the ethers (0x20) use the first 0x20 bytes, the tech attacks (0x24), the special attacks (0x28) and the consumable items (0x2C) the full 0x28 bytes. The type byte at +0x07 tells the five kinds apart and is the same in every record of a section: 0 for the commands, 1 for the tech attacks, 2 for the ethers, 3 for the items and 4 for the special attacks.

| Offset | Size | Type | Name | Meaning and observed values |
| --- | --- | --- | --- | --- |
| +0x00 | 2 | s16 | name | Offset of the name from the section start |
| +0x02 | 2 | s16 | help | Offset of the help text. 0 in all 710 records of 0x18 and 0x1C, which have no help |
| +0x04 | 2 | u16 | readyFlags | Use conditions. Ethers 2 or 3, tech and special attacks 2, items 1 to 33. Bit 0x20 marks an item that cannot be sold |
| +0x06 | 1 | u8 | flags | Target flags. 0x02, 0x22, 0x2A and others |
| +0x07 | 1 | s8 | kind | The record kind, see above |
| +0x08 | 1 | s8 | handlerKind | 0 or 1 for attacks and ethers, 2 for all 64 items |
| +0x09 | 1 | u8 | actionKind | What the command does. 1 for most attacks, 0 to 6 for ethers, 1 to 128 for items |
| +0x0A | 2 | u16 | moveFlags | Movement flags (0x40 and 0x100 for many special attacks) |
| +0x0C | 1 | u8 | element | Element bit: 1 physical, 2 fire, 4 lightning, 8 ice, 16 beam. 0 for most ethers and all items |
| +0x0D | 1 | u8 | power | Power. 0 for items, up to 250 |
| +0x0E | 1 | u8 | unk_0E | Two numbers. The low four bits are the wait weight the command adds to its user (`waitWeight`, and the gauge of an E.S. through `roboParamAddDelay`), 0 to 10. The high four bits plus one are the number of hits: the result of the command is divided by it (`src/ov02/calc_hit.c`). Items have 0 |
| +0x0F | 1 | s8 | unk_0F | Accuracy: the limit of the hit roll of `src/ov02/calc_hit.c`, a roll above it misses. 45 to 120 for the commands, 85 for 87 of 88 tech attacks, 100 for 85 ethers, 0 for items |
| +0x10 | 2 | s16 | unk_10 | Break power, the amount a hit adds to the target's Break gauge (`calcHitDmg`). For an E.S. technique the same word is the team value: `roboCombinationChanceGet` adds it to the chance of the bonus attack. 0 to 999 |
| +0x12 | 1 | s8 | baseCost | Cost. EP for ethers (4 to 99), tech points for tech attacks (4 to 20), boost or level for special attacks (0 to 4) |
| +0x13 | 1 | u8 | unk_13 | Always 0 |
| +0x14 | 1 | s8 | chance | Chance of the status effect, 0 to 100 |
| +0x15 | 1 | s8 | statRow | Which status table the mask names: 0 bad statuses, 1 good statuses |
| +0x16 | 4 | u32 | statMask | Status bits the command inflicts or cures |
| +0x1A | 2 | s16 | eventId | Number of the effect or animation |
| +0x1C | 1 | s8 | soundCode | 10 to 16 for tech attacks, 0 to 3 for special attacks, 0 elsewhere |
| +0x1D | 1 | s8 | code | 8 for every ether, 5 for every item, 0 for special attacks, 20 to 27 for attacks |
| +0x1E | 1 | u8 | unk_1E | Low four bits: the entry of the user's command list that a chain continues with, 0 for no chain (`combatSessionCanChain`, `combatSessionSetupChain`). High four bits: a placement layout 0x10, 0x20 or 0x30 for the units of the command (`combatSessionPlaceAndStart`), 0 for the normal near or far layout. Mostly 0 |
| +0x1F | 1 | u8 | unk_1F | A slot mode for the motion of the command (`unitSetModeMotion`), 0 for the normal motion. 28 to 33 in eleven records, 0 elsewhere |
| +0x20 | 4 | u32 | price | Items: the shop price (0 to 50,000). In the tech and special attack records the same word holds packed bytes such as 0x10101 or 0x2000000 |
| +0x24 | 2 | u16 | actionMask | A single bit for most attacks, item use masks such as 0x4005 |
| +0x26 | 2 | s16 | templateId | Items 0 to 21, special attacks 0 to 172, tech attacks always 0 |

The two command sections have no help texts. The text area of 0x18 starts at 0xC40 and that of 0x1C at 0x4C80. The low section holds the party's commands: records 1 to 70 are attack names such as Open Shot, Mountain Blast or Charge Knuckle (several are "-"), and records 71 to 98 carry a summary in place of a name, for example record 71 "Physical: medium (near)  Acc: low  Hit: 2  Team: 10". Records 71 to 98 are the command lists of the four E.S., seven each: keys 13 (E.S. Asher), 14 (E.S. Zebulun), 15 (E.S. Dinah) and 16 (E.S. Reuben) of section 0x14 list 71 to 77, 78 to 84, 85 to 91 and 92 to 98. An E.S. weapon chooses one of the first six with its `techNumber` (+0x1B of the weapon record), and the seventh belongs to command 8 ([E.S. battle commands](../game/es-battle-commands.md)). The summaries match the fields: "Hit" is the high four bits of `unk_0E` plus one, "Acc" is `unk_0F` (low 60 or 70, medium 80, high 90 to 120) and "Team" is `unk_10`. The high section holds the 612 attacks of the enemies (Vector G69, Kick and so on).

**Worked example.** Item 1 (file offset 0xFE28) is Med Kit S: help "Recover small amount\nof HP.", readyFlags 0x0B, flags 0x01, kind 3, handlerKind 2, actionKind 1, price 100, actionMask 0x1, templateId 1. Ether 1 is Medica S with EP cost 4, power 12 and code 8. Tech attack 1 is Double Shot I with power 35, cost 10 and element 1 (physical).

### Status records (sections 0x30 and 0x34)

Two tables of 8-byte records, `StatRowRecord` in the code. Section 0x30 has 16 bad statuses (Break, Heat, Poison and so on) and section 0x34 32 good statuses (Safety, Best Ally and so on). They are the only tables of the file whose numbers count from 0, and the bit `n` of a command's `statMask` names record `n` of the table chosen by `statRow`.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 2 | s16 | name | Name offset |
| +0x02 | 2 | s16 | help | Help offset |
| +0x04 | 2 | s16 | turns | Duration in turns. Bad statuses 1 to 5, good statuses -1 (until used), 0, 1, 5 or 10 |
| +0x06 | 2 | s16 | unk_06 | Always 0 |

Break lasts 2 turns ("Icon is erased and unable to move next turn."), Heat 1 and Poison 5. Safety has -1 ("Revive at 50% HP.").

### Skill records (section 0x38)

120 records of 0x14 bytes, `ItemPoolEntry` in the code, which calls the table the "pool". They are the passive skills of the characters (Add Fire, Add Lightning, HP Drain and so on) that accessories grant and the skill board teaches.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 2 | s16 | name | Name offset |
| +0x02 | 2 | s16 | help | Help offset |
| +0x04 | 2 | u16 | unk_04 | Always 0 |
| +0x06 | 2 | u16 | unk_06 | 0, 2 or 3 |
| +0x08 | 2 | u16 | kind | Effect kind, 0 to 15. Kind 3 adds an element to physical attacks |
| +0x0A | 2 | u16 | flags | Flag bits, 14 different values |
| +0x0C | 4 | s32 | value | The parameter of the kind. For the Add skills the element bit (Add Fire 2, Add Lightning 4, Add Ice 8) |
| +0x10 | 4 | u32 | unk_10 | Always 0 |

### Equipment records (sections 0x3C to 0x54)

Weapons, armour, accessories and the four kinds of E.S. parts share a 16-byte head, `EquipRecord` in the code, followed by four to twelve bytes that depend on the table.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 2 | s16 | name | Name offset |
| +0x02 | 2 | s16 | help | Help offset |
| +0x04 | 2 | u16 | flags | Bit 0x20 (`ITEM_NOT_SELLABLE`) keeps the item out of the sell lists |
| +0x06 | 2 | u16 | equipType | Accessories only: 1, 2 or 4, which of the three accessory slots it fits. 0 elsewhere |
| +0x08 | 4 | u32 | price | Shop price, 0 to 998,000 |
| +0x0C | 2 | u16 | characterMask | Bit `key - 1` set for every unit that may equip it. 0x3FF for most accessories, single bits for most weapons and armour, 0x1000 to 0x8000 for E.S. weapons and frames, 0xF000 for generators, CPUs and disks |
| +0x0E | 1 | s8 | typeCode | The kind of equipment: 8 character weapon, 9 armour, 10 to 12 accessory (10 with type 4, 11 with type 2, 12 with type 1), 13 E.S. weapon, 14 frame, 15 generator, 16 CPU, 17 disk. 0 in 15 weapon records, one armour record and two disk records |
| +0x0F | 1 | u8 | unk_0F | Always 0 |

The tail differs per table. The parser checked every value against the help text of its record.

| Table | Size | Bytes from +0x10 | Meaning, checked against the help texts |
| --- | --- | --- | --- |
| Weapons | 0x1C | four (kind, value) byte pairs at +0x10, +0x12, +0x14, +0x16, then +0x18 s16 (always 0), +0x1A joint (0 to 4), +0x1B techNumber (0 to 6) | Parameter bonuses. The values are exactly the numbers of the help text of all 122 named weapons |
| Armour | 0x18 | four (kind, value) byte pairs at +0x10 to +0x17 | Parameter bonuses, the same check on all 80 records |
| Accessories | 0x14 | three bytes +0x10 to +0x12, one zero byte | Skill numbers of section 0x38 (0 to 88), up to three |
| Frames | 0x14 | u16 at +0x10 | Maximum HP. Equals the "Maximum HP" of the help in all 32 records (AF-Scout: 0x2EE0 = 12,000) |
| Generators | 0x14 | u16 at +0x10 | Maximum EN. Equals the help in all 11 named records (G-Rox/25: 250, G-Ignis III: 990) |
| CPUs | 0x14 | u8 at +0x10 | Slot capacity. Equals "Maximum Slot" in all 13 named records |
| Disks | 0x18 | u8 at +0x10 (0 to 114), s16 at +0x14 | +0x14 is the number of slots used. Equals the help in all 44 named records |

The kinds of the parameter pairs, read off the help texts, are 1 STR (POW for E.S. weapons), 2 VIT, 3 EATK, 4 EDEF, 5 BL, 7 EVA, 8 AGI and 9 LUCK. Kind 6 is DEX: `battleUnitApplyStatDeltas` (`src/ov02/battle_unit_equip.c`) adds kind 1 to `physAttack`, 2 to `physDefence`, 3 to `magAttack`, 4 to `magDefence`, 5 to `maxBreak`, 6 to `hitRate` (DEX), 7 to `evadeRate`, 8 to `rollBias` and 9 to `critRate`. No record of the file uses kind 6. Weapon 1, White Silver, has the pairs (1, 9) and (3, 8) and the help "STR: 9  EATK: 8". Weapon 47 lists its pairs as (1, 41), (3, 31), (5, 30), (8, 6) while the help reads "STR: 41  EATK: 31  AGI: 6 BL: 30", so the order of the help text is free.

Weapons 1 to 107 are for the characters and 108 to 174 for the E.S., the same split that the shop code makes at 0x6C. 52 weapon records are placeholders with the help "0" and zero parameter values. Fifteen weapon records have the type code 0. Armour 61 has a name that starts with the font command `$zoom13,16` and a semicolon, armour 65 to 73 are the swimsuits of Shion to Canaan and armour 74 is Allen's swimsuit.

### Key items (section 0x74)

59 records of 8 bytes, inventory category 8. The menus show them on the key item page of the main menu (`itemTextGet(8, n)` in `src/main/mainMenu.c`).

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 2 | s16 | name | Name offset |
| +0x02 | 2 | s16 | help | Help offset |
| +0x04 | 1 | u8 | group | 19 for the four Erde Kaiser devices, 22 for the fifteen decoders, 20 for the other 40 items |
| +0x05 | 3 | u8[3] | pad | Always 0 |

The records are, in order: EK Device, EK Fury Device, EK Dark Device, EK Σ Device (1 to 4), Decoder 01 to Decoder 15 (5 to 19), Federal Report 01 to 08 (20 to 27), six keys and documents (28 to 33, starting with the Weapon Development Area Key), Update File 01 to 15 (34 to 48), Allen's Swimsuit (49, 0x31), then Professor's Memory, Professor's Memory Version 2, Margulis's Sword, Rough Geocrystal, Geocrystal, Suou Uzuki's Memo, Prayer Beads, Heaven's Door, Grief Stone and Prescription Copy (50 to 59). The fifteen decoders open the fifteen doors of the [Segment File screen](#segmentfiledatabin). Item 0x31 is the one `itemHeldOrWornTest` tests for its kind 10, together with the swimsuit armours 0x41 to 0x49 for the kinds 1 to 9, so owning the swimsuits changes which model files some scenes load.

### Rewards (section 0x58)

169 records of 0x14 bytes, one per enemy key from 18 to 186. The code type is `DropRecord` and the reader is `unitRollDrops` (`src/ov02/battle_drops.c`).

| Offset | Size | Type | Name in the code | Meaning and observed values |
| --- | --- | --- | --- | --- |
| +0x00 | 4 | s32 | exp | Experience, 0 to 60,000 |
| +0x04 | 2 | s16 | skillPoints | Skill points, 0 to 1,000 |
| +0x06 | 2 | s16 | money | Money, 0 to 20,000 |
| +0x08 | 1 | u8 | chanceB | Percent chance of the second item, 0 to 100 |
| +0x09 | 1 | u8 | chanceA | Percent chance of the first item, 0 to 100 |
| +0x0A | 1 | u8 | | Always 0 |
| +0x0B | 1 | u8 | categoryB | Inventory category of the second item plus one, 0 for none |
| +0x0C | 1 | u8 | categoryA | Inventory category of the first item plus one, 0 for none |
| +0x0D | 1 | u8 | firstCategory | Category plus one of the item that Steal takes, 0 for none |
| +0x0E | 1 | u8 | itemNumberB | Item number of the second item |
| +0x0F | 1 | u8 | itemNumberA | Item number of the first item |
| +0x10 | 1 | u8 | firstId | Item number of the Steal item |
| +0x11 | 3 | u8[3] | | Always 0 |

The parser confirms these meanings on every record: each non-zero category byte is 1 to 9, and each item number lies inside the table of that category. 39 records give no experience, and 40 records have no second item.

`unitRollDrops` adds experience, money and skill points with their pool bonuses, then rolls the first item with `chanceA` and only when that fails the second item with `chanceB`, so at most one item drops. Steal (commands 0x3E and 0x3F) rolls the third item once per enemy. The rewards of the whole battle are described on [Party and growth](../game/party-and-growth.md#collecting-rewards).

**Worked example.** Record 1 (enemy key 18, file offset 0x1ABB0) gives 40 experience, 1 skill point and 20 money. Its first item is category 0 item 2 (Med Kit M) with 30 percent, its second item category 0 item 1 (Med Kit S) with 80 percent, and Steal takes category 0 item 45.

### Growth (section 0x5C)

Seventeen records of 0x2C bytes, one per party key, read by `battleGrowthEntryGet`. Each record is two rows of eleven unsigned 16-bit values.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 22 | u16[11] | start | The values at the start |
| +0x16 | 22 | u16[11] | target | The values the curve reaches. The code comment calls them the totals at level 100 |

The eleven columns are, in order, STR, VIT, EATK, EDEF, DEX, EVA, AGI, LUCK, break limit, HP and EP. For the ten characters and the three empty keys the start row is exactly the parameter block of the unit record (checked on all 13 records). Shion goes from 297 HP to 3,900 HP and from 29 EP to 300 EP. The E.S. Asher, Zebulun and Dinah (keys 13 to 15) have curves of their own whose start values differ from the unit record (Asher: 11,927 HP to 30,000), and the record of E.S. Reuben (key 16) is all zero.

### Experience (section 0x60)

99 signed 32-bit words, one per level. Word `n` (counting from 1) is the experience needed to reach level `n`: 0 for level 1 and `10 × n²` for every other level, so level 2 needs 40, level 10 needs 1,000 and level 99 needs 98,010. All 99 values follow the formula. The getter is `battleExpNeededGet`.

### Battle strings (section 0x64)

An offset table of 110 signed 16-bit values followed by the strings, counted from the section start. The first offset is 0xDC (110 × 2). The strings are the menu words and messages of the battle: "Attack", "Attack opponent.", "Tech", "Ether", "Items", "Special Attack", "Change", "Escape", the Anima levels, "Stole", "Unable to steal.", "Has nothing." and, at the end, "One turn to crystallization." to "Three turns to crystallization.". `stringTableGet(id)` counts from 1.

### Learning (section 0x68)

99 records of 20 bytes, one per level, read by `battleLevelLearnEntryGet`. A record holds ten pairs of bytes, one per character key 1 to 10.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 + 2c | 1 | u8 | kind | What character `c + 1` learns at this level, 0 for nothing, 1 to 4 for the setter |
| +0x01 + 2c | 1 | u8 | id | The number of the learned entry, 0 exactly when the kind is 0 |

`groupEntryApply` accepts the unit ids 1 to 12, so for ids 11 and 12 it reads the first two pairs of the next level. Both ids are the empty records "-", so this never happens in play. At level 1, character 1 learns kind 1 entry 64 and characters 3 and 8 learn kind 1 entry 1.

### Enemy behaviour flags (section 0x6C)

170 unsigned 16-bit values: one per enemy key 18 to 186 and one zero pad that keeps the section a multiple of four. The getter is `battleEnemyFlagsGet`. The battle think code (`src/ov02/battle_think.c`, `src/ov02/battle_boost_roll.c`) splits the value into fields.

| Bits | Meaning |
| --- | --- |
| 0x000F | Order of the actions |
| 0x00F0 | Rule for choosing the target |
| 0x0F00 | Boost behaviour. 0x400 boosts on a roll of 20 percent, 0x500 on a roll of 50 percent |

Observed values: 0 (49 enemies), 0x40 (30), 0x300 (13), 0x400, 0x510 and 0x320 (7 each), 0x410 and 0x520 (5 each) and 23 other combinations.

### Formations (section 0x70)

400 records of 8 bytes, `BlockEntry` in the code. A battle names a formation number and the formation names up to five enemies.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 5 | u8[5] | ids | Enemy keys 18 to 185, packed at the front, 0 for an empty place |
| +0x05 | 1 | s8 | unk_05 | Number of reinforcements: 0 (377 records), 1 (5) or 2 (18). `formationPickEntry` returns it, and the E.S. battle (`roboEnemyListBuild`) adds that many copies of enemies already in the formation. The battle of the characters ignores the value. The 23 records with reinforcements are all formations of machines (Cera, T183 Oculus, Yacud Cannon Revised, VRA-3500 ST, Ashmed Bapuz and others) |
| +0x06 | 1 | u8 | rank | The rank the formation needs, 0 to 68, 0 for any |
| +0x07 | 1 | u8 | | Always 0 |

52 records are completely empty. Formation 1 is a single enemy 152 with rank 5, formation 2 two enemies 112 with rank 2.

The diagram below shows how the tables point at each other. Every arrow was checked by the parser on every record.

```mermaid
flowchart LR
    FO["0x70 formations<br/>5 enemy keys"] --> EN["0x0C enemies<br/>keys 18 to 194"]
    EN --> RW["0x58 rewards<br/>keys 18 to 186"]
    EN --> AI["0x6C behaviour flags"]
    CL["0x14 command lists<br/>keys 1 to 194"] --> CM["0x18, 0x1C commands<br/>1 to 710"]
    RW -->|"category + 1, id"| IT["0x2C, 0x3C to 0x54, 0x74<br/>item tables"]
    PU["0x08 party<br/>keys 1 to 17"] --> SE["0x10 start equipment"]
    SE --> IT
    PU --> GR["0x5C growth"]
    LV["0x60 experience<br/>0x68 learning"] --> PU
```

### Inventory categories

The menus, the shops, the rewards and the Segment File prizes all name items as a category and a number. The categories map onto the sections like this.

| Category | Section | Records | Contents |
| --- | --- | --- | --- |
| 0 | 0x2C | 64 | Consumables (Med Kit S to EPUP30) |
| 1 | 0x40 | 174 | Weapons, 1 to 107 characters, 108 to 174 E.S. |
| 2 | 0x44 | 80 | Armour |
| 3 | 0x3C | 128 | Accessories |
| 4 | 0x48 | 32 | E.S. frames |
| 5 | 0x4C | 16 | E.S. generators |
| 6 | 0x50 | 16 | E.S. CPUs |
| 7 | 0x54 | 46 | E.S. disks |
| 8 | 0x74 | 59 | Key items |

The inventory holds 0xC0 counts per category, more than any table has records.

## The E.S. move scripts robo_mvs.bin

`bat\robo_mvs.bin` (key `0x06020001`, 1,190 bytes, one file) holds the move scripts that fly an E.S. through the air during its attacks. The battle overlay loads it into the resident base block `sbBaseBlockStorage` at 0x8E6000, once in `battleSendCommandAndWait` (`src/ov02/battle_state.c`) and again in the debug reload `battleBenchResidentReload` (`src/ov02/test.c`). `moveScriptParamInit` takes the block address from `moveScriptBufferGet` and `blockResolveFourOffsets` turns the four header words into addresses. The player is described on [Battle engine](../game/battle-engine.md). The parser `packs.py` checks the file with 225 statements.

### Header

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| 0x00 | 4 | u32 | scripts | Offset of the scripts, 0x40 |
| 0x04 | 4 | u32 | positionKeys | Offset of the position keys, 0x220 |
| 0x08 | 4 | u32 | directionKeys | Offset of the direction keys, 0x3F0 |
| 0x0C | 4 | u32 | motionKeys | Offset of the motion keys, 0x4A0 |
| 0x10 | 44 | s16[11][2] | categories | First script and number of scripts of each category |
| 0x3C | 4 | | | Fill bytes `0xCD` |

The eleven categories hold 4, 4, 4, 9, 3, 3, 4, 3, 5, 1 and 0 scripts, 40 in all, and each category starts where the previous one ends. `moveScriptStart` picks a script of the category it is asked for, guided by the selection bits of `MoveScriptParam`.

### Script record

Each script is a `MoveScript` of 12 bytes.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| +0x00 | 1 | u8 | nTotalFrame | Length of the script in frames, 15 to 35 |
| +0x01 | 1 | u8 | attackEndFrame | Frame at which the attack ends, 0 when it has none. Observed: 0, 8, 10, 12, 15, 17, 18, 24, 25, 27, 30 and 32 |
| +0x02 | 1 | u8 | baseDistance | Distance the keys are drawn for. The player scales the keys by the real distance divided by this value |
| +0x03 | 1 | u8 | positionKeyCount | Number of position keys |
| +0x04 | 1 | u8 | directionKeyCount | Number of direction keys |
| +0x05 | 1 | u8 | motionKeyCount | Number of motion keys |
| +0x06 | 2 | u16 | positionKeyIndex | First position key |
| +0x08 | 2 | u16 | directionKeyIndex | First direction key |
| +0x0A | 2 | u16 | motionKeyIndex | First motion key |

### Keys

Position and direction keys are four bytes each: a frame number and three signed bytes for x, y and z. A motion key is two bytes: a frame and a motion number (0 stand, 1 front, 2 back, 3 right, 4 left, 5 up, 6 down, 7 attack end). The 40 scripts use 114 position keys, 41 direction keys and 3 motion keys, in script order and without gaps. Inside every script the key frames start at 0 and ascend, and the last key never lies after the last frame. The position and direction areas are padded with `0xCD` to the next 16-byte boundary (8 and 12 bytes), and the three motion keys end the file.

**Worked example.** Script 0 runs 30 frames, its attack ends at frame 30, and its base distance is 30. Its five position keys are (0, 0, 0, 0), (7, 0, 0, -2), (11, 0, 0, -5), (15, 0, 0, -5) and (30, 0, 0, 30): the E.S. backs off a little and then crosses the full base distance in the last fifteen frames. Its single direction key is all zero and it has no motion key. All three motion keys of the file are (15, 2), "back" at frame 15.

The next diagram shows the layout of the file.

```mermaid
flowchart LR
    H["header 0x00<br/>4 offsets, 11 categories"] --> S["0x040 scripts<br/>40 x 12 bytes"]
    S --> P["0x220 position keys<br/>114 x 4 bytes + 0xCD fill"]
    S --> D["0x3F0 direction keys<br/>41 x 4 bytes + 0xCD fill"]
    S --> M["0x4A0 motion keys<br/>3 x 2 bytes"]
```

## Shop tables

Every shop of the game reads one of the 25 files `mnu\shop\01.shp` to `25.shp`. The file name is made with `"mnu\\shop\\%02d.shp"` and the shop number, and the file is read into the 0x214-byte block `gShopTable` of type `ShopTable` (`src/main/shopScreen.c`). All 25 files are exactly 0x214 (532) bytes. The parser `shp.py` reads all of them and checks 4,861 statements. The shop screen is described on [Shop](../game/shop.md#the-shop-table).

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| 0x000 | 512 | u8[512] | entries | Item numbers of all lists, one after the other |
| 0x200 | 8 | u8[8] | counts | Number of items of category 0 to 7 |
| 0x208 | 8 | u8[8] | offsets | Position in `entries` where the list of each category starts |
| 0x210 | 1 | u8 | tailA | 1 when the shop sells weapons, armour or accessories (categories 1 to 3) |
| 0x211 | 1 | u8 | tailB | 1 when the shop sells E.S. parts (E.S. weapons or categories 4 to 7) |
| 0x212 | 2 | u16 | tailC | Total number of entries, the sum of `counts` |

The lists follow each other in category order without gaps. An empty list has the offset 0. Unused bytes of `entries` are zero. `tailA` and `tailB` agree with the lists in every file, and `tailC` always equals the sum of the counts even though the shop code only clears it. An item number is one byte. 71 of the 126 lists are sorted by number, the others keep a hand-made order (shop 3 lists Med Kit S, Med Kit M, Revive M, Antidote, Remover, Anti-Crystal, G Vaccine, Analyze Ball, Trap, Nano Repair M and Down Repair).

**Worked example.** `01.shp` has the counts 5, 1, 1, 3, 0, 0, 0, 0 and the offsets 0, 5, 6, 7, 0, 0, 0, 0. The shop sells the consumables 1 Med Kit S, 11 Revive M, 17 Antidote, 26 Analyze Ball and 56 Trap, the weapon 2 Auto Macer, the armour 33 Denim Jacket and the accessories 7 Red Oasis, 53 Shock Absorber and 126 Snake Eye. `tailA` is 1, `tailB` 0 and `tailC` 10.

The 25 files have 14 different contents. Several shops share one table.

| Files | Lists (categories 0 to 7) | Entries | Remarks |
| --- | --- | --- | --- |
| 01, 02 | 5, 1, 1, 3, 0, 0, 0, 0 | 10 | First shops |
| 03 | 11, 9, 6, 7, 0, 1, 1, 2 | 37 | First shop with E.S. parts |
| 04 | 9, 9, 6, 7, 0, 0, 0, 0 | 31 | |
| 05, 06 | 10, 9, 6, 7, 0, 0, 0, 0 | 32 | |
| 07, 08, 10, 11, 12, 13 | 11, 16, 13, 19, 0, 0, 0, 0 | 59 | Six shops share this table |
| 09 | 3, 0, 0, 0, 0, 0, 0, 0 | 3 | Lemon, Berry and Melon Ice Cream only. Without `tailA` and `tailB` the menu offers only Buy and Leave |
| 14, 15, 22 | 11, 14, 15, 27, 0, 0, 0, 0 | 67 | |
| 16 | 14, 36, 14, 36, 9, 2, 3, 11 | 125 | |
| 17 | 14, 37, 14, 44, 9, 2, 4, 19 | 143 | |
| 18 | 16, 40, 18, 52, 12, 2, 4, 28 | 172 | |
| 19 | 16, 15, 18, 52, 0, 0, 0, 0 | 101 | |
| 20 | 33, 40, 18, 59, 12, 2, 4, 29 | 197 | Largest regular shop |
| 21 | 14, 27, 13, 18, 5, 2, 2, 6 | 87 | |
| 23, 24, 25 | 45, 55, 0, 0, 32, 16, 16, 64 | 228 | Complete lists, see below |

Every item number of the shops 1 to 22 exists in the battle data file. The shops 23 to 25 list every consumable from 1 to 44 plus Trap, 55 weapons with numbers from 100 to 161, all 32 frames, all 16 generators, all 16 CPUs and the disk numbers 1 to 64. The battle data file holds only 46 disks, so the disk numbers 47 to 64 of these three files point past the table. Opening one of these shops would make the item getter read text bytes as disk records. No script of either disc opens the shops 13, 23, 24 or 25. Over the 715 `.sb` scripts, the shop objects (native `setNumber` with the selector 0x8000 and index 3) use the shop numbers 2 to 7, 10 to 12 and 15 to 22, and the native `OpenShop` the numbers 1, 8, 9 and 14, always as constants. The shops 23 to 25 are therefore never reached in the game. Shop 13 has the same table as shop 7.

The following diagram shows how the shop reads its table.

```mermaid
flowchart TD
    A["shopOpenGuarded(n)"] --> B{"n = 0?"}
    B -->|"yes"| E["empty block"]
    B -->|"no"| F["read mnu\shop\NN.shp<br/>into gShopTable"]
    F --> M["top menu<br/>100 if counts[0], 101 if tailA, 102 if tailB"]
    M --> L["shopListBuild<br/>entries[offsets[c]] .. + counts[c]"]
    L --> I["itemPriceGet, itemTextGet<br/>battle data tables"]
```

## Menu table containers

Seven files of `mnu\us\` share one container layout: `njBtlText.bin`, `njDBcommon.bin`, `DBC.bin`, `DBC2.bin`, `SegmentFileData.bin`, `njDataText.bin` and `MVtext.bin`. They are reached through the menu key base `0x09000000` (keys 5 to 11) and loaded whole into a buffer by the packed-block loader `xcLoadFile` (see [Files and resources](../architecture/files-and-resources.md)). The parser `mnu_tables.py` reads all seven files and checks 1,700 statements.

### Container

A container is a block count followed by one (offset, size) pair per block. The header is padded with `0x90` to 16 bytes, every block starts on a 16-byte boundary, the gap after a block is filled with `0x90`, and the file ends exactly at the end of its last block.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| 0x00 | 4 | u32 | count | Number of blocks |
| 0x04 + 8i | 4 | u32 | offset | Offset of block `i` from the start of the file |
| 0x08 + 8i | 4 | u32 | size | Size of block `i` in bytes |

The readers never look at the sizes. They read the offset of block `i` as word `2i + 1` of the file (`tableGetWord` and `tableResolveEntry` in `src/main/databaseData.c`), which is why the code pages describe the offsets as sitting on the odd words with unread words between them. The words between are the block sizes.

Inside a block two kinds of content occur.

1. **A text table.** A run of 32-bit offsets followed by the strings. The first offset gives the length of the offset run, so the number of strings is the first offset divided by four. All offsets count from the start of the block.
2. **A record array.** Records that begin with a three-letter tag and a zero byte (`DBF`, `SEG`, `TOP`, `CHA`, `EVE`, `MVD`), each a fixed number of 32-bit words. When the words do not fill the record stride, the rest is `0x90`. The last record has no fill, and the strings follow right after it. Words that hold texts are offsets from the start of the block.

| Tag | Stride | Words used | Text words | Files |
| --- | --- | --- | --- | --- |
| `DBF` | 0xD0 | 50 (0xC8 bytes) | 3, 5, 9 to 14 | `DBC.bin`, `DBC2.bin` |
| `SEG` | 0x30 | 9 (0x24 bytes) | 1, 2, 5, 6, 7 | `SegmentFileData.bin` |
| `TOP` | 0x20 | 5 (0x14 bytes) | 1, 2, 3 | `njDataText.bin` |
| `CHA` | 0x10 | 4 | 1, 3 | `njDataText.bin` |
| `EVE` | 0x20 | 8 | 1, 2 | `njDataText.bin` |
| `MVD` | 0x30 | 9 (0x24 bytes) | 3, 4 | `MVtext.bin` |

The readers walk a record array until the tag is missing (`memoryCodeBuildEvents`, `modelViewerRecordsCount` and the bank scan of the Database). Because the strings follow the last record directly, the walk stops at the first string, which never starts with a tag. The diagram shows the smallest container that has both kinds of block.

```mermaid
flowchart LR
    subgraph FILE["SegmentFileData.bin, 3,710 bytes"]
        HD["count 2<br/>(0x20, 3432), (0xD90, 238)"] --> B0["block 0 at 0x20<br/>15 SEG records + texts"]
        B0 --> G["0x90 fill"]
        G --> B1["block 1 at 0xD90<br/>text table, 17 strings"]
    end
    W1["word 1 = 0x20"] -.-> B0
    W3["word 3 = 0xD90"] -.-> B1
```

### njBtlText.bin

One block, a text table of 51 strings: the words of the battle HUD ("HP", "EP", "BL", "EN", "LV", "NO.", "ANIMA", "BOOST", "TECH LIST", "ETHER LIST", "ITEM LIST" and so on). It is loaded with key `0x09000005` by `src/main/hudBanner.c`. The offsets ascend and every string is used once. The HUD side is on [Battle HUD](../game/battle-hud.md).

### njDBcommon.bin

One block, a text table of 58 offsets. This is the Database text table that `databaseTextGet(n)` reads (key `0x09000006`, static buffer `gDatabaseTextTable`). It starts with "DETAILS", "LIST", "LINK", "CATEGORY", "TOTAL" and the category names "Characters", "Cultural", "Events", "Locations", "Weapons", "Organizations", "Unknown", "Town Report". Some offsets name the same string and the offsets do not ascend, so the strings were stored once and referenced where needed. The table of text numbers is on [Database and Segment File](../game/database-and-segment-file.md#the-text-table).

### DBC.bin and DBC2.bin

The two Database data files. `DBC.bin` (key `0x09000007`) is loaded when the list mode is 0, `DBC2.bin` (key `0x09000008`) for every other mode, both into the same 0x80000-byte pool block. Each block of the container is one bank of the Database, and each bank is a run of `DBF` records with its strings.

| File | Banks | Records | Banks in order (records) |
| --- | --- | --- | --- |
| `DBC.bin` | 10 | 453 | Characters 97, Cultural 79, Events 10, Locations 50, Weapons 47, Organizations 34, Unknown 62, Town Report 22, Story 24, Tutorial 28 |
| `DBC2.bin` | 27 | 453 | A 38, B 5, C 26, D 26, E 29, F 12, G 15, H 11, I 9, J 9, K 13, L 17, M 24, N 12, O 11, P 35, R 10, S 30, T 18, U 18, V 9, W 5, Y 4, Z 8, Number 7, Story 24, Tutorial 28 |

The two files hold the same 453 entries. `DBC.bin` groups them by category and `DBC2.bin` by the first letter of the name, with the Story and Tutorial banks repeated unchanged (their blocks have the same sizes and record counts in both files). The bank title (word 3 of the first record) is the category name or the letter. The context of the screen has room for 30 banks, and `DBC2.bin` uses 27.

The bank scan of the Database walks the records of one bank and compares the three thresholds with the story progress. The diagram shows the path from the file to an unlocked tier.

```mermaid
flowchart LR
    K["list mode 0 or other"] -->|"0x09000007 or 0x09000008"| F["DBC.bin or DBC2.bin<br/>into the 0x80000 pool block"]
    F --> W["word 2b + 1<br/>offset of bank b"]
    W --> R["DBF records<br/>until the tag is missing"]
    R --> T{"progress >= word 15, 16, 17"}
    T -->|"yes"| U["tier 1, 2 or 3 shown<br/>texts of words 9 to 14"]
```

A `DBF` record has 50 words. The meanings come from `databaseRecordLoad` and the bank scan (see [Banks and DBF records](../game/database-and-segment-file.md#banks-and-dbf-records)) and from the values in the files.

| Word | Offset | Type | Meaning and observed values |
| --- | --- | --- | --- |
| 0 | +0x00 | tag | `DBF` and a zero byte |
| 1 | +0x04 | s32 | Entry number, the index into the entry flag bytes. In the Characters bank 1 to 97 |
| 2 | +0x08 | s32 | Category of the entry, 0 to 9, the index of its bank in `DBC.bin` (0 for the Characters bank). The entry viewer shows Database text `5 + category` as the type of the entry |
| 3 | +0x0C | text | Bank title, the same string in every record of a bank |
| 4 | +0x10 | s32 | A copy of the entry number, equal to word 1 in all 906 records of `DBC.bin` and `DBC2.bin` |
| 5 | +0x14 | text | Name of the entry ("Ernest Luis", "Aizen Magus", "Aoi Uzuki") |
| 6 | +0x18 | s32 | Picture number of tier 1. The entry viewer loads `jpg\<language>\dtimg_NNNN.jpg` with it. It equals the entry number in all 453 records |
| 7, 8 | +0x1C | s32 | Picture numbers of tier 2 and tier 3, -1 when the tier has no picture. Otherwise the number is 1000 or 2000 plus the entry number, for example 1003 and 2012. 76 entries have a tier 2 picture and 11 a tier 3 picture |
| 9 to 14 | +0x24 | text | Six texts, a short and a long text for each of three tiers. A tier that does not exist names the string "-1" |
| 15, 16, 17 | +0x3C | s32 | Story progress needed for tier 1, 2 and 3, -1 when the tier does not exist, 512 when only a script unlocks it |
| 18 to 47 | +0x48 | s32[30] | Links to other entries, as entry numbers, ten for each tier: words 18 to 27 for tier 1, 28 to 37 for tier 2 and 38 to 47 for tier 3. -1 marks no link and ends a list. All 1,811 links of the two files name an existing entry (2 to 453). The entry viewer reads them (see [Banks and DBF records](../game/database-and-segment-file.md#banks-and-dbf-records)) |
| 48 | +0xC0 | s32 | Category of the entry for the second list of the entry viewer, 0 to 9. The viewer uses it in place of word 2. It equals word 2 in 451 of the 453 records |
| 49 | +0xC4 | s32 | 0 to 9. The entry viewer adds a suffix to the name of a type 9 entry with it |

Each record is followed by 8 fill bytes up to the stride of 0xD0.

**Worked example.** The third record of the Characters bank is Aoi Uzuki: entry number 3, picture 3 for tier 1 and picture 1003 (`dtimg_1003.jpg`) for tier 2, the links 284 and 38 for tier 1 and 284, 337 and 38 for tier 2, tier 1 texts "Shion's mother." and "<Shion>'s mother. Originally from the Va...", tier 2 texts of the same kind, no tier 3 ("-1" twice), and the thresholds 151, 393 and -1. The angle brackets mark words that link to other entries.

### SegmentFileData.bin

Two blocks (key `0x09000009`, loaded into the static buffer `gSegmentDoorTable` of 10,240 bytes by `doorTableLoad`). Block 0 holds the fifteen doors of the Segment Addresses as `SEG` records, block 1 a text table of 17 strings with the labels of the screen ("Segment File", "Switch", "Details", "Back", "Close", "LOCATION" and so on). The screen is described on [Database and Segment File](../game/database-and-segment-file.md#data-on-the-disc).

| Word | Offset | Type | Meaning |
| --- | --- | --- | --- |
| 0 | +0x00 | tag | `SEG` and a zero byte |
| 1 | +0x04 | text | Door number ("No. 1") |
| 2 | +0x08 | text | Place of the door ("Dabrye Mine") |
| 3 | +0x0C | s32 | Prize category |
| 4 | +0x10 | s32 | Prize item number |
| 5 | +0x14 | text | Short text ("Information on Segment Address 1.") |
| 6 | +0x18 | text | Long text of the detail view, the effect of the prize |
| 7 | +0x1C | text | Text naming the prize ("Information on Witch's Eye.") |
| 8 | +0x20 | s32 | Always 0 |

Door 1 gives accessory 10, Witch's Eye (category 3), and door 2 the generator 16, G-Ignis III (category 5), whose detail text starts "Max EN: 990". Door 15 shares its place string with door 5, the only shared string of the file.

### njDataText.bin

Thirteen blocks for the Data option of the title screen and the event viewer (key `0x0900000A`, read by `src/main/dataMode.c` into `stateKeyTableRoot`).

| Block | Content | Records |
| --- | --- | --- |
| 0 | `TOP` records, the entries of the Data menu | 6 |
| 1 | `CHA` records, the chapters | 10 |
| 2 to 11 | `EVE` records, the scenes of chapters 1 to 10 | 23, 64, 13, 21, 23, 29, 44, 63, 61, 4 (345 in all) |
| 12 | Text table of 27 strings: "Data", "Execute", "Back", "Close", "Switch Chapter", "Switch Outfit", the scene list titles and the disc change messages | |

The code and the file disagree on one size. `stateKeyTableRoot` is declared with 3,653 bytes, but the loader writes the whole file of 20,119 bytes into it. Either the buffer is larger than its declaration or the load runs over the data that follows it. The menu reads block offsets through word 1 (the `TOP` records), word 3 (the `CHA` records), the words `2g + 1` for the `EVE` blocks and word 0x19 (25), which is the offset of block 12, the text table.

The diagram shows how the blocks of the file feed the screens of the Data menu.

```mermaid
flowchart TB
    TOP["block 0: TOP<br/>6 menu entries"] --> MC["Memory Code"]
    TOP --> CV["Character Viewer<br/>(MVtext.bin)"]
    MC --> CHA["block 1: CHA<br/>10 chapters"]
    CHA --> EVE["blocks 2 to 11: EVE<br/>345 scenes"]
    EVE --> PL["scene playback"]
    TX["block 12: text table<br/>27 labels"] -.-> TOP
    TX -.-> CHA
```

A `TOP` record (words 0 to 4): tag, name, help, text shown while the entry is locked, and the progress value that unlocks it. The six entries are Memory Code (1), Character Viewer (8), Episode I (0), Episode II (0), Pied Piper (332) and Bonus Data (393, help "Acquire bonus data by loading special sa...").

A `CHA` record (words 0 to 3): tag, chapter name ("Chapter 1"), the progress value that unlocks the chapter (0, 28, 110 and so on) and the help text. `groupPairKeyValueGet` reads words 1 and 3 as texts and `groupPairKeyAuxWordGet` word 2.

An `EVE` record (words 0 to 7): tag, event name, scene name, and five numbers. The event name is 0 when the scene continues the event of the record before, which is how `memoryCodeBuildEvents` counts events and scenes. The first records of chapter 1 are "Memory of Michtam" with the scene "Kevin's Memory" (numbers 1, 7000, 7000, 0, 7000), "Land Where Saint Sleeps" with "Testament" (0, 8000, 8000, 1, 8000) and "S-Line Division" with "Dogfight". The five numbers are, in order, the type of the scene (0 a text scene, 1 a real-time scene, 2 a pre-rendered movie), the start id (the scene where the replay starts, also the number of the scene's picture), the end id (the scene where the replay of this one scene ends), the progress value that unlocks the event (read on the last scene of the event) and the picture of the event (read on its first scene). Kevin's Memory is thus a real-time scene 7000 with no progress needed. The readers are described on [Database viewer](../game/database-viewer.md#scene-records).

### MVtext.bin

Four blocks for the model viewer of the Data menu (key `0x0900000B`, read by `src/main/modelViewer.c`). Blocks 0 to 2 are the three lists of `MVD` records, block 3 a text table of 17 strings whose first entries are "LIST", "DETAILS", "No.", "Characters", "Machines" and "Enemies". The three lists hold 86, 51 and 73 records, in the order of those titles.

| Word | Offset | Type | Meaning |
| --- | --- | --- | --- |
| 0 | +0x00 | tag | `MVD` and a zero byte |
| 1 | +0x04 | s32 | Running number over the three lists, 1 to 210 without gaps (the Machines list starts at 87, the Enemies list at 138) |
| 2 | +0x08 | s32 | Equal to word 1 in all 210 records |
| 3 | +0x0C | text | Model name ("Aizen Magus", "Abel", "Albedo Piazzolla") |
| 4 | +0x10 | text | Version name ("Normal", "Testament") |
| 5 | +0x14 | s32 | A number, 135, 57, 314 in the first records |
| 6 | +0x18 | u32 | A packed value such as 0x02010040 |
| 7, 8 | +0x1C | s32 | 0 in the first records |

`modelViewerRecordRead` copies the nine words of a record and keeps word 4 as `slotRowWord`. The record stride of 0x30 is visible in its address computation (`48 * recordIndex`).

## Picture packs

Four files of `mnu\` share a small layout that packs a few pictures or other pieces behind a table: `credit.bin`, `diskchg.bin`, `monitor.bin` and `us\icon.bin`. The parser `packs.py` checks all four.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| 0x00 | 4 | u32 | tableSize | Size of the table in bytes, four times the number of pieces |
| 0x04 + 4i | 4 | u32 | boundary | For `i` below the piece count: the end of piece `i`, which is also where piece `i + 1` starts before rounding. The last boundary sits right after the table |
| up to 0x40 | | | | Zero |
| 0x40 | | | data | The pieces. Offsets count from 0x40 |

Piece 0 starts at the data start. Every later piece starts at its boundary rounded up to a multiple of 64, and the bytes before it are zero. The file ends with zero padding to a multiple of 64. Both readers in the code overwrite word 0 with 0 after reading the size, so the table becomes a list of start offsets that begins with 0. `credit.bin` rounds the starts itself (`(start + 0x3F) & ~0x3F` in `src/ov01/logo.c`), and `diskchg.bin` adds the data address to every word (`src/main/game_movie.c`). The word after the table, the end of the last piece, is never read.

| File | Pieces | Contents |
| --- | --- | --- |
| `credit.bin` (72,064 bytes) | 4 | Four JPEG pictures of 512 × 448 (20,304, 20,396, 13,038 and 18,117 bytes), the bands of the credits that the start-up logo sequence scrolls in |
| `diskchg.bin` (234,176 bytes) | 8 | A JPEG of 512 × 448 (98,688 bytes), the background of the disc change screen, and seven sound blocks of 13,504 to 23,552 bytes that all begin with the bytes 80 00 00 24 03 12 04 01 |
| `monitor.bin` (9,728 bytes) | 2 | An XTX texture of 8,320 bytes and a second piece of 1,344 bytes that starts with zeros. The screen adjustment page of `src/main/screenMonitor.c` reads the file |
| `us\icon.bin` (13,056 bytes) | 2 | The memory card files: a 964-byte `icon.sys` record (magic `PS2D`) and an 11,942-byte icon whose first word is 0x00010000, the magic of the PS2 icon format |

The disc change screen and the credits are described on [Title and boot](../game/title-and-boot.md), the memory card icon on [Save data](../architecture/save-data.md).

```mermaid
flowchart LR
    T["table<br/>size, boundaries"] --> P0["piece 0<br/>at 0x40"]
    P0 --> Z1["zero fill<br/>to 64"]
    Z1 --> P1["piece 1"]
    P1 --> Z2["zero fill"]
    Z2 --> PN["last piece"]
    PN --> Z3["zero padding<br/>file end"]
```

## The HaKox minigame data

The minigame overlay reads its data from `mg1\`. `src/ov04/minigame_main.c` lists 107 resource paths: the text table, the picture, the world table and 52 pairs of `.pxy` and `.txy` files, so model kind `k` is resource `3 + 2k`. The sound list has 22 entries, `MINI_SYS.dap` and 21 voice files, with `MINI_kos.dat` listed twice for the two versions of KOS-MOS. The parser `mg1.py` reads every file of this section and checks 2,441 statements. The game itself is described on [HaKox](../game/minigames/hakox.md) and [HaKox engine](../game/minigames/hakox-engine.md).

### Message.Dat

`mg1\us\Message.Dat` (44,133 bytes) is the text table of the minigame. The path in the code is `mg1\xx\Message.Dat` and `xx` is replaced by the language code. `loadingScreenRun` splits the file into four arrays and a text area.

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| 0x0000 | 4,096 | s32[1024] | gTextOffsets | Offset of each string inside the text area |
| 0x1000 | 2,048 | s16[1024] | gTextAlignments | Alignment of the message |
| 0x1800 | 2,048 | s16[1024] | gTextDefaultX | Default x |
| 0x2000 | 2,048 | s16[1024] | gTextDefaultY | Default y |
| 0x2800 | 33,893 | char[] | gTextData | The strings |

The file is one file on the disc (the language directory holds only `us`), checked by `mg1.py`. The next diagram shows how the four arrays line up with the text area.

```mermaid
flowchart LR
    O["0x0000 offsets<br/>s32 x 1024"] --> TD["0x2800 text area"]
    A["0x1000 alignments<br/>s16 x 1024"]
    X["0x1800 default x<br/>s16 x 1024"]
    Y["0x2000 default y<br/>s16 x 1024"]
    N["entry n"] --> O
    N --> A
    N --> X
    N --> Y
```

933 of the 1,024 entries are used (0 to 0x3A4), the code reads entries up to 0x3A4, and every unused offset and position is 0. The offsets ascend, every offset points at the start of a string and the file ends with the terminator of string 933. The alignment is 0 for 750 entries, 1 for 182 and 2 for one. The default x is -1,024 (no default) for 740 entries, 496 for 183 and 10 for 10. The default y is -1,024 for 767 entries, 100 for 165 and 446 for one. No entry uses the value -2,048 that the code treats as centred, and no entry uses the alignment 3. The first string is "First, let's start with the basics.".

### World.Dat

`mg1\com\Stage\World.Dat` (1,656 bytes) is the table of the ten stage groups, read as resource 2 into `gWorldTable` (type `WorldTable`, `include/ov04/effect_record.h`).

| Offset | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| 0x000 | 4 | s32 | count | 10. The code keeps the number of shown groups in the upper half (`pairCount` at 0x02), which is 0 in the file |
| 0x004 | 12 | | | Zero |
| 0x010 | 20 | s16[10] | groupCounts | Stages per group, 10 in every group |
| 0x024 | 20 | char[10][2] | pairs | Two-letter group codes: TU, PZ, AT, TM, MZ, PN, QS, RC, ED, EX |
| 0x038 | 320 | char[10][0x20] | groupTexts | Group names, zero padded |
| 0x178 | 1,280 | char[10][0x80] | | Group descriptions, zero padded. The structure of the code ends before them |

The layout was checked on the one copy of the file. `effectPairFind` looks a two-byte code up in `pairs` and returns the group, and `copyEffectRecordPair` returns the code of a group, so the "effect pairs" of the code are these group codes. The names are "1. Beginner: Very Easy", "2. Medium: Puzzling", "3. Advanced: Primitive", "4. Expert: Messed Up", "5. Extreme: Neural Damage", "6. Master: Champion", "X: Mysteries: Hidden World 1", "Z: Give Up: Hidden World 2", "E: Builder: Edit" and "S. System Stage", and the first description reads "Learn the basics of this world.\nDo it in the beginning.".

### Stage.Dat

`mg1\com\Stage\Stage.Dat` (2,608 bytes) is a Japanese table with the same purpose and an older layout. No code reads it.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0x000 | 4 | s32 | 10 |
| 0x010 | 20 | s16[10] | Stages per group: 10, 4, 3, 5, 2, 1, 0, 1, 6, 1 |
| 0x024 | 12 | | Zero, no group codes |
| 0x030 | 320 | char[10][0x20] | Group names in EUC-JP |
| 0x230 | 2,048 | char[16][0x80] | Descriptions, 10 used and 6 empty |

The layout was checked on the one copy of the file. The groups are named by genre: チュートリアル (tutorial), パズル (puzzle), タイミング (timing), アクション (action), レース (race), 探索 (exploration), パニック (panic), 迷路 (maze), 電子ゲーム (electronic game) and エクステンド (extend). Eight codes of `World.Dat` are abbreviations of these genres: TU tutorial, PZ puzzle, AT action, TM timing, MZ maze, PN panic, RC race and EX extend. ED is the edit group, "E: Builder: Edit". The English table therefore kept the codes of the genre version, in another order, and replaced the names. QS, the code of "X: Mysteries", is the one code with no matching genre word. Exploration (探索) and electronic game (電子ゲーム) are the two genres left over, and the files do not say which of them QS stands for.

### Stage files

The 100 files `mg1\com\Stage\Stage_0000.BMP` to `Stage_0909.BMP` hold one board each. `boardLoadStageFile` (`src/ov04/board_play.c`) builds the name from the template `mg1\com\Stage\Stage_0000.BMP` by writing the stage number `N` into the characters 20 to 23 as `N / 100`, `N / 10 % 10`, a literal 0 and `N % 10`. Stage 23 is therefore `Stage_0203.BMP`, and the files exist for every group 0 to 9 and every stage 0 to 9.

| Offset | Size | Contents |
| --- | --- | --- |
| 0x0000 | 0x36 | Bitmap file header and info header |
| 0x0036 | 0x1B00 | Preview picture, 48 × 48, 24 bits per pixel, bottom-up |
| 0x1B36 | 0x17D0 | The board, `BoardImage` |

All statements of this part were checked on the 100 files. The headers are the same in all 100 files: signature "BM", file size 0x1B36 (so a picture viewer stops after the preview), pixel offset 0x36, info header size 40, width and height 48, one plane, 24 bits, no compression, image size 0x1B00 and zero in every other field.

97 files are 13,054 bytes long, 8 bytes short of a full board. Only `Stage_0106.BMP`, `Stage_0400.BMP` and `Stage_0509.BMP` have the full 13,062 bytes. The missing bytes are the end of the hint text, so the loader, which reads the file into `gSpareBoard` and moves 0x17D0 bytes from 0x1B36 to the front, takes the last 8 bytes from whatever the buffer held before. A full stage file is therefore 0x3306 bytes, the size that [HaKox engine](../game/minigames/hakox-engine.md#stage-files) gives for these three.

| Offset in the board | Size | Type | Name | Meaning |
| --- | --- | --- | --- | --- |
| 0x0000 | 5,776 | s16[2888] | cells | Cell values 0 to 24. Cell (group g, row r, column c) is `cells[r * 19 + g * 152 + c]` for 19 groups, 8 rows and 19 columns |
| 0x1690 | 60 | | liftCoords | Cell of each of the ten lifts |
| 0x16CC | 20 | s16[10] | liftTravel | Cells each lift travels, -1 for no lift |
| 0x16E0 | 20 | s16[10] | liftDirection | Direction of each lift |
| 0x16F4 | 4 | s16[2] | counterA, counterB | Two counters |
| 0x16F8 | 8 | | | Not used. 0 in all 100 files, and no function of the overlay reads or writes it |
| 0x1700 | 16 | | cameraFocus | Camera focus saved with the board |
| 0x1710 | 12 | f32[3] | cameraPitch, cameraYaw, cameraDistance | Camera angles and distance |
| 0x171C | 4 | | | Not used. 0 in all 100 files, and no function of the overlay reads or writes it |
| 0x1720 | 32 | char[32] | title | Stage title ("Basic Rules", "Gimmicks", "Zohar") |
| 0x1740 | 144 | char[144] | hint | Hint text ("Introducing the\nbasic game rules.") |

Over all 100 boards the cell values are 0 (280,186 cells), 1 (5,809), 24 (879) and smaller counts of 2 to 9 and 14 to 23. The values 10 to 13 never occur. 442 of the 1,000 lift places are in use. 11 boards keep the same camera (pitch -0.785, distance 30.0), the others each have their own. Every board has a title.

The preview is drawn by `boardSaveStageFile` from the cells: every non-empty cell becomes a 2 × 2 block at the byte offset `0x1A70 - r * 141 + g * 6 - c * 288` in the colour of its value from `gBoardCellKindTable` (`src/ov04/board_setup.c`). The parser repeats this drawing for every file. In 70 files the result equals the stored preview byte for byte. In the other 30 the lit pixels are the same but 4 to 56 pixels have another colour, and always in the same way: where the current table gives blue the file has yellow, where it gives yellow the file has magenta, and where it gives magenta the file has cyan. Those 30 previews were saved while the colour table assigned these colours to other cell values, and their boards were not saved again afterwards.

```mermaid
flowchart LR
    N["stage N = 10 g + s"] --> P["path chars 20 to 23<br/>N/100, N/10%10, 0, N%10"]
    P --> F["Stage_0g0s.BMP<br/>13,054 or 13,062 bytes"]
    F --> H["0x0000 BMP headers"]
    F --> V["0x0036 preview 48 x 48"]
    F --> B["0x1B36 BoardImage"]
    B -->|"boardLoadStageFile"| C["gBoardTable[dest]<br/>and cache N + 2"]
```

### Models, motions and voices

The other files of `mg1\com\` are formats of their own. Their lists matter here because the code and the disc disagree on them.

| Directory | On the disc | In the code | Difference |
| --- | --- | --- | --- |
| `ModelExt\` | 55 pairs of `.pxy` and `.txy` (110 files) | 52 pairs in `gResourcePaths` | `look`, `square` and `triangle` are on the disc but not listed |
| `Motion\` | 20 `.sme` files | 19 names under the key base `0x10010000` | `MGshion01.sme` is not named |
| `Sound\` | `MINI_SYS.dap` and 20 voice files | 22 entries, 21 different | none, `MINI_kos.dat` is listed twice |

Every voice file starts with the magic `ps2_DTPK` (see [Audio](../architecture/audio.md)).

## Which menu file is which

The menu directories mix tables, pictures, fonts and models, and several names do not say what the file holds. The table covers every file of `mnu\` and `mnu\us\` (the subdirectories `intm`, `pse`, `shop`, `syno` and `umn` have their own topics).

| File | Key or path | What it is | Described in |
| --- | --- | --- | --- |
| `mnu\us\njBtlText.bin` | `0x09000005` | Battle HUD words, text table | [njBtlText.bin](#njbtltextbin) |
| `mnu\us\njDBcommon.bin` | `0x09000006` | Database screen texts, text table | [njDBcommon.bin](#njdbcommonbin) |
| `mnu\us\DBC.bin` | `0x09000007` | Database entries by category | [DBC.bin and DBC2.bin](#dbcbin-and-dbc2bin) |
| `mnu\us\DBC2.bin` | `0x09000008` | Database entries by first letter | [DBC.bin and DBC2.bin](#dbcbin-and-dbc2bin) |
| `mnu\us\SegmentFileData.bin` | `0x09000009` | Segment Address doors and screen texts | [SegmentFileData.bin](#segmentfiledatabin) |
| `mnu\us\njDataText.bin` | `0x0900000A` | Data menu, chapters and scene lists | [njDataText.bin](#njdatatextbin) |
| `mnu\us\MVtext.bin` | `0x0900000B` | Model viewer lists | [MVtext.bin](#mvtextbin) |
| `mnu\us\icon.bin` | `mnu\xx\icon.bin` | Memory card icon.sys and icon | [Picture packs](#picture-packs) |
| `mnu\us\font0.bin`, `font1.bin` | font loader | The two fonts, 494,592 bytes each | [Text and fonts](../libraries/nj.md) |
| `mnu\us\menutext.txd`, `devchk.txd`, `discchg.txd`, `synopsis.txd` | `0x09000004` and paths | Text files of the menus | their pages |
| `mnu\us\wall.jpg`, `gameov1.jpg`, `syno.png`, `title1.png` | `0x0900000C` and paths | Pictures | their pages |
| `mnu\us\titleobj.xtx` | path | Title screen texture | [Title and boot](../game/title-and-boot.md) |
| `mnu\credit.bin` | path | Credit pictures | [Picture packs](#picture-packs) |
| `mnu\diskchg.bin` | path | Disc change picture and sounds | [Picture packs](#picture-packs) |
| `mnu\monitor.bin` | path | Screen adjustment texture | [Picture packs](#picture-packs) |
| `mnu\umn.bin` | `0x09010004` | Xc container with a `pxy` model and a `txy` texture | [Files and resources](../architecture/files-and-resources.md) |
| `mnu\skillbg.bin` | `0x09010003` | Xc container with a `pxy` model and a `txy` texture, by its name the background of the skill board | [Files and resources](../architecture/files-and-resources.md) |
| `mnu\umn.pxy`, `umn.txy` | `0x09010001`, `0x09010002` | Model and texture | the model pages |
| `mnu\ctrl.xtx` | `0x09010005` | Texture | the menu pages |
| `mnu\itemcap.xtx`, `segcap.xtx` | `0x09010006`, `0x09010007` | Textures. The Segment File screen loads them as the large door pictures and the small door icons | [Database and Segment File](../game/database-and-segment-file.md#data-on-the-disc) |
| `mnu\titlebg.png`, `obj288.xap` | paths | Title background and an `.xap` file | their pages |

Both Xc containers start with "Xc", the count 1 and two equal size words (0x8740 for `umn.bin`, 0xA900 for `skillbg.bin`), followed by the type names "pxy" and "txy".
