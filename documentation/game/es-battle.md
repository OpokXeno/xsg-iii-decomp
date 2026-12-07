# E.S. battles

The E.S. are the giant humanoid machines of Xenosaga, and in Episode III some fights are fought by the party inside their E.S. instead of on foot. These E.S. battles have rules of their own. Each E.S. has HP and EN (the energy that pays for its attacks, refilled at the start of each of its turns), it can queue several attacks in one turn as long as its EN lasts, it flies at one of several heights above the ground, and it collects Anima points that unlock the three levels of Anima Awakening. The enemies are other machines and creatures, up to five on the field at once and up to nine in one battle, the rest waiting as reinforcements.

The E.S. battle runs in the battle overlay `OV02`, like the battles on foot, but it is a separate program inside that overlay. It has its own start-up, its own frame loop, its own state machine, its own turn order and its own actor record, all in the files named `robo*`. The assert texts of these files name the original source files: `"robo.euc.c"`, `"robo_battle.euc.c"`, `"robo_state.euc.c"`, `"robo_order.euc.c"`, `"robo_param.euc.c"`, `"robo_pos.euc.c"`, `"robo_map.euc.c"`, `"robo_res.euc.c"`, `"robo_history.euc.c"`, `"robo_motion.euc.c"` and `"robo_deadseq.euc.c"`. Below the `robo` layer the E.S. battle reuses the lower parts of the character battle: the units of the unit table, the stat blocks, the status rows, the hit and damage arithmetic of `calc_hit.c`, the battle data records, the sound slots and the battle script machine. Those parts are described on [Battle rules and flow](battle.md) and [The battle engine](battle-engine.md).

This page is part one of the E.S. battle. It covers the `robo` actors and the resources they load, the start-up and the main loop, the flow states, the turn order, the E.S. parameters with EN and Anima, the positions of the units, their motions and the defeat sequences. Part two, [E.S. battle commands](es-battle-commands.md), covers the attack sequences, the command queue, the battle menus, the thinking of enemies and allies, the battle script and its natives, and the face pictures and voices. The battle screen of the E.S. battle (its panels, its rings of Anima icons and its enemy counter) is drawn by the main executable and is described on [The battle screen](battle-hud.md#the-es-front-end).

[← Back to the overview](../README.md)

## Files

| File | Contents |
| --- | --- |
| `src/ov02/robo.c` | The `robo` actor (`BattleActor`): initialisation, attaching and releasing its unit, loading its model, weapons and payloads, the per-frame steering of position, facing and transparency, the reset for a turn, the end-of-action update, the countdown check at the end of a turn, the status and Anima effects, the side and slot helpers |
| `src/ov02/robo_battle.c` | The battle table `gRoboBattleTable`, the start-up `roboBattleStartup`, the enemy list, the battle start `roboBattleStart`, the main loop `roboBattleMainLoop`, the beginning of a turn `roboBattleTurnBegin`, the dead list and the reserve replacement, slot lookups, side tests and counters, and a free-movement routine for the pad |
| `src/ov02/robo_state.c` | The flow state machine: the table of 13 flow states, `roboBattleFlowStep` that runs once per frame, the opening and the Anima bonus, the charge, victory, defeat and escape, and the phases that follow every action (countdown, defeat sequences, the end check, reinforcements) |
| `src/ov02/robo_order.c` | The turn order: the order table, how a round is sorted, the start modes, advancing to the next unit, appending and inserting units |
| `src/ov02/robo_param.c` | EN costs and Anima: Anima points, the three levels of Anima Awakening and their costs and durations, the delay gauge, the random score of the turn order, the leader flag, bonus sums and the attack bonus chance |
| `src/ov02/robo_pos.c` | Placing the units at the start: the party row, the enemy rows and their groupings, and the heights the units fly at |
| `src/ov02/robo_map.c` | The battle map record: spawning the model of the battle map, its four light directions, its field type and its transform |
| `src/ov02/robo_res.c` | Resource helpers: binding display models by name, loading files, the reference counts of effect resources, the special attack effect, unit names and battle strings |
| `src/ov02/robo_history.c` | The command memory of an E.S.: its last command, its last target and the memory setting |
| `src/ov02/robo_motion.c` | Motions: the 35 actor states and the motion each one plays, motion ends (loop, hold, chain), the extended motion of a special attack and the state changes driven by a move script |
| `src/ov02/robo_deadseq.c` | The defeat sequences of a party E.S., of an enemy and of a unit with a special death, and their bookkeeping |

The E.S. battle also depends on files that other pages describe:

| File | Role here | Described on |
| --- | --- | --- |
| `src/ov02/robo_attackseq.c`, `src/ov02/robo_attackseq_state.c` | The attack sequence: one attack from approach to hits and its effects | [E.S. battle commands](es-battle-commands.md) |
| `src/ov02/robo_cmd.c` | The command queue of an actor and `queueExecuteCurrent` | [E.S. battle commands](es-battle-commands.md) |
| `src/ov02/robo_menu.c` | The battle menus, `roboActorStartEntry`, `publishEntryRecords` and the entry records shown on the screen | [E.S. battle commands](es-battle-commands.md) |
| `src/ov02/robo_think.c`, `src/ov02/robo_script.c`, `src/ov02/robo_unit_natives.c` | Thinking, the battle script image, the script requests and the natives (their table holds names such as `specialFlag`, `isManual`, `setAlpha`, `addAnimaPoint`) | [E.S. battle commands](es-battle-commands.md) |
| `src/ov02/battle_state.c` | `roboBattleStateReset` and `battleShutdown`, the reset list and the end of an E.S. battle | [Battle rules and flow](battle.md#the-test-loop) |
| `src/ov02/battle_camera_shot.c` | `battleCameraShotSet`, the battle camera and text shots that the flow arms | [Battle rules and flow](battle.md#helpers-for-the-es-battles-and-the-queues) |
| `src/ov02/movescript.c`, `src/ov02/kmisc.c` | Move scripts and the push curves (`VectorRows`) | [The battle engine](battle-engine.md#move-scripts) |
| `src/ov02/test.c` | The debug battle loop that runs E.S. battles back to back | [Debug tools](debug-tools.md) |
| `src/main/sb_vm.c` | `battleRequestRun`, the routine of the main executable that starts every battle | [The SB virtual machine](../scripting/sb-vm.md) |

## The E.S. battle at a glance

An E.S. battle has four layers that run inside each other. The outer layer is the entry from the main executable, which resets the battle state, builds the battle, runs the main loop and tears everything down again. The second layer is the main loop `roboBattleMainLoop`, one pass per frame, which updates every actor, runs the flow state machine and the attack sequence, and draws. The third layer is the flow state machine of `src/ov02/robo_state.c`: its 13 states are the input of a turn, the opening, the waits for an attack, a motion, a charge, a fade, a face picture, and the three endings. The fourth layer is the after-action phases, a short chain that runs after every action: the countdown status, the defeat sequences, the end check, the reinforcements, and the step to the next unit of the turn order.

A turn works like this. The turn order of `src/ov02/robo_order.c` names the next unit. `roboBattleTurnBegin` resets every actor, refills the unit's EN and opens the menu for a manually controlled E.S., or hands the unit to the battle script for thinking. The menu or the script push commands into the actor's command queue. Each frame in flow state 0 the current command is executed. An attack starts an attack sequence and moves the flow to a wait state. When the queue is empty, the flow sets the after-action phase to 1 and the chain runs to its end. If one side has nobody left, the flow switches to the victory or the defeat state. Otherwise the order advances and the next turn begins.

The diagram shows the layers and the code that owns each one.

```mermaid
flowchart TD
    Field["Field encounter<br/>gBattleRequest flag 1 set"] --> Restart["battleRequestRun<br/>src/main/sb_vm.c"]
    Restart --> Reset["roboBattleStateReset<br/>src/ov02/battle_state.c"]
    Reset --> Startup["roboBattleStartup<br/>map, enemies, party, script"]
    Startup --> Loop["roboBattleMainLoop<br/>one pass per frame"]
    Loop --> Flow["roboBattleFlowStep<br/>13 flow states"]
    Flow --> Input["state 0: menu or think<br/>queueExecuteCurrent"]
    Input --> Wait["wait states 2 to 9<br/>attack, motion, charge, fade"]
    Wait --> Phases["after-action phases 1 to 7<br/>countdown, defeat, end check,<br/>reinforcements"]
    Phases --> Order["roboOrderAdvance<br/>next unit or new round"]
    Order --> Begin["roboBattleTurnBegin"]
    Begin --> Input
    Phases --> Ends["states 10, 11, 12<br/>win, lose, escape"]
    Ends --> Resume["roboResumeRequest<br/>leave the loop"]
    Resume --> Shutdown["battleShutdown"]
    Shutdown --> Field
```

## Who takes part

### Battle keys and the BIC table

Every unit of an E.S. battle is identified by its **battle key** (`BattleActor.battleKey`). The battle key is the same number as the key of the stat block (`BattleStats.lookupKey`) described in [Units, sides and keys](battle.md#units-sides-and-keys): keys 1 to 12 are characters, keys 13 to 17 are E.S., and keys from 18 on are enemies. The E.S. that the party can field are the four keys 13 to 16. They form roster 1 of the battle roster pair in the main executable (`src/main/partyRoster.c`), which takes ids from `BATTLE_ROSTER1_FIRST_ENTRY_ID` (13) on and holds at most 4 of them, while roster 0 holds the characters. The E.S. battle reads the current roster, so its party is the E.S. roster. How the stats of an E.S. come from its pilots is described in [E.S. stats in character code](battle.md#es-stats-in-character-code).

The battle key also selects an entry of a table that the source calls the game-over table (`characterResourceGet` in `src/main/characterResourceTable.c`). The assert of `battleActorInit` shows its real role: it calls the entry `"pBICInfo"` and complains `"BIC:%d is an invalid index"`, and the debug label of an actor reads `"index:%d BIC:%d"`. The table has `CHARACTER_RESOURCE_COUNT` (0xC2, 194) entries of 12 bytes, one per battle key from 1 on. For the keys below `CHARACTER_RESOURCE_FIRST_FIXED_ID` (13), the first word is not taken from the table but from `partyCostumeGet`, so the model of a character can change during the game. The E.S. battle uses two words of an entry:

| Offset | Field | Use in the E.S. battle |
| --- | --- | --- |
| +0x00 | `key` | Stored as `BattleActor.entryKey`: the pool tag of the unit's model file (see [The model](#the-model-and-its-payload)) |
| +0x04 | `secondRecordKey` | Stored as `BattleActor.secondRecordKey`: the pool tag of a second file with the motion pack, the effect resource and the resident sounds of the unit |
| +0x08 | `fieldMotionPackKey` | Not read by the `robo` files |

The name of a unit, which the debug messages print and the screen shows, comes from `battleKeyNameGet` in `src/ov02/robo_res.c`, which forwards to `batUnitNameGet` of the battle text code.

### The thirteen slots

All units of an E.S. battle live in one table, `gRoboBattleTable.units`, an array of `ROBO_BATTLE_UNIT_COUNT` (13) actors. The slot number of an actor in this table is its identity everywhere in the `robo` code. The asserts name the limit `RINST_NUM`. Slots 0 to 3 (`ROBO_BATTLE_PLAYER_COUNT`) belong to the party and slots 4 to 12 (`ROBO_ENEMY_SLOT_COUNT`, 9) to the enemies. The side of an actor is decided by its slot alone. `roboCurrentIsPlayer` is true for slots 0 to 3 and `roboCurrentIsEnemy` for slots 4 to 12.

```
 gRoboBattleTable.units (13 x 0x2F0 bytes)
 +--------+--------+--------+--------+--------+--------+-- ... --+--------+
 | slot 0 | slot 1 | slot 2 | slot 3 | slot 4 | slot 5 |         | slot 12|
 +--------+--------+--------+--------+--------+--------+-- ... --+--------+
 |<----- party E.S., 4 slots ------->|<---------- enemies, 9 slots ------->|
   3 on the field, 1 in reserve         5 on the field, up to 4 in reserve
```

Only some of the slots are on the field at a time. The start-up attaches a unit and loads a model for the first three party E.S. and the first five enemies. A fourth E.S. of the roster and the enemies after the fifth get an initialised actor without a model. They are the reserves that step in when a unit of their side falls (see [Reinforcements](#reinforcements-and-the-reserve)). An actor is "present" in the sense of most loops when `battleActorHasUnitHandle` is true, that is when it has a unit and that unit has a motion actor (a model).

`roboBattleUnitGet(slot, file, line)` returns the address of a slot. Every caller passes its own source file name and line, and a slot number of 13 or more stops the game with the assert `"0 <= nIndex && nIndex < RINST_NUM"` and the message "What was specified? %s:%d index:%d". The other lookups are built on it:

| Function | Returns |
| --- | --- |
| `roboBattleUnitSlot(actor)` | The slot of an actor, or -1 |
| `roboBattleActorFindByUnit(unit)` | The present actor whose `battleUnit` is the given unit, or 0 |
| `roboCurrentBattleUnitGet(index)` | The actor of entry `index` of the unit table (`unitTblEntryGet`). Scripts name units by this index |
| `roboUnitTblIndexFind(actor)` | The index of the actor's unit in the whole unit table (`unitTblGet(2, ...)`), or -1 |
| `roboCurrentMotionActorGet(index)` | The motion actor of the unit at that index, or 0 |
| `roboCurrentBattleKeyGet(index)` | Its battle key. Without an actor the function returns no defined value |
| `roboCurrentPercentRatio(index, ratio, limit)` | The unit's `percent` divided by 100 (5.0 without stats) and the constant 10.0 |
| `roboFirstSlotForSide`, `roboEndSlotForSide`, `roboSlotCountForSide` | 0 or 4, 4 or 13, 4 or 9 |
| `roboGetSideRange(actor, sameSide, first, end)` | The slot range of the actor's side, or of the other side when `sameSide` is 0 |
| `battleActorSideSlotRange(actor, advance, first, end)` | The same from the table `gRoboSideSlotRanges` (`{0, 4}`, `{4, 13}`), the other side when `advance` is set |
| `battleActorFirstOpponentSlot`, `battleActorFirstAllySlot` | The first present slot of the other side or of the own side, or -1 |
| `battleSlotHasUnitHandle(slot)` | Whether a slot (not -1) holds a present actor |
| `roboPlayerAliveScan(count)`, `roboEnemyAliveScan(count)` | Count the present actors of a side into `*count` and return the number of units the side started with on the field (`playerResult`, at most 3, and `enemyResult`, at most 5) |

Two scripts identify units differently from the slots. A script uses the index in the unit table, which `roboUnitTblIndexFind` and `roboCurrentBattleUnitGet` translate. The unit table itself has the party units first, because `roboActorLoadModelResources` registers a party unit with `unitTblSet(0, ...)` and an enemy with `unitTblSet(1, ...)` (see [The unit table](battle-engine.md#the-unit-table)).

### The leader and manual control

One party E.S. is the **leader**. Its actor has `active` set. At the start, `roboBattleStartup` looks for the party actor whose battle key is the entry under the cursor of the E.S. roster (`battleCurrentRosterCursorEntryIdGet`), logs "Check the leader %s" and sets its `active` flag. When no actor matches, it warns with `"bLeaderSetting"` and "The leader is not set when entering battle". `roboParamSetActive(actor, 1)` makes an actor the leader and moves the roster cursor to it with `battleRosterCursorSet`, so the choice is kept after the battle. When the leader is removed after its defeat, `battleActorRemove` hands the role to the next present party slot after it (wrapping from 3 to 0) whose HP is above 0. At the start of every turn `roboParamEnsureActive` checks that some present party actor is the leader and makes the first present one the leader otherwise.

Whether an E.S. is steered by the player or by the battle script is decided by `roboActorIsManual` in `src/ov02/robo_param.c`. It is true when the unit's `unk_8E` is 3 or when the actor is the leader. The script native `isManual` calls the same test, and the debug battle loop in `src/ov02/test.c` writes 3 into `unk_8E` for the units it wants under manual control and 0 for the units the script should drive. `calcPara2OrgSub` copies `unk_8E` back to the party record after a battle, so the setting belongs to the E.S. and is kept. The leader is always manual. `roboActorStartEntry` in `src/ov02/robo_menu.c` opens the menu for a manual unit and sends a `"think"` request to the battle script for any other unit (see [E.S. battle commands](es-battle-commands.md)).

## The battle table

`gRoboBattleTable` (`RoboBattleTable`, `include/ov02/robo_battle_table.h`) holds everything of one E.S. battle that is not in another module. It is 0x2860 bytes long, lies at 0x00AC5570 in the overlay and is cleared as a whole by `roboBattleStateReset` before every battle.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| +0x0000 | `BattleActor[13]` | `units` | The 13 actors (see [The robo actor](#the-robo-actor)) |
| +0x2630 | `BattleActor *[13]` | `deadList` | The dead list. The assert calls it `s_RB.apDeadList` and the log line of an entry reads "DEAD LIST ADD %s" |
| +0x2664 | int | `battleUnitCount` | Number of entries in the dead list (`nDeadListNum`). Cleared by `roboBattleTurnBegin` |
| +0x2670 | `RoboBattleState` | `state` | The battle map record (see [The battle map](#the-battle-map)). The label `gRoboBattleStateBlock` (0x00AC7BE0) points at this field |
| +0x2830 | int | `playerResult` | Party units on the field at the start, at most 3 |
| +0x2834 | int | `enemyResult` | Enemies on the field at the start, at most 5 |
| +0x2838 | int | `orderCurrentUnit` | The special flag word of the battle, set by the script native `specialFlag` (see [The special flag word](#the-special-flag-word)) |
| +0x283C | int | `resumeRequested` | Set by `roboResumeRequest`, ends the main loop |
| +0x2840 | int | `unk_2840` | Cleared at the battle start, otherwise unused here |
| +0x2844 | int | `remainingEnemies` | Enemies still to defeat, reserves included, never below 0. The screen shows it in the enemy counter box |
| +0x2848 | int | `secondaryCounter` | The start mode of the battle (see [The start mode](#the-start-mode)) |
| +0x284C | int | `flag` | A frame counter, counted up once per frame while the loop runs and stopped at 0xFFFFFFFF. `roboBattleFrameCountGet` returns it to the battle records |
| +0x2850 | int | `serial` | A round counter, raised by `roboUnitTableSerialBump` at each reset and each end of a round. `roboSerialGet` returns it |
| +0x2854 | int | `openingSoundStarted` | Set once the opening sound is ready (see [The main loop](#the-main-loop)) |
| +0x2858 | int | `exitRequested` | The soft reset was entered |
| +0x285C | int | `battleEnded` | While set, the soft reset is accepted |

Right after the table, at 0x00AC7DD0, lies `gRoboEnemyList` (`RoboEnemyList`): nine enemy ids and their count, the enemies of the battle about to start.

## The robo actor

Every slot of the table is a `BattleActor` (`include/ov02/robo.h`), 0x2F0 bytes. The source names it a battle actor and the asserts call it `pRobo`. It sits above a unit of the unit table (`BattleUnit`, called `BattleUnitSide` here), which carries the stat block, the command queue of unit commands and the motion actor. The actor adds what the E.S. battle needs on top: the position and facing it moves towards, the home position, the weapons, the motion state, the Anima mode, the defeat sequence and the command queue of the E.S. menus.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| +0x000 | Vector4 | `rotation` | Current rotation. `y` is the facing angle |
| +0x010 | Vector4 | `targetRotation` | The rotation the actor turns towards, at most 20 degrees per frame |
| +0x020 | Vector4 | `position` | Current position |
| +0x030 | Vector4 | `targetPosition` | The position the actor moves towards, 30 percent of the remaining way per frame |
| +0x040 | Vector4 | `homePosition` | The place of the unit in the formation |
| +0x050 | Vector4 | `homeRotation` | The facing of the unit in the formation |
| +0x060 | `VectorRows` | `vectorRows` | A push curve (0x30 bytes): a key track whose change per frame moves the actor along its facing (see [Push curves](#push-curves)) |
| +0x090 | `XenoActor *[4]` | `members` | The weapon actors. The assert of the release names the limit `WPN_EQU_MAX` (4) |
| +0x0A0 | `BattleUnit *` | `battleUnit` | The unit of the actor, 0 while it has none |
| +0x0A4 | `void *` | `unitSefHandle` | The effect resource of the unit, a section of its second file |
| +0x0AC | int | `battleKey` | The battle key |
| +0x0B0 | int | `entryKey` | Pool tag of the model file, from the BIC table |
| +0x0B4 | int | `secondRecordKey` | Pool tag of the second file, from the BIC table |
| +0x0B8 | `const char *` | `messageParam` | The unit's name, printed by every log and assert line about the actor |
| +0x0BC | int | `actorFlags` | Flags, see below |
| +0x0C0 | float | `ratio` | The current opacity of the actor's models, 1.0 opaque |
| +0x0C4 | float | `ratioShadow` | The opacity that `ratio` moves towards. The native `setAlpha` writes it |
| +0x0C8 | int | `endAction` | What happens at the end of the motion: 0 loop, 1 hold, 2 chain |
| +0x0CC | int | `motionEndMargin` | The motion counts as finished this many frames before its end |
| +0x0D0 | int | `motionEnded` | Set when a held or chained motion has finished |
| +0x0D4 | int | `chainMotion` | The actor state that a chained motion changes to |
| +0x0D8 | int | `actorState` | The actor state, 0 to 34 (see [Motions](#motions)) |
| +0x0DC | int | `active` | The leader flag |
| +0x0E0 | int | `delay` | The delay of the last turn, 0 to 100 (see [The delay gauge](#the-delay-gauge)) |
| +0x0E4 | int | `unitIndex` | The slot of the actor's current target |
| +0x0E8 | int | `turnCount` | The turn counter of the actor, starts at 1 and rises at the end of each of its actions |
| +0x0EC | float | `distanceMargin` | 15.0, the distance an attacker stops short of its target |
| +0x0F0 | `MoveScriptPlayer` | `moveScript` | The move script player, 0x130 bytes (see [Move scripts](battle-engine.md#move-scripts)) |
| +0x220 | int | `stateEventSpawned` | Set once a move script has started its flight sound and effect |
| +0x224 | int | `facesScriptTarget` | While set, the actor faces the target of its move script |
| +0x228 | `const Vector4 *` | `stateTarget` | The target position of the move script, or 0 |
| +0x230 | int[4] | `unk_230` | Word 0 is set by the effect flag 0x10000000. Word 1 is an effect handle that a defeat sequence waits for |
| +0x240 | int | `unk_240` | Cleared at the reset for a turn, handed to the hit motions of the attack sequence |
| +0x244 | int | `modeWaitCount` | Turns left of the running Anima Awakening |
| +0x248 | int | `modeSefHandle` | The effect of the Anima Awakening |
| +0x24C | int | `modeActive` | Set when an Awakening starts, cleared when the unit uses an action. While set, the special attack of the level is offered |
| +0x250 | int | `sequencePhase` | Phase of the defeat sequence: 0 idle, 1 started, 2 running, 3 done |
| +0x254 | int | `deadSeqState` | The state inside the defeat sequence |
| +0x258 | float | `deadSeqTimer` | The time of the defeat sequence |
| +0x25C | function pointer | `callback` | The defeat callback, one of `gRoboDeadseqCallbacks`, run every frame |
| +0x260 | int | `commandCount` | Commands in the queue. The block from here to +0x2DC is the command queue, cleared by `queueReset` |
| +0x264 | int | `commandIndex` | Next command of the queue |
| +0x268 | int | `execRequested` | The queue is to be executed |
| +0x26C | int | `unk_26C` | Set while an attack waits for the defeat of its former target |
| +0x270 | int | `unk_270` | The target that attack switches to, -1 otherwise |
| +0x274 | int[20] | `commands` | The queued commands |
| +0x2C4 | int | `commandTargetIndex` | The item of an item command |
| +0x2C8 | int | `secondarySlot` | Second word of a queued pair |
| +0x2CC | int | `linkedIndex` | A remembered menu value (see [Command memory](#command-memory)) |
| +0x2D0 | int | `selectedCommandIndex` | The last chosen command |
| +0x2D4 | int | `commandArgA` | The last chosen opponent target |
| +0x2D8 | int | `commandArgB` | The last chosen ally target |
| +0x2DC | `void *` | `extMotion` | The extended motion of a special attack (`"pRobo->pExtMotion"`) |
| +0x2E0 | `void *` | `resultData` | The effect resource of a special attack (`"pRobo->pExtEffect"`) |
| +0x2E4 | | `unk_2E4` | 12 bytes, not used here |

`ROBO_ACTOR_STATS(actor)` is the stat block of the actor's unit, or 0 without a unit. The `robo` code reads HP, EN, Anima points and traits through it.

### Actor flags

`actorFlags` collects the states of the actor. The meanings below follow from the code that sets and tests each bit.

| Bit | Set by | Meaning |
| --- | --- | --- |
| 0x1 | `battleActorInit` | The slot holds an initialised actor |
| 0x2 | `roboActorLoadModelResources` | The model is loaded. `battleActorReleaseUnit` clears it |
| 0x4 | `battleActorFaceTargetUnit` | The actor keeps turning to its target (`unitIndex`) every frame |
| 0x8 | `roboDeadseqUpdateUnit` | The height is no longer clamped to 0 to 45 |
| 0x20 | `roboActorBindGameOverEntry` | A reserve waits to replace a fallen unit ("RESERVER REPLASE") |
| 0x40 | `roboActorBindGameOverEntry` | Set on a fallen unit whose place a reserve has taken |
| 0x400 | `battleActorRemove` | The actor was removed after its defeat |
| 0x800 | `roboDeadseqFinish` | The defeat sequence is done and the actor waits for removal |
| 0x8000 | `battleActorEndAction` | The unit has acted in this round. Cleared at the end of the round |
| 0x20000 | (tested only) | Skips the effect of a charge |
| 0x40000 | the debug loop | Anima Awakening costs no points |
| 0x100000 | the debug loop | Set together with `unk_8E` 0 by the control choice that hands every unit to the script. Nothing in the game reads the bit, so the control comes from `unk_8E` alone |

Several loops test pairs of bits at once by reading `messageParam` and `actorFlags` as one 64-bit word. A "fallen unit with a free place" has 0x400 set and 0x40 clear. A "unit still in the fight" for the end check has 0x1 set and 0x400 clear. A "waiting reserve" has 0x1 set and both 0x2 and 0x400 clear.

### The life of an actor

`battleActorInit(actor, key)` prepares a slot. It looks up the BIC entry of the key (and stops the game if there is none), clears the 0x2F0 bytes, stores the key, the two pool tags and the name, sets the delay gauge to 1, clears the command queue, sets actor state 0, end action 0 (loop) and `motionEnded`, puts all six position and rotation vectors on the zero vector `gDefaultSpringOffset`, sets both opacities to 1.0, the stop distance to 15.0, the turn counter to 1, the target to slot 0 and the flags to 0x1. Its defeat callback becomes entry 0 of `gRoboDeadseqCallbacks`, and the push curve is cleared.

`battleActorAttachUnitSide` gives the actor a unit. It claims one with `unitSideClaim` (the assert `"pRobo->pObjUnit"` fires when none is free), clears its targeting flags, sets up its unit command queue over 0x20 entries, and attaches a stat block from the battle pools with `battleEntryAcquire` (`"pRobo->pObjUnit->pUnitData"`). A stat block that was not in the pool before is filled with `unitSideInitEntry`. The wait weight becomes 1, the sound slot -1, and the Anima mode of the actor is cleared.

`roboActorLoadModelResources` then builds the model, the weapons and the payloads (see [Resources of an actor](#resources-of-an-actor)) and enters the unit in the unit table.

During the battle the actor lives through turns, motions and attacks. When its HP reaches 0, a defeat sequence runs (see [Defeat sequences](#defeat-sequences)). At its end `roboDeadseqFinish` sets flag 0x800, and in the after-action phases `battleActorRetireDeadSeq` removes the actor with `battleActorRemove(actor, 1)` and adds it to the dead list. `battleActorRemove` ends the Anima mode, hides the model, releases the four weapons and the unit's resources, sets flag 0x400, passes the leader role on, clears the actor's own leader flag and finally detaches the unit (`battleActorDetachUnitSide`). For an enemy, the stat block goes back to the pool with `battleEntryRelease`. A reserve may then take the dead actor's place. At the end of the battle `battleShutdown` removes every actor with `battleActorRemove(actor, 0)`.

The state diagram follows one slot through a battle.

```mermaid
stateDiagram-v2
    [*] --> Initialised: battleActorInit<br/>flag 0x1
    Initialised --> OnField: attach unit<br/>load model (flag 0x2)
    Initialised --> Reserve: slot 3 or enemy 6 to 9
    Reserve --> Bound: roboActorBindGameOverEntry<br/>flag 0x20
    Bound --> OnField: roboBattleReserveReplace<br/>load model, join the order
    OnField --> Defeat: HP 0<br/>roboDeadseqStart
    Defeat --> Finished: roboDeadseqFinish<br/>flag 0x800
    Finished --> Removed: battleActorRetireDeadSeq<br/>flag 0x400, dead list
    Removed --> Replaced: a reserve takes the place<br/>flag 0x40
    Removed --> [*]
    Replaced --> [*]
    OnField --> [*]: battleShutdown
```

## Resources of an actor

### The model and its payload

`roboActorLoadModelResources` builds the model of a unit from two files that must already sit in the memory pool. Both are found by their pool tag with `RgDispModelFindByName` of `src/ov02/robo_res.c`, which is simply `poolBlockFindByTag(0, 0, tag, -1)`: the "display model handle" of the `robo` code is the address of a pool block (see [Memory](../architecture/memory.md)). The steps are:

1. `XenoActorAlloc` allocates a motion actor (see [Actors](../libraries/actors.md)).
2. The pool block of `entryKey` is looked up. A missing block stops the game with "Resource acquisition failed %s chr:0x%X", with the name and the key.
3. The motion actor is stored in the unit, and flag 0x2 is set on the actor.
4. `itemLinksLoadFromChr` fills the resource slots of the motion actor from that file.
5. The slots are checked. A missing model (`XAct_Rsrc_MDL`, "PXY not found %s") or texture (`XAct_Rsrc_TEX`, "TXY not found %s") stops the game. A missing hierarchy (`XAct_Rsrc_XHR`, "XHR not found %s") or `XAct_Rsrc_EntryTableC` ("EPF not found %s") only writes a warning.
6. When the unit has a `secondRecordKey`, the pool block of that key is opened as a payload with `xcLocatePayload` (the assert `"bSuccess"` fires when it is not one). Its first section becomes the motion pack of the actor (`XAct_Rsrc_XAP`), its second section the effect resource of the unit (`unitSefHandle`), and its third section the resident sounds of the unit, which `seBindObjectSound` binds. A missing third section warns "Character-resident SE not found %s".
7. A unit still without a motion pack warns "XAP not found %s".
8. `XenoActorRebuildBuffers` prepares the actor, `xenoActorSetMotionStateBit80` sets one of its shadow flags, the shadow kind becomes 0, the float at +0xA0 of the actor becomes 0.5 and draw flag 0x4 is cleared.
9. `battleResourceRetain(unitSefHandle)` takes a reference to the effect resource (see [Effect resources](#effect-resources)).
10. Every weapon slot 0 to 3 whose weapon key in the stat block (`weapons[slot]`) is not 0 is mounted with `roboActorMountWeapon`.
11. The unit is entered in the unit table, on side 0 for a party slot and on side 1 for an enemy slot.

The file formats behind these resources (the `.pxy` model, the textures, the hierarchy, the motion pack) are described on [The model library](../libraries/pxy.md) and [Animation](../libraries/animation.md). The payload sections are the parts of a packed file described on [Files and resources](../architecture/files-and-resources.md).

`battleActorReleaseUnit` reverses this. It frees the sound slot of a party unit (`unitSoundSlotRelease`), removes the unit from the unit table, releases the reference to the effect resource, releases the motion actor and clears flag 0x2.

### Weapons

An E.S. carries up to four weapon models, the `members` of its actor. They are separate motion actors hung on joints of the main model. `roboActorMountWeapon(actor, slot)` builds one:

1. A motion actor is allocated. The weapon key is `weapons[slot]` and the joint is `joints[slot]` of the stat block. The log prints "%s MOUNT:%d". The slot must be empty (`"RWEAPON(pParent,nActorIndex) == NULL"`).
2. For slots 0 to 2 the weapon file is the pool block whose tag `weaponModelFileKeyGet(weaponKey)` returns. A missing block stops the game with "Resource acquisition failed %s biw:0x%X". Slot 3 uses the payload at the fixed address 0x00A19000 instead.
3. The first four sections of the payload become the model, texture, hierarchy and `XAct_Rsrc_EntryTableC` slots of the weapon, with the same checks as for the main model ("PXY not found biw:0x%X" and so on).
4. A weapon in slots 0 to 2 takes section 5 as its motion pack. The weapon in slot 3 has no motion pack of its own. It shares resource slot 5 (`XAct_Rsrc_5`, the assert calls it `XAct_Rsrc_XAP_Ext1`) of the main model, the extended motion of a special attack.
5. The weapon is prepared like the main model, stored in `members[slot]` and attached to the main model at the joint with `XenoActorAttachChildToJoint`, so it follows the joint in every motion.

Slot 3 is the weapon of a special attack. `battleActorAttachActionPayload(actor, action)` writes the weapon template of the action record (`templateId`) into `weapons[3]` and its joint into `joints[3]` before the attack. At the end of every action `battleActorEndAction` releases slot 3 again with `battleActorReleaseWeapon(actor, 3)`. `battleActorReleaseWeapon` detaches the weapon from its joint and releases its motion actor. Its range assert `"0 <= nActorIndex && nActorIndex < WPN_EQU_MAX"` gives the original name of the limit.

### The special attack package

The special attacks of an E.S. come with their own motion, effect and sound. They are read from a packed file at the fixed address 0x00980000 (`BATTLE_PAYLOAD_ADDRESS`). The attack sequence fills this buffer and calls three functions of `src/ov02/robo.c`:

| Function | What it does |
| --- | --- |
| `battleActorAttachActionPayload(actor, action)` | Sets weapon 3 from the action record, locates the payload at 0x00980000 and stores its first section as `extMotion` and its second as `resultData`. The third section goes to `seCurrentBankSet`. A unit without a hierarchy stops the game ("XHR missing bic:%d name:%s"), a missing extended motion too ("Extended motion missing bic:%d name:%s"), and a missing sound only warns ("Sound not found") |
| `battleActorFinishEntry(actor)` | Puts `extMotion` into resource slot 5 of the main model, hides weapons 0 and 1, warns "%s special-move effect not found" when there is no effect, and starts the load of the effect with `roboExtEffectLoad` |
| `roboExtEffectPayloadLoad()` | Starts the effect of the second section and hands the third section to the sound state, without an actor |

The source names the second section `extEffect` and its load function `roboExtEffectLoad`. The assert calls the field `"pRobo->pExtEffect"` and the warning speaks of the special-move effect. `roboExtEffectLoad` is `srsStartResourceLoad(record, 1)`, the start of an effect resource load (see [Effects (sef)](../libraries/sef.md)). The motion is played as actor state 27 (see [Motions](#motions)). The address 0x00980000 is the same one where the result screen sets up its own small pool after the battle (see [Memory](../architecture/memory.md)).

### Effect resources

Each unit has an effect resource, the second section of its second file. Several units can share one (two enemies of the same kind). `src/ov02/robo_res.c` keeps reference counts for them in a table of 10 slots of 8 bytes (`RoboResSlot`: a resource address and a count), stored in the array `gRoboEffectRefs` (0x00AC8FC0).

- `battleResourceRetain(resource)` adds one to the count of the slot that holds the resource. When no slot holds it, the first slot with count 0 takes it with count 1 and the load starts with `srsStartResourceLoad(resource, 0)`. When all 10 slots are taken the game stops with the assert `"0"`.
- `battleResourceRelease(resource)` finds the slot. At count 1 it releases every effect record of the resource (`srsReleaseEffectRecordsByResource`) and clears the slot. At a higher count it subtracts one.
- `roboEffectRefsReset` clears the table, as part of the reset before every battle.

### Display models and file loads

`src/ov02/robo_res.c` also holds small helpers on pool blocks and files:

| Function | What it does |
| --- | --- |
| `RgDispModelFindByName(tag)` | The pool block of a tag, or 0 |
| `RgDispModelCreateIfMissing(name)` | Loads the file `name` into a new pool block (`xcLoadToPool`) when no block has that tag, and tags it |
| `RgDispModelBindRecord(name, block)` | Loads the file `name` into an existing pool block (`xcLoadFile`) and gives the block the new tag. A block address of 0 stops the game (`"adr"`) |
| `RgDispModelBindNamed(name, tag)` | Finds the block with `tag` in pool 1 and loads `name` into it |
| `RgDispModelSetLocalByName(tag)` | Hands the block of a tag to `poolBlockFreeIf` |
| `RgDispModelIsBusy()` | True while the read queue (`xglCdReadQueuedCount(3)`) has entries |
| `RgDispModelWaitIdle()` | Sleeps frame by frame until the queue is empty |
| `battleFileLoadNew(dir, file)` | Builds the path `dir/file` (or `file` alone), allocates a buffer of the file's size, logs "load [%s] bufsize:%dbyte(%dKB)" and starts the read |
| `battleFileLoadInto(dir, file, address)` | The same into a given address, logged as "load [%s] adr:0x%X" |
| `battleKeyNameGet(key)` | The name of a battle key |
| `stringTableEntryGet(index)` | Entry `index` of the battle string table, or `"dummy"` for a negative index |

The battle uses fixed pool tags for its blocks. `0xCF010001` is the block of the battle map. A reserve E.S. that enters the battle has its model loaded into the block with tag `0xCF010100 + n`, its second file into `0xCF020000 + n` and its weapons 0 and 1 into `0xCF010200 + 16n` and `0xCF010201 + 16n`, where `n` is the free place (0 to 2) of the party in the unit table (see [Reinforcements](#reinforcements-and-the-reserve)).

## Start-up

### From the field to the battle

The main executable starts every battle through `battleRequestRun` in `src/main/sb_vm.c` (0x001D1108). The name describes a restart, but the routine is the battle driver of the main executable. It calls fixed addresses inside `OV02`, and bit 0x1 of `gBattleRequest.threadFlags` chooses between the two programs of the overlay. The field sets that bit when the encounter object has its slot flag 0x100 (see [The thread block from the field](battle.md#the-thread-block-from-the-field)).

| Step | Character battle | E.S. battle |
| --- | --- | --- |
| Before | clear the frame, culling on, sound slot 1 stopped, unpaused, volume 127, `battleMapStateReset`, `seNoOpCallback`, `gSoftResetPressed` cleared | same |
| Reset | `battleSceneInit` (0x00A85A88) | `roboBattleStateReset` (0x00A9FF88) |
| Build | `formationPickEntry` (0x00A8E2F0) | `roboBattleStartup` (0x00AA00F8) |
| Run | `sceneStartSubsystem` (0x00A85B38) | `roboBattleMainLoop` (0x00AA0910) |
| Tear down | `battleSceneTeardown` (0x00A85B50) | `battleShutdown` (0x00AA0088) |
| Count | `battleCountersAddBattle(0)` | `battleCountersAddBattle(1)` |
| After | sound stopped, `battleSpoilsSpinWait`, the scene hook `gRoboSceneHookTable[0]` cleared, the result screen `battleResultRunOnce(options)` unless the soft reset was pressed | same, with the option value 1 |

The result screen and the counters are described on [Party and growth](party-and-growth.md) and [Battle rules and flow](battle.md#battle-records).

The sequence diagram shows the E.S. path.

```mermaid
sequenceDiagram
    participant M as battleRequestRun (main)
    participant R as roboBattleStateReset
    participant S as roboBattleStartup
    participant L as roboBattleMainLoop
    participant D as battleShutdown
    participant C as battleCountersAddBattle
    M->>M: clear frame, reset sound slot 1
    M->>R: threadFlags & 1 set
    R-->>M: every battle module reset
    M->>S: build the battle
    S-->>M: map, units, script started
    M->>L: run
    L-->>M: resumeRequested (win, lose, escape, soft reset)
    M->>D: stats back to the party, actors removed
    M->>C: count an E.S. battle (1)
    M->>M: result screen unless soft reset
```

### The reset

`roboBattleStateReset` (in `src/ov02/battle_state.c`) clears `gRoboBattleTable` and then calls the reset of every module the E.S. battle uses, in this order: the sound slots, the callback and slot tables, the frame counter of the engine, the virtual pad, the sound slot system and its toggles, the battle record stub, the Boost gauges, the entry pools, the map records, the unit table, the battle tables, the script images, the turn machine of the character battle, the action session queues, the battle record queue, the targeting slots, the scene state, a sound flag, the flow state machine (`roboBattleFlowInit`), the effect reference counts (`roboEffectRefsReset`), the attack sequence (`roboAttackSeqClear`), the camera trigger (`battleCameraShotReset`), the turn order (`roboOrderReset`), the command memory (`unitCommandSlotsReset`), the source table of the menus, the timing of the GIF state, and finally the round counter (`roboUnitTableSerialBump`). The details of each module are on [The battle engine](battle-engine.md).

### roboBattleStartup

`roboBattleStartup` (0x00AA00F8) builds the battle. It runs these steps:

1. The key of the map file is made from the map number: `mapModelKeyMake(battleMapNumberGet())` (see [The map record](battle-engine.md#the-map-record)). The pool block with tag `0xCF010001` is looked up. It must exist, or the game stops with "The battle map memory is not allocated".
2. The clear colour of the scene (bytes +0x40 to +0x43 of `gSceneScriptHandlerBlock`) becomes black with alpha 0x80, and the window of the active camera covers the whole screen, 512 by 448.
3. The start mode is read from the thread block into `secondaryCounter` (see [The start mode](#the-start-mode)).
4. `roboEnemyListBuild` decides the enemies (see [The enemy list](#the-enemy-list)).
5. The map block is tagged with the map key and the map record is set up with `roboMapInit` (see [The battle map](#the-battle-map)). The effect scene mode becomes 0 and the crossing samples of the effect code are switched off (`scSampleEnableClear`).
6. The enemies are placed in slots 4 onwards in list order. Each gets `battleActorInit` with its id. The first five also get a unit and a model. `enemyResult` becomes the count, at most 5, and `remainingEnemies` the full count.
7. The party is placed in slots 0 onwards from the current roster. Each non-zero entry gets `battleActorInit`, the first three also a unit and a model. `playerResult` becomes the count, at most 3.
8. The leader is marked (see [The leader and manual control](#the-leader-and-manual-control)).
9. The battle script starts: `roboScriptStart` links and starts the image in native buffer 1, `roboScriptEnqueueRequest("mainLoop", 3, 0, 0, 0)` sends the `mainLoop` request and `roboScriptRunThreads` runs the threads once. The script can set the special flag word, the field type and the map angle in this first run, because the next steps read them.
10. The special flag word moves the map (see [The special flag word](#the-special-flag-word)).
11. The field type (`batMapFieldTypeGet`, the value of the native `mapFieldType`) becomes the mode of the effect key table (`sefSetFieldType`) and the `battleMode` of the map record. The map angle (`batMapAngleGet`, the value of the native `mapAngle`) becomes the yaw of the map.
12. When the field type is neither 1 nor 2, every present unit gets shadow kind 2.
13. The light set of the battle gets its default values (`xglLightSetDefaults(lightBlockGet())`).
14. The scene hook of the main executable, `gRoboSceneHookTable[0]` (0x004C83D0), is set to `roboSceneHookCall`, which calls `faceCutInsDraw` once per frame.

### The enemy list

`roboEnemyListBuild` fills `gRoboEnemyList`:

1. The list is cleared.
2. When the thread block names a lead enemy (`gBattleRequest.unk_00`), `formationPickEntry` of `src/ov02/formation_records.c` picks a formation. It chooses at random among the formation blocks whose lead is that enemy, whose rank fits the current place, and whose enemies are all in the encounter list of the field. It writes up to five enemy ids into the enemy records and returns byte +5 of the block, the number of reinforcements. Without such a block the lead enemy alone is used and the result is 0.
3. Every non-zero id of the first five enemy records is appended to the list. The enemy record table has six records (`ENEMY_RECORD_COUNT`), but a formation fills at most five, so the loop stops at five (`ENEMY_RECORD_SLOTS`).
4. For each reinforcement, a copy of a randomly chosen listed id (`xglSRand() % listedCount`) is appended.

The reinforcements are therefore copies of enemies already in the formation. With five enemies on the field and four reinforcements the list reaches its nine entries. The debug battle loop of `src/ov02/test.c` has an "enemy add" menu with the choices none, 1, 2, 3 and 4, which matches this limit. The list itself has no bound check.

### The start mode

The start mode, stored in `secondaryCounter`, is taken from the thread block in this order of priority:

| Condition | Start mode | First round | Facing at the start | Opening line |
| --- | --- | --- | --- | --- |
| thread flag 0x20 | 5 | the leader first, then all others sorted | normal | none |
| thread mode 3 (the enemies came from behind) | 2 | only the enemies act | the party faces away | battle string 60 |
| thread mode 2 (the party came from behind) | 1 | only the party acts | the enemies face away | battle string 59 |
| thread flag 8 and thread mode 0 (a head start) | 3 | the party, then the enemies | normal | battle string 58, and the Anima bonus |
| anything else | 0 | all units sorted together | normal | none |

The meaning of the thread modes and flags is described in [The thread block from the field](battle.md#the-thread-block-from-the-field). The order of the first round is built by `roboOrderStart` (see [Turn order](#turn-order)). A unit that faces away has `BATTLE_UNIT_FACING_AWAY` (0x400) in the targeting flags of its unit. It is placed with its back to the other side and turns round at the end of the first round. The opening line and the Anima bonus are shown by flow state 1 (see [The opening](#the-opening-and-the-anima-bonus)). Thread flag 0x20 (`BATTLE_REQUEST_SLOT_SAVED`) is set by `gameSuspendPlaceScript` of `src/main/gameScene.c` when the battle starts and the first entry of the encounter's thread table names a script thread slot (`threadSlot` 0 or more). That slot is saved in `currentThreadSlot`, and the natives `roboScriptNativeTutorial` and `batTutorial` return it to the scripts (-1 without the flag). So start mode 5 is the start of every battle whose encounter carries a script thread.

### The special flag word

The battle script can give a battle special rules through the native `specialFlag`, which writes its argument into `gRoboBattleTable.specialFlags`. Its accessors are `roboSpecialFlagsGet` and `roboSpecialFlagsSet`, and the native function is `roboScriptNativeSpecialFlag`. The code tests these bits:

| Bit | Read by | Effect |
| --- | --- | --- |
| 0x1 | the attack sequence | Passed to `moveScriptParamInit` as a selection flag of the move script (see [E.S. battle commands](es-battle-commands.md)) |
| 0x2 | `roboPosPlaceRow` | All units are placed at height 30 |
| 0x4 | `roboBattleStartup` | The map is moved to height +15 |
| 0x8 | `roboPosPlaceRow` | All units are placed at height 0 |
| 0x10 | `roboPosPlaceRow` | All units are placed at height 10 |
| 0x20 | `roboPosPlaceRow` | All units are placed at height 15 |
| 0x40 | `src/ov02/robo_pos.c` | A fixed layout: the enemies are not shuffled and the first grouping of each enemy count is used |
| 0x80 | `roboBattleStartup` | The map is moved to height -10 |
| 0x100 | `roboBattleStartup` | The map is moved to height -20 |
| 0x200 | `roboBattleStartup` | The map is moved to height -30 |

The height bits of the units are tested in the order 0x8, 0x10, 0x20, 0x2, and the map bits in the order 0x4, 0x80, 0x100, 0x200. When several are set, the last one tested wins. A map moved down by 30 leaves the units 30 units higher above its ground.

### The battle map

The battle map record (`RoboBattleState`, `include/ov02/robo_map.h`, 0x1C0 bytes) is the field `state` of the battle table. Its functions sit in `src/ov02/robo_map.c`. They reuse the map record of the engine (see [The map record](battle-engine.md#the-map-record)), and `roboMapSpawnModel` creates the map model with `battleMapRecordCreate`.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| +0x00 | `BattleMapRecord *` | `monster` | The engine's map record, which owns the actor of the map |
| +0x04 | `const char *` | `modelName` | The key of the map file, used as pool tag |
| +0x10 | Vector4 | `position` | Position of the map, copied to its actor every frame |
| +0x20 | Vector4 | `rotation` | Rotation of the map. `x` and `y` are copied to its actor |
| +0x30 | `XenoLight` | `light` | The light set of the battle |
| +0x1B0 | int | `battleMode` | The field type |
| +0x1B4 | int | `applyFacingOffset` | While set, `facingOffset` is taken off the yaw of the map |
| +0x1B8 | float | `facingOffset` | A yaw offset written by `src/ov02/roboFacing.c` |

`roboMapInit(record, key)` clears the record, stores the key, puts position and rotation on the zero vector and calls `roboMapSpawnModel`, which:

1. Spawns the engine's map record with `battleMapRecordCreate(key)` and takes its actor.
2. Sets the light set to its defaults.
3. Opens the map file (the pool block of the key) as a payload. Its first two sections become the model and texture of the actor. A fourth section, when present, is the sound of the map and goes to `seLoadEventBank`.
4. Sets shadow kind 0 and 0.4 into the float at +0xA0 of the actor and rebuilds the actor's buffers.
5. Sets the four light directions from pairs of angles (pitch, yaw) with `cfeDirectionFromAngles`: -75 and 90 degrees, -45 and 270 degrees, -45 and 0 degrees, and -75 and 20 degrees.
6. Shows the actor.

The other functions of the file:

| Function | What it does |
| --- | --- |
| `roboMapApplyTransform(record)` | Called every frame by the main loop. Copies the position and the x and y rotation to the map's actor, minus `facingOffset` on the yaw while `applyFacingOffset` is set |
| `roboMapDestroy(record)` | Stops the event sound of the battle, releases the engine record and clears the record. Called by `battleShutdown` |
| `roboMapSetFieldType(record, type)` | Stores the field type |
| `roboMapSetPosition(record, vector)` | Stores the position |
| `roboMapSetYaw`, `roboMapSetAngles` | Store the yaw, or the pitch and the yaw. The native `mapRotXY` sets both, from hundredths of a degree |
| `roboMapIsAirField(record)` | True when the field type of the battle's own record is 1 or 2. The argument is not read |

The **field type** is the value of the native `mapFieldType`. The source stores it in `gMapFieldType` through `batMapFieldTypeSet` (`src/ov02/battleSoundNatives.c`). Field types 1 and 2 change the battle in two places. No unit gets a ground shadow (shadow kind 2 is only given on other field types), and every unit counts as airborne, so that its idle and turn motions are the flying ones (see [Motions](#motions)). The battle scripts of `bat\us\` set the value in their `main` routine with `mapFieldType(n)`. Field type 1 is set by `HAK_B12.sb` and `SPC_B01.sb`, field type 2 by `HAK_B09.sb`, `MIK_B04.sb`, `RAV_B04.sb` and `ZDA_B05.sb`, field type 3 by `MIK_B01.sb`, `MIK_B02.sb` and `REN_B01.sb`, and field type 4 by `HAK_B03.sb`, `HAK_B05.sb`, `HAK_B08.sb` and `HAK_B10.sb`. The other three E.S. battle scripts (`MER_B02.sb`, `MIK_B06.sb`, `ZDA_B03.sb`) do not call it and keep the value 0 that `battleMapStateReset` writes when the overlay registers its natives. One character battle script, `MIK_B03.sb`, also sets field type 3, which has no effect there because only the E.S. battle reads the value. So in six E.S. battles every unit flies and casts no ground shadow. The field type is also the mode of the effect key table, which turns three flags of the effect code on or off (see [Effects (sef)](../libraries/sef.md)).

## The main loop

`roboBattleMainLoop` (0x00AA0910) is the frame loop of the E.S. battle. It reads pad 0 and calls `roboBattleStart` once, then repeats these steps until `resumeRequested` is set:

1. The first time the opening sound is ready (`seReleaseIfReady`), `soundSlotStartIfFlag` starts it, `battleEnded` is set and `openingSoundStarted` records that this happened.
2. `pxyEnableFlag8` and `pxySetFieldMode(1)` prepare the model draw path (see [Rendering](../architecture/rendering.md)).
3. `roboIsEnabled` is asked whether the battle runs. It always answers 1. While it runs, the sound is unpaused and the caption slots are updated.
4. For all 13 slots `battleActorApplyEntryFlags` reads the effect flags of the unit's model: flag 0x10 freezes the motion (status bit 1, logged "%s MOTOFF"), flag 0x8 lets it run again ("%s MOTON"), and flag 0x10000000 sets `unk_230[0]`.
5. For all 13 slots the defeat callback runs (`battleActorRunCallback`).
6. `roboBattleFlowStep(pad)` runs the flow state machine (see [The flow states](#the-flow-states)).
7. `roboAttackSeqUpdate` runs the attack sequence (see [E.S. battle commands](es-battle-commands.md)).
8. For all 13 slots `roboActorSteerTowardTarget` moves the actors (see [Steering](#steering-each-frame)).
9. `roboMapApplyTransform` places the map.
10. `XenoActorDoit` updates every actor, `roboAttackSeqResetKeyRanges` clears the stored foot samples of every unit (`scWaterCrossingReset`) after the attack sequence placed the actors again, so that the jump does not count as a crossing of the water, `sefFrameUpdate` updates the effects.
11. `battleCameraShotUpdate` runs one step of the battle camera director while a camera shot is armed (see [Cameras](cameras.md)).
12. `entryCancelCurrent` runs the update step of the E.S. battle screen (see [The battle screen](battle-hud.md#the-es-front-end)).
13. The frame counter `flag` goes up by one unless it is at 0xFFFFFFFF.
14. `pxyEnableFlag80000`, `pxyLoadCurrentLight` with the map record, `XenoActorDisp` draw the frame, `xglSleep` waits for the next one.
15. While `battleEnded` is set, holding L1, R1 and SELECT and pressing START (the soft reset of the game) sets `exitRequested`.
16. When both `battleEnded` and `exitRequested` are set, the loop sets bit 26 of the effect flags and `gSoftResetPressed`, sets `gRoboStartupStage` to 0, requests resume action 3 and moves the flow to state 4.

The flag that the source calls `battleEnded` is cleared while reinforcements are being loaded and set again afterwards (see [The after-action phases](#the-after-action-phases)), so it gates the soft reset and does not mark the end of the battle. The source also names the setter `roboSoftResetAllowSet` and the clearer `roboSoftResetAllowClear`. The unused `roboBattleExitRequest` sets `exitRequested` directly.

The flowchart shows one frame.

```mermaid
flowchart TD
    A["roboBattleMainLoop"] --> B{"resumeRequested?"}
    B -- yes --> Z["return to battleRequestRun"]
    B -- no --> C["opening sound ready once<br/>battleEnded = 1"]
    C --> D["pxyEnableFlag8<br/>pxySetFieldMode"]
    D --> E["13 x battleActorApplyEntryFlags<br/>13 x defeat callback"]
    E --> F["roboBattleFlowStep(pad)"]
    F --> G["roboAttackSeqUpdate"]
    G --> H["13 x roboActorSteerTowardTarget<br/>roboMapApplyTransform"]
    H --> I["XenoActorDoit<br/>sefFrameUpdate<br/>battleCameraShotUpdate<br/>entryCancelCurrent"]
    I --> J["XenoActorDisp<br/>xglSleep"]
    J --> K{"soft reset entered<br/>and battleEnded?"}
    K -- yes --> L["resume action 3<br/>flow state 4"]
    K -- no --> B
    L --> B
```

### The battle start

`roboBattleStart` runs once, at the top of the main loop. It:

1. Starts the turn order with the start mode (`roboOrderStart`), which also marks the units that face away.
2. Places all units with `roboPosLayoutBattle` (see [Positions](#positions)).
3. Clears `unk_2840` and `resumeRequested`.
4. Resets the flow state machine, closes any open menu (`battleSourceEntryEnd`) and clears the attack sequence.
5. Resets every present actor with `battleActorResetToStart`: the idle defeat callback, a cleared push curve, no Anima mode, an empty command queue, turn counter 1, full opacity, actor state 1, and 30 settling passes of the dynamics (`battleActorRequestSlotState`, which calls `XenoActorSetSolverPasses(model, 30)`, see [Actors](../libraries/actors.md)).
6. Sets the Anima points to 0 for every actor whose points are fixed (see [Fixed Anima points](#fixed-anima-points)).
7. Checks that the order has a current entry, with the assert `"RBOrderGetCurrentPos() < RBOrderGetNum()"`, which gives the original names of the order functions.
8. Enters flow state 1, the opening.

The debug battle loop calls the same function through `battleBenchRoundStart`.

## The flow states

### The state record

The E.S. battle is driven by a small state machine in `src/ov02/robo_state.c`. Its record `gRoboBattleFlowState` (`RoboBattleFlowState`, 0x00AC9020) holds the current state as a pair of callbacks, and a second counter, the after-action phase, that runs beside the state.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| +0x00 | int | `stateFrames` | Frames in the current state. Cleared when the state changes. The callbacks of the timed states count it up themselves |
| +0x04 | int | `isStartState` | 1 in state 0, the input state |
| +0x08 | int | `isStartStateCopy` | A second copy of the same flag. While set, the command queue of the current unit is executed every frame |
| +0x0C | function pointer | `enterCallback` | Called first in every frame |
| +0x10 | function pointer | `leaveCallback` | Called in the middle of every frame |
| +0x14 | int | `flowPhase` | The after-action phase, 0 to 8 |
| +0x18 | int | `flowSlots[0]` | Phase of the countdown wait (`waitPhase`) |
| +0x1C | `BattleActor *` | `flowSlots[1]` | The unit of the countdown wait (`waitActor`) |
| +0x20 | float | `flowSlots[2]` | Time left in the countdown wait (`waitTimer`) |
| +0x24 | int | `active` | While set, the menus of state 0 read the pad |
| +0x28 | byte[0x88] | `unk_28` | Not used here except +8 into it, which serves as an empty pad record for the menus |

The after-action phase has two names in the source. The field is `flowPhase`, but most code reads and writes it through the label `gRoboFlowPhase` (0x00AC9034) and the functions `roboFlowPhaseGet` and `roboFlowPhaseIsIdle`, which reach the same word. The script native `eventEnd` (`roboScriptNativeEventEndWait`) uses it to wait until the after-action phases are done. `roboBattleFlowInit` clears the record, sets `active` and enters state 0 with phase 0.

`roboBattleFlowSetState(state, file, line)` changes the state. It stops the game with `"eState < RSTATE_NUM"` for a state of 13 or more, clears `stateFrames`, takes the two callbacks from row `state` of `gRoboBattleFlowStateTable` (0x00ABC010) and sets both start flags for state 0 and clears them for every other state. Each row of the table has three words: the enter callback, the leave callback and the name of the state. The names are left in the game and give the original meaning of each state.

| State | Name | Enter callback | Leave callback | Entered from |
| --- | --- | --- | --- | --- |
| 0 | `state_input` | none | none | the start of each turn, the end of a wait, the end check |
| 1 | `state_battle_start` | `roboBattleFlowAnimaBonusStep` | none | `roboBattleStart` |
| 2 | `state_attack_wait` | `roboBattleFlowTraceAttackIdle` | none | an attack, a secondary action or an item command |
| 3 | `state_motion_stand_wait` | `roboBattleFlowFinishUnit` | none | an Anima Awakening, the charge |
| 4 | `state_wait` | none | none | the endings and the soft reset |
| 5 | `state_motion_stand_next` | `roboBattleFlowSetScriptIfActive` | none | the skip command |
| 6 | `state_charge_next` | `roboBattleFlowChargeNext` | none | the charge command |
| 7 | `state_fade_complete_next` | `roboBattleFlowSetScriptOnIdle` | none | not entered by the files of the E.S. battle |
| 8 | `state_attack_final_next` | `roboBattleFlowRunSeqSetScript` | none | the end of an attack sequence |
| 9 | `state_kaogura_complete_next` | `roboBattleFlowSetScriptOnFlag` | none | not entered by the files of the E.S. battle |
| 10 | `state_player_win` | none | `roboBattleFlowPlayerWin` | the end check |
| 11 | `state_player_lose` | none | `roboBattleFlowPlayerLose` | the end check |
| 12 | `state_player_escape` | none | `roboBattleFlowPlayerEscape` | the escape command |

"none" is one of the empty callbacks `roboBattleFlowStubEnter` and `roboBattleFlowStubLeave`. The callbacks receive the address of the record, so a timed callback receives `&stateFrames` and counts it up. `kaogura` in the name of state 9 is "face picture" (`kao` is "face"), the face pictures that speak during a battle (see [E.S. battle commands](es-battle-commands.md)). The states that end with `_next` wait for something and then start the after-action phases: they set phase 1 and return to state 0.

| State | Waits for |
| --- | --- |
| 2 | the attack sequence to finish (`roboAttackSeqIsActive` false), then state 0 without the after-action phases. The attack sequence itself moves to state 8 at its end |
| 3 | the current unit to stand idle again (actor state 1 or 2). Then its command queue is cleared, the menu or the thinking starts again (`roboActorStartEntry`) and the flow returns to state 0, so the unit acts again in the same turn |
| 5 | the current unit to stand idle (it must be present, or `"RoboIsEnable(pRobo)"` stops the game) |
| 6 | the charge motion (see [Charge](#charge)) |
| 7 | the entry queue of the battle screen to be empty |
| 8 | nothing: it ends the attack sequence with `roboAttackSeqEnd` |
| 9 | every sound slot to be free |

### One step of the flow

`roboBattleFlowStep(pad)` runs once per frame from the main loop. It does these steps in order:

1. Calls the enter callback of the current state.
2. Runs the after-action phases 1 to 4 when the phase has that value. A phase function that moves to the next phase lets the next check run in the same frame.
3. Calls the leave callback.
4. Runs the phases 5 and 6.
5. In phase 7, and only while the flow is in state 0, advances the turn order (`roboOrderAdvanceDefault`). When the order ran past its end, `roboBattleFlowEndTurnUnits` closes the round. Then the phase returns to 0 and `roboBattleTurnBegin` starts the turn of the next unit.
6. Runs the threads of the battle script (`roboScriptRunThreads`).
7. In phase 0, runs the callbacks of the battle menus (`battleSourceCallbacksRun`) with the pad when the flow is in state 0 and `active` is set, and with an empty pad otherwise.
8. Updates the flags of the voice code with the pad (`battleMessageUpdateFlags`).
9. While `isStartStateCopy` is set, executes the command queue of the current unit (`queueExecuteCurrent`, see [E.S. battle commands](es-battle-commands.md)).

The command ids that `queueExecuteCurrent` executes decide the next state. An attack (ids 6 to 11), a secondary action (15 to 17) or an item (18) move to state 2. An Anima Awakening (12 to 14) moves to state 3. The skip (1) moves to state 5, the charge (5) to state 6 and the escape (4) to state 12. The commands are described on [E.S. battle commands](es-battle-commands.md).

The state diagram shows the states and the moves between them.

```mermaid
stateDiagram-v2
    [*] --> S1: roboBattleStart
    S1: 1 state_battle_start
    S0: 0 state_input
    S2: 2 state_attack_wait
    S3: 3 state_motion_stand_wait
    S5: 5 state_motion_stand_next
    S6: 6 state_charge_next
    S8: 8 state_attack_final_next
    S10: 10 state_player_win
    S11: 11 state_player_lose
    S12: 12 state_player_escape
    S4: 4 state_wait
    S1 --> S0: frame 50<br/>roboBattleTurnBegin
    S0 --> S2: attack, secondary, item
    S0 --> S3: Anima Awakening
    S0 --> S5: skip
    S0 --> S6: charge
    S0 --> S12: escape
    S2 --> S8: end of the attack sequence
    S2 --> S0: sequence idle
    S8 --> S0: phase 1
    S3 --> S0: menu again
    S5 --> S0: phase 1
    S6 --> S0: phase 1
    S0 --> S10: no enemies left
    S0 --> S11: no party left
    S10 --> S4: resume 1
    S11 --> S4: resume 2
    S12 --> S4: resume 3
    S4 --> [*]
```

### The after-action phases

After every action of a unit the phases 1 to 7 run as a chain. The chain looks after the countdown status of the acting unit, the defeat sequences, the end of the battle, the reinforcements, and the step to the next unit.

| Phase | Function | What happens |
| --- | --- | --- |
| 1 | `roboBattleFlowResetSlots` | Clears the countdown wait record and moves to phase 2 |
| 2 | `roboBattleFlowDeadWaitStart` | Waits until no defeat sequence runs. Then ends the action of the current unit with `battleActorEndAction` and checks its countdown with `battleActorCountdownCheck`. When the countdown fired, the wait record takes the unit with 50.0 time units and the chain moves to phase 3. Otherwise it moves to phase 4 |
| 3 | `roboBattleFlowDeadWaitTick` | Counts the 50 time units down by the time step of the frame. At 0, starts the defeat sequence of the unit if its HP is 0. Then waits until no defeat sequence runs and moves to phase 4 |
| 4 | `roboBattleFlowSelectEndState` | Retires every finished defeat sequence (see [Retiring a fallen unit](#retiring-a-fallen-unit)). Counts the units still in the fight on each side. With no party unit left it sets phase 8 and state 11, with no enemy left phase 8 and state 10. Otherwise phase 5 and state 0 |
| 5 | `roboBattleFlowReserveUnits` | Prepares the reserves that take free places (see [Reinforcements](#reinforcements-and-the-reserve)) and moves to phase 6 |
| 6 | `roboBattleFlowFinishAllUnits` | Waits until the read queue is empty, lets every prepared reserve enter the battle and moves to phase 7 |
| 7 | in `roboBattleFlowStep` | Advances the turn order, closes the round when it ran out, sets phase 0 and starts the next turn |
| 8 | none | No function runs. The battle is over and the ending state runs |

"Time units" here and in the defeat sequences are the frames of the battle scaled by `xglCameraGetFrameStep`, the time step of the camera library (see [Cameras](cameras.md)). At the normal time step of 1.0 a time unit is one frame.

`battleActorEndAction` is the end of an action for the unit that acted. It counts down the running Anima Awakening (see [Anima Awakening](#anima-awakening)), releases the current sound slot, releases the weapon of a special attack (slot 3), shows weapons 0 and 1 again, stops facing the target, clears the source slots of the menus, sets flag 0x8000 (acted in this round), publishes the entry records of the screen and raises the turn counter `turnCount`.

The flowchart shows the chain.

```mermaid
flowchart TD
    W["a wait state ends<br/>phase = 1, state 0"] --> P1["phase 1<br/>clear the wait record"]
    P1 --> P2{"phase 2<br/>a defeat sequence running?"}
    P2 -- yes --> P2
    P2 -- no --> U["battleActorEndAction(current)<br/>battleActorCountdownCheck(current)"]
    U -- "countdown fired" --> P3["phase 3<br/>wait 50 time units"]
    U -- "no countdown" --> P4
    P3 --> D{"HP 0?"}
    D -- yes --> DS["roboDeadseqStart"]
    D -- no --> P3b["wait for defeat sequences"]
    DS --> P3b
    P3b --> P4{"phase 4<br/>retire fallen units<br/>who is left?"}
    P4 -- "no party unit" --> Lose["phase 8<br/>state 11"]
    P4 -- "no enemy" --> Win["phase 8<br/>state 10"]
    P4 -- "both sides" --> P5["phase 5<br/>bind reserves to free places"]
    P5 --> P6["phase 6<br/>read queue empty?<br/>reserves enter"]
    P6 --> P7["phase 7<br/>advance the order"]
    P7 --> R{"order ran out?"}
    R -- yes --> E["close the round<br/>build a new order"]
    R -- no --> TB
    E --> TB["phase 0<br/>roboBattleTurnBegin"]
```

### The countdown status

`battleActorCountdownCheck` checks the status 0x4000 of row 0 of the acting unit and ends a countdown. When the value of the status (`calcStatGet(unit, 0, 0x4000)`) is above 0, the function:

1. Closes the menus (`entryTeardown`), resets the effect world (`roboEffectsCleanup(1)`), spawns the Anima and status effects of the unit again (`battleActorApplyModeFlags(actor, 3)`), puts the unit back on its home position and turns it to face home.
2. Arms camera mode 0x10 on the unit and its target.
3. Shows battle string 50 plus the value of the status (`stringTableEntryGet(value + 0x32)`). In the string section of `bat\us\batdat.bin` string 51 is "F Mine Explosion" and strings 52 to 57 are "One turn to explosion." to "Six turns to explosion.", so a value of 2 to 7 announces the turns left and the value 1 announces the explosion.
4. When the value is 1, the countdown ends. The unit plays actor state 30 (a hit motion), voice 0x29 and effect event 0xD, and loses 80 percent of its maximum HP (`COUNTDOWN_HP_PERCENT`, 0x50). The damage number is shown and the status reset events are posted. With any other value the unit returns to idle (actor state 1).
5. Asks for 30 settling passes of the model.

In every case the function then calls `calcStatTurn`, the end-of-turn tick of the statuses of the unit (see [Duration](battle.md#duration)), which counts the countdown down by one. The function returns 1 when the status was there, and the flow then waits in phase 3 for 50 time units, after which a unit left at 0 HP starts its defeat sequence. [Status effects](battle.md#two-rows-of-32) lists status 0x4000 as unused in character battles. In the E.S. battle it is the countdown of an F Mine, which takes 80 percent of the maximum HP when it explodes.

### Closing a round

`roboOrderAdvance` returns 1 when the order ran out and a new one was built (see [Turn order](#turn-order)). Then `roboBattleFlowEndTurnUnits` logs "All units have finished acting. Updating the list." and, for every present unit, clears flag 0x8000 and applies a pending half turn (`battleActorApplyPendingHalfTurn`): a unit that was placed facing away turns round now, at the end of the first round. Then the active records of the battle screen are rebuilt (`battleActiveRecordsRebuild`) and the round counter `serial` goes up by one.

The source declares `roboOrderAdvanceDefault` as a function without a result, but it ends by calling `roboOrderAdvance(0)`, whose result stays in the result register, and `roboBattleFlowStep` reads it. The value that the flow tests is therefore the "order ran out" result of `roboOrderAdvance`.

### The beginning of a turn

`roboBattleTurnBegin` (0x00AA0C30) starts the turn of the unit under the order cursor. It runs at the end of the opening and after every phase 7.

1. When the order cursor is 0 (the first unit of a round), the active records of the battle screen are rebuilt.
2. `roboParamEnsureActive` makes sure that the party has a leader.
3. `roboEffectsCleanup(0)` releases the effect records whose owners are no longer listed (`sefReleaseUnlistedEffects`). The source calls the function an activation, but its two branches are effect clean-ups: 1 resets the whole effect world (`sefResetEffectWorld`) and 0 releases the unlisted records.
4. The attack sequence is cleared, the facing offset of the map (`applyFacingOffset`, +0x1B4 of the map record) is cleared and the menus are closed (`entryTeardown`).
5. Every present actor is reset for the turn with `battleActorResetForTurn` (see below).
6. The current actor begins its turn with `battleActorBeginEntry`.
7. The battle script receives a `"think"` request (mode 4) for the actor, and `roboActorStartEntry` opens the menu for a manual unit or lets the script think for the others.
8. The flow enters state 0, and the dead list is emptied (`battleUnitCount` 0).

`battleActorResetForTurn` puts every unit back in its idle pose. It clears `unk_240`, the unit command queue and the push curve, resets the motion state flags, picks a new target when the old one is gone (the first present opponent), moves the unit to its home position facing home, and starts actor state 1 (idle). An enemy also starts its idle motion at a different frame, so that the enemies do not move in step: the offset is `((slot - 4) % 5) * 4` frames (`ENEMY_STAGGER_SLOTS` 5, `ENEMY_STAGGER_FRAMES` 4), used only when it is less than 0.4 of the length of the idle motion (`ENEMY_STAGGER_RANGE_SHARE`). Then the opacity is set to 1.0, the Anima effect and the status effects are spawned again and the model is shown (`battleActorApplyModeFlags(actor, 3)`), the model gets its 30 settling passes, and facing home is switched off.

`battleActorBeginEntry` prepares the acting unit. It turns the unit to its target and keeps it turned (flag 0x4), sets the delay gauge to 1, clears bit 0x2000 of the targeting flags of the unit (set by a charge), adds `maxEp` to the EN of the unit (`battleEpAddClamped`, so the EN is full again), clears the command queue, publishes the entry records of the screen, fills the unit info of the screen (`battleEntryInfoFromOwner`), commits pending source records and marks the target slots of the menus.

The sequence diagram shows the start of a turn.

```mermaid
sequenceDiagram
    participant F as roboBattleFlowStep
    participant O as robo_order.c
    participant T as roboBattleTurnBegin
    participant A as battle actors
    participant S as battle script
    participant M as robo_menu.c
    F->>O: phase 7: roboOrderAdvanceDefault
    O-->>F: 1 when a new round was built
    F->>F: roboBattleFlowEndTurnUnits (new round only)
    F->>T: phase 0
    T->>A: 13 x battleActorResetForTurn
    T->>A: battleActorBeginEntry(current)<br/>EN refilled, gauge 1
    T->>S: request "think" (mode 4)
    T->>M: roboActorStartEntry(current)
    M-->>T: menu for a manual unit, thinking otherwise
    T->>F: state 0
```

### The opening and the Anima bonus

State 1 is the opening of the battle. Its enter callback `roboBattleFlowAnimaBonusStep` counts the frames of the state.

- At frame 0 it arms camera mode 24, the opening shot, and releases the opening sound when it is ready (`seReleaseIfReady`).
- At frame 15 it gives the Anima bonus of a head start and shows the opening line.
- From frame 20 to frame 49 the opening can be skipped with CIRCLE, CROSS, SELECT or START (`roboBattleFlowSkipRequested`, logged "Effect skip"), which jumps to frame 50.
- At frame 50 and later it calls `roboBattleTurnBegin`, which leaves the state.

The **Anima bonus** is given only when bit 8 of the thread flags is set, the head start of the encounter (see [The thread block from the field](battle.md#the-thread-block-from-the-field)), and only when one of the party E.S. can awaken at all (its `modeNumber` is above 0). A random number from 0 to 99 is compared with `gRoboBonusLevelThresholds` (`{80, 95, 100, 0}`):

| Roll | Bonus levels |
| --- | --- |
| 0 to 79 | 1 |
| 80 to 94 | 2 |
| 95 to 99 | 3 |

The bonus is capped at the highest `modeNumber` of the party. The screen shows it with `esBonusBannerShow(bonus)`. Then each party E.S. gains points: the function finds the highest level the E.S. could start now (3, 2, 1 or 0, by `roboParamCanStartMode`), and adds the difference between the cost of that level plus the bonus (at most level 3) and the cost of that level. The log line reads "ANIMA BONUS point %s %d". The points are clamped as usual (see [Anima points](#anima-points)). An E.S. with 0 points and a bonus of 2 therefore gains 200 points, enough for level 2, if its `modeNumber` allows it.

The opening line depends on the start mode: battle string 58 for start mode 3 (a head start), 59 for start mode 1 (the party came from behind) and 60 for start mode 2 (the enemies came from behind). Then the entry records are published and synchronised.

## Turn order

### The order table

The turn order lives in `gRoboOrderTable` (`RoboOrderTable`, 0x00AC7DF8, 0x78 bytes) in `src/ov02/robo_order.c`. The asserts of the file name it `pOrder` with the fields `nListNum`, `aList` and `nPos`, and the order functions `RBOrderGetCurrentPos` and `RBOrderGetNum`.

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| +0x00 | `RoboOrderEntry[13]` | `orderEntries` | The entries, 8 bytes each: the slot of a unit (`key`) and an active flag |
| +0x68 | int | `orderEntryCount` | Number of entries (`nListNum`) |
| +0x6C | | `unk_6C` | 4 bytes, not used |
| +0x70 | int | `orderCursor` | The current entry (`nPos`), -1 after a reset |
| +0x74 | int | `currentKey` | The slot of the current entry |

`roboOrderCursorKey` returns the slot of the current unit, or -1 when the cursor is outside the entries. All code that asks for "the current unit" goes through it.

### Building a round

`roboOrderBuild(mode)` builds the order of a round. It resets the table, collects the slots of all present actors and sorts them with `qsort` by `roboOrderCompare`. The comparison takes a random score of each unit from `roboParamRollScore` in `src/ov02/robo_param.c`:

```
score = (100 - speed) * delay + (random % 9) + 1
```

`speed` is the speed of the unit (`BattleStats.speed`, +0x12 of its stat block) and `delay` is the delay of the unit's last turn (see [The delay gauge](#the-delay-gauge)). The lowest score acts first. Equal scores go by slot, so the party wins ties. The random part from 1 to 9 is drawn anew for every comparison, so the order of units with close scores is not stable within one sort.

The mode decides which units enter the order:

| Mode | Entries |
| --- | --- |
| 0 | all units in sorted order |
| 1 | only the party units |
| 2 | only the enemies |
| 3 | the party units, then the enemies, each group in sorted order |
| 4 | the enemies, then the party units |
| 5 | the leader first (the first sorted unit with `active` set), then all other units in sorted order |

At the end the cursor is set to the first entry.

### The first round and the later rounds

`roboOrderStart(startMode)` builds the first round. In start mode 1 it marks every present enemy as facing away (`BATTLE_UNIT_FACING_AWAY` in the targeting flags of its unit), in start mode 2 every party unit. Then it resets the order and advances it once, which builds the order in the start mode. The start modes 1 and 2 therefore give a first round in which only one side acts, mode 3 lets the party act first and mode 5 the leader. Every later round is built in mode 0 by `roboOrderAdvanceDefault`. Mode 4 is never requested.

`roboOrderAdvance(mode)` moves the cursor to the next entry whose unit is present and has HP above 0, and stores its slot in `currentKey`. When the cursor passes the last entry, it builds a new round in the given mode and returns 1. A unit that is defeated in the middle of a round keeps its entry and is skipped when its turn comes.

The flowchart shows how the order moves on.

```mermaid
flowchart TD
    A["roboOrderAdvance(mode)"] --> B["cursor + 1"]
    B --> C{"cursor past the<br/>last entry?"}
    C -- yes --> D["roboOrderBuild(mode)<br/>sort all present units<br/>cursor = 0"]
    D --> E["return 1<br/>new round"]
    C -- no --> F{"unit present<br/>and HP above 0?"}
    F -- no --> B
    F -- yes --> G["currentKey = slot<br/>return 0"]
```

### Other order functions

| Function | What it does |
| --- | --- |
| `roboOrderReset` | Clears the table, cursor -1 |
| `roboOrderAppend(slot)` | Adds an active entry at the end. A full table stops the game (`"pOrder->nListNum < (int)NUM_OF(pOrder->aList)"`). A reserve that enters the battle is appended, so it acts at the end of the current round |
| `roboOrderInsertBefore(key, newKey)` | Inserts an entry in front of the entry of `key` and keeps the cursor on the same unit. Logs "Replacement source not found" when `key` is missing. Nothing calls it |
| `roboOrderClearKey(key)` | Clears the active flag of every entry of a slot. The defeat sequence calls it |
| `roboOrderEntryFindByKey(key)` | The position of the first active entry of a slot, or -1. The menus and the attack sequence use it to show the order |
| `roboOrderEntryKey(position)` | The slot at a position |
| `roboOrderGetCounter`, `roboOrderGetCursor`, `roboOrderCursorOutOfRange` | The count, the cursor, and whether the cursor is outside the entries |
| `roboSpecialFlagsGet`, `roboSpecialFlagsSet` | Read and write the special flag word of the battle table. They have nothing to do with the order (see [The special flag word](#the-special-flag-word)) |

### The delay gauge

`BattleActor.delay` is the delay of a unit. `battleActorBeginEntry` sets it to 1 at the start of every turn, and each command the unit queues adds the low four bits of `unk_0E` of its technique record (see [E.S. battle commands](es-battle-commands.md)), through `roboParamAddDelay`, which keeps the value between 0 and 100 (`ROBO_DELAY_MAX`). A turn with many or slow commands leaves a high gauge, and the unit is sorted later in the next round, because its score grows with `(100 - speed) * delay`. A unit that skipped its turn keeps a gauge of 1 and acts early. The field only affects where the unit is sorted in the next round.

## Parameters, EN and Anima

`src/ov02/robo_param.c` holds the numbers of the E.S. battle that do not belong to the stat block code of the character battle: the EN price of a command, the Anima points, the levels of Anima Awakening, and a few helpers.

### EN

EN is the energy of an E.S. The stat block keeps it in the fields that character battles use for EP: `ep` is the current EN and `maxEp` the maximum. The debug line of an actor prints them as "EN:%d/%d", which gives the name. At the start of each of its turns a unit gets `maxEp` added (clamped to the maximum), so it starts every turn with full EN. The charge empties it.

The EN price of a technique is computed by `roboTechEnCost(actor, tech)`. The source names it a roll wait. It reads the base cost at +0x12 of the technique record (`baseCost`) and scales it by the percentage of the running Anima level:

```
EN cost = baseCost * percent[activeMode] / 10
```

| Running level | Percent |
| --- | --- |
| none (0) | 100 |
| 1 | 80 |
| 2 | 75 |
| 3 | 75 |

The percentages are the even words of `gRoboTableBlock` (`{100, 0, 80, 2, 75, 2, 75, 3, 0, 100, 200, 300}`). The attack sequence pays this cost when the command runs and the menus show it (see [E.S. battle commands](es-battle-commands.md)). An Anima Awakening therefore also makes every attack cheaper by 20 or 25 percent.

### Anima points

Each E.S. collects Anima points in `currentPoints` of its stat block. The debug line shows them as "AN:%d/%d", the current points and the cost of the highest level. 100 points make one level (`ROBO_POINTS_PER_LEVEL`), and the costs of the levels are `gRoboModeCostTable` (words 8 to 11 of `gRoboTableBlock`): 0, 100, 200 and 300. `modeNumber` of the stat block is the highest level the E.S. can reach, 0 to 3. A new stat block gets 1 when bit 0x20 of `motionFlags` is set in its base record (`battleEntryLoadBase` in `src/ov02/calc.c`). The script command behind `formActionKeysAdd` (`src/ov02/battleSoundNatives.c`) raises all four E.S. (keys 13 to 16) to 2 or to 3 and adds the special attacks of the new level to their action keys, so the story unlocks the levels for the whole party at once.

`roboParamAddAnimaPoints(actor, amount)` adds points for an amount of damage. The attack sequence calls it for every damaging hit with the size of the damage, for a unit on the same side as the one the hit concerns (see [E.S. battle commands](es-battle-commands.md)), and the script native `addAnimaPoint` calls it too. It does nothing when the amount is 0 or less, when an Awakening is running, or when `modeNumber` is 0. Otherwise:

```
level = currentPoints / 100                       (must be 0 to 3, "s_anAnimaPointBaseTable")
rate  = currentPoints * 2 / 3 + 100
scale = 100 + Anima boost                          (unit pool bonus 0xD/1)
gain  = gAnimaPointBase[level] + amount * scale / rate / 100
```

`gRoboAnimaPointBaseTable` is `{3, 1, 0, 0}` (its two further words, 25 and 0, are not read). A unit with few points gains a fixed 3 or 1 point per hit on top of the scaled part, and the scaled part shrinks as the points grow: at 0 points 1,000 damage give 3 + 10 = 13 points, at 150 points (rate 200) the same damage gives 1 + 5 = 6 points. An Anima boost bonus of the unit's equipment adds its percentage to the scale ("Anima boost +%d% scale:%d"). When the gain crosses a multiple of 100, the unit speaks: voice 0x22 when the points have reached the cost of its highest level, voice 0x21 otherwise.

`roboParamAdjustCurrent(actor, delta)` adds or subtracts points. The result is kept between 0 and the cost of `modeNumber`, so the points never exceed what the highest level needs.

### Fixed Anima points

`roboParamPointsAreFixed` is true for the E.S. with battle key 13 while the save state index (`storyProgressGet`, the story progress) is from 0xBC to 0xBF. During that part of the story the points of that E.S. are not changed by `roboParamAdjustCurrent`, it cannot awaken, and `roboBattleStart` sets its points to 0 at the start of each battle. While the points are fixed, the help text of the Anima row is battle string 31, "Vessel of Anima is missing." (see [E.S. battle commands](es-battle-commands.md)), so during that stretch of the story the E.S. has no Vessel of Anima.

### Anima Awakening

An Anima Awakening is started by the commands 12 to 14 (levels 1 to 3). `roboParamCanStartMode(actor, level)` allows it when the points are not fixed, no level is running and the points reach the cost of the level. `roboActorModeStart(actor, level)` starts it:

1. A level outside 1 to 3 stops the game (`"1 <= lv && lv <= 3"`).
2. `activeMode` of the stat block becomes the level, `modeActive` is set and `modeWaitCount` gets the duration of the level.
3. Both status rows of the unit are cleared (`calcStatReset` on rows 0 and 1) and the reset events are posted, so an Awakening cures every status.
4. The Anima effect (event 0x14) is spawned and kept in `modeSefHandle`.
5. The cost of the level is paid, unless the actor has flag 0x40000.
6. The unit plays actor state 28, the Awakening motion.

| Level | Cost | Duration (`waitCount`) | EN percent | Attack bonus chance |
| --- | --- | --- | --- | --- |
| 1 | 100 | 2 | 80 | +10 |
| 2 | 200 | 2 | 75 | +20 |
| 3 | 300 | 3 | 75 | +30 |

The durations come from `gRoboModeInitialTable`, which starts at word 1 of `gRoboTableBlock`, as 8-byte records whose first word is the duration. The second word of each record is not read.

The duration counts actions. `battleActorEndAction` runs at the end of every turn of the unit. With a count of 2 or more it subtracts one, with a count of 1 it ends the Awakening. The command that starts the Awakening does not end the turn: the flow waits in state 3 and opens the menu again, so the unit acts in the same turn with the Awakening running. Levels 1 and 2 thus last for the turn of the Awakening and the next turn of the unit, and level 3 for one more.

`roboActorModeEnd` ends an Awakening: it releases the effect and clears `modeWaitCount`, `modeSefHandle`, `modeActive` and `activeMode`. A defeat and the removal of an actor end it too. `modeActive` is cleared when the unit uses its first action (`roboParamApplyId`). `roboModeIsActive(actor, level)` is true while `modeActive` is set, the level is running and the key record of the E.S. has a value for that level (`actionKeys[level - 1]` of its experience record), so it offers the special attack of the level only once, right after the Awakening (see [E.S. battle commands](es-battle-commands.md)).

`battleActorApplyModeFlags(actor, flags)` keeps the effects alive across the resets of a turn: with bit 2 and a level running it releases the Anima effect and spawns event 0x15 in its place, with bit 1 it spawns the status effects of the unit (see [Effects](#effects)), and in every case it shows the model.

The state diagram shows the levels of one E.S.

```mermaid
stateDiagram-v2
    [*] --> Collecting
    Collecting --> Collecting: damage dealt or taken<br/>roboParamAddAnimaPoints
    Collecting --> Awakened: command 12 to 14<br/>points >= cost, cost paid
    Awakened --> Awakened: end of turn<br/>modeWaitCount - 1
    Awakened --> Collecting: modeWaitCount was 1<br/>roboActorModeEnd
    Awakened --> Collecting: defeat or removal
```

### Other parameter helpers

| Function | What it does |
| --- | --- |
| `roboParamGetScaledValue(actor)` | `maxHp * (15 + bonus) / 100`, the HP that a charge restores. The bonus is the unit pool bonus 0xD/2 |
| `roboParamRollScore(actor)` | The sort score of the turn order |
| `roboParamAddDelay(actor, delta)` | Adds to the delay gauge, 0 to 100 |
| `roboParamSetActive(actor, flag)` | Makes a unit the leader (and moves the roster cursor to it) or clears the flag |
| `roboParamEnsureActive` | Makes the first present party unit the leader when none is |
| `roboActorIsManual(actor)` | True for a manually controlled unit: `unk_8E` is 3 or the unit is the leader |
| `roboParamSumMatching(kind, subkind, total)` | Sums a unit pool bonus over the party |
| `roboCombinationChanceGet(actor, chance)` | The chance of the bonus attack of a party unit: 10, 20 or 30 for every party unit with an Awakening of level 1, 2 or 3 running (`gRoboModeChanceBonus`), plus `unk_10` of every queued technique. 0 for an enemy |
| `roboParamApplyId(actor, id)` | Clears `modeActive`, counts the action for the E.S. (`specialAttackUseCountIncrement`) and in the battle counters |
| `roboKeySpecialTechGet`, `roboKeyRecordSecondStat` | Values of the experience record of the E.S.: `actionKeys[n]` (or `fallbackValue` without a record) and `actionCounts[n]` |
| `roboKeyTableEntryGet`, `roboTechGet` | Return the key table entry of a battle key and a technique record. The source names them touches, but they are plain lookups |
| `roboKeyEntryValue(actor, entry)` | The effect category of a special death: 200 for an entry of kind 3, `sequenceIndex + 10` (party, key below 18) or `+ 100` (enemies) for kind 4, otherwise `sequenceIndex` |
| `roboActorModeClear`, `roboModeEffectRelease` | Clear the Awakening, release its effect |

The unit pool bonuses are the equipment and skill bonuses of the stat block (see [Equipment and skill bonuses](battle.md#equipment-and-skill-bonuses)). The E.S. battle reads three of kind 0xD: subkind 1 the Anima boost, subkind 2 extra HP for the charge and subkind 4 a charge that cures every status.

## Charge and the endings

### Charge

The charge (command 5) gives up the turn to refill HP. `queueCommitCharge` in `src/ov02/robo_cmd.c` starts it: voice 0x25, camera mode 0x16 on the unit, the unit faces home, the charge effect (event 0x13) is spawned, the unit plays actor state 3 (the charge motion, which chains back to idle), and the flow enters state 6.

The enter callback of state 6, `roboBattleFlowChargeNext`, reads the effect flags of the unit's model every frame:

1. Effect flag 1 marks the moment of the charge. Unless the unit has flag 0x20000, the unit's owner handle is released with the amount of the charge (`actorOwnerHandleRelease`), the charge counter of the battle records goes up (`counterBlockIncrementCharge`), bit 0x2000 is set in the targeting flags of the unit, the EN drops by `maxEp` (to 0), and the HP rise by `roboParamGetScaledValue`: `maxHp * (15 + bonus) / 100`, 15 percent of the maximum HP plus the unit pool bonus 0xD/2. With the unit pool bonus 0xD/4 both status rows are also cleared and the reset events posted. The entry records are published.
2. Effect flag 2 marks the end of the motion. Flag 0x20000 is cleared, the after-action phases start (phase 1) and the flow returns to state 0.

Because the EN is refilled at the beginning of every turn of the unit anyway, the price of a charge is the turn and the EN of that turn. Bit 0x2000 of the targeting flags is the defending flag of the hit roll: a unit with it guards every hit it can guard (see [The hit roll](battle.md#the-hit-roll)). It stays set until the next turn of the unit begins (`battleActorBeginEntry` clears it), so a charging E.S. also defends until it acts again. Flag 0x20000 of the actor is tested but not set by the files of the E.S. battle.

### Victory

The end check (phase 4) moves the flow to state 10 when no enemy is left. `roboBattleFlowPlayerWin` is its leave callback and counts the frames of the state.

1. At frame 0, a battle with bit 4 of the thread flags (a scripted battle, see [The thread block from the field](battle.md#the-thread-block-from-the-field)) logs "Effect skip to connect to the next event" and jumps to frame 60. Any other battle resets the effect world, drains the entry queue of the screen and closes it (`entryDrainThenTeardown`), arms camera mode 25 (the victory shot) on the current unit if it is a party unit, or else on the first present unit, and resets every party unit: home position with height 0, motion state reset, facing home, the model shown with its effects, actor state 1.
2. From frame 30 to frame 39 the player can skip with CIRCLE, CROSS, SELECT or START ("Effect skip by user input"), which jumps to frame 60.
3. At frame 50 the entry queue is flushed (`entryQueueFlushDefault`).
4. At frame 60 the flow requests resume action 1 (`roboResumeRequest(1)`), which ends the main loop, and enters state 4.

All party units stand on the ground (height 0) in their places for the victory shot.

### Defeat

State 11 follows when no party unit is left. `roboBattleFlowPlayerLose` does the same as the victory at frame 0, with camera mode 26 (the defeat shot), aimed at the current unit if it is an enemy or else at the first present unit, and with the enemies reset to their places at height 0. It cannot be skipped. It only reads the pad until frame 60 and then requests resume action 2 and enters state 4. The result screen of the main executable does nothing for resume action 2 (see [Tearing a battle down](battle.md#tearing-a-battle-down)), and the field code decides what a lost battle means.

### Escape

The escape command (4) arms camera mode 0x1B, turns the unit to face home and enters state 12. `roboBattleFlowPlayerEscape` is the leave callback of that state.

1. At frame 0 it drains the entry queue, shows battle string 40, and for every present party unit applies a pending half turn, starts a push curve with the two keys of `gRoboFlowEscapeKeys` (`{time 0, value 0}` and `{time 50, value -75}`) along the home facing, faces home and plays actor state 34. The party units move 75 units backwards over 50 time units (see [Push curves](#push-curves)).
2. It counts frames up to 30.
3. Then it requests resume action 3 and enters state 4.

Whether the escape is offered is decided by the command menu (see [E.S. battle commands](es-battle-commands.md)). Resume action 3 is also the value of the soft reset.

### Resume actions

`roboResumeRequest(action)` writes the action into `gBattleRequest.resumeAction` and sets `resumeRequested`, which ends the main loop.

| Action | Set by | Meaning |
| --- | --- | --- |
| 1 | the victory | The party won |
| 2 | the defeat | The party lost |
| 3 | the escape and the soft reset | The battle was left |
| 4 | `roboBattleFlowPlayerAdvance` | A flow callback that moves every party unit 75 units forward along its home facing (the push keys `gRoboFlowAdvanceKeys`, `{0, 0}` and `{75, 75}`) and requests action 4 after 21 frames. It is in no row of the state table and nothing else refers to it, so this ending is not reachable |

## Positions

### The layout of a battle

`roboPosLayoutBattle` in `src/ov02/robo_pos.c` places all units on the field at the start of the battle. The party stands in one row at depth z = +40, the enemies in a front row at z = -40 and a back row at z = -60. The party faces the enemies (rotation PI), and the enemies face the party (rotation 0). Units that face away (see [The start mode](#the-start-mode)) are turned by a further PI.

```
              z = -60   back row of enemies (second group)
                 E   E   E
              z = -40   front row of enemies (first group)
                 E   E
    -x  <-----------------  x = 0  ----------------->  +x
              z = +40   party row
                 P   P   P
```

`roboPosCollectUnits(first, end, list, capacity, count)` collects the present units of a slot range into a list. The party list is placed with `roboPosPlaceRow(list, count, 40.0, spread, 1.0, PI)`. For the enemies, `roboPosRecordFor(count)` chooses a grouping, the list is shuffled with `shuffleWordTable` (count random swaps) so that the enemies stand in a random order, and the two groups are placed as two rows. Then each present unit gets its first target: slot 4 for a party unit and slot 0 for an enemy. Its home position and home rotation become the place it was given.

`roboPosPlaceRow(list, count, z, spread, scale, rotY)` places at most four units in a row (`"nListNum < 5"`) centred on x = 0. Each unit takes a width of `percent / 100 * scale` on each side of its centre, where `percent` (+0x18 of the stat block) is the size of the unit, and the units are separated by gaps of `spread * scale`. The height of each unit is rolled (see below) unless the special flag word sets a fixed height.

`roboPosBaseDistance(count)` gives the gap for a row of `count` units from `gRoboPosBaseDistance` (`{24, 24, 24, 14, 8, 0}`, the assert calls it `s_afBaseDistance`): rows of one to two units have gaps of 24, three units 14 and four units 8.

### Enemy groupings

The enemy grouping is a record of four values: the count and the scale of the front row and the count and the scale of the back row. For three, four and five enemies there are three records each, chosen at random (`xglSRand() % 3`). The special flag 0x40 fixes the choice to the first record and also stops the shuffle.

| Enemies | Records (front count and scale, back count and scale) |
| --- | --- |
| 1 | (1, 1.0) and none |
| 2 | (2, 1.0) and none |
| 3 | (1, 1.0) and (2, 1.4), or (2, 1.4) and (1, 1.0), or (3, 1.0) and none |
| 4 | (4, 1.0) and none, or (2, 0.65) and (2, 1.85), or (2, 1.85) and (2, 0.65) |
| 5 | (3, 1.5) and (2, 0.9), or (2, 0.8) and (3, 1.5), or (1, 1.0) and (4, 1.5) |

The scale widens or narrows a row. A back row of four at scale 1.5 is wider than a front row of one. For two enemies the code draws a random number that it does not use, which keeps the sequence of random numbers the same as for the other counts. `roboPosRecordFor` stops the game for counts outside 1 to 5 (`"0 < nNum && nNum <= 5"`).

### Heights

The E.S. battle is fought in the air, and every unit flies at one of four heights. `roboPosActorHeight(actor)` rolls the height of a unit. The source calls the result a distance, but it is written into the y coordinate of the position. The choices are `gRoboPosHeights` `{0, 8, 16, 24}`, and `roboPosRollHeight(weights)` draws one with the four weights of a table (a single `xglSRand() % total` against the running sums).

| Table | Used for | Weights for 0, 8, 16, 24 |
| --- | --- | --- |
| `gRoboPosHeightWeightsForced` | a unit with `motionFlags` 0x40 | 100, 0, 0, 0 |
| `gRoboPosHeightWeightsKey13` | battle key 13 | 80, 20, 0, 0 |
| `gRoboPosHeightWeightsKey14` | battle key 14 | 20, 40, 30, 10 |
| `gRoboPosHeightWeightsKey15` | battle key 15 | 20, 30, 40, 10 |
| `gRoboPosHeightWeightsKey16` | battle key 16 | 80, 20, 0, 0 |
| `gRoboPosHeightWeightsDefault` | every other unit | 30, 30, 25, 15 |

The tables are chosen by the battle key: keys 13 to 16 are the four E.S. of the party, and each has its own preference. Bit 0x40 of `motionFlags` keeps a unit on the ground. The special flag word can override the roll for all units (see [The special flag word](#the-special-flag-word)).

`roboPosNearestEnemySlot` returns the enemy slot nearest to the centre line (smallest |x|, then smallest |z|), or 4. Nothing calls it.

## Steering each frame

### Moving and turning

A `robo` actor has a current and a target position and rotation. `battleActorSetPosition` and `battleActorSetRotation` place it at once (they write both), while `battleActorSetTargetPosition` and `battleActorSetTargetRotation` write only the target, and `roboActorSteerTowardTarget`, called for every slot in every frame, moves the actor towards it:

1. While flag 0x4 is set and the actor has a target slot, the target yaw is set to look at the target unit (`xglVectorLookRotation`).
2. The yaw turns by `wrap(targetRotation.y - rotation.y) * 0.3 * 0.3`, 9 percent of the remaining angle, at most 20 degrees (0.34906587 radians, `BATTLE_ACTOR_TURN_LIMIT`) per frame.
3. The position moves 30 percent of the remaining way to the target position.
4. The push curve adds its change for this frame to both the position and the target position (see [Push curves](#push-curves)).
5. Unless flag 0x8 is set, the position and the target are clamped in height (`moveScriptClampHeight`, see [Move scripts](battle-engine.md#move-scripts)).
6. The position and the x and y rotation are copied into the model.
7. The motion end is handled (see [Motion ends](#motion-ends)).
8. The opacity `ratio` moves 0.15 per frame towards `ratioShadow`. While it is within 0.1 of 1.0 the model and its weapons are drawn normally, otherwise they get draw flag 0x10000 (the translucent draw) with the opacity as alpha.
9. `scWaterCrossingSample` (`src/main/sc_get.c`) samples the two foot points (35 and 36) of the model and spawns a splash effect when a foot crosses the water level at y = 0, while the E.S. battle code has the sampling switched on (`scSampleEnableSet`). The battle key that the call also passes is not read (see [Effects (sef): Crossing the water surface in E.S. battles](../libraries/sef.md#crossing-the-water-surface-in-es-battles), and for the footsteps of characters in the field [Effects (sef): Footsteps](../libraries/sef.md#footsteps)).

| Function | What it does |
| --- | --- |
| `battleActorSetPosition`, `battleActorSetRotation` | Place the actor at once |
| `battleActorSetTargetPosition`, `battleActorSetTargetRotation` | Set the targets that the steering approaches |
| `battleActorFaceHome(actor, mode)` | Clears flag 0x4 and faces home: with 1 the home rotation is set at once, with 0 the actor turns to it. The source calls this a dispatch mode |
| `battleActorFaceTargetUnit(actor, mode)` | Sets flag 0x4, so the actor keeps facing its target |
| `battleActorStoreAndRefresh(actor, slot)` | Sets a new target slot |
| `battleActorIsMoving(actor)` | True while the actor is more than 0.1 away from its target position or its target rotation |
| `battleActorIsReady(actor)` | True when the field type is 1 or 2, or the actor flies (height 0.4 or more). The motions use it to choose the flying versions |
| `battleActorApplyPendingHalfTurn(actor)` | Clears the facing-away flag of the unit and turns the home rotation and the target by PI |
| `battleActorHide(actor)` | Lets the actor turn home, hides its model, releases the Anima effect and posts the end events of its status effects |

### Push curves

A push curve (`VectorRows`, `include/ov02/kmisc.h`, 0x30 bytes) moves an actor along a direction by a curve over time, on top of its steering. The code of `src/ov02/kmisc.c` keeps a list of keys `{time, value}`, a rotation (`current`), a time and an active flag. `vectorRowsInit(rows, keys, count, rotation, scale)` starts a curve and `vectorRowsZero` stops it. `vectorRowsUpdate(rows, offset, step)` advances the time by the step, evaluates the curve at the old and the new time with a Catmull-Rom spline through the keys, and returns the difference rotated by the stored rotation as the offset of this frame. When the time passes the last key, the curve switches off.

The attack sequence uses push curves for knockback when a unit is hit, and the escape uses one to move the party backwards. Because the push is added to the target as well, the actor does not spring back after a push: it stays where the curve left it until it is sent somewhere else.

## Motions

### Actor states

Each actor has an actor state (`actorState`, 0 to 34), and `battleActorStateSet(actor, state)` in `src/ov02/robo_motion.c` starts the motion of a state. A motion is a slot of the motion pack of the unit (see [Animation](../libraries/animation.md)). It can end in three ways (`endAction`): it loops, it holds its last frame, or it chains into another actor state when it ends.

The blend value passed to the model (`XenoActorSetBlendFrames`) is 5.0 for a few motions and when the old state was one of the flight states 7 to 12, and 0.0 otherwise. It is the blend length in frames: the animation library mixes the old pose into the new motion over that many frames, and a length of 0 switches at once (see [Animation](../libraries/animation.md)).

| State | Motion slot | End | Next state | Use |
| --- | --- | --- | --- | --- |
| 0 | none | | | No motion |
| 1 | 1 when flying, else 0 | loop | | Idle |
| 2 | 1 when flying, else 0 | loop, blend 5.0 | | Idle after moving |
| 3 | 7 | chain | 1 | Charge |
| 4 | 8 | chain | 2 when flying, else 1 | |
| 5 | 7 | chain | 1 | |
| 6 | 2 | hold | | |
| 7 | 3 | hold | | Fly forward (move script) |
| 8 | 4 | hold | | Fly right |
| 9 | 5 | hold | | Fly left |
| 10 | 6 | hold | | Fly back |
| 11, 12 | 3 | hold | | |
| 13 to 19 | state + 6 (19 to 25) | hold | | Attack motions |
| 20 to 26 | state - 1 (19 to 25) | chain, blend 5.0 | 2 | Attack motions that return to idle |
| 27 | slot 1 of the extended motion | hold | | Special attack |
| 28 | 10 | chain | 2 when flying, else 1 | Anima Awakening |
| 29 | 14 when flying, else 11 | chain | 1 | Hit |
| 30 | 15 when flying, else 12 | chain | 1 | Heavy hit, countdown |
| 31 | 16 when flying, else 13 | chain | 1 | Hit |
| 32 | 17 | hold | | Special death |
| 33 | none | | | |
| 34 | 6 | hold | | Escape |

The uses come from the callers: the attack sequence picks the attack and hit states (see [E.S. battle commands](es-battle-commands.md)), the charge starts 3, the Awakening 28, the countdown 30, the special death 32 and the escape 34. Every unit has a ground and a flying version of its idle, its Awakening and its hit motions, and `battleActorIsReady` chooses between them.

`battleActorStartMotion(actor, slot, blend, chain, end)` starts a motion: it clears the motion status bits of the model and its weapons (`unitClearStatusBits(actor, -2)`), sets bit 2, checks that the model has a hierarchy ("Emergency: XHR is missing!! %d bic:%d name:%s"), sets the blend value and the slot, and starts the same slot on every weapon with its own motion pack (a weapon with a motion pack but no hierarchy stops the game with "XAP is present but XHR is missing!!"). `battleActorStartMotionLoop`, `battleActorStartMotionHold` and `battleActorStartMotionChain` set the three ends. `battleActorStartExtMotion` plays the extended motion of a special attack: it requires resource slot 5 (`"RACTOR(pRobo)->rsrc[XAct_Rsrc_XAP_Ext1]"`), starts slot 1 of it on the model and slot 4 of it on the special weapon (`members[3]`), and holds.

`unitSetStatusBits` and `unitClearStatusBits` change the `resetFlags` word of the model and of its four weapons together. Bit 1 freezes the motion (it is set when a held motion ends and by the effect flag MOTOFF), bit 2 is set when a motion starts.

### Motion ends

`battleActorHandleMotionEnd` runs in the steering of every frame. It reads the frame range of the current motion slot (`XenoActorGetSlotRange`). When the frame has reached the end minus `motionEndMargin`, or the model reports the motion done, it acts on `endAction`:

- hold: sets status bit 1 (the motion stops on its last frame) and `motionEnded`
- chain: changes to the actor state `chainMotion` and sets `motionEnded`
- loop: starts the same slot again and clears `motionEnded`

### Moves driven by a move script

During an attack the actor follows a move script (`MoveScriptPlayer` at +0xF0, see [Move scripts](battle-engine.md#move-scripts)). `battleActorUpdateMoveScript`, called by the attack sequence, takes the position and rotation of the script for the actor (`stateTarget` is the point the script moves relative to). The script also names a motion, which `gMoveScriptActorStates` (`{2, 7, 10, 8, 9, 7, 10, 0}`) turns into an actor state: script motion 0 (stand) gives state 2, 1 (front) 7, 2 (back) 10, 3 (right) 8, 4 (left) 9, 5 (up) 7, 6 (down) 10, and 7 nothing. The first change into a flight state (7 to 12) plays sound 0x11 and spawns event 9 of the unit's own effect category, the start of the flight. When the script has finished, an actor in states 6 to 12 returns to state 2. While `facesScriptTarget` is set, the actor turns to the target point of the script. `battleActorStateReset(actor, target)` resets the script player, the flight flag and the facing, and sets the target point.

## Effects

`src/ov02/robo.c` spawns the effects of the E.S. battle through `battleActorSpawnEvent(actor, target, category, event)`, which starts the effect group `category << 12 | event` with the actor as owner (see [Effects (sef)](../libraries/sef.md)). The model, the members 0, 1 and 3 (the weapons) are the children of the effect, and the size of the target (`percent / 2`) is handed to it. Most effects use category 0x136 (`ROBO_EFFECT_CATEGORY`).

| Event | Category | Use |
| --- | --- | --- |
| 9 | the unit's `sequenceIndex` | Start of a flight |
| 10 | `roboKeyEntryValue` | Special death |
| 0xD | 0x136 | Defeat of an enemy with `motionFlags` 2, the end of the countdown |
| 0xE | 0x136 | Defeat of an enemy with `motionFlags` 1 |
| 0xF | 0x136 | Defeat of any other enemy |
| 0x13 | 0x136 | Charge |
| 0x14 | 0x136 | Start of an Anima Awakening |
| 0x15 | 0x136 | A running Anima Awakening, after a reset |
| 0x1A | 0x136 | The countdown status (0x4000 of row 0) |
| 0x1C | 0x136 | Any of the listed statuses of row 0 |
| 0x1D | 0x136 | Any of the listed statuses of row 1 |

`battleActorSpawnStatusEffects` spawns event 0x1C once when the unit has any status of row 0 listed in `gStatusEffectBits0`, event 0x1A when it has the countdown status, and event 0x1D once when it has any status of row 1 listed in `gStatusEffectBits1`. The first table lists bits from 0x8 to 0x100 of row 0, the second five bits from 0x40 to 0x400 of row 1. So one effect stands for all bad statuses and one for all good ones. The second table has a sixth value, 0x136, that the loop never reads, because the loop count is `ENEMY_STAGGER_SLOTS` (5), a constant named for the stagger of the idle motions. `battleActorPostResetEvents` posts the end events of the status effects when the statuses are cleared. The meaning of the status bits is described on [Status effects](battle.md#two-rows-of-32).

## Defeat sequences

### Starting a defeat

A unit whose HP reach 0 is defeated through a defeat sequence of `src/ov02/robo_deadseq.c`. The attack sequence starts it for the targets that fell, and the countdown starts it in phase 3. `roboDeadseqStart(actor)`:

1. Ends a running Anima Awakening.
2. Sets `sequencePhase` to 1 (started).
3. Chooses the defeat callback from `gRoboDeadseqCallbacks`: entry 3 (`roboDeadseqUpdateUnit`, the special death) when bit 0x80 of the unit's `motionFlags` is set, entry 1 (`roboDeadseqUpdatePlayer`) for a battle key below 0x12 (an E.S. or a character), and entry 2 (`roboDeadseqUpdateEnemy`) otherwise.
4. Rolls the drops of the unit (`unitRollDrops`, see [Drops](battle.md#drops)).
5. Clears `deadSeqState` and `deadSeqTimer`.

The main loop calls the defeat callback of every slot in every frame. The table `gRoboDeadseqCallbacks` has 8 entries, of which 5 are filled:

| Entry | Callback | Meaning |
| --- | --- | --- |
| 0 | `roboDeadseqReset` | The idle callback of a living unit: keeps `sequencePhase` at 0 |
| 1 | `roboDeadseqUpdatePlayer` | Defeat of a party E.S. |
| 2 | `roboDeadseqUpdateEnemy` | Defeat of an enemy |
| 3 | `roboDeadseqUpdateUnit` | Special death |
| 4 | `roboDeadseqNoop` | Set when a sequence is done |

The time of a sequence, `deadSeqTimer`, grows by the time step of the camera library every frame. A sequence ends with `roboDeadseqFinish`, which sets `sequencePhase` 3 (done) and flag 0x800, and with callback 4. `roboDeadseqNoneInProgress` is true when no present unit is in phase 1 or 2, `roboDeadseqIsActive` tests phases 1 to 3 and `roboDeadseqIsDone` phase 3. An attack whose target fell waits with `roboDeadseqIsDone` before it switches to the next target.

### A party E.S.

`roboDeadseqUpdatePlayer` has three states.

1. State 0 waits until the effect in `unk_230[1]` is over. Then it sends the battle script a `"think"` request in mode 5 (the script can react to the defeat), starts sound 8 of the unit and sets `sequencePhase` 2. When every sound slot is free, it also arms camera mode 0x17 (the shot of a fallen party unit) on the unit and its target, applies a pending half turn, faces home, asks for the settling passes and starts a voice slot of the unit with `roboFaceCutInStart(actor, 2 or 3)`, chosen at random, the last words of the pilot. It moves to state 1.
2. State 1 waits until every sound slot is free. Then it resets the unit (`battleActorReset`) and releases its place (`roboDeadseqReleaseSlot`), and moves to state 2.
3. State 2 waits until the opacity has settled within 0.05 of its target, then sets callback 4 and finishes.

### An enemy

`roboDeadseqUpdateEnemy` runs on time.

1. State 0 sets `sequencePhase` 2, sends the `"think"` request in mode 5 and moves to state 1.
2. At 15 time units (`ROBO_DEADSEQ_ENEMY_EFFECT_TIME`) the enemy explodes: with `motionFlags` bit 1 voice 0x2A and event 0xE, with bit 2 voice 0x29 and event 0xD, otherwise voice 0x28 and event 0xF. The push curve stops, the unit is reset, the text mode of the screen is reset (`camShotIdle`) and the place is released. State 2.
3. At 50 time units (`ROBO_DEADSEQ_ENEMY_FINISH_TIME`) callback 4 is set and the sequence finishes.

### A special death

Units with bit 0x80 of `motionFlags` die with a scene of their own. `roboDeadseqUpdateUnit` waits in state 0 until the attack sequence is ready for a new start (`roboAttackSeqIsStartReady`) and the effect in `unk_230[1]` is over. When another unit is already in a special death (`roboDeadseqAnyMotionFlagged`), the scene is skipped with the log line "Skipping the special death because of a simultaneous occurrence": the place is released and the sequence finishes at once. Otherwise:

1. `sequencePhase` becomes 2, the unlisted effect records are released, the menus close, a sound group flag is switched (`letterboxOn`), the screen stops waiting (`entryStopWait(0)`), and the unit faces home.
2. The unit with battle key 0xAF is moved to (0, -15, -90) from `gRoboDeadseqKeyAFPosition` with rotation 0, gets flag 0x8 so that it may go below the ground, and the facing offset of the map is cleared. This one enemy has its death scene at a fixed point of the field.
3. Every other present unit is reset to its place.
4. The battle script receives the `"think"` request in mode 5.
5. A unit that is invisible gets its effects and model back (`battleActorApplyModeFlags(actor, 3)`).
6. The push curve stops, event 10 of the category `roboKeyEntryValue(actor, 0)` (the unit's `sequenceIndex`) is spawned, sound 8 starts and the unit plays actor state 32. State 1.

In state 1 the sequence waits for the motion to end (`motionEnded`) and for all sound slots to be free. Then it releases the place, lets the screen wait again (`entryStopWait(1)`), switches the sound group flag back, sets callback 4 and finishes.

### Releasing the place

`roboDeadseqReleaseSlot` takes a fallen unit out of the counting. For an enemy, `remainingEnemies` goes down by one (the screen shows the new count). The entries of the unit in the turn order are made inactive (`roboOrderClearKey`), its record in the battle menus is released (`battleSourceRecordRelease`) and the entry records are published.

The state diagram shows the three sequences.

```mermaid
stateDiagram-v2
    [*] --> Start: HP 0<br/>roboDeadseqStart
    Start --> Player: key below 0x12
    Start --> Enemy: key 0x12 and up
    Start --> Special: motionFlags 0x80
    state Player {
        P0: wait for effect<br/>think 5, sound 8<br/>camera 0x17, last words
        P1: wait for sound slots<br/>reset, release place
        P2: wait for opacity
        P0 --> P1
        P1 --> P2
    }
    state Enemy {
        E0: think 5
        E1: at 15: voice and explosion<br/>reset, release place
        E2: at 50
        E0 --> E1
        E1 --> E2
    }
    state Special {
        U0: wait for attack and effect<br/>others reset, event 10<br/>actor state 32
        U1: wait for motion end<br/>and sound slots<br/>release place
        U0 --> U1
    }
    Player --> Done
    Enemy --> Done
    Special --> Done
    Done: roboDeadseqFinish<br/>phase 3, flag 0x800
    Done --> [*]
```

### Retiring a fallen unit

When the after-action chain reaches phase 4, `battleActorRetireDeadSeq` checks every slot. An actor with flag 0x800 is removed with `battleActorRemove(actor, 1)` (its model, weapons and unit released, flag 0x400 set, the leader role handed on) and added to the dead list with `roboDeadListAdd`, which logs "DEAD LIST ADD %s" and stops the game when the list is full (`"s_RB.nDeadListNum < (int)NUM_OF(s_RB.apDeadList)"`). Then flag 0x800 is cleared. The source names the list `deadList` and the function a registration, but the asserts name it the dead list. It is emptied at the beginning of every turn, so it holds only the units that fell in the last action.

## Reinforcements and the reserve

A side that loses a unit can bring in a reserve: the fourth E.S. of the party roster, or an enemy of the list beyond the first five. The replacement runs in the after-action phases 5 and 6.

In phase 5, `roboBattleFlowReserveUnits` clears the flag that allows the soft reset, counts the free places (3 minus the party units with a model, 5 minus the enemies with a model), clears the source id list of the menus and walks the party slots 0 to 3 and then the enemy slots 4 to 12. A slot that holds a waiting reserve (flag 0x1 set, flags 0x2 and 0x400 clear) is bound while its side has a free place: the log prints "reserver req %d", `roboActorBindGameOverEntry` prepares the actor, and `appendEntryRecord` adds it to the entry records of the screen. Then `flushRecordList` sends the list and the chain moves to phase 6.

`roboActorBindGameOverEntry(actor)` takes the BIC entry of the reserve and attaches a unit to it. For a party reserve it needs a free entry among the first three of the unit table (or stops the game with "No free unit slot"), and loads the model file into the pool block with tag `0xCF010100 + n`, the second file into `0xCF020000 + n` and the weapons 0 and 1 into `0xCF010200 + 16n` and `0xCF010201 + 16n`, where `n` is the free entry (`RgDispModelBindNamed`, a read through the queue). It then finds a fallen unit of its side whose place is free (flag 0x400 set and 0x40 clear), or stops the game (`"pDead"`). The fallen unit gets flag 0x40. The reserve takes over its home position, home rotation and target, is placed there facing home with full opacity, and gets flag 0x20 (replacement pending).

In phase 6, `roboBattleFlowFinishAllUnits` waits until the read queue is empty (`RgDispModelIsBusy`). Then `roboBattleReserveReplace` runs on every slot. For an actor with flag 0x20 it logs "RESERVER REPLASE new:%s", builds the model (`roboActorLoadModelResources`), gives it shadow kind 2 unless the field type is 1 or 2, and starts actor state 1. It takes a fallen unit of the same side out of the dead list. For the party, the reserve and the fallen E.S. swap their places in the E.S. roster (`battleRosterEntrySwap`), so the fallen E.S. becomes the reserve of the roster after the battle. The reserve is appended to the turn order, so it acts at the end of the current round, the entry flags of the screen are cleared and flag 0x20 is cleared. Then the soft reset is allowed again and the chain moves to phase 7.

An enemy reserve loads no files. `roboActorLoadModelResources` finds its model by name in the pool like the models of the first enemies. Every reinforcement is a copy of an id among the first five enemies (see [The enemy list](#the-enemy-list)), and the battle start already looked up the file of each of those ids and stops the game when one is missing. Removing a fallen unit releases its actor, its unit and its effect handle but not the pool block, so the file of a reinforcement is always in the pool.

The sequence diagram shows one replacement.

```mermaid
sequenceDiagram
    participant F as flow phases
    participant R as reserve actor
    participant D as fallen actor
    participant Q as read queue
    participant O as turn order
    F->>F: phase 4: fallen actor retired<br/>flag 0x400, dead list
    F->>R: phase 5: roboActorBindGameOverEntry
    R->>Q: party: model, second file, weapons<br/>into tags 0xCF01xxxx
    R->>D: flag 0x40, take home position
    F->>Q: phase 6: wait until idle
    F->>R: roboBattleReserveReplace
    R->>R: load model, actor state 1
    R->>D: taken from the dead list<br/>roster swap for the party
    R->>O: roboOrderAppend
    F->>F: phase 7
```

## Command memory

`src/ov02/robo_history.c` remembers the last choices in the menus so that the cursor can start there the next time. The memory has two parts.

- Each actor remembers its own choices in its fields: `selectedCommandIndex` (the command), `commandArgA` (the last opponent target), `commandArgB` (the last ally target) and `linkedIndex` (a menu position).
- A shared memory `gManualCommandMemory[4]` remembers the choices of the manually controlled party units together: word 0 the target slot, word 1 the command, word 2 the opponent target and word 3 the ally target. `unitCommandSlotsReset` sets words 0, 2 and 3 to -1 before each battle.

`unitCommandSlotActive(actor)` is true for a party unit under manual control (`roboActorIsManual`). For such a unit the setters write both the actor field and the shared word, and the getters read the shared word. For all other units they use only the actor fields.

| Function | What it does |
| --- | --- |
| `unitSetCommandUnitIndex`, `unitGetCommandUnitIndex` | The target slot (the actor's `unitIndex` for units without the shared memory) |
| `unitSetCommandIndex`, `unitGetCommandIndex` | The command |
| `unitSetCommandTarget(actor, command, target)` | Stores the target in `commandArgA` or `commandArgB` by flag `BATTLE_SLOT_TARGETS_ARG_A` of the command record (opponent or ally target) |
| `unitGetCommandTarget(actor, command)` | The remembered target of that kind. When it is -1 or the unit there is gone, the first present opponent or ally instead |
| `unitSetLinkedIndex`, `unitGetLinkedIndex(actor, force)` | The remembered menu position. With the cursor memory option off and `force` 0, the getter returns 0x13 instead |
| `roboSideFirstSlot(actor, side)` | The first present slot of the own side or the other side, from `gRoboCommandSlotRanges` (`{0, 4}`, `{4, 13}`, `{4, 13}`, `{0, 4}`, indexed by "the actor is an enemy" and the side) |

The cursor memory option is byte 0x46 of the option block of the save image (`gSaveImage.cursorMemoryOff`). `roboCursorMemoryOn` returns true while it is 0. The debug menu of `src/ov02/test.c` edits the same byte under the title "Cursor memory" with the rows "On" (0) and "Off" (1), so 0 means the memory is on. The main menu of the game toggles the byte as well (see [Battle rules and flow](battle.md#cursor-memory)).

## Debug helpers

A few functions of the `robo` files serve the developers.

| Function | What it does |
| --- | --- |
| `roboActorDrawTurnDebug(actor)` | Prints the turn data of an actor on the screen: "Turn:%d Tar:%d Act:%d Mot" (turn counter, target, actor state, motion) and "EN:%d/%d AN:%d/%d use:%d" (EN, maximum EN, Anima points, the cost of the highest level, and the running Anima level) |
| `battleActorLabel(actor)` | A label "index:%d BIC:%d" with the slot and the battle key |
| `roboPlayerMoveFromPad(actor, pad)` | Free flight with the pad: L1 lifts the unit by 0.6 per frame, L2 lowers it, the left stick moves it relative to the camera yaw, and the unit plays the flight states by the angle between its facing and the direction (forward state 7 for small angles, back state 10 for large ones, otherwise 8 or 9 by the side). Without stick input, rising plays 7, sinking 10 and standing still 2. Nothing calls it |
| `roboBattleExitRequest` | Sets `exitRequested`. Nothing calls it |
| `roboBattleFlowPlayerAdvance` | Ends the battle with resume action 4. Nothing calls it |

The debug battle loop `battleBenchMainLoop` of `src/ov02/test.c` (0x00AB7538) runs E.S. battles back to back without the field. It updates the battle roster (`battleStartupRosterUpdate`), calls `roboBattleStartup`, applies the settings of its menus with `battleBenchOptionsApply`, runs `roboBattleMainLoop` and tears down with `battleShutdown`. The settings can refill HP and EN and clear the Anima points of every unit, give every unit free Anima (flag 0x40000 and the points of its highest level), and choose the control: only the first unit manual, the party manual, every unit manual (enemies included), or every unit driven by the script (`unk_8E` 0, together with the unread flag 0x100000). The number of extra enemies and the cursor memory and subtitle options are set from its menus as well. Its menus are described on [Debug tools](debug-tools.md).

