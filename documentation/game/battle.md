# Battle rules and flow

The battles of Xenosaga Episode III run in the battle overlay `OV02`. This page covers the rules of a battle between characters: how the field hands a fight to the overlay, how the scene is built and torn down, who acts when, which commands exist and what they cost, how hit, damage, critical hits, Break and Boost are computed, how status effects come and go, how enemies choose what to do, and what the party gets at the end in experience, skill points, money and items.

The overlay also runs the E.S. battles, the fights between the giant machines that the party pilots. Those battles share many of the rules on this page (the stat block, the turn order formula, the status table, the experience records) but have their own start-up, their own main loop and their own command system, described on [E.S. battles](es-battle.md) and [E.S. battle commands](es-battle-commands.md). The engine below the rules, with its slots, unit objects, command queues, motions, data records and script natives, is described on [The battle engine](battle-engine.md). The battle screen itself, with its gauges, the Boost display and the command panels, is drawn by the main executable and is described on [The battle screen](battle-hud.md).

Every rule on this page is a fixed piece of code. Its numbers come from three places: constants in the code, the battle data tables loaded with the overlay (commands, statuses, enemies, levels), and the bonuses of equipment and learned skills. When a value comes from a table, the page names the table and the field and says what the code does with it.

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/ov02/battle_scene.c` | `battleTestLoop`, the entry of a character battle, the award of experience and skill points after a victory, and `calcStatAtk`, the status roll of a command |
| `src/ov02/scene_load.c` | `battleInit`, `battleSceneInit`, the step chain that loads and starts a battle and ends it, and `battleSceneTeardown` |
| `src/ov02/battle_state.c` | Reset lists used by the E.S. battles and the debug battle loop, the file load command of the battle data and `battleShutdown` |
| `src/ov02/battle_advance.c` | The turn machine `advanceUpdate`: next unit, command menu, script turns, the R1 and R2 Boost input, and the battle result checks |
| `src/ov02/battle_turn_order.c` | The turn table, the wait count `calcWct`, the start modes, the Boost grid and `calcBoostChk`, plus the virtual pad conversion helpers |
| `src/ov02/battle_action_state.c` | Paying the cost of a command, the action state machine that plays a command and picks a chain or a counter, defeated units and the end-of-turn displays |
| `src/ov02/battle_action_pick.c` | The command pickers of the enemy thinking: attack and ether picks, heal, buff, cure and debuff picks |
| `src/ov02/calc.c` | The two stat pools of a battle, the E.S. stat combination of two pilots, and copying the results back to the party records |
| `src/ov02/calc_hit.c` | Hit, evade and guard rolls, damage, healing, drains, critical hits, Break gain, Boost gain, evade reactions, chains and counters, EP costs |
| `src/ov02/battle_stat_flags.c` | The two status rows, their turn counters, end-of-turn drains and regeneration, the countdown status and auto-revive |
| `src/ov02/boost_gauge.c` | The two Boost gauges, their stock and progress, and the HP and EP clamps |
| `src/ov02/battle_boost_roll.c` | The Boost rolls of enemy units |
| `src/ov02/battle_target.c` | Collecting the targets of a command from its target flags |
| `src/ov02/battle_target_pick.c` | Target pickers of the enemy thinking: random, by HP, by Break, by usable ethers, and their weighted mixes |
| `src/ov02/target_queue.c` | The target cursor of the player: a target list per side, cursor moves and cursor memory |
| `src/ov02/cursor_memory.c` | The command cursor memory of each party member |
| `src/ov02/battle_think.c` | The script messages `mainLoop` and `think`, the thinking entry `unitThinkStart` and the enemy rule set `unitThinkEnemy`, the unit parameter getters and setters of the scripts |
| `src/ov02/command_usable.c` | Whether a command can be used now: EP, Boost stock and live targets |
| `src/ov02/command_queue.c` | The generic queue of 0x14-byte commands used by units and thinking |
| `src/ov02/battle_drops.c` | The result record of a battle and the drops of a defeated enemy: experience, money, skill points, items and the Finish Strike bonus |
| `src/ov02/battle_special_action.c` | Steal and the other special command actions: analysis, temporary model changes |
| `src/ov02/item_pool_bonus.c` | `unitPoolBonusGet`, the sum of the equipment and skill bonuses of one kind |
| `src/ov02/exp_record.c` | The growth records of the 18 playable units: levels, experience, skill points, learned ethers, techs, special attacks and skills, and the effects of items |
| `src/ov02/battle_counters.c` | The battle statistics: battles, escapes, uses of each command, Boosts, the boss list |
| `src/ov02/battle_inventory.c` | Item counts in battle and the character masks of the learn tables |
| `src/ov02/battle_roster.c` | The reserve members and the random Boost stock given at the start of some battles |
| `src/ov02/formation_records.c` | The party and enemy placement records, the formation pick of the E.S. battles, the placement of units on the ground, and the registration of the `bat` script natives |
| `src/ov02/battle_unit_equip.c` | How weapons, armor and E.S. parts change the stat block |
| `src/ov02/battle_slot_ready.c` | Helpers of the E.S. menus: sorting and filtering ready entries |
| `src/ov02/combat_session_place.c` | Where the actor and the targets stand during a command, and which battle camera and text event a command starts |
| `src/ov02/battle_camera_shot.c` | E.S. battle helpers: battle chatter triggers, the outcome code of an attack sequence, the camera reset |

The code also relies on files that other pages own. `src/ov02/actionSession.c` runs the command queue of the turn and the session of a command, `src/ov02/battleMapRecord.c` holds the frame loop of the battle scene and the random number helpers, `src/ov02/data_vpad.c` builds the command panel, `src/ov02/unit_cmd.c` holds the unit commands (motions, fade-outs, vanishing) and `src/ov02/battle_data_records.c` reads the data tables. They are described on [The battle engine](battle-engine.md). `src/main/gameScene.c` and `src/main/sb_vm.c` on the field side start a battle and receive its result, see [The field](field.md).


## The battle at a glance

A character battle starts on the field. When an enemy on the map touches the party, or a script asks for a fight, the field fills the thread block `gBattleRequest` with what the battle needs to know: which enemy started it, which other enemies were nearby, from which side the contact came and a few flags. The field then hands control to `battleRequestRun` in `src/main/sb_vm.c`, the battle driver of the main executable. It calls into the overlay, waits until the fight is over and then runs the result screen.

Inside the overlay a battle has three parts. `battleSceneInit` prepares the scene and starts a chain of steps that loads the scene script, builds the formation and places the units. `sceneStartSubsystem` runs the frame loop until the battle is over. During the loop one step of the chain, `advanceUpdate`, plays the battle itself: it picks the next unit in the turn order, lets the player or the thinking code choose a command, plays the command and checks whether a side has lost. When a side is out, the last steps play the victory or defeat motions and set the result. `battleSceneTeardown` releases everything.

Back in `battleRequestRun`, the battle counters are raised by one battle, and the result screen of `src/main/battleResultScreen.c` shows the experience, the money and the items the party earned. The result screen is skipped when the party lost. The field then resumes and passes the result to the script that waits for it.

```mermaid
flowchart TD
    A["Field contact or script<br/>gameRequestContactBattle"] --> B["battleRequestRun<br/>src/main/sb_vm.c"]
    B --> C{"threadFlags & 0x1<br/>E.S. battle?"}
    C -- yes --> D["roboBattleStateReset<br/>roboBattleStartup<br/>roboBattleMainLoop<br/>battleShutdown"]
    C -- no --> E["battleSceneInit<br/>starts the step chain"]
    E --> F["formationPickEntry<br/>enemy group"]
    F --> G["sceneStartSubsystem<br/>frame loop"]
    G --> H["battleSceneTeardown"]
    D --> I["battleCountersAddBattle"]
    H --> I
    I --> J{"resumeAction == 2<br/>party lost?"}
    J -- no --> K["Result screen<br/>battleResultRun"]
    J -- yes --> L["Back to the field"]
    K --> L
```

The overlay also has a second entry, `battleTestLoop`, a loop that sets up the memory pools itself and runs one battle after another, awarding experience directly with `battleTestAwardExperience` after each victory. It is reached only through `matuzawaTestEntry` of `src/main/mmathMatrixBetweenVectors.c`, a test module named "MatuzawaTest" in its own message string, and it sets the debug word `gBattleStatusBlock.statusWords[0]` that makes every item count read as 99. The [test loop](#the-test-loop) section below describes it.

## Units, sides and keys

Every fighter in a battle is a unit (`BattleUnit`, `include/ov02/unit_tbl.h`). A unit belongs to one of two sides: side 0 is the party, side 1 the enemies. The unit table of `src/ov02/unit_tbl.c` keeps the units of each side and gives every unit a slot number, which the stat block stores in `tblSlot`. Up to three party members and up to five enemies (`BATTLE_ENEMY_MAX`) stand on the field at once. The objects behind a unit, its actors, its command queue and its motions, are described on [The battle engine](battle-engine.md).

Each unit points to a stat block (`BattleStats`, `include/main/battle_stats.h`, 0xE8 bytes). The stat block of a playable unit is found by its key, `lookupKey`. Keys 1 to 17 are the playable units: `battleEntriesLoadFromRecords` of `src/ov02/calc.c` loads exactly these 17 keys at the start of every battle. Keys 1 to 12 are characters, with three accessories each. Keys 13 to 17 are E.S., with a frame, a generator, a CPU and ten disks instead. A key of 18 (`BATTLE_UNIT_COUNT`) or more is an enemy. Many rules test this one number: only keys below 18 count uses of commands, earn special attack levels, belong to the party Boost gauge or have growth records.

The stat blocks live in two pools of `src/ov02/calc.c`. Pool A has 10 entries (`BATTLE_POOL_A_COUNT`) for keys below 18 and pool B has 5 (`BATTLE_POOL_B_COUNT`) for enemies. `battleEntryAcquire` attaches a key to the first free entry of its pool, and `battleEntryRelease` frees it again. At the end of a battle `calcPara2Org` copies the pool entry of every key from 1 to 17 back into the key slot that the rest of the game reads. `calcPara2OrgSub` does the copy for one unit: it carries HP (a unit at 0 HP comes back with 1), EP, the kill counter `skillPoints`, `unk_8E` and `currentPoints` back to the party record. A character that falls in battle is therefore never at 0 HP on the field.

### The stat block

The fields below are the ones the battle rules use. The meaning of a field is given when the code shows it. Unknown fields keep their offset names.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| +0x00 | int | `maxHp` | Maximum HP, the upper clamp of `hp` |
| +0x04 | short | `maxEp` | Maximum EP |
| +0x06 | short | `physAttack` | Physical attack, used by commands whose `handlerKind` is 0 |
| +0x08 | short | `physDefence` | Physical defence |
| +0x0A | short | `magAttack` | Ether attack, used by commands whose `handlerKind` is 1 |
| +0x0C | short | `magDefence` | Ether defence |
| +0x0E | short | `maxBreak` | Size of the Break gauge |
| +0x10 | signed char | `hitRate` | Accuracy |
| +0x11 | signed char | `evadeRate` | Evasion |
| +0x12 | signed char | `rollBias` | Speed in the turn order (Agility): the wait count falls as it rises |
| +0x13 | signed char | `critRate` | Critical rate, also the defence against critical hits |
| +0x14 | signed char | `expLevel` | Level, 1 to 99 |
| +0x15 | signed char | `unk_15` | Lowers the chance of status 2 of row 0 (see [Inflicting a status](#inflicting-a-status)) |
| +0x18 | short | `percent` | Placement value |
| +0x1A | unsigned short | `motionFlags` | Unit traits: the low two bits are the unit type, other bits change rules (see [Unit traits](#unit-traits)) |
| +0x1E | signed char[6] | `resist` | Element reactions, indexed by the first set bit of the element mask |
| +0x24 | int | `unk_24` | Status immunity mask of row 0 |
| +0x28 | int | `unk_28` | Status resistance mask of row 0: halves the chance |
| +0x2C | unsigned char[3] | `extraEntries` | Bonus entries of an enemy (see [Equipment and skill bonuses](#equipment-and-skill-bonuses)) |
| +0x2F | unsigned char[5] | `entryNumbers` | Ethers of the unit, by entry number |
| +0x34 | unsigned char | `fallbackValue` | The initial special attack of a party record |
| +0x38 | int | `hp` | Current HP |
| +0x3C | short | `ep` | Current EP |
| +0x3E | short | `lookupKey` | Key of the unit, below 18 for the playable units |
| +0x40 | short[4] | `weapons` | Weapon keys |
| +0x50 | short | `armor` | Armor key |
| +0x52 | short[3] | `accessories` | Accessory keys of a character |
| +0x58 | short | `frame` | E.S. frame |
| +0x5A | short | `generator` | E.S. generator |
| +0x5C | short | `cpu` | E.S. CPU |
| +0x5E | short[10] | `disks` | E.S. disks |
| +0x72 | short | `tblSlot` | Slot of the unit in the unit table |
| +0x74 | short | `turnPriority` | The last wait count, the sort key of the turn order |
| +0x76 | short | `waitWeight` | Wait weight, reset to 1 at each sort and raised by the commands used |
| +0x78 | float | `targetX` | Placement on the ground, first percent divided by 100 |
| +0x7C | float | `targetZ` | Placement on the ground, second percent divided by 100 |
| +0x80 | short | `breakAmount` | Current Break gauge |
| +0x82 | short | `skillPoints` | Kill counter, 0 to 999, used for the level of some special attacks |
| +0x84 | short | `linkedUnit` | Unit slot that a provoked unit must attack |
| +0x86 | short | `gaugePercent` | Resistance to the countdown status, raised by items up to 100 |
| +0x88 | short | `currentPoints` | The Anima points of an E.S. (see [E.S. battle: Anima points](es-battle.md#anima-points)). The character battle never uses them, it only carries them back to the record after the battle (`src/ov02/calc.c`) and lets the scripts read and write them as field 13 of the unit natives (`src/ov02/battle_think.c`) |
| +0x8A | short | `modeNumber` | Mode of an E.S. |
| +0x8C | short | `activeMode` | 1 to 3 while an E.S. mode runs |
| +0x90 | signed char[2][32] | `byBit` | Remaining turns of each status, one row of 32 per status row |
| +0xD0 | int | `mainEntryUnit` | The unit that hit this one last |
| +0xD4 | int | `mainEntryLink` | The command of that last hit |
| +0xD8 | short | `unk_D8` | Combo count of an E.S. attack sequence, raises the damage |
| +0xE0 | int | `lastDamage` | Damage total of the unit's last action |

The statuses of a unit live entirely in `byBit`. Each of the 64 cells holds the turns left of one status, and a status is active while its cell is above 0. `calcStatGet` and `calcStatSet` of `src/ov02/battle_stat_flags.c` read and write the cells by row and bit mask. The [status effects](#status-effects) section lists them.

### Unit traits

`motionFlags` holds the traits of a unit that the rules check. The code shows these bits:

| Bit | Effect in the rules |
| --- | --- |
| 0x0003 | Unit type, 0 to 3. It selects the type value of a command, the type bonus of equipment and the kill bonus of `calcHitDmg`. Status 0x2000 of row 0 cannot be set on type 0 |
| 0x0004 | The unit cannot guard |
| 0x0008 | The unit cannot evade |
| 0x0010 | The unit can be the single target of a reaction command (`BATTLE_SLOT_SINGLE_REACTION`) |
| 0x0020 | The base record sets mode number 1 (`BATTLE_BASE_FLAG_MODE_ONE`) |
| 0x0300 | Size class, used for the spacing of the enemy formation |
| 0x0800 | Immune to Break. As an attacker, its accuracy limit grows by two for each hit of the current command |

The meaning of the unit types is not named in the code. Status 0x2000 of row 0 lowers the attack and defence of a unit heavily and can only be set on types 1 to 3, and the kill bonus counts type 0 and type 1 separately, so the types are categories of enemies such as living and mechanical ones.

## How a battle starts

### The thread block from the field

`gameRequestContactBattle` and `gameRequestScriptedBattle` of `src/main/gameScene.c` fill `gBattleRequest` (`BattleRequest`, `include/main/battle_shared.h`). The battle reads these fields:

| Offset | Field | Meaning |
| --- | --- | --- |
| +0x00 | `unk_00` | Id of the enemy that started the battle, the lead of the formation |
| +0x04 | `unk_04` | Number of enemy ids in the list at +0x08 |
| +0x08 | `unk_08[4]` | Enemy ids of the field encounter queue |
| +0x18 | `threadFlags` | Battle flags, see below |
| +0x1C | `resumeAction` | The result of the battle, written by the last step |
| +0x20 | `threadMode` | Direction of the contact: 0 normal, 2 the party came from behind, 3 the enemies came from behind |
| +0x28 | `enemyRecord` | The script table of the encounter |

`threadMode` comes from two floats of the contact record on the field. When both are negative, or only the second, the mode is 2. When only the first is negative, it is 3. Otherwise it is 0. The table flag 0x40000000 forces the mode back to 0, which turns off the surprise for that encounter. The field side of contacts and encounter queues is described on [Field enemies](field-enemies.md).

`threadFlags` holds five flags that the battle rules check:

| Bit | Set by | Effect in the battle |
| --- | --- | --- |
| 1 | slot flag 0x100 of the field object | An E.S. battle. `battleRequestRun` runs the E.S. battle instead of this one, and `unitThinkStart` hands thinking to the E.S. code |
| 2 | table flag 0x20000000 | Escape is not allowed |
| 4 | loop flag 0x40000 | A scripted battle: the opening sound is skipped, the units play other victory motions, and the end uses a wait and a scratchpad command (see [How a battle ends](#how-a-battle-ends)) |
| 8 | table flag 0x2000 | A battle with a head start: the start mode is 4 when there is no surprise, and the party gets a random Boost stock |
| 0x10 | loop flag 0x80000 | Passed on to the result screen |

### Start modes

`battleStartModeGet` of `src/ov02/battle_turn_order.c` turns the thread block into a start mode. Thread mode 2 gives mode 1, thread mode 3 gives mode 2, and thread mode 0 with flag 8 gives mode 4. Everything else is mode 0. The start mode decides the turn order of the first round, the facing of the units and the message shown at the start.

| Start mode | When | First round | Facing |
| --- | --- | --- | --- |
| 0 | normal contact | both sides sorted together by wait count | all units face the other side |
| 1 | thread mode 2, a party advantage | the whole party first, then the enemies | the enemies face away |
| 2 | thread mode 3, an enemy advantage | the whole enemy side first, then the party | the party faces away |
| 4 | flag 8 and no surprise | the party first, then the enemies | all units face the other side |
| 8 | never set by `battleStartModeGet` | the enemies first, then the party | all units face the other side |

A unit that faces away has the flag `BATTLE_UNIT_FACING_AWAY` (0x400 of `targetingFlags`). Every hit on such a unit is a back attack: it skips the hit roll and adds 25 to the critical score (see [Back attacks](#back-attacks)). A unit that faces away cannot escape, and it cannot be the single target of a reaction command. `battleUnitsFaceFront` turns all units to the front at the end of every round, so a surprise lasts for the first round only.

### The formation

The enemies of a battle come from a formation table, the block entries read by `battleFormationEntryGet`. `formationPickEntry` of `src/ov02/formation_records.c` chooses one block for the battle. It first clears the five enemy records, then scans the blocks 1 to 400 (`BLOCK_ENTRY_SCAN_END` is 0x191). A block is a candidate when its first enemy id is the lead enemy of the thread block, when its rank field `unk_06` is 0 or equal to the current rank, and when each of its non-zero enemy ids appears in the encounter list of the thread block. The current rank is `activeHandle` of the game loop block minus 0x1010000, or 0 when the handle is not above that value.

Up to 64 candidates are kept (`FORMATION_CANDIDATE_MAX`). One of them is chosen at random, its five enemy ids are copied into the enemy records, and its number is stored in `blockEntryNumber` of the advance block, where the `bat` native `eneSet` (function `batEneSet` of `src/ov02/batNativesActor.c`) lets scripts read it. When no block qualifies, the lead enemy fights alone. A field enemy therefore brings a group with it, and which group appears depends on the other enemies that were near it when the battle started.

```mermaid
flowchart TD
    A["Clear the five enemy records"] --> B["For each block 1 to 400"]
    B --> C{"ids[0] == lead enemy<br/>and rank fits?"}
    C -- no --> B
    C -- yes --> D{"every non-zero id<br/>in the encounter list?"}
    D -- no --> B
    D -- yes --> E["Add to the candidates<br/>(at most 64)"]
    E --> B
    B -- done --> F{"any candidate?"}
    F -- no --> G["Lead enemy alone"]
    F -- yes --> H["Random candidate<br/>copy its five ids<br/>store blockEntryNumber"]
```

The party and enemy records are `FormationRecord` arrays (`include/main/battle_shared.h`): `entryId`, the two placement values `x` and `z`, and a facing. They live in the main executable as `partyRecordTable` and `enemyRecordTable` (six records, `ENEMY_RECORD_COUNT`) and are part of the save image, see [Save data](../architecture/save-data.md). `formationTablesInit` fills them with defaults at the start of every battle: the party records hold entries 5, 7 and 4, the enemy records entries 20 and 21. The formation pick overwrites the enemy records before the units are placed. The battle script can read the number of the chosen formation block with the `eneSet` native, whose name stands for the enemy set.

### Placing the units

`formationBuild` puts the first three members of the current roster into the party records and then calls `formationPlaceRecords` for both sides. Each side stands in a row. The x position of a unit is the width of the unit before it (the `percent` field of the unit's base record), plus a gap, plus its own width. The gap depends on the size class in bits 0x300 of `motionFlags`: 0x96 (150) for class 0, 0x15E (350) for 0x100, 0x1C2 (450) for 0x200 and 0x258 (600) for 0x300. The row is then centred by moving it back by half its length. The depth of a row is the widest unit plus 250, positive for the party and negative for the enemies, so the two rows face each other across the middle of the ground.

The facing of each row follows the start mode. The party turns away (facing 0 instead of pi) when bit 2 of the start mode is set, and the enemies turn away when bit 1 is set. One enemy entry, 0xAA (170), is never part of a row. It is placed at x 0 and z -2000, far behind the enemy line. The placement step of the battle start passes `x` and `z` to `unitSetTargetPercent` and `unitSetPositionPercent`, which store them in `targetX` and `targetZ` of the stat block divided by 100.

`combat_session_place.c` decides where units stand while a command plays. Its placement layouts (0x10, 0x20 and 0x30) put the actor next to its target at a near distance of 200 or a far distance of 300, and `combatSessionStartEvent` chooses which battle camera and which battle text event a command starts, through the functions of `src/main/battleCamShot.c` (see [The battle engine](battle-engine.md) and [Cameras](cameras.md)). `battleTextSceneEnd`, which ends the opening step, is the end call of a battle text event.

### One-time initialisation

`battleInit` of `src/ov02/scene_load.c` prepares the parts of the battle system that survive from one battle to the next. The main executable calls it from `gameRuntimeFullReset` of `src/main/gameLoop.c` at every boot and every full reset of the game, and `battleTestLoop` and the debug loop of `src/ov02/test.c` call it too. It runs these steps in order:

1. Resets the callbacks and battle tables, the scene script handler and the sound slot table.
2. Loads the battle data sections with `battleDataSectionsLoad` (the commands, statuses, enemies and level tables, see [The battle engine](battle-engine.md)).
3. Clears the scene done flag.
4. Fills the growth records of the 18 playable keys with `expRecordsInit` (see [Experience records](#experience-records)).
5. Loads the stat blocks of keys 1 to 17 with `battleEntriesLoadFromRecords`.
6. Clears the battle counters with `battleCountersClear`.
7. Clears the script VM tables and registers the `bat` script natives with `batNativesRegister` (see [The bat natives](#the-bat-natives)).
8. Copies the default party and enemy records with `formationTablesInit`.
9. Sets the saved Boost stock and progress to 0.
10. Builds the table of unit actors.

The saved Boost stock is the only part of the battle state that is meant to last between battles, and `battleInit` sets it to 0 only at a full reset.

### Setting up one battle

`battleSceneInit` runs before every battle. It switches the scene into battle mode 0 with `battleEnterModeZero` of `src/main/battleMode.c` (mode 1 is the E.S. battle), sets up the scene systems and the effect mode, and resets every battle subsystem: the callbacks and tables, the monster ready count, the virtual pad, both Boost gauges, both stat pools, the monster slots, the unit table, the task tables, the script image, the advance block, the monster command queues, the target queues, the command cursor memory and the scene state. Its last call, `battleStepChainStart`, creates a new step stack (`SaveStack`) and puts the first step of the battle on it.

`battleRequestRun` calls `formationPickEntry` right after `battleSceneInit`. The enemy records are therefore known before the loop starts, and the step chain can place the units in its third step.

### The step chain

The step chain is a stack of step functions. Each frame the battle task calls the step on top of the stack. A step either stays (it returns and is called again next frame), replaces itself with a successor (`battleStackSetSuccessorStep`), pushes a helper step that returns to it when done (`battleStackPush`), or pops back (`battleStackPop`). Each stack has a few cells of storage, which `battleStepWaitFrames` uses as its frame counter. The stack machinery belongs to [The battle engine](battle-engine.md). The steps of a battle are:

| Step | Function | What it does | Next |
| --- | --- | --- | --- |
| 1 | `battleStepSceneScript` | Resets and starts the sound slots, installs `faceCutInsDraw` as the script handler, links the imports of the battle script image and starts it. When the imports do not link, the step loops for ever | 2 |
| 2 | `battleStepBuildFormation` | Waits until the monster model of `battleMapNumberGet` is spawned and bound, then calls `formationBuild` | 3 |
| 3 | `battleStepPlaceUnits` | Creates the party units of the first three party records and the enemy units of the first five enemy records, places them, sets their facing and binds their models. Posts value 3 to the script message `mainLoop`. Computes the maximum stock of both Boost gauges | 4 |
| 4 | `battleStepShowUnits` | Notes the ready count, enables the main camera, shows the monster actor and every unit, and shows the start message: string 0x3A for start mode 4, 0x3B for start mode 1, 0x3C for start mode 2 | 5 |
| 5 | `battleStepAwaitSounds` | Starts the next sound slot. When one starts, plays a random unit voice, except in start mode 2 and in scripted battles. When none is left, waits for the sound loads | 6 |
| 6 | `battleStepAwaitReadyThreshold` | Waits until the scene state is ready and the ready count has grown by 0x2D (45, `BATTLE_READY_COUNT_STEP`) | 7 |
| 7 | `battleStepFirstTurn` | Resets the event flags, gives the head start Boost stock and shows it, builds the turn order of the first round, resets the pad, clears the result and ends the opening text event | 8 |
| 8 | `battleStepAwaitContextUpdate` | Calls `advanceUpdate` every frame. This is the whole fight. It leaves when `advanceUpdate` reports a result | 9 |
| 9 | `battleStepAwaitUnitsIdle` | Waits until no unit runs a command and the main sound slot is idle, then starts the victory or defeat motions | 10 or 12 |
| 10 | `battleStepStartFrameWait` | Scripted battles only: waits 60 frames (`BATTLE_START_WAIT_FRAMES`) | 11 |
| 11 | `battleStepLoadScratchpadParams` | Sends scratchpad command 23 in mode 1 with the parameters {30, 0, 0, 0, 128, 0}, then waits until fewer than three slot records are pending | 13 |
| 12 | `battleStepCheckUnitsReady` | Waits until no unit runs a command. After a victory, circle or cross skips the wait | 13 |
| 13 | `battleStepRelease` | Releases the step task, marks the scene as done, stores the battle result in `resumeAction`, removes the battle draw callback and stops the sound. A scripted battle also sends the end scratchpad command | end |

The ready count of step 6 is the frame counter of the battle loop (`gBattleSceneFrameCount`, raised once per frame by `battleSceneLoop`). Step 6 therefore waits at least 45 frames after the units are shown, about three quarters of a second, so the opening camera can play before the first turn.

```mermaid
flowchart TD
    S1["1 battleStepSceneScript<br/>start the battle script"] --> S2["2 battleStepBuildFormation<br/>wait for the monster model"]
    S2 --> S3["3 battleStepPlaceUnits<br/>create units, Boost maxima"]
    S3 --> S4["4 battleStepShowUnits<br/>start message"]
    S4 --> S5["5 battleStepAwaitSounds"]
    S5 --> S6["6 battleStepAwaitReadyThreshold<br/>45 frames"]
    S6 --> S7["7 battleStepFirstTurn<br/>head start Boost, turn order"]
    S7 --> S8["8 battleStepAwaitContextUpdate<br/>advanceUpdate each frame"]
    S8 --> S9["9 battleStepAwaitUnitsIdle<br/>victory or defeat motions"]
    S9 -- "scripted battle" --> S10["10 wait 60 frames"]
    S10 --> S11["11 scratchpad command 23"]
    S9 -- "normal battle" --> S12["12 battleStepCheckUnitsReady"]
    S11 --> S13["13 battleStepRelease<br/>resumeAction = result"]
    S12 --> S13
```

The functions of `src/ov02/scene_load.c` also declare several types and helpers that the file itself does not use for a battle: a data file record, a list of unit files, a load thread with a stack of 0x1000 bytes and priority 8, and a spawn record. They describe the loading side of the engine and are covered on [The battle engine](battle-engine.md).

### The scene loop

`sceneStartSubsystem` simply calls `battleSceneLoop` of `src/ov02/battleMapRecord.c`. The loop runs once per frame until the soft reset is pressed or `battleSceneIsDone` reports that `battleStepRelease` has run. One frame does this, in order: it runs the script threads (`sbRunThreads`), updates every battle task, including the step chain (`battleRunUpdateAll`), updates the actors (`XenoActorDoit`), updates the effects (`sefFrameUpdate`), runs the battle update step, draws the actors (`XenoActorDisp`) and ends the scene frame. The details of tasks and frames are on [The battle engine](battle-engine.md).

### Tearing a battle down

`battleSceneTeardown` runs after the loop. It releases the effect records under the key 0x1003200A, clears the fog override, releases the script threads of the battle image, the resources of every unit and every monster slot, and the task and slot tables. Then it calls `calcPara2Org` to copy the stat blocks back to the party records, and `boostGaugeSave` to keep the party Boost stock and progress for the next battle. Two empty frames (`xglSleep`) end it.

After the teardown, `battleRequestRun` calls `battleCountersAddBattle(0)` (0 marks a character battle, 1 an E.S. battle), stops the sound, waits with `battleSpoilsSpinWait` and then runs the result screen through `battleResultRunOnce` unless the soft reset was pressed. `battleResultRunOnce` of `src/main/battleResultScreen.c` does nothing when `resumeAction` is 2, the result of a lost battle. Otherwise it sets up a 64 KB memory pool at 0x980000 and runs `battleResultRun`, the screen that adds the experience and skill points and shows the level ups. That screen is described on [Party and growth](party-and-growth.md).

### The test loop

`battleTestLoop` (OV02 0x00A949B0) is a second, self-contained entry. It clears the frame to a dark green, sets up the memory pool itself (`poolInit(0xE00000, 0x1200000)`), clears the CD queue, resets the effect system, allocates two sound work buffers, calls `battleInit`, allocates the script image blocks, registers the native owners and the battle camera natives, and sets the two status words `gBattleStatusBlock.statusWords[0]` and `[6]` to 1. Then it loops: `battleSceneInit`, the scene loop, the teardown, `battleTestAwardExperience`, a pause, a frame. The loop ends only when `battleAlwaysTrue` returns 0, which it never does. On exit it would tear the scene down, clear the battle draw callback, clear the script VM tables, reset the actor pool and the effects, and restore the full sound volume.

The only caller of this entry is `matuzawaTestEntry` in `src/main/mmathMatrixBetweenVectors.c`, which nothing in the game calls. Its sibling `matuzawaTestReportNoDebug` prints "MatuzawaTest: NODEBUG". The loop is a test harness that runs battles back to back. `statusWords[0]` set to 1 makes `battle_inventory.c` report 99 of every item (see [The inventory in battle](#the-inventory-in-battle)).

`battleTestAwardExperience` is the test loop's own award step. When the battle was not lost, every member of the current roster gets the experience and skill points of the scene state: the first three members (`BATTLE_AWARD_FULL_SHARE_COUNT`) the full amount, the others 0x50 percent (80 percent). For each member it adds the skill points with `skillPointsAdd`, adds the experience with `expAdd`, and for every level gained it applies the learn table of that level with `groupEntryApply` and shows the name of what was learned. The result screen of the main executable does the same in the real game.

The debug battle loop `battleBenchMainLoop` of `src/ov02/test.c` is a third way in. It runs E.S. battles from a debug menu (`roboBattleStartup`, `roboBattleMainLoop`, `battleShutdown`) and counts wins and losses from `resumeAction`. `battleShutdown` of `src/ov02/battle_state.c` is the end of an E.S. battle: it stops the E.S. script threads, copies the stats back with `calcPara2Org`, removes the E.S. battle actors, destroys the monster record and shuts the sound down. `roboBattleStateReset` of the same file is the long reset list that an E.S. battle runs instead of `battleSceneInit`, and `battleSendCommandAndWait` loads the battle data file (command 0x06020001) and waits for the CD queue. These belong to the E.S. battle, see [E.S. battles](es-battle.md).

## The turn machine

`advanceUpdate` of `src/ov02/battle_advance.c` runs once per frame during step 8 of the chain. It keeps its state in the advance block `gAdvanceBlock` (`AdvanceBlock`, `include/ov02/battle_advance.h`), which other files reach through `advanceBlockGet`.

| Offset | Field | Meaning |
| --- | --- | --- |
| +0x00 | `advanceStatus` | Result of the battle, 0 while it runs (see [How a battle ends](#how-a-battle-ends)) |
| +0x04 | `roundCount` | Number of finished rounds |
| +0x08 | `pending` | Turn step: 0 none, 1 pick the next unit, 2 wait for it to be ready, 3 run its turn |
| +0x0C | `memoryCodeEventScreenDraw` | Command step: 0 none, 1 start the queued commands, 2 poll them, 3 finish the turn |
| +0x10 | `step` | Step of the command menu |
| +0x14 | `scriptWaitStep` | Step of the wait for a script-driven unit |
| +0x18 | `entryKind` | The kind of command chosen in the menu |
| +0x1C | `entryIndex` | Index of the chosen entry in its list |
| +0x20 | `entry` | The chosen command record |
| +0x24 | `target` | The unit whose turn it is |
| +0x28 | `turnEndUnit` | The unit whose turn is being finished |
| +0x2C | `pickedTarget` | Target under the cursor when the command was confirmed |
| +0x30 | `releaseSide` | Set when a side runs away: 1 the party, 2 the enemies |
| +0x34 | `lastEndedUnit` | The unit that ended the last turn, used for the victory voice |
| +0x38 | `blockEntryNumber` | The formation block of the battle |

Each frame `advanceUpdate` does three things in order. It reads the Boost buttons with `advanceBoostInput` (see [Boost](#boost)). It runs the turn step when `pending` is set. It runs the command step when `memoryCodeEventScreenDraw` is set. It then returns 1 when `advanceStatus` holds a result, which ends step 8 of the chain.

The turn step has three stages that fall into each other within one frame when they can. Stage 1, `advanceNextUnit`, takes the next unit from the turn order. When the round is over it first turns all units to the front, counts the round, builds the turn order of the next round and resets the pad. It stores the unit as `target`, sends the script event 4 ("turn in order") for it, and clears its flag 0x2000, so a Defend from its previous turn ends here. Stage 2, `advanceTargetReady`, waits until the unit has no queued unit command left, then resets the menu. Stage 3, `advanceRunCurrentEntry`, plays the turn:

- A unit in Break loses its turn. `contextQueueEnd` queues the end command (kind 9) for it.
- A unit with bit 4 of `targetingFlags` is driven by the battle script. Every enemy gets this bit (and bit 8) when it is created by `unitEnemyCreate`. `advanceScriptWait` sends script event 1 ("its turn") once and waits until the script reports a result with `sbLastResultGet`. The script decides the enemy's command, usually by calling the thinking natives (see [Enemy thinking](#enemy-thinking)).
- Any other unit gets the command menu, unless R1 or R2 is held. Holding R1 or R2 is the Boost input, and the menu pauses while it is held.

When a command is chosen, `advanceEntryEnd` remembers the unit in `turnEndUnit` and `lastEndedUnit` and sets `memoryCodeEventScreenDraw` to 1. The command step then starts the monster command queues (`actionCommandQueueRun`, state 1), polls them until the secondary queue and the slot queue are empty (state 2) and finishes the turn (state 3). `contextFinishAdvance` waits until no unit runs a unit command, counts down the statuses of the unit with `unitStatTurn`, clears the command session, sets `pending` to 1 for the next unit and checks the result with `advanceCheckResult`.

```mermaid
flowchart TD
    A["advanceUpdate (each frame)"] --> B["advanceBoostInput<br/>R1/R2 + square, triangle, circle"]
    B --> C{"pending"}
    C -- 1 --> D["advanceNextUnit<br/>next unit, script event 4"]
    D --> E
    C -- 2 --> E{"advanceTargetReady<br/>unit idle?"}
    E -- yes --> F
    C -- 3 --> F{"advanceRunCurrentEntry"}
    F -- "unit in Break" --> G["queue end command (kind 9)"]
    F -- "script-driven" --> H["script event 1<br/>wait for the script result"]
    F -- "menu-driven" --> I["advanceMenuUpdate<br/>command menu"]
    G --> J["advanceEntryEnd<br/>memoryCodeEventScreenDraw = 1"]
    H --> J
    I --> J
    J --> K{"memoryCodeEventScreenDraw"}
    C -- 0 --> K
    K -- 1 --> L["actionCommandQueueRun"]
    L --> M["poll the queues (2)"]
    M --> N["contextFinishAdvance (3)<br/>status turns, next unit,<br/>advanceCheckResult"]
    N --> O{"advanceStatus set?"}
    K -- 0 --> O
    O -- yes --> P["return 1: the battle is over"]
    O -- no --> Q["return 0"]
```

The command queue that `actionCommandQueueRun` works through is described on [The battle engine](battle-engine.md). For the rules it matters that a command chosen in the menu, a command chosen by the thinking code and the end command all go into the same queue of the unit, and that a turn ends only after every queued command has played and every unit is idle.

## Turn order

### The wait count

The turn order is rebuilt at the start of every round. `battleTurnOrderAddSide` of `src/ov02/battle_turn_order.c` computes a wait count for each targetable unit of a side with `calcWct`, stores it in `turnPriority`, resets `waitWeight` to 1 and adds the unit to the turn table `gBattleUnitTable` (32 entries, `BATTLE_TURN_TABLE_COUNT`). It then sorts the units it added from the lowest wait count to the highest. The unit with the lowest count acts first.

The wait count is:

```
wait = (100 - rollBias) * waitWeight + rnd(8) + 1
```

`rnd(n)` of `src/ov02/battleMapRecord.c` returns a whole number from 0 to n. Three statuses change the result. Status 0x2000 of row 0, or else status 0x100 of row 0, adds half of the wait (the unit is slowed). Status 0x20 of row 1 subtracts half of it (the unit is hastened). With both a slow and a haste status, the two halves cancel.

`rollBias` is the speed stat of the unit (Agility): at 99 the unit has a base wait of 1 per wait weight, at 0 a base of 100. `waitWeight` grows during a round with the commands a unit uses. `unitPayCommandCost` adds the low four bits of the command's `unk_0E` to it, and a unit that falls into Break gets 0xF (15) more. A heavy command or a Break therefore pushes the unit back in the next round's order, and the weight returns to 1 once the next order is built. The random part of 1 to 9 decides between units of nearly the same speed.

### Rounds and the first round

`battleTurnOrderInit` builds the order of the first round from the start mode. In start mode 1 only the party is added, and the enemies are flagged as facing away. In start mode 2 only the enemies are added, and the party faces away. The side that is left out does not act at all in the first round. Mode 4 adds the party and then the enemies, each side sorted on its own, so all party members act before any enemy. Mode 8 would do the opposite. Mode 0 adds both sides at once (side 2 of the unit table) and sorts them together.

Every later round is built by `battleTurnOrderNewRound`, called by `advanceNextUnit` when `battleTurnOrderIsDone` reports that no targetable unit is left in the table and the Boost grid is empty. It always adds both sides together. A unit that is defeated during a round stays in the table but is skipped, because `battleTurnOrderNext` passes over every unit with the untargetable flag 0x8000.

### The Boost grid

Besides the turn table, the order has a small grid `gBoostCells` of 2 by 2 cells. The row of a cell is the side (0 for keys below 18, 1 for enemies). The column is the Boost mode: column 1 is the ordinary Boost that costs one stock, column 0 is a free Boost that only the script native can start. A unit in a grid cell is waiting to act out of turn.

`battleTurnOrderNext` looks at the grid before the table. It checks the cells in the order party column 0, enemy column 0, party column 1, enemy column 1, takes the first unit it finds, clears the cell and inserts the unit into the turn table at the current position, so it acts now and the rest of the order moves down by one. A unit that acts from the grid gets the flag 0x800 of `targetingFlags` for that turn, and the turn order panel gets a cursor value of side times 10 plus column plus 11 (11, 12, 21 or 22). A unit that acts in its normal place has the flag cleared.

```mermaid
flowchart TD
    A["battleTurnOrderNext"] --> B{"any unit in the Boost grid?<br/>party col 0, enemy col 0,<br/>party col 1, enemy col 1"}
    B -- yes --> C["take it, clear the cell<br/>insert it at the counter<br/>flag 0x800"]
    B -- no --> D{"units left in the<br/>turn table?"}
    D -- yes --> E["next unit of the table<br/>clear flag 0x800"]
    D -- no --> F["round over"]
    C --> G{"untargetable?"}
    E --> G
    G -- yes --> A
    G -- no --> H["the unit acts"]
    F --> I["battleTurnOrderNewRound<br/>new wait counts, sort"]
```

The turn order file also holds the virtual pad conversion (`dataVPadSet` turns 14 bits of a virtual pad into real pad bits through `padConvTbl`) and the helpers of the step stack. Both are engine material, see [The battle engine](battle-engine.md).

## Player input

### The command panel

The command panel of a party member is built by `src/ov02/data_vpad.c` and drawn by the battle screen. It has eight lines, each with an id, a name string and a help string:

| Line | Id | Name string | Help string | Command | Usable when |
| --- | --- | --- | --- | --- | --- |
| 0 | 1 | 1 | 2 | Attack | always |
| 1 | 2 | 3 | 4 | Tech attacks | the unit knows a tech attack (a tech flag from 1 to 87 is set) and is not under status 0x200 of row 0 |
| 2 | 3 | 5 | 6 | Ether | the unit knows an ether (an ether flag from 1 to 87 is set) and is not under status 0x400 of row 0 |
| 3 | 4 | 9 | 10 | Special attacks | the unit holds a special attack (an action key from 1 to 53) |
| 4 | 5 | 7 | 8 | Items | a party unit, and the inventory holds an item from 1 to 63 whose ready flags contain 0xA |
| 5 | 6 | 105 | 106 | Defend | always |
| 6 | 7 | 11 | 12 | Change | a party unit with at least one reserve member available |
| 7 | 8 | 13 | 14 | Escape | not in a battle with flag 2, and the acting unit does not face away |

The panel and its lists belong to the engine and the screen, see [The battle engine](battle-engine.md) and [The battle screen](battle-hud.md). The line ids are the menu results that `advanceMainMenuUpdate` turns into menu steps through the table `gPanelLineMenuSteps`, which maps panel ids to menu steps.

### The menu steps

`advanceMenuUpdate` is a state machine on `gAdvanceBlock.step`. Step 0 resets the menu and step 1 is the main panel. Circle on a panel line moves to the first step of that command, cross clears the pending selection. Every command has a list step (where needed) and a target step. Circle confirms with sound 2, cross cancels with sound 6 back to the previous step, and a refused choice plays sound 3.

| Panel id | Steps | Command | List | Entry kind | Queued command kind |
| --- | --- | --- | --- | --- | --- |
| 1 | 3, 4, 5 | Attack | none for party members: the first entry of the unit's key table. Other units choose from a small list | 1 | 1 |
| 2 | 6, 7, 8 | Tech attack | `battleArtsEntryGet` | 2 | 2 |
| 3 | 9, 10, 11 | Ether | `battleEtherEntryGet` | 3 | 3 |
| 5 | 12, 13, 14 | Item | `battleItemRecordGet` | 5 | 4 |
| 4 | 15, 16, 17 | Special attack | `battleSpecialEntryGet`, confirmed only when `unitSpecialAttackUsable` allows it | 4 | 5 |
| 6 | 18 | Defend | none | 6 | 0x1B |
| 7 | 19, 20 | Change | the reserve members | 7 | 6 |
| 8 | 21 | Escape | none | 8 | 7 |
| none | 2 | End of the turn | none | 9 | 9 |

The lists have their own getters: `battleArtsEntryGet` returns tech attacks, `battleEtherEntryGet` ethers, `battleItemRecordGet` items and `battleSpecialEntryGet` special attacks. They read the battle data tables described on [The battle engine](battle-engine.md). The panel ids and the entry kinds are not in the same order: the panel puts the special attacks before the items, the entry kinds put the items last.

When a command is confirmed, one of the `advanceEntryKindSet*` functions sets `entryKind`, and the menu goes to step 2, which adds the end command (entry kind 9) behind it. `advanceFillCommand` turns the entry kind into a `BattleCommand` (`include/ov02/calc_hit.h`): the command kind, the command record, the index of the entry and the picked target. `actionCommandQueueAdd` puts it into the unit's queue. A turn thus always queues the chosen command and then the end command, and the end command (kind 9) makes `advanceMenuUpdate` return 1.

```mermaid
stateDiagram-v2
    [*] --> MainPanel: step 0 and 1
    MainPanel --> AttackTarget: Attack (3, 5)
    MainPanel --> TechList: Tech (6, 7)
    MainPanel --> EtherList: Ether (9, 10)
    MainPanel --> ItemList: Item (12, 13)
    MainPanel --> SpecialList: Special (15, 16)
    MainPanel --> Queue: Defend (18)
    MainPanel --> Reserve: Change (19, 20)
    MainPanel --> Queue: Escape (21)
    TechList --> TechTarget: circle
    EtherList --> EtherTarget: circle
    ItemList --> ItemTarget: circle
    SpecialList --> SpecialTarget: circle
    TechTarget --> TechList: cross
    EtherTarget --> EtherList: cross
    ItemTarget --> ItemList: cross
    SpecialTarget --> SpecialList: cross or not usable
    AttackTarget --> Queue: circle
    TechTarget --> Queue: circle
    EtherTarget --> Queue: circle
    ItemTarget --> Queue: circle
    SpecialTarget --> Queue: circle and usable
    Reserve --> Queue: circle
    Queue --> [*]: command + end command (step 2)
```

A small timer, `gAdvanceMenuTimer`, counts frames while the main panel is open. When it reaches 0x12C (300 frames, five seconds) without input, the camera turns back to the acting unit. Holding up or down sets it to 0x12D (301), past that point, so the camera does not move while the player scrolls. When the timer has passed 300 and the player picks Attack, Escape or the end entry, the pending text event of the panel is ended first.

### Cursor memory

`src/ov02/cursor_memory.c` remembers the cursor of each list for each party member: three rows (one per party slot) of five list modes. Mode 3 is the item list, which is shared by the whole party. The memory works only while `gCursorMemoryOff` is 0. That byte is byte 0x46 of the option block of the save image (`0x004B3786` = `gSaveImage` + 0x46, the field `cursorMemoryOff`), the cursor memory option that the options page of the main menu toggles (see [Save data: Cursor memory](../architecture/save-data.md#cursor-memory)). The value 1, the default, turns the memory off. `advanceEntryEnd` clears the memory of a unit when the setting is off.

## Targets

### Target flags

Every command record (`CombatCommand`, `include/ov02/calc_hit.h`) has a byte of target flags at +0x06. `combatSessionCollectTargets` of `src/ov02/battle_target.c` reads them:

| Bits | Meaning |
| --- | --- |
| 0x03 = 3 | Both sides |
| 0x01 | The user's own side |
| neither | The opposing side |
| 0x04 | The user itself |
| 0x08 | Every unit of the selected side (`ITEM_TARGETS_PARTY`) |
| 0x10 | Defeated units only (revival) |
| 0x40 | Single reaction target (`BATTLE_SLOT_SINGLE_REACTION`): only units with trait 0x10 that do not face away |
| 0x80 | A pair: the picked unit and the unit after it |

The source comment of the function says that bit 1 selects the enemies. The code selects the side of the user: side 1 for an enemy user (key 18 or more) and side 0 for a party user.

When a target was picked and the flags are not 0x08 or 0x80, the picked unit alone is accepted if it fits: the user itself for flag 4, a defeated unit for flag 0x10, a living unit otherwise, and a unit with trait 0x10 that does not face away for flag 0x40. If it does not fit, or when no unit was picked, every unit of the selected side that fits is collected. `combatSessionPickTargets` then cuts the list to one target, keeps two for a pair command, or keeps them all for a command with flag 8.

`unitCanBeTargeted` removes two kinds of units from every target list: units with trait 0x400 and units with the flag 0x4000 of `targetingFlags`. These are units that the scene hides or that a script has taken out of the fight.

### The cursor

The target cursor of the player is kept in `src/ov02/target_queue.c`. Each side has a target queue (`TargetQueue`) of up to nine target units, a cursor, flags and two remembered cursor positions, `lastTargetA` and `lastTargetB`. `targetQueueBuild` fills the queue of the acting unit with the units the chosen command can hit, `targetQueueShow` draws the cursor, and left and right move it with wrap-around and sound 1. `targetQueueCursorTarget` returns the unit under the cursor, which the menu stores as `pickedTarget`.

`targetQueueClear`, which `battleSceneInit` calls, is meant to clear the queues of both sides. It clears queue 0 twice and never clears queue 1. Queue 1 keeps whatever the previous battle left in it until it is filled again.

### Back attacks

`battleUnitPairFlagTest` of `src/ov02/calc_hit.c` marks a hit as a back attack when the target faces away (flag 0x400), or always when the attacker has the flag 0x80 of `targetingFlags`. A back attack skips the hit roll, so it always lands, and adds 25 to the critical score. The mark is kept in the target's flags and passed to the damage display.

## From a choice to a command

### The two kinds of command

Two different records are called "command" in the battle code, and the rules need both.

A queued command (`BattleCommand`, `include/ov02/calc_hit.h`, 0x14 bytes) is what the menu, the thinking code and the scripts put into the command queue of `src/ov02/actionSession.c`: a kind, a pointer to a command record, an argument (the entry number in its list) and a target unit. Its kinds are:

| Kind | Command |
| --- | --- |
| 1 | Attack |
| 2 | Tech attack |
| 3 | Ether |
| 4 | Item |
| 5 | Special attack |
| 6 | Change, a swap with a reserve member |
| 7 | Escape |
| 9 | End of the turn |
| 0x19 | A unit command sent by the thinking code, for example the Boost pose |
| 0x1B | Defend |

A command record (`CombatCommand`, `include/ov02/calc_hit.h`, 0x28 bytes) is one entry of the battle data tables: one attack, tech attack, ether, item or special attack with all its numbers. The rules read these fields:

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| +0x04 | u16 | `readyFlags` | Where an item can be used: 0xA in both bits means usable in battle |
| +0x06 | u8 | `flags` | Target flags (see [Target flags](#target-flags)), bit 0x20 also blocks chains and some motions |
| +0x07 | s8 | `kind` | Record kind: 1 tech attack, 2 ether, 3 item, 4 special attack |
| +0x08 | s8 | `handlerKind` | 0 physical (uses `physAttack` and `physDefence`), 1 ether (uses `magAttack` and `magDefence`), 2 a special action that skips the hit rules |
| +0x09 | s8 | `actionKind` | What the command does: 0 none, 1 damage, 2 heal, 3 revive, 4 add a status, 5 cure, 6 drain |
| +0x0A | u16 | `moveFlags` | Rule flags, see below |
| +0x0C | u8 | `element` | Element mask |
| +0x0D | u8 | `power` | Power of the command, in twentieths |
| +0x0E | u8 | `unk_0E` | Low four bits: the wait weight the command adds. High four bits plus one: the number the result is divided by |
| +0x0F | s8 | `unk_0F` | Accuracy limit of the hit roll |
| +0x10 | s16 | `unk_10` | Break power, the amount added to the target's Break gauge on a hit |
| +0x12 | s8 | `baseCost` | EP cost of a tech attack or ether, Boost stock cost of a special attack |
| +0x14 | s8 | `chance` | Percent chance of its status |
| +0x15 | s8 | `statRow` | Row of its status |
| +0x16 | s32 | `statMask` | Status bits it sets |
| +0x1E | u8 | `unk_1E` | Low four bits: the entry of the key table that a chain continues with, 0 for no chain. High four bits: a fixed placement layout, 0x10, 0x20 or 0x30, that `combatSessionPlaceAndStart` (`src/ov02/combat_session_place.c`) uses instead of the near or far placement. Layout 0x30 sets two targets side by side |
| +0x1F | s8 | `unk_1F` | Motion slot of the command. A nonzero value n makes `unitSetModeMotion` play slot n - 1 of motion table 2 of the unit (`unitSetSlotMode`) instead of the motion of the command mode |
| +0x20 | s8[4] | `values` | Type flags by the target's unit type (tech and special attacks only) |
| +0x24 | u16 | `actionMask` | For an item: the stats it raises |

The command record bits of `moveFlags` that the rules test are: 1 a special action such as Steal (played by `battle_special_action.c`), 2 the command works on EP instead of HP, 4 a special attack whose bonus uses the kill counter, 8 the command works on the Break gauge, 0x10 and 0x20 a kill of a type 0 or type 1 unit raises the kill counter, 0x40 a sure hit, 0x100 never critical, 0x200 the damage is fixed at 666.

### Starting a command

`actionCommandQueueRun` pops one queued command per call and starts it according to its kind. Nothing happens for a unit that has become untargetable. An ether is checked first: under status 0x400 of row 0 the game shows message 0x3F and the unit plays a failed motion, and when `unitEtherUsable` refuses the ether (not enough EP) it shows message 0x40. Ethers, items and special attacks queue four preparation steps of the engine (0xB, 0xA, 0xC, 0xD) before the session starts. Attacks and tech attacks start the session at once.

`actionSessionStart` writes the acting unit and its command record into the combat session `gBattleSessionState` (`CombatSession`, kept by `src/ov02/calc_hit.c` and reached through `battleRecordBlockGet`), picks the targets with `combatSessionPickTargets`, queues the unit motion of the command, rolls the evade reaction of the target (see [Reactions](#reactions)) and sets the outcome of every target with `actionSessionSetOutcomes`, or sets them all to misses when the target evades. It then queues step 3 (the action state machine) and pays the cost of the command with `unitPayCommandCost`.

The other kinds do not open a session. Change queues the swap steps of the engine and swaps the two roster entries with `actionLinkActorToTarget`. Escape sends its command to every living unit of the user's side and shows message 0xD. End of the turn queues the four closing steps described in [After every command](#after-every-command). Defend sends unit command 0x1B to the unit: `unitCmdStartCode7` of `src/ov02/unit_cmd.c` plays motion 7, sets the flag 0x2000 of `targetingFlags` and waits 0x18 frames. The flag stays until the unit's next turn starts.

```mermaid
sequenceDiagram
    participant M as Menu or thinking
    participant Q as Command queue
    participant S as Session
    participant A as actionStateStep
    participant C as calc_hit.c
    M->>Q: command (kind, record, entry, target)
    M->>Q: end command (kind 9)
    Q->>S: actionSessionStart
    S->>S: pick targets, evade reaction roll
    S->>C: calcHit per target (outcome)
    S->>S: unitPayCommandCost
    S->>A: step 3
    A->>C: actionApplyHits: calcHitDmg per hit
    A->>C: calcStatAtk per target
    A->>A: chain, counter or end
    A->>C: actionSessionEnd: calcBoostGain
    Q->>Q: end command: turn end, defeated units, revive
```

### The action state machine

`actionStateStep` of `src/ov02/battle_action_state.c` plays one command. It is step 3 of the secondary queue and runs through six stages, falling into the next stage whenever it can:

1. Stage 0 saves the positions of the units in the session.
2. Stage 1 moves the actor and the camera into place with `combatSessionPlaceAndStart` (placement layouts of `combat_session_place.c`).
3. Stage 2 waits for the previous part of the session to end when this is a chain or a counter.
4. Stage 3 restarts the hit effects of the targets, shows the name of the command over the unit and starts the action block, except for the four special actions 0x41 to 0x44 of record kind 2, which have their own sequence.
5. Stage 4 plays the command. A special action (`moveFlags` bit 1) runs through `battleSpecialActionArm` and `battleSpecialActionUpdate`. Any other command applies its hits with `actionApplyHits` until the motion is done. Then `calcStatAtk` rolls the status of the command on each target, and the status effects of the targets are refreshed.
6. Stage 5 decides what follows: the evade counter when the target evaded, a chain when `combatSessionCanChain` allows one, a counter when `combatSessionCanCounter` allows one, or the end of the session. A chain or a counter goes back to stage 1 with the new roles. The end calls `actionSessionEnd`, which applies the Boost gain, turns all units to the front and ends the text event.

```mermaid
stateDiagram-v2
    [*] --> SavePositions: stage 0
    SavePositions --> Place: stage 1
    Place --> WaitPrevious: stage 2
    WaitPrevious --> ShowName: stage 3
    ShowName --> Play: stage 4
    Play --> Decide: hits done, status rolls
    Decide --> Place: evade counter (phase 3)
    Decide --> Place: chain (phase 1)
    Decide --> Place: counter (phase 2)
    Decide --> [*]: actionSessionEnd
```

The session has a `phase`: 0 for the command itself, 1 for a chain, 2 for a counter and 3 for the counter after an evade. Many rules depend on it, as shown in the next sections.

### Paying for a command

`unitPayCommandCost` runs when the session of a queued command of kind 1 to 5 starts. It looks at the record kind of the command:

| Record kind | Cost |
| --- | --- |
| 1 tech attack | EP from `entryCostGet`, and one use counted |
| 2 ether | EP from `entryCostGet`, and one use counted |
| 3 item | one of the item from the inventory |
| 4 special attack | `baseCost` stock from the Boost gauge of the user's side, one use counted in the growth record and in the counters |

Every command of these kinds also adds the low four bits of `unk_0E` to the user's `waitWeight`, which delays the user in the next round.

`entryCostGet` of `src/ov02/calc_hit.c` returns the `baseCost` of the record. For tech attacks and ethers, a unit with the bonus 0xA/1 (see [Equipment and skill bonuses](#equipment-and-skill-bonuses)) pays half, rounded toward zero, and a unit with the bonus 0xA/2 pays 1. `src/ov02/command_usable.c` decides beforehand whether a command can be chosen at all. `unitCountCommandTargets` counts the targets that `combatSessionCollectTargets` would find. A tech attack (`unitTechAttackUsable`) needs its EP and at least one target, or two for a pair command. An ether (`unitEtherUsable`) needs its EP and one target. A special attack (`unitSpecialAttackUsable`) needs enough Boost stock for its cost and one target. A status command (`unitItemUsable`) needs one target. The menu, the thinking code and the `thinkChk` native all ask these functions.

## Hit and evade

### The outcome of a command

`calcHit` sets the outcome of each target before the motion plays. The outcome decides what the damage display shows and the combat kind decides what the hit does. The combat kind is the low byte of the target's `kindWord`:

| Combat kind | Effect |
| --- | --- |
| 1 | HP damage |
| 2 | HP heal |
| 3 | EP damage |
| 4 | EP heal |
| 5 | Status only, no value |
| 6 | Cure only, no value |
| 7 | HP drain |
| 8 | EP drain |
| 9 | Break gain |
| 10 (0xA) | Break loss |
| 11 (0xB) | No effect |

The high byte of `kindWord` carries flags: 0x100 a critical hit, 0x200 a guarded hit, 0x800 a revival, 0x1000 the target broke on this hit.

By `actionKind` of the command:

- 0 gives kind 1 with outcome 8 (no hit roll).
- 1 (damage) and 6 (drain) roll the hit. With `moveFlags` bit 2 the kind is 3 (EP damage), or 8 (EP drain) for action kind 6. With bit 8 it is 9 (Break gain). Otherwise it is 1 (HP damage), or 7 (HP drain) for action kind 6. For a physical command (`handlerKind` 0) the user's bonuses can turn the attack into a drain: bonus 3/0x10 makes it an EP drain and bonus 3/8 an HP drain.
- 2 (heal) gives kind 4 with bit 2, 0xA (Break loss) with bit 8, or 2. The outcome is 0x11.
- 3 (revive) gives 0x802, an HP heal with the revival flag, and outcome 0x12.
- 4 (add a status) gives kind 5 and 5 (cure) gives kind 6, both with outcome 0x11.

For action kinds 1 and 6 the hit roll gives three results. An evade sets outcome 0xC and kind 0, so the target takes nothing. A guard sets outcome 0xD and the guarded flag 0x200, and a target with the bonus 9/1 then gains the row 1 status that the bonus names. A hit sets outcome 0xB. A back attack skips the roll and always hits.

### The hit roll

`calcHitRate` returns 0 for a hit, 1 for a guard and 2 for an evade. It works in this order:

1. A target at 0 HP, a target in Break and a command with `moveFlags` bit 0x40 are always hit.
2. A target with status 0x10000 of row 1 always evades, unless it cannot evade (trait 8) or the attacker has the bonus 8/0x10. Else a target with status 0x20000 of row 1 always guards, unless it cannot guard (trait 4) or the attacker has the bonus 8/8.
3. The hit value is `hitRate` of the attacker and the evade value is `evadeRate` of the target. Each is raised by half under status 0x100 of row 1 and lowered by half under status 0x2000 or 0x80 of row 0.
4. The critical bias is the attacker's `critRate` minus the target's, clamped to 0 to 99.
5. The roll is `rnd(100) - (hit - evade) - rnd(2 * bias) / 10`, clamped to 0 to 100.
6. The limit is `unk_0F` of the command. An attacker with trait 0x800 adds twice the number of hits it has already landed on this target in the command.
7. When the roll is above the limit, the target evades if `rnd(100)` is below its evade value and it can evade (and the attacker lacks bonus 8/0x10). If it does not evade, it guards when it can guard (and the attacker lacks bonus 8/8).
8. A target that is defending (flag 0x2000 of `targetingFlags`) guards whenever it can guard, even after a good roll.
9. Otherwise the result is a hit.

A low roll is good for the attacker. Accuracy above the target's evasion lowers the roll, and so does a higher critical rate. The limit `unk_0F` is the accuracy of the command: a command with a limit of 100 can never miss on the roll, one with a limit of 0 fails on any roll above 0.

```mermaid
flowchart TD
    A["calcHitRate"] --> B{"target at 0 HP, in Break,<br/>or sure-hit command?"}
    B -- yes --> H["hit (0)"]
    B -- no --> C{"auto evade<br/>row 1 0x10000?"}
    C -- "yes, can evade" --> E["evade (2)"]
    C -- no --> D{"auto guard<br/>row 1 0x20000?"}
    D -- "yes, can guard" --> G["guard (1)"]
    D -- no --> R["roll = rnd(100) - (hit - evade)<br/>- rnd(2 x crit bias) / 10"]
    R --> L{"roll > limit unk_0F?"}
    L -- yes --> M{"rnd(100) < evade<br/>and can evade?"}
    M -- yes --> E
    M -- no --> N{"can guard?"}
    N -- yes --> G
    N -- no --> P
    L -- no --> P{"target defending?"}
    P -- "yes, can guard" --> G
    P -- no --> H
```

## Damage

### Attack and defence values

`calcAtk` takes `physAttack` for a physical command and `magAttack` for an ether command. A special attack (record kind 4) of a unit below key 18 adds a level bonus: 10 times the kill counter level (`slotLevelGet`) when `moveFlags` bit 4 is set, or 5 times the level of that special attack (`specialAttackLevelGet`) otherwise. The result is multiplied by 4. `calcDef` takes `physDefence` or `magDefence` of the target and multiplies it by 3.

The two levels come from `levelFromTally` of `src/ov02/exp_record.c`. The thresholds are 6, 15, 27, 42, 60 and onward, each step 3 larger than the one before. A count below 6 is level 1, 6 to 14 is level 2, 15 to 26 is level 3, and so on, clamped to 1 to 25 (`BATTLE_LEVEL_MAX`). The level of a special attack grows with the number of times it was used, and the kill counter level with the number of kills.

### An attack

`calcDmg` computes the damage of combat kinds 1, 3, 7 and 8 in these steps. Every percentage change is taken from the value at a fixed point of the sequence, so several changes do not multiply each other.

1. Base: `attack * power / 20 - defence`. When it is above 0, `rnd(base / 20)` is added, up to 5 percent more.
2. Type flags (`calcTypeFlags`): the `values` entry of the command for the target's unit type (tech and special attacks only), plus the bonus 0xE of the attacker for that type. Flag 2 adds half, flag 4 adds the damage once more and flag 8 adds it twice more, all from the base. Flag 1 adds 25 to the critical score.
3. The target's resistance by the attacker's type (bonus 2 with the flag of the attacker's unit type) halves the damage. The target's bonus 2/8 against physical commands and 2/0x10 against ether commands removes its percentage.
4. Attacker status 0x4000 of row 1 triples the damage, or else status 0x40 of row 1 adds a quarter.
5. Attacker status 0x2000 of row 0, or 8 for physical and 0x10 for ether commands, removes a quarter.
6. Target status 0x8000 of row 1 removes 90 percent, or else status 0x80 of row 1 removes a quarter.
7. Target status 0x2000 of row 0, or 0x20 for physical and 0x40 for ether commands, adds a quarter.
8. Clamp to 0 to 99999.
9. Element: the target's `resist` entry for the first set bit of the command's element (for element 1 the attacker's bonus 3/1 can give another element) decides: 1 halves, 2 makes it 0, 3 turns it into healing, 4 adds half.
10. Critical hit (see below): doubles the damage and sets the flag 0x100.
11. Combo: when the target's `unk_D8` is 2 or more (it is set by the attack sequences of the E.S. battles), `(n * 5 - 5)` percent is added, with n capped at 20.
12. Guarded: the damage is multiplied by `(50 - bonus)` percent with the target's bonus 2/0x20, or halved.
13. An element 1 attack does nothing to a target with status 0x1000 of row 1, unless the attacker has the bonus 3/1.
14. `moveFlags` bit 0x200 makes the damage exactly 0x29A (666).
15. An EP drain always takes 20 (0x14).
16. For a drain, `calcDrainAmount` computes what the attacker gets: 30 percent of the damage for an HP drain, capped by the target's HP, and the whole amount for an EP drain, capped by the target's EP.

Healing (kinds 2 and 4) is `(attack / 4) * power`, raised by the percentage of the user's bonus 0xC/1. Break gain and Break loss (kinds 9 and 10) are `maxBreak * power / 20` of the target. Kinds 5 and 6 have no value. At the end every result is divided by the high four bits of `unk_0E` plus one, a command that hits several times thus splits its damage, and the result is clamped to -99999 to 99999.

```mermaid
flowchart TD
    A["attack x 4, defence x 3"] --> B["base = attack x power / 20 - defence<br/>+ rnd(base / 20)"]
    B --> C["type flags: +1/2, +1x, +2x"]
    C --> D["target bonuses: type, physical, ether"]
    D --> E["attacker statuses: x3 or +1/4, -1/4"]
    E --> F["target statuses: -90% or -1/4, +1/4"]
    F --> G["clamp 0..99999"]
    G --> H["element: half, none, absorb, +1/2"]
    H --> I["critical x2"]
    I --> J["combo +(n x 5 - 5)%"]
    J --> K["guarded: x (50 - bonus)% or half"]
    K --> L["element immunity, 666, EP drain 20"]
    L --> M["divide by hits, clamp"]
```

### Applying the damage

`calcHitDmg` applies the result of one hit. Kinds 0, 5, 6 and 11 skip it. Otherwise it adds the result to the target's accumulated damage of the command, counts the hit, and moves the target's Break gauge by the Break power `unk_10` of the command, doubled when the attacker has status 0x400 of row 1. Units with trait 0x800 have no Break gauge. `calcHpDmg` then changes HP or EP: damage kinds subtract, heal kinds add, drains subtract from the target and add the drained amount to the attacker, Break gain raises the gauge and Break loss lowers it (not while the target is in Break). HP and EP are always clamped to 0 and their maximum by `calcHp` and `calcEp` of `src/ov02/boost_gauge.c`.

The hit also records the attacker and its command in the target's `mainEntryUnit` and `mainEntryLink`. The drop code uses them to know who defeated an enemy and with what. When the target falls to 0 HP and was not already counted, a command with `moveFlags` bit 0x10 that kills a type 0 unit, or bit 0x20 that kills a type 1 unit, adds 1 to the attacker's kill counter (`skillPoints`, clamped to 999 by `unitKillCountAdd`) and marks the target with the flag 0x40.

`calcHitStateStep` marks the target state after the hit. A target that is now in Break gets the state 2, the flag 0x1000 in its kind word, and 15 more wait weight. A target at 0 HP gets the state 2 and loses the guarded flag.

### Critical hits

`calcCritRoll` decides a critical hit for each damage hit. There is none when the command has `moveFlags` bit 0x100 or when the hit was guarded. The critical score is the attacker's `critRate` plus `rnd(10)`, minus the target's `critRate` plus `rnd(10)`. It gains 25 when the target is in Break, 25 for a back attack and 25 for type flag 1 of the command. Status 0x800 of row 1 on the attacker sets it to 100. The hit is critical when the score is at least `rnd(100)`. A critical hit doubles the damage and adds one step to the Boost gain.

## Break

The Break gauge of a unit is `breakAmount`, from 0 to `maxBreak`. Hits raise it by the Break power of the command, special commands of kind 9 raise it by a share of `maxBreak`, and kind 10 and the Break recovery status lower it. `calcBreak` of `src/ov02/calc_hit.c` adds to the gauge and clamps it. It does nothing for units with trait 0x800 and for units under status 0x2000 of row 1, which protects them from Break.

When the gauge reaches `maxBreak`, `calcBreak` sets status 1 of row 0, the Break status, with the turn count of that status in the status table. `unitIsBroken` is true for a targetable unit with this status. A unit in Break:

- loses its turns: `advanceRunCurrentEntry` queues only the end command for it,
- is always hit, without a hit roll,
- adds 25 to the critical score of every hit on it,
- cannot counter, evade-react or Boost,
- loses no Break from Break loss commands,
- gets 15 more wait weight from the hit that broke it, so it acts late in the next round.

The Break status counts down at the end of the unit's turns like every status (see [Duration](#duration)). When it reaches 0, `calcStatTurn` resets `breakAmount` to 0 and queues unit command 9, the recovery motion. A fresh Break also helps the Boost gauge: when the target's Break counter equals the full Break duration, the hit that caused it gains one more Boost step.

```mermaid
stateDiagram-v2
    [*] --> Normal
    Normal --> Normal: hit, breakAmount += Break power
    Normal --> Broken: breakAmount reaches maxBreak<br/>status 1 of row 0 set
    Broken --> Broken: turn skipped, always hit,<br/>+25 critical score
    Broken --> Normal: status turns run out<br/>breakAmount = 0, unit command 9
    Normal --> Protected: status 0x2000 of row 1
    Protected --> Normal: status ends
```

## Boost

### The Boost gauges

The battle has two Boost gauges, `gBoostGaugeTable[2]` in `src/ov02/boost_gauge.c`: gauge 0 for the party (keys below 18) and gauge 1 for the enemies. Each has three fields: `maxStock`, `stock` and `progress`. Progress fills from 0 to 100 (`BOOST_PROGRESS_PER_STOCK`), and every full 100 becomes one stock. Progress stays at 0 while the gauge is at its maximum stock.

`boostGaugeUpdateMax` sets the maximum when the units are placed: 3 (`BOOST_STOCK_BASE`), plus the bonus 0xF/1 of every unit of the side, clamped to 0 to 9 (`BOOST_STOCK_LIMIT` minus one). A stock above the new maximum is cut and its progress cleared. `boostGaugeAddStock` adds or removes stock with the same clamps, and keeps the progress only while the gauge is below its maximum after a gain, or still has progress below 100 after a loss.

The party gauge carries over from battle to battle. `boostGaugeSave`, called by the teardown, stores its stock and progress in `gSavedBoostStock` and `gSavedBoostProgress`, and `boostGaugeTableInit` puts them back at the start of the next battle. They are reset to 0 only by `battleInit` at a full reset of the game.

### Gaining Boost

`calcBoostGain` runs for every target when a session ends. It gives Boost only for damage commands (`actionKind` 1) that are not special attacks and not special actions, and only when the target took more than 0 in total. The multiplier starts at 1, or at 3 with status 0x200 of row 1 on the attacker. It gains 1 for a critical hit and 1 when the hit broke the target fresh. The gain is 20 times the multiplier, halved when the hit was guarded. It goes to the attacker's gauge. In phase 3, the counter after an evade, the same amount is also taken from the target's gauge.

A normal hit is thus worth a fifth of a stock, a critical hit or a fresh Break two fifths, and a critical hit that breaks three fifths. `actionSessionEnd` plays sound 0x21 for the gain, or 0x22 when the gauge is at its maximum.

A battle with flag 8 gives the party a head start. `battleStartBoostAward` of `src/ov02/battle_roster.c` rolls `rnd(100)`, a number from 0 to 100: below 81 gives 1 stock, 81 to 95 gives 2, and 96 or more gives 3. The award is shown on the screen at the first turn.

### Boosting

Boost lets a unit act out of turn. During any turn, the player holds R1 or R2 and presses square, triangle or circle for party slot 0, 1 or 2. `advanceBoostInput` checks the unit with `calcBoostChk` in column 1:

- the unit exists, is targetable, is not in Break,
- it has neither the flag 0x1000 nor the flag 0x400 (facing away) in `targetingFlags`,
- it is not under status 0x800 of row 0, which blocks Boost,
- the scene is not busy (`scenePollStatus`),
- its side's grid cell for the column is empty,
- for column 1, its gauge has at least one stock.

When the check passes, `unitBoostApply` stores the unit in the grid cell, which takes one stock for column 1, plays effect 0x12 of the battle effect category and sound 0x20, and the Boost counter of the battle records is raised. Otherwise sound 3 plays. The unit then acts as soon as the current turn ends (see [The Boost grid](#the-boost-grid)). Only one unit per side can wait in each column, so a second Boost of the same side has to wait until the first has acted.

Enemies Boost too. `unitRollBoost` and `unitRollChanceApply` of `src/ov02/battle_boost_roll.c` roll a percentage and Boost the unit when `calcBoostChk` allows it, `unitRollBoost` also sends the Boost pose (queued kind 0x19 with argument 0x1E). `unitRollBoostByEntry` reads the kind bits 0xF00 of the enemy's short entry: 0x400 rolls 20 percent and 0x500 rolls 50 percent. The thinking code rolls 10, 20 or 30 percent from the enemy's AI flags (see [Enemy thinking](#enemy-thinking)). The battle script can also Boost a unit in either column with the `boost` native, test the conditions with `boostChk`, and ask with `boostAct` whether a unit is acting from a Boost (its flag 0x800).

```mermaid
sequenceDiagram
    participant P as Player
    participant A as advanceBoostInput
    participant T as calcBoostChk
    participant G as Boost grid
    participant O as Turn order
    P->>A: hold R1 or R2, press square, triangle or circle
    A->>T: party slot 0, 1 or 2, column 1
    T-->>A: allowed
    A->>G: unitBoostApply: cell (side 0, column 1)
    G->>G: stock - 1, effect 0x12, sound 0x20
    O->>G: battleTurnOrderNext after the current turn
    G->>O: insert the unit at the counter, flag 0x800
```

### Special attacks

A special attack is a command of record kind 4, chosen on the Special line of the panel. It costs `baseCost` stock of the user's Boost gauge, paid when the session starts. `unitSpecialAttackUsable` refuses it at the target step when the stock is too low. It gains no Boost itself. Its attack gets the level bonus described in [Attack and defence values](#attack-and-defence-values), and every use raises the use count of that special attack in the unit's growth record (`specialAttackUseCountIncrement`, clamped to 999), which raises its level. A defeat by a special attack is a Finish Strike and raises the rewards by half (see [Drops](#drops)).

## Reactions

After a command, three reactions can follow. All three are rolled in `src/ov02/calc_hit.c` and need a skill or equipment bonus of kind 7 on the reacting unit.

The evade reaction (`combatSessionTargetEvades`) is rolled when the session starts. The target needs the bonus 7/1, must not face away, must not be in Break, and the command must be a damage command (`actionKind` 1) without the target flags 0x68 (single reaction, all, or 0x20). When the target's counter entry is a single reaction command, the attacker must allow single reactions. The chance is 10 percent (100 with status 0x80000 of row 1), plus the target's bonus 7/8, minus 100 when the attacker has the bonus 8/1. When it succeeds, every hit of the command misses, and after the motion the target counters with entry 1 of its key table (phase 3).

The chain (`combatSessionCanChain`) lets the attacker follow up. It needs the attacker's bonus 7/4, a chain entry in the low four bits of the command's `unk_1E`, a phase other than 3, no target flags 0x28 on the command, a target hit with kind 1, 3 or 11 that is still alive, and the single reaction test on the chain command. The chance is 30 percent (0 when the target has the bonus 8/4), plus the attacker's bonus 7/0x20. The chain command is the key table entry named by `unk_1E`, minus one (phase 1).

The counter (`combatSessionCanCounter`) lets the target strike back. It needs a target that is alive, faces the attacker, is not in Break and has the bonus 7/2, phase 0, no target flags 0x68, a hit of kind 1 or 3, and the single reaction test on the target's counter entry. The chance is 25 percent (100 with status 0x40000 of row 1), plus the target's bonus 7/0x10, minus 100 when the attacker has the bonus 8/2. The counter command is entry 2 of the target's key table (phase 2).

`combatSessionSetupCounter` swaps the roles for a counter. The attacker and the target exchange their units, facings and positions, the old target's command queue is reset, and the new attacker queues the command of the chosen key table entry against the old attacker. Because a counter is only rolled in phase 0, a counter never answers a counter or a chain. A chain can follow a counter or another chain, which lets a skilled unit counter and then chain. Nothing follows the counter after an evade, because a chain is refused in phase 3.

```mermaid
flowchart TD
    A["Command starts"] --> B{"evade reaction?<br/>target 7/1, 10%"}
    B -- yes --> C["all hits miss"]
    B -- no --> D["hits land"]
    C --> E["target counters<br/>key entry 1, phase 3"]
    D --> F{"chain?<br/>attacker 7/4, 30%"}
    F -- yes --> G["attacker chains<br/>key entry unk_1E - 1, phase 1"]
    F -- no --> H{"counter?<br/>target 7/2, 25%, phase 0"}
    H -- yes --> I["target counters<br/>key entry 2, phase 2"]
    H -- no --> J["session ends, Boost gain"]
    E --> J
    G --> F
    I --> F
```

## Status effects

### Two rows of 32

A unit has two rows of 32 statuses. Row 0 holds the bad statuses and row 1 the good ones. The `byBit` array of the stat block keeps the remaining turns of each one, and a status is active while its count is above 0. `calcStatGet(unit, row, mask)` returns the count of the first bit of `mask`, `calcStatSet` starts every bit of a mask, `calcStatReset` clears them and `calcStatRowMask` returns all active bits of a row as one word. The names and help texts of the statuses and their durations come from the status table of the battle data: `battlePairEntryGet(row, bit)` returns a `StatRowRecord` with a name offset, a help offset and `turns`. `statCodeFromIndex` turns a status number into a text code by adding 0x7A.

The meaning of each bit follows from the code that tests it. The names below describe that effect. The game's own names are in the status table, which is data.

| Row 0 bit | Effect in the code |
| --- | --- |
| 0x0001 | Break: the unit loses its turns, is always hit and is easier to hit critically |
| 0x0002 | Provoke: the enemy thinking attacks the unit stored in `linkedUnit` (the one that inflicted it) with its attack 0 |
| 0x0004 | Poison: loses a fifth of its maximum HP at the end of its turns |
| 0x0008 | Physical attack down: physical damage dealt falls by a quarter |
| 0x0010 | Ether attack down: ether damage dealt falls by a quarter |
| 0x0020 | Physical defence down: physical damage taken rises by a quarter |
| 0x0040 | Ether defence down: ether damage taken rises by a quarter |
| 0x0080 | Accuracy and evasion down by half |
| 0x0100 | Slow: the wait count grows by half |
| 0x0200 | Tech attacks sealed: the Tech line of the panel is off |
| 0x0400 | Ether sealed: the Ether line is off, and a queued ether fails with message 0x3F |
| 0x0800 | Boost sealed: `calcBoostChk` refuses the unit |
| 0x1000 | Countdown: at the end of each turn a random status from row 0 is added, and when the count reaches 1 the unit vanishes |
| 0x2000 | A heavy weakening of non-type-0 units: all four damage modifiers of rows 0x08 to 0x40, the halved accuracy and evasion and the slower wait at once |
| 0x4000 | Not used in character battles: `battleUnitApplyFlagDamage` would take 40 percent of the maximum HP on its last turn, but nothing calls it |
| 0x8000 | Recoil: at the end of its turn the unit takes the HP damage it dealt with its own attack |

| Row 1 bit | Effect in the code |
| --- | --- |
| 0x000001 | Auto-revive with half HP after falling |
| 0x000002 | Auto-revive with full HP after falling |
| 0x000004 | Regeneration: heals a tenth of the maximum HP at the end of its turns |
| 0x000008 | EP regeneration: a twentieth of the maximum EP |
| 0x000010 | Break recovery: the Break gauge falls by a sixth of its size |
| 0x000020 | Haste: the wait count falls by half |
| 0x000040 | Damage dealt up by a quarter |
| 0x000080 | Damage taken down by a quarter |
| 0x000100 | Accuracy and evasion up by half |
| 0x000200 | Boost gain tripled |
| 0x000400 | Break power doubled |
| 0x000800 | Every hit is critical |
| 0x001000 | Immune to element 1 |
| 0x002000 | Immune to Break |
| 0x004000 | Damage dealt tripled |
| 0x008000 | Damage taken down by 90 percent |
| 0x010000 | Always evades |
| 0x020000 | Always guards |
| 0x040000 | Always counters |
| 0x080000 | Always evade-reacts |
| 0x100000 | Physical attack +5 at the end of each turn |
| 0x200000 | Ether attack +5 at the end of each turn |
| 0x400000 | Physical defence +5 at the end of each turn |
| 0x800000 | Ether defence +5 at the end of each turn |

The four "+5" statuses change the stat block itself, so their effect stays until the end of the battle, after the status has run out.

### Inflicting a status

`calcStatAtk` of `src/ov02/battle_scene.c` rolls the status of a command once per target, after the hits. It skips special actions (`handlerKind` 2), targets whose hit was evaded and targets at 0 HP. A cure command (`actionKind` 5) clears the statuses of its mask instead. A command without its own status can still give one through equipment: a normal attack of a unit with the bonus 3/2 gives the row 0 status named by the bonus at 100 percent, and any command of a unit with the bonus 3/4 gives the row 1 status named by that bonus at 100 percent.

For a row 0 status the target's defences apply. A target whose immunity mask `unk_24` covers the status is not affected at all, and the screen shows the "no effect" reaction. A target whose resistance mask `unk_28` covers it halves the chance. For status 2 (Provoke) the target's `unk_15` is subtracted from the chance. The chance is then clamped to 0 to 100 and rolled with `battleRollPercent`, which succeeds when the chance is at least `rnd(99) + 1`. A successful Provoke also stores the attacker's slot in `linkedUnit`. The battle script can change the immunity mask with the native `statBadProtect`.

`calcStatSetBit` has its own guards:

- Status 0x2000 of row 0 cannot be set on a unit of type 0.
- Countdown (0x1000) is not restarted while it runs, and it is resisted with the unit's `gaugePercent` as the chance. Items raise that value up to 100, which makes the unit immune.
- No status at all can be set on a unit whose E.S. mode is running (`modeNumber` and `activeMode` both above 0).
- Status 0x4000 of row 0 is not restarted while it runs.

A status that is set again while it runs starts over with its full duration.

### Duration

`calcStatTurn` counts every active status of a unit down by one at the end of that unit's own turn. A status with 3 turns therefore lasts for three turns of the affected unit, however many turns the other units take in between. When the Break status runs out, `breakAmount` returns to 0 and the unit plays its recovery motion. The status effects on the model are refreshed after each count.

```mermaid
stateDiagram-v2
    [*] --> Rolled: calcStatAtk after the hits
    Rolled --> Immune: unk_24 covers it
    Rolled --> Active: roll succeeds<br/>byBit = turns of the status table
    Rolled --> [*]: roll fails
    Active --> Active: end of the unit's turn<br/>drains, regeneration, count - 1
    Active --> Cured: cure command or item
    Active --> [*]: count reaches 0
    Cured --> [*]
    Immune --> [*]
```

### Curing

A cure command clears the statuses of its mask. An item with the class flag 8 does the same through `battleSlotApply`. The enemy thinking only cures units that have a row 0 status other than Break, so it never "cures" Break.

## Equipment and skill bonuses

Many rules ask whether a unit has a bonus. `unitPoolBonusGet(unit, kind, subflags, &value)` of `src/ov02/item_pool_bonus.c` answers. It looks at bonus entries of the pool table (`battleSkillEntryGet`), each with a kind, flags and a value, and collects them from different places depending on the unit:

| Unit | Where its bonuses come from |
| --- | --- |
| Characters, keys 1 to 12 | the four bonus entries of each of the three accessories, and every learned skill (flags 1 to 119 of the growth record, whose numbers are pool entries) |
| E.S., keys 13 to 17 | the four bonus entries of each of the ten disks |
| Enemies, keys 18 and up | the three `extraEntries` of the stat block |

An entry matches when its kind is the asked kind and its flags share a bit with `subflags`. The values of the matches are combined: kinds 3, 4, 5, 9 and 14 combine them as bits (status masks and element masks), the other kinds add them up (percentages). The function returns whether any entry matched. Throughout this page a bonus is written as kind/subflag. The rules use these:

| Bonus | Effect |
| --- | --- |
| 2 / type flag | Halves the damage from attackers of that unit type |
| 2 / 8 and 2 / 0x10 | Lowers physical or ether damage taken by the value in percent |
| 2 / 0x20 | Guarded damage becomes (50 - value) percent instead of half |
| 3 / 1 | Replaces element 1 of the user's commands with the value, and lets element 1 pass through immunity |
| 3 / 2 | Normal attacks give the row 0 status of the value |
| 3 / 4 | Commands give the row 1 status of the value |
| 3 / 8 and 3 / 0x10 | Physical attacks drain HP or EP |
| 6 / 1, 6 / 2, 6 / 4, 6 / 8 | Raise the money, experience, skill points and item chance of the enemies the unit defeats, in percent |
| 7 / 1 and 7 / 8 | Evade reaction and its extra chance |
| 7 / 2 and 7 / 0x10 | Counter and its extra chance |
| 7 / 4 and 7 / 0x20 | Chain and its extra chance |
| 8 / 1, 8 / 2, 8 / 4 | Stops the target's evade reaction, counter and chain |
| 8 / 8 and 8 / 0x10 | Prevents the target from guarding or evading |
| 9 / 1 | A guard gives the row 1 status of the value |
| 0xA / 1 and 0xA / 2 | Halves the EP cost, or makes it 1 |
| 0xC / 1 and 0xC / 2 | Raises healing done, or healing received from items, in percent |
| 0xE / type flag | Adds damage type flags against that unit type |
| 0xF / 1 | Raises the maximum Boost stock of the side |

The learned skills are the flags of the growth record, so the bonuses of a character grow as it learns skills on the skill board of the main menu (see [Party and growth](party-and-growth.md)).

`src/ov02/battle_unit_equip.c` applies the rest of the equipment to the stat block. Weapons change the stats by the differences of their weapon template, armor by its profile, the E.S. frame sets the maximum HP and the generator the maximum EP. A change is a `StatDelta` of one of nine kinds. `entryWearsDefaultArmor` checks the armor letters 'A' to 'J', `entryArmorModelGet` picks the armor model for keys 1, 5 and 6, and `saveProgressIsLate` tells the sound code whether the story has reached the later tiers 2 or 3. The equipment screens are on [Party and growth](party-and-growth.md).

## E.S. stats in character code

The E.S. keys 13 to 16 combine the stats of their pilots. `battleEntryApplyKeyFixup` of `src/ov02/calc.c` adds the physical and ether attack and defence of two pilot keys to the E.S. entry, or the single pilot's value plus half of it when the E.S. has one pilot. The pairs are: key 13 with keys 7 and 6, key 14 with keys 3 and 4, key 15 with keys 5 and 1, and key 16 with key 2 alone. Attack and defence are clamped to 0 to 999. The accuracy, evasion, speed and critical rate of the first pilot are added and clamped to 0 to 99, and the E.S. takes the level of the first pilot. The skill flags of the first pilot whose pool entry has an odd `physAttack` field are copied to the E.S. growth record, which reads as "skills that also work in an E.S.". The E.S. battle itself is described on [E.S. battles](es-battle.md).

## Enemy thinking

### Script turns

Enemies are driven by the battle script. Every enemy has bit 4 of `targetingFlags`, so `unitScriptEventSend` of `src/ov02/battle_think.c` sends it messages on the script thread named "think": kind 4 when its turn comes up in the order, kind 1 when it must choose a command, and kind 2 when it is hit (with the attacker's slot and the command). The script thread named "mainLoop" gets value messages from `sbThreadPostValue`, such as value 3 when the units are placed. The scripts and the VM are described on [The SB virtual machine](../scripting/sb-vm.md).

The script chooses a command with the `bat` natives. `thinkG` runs the built-in rules of `unitThinkStart` for a unit. `thinkSet` queues a command the script chose itself (kind, entry and target), checked by `unitCommandUsable`, or the Provoke attack when the unit is provoked. `thinkDmgG` runs `unitThinkBoost`, the Boost roll of an enemy by its short entry. Each of them ends with `thinkSendEnd`, which queues the end command and reports the result that `advanceScriptWait` is waiting for.

### The built-in rules

`unitThinkStart` hands the decision to the E.S. code in an E.S. battle. Otherwise a party unit attacks a random target with its attack 0 (`unitThinkParty`), which is what a character under script control does, and an enemy follows `unitThinkEnemy`.

`unitThinkEnemy` reads the AI flags of the enemy, the first halfword of its short entry (`battleEnemyFlagsGet`). A provoked enemy attacks the unit in `linkedUnit` with attack 0, or a random target when that unit is gone, and ignores everything else. Otherwise the flags pick three things:

| Flag bits | Value | Meaning |
| --- | --- | --- |
| 0x00F | 1 | Command list read from the last entry down |
| 0x00F | 3 | Escape (queued kind 7) when below half HP, else as 1 |
| 0x00F | other | Command list read from the first entry up |
| 0x0F0 | 0x10 | Targets: 20 percent highest HP, 30 percent random, 50 percent highest Break |
| 0x0F0 | 0x20 | Targets: 10 percent random, 20 percent highest Break, 50 percent most usable ethers, 20 percent lowest HP |
| 0x0F0 | 0x30 | Targets: 20 percent highest Break, 30 percent most usable ethers, 50 percent lowest HP |
| 0x0F0 | other | Targets: 30 percent random, 70 percent highest HP |
| 0xF00 | 0x100, 0x200, 0x300 | Boost with a chance of 10, 20 or 30 percent |
| 0xF00 | 0x400, 0x500 | Boost with 20 or 50 percent, through `thinkDmgG` |

The target pickers of `src/ov02/battle_target_pick.c` look at the side the command aims at: highest or lowest HP, highest or lowest Break gauge, the unit with the most ethers it could cast now (`targetPickMostSlots`, a way to find the healer), the last unit in Break and the last unit at a quarter of its HP. A picker that sets a target itself stops the target rule.

### Picking a command

`unitPickActionAscending` and `unitPickActionDescending` of `src/ov02/battle_action_pick.c` first try the support rules of `unitPickHealSlot`, in this order, each with its own roll:

1. A healing ether on an ally at a quarter of its HP or less, 50 percent.
2. A buff ether on an ally that does not have its status yet, 25 percent.
3. A cure ether on an ally with a row 0 status other than Break, 25 percent.
4. A debuff ether on a party member that does not have its status yet, 25 percent.

If none of them fires, the enemy lists the entries of its key table (up to seven attacks) it can pay for with its EP, and the ethers of its `entryNumbers` that deal damage or drain. With no such ether, or on a 50 percent roll, it attacks, otherwise it casts. The choice within a list uses `triangularRoll`: attempt k succeeds with k times 100 / T percent, where T is the triangular number of the list length, and attempt k picks entry n - k. With three entries the first one listed is chosen 56 percent of the time, the second 28 percent and the third 16 percent. The ascending rule therefore prefers the first attacks of the key table, and the descending rule the last ones.

```mermaid
flowchart TD
    A["unitThinkEnemy"] --> B{"provoked?"}
    B -- yes --> C["attack 0 on linkedUnit"]
    B -- no --> D{"AI flags & 0xF"}
    D -- "3 and HP below half" --> E["escape"]
    D -- other --> F["unitPickHealSlot<br/>heal 50%, buff 25%,<br/>cure 25%, debuff 25%"]
    F -- "none" --> G["list affordable attacks<br/>and damage ethers"]
    G --> H{"ethers and 50% roll?"}
    H -- yes --> I["ether by triangularRoll"]
    H -- no --> J["attack by triangularRoll"]
    I --> K["target rule (AI flags & 0xF0)"]
    J --> K
    F -- "picked" --> L
    K --> L["Boost roll (AI flags & 0xF00)"]
    L --> M["thinkDispatch: queue the command"]
```

### The bat natives

`batNativesRegister` of `src/ov02/formation_records.c` registers the native module of the battle scripts, the table `gBatNativeTable` of 60 natives plus an end marker. The table is the whole battle script interface. The natives that touch the rules are:

| Native | Arguments | Effect |
| --- | --- | --- |
| `thinkG` | unit | Run the built-in thinking |
| `thinkDmgG` | unit | The Boost roll of an enemy |
| `thinkSet` | unit, kind, entry, target | Queue a chosen command |
| `thinkChk` | 3 | Whether a command is usable |
| `tgtGet` | 2 | Pick a target by one of the pickers |
| `tgtBicGet`, `tgtBicOnlyChk` | 3, 2 | Find a unit, test whether a side has only it |
| `unitParaGet`, `unitParaSet` | 2, 3 | Read or write a stat by field id |
| `tecParaGet`, `partyParaGet` | 2, 2 | Read values of a command and of the party |
| `partyParaSet` | 3 | Write a field of a Boost gauge (`boostGaugeSetField`) |
| `statGet`, `statSet`, `statClr` | 2, 3, 3 | Read, set or clear statuses |
| `statBadProtect` | 3 | Set or clear bits of the immunity mask |
| `boost`, `boostChk`, `boostAct` | 2, 2, 1 | Boost a unit, check it, ask whether it acts from a Boost |
| `spAdd` | 2 | Add skill points |
| `rnd` | 1 | A random number |
| `liveGet` | 1 | Number of living units of a side |
| `eneSet` | none | Number of the formation block |
| `learnSPset` | 1 | Teach special attacks by stage: index 1 and 2 give each of the E.S. keys 13 to 16 a new special attack and raise their mode number to 2 or 3, index 3 gives key 2 special attack 6 and index 4 gives key 5 special attack 15 |
| `learnElset` | 1 | Teach one of the ethers 0x41 to 0x44 (the model change ethers, see [Special actions](#special-actions)) to keys 1 to 7 at once |

The others drive the pad (`VPadEnable`, `VPadDisable`, `VPadSet`), messages and the tutorial (`msgOn`, `msgOff`, `msgOpen`, `msgWait`, `msgClose`, `tutorial`, `showCursor`, `hideCursor`), the look of the battle ground (`setFog`, `batInitLight`, `setLight`, `mapAngle`, `mapColor`, `mapFieldType`, `scale`, `rainLoad`, `rainLoadWait`, `rain`, `rainOff`), sound (`sndMode`, `bgm`, `adxPlay`, `adxWait`), captions, faces, parts, cinema mode and motions (`caption`, `captionWait`, `faceSet`, `partsHide`, `partsShow`, `cinemaOn`, `cinemaOff`, `motSet`, `motGet`). The field ids of `unitParaGet` and `unitParaSet` (`unitParaFieldGet` and `unitParaFieldSet`) are 0 to 23: maximum HP, maximum EP, physical attack, physical defence, ether attack, ether defence, accuracy, evasion, speed, critical rate, HP, EP, key, `currentPoints`, mode number, active mode, Break gauge, maximum Break, level and the five element reactions. The full list of natives is on [Script natives](../scripting/natives.md).

## After every command

The end command (queued kind 9) that follows every turn queues four steps of the secondary queue, in this order: step 6 `battleTurnEndUpdate`, step 5 `battleExecDead`, step 7 `battleReviveQueueWait` and step 4 `battleReviveQueueTryClose`. All four live in `src/ov02/battle_action_state.c` and run after the unit's command and its reactions are over.

### End-of-turn effects

`battleTurnEndUpdate` works on the unit whose turn ends, when it has any status. It waits until the unit's commands are done, then applies `unitTurnEndDrains` of `src/ov02/battle_stat_flags.c`:

1. Recoil (row 0 0x8000): when the unit's own attack hit with HP damage, it takes its `lastDamage`.
2. Poison (row 0 4): a fifth of its maximum HP.
3. Regeneration (row 1 4): a tenth of its maximum HP is subtracted from the damage.
4. EP regeneration (row 1 8): a twentieth of its maximum EP is added.
5. Break recovery (row 1 0x10): a sixth of `maxBreak` is taken off the Break gauge.
6. The four +5 statuses raise their stat.
7. The HP total is applied, but never below 1 HP: damage from statuses cannot defeat a unit. The number is shown on the unit with `unitShowTurnDamage`, with display mode 0 for HP, 1 for EP and 2 for Break.
8. Countdown (row 0 0x1000): at count 1 the unit gets unit command 0x18 and vanishes, otherwise it gains a random status from the list 8, 0x10, 0x20, 0x40, 0x80 and 0x100 (`gRandomStatMasks`, picked with `rnd(5)`, so each of the six has the same chance).

When the countdown is at 2 or more, the remaining count is shown as message 0x6A plus the count, the camera turns to the unit and it plays unit command 0x19 with code 0x3C. The statuses themselves count down only later, in `contextFinishAdvance`, so a status lasting one turn still acts at the end of the turn in which it was set.

### Defeated units

`battleExecDead` looks at every targetable unit at 0 HP. It rolls the drops of the unit (`unitRollDrops`, see [Drops](#drops)), queues unit command 0xE (the defeat motion), marks the unit untargetable and busy, clears its panel and removes it from the Boost grid. From this moment the unit is skipped by the turn order, the target lists and the result checks. A party member at 0 HP stays on the field as a defeated unit, which revival commands (target flag 0x10) can bring back.

### Auto-revive

`battleReviveQueueWait` waits until every unit with one of the two revive statuses is done with its commands, then calls `battleUnitsAutoRevive`. Every defeated unit with status 2 of row 1 comes back with its full maximum HP, and every one with status 1 of row 1 with half of it. The revive status is cleared, the untargetable flag removed, and the healing is shown with display mode 3 (the revival number). Because this step runs after `battleExecDead` and before the result check, a party that falls completely but has a revive status on one member does not lose. An enemy with a revive status has already given its drops when it falls, and `unitRollDrops` has no guard against a second time, so it gives them again when it falls once more.

`battleReviveQueueTryClose` finally waits until no unit is busy and clears the pending flag.

```mermaid
flowchart TD
    A["end command (kind 9)"] --> B["step 6 battleTurnEndUpdate<br/>recoil, poison, regeneration,<br/>Break recovery, +5 stats, countdown"]
    B --> C["step 5 battleExecDead<br/>drops, defeat motion, untargetable"]
    C --> D["step 7 battleReviveQueueWait<br/>auto-revive full or half"]
    D --> E["step 4 battleReviveQueueTryClose"]
    E --> F["contextFinishAdvance<br/>status counts - 1<br/>advanceCheckResult"]
```

## How a battle ends

`advanceCheckResult` runs at the end of every turn. It sets `advanceStatus` from the units that are left and from `releaseSide`:

| Status | Constant | When | Meaning |
| --- | --- | --- | --- |
| 0 | none | both sides have living units | the battle goes on |
| 1 | `ADVANCE_STATUS_VICTORY` | side 1 has no living unit | victory |
| 2 | `ADVANCE_STATUS_DEFEAT` | side 0 has no living unit | defeat |
| 3 | `ADVANCE_STATUS_ESCAPED` | `releaseSide` is 1 | the party escaped |
| 4 | `ADVANCE_STATUS_ENEMIES_FLED` | `releaseSide` is 2 | the enemies fled |

The checks run in this order, so a later one wins: when both sides fall in the same turn, the result is a victory, and an escape overrides both. `releaseSide` is set by the fade-out unit command (`unitCmdFadeOut` of `src/ov02/unit_cmd.c`) that an escape plays on the units of the escaping side. An escape also resets the event flags. The battle counters use the same constant `ADVANCE_STATUS_ESCAPED` for status 3 (`include/main/battle_shared.h`).

When `advanceUpdate` reports a status, step 9 of the chain waits until all units are idle and calls `advanceQueueResultMotion`:

- After a victory every living party unit plays unit command 0x10, the victory pose, or command 8 in a scripted battle. Outside scripted battles the unit that ended the last turn speaks its victory line (sound kind 2). When that unit has fallen or is under countdown, the first other living party unit without countdown speaks instead.
- After a defeat every living enemy plays unit command 0x19 with code 0x96 and then command 9.

The camera move and the pad task stop. A normal battle waits until the motions are done, or until circle or cross is pressed after a victory. A scripted battle waits 60 frames and runs its scratchpad commands. `battleStepRelease` stores `advanceStatus` in `resumeAction` of the thread block, and the field passes it to the waiting script through `gameResetSlotAndResume` of `src/main/gameScene.c`, which posts message 3 with the result. What the field does with each result is described on [The field](field.md).

```mermaid
stateDiagram-v2
    [*] --> Running
    Running --> Victory: no living enemy (1)
    Running --> Defeat: no living party member (2)
    Running --> Escaped: releaseSide 1 (3)
    Running --> EnemyFled: releaseSide 2 (4)
    Victory --> Poses: party victory poses and voice
    Defeat --> EnemyPoses: enemy poses
    Escaped --> Release
    EnemyFled --> Release
    Poses --> Release: idle or circle/cross
    EnemyPoses --> Release
    Release --> Results: resumeAction 1, 3 or 4
    Release --> NoResults: resumeAction 2
```

## Drops

### Drops of a defeated enemy

`unitRollDrops` of `src/ov02/battle_drops.c` runs when an enemy (key 18 or more) is defeated by a known unit and command (the last hit recorded in `mainEntryUnit` and `mainEntryLink`). It adds to the result record of the battle, `gBattleSpoils` (`BattleSpoils`, `include/ov02/battle_drops.h`, 0x6C bytes):

| Offset | Field | Meaning |
| --- | --- | --- |
| +0x00 | `exp` | Experience earned |
| +0x04 | `skillPoints` | Skill points earned |
| +0x08 | `moneyEarned` | Money (G) earned. The skills that raise it through bonus 6/1 are named "Small G+", "Medium G+" and "Large G+" ("Increase in acquired G.") in `bat\us\batdat.bin` |
| +0x0C | `itemCategories[10]` | The inventory category plus one of each dropped item (0: none) |
| +0x34 | `itemNumbers[10]` | The item number that goes with each category |
| +0x5C | `itemCount` | Number of dropped items |
| +0x60 | `bonusExp` | Experience from Finish Strikes |
| +0x64 | `bonusSkillPoints` | Skill points from Finish Strikes |
| +0x68 | `bonusMoney` | Money from Finish Strikes |

The enemy's drop record (`DropRecord`, 0x14 bytes, from `battleDropRecordGet`) gives three values: experience at +0x00, skill points at +0x04 and money at +0x06. For each of them:

- When the last hit was a special attack (record kind 4, `DROP_ACTION_KIND_HALF_BONUS`), half of the value is added as a bonus and noted in the Finish Strike fields. A kill with a special attack is a Finish Strike.
- The killer's bonus 6/2 (experience), 6/4 (skill points) or 6/1 (money) adds its percentage of the base value.
- Value and bonuses go to the result record.

Then one item roll: `chanceA`, raised by the killer's bonus 6/8 in percent of itself, gives item `itemNumberA` of `categoryA`. When that roll fails, `chanceB` gives item `itemNumberB` of `categoryB`. An enemy drops at most one of its two items.

The rewards are not split among the party in the battle. The result screen of `src/main/battleResultScreen.c` hands them out, and the test loop's `battleTestAwardExperience` shows how: the first three members of the roster get the full experience and skill points, the others 80 percent.

```mermaid
flowchart TD
    A["battleExecDead: enemy at 0 HP"] --> B["unitRollDrops"]
    B --> C{"killed by a special attack?"}
    C -- yes --> D["+50% of exp, SP and money<br/>Finish Strike fields"]
    C -- no --> E
    D --> E["+ killer bonuses 6/2, 6/4, 6/1"]
    E --> F["add to gBattleSpoils"]
    F --> G{"roll chanceA (+6/8 %)"}
    G -- yes --> H["itemNumberA of categoryA"]
    G -- no --> I{"roll chanceB"}
    I -- yes --> J["itemNumberB of categoryB"]
    I -- no --> K["no item"]
```

### Special actions

Commands with `moveFlags` bit 1 are special actions. `battleSpecialActionArm` and `battleSpecialActionUpdate` of `src/ov02/battle_special_action.c` play them instead of the hits:

- Steal, the ethers 0x3E and 0x3F (record kind 2). When the hit lands, `battleUnitTrySteal` rolls 50 percent (0x3E) or 75 percent (0x3F) for the steal item of the enemy (`firstCategory` and `firstId` of its drop record). Each enemy can be robbed once: the flag 0x20 of `targetingFlags` marks it. The message is built from strings 36, the item name and 37 on success, string 38 on a failed roll and string 39 when there is nothing (left) to steal. The stolen item goes straight into the inventory. The message closes on circle or cross, or after 0x3D (61) frames.
- The ethers 0x41 to 0x44 change the user's model for the duration of the command. After 16 frames the action sends scratchpad command 23 with the parameters {6, 0, 0, 0, 128, 0}, hides the user, releases its weapon actors, loads the unit record 0x7A plus the ether number (0xBB to 0xBE, through `statCodeFromIndex`) as its model, plays the hits in that form, sends command 23 again with {4, 0, 0, 0, 128, 0}, loads the normal model back and restores the user. These are the four ethers that `learnElset` teaches: "Erde Kaiser", "Erde Kaiser Fury", "Dark Erde Kaiser" and "Erde Kaiser Σ" in `bat\us\batdat.bin`.
- The ether 0x40 and the item 0x1A turn on a cursor and wait for circle or cross. They show information about the target: the ether 0x40 is "Analyze" ("Analyze an enemy's data.") and the item 0x1A is "Analyze Ball" ("Analyze an enemy.") in `bat\us\batdat.bin`.
- The tech attacks 0x26 to 0x29 (record kind 1) push unit command 0x17 when their motion ends.

## Experience records

### The growth record

Every playable key from 1 to 17 has a growth record (`ExpRecord`, `include/main/battle_shared.h`, 0x58 bytes) in `gExpRecords`, kept by `src/ov02/exp_record.c`. The records are part of the save image.

| Offset | Field | Meaning |
| --- | --- | --- |
| +0x00 | `exp` | Experience total |
| +0x04 | `expToNext` | Experience left to the next level |
| +0x08 | `expPoints` | Skill points, 0 to 99999 |
| +0x0C | `growth[11]` | The part of each growth target already applied |
| +0x22 | `slotFlags[11]` | Learned ethers, 88 bits |
| +0x2D | `itemFlags[11]` | Learned tech attacks, 88 bits |
| +0x38 | `flagBits[15]` | Learned skills, 119 bits (flags 1 to 119) |
| +0x48 | `actionKeys[4]` | Up to four special attacks |
| +0x50 | `actionCounts[4]` | Use count of each special attack, 0 to 999 |

`expRecordsInit` clears all records at a full reset and fills the start: each key learns the five ethers of its base record's `entryNumbers` and the special attack of its `fallbackValue`.

Learning is limited by character. `techAttackLearn` and `specialAttackLearn` accept a tech attack or a special attack only when its character mask shares a bit with the key's bit in `gCharacterMasks` of `src/ov02/battle_inventory.c`. The table gives keys 1 to 10 the bits 1 to 0x200 and keys 13 to 16 the bits 0x1000 to 0x8000. Keys 11, 12 and 17 have no bit and learn no tech attacks. This shows that keys 1 to 10 are the ten characters and keys 13 to 16 the four E.S. of the counters (see [Battle records](#battle-records)).

### Levels

`expAdd(key, gain)` adds experience. A unit at level 99 (`EXP_LEVEL_LIMIT`) gains nothing. Otherwise the gain is added to `exp` and taken from `expToNext`. While `expToNext` is 0 or less, the level goes up by one, the experience of the new level from the level table (`battleExpNeededGet(level)`, `expForLevel`) is added to `expToNext`, and `growthApply` raises the stats. The function returns the number of levels gained.

`growthApply` moves eleven stats toward the growth targets of the key's growth table (`battleGrowthEntryGet`):

```
step = (100 * (target - applied) / (100 - level) + 25) / 50
```

The step is about twice the remaining gap divided by the levels left to 100, rounded. Each level closes a growing share of the gap, and at level 98 the step equals the whole gap, so a stat reaches its target there. The eleven stats are physical and ether attack and defence, accuracy, evasion, speed, maximum HP, maximum EP, critical rate and maximum Break. Maximum HP is capped at 9999 for keys below 13, 99999 for the E.S. keys and 999999 for the rest. Attack, defence, maximum EP and maximum Break are capped at 999 (`STAT_MAX`), the rates at 99 (`PERCENT_MAX`).

For every level gained, `groupEntryApply(key, level)` applies the learn table of that level (`battleLevelLearnEntryGet`, one entry per key below 13). The entry kind decides what is learned: 1 an ether, 2 a tech attack, 3 a special attack, 4 a skill. The award code then shows the name of the new command with `battleCommandNameByKind`.

`skillPointsAdd` adds skill points to `expPoints`, clamped to 0 to 99999. Skill points are spent on the skill board of the main menu (see [Party and growth](party-and-growth.md)).

```mermaid
sequenceDiagram
    participant R as Result screen
    participant E as expAdd
    participant G as growthApply
    participant L as groupEntryApply
    R->>E: experience for each member
    E->>E: exp += gain, expToNext -= gain
    loop while expToNext is 0 or less
        E->>E: level + 1, expToNext += expForLevel
        E->>G: move 11 stats toward their targets
    end
    E-->>R: levels gained
    loop for each new level
        R->>L: learn table of the level
        L-->>R: ether, tech, special attack or skill
    end
    R->>R: skillPointsAdd(skill points)
```

### Items in the growth code

`src/ov02/exp_record.c` also applies the effects of items, with `battleSlotApply`. The class flags of the item record decide:

| Class flag | Effect |
| --- | --- |
| 1 | Restores HP: maximum HP times `statBits` / 4, so 1 is a quarter and 4 the full amount |
| 4 | Revives with that amount of HP |
| 2 | Restores EP the same way |
| 8 | Cures the statuses of its mask |
| 0x10 | Raises stats permanently: the low four bits of `statBits`, times 25 with bit 0x1000 or times 5 with bit 0x2000, on the stats named by `actionMask`, including `gaugePercent` up to 100 |
| 0x20 | Adds `statBits` skill points |
| 0x40 | Sets a status with the item's chance |

The healing amounts are raised by the target's bonus 0xC/2. `battleGetRecordClass` turns the class flags into the combat kind shown on the screen: 0x802 for a revival, 2 for HP, 4 for EP, 6 for a cure and 0xB for anything else.

## Battle records

`src/ov02/battle_counters.c` keeps statistics of all battles in `gBattleCounters` (`BattleCounterBlock`, `include/main/battle_shared.h`, 0x56C bytes). The block is not part of the save image: neither the pack nor the unpack of `src/main/mcSaveImage.c` copies it (see [Save data](../architecture/save-data.md)), so the counts last only until the game is switched off. `battleCountersClear` clears it only at a full reset. After every battle, `battleCountersAddBattle(mode)` adds one battle in total, one escape when the result was 3, and the battle count, frames and turns of mode 0 (character battles, with `roundCount` plus one as the turns) or mode 1 (E.S. battles). A battle whose formation block is on the boss list counts again in the boss counters of its mode. The list `gBossFormationIds` holds 29 formation numbers:

```
1, 14, 15, 35, 71, 78, 80, 128, 130, 192, 218, 245, 246, 247, 248,
9, 16, 29, 34, 79, 214, 215, 216, 217, 219, 241, 242, 243, 244
```

Other counters are kept per unit: battle entries for the characters 1 to 10 and the E.S. 13 to 16 (`counterBlockIncrementById`), uses of every tech attack, ether and special attack (`battleCountersAddAction`), the number of Boosts (`counterBlockIncrementBoost`, raised by the R1/R2 input) and a charge count raised by the E.S. battle. `battleCountersCollect` also copies the money (`itemCountGet(10, 0)`) into the block. The whole block is saved with the game, see [Save data](../architecture/save-data.md).

## The inventory in battle

`src/ov02/battle_inventory.c` is the battle's view of the inventory of the main executable. `battleItemCountGet` returns the count of an item, or 99 for every item when `gBattleStatusBlock.statusWords[0]` is 1, the setting of the test loop. `battleInventoryTakeOne` uses one item of a category, and `battleInventoryAddOne` adds one while the count stays at most 99 (`INVENTORY_ITEM_MAX`). The Item line of the panel lists items whose ready flags contain 0xA and whose count is above 0. Item use costs exactly one item, taken when the item's session starts.

## The reserve

The party has up to three members on the field and the others in reserve. `reserveMembersGet` of `src/ov02/battle_roster.c` lists the members of the current roster who are alive and not on the field. The Change command is usable while at least one is available. It costs the turn of the member who leaves: the swap is a command like any other and ends with the end command. `actionLinkActorToTarget` swaps the two roster entries, so the roster order after the battle keeps the change. The roster itself belongs to [Party and growth](party-and-growth.md).

## Helpers for the E.S. battles and the queues

Three of the files on this page serve the E.S. battles rather than the character battles, and one is a plain data structure.

`src/ov02/command_queue.c` is the queue used by every unit for its unit commands and by the monster command queues: `commandQueueInit` sets a queue over the caller's storage, `commandQueuePush` appends a copy of a command (0x14 bytes) when there is room, `commandQueueNext` and `commandQueueAdvance` read the entry at the cursor, `commandQueueDone` tells when the cursor has passed the last entry, and `commandQueueReset` empties it (limit -1). A turn is over only when these queues are empty for every unit, which is what `unitCountCommandActive` and `unitCommandQueueDone` test.

`src/ov02/battle_slot_ready.c` holds helpers of the E.S. menus (`robo_menu.c`): a compare function for sorting entries by a float key, `itemReadyCountGet` and `battleAnyItemReady` for items that are usable in E.S. battles (ready bits 0x12 instead of the 0xA of character battles), `battleActorIsSelectable`, which refuses an E.S. action in a battle with flag 2 or while the unit faces away (the same rule as Escape), and a setter of a stat value on a unit.

`src/ov02/battle_camera_shot.c` belongs to the E.S. battle as well. `battleCameraShotSet` arms one of 27 modes of battle chatter for two actors, `battleCameraShotUpdate` and `battleCameraShotDebugPoll` run the armed line once per frame, `battleCameraShotReset` clears it, places camera 0 with a field of view of 50 degrees (0.8726647 radians) and enters battle mode 1, and `roboAttackSeqKindGet` reports the outcome code of an attack sequence. See [E.S. battles](es-battle.md) and [E.S. battle commands](es-battle-commands.md).

`src/ov02/combat_session_place.c` connects the rules to the presentation. `combatSessionStartEvent` decides which battle camera and which battle text event a command starts, and the placement layouts 0x10, 0x20 and 0x30 put the actor near its target (200 units) or farther away (300 units). `battleTextSceneEnd`, called throughout this page whenever a text event ends, is its call to the end of the current battle text scene. The cameras are on [Cameras](cameras.md).
