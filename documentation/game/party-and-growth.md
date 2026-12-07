# Party and growth

The party of Xenosaga Episode III is described by a few tables that live in the main executable and are read by both the main menu and the battle overlay. Three groups of units exist. The characters have the ids 1 to 10, the four E.S. (the mechas the characters ride) have the ids 13 to 16, and the enemies have ids from 18 up. The party is split into two **rosters**: roster 0 holds the characters who walk on the map and fight on foot, roster 1 holds the E.S. units. Each E.S. is bound to one or two pilots taken from roster 0, so the result screen of a fight in the E.S. pays the pilots and not the machine.

Every unit has a parameter block (hit points, ether points, level and the combat parameters) and a second record that holds its experience, its skill points, the flags of what it has learned and the use counts of its special moves. Battles pay experience, skill points, money and items. Levels raise the parameters along growth curves and unlock new entries. The skill board of the main menu turns skill points into new arts, ethers, special moves and passive skills. Items are kept in nine inventory categories (consumables, weapons, armour, accessories, the four kinds of E.S. parts and a table of small entries) and the money is a separate counter.

The code of this page is spread over several units. The equipment, inventory and skill board rules are in the main executable (`src/main/equipSkill.c`), together with the result screen shown after a battle (`src/main/battleResultScreen.c`) and the animated backdrop of that screen (`src/main/shardField.c`). The records they work on live in the main executable (`src/main/battle_shared.c`, `src/main/partyRoster.c`, `src/main/gameLoopRuntime.c`), and the functions that raise levels, learn entries and pay skill points belong to the battle overlay OV02 (`src/ov02/exp_record.c`). The menu that calls all of this is described in [the main menu](main-menu.md), the battle itself in [the battle pages](battle.md) and the save image that stores the records in [save data](../architecture/save-data.md).

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/main/equipSkill.c` | Equipment slots and the equip command, the item data getters, inventory counts, the rules that decide which consumable can be used on whom, the ether list and healing ethers of the menu, the skill board (node tables, availability of rows, learning a node), and the unit skills of the E.S. |
| `src/main/battleResultScreen.c` | The result screen shown after a battle. It pays out experience, skill points, items and money with counting animations and shows the level-up messages. It also holds the small driver that starts the screen |
| `src/main/shardField.c` | The animated backdrop that the result screen shares with the main menu, the save screen, the shop screen, the scene list and the Data mode: scrolling model copies, five spring values, a label of random text drawn into a texture page and four fading glass shards. The file also holds the routine that cuts a shard into three quads and the routine that writes one textured quad into the direct queue |
| `src/ov02/exp_record.c` | The experience records (`ExpRecord`) with their flag arrays, levels, growth, skill points and the effect of consumables. Read for this page |
| `src/main/gameLoopRuntime.c` | The inventory table and the money counter (`itemCountGet`, `itemCountSet`), the part of the save image written by `stateSave`, and the table that remaps resource keys when certain armour is owned. Read for this page |
| `src/main/partyRoster.c` | The two rosters, their cursors, the entry mask, the guests and the pilot links. Read for this page |
| `src/ov02/battle_drops.c` | The scene state that collects the rewards of a battle. Read for this page |

Headers read with them are `include/main/equipSkill.h`, `include/main/shardField.h`, `include/main/battle_stats.h`, `include/main/battle_shared.h`, `include/main/partyRoster.h`, `include/ov02/battle_data_records.h` and `include/ov02/exp_record.h`.

## The cast and its ids

All the code of this page works with a **unit id** that is also the index into the parameter and experience tables. Ids 1 to 17 name the player side. Ids from 18 up (`BATTLE_UNIT_COUNT`) are enemies and have no experience record.

The names can be read from the debug menu table of `src/main/gameScene.c` (`gDebugMenuEntries`) and from the sound name table of `src/ov02/battle_sound_slots.c`. The debug table is the `MDL` row of the debug stage menu. It holds the 14 ids below and a last entry "NO CHANGE" (id -1). `gameStartSelectedMap` empties both rosters, adds the chosen id first and then every other id from 1 to 10 and from 13 to 16, so the chosen unit leads the party of the test map.

| Id | Name in the debug table | Side |
| --- | --- | --- |
| 1 | SHION | character |
| 2 | JIN | character |
| 3 | MOMO | character |
| 4 | ZIGGY | character |
| 5 | KOSMOS | character |
| 6 | CHAOS | character |
| 7 | JR | character |
| 8 | MIYUKI | guest |
| 9 | CANNAN | guest |
| 10 | ALLEN | guest |
| 13 | ASHER | E.S. |
| 14 | ZEBULUN | E.S. |
| 15 | DINAN | E.S. |
| 16 | REUBEN | E.S. |

The ids 11 and 12 have no name, no mask bit and no starting equipment, and id 17 is treated as an E.S. by a few loops without a name of its own (the equipment code accepts the ids 13 to 17). The spelling "CANNAN" and "DINAN" is the one of the table. The characters Shion, Jin, MOMO, Ziggy, KOS-MOS, chaos and Jr. are the seven playable ones. Ids 8 to 10 (Miyuki, Canaan, Allen) are never selected by the roster cursor, because roster 0 only lets the cursor rest on ids below 8 (`BATTLE_ROSTER0_CURSOR_ENTRY_ID_LIMIT`). The battle data gives each of them a party unit record with its own parameters (for example 256 HP for Miyuki, 472 for Canaan and 1,356 for Allen) and exactly one tech attack whose use mask names only that unit (record 80 "Lightning Blast" for id 8, record 81 "Jackal" for id 9 and record 82 "Big Shot" for id 10), and no ether or special attack. The two guest fields of the roster table (`firstGuestEntryId`, `secondGuestEntryId`, set by the script native `ptSetGuest`) are a separate thing: they can hold any id, and the main menu only shows them in a caption box (`rectDrawCaptionPairBox` in `src/main/mainMenu.c`).

Each unit may use only the arts, ethers, special moves and passive skills whose record lists the unit. The lists are bit masks. `gCharacterMasks` in `src/ov02/battle_inventory.c` gives one bit per unit row: rows 1 to 10 use bits 0 to 9, rows 11 and 12 have no bit, rows 13 to 16 (the E.S.) use bits 12 to 15 and rows 17 and 18 have no bit. A record is usable by a unit when its `actionMask` shares a bit with that value. The same mask is tested for equipment (`EquipRecord.characterMask`, bit `character - 1`).

## Where the data lives

Four groups of objects describe the party.

| Object | Where | Size | Contents |
| --- | --- | --- | --- |
| `gBattleRosterTable` | `src/main/partyRoster.c` | 0x2B0 | The two rosters, the entry mask, the guests, the skill board unlock bits, and one 0x24 byte record per unit id that holds the learned skill board nodes and the weapon slots |
| `gBattleKeySlots` | `src/main/battle_shared.c` | 18 × 0xE8 | One `BattleStats` per unit id 1 to 17 (index id - 1): the persistent parameters and the worn equipment |
| `gExpRecords` | `src/main/battle_shared.c` | 18 × 0x58 | One `ExpRecord` per unit id: experience, skill points, learned flags, special move use counts |
| `gInventoryTable` and `gInventoryMoney` | `src/main/gameLoopRuntime.c` | 0x6C0 and 4 | Item counts of the nine categories, and the money |

All four are copied into the memory card image by `xglMcImagePack` and back by `xglMcImageUnpack` (`src/main/mcSaveImage.c`). The roster table is stored whole at image offset 0x1058, the `BattleStats` and `ExpRecord` arrays are the first two members of the battle block at 0x2298 (0x1050 and 0x630 bytes), and the inventory and money are the end of the `StateSaveImage` written by `stateSave` (image offset 0x1838, with the table at +0x338 and the money at +0x9F8). The layout of the image is the subject of [save data](../architecture/save-data.md).

### The roster table

`BattleRosterTable` (0x2B0 bytes, `include/main/partyRoster.h`) is cleared whole by `newGameStateReset`. Its members:

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `BattleRoster[2]` | `rosterPair` | Roster 0 and roster 1, 0x10 bytes each |
| +0x20 | `s32` | `entryMask` | One bit per id that has ever been added to a roster (bit id), tested by `testFlagBit` |
| +0x24 | `s8` | `firstGuestEntryId` | First guest id, set by the script native `ptSetGuest` |
| +0x25 | `s8` | `secondGuestEntryId` | Second guest id |
| +0x26 | `u8` | `currentRosterIndex` | The roster that is currently shown and controlled, 0 or 1 |
| +0x27 | `u8` | `unlockFlags` | Bit 0 is set or cleared by the script native `EnSeg` (`scriptRosterUnlockSet`, argument 1 by default) and adds entry 6 to the main list of the main menu. Bit 1 is set when the main menu is opened with its autoplay start option and keeps a gated entry of the main list open. Bits 0x04, 0x08 and 0x10 open the rows 1-2, 3-4 and 5-6 of the upper pages of the skill board |
| +0x28 | `BattleCharacterRecord[18]` | `characters` | One 0x24 byte record per unit id (index = id, so index 0 is unused) |

A `BattleRoster` is 0x10 bytes: `entryIdCount` at +0, `cursor` at +1 and `entryIds[0xE]` at +2. Roster 0 holds at most 7 ids and roster 1 at most 4 (`BATTLE_ROSTER0_ENTRY_ID_CAPACITY`, `BATTLE_ROSTER1_ENTRY_ID_CAPACITY`). An id below 0xD (`BATTLE_ROSTER1_FIRST_ENTRY_ID`) belongs to roster 0 and any other id to roster 1.

A `BattleCharacterRecord` is a union of two views of the same 0x20 bytes, followed by two halfwords:

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `u8[0x20]` | `recordSlotBits` | Characters: the learned nodes of the skill board, 4 pages of 8 rows and 4 bits per row, 16 bytes used |
| +0x00 | `u8` | `skillCount` | E.S.: number of installed unit skills (below 10) |
| +0x01 | `u8` | `skillCost` | E.S.: summed cost of those skills |
| +0x20 | `s16[2]` | `newGameDefaults` | Equipment slot 0 and 5 share element 0, slot 6 is element 1. New games write the starting weapon here |

`newGameStateReset` writes the starting values: the weapon item ids 1, 0xC, 0x1B, 0x25, 0x34, 0x41, 0x51, 0x61, 0x62 and 0x63 for the ids 1 to 10 (in table order, `characters[1]` to `characters[10]`) and for the E.S. 13 to 16 the pairs {0x6E, 0x6C}, {0x7E, 0x80}, {0x8E, 0x8F} and {0x9E, 0}. When the save abort flag is set it also gives one item 0x4D of inventory category 2.

### The parameter block

`BattleStats` (0xE8 bytes, `include/main/battle_stats.h`) is the record the battle uses for every unit. The player units keep their persistent copy in `gBattleKeySlots`. A fight copies it into the working pool entry of the unit (`unitSideInitEntry` calls `battleEntryCopy` for keys below 18). The fields that this page needs:

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `int` | `maxHp` | Hit point cap. Growth caps it at 9999 for ids below 13, at 99999 below 18 and at 999999 otherwise |
| +0x04 | `short` | `maxEp` | Ether point cap, at most 999 |
| +0x06 | `short` | `physAttack` | Physical attack, 0 to 999 |
| +0x08 | `short` | `physDefence` | Physical defence, 0 to 999 |
| +0x0A | `short` | `magAttack` | Ether attack, 0 to 999 |
| +0x0C | `short` | `magDefence` | Ether defence, 0 to 999 |
| +0x0E | `short` | `maxBreak` | Cap of the break gauge, 0 to 999 |
| +0x10 | `signed char` | `hitRate` | Hit rate, 0 to 99 |
| +0x11 | `signed char` | `evadeRate` | Evade rate, 0 to 99 |
| +0x12 | `signed char` | `rollBias` | Turn order value, 0 to 99 |
| +0x13 | `signed char` | `critRate` | Critical rate, 0 to 99 |
| +0x14 | `signed char` | `expLevel` | Level, at most 99 (`EXP_LEVEL_LIMIT`) |
| +0x2C | `u8[3]` | `extraEntries` | Passive pool entries of enemies |
| +0x2F | `u8[5]` | `entryNumbers` | Ethers a unit knows from the start |
| +0x34 | `u8` | `fallbackValue` | The special move a unit knows from the start |
| +0x38 | `int` | `hp` | Current hit points |
| +0x3C | `short` | `ep` | Current ether points |
| +0x3E | `short` | `lookupKey` | The unit id |
| +0x40 | `short[4]` | `weapons` | Weapon template ids. Slot 3 is always cleared |
| +0x50 | `short` | `armor` | Armour id |
| +0x52 | `short[3]` | `accessories` | Accessory ids |
| +0x58 | `short` | `frame` | E.S. frame |
| +0x5A | `short` | `generator` | E.S. generator |
| +0x5C | `short` | `cpu` | E.S. CPU |
| +0x5E | `short[10]` | `disks` | E.S. disks, which hold the unit skills |
| +0x82 | `short` | `skillPoints` | Points that `slotLevelGet` turns into a level for two special moves. Unrelated to the skill points paid after battle |
| +0x86 | `short` | `gaugePercent` | Gauge percent, raised by items up to 100 |

The first 0x38 bytes of a block are loaded from the battle data file (`batUnitRecordGet`, `UNIT_STATS_SIZE` 0x38). `battleEntryLoadBase` (`src/ov02/calc.c`) clears the block, copies those 0x38 bytes, writes the unit id into `lookupKey`, sets `hp` and `ep` to the caps and, when bit 0x20 of `motionFlags` is set, sets `modeNumber` to 1. `battleEntriesLoadFromRecords` does this for the keys 1 to 17, sets `ExpRecord.expToNext` to the word table value of the unit's level, copies the first eleven halfwords of the unit's form record into `ExpRecord.growth`, and then reads the equipment keys of each unit from a 0x14 byte record (three weapons, armour, three accessories, frame, generator and CPU), resolves the joint of each weapon from its template entry and sets `unk_8E` to 3.

The `entryNumbers` and `fallbackValue` fields feed `expRecordsInit`. It clears all 18 experience records, then for each unit id from 1 to 17 it sets the slot flag of each non-zero entry number (five entries) and adds the fallback value as an action key.

Both functions run inside `battleInit` (`src/ov02/scene_load.c`). In the game `battleInit` is called once by the full runtime reset `gameRuntimeFullReset` in `src/main/gameLoop.c`, at boot and after a reset, before the boot mode starts a new game or loads one. The two development paths of the overlay (`battleTestLoop` and the battle test `battleBenchInit` in `src/ov02/test.c`) call it too. A normal battle does not call it: the records then come from the previous battles or from the save image.

### The experience record

`ExpRecord` (0x58 bytes, `EXP_RECORD_SIZE`) is the growth side of a unit.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `int` | `exp` | Total experience |
| +0x04 | `int` | `expToNext` | Experience still missing for the next level. It counts down |
| +0x08 | `int` | `expPoints` | Skill points, kept between 0 and 99999 (`EXP_POINTS_MAX`) |
| +0x0C | `u16[11]` | `growth` | The part of each growth target that has been applied so far |
| +0x22 | `u8[11]` | `slotFlags` | One bit per ether, 88 bits (`EXP_ETHER_BITS`). Bit n - 1 is ether n |
| +0x2D | `u8[11]` | `itemFlags` | One bit per art, 88 bits |
| +0x38 | `u8[15]` | `flagBits` | One bit per passive skill, 120 bits (`EXP_SKILL_BITS`) |
| +0x48 | `short[4]` | `actionKeys` | The special moves the unit knows, 0 for a free entry |
| +0x50 | `u16[4]` | `actionCounts` | The use count of each special move, kept between 0 and 999 |

The records of the code use three names for the same four sets of learned things. The battle menu builds its four lists from them.

| Learned set | Record field | Test and set functions | Table of the entry | Battle menu list | Name in the counter dump |
| --- | --- | --- | --- | --- | --- |
| Arts | `itemFlags` | `techAttackIsLearned`, `techAttackLearn` | `battleArtsEntryGet` | Item menu (`vpadArtsMenuBuild`) | "Arts uses" |
| Ethers | `slotFlags` | `etherIsLearned`, `etherLearn` | `battleEtherEntryGet` | Ether menu | "Ether uses" |
| Special moves | `actionKeys` | `specialAttackIsLearned`, `specialAttackLearn` | `battleSpecialEntryGet` | Action menu (`vpadActionMenuBuild`) | "Special move uses" |
| Passive skills | `flagBits` | `skillIsLearned`, `skillLearn` | pool entries (`battleSkillEntryGet`) | none, read by `unitPoolBonusGet` | none |

The name column comes from the English header text of the counter dump in `src/ov02/battle_counters_dump.c`. In the source the arts are called "item flags" and the item menu of the battle lists them, so the word item in those names does not mean a consumable. The consumables are a separate table (`battleItemRecordGet`), described under [Items and ethers](#items-and-ethers).

`techAttackLearn`, `specialAttackLearn` and `etherLearn` differ in one rule. The first two set the flag only when the unit's mask bit is shared with the entry's `actionMask`, so a unit cannot learn an art or special move that is not listed for it. `etherLearn` only checks the range 1 to 88. The passive flag setter checks the range 1 to 120 and nothing else.

`specialAttackLearn` stores the move in the first free one of the four action keys and returns 1 when it is already known. Four keys limit the unit to four special moves. `specialAttackUseCountIncrement` adds one use to the key of a move the unit performs (called from `src/ov02/battle_action_state.c` and `src/ov02/robo_param.c` when an action is carried out) and keeps the count between 0 and 999.

The level of a move comes from its use count (`levelFromTally` in `src/ov02/exp_record.c`). The thresholds are 6, 15, 27, 42 and so on, each step 3 larger than the one before (9, 12, 15, ...). Fewer than 6 uses give level 1, 6 to 14 uses give level 2, 15 to 26 give level 3. The level is clamped between 1 and 25 (`BATTLE_LEVEL_MAX`). `specialAttackLevelGet` applies this to a move of a unit. `slotLevelGet` applies it to the `skillPoints` field of the parameter block and is used for the two moves 0x11 and 0x15 in the action menu.

```mermaid
classDiagram
    class BattleRosterTable {
        0x2B0 bytes
        rosterPair[2]
        entryMask
        guests, currentRosterIndex
        unlockFlags
        characters[18]
    }
    class BattleRoster {
        entryIdCount
        cursor
        entryIds[14]
    }
    class BattleCharacterRecord {
        recordSlotBits[0x20]
        or skillCount and skillCost
        newGameDefaults[2]
    }
    class BattleStats {
        gBattleKeySlots[id - 1], 0xE8 bytes
        maxHp, maxEp, six parameters
        expLevel, hp, ep
        armor, accessories[3]
        frame, generator, cpu, disks[10]
    }
    class ExpRecord {
        gExpRecords[id - 1], 0x58 bytes
        exp, expToNext, expPoints
        growth[11]
        slotFlags, itemFlags, flagBits
        actionKeys[4], actionCounts[4]
    }
    class Inventory {
        gInventoryTable 9 x 0xC0 counts
        gInventoryMoney
    }
    BattleRosterTable --> BattleRoster : rosterPair
    BattleRosterTable --> BattleCharacterRecord : characters by id
    BattleRoster ..> BattleStats : entry id is the key
    BattleRoster ..> ExpRecord : entry id is the key
    BattleCharacterRecord ..> BattleStats : equipment slots 0, 5 and 6 live here
```

## The party and the reserve

### The two rosters

The party the player controls is the content of the two rosters. Roster 0 holds the characters, in the order in which they stand in battle, and roster 1 holds the E.S. units. The first three entries of a roster are special. The cursor and the swap rules look only at the first three places, and the awards after a battle pay the full share only to the first three entries of the list (see [The result screen](#the-result-screen)). Entries from the fourth place on form the **reserve**. They still receive 80 percent of the experience and skill points (`BATTLE_AWARD_REDUCED_PERCENT` 0x50, divided by 100).

| Function | What it does |
| --- | --- |
| `battleRosterEntryIdAdd` | Adds an id to its roster when the roster does not hold it and has room. Sets bit id in the entry mask |
| `battleRosterEntryIdRemove` | Removes an id. Later entries move down by one and a cursor on the removed entry goes back to 0 |
| `battleRosterEntrySwap` | Swaps two entries of a roster. When both indices are below 3 a cursor on one of them follows the swap |
| `battleUpdateEntryKinds` | Takes three ids, adds the missing ones and swaps each into place 0, 1 and 2 of its roster, which makes them the three fighting units |
| `battleRosterCursorSet` | Moves the cursor to an index below 3. For roster 0 the id at that index must be below 8, so a guest is never selected |
| `battleCurrentRosterCursorAdvance` | Moves the cursor of the current roster to the next accepted entry, wrapping over the first three entries |
| `battleRosterPairReset` | Empties both rosters |
| `battleRosterHeaderPairSet` | Stores the two guest ids. A lone second guest moves to the first place |
| `battleCurrentRosterIndexSet` | Selects roster 0 or 1 as the current one |

Scripts drive these functions through the `pt` natives of the table `gPartyNativeMethods` in `src/main/partyNatives.c`.

| Native | Effect |
| --- | --- |
| `ptIn` | Adds every argument to its roster |
| `ptInTo` | Adds the first argument, then bubbles it up until it sits at the index given as the second argument |
| `ptOut` | Removes every argument, or empties both rosters when it has no arguments |
| `ptSetAtk` | Three ids that become the first three entries (`battleUpdateEntryKinds`). All non-zero arguments must be on the same side |
| `ptSetLeader` | Puts the cursor of the roster of the given id on that id. An id at index 3 or later is first swapped to index 0 |
| `ptGetLeader` | Asks for the id under the cursor of the current roster, or of the roster given by the argument |
| `ptChangeMode` | Selects roster 1 when the argument is above 0 and roster 0 otherwise. Without an argument it toggles |
| `ptGetMode` | Tells whether the current roster is roster 1 |
| `ptGetNum` | Asks for the entry count of the current roster or of the roster given by the argument |
| `ptGetMember` | Returns the id at an index of the current roster or of the roster given as second argument, 0 past the end |
| `ptSaveUMNParty` | Copies the two rosters into the play state header (`SaveGameHeader.roster`) |
| `ptSetGuest` | Stores the two guests |
| `ptInit` | Flushes a paged table |
| `ptIn_Load`, `ptInTo_Load`, `ptOut_Load`, `ptSetAtk_Load`, `ptSetLeader_Load`, `ptChangeMode_Load` | The same natives followed by a frame update, for use while a load is in progress |

The natives themselves are listed in [the native functions page](../scripting/natives.md). Three further natives of the same table open parts of the game that touch the party: `EnSeg` writes bit 0 of the unlock flags, `OpenMenu` opens the main menu with the current roster, and `OpenShop` starts the shop screen.

### Pilots and the E.S.

An E.S. is controlled by two characters taken from roster 0. The link is a fixed table in `battleRosterLinkedEntryIdGet`.

| E.S. id | Name in the debug table | First pilot | Second pilot |
| --- | --- | --- | --- |
| 13 | ASHER | 7 (Jr.) | 6 (chaos) |
| 14 | ZEBULUN | 3 (MOMO) | 4 (Ziggy) |
| 15 | DINAN | 5 (KOS-MOS) | 1 (Shion) |
| 16 | REUBEN | 2 (Jin) | none |

The function returns the first or second linked id, counting only the ids that are really present in roster 0. If the second pilot is missing the entry stays 0, and if the first is missing the second moves up. The result screen uses this function to decide who receives the experience of an E.S. fight.

Roster 1 has its own cursor, its own entries and a capacity of 4. The consumable test described under [Who can use what](#who-can-use-what) looks at the entry counts of both rosters.

```mermaid
flowchart LR
    subgraph R0["Roster 0 (at most 7)"]
        A["Entries 0 to 2<br/>fight on foot"]
        B["Entries 3 to 6<br/>reserve"]
    end
    subgraph R1["Roster 1 (at most 4)"]
        C["E.S. ids 13 to 16"]
    end
    G["Ids 8, 9, 10<br/>(Miyuki, Canaan, Allen)"]
    A -->|"pilots, first and second"| C
    B -->|"pilots, first and second"| C
    G -.->|"may stand in roster 0,<br/>never under the cursor"| A
```

## Equipment

A unit wears items in numbered **equipment slots**. `equipSlotGet(character, slot)` returns the address of the item id stored in a slot. The slots are the same for all units, but characters use some of them and E.S. units use others.

| Slot | Inventory category | Stored in | Used by |
| --- | --- | --- | --- |
| 0 | 1 (weapons) | `gBattleRosterTable.characters[id].newGameDefaults[0]` | Characters |
| 1 | 2 (armour) | `BattleStats.armor` | Characters |
| 2, 3, 4 | 3 (accessories) | `BattleStats.accessories[slot - 2]` | Characters |
| 5 | 1 (weapons) | `newGameDefaults[0]`, the same halfword as slot 0 | E.S. |
| 6 | 1 (weapons) | `newGameDefaults[1]` | E.S. |
| 7 | 4 (frames) | `BattleStats.frame` | E.S. |
| 8 | 5 (generators) | `BattleStats.generator` | E.S. |
| 9 | 6 (CPUs) | `BattleStats.cpu` | E.S. |
| 10 to 19 | 7 (disks) | `BattleStats.disks[slot - 10]` | E.S. unit skills |

The category of a slot is `slotKindResolve`, which reads `gPagedEntryKindTable` ({1, 2, 3, 3, 3, 1, 1, 4, 5, 6, 7} for the slots 0 to 10) and returns 7 for every slot from 0xB up. The slots 0 to 9 are the **equipment** slots and the slots 10 to 19 are the **unit skill** slots of an E.S. (see [Unit skills of the E.S.](#unit-skills-of-the-es)).

The item records come from the battle data file through `itemDataGet(category, itemId)`. The record type depends on the category.

| Category | Holds | Record getter | Notes |
| --- | --- | --- | --- |
| 0 | Consumables | `battleItemRecordGet` | `CombatCommand` records, price at +0x20 |
| 1 | Weapons | `battleWeaponEntryGet` | `EquipRecord`. Ids from 0x6C up are E.S. weapons |
| 2 | Armour | `battleArmorEntryGet` | `EquipRecord` with stat deltas |
| 3 | Accessories | `battleAccessoryEntryGet` | `EquipRecord` with four pool entry numbers |
| 4 | E.S. frames | `battleEsFrameEntryGet` | `EquipRecord` whose +0x10 is max HP |
| 5 | E.S. generators | `battleEsGeneratorEntryGet` | `EquipRecord` whose +0x10 is the maximum EN of the E.S. (kept in the `maxEp` field) |
| 6 | E.S. CPUs | `battleEsCpuEntryGet` | `EquipRecord` whose `capacity` bounds the sum of the skill costs |
| 7 | E.S. disks (skills) | `battleEsDiskEntryGet` | `EquipRecord` whose `cost` is the cost of the skill |
| 8 | Key items (the "small entries" of the code) | `battleKeyItemTextGet` (text only) | The 59 key items: the EK Devices, the Decoders, reports and update files and Allen's Swimsuit, which is item 0x31, the one `itemHeldOrWornTest` tests (see [Game tables](../formats/game-tables.md)) |

The item price is read by `itemPriceGet` (category 0 at +0x20 of the command record, categories 1 to 7 at +0x08 of the equipment record, both unaligned words). The name and description come from `itemTextGet(category, itemId, textKind)` with text kind 0 for the name and 1 for the description.

### Which item goes where

`itemEquipSlotGet(category, itemId)` answers which slot an item of a category fits, with the table `gItemCategoryEquipSlots` ({-1, 0, 1, 2, 7, 8, 9, 10, 11, -1} for the categories 0 to 9). Two cases need more than the table.

- A weapon (slot 0) with an id from 0x6C up belongs to an E.S. The equipment descriptor of the item decides the slot: flags 0 means slot 6, flags 1 means slot 5.
- An accessory (slot 2) is placed by the `equipType` of its record: type 2 goes to slot 3, type 1 to slot 4, type 4 stays in slot 2, any other type fits nowhere (-1). `gEquipSlotKindTypes` holds the same three values ({4, 2, 1}) for the slots 2, 3 and 4.

`itemCharacterCanEquip(character, category, itemId)` tests bit `character - 1` of the `characterMask` of the record, so a record names the units that may wear it.

The **equipment descriptor** (`EquipDescriptor`, 2 bytes, table `gEquipDescriptors`) adds two facts to an item id. The table has 176 entries and `equipDescriptorGet` returns entry 0 for ids from 0xAE up. Fifty entries name a **paired item**. Bit 0 of the flags is passed to the battle code when the item is put on or taken off. Bit 1 marks an item that slot 0 does not offer. Slot 5 offers only descriptors with flags 1 and slot 6 only descriptors with flags 0.

### Putting an item on

`equipSlotCommand(character, slot, itemId)` is the command behind the equip menu. It returns 1 when the slot changed.

1. Slot kind 7 (disks) is handed to `unitSkillToggle`.
2. A non-zero item must be in the inventory (count above 0 in its category), otherwise the command returns 0.
3. Slot 6 refuses the change when the item in slot 5 has a paired item, because the pair occupies both slots.
4. Slot 5 with an item that has a paired item first empties slot 6.
5. `equipSlotItemSet` stores the item and returns the old one.
6. When the item did not change the command returns 0. Otherwise it takes one of the new item from the inventory and returns one of the old item to it.

`equipSlotItemSet` tells the battle code about the change through `battleEntryEquip(character, kind + 1, itemId, argument)`, with these kinds: weapon 2, armour 3, accessory 4 (argument is the accessory index), frame 5, generator 6, CPU 7 and disk 8. Weapons (category 1) also handle pairs. The old item and its paired item are taken off first. The new item is put on with the descriptor flag. A paired item is passed to the battle code as the weapon of the second socket while the table entry of slot 6 stays 0, which is why slot 6 refuses changes as long as the item in slot 5 has a pair. A pair that names the item itself just empties the second socket.

`battleEntryEquip` stores the id into the matching field of the unit's `BattleStats` (`src/ov02/battle_unit_slots.c`). The weapon case calls `battleEntryWeaponEquip` instead.

```mermaid
flowchart TD
    A["equipSlotCommand<br/>character, slot, itemId"] --> B{"slot kind 7?"}
    B -->|yes| C["unitSkillToggle"]
    B -->|no| D{"item in inventory?<br/>(or itemId 0)"}
    D -->|no| Z["return 0"]
    D -->|yes| E{"slot 6 and slot 5<br/>item has a pair?"}
    E -->|yes| Z
    E -->|no| F{"slot 5 and new item<br/>has a pair?"}
    F -->|yes| G["empty slot 6 first"]
    F -->|no| H["equipSlotItemSet"]
    G --> H
    H --> I{"same item?"}
    I -->|yes| Z
    I -->|no| J["inventory: new item -1<br/>old item +1"]
    J --> K["return 1"]
```

### The equip menu list

`equipCandidatesCollect(character, itemIds, slot)` lists every item id from 1 to 0xBF of the slot's category that the character may wear. Slot 0 skips descriptors with flags bit 1, slot 5 keeps only descriptors with flags 1, slot 6 only flags 0, and the accessory slots 2 to 4 keep only their equipment type.

`equipMenuTableFill` turns the list into the table of the menu. Slots 1 to 4 and slot 9 begin with a blank row that takes the item off. An item whose inventory count is 0 is listed only when somebody in the party wears it (`equipItemWearerCount` counts the wearers over both rosters) and is then shown dimmed. The fill function also dims an item the character cannot wear, but the candidate list holds only items that pass `itemCharacterCanEquip`, so that test never dims anything. For the disks (slot kind 7) the rules are the same with the unit skills: an installed skill is listed, and a skill with no count left is listed dimmed only when some E.S. of roster 1 has it installed (`unitSkillAnyHas`). The cursor starts on the item that is worn now. For slot 6 with a paired item in slot 5 every row is dimmed.

While the cursor of the equip page rests on an item, the page shows what the change would do. It copies the unit's `BattleStats` aside, puts the highlighted item on with `equipSlotItemSet` (or `unitSkillInstallUnchecked` for a disk), draws the stat table against the saved copy, and puts the old item back together with the old HP and EP. Nothing is stored when the player moves on.

`equipItemIsWorn` and `equipItemWornByParty` answer who wears an item, for the slot kind given. They scan the ten equipment slots, or the skill slots for kind 7.

`itemHeldOrWornTest` (`src/main/gameLoopRuntime.c`) uses worn items for a different purpose. For the kinds 1 to 9 it passes when armour 0x40 + kind is in the inventory or is worn by the unit of that number. Kind 10 passes when item 0x31 of category 8 is in the inventory. `resourceKeyReplace` uses the result to replace resource keys with another key (the table `gResourceKeyReplacements` holds {key, replacement, kind} triples), so owning these items changes which files some scenes load. The model and effect side of this is in [the effect pages](../libraries/sef.md).

## Unit skills of the E.S.

The ten disk slots of an E.S. (slots 10 to 19) hold **unit skills**, which are items of category 7. The CPU in slot 9 limits them. Its `EquipRecord.capacity` must cover the summed cost of all installed skills (`EquipRecord.cost` of each).

| Function | Effect |
| --- | --- |
| `unitSkillInstall` | Installs a skill into the first empty disk slot when the E.S. has fewer than 10 skills, does not have it yet, has a CPU with enough capacity and the skill exists. Adds one to `skillCount` and the cost to `skillCost` |
| `unitSkillInstallUnchecked` | The same without the capacity test. The equip page uses it to try a disk on while it previews the stat change, then removes it again |
| `unitSkillRemove` | Removes a skill from its slot and takes it off the count and the cost |
| `unitSkillToggle` | Removes an installed skill and gives it back to the inventory, or installs one from the inventory when there is one and room |
| `unitSkillsClear` | Returns every installed skill to the inventory and clears count and cost. Returns whether any was installed |
| `unitSkillHas` | Tells whether a skill is installed. Only the first `skillCount` non-empty disk slots are scanned |
| `unitSkillAnyHas` | Tells whether any member of roster 1 has the skill |
| `recordActiveSlotCount` | Counts the disk slots that hold a value, which the menu prints |

The install, remove, clear and test functions refuse a character id below 0xD (13), because characters have no disks. `unitSkillToggle` refuses through them, `unitSkillAnyHas` takes no unit at all, and `recordActiveSlotCount` does not check the id. `unitSkillsClear` and `unitSkillRemove` clear a slot through `battleEntryEquip(character, 8, 0, slot)`, the same call that installs a disk with a non-zero item.

## Items and ethers

### The inventory

The inventory is a flat table of signed bytes, `gInventoryTable`, with 9 categories of 0xC0 counts each (`INVENTORY_CATEGORY_CAPACITY`, 0x6C0 bytes in all). An item id from 1 to 0xBF indexes into its category. Counts stay between 0 and 99. Category number 10 (`INVENTORY_KIND_MONEY`) is not a table at all and addresses the money counter.

| Function | Effect |
| --- | --- |
| `itemCountGet(category, id)` | Returns the count, or the money when the category is 10 |
| `itemCountSet(category, id, count)` | Clamps the count to 0 to 99 (money to 0 to 99,999,999 or `INVENTORY_MONEY_MAX`). When the stored count of a category 1 to 7 item rises, it records the item in the ring of recent entries (`xglMcAgedEntriesPush`) |
| `inventoryCountAdd(category, id, delta)` | Adds a delta and clamps to 0 to 99, then stores the result directly in the table |
| `inventoryHeldItemsCollect(ids, category)` | Lists the ids 1 to 0xBF of a category whose count is above 0 |
| `inventoryMoneyAdd(amount)` | Adds an amount to the money and clamps to 0 to 99,999,999 |

The ring of recent entries holds 50 slots (`XGL_MC_AGED_ENTRY_COUNT`) of a category and an item id. It lets the menu mark items that were gained lately. The ring is stored in the save image, see [save data](../architecture/save-data.md).

`clearSaveTables` empties the inventory table and the money together with the flag tables when a new game starts.

### Who can use what

The consumables of category 0 are `CombatCommand` records. The main menu uses their flags to decide whether an item can be used on the character under the cursor.

| Field | Bit | Meaning |
| --- | --- | --- |
| `readyFlags` | 0x01 | Usable in the menu (items without it are always dimmed) |
| `readyFlags` | 0x04 | Not usable (dims the entry) |
| `readyFlags` | 0x08 | Usable when roster 0 has members |
| `readyFlags` | 0x10 | Usable when roster 1 has members. For a whole-party item it also selects roster 1 as the group that receives the effect |
| `readyFlags` | 0x20 | Cannot be sold (`ITEM_NOT_SELLABLE`) |
| `flags` | 0x08 | Targets the whole party (`ITEM_TARGETS_PARTY`) |
| `classFlags` | 0x01 | Restores HP |
| `classFlags` | 0x02 | Restores EP |
| `classFlags` | 0x10 | Raises parameters, named by `actionMask` |
| `classFlags` | 0x20 | Raises skill points |
| `classFlags` | 0x80 | Always usable |

An item with `classFlags` bit 0x10 raises the parameters whose bits are set in `actionMask`.

| `actionMask` bit | Parameter | Item stops working at |
| --- | --- | --- |
| 0x0010 | Physical attack | 999 |
| 0x0020 | Physical defence | 999 |
| 0x0040 | Hit rate | 99 |
| 0x0080 | Evade rate | 99 |
| 0x0100 | Ether attack | 999 |
| 0x0200 | Ether defence | 999 |
| 0x0400 | Turn order bias | 99 |
| 0x0800 | Critical rate | 99 |
| 0x1000 | Maximum HP | 9999 |
| 0x2000 | Maximum EP | 999 |
| 0x4000 | Gauge | 100 |

`itemCharacterUse(character, itemId)` decides whether the item may be used and uses it. It marks the item usable when one of these holds.

- The item restores HP and the unit's HP is not at its maximum.
- The item restores EP and the unit's EP is not at its maximum.
- The item gives skill points and the unit has fewer than 99,999.
- The item raises parameters and at least one named parameter is below the limit of the table above.
- The always usable bit is set.

If an item is usable the function runs `unitUseItemOnTargets`, which applies the effect with the same code as a battle (`battleSlotApply`), then lowers the count by one. It returns whether the item was used and the menu plays the confirm or the refuse sound accordingly. Items that target the whole party go through `itemPartyUse`. It tests the members of the roster picked by readyFlags bit 0x10 (roster 1 if set) and counts the item as usable when any member is below max HP or max EP for the bits the item has. It then applies the item once through the first member of the roster.

The item menu has one special case. The consumables 0x39, 0x3A and 0x3B are not used on a character. When one is chosen and the matching unlock flag is not set yet, the menu removes the item and sets bit 0x04, 0x08 or 0x10 of `unlockFlags`. Each of them opens two more rows on the upper pages of the skill board.

### Ethers in the menu

`characterSlotValuesCollect` lists which of the ether numbers 1 to 7 (`gCharacterSlotValues`) the unit knows (`etherIsLearned`). The menu page builds its list from them, and dims a row when the caster's EP is below the `baseCost` of the ether record. The ether names come from category 8 of the text getter.

`etherHealUse(casterId, character, slotId)` uses a healing ether outside battle. When the ether targets the party (`ITEM_TARGETS_PARTY`) it is usable if any roster 0 member is below max HP, otherwise when the chosen character is. If it is usable the function calls `unitUseEtherOnTargets`, which takes the EP cost from the caster (`entryCostGet`) and applies the effect to the character or to every entry of the current roster.

```mermaid
flowchart TD
    A["Choose an item"] --> B{"id 0x39, 0x3A or 0x3B<br/>and flag not set?"}
    B -->|yes| C["count -1<br/>set unlock bit 0x04, 0x08 or 0x10"]
    B -->|no| D{"flags bit 0x08<br/>targets the party?"}
    D -->|yes| E["pick whole roster<br/>itemPartyUse"]
    D -->|no| F["pick a character<br/>itemCharacterUse"]
    E --> G{"any member below max<br/>for HP or EP bits?"}
    F --> H{"classFlags test<br/>HP, EP, SP, parameters<br/>or always usable"}
    G -->|no| R["refuse sound"]
    H -->|no| R
    G -->|yes| U["unitUseItemOnTargets<br/>count -1"]
    H -->|yes| U
```

## Money

The money is a single counter, `gInventoryMoney`, reached as category 10 of the inventory functions. It is saved with the inventory (`StateSaveImage.money` at +0x9F8) and capped at 99,999,999. `inventoryMoneyAdd` (`src/main/mcSaveImage.c`) is the usual way to change it. It reads the money, adds the amount, clamps the sum to 0 to 99,999,999 and stores it with `itemCountSet(10, 0, ...)`. The shop screen calls it with minus the price times the count when the player buys, and with half the price (`price >> 1`) times the count when the player sells. The result screen calls it with the amount it takes from the money of the battle, and the main menu, the shop and the result screen call it with 0 to clamp the stored value on entry. Two other writers go through `itemCountSet` directly: the money row of a debug menu (`src/main/debugMenus.c`), and a script native of `src/main/sbRuntimeNatives.c` that adds a value to any inventory category and so also to category 10. The shop screen is described in [the shop page](shop.md).

## Levels and growth

### Gaining experience

`expAdd(key, gain)` (`src/ov02/exp_record.c`) adds experience to the unit with that id and returns the number of levels gained.

1. A unit already at level 99 (`EXP_LEVEL_LIMIT`) gains nothing and the function returns 0.
2. `ExpRecord.exp` grows by the gain and `expToNext` shrinks by it.
3. While `expToNext` is 0 or less, the level goes up by one, the experience needed for the new level is added to `expToNext` (`PackedExpWord.expForLevel`, read from the word table with `battleExpNeededGet(level)`) and `growthApply` raises the parameters.
4. The number of loop passes is returned.

When the records are set up at the full runtime reset, `battleEntriesLoadFromRecords` sets `expToNext` to the table value of the unit's level, so a fresh unit needs the whole value of its level before it rises (see [The parameter block](#the-parameter-block) for when that runs).

### The growth curves

Each unit has eleven growth values, in this order: physical attack, physical defence, ether attack, ether defence, hit rate, evade rate, turn order bias, critical rate, maximum break, maximum HP and maximum EP (`GrowthStat` in `src/ov02/exp_record.c`). The unit's form record (`battleGrowthEntryGet`, type `PartyGrowthEntry`) holds the totals at level 100 as eleven halfwords at +0x16 (`growth.target`). `ExpRecord.growth` keeps the part that has been applied. For every stat `growthApply` computes

`newGrowth = (100 * (target - applied) / (100 - level) + 25) / 50 + applied`

with `level` the unit's new level, and adds the difference to the parameter in the block. The result is clamped. The 0 to 999 range applies to the four combat parameters, maximum break and maximum EP. The percent values stop at 99. Maximum HP stops at 9999 for ids below 13, at 99999 for ids below 18 and at 999999 for every other unit (enemies).

The same clamps apply when an item raises a parameter (`battleSlotApply` in the same file), where the rate values (turn order bias and critical rate) are held between 1 and 99 and the others between 0 and their cap.

### Level learning

A level also teaches. The result code calls `groupEntryApply(unitId, level)` for every level gained. The function takes the group record for that level (`battleLevelLearnEntryGet`, type `LearnGroup`) and looks at the entry of the unit (index `unitId - 1`, for unit ids 1 to 12). An entry is a pair of bytes, a kind and an id, and the kind decides which setter learns it.

| Kind | Learns | Setter |
| --- | --- | --- |
| 1 | An ether | `etherLearn` |
| 2 | An art | `techAttackLearn` |
| 3 | A special move | `specialAttackLearn` |
| 4 | A passive skill | `skillLearn` |

An entry of another kind makes the function return 0. The group table is declared with 10 entries per level in `LearnGroup` while the function accepts the unit ids 1 to 12, so the declaration is shorter than the use.

```mermaid
sequenceDiagram
    participant R as Result code
    participant E as expAdd
    participant G as growthApply
    participant L as groupEntryApply
    R->>E: unit id, gained experience
    E->>E: exp += gain, expToNext -= gain
    loop while expToNext is 0 or less
        E->>E: level += 1
        E->>E: expToNext += expForLevel(level)
        E->>G: unit id
        G->>G: eleven growth stats, clamp
    end
    E-->>R: levels gained
    loop each new level
        R->>L: unit id, level
        L->>L: set flag or action key by kind
    end
```

## The skill board

The **skill board** is where skill points become new abilities. Each of the seven characters has a board of four **pages** (numbered 0 to 3). A page has 8 **rows** and each row has up to 4 **nodes** (columns 0 to 3). A node is one ability. The menu part (the cursor, the node list on the right, the yes and no prompt) belongs to [the main menu](main-menu.md). This section describes the data and the rules of `src/main/equipSkill.c`.

### Node tables

A node is a halfword. The high byte is the **type** and the low byte is the **value**.

| Type | Learning does | Value is | Text and icon |
| --- | --- | --- | --- |
| 0 | Sets a passive skill flag (`skillLearn`). See the note on stat nodes below | Passive pool entry number, 1 to 120 | `battlePoolEntryTextGet`, icon cell 14 |
| 1 | Learns an ether (`etherLearn`) | Ether number | `battleEtherEntryTextGet`, icon cell 13 |
| 2 | Learns an art (`techAttackLearn`) | Art number | `battleArtsEntryTextGet`, icon cell 12 |
| 3 | Learns a special move (`specialAttackLearn`) | Special move number | `battleSpecialEntryTextGet`, icon cell 15 |

No node of the current tables has type 3, but the learning code handles it. The values that the tables really use are narrower than the ranges the setters accept. The type 0 nodes use only the values 0x4F to 0x54 and 0x59 to 0x66. The type 1 nodes use ether numbers from 1 to 0x51 (74 different ones over the seven boards), and the type 2 nodes art numbers from 1 to 0x58 (66 different ones). The icon cells are the ones drawn by `skillBoardNodeListDraw` (`src/main/menuStatusWindows.c`) and match the kinds of the level learning table (ethers 13, arts 12, special moves 15, passive skills 14).

Two tables hold the nodes.

| Table | Indexed by | Contents |
| --- | --- | --- |
| `gSkillBoardNodes[7][2][8][4]` | character - 1, page 0 or 1, row, column | The nodes of pages 0 and 1. Row 0 of page 1 is empty because it shares row 0 of page 0 |
| `gSkillBoardUpperNodes[7][2][6]` | character - 1, page - 2, row - 1 | The nodes of pages 2 and 3, rows 1 to 6, four nodes and four costs per row (`SkillBoardUpperRow`) |

The numbers per character are the same for all seven: 54 nodes on pages 0 and 1 (64 cells, 10 empty: the empty row 0 of page 1 and the unused columns 1 to 3 of the two last rows) and 48 on pages 2 and 3, so 102 nodes each.

| Character | Passive | Ethers | Arts |
| --- | --- | --- | --- |
| 1 (Shion) | 42 | 52 | 8 |
| 2 (Jin) | 47 | 45 | 10 |
| 3 (MOMO) | 42 | 53 | 7 |
| 4 (Ziggy) | 45 | 46 | 11 |
| 5 (KOS-MOS) | 40 | 49 | 13 |
| 6 (chaos) | 36 | 56 | 10 |
| 7 (Jr.) | 38 | 57 | 7 |

(The ether counts include the two row 7 nodes of each character, which are always ethers.) Several nodes of one board repeat the same value, for example the passive entries 0x59 to 0x66 appear many times on every board. See the note on stat nodes.

The **last row** (row 7) of pages 0 and 1 has a single node in column 0. It is an ether with a number from 0x47 to 0x51, and its cost is shown as 0 because it is learned for free.

### Costs

Pages 0 and 1 have one cost per row (`gSkillBoardRowCosts`): 25, 35, 50, 70, 100, 200 and 300 skill points for the rows 0 to 6. The upper pages store a cost for every node, from 30 to 999 skill points (13 distinct values: 30, 40, 50, 70, 80, 100, 150, 200, 250, 300, 400, 800, 999). `skillBoardNodeTypeGet`, `skillBoardNodeValueGet` and `skillBoardNodeCostGet` return the three parts of a node. For the upper pages they shift the row by one, and row 0 of those pages returns 0.

### Learned nodes and available rows

The learned nodes of a character are bits in `BattleCharacterRecord.recordSlotBits`. The byte for a row is `(page >> 1) * 8 + row`, so pages 0 and 1 share the bytes 0 to 7 and pages 2 and 3 share the bytes 8 to 15. Pages 0 and 2 use the low nibble of a byte, pages 1 and 3 the high nibble, and the bit inside the nibble is the column. `skillBoardRowBitTest` reads one bit and `skillBoardRowNibbleGet` the whole nibble. A row whose nibble is 0xF has all four nodes learned.

`skillBoardRowAvailable(character, page, row)` says whether the nodes of a row may be learned.

| Row | Page 0 and 1 | Page 2 and 3 |
| --- | --- | --- |
| 0 | Always | Never (the row has no nodes) |
| 1 | The nibble of row 0 of page 0 is 0xF. Both pages share row 0 | Needs unlock bit 0x04 |
| 2 | The row before it is 0xF | Needs unlock bit 0x04 |
| 3 and 4 | The row before it is 0xF | Needs unlock bit 0x08 |
| 5 and 6 | The row before it is 0xF | Needs unlock bit 0x10 |
| 7 | Rows 0 to 6 are all 0xF (for page 1 row 0 is the shared row of page 0) | Never |

The unlock bits are those of `gBattleRosterTable.unlockFlags` (set by using the consumables 0x39, 0x3A and 0x3B from the item menu, see [Who can use what](#who-can-use-what)). On the upper pages nothing else is needed. A node of those pages may be learned in any order inside an unlocked row.

`skillBoardRowVisible` decides what the menu draws. Pages 0 and 1 show the rows 1 to 7, and page 0 also shows row 0. Pages 2 and 3 show the rows 1 and 2, 3 and 4, or 5 and 6 once the matching bit is set.

```mermaid
flowchart TD
    subgraph P2["Page 2 (upper)"]
        U2["rows 1 to 6<br/>unlock bits 0x04, 0x08, 0x10"]
    end
    subgraph P0["Page 0"]
        A0["row 0 shared"] --> A1["rows 1 to 6<br/>each opens the next"] --> A7["row 7<br/>free ether"]
    end
    subgraph P1["Page 1"]
        B1["rows 1 to 6<br/>row 1 needs row 0 of page 0"] --> B7["row 7<br/>free ether"]
    end
    subgraph P3["Page 3 (upper)"]
        U3["rows 1 to 6<br/>same unlock bits"]
    end
    P2 --- P0
    P0 --- P1
    P1 --- P3
```

The cursor moves through the pages as a column ordered 2, 0, 1, 3. Up and down change the page, left and right change the row, and row 0 always belongs to page 0.

### Learning a node

The player selects a node. If the row is not available the menu plays the refuse sound. A node that is already learned does nothing. If the character has fewer skill points than the cost, the menu plays the refuse sound and shows a short message. Otherwise the menu asks for confirmation with a yes and no prompt and calls `skillBoardNodeLearn(character, page, row, column)`, which

1. sets the bit of the node in `recordSlotBits`,
2. applies the node by its type (table above),
3. subtracts the cost from `ExpRecord.expPoints`, clamped at 0.

After a node of page 0 or 1 is learned, the menu checks the row 7 node. When the page's last row has become available and its node is still unlearned, the menu learns it with `skillBoardLastRowNodeLearn` and plays a short animation that moves the cursor to row 7. `skillBoardLastRowNodeTest` tests that bit.

#### Stat nodes

The passive entry numbers 0x59 to 0x66 repeat across the boards. For a type 0 node the learning code tests the flag first. If the flag is already set, or the value is between 0x5E and 0x66, the node does not set the flag. It uses a consumable on the character instead through `skillBoardItemNodeApply`, which runs `unitUseItemOnTargets` with the item id taken from a table indexed by `value - 0x59`: 0x37, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x1D, 0x1E, 0x1F, 0x20, 0x22, 0x21, 0x23 and 0x24. These are consumables of category 0, and every one of them raises one parameter of the unit. In the battle data each of them has `classFlags` 0x10, so `battleSlotApply` raises the parameters that its `actionMask` names by the amount in the low bits of the same word (see [Who can use what](#who-can-use-what)). The ids 0x37, 0x3C and 0x3D are "HPUP100", "HPUP200" and "HPUP300" (maximum HP +100, +200 and +300), 0x3E, 0x3F and 0x40 are "EPUP10", "EPUP20" and "EPUP30" (maximum EP +10, +20 and +30), and 0x1D to 0x24 are the eight Upgrade items, "Increase STR value by 2." and so on for VIT, EATK, EDEF, EVA, DEX, AGI and LUCK. The six HP and EP items have price 0 and the help text "0", so they are not sold. So the first node of a value from 0x59 to 0x5D grants a passive skill and every later node with the same value raises a parameter, while the values 0x5E to 0x66 always raise a parameter. The values 0x4F to 0x54 appear at most once on each board. They grant their passive skill, and when the unit already has that flag (from a level, for example) the node does nothing, because `skillBoardItemNodeApply` ignores values outside 0x59 to 0x66, but its cost is still paid. The table `gSkillBoardItemIdTrailer` that follows in the source ({3, 4, 5, 6, 7, 0, 0, 0}) is not read by any code.

```mermaid
flowchart TD
    S["skillBoardNodeLearn"] --> B["set node bit"]
    B --> T{"node type"}
    T -->|2| A2["techAttackLearn"]
    T -->|1| A1["etherLearn"]
    T -->|3| A3["specialAttackLearn"]
    T -->|0| P{"flag already set<br/>or value 0x5E to 0x66?"}
    P -->|yes| I["skillBoardItemNodeApply<br/>use a stat consumable"]
    P -->|no| F["skillLearn"]
    A2 --> C["expPoints -= cost<br/>minimum 0"]
    A1 --> C
    A3 --> C
    I --> C
    F --> C
```

### Passive skills

The passive flags have no menu list. Other code reads them. `unitPoolBonusGet` (`src/ov02/item_pool_bonus.c`) adds up the effects of the entries a unit owns. For a character that means the pool entries named by the accessories worn (four per accessory) and every flag from 1 to 119 in the unit's `flagBits`. For an E.S. unit it reads the pool entries of the disks. For an enemy it reads `extraEntries`. The kinds of effect include the drop bonuses of [Awards after battle](#awards-after-battle). The bonus table of the battle itself is part of [the battle page](battle.md).

## Awards after battle

### Collecting rewards

A battle collects its rewards in the **scene state** (`BattleSpoils`, 0x6C bytes, `src/ov02/battle_drops.c`). The scene state is cleared when a battle is set up (`battleSpoilsReset`). Each defeated enemy adds to it through `unitRollDrops`.

| Offset | Name | Meaning |
| --- | --- | --- |
| +0x00 | `exp` | Experience |
| +0x04 | `skillPoints` | Skill points |
| +0x08 | `moneyEarned` | Money (read by the result screen as the amount that is added to the inventory) |
| +0x0C | `itemCategories[10]` | Dropped items, as an inventory category plus one (0 means no item) |
| +0x34 | `itemNumbers[10]` | The item id that goes with the category above |
| +0x5C | `itemCount` | Number of entries used |
| +0x60 | `bonusExp` | Bonus part of the experience |
| +0x64 | `bonusSkillPoints` | Bonus part of the skill points |
| +0x68 | `bonusMoney` | Bonus part of the money |

The record of an enemy (`DropRecord`, 0x14 bytes) gives the values.

1. Enemy units only (id from 18 up), and only when the unit has a killer (`mainEntryUnit`) and a killing command (`mainEntryLink`).
2. Experience, money and skill points are the three values of the record. For each of them the pool bonus of the killer (`unitPoolBonusGet` with kind 6 and the sub kinds 2 for experience, 1 for money, 4 for skill points) may add a percentage.
3. When the killing command is of kind 4, half of each value is added again and also stored in the bonus counters (`bonusExp`, `bonusMoney`, `bonusSkillPoints`). Kind 4 is the record kind at +0x07 of the command (`CombatCommand.kind`), and the battle data gives kind 4 to the 54 special attacks of section 0x28 and to no other record, so a unit finished by a special attack gives half again.
4. One item roll follows. The first item is chosen with the chance of the record (plus a pool bonus of sub kind 8). If it fails, the second item gets its own roll. At most one item drops per unit. The code does not check that the list of 10 entries has room.

A second kind of drop exists. The commands 0x3E and 0x3F (kind 2) roll the **first drop** of a unit with 50 and 75 percent (`battleUnitTrySteal`). On success the item goes straight into the inventory (`battleInventoryAddOne` with the category plus one) and a message is shown. A unit can give this drop only once (flag 0x20 in `targetingFlags`).

When the fight ends `battleTestAwardExperience` (`src/ov02/battle_scene.c`) can pay at once. It does nothing when the advance status is 2 (the player's side is down). For every unit of the current roster it gives the full scene values to the first three and 80 percent to the others, adds the points with `skillPointsAdd` (skill points, clamped to 0 to 99,999) and the experience with `expAdd`, then applies the learned entries for each level gained with `groupEntryApply`. The result screen of the main executable does the same work with counting animations, and it also pays the money and the dropped items. `battleTestAwardExperience` runs only inside `battleTestLoop`, the self-contained test loop of the overlay, which is reached from the test module `matuzawaTestEntry` (`src/main/mmathMatrixBetweenVectors.c`) and from nothing in the game ([Battle rules and flow: The test loop](battle.md#the-test-loop)). A battle started from the field is paid by the result screen. `battleRequestRun` (`src/main/sb_vm.c`) runs the battle, adds it to the counters and then calls `battleResultRunOnce`, which runs the result screen described below ([Battle rules and flow: Tearing a battle down](battle.md#tearing-a-battle-down)).

### The result screen

After a battle the main executable shows a result page. The routine that runs it is called from `battleRequestRun` (`src/main/sb_vm.c`), the battle driver of the main executable. It resets the render and sound state, runs the whole battle in the overlay (`battleSceneInit`, `formationPickEntry`, `sceneStartSubsystem` and `battleSceneTeardown`, or the E.S. versions `roboBattleStateReset`, `roboBattleStartup`, `roboBattleMainLoop` and `battleShutdown` when bit 0 of `gBattleRequest.threadFlags` is set), adds the battle to the counters (`battleCountersAddBattle`), waits with `battleSpoilsSpinWait` and finally calls `battleResultRunOnce` with the options. Option bit 0 (thread flag bit 0) selects the E.S. layout. Option value 4 (thread flag 0x10) skips the screen and pays out directly (`battleResultLevelsApplyAll`). The call is left out when the soft reset was pressed during the battle (`gSoftResetPressed`), and `battleResultRunOnce` itself does nothing when the thread block asks to resume with action 2, the result of a lost battle. The battle side of this sequence is described in [Battle rules and flow: Tearing a battle down](battle.md#tearing-a-battle-down).

Two other callers exist. `resultScreenRunDefault` of the blend test (`src/main/BlendTest.c`) calls `battleResultRunOnce(0)`, and `roboRunStartupRequests` of the battle test in `src/ov02/test.c` calls `battleResultRunOnce(1)` after it has loaded three start files. Both belong to development code. The call chain is

`battleResultRunOnce` → `battleResultRunAfterIdle` → `battleResultBlockCreate` → `battleResultRun` → `battleResultBlockDestroy`.

`battleResultRunOnce` saves `gVsyncsPerFrame`, sets it to 1 and gives the screen its own small pool (`memPoolInit(0x980000, 0x10000)`, 64 KB at 0x980000), which `memPoolReset` releases afterwards, and then restores `gVsyncsPerFrame`. `battleResultBlockCreate` clamps the stored money (`inventoryMoneyAdd(0)`), clears the completion block and rewinds the buffer pointers, allocates the state block of 0x470 bytes from the pool, clears it, starts the backdrop with `shardFieldInit` (see [The shard field](#the-shard-field)), resets the memory card module (`keyGuideReset`) and selects the first mode. `battleResultRunAfterIdle` then draws empty frames (`menuFrameStep`) while a disc load that reports through the completion flags is still running (`completionFlagsAny`, see [Memory](../architecture/memory.md)), runs `battleResultRun` and frees the block with `battleResultBlockDestroy`, which also calls `shardFieldRelease` for the backdrop.

```mermaid
sequenceDiagram
    participant S as battleRequestRun
    participant W as battleResultRunOnce
    participant A as battleResultRunAfterIdle
    participant C as battleResultBlockCreate
    participant R as battleResultRun
    S->>W: options (bit 0 E.S., value 4 direct)
    alt resumeAction is 2
        W-->>S: nothing to do
    else
        W->>W: gVsyncsPerFrame = 1, pool 64 KB at 0x980000
        W->>A: options
        A->>C: state block 0x470, shardFieldInit, first mode
        loop while completionFlagsAny
            A->>A: menuFrameStep
        end
        A->>R: options
        R-->>A: screen finished
        A->>A: battleResultBlockDestroy
        W->>W: memPoolReset, restore gVsyncsPerFrame
    end
```

The state block (`BattleResultBlock` in `src/main/battleResultScreen.c`) has these members.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x000 | pointer | `scene` | The scene state of the battle (`battleSpoilsGet` returns it) |
| +0x004 | `s32` | `reserveExp` | Experience for the reserve rows (80 percent of the scene's) |
| +0x008 | `s32` | `reserveSkillPoints` | Skill points for the reserve rows |
| +0x00C | `s32` | `reserveBonusExp` | 80 percent of the experience bonus |
| +0x010 | `s32` | `reserveBonusSkillPoints` | 80 percent of the skill point bonus |
| +0x014 | `s32[10]` | `pendingLevels` | Levels gained and not yet shown, per row |
| +0x03C | `s32[10]` | `messageFade` | Fade of the learned entry message of a row, 0x80 at the start |
| +0x064 | `s32[10]` | `levelTimer` | Frames left of the level up flash of a row |
| +0x08C | `u8*[10]` | `message` | The group entry (kind and id) being shown per row |
| +0x0B4 | `s32` | `drainStep` | Amount taken per frame while a button is held |
| +0x0B8 | `s32` | `pollCountdown` | Frames until the next message is started |
| +0x0BC | `u32` | `totalSeconds` | Battle time shown at the bottom |
| +0x0C0 | `s32[10]` | `entryId[10]` | Unit id of each row |
| +0x0E8 | `s32` | `activeEntryCount` | Rows that get the full amount |
| +0x0EC | `s32` | `entryCount` | Number of rows |
| +0x0F0 | `u8` | `recordCount` | Number of different dropped items |
| +0x0F1 | `u8[10]` | `recordCategory` | Category of each different item |
| +0x0FB | `u8[10]` | `recordItem` | Item id of each |
| +0x105 | `u8[10]` | `recordAmount` | Count of each |
| +0x10F | `u8` | `mode` | Page being shown (see below) |
| +0x110 | `u8` | `phase` | 0 wait, 1 pay out, 2 finish |
| +0x112 | `u16` | `counter` | Frames in the current phase |
| +0x114 | `u8[4]` | `fontAlpha` | Alpha of the four layers (rows, cards, items and money, frame) |
| +0x120 | 0x340 bytes | `flagBlock` | The shard field block (a `ShardFieldBlock`) |
| +0x460 | `u16` | `gaugeValue` | Colour phase of the experience numbers |
| +0x462 | `u16` | `fadeValue` | Colour phase of the money number |
| +0x464 | `u8` | `finishDelay` | Frames to wait before the next step |
| +0x465 | `u8` | `finished` | Set when the screen is done |

The scene state is read through the type `BattleSceneState` of this file. It has the same layout as the `BattleSpoils` above: `exp` is the experience, `skillPoints` the skill points, `money` the money, `recordCategory` and `recordItem` the item entries, `bonusExp`, `bonusSkillPoints` and `bonusMoney` the three bonus parts.

#### Starting the screen

`battleResultRun(flags)` takes the scene state of the battle (`battleSpoilsGet`) and builds the rows.

- Normal battle (bit 0 clear): `totalSeconds` is the frame count of the battle (`battleSceneFrameCountGet`, a counter of the overlay that rises once per battle frame) divided by 30. The rows are the entries of roster 0 in their order, and the first 3 are active.
- E.S. battle (bit 0 set): the time is the frame counter of the E.S. battle (`roboBattleFrameCountGet`, which returns the counter `gRoboBattleTable.frameCounter` that `roboBattleMainLoop` raises by one on every pass in which the battle is not paused, stopping at 0xFFFFFFFF. Each pass ends with `xglSleep`, so the count is in frames) divided by 30. The rows are the pilots of the E.S. of roster 1. For each E.S. in roster order the two linked pilots (`battleRosterLinkedEntryIdGet`) are stored when they are present in roster 0. The active count starts as the entry count of roster 0, which covers every pilot row. When the loop reaches the fourth E.S., the active count is set to the number of rows stored so far, so the pilots of the fourth E.S. form the reserve.
- The reserve amounts are 80 percent (`* 80 / 100`) of the scene's experience, skill points and the two bonus parts of experience and skill points. The money has no reserve share.
- The global fade command (`filterGlobalFadeAwayStart`) is sent with the five words (0, 0, 0, 0, 128). The command is described in [Screen effects](../libraries/screen-effects.md). Then `battleResultItemsTally` runs.

`battleResultItemsTally` merges the dropped items. It skips entries whose category or item id is 0, subtracts 1 from the stored category (the scene state keeps it 1-based), groups equal pairs and counts each one. The scene state has room for 10 entries, so at most 10 different pairs exist. It then adds each pair to the inventory: the new count is the old count (`inventoryCountGet`) plus the dropped number, capped at 99, stored with `itemCountSet`. The items are therefore already in the inventory when the page appears, and a gained item of the categories 1 to 7 enters the ring of recent entries (see [The inventory](#the-inventory)). With option value 4 the function then applies everything at once with `battleResultLevelsApplyAll` and returns without showing a frame. `battleResultLevelsApplyAll` pays each row its experience and skill points (full or reserve), applies the learned entries of every level gained with `groupEntryApply`, and adds the whole money of the battle with `inventoryMoneyAdd`.

Otherwise it enters the frame loop. Each pass updates the screen with `battleResultUpdate` and tests the soft reset combination (`menuPadSoftReset`: L1, R1 and SELECT held while START is pressed). A soft reset sets bit 26 of the effect flags (`gameAbortRequest`) and ends the screen at once. When the screen is finished the loop sends `menuTransitionBegin(30)`, the closing transition that the shop and the scene list also use with 30 after a soft reset. Each pass queues `battleResultDrawPage` as a completion callback and waits one frame (`menuFrameStep`). After the loop `menuTransitionEnd` puts the swapped screen slots back.

```mermaid
flowchart TD
    A["battleResultRun(flags)"] --> B{"flags bit 0"}
    B -->|set| C["rows: pilots of the E.S. of roster 1<br/>time: roboBattleFrameCountGet / 30"]
    B -->|clear| D["rows: roster 0<br/>time: battleSceneFrameCountGet / 30<br/>3 active rows"]
    C --> E["reserve = 80 percent<br/>global fade command"]
    D --> E
    E --> F["battleResultItemsTally<br/>items into the inventory"]
    F --> G{"flags value 4"}
    G -->|set| H["battleResultLevelsApplyAll<br/>return"]
    G -->|clear| I["battleResultUpdate"]
    I --> J{"soft reset?"}
    J -->|yes| K["gameAbortRequest<br/>finished"]
    J -->|no| L{"finished?"}
    K --> L
    L -->|yes| M["menuTransitionBegin(30)"]
    L -->|no| N["queue battleResultDrawPage<br/>wait one frame"]
    M --> N
    N --> O{"finished?"}
    O -->|no| I
    O -->|yes| P["menuTransitionEnd<br/>return 0"]
```

#### The pages and modes

The screen has three pages and a bonus step before two of them. The code calls them modes.

| Mode | Name in the source | What it shows and does |
| --- | --- | --- |
| 3 | `RESULT_PAYOUT_MODE_BONUS` | The experience page while the bonus parts of experience and skill points count in. Entered from mode 0 when either bonus is above 0 |
| 0 | `RESULT_PAYOUT_MODE_EXP_SKILL` | The experience page. Pays out experience and skill points to the rows, then shows the learned entries |
| 1 | `RESULT_PAYOUT_MODE_HOLD` | The roster cards (`rosterCardsDraw`). Shown first when the state block is created with bit 0 |
| 4 | `RESULT_PAYOUT_MODE_SPENT_DECAY` | The items and money page while the bonus part of the money counts in. Entered from mode 2 when the money bonus is above 0 |
| 2 | `RESULT_PAYOUT_MODE_MONEY` | The items and money page. Pays the money into the inventory |

`battleResultBlockCreate` starts in mode 1 when bit 0 of its argument is set and in mode 0 otherwise. The call in `battleResultRunAfterIdle` passes no argument in the source, and the machine code of `battleResultRunAfterIdle` does not touch the argument register before the call, so `battleResultBlockCreate` receives the options of `battleResultRunAfterIdle`, the same options that `battleResultRun` gets. The E.S. layout (bit 0) therefore opens on the roster cards and the normal layout on the experience page. The modes step through three phases: **wait** (until a counter reaches 301 frames or Circle is pressed), **pay out** (the counters run down) and **finish** (the page waits for Circle). Mode 1 starts directly in the finish phase. A page whose amounts are already 0 goes from wait straight to finish.

Each frame `battleResultUpdate` first raises the alpha of the frame layer, then lets a pending `finishDelay` run down (no mode work happens while it is above 0), then runs the mode. The mode raises the alpha of its own layer and lowers the two others, so the pages cross fade (see [What the page draws](#what-the-page-draws)).

```mermaid
stateDiagram-v2
    [*] --> Hold: started with bit 0
    [*] --> Exp: started without bit 0
    Hold --> Exp: 301 frames, Circle or Cross
    Exp --> ExpBonus: a bonus above 0
    ExpBonus --> Exp: bonus counted in, or Circle
    ExpBonus --> Money: Cross pays everything
    Exp --> Money: all paid, messages done, Circle
    Exp --> Money: Cross pays everything
    Money --> MoneyBonus: money bonus above 0
    MoneyBonus --> Money: bonus counted in, or Circle
    MoneyBonus --> [*]: Cross pays the money
    Money --> [*]: paid and Circle, or Cross
```

Two buttons drive the screen, both read as fresh presses with no other button. Circle (pad bit 0x20, `menuPadConfirmPressed`) ends a wait, ends the count of a bonus, and closes a finished page. Holding Circle while a page pays out makes the counters run faster. Cross (pad bit 0x40, `menuPadCancelPressed`) skips. On the experience page and its bonus step it clears the bonus parts, pays everything at once (`battleResultPayAmounts(0xFFFFFFF)`, sound 7), applies the remaining level ups without showing their messages (`entryLevelStepAll`) and switches to the money page. When a level was gained this way, `finishDelay` holds the screen for 20 frames first. On the money page Cross pays the remaining money at once and ends the screen. In the finish phase of the experience page Cross acts like Circle. The key guide at the bottom shows the labels of the two buttons (messages 158 to 160 of the message table, set by `battleResultSetMode` and changed when a page reaches its finish phase).

During every pay out and bonus count a tick sound (10) plays whenever the two low bits of the block status counter (`menuPulseCounterGet`) are 0, or the lowest bit alone while Circle is held, which is every fourth or every second frame: the counter goes up by one in `menuFrameStep`, the one frame wait of each pass, and `battleResultRunOnce` sets `gVsyncsPerFrame` to 1 while the screen runs. Sound 30 marks the end of a bonus count, sound 9 a level gained, sound 2 the step to the next page.

#### Paying out experience

In mode 0 the pay out phase calls `battleResultPayAmounts(1)` each frame. With Circle held it also calls `battleResultPayAmounts(drainStep + 1)`, where `drainStep` is one thirty second of the experience (`exp >> 5`) when the phase begins. So a held button pays the whole experience in about 32 frames. `battleResultPayAmounts(amount)` takes the amount from both the scene values and the reserve values, each clamped at zero, so the skill points and the experience run down by the same number per frame. For each row it then calls `expAdd` (with the experience taken) and `skillPointsAdd` (with the skill points taken). Active rows take from the scene's values, the later rows from the reserve values. The levels gained are added to `pendingLevels`, the row's `levelTimer` is set to 80, and sound 9 plays once when any row gained a level. The pay out phase ends when both values of the scene are 0. The reserve values are 80 percent of the scene values and run down by the same amount, so they reach 0 first.

`entryLevelStep(row, mode)` shows what a level has learned. It takes one pending level off and calls `groupEntryApply` for the level it stands for (the unit's level minus the levels still pending). In mode 0 it stops at the first level that learned something, stores the returned entry (kind and id) as the row's message, sets the fade to 0x80, clears the level timer and sets the countdown to 0x20 frames. Levels that learned nothing are passed over. In mode 1 (`entryLevelStepAll`) it applies every pending level without a message.

The messages start in the finish phase of mode 0, which calls `entryMessageFade(1)` every frame. When the countdown runs out, `entryMessageStartNext` starts the message of the first row that has pending levels, no fade and no level timer. Each shown message fades by 1 per frame, so it lasts 128 frames. When a fade reaches 0 the row steps to its next learning level. Sound 0x1E plays when a message fades below 0x70.

The finish phase of mode 0 waits for Circle (or Cross). If any row still has a pending level, a fading message or a level timer (`battleResultIsIdle`), the press only skips the shown messages (`entryMessageReset` clears every fade and timer and starts the next message of each row). Otherwise sound 2 plays and mode 2 begins.

#### Paying out money and items

Mode 2 drains `money` with `battleResultMoneyConsume(1)`, plus `drainStep + 1` while Circle is held (`drainStep` is one thirty second of the money here). `battleResultMoneyConsume` hands the amount taken to `inventoryMoneyAdd`, so the money total of the inventory rises while the number runs down. When the money is paid, the page waits for Circle, plays sound 2 and sets `finished`. Cross sets `finished` at once after it has paid the rest.

The bonus parts count in before their page pays. In mode 3 `battleResultBonusDecay` multiplies the two scene bonus values and the two reserve bonus values by 0.85 each frame (twice while Circle is held) until both scene values are 0. The page shows each amount as the full amount minus the bonus value, so the shown number grows while the bonus melts into it. In mode 4 the money bonus (`bonusMoney`) decays the same way. At the end of a bonus count the colour of the numbers runs through a highlight (`gaugeValue` or `fadeValue`, +16 per frame up to 256 and +4 per frame up to 384), and then the page proceeds to its normal mode in the wait phase. Circle cuts the highlight short and starts the pay out at once.

#### What the page draws

`battleResultDrawPage` draws four layers, each with its own alpha in `fontAlpha`. The update raises the alpha of the layer of the current mode by `gVsyncsPerFrame << 4` per frame (16, since `battleResultRunOnce` sets `gVsyncsPerFrame` to 1) until it reaches 0x80 and lowers the other layers by the same step to 0. A layer whose alpha is 0 is not drawn. The frame layer only rises.

| Layer | Alpha | Shown in modes | Content |
| --- | --- | --- | --- |
| Frame | `fontAlpha[3]` | all | The shard field backdrop (`shardFieldUpdate`, drawn with the frame alpha), a help bar (message 156), the key guide, and a box with the play time of the battle (message 157) as hours, minutes and seconds. The time is capped at 0x57E3F seconds (99 hours 59 minutes 59 seconds) |
| Cards | `fontAlpha[1]` | 1 | `rosterCardsDraw`: the roster cards |
| Rows | `fontAlpha[0]` | 0 and 3 | For each row a status card (`rosterEntryStatusCardDraw`) and its pay out row (`battleResultDrawRow`), 48 pixels apart. The reserve rows start 5 pixels lower. A red bar runs beside the active rows and a blue bar beside the reserve rows |
| Items and money | `fontAlpha[2]` | 2 and 4 | The title (message 152). When items dropped, a heading (message 153), a rule and one line per different item: its name, its count and a unit text (message 154). Otherwise message 155. Below them the money line |

While the rows are drawn and the current roster is roster 1, the cursor of roster 0 is set to -1 so that no status card shows the cursor mark, and the old cursor is put back afterwards.

Each row prints two small labels (messages 64 and 63), the unit's current experience total and skill point total (read from its `ExpRecord` through `expRecordGet`), and the two amounts that are still to be paid. An active row shows the scene values, a reserve row the reserve values, in both cases minus the part of the bonus that has not counted in yet. The colour of the amounts follows `gaugeValue`: a ramp while it is below 256 and a second ramp up to 384, which gives the highlight at the end of a bonus count. In mode 0 both amounts carry a plus sign. During the bonus count (mode 3) message 161 replaces the two labels and the totals.

A row with a learned entry to show draws it instead of the amounts. The icon cell depends on the kind of the entry (ether 13, art 12, special move 15, passive skill 14). During the first 16 frames of the message (fade 128 down to 113) only the icon is drawn, sliding in from the right. After that the icon stays and a text appears beside it, built from message 150 and the entry name (`battleCommandNameByKind`). The text fades in while the fade value is above 64 and stays at full alpha until the message ends. While `levelTimer` runs (80 frames after a level was gained), message 151 replaces the amounts and its colour changes as the timer runs down.

The money line shows the money the player owns (`itemCountGet(10, 0)`, followed by the character 71, an ASCII `G`), or message 161 during the money bonus count (mode 4). Beside it stands the money still to be received (the money of the battle minus the part of the bonus that has not counted in yet), followed by a unit text (message 92). In mode 2 the amount carries a plus sign. Its colour follows `fadeValue` the way the row amounts follow `gaugeValue`.

The time at the bottom is the battle time in seconds, taken from the battle overlay (`battleSceneFrameCountGet` or `roboBattleFrameCountGet`) divided by 30.

## The shard field

`src/main/shardField.c` draws the moving backdrop of the result screen and of five other full screen pages. Its functions are called with a block of 0x340 bytes that the owner screen embeds in its own storage.

| Caller | Block |
| --- | --- |
| The result screen (`src/main/battleResultScreen.c`) | `BattleResultBlock.flagBlock` at +0x120 |
| The main menu (`src/main/mainMenu.c`) | `backgroundBlock` at +0x0A20 of the menu storage |
| The save screen (`src/main/saveScreen.c`) | `gSaveScreen->fields` |
| The shop screen (`src/main/shopScreen.c`) | `gShopState` |
| The scene list (`src/main/sceneList.c`) | `backgroundFieldBlock` at +0x7E000 of its state |
| The Data mode (`src/main/dataMode.c`) | `gXcShardBlock` |

The header `include/main/shardField.h` gives the block two views. `ShardFieldBlock` is the view of `shardFieldInit` (the start timers and states of the shards, three rows of spring values as `ShardSpringRow` records, the scroll and the random text), and `ShardField` is the view of `shardFieldUpdate` (four `FieldShard` records of 0x40 bytes, the spring rows as float arrays, the scroll and the label). The functions do the same work for every owner.

```
+0x000  FieldShard shards[4]     0x40 bytes each:
          +0x00 position (x, y, z, w)
          +0x10 offset   (x, y, z, w)
          +0x20 rotation (x, y, z, w)
          +0x30 timer (s16), +0x32 state (u8)
+0x100  springPos[5]             X rotation, Z rotation, vertical offset, sideways offset, distance
+0x114  springPrev[5]            the same five values, previous step
+0x128  springTarget[5]          the same five values, targets
+0x13C  scroll (f32)
+0x140  random text, 512 bytes (the ShardField view calls its first 16 bytes the label)
```

### Setting up

`shardFieldInit(block)`:

1. Sets loop flag 0x400 and locates the two sections of the payload that the logo overlay loaded at boot into `gMenuBgFile` (40960 bytes, `src/ov01/logo.c`) with `menuBgLoadSections` (`src/main/menuBackground.c`). Nothing is read from the disc here. The first section is drawn as a model and the second is set as its texture (`gMenuBgModel`, `gMenuBgTexture`). A missing section leaves its pointer at 0, and the backdrop model is then not drawn.
2. Configures camera 0: state 4, position (0, 0, 30), field of view 0.69813174 radians (40 degrees), window 0, 0, 512 by 448 pixels, and clears the environment colour to black.
3. Writes random text of at most 511 characters. Each character is a letter a to z (rolls 0 to 25), a space (rolls 26 to 30) or a newline (roll 31, at most 16 lines). The text ends with a zero byte.
4. Sets the timers of the four shards to a random number of 1 to 64, 80 to 143, 160 to 223 and 240 to 303 frames and their states to 0.
5. Resets the scroll and writes one seed row of the five spring values: an angle chosen from `(random - 1) * pi * 0.7 - 1.0995574` for the second value, 0 for the other three, and a distance of 30. The seed row is copied to the other two rows.

`shardFieldRelease(block)` clears loop flag 0x400 and forgets the two section pointers (`menuBgClearSections`). It does not read the block. Every owner calls it when its screen closes, the result screen from `battleResultBlockDestroy`.

### The frame

`shardFieldUpdate(field)` runs once per frame.

**The springs.** The block holds five spring values in three rows (position, previous position and target). With small chances per frame the targets move: the first (X rotation) changes with a 1 in 256 chance to a value between -pi/4 and +pi/4, the second (Z rotation) with 1 in 512 to a value between -0.35 pi and +0.35 pi, the fourth (sideways offset) with 1 in 128 to a value between -4 and 4 and the fifth (distance, never used for drawing) with 1 in 128 to a value between 30 and 45. The target of the third value (vertical offset) is never changed, so that value stays 0 and the vertical motion comes from the scroll alone. `springFloatStep` moves a value toward its target by a fraction (stiffness 0.0002 for the X rotation, 0.0001 for the Z rotation, 0.01 for the vertical offset, 0.001 for the sideways offset and 0.0005 for the distance) and stores the result in both the position and the previous position. The velocity term therefore has no lasting effect and the motion is a slow approach.

**The backdrop.** The scroll value goes down by 0.004 per frame and wraps at -16. When both payload sections exist, the model is drawn four times with stencil on and a transparency equal to the current font alpha divided by 128, under the Z and then the X rotation of the springs. The first copy sits at the sideways spring value and at the vertical spring plus the scroll, wrapped into -16 to +16. The next copies are moved by +16, +16 and -48 from the one before, so the four copies stand at -16, 0, +16 and +32 from the first position and the strip seems to scroll without end.

**The label.** The code then switches the font output to a frame buffer page (`fontQueueFrameBuffer(gRenderWorkBufferBase[0], 2)`), prints two texts at position (0, 0) in grey and switches back (`fontQueueDisplayFrameBuffer`). The first text is `gShardFieldTitleText`, seven bytes of font control codes and no character: 21, 2, 1, 8 is the `CONFIG` code with sub-command 1, which sets the line height to 8, and 18, 5, 4 is the `SCALE` code, which sets the glyph scale to 5/16 across and 4/16 down (see [Fonts and text: Control codes](../libraries/fonts-and-text.md#control-codes)). The record only prepares the small lettering of the text that follows. The second is the random text of the block, passed by its address, so the whole text up to its zero byte is printed and not only the 16 bytes that the header calls `label`. The random text therefore most likely ends up as the moving lettering of the backdrop texture, but the code does not show which texture uses that page.

**The shards.** Four shards, one per screen quadrant (the seed tables `gShardSeedX` and `gShardSeedY` hold the quadrant signs), go through a state machine every frame.

| State | Timer | Each frame | Next state |
| --- | --- | --- | --- |
| 0 | Counts down | Nothing | At 0: choose a position, offset and rotation at random, timer 31, go to 1 |
| 1 | 31 down to 0 | Draw with alpha 0x80 minus 4 per timer step (fade in) | At 0: timer 64 to 575, go to 2 |
| 2 | Counts down | Draw with full alpha | At 0: if at least two shards are in state 2, timer 31, go to 3. Otherwise wait |
| 3 | 31 down to 0 | Draw with alpha four times the timer, falling to 0 (fade out) | At 0: timer 128 to 255, go to 0 |

```mermaid
stateDiagram-v2
    [*] --> Waiting
    Waiting --> Appear: timer 0
    Appear --> Hold: 31 frames
    Hold --> Fade: timer 0 and two shards held
    Fade --> Waiting: 31 frames
```

A shard's position is spread around the quadrant: x is between -4 and 4 plus 14 times the quadrant sign, y between 2 and 7 plus 8 times the sign, z between -14 and 2. Its offset is 5 on x and between -18 and 2 on y, and its yaw is minus its x divided by 12, plus pi when x is negative.

A shard in state 2 stays on screen with full alpha after its timer has run out until a second shard is also in state 2, so at least one shard is always visible once the first ones have appeared.

`shardFieldDrawShard` builds the shard's transform on the matrix stack: the Z and X rotations of the springs (the same tilt as the backdrop), the shard position, and the rotations Z, Y and X of the shard. From that base it takes four corners by translating with the offset and its signs flipped: (-x, -y), (x, -y), (x, y) and (-x, y). It passes the corners, the alpha and the y offset as a scale to `shardFieldDrawPatch`.

`shardFieldDrawPatch` needs camera 0 and does nothing without it. It sets the view matrix and the screen scale of the camera, writes a GS state header into the direct queue (test, Z buffer, clamp, a texture at `gRenderStateBlock[7]`, texture filter and an alpha blend mode), and resets the texture offset counter (`quadTexOffsetReset`). Then it cuts the patch along its long side into three quads: two end quads that each cover a quarter and a middle quad that covers the other half. The colour is always 0x562E2D. The outer edge of each end quad has alpha 0 and the inner edges have the alpha of the shard, so the shard fades out at both ends.

```
corner 0 +-------+---------------+-------+ corner 3
         | end   |    middle     |  end  |
         | alpha |  full alpha   | alpha |
         | 0->a  |               | a->0  |
corner 1 +-------+---------------+-------+ corner 2
```

`xglDirectQueueAppendTexQuad` projects the four corners (`_CurRotTransPersClipScreen`) and drops the whole quad when any corner is clipped. Otherwise it writes one PRIM word (0x5D, a Gouraud shaded, textured and alpha blended triangle fan), then an RGBAQ, an ST and an XYZ2 word for each corner. The S coordinate goes 0, 0.4, 0.4, 0 over the four corners. The T coordinate is built from the block status counter (`512 - (menuPulseCounterGet() & 0x1FF)` divided by 2048) plus `gQuadTexOffsetT`, which each quad advances by its scale, so the texture slides along the shard over time and continues from one quad to the next. The direct queue is described in [rendering](../architecture/rendering.md).

One frame of the backdrop therefore runs in this order.

```mermaid
flowchart TD
    A["shardFieldUpdate(field)"] --> B["step the five springs<br/>(random targets, springFloatStep)"]
    B --> C["scroll -= 0.004, wrap at -16"]
    C --> D{"both payload<br/>sections present?"}
    D -->|yes| E["draw the model 4 times<br/>16 units apart"]
    D -->|no| F
    E --> F["print the title codes and the random text<br/>into the frame buffer page"]
    F --> G["for each of the 4 shards"]
    G --> H["count its timer down"]
    H --> I{"state 1, 2 or 3?"}
    I -->|yes| J["shardFieldDrawShard"]
    J --> K["shardFieldDrawPatch<br/>GS state, 3 quads"]
    K --> L["xglDirectQueueAppendTexQuad<br/>per quad"]
    I -->|no| M
    L --> M["next state when the timer is 0"]
    M --> G
```
